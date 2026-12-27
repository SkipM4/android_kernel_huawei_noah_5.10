// SPDX-License-Identifier: GPL-2.0-only
/* Init for a disposable User-Mode Linux guest, never a host test. */
#define _GNU_SOURCE
#include <unistd.h>
#include <fcntl.h>
#include <sys/mount.h>
#include <sys/mman.h>
#include <sys/stat.h>
#include <sys/statfs.h>
#include <sys/reboot.h>
#include <sys/uio.h>
#include <errno.h>
#include <grp.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <dirent.h>

#define CFG "/cfg/sharefs"
#define ITEM CFG "/Example.App"
#define ID ITEM "/appid"
#define ROOTDIR "/back/example.app"
#define BUNDLE "/shared/example.app"
#define RO BUNDLE "/r/item"
#define RW BUNDLE "/rw/item"

static int seen;

static void finish(int line)
{
	int err = line ? errno : 0;
	int fd;

	if (seteuid(0))
		_exit(2);
	fd = open("/dev/kmsg", O_WRONLY);
	dprintf(fd < 0 ? 1 : fd, "SHAREFS_TEST %s %d %d\n",
		line ? "failed" : "pass", line ? line : seen, err);
	reboot(RB_POWER_OFF);
	_exit(2);
}

#define CHECK(x)                                                               \
	do {                                                                   \
		seen++;                                                        \
		if (!(x))                                                      \
			finish(__LINE__);                                      \
	} while (0)

static int store(const char *name, const char *value)
{
	ssize_t len;
	int err;
	int fd = open(name, O_WRONLY);

	if (fd < 0)
		return -errno;
	len = write(fd, value, strlen(value));
	err = errno;
	close(fd);
	return len < 0 ? -err : (int)len;
}

static void expect_data(const char *name, const char *expected)
{
	char buf[64] = {};
	int fd = open(name, O_RDONLY);

	CHECK(fd >= 0);
	CHECK(read(fd, buf, sizeof(buf)) == (ssize_t)strlen(expected));
	CHECK(!strcmp(buf, expected));
	CHECK(!close(fd));
}

static void switch_user(int id)
{
	CHECK(!seteuid(0));
	CHECK(!setegid(id));
	CHECK(!seteuid(id));
}

static void newdir(const char *path)
{
	CHECK(!mkdir(path, 0755));
}

static void expect_mode(const char *path, unsigned int owner, unsigned int mode)
{
	struct stat st;

	CHECK(!stat(path, &st));
	CHECK(st.st_uid == owner && st.st_gid == owner);
	CHECK((st.st_mode & 07777) == mode);
}

static void setup(void)
{
	int fd;

	umask(0);
	mkdir("/dev", 0755);
	CHECK(!mount("devtmpfs", "/dev", "devtmpfs", 0, NULL));
	newdir("/cfg");
	CHECK(!mount("configfs", "/cfg", "configfs", 0, NULL));
	CHECK(!access(CFG, F_OK));
	CHECK(!chown(CFG, 1001, 1001));
	CHECK(!setgroups(0, NULL));

	newdir("/back");
	newdir("/shared");
	CHECK(!mount("tmpfs", "/back", "tmpfs", 0, "mode=755"));
	newdir(ROOTDIR);
	newdir(ROOTDIR "/r");
	newdir(ROOTDIR "/rw");
	newdir(ROOTDIR "/unlisted");
	CHECK(!chown(ROOTDIR "/rw", 10001, 10001));
	fd = open(ROOTDIR "/rw/item", O_WRONLY | O_CREAT, 0666);
	CHECK(fd >= 0);
	CHECK(write(fd, "abcdef", 6) == 6);
	CHECK(!close(fd));
	fd = open(ROOTDIR "/r/private", O_WRONLY | O_CREAT, 0600);
	CHECK(fd >= 0);
	CHECK(!close(fd));

	CHECK(!link(ROOTDIR "/r/private", ROOTDIR "/rw/private"));
	CHECK(!link(ROOTDIR "/rw/item", ROOTDIR "/r/item"));
	CHECK(!symlink("item", ROOTDIR "/r/alias"));
	CHECK(!mkfifo(ROOTDIR "/rw/fifo", 0666));
}

static void test_config(void)
{
	struct statfs sb;
	int fd;

	CHECK(mount("/back", "/shared", "sharefs", 0, "unknown=1") < 0 &&
	      errno == EINVAL);
	CHECK(mount("/back", "/shared", "sharefs", 0, "user_id=-1") < 0 &&
	      errno == EINVAL);
	CHECK(mount("/back", "/shared", "sharefs", 0, "user_id=21475") < 0 &&
	      errno == ERANGE);
	CHECK(mount("/notpresent", "/shared", "sharefs", 0, NULL) < 0 &&
	      errno == ENOENT);
	CHECK(!mount("/back", "/shared", "sharefs", 0, "user_id=0"));
	CHECK(!statfs("/shared", &sb));
	CHECK(sb.f_type == 0x20230212);
	expect_mode(BUNDLE, 0, 0550);

	switch_user(1001);
	newdir(ITEM);
	CHECK(mkdir(CFG "/example.app", 0755) < 0 && errno == EEXIST);
	expect_data(ID, "0\n");
	fd = open(ID, O_WRONLY);
	CHECK(fd >= 0);
	CHECK(write(fd, "123\0x", 5) < 0 && errno == EINVAL);
	CHECK(!close(fd));
	CHECK(store(ID, "-1") < 0);
	CHECK(store(ID, "xx") < 0);
	CHECK(store(ID, "200000") == -ERANGE);
	CHECK(store(ID, "10001\n") == 6);
	expect_data(ID, "10001\n");
	switch_user(0);
	expect_mode(BUNDLE, 10001, 0550);
	expect_mode(RO, 10001, 0440);
	expect_mode(RW, 10001, 0660);
}

static void test_access(void)
{
	switch_user(10002);
	CHECK(store(ID, "10002") == -EACCES);
	CHECK(open(RO, O_RDONLY) < 0 && errno == EACCES);
	CHECK(open(RW, O_RDWR) < 0 && errno == EACCES);
	switch_user(10001);
	expect_data(RO, "abcdef");
	expect_data(BUNDLE "/r/alias", "abcdef");
	CHECK(open(BUNDLE "/r/private", O_RDONLY) < 0 && errno == EACCES);
	CHECK(truncate(BUNDLE "/rw/private", 0) < 0 && errno == EACCES);
	CHECK(open(RO, O_WRONLY) < 0 && errno == EACCES);
	CHECK(truncate(RO, 0) < 0);
	CHECK(chmod(RW, 0777) < 0);
	CHECK(open(BUNDLE "/rw/missing", O_RDONLY) < 0 && errno == ENOENT);
	CHECK(open(BUNDLE "/rw/new", O_CREAT | O_WRONLY, 0600) < 0);
	CHECK(open(BUNDLE "/rw/fifo", O_RDONLY | O_NONBLOCK) < 0 &&
	      errno == EACCES);
	CHECK(open(BUNDLE "/unlisted", O_DIRECTORY | O_RDONLY) < 0 &&
	      errno == ENOENT);
}

static void test_io(void)
{
	char part1[4] = {}, part2[4] = {};
	struct iovec iov[2] = { { part1, 3 }, { part2, 3 } };
	struct dirent *ent;
	int fd, found = 0;
	char *map;
	DIR *dir;

	switch_user(10001);
	dir = opendir(BUNDLE "/rw");
	CHECK(dir);
	while ((ent = readdir(dir)))
		if (!strcmp(ent->d_name, "item"))
			found++;
	CHECK(found == 1);
	CHECK(!closedir(dir));

	fd = open(RW, O_RDWR);
	CHECK(fd >= 0);
	CHECK(lseek(fd, 2, SEEK_SET) == 2);
	CHECK(write(fd, "xy", 2) == 2);
	CHECK(lseek(fd, 0, SEEK_CUR) == 4);
	CHECK(!fsync(fd));
	CHECK(preadv(fd, iov, 2, 0) == 6);
	CHECK(!strcmp(part1, "abx") && !strcmp(part2, "yef"));
	map = mmap(NULL, 6, PROT_READ, MAP_SHARED, fd, 0);
	CHECK(map != MAP_FAILED);
	CHECK(!memcmp(map, "abxyef", 6));
	CHECK(!munmap(map, 6));
	CHECK(!ftruncate(fd, 4));
	CHECK(!close(fd));
	expect_data(RO, "abxy");
	expect_data(RW, "abxy");
	switch_user(0);
	expect_data(ROOTDIR "/rw/item", "abxy");
	CHECK(!umount("/shared"));
}

static void test_remap(void)
{
	int held;

	CHECK(!mount("/back", "/shared", "sharefs", 0, "user_id=1"));
	expect_mode(BUNDLE, 210001, 0550);
	expect_mode(RO, 210001, 0440);
	expect_mode(RW, 210001, 0660);
	switch_user(10001);
	CHECK(open(RW, O_RDONLY) < 0 && errno == EACCES);
	switch_user(210001);
	expect_data(RO, "abxy");

	held = open(BUNDLE "/r", O_RDONLY | O_DIRECTORY);
	CHECK(held >= 0);
	switch_user(1001);
	CHECK(store(ID, "10002") == 5);
	switch_user(210001);
	CHECK(openat(held, "item", O_RDONLY) < 0 && errno == EACCES);
	CHECK(!close(held));
	CHECK(open(RO, O_RDONLY) < 0 && errno == EACCES);
	switch_user(210002);
	expect_data(RO, "abxy");

	held = open(BUNDLE "/r", O_RDONLY | O_DIRECTORY);
	CHECK(held >= 0);
	switch_user(1001);
	CHECK(!rmdir(ITEM));
	switch_user(210002);
	CHECK(openat(held, "item", O_RDONLY) < 0 && errno == EACCES);
	CHECK(!close(held));
	CHECK(open(RO, O_RDONLY) < 0 && errno == EACCES);
	switch_user(0);
	expect_mode(BUNDLE, 0, 0550);
	CHECK(!umount("/shared"));
}

static void test_remount(void)
{
	int fd;

	for (int i = 0; i < 16; i++) {
		newdir(ITEM);
		CHECK(store(ID, "10001") == 5);
		CHECK(!mount("/back", "/shared", "sharefs", 0, NULL));
		expect_data(RW, "abxy");
		CHECK(!umount("/shared"));
		CHECK(!rmdir(ITEM));
	}

	newdir(ITEM);
	CHECK(store(ID, "10001") == 5);
	CHECK(!mount("/back", "/shared", "sharefs", 0, NULL));
	switch_user(10001);
	CHECK(!truncate(RW, 2));
	expect_data(RW, "ab");
	fd = open(RW, O_WRONLY | O_TRUNC);
	CHECK(fd >= 0);
	CHECK(!close(fd));
	expect_data(RO, "");
	switch_user(0);
	CHECK(!umount("/shared"));
	CHECK(!rmdir(ITEM));
}

int main(int argc, char **argv)
{
	if (getpid() != 1 || argc != 2 || strcmp(argv[1], "sharefs-test"))
		return 2;
	setup();
	test_config();
	test_access();
	test_io();
	test_remap();
	test_remount();
	CHECK(!umount("/back"));
	CHECK(!umount("/cfg"));
	finish(0);
	return 0;
}

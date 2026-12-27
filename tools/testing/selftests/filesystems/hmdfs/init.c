// SPDX-License-Identifier: GPL-2.0-only
/* Init for a disposable User-Mode Linux guest, never a host test. */
#define _GNU_SOURCE
#include <unistd.h>
#include <fcntl.h>
#include <sys/mount.h>
#include <sys/stat.h>
#include <sys/statfs.h>
#include <sys/reboot.h>
#include <sys/sysmacros.h>
#include <sys/xattr.h>
#include <linux/magic.h>
#include <errno.h>
#include <grp.h>
#include <stdio.h>
#include <string.h>

static int seen;
static const char *backing_fs;

static void finish(int line)
{
	int err = line ? errno : 0;
	int fd;

	if (seteuid(0))
		_exit(2);
	fd = open("/dev/kmsg", O_WRONLY);
	dprintf(fd < 0 ? 1 : fd, "HMDFS_TEST %s %d %d\n",
		line ? "failed" : "pass", line ? line : seen, err);
	reboot(RB_POWER_OFF);
	_exit(2);
}

#define CHECK(x)                                                               \
	do {                                                                   \
		seen++;                                                        \
		errno = 0;                                                     \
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

#define HCFG "/cfg/hmdfs"
#define HITEM HCFG "/Example.App"
#define HID HITEM "/appid"
#define SITEM "/cfg/sharefs/Example.App"
#define VOL "/testvol"
#define BIND "local_dst=" VOL
#define CACHE ",cache_dir=/examplecache"
#define SECOND VOL "2"
#define DISK VOL "3"
#define BACK "/sample/account"
#define PKG "/data/example.app"
#define LOCAL VOL "/device_view/local"
#define HMAGIC 0x20200302

static void check_mapping(void)
{
	int fd;

	CHECK(!access(HCFG, F_OK));
	CHECK(!access("/cfg/sharefs", F_OK));
	CHECK(!chown(HCFG, 1001, 1001));
	CHECK(!setgroups(0, NULL));
	switch_user(1001);
	newdir(HITEM);
	CHECK(mkdir(HCFG "/example.app", 0755) < 0 && errno == EEXIST);
	expect_data(HID, "0\n");
	CHECK(store(HID, "notanumber") == -EINVAL);
	CHECK(store(HID, "200000") == -ERANGE);
	fd = open(HID, O_WRONLY);
	CHECK(fd >= 0);
	CHECK(write(fd, "123\0004", 5) < 0 && errno == EINVAL);
	CHECK(!close(fd));
	CHECK(store(HID, "199999") == 6);
	CHECK(store(HID, "10001\n") == 6);
	expect_data(HID, "10001\n");
	switch_user(10002);
	CHECK(store(HID, "10002") == -EACCES);
	switch_user(0);
	fd = open(HID, O_RDONLY);
	CHECK(fd >= 0);
	CHECK(!rmdir(HITEM));
	newdir(HITEM);
	expect_data(HID, "0\n");
	CHECK(store(HID, "10001") == 5);
	CHECK(!close(fd));
	expect_data(HID, "10001\n");
	newdir(SITEM);
	CHECK(store(SITEM "/appid", "10001") == 5);
}

static void mount_backing(void)
{
	struct statfs fs;

	CHECK(!mount("/dev/ram1", "/sample", backing_fs, MS_NODEV, "user_xattr"));
	CHECK(!statfs("/sample", &fs));
	CHECK(fs.f_type == (!strcmp(backing_fs, "ext4") ? EXT4_SUPER_MAGIC : F2FS_SUPER_MAGIC));
}

/* Linux 5.10 tmpfs lacks user.* xattrs. Use a fresh guest RAM disk instead. */
static void load_disk(void)
{
	static char block[65536];
	struct stat st;
	ssize_t n;
	int fd, image;

	image = open("/disk", O_RDONLY);
	CHECK(image >= 0);
	fd = open("/dev/ram1", O_WRONLY | O_NOFOLLOW);
	CHECK(fd >= 0);
	CHECK(!fstat(fd, &st));
	CHECK(S_ISBLK(st.st_mode) && st.st_rdev == makedev(1, 1));
	while ((n = read(image, block, sizeof(block))) > 0)
		if (write(fd, block, n) != n)
			finish(__LINE__);
	CHECK(n == 0);
	CHECK(!close(image));
	CHECK(!close(fd));
}

static void prepare(void)
{
	umask(0);
	mkdir("/dev", 0755);
	CHECK(!mount("devtmpfs", "/dev", "devtmpfs", 0, NULL));
	newdir("/proc");
	CHECK(!mount("proc", "/proc", "proc", 0, NULL));
	newdir("/sys");
	CHECK(!mount("sysfs", "/sys", "sysfs", 0, NULL));
	newdir("/cfg");
	CHECK(!mount("configfs", "/cfg", "configfs", 0, NULL));
	newdir("/sample");
	load_disk();
	mount_backing();
	newdir(BACK);
	newdir("/sample/other");
	newdir("/sample/cloud");
	newdir(VOL);
	newdir(SECOND);
	newdir(DISK);
	newdir("/devices");
	newdir("/combined");
	newdir("/testcloud");
	newdir("/testcloud/files");
	newdir("/testcloud/files/Docs");
	newdir("/examplecache");
	newdir("/examplecache/first");
	newdir("/examplecache/second");
	newdir("/examplecache/cloud");
	newdir("/shared");
	newdir("/shareroot");
	newdir("/shareroot/example.app");
	newdir("/shareroot/example.app/r");
	newdir("/export");
	newdir(BACK "/files");
	newdir(BACK "/files/Docs");
	newdir(BACK "/original");
}

/* Same unsigned path folding as MountArgument::GetCtrlPath in OHOS 4.1. */
static void check_control(const char *dst, int present)
{
	unsigned long long hash = 0;
	struct stat st;
	char path[64];

	while (*dst)
		hash = hash * 31 + *dst++;
	snprintf(path, sizeof(path), "/sys/fs/hmdfs/%llu/cmd", hash);
	if (present) {
		CHECK(!stat(path, &st));
		CHECK(S_ISREG(st.st_mode));
	} else {
		CHECK(stat(path, &st) < 0 && errno == ENOENT);
	}
}

static void bad_mounts(void)
{
	static const char * const invalid[] = {
		BIND ",userid=2" CACHE, BIND CACHE, "user_id=2" CACHE,
		BIND ",user_id=2,user_id=3" CACHE, BIND ",user_id=-1" CACHE,
		BIND ",user_id=2,unknown" CACHE, BIND ",user_id=2," BIND CACHE,
		BIND ",user_id=2,ra_pages=invalid" CACHE,
	};
	unsigned int i;

	for (i = 0; i < sizeof(invalid) / sizeof(*invalid); i++) {
		CHECK(mount(BACK, VOL, "hmdfs", MS_NODEV, invalid[i]) < 0 && errno == EINVAL);
		check_control(VOL, 0);
	}
	CHECK(mount(BACK, VOL, "hmdfs", MS_NODEV, BIND ",user_id=10737" CACHE) < 0 &&
	      errno == ERANGE);
	check_control(VOL, 0);
	/* Missing cache fails before registration, missing source after it. */
	CHECK(mount(BACK, VOL, "hmdfs", MS_NODEV, BIND ",user_id=2" CACHE "/missing") < 0 &&
	      errno == ENOENT);
	check_control(VOL, 0);
	CHECK(mount("/sample/missing", VOL, "hmdfs", MS_NODEV,
		    BIND ",user_id=2" CACHE "/first") < 0 && errno == ENOENT);
	check_control(VOL, 0);
}

static void check_files(unsigned int uid, unsigned int other)
{
	struct stat st;
	int fd;

	/* Existing lower owners are not rewritten by the appid mapping. */
	CHECK(!stat(LOCAL "/original", &st));
	CHECK(st.st_uid == 0);
	newdir(LOCAL "/data");
	newdir(LOCAL PKG);
	CHECK(!stat(LOCAL PKG, &st));
	CHECK(st.st_uid == uid);
	fd = open(LOCAL PKG "/item", O_CREAT | O_WRONLY, 0600);
	CHECK(fd >= 0);
	CHECK(write(fd, "abc", 3) == 3);
	CHECK(!close(fd));
	CHECK(!stat(LOCAL PKG "/item", &st));
	CHECK(st.st_uid == uid);
	switch_user(uid);
	expect_data(LOCAL PKG "/item", "abc");
	switch_user(uid + 1);
	CHECK(open(LOCAL PKG "/item", O_RDONLY) < 0 && errno == EACCES);
	switch_user(other);
	CHECK(open(LOCAL PKG "/item", O_RDONLY) < 0 && errno == EACCES);
	switch_user(0);
}

static void mount_view(const char *src, const char *dst, const char *account,
		       const char *cache, const char *flags)
{
	char options[256];
	struct statfs fs;
	int n;

	n = snprintf(options, sizeof(options), "local_dst=%s,%s,ra_pages=512" CACHE "/%s/,%s",
		     dst, account, cache, flags);
	CHECK(n > 0 && (size_t)n < sizeof(options));
	CHECK(!mount(src, dst, "hmdfs", MS_NODEV, options));
	CHECK(!statfs(dst, &fs));
	CHECK(fs.f_type == HMAGIC);
	check_control(dst, 1);
}

static void cycle(const char *account, unsigned int uid, unsigned int other)
{
	struct statfs fs;
	struct stat st, bound;
	unsigned short perm;

	mount_view(BACK, VOL, account, "first", "cloud_dir=/testcloud,merge");
	/* A second mount with the same local_dst must not remove the first. */
	CHECK(mount("/sample/other", SECOND, "hmdfs", MS_NODEV,
		    BIND ",user_id=0" CACHE "/second") < 0 && errno == EEXIST);
	check_control(VOL, 1);
	check_control(SECOND, 0);
	CHECK(!stat(VOL "/merge_view", &st));
	CHECK(!mount(VOL "/device_view", "/devices", NULL, MS_BIND, NULL));
	CHECK(!mount(VOL "/cloud_merge_view", "/combined", NULL, MS_BIND, NULL));
	CHECK(!mount(LOCAL "/files/Docs", "/combined/files/Docs", NULL, MS_BIND, NULL));
	CHECK(!stat(LOCAL "/files/Docs", &st));
	CHECK(!stat("/combined/files/Docs", &bound));
	CHECK(st.st_dev == bound.st_dev && st.st_ino == bound.st_ino);
	mount_view("/sample/other", SECOND, account, "second", "cloud_dir=/testcloud,merge");
	CHECK(!stat(SECOND "/merge_view", &st));
	mount_view("/sample/cloud", DISK, account, "cloud", "cloud_disk");
	CHECK(stat(DISK "/merge_view", &st) < 0 && errno == ENOENT);
	CHECK(!mount("/shareroot", "/shared", "sharefs", MS_NODEV, account));
	CHECK(!statfs("/shared", &fs));
	CHECK(fs.f_type == 0x20230212);
	CHECK(!mount("/shared/example.app", "/export", NULL, MS_BIND, NULL));
	CHECK(!stat("/export/r", &st));
	CHECK(st.st_uid == uid);
	check_files(uid, other);
	CHECK(!umount("/export"));
	CHECK(!umount("/shared"));
	CHECK(!umount(DISK));
	check_control(DISK, 0);
	CHECK(!umount(SECOND));
	check_control(SECOND, 0);
	CHECK(!umount("/combined/files/Docs"));
	CHECK(!umount("/combined"));
	CHECK(!umount("/devices"));
	CHECK(!umount(VOL));
	check_control(VOL, 0);

	/* Read back from the backing filesystem, not cached HMDFS inodes. */
	CHECK(!umount("/sample"));
	mount_backing();
	CHECK(!stat(BACK PKG, &st));
	CHECK(st.st_uid == uid);
	CHECK(!stat(BACK PKG "/item", &st));
	CHECK(st.st_uid == uid);
	expect_data(BACK PKG "/item", "abc");
	/* AUTH_PKG | directory/file type | level, from authentication.h. */
	CHECK(getxattr(BACK PKG, "user.hmdfs.perm", &perm, sizeof(perm)) == sizeof(perm));
	CHECK(perm == 0x0153);
	CHECK(getxattr(BACK PKG "/item", "user.hmdfs.perm", &perm, sizeof(perm)) == sizeof(perm));
	CHECK(perm == 0x01b4);
	CHECK(!unlink(BACK PKG "/item"));
	CHECK(!rmdir(BACK PKG));
	CHECK(!rmdir(BACK "/data"));
}

int main(int argc, char **argv)
{
	if (getpid() != 1 || argc != 3 || strcmp(argv[1], "hmdfs-test") ||
	    (strcmp(argv[2], "ext4") && strcmp(argv[2], "f2fs")))
		return 2;
	backing_fs = argv[2];
	prepare();
	check_mapping();
	bad_mounts();
	cycle("user_id=0", 10001, 410001);
	cycle("user_id=2", 410001, 10001);
	CHECK(store(HID, "10002") == 5);
	CHECK(store(SITEM "/appid", "10002") == 5);
	cycle("user_id=2", 410002, 10002);
	CHECK(!rmdir(HITEM));
	CHECK(!rmdir(SITEM));
	CHECK(!umount("/sample"));
	CHECK(!umount("/cfg"));
	finish(0);
	return 0;
}

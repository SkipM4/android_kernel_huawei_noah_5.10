// SPDX-License-Identifier: GPL-2.0-only
/*
 *
 * Copyright (c) 1998-2022 Erez Zadok
 * Copyright (c) 2009	   Shrikar Archak
 * Copyright (c) 2003-2022 Stony Brook University
 * Copyright (c) 2003-2022 The Research Foundation of SUNY
 * Copyright (c) 2023 Huawei Device Co., Ltd.
 */

#include <linux/mm.h>
#include <linux/module.h>
#include <linux/namei.h>
#include <linux/statfs.h>
#include "sharefs.h"

struct sharefs_mount_priv {
	const char *dev_name;
	const char *raw_data;
};

static int sharefs_statfs(struct dentry *dentry, struct kstatfs *buf)
{
	int err = vfs_statfs(&sharefs_node(d_inode(dentry))->lower, buf);

	if (!err)
		buf->f_type = SHAREFS_SUPER_MAGIC;
	return err;
}

static void sharefs_evict_inode(struct inode *inode)
{
	struct sharefs_node *node = sharefs_node(inode);

	truncate_inode_pages_final(&inode->i_data);
	clear_inode(inode);
	if (node) {
		config_item_put(node->grant);
		path_put(&node->lower);
		kfree(node);
	}
}

static const struct super_operations sharefs_sops = {
	.statfs = sharefs_statfs,
	.evict_inode = sharefs_evict_inode,
};

static int sharefs_parse_options(const char *data, uid_t *base)
{
	char *opts, *cursor, *opt;
	unsigned int user = 0;
	int err = 0;

	opts = kstrdup(data, GFP_KERNEL);
	if (data && !opts)
		return -ENOMEM;
	cursor = opts;
	while ((opt = strsep(&cursor, ","))) {
		if (!*opt)
			continue;
		if (strncmp(opt, "user_id=", 8) || kstrtouint(opt + 8, 10, &user)) {
			err = -EINVAL;
			break;
		}
	}
	kfree(opts);
	if (err)
		return err;
	/* Reserve a whole app-ID range, excluding (uid_t)-1. */
	if (user >= UINT_MAX / SHAREFS_USER_RANGE)
		return -ERANGE;
	*base = user * SHAREFS_USER_RANGE;
	return 0;
}

static int sharefs_fill_super(struct super_block *sb, void *data, int silent)
{
	struct sharefs_mount_priv *priv = data;
	struct super_block *lower_sb;
	struct path lower;
	struct inode *inode;
	uid_t base;
	int err;

	err = sharefs_parse_options(priv->raw_data, &base);
	if (err)
		return err;
	err = kern_path(priv->dev_name, LOOKUP_FOLLOW | LOOKUP_DIRECTORY, &lower);
	if (err)
		return err;
	lower_sb = lower.dentry->d_sb;
	sb->s_stack_depth = lower_sb->s_stack_depth + 1;
	if (sb->s_stack_depth > FILESYSTEM_MAX_STACK_DEPTH) {
		path_put(&lower);
		return -EINVAL;
	}
	sb->s_maxbytes = lower_sb->s_maxbytes;
	sb->s_time_gran = lower_sb->s_time_gran;
	sb->s_magic = SHAREFS_SUPER_MAGIC;
	sb->s_op = &sharefs_sops;
	sb->s_iflags |= SB_I_NODEV;
	inode = sharefs_new_inode(sb, &lower);
	path_put(&lower);
	if (IS_ERR(inode))
		return PTR_ERR(inode);
	sharefs_node(inode)->user_base = base;
	sb->s_root = d_make_root(inode);
	if (!sb->s_root)
		return -ENOMEM;
	if (!silent)
		pr_info("sharefs: mounted\n");
	return 0;
}

static struct dentry *sharefs_mount(struct file_system_type *type, int flags,
				    const char *dev_name, void *data)
{
	struct sharefs_mount_priv priv = { dev_name, data };

	if (!dev_name || !*dev_name)
		return ERR_PTR(-EINVAL);
	return mount_nodev(type, flags, &priv, sharefs_fill_super);
}

static struct file_system_type sharefs_fs_type = {
	.owner = THIS_MODULE,
	.name = SHAREFS_NAME,
	.mount = sharefs_mount,
	.kill_sb = kill_anon_super,
};

static int __init init_sharefs_fs(void)
{
	int err = register_filesystem(&sharefs_fs_type);

	if (err)
		return err;
	err = sharefs_init_configfs();
	if (err)
		unregister_filesystem(&sharefs_fs_type);
	else
		pr_info("sharefs: configfs ready\n");
	return err;
}
fs_initcall(init_sharefs_fs);

MODULE_ALIAS_FS(SHAREFS_NAME);
MODULE_DESCRIPTION("OpenHarmony phone ShareFS");
MODULE_LICENSE("GPL");

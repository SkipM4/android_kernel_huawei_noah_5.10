/* SPDX-License-Identifier: GPL-2.0-only */
/*
 * Copyright (c) 1998-2022 Erez Zadok
 * Copyright (c) 2009	   Shrikar Archak
 * Copyright (c) 2003-2022 Stony Brook University
 * Copyright (c) 2003-2022 The Research Foundation of SUNY
 * Copyright (c) 2023 Huawei Device Co., Ltd.
 */

#ifndef _SHAREFS_H_
#define _SHAREFS_H_

#include <linux/configfs.h>
#include <linux/fs.h>
#include <linux/fs_stack.h>
#include <linux/slab.h>

#define SHAREFS_NAME "sharefs"
#define SHAREFS_SUPER_MAGIC 0x20230212
#define SHAREFS_USER_RANGE 200000U

enum sharefs_level {
	SHAREFS_ROOT,
	SHAREFS_BUNDLE,
	SHAREFS_READ,
	SHAREFS_READ_WRITE,
};

struct sharefs_node {
	struct path lower;
	enum sharefs_level level;
	uid_t user_base;
	struct config_item *grant;
	unsigned int appid;
};

static inline struct sharefs_node *sharefs_node(const struct inode *inode)
{
	return inode->i_private;
}

static inline struct file *sharefs_lower_file(const struct file *file)
{
	return file->private_data;
}

extern const struct file_operations sharefs_main_fops;
extern const struct file_operations sharefs_dir_fops;

struct inode *sharefs_new_inode(struct super_block *sb, const struct path *lower);
int __init sharefs_init_configfs(void);
void sharefs_get_grant(struct sharefs_node *node, const struct qstr *name);
bool sharefs_grant_valid(const struct sharefs_node *node);

#endif

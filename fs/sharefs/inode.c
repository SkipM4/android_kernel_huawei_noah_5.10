// SPDX-License-Identifier: GPL-2.0-only
/*
 *
 * Copyright (c) 1998-2022 Erez Zadok
 * Copyright (c) 2009	   Shrikar Archak
 * Copyright (c) 2003-2022 Stony Brook University
 * Copyright (c) 2003-2022 The Research Foundation of SUNY
 * Copyright (c) 2023 Huawei Device Co., Ltd.
 */
/*
 *
 * Copyright (c) 2023 Huawei Device Co., Ltd.
 */

#include <linux/mount.h>
#include <linux/namei.h>
#include <linux/security.h>
#include <linux/xattr.h>
#include "sharefs.h"

static const char *sharefs_get_link(struct dentry *dentry, struct inode *inode,
				   struct delayed_call *done)
{
	DEFINE_DELAYED_CALL(lower_done);
	struct dentry *lower_dentry;
	char *buf;
	const char *lower_link;

	if (!dentry)
		return ERR_PTR(-ECHILD);

	lower_dentry = sharefs_node(inode)->lower.dentry;

	/*
	 * get link from lower file system, but use a separate
	 * delayed_call callback.
	 */
	lower_link = vfs_get_link(lower_dentry, &lower_done);
	if (IS_ERR(lower_link))
		return lower_link;

	/*
	 * we can't pass lower link up: have to make private copy and
	 * pass that.
	 */
	buf = kstrdup(lower_link, GFP_KERNEL);
	do_delayed_call(&lower_done);
	if (!buf)
		return ERR_PTR(-ENOMEM);

	fsstack_copy_attr_atime(d_inode(dentry), d_inode(lower_dentry));

	set_delayed_call(done, kfree_link, buf);
	return buf;
}

static int sharefs_getattr(const struct path *path, struct kstat *stat,
			   u32 request_mask, unsigned int flags)
{
	struct inode *inode = d_inode(path->dentry);
	int err;

	err = vfs_getattr(&sharefs_node(inode)->lower, stat, request_mask, flags);
	if (err)
		return err;
	stat->uid = inode->i_uid;
	stat->gid = inode->i_gid;
	stat->mode = inode->i_mode;
	stat->dev = 0;
	stat->rdev = 0;
	return 0;
}

static ssize_t sharefs_listxattr(struct dentry *dentry, char *buf, size_t size)
{
	struct sharefs_node *node = sharefs_node(d_inode(dentry));

	return vfs_listxattr(node->lower.dentry, buf, size);
}

static int sharefs_setattr(struct dentry *dentry, struct iattr *attr)
{
	struct inode *inode = d_inode(dentry);
	struct sharefs_node *node = sharefs_node(inode);
	struct inode *lower = d_inode(node->lower.dentry);
	struct iattr ia = *attr;
	int err;

	/* The owner and mode are derived from the share, not lower metadata. */
	if (node->level != SHAREFS_READ_WRITE || !S_ISREG(inode->i_mode))
		return -EACCES;
	if (ia.ia_valid & (ATTR_MODE | ATTR_UID | ATTR_GID))
		return -EPERM;
	err = setattr_prepare(dentry, attr);
	if (err)
		return err;
	if (ia.ia_valid & ATTR_FILE)
		ia.ia_file = sharefs_lower_file(ia.ia_file);
	if (ia.ia_valid & ATTR_SIZE) {
		/* Use the lower VFS checks and privilege removal, not the view's mode. */
		if (!(ia.ia_valid & ATTR_FILE) || !(ia.ia_file->f_mode & FMODE_WRITE)) {
			err = vfs_truncate(&node->lower, ia.ia_size);
		} else {
			err = security_path_truncate(&node->lower);
			if (!err)
				err = do_truncate(node->lower.dentry, ia.ia_size,
						  ia.ia_valid & (ATTR_MTIME | ATTR_CTIME | ATTR_OPEN),
						  ia.ia_file);
		}
	} else {
		err = mnt_want_write(node->lower.mnt);
		if (err)
			return err;
		inode_lock(lower);
		err = notify_change(node->lower.dentry, &ia, NULL);
		inode_unlock(lower);
		mnt_drop_write(node->lower.mnt);
	}
	if (!err) {
		fsstack_copy_inode_size(inode, lower);
		fsstack_copy_attr_times(inode, lower);
	}
	return err;
}

static int sharefs_derive_access(struct inode *dir, const struct qstr *name,
				 struct inode *inode)
{
	struct sharefs_node *parent = sharefs_node(dir);
	struct sharefs_node *node = sharefs_node(inode);
	uid_t uid;
	umode_t mode = 0550;

	inode->i_uid = dir->i_uid;
	inode->i_gid = dir->i_gid;
	if (parent->grant) {
		node->grant = config_item_get(parent->grant);
		node->appid = parent->appid;
	}
	switch (parent->level) {
	case SHAREFS_ROOT:
		if (!S_ISDIR(inode->i_mode))
			return -ENOENT;
		sharefs_get_grant(node, name);
		uid = node->appid ? parent->user_base + node->appid : 0;
		inode->i_uid = KUIDT_INIT(uid);
		inode->i_gid = KGIDT_INIT(uid);
		node->level = SHAREFS_BUNDLE;
		break;
	case SHAREFS_BUNDLE:
		if (!S_ISDIR(inode->i_mode))
			return -ENOENT;
		if (!strcmp(name->name, "r"))
			node->level = SHAREFS_READ;
		else if (!strcmp(name->name, "rw"))
			node->level = SHAREFS_READ_WRITE;
		else
			return -ENOENT;
		break;
	case SHAREFS_READ:
	case SHAREFS_READ_WRITE:
		node->level = parent->level;
		if (!S_ISDIR(inode->i_mode))
			mode = node->level == SHAREFS_READ ? 0440 : 0660;
		break;
	}
	inode->i_mode = (inode->i_mode & S_IFMT) | mode;
	return 0;
}

/* A configfs update or a lower rename may change the next lookup. */
static int sharefs_revalidate(struct dentry *dentry, unsigned int flags)
{
	return flags & LOOKUP_RCU ? -ECHILD : 0;
}

static const struct dentry_operations sharefs_dops = {
	.d_revalidate = sharefs_revalidate,
	.d_delete = always_delete_dentry,
};

static struct dentry *sharefs_lookup(struct inode *dir, struct dentry *dentry,
				     unsigned int flags)
{
	struct path lower = sharefs_node(dir)->lower;
	const struct qstr *name = &dentry->d_name;
	struct inode *inode;
	int err;

	d_set_d_op(dentry, &sharefs_dops);
	lower.dentry = lookup_positive_unlocked(name->name, lower.dentry, name->len);
	if (IS_ERR(lower.dentry)) {
		if (PTR_ERR(lower.dentry) != -ENOENT)
			return lower.dentry;
		d_add(dentry, NULL);
		return NULL;
	}
	inode = sharefs_new_inode(dir->i_sb, &lower);
	dput(lower.dentry);
	if (IS_ERR(inode))
		return ERR_CAST(inode);
	err = sharefs_derive_access(dir, name, inode);
	if (err) {
		iput(inode);
		return ERR_PTR(err);
	}
	d_add(dentry, inode);
	return NULL;
}

static int sharefs_permission(struct inode *inode, int mask)
{
	/* A held directory fd can outlive its configfs mapping. */
	if (!sharefs_grant_valid(sharefs_node(inode)))
		return -EACCES;
	return generic_permission(inode, mask);
}

static const struct inode_operations sharefs_dir_iops = {
	.lookup = sharefs_lookup,
	.permission = sharefs_permission,
	.getattr = sharefs_getattr,
	.listxattr = sharefs_listxattr,
};

static const struct inode_operations sharefs_main_iops = {
	.permission = sharefs_permission,
	.getattr = sharefs_getattr,
	.setattr = sharefs_setattr,
	.listxattr = sharefs_listxattr,
};

static const struct inode_operations sharefs_symlink_iops = {
	.permission = sharefs_permission,
	.get_link = sharefs_get_link,
	.getattr = sharefs_getattr,
	.listxattr = sharefs_listxattr,
};

struct inode *sharefs_new_inode(struct super_block *sb, const struct path *lower)
{
	struct inode *real = d_inode(lower->dentry);
	struct sharefs_node *node;
	struct inode *inode;

	if (!S_ISREG(real->i_mode) && !S_ISDIR(real->i_mode) && !S_ISLNK(real->i_mode))
		return ERR_PTR(-EACCES);
	/* A lower hard link may be shared under different owners or modes. */
	inode = new_inode(sb);
	if (!inode)
		return ERR_PTR(-ENOMEM);
	node = kzalloc(sizeof(*node), GFP_KERNEL);
	if (!node) {
		iput(inode);
		return ERR_PTR(-ENOMEM);
	}
	node->lower = *lower;
	path_get(&node->lower);
	inode->i_private = node;
	inode->i_ino = real->i_ino;
	fsstack_copy_attr_all(inode, real);
	/* The lower filesystem handles its own encryption and verity state. */
	inode->i_flags &= S_SYNC | S_DIRSYNC | S_APPEND | S_IMMUTABLE | S_NOATIME;
	fsstack_copy_inode_size(inode, real);
	if (S_ISDIR(real->i_mode)) {
		inode->i_op = &sharefs_dir_iops;
		inode->i_fop = &sharefs_dir_fops;
	} else if (S_ISLNK(real->i_mode)) {
		inode->i_op = &sharefs_symlink_iops;
	} else {
		inode->i_op = &sharefs_main_iops;
		inode->i_fop = &sharefs_main_fops;
	}
	return inode;
}

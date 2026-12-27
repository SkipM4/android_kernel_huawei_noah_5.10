// SPDX-License-Identifier: GPL-2.0-only
/*
 *
 * Copyright (c) 1998-2022 Erez Zadok
 * Copyright (c) 2009	   Shrikar Archak
 * Copyright (c) 2003-2022 Stony Brook University
 * Copyright (c) 2003-2022 The Research Foundation of SUNY
 * Copyright (c) 2023 Huawei Device Co., Ltd.
 */

#include <linux/cred.h>
#include <linux/file.h>
#include <linux/mm.h>
#include "sharefs.h"

static rwf_t sharefs_rw_flags(const struct kiocb *iocb)
{
	return (__force rwf_t)(iocb->ki_flags & (IOCB_DSYNC | IOCB_HIPRI |
						IOCB_NOWAIT | IOCB_SYNC | IOCB_APPEND));
}

static int sharefs_readdir(struct file *file, struct dir_context *ctx)
{
	struct file *lower_file = sharefs_lower_file(file);
	int err = iterate_dir(lower_file, ctx);

	file->f_pos = lower_file->f_pos;
	if (err >= 0)
		fsstack_copy_attr_atime(file_inode(file), file_inode(lower_file));
	return err;
}

static int sharefs_open(struct inode *inode, struct file *file)
{
	struct sharefs_node *node = sharefs_node(inode);
	struct file *lower;
	int err;

	if ((file->f_mode & FMODE_WRITE) && node->level != SHAREFS_READ_WRITE)
		return -EACCES;
	err = inode_permission(d_inode(node->lower.dentry), MAY_OPEN | ACC_MODE(file->f_flags));
	if (err)
		return err;
	lower = dentry_open(&node->lower, file->f_flags, current_cred());
	if (IS_ERR(lower))
		return PTR_ERR(lower);
	file->private_data = lower;
	fsstack_copy_attr_times(inode, file_inode(lower));
	fsstack_copy_inode_size(inode, file_inode(lower));
	return 0;
}

static int sharefs_release(struct inode *inode, struct file *file)
{
	fput(sharefs_lower_file(file));
	return 0;
}

static int sharefs_flush(struct file *file, fl_owner_t id)
{
	struct file *lower = sharefs_lower_file(file);

	return lower->f_op->flush ? lower->f_op->flush(lower, id) : 0;
}

static int sharefs_fsync(struct file *file, loff_t start, loff_t end, int datasync)
{
	return vfs_fsync_range(sharefs_lower_file(file), start, end, datasync);
}

static int sharefs_fasync(int fd, struct file *file, int flag)
{
	struct file *lower = sharefs_lower_file(file);

	return lower->f_op->fasync ? lower->f_op->fasync(fd, lower, flag) : 0;
}

static loff_t sharefs_llseek(struct file *file, loff_t offset, int whence)
{
	struct file *lower = sharefs_lower_file(file);
	loff_t pos;

	lower->f_pos = file->f_pos;
	pos = vfs_llseek(lower, offset, whence);
	if (pos >= 0)
		file->f_pos = pos;
	return pos;
}

static ssize_t sharefs_read_iter(struct kiocb *iocb, struct iov_iter *iter)
{
	struct file *lower = sharefs_lower_file(iocb->ki_filp);
	rwf_t flags = sharefs_rw_flags(iocb);
	ssize_t ret;

	ret = vfs_iter_read(lower, iter, &iocb->ki_pos, flags);
	if (ret >= 0)
		fsstack_copy_attr_atime(file_inode(iocb->ki_filp), file_inode(lower));
	return ret;
}

static ssize_t sharefs_write_iter(struct kiocb *iocb, struct iov_iter *iter)
{
	struct inode *inode = file_inode(iocb->ki_filp);
	struct file *lower = sharefs_lower_file(iocb->ki_filp);
	rwf_t flags = sharefs_rw_flags(iocb);
	ssize_t ret;

	file_start_write(lower);
	ret = vfs_iter_write(lower, iter, &iocb->ki_pos, flags);
	file_end_write(lower);
	if (ret >= 0) {
		fsstack_copy_inode_size(inode, file_inode(lower));
		fsstack_copy_attr_times(inode, file_inode(lower));
	}
	return ret;
}

static int sharefs_mmap(struct file *file, struct vm_area_struct *vma)
{
	struct file *lower = sharefs_lower_file(file);
	int err;

	if (!lower->f_op->mmap)
		return -ENODEV;
	if (WARN_ON(file != vma->vm_file))
		return -EIO;
	vma->vm_file = get_file(lower);
	err = call_mmap(lower, vma);
	if (err) {
		vma->vm_file = file;
		fput(lower);
	} else {
		file_accessed(file);
		fput(file);
	}
	return err;
}

const struct file_operations sharefs_main_fops = {
	.llseek = sharefs_llseek,
	.open = sharefs_open,
	.release = sharefs_release,
	.flush = sharefs_flush,
	.fsync = sharefs_fsync,
	.fasync = sharefs_fasync,
	.read_iter = sharefs_read_iter,
	.write_iter = sharefs_write_iter,
	.mmap = sharefs_mmap,
};

const struct file_operations sharefs_dir_fops = {
	.llseek = sharefs_llseek,
	.open = sharefs_open,
	.release = sharefs_release,
	.flush = sharefs_flush,
	.fsync = sharefs_fsync,
	.fasync = sharefs_fasync,
	.read = generic_read_dir,
	.iterate = sharefs_readdir,
};

// SPDX-License-Identifier: GPL-2.0
/*
 * Isolated 4.1 HMDFS adapter. Same configfs ownership model as fs/sharefs.
 * Copyright (c) 2020-2021, 2023 Huawei Device Co., Ltd.
 */
#include <linux/configfs.h>
#include <linux/ctype.h>
#include <linux/hashtable.h>
#include <linux/module.h>
#include <linux/slab.h>
#include "authentication.h"

struct bundle {
	struct config_item item;
	struct hlist_node node;
	kuid_t creator;
	unsigned int appid;
};

static DEFINE_HASHTABLE(bundles, 6);
static DEFINE_MUTEX(bundle_lock);
static struct configfs_subsystem subsystem;

static unsigned int bundle_hash(const char *name)
{
	unsigned long hash = init_name_hash(NULL);

	while (*name)
		hash = partial_name_hash(tolower(*name++), hash);
	return end_name_hash(hash);
}

static struct bundle *lookup_bundle(const char *name, unsigned int hash)
{
	struct bundle *b;

	lockdep_assert_held(&bundle_lock);
	hash_for_each_possible(bundles, b, node, hash)
		if (!strcasecmp(config_item_name(&b->item), name))
			return b;
	return NULL;
}

int get_bid(const char *name)
{
	struct bundle *b;
	unsigned int id;

	mutex_lock(&bundle_lock);
	b = lookup_bundle(name, bundle_hash(name));
	id = b ? READ_ONCE(b->appid) : 0;
	mutex_unlock(&bundle_lock);
	return id;
}

static ssize_t hmdfs_appid_show(struct config_item *item, char *page)
{
	struct bundle *b = container_of(item, struct bundle, item);

	return scnprintf(page, PAGE_SIZE, "%u\n", READ_ONCE(b->appid));
}

static ssize_t hmdfs_appid_store(struct config_item *item, const char *page,
				  size_t count)
{
	struct bundle *b = container_of(item, struct bundle, item);
	unsigned int id;
	int err;

	/* The configfs attribute belongs to root, not the service creating it. */
	if (!uid_eq(current_fsuid(), b->creator) && !capable(CAP_DAC_OVERRIDE))
		return -EACCES;
	if (memchr(page, '\0', count))
		return -EINVAL;
	err = kstrtouint(page, 10, &id);
	if (err)
		return err;
	if (id >= BASE_USER_RANGE)
		return -ERANGE;
	WRITE_ONCE(b->appid, id);
	return count;
}

static struct configfs_attribute appid = {
	.ca_name = "appid",
	.ca_mode = 0666,
	.ca_owner = THIS_MODULE,
	.show = hmdfs_appid_show,
	.store = hmdfs_appid_store,
};

static struct configfs_attribute *attrs[] = { &appid, NULL };

static void release_bundle(struct config_item *item)
{
	kfree(container_of(item, struct bundle, item));
}

static struct configfs_item_operations item_ops = { .release = release_bundle };
static const struct config_item_type item_type = {
	.ct_item_ops = &item_ops,
	.ct_attrs = attrs,
	.ct_owner = THIS_MODULE,
};

static struct config_item *make_bundle(struct config_group *group, const char *name)
{
	unsigned int hash = bundle_hash(name);
	struct bundle *b = kzalloc(sizeof(*b), GFP_KERNEL);

	if (!b)
		return ERR_PTR(-ENOMEM);
	b->creator = current_fsuid();
	config_item_init_type_name(&b->item, name, &item_type);
	if (!config_item_name(&b->item)) {
		config_item_put(&b->item);
		return ERR_PTR(-ENOMEM);
	}
	mutex_lock(&bundle_lock);
	if (lookup_bundle(name, hash)) {
		mutex_unlock(&bundle_lock);
		config_item_put(&b->item);
		return ERR_PTR(-EEXIST);
	}
	hash_add(bundles, &b->node, hash);
	mutex_unlock(&bundle_lock);
	return &b->item;
}

static void drop_bundle(struct config_group *group, struct config_item *item)
{
	struct bundle *b = container_of(item, struct bundle, item);

	/* An open attribute fd may keep the old item alive after rmdir. */
	mutex_lock(&bundle_lock);
	hash_del(&b->node);
	mutex_unlock(&bundle_lock);
	config_item_put(item);
}

static struct configfs_group_operations group_ops = {
	.make_item = make_bundle,
	.drop_item = drop_bundle,
};

static const struct config_item_type group_type = {
	.ct_group_ops = &group_ops,
	.ct_owner = THIS_MODULE,
};

int __init hmdfs_init_configfs(void)
{
	config_group_init_type_name(&subsystem.su_group, "hmdfs", &group_type);
	mutex_init(&subsystem.su_mutex);
	return configfs_register_subsystem(&subsystem);
}

void hmdfs_exit_configfs(void)
{
	configfs_unregister_subsystem(&subsystem);
}

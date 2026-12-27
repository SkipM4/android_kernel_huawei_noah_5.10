// SPDX-License-Identifier: GPL-2.0
/*
 *
 * Copyright (c) 2023 Huawei Device Co., Ltd.
 */

#include <linux/configfs.h>
#include <linux/cred.h>
#include <linux/ctype.h>
#include <linux/hashtable.h>
#include <linux/module.h>
#include "sharefs.h"

struct sharefs_bundle {
	struct config_item item;
	struct hlist_node node;
	kuid_t creator;
	unsigned int appid;
};

static DEFINE_HASHTABLE(bundles, 6);
static DEFINE_MUTEX(bundle_lock);

static unsigned int sharefs_hash(const char *name)
{
	unsigned long hash = init_name_hash(NULL);

	while (*name)
		hash = partial_name_hash(tolower(*name++), hash);
	return end_name_hash(hash);
}

static struct sharefs_bundle *find_bundle(const char *name, unsigned int hash)
{
	struct sharefs_bundle *bundle;

	lockdep_assert_held(&bundle_lock);
	hash_for_each_possible(bundles, bundle, node, hash)
		if (!strcasecmp(config_item_name(&bundle->item), name))
			return bundle;
	return NULL;
}

void sharefs_get_grant(struct sharefs_node *node, const struct qstr *name)
{
	struct sharefs_bundle *bundle;

	mutex_lock(&bundle_lock);
	bundle = find_bundle(name->name, sharefs_hash(name->name));
	if (bundle) {
		node->appid = READ_ONCE(bundle->appid);
		if (node->appid)
			node->grant = config_item_get(&bundle->item);
	}
	mutex_unlock(&bundle_lock);
}

bool sharefs_grant_valid(const struct sharefs_node *node)
{
	struct sharefs_bundle *bundle;

	if (!node->grant)
		return true;
	bundle = container_of(node->grant, struct sharefs_bundle, item);
	return node->appid == READ_ONCE(bundle->appid);
}

static ssize_t sharefs_appid_show(struct config_item *item, char *page)
{
	struct sharefs_bundle *bundle = container_of(item, struct sharefs_bundle, item);

	return scnprintf(page, PAGE_SIZE, "%u\n", READ_ONCE(bundle->appid));
}

static ssize_t sharefs_appid_store(struct config_item *item, const char *page,
				    size_t count)
{
	struct sharefs_bundle *bundle = container_of(item, struct sharefs_bundle, item);
	unsigned int appid;
	int err;

	/* Configfs attributes are root-owned, even for a service-created item. */
	if (!uid_eq(current_fsuid(), bundle->creator) && !capable(CAP_DAC_OVERRIDE))
		return -EACCES;
	if (memchr(page, '\0', count))
		return -EINVAL;
	err = kstrtouint(page, 10, &appid);
	if (err)
		return err;
	if (appid >= SHAREFS_USER_RANGE)
		return -ERANGE;
	WRITE_ONCE(bundle->appid, appid);
	pr_info_once("sharefs: first appid stored\n");
	return count;
}

static struct configfs_attribute sharefs_appid_attr = {
	.ca_name = "appid",
	.ca_mode = 0666,
	.ca_owner = THIS_MODULE,
	.show = sharefs_appid_show,
	.store = sharefs_appid_store,
};

static struct configfs_attribute *sharefs_attrs[] = {
	&sharefs_appid_attr,
	NULL,
};

static void sharefs_release(struct config_item *item)
{
	kfree(container_of(item, struct sharefs_bundle, item));
}

static struct configfs_item_operations sharefs_item_ops = {
	.release = sharefs_release,
};

static const struct config_item_type sharefs_item_type = {
	.ct_item_ops = &sharefs_item_ops,
	.ct_attrs = sharefs_attrs,
	.ct_owner = THIS_MODULE,
};

static struct config_item *sharefs_make_item(struct config_group *group,
					      const char *name)
{
	struct sharefs_bundle *bundle;
	unsigned int hash = sharefs_hash(name);

	bundle = kzalloc(sizeof(*bundle), GFP_KERNEL);
	if (!bundle)
		return ERR_PTR(-ENOMEM);
	bundle->creator = current_fsuid();
	config_item_init_type_name(&bundle->item, name, &sharefs_item_type);
	if (!config_item_name(&bundle->item)) {
		config_item_put(&bundle->item);
		return ERR_PTR(-ENOMEM);
	}
	mutex_lock(&bundle_lock);
	if (find_bundle(name, hash)) {
		mutex_unlock(&bundle_lock);
		config_item_put(&bundle->item);
		return ERR_PTR(-EEXIST);
	}
	hash_add(bundles, &bundle->node, hash);
	mutex_unlock(&bundle_lock);
	return &bundle->item;
}

static void sharefs_drop_item(struct config_group *group, struct config_item *item)
{
	struct sharefs_bundle *bundle = container_of(item, struct sharefs_bundle, item);

	/* Unpublish before configfs can release the item's name. */
	mutex_lock(&bundle_lock);
	hash_del(&bundle->node);
	WRITE_ONCE(bundle->appid, 0);
	mutex_unlock(&bundle_lock);
	config_item_put(item);
}

static struct configfs_group_operations sharefs_group_ops = {
	.make_item = sharefs_make_item,
	.drop_item = sharefs_drop_item,
};

static const struct config_item_type sharefs_group_type = {
	.ct_group_ops = &sharefs_group_ops,
	.ct_owner = THIS_MODULE,
};

static struct configfs_subsystem sharefs_subsystem;

int __init sharefs_init_configfs(void)
{
	struct configfs_subsystem *subsys = &sharefs_subsystem;

	config_group_init_type_name(&subsys->su_group, SHAREFS_NAME,
				    &sharefs_group_type);
	mutex_init(&subsys->su_mutex);
	return configfs_register_subsystem(subsys);
}

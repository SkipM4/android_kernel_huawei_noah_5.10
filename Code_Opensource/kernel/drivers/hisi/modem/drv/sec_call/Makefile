
-include $(srctree)/drivers/hisi/modem/config/product/$(OBB_PRODUCT_NAME)/$(OBB_MODEM_CUST_CONFIG_DIR)/config/balong_product_config.mk

obj-$(CONFIG_SEC_CALL) += sec_call.o
ifeq ($(strip $(CFG_CONFIG_TRUSTZONE_HM)),YES)
ccflags-y += -I$(srctree)/drivers/hisi/tzdriver_hm
else
ccflags-y += -I$(srctree)/drivers/hisi/tzdriver \
                -I$(srctree)/drivers/tzdriver

endif

subdir-ccflags-y := -Werror

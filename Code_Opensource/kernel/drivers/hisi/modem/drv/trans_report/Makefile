# balong trans report module
subdir-ccflags-y := -Werror

ccflags-y += -I$(srctree)/drivers/hisi/modem/drv/hds

obj-y += trans_report_pkt.o trans_report_cnt.o

obj-$(CONFIG_BALONG_WETH) += trans_report_rc.o

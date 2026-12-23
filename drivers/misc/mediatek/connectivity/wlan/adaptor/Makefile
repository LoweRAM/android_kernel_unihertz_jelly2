# SPDX-License-Identifier: GPL-2.0
# In-tree open-source wmt_chrdev_wifi.ko (MediaTek wlan/adaptor)

MODULE_NAME := wmt_chrdev_wifi

ccflags-y += \
    -I$(srctree)/drivers/misc/mediatek/include/mt-plat \
    -I$(srctree)/$(src)/include

ifeq ($(CONFIG_MTK_CONN_LTE_IDC_SUPPORT),y)
    ccflags-y += -DWMT_IDC_SUPPORT=1
else
    ccflags-y += -DWMT_IDC_SUPPORT=0
endif

ccflags-y += -DCFG_ANDORID_CONNINFRA_SUPPORT=0
ccflags-y += -DCFG_ANDORID_CONNINFRA_COREDUMP_SUPPORT=0
ccflags-y += -DMTK_WCN_WMT_STP_EXP_SYMBOL_ABSTRACT
ccflags-y += -DCREATE_NODE_DYNAMIC=1

obj-m += $(MODULE_NAME).o
$(MODULE_NAME)-objs += wmt_cdev_wifi.o

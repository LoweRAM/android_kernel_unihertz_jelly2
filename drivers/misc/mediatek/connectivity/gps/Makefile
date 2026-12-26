# SPDX-License-Identifier: GPL-2.0
# In-tree open-source gps_drv.ko (MediaTek connectivity/gps)

MTK_PLATFORM := $(subst ",,$(CONFIG_MTK_PLATFORM))
MODULE_NAME := gps_drv

ccflags-y += \
    -DMTK_WCN_WMT_STP_EXP_SYMBOL_ABSTRACT \
    -I$(srctree)/drivers/misc/mediatek/include \
    -I$(srctree)/drivers/misc/mediatek/include/mt-plat \
    -I$(srctree)/drivers/misc/mediatek/include/mt-plat/$(MTK_PLATFORM)/include \
    -I$(srctree)/drivers/misc/mediatek/connectivity/common \
    -I$(if $(KBUILD_EXTMOD),$(src),$(srctree)/$(src))/include

ifneq ($(filter "CONSYS_%",$(CONFIG_MTK_COMBO_CHIP)),)
    ccflags-y += -DSOC_CO_CLOCK_FLAG=1 -DWMT_CREATE_NODE_DYNAMIC=1 -DREMOVE_MK_NODE=0
else
    ccflags-y += -DSOC_CO_CLOCK_FLAG=0 -DWMT_CREATE_NODE_DYNAMIC=0 -DREMOVE_MK_NODE=1
endif

ifeq ($(CONFIG_ARM64),y)
    ccflags-y += -DCONFIG_MTK_WCN_ARM64
endif

obj-m += $(MODULE_NAME).o
$(MODULE_NAME)-objs += stp_chrdev_gps.o

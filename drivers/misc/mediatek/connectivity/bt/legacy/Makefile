# SPDX-License-Identifier: GPL-2.0
# In-tree open-source bt_drv.ko (MediaTek connectivity/bt legacy)

MTK_PLATFORM := $(subst ",,$(CONFIG_MTK_PLATFORM))
MODULE_NAME := bt_drv

ccflags-y += \
    -DMTK_WCN_WMT_STP_EXP_SYMBOL_ABSTRACT \
    -DPM_QOS_CONTROL=0 \
    -DCREATE_NODE_DYNAMIC=1 \
    -I$(srctree)/drivers/misc/mediatek/include \
    -I$(srctree)/drivers/misc/mediatek/include/mt-plat \
    -I$(srctree)/drivers/misc/mediatek/include/mt-plat/$(MTK_PLATFORM)/include \
    -I$(if $(KBUILD_EXTMOD),$(src),$(srctree)/$(src))/include

ifeq ($(CONFIG_MTK_CONN_LTE_IDC_SUPPORT),y)
    ccflags-y += -DWMT_IDC_SUPPORT=1
else
    ccflags-y += -DWMT_IDC_SUPPORT=0
endif

obj-m += $(MODULE_NAME).o
$(MODULE_NAME)-objs += stp_chrdev_bt.o dbg_bt.o

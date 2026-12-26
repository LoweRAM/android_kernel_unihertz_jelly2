# SPDX-License-Identifier: GPL-2.0
# In-tree open-source fmradio_drv.ko (MediaTek connectivity/fmradio, MT6631 legacy WMT)

MTK_PLATFORM := $(subst ",,$(CONFIG_MTK_PLATFORM))
MODULE_NAME := fmradio_drv
FM_SRC := $(if $(KBUILD_EXTMOD),$(src),$(srctree)/$(src))

ccflags-y += \
	-DMTK_WCN_WMT_STP_EXP_SYMBOL_ABSTRACT \
	-DCONFIG_MTK_USER_BUILD \
	-DCFG_FM_CONNAC2=0 \
	-I$(srctree)/drivers/misc/mediatek/include \
	-I$(srctree)/drivers/misc/mediatek/include/mt-plat \
	-I$(srctree)/drivers/misc/mediatek/include/mt-plat/$(MTK_PLATFORM)/include \
	-I$(FM_SRC)/inc \
	-I$(FM_SRC)/plat/inc \
	-I$(FM_SRC)/include

ifeq ($(CONFIG_ARM64),y)
	ccflags-y += -DCONFIG_MTK_WCN_ARM64
endif

ifeq ($(CONFIG_MTK_CONN_LTE_IDC_SUPPORT),y)
	ccflags-y += -DWMT_IDC_SUPPORT=1
else
	ccflags-y += -DWMT_IDC_SUPPORT=0
endif

ifeq ($(CONFIG_MTK_FMRADIO),y)

FM_CHIP_MACRO := $(subst ",,$(CONFIG_MTK_FM_CHIP))
ifeq ($(FM_CHIP_MACRO),)
	$(error CONFIG_MTK_FM_CHIP is not defined)
endif
FM_CHIP := $(subst _FM,,$(subst MT,mt,$(FM_CHIP_MACRO)))

ccflags-y += -D$(FM_CHIP_MACRO) -I$(FM_SRC)/chips/$(FM_CHIP)/inc

MTK_PLATFORM_ID := $(subst mt,,$(MTK_PLATFORM))
ifneq ($(MTK_PLATFORM_ID),)
	ccflags-y += -DCFG_FM_CHIP_ID=0x$(MTK_PLATFORM_ID)
endif

obj-m += $(MODULE_NAME).o

$(MODULE_NAME)-objs := \
	core/fm_module.o \
	core/fm_main.o \
	core/fm_config.o \
	core/fm_rds_parser.o \
	core/fm_patch.o \
	core/fm_utils.o \
	core/fm_link.o \
	core/fm_eint.o \
	core/fm_cmd.o \
	core/fm_reg_utils.o \
	chips/$(FM_CHIP)/pub/$(FM_CHIP)_fm_rds.o \
	chips/$(FM_CHIP)/pub/$(FM_CHIP)_fm_lib.o \
	plat/legacy_wmt.o

endif

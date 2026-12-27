# SPDX-License-Identifier: GPL-2.0
# In-tree open-source wmt_drv.ko (MediaTek connectivity/common for MT6771 / CONSYS_6771)

ifneq ($(CONFIG_MTK_COMBO),)

ifeq ($(CONFIG_MTK_COMBO_CHIP),)
    $(error CONFIG_MTK_COMBO_CHIP is not defined)
endif

MTK_PLATFORM := $(subst ",,$(CONFIG_MTK_PLATFORM))
CONNSYS_PLATFORM := $(if $(TARGET_BOARD_PLATFORM_WMT),$(TARGET_BOARD_PLATFORM_WMT),$(MTK_PLATFORM))
MODULE_NAME := wmt_drv
WMT_SRC := $(if $(KBUILD_EXTMOD),$(src),$(srctree)/$(src))

ccflags-y += \
	-Werror \
	-DMTK_WCN_WMT_STP_EXP_SYMBOL_ABSTRACT \
	-DWMT_PLAT_ALPS=1 \
	-DWMT_UART_RX_MODE_WORK=0 \
	-DWMT_SDIO_MODE=1 \
	-DWMT_CREATE_NODE_DYNAMIC=1 \
	-DWMT_DBG_SUPPORT=0 \
	-I$(srctree)/drivers/misc/mediatek/include \
	-I$(srctree)/drivers/misc/mediatek/include/mt-plat/$(MTK_PLATFORM)/include \
	-I$(srctree)/drivers/misc/mediatek/include/mt-plat/$(MTK_PLATFORM)/include/mach \
	-I$(srctree)/drivers/misc/mediatek/include/mt-plat \
	-I$(srctree)/drivers/misc/mediatek/base/power/$(MTK_PLATFORM) \
	-I$(srctree)/drivers/misc/mediatek/base/power/include \
	-I$(srctree)/drivers/misc/mediatek/base/power/include/clkbuf_v1 \
	-I$(srctree)/drivers/misc/mediatek/base/power/include/clkbuf_v1/$(MTK_PLATFORM) \
	-I$(srctree)/drivers/misc/mediatek/btif/common/inc \
	-I$(srctree)/drivers/misc/mediatek/eccci \
	-I$(srctree)/drivers/misc/mediatek/eccci/$(MTK_PLATFORM) \
	-I$(srctree)/drivers/misc/mediatek/eemcs \
	-I$(srctree)/drivers/misc/mediatek/conn_md/include \
	-I$(srctree)/drivers/misc/mediatek/mach/$(MTK_PLATFORM)/include/mach \
	-I$(srctree)/drivers/misc/mediatek/emi/submodule \
	-I$(srctree)/drivers/misc/mediatek/emi/$(MTK_PLATFORM) \
	-I$(srctree)/drivers/mmc/core \
	-I$(srctree)/drivers/misc/mediatek/connectivity/common \
	-I$(WMT_SRC)/common_detect/drv_init/inc \
	-I$(WMT_SRC)/common_detect \
	-I$(WMT_SRC)/debug_utility \
	-I$(WMT_SRC)/common_main/linux/include \
	-I$(WMT_SRC)/common_main/platform/include \
	-I$(WMT_SRC)/common_main/core/include \
	-I$(WMT_SRC)/common_main/include

ifeq ($(CONFIG_ARM64),y)
	ccflags-y += -DCONFIG_MTK_WCN_ARM64
endif

ifeq ($(CONFIG_MTK_CONN_LTE_IDC_SUPPORT),y)
	ccflags-y += -DWMT_IDC_SUPPORT=1
else
	ccflags-y += -DWMT_IDC_SUPPORT=0
endif

ifeq ($(CONFIG_EXTREME_LOW_RAM),y)
	ccflags-y += -DLOG_STP_DEBUG_DISABLE
endif

ifneq ($(filter "CONSYS_%",$(CONFIG_MTK_COMBO_CHIP)),)
	ccflags-y += -DMTK_WCN_SOC_CHIP_SUPPORT
endif

ifneq ($(filter "CONSYS_6797" "CONSYS_6759" "CONSYS_6758" "CONSYS_6771" "CONSYS_6775",$(CONFIG_MTK_COMBO_CHIP)),)
	ccflags-y += -DMTK_WCN_WLAN_GEN3
else ifneq ($(filter "CONSYS_%",$(CONFIG_MTK_COMBO_CHIP)),)
	ccflags-y += -DMTK_WCN_WLAN_GEN2
endif

ifeq ($(CONFIG_WLAN_DRV_BUILD_IN),y)
	obj-y += $(MODULE_NAME).o
else
	obj-m += $(MODULE_NAME).o
endif

# common_detect
$(MODULE_NAME)-objs += \
	common_detect/wmt_detect_pwr.o \
	common_detect/wmt_detect.o \
	common_detect/sdio_detect.o \
	common_detect/mtk_wcn_stub_alps.o \
	common_detect/wmt_gpio.o \
	common_detect/drv_init/fm_drv_init.o \
	common_detect/drv_init/conn_drv_init.o \
	common_detect/drv_init/bluetooth_drv_init.o \
	common_detect/drv_init/wlan_drv_init.o \
	common_detect/drv_init/common_drv_init.o \
	common_detect/drv_init/gps_drv_init.o

# common_main/platform
ifneq ($(filter "CONSYS_%",$(CONFIG_MTK_COMBO_CHIP)),)
	$(MODULE_NAME)-objs += common_main/platform/$(CONNSYS_PLATFORM).o
endif

$(MODULE_NAME)-objs += \
	common_main/platform/wmt_plat_alps.o \
	common_main/platform/mtk_wcn_consys_hw.o \
	common_main/platform/mtk_wcn_cmb_hw.o

# common_main/core
$(MODULE_NAME)-objs += \
	common_main/core/wmt_ic_6628.o \
	common_main/core/wmt_conf.o \
	common_main/core/stp_core.o \
	common_main/core/wmt_ctrl.o \
	common_main/core/wmt_func.o \
	common_main/core/wmt_core.o \
	common_main/core/psm_core.o \
	common_main/core/wmt_ic_soc.o \
	common_main/core/wmt_lib.o \
	common_main/core/wmt_ic_6620.o \
	common_main/core/stp_exp.o \
	common_main/core/wmt_ic_6632.o \
	common_main/core/wmt_exp.o \
	common_main/core/btm_core.o \
	common_main/core/wmt_ic_6630.o

# common_main/linux
$(MODULE_NAME)-objs += \
	common_main/linux/hif_sdio.o \
	common_main/linux/stp_dbg_soc.o \
	common_main/linux/stp_dbg_combo.o \
	common_main/linux/osal.o \
	common_main/linux/wmt_dev.o \
	common_main/linux/stp_sdio.o \
	common_main/linux/bgw_desense.o \
	common_main/linux/wmt_idc.o \
	common_main/linux/stp_uart.o \
	common_main/linux/wmt_dbg.o \
	common_main/linux/stp_dbg.o \
	common_main/linux/wmt_user_proc.o \
	common_main/linux/wmt_proc_dbg.o \
	common_main/linux/wmt_alarm.o \
	common_main/linux/wmt_step.o

ifneq ($(CONFIG_MTK_CONNSYS_DEDICATED_LOG_PATH),)
	$(MODULE_NAME)-objs += common_main/linux/fw_log_wmt.o
endif

ifeq ($(CONFIG_MTK_BTIF),$(filter $(CONFIG_MTK_BTIF),y m))
	$(MODULE_NAME)-objs += common_main/linux/stp_btif.o
endif

# debug_utility
$(MODULE_NAME)-objs += \
	debug_utility/ring.o \
	debug_utility/ring_emi.o \
	debug_utility/connsys_debug_utility.o

endif

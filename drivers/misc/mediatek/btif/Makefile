# SPDX-License-Identifier: GPL-2.0-only
ccflags-y += \
	-DBTIF_DBG_SUPPORT=0 \
	-I$(src)/inc \
	-I$(src)/plat_inc \
	-I$(src)/compat \
	-Wno-missing-prototypes \
	-Wno-missing-declarations \
	-Wno-unused-function \
	-Wno-unused-variable \
	-Wno-unused-but-set-variable \
	-Wno-pointer-sign \
	-Wno-enum-compare \
	-Wno-format \
	-Wno-int-conversion

obj-$(CONFIG_MTK_BTIF) += btif.o
btif-y := mtk_btif.o mtk_btif_exp.o btif_dma_plat.o btif_plat.o

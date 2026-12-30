// SPDX-License-Identifier: GPL-2.0-only
/*
 * Minimal stub definitions for optional MT6771 platform helpers (BTIF, built-in
 * connectivity adapter) not yet ported to Linux 7.3.
 */

#include <linux/errno.h>
#include <linux/module.h>
#include <linux/sched.h>
#include <linux/types.h>

#include "mtk_btif_exp.h"
#include "mtk_wcn_cmb_stub.h"
#include "wmt_build_in_adapter.h"

/* BTIF transport stubs (used when CONFIG_MTK_BTIF=n) */
#if !IS_ENABLED(CONFIG_MTK_BTIF)
int mtk_wcn_btif_open(char *p_owner, unsigned long *p_id)
{
	return -ENODEV;
}

int mtk_wcn_btif_close(unsigned long u_id)
{
	return -ENODEV;
}

int mtk_wcn_btif_write(unsigned long u_id, const unsigned char *p_buf,
		       unsigned int len)
{
	return -ENODEV;
}

int mtk_wcn_btif_dpidle_ctrl(unsigned long u_id,
			     enum _ENUM_BTIF_DPIDLE_ en_flag)
{
	return 0;
}

int mtk_wcn_btif_rx_cb_register(unsigned long u_id, MTK_WCN_BTIF_RX_CB rx_cb)
{
	return -ENODEV;
}

int mtk_wcn_btif_wakeup_consys(unsigned long u_id)
{
	return -ENODEV;
}

int mtk_wcn_btif_loopback_ctrl(unsigned long u_id,
			       enum _ENUM_BTIF_LPBK_MODE_ mode)
{
	return 0;
}

int mtk_wcn_btif_dbg_ctrl(unsigned long u_id, enum _ENUM_BTIF_DBG_ID_ flag)
{
	return 0;
}

int mtk_btif_exp_rx_has_pending_data(unsigned long u_id)
{
	return 0;
}

int mtk_btif_exp_tx_has_pending_data(unsigned long u_id)
{
	return 0;
}

struct task_struct *mtk_btif_exp_rx_thread_get(unsigned long u_id)
{
	return NULL;
}

bool mtk_wcn_btif_parser_wmt_evt(unsigned long u_id, const char *sub_str,
				 unsigned int str_len)
{
	return false;
}
#endif

/* Built-in connectivity adapter stubs */
void connectivity_export_dump_gpio_info(int start, int end)
{
}

void connectivity_export_dump_thread_state(const char *name)
{
}

void connectivity_export_show_stack(struct task_struct *tsk, unsigned long *sp)
{
}
EXPORT_SYMBOL(connectivity_export_show_stack);

int connectivity_export_mmc_io_rw_direct(void *card, int write, unsigned int fn,
					 unsigned int addr, u8 in, u8 *out)
{
	return -ENODEV;
}

void wmt_export_mtk_wcn_cmb_sdio_disable_eirq(void)
{
}

int wmt_export_mtk_wcn_sdio_irq_flag_set(int flag)
{
	return 0;
}

void wmt_export_platform_bridge_register(struct wmt_platform_bridge *cb)
{
}

void wmt_export_platform_bridge_unregister(void)
{
}

/*
 * Required by mtk_wcn_stub_alps.c when MTK_WCN_REMOVE_KERNEL_MODULE is unset
 * (otherwise declared static inside mtk_wcn_stub_alps.c).
 */
void (*mtk_wcn_cmb_sdio_pm_cb)(pm_message_t state, void *data);
void *mtk_wcn_cmb_sdio_pm_data;
u32 wifi_irq = 0xffffffff;

void connectivity_export_tracing_record_cmdline(struct task_struct *tsk)
{
}
EXPORT_SYMBOL(connectivity_export_tracing_record_cmdline);

void connectivity_export_upmu_set_reg_value(unsigned int reg,
					    unsigned int reg_val)
{
}

void connectivity_export_pmic_set_register_value(int flagname,
						 unsigned int val)
{
}

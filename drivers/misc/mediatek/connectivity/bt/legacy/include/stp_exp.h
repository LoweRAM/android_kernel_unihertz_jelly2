/* SPDX-License-Identifier: GPL-2.0 */
/* Minimal declarations duplicated from connectivity/common stp_exp.h for driver isolation */

#ifndef _STP_EXP_H_
#define _STP_EXP_H_

#include "wmt_exp.h"

#define BT_TASK_INDX (0)

typedef void (*MTK_WCN_STP_EVENT_CB)(void);

extern int mtk_wcn_stp_receive_data(unsigned char *buffer, unsigned int length, unsigned char type);
extern int mtk_wcn_stp_send_data(const unsigned char *buffer, const unsigned int length, const unsigned char type);
extern MTK_WCN_BOOL mtk_wcn_stp_is_rxqueue_empty(unsigned char type);
extern MTK_WCN_BOOL mtk_wcn_stp_is_ready(void);
extern void mtk_wcn_stp_set_bluez(MTK_WCN_BOOL sdio_flag);
extern int mtk_wcn_stp_register_event_cb(int type, MTK_WCN_STP_EVENT_CB func);

#endif /* _STP_EXP_H_ */

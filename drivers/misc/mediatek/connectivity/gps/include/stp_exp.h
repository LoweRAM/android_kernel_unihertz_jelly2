/* SPDX-License-Identifier: GPL-2.0 */
/* Minimal declarations duplicated from connectivity/common stp_exp.h for driver isolation */

#ifndef _STP_EXP_H_
#define _STP_EXP_H_

#include "osal_typedef.h"

#define GPS_TASK_INDX (2)
#define MTKSTP_BUFFER_SIZE (16384)

typedef void (*MTK_WCN_STP_EVENT_CB)(void);

extern INT32 mtk_wcn_stp_receive_data(PUINT8 buffer, UINT32 length, UINT8 type);
extern INT32 mtk_wcn_stp_send_data(const PUINT8 buffer, const UINT32 length, const UINT8 type);
extern MTK_WCN_BOOL mtk_wcn_stp_is_ready(VOID);
extern INT32 mtk_wcn_stp_register_event_cb(INT32 type, MTK_WCN_STP_EVENT_CB func);

#endif /* _STP_EXP_H_ */

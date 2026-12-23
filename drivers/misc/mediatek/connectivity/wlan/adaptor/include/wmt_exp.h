/* SPDX-License-Identifier: GPL-2.0 */
/* Minimal declarations duplicated from connectivity/common wmt_exp.h for driver isolation */

#ifndef _WMT_EXP_H_
#define _WMT_EXP_H_

#ifndef MTK_WCN_BOOL
typedef int MTK_WCN_BOOL;
#define MTK_WCN_BOOL_FALSE ((MTK_WCN_BOOL)0)
#define MTK_WCN_BOOL_TRUE  ((MTK_WCN_BOOL)1)
#endif

typedef enum _ENUM_WMTDRV_TYPE_T {
	WMTDRV_TYPE_BT = 0,
	WMTDRV_TYPE_FM = 1,
	WMTDRV_TYPE_GPS = 2,
	WMTDRV_TYPE_WIFI = 3,
	WMTDRV_TYPE_WMT = 4,
	WMTDRV_TYPE_ANT = 5,
	WMTDRV_TYPE_STP = 6,
	WMTDRV_TYPE_SDIO1 = 7,
	WMTDRV_TYPE_SDIO2 = 8,
	WMTDRV_TYPE_LPBK = 9,
	WMTDRV_TYPE_MAX
} ENUM_WMTDRV_TYPE_T, *P_ENUM_WMTDRV_TYPE_T;

extern MTK_WCN_BOOL mtk_wcn_wmt_func_on(ENUM_WMTDRV_TYPE_T type);
extern MTK_WCN_BOOL mtk_wcn_wmt_func_off(ENUM_WMTDRV_TYPE_T type);

#endif /* _WMT_EXP_H_ */

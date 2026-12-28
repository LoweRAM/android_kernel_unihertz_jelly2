/* SPDX-License-Identifier: GPL-2.0 */
/* Minimal OSAL typedefs duplicated from connectivity/common for driver isolation */

#ifndef _OSAL_TYPEDEF_H_
#define _OSAL_TYPEDEF_H_

typedef signed char INT8;
typedef short INT16;
typedef int INT32;
typedef long long INT64;
typedef unsigned char UINT8;
typedef unsigned short UINT16;
typedef unsigned int UINT32;
typedef unsigned long long UINT64;
typedef void VOID;
typedef VOID *PVOID;
typedef char *PINT8;
typedef short *PINT16;
typedef int *PINT32;
typedef unsigned char *PUINT8;
typedef unsigned short *PUINT16;
typedef unsigned int *PUINT32;

typedef int MTK_WCN_BOOL;
#define MTK_WCN_BOOL_FALSE ((MTK_WCN_BOOL)0)
#define MTK_WCN_BOOL_TRUE  ((MTK_WCN_BOOL)1)

#ifndef FALSE
#define FALSE (0)
#endif
#ifndef TRUE
#define TRUE (1)
#endif

#endif /* _OSAL_TYPEDEF_H_ */

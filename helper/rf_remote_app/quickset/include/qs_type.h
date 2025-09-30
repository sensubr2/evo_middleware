/*****************************************************************************
*  Copyright(c) 2018  : Cisco Video Technologies Pvt :Ltd.
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in Cisco Video Technologies Pvt Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  RFRemoteApp
*  Task/Module Name    :  quickset
*  File Name           :  qs.h
*  Author              :  Uvaraja Pandian
*
*  Description         :  Quickset related basic data types
*
******************************************************************************
*
*  Last Modification (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*
*
******************************************************************************/
#ifndef __QS_TYPE_H__
#define __QS_TYPE_H__

typedef unsigned char QS_UINT8;
typedef char QS_INT8;
typedef char *QS_STRING;
typedef unsigned short QS_UINT16;
typedef short QS_INT16;
typedef int QS_INT32;
typedef unsigned int QS_UINT32;
typedef QS_UINT32 QS_SESSION_HANDLE;

typedef enum _QS_BOOL
{
    QS_FALSE = 0x00,
    QS_TRUE= 0x01
}QS_BOOL;

#ifndef _in_
#define _in_
#endif

#ifndef _out_
#define _out_
#endif

#ifndef _in_out_
#define _in_out_
#endif

#endif /* __QS_TYPE_H__ */


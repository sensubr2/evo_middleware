/*****************************************************************************
*  Copyright (c) 2005  : NDS - News Digital Systems
*  
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*  
*  The copyright of this document is vested in News Digital Systems Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*  
*  Project Name        : 
*  Task/Module Name    : 
*  File Name           : stubs_def.h
*  Author              : Aharon Mazor 
*  Originated          : 2/13/2007 9:21:08 AM
*  
*  Description         : Stubs definitions
*                      : 
*                      : 
*  
******************************************************************************
\*****************************************************************************/
#ifndef _XTV_STUBS_H_
#define _XTV_STUBS_H_

/*****************************************************************************\
  \Include files
\*****************************************************************************/

#include "xtvtypes.h"

/*****************************************************************************\
  \Definitions
\*****************************************************************************/

typedef enum _XTV_STUBS_TYPE
{
	E_XTV_STUBS_TYPE_ASSERT = 0,
	E_XTV_STUBS_TYPE_TEST_RESOURCE,
	E_XTV_STUBS_TYPE_COMMON_IMPLEMENTATION,
	E_XTV_STUBS_TYPE_MANUAL_TIME_UTILS,
	E_XTV_STUBS_TYPE_CLIENT_DATA_UTILS,
	E_XTV_STUBS_TYPE_MANUAL_SETUP,
} XTV_STUBS_TYPE;

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/

/*===========================================================================*/
PUBFUNC void CTLG_TEST_SUPPORT_SetStubType(XTV_STUBS_TYPE type);

/*===========================================================================*/
PUBFUNC void EVENT_TEST_SUPPORT_SetStubType(XTV_STUBS_TYPE type);

/*===========================================================================*/
PUBFUNC void RCM_TEST_SUPPORT_SetStubType(XTV_STUBS_TYPE type);

/*===========================================================================*/
PUBFUNC void XT_T448_TEST_SUPPORT_SetStubType(XTV_STUBS_TYPE type);

/*===========================================================================*/
PUBFUNC void X37_CTLG_TEST_SUPPORT_SetStubType(XTV_STUBS_TYPE type);

/*===========================================================================*/
PUBFUNC void XSETUP_TEST_SUPPORT_SetStubType(XTV_STUBS_TYPE type);

/*===========================================================================*/
PUBFUNC void X37_XDEVMAN_TEST_SUPPORT_SetStubType(XTV_STUBS_TYPE type);

/*===========================================================================*/
PUBFUNC void RB_TEST_SUPPORT_SetStubType(XTV_STUBS_TYPE type);

/*===========================================================================*/
PUBFUNC void XCLIENT_TEST_SUPPORT_SetStubType(XTV_STUBS_TYPE type);

/*===========================================================================*/
PUBFUNC void XDEVMAN_XTV_TEST_SUPPORT_SetStubType(XTV_STUBS_TYPE type);

/*===========================================================================*/
PUBFUNC void RECORD_TEST_SUPPORT_SetStubType(XTV_STUBS_TYPE type);

/*===========================================================================*/
PUBFUNC void XINIT_INT_TEST_SUPPORT_SetStubType(XTV_STUBS_TYPE type);

/*===========================================================================*/
PUBFUNC void XT_T048_TEST_SUPPORT_SetStubType(XTV_STUBS_TYPE type);

/*===========================================================================*/
PUBFUNC void XTVFSAPI_TEST_SUPPORT_SetStubType(XTV_STUBS_TYPE type);

/*===========================================================================*/
PUBFUNC void XUTIL_DISK_TEST_SUPPORT_SetStubType(XTV_STUBS_TYPE type);

/*===========================================================================*/
PUBFUNC void XI64API_TEST_SUPPORT_SetStubType(XTV_STUBS_TYPE type);

/*===========================================================================*/
PUBFUNC void X37_XSETUP_TEST_SUPPORT_SetStubType(XTV_STUBS_TYPE type);

/*===========================================================================*/
PUBFUNC void X37_CLIENT_TEST_SUPPORT_SetStubType(XTV_STUBS_TYPE type);

/*===========================================================================*/
PUBFUNC void PSCCA_TEST_SUPPORT_SetStubType(XTV_STUBS_TYPE type);

/*===========================================================================*/
PUBFUNC void DEVICEMAN_TEST_SUPPORT_SetStubType(XTV_STUBS_TYPE type);

/*===========================================================================*/
PUBFUNC void XUTILS_LOW_TEST_SUPPORT_SetStubType(XTV_STUBS_TYPE type);

/*===========================================================================*/
PUBFUNC void ALARM_TEST_SUPPORT_SetStubType(XTV_STUBS_TYPE type);

/*===========================================================================*/
PUBFUNC void TDATE_TEST_SUPPORT_SetStubType(XTV_STUBS_TYPE type);

/*===========================================================================*/
PUBFUNC void X37_PVR_TEST_SUPPORT_SetStubType(XTV_STUBS_TYPE type);

#endif /* _XTV_STUBS_H_ */




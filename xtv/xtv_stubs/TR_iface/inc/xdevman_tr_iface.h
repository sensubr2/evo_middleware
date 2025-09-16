/*****************************************************************************\
  Copyright (C) 2008  : NDS Ltd.
  
  P R O P R I E T A R Y        C O N F I D E N T I A L
  
  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.
  
  ===========================================================================
  \Purpose: 

  ===========================================================================
  VSS file:    $Workfile: $    $Revision: $
  VSS last change:    $Author: $    $Date: $    $Modtime: $
  
\*****************************************************************************/

#ifndef _xdevman_tr_iface_h_
#define _xdevman_tr_iface_h_

/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */


/* project include files */
#include "xtvtypes.h"
#include "x37_common.h"
#include "x37_xdevman.h"
#include "xdevman_xtv.h"

#include "TestResource_test_support.h"

/*****************************************************************************\
  \Definitions
\*****************************************************************************/
#define XDEVMAN_MAX_USERS 20

typedef struct _XDEV_RES_INFO
{
	XDEVMAN_LOGICAL_DEVICE_HANDLE m_hDevice;
	XDEVMAN_LOGICAL_DEVICE_TYPE m_eDeviceType;
	XDEVMAN_DISK_ACTIVATION_STATE ActivationState;
	XDEVMAN_EXCLUSIVE_STATE ExclusiveState;
	XDEVMAN_POWER_STATE PowerState;
	XUCHAR m_pcDiskLabel[XTV_DISK_LABEL_LENGTH];
	XUCHAR m_pcDriveLetter[XDEVMAN_MAX_DRIVE_LETTER_LENGTH];
	XDEVMAN_DEVICE_NEED pDeviceNeed[XDEVMAN_MAX_USERS];
}XDEV_RES_INFO;

typedef struct _XDEV_USER_INFO
{
	XDEVMAN_USER_HANDLE m_hUser;
	XDEVMAN_NATIVE_USER_CALLBACK m_pCallback;
	XULONG m_nUserData;
	int m_nSequentialNumber;
}XDEV_USER_INFO;

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/

/*===========================================================================*/
PUBFUNC void XDEV_RES_TestsInitialize(void);

/*===========================================================================*/
PUBFUNC void XDEV_RES_TestsFree(void);

/*===========================================================================*/
PUBFUNC XDEV_RES_INFO* XDEV_RES_FindEntry(XDEVMAN_LOGICAL_DEVICE_HANDLE handle, void** ppPos);

/*===========================================================================*/
PUBFUNC XDEV_USER_INFO* XDEV_RES_FindUser(XDEVMAN_USER_HANDLE handle, void** ppPos);

/*===========================================================================*/
PUBFUNC TEST_RESOURCE_COMP_ID XDEV_RES_GetCompID(void);

/*===========================================================================*/
PUBFUNC TEST_RESOURCE_TYPE_ID XDEV_RES_GetDeviceTypeID(void);

/*===========================================================================*/
PUBFUNC TEST_RESOURCE_TYPE_ID XDEV_RES_GetUserTypeID(void);

/*===========================================================================*/
PUBFUNC void XDEV_RES_AddDeviceInfo(XDEV_RES_INFO* pDevInfo);

#endif /*_xdevman_tr_iface_h_*/

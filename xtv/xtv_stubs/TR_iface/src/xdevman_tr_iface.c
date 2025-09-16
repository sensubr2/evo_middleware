/*****************************************************************************\
  Copyright (c) NDS Limited 2007
  
  P R O P R I E T A R Y & C O N F I D E N T I A L
  
  The copyright of this code and related documentation together with
  any other associated intellectual property rights are vested in
  NDS Limited and may not be used except in accordance with the terms
  of the licence that you have entered into with NDS Limited
  Use of this material without an express licence from NDS Limited
  shall be an infringement of copyright and any other intellectual
  property rights that may be incorporated with this material.
  */
/*****************************************************************************\
  \Implementation details: XDevman Test resource based stub functions 
  
  
\*****************************************************************************/
  
/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */

/* project include files */
#include "xdevman_tr_iface.h"

/*****************************************************************************\
  \Definitions
\*****************************************************************************/


/*****************************************************************************\
  \Constants
\*****************************************************************************/

/*****************************************************************************\
  \Variables
\*****************************************************************************/

static TEST_RESOURCE_COMP_ID XDev_Res_CompID = ILLEGAL_RESOURCE_UNIQUE_ID;

static TEST_RESOURCE_TYPE_ID XDev_Res_DeviceID = ILLEGAL_RESOURCE_UNIQUE_ID;

static TEST_RESOURCE_TYPE_ID XDev_Res_UserID = ILLEGAL_RESOURCE_UNIQUE_ID;

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/



/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/

/*===========================================================================*/
PUBFUNC void XDEV_RES_TestsInitialize(void)
{
	XDev_Res_CompID=TEST_RESOURCE_AddComponent();

	XDev_Res_DeviceID = TEST_RESOURCE_AddType(XDev_Res_CompID);
	XDev_Res_UserID = TEST_RESOURCE_AddType(XDev_Res_CompID);
}

/*===========================================================================*/
PUBFUNC TEST_RESOURCE_COMP_ID XDEV_RES_GetCompID(void)
{
	return XDev_Res_CompID;
}
/*===========================================================================*/
PUBFUNC TEST_RESOURCE_TYPE_ID XDEV_RES_GetDeviceTypeID(void)
{
	return XDev_Res_DeviceID;
}

/*===========================================================================*/
PUBFUNC TEST_RESOURCE_TYPE_ID XDEV_RES_GetUserTypeID(void)
{
	return XDev_Res_UserID;
}

/*===========================================================================*/
PUBFUNC void XDEV_RES_TestsFree(void)
{
	TEST_RESOURCE_FreeType(XDEV_RES_GetCompID(), XDEV_RES_GetDeviceTypeID());
	TEST_RESOURCE_FreeType(XDEV_RES_GetCompID(), XDEV_RES_GetUserTypeID());

}

/*===========================================================================*/
PUBFUNC XDEV_RES_INFO* XDEV_RES_FindEntry(XDEVMAN_LOGICAL_DEVICE_HANDLE handle,
										  void** ppPos)
{
	XDEV_RES_INFO* pDev = 0;
	pDev = TEST_RESOURCE_GetFirstEntry(XDEV_RES_GetCompID(), XDEV_RES_GetDeviceTypeID(), ppPos);
	while(pDev != 0)
	{
		if(handle == pDev->m_hDevice)
		{
			return pDev;
		}

		pDev = TEST_RESOURCE_GetNextEntry(XDEV_RES_GetCompID(), XDEV_RES_GetDeviceTypeID(), ppPos);
	}

	return 0;
}

/*===========================================================================*/
PUBFUNC XDEV_USER_INFO* XDEV_RES_FindUser(XDEVMAN_USER_HANDLE handle, void** ppPos)
{
	XDEV_USER_INFO* pUser = 0;
	pUser = TEST_RESOURCE_GetFirstEntry(XDEV_RES_GetCompID(), XDEV_RES_GetUserTypeID(), ppPos);
	while(pUser != 0)
	{
		if(handle == pUser->m_hUser)
		{
			return pUser;
		}

		pUser = TEST_RESOURCE_GetNextEntry(XDEV_RES_GetCompID(), XDEV_RES_GetUserTypeID(), ppPos);
	}

	return 0;
}

PUBFUNC void XDEV_RES_AddDeviceInfo(XDEV_RES_INFO* pDevInfo)
{
	int i = 0;
	
	for(i=0; i< XDEVMAN_MAX_USERS; i++)
	{
		pDevInfo->pDeviceNeed[i] = XDEVMAN_DEVICE_NEED_NONE;
	}

	TEST_RESOURCE_AddEntry(XDEV_RES_GetCompID(), XDEV_RES_GetDeviceTypeID(), pDevInfo, sizeof(XDEV_RES_INFO));
}
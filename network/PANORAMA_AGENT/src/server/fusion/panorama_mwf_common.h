/*
Copyright (c) NDS Limited 2006

P R O P R I E T A R Y  & C O N F I D E N T I A L

The copyright of this code and related documentation together with
any other associated intellectual property rights are vested in
NDS Limited and may not be used except in accordance with the terms
of the licence that you have entered into with NDS Limited.
Use of this material without an express licence from NDS Limited
shall be an infringement of copyright and any other intellectual
property rights that may be incorporated with this material.
*/

/*
*********************************************************************
Revision Properties:
--------------------
$User:$
$Revision:$
$Date:$
$Activity:$
$Comments:$
*********************************************************************
*/

#ifndef PANORAMA_MWF_COMMON_H
#define PANORAMA_MWF_COMMON_H

/*****************************************************************************\
\Include files
\*****************************************************************************/
/* system include files */

#include "panorama_mwf_debug.h"
#include "memman_api.h"


/*****************************************************************************\
\Definitions
\*****************************************************************************/

/*****************************************************************************/
/* General definitions */

/*****************************************************************************/
/* messages ranges for all PANORAMA_MWF Server modules. Messages are to be used for sending notifications to the  */

#define E_PANORAMA_MWF_SRV_NOTIFY_START		0

/* PANORAMA_MWF_srv */
#define E_PANORAMA_MWF_NOTIFY_PANORAMA_MWF_RANGE_START  20
#define E_PANORAMA_MWF_NOTIFY_PANORAMA_MWF_RANGE_END  29

typedef enum PANORAMA_MWF_RUN_LEVEL_REQUEST_Tag
{
	PANORAMA_MWF_RUN_LEVEL_REQUEST_Undef = 0,
	PANORAMA_MWF_RUN_LEVEL_REQUEST_Initialise,
	PANORAMA_MWF_RUN_LEVEL_REQUEST_Prepare,
	PANORAMA_MWF_RUN_LEVEL_REQUEST_Active,
	PANORAMA_MWF_RUN_LEVEL_REQUEST_PVR,
	PANORAMA_MWF_RUN_LEVEL_REQUEST_Standby,
	PANORAMA_MWF_RUN_LEVEL_REQUEST_Shutdown,
	PANORAMA_MWF_RUN_LEVEL_REQUEST_LastValue
} PANORAMA_MWF_RUN_LEVEL_REQUEST;

/*****************************************************************************\
\Functions prototypes
\*****************************************************************************/

/*===========================================================================*/
SYSTEM_STATUS PANORAMA_MWF_GetPrivatePool(MEMMAN_API_MemoryPoolHandle** Pool);

/*!<
\Description: Get PANORAMA_MWF_SRV Private Pool
\Parameters:
\-pMsg - messgae to be sent.
\Returns:
\*===========================================================================*/

/*!<
\Description: create the PCAT views of failed recording and recorded at PVR run level request
\Parameters:
\Returns:
\*===========================================================================*/
SYSTEM_STATUS PANORAMA_MWF_CREATE_PCAT_VIEW(void);

/*!<
\Description: remove the PCAT views of failed recording and recorded at shutdown and active run level request
\Parameters:
\Returns:
\*===========================================================================*/
void PANORAMA_MWF_FREE_PCAT_VIEW(void);

/*!<
\Description: convert system string to c string. allocates memory on adapters memory pool. calling function must free.
\Parameters:
\Returns:
\*===========================================================================*/
SYSTEM_STATUS panParamGetStringFromSystemString(SYSTEMSTRING_Handle strHandle, char ** str);

/*!<
\Description: free string allocated with panParamGetStringFromSystemString
\Parameters:
\Returns:
\*===========================================================================*/
void panParamFreeString(char *str);

/*!<
\Description: free systemString. If the handle is NULL, do nothing, return OK status
\If the handle is not NULL try to delete, in case of success => set the handle to NULL
\Parameters: SYSTEMSTRING_Handle - handle to the string to delete
\Returns: SYSTEM_STATUS
\*===========================================================================*/
SYSTEM_STATUS FREE_SYSTEMSTRING(SYSTEMSTRING_Handle* strHandle);

/*!<
\Description: report param value synchronously from MW back to Panorama.
\ Also, it will free str if not null.
\Parameters:
\ sysStat - IS_OK(sysStat) if getParam was all ok, !IS_OK otherwise
\ reqH - the getParam's PANMW_REQ_H
\ paramVal - the value to report to panorama
\ str - the string memory to free, KEEP it null if not needed
\*===========================================================================*/
void panParamGetParamSyncResponse(SYSTEM_STATUS *sysStat, PANMW_REQ_H reqH, const PAN_PARAM_VAL *paramVal, char *str);

#endif  /* PANORAMA_MWF_SRV_H */


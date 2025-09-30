/*****************************************************************************
*  Copyright (c) 2018 : Cisco Video Technologies India Pvt Ltd
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in Cisco Video Technologies India Pvt Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name            : RFREMOTEAPP
*  Task/Module Name        : UAPI
*  File Name               : uapi_common.h
*  Author                  : 
*  Originated              : 
*  Description             : Header file for UAPI common definitions
*
******************************************************************************/

#ifndef __UAPI_COMMON__
#define __UAPI_COMMON__
#ifdef __cplusplus
extern "C"{
#endif

/*****************************************************************************
* Function Name :   UAPIRF4CE_RegisterCallback
* Description   :   This API will register the callback to the UAPI library.
* Parameters    :
* Changes       :
* Returns       :   SUCCESS - If the registration is success.
*****************************************************************************/
RF4CE_STATUS UAPIRF4CE_RegisterCallback(void);

/*****************************************************************************
* Function Name :   UAPIRF4CE_SendFreqAgilityPacket
* Description   :   This API will send the frequency Agility packet.
* Parameters    :   remoteId - RemoteID
*                   value - True/False
* Changes       :
* Returns       :   SUCCESS - If the registration is success.
*****************************************************************************/
RF4CE_STATUS UAPIRF4CE_SendFreqAgilityPacket(uint8_t remoteId, BOOL value);

#ifdef __cplusplus
}
#endif

#endif /*__UAPI_COMMON__*/


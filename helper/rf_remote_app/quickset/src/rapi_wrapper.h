
/*****************************************************************************
*  Copyright (c) NDS Limited 2006
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
* The copyright of this code and related documentation together with
* any other associated intellectual property rights are vested in
* NDS Limited and may not be used except in accordance with the terms
* of the licence that you have entered into with NDS Limited.
* Use of this material without an express licence from NDS Limited
* shall be an infringement of copyright and any other intellectual
* property rights that may be incorporated with this material.
*****************************************************************************
*
*  Project Name        :  Processes
*  Task/Module Name    :  rf4ceapp process
*  File Name           :  rapi_wrapper.h
*  Author              :  sabthang
*  Originated          :  17/07/2018
*  Description         :  Header file for the RAPI wrapper functions
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:
*
******************************************************************************/

#ifndef _RAPI_WRAPPER_H_
#define _RAPI_WRAPPER_H_
#ifdef __cplusplus
extern "C"{
#endif

uapi_status_t QS_RAPI_RegisterCallback(void);
uapi_status_t QS_RAPI_SetRecord(UAPI_RemoteID_t remoteId, UINT8 * pUserRecord, UINT16 dataLen);
uapi_status_t QS_RAPI_GetRecord(UAPI_RemoteID_t remoteId);

#ifdef __cplusplus
}
#endif

#endif /*_RAPI_WRAPPER_H_*/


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
*  File Name           :  uapi_wrapper.h
*  Author              :  vasundhara kamat
*  Originated          :  08/8/2017
*  Description         :  Header file for the UAPI wrapper functions
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:
*
******************************************************************************/

#ifndef _UAPI_WRAPPER_H_
#define _UAPI_WRAPPER_H_
#ifdef __cplusplus
extern "C"{
#endif


void Uapi_Wrapper_Init(void);
void Uapi_Wrapper_DeMultiplexer(UAPIDataPkt *msgData);
uapi_status_t Uapi_Wrapper_GetOTAParamsFromFile(UINT8 *filepath, uint32_t UpgradeMode, UAPI_OTAUpdateParams_t *otaParams);
uapi_status_t Uapi_Wrapper_GetVersion (uint32_t *libraryVersion);

#ifdef __cplusplus
}
#endif

#endif /*_UAPI_WRAPPER_H_*/

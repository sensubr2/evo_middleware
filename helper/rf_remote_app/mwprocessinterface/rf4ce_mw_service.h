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
*  Task/Module Name        : MIDDLEWARE PROCESS INTERFACE
*  File Name               : rf4ce_mw_service.h
*  Author                  :
*  Originated              :
*  Description             : Header file for MW SERVICE PROXY
*
******************************************************************************/

#ifndef __RF4CE_MW_SERVICE__
#define __RF4CE_MW_SERVICE__
#ifdef __cplusplus
extern "C"{
#endif

void * RF4CE_MWServiceProxyThread(void * param);

RF4CE_STATUS RetrieveRf4ceData(void * dataInfo);


#ifdef __cplusplus
}
#endif

/****** Sync this with cdi header definitions - cdi header was not added as there are classes defined in that ***/
#define  RF4CECDI_DEVICE_ADDRESS_LENGTH   8

typedef struct
{
    uint8_t deviceId[RF4CECDI_DEVICE_ADDRESS_LENGTH];
    uint32_t seqNo;
}RF4CE_DATA_INFO;

#endif /*__RF4CE_MW_SERVICE__*/


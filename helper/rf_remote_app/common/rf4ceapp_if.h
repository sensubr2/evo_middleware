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
*  Project Name        :  DBS
*  Task/Module Name    :  RF4CE/Common
*  File Name           :  rf4ceapp_if.h
*  Author              :  Uvaraja Pandian
*
*  Description         :  Declarations involving UAPI and RF4CE module
*
******************************************************************************
*
*  Last Modification (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*
*
******************************************************************************/

#ifndef _UAPI_RF4CE_INTERFACE_H_
#define _UAPI_RF4CE_INTERFACE_H_

#include "rf4ceapp_types.h"
#include "rf4ce_cdi_header.hpp"
#include "uapi_params.h"

#ifdef __cplusplus
extern "C"{
#endif

#define MAX_VERSION_STRING_LENGTH (100)
#define BITS_IN_BYTE (8)
#define BITS_IN_SHORT (16)
#define BITS_IN_THREE_BYTES (24)
#define BYTE_MASK (0xFF)
#define MAX_PERCENT 100
#define MIN_PERCENT 0
#define RF4CE_VER_STR_FORMAT "%d.%d.%d"
/*This is a hack, as FILE version in the hex/enc file is not correct*/
#define RF4CE_VER_STR_FORMAT_HEX "%x.%d.%d"
#define UEI_DECRYPTION_NUM_FACTOR 512
#define UEI_DECRYPTION_DEN_FACTOR 529

#define RF4CEAPP_ERRID_CBK_MASK 1
#define RF4CEAPP_ERRID_TIMEOUT_MASK 2

/*****************************************************************************
* Function Name :   RF4CE_AppInit
* Description   :   This API will init the dbus proxy for the service provided by the Middleware
* Parameters    :   Nothing
* Changes       :
* Returns       :   SUCCESS - If all goes good.
*                   FAILED - If the thread is not created
*****************************************************************************/
RF4CE_STATUS RF4CE_AppInit(void);

/*****************************************************************************
* Function Name :   UAPIRF4CE_SendData
* Description   :   This API will send the RF4CE packet data to the server via DBUS
* Parameters    :   [IN] cdiData - Rf4CE Data to be sent
*
* Changes       :
* Returns       :   SUCCESS - If all goes good.
*                   FAILED - If the data is not written
*****************************************************************************/
RF4CE_STATUS UAPIRF4CE_SendData(RF4CECDI_GenericRWData *cdiData);


/*****************************************************************************
* Function Name :   UAPIRF4CE_ProcessData
* Description   :   This API will process the input Rf4CE data received from the server and demux it using the UAPI library.
* Parameters    :   [IN] cdiData - Rf4CE Data received from the server
* Changes       :
* Returns       :   SUCCESS - If all goes good.
*                   FAILED - If the data is not written
*****************************************************************************/
RF4CE_STATUS UAPIRF4CE_ProcessData(RF4CECDI_GenericRWData *cdiData);


#ifdef __cplusplus
}
#endif

#endif /* !_UAPI_RF4CE_INTERFACE_H_ */


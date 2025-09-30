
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
*  File Name           :  rf4ceapp_common.h
*  Author              :  vasundhara kamat
*  Originated          :  08/8/2017
*  Description         :  Header file for the rf4ceapp server interfaces
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:
*
******************************************************************************/

#ifndef _RF4CEAPP_COMMON_H_
#define _RF4CEAPP_COMMON_H_

#ifdef __cplusplus
extern "C" {            /* Assume C declarations for C++ */
#endif  /* __cplusplus */

#define RF4CEAPP_MAX_IPC_NAME_LENGTH    60
#define MAX_IPC_NAME_LENGTH             RF4CEAPP_MAX_IPC_NAME_LENGTH

#ifdef RF4CEAPP_PROCESS_DEBUG
#define INS_FILE_LINE __FILE__,__LINE__
#define RF4CEAPP_PROC_ENTRY_EXIT_DBG(params) printf("[RF4CEAPPPROC] %s %d> <%s>", INS_FILE_LINE, __FUNCTION__); printf params; printf("\n")
#define RF4CEAPP_PROC_DBG(params)           printf("[RF4CEAPPPROC] %s %d> <%s>", INS_FILE_LINE, __FUNCTION__); printf params; printf("\n")
#define RF4CEAPP_PROC_ERROR_DBG(params)     printf("[RF4CEAPPPROC ERROR] %s %d> <%s>", INS_FILE_LINE, __FUNCTION__); printf params; printf("\n")
#else
#define RF4CEAPP_PROC_ENTRY_EXIT_DBG(params)
#define RF4CEAPP_PROC_DBG(params)
#define RF4CEAPP_PROC_ERROR_DBG(params)
#endif

#define INVALID_REMOTE_ID 0xFF

#define THREAD_MW_SERVICE_PROXY_PRIORITY     200
#define THREAD_SWUPGRADE_ADAPTOR_PRIORITY    201
#define THREAD_RF4CE_INTERNAL_THREAD         202

#define RF4CE_THREADS_DEFAULT_STACK_SIZE 16384

typedef enum _ENUM_ERRORCODE_
{
    ERROR_CODE_SUCCESS = 0,
    ERROR_CODE_FAILED = 1
} ERRORCODE;

typedef enum freq_agility_control
{
    FREQUENCY_AGILITY_DISABLE,
    FREQUENCY_AGILITY_ENABLE
}FREQ_AGILITY_CONTROL;

#define FREQUENCY_AGILITY_PAYLOAD_VALUE_LENGTH          4 /*This value represents the length the payload ENABLE or DISABLE*/
#define GENERICRW_MSG_ID_READ_VENDOR_DATA               0x0D /* This values has to be same as HDISHIM_VENDOR_SPECIFIC_DATA_RX */
#define GENERICRW_MSG_ID_WRITE_VENDOR_DATA              0x0E /* This values has to be same as HDISHIM_VENDOR_SPECIFIC_DATA_TX */
#define GENERICRW_MSG_ID_WRITE_FREQUENCY_AGILITY_BYTE   0x0F /* This values has to be same as HDISHIM_FREQUENCY_AGILITY */

#define TRUE    1
#define FALSE   0

#define STATUS ERRORCODE

/***********************************************************************************************
 * Function: GetSessionAlarmHandleByRemoteId
 **********************************************************************************************/
/*!
 *
 * \brief       This API gets the alarm handle of session
 *
 * \param[in]   remote_id - remote index
 *
 * \return      alarm handle
 ***********************************************************************************************/
uint32_t GetSessionAlarmHandleByRemoteId(uint32_t remote_id);

/***********************************************************************************************
 * Function: SetSessionAlarmHandleByRemoteId
 **********************************************************************************************/
/*!
 *
 * \brief       This API sets the alarm handle of session
 *
 * \param[in]   remote_id - remote index
 * \param[in]   alarm_handle - alarm handle
 *
 * \return      None
 ***********************************************************************************************/
void SetSessionAlarmHandleByRemoteId(uint32_t remote_id, uint32_t alarm_handle);

/******************************************************************************************
* Function: Rf4ce_FindRemoteIdFromDeviceId
******************************************************************************************/
/*!
*
* \brief      This API gets the remoteID for the given deviceID
*
* \param[in]  deviceID - device mac address
* \param[out] remoteID - remote index
*
*
* \return     none
******************************************************************************************/
void Rf4ce_FindRemoteIdFromDeviceId( uint8_t* deviceId, uint32_t *remoteID);

#ifdef __cplusplus
}
#endif  /* __cplusplus */

#endif /*_RF4CEAPP_COMMON_H_*/

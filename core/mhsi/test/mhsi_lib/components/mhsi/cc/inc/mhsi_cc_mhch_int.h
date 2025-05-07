/*****************************************************************************
*  Copyright (c) 2010  : NDS
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this code and related documentation together with
*  any other associated intellectual property rights are vested in
*  NDS Limited and may not be used except in accordance with the terms
* of the license that you have entered into with NDS Limited.
* Use of this material without an express license from NDS Limited
* shall be an infringement of copyright and any other intellectual
* property rights that may be incorporated with this material.
******************************************************************************
*
*  Project Name        : MHSI
*  Task/Module Name    : MHCH (Media Highway Carousel Handler)
*  File Name           : mhsi_cc_mhch_int.h
*  Author              : Sairam Guddenti
*  Originated          : 19/04/2010
*
*  Description         : This file contains all the inernal functions used by
*                      : MHC Handler
*
******************************************************************************/

#ifndef __INC_MHSI_CC_MHCH_INT__
#define __INC_MHSI_CC_MHCH_INT__


/******************************************************************************
##############################################################
#                                 Defines of MHCH.                             #
##############################################################
******************************************************************************/

/*!
 *  \brief  Maximum number of files can be requested by CC
 */
#define MHSI_MHCH_MAX_NUMBER_OF_FILES (10U)

/*!
 *  \brief  Invalid file name
 */
#define MHSI_MHCH_INVALID_FILENAME    "INVALID"

/*!
 *  \brief  Number of files opened
 */
#define MHSI_MHCH_NO_FILES_PRESENT    (0U)

/*!
 *  \brief  Invalid File index
 */
#define MHSI_MHCH_IVALID_FILE_INDEX   (0xFFU)

/*! @} */

typedef enum MHSI_CC_MHCH_APP_CONT_STATE_TAG
{
    MHSI_CC_MHCH_APP_CONT_STATE_START            = 0x00000000,

    MHSI_CC_MHCH_APP_CONT_STATE_WAITING          = 0x00000001,
    MHSI_CC_MHCH_APP_CONT_STATE_TIMED_OUT        = 0x00000002,
    MHSI_CC_MHCH_APP_CONT_STATE_ACQUIRED         = 0x00000003,

    MHSI_CC_MHCH_APP_CONT_STATE_END              = 0xFFFFFFFF
}MHSI_CC_MHCH_APP_CONT_STATE;
/******************************************************************************
##############################################################
#                                 Data Structures.                            #
##############################################################
******************************************************************************/
/*! \ingroup mhch_cc_mhch_structs
  * @{
  */

/*!
 *  \brief  Global structure contains the client handlen session handle and
 *          session state.
 *  Parameter description:
 *                  mhch_client_handle - unique client file handle
 *                  mhch_session_handle - unique session file handle
 *                  mhch_session_state -  state of the session
 */
typedef struct MHSI_CC_MHCH_INT_SESSION_INFO_TAG
{
    MHC_API_HANDLE mhch_client_handle;
    MHC_API_HANDLE mhch_session_handle;
    MHSI_CC_MHCH_INT_SESSION_STATE mhch_session_state;
}MHSI_CC_MHCH_INT_SESSION_INFO;

/*!
 *  brief  This structure stores the callbacks registered by CC through SDAL.
 *         These calbacks will used by MHCH to inform the source and file state changes
 *  Parameter description:
 *          MHSI_CC_MHCH_State_Change_Callback - call back used to inform the
 *                          state chnage to CC
 *          MHSI_CC_MHCH_File_Collection_Status_Callback - calback to inform the
 *                          file state change
 */
typedef struct MHSI_CC_MHCH_NOTIFY_TO_SDAL_CB
{
    MHSI_CC_MHCH_STATE_CHANGE_CALLBACK          state_change_callback;
    MHSI_CC_MHCH_FILE_COLECTION_STATUS_CALLBACK file_collection_status_callback;
}MHSI_CC_MHCH_NOTIFY_TO_CC_CB;

typedef union MHSI_CC_MHC_PAYLOAD_INFO_TAG

{
    MHC_API_APPLICATION_INFO app_info;
    MHC_API_STATUS           status;
    MHC_API_MODULE_DATA      module_data;
}MHSI_CC_MHC_PAYLOAD_INFO;

typedef struct _MHSI_CC_MHCH_EVENT_PAYLOAD_
{
	MHC_API_HANDLE_TYPE handle_type;
	MHC_API_HANDLE      file_handle;
	MHC_API_EVENT       event;
	MHSI_CC_MHC_PAYLOAD_INFO         listener_payload;
}MHSI_CC_MHCH_EVENT_PAYLOAD;

/*!
 *  \brief  This enumerates the various action requested to MHCH
 *            event handler.
 */
typedef enum MHSI_CC_MHCH_INT_ACTION_TAG
{
    MHSI_CC_MHCH_INT_ACTION_UNDEF,
    MHSI_CC_MHCH_INT_ACTION_RESUME,         /*!< Resume MH.SI */
    MHSI_CC_MHCH_INT_ACTION_LASTVALUE
}MHSI_CC_MHCH_INT_ACTION;

/*!
 *  \brief  This enumerates the reason behind the action requested to MHCH
 *            event handler.
 */
typedef enum MHSI_CC_MHCH_INT_REASON_TAG
{
    MHSI_CC_MHCH_INT_REASON_UNDEF,
    MHSI_CC_MHCH_INT_REASON_REASON_APPLICATION_FOUND,      /*! Application found notification from MHC */
    MHSI_CC_MHCH_INT_REASON_REASON_LASTVALUE
}MHSI_CC_MHCH_INT_REASON;

/*!
 *  \brief –  Payload for handling MHCH events, received from SDAL
 */
typedef struct MHSI_CC_MHCH_INT_EVENT_PL_TAG
{
    MHSI_CC_MHCH_INT_ACTION  action; /*! Action requested to SDAL event handler */
    MHSI_CC_MHCH_INT_REASON  reason; /*! Reason behind the action requested */
}MHSI_CC_MHCH_INT_EVENT_PL;

/*! @} */

/******************************************************************************
##############################################################
#                               Function prototypes.                          #
##############################################################
******************************************************************************/
/*! \ingroup mhsi_cc_mhch_int_functions
 * @{
 */

void MHSI_CC_mhch_SetAppContainerAcqAlarm(void);
void MHSI_CC_mhch_CancelAppContainerAcqAlarm(void);

MHC_API_MODULE_STORAGE_TYPE MHSI_CC_mhch_ConvertMHSIToMHCStorageType(
                        MHSI_API_STORAGE_FILE_SYSTEM storage_file_system);

MHSI_CC_MHCH_APP_CONT_STATE MHSI_CC_mhch_GetAppContStatus(void);

MHSI_INT_STATUS MHSI_CC_mhch_ConvertMHCtoMHSIStatus(MHC_API_STATUS mhc_status);

MHSI_INT_STATUS MHSI_CC_mhch_SetFileState(
                        MHSI_CC_HANDLE              file_handle,
                        MHSI_CC_MHCH_INT_FILE_STATE file_state,
                        void*                       payload);

MHSI_INT_STATUS MHSI_CC_mhch_SetSessionState(
                        MHSI_CC_MHCH_INT_SESSION_STATE mhch_session_state);

MHSI_INT_STATUS MHSI_CC_mhch_ConvertMHCToMHSIStatus(MHC_API_STATUS mhc_status);

MHSI_INT_STATUS MHSI_CC_mhch_GetFileStatePtr(
                                             MHC_API_HANDLE file_handle,
                                             uint32_t**     file_state_ptr);

uint8_t MHSI_CC_mhch_GetFileIndex(MHSI_CC_HANDLE file_handle);

void MHSI_CC_mhch_ClientListener(
                        uint32_t                     user_context,
                        MHC_API_HANDLE_TYPE          handle_type,
                        MHC_API_HANDLE               handle,
                        MHC_API_EVENT                event,
                        MHC_API_TAG                  payload);

void MHSI_CC_mhch_DeleteHandle(MHC_API_HANDLE file_handle);

void MHSI_CC_mhch_ClearAllFileInfo(void);

void MHSI_CC_mhch_AssignFileState(
                        MHSI_CC_HANDLE              file_handle,
                        MHSI_CC_MHCH_INT_FILE_STATE file_collection_state);

void MHSI_CC_mhch_FileCollectionStatusCalback(
                        uint32_t      file_collection_event,
                        void*         payload);

void MHSI_CC_mhch_UpdateAppContStatus(MHSI_CC_MHCH_APP_CONT_STATE ac_acquired);

bool MHSI_CC_mhch_IsFileHandleExist(MHSI_CC_HANDLE file_handle);


void MHSI_CC_mhch_HandleListenerClientEvents(
                                                    MHC_API_EVENT client_event,
                                                    MHSI_CC_MHC_PAYLOAD_INFO   *payload);

void MHSI_CC_mhch_HandleListenerSessionEvents(
                                                    MHC_API_EVENT session_event,
                                                    MHSI_CC_MHC_PAYLOAD_INFO   *payload);

void MHSI_CC_mhch_HandleListenerModuleEvents(
                                                    MHC_API_EVENT  module_event,
                                                    MHSI_CC_MHC_PAYLOAD_INFO    *payload,
                                                    MHC_API_HANDLE file_handle);

void MHSI_CC_mhch_RequestStateChange(
                                     MHSI_CC_SOURCE_STATE         source_state,
                                     MHSI_CC_SOURCE_STATUS_REASON reason);

/*! @} */

#endif /* __INC_MHSI_CC_MHCH_INT__ */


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
*  Project Name        : SDLM
*  Task/Module Name    : MHCH (Media Highway Carousel Handler)
*  File Name           : sdlm_cc_mhch_int.h
*  Author              : Sairam Guddenti
*  Originated          : 19/04/2010
*
*  Description         : This file contains all the inernal functions used by
*                      : MHC Handler
*
******************************************************************************/

#ifndef __INC_SDLM_MHCH_INT__
#define __INC_SDLM_MHCH_INT__

#include <stdint.h>

/******************************************************************************
##############################################################
#                                 Defines of MHCH.                             #
##############################################################
******************************************************************************/

/*!
 *  \brief  Maximum number of files can be requested by SDLM
 */
#define SDLM_MHCH_MAX_NUMBER_OF_FILES (10U)

/*!
 *  \brief  Invalid file name
 */
#define SDLM_MHCH_INVALID_FILENAME    "INVALID"

/*!
 *  \brief  Number of files opened
 */
#define SDLM_MHCH_NO_FILES_PRESENT    (0U)

/*!
 *  \brief  Invalid File index
 */
#define SDLM_MHCH_IVALID_FILE_INDEX   (0xFFU)

/*! @} */

typedef enum SDLM_MHCH_APP_CONT_STATE_TAG
{
    SDLM_MHCH_APP_CONT_STATE_START            = 0x00000000,

    SDLM_MHCH_APP_CONT_STATE_WAITING          = 0x00000001,
    SDLM_MHCH_APP_CONT_STATE_TIMED_OUT        = 0x00000002,
    SDLM_MHCH_APP_CONT_STATE_ACQUIRED         = 0x00000003,

    SDLM_MHCH_APP_CONT_STATE_END              = 0xFFFFFFFF
}SDLM_MHCH_APP_CONT_STATE;


/*!
*  \brief  Enum having different state of STB wrt HDD
 this is based on XTV intilization state 
*/
 
typedef enum _SDLM_HDD_STATE_
{
    SDLM_HDD_STATE_UNDEF             = 0xFFFFFFFF,
    SDLM_HDD_STATE_PVR               = 0x00000001, /* XTV is intialized box is in PVR mode*/
    SDLM_HDD_STATE_LAST              = 0x00000002
} SDLM_HDD_STATE;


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
typedef struct SDLM_MHCH_INT_SESSION_INFO_TAG
{
    MHC_API_HANDLE mhch_client_handle;
    MHC_API_HANDLE mhch_session_handle;
    SDLM_MHCH_INT_SESSION_STATE mhch_session_state;
}SDLM_MHCH_INT_SESSION_INFO;





typedef union SDLM_MHC_PAYLOAD_INFO_TAG

{
    MHC_API_APPLICATION_INFO app_info;
    MHC_API_STATUS           status;
    MHC_API_MODULE_DATA      module_data;
}SDLM_MHC_PAYLOAD_INFO;

typedef struct _SDLM_MHCH_EVENT_PAYLOAD_
{
    MHC_API_HANDLE_TYPE handle_type;
    MHC_API_HANDLE      file_handle;
    MHC_API_EVENT       event;
    SDLM_MHC_PAYLOAD_INFO         listener_payload;
}SDLM_MHCH_EVENT_PAYLOAD;

/*!
 *  \brief  This enumerates the various action requested to MHCH
 *            event handler.
 */
typedef enum SDLM_MHCH_INT_ACTION_TAG
{
    SDLM_MHCH_INT_ACTION_UNDEF,
    SDLM_MHCH_INT_ACTION_RESUME,         /*!< Resume MH.SI */
    SDLM_MHCH_INT_ACTION_LASTVALUE
}SDLM_MHCH_INT_ACTION;

/*!
 *  \brief  This enumerates the reason behind the action requested to MHCH
 *            event handler.
 */
typedef enum SDLM_MHCH_INT_REASON_TAG
{
    SDLM_MHCH_INT_REASON_UNDEF,
    SDLM_MHCH_INT_REASON_REASON_APPLICATION_FOUND,      /*! Application found notification from MHC */
    SDLM_MHCH_INT_REASON_REASON_LASTVALUE
}SDLM_MHCH_INT_REASON;

/*!
 *  \brief –  Payload for handling MHCH events, received from SDAL
 */
typedef struct SDLM_MHCH_INT_EVENT_PL_TAG
{
    SDLM_MHCH_INT_ACTION  action; /*! Action requested to SDAL event handler */
    SDLM_MHCH_INT_REASON  reason; /*! Reason behind the action requested */
}SDLM_MHCH_INT_EVENT_PL;

/*! @} */

/******************************************************************************
##############################################################
#                               Function prototypes.                          #
##############################################################
******************************************************************************/
/*! \ingroup sdlm_cc_mhch_int_functions
 * @{
 */

void SDLM_mhch_SetAppContainerAcqAlarm(void);

void SDLM_mhch_CancelAppContainerAcqAlarm(void);

SDLM_MHCH_APP_CONT_STATE SDLM_mhch_GetAppContStatus(void);

SDLM_INT_STATUS SDLM_mhch_ConvertMHCtoSDLMStatus(MHC_API_STATUS mhc_status);

SDLM_INT_STATUS SDLM_mhch_SetSessionState(
                        SDLM_MHCH_INT_SESSION_STATE mhch_session_state);

SDLM_INT_STATUS SDLM_mhch_ConvertMHCToSDLMStatus(MHC_API_STATUS mhc_status);

void SDLM_mhch_ClientListener(
                        uint32_t                     user_context,
                        MHC_API_HANDLE_TYPE          handle_type,
                        MHC_API_HANDLE               handle,
                        MHC_API_EVENT                event,
                        MHC_API_TAG                  payload);

void SDLM_mhch_UpdateAppContStatus(SDLM_MHCH_APP_CONT_STATE ac_acquired);



void SDLM_mhch_HandleListenerClientEvents(
                                                    MHC_API_EVENT client_event,
                                                    SDLM_MHC_PAYLOAD_INFO   *payload);

void SDLM_mhch_HandleListenerSessionEvents(
                                                    MHC_API_EVENT session_event,
                                                    SDLM_MHC_PAYLOAD_INFO   *payload);

void SDLM_mhch_HDDFormatEventListener(void);
/*! @} */

#endif /* __INC_SDLM_MHCH_INT__ */


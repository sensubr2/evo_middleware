/*****************************************************************************
* Copyright (c) 2010  : NDS
*
* P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
* The copyright of this code and related documentation together with
* any other associated intellectual property rights are vested in
* NDS Limited and may not be used except in accordance with the terms
* of the license that you have entered into with NDS Limited.
* Use of this material without an express license from NDS Limited
* shall be an infringement of copyright and any other intellectual
* property rights that may be incorporated with this material.
******************************************************************************
*
*  Project Name        : MHSI
*  Task/Module Name    : MHCH (Media Highway Carousel Handler)
*  File Name           : mhsi_cc_mhch_if.h
*  Author              : Sairam Guddenti
*  Originated          : 19/04/2010
*
*  Description         : This file contains all the inernal functions used by
*                      : MHC Handler
*
******************************************************************************/

#ifndef __INC_MHSI_CC_MHCH__
#define __INC_MHSI_CC_MHCH__

/*! \file mhsi_cc_mhch_if.h
 *  \brief  Interface header file for MHCH component. It provides all the
 *          exposed data structures and interfaces from MHCH.
 */

/*!
 * \brief  This defines are used for MHCH internal session state.
 *         Based on this state only MHCH will take respective actions
 *         for all the calls from SDAL. And this should be updated whenever
 *         an event comes from MHC and based on the calls from SDAL.
 *         These are all used as bitmasks.
 */

typedef enum MHSI_CC_MHCH_INT_SESSION_STATE_TAG
{
    /*!<0 Initital */
    MHSI_CC_MHCH_INT_SESSION_STATE_START                            = (0x00000000),
    /*!<1
     * MHCH goes to this state When there is no Session, All file requested
     * will be ignored by MHCH and returns status as NOT_OK.
     */
    MHSI_CC_MHCH_INT_SESSION_STATE_IDLE                             = (0x00000001),
    /*!<2 SDAL requested for creating a session. */
    MHSI_CC_MHCH_INT_SESSION_STATE_STARTING                         = (0x00000002),
    /*!<3 Session Created and return status of mhc create session is OK. */
    MHSI_CC_MHCH_INT_SESSION_STATE_STARTED                          = (0x00000003),
    /*!<4
     * Application Container acquired. MHCH goes to this state only when it
     * gets AC_ACQUIRED event from MHC.
     */
    MHSI_CC_MHCH_INT_SESSION_STATE_RUNNING                          = (0x00000004),
    /*!<5
     * This flag indicates that MHCH is requesting for suspending the
     * session. This can happen before assigning the media connection to a
     * session.
     */
    MHSI_CC_MHCH_INT_SESSION_STATE_SUSPENDING                       = (0x00000005),
    /*!<6
     * This flag indicates that session is suspended. MHCH goes to this
     * state on SUSPENDED event from MHC.
     */
    MHSI_CC_MHCH_INT_SESSION_STATE_SUSPENDED                        = (0x00000006),
    /*!<7
     * This flag indicates that MHCH requesting for resuming the session.
     * This can happen on assiging a new nedia connection to a session to
     * acquire the files or SDAL can suspend and resume whenever it wants.
     */
    MHSI_CC_MHCH_INT_SESSION_STATE_RESUMING                         = (0x00000007),
    /*!<8 This flag is used to set Resumed bitmask when the sessionresumed event
     * arrives from MHC */
    MHSI_CC_MHCH_INT_SESSION_STATE_RESUMED                          = (0x00000008),
    /*!<9
     * This flag indicates that MHCH is requesting for destoying the session
     * created. This can happen on changing the SI language.
     */
    MHSI_CC_MHCH_INT_SESSION_STATE_CLOSING                          = (0x00000009),
    /*!<10
     * This flag indicates that session destroyed successfully. All the
     * requests from SDAL related to file acquisition will be ignored
     */
    MHSI_CC_MHCH_INT_SESSION_STATE_CLOSED                           = (0x0000000A),
    /*!<255 END */
    MHSI_CC_MHCH_INT_SESSION_STATE_END                              = (0xFFFFFFFF)
}MHSI_CC_MHCH_INT_SESSION_STATE;

/*!
 * \brief  This defines are used for MHCH internal File state.
 *         Based on this state only MHCH will take respective actions
 *         for all the calls from SDAL. And this should be updated whenever
 *         an event comes from MHC and based on the calls from SDAL.
 *         This state should be maintained for all the files requested from
 *         SDAL.
 */

typedef uint32_t MHSI_CC_MHCH_INT_FILE_STATE;
    /*!<0 Initial or Invalid state */
#define MHSI_CC_MHCH_INT_FILE_STATE_START                   (0x00000000U)
    /*!<1 This flag indicates that file is requested for acquisition */
#define MHSI_CC_MHCH_INT_FILE_STATE_ACQUIRING               (0x00000001U)
    /*!<2
     * This flag indicates that requested file is acquired and
     * stored into the given memory area or file
     */
#define MHSI_CC_MHCH_INT_FILE_STATE_ACQUIRED                (0x00000002U)
    /*!<3 This flag indicates that the requested file is timed out */
#define MHSI_CC_MHCH_INT_FILE_STATE_TIME_OUT                (0x00000004U)
    /*!<4
     * This flag indicates that the requested file is failed to
     * collect by MHC
     */
#define MHSI_CC_MHCH_INT_FILE_STATE_FAILED                  (0x00000008U)
    /*!<5
     * This flag indicates that the requested file is given for
     * monitoring for version change to MHC. MHCH goes to this
     * state on request from SDAL to monitor a file.
     */
#define MHSI_CC_MHCH_INT_FILE_STATE_MONITORING              (0x00000010U)
    /*!<6
     * This flag indicates that the file version has been changed
     * which is given for monitoring to MHC and the file is acquired and stored
     * in BFS
     */
#define MHSI_CC_MHCH_INT_FILE_STATE_MONITORING_ACQUIRED     (0x00000020U)
    /*!<7
     * This flag indicates that MHCH is requesting MHC to disable the
     * monitoring
     */
#define MHSI_CC_MHCH_INT_FILE_STATE_DISABLE_MONITORING      (0x00000040U)
    /*!<8
     * This flag indicates that MHCH is requesting MHC to close
     * file which is opened for file acquisition. This is done by
     * MHCH itself when a file succesfully opened.This is required
     * to monitor a file. */
#define MHSI_CC_MHCH_INT_FILE_STATE_CLOSING                 (0x00000080U)
    /*!<9
     * This flag indicates that the file requested for closing
     * given to MHC is closed. MHCH goes to this state on receiving
     * file CLOSED event from MHC.
     */
#define MHSI_CC_MHCH_INT_FILE_STATE_CLOSED                  (0x00000100U)
    /*!<10
     * This flag indicates that MHCH is requesting MHC to delete
     * the file.
     */
#define MHSI_CC_MHCH_INT_FILE_STATE_DELETING                (0x00000200U)
    /*!<11
     * This flag indicates that the requested file is deleted by MHC.
     * So, all the future requests related to this file will be
     * ignored by MHCH. And teh file handle is invalid.
     */
#define MHSI_CC_MHCH_INT_FILE_STATE_DELETED                 (0x00000400U)
    /*!<255 END */
#define MHSI_CC_MHCH_INT_FILE_STATE_END                     (0xFFFFFFFFU)


/*! @} */


/******************************************************************************
##############################################################
#                                 Data Structures.                            #
##############################################################
******************************************************************************/
/*! \ingroup mhch_cc_mhch_structs
 * @{
 */

/*!
 *  brief  This is a calback type def to used to inform source state change
 *  Parameter description:
 *          session_state - current session state
 *          reason - reason which gives information about the source state
 */

typedef void (*MHSI_CC_MHCH_STATE_CHANGE_CALLBACK)(
                        MHSI_CC_SOURCE_STATE         session_state,
                        MHSI_CC_SOURCE_STATUS_REASON reason);

/*!
 *  brief  This is a calback type def to used to inform file collection status
 *         change
 *  Parameter description:
 *          file_collection_event - event which informs about file state
 *          payload - payload contains information about the file state
 */
typedef void (*MHSI_CC_MHCH_FILE_COLECTION_STATUS_CALLBACK)(
                        uint32_t    file_collection_event,
                        void*       payload);

/*!
 *  \brief  Global structure contains the file handle, file state and file name
 *          This is used for storing file information requested by CC and the state
 *          change information of a particular file and unique handle to identify a file.
 *  Parameter description:
 *                  module_hande - this is the unique file handle
 *                  file_state - state of the file
 *                  file_name -  name of the requested for acquisition
 */
typedef struct MHSI_CC_MHCH_FILE_INFO_TAG
{
    MHSI_CC_HANDLE              module_handle;
    MHSI_CC_MHCH_INT_FILE_STATE file_state;
}MHSI_CC_MHCH_FILE_INFO;

/*! @} */


/******************************************************************************
##############################################################
#                               Function prototypes.                          #
##############################################################
******************************************************************************/
/*! \ingroup mhsi_cc_mhch_functions
 * @{
 */

MHSI_INT_STATUS MHSI_CC_MHCH_HandleRunLevel(MHSI_API_RUN_LEVEL mhsi_api_runlevel);

MHSI_INT_STATUS MHSI_CC_MHCH_Configure(
                        MHSI_CC_MHCH_STATE_CHANGE_CALLBACK state_change_calbak,
                        MHSI_CC_MHCH_FILE_COLECTION_STATUS_CALLBACK file_collection_status_calbak);

MHSI_INT_STATUS MHSI_CC_MHCH_Start(uint32_t media_conn);

MHSI_INT_STATUS MHSI_CC_MHCH_Stop(void);

MHSI_INT_STATUS MHSI_CC_MHCH_Suspend(void);

MHSI_INT_STATUS MHSI_CC_MHCH_AssignConnection(uint32_t media_conn);

MHSI_INT_STATUS MHSI_CC_MHCH_Resume(void);

MHSI_INT_STATUS MHSI_CC_MHCH_AcquireFile(
                        char *                       file_name,
                        char *                       storage_filename,
                        MHSI_API_STORAGE_FILE_SYSTEM storage_file_system,
                        MHSI_CC_HANDLE *             file_handle);

MHSI_INT_STATUS MHSI_CC_MHCH_CancelFileAcquisition(MHSI_CC_HANDLE file_handle);

MHSI_INT_STATUS MHSI_CC_MHCH_Monitor(
                        MHSI_CC_HANDLE               file_handle,
                        bool                         monitor_enable,
                        char *                       update_storage_file_name);

MHSI_CC_MHCH_INT_SESSION_STATE MHSI_CC_mhch_GetSessionState(void);

MHSI_INT_STATUS MHSI_CC_MHCH_HandleEvents(void *event_payload);

void MHSI_CC_MHCH_EventHandler(void *event_payload);

/*! @} */

#endif /* __INC_MHSI_CC_MHCH__*/


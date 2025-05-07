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
*  Task/Module Name    : SDAL (Source Data Abstraction Layer)
*  File Name           : mhsi_cc_sdal_if.h
*  Author              : Sairam Guddenti
*  Originated          : 19/04/2010
*
*  Description         : This file is an interface to Content Controller(CC)
*                      : for data abstraction. SDAL selects a particular
*                      : source based on the input given by CC.
*                      : Abstracts data from different sources like MHC,
*                      : IP and etc by calling corresponding handlers.
*                      : Currently only MHC will be used as source.
*                      : Provides interfaces to enable file collection,
*                      : disable file collection, monitoring file.
*                      : Example: Call MHCH when the source type is MHC.
*                      : Provides interface to all run level requests, start,
*                      : stop, pause, resume and assign connection.
*
******************************************************************************/

#ifndef __INC_MHSI_CC_SDAL_IF__
#define __INC_MHSI_CC_SDAL_IF__

/*! \file mhsi_cc_sdal_if.h
 *  \brief  Internal header file for SDAL component. It provides all the
 *          exposed data structures and interfaces from SDAL.
 */

/******************************************************************************
##############################################################
#                                 Data Structures.                            #
##############################################################
******************************************************************************/
/*! \ingroup mhch_cc_sdal_if_structs
  * @{
  */

/*!
 *  brief  This is a calback type def to used to inform source state change
 *  Parameter description:
 *          session_state - current session state
 *          reason - reason which gives information about the source state
 */

typedef void (*MHSI_CC_SDAL_STATE_CHANGE_CALLBACK)(
                        MHSI_CC_SOURCE_STATE         session_state,
                        MHSI_CC_SOURCE_STATUS_REASON reason);

/*!
 *  brief  This is a calback type def to used to inform file collection status
 *         change
 *  Parameter description:
 *          file_collection_event - event which informs about file state
 *          payload - payload contains information about the file state
 */
typedef void (*MHSI_CC_SDAL_FILE_COLECTION_STATUS_CALLBACK)(
                        uint32_t    file_collection_event,
                        const void*       payload);


/*! @} */


/******************************************************************************
##############################################################
#                               Function prototypes.                          #
##############################################################
******************************************************************************/
/*! \ingroup mhsi_cc_sdal_functions
 * @{
 */

MHSI_INT_STATUS MHSI_CC_SDAL_HandleRunLevel(MHSI_API_RUN_LEVEL run_level);

MHSI_INT_STATUS MHSI_CC_SDAL_Configure(
                MHSI_INT_FILE_SOURCE_TYPE                   source,
                MHSI_CC_SDAL_STATE_CHANGE_CALLBACK          state_change_calbak,
                MHSI_CC_SDAL_FILE_COLECTION_STATUS_CALLBACK file_status_calbak);

MHSI_INT_STATUS MHSI_CC_SDAL_Start(uint32_t  media_conn);

MHSI_INT_STATUS MHSI_CC_SDAL_Stop(void);

MHSI_INT_STATUS MHSI_CC_SDAL_Suspend(void);

MHSI_INT_STATUS MHSI_CC_SDAL_AssignConnection(uint32_t media_conn);

MHSI_INT_STATUS MHSI_CC_SDAL_Resume(void);


MHSI_INT_STATUS MHSI_CC_SDAL_AcquireFile(
                        MHSI_INT_FILE_SOURCE_TYPE file_source,
                        char * file_name,
                        char *storage_filename,
                        MHSI_API_STORAGE_FILE_SYSTEM storage_file_system,
                        MHSI_CC_HANDLE *file_handle);

MHSI_INT_STATUS MHSI_CC_SDAL_CancelFileAcquisition(
                        MHSI_INT_FILE_SOURCE_TYPE file_source,
                        MHSI_CC_HANDLE file_handle);

MHSI_INT_STATUS MHSI_CC_SDAL_Monitor(
                        MHSI_CC_HANDLE file_handle,
                        bool monitor_enable,
                        MHSI_INT_FILE_SOURCE_TYPE file_source,
                        char *update_storage_file_name);

MHSI_INT_STATUS MHSI_CC_SDAL_HandleEvents(void *event_payload);

/*! @} */

#endif /* __INC_MHSI_CC_SDAL_IF__ */



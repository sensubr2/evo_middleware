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
*  File Name           : mhsi_cc_sdal.h
*  Author              : Sairam Guddenti
*  Originated          : 19/04/2010
*
*  Description         : This file provides all the interfaces exposed by SDAL
*                      : to Content Controller.
*
******************************************************************************/

#ifndef __INC_MHSI_CC_SDAL__
#define __INC_MHSI_CC_SDAL__

/*! \file mhsi_cc_sdal.h
 *  \brief  Internal header file for SDAL component. It provides all the
 *          exposed data structures and interfaces from SDAL.
 */

/******************************************************************************
##############################################################
#                                 Defines of SDAL.                             #
##############################################################
******************************************************************************/

/*! @} */

/******************************************************************************
##############################################################
#                                 Data Structures.                            #
##############################################################
******************************************************************************/
/*! \ingroup mhch_cc_sdal_structs
  * @{
  */

/*!
 *  brief  This structure stores the callbacks registered by CC through SDAL.
 *         These calbacks will used by MHCH to inform the source and file state changes
 *  Parameter description:
 *          MHSI_CC_MHCH_State_Change_Callback - call back used to inform the
 *                          state chnage to CC
 *          MHSI_CC_MHCH_File_Collection_Status_Callback - calback to inform the
 *                          file state change
 */
typedef struct MHSI_CC_SDAL_NOTIFY_TO_CC_CB
{
    MHSI_CC_SDAL_STATE_CHANGE_CALLBACK          state_change_callback;
    MHSI_CC_SDAL_FILE_COLECTION_STATUS_CALLBACK file_collection_status_callback;
}MHSI_CC_SDAL_NOTIFY_TO_CC_CB;

/*! @} */


/******************************************************************************
##############################################################
#                               Function prototypes.                          #
##############################################################
******************************************************************************/
/*! \ingroup mhsi_cc_sdal_functions
 * @{
 */

static void MHSI_CC_sdal_StateChangeHandler(
                        MHSI_CC_SOURCE_STATE source_state,
                        MHSI_CC_SOURCE_STATUS_REASON reason);

static void MHSI_CC_sdal_FileCollectionStatusHandler(
                        uint32_t     file_collection_event,
                        void*        payload);

/*! @} */

#endif /* __INC_MHSI_CC_SDAL__ */


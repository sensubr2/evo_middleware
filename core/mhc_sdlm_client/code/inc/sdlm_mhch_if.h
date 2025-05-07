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
*  Project Name        : MHC SDLM Interface
*  Task/Module Name    : MHCH (Media Highway Carousel Handler)
*  File Name           : sdlm_mhch_if.h
*  Author              : SHIV KEDIA
*  Originated          : 20/08/2016
*
*  Description         : This file contains all the inernal functions used by
*                      : MHC Handler
*
******************************************************************************/

#ifndef __INC_SDLM_MHCH__
#define __INC_SDLM_MHCH__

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

typedef enum SDLM_MHCH_INT_SESSION_STATE_TAG
{
    /*!<0 Initital */
    SDLM_MHCH_INT_SESSION_STATE_START                            = (0x00000000),
    /*!<1
     * MHCH goes to this state When there is no Session, All file requested
     * will be ignored by MHCH and returns status as NOT_OK.
     */
    SDLM_MHCH_INT_SESSION_STATE_IDLE                             = (0x00000001),
    /*!<2 SDAL requested for creating a session. */
    SDLM_MHCH_INT_SESSION_STATE_STARTING                         = (0x00000002),
    /*!<3 Session Created and return status of mhc create session is OK. */
    SDLM_MHCH_INT_SESSION_STATE_STARTED                          = (0x00000003),
    /*!<4
     * Application Container acquired. MHCH goes to this state only when it
     * gets AC_ACQUIRED event from MHC.
     */
    SDLM_MHCH_INT_SESSION_STATE_RUNNING                          = (0x00000004),
    /*!<5
     * This flag indicates that MHCH is requesting for suspending the
     * session. This can happen before assigning the media connection to a
     * session.
     */
    SDLM_MHCH_INT_SESSION_STATE_SUSPENDING                       = (0x00000005),
    /*!<6
     * This flag indicates that session is suspended. MHCH goes to this
     * state on SUSPENDED event from MHC.
     */
    SDLM_MHCH_INT_SESSION_STATE_SUSPENDED                        = (0x00000006),
    /*!<7
     * This flag indicates that MHCH requesting for resuming the session.
     * This can happen on assiging a new nedia connection to a session to
     * acquire the files or SDAL can suspend and resume whenever it wants.
     */
    SDLM_MHCH_INT_SESSION_STATE_RESUMING                         = (0x00000007),
    /*!<8 This flag is used to set Resumed bitmask when the sessionresumed event
     * arrives from MHC */
    SDLM_MHCH_INT_SESSION_STATE_RESUMED                          = (0x00000008),
    /*!<9
     * This flag indicates that MHCH is requesting for destoying the session
     * created. This can happen on changing the SI language.
     */
    SDLM_MHCH_INT_SESSION_STATE_CLOSING                          = (0x00000009),
    /*!<10
     * This flag indicates that session destroyed successfully. All the
     * requests from SDAL related to file acquisition will be ignored
     */
    SDLM_MHCH_INT_SESSION_STATE_CLOSED                           = (0x0000000A),
    /*!<255 END */
    SDLM_MHCH_INT_SESSION_STATE_END                              = (0xFFFFFFFF)
}SDLM_MHCH_INT_SESSION_STATE;


/*! @} */


/******************************************************************************
##############################################################
#                                 Data Structures.                            #
##############################################################
******************************************************************************/
/*! \ingroup mhch_cc_mhch_structs
 * @{
 */


/*! @} */



/******************************************************************************
##############################################################
#                               Function prototypes.                          #
##############################################################
******************************************************************************/
/*! \ingroup mhsi_cc_mhch_functions
 * @{
 */

SDLM_INT_STATUS SDLM_MHCH_Init(void);

SDLM_INT_STATUS SDLM_MHCH_Terminate(void);

SDLM_INT_STATUS SDLM_MHCH_Start(uint32_t media_conn);

SDLM_INT_STATUS SDLM_MHCH_Stop(void);

SDLM_INT_STATUS SDLM_MHCH_Suspend(void);

SDLM_INT_STATUS SDLM_MHCH_AssignConnection(uint32_t media_conn);

SDLM_INT_STATUS SDLM_MHCH_Resume(void);

SDLM_INT_STATUS SDLM_MHCH_HandleEvents(void *event_payload);

void SDLM_MHCH_EventHandler(void *event_payload);

SDLM_MHCH_INT_SESSION_STATE SDLM_mhch_GetSessionState(void);

uint32_t SDLM_mhch_GetCurrentMediaConnection(void);

void SDLM_mhch_UpdateMWState(void);

/*! @} */

#endif /* __INC_SDLM_MHCH__*/


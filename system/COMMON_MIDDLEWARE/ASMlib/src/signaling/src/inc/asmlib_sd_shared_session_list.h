/*
  ===========================================================================
  Copyright (c) NDS Limited 2006
  
  P R O P R I E T A R Y  & C O N F I D E N T I A L
  
  The copyright of this code and related documentation together with
  any other associated intellectual property rights are vested in
  NDS Limited and may not be used except in accordance with the terms
  of the licence that you have entered into with NDS Limited.
  Use of this material without an express licence from NDS Limited
  shall be an infringement of copyright and any other intellectual
  property rights that may be incorporated with this material.
  ===========================================================================
*/

/** 
 * @addtogroup SD_SHARED_SESSION_LIST_DESCRIPTION
 * The following is the high level description of SD Session List.
 *  @{
 *    Manager of sessions.
 *
 * @author  Keren Tal
 * @version 1.0.0 
 * @date    9/11/2008
 *
 * @brief  Module handles a static array of sessions
*/
/** @}
 * End of group belonging
 */

#ifndef SHARED_SESSION_LIST_H
#define SHARED_SESSION_LIST_H

/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */

/* project include files */
#include "asmlib_sd.h"

/*****************************************************************************\
  \Definitions
\*****************************************************************************/
/** @addtogroup SD_DATATYPES
 * The following typedefs and definitions belong to group SD_DATATYPES
 *  @{
 */

typedef struct _SD_SHARED_SESSION SD_SHARED_SESSION;

/** @}
 * End of group belonging
 */

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/
/** @addtogroup SD_SHARED_SESSION_LIST
 * The following public functions are part of SD_API group.
 *  @{
 */


/** 
 * @brief Initiate the session list 
 * 
 * @return XSTATUS_OK - success
 *         XSTATUS_ERROR - Otherwise
 * 
 * @temporal synchronous, immediate 
 * @sa SD_SHARED_SESSION_LIST_Term
 */
SYSTEM_STATUS SD_SHARED_SESSION_LIST_Init(void);

/** 
 * @brief terminate this module
 * @pre SD_SHARED_SESSION_LIST_Init
 * 
 * @return XSTATUS_OK - success
 *         XSTATUS_ERROR - otherwise
 * 
 * @temporal synchronous, immediate 
 * @sa SD_SHARED_SESSION_LIST_Init
 */
SYSTEM_STATUS SD_SHARED_SESSION_LIST_Term(void);

/** 
 * @brief return new session handle
 * @pre SD_SHARED_SESSION_LIST_Init
 * 
 * @param pp_session returned pointer to valid session.
  * @param hSharedSession shared session handle to be used in new session.
 * 
 * @return XSTATUS_OK - success to allocate new session
 *         XSTATUS_ERROR - otherwise. pp_session will be null. 
 *
 * @temporal synchronous, immediate
 * @sa SD_SHARED_SESSION_LIST_DeleteSession
 */
SYSTEM_STATUS SD_SHARED_SESSION_LIST_NewSession(SD_SHARED_SESSION  **pp_session,
                                                ASMLIB_SHARED_SESSION_HANDLE hSharedSession);

/** 
 * @brief deletes a session from the list. Close the session and 
 *        invalidate it's entry in the sessions array
 * @pre SD_SHARED_SESSION_LIST_NewSession
 * 
 * @param p_session pointer to session onject to delete
 * 
 * @return XSTATUS_OK - success to allocate new session
 *         XSTATUS_ERROR - otherwise. pp_session will be null. 
 *
 * @temporal synchronous, immediate
 * @sa SD_SHARED_SESSION_LIST_NewSession
 */
SYSTEM_STATUS SD_SHARED_SESSION_LIST_DeleteSession(SD_SHARED_SESSION *p_session);

/** 
 * @brief search for session in session list that contains the given xcon.
 * @pre   SD_SHARED_SESSION_LIST_Init, num sessions in list is not 0.
 *
 * @param xcons the xcon to search by.
 * 
 * @return NULL - session not found.
 *         SD_SHARED_SESSION * - pointer to the session that was found.
 * 
 * @temporal synchronous, immediate
 * @sa SD_SHARED_SESSION_LIST_GetSessionByXconList
 */
SD_SHARED_SESSION *SD_SHARED_SESSION_LIST_GetSharedSessionByConnSession(ASM_COMMON_SESSION_HANDLE session);

/** 
 * @brief search for shared session in session list with given shared session handle.
 * @pre   SD_SHARED_SESSION_LIST_Init, num sessions in list is not 0.
 *
 * @param xcons the xcon to search by.
 * 
 * @return NULL - session not found.
 *         SD_SHARED_SESSION * - pointer to the session that was found.
 * 
 * @temporal synchronous, immediate
 * @sa SD_SHARED_SESSION_LIST_GetSessionByXconList
 */
SD_SHARED_SESSION *SD_SHARED_SESSION_LIST_GetSharedSessionByHandle(ASMLIB_SHARED_SESSION_HANDLE hSharedSession);
/** 
 * @brief search for shared session index in session list with given shared session handle.
 * @pre   SD_SHARED_SESSION_LIST_Init, num sessions in list is not 0.
 *
 * @param hSharedSession the shared session handle to search.
  * @param pIdx returned idx in shared session array.
 * 
 * @return ASM_COMMON_STATUS_FAILURE - when shared session handle not found. ASM_COMMON_STATUS_OK - when shared session handle found.
 * 
 * @temporal synchronous, immediate
 * @sa SD_SHARED_SESSION_LIST_GetSharedSessionByHandle
 */
SYSTEM_STATUS SD_SHARED_SESSION_LIST_GetSharedSessionIndexByHandle(ASMLIB_SHARED_SESSION_HANDLE hSharedSession,
                                                                   uint32_t *pIdx);
/** @}
 * End of group belonging
 */

#endif /* SHARED_SESSION_LIST_H */



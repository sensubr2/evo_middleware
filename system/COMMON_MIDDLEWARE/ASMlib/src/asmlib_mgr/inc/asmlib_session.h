/*
   Copyright (c) NDS Limited 2009
   P R O P R I E T A R Y  & C O N F I D E N T I A L
   The copyright of this code and related documentation together with
   any other associated intellectual property rights are vested in
   NDS Limited and may not be used except in accordance with the terms
   of the license that you have entered into with NDS Limited.
   Use of this material without an express license from NDS Limited
   shall be an infringement of copyright and any other intellectual
   property rights that may be incorporated with this material.
*/

#ifndef _ASMLIB_SESSION_H_
#define _ASMLIB_SESSION_H_

/**
@mainpage ASMLIB - ASMLIB ICD Main Page
*/

/** 
* @defgroup ASMLIB_Session Interface
* @addtogroup ASMLIB_Session  
*		  This provides the ASMLIB Session Interface.
*		  The following component interface belongs to the Media Services Group, as described in the system architecture document.
*	  @{
*/
/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */
#include "nds/xstd.h"

/* project include files */
#include "asm_common.h"
#include "asmlib_common.h"
/*****************************************************************************\
  \Definitions
\*****************************************************************************/

typedef enum _ASM_SESSION_EVENT_TYPE 
{
	ASM_SESSION_EVENT_TYPE_UNDEF = 0x0, /*!< @brief Undef This value is invalid */

	ASM_SESSION_EVENT_TYPE_SPLICE_EVENT = 0x1, /*!< @brief Splice event */
	ASM_SESSION_EVENT_TYPE_INDEX_EVENT = 0x2, /*!< @brief Substitution Index event */
	ASM_SESSION_EVENT_TYPE_RULES_EVENT = 0x4, /*!< @brief Substitution Rules event */
	ASM_SESSION_EVENT_TYPE_INTERRUPT_EVENT = 0x8, /*!< @brief Reserved for future use */

	ASM_SESSION_EVENT_TYPE_LAST = 0x20 /*!< @brief Last. This value is invalid and should not be used */
} ASM_SESSION_EVENT_TYPE;

typedef enum _ASM_INDEX_EVENT_TYPE
{
	ASM_INDEX_EVENT_TYPE_UNDEF = 0,
	ASM_INDEX_EVENT_TYPE_RASP_EVENT,
	ASM_INDEX_EVENT_TYPE_APPEND_EVENT,
	ASM_INDEX_EVENT_TYPE_LAST
} ASM_INDEX_EVENT_TYPE;

typedef enum _ASMLIB_SESSION_EXCEPTION_TYPE
{
	E_ASMLIB_SESSION_EXCEPTION_TYPE_NONE,
	E_ASMLIB_SESSION_EXCEPTION_TYPE_MDI,
	E_ASMLIB_SESSION_EXCEPTION_TYPE_SIGNAL_LOSS,
	E_ASMLIB_SESSION_EXCEPTION_TYPE_MSSI_OVERFLOW,
	E_ASMLIB_SESSION_EXCEPTION_TYPE_INVALID_SERVICE_COMP,
	
	E_ASMLIB_SESSION_EXCEPTION_TYPE_LAST
}ASMLIB_SESSION_EXCEPTION_TYPE;

/************************************************************************/
/*							ASMLIB Session APIs                         */
/************************************************************************/

/*===========================================================================*/
/**  @brief Initialize the interface.
*
*  @retval #ASMLIB_STATUS_OK if completed successfully, other status value if an error occurred.
*
*/
SYSTEM_STATUS ASMLIB_SESSION_Init(void);
/*===========================================================================*/

/*===========================================================================*/
/**  @brief Terminate the interface.
*
*  @retval #ASMLIB_STATUS_OK if completed successfully, other status value if an error occurred.
*
*/
SYSTEM_STATUS ASMLIB_SESSION_Terminate(void);
/*===========================================================================*/

/*===========================================================================*/
/**  @brief Creates a new session with ASM as a consequence of a new job being 
* \n started by the middleware. 
*
*  @param[out] phSession Points to a handle assigned by ASM that identifies this session.
*  \n All access to the playlist associated with this session is accessed through this handle.
*  @retval #ASM_COMMON_SESSION_STATUS_OK if completed successfully, other status value if an error occurred.
*
*  @pre None
*  @post A new session is created between MPL and ASM.
*/
SYSTEM_STATUS ASMLIB_SESSION_Create(ASM_COMMON_SESSION_HANDLE *phSession/* \XRPC OUT */);
/*===========================================================================*/

/*===========================================================================*/
/**  @brief Runs the ASM session - creates substitution objects and starts 
*		to listen for signalling 
*
*  @param[in] hSession ASM session handle.
*  @retval #ASM_COMMON_SESSION_STATUS_OK if completed successfully, other status value if an error occurred.
*/
SYSTEM_STATUS ASMLIB_SESSION_Prepare(ASM_COMMON_SESSION_HANDLE hSession/* \XRPC IN  */);
/*===========================================================================*/

/*===========================================================================*/
/**  @brief Runs the ASM session - runs the session in ASMLIB, the signalling 
*			can be received and processed for the session
*
*  @param[in] hSession ASM session handle.
*  @retval #ASM_COMMON_SESSION_STATUS_OK if completed successfully, other status value if an error occurred.
*/
SYSTEM_STATUS ASMLIB_SESSION_Run(ASM_COMMON_SESSION_HANDLE hSession/* \XRPC IN  */);
/*===========================================================================*/

/*===========================================================================*/
/**  @brief Stops the ASM session - stops the session in ASMLIB, the signalling 
*			cannot be processed for the session
*
*  @param[in] hSession ASM session handle.
*  @retval #ASM_COMMON_SESSION_STATUS_OK if completed successfully, other status value if an error occurred.
*/
SYSTEM_STATUS ASMLIB_SESSION_Stop(ASM_COMMON_SESSION_HANDLE hSession/* \XRPC IN  */);
/*===========================================================================*/

/*===========================================================================*/
/**  @brief Handles exception state 
*
*  @param[in] hSession ASM session handle.
*  @param[in] exceptionType	exception type founded
*  @retval #ASM_COMMON_SESSION_STATUS_OK if completed successfully, other status value if an error occurred.
*/
SYSTEM_STATUS ASMLIB_SESSION_ExceptionFound(ASM_COMMON_SESSION_HANDLE		hSession/* \XRPC IN  */,
											ASMLIB_SESSION_EXCEPTION_TYPE	exceptionType/* \XRPC IN  */);
/*===========================================================================*/

/*===========================================================================*/
/**  @brief Free the ASM session data - destroys a playlist and signalling session 
*
*  @param[in] hSession ASM session handle.
*  @param[in] pCallback Callback to notify about completion of the request
*  @param[in] pUserData Pointer to a user specific data
*  @retval #ASM_COMMON_SESSION_STATUS_OK if completed successfully, other status value if an error occurred.
*/
SYSTEM_STATUS ASMLIB_SESSION_Free(ASM_COMMON_SESSION_HANDLE hSession/* \XRPC IN  */, 
								  ASM_COMMON_SESSION_COMPLETION_CALLBACK pCallback/* \XRPC IN  */,
								  void* pUserData/* \XRPC IN  */);
/*===========================================================================*/

/*===========================================================================*/
/**  @brief Destroys an existing session with ASM as a consequence of a 
*		job being stopped by the middleware. 
*
*  @param[in] hSession ASM session handle.
*  @param[in] hSharedSession ASM shared session handle
*  @retval #ASM_COMMON_SESSION_STATUS_OK if completed successfully, other status value if an error occurred.
*
*/
SYSTEM_STATUS ASMLIB_SESSION_Destroy(ASM_COMMON_SESSION_HANDLE 		hSession,/* \XRPC IN  */
									 ASMLIB_SHARED_SESSION_HANDLE	hSharedSession /* \XRPC IN  */);
/*===========================================================================*/

/*===========================================================================*/
/**  @brief Notifies ASMLIB that a new (MPEG countdown) index arrived
* 
*  @param[in] hSession ASM session handle.
*  @param[in] nIndexTimeOffset pts of the index. 
*  @param[in] nPacketNumber packet number 
*
*  @retval #ASM_COMMON_SESSION_STATUS_OK if completed successfully 
*
*/
SYSTEM_STATUS ASMLIB_SESSION_ProcessIndexData(ASM_COMMON_SESSION_HANDLE hSession/* \XRPC IN  */, 
											  ASM_INDEX_EVENT_TYPE eEventType, /* \XRPC IN  */
											  xint64_t nIndexTimeOffset/* \XRPC IN  */,
											  xint64_t nPacketNumber/* \XRPC IN  */);
/*===========================================================================*/

/*===========================================================================*/
/**  @brief Notifies ASMLIB that a new SCTE35 section arrived
* 
*  @param[in] hSession ASM session handle.
*  @param[in] eEventType signal type (rules/splice)
*  @param[in] pSectionData Pointer to the section data
*  @param[in] nSectionLength Length of the retrieved data
*
*  @retval #ASM_COMMON_SESSION_STATUS_OK if completed successfully 
*
*/
SYSTEM_STATUS ASMLIB_SESSION_ProcessSectionData(ASM_COMMON_SESSION_HANDLE hSession/* \XRPC IN  */,
												ASM_SESSION_EVENT_TYPE eEventType/* \XRPC IN  */,
												uint8_t *pSectionData/* \XRPC IN  */, 
												uint32_t nSectionLength/* \XRPC IN  */);
/*===========================================================================*/

/*===========================================================================*/
/**  @brief Suspends any further substitution and processing of splice/rules data in the session
*
*     NOTE: Any stored splice or rules information, which was not processed yet will be discarded
*
*  @param[in] hSession ASM session handle.
*  @retval #ASM_COMMON_SESSION_STATUS_OK if completed successfully, other status value if an error occurred.
*
*/
SYSTEM_STATUS ASMLIB_SESSION_Suspend(ASM_COMMON_SESSION_HANDLE hSession);
/*===========================================================================*/

/*===========================================================================*/
/**  @brief Resumes any further substitution and processing of splice/rules data in the session
*
*  @param[in] hSession ASM session handle.
*  @retval #ASM_COMMON_SESSION_STATUS_OK if completed successfully, other status value if an error occurred.
*
*/
SYSTEM_STATUS ASMLIB_SESSION_Resume(ASM_COMMON_SESSION_HANDLE hSession);
/*===========================================================================*/

/*===========================================================================*/
/**  @brief Support playlist for a record session
*
*	NOTE: The API is valid ONLY for Record ASM session.
*
*  @param[in] hSession ASM RECORD session handle.
*  @param[in] bPlaylistSupport True if playlist must be supported for the session, false otherwise
*  @retval #ASM_COMMON_SESSION_STATUS_OK if completed successfully, other status value if an error occurred.
*/
SYSTEM_STATUS ASMLIB_SESSION_SetRBSupport(ASM_COMMON_SESSION_HANDLE hSession,
										  bool bRBSupport);
/*===========================================================================*/


/*===========================================================================*/
/**  @brief Disconnects a RB playback session from a source record session
*
*  @param[in] hSession ASM RB PLAYBACK session handle.
*  @retval #ASM_COMMON_SESSION_STATUS_OK if completed successfully, other status value if an error occurred.
*/
SYSTEM_STATUS ASMLIB_SESSION_DisconnectSourceSession(ASM_COMMON_SESSION_HANDLE hSession);

/* @} */

#endif      /* _ASMLIB_SESSION_H_ */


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

#ifndef _ASM_MPL_SESSION_H_
#define _ASM_MPL_SESSION_H_
/**
@mainpage ASM - ASM MPL SESSION ICD Main Page
*/

/** 
* @defgroup ASM_MPL_Session Interface
* @addtogroup ASM_MPL_Session
*		  This provides the ASM Middleware Porting Layer Session Interface.
*		  The following component interface belongs to the Media Services Group, as described in the system architecture document.
*	  @{
*/
/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */
#include "nds/xstd.h"
#include "system_common.h"
#include "systemlocator.h"
/* Commented pcat_view.h for resoving compilation isses. Need to check further */
#if 0
#include "pcat_view.h"
#endif
#include "mcm_common.h"
#include "systemobject_common.h"
#include "systemutil_ctx.h"

/* project include files */
#include "asm_types.h"
#include "asm_common.h"
#include "asm_event.h"
#include "asmlib_session.h"
#ifndef DISABLE_SFM_DEPENDENCY
#include "sfm_api_mpeg.h"
/* included the file to resolve unknown type name 'SFM_API_SESSION_SECTION_LISTENER. */
#include "sfm_api_session.h"
#endif

/*****************************************************************************\
  \Definitions
\*****************************************************************************/

typedef uint32_t ASM_SHARED_SESSION_HANDLE;

#define ASM_SHARED_SESSION_HANDLE_INVALID		(0xFFFFFFFF)

#define ASM_MPL_MAX_SHARED_SESSIONS (5U)

#define ASM_MPL_SESSION_DATA_FLAG_SESSION_TYPE_ON (0x01u)
#define ASM_MPL_SESSION_DATA_FLAG_MCM_HANDLE_ON (0x02u)
#define ASM_MPL_SESSION_DATA_FLAG_VIDEO_PID_ON (0x04u)

typedef struct _ASM_MPL_SESSION
{
	ASM_TYPES_SESSION_TYPE m_eSessionType;
	MCM_MEDIACONN_HANDLE m_hMediaConnection;
	uint32_t m_nVideoPID;
	uint32_t m_eFlags; 
}ASM_MPL_SESSION;

/************************************************************************/
/*							ASM MPL SESSION APIs                        */
/************************************************************************/

/*===========================================================================*/
/**  @brief Initializes ASM MPL Session module 
*
*  @retval #ASM_COMMON_SESSION_STATUS_OK if completed successfully, other status value if an error occurred.
*/
SYSTEM_STATUS ASM_MPL_Session_Init(SYSTEMUTIL_CTX_Context hContext,
								   MEMMAN_API_MemoryPoolHandle* phMemoryPool);
/*===========================================================================*/

/*===========================================================================*/
/**  @brief Terminates ASM MPL Session module 
*
*  @retval #ASM_COMMON_SESSION_STATUS_OK if completed successfully, other status value if an error occurred.
*/
SYSTEM_STATUS ASM_MPL_Session_Term(void);
/*===========================================================================*/

/*===========================================================================*/
/**  @brief Creates a new parameters bag 
*
*  @param[out] phSessionPBag Points to a handle assigned by ASM MPL for this session PBag.
*  @retval #ASM_COMMON_SESSION_STATUS_OK if completed successfully, other status value if an error occurred.
*
*  @pre None
*  @post A new session is created between MPL and ASM.
*/
SYSTEM_STATUS ASM_MPL_Session_PBagCreate(ASM_TYPES_SESSION_PBAG_HANDLE* phSessionPBag);
/*===========================================================================*/

/*===========================================================================*/
/**  @brief Sets a session type to the given parameter bag 
*
*  @param[in] hSessionPBag Session parameter bag handle
*  @param[in] eSessionType Session type
*  @retval #ASM_COMMON_SESSION_STATUS_OK if completed successfully, other status value if an error occurred.
*/
SYSTEM_STATUS ASM_MPL_Session_PBagSetSessionType(ASM_TYPES_SESSION_PBAG_HANDLE hSessionPBag,
												 ASM_TYPES_SESSION_TYPE eSessionType);
/*===========================================================================*/

/*===========================================================================*/
/**  @brief Sets a source locator to the given parameter bag 
*
*  @param[in] hSessionPBag Session parameter bag handle
*  @param[in] hSourceLocator Source service locator for Live and Record, VFile locator for playback
*  @retval #ASM_COMMON_SESSION_STATUS_OK if completed successfully, other status value if an error occurred.
*/
SYSTEM_STATUS ASM_MPL_Session_PBagSetSource(ASM_TYPES_SESSION_PBAG_HANDLE hSessionPBag,
											SYSTEMLOCATOR_Handle hSourceLocator);
/*===========================================================================*/

/*===========================================================================*/
/**  @brief Sets a PCAT object to the given parameter bag 
*
*  @param[in] hSessionPBag Session parameter bag handle
*  @param[in] nPCatObjectID Identifier of the object in the PCAT database
*  @retval #ASM_COMMON_SESSION_STATUS_OK if completed successfully, other status value if an error occurred.
*/
SYSTEM_STATUS ASM_MPL_Session_PBagSetPCatEntry(ASM_TYPES_SESSION_PBAG_HANDLE hSessionPBag,
											   PCAT_VIEW_OBJECT_ID nPCatObjectID);
/*===========================================================================*/

/*===========================================================================*/
/**  @brief Sets a Shrec destination locator of recording to the given parameter bag 
*
*  @param[in] hSessionPBag Session parameter bag handle
*  @param[in] hShrecLocator The Shrec locator of the recording
*  @retval #ASM_COMMON_SESSION_STATUS_OK if completed successfully, other status value if an error occurred.
*/

SYSTEM_STATUS ASM_MPL_Session_PBagSetShrec(ASM_TYPES_SESSION_PBAG_HANDLE hSessionPBag,
										   SYSTEMLOCATOR_Handle hShrecLocator);
/*===========================================================================*/

/*===========================================================================*/
/**  @brief Sets a source RB session for a RB playback session.
*
*  @param[in] hSessionPBag Session parameter bag handle
*  @param[in] hRbRecordSession The RB source session of the playback
*  @retval #ASM_COMMON_SESSION_STATUS_OK if completed successfully, other status value if an error occurred.
*/
SYSTEM_STATUS ASM_MPL_Session_PBagSetRbSource(ASM_TYPES_SESSION_PBAG_HANDLE  hSessionPBag,
											  ASM_COMMON_SESSION_HANDLE	     hRbRecordSession);
/*===========================================================================*/

/*===========================================================================*/
/**  @brief Sets SCI SYSTEMOBJECT.
*
*  @param[in] hSessionPBag Session parameter bag handle
*  @param[in] hSCI A handle for the SCI SYSTEMOBJECT
*  @retval #ASM_COMMON_SESSION_STATUS_OK if completed successfully, other status value if an error occurred.
*/
SYSTEM_STATUS ASM_MPL_Session_PBagSetSCISystemObject(ASM_TYPES_SESSION_PBAG_HANDLE  hSessionPBag,
                                                                                      SYSTEMOBJECT_HANDLE hSCI);
/*===========================================================================*/

/*===========================================================================*/
/**  @brief Destroys a parameters bag 
*
*  @param[in] hSessionPBag PBag handle
*  @retval #ASM_COMMON_SESSION_STATUS_OK if completed successfully, other status value if an error occurred.
*/
SYSTEM_STATUS ASM_MPL_Session_PBagDestroy(ASM_TYPES_SESSION_PBAG_HANDLE hSessionPBag);
/*===========================================================================*/

typedef void (*ASM_INDEX_EVENT_CALLBACK)(ASM_COMMON_SESSION_HANDLE hSession, 
										 ASM_INDEX_EVENT_TYPE eEventType,
										 xint64_t nIndexTimeOffset, 
										 xint64_t nPacketNumber);
/*===========================================================================*/
/**  @brief Creates a new session with ASM as a consequence of a new job being 
* \n started by the middleware. 
*
*  @param[in] eSessionType Identifies if the session belongs to a live, record or playback job.
*  @param[in] hPBag handle to a PBag, which contains data that has meaning to the middleware and is opaque to ASM. 
*  @param[in] pSectionListener points to a Section listener callback of requests related to the SFM session. 
*  @param[in] pStateListener points to a State listener callback of the related SFM session. 
*  \n All access to the playlist associated with this session is accessed through this handle.
*  @retval #ASM_COMMON_SESSION_STATUS_OK if completed successfully, other status value if an error occurred.
*
*  @pre None
*  @post A new session is created between MPL and ASM.
*/
SYSTEM_STATUS ASM_MPL_Session_Store(ASM_COMMON_SESSION_HANDLE hSession,
									ASM_TYPES_SESSION_PBAG_HANDLE hPBag,
									ASM_SFM_SESSION_SECTION_LISTENER pSectionListener,
									ASM_SFM_SESSION_STATE_LISTENER pStateListener,
									ASM_INDEX_EVENT_CALLBACK pIndexEventListener);
/*===========================================================================*/

/*===========================================================================*/
/**  @brief Attaches a specific connection to an existing session.
*
*  @param[in] hSession ASM session handle.
*  @param[in] hMediaConnection Media Connection handle. 
*  @retval #ASM_COMMON_SESSION_STATUS_OK if completed successfully, other status value if an error occurred.
*
*/
SYSTEM_STATUS ASM_MPL_Session_Attach(ASM_COMMON_SESSION_HANDLE hSession,
									 MCM_MEDIACONN_HANDLE hMediaConnection);
/*===========================================================================*/

/*===========================================================================*/
/**  @brief Destroys an existing session with ASM as a consequence of a job being stopped by the middleware. 
*
*	NOTE! The function is executed asynchronously. The completion call back will notify about operation completion
*
*  @param[in] hSession ASM session handle.
*  @param[in] pCallback Completion callback. Can be NULL if no completion notification is required to the client.
*  @param[in] pUserData User data. Can be NULL.
*  @retval #ASM_COMMON_SESSION_STATUS_OK if completed successfully, other status value if an error occurred.
*
*/
SYSTEM_STATUS ASM_MPL_Session_Destroy(ASM_COMMON_SESSION_HANDLE hSession,
									  ASM_COMMON_SESSION_COMPLETION_CALLBACK pCallback,
									  void* pUserData);
/*===========================================================================*/

/*===========================================================================*/
/**  @brief Returns session handle appropriate to a given connection handle. 
*
*  @param[in] hMediaConnection connection handle.
*  @param[out] phSession found ASM session handle.
*  @retval #ASM_COMMON_SESSION_STATUS_OK if completed successfully, other status value if an error occurred.
*
*/
SYSTEM_STATUS ASM_MPL_Session_Find(MCM_MEDIACONN_HANDLE hMediaConnection,
								   ASM_COMMON_SESSION_HANDLE* phSession);
/*===========================================================================*/

/*===========================================================================*/
/**  @brief Returns connection handle appropriate to a given session handle. 
*
*  @param[in] hSession ASM session handle.
*  @param[out] phMediaConnection  found Media Connection handle.
*  @retval #ASM_COMMON_SESSION_STATUS_OK if completed successfully, other status value if an error occurred.
*
*/
/*===========================================================================*/
SYSTEM_STATUS ASM_MPL_Session_FindMediaConnection(ASM_COMMON_SESSION_HANDLE hSession, MCM_MEDIACONN_HANDLE *phMediaConnection);

/**  @brief Returns session handle appropriate to a given SFM Session handle. 
*
*  @param[in] hSfmHandle SFM Session handle.
*  @param[out] phSession found ASM session handle.
*  @retval #ASM_COMMON_SESSION_STATUS_OK if completed successfully, other status value if an error occurred.
*
*/
SYSTEM_STATUS ASM_MPL_Session_FindBySfmHandle(ASM_SFM_SESSION_HANDLE hSfmHandle,
											  ASM_COMMON_SESSION_HANDLE* phSession);
/*===========================================================================*/

/*===========================================================================*/
/**  @brief Processes the stream info for a given session
*
*  @param[in] hSession ASM session handle.
*  @param[in] sysObject	system object handle
*  @param[out] pExceptionType	exception type, if found
*  @retval #ASM_COMMON_SESSION_STATUS_OK if completed successfully, other status value if an error occurred.
*
*/
SYSTEM_STATUS ASM_MPL_Session_ProcessStreamInfo(ASM_COMMON_SESSION_HANDLE		hSession,
												SYSTEMOBJECT_HANDLE				sysObject,
												ASMLIB_SESSION_EXCEPTION_TYPE	*pExceptionType);
/*===========================================================================*/


/*===========================================================================*/
/**  @brief Prepares session for running
*
*  @param[in] hSession ASM session handle.
*  @retval #ASM_COMMON_SESSION_STATUS_OK if completed successfully, other status value if an error occurred.
*
*/
SYSTEM_STATUS ASM_MPL_Session_Prepare(ASM_COMMON_SESSION_HANDLE hSession);
/*===========================================================================*/

/*===========================================================================*/
/**  @brief Runs the ASM session
*
*	NOTE: means the attached connection is runnig and can be used
*
*  @param[in] hSession ASM session handle.
*  @retval #ASM_COMMON_SESSION_STATUS_OK if completed successfully, other status value if an error occurred.
*
*/
SYSTEM_STATUS ASM_MPL_Session_Run(ASM_COMMON_SESSION_HANDLE hSession);
/*===========================================================================*/

/*===========================================================================*/
/**  @brief Resumes the ASM session
*
*	NOTE: means the client, who created the session allows to resume its execution
*
*  @param[in] hSession ASM session handle.
*  @retval #ASM_COMMON_SESSION_STATUS_OK if completed successfully, other status value if an error occurred.
*
*/
SYSTEM_STATUS ASM_MPL_Session_Resume(ASM_COMMON_SESSION_HANDLE hSession);
/*===========================================================================*/

/*===========================================================================*/
/**  @brief Suspends the ASM session. Is called when the client, who created 
*	the session want to suspend the session activities.
*
*  @param[in] hSession ASM session handle.
*  @retval #ASM_COMMON_SESSION_STATUS_OK if completed successfully, other status value if an error occurred.
*
*/
SYSTEM_STATUS ASM_MPL_Session_Suspend(ASM_COMMON_SESSION_HANDLE hSession);
/*===========================================================================*/

/*===========================================================================*/
/**  @brief Stops the ASM session. Should be called on MCM connection stop.
*
*  @param[in] hSession ASM session handle.
*  @retval #ASM_COMMON_SESSION_STATUS_OK if completed successfully, other status value if an error occurred.
*
*/
SYSTEM_STATUS ASM_MPL_Session_Stop(ASM_COMMON_SESSION_HANDLE hSession);
/*===========================================================================*/

/*===========================================================================*/
/**  @brief Closes the ASM session. Should be called on MCM connection close.
*
*  @param[in] hSession ASM session handle.
*  @retval #ASM_COMMON_SESSION_STATUS_OK if completed successfully, other status value if an error occurred.
*
*/
SYSTEM_STATUS ASM_MPL_Session_Free(ASM_COMMON_SESSION_HANDLE hSession);
/*===========================================================================*/

/*===========================================================================*/
/**  @brief Gets ASM Session type for a specified session
*
*  @param[in] hSession ASM session handle.
*  @param[out] pData pointer to returned ASM data.
*  @retval #ASM_COMMON_SESSION_STATUS_OK if completed successfully, other status value if an error occurred.
*
*/
 SYSTEM_STATUS ASM_MPL_Session_GetData(ASM_COMMON_SESSION_HANDLE hSession, 
									  ASM_MPL_SESSION* pData);
/*===========================================================================*/
/*===========================================================================*/
/**  @brief Gets Pointer to vfile locator for a specified session
*
*  @param[in] hSession ASM session handle.
*  @param[out] pSourceLocator pointer to returned ASM data.
*  @retval #ASM_COMMON_SESSION_STATUS_OK if completed successfully, other status value if an error occurred.
*
*/
SYSTEM_STATUS ASM_MPL_Session_GetSourceLocator(ASM_COMMON_SESSION_HANDLE hSession, 
									  SYSTEMLOCATOR_Handle** pSourceLocator);
/*===========================================================================*/
/*===========================================================================*/
/**  @brief Gets ASM event type for a specified SFM request
*
*  @param[in] hSession ASM session handle.
*  @param[in] hSectionRequest Section request handle.
*  @param[out] peAsmEventType pointer to returned ASM event type.
*  @retval #ASM_COMMON_SESSION_STATUS_OK if completed successfully, other status value if an error occurred.
*
*/
SYSTEM_STATUS ASM_MPL_Session_GetSectionType(ASM_COMMON_SESSION_HANDLE hSession, 
											 ASM_SFM_SECTION_REQUEST_HANDLE hSectionRequest,
											 ASM_SESSION_EVENT_TYPE* peAsmEventType);
/*===========================================================================*/

/*===========================================================================*/
/**  @brief Receives an async message
*
*  @param[in] eEventType Event type of the message
*  @param[in] payload Message payload
*  @param[out] payload_size size of payload
*  @retval #ASM_COMMON_SESSION_STATUS_OK if completed successfully, other status value if an error occurred.
*
*/
SYSTEM_STATUS ASM_MPL_Session_ReceiveMessage(ASM_EVENT_TYPE eEventType, 
											 uint32_t* payload, 
											 uint32_t payload_size);
/*===========================================================================*/

/*===========================================================================*/
/**  @brief Updates current subscription status of MPL
*
*  @param[in] eNewSubscriptionStatus New subscription status of Dynamic
*  @retval #ASM_COMMON_SESSION_STATUS_OK if completed successfully, other status value if an error occurred.
*
*/
SYSTEM_STATUS ASM_MPL_SESSION_SetStatus(ASMLIB_SUBSCRIPTION_STATUS eNewSubscriptionStatus);
/*===========================================================================*/

/*===========================================================================*/
/**  @brief Get last record start position
*  @param[in] hSession ASM session handle.
*  @param[out] positionTime last start position.
*  @retval #ASM_COMMON_SESSION_STATUS_OK if completed successfully, other status value if an error occurred.
*
*/
SYSTEM_STATUS ASM_MPL_Session_GetLastStartPosition(ASM_COMMON_SESSION_HANDLE hSession, 
														  xint64_t *positionTime);
/*===========================================================================*/

/*===========================================================================*/
/**  @brief Update the supplied SCI for the ASM session
*  @param[in] hSession ASM LIVE session handle.
*  @param[in] hSCI A handle for the SCI SYSTEMOBJECT
*  @retval #ASM_COMMON_SESSION_STATUS_OK if completed successfully, other status value if an error occurred.
*
*/
SYSTEM_STATUS ASM_MPL_Session_UpdateLiveSessionSCI(ASM_COMMON_SESSION_HANDLE hSession,
                                                                                  SYSTEMOBJECT_HANDLE hSCI);

/*===========================================================================*/
/**  @brief Gets the service locator Live, RB playback and Playback session
*  @param[in] hSession ASM RECORD session handle.
*  @param[in] *pSourceLocator: Service locator of the Live,RB,Playback session
*  @retval #ASM_COMMON_SESSION_STATUS_OK if completed successfully, other status value if an error occurred.
*/
SYSTEM_STATUS ASM_MPL_Session_GetSourceLocatorFromSession(ASM_COMMON_SESSION_HANDLE hSession,
                                                          SYSTEMLOCATOR_Handle* pSourceLocator);
/*===========================================================================*/

/*===========================================================================*/
/**  @brief Creates a new session with ASM as a consequence of a new job being started by the middleware.
*
*  @param[in] hSession Identifies if the session belongs to a live, record or playback job.
*  @param[in] hPBag handle to a PBag, which contains data that has meaning to the middleware and is opaque to ASM.
*
*  @retval #ASM_COMMON_SESSION_STATUS_OK on successful completion
*  @retval #ASM_COMMON_SESSION_STATUS_FAILURE on any other failure
*/
SYSTEM_STATUS ASM_MPL_Session_Store_Ex(ASM_COMMON_SESSION_HANDLE hSession,
                                       ASM_TYPES_SESSION_PBAG_HANDLE hPBag);
/*===========================================================================*/

/*===========================================================================*/
/**
* @brief Provides the user with a pointer to an SFM section.
*
* Allows the client to retrieve section data. The size of data is returned in @a *section_length and a pointer to the data
* is returned in @a *section_data. Returns #ASM_COMMON_SESSION_STATUS_OK if section data is retrieved successfully, otherwise returns
* #ASM_COMMON_SESSION_STATUS_FAILURE. The data is available until ASM_MPL_Session_DeleteSFMSectionData() is called.
*
* @note This function must never be called from within the context of an SFM callback.
*
* @param[in] hSectionRequest    The handle of the section request that can be deleted.
* @param[out] section_length   A pointer used to store the length of the retrieved data.
* @param[in] section_data      Address of the pointer used to store pointer to the section data.
*
* @retval #ASM_COMMON_SESSION_STATUS_OK on successful completion
* @retval #ASM_COMMON_SESSION_STATUS_FAILURE on any other failure
*
* @pre The user shall have been informed of the incoming section via the listener function.
*/
SYSTEM_STATUS ASM_MPL_Session_GetSFMSectionData(ASM_SFM_SECTION_REQUEST_HANDLE hSectionRequest,
                                                uint32_t *nSfmSectionLength,
                                                uint8_t **pSfmSectionData);
/*===========================================================================*/

/*===========================================================================*/
/**
* @brief Deletes a previously stored section.
*
* Deletes the section associated to the section_handle. Returns #ASM_COMMON_SESSION_STATUS_OK if
* sucessful, #ASM_COMMON_SESSION_HANDLE_INVALID if the section_handle is invalid.
*
* @note This function must never be called from within the context of an SFM callback.
*
* @param[in] hSectionRequest    The handle of the section request that can be deleted.
*
* @retval #ASM_COMMON_SESSION_STATUS_OK on successful completion
* @retval #ASM_COMMON_SESSION_HANDLE_INVALID if the handle is invalid
* @retval #ASM_COMMON_SESSION_STATUS_FAILURE on any other failure
*
* @pre The user shall have been informed of the incoming section via the listener function.
*/
SYSTEM_STATUS ASM_MPL_Session_DeleteSFMSectionData(ASM_SFM_SECTION_REQUEST_HANDLE hSectionRequest);

/* @} */

#endif      /* _ASM_MPL_SESSION_H_ */


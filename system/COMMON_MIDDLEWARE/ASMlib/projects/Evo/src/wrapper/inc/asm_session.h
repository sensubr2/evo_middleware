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

#ifndef _ASM_SESSION_H_
#define _ASM_SESSION_H_

/** 
* @defgroup ASM_SESSION ASM Session Interface
* @addtogroup ASM_SESSION
*		  This provides the ASM Session Interface.
*		  The following component interface belongs to the Media Services Group, as described in the system architecture document.
*	  @{
*/
/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */
#include "nds/xstd.h"
#include "systemlocator.h"
/* Commented pcat_view.h for resoving compilation issue,Need to check further  */
#if 0
#include "pcat_view.h"
#endif
#include "mcm_common.h"
#include "systemobject_common.h"

/* project include files */
#include "asm_types.h"
#include "asm_common.h"

/*****************************************************************************\
  \Definitions
\*****************************************************************************/
#if 0
/* To resove error: unknown type name 'PCAT_VIEW_OBJECT_ID  */
typedef uint32_t PCAT_VIEW_OBJECT_ID;
#endif

/************************************************************************/
/*							ASM SESSION APIs                            */
/************************************************************************/

/*===========================================================================*/
/**  @brief Initialize the interface.
*
*  @retval #ASM_COMMON_SESSION_STATUS_OK if completed successfully, other status value if an error occurred.
*
*/
SYSTEM_STATUS ASM_SESSION_Init(void);

/*===========================================================================*/
/**  @brief Terminate the interface.
*
*  @retval #ASM_COMMON_SESSION_STATUS_OK if completed successfully, other status value if an error occurred.
*
*/
SYSTEM_STATUS ASM_SESSION_Terminate(void);


/*===========================================================================*/
/**  @brief Creates a new parameters bag 
*
*  @param[out] phSessionPBag Points to a handle assigned by ASM MPL for this session PBag.
*  @retval #ASM_COMMON_SESSION_STATUS_OK if completed successfully, other status value if an error occurred.
*
*  @pre None
*  @post A new session is created between MPL and ASM.
*/
SYSTEM_STATUS ASM_SESSION_PBagCreate(ASM_TYPES_SESSION_PBAG_HANDLE* phSessionPBag);

/*===========================================================================*/
/**  @brief Sets a session type to the given parameter bag 
*
*  @param[in] hSessionPBag Session parameter bag handle
*  @param[in] eSessionType Session type
*  @retval #ASM_COMMON_SESSION_STATUS_OK if completed successfully, other status value if an error occurred.
*/
SYSTEM_STATUS ASM_SESSION_PBagSetSessionType(ASM_TYPES_SESSION_PBAG_HANDLE hSessionPBag,
											 ASM_TYPES_SESSION_TYPE eSessionType);


/*===========================================================================*/
/**  @brief Sets a source locator to the given parameter bag 
*
*  @param[in] hSessionPBag Session parameter bag handle
*  @param[in] hSourceLocator Source service locator for Live and Record, VFile locator for playback
*  @retval #ASM_COMMON_SESSION_STATUS_OK if completed successfully, other status value if an error occurred.
*/
SYSTEM_STATUS ASM_SESSION_PBagSetSource(ASM_TYPES_SESSION_PBAG_HANDLE hSessionPBag,
										SYSTEMLOCATOR_Handle hSourceLocator);


/*===========================================================================*/
/**  @brief Sets a PCAT object to the given parameter bag 
*
*  @param[in] hSessionPBag Session parameter bag handle
*  @param[in] nPCatObjectID Identifier of the object in the PCAT database
*  @retval #ASM_COMMON_SESSION_STATUS_OK if completed successfully, other status value if an error occurred.
*/
SYSTEM_STATUS ASM_SESSION_PBagSetPCatEntry(ASM_TYPES_SESSION_PBAG_HANDLE hSessionPBag,
										   PCAT_VIEW_OBJECT_ID nPCatObjectID);

/*===========================================================================*/
/**  @brief Sets a Shrec destination locator of recording to the given parameter bag 
*
*  @param[in] hSessionPBag Session parameter bag handle
*  @param[in] hShrecLocator The Shrec locator of the recording
*  @retval #ASM_COMMON_SESSION_STATUS_OK if completed successfully, other status value if an error occurred.
*/

SYSTEM_STATUS ASM_SESSION_PBagSetShrec(ASM_TYPES_SESSION_PBAG_HANDLE hSessionPBag,
									   SYSTEMLOCATOR_Handle hShrecLocator);

/*===========================================================================*/
/**  @brief Sets a source recording session
*
*	NOTE: The API is valid ONLY for RB Playback ASM session. 
*
*  @param[in] hSessionPBag Session parameter bag handle
*  @param[in] hRecord Source record session, 
*				which will supply playlist signalling to RB Playback session
*
*  @retval #ASM_COMMON_SESSION_STATUS_OK if completed successfully, other status value if an error occurred.
*/
SYSTEM_STATUS ASM_SESSION_PBagSetSourceRecordSession(ASM_TYPES_SESSION_PBAG_HANDLE hSessionPBag,
													 ASM_COMMON_SESSION_HANDLE hRecord);

/*===========================================================================*/
/**  @brief Sets SCI SYSTEMOBJECT
*
*    NOTE: The API is valid ONLY for Live ASM session.
*
*  @param[in] hSessionPBag Session parameter bag handle
*  @param[in] hSCI A handle for the SCI SYSTEMOBJECT
*
*  @retval #ASM_COMMON_SESSION_STATUS_OK if completed successfully, other status value if an error occurred.
*/
SYSTEM_STATUS ASM_SESSION_PBagSetSCISystemObject(ASM_TYPES_SESSION_PBAG_HANDLE hSessionPBag, SYSTEMOBJECT_HANDLE hSCI); 

/*===========================================================================*/
/**  @brief Destroys a parameters bag 
*
*  @param[in] hSessionPBag PBag handle
*  @retval #ASM_COMMON_SESSION_STATUS_OK if completed successfully, other status value if an error occurred.
*/
SYSTEM_STATUS ASM_SESSION_PBagDestroy(ASM_TYPES_SESSION_PBAG_HANDLE hSessionPBag);

/*===========================================================================*/
/**  @brief Creates a new session with ASM as a consequence of a new job being 
* \n started by the middleware. 
*
*  @param[in] hSessionPBag Handle to a parameter bag, which contains data 
*				that has meaning to the middleware and is opaque to ASM. 
*  @param[out] phSession Points to a handle assigned by ASM that identifies this session.
*  \n All access to the playlist associated with this session is accessed through this handle.
*  @retval #ASM_COMMON_SESSION_STATUS_OK if completed successfully, other status value if an error occurred.
*
*  @pre None
*  @post A new session is created between MPL and ASM.
*/
SYSTEM_STATUS ASM_SESSION_Create(ASM_TYPES_SESSION_PBAG_HANDLE hSessionPBag,
								 ASM_COMMON_SESSION_HANDLE *phSession);


/*===========================================================================*/
/**  @brief Attaches a specific connection to an existing session.
*
*  @param[in] hSession ASM session handle.
*  @param[in] hMediaConnection Media Connection handle. 
*  @retval #ASM_COMMON_SESSION_STATUS_OK if completed successfully, other status value if an error occurred.
*
*/
SYSTEM_STATUS ASM_SESSION_Attach(ASM_COMMON_SESSION_HANDLE hSession,
								 MCM_MEDIACONN_HANDLE hMediaConnection);

/*===========================================================================*/
/**  @brief Destroys an existing session with ASM as a consequence of a job being stopped by the middleware. 
*
*  @param[in] hSession ASM session handle.
*  @param[in] pCallback Client supplied callback notifies asynchronous destroy completion.
*  @param[in] pUserData User supplied data will be returned as on of the aparameters of the above's completion callback
*  @retval #ASM_COMMON_SESSION_STATUS_OK if completed successfully, other status value if an error occurred.
*
*/
SYSTEM_STATUS ASM_SESSION_Destroy(ASM_COMMON_SESSION_HANDLE hSession,
								  ASM_COMMON_SESSION_COMPLETION_CALLBACK pCallback,
								  void* pUserData);

/*===========================================================================*/
/**  @brief Suspends any further substitution and processing of splice/rules data in the session
*
*     NOTE: Any stored splice or rules information, which was not processed yet will be discarded
*
*  @param[in] hSession ASM session handle.
*  @param[in] pCallback Client supplied callback notifies asynchronous destroy completion.
*  @param[in] pUserData User supplied data will be returned as on of the aparameters of the above's completion callback
*  @retval #ASM_COMMON_SESSION_STATUS_OK if completed successfully, other status value if an error occurred.
*
*/
SYSTEM_STATUS ASM_SESSION_Suspend(ASM_COMMON_SESSION_HANDLE hSession,
								  ASM_COMMON_SESSION_COMPLETION_CALLBACK pCallback,
								  void* pUserData);
/*===========================================================================*/

/*===========================================================================*/
/**  @brief Resumes any further substitution and processing of splice/rules data in the session
*
*  @param[in] hSession ASM session handle.
*  @retval #ASM_COMMON_SESSION_STATUS_OK if completed successfully, other status value if an error occurred.
*
*/
SYSTEM_STATUS ASM_SESSION_Resume(ASM_COMMON_SESSION_HANDLE hSession);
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
SYSTEM_STATUS ASM_SESSION_SetRBSupport(ASM_COMMON_SESSION_HANDLE hSession,
									   bool bRBSupport);
/*===========================================================================*/

/*===========================================================================*/
/**  @brief Update the supplied SCI to the ASM session
*
*	NOTE: The API is valid ONLY for LIVE ASM session.
*
*  @param[in] hSession ASM LIVE session handle.
*  @param[in] hSCI A handle for the SCI SYSTEMOBJECT
*  @retval #ASM_COMMON_SESSION_STATUS_OK if completed successfully, other status value if an error occurred.
*/

SYSTEM_STATUS ASM_SESSION_UpdateLiveSessionSCI(ASM_COMMON_SESSION_HANDLE hSession, SYSTEMOBJECT_HANDLE hSCI);

/*===========================================================================*/
SYSTEM_STATUS ASM_SESSION_SetServiceLocator(ASM_COMMON_SESSION_HANDLE hSession,
													SYSTEMLOCATOR_Handle service_locator);
/*===========================================================================*/

/*===========================================================================*/
													
/**  @brief Disconnects a RB playback session from a source record session
*
*	NOTE: The API is valid ONLY for RB Playback ASM session. It should be called, 
*	when the playback session should stop to receive playlist signalling from 
*	a connected record session (e.g. RB Split scenario).
*
*  @param[in] hSession ASM RECORD session handle.
*  @retval #ASM_COMMON_SESSION_STATUS_OK if completed successfully, other status value if an error occurred.
*/
SYSTEM_STATUS ASM_SESSION_DisconnectSourceSession(ASM_COMMON_SESSION_HANDLE hSession);
/*===========================================================================*/
/**  @brief Retreives asm data storage index name handle.
*
*  @param[out] asm_index_name_handle asm data storage index name handle
*  @retval #ASM_COMMON_SESSION_STATUS_OK if completed successfully, other status value if an error occurred.
*/
SYSTEM_STATUS ASM_SESSION_RetrieveIndexNameHandle(SYSTEMSTRING_Handle *asm_index_name_handle);

/* @} */

#endif      /* _ASM_SESSION_H_ */


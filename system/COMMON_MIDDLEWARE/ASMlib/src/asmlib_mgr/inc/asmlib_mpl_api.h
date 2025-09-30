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

#ifndef _ASMLIB_MPL_API_H_
#define _ASMLIB_MPL_API_H_
/**
@mainpage ASM - ASMLIB MPL API ICD Main Page
*/

/** 
* @defgroup ASMLIB_MPL_API Interface
* @addtogroup ASMLIB_MPL_API
*		  This provides the ASMLIB Middleware Porting Layer API Interface. It is required to be implemented in all middliewares where the ASMLIB should run
*		  The following component interface belongs to the Common Middleware Group, as described in the system architecture document.
*	  @{
*/
/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */
#include "nds/xstd.h"
#include "system_common.h"
#include "systemobject_common.h"

/* project include files */
#include "asm_common.h"
#include "asmlib_session.h"
#include "asmlib_common.h"
#include "atm_common.h"

/*****************************************************************************\
  \Definitions
\*****************************************************************************/

typedef uint32_t ASMLIB_METADATA_INDEX;

#define ASMLIB_METADATA_INDEX_INVALID (0xFFFFFFFFU)

typedef enum _ASMLIB_MPL_API_READ_STATUS
{
    E_ASMLIB_MPL_API_READ_STATUS_OK=0u,  /*!< @brief Data loaded successfully */
    E_ASMLIB_MPL_API_READ_STATUS_NO_DATA_AVAILABLE,  /*!< @brief No data available */
    E_ASMLIB_MPL_API_READ_STATUS_NO_DATA_IN_BUFFER,  /*!< @brief Data is not in MDI buffer */
	E_ASMLIB_MPL_API_READ_STATUS_END_OF_FILE,  /*!< @brief EOF reached */
	E_ASMLIB_MPL_API_READ_STATUS_BEGIN_OF_FILE,  /*!< @brief BOF reached */
    E_ASMLIB_MPL_API_READ_STATUS_ERROR, /*!< @brief Some error occured */
    E_ASMLIB_MPL_API_READ_STATUS_START_OF_SEGMENT, /*!< @brief Start of new segment reached */
    E_ASMLIB_MPL_API_READ_STATUS_END_OF_SEGMENT, /*!< @brief End of the segment reached */
    E_ASMLIB_MPL_API_READ_STATUS_POSITION_OUT_OF_BOUNDS /*!< @brief Given position is inside GC-hole */
} ASMLIB_MPL_API_READ_STATUS;

/**
 * @brief Possible headway direction for loading data:
 * 
 * 
 */
typedef enum _ASMLIB_FETCH_DIRECTION
{
    E_ASMLIB_FETCH_DIRECTION_INVALID,  /*!< @brief Undef This value is invalid */
	E_ASMLIB_FETCH_DIRECTION_CURRENT,  /*!< @brief fetch current data */
    E_ASMLIB_FETCH_DIRECTION_FORWARD,  /*!< @brief fetch next data */
    E_ASMLIB_FETCH_DIRECTION_BACKWARD,  /*!< @brief fetch prev data */
    E_ASMLIB_FETCH_DIRECTION_LAST/*!< @brief Last. This value is invalid */
} ASMLIB_FETCH_DIRECTION;

typedef enum ASMLIB_SESSION_TYPE_TAG
{
	E_ASMLIB_SESSION_TYPE_UNDEF = 0,	/*!< @brief The enum undefined value. */
	E_ASMLIB_SESSION_TYPE_LIVE,				/*!< @brief Live session */
	E_ASMLIB_SESSION_TYPE_PLAYBACK,		/*!< @brief Playback session */
	E_ASMLIB_SESSION_TYPE_RECORD,			/*!< @brief Record session */
	E_ASMLIB_SESSION_TYPE_RB_PLAYBACK,			/*!< @brief RB Playback session */
	E_ASMLIB_SESSION_TYPE_LAST				/*!< @brief enum last value */
} ASMLIB_SESSION_TYPE;

typedef enum ASMLIB_SESSION_EVENT_TYPE_TAG
{
	E_ASMLIB_SESSION_EVENT_TYPE_UNDEF = 0,	/*!< @brief The enum undefined value. */
	E_ASMLIB_SESSION_EVENT_TYPE_START,	/*!< @brief Session Start Event. */
	E_ASMLIB_SESSION_EVENT_TYPE_STOP,	/*!< @brief Session Stop Event. */
	E_ASMLIB_SESSION_EVENT_TYPE_LAST	/*!< @brief enum last value */
} ASMLIB_SESSION_EVENT_TYPE;

/************************************************************************/
/*							ASM MPL APIs                                */
/************************************************************************/

/*===========================================================================*/
/**  @brief Returns the Shared session handle 
*
*  @param[in] hSession ASM session handle.
*  @param[out] phSharedSession handle of corresponding shared session
*  @retval #ASM_COMMON_SESSION_STATUS_OK if completed successfully, other status value if an error occurred.
*
*/
SYSTEM_STATUS ASMLIB_MPL_API_GetSharedSessionHandle(ASM_COMMON_SESSION_HANDLE hSession,
													ASMLIB_SHARED_SESSION_HANDLE* phSharedSession);
/*===========================================================================*/

/*===========================================================================*/
/**  @brief Returns the shared sessions handle 
*
*  @param[in] hSession Shared session handle.
*  @param[in/out] phSessions array of session handles defined by caller and filled by callee
*  @param[in/out] pnSessionsNumber In - max number of sessions, Out - actually filled number of sessions
*  @retval #ASM_COMMON_SESSION_STATUS_OK if completed successfully, other status value if an error occurred.
*
*/
SYSTEM_STATUS ASMLIB_MPL_API_GetSharedSessions(ASMLIB_SHARED_SESSION_HANDLE hSharedSession,
											   ASM_COMMON_SESSION_HANDLE* phSessions,
											   uint32_t* pnSessionsNumber);
/*===========================================================================*/

/*===========================================================================*/
/**  @brief Update the session that destroy session is requested.
*
*  @param[in] hSession ASM session handle.
*  @retval #ASM_COMMON_SESSION_STATUS_OK if completed successfully, other status value if an error occurred.
*
*/
SYSTEM_STATUS ASMLIB_MPL_API_SetDestroyIsRequested(ASM_COMMON_SESSION_HANDLE hSession);
/*===========================================================================*/

/*===========================================================================*/
/**  @brief Check wheterh session destroy is requested.
*
*  @param[in] hSession ASM session handle.
*  @param[out] isRequesed Updated to true if destroy is requested; false otherwise
*  @retval #ASM_COMMON_SESSION_STATUS_OK if completed successfully, other status value if an error occurred.
*
*/
SYSTEM_STATUS ASMLIB_MPL_API_CheckSessionDestroyIsRequested(ASM_COMMON_SESSION_HANDLE hSession, bool *isRequested);
/*===========================================================================*/

/*===========================================================================*/
/**  @brief Returns the session's type (live/record/playback)
*
*  @param[in] hSession ASM session handle.
*  @param[out] eSessionType session type
*  @retval #ASM_COMMON_SESSION_STATUS_OK if completed successfully, other status value if an error occurred.
*
*/
SYSTEM_STATUS ASMLIB_MPL_API_GetSessionType(ASM_COMMON_SESSION_HANDLE hSession,
											ASMLIB_SESSION_TYPE *eSessionType);
/*===========================================================================*/

/*===========================================================================*/
/**
 * @brief Evaluates rules data by calling corresponding ATMLIB function.
 * 	      The array (ad_array) should be allocated by the client calling this function
 *
 * @param[in] hSession				session handle
 * @param[in] rules_payload			pointer to payload
 * @param[in] payload_length 		length of payload
 * @param[in, out] ad_array 		pointer to array (should be allocated by client calling this API)
 * @param[in] max_array_size 		maximum length of array
 * @param[in] callback 				pointer to callback, to be called by ATMLIB upon completion of creating playlist
 * @param[out] playlist_handle 		handle of playlist
 *
 * @retval  #ATM_STATUS_OK					The function has successfully returned
 * @retval  #ATM_STATUS_NOT_SUPPORTED			ATM API is not supported for this project\configuration
 * @retval  #ATM_STATUS_INVALID_PARAMS			One or more of the function's paameters are invalid or out of range
 * @retval  #ATM_STATUS_NOT_READY				ATM API has not been initialized yet
 * @retval  #ATM_STATUS_ERROR       				general error
 *
 */
SYSTEM_STATUS ASMLIB_MPL_API_EvaluateRulesData(ASM_COMMON_SESSION_HANDLE hSession,
											   uint8_t * rules_payload,
											   uint32_t payload_length,
											   ATM_COMMON_AD_ENTRY_DATA *ad_array,
											   uint16_t max_array_size,
											   ATM_COMMON_EVAL_RULES_CALLBACK callback,
											   ATM_COMMON_HANDLE *playlist_handle);			
/*===========================================================================*/

/*===========================================================================*/

/**
 * @brief Abort evaluation of rules data. 
 *           The client's callback function associated with this handle, will be called by ATM with status = ATM_STATUS_OPERATION_ABORTED
 *            to indicate the the operation has been aborted
 * 
 * @param[out] playlist_handle 						handle of playlist
 * @param[out] is_abort 							whether the rules data evaluation has been aborted (immediately, before processing has begun)
 *
 * @retval  #ATM_STATUS_OK					ATM API has successfully been terminated
 * @retval  #ATM_STATUS_NOT_SUPPORTED			ATM API is not supported for this project\configuration
 * @retval  #ATM_STATUS_ERROR       				ATM cannot terminate, general error
 *
*/
SYSTEM_STATUS ASMLIB_MPL_API_AbortRulesDataEvaluation(ATM_COMMON_HANDLE playlist_handle,
													  bool * is_abort);
/*===========================================================================*/

/*===========================================================================*/
/**
 * @brief Notifies ASMLIB MPL that an AD instance is no longer in use 
 * 
 * @param[in] ad_instance_id 						ad instance id
  *
 * @retval  #ATM_STATUS_OK					ATM API has successfully been terminated
 * @retval  #ATM_STATUS_NOT_SUPPORTED			ATM API is not supported for this project\configuration
 * @retval  #ATM_STATUS_ERROR       				ATM cannot terminate, general error
 *
*/
SYSTEM_STATUS ASMLIB_MPL_API_ReleaseInstance(uint32_t ad_instance_id);
/*===========================================================================*/

/*===========================================================================*
 * @brief Retrieves current Dynamic subscription status 
 * 
 * @retval  #ASM_COMMON_STATUS_OK					ASM if successful
 *
*/
SYSTEM_STATUS ASMLIB_MPL_GetCurrentSubscriptionStatus(ASMLIB_SUBSCRIPTION_STATUS* peSubscriptionStatus);
/*===========================================================================*/
/*===========================================================================*/
/**  @brief Saves data to MSM index to specified packet position.
*
*  @param[in] hSession Session handle
*  @retval #ASM_COMMON_SESSION_STATUS_OK if completed successfully, other status value if an error occurred.
*/
SYSTEM_STATUS ASMLIB_MPL_API_SaveData(ASM_COMMON_SESSION_HANDLE hSession,
											   const uint32_t				data_length,
											   const uint8_t	   			*pData,
											   const xint64_t				position_by_packet);
/*===========================================================================*/

/**  @brief Read data from MSM index by specified time position.
*
*  @param[in] hSession Session handle
*  @param[in] requested_position_by_milli_sec position to read data from
*  @param[in] nReadStatus status of reading data from MSM
*  @param[in] hNewTriplet handle of assignment triplet allocated in MPL for consequent fetch calls
*  @param[out] pSectionData pointer to preallocated buffer to store data read from MSM
*  @param[in-out] nSectionLength maximal length of buffer. returns actual length.  
*  @retval #ASM_COMMON_SESSION_STATUS_OK if completed successfully, 
*  #ASM_COMMON_SESSION_NO_DATA_AVAILABLE if no data available at this position,
*  other status value if an error occurred.
*/
SYSTEM_STATUS ASMLIB_MPL_API_FetchDataAtPosition(ASM_COMMON_SESSION_HANDLE hSession,
                                                 const xint64_t				requested_position_by_milli_sec,
                                                 bool isReadFromDisk,
                                                 ASMLIB_MPL_API_READ_STATUS *nReadStatus,
                                                 ASMLIB_METADATA_INDEX *hNewMetadataIndex,
                                                 uint8_t *pSectionData, 
                                                 uint32_t *nSectionLength,
                                                 xint64_t *nBoundaryPacketNumber,
                                                 xint64_t *nBoundaryTimeOffset,
                                                 uint32_t *nGapMatchId,
                                                 bool isDynamicSubscriptionEnabled);

/*===========================================================================*/

/**  @brief Read data from MSM index using handles stored in MPL.
*
*  @param[in] hSession Session handle
*  @param[in] hTriplet Handle in MPL where the triplet (prevAssignHandle,curAssignHandle,nextAssignHandle) 
*  which was acquired from previous calls to MSM is stored.
*  @param[in] direction direction for headway: for E_ASM_MPL_DIRECTION_CURRENT use curAssignHandle,
*  E_ASM_MPL_DIRECTION_FORWARD-nextAssignHandle, E_ASM_MPL_DIRECTION_BACKWARD-prevAssignHandle
*  @param[in] nReadStatus status of reading data from MSM
*  @param[in] hNewTriplet handle of assignment triplet allocated in MPL for consequent fetch calls
*  @param[out] pSectionData pointer to preallocated buffer to store data read from MSM
*  @param[in-out] nSectionLength maximal length of buffer. returns actual length.  
*  @retval #ASM_COMMON_SESSION_STATUS_OK if completed successfully, #ASM_COMMON_SESSION_NO_DATA_AVAILABLE if no data available
*  other status value if an error occurred.
*/
SYSTEM_STATUS ASMLIB_MPL_API_FetchDataByHandle(ASM_COMMON_SESSION_HANDLE hSession,
                                               ASMLIB_METADATA_INDEX hMetadataIndex,
                                               ASMLIB_FETCH_DIRECTION direction,
                                               bool isReadFromDisk,
                                               ASMLIB_MPL_API_READ_STATUS *nReadStatus,
                                               ASMLIB_METADATA_INDEX *hNewMetadataIndex,
                                               uint8_t *pSectionData, 
                                               uint32_t *nSectionLength,
                                               xint64_t *nBoundaryPacketNumber,
                                               xint64_t *nBoundaryTimeOffset,
                                               uint32_t *nGapMatchId,
                                               bool isDynamicSubscriptionEnabled);

/**  @brief Replace given entry with BOF.
*
*  @param[in] hSession Session handle
*  @param[in] hMetadataIndex index of the entry
*  @retval #ASM_COMMON_SESSION_STATUS_OK if completed successfully, #ASM_COMMON_SESSION_ERROR otherwise
*/	
SYSTEM_STATUS ASMLIB_MPL_API_ReplaceEntryWithBOF(ASM_COMMON_SESSION_HANDLE hSession,
												 ASMLIB_METADATA_INDEX hMetadataIndex);

/*===========================================================================*/

/**  @brief  Callback function to notity the client when MSM callback of buffer updated is called.

     @param[in] hSession     session handle
     @param[in] clbk_func    callback function to call
	 @param[in] cookie		 user data
*/
typedef void (*ASMLIB_MPL_API_BufferUpdatedNfy)(void *cookie);
/*===========================================================================*/
/**  @brief Register to monitor assignment buffers updates of MSM.
*    MPL is registered to callbacks from MSM at the time session is created, but ASMLIB can
*    monitor on/off this info for its needs.
*    It is required from client to release context immediately.
*
*  @param[in] hSession Session handle
*  @param[in] clbk_func callback function to be called on update
*  @param[in] cookie user data to be passed back to the client on callback
*   
*/
SYSTEM_STATUS ASMLIB_MPL_API_RegisterIndexMonitorCallback(ASM_COMMON_SESSION_HANDLE hSession,
											  ASMLIB_MPL_API_BufferUpdatedNfy clbk_func,
											  void *cookie);
/*===========================================================================*/

/**  @brief Unregister to monitor assignment buffers updates of MSM.
*
*  @param[in] hSession Session handle 
*/
SYSTEM_STATUS ASMLIB_MPL_API_UnRegisterIndexMonitorCallback(ASM_COMMON_SESSION_HANDLE hSession);

/*===========================================================================*/

/*===========================================================================*/
/**  @brief Terms MPL_MFS module. 
*
*  @retval #ASM_COMMON_SESSION_STATUS_OK if completed successfully, other status value if an error occurred.
*/
SYSTEM_STATUS ASM_MPL_MFS_GetFileBoundariesData(ASM_COMMON_SESSION_HANDLE hSession,
												xint64_t *bof_time_offset,
												xint64_t *eof_time_offset);
/*===========================================================================*/


/*===========================================================================*/
/**  @brief Gets the current recording position
*
*  @param[in] hSession - asm session of type record
*  @param[out] offset - time offset in shrec of current recording point
*  @retval #ASM_COMMON_SESSION_STATUS_OK if completed successfully, other status value if an error occurred.
*/
SYSTEM_STATUS ASM_MPL_INDEX_GetCurrentRecordingPosition(ASM_COMMON_SESSION_HANDLE hSession,
														xint64_t *offset);

/*===========================================================================*/
/**  @brief Set marked recording position
*
*  @param[in] hSession - asm session of type record
*  @param[in] offset - time offset in shrec of current recording to be marked
*  @retval #ASM_COMMON_SESSION_STATUS_OK if completed successfully, other status value if an error occurred.
*/
SYSTEM_STATUS ASMLIB_MPL_API_SetMarkedRecordingPosition(ASM_COMMON_SESSION_HANDLE hSession,
														const xint64_t *offset);

/*===========================================================================*/
/**  @brief Reset marked recording position
*
*  @param[in] hSession - asm session of type record
*  @retval #ASM_COMMON_SESSION_STATUS_OK if completed successfully, other status value if an error occurred.
*/
SYSTEM_STATUS ASMLIB_MPL_API_ResetMarkedRecordingPosition(ASM_COMMON_SESSION_HANDLE hSession);

/*===========================================================================*/
/**  @brief Get marked recording position
*
*  @param[in] hSession - asm session of type record
*  @param[out] pIsMarked - whether marked time offset is available
*  @param[out] offset - marked time offset in shrec of given recording
*  @retval #ASM_COMMON_SESSION_STATUS_OK if completed successfully, other status value if an error occurred.
*/
SYSTEM_STATUS ASMLIB_MPL_API_GetMarkedRecordingPosition(ASM_COMMON_SESSION_HANDLE hSession,
														bool		*pIsMarked,
														xint64_t *offset);

/*===========================================================================*/
/**
 * @brief Reports viewing of substitution asset
 * 
 * @param[in] assetType Main or SA 
 * @param[in] hSession	ASM session handle
 * @param[in] pAdInfo	information about a specific ad (campaign id, ad id ..)
 * @param[in] eEventType	event type Start/Stop/"Change Speed"
 * @param[in] playback_info	Always sent(should never be NULL), 
 *							contains reported event time (seconds and milliseconds)
 *							and speed and position in milliseconds within SA (for playback only)
 *
 * @retval  #ATM_STATUS_OK					ATM API has successfully been terminated
 * @retval  #ATM_STATUS_NOT_SUPPORTED			ATM API is not supported for this project\configuration
 * @retval  #ATM_STATUS_ERROR       				ATM cannot terminate, general error
 *
*/
SYSTEM_STATUS ASMLIB_MPL_API_ViewingReport(ATM_COMMON_ASSET_TYPE assetType,
										   ASM_COMMON_SESSION_HANDLE hSession, 
										   const ATM_COMMON_AD_INFO* pAdInfo, 
										   ATM_COMMON_VIEWING_EVENT_TYPE eEventType, 
										   const ATM_COMMON_AD_PLAYBACK_INFO* pPlaybackInfo);

/*===========================================================================*/
/**
 * @brief Reports session start/stop to ATM
 * 
 * @param[in] sessionEventType	Session's Event Type (Start/Stop)
 * @param[in] sessionType	Session's Type (Live/Playback/RB_Playback/Record)
 * @param[in] sessionHandle ASM session handle 
 * @retval  #ASM_COMMON_SESSION_STATUS_OK	Report sent OK
 * @retval  #ASM_COMMON_SESSION_STATUS_NOT_SUPPORTED	Session Type not supported (report is not sent)
 *
*/

SYSTEM_STATUS ASMLIB_MPL_API_SessionReport(ASMLIB_SESSION_EVENT_TYPE sessionEventType,
										   ASMLIB_SESSION_TYPE sessionType,
   										   ASM_COMMON_SESSION_HANDLE sessionHandle);

/*===========================================================================*/
/**  @brief Sets exception state for the session
*
*  @param[in] hSession ASM session handle.
*  @param[in] exception exception type.
*  @retval #ASM_COMMON_SESSION_STATUS_OK if completed successfully, other status value if an error occurred.
*/
SYSTEM_STATUS ASMLIB_MPL_API_SetExceptionState(ASM_COMMON_SESSION_HANDLE	  hSession,
											   ASMLIB_SESSION_EXCEPTION_TYPE  exception);

/*===========================================================================*/

/*===========================================================================*/
/**  @brief Returns whether requested session is in exception state
*  @param[in] hSession ASM session handle.
*  @param[out] pException exception type.
*  @retval #ASM_COMMON_SESSION_STATUS_OK if completed successfully, other status value if an error occurred.
*/
SYSTEM_STATUS ASMLIB_MPL_API_GetExceptionState(ASM_COMMON_SESSION_HANDLE	  hSession,
  											  ASMLIB_SESSION_EXCEPTION_TYPE  *pException);
/*===========================================================================*/


/*===========================================================================*/
/**  @brief Set service locator for playback/Rb Playback session
*
*  @param[in] hSession - asm session of type record
*  @param[in] service_locator - service locator of playback/Rb Playback session
*  @retval #ASM_COMMON_SESSION_STATUS_OK if completed successfully, other status value if an error occurred.
*/
SYSTEM_STATUS ASMLIB_SESSION_SetServiceLocator(ASM_COMMON_SESSION_HANDLE hSession,
													SYSTEMLOCATOR_Handle service_locator);

/*===========================================================================*/

/* @} */

#endif      /* _ASMLIB_MPL_API_H_ */

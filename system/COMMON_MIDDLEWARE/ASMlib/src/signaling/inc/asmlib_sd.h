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
 * @mainpage DSD - Dynamic Signaling Detector (part of ASMLIB)
 *
 * The Signaling Detector SubComponent of ASMLIB is responsible for passing Dynamic signaling
 * data from the devices to the higher levels, and saving data for recordings to persistent storage.
 * - Raise signaling events on shared asm sessions
 * - Should filter out data that arrives more than once (may arrive for each asm session in
 * the same asm shared session - e.t. live and record)
 * - Mask changes in stream (type, parsing) from the higher level
 * - Store the data to persistent storage for asm shared sessions with active record
 *
 * See Doogle: STBD-REQ-1315-Ad+Substitution+Signaling+Detection_new.doc
 */

/** 
 * @addtogroup SD_API_DESCRIPTION
 * The following is the high level description of SD API.
 *  @{
 *    The SD API to the signaling client.
 *
 * @author  Keren Tal
 * @version 1.0.0 
 * @date    9/11/2008
 *
*/
/** @}
 * End of group belonging
 */

#ifndef ASMLIB_SD_H
#define ASMLIB_SD_H

#ifdef __cplusplus
extern "C" {
#endif

/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */

/* project include files */
#include "nds/xstd.h"
#include "system_common.h"
#include "asmlib.h"
#include "asmlib_mpl_api.h"
#include "asmlib_sd_signaling_info.h" 


/*****************************************************************************\
  \Definitions
\*****************************************************************************/
/** @addtogroup SD_DATATYPES
 * The following typedefs and definitions belong to group SD_DATATYPES
 *  @{
 */

	/*****************************************************************************/
/** @addtogroup xtv_general_defs */
/* @{ */

/**
 * @brief Client id after registration to signaling callbacks
 */
typedef uint32_t ASMLIB_SD_CLIENT_ID;
#define ASMLIB_SD_CLIENT_ID_INVALID 0xffffffffu


/**
 * @brief Request handle to identify a single fetch request for data from client.
 */
typedef uint32_t ASMLIB_SD_FETCH_REQUEST_HANDLE;
#define ASMLIB_SD_FETCH_REQUEST_HANDLE_INVALID 0xffffffffu

/**
 * @brief The order in which two parts of the fetched data must be returned
 * to the client
 * 
 * 
 */
typedef enum _ASMLIB_SD_FETCH_RETURN_DATA_ORDER
{
    E_ASMLIB_SD_FETCH_RETURN_DATA_ORDER_INVALID,  /*!< @brief Undef This value is invalid */
    E_ASMLIB_SD_FETCH_RETURN_DATA_ORDER_FORWARD,  /*!< @brief data with earlier time offset first */
    E_ASMLIB_SD_FETCH_RETURN_DATA_ORDER_BACKWARD,  /*!< @brief data with later time offset first */
    E_ASMLIB_SD_FETCH_RETURN_DATA_ORDER_LAST/*!< @brief Last. This value is invalid */
} ASMLIB_SD_FETCH_RETURN_DATA_ORDER;

/**  @brief  Possible statuses of a fetch request which are returned with completion
callback function ASMLIB_SD_SDNFY_RequestCompletedNfy.
*/
typedef enum _ASMLIB_SD_FETCH_REQUEST_STATUS
{
	E_ASMLIB_SD_FETCH_REQUEST_STATUS_ILLEGAL=0u,
    E_ASMLIB_SD_FETCH_REQUEST_STATUS_COMPLETED, 
    E_ASMLIB_SD_FETCH_REQUEST_STATUS_ERROR,  
    E_ASMLIB_SD_FETCH_REQUEST_STATUS_CANCELLED,
	E_ASMLIB_SD_FETCH_REQUEST_STATUS_DATA_NOT_AVAILABLE,
	E_ASMLIB_SD_FETCH_REQUEST_STATUS_LAST
} ASMLIB_SD_FETCH_REQUEST_STATUS;


/** @}
 * End of group belonging
 */

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/
/** @addtogroup SD_API
 * The following public functions are part of SD_API group.
 *  @{
 */

/*===========================================================================*/
/** @brief Initializes ASMLIB Signaling Detector subcomponent.

    @return #ASM_COMMON_STATUS_OK 	-- The operation succeeded.
    @return Other #SYSTEM_STATUS value if an error occured.
    
    @temporal Synchronous, Long
*/
 SYSTEM_STATUS ASMLIB_SD_Init(void);


/*===========================================================================*/
/** @brief Terminates ASMLIB Signaling Detector subcomponent.

    @return #ASM_COMMON_STATUS_OK 	-- The operation succeeded.
    @return Other #SYSTEM_STATUS value if an error occured.
    
    @temporal Synchronous, Long
*/
 SYSTEM_STATUS ASMLIB_SD_Term(void);


/*===========================================================================*/
/** @brief Creates a new session in ASMLIB_SD
  
    Open a new session for gathering signaling info. If shared session already exists,
	add this asm_session_handle to existing session.

    @param[in]  hSharedSession     The asm shared session handle, on which to 
	start monitor signaling.
	@param[in]  hSession     The asm session handle, on which to 
	start monitor signaling.

    @return #ASM_COMMON_STATUS_OK 	-- The operation succeeded.
    @return Other #SYSTEM_STATUS value if an error occured.
    
    @temporal Synchronous, Long
*/
 SYSTEM_STATUS ASMLIB_SD_Session_Create(ASMLIB_SHARED_SESSION_HANDLE hSharedSession,
	 ASM_COMMON_SESSION_HANDLE hSession);

/*===========================================================================*/
/** @brief Notifies DSD if status of session changed (suspended/resumed).
  
    Is called by mpl on each change of session status (suspended/resumed).

    @param[in]  hSharedSession           The shared asm session.
	@param[in]  hSession           The asm session.
	@param[in]  eSessionStatus           New session status.
    
    @return #ASM_COMMON_STATUS_OK 	-- The operation succeeded.
    @return Other #SYSTEM_STATUS value if an error occured.
    
    @temporal Synchronous, Long
*/
 SYSTEM_STATUS ASMLIB_SD_Session_ChangeSessionState(ASMLIB_SHARED_SESSION_HANDLE hSharedSession,
	 ASM_COMMON_SESSION_HANDLE hSession,
	 ASMLIB_SD_ASM_SESSION_STATE eSessionState);

/*===========================================================================*/
/** @brief  Closes session in ASMLIB_SD. 

    Stop handling signaling info for it. If last session in shared session, destroy shared session.
    
    @param[in]  hSharedSession  Shared session handle.
	@param[in]  hSession  The asm session to stop.

    @return #ASM_COMMON_STATUS_OK 	-- The operation succeeded.
    @return Other #SYSTEM_STATUS value if an error occured.
    
    @temporal Synchronous, Long
*/
 SYSTEM_STATUS ASMLIB_SD_Session_Destroy(ASMLIB_SHARED_SESSION_HANDLE hSharedSession,
	 ASM_COMMON_SESSION_HANDLE hSession);

/*===========================================================================*/
/** @brief  Process section data when ASM gets callback from SFM. Parse the signal and
	raise it to clients.
    
    @param[in]  hSharedSession  The asm shared session that got the signal.
	@param[in]  hSession  The asm session that got the signal.
	@param[in]  eEventType  Signal type.
	@param[in]  pSectionData  Address to read data from.
	@param[in]  nSectionLength  Length of data to read.

    @return #ASM_COMMON_STATUS_OK 	-- The operation succeeded.
    @return Other #SYSTEM_STATUS value if an error occured.
    
    @temporal Synchronous, Long
*/
 SYSTEM_STATUS ASMLIB_SD_ProcessSectionData(ASMLIB_SHARED_SESSION_HANDLE hSharedSession,
	 ASM_COMMON_SESSION_HANDLE hSession,
	 ASM_SESSION_EVENT_TYPE eEventType,
	 uint8_t *pSectionData, 
	 uint32_t nSectionLength);
 
 /*===========================================================================*/
 
 /*===========================================================================*/
/** @brief  Process index data when ASM gets callback from RASP. Proceed the index and
	raise it to clients.
    
    @param[in]  hSharedSession  The asm shared session that got the signal.
	@param[in]  hSession  The asm session that got the signal.
	@param[in]  nIndexTimeOffset  Time offset corresponding to the index.
	@param[in]  nPacketNumber  Corresponding packet number.

    @return #ASM_COMMON_STATUS_OK 	-- The operation succeeded.
    @return Other #SYSTEM_STATUS value if an error occured.
    
    @temporal Synchronous, Long
*/
 SYSTEM_STATUS ASMLIB_SD_ProcessIndexData(ASMLIB_SHARED_SESSION_HANDLE hSharedSession,
	 ASM_COMMON_SESSION_HANDLE hSession,
	 ASM_INDEX_EVENT_TYPE eEventType,
	 xint64_t nIndexTimeOffset,
	 xint64_t nPacketNumber);


/*===========================================================================*/
/**  @brief  Callback function to notity the client when signal arrives.

     @param[in] client_handle     client handle
     @param[in] p_event         Signaling data and relevant shared session handle
*/
typedef void (*ASMLIB_SD_SDNFY_SignalingCallback)(
  		 ASMLIB_SD_CLIENT_ID       hClientHandle,
  	 ASMLIB_SD_EVENT_EXT			   *pEvent	
	);


/** 
 * @brief register client to signaling callback
 * @pre sd module is initiated
 * 
 * @param[in]  func callback function for the client
 * @param[in]  p_client_handle returned client id
 * 
 * @return 
 * 
 * @temporal synchronous, long 
 * @sa ASMLIB_SD_UnRegisterSignalingCallback
 */
 SYSTEM_STATUS ASMLIB_SD_RegisterSignalingCallback(
      ASMLIB_SD_SDNFY_SignalingCallback   pCallbackFunc,
	 ASMLIB_SD_CLIENT_ID             *phClientHandle);

/** 
 * @brief unregister client from signaling callbacks
 * @pre Client is registered
 * 
 * @param client_handle the client id to remove
 * 
 * @return 
 * 
 * @temporal synchronous, long
 * @sa ASMLIB_SD_RegisterSignalingCallback
 */
 SYSTEM_STATUS ASMLIB_SD_UnRegisterSignalingCallback(
     ASMLIB_SD_CLIENT_ID             hClientHandle);

/** 
 * @brief call in order to release the entry buffer
 * @pre Client is registered in ASNC type
 * 
 * @param client_handle the client id to remove
 * @param p_event the event which was read
 * 
 * @return 
 * 
 * @temporal synchronous, long
 */
 SYSTEM_STATUS ASMLIB_SD_FreeEvent(const ASMLIB_SD_EVENT_EXT                *pEvent);

/**  @brief Request the component to enter the specified run level.
  *
  *	 The function tries to change the component's run level to the requested one. 
  *  The run level is ASMLIB's state. Every run level permits ASMLIB to run a specified 
  *  range of tasks. The function must be called by SYSINIT only.
  *
  *  @param[in] eRequestedState The run level state that the client should change to 
  *  @param[in] pCallBack callback to be called on completion (if not sync.)
  *  @param[in] nSubcomponentID An identifier unique to the subcomponent component being addressed
  *  @retval returns #ASM_COMMON_STATUS_OK if completed successfully, another status value if an error occurred
  */
 SYSTEM_STATUS ASMLIB_SD_RunLevelRequest( ASMLIB_RunLevelState eRequestedState, 
								   ASMLIB_COMPLETION_CALLBACK pCallBack,
								   uint32_t nSubcomponentID);

 
/**  @brief  Callback function to notity the client when request is completed.

     @param[in] hRequest     request handle
     @param[in] nRequestStatus  completion status
*/
typedef void (*ASMLIB_SD_SDNFY_RequestCompletedNfy)(
	 ASMLIB_SD_FETCH_REQUEST_HANDLE       hRequest,
	 ASM_COMMON_SESSION_HANDLE hSession,
	 ASMLIB_SD_FETCH_REQUEST_STATUS			   nRequestStatus,
	 /* tbd - do we need it?? */
	 SYSTEM_STATUS nReadStatus
	 );

/**  @brief  Callback function to send to client parsed fetched info.

     @param[in] hRequest     request handle
     @param[in] pData  pointer to buffer with the available data. Client is supposed to free
	 it when finished to proceed, by calling ASMLIB_SD_FreePlaybackEvent(). 
*/
typedef void (*ASMLIB_SD_SDNFY_FetchDataNfy)(
			ASMLIB_SD_FETCH_REQUEST_HANDLE     hRequest,
			ASM_COMMON_SESSION_HANDLE hSession,
			ASMLIB_METADATA_INDEX hTripletIndex, 
			ASMLIB_SD_EVENT_EXT		*pData
	);

/** @brief Request to fetch data at a given position. Async call. Returns syncronously a handle
	allocated for this request and pending/error status.
	Assumes that this session is already opened in SD, and no other active fetch for this session 
	is in progress.
	
	  @param[in]	hSession		Asm session handle.
	  @param[in]  requested_position_by_milli_sec		
	  @param[out]  hRequest		    request handle
	  
		@return #ASM_COMMON_STATUS_OK 	-- The operation succeeded.
		@return Other #SYSTEM_STATUS value if an error occured.
*/
SYSTEM_STATUS ASMLIB_SD_FetchDataAtPosition(ASM_COMMON_SESSION_HANDLE hSession,
											xint64_t				requested_position_by_milli_sec,
											bool isForceReadFromDisk,
											bool isMonitorOn,
											ASMLIB_SD_FETCH_RETURN_DATA_ORDER eReturnedDataOrder,
											ASMLIB_SD_SDNFY_RequestCompletedNfy completeClbk,
											ASMLIB_SD_SDNFY_FetchDataNfy dataNfyClbk,
											ASMLIB_SD_FETCH_REQUEST_HANDLE *hRequest);

SYSTEM_STATUS ASMLIB_SD_FetchDataByHandle(ASM_COMMON_SESSION_HANDLE hSession,
										  ASMLIB_METADATA_INDEX hMetadataIndex,
										  ASMLIB_FETCH_DIRECTION eFetchDirection,
										  bool isForceReadFromDisk,
										  bool isMonitorOn,
										  uint32_t uncompleted_spot_match_id,
										  xint64_t prev_point_time_offset,
										  xint64_t prev_point_pts,
										  ASMLIB_SD_FETCH_RETURN_DATA_ORDER eReturnedDataOrder,							
										  ASMLIB_SD_SDNFY_RequestCompletedNfy completeClbk,
										  ASMLIB_SD_SDNFY_FetchDataNfy dataNfyClbk,
										  ASMLIB_SD_FETCH_REQUEST_HANDLE *hRequest);

SYSTEM_STATUS ASMLIB_SD_FetchCancel(ASM_COMMON_SESSION_HANDLE hSession,
									ASMLIB_SD_FETCH_REQUEST_HANDLE hRequest);
 

bool ASMLIB_SD_IsClosePTSPoint(const xint64_t* pnPts1, const xint64_t* pnPts2);

/** @}
 * End of group belonging
 */



#ifdef __cplusplus
}
#endif

#endif /* ASMLIB_SD_H */

/* 
   Copyright (c) NDS Limited 2005 
   P R O P R I E T A R Y  & C O N F I D E N T I A L 
   The copyright of this code and related documentation together with 
   any other associated intellectual property rights are vested in 
   NDS Limited and may not be used except in accordance with the terms 
   of the licence that you have entered into with NDS Limited. 
   Use of this material without an express licence from NDS Limited 
   shall be an infringement of copyright and any other intellectual 
   property rights that may be incorporated with this material. 
*/
/**
 * 
 * @file   asmlib_sd_playback.h
 * 
 * @brief Playback thread. Handles fetch data requests to read recorded signaling 
 *        data from a data storage.
 */

#ifndef SD_PLAYBACK_H
#define SD_PLAYBACK_H

/*****************************************************************************\
 \Include files								    
 \*****************************************************************************/
/* system include files */							    

/* project include files */						    
#include "asmlib_sd_event.h"
#include "asmlib_sd.h"

/*****************************************************************************\
\Definitions								    
\*****************************************************************************/

/**
 * @brief Session FSM states
 */
typedef enum _SD_PLAYBACK_STATE
{
    SD_PLAYBACK_ST_IDLE=0,            /*!< @brief Idle state - no active fetch */
    SD_PLAYBACK_ST_WAITING_DATA, /*!< @brief Waiting for data to be read from data storage */
    SD_PLAYBACK_ST_PROCESSING_DATA, /*!< @brief Processing read data - parsing and raising to client. */
    SD_PLAYBACK_ST_LAST                    /*!< @brief Last. Not legal state. */
} SD_PLAYBACK_STATE;


typedef enum _SD_PLAYBACK_REQUEST_TYPE
{
    E_SD_PLAYBACK_EV_INVALID,
    E_SD_PLAYBACK_EV_NEW_FETCH_REQUEST,
    E_SD_PLAYBACK_EV_CANCEL_FETCH,
    E_SD_PLAYBACK_EV_DATA_BUFFER_UPDATED,
    E_SD_PLAYBACK_EV_DATA_RECIEVED,
	E_SD_PLAYBACK_EV_NO_DATA_AVAILABLE_COMPLETE,
    E_SD_PLAYBACK_EV_FETCH_DONE,
    E_SD_PLAYBACK_EV_LAST
} SD_PLAYBACK_REQUEST_TYPE;

typedef enum _SD_PLAYBACK_CONTROL_MESSAGE_TYPE
{
    E_SD_PLAYBACK_CONTROL_MESSAGE_INVALID,
    E_SD_PLAYBACK_CREATE_SESSION_CONTROL_MESSAGE,
    E_SD_PLAYBACK_DESTROY_SESSION_CONTROL_MESSAGE,
    E_SD_PLAYBACK_CHANGE_SESSION_STATE_CONTROL_MESSAGE,
    E_SD_PLAYBACK_FETCH_REQUEST_CONTROL_MESSAGE,
	E_SD_PLAYBACK_DATA_BUFFER_UPDATED_CONTROL_MESSAGE,
	E_SD_PLAYBACK_TERM_CONTROL_MESSAGE,
	E_SD_PLAYBACK_FSM_INPUT_CONTROL_MESSAGE,
    E_SD_PLAYBACK_CONTROL_MESSAGE_LAST
} SD_PLAYBACK_CONTROL_MESSAGE_TYPE;

typedef struct _PLAYBACK_FETCH_REQUEST_OUT_PARAMS
{
	ASMLIB_SD_FETCH_REQUEST_HANDLE hRequest;
    SYSTEM_STATUS return_status;
} PLAYBACK_FETCH_REQUEST_OUT_PARAMS;

typedef struct _PLAYBACK_SESSION_STATUS_OUT_PARAMS
{
    SYSTEM_STATUS return_status;
} PLAYBACK_SESSION_STATUS_OUT_PARAMS;

typedef struct _SD_PLAYBACK_OUT_PARAMS
{
    SD_PLAYBACK_CONTROL_MESSAGE_TYPE tag;
    union
    {
		PLAYBACK_SESSION_STATUS_OUT_PARAMS     session_status; /* session create/destroy/change_state */
		PLAYBACK_FETCH_REQUEST_OUT_PARAMS    fetch_request;
    } params;
} SD_PLAYBACK_OUT_PARAMS;

/*****************************************************************************/
/** @name Public Functions                                                   */
/* @{                                                                        */
/*****************************************************************************/
/** 
 * @brief callback to caller when request is done
 * 
 * @param SD_PLAYBACK_NFY_DONE_CB callback function pointer
 * 
 * @return void
 * 
 * @temporal synchronous, immediate
 */
typedef void (*SD_PLAYBACK_NFY_DONE_CB)(
    const SD_PLAYBACK_OUT_PARAMS *p_params,
    const void                 *p_user_data,
    SYSTEM_STATUS               status);

/** 
 * @brief Init module. creates playback thread
 * 
 * @return XSTATUS_OK upon success
 *         XSTATUS_ERROR otherwise 
 *
 * @temporal asynchronous, long
 */
SYSTEM_STATUS SD_PLAYBACK_Init(void);

/** 
 * @brief Terminates the thread
 * @pre SD_PLAYBACK_Init
 * 
 * @return XSTATUS_OK upon success
 *         XSTATUS_ERROR otherwise 
 *
 * @temporal asynchronous, long
 * @sa SD_PLAYBACK_Init
 */
SYSTEM_STATUS SD_PLAYBACK_Term(void);


/** 
 * @brief Adds a new playback session
 * @pre SD_PLAYBACK_Init
 * 
 * @return XSTATUS_OK upon success
 *         XSTATUS_ERROR otherwise 
 *
 * @temporal asynchronous, long
 * @sa SD_PLAYBACK_Init
 */
SYSTEM_STATUS SD_PLAYBACK_OpenSession(ASMLIB_SHARED_SESSION_HANDLE hSharedSession,
									  ASM_COMMON_SESSION_HANDLE hSession,
									  SD_PLAYBACK_NFY_DONE_CB done_callback);

/** 
 * @brief Change playback session state
 * @pre SD_PLAYBACK_OpenSession
 * 
 * @return XSTATUS_OK upon success
 *         XSTATUS_ERROR otherwise 
 *
 * @temporal asynchronous, long
 * @sa SD_PLAYBACK_Init
 */
SYSTEM_STATUS SD_PLAYBACK_ChangeSessionState(ASMLIB_SHARED_SESSION_HANDLE hSharedSession,
									  ASM_COMMON_SESSION_HANDLE hSession,
									  ASMLIB_SD_ASM_SESSION_STATE eSessionState,
									  SD_PLAYBACK_NFY_DONE_CB done_callback);

/** 
 * @brief Close a playback session
 * @pre SD_PLAYBACK_OpenSession
 * 
 * @return XSTATUS_OK upon success
 *         XSTATUS_ERROR otherwise 
 *
 * @temporal asynchronous, long
 * @sa SD_PLAYBACK_Init
 */
SYSTEM_STATUS SD_PLAYBACK_CloseSession(ASMLIB_SHARED_SESSION_HANDLE hSharedSession,
									  ASM_COMMON_SESSION_HANDLE hSession,
									  SD_PLAYBACK_NFY_DONE_CB done_callback);


SYSTEM_STATUS SD_PLAYBACK_FetchDataAtPosition(ASM_COMMON_SESSION_HANDLE hSession,
									xint64_t				requested_position_by_milli_sec,
									bool isForceReadFromDisk,
									bool isMonitorOn,
									ASMLIB_SD_FETCH_RETURN_DATA_ORDER eReturnedDataOrder,
									ASMLIB_SD_SDNFY_RequestCompletedNfy completeClbk,
									ASMLIB_SD_SDNFY_FetchDataNfy dataNfyClbk,
									SD_PLAYBACK_NFY_DONE_CB done_callback,
									ASMLIB_SD_FETCH_REQUEST_HANDLE *hRequest);

SYSTEM_STATUS SD_PLAYBACK_FetchDataByHandle(ASM_COMMON_SESSION_HANDLE hSession,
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
											SD_PLAYBACK_NFY_DONE_CB done_callback,
											ASMLIB_SD_FETCH_REQUEST_HANDLE *hRequest);

SYSTEM_STATUS SD_PLAYBACK_FetchCancel(ASM_COMMON_SESSION_HANDLE hSession,
									ASMLIB_SD_FETCH_REQUEST_HANDLE hRequest);


/*****************************************************************************/
/* @}                                                                        */
/* End of Public Functions                                                   */
/*****************************************************************************/

#endif /* SD_PLAYBACK_H */


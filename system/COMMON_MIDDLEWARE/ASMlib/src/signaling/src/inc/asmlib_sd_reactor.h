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
 * @addtogroup SD_REACTOR_DESCRIPTION
 * The following is the high level description of SD Reactor API.
 *  @{
 *    Reactor thread. 
 *    Module is implementing the thread's main 
 *    function and queue messages reading, and pass them to the correct
 *    callback that registered to this action. 
 *
 * @author  Keren Tal
 * @version 1.0.0 
 * @date    9/11/2008
 *
*/
/** @}
 * End of group belonging
 */

#ifndef SD_REACTOR_H
#define SD_REACTOR_H

/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */

/* project include files */
#include "asmlib_sd.h"
#include "asmlib_sd_shared_session_list.h"
#include "asmlib_sd_event.h"
#include "systemtime.h"
#include "systemalarm.h"


/*****************************************************************************\
  \Definitions
\*****************************************************************************/
/** @addtogroup SD_DATATYPES
 * The following typedefs and definitions belong to group SD_DATATYPES
 *  @{
 */
typedef enum _SD_REACTOR_NOTIFY_TYPE
{
    E_SD_REACTOR_NFY_TYPE_EVENT_INVALID,
    E_SD_REACTOR_NFY_TYPE_NFY_REQUESTED,
    E_SD_REACTOR_NFY_TYPE_EVENT_LAST
} SD_REACTOR_NOTIFY_TYPE;

typedef struct _SD_REACTOR_NFY_REQUESTED_DATA
{
    void *p_user_data;
    void *p_arg;
    uint32_t   arg_size;
} SD_REACTOR_NFY_REQUESTED_DATA;

typedef struct _SD_REACTOR_NFY_DATA
{
    SD_REACTOR_NOTIFY_TYPE type;
    union
    {
        SD_REACTOR_NFY_REQUESTED_DATA  nfy_requested_data;
    } data;
} SD_REACTOR_NFY_DATA;

typedef enum _SD_REQUEST_TAG
{
    E_SD_REQ_INVALID,

    E_SD_REQ_OPEN_SESSION,    
    E_SD_REQ_CLOSE_SESSION,   

    E_SD_REQ_RAISE_EVENT_DONE,

	E_SD_REQ_INPOINT_ALARM,

	E_SD_REQ_PROCEED_NEW_SIGNAL,
	E_SD_REQ_PROCEED_RASP_EVENT,
	E_SD_REQ_TEST_NEW_SIGNAL,

	E_SD_REQ_CHANGE_SESSION_STATUS,

    E_SD_REQ_LAST
} SD_REQUEST_TAG;

typedef struct _SD_REQ_OPEN_SESSION
{
	ASM_COMMON_SESSION_HANDLE asm_session_handle;
	ASMLIB_SHARED_SESSION_HANDLE asm_shared_session_handle;
	ASM_TYPES_SESSION_TYPE   asm_types_session_type;
} SD_REQ_OPEN_SESSION;

typedef struct _SD_REQ_CLOSE_SESSION
{
	ASMLIB_SHARED_SESSION_HANDLE asm_shared_session_handle;
	ASM_COMMON_SESSION_HANDLE asm_session_handle;
} SD_REQ_CLOSE_SESSION;
 
typedef struct _SD_REQ_RAISE_EVENT_DONE
{
    ASMLIB_SD_EVENT     *p_sd_event;
    SYSTEM_STATUS       status;
    const void         *p_user_data;
} SD_REQ_RAISE_EVENT_DONE;

typedef struct _SD_REQ_RASP_EVENT
{
    ASM_COMMON_SESSION_HANDLE hSession;
    ASMLIB_SHARED_SESSION_HANDLE    hSharedSession;
    ASM_INDEX_EVENT_TYPE eEventType;
    xint64_t		  detected_time;
    xint64_t          detected_pts;
    xint64_t	      packet_number;
} SD_REQ_RASP_EVENT;

typedef struct _SD_REQ_INPOINT_ALARM
{
	SYSTEMALARM_ALARM_HANDLE p_alarm;
} SD_REQ_INPOINT_ALARM;

typedef struct _SD_REQ_PARSED_NEW_SIGNAL
{
	ASMLIB_SHARED_SESSION_HANDLE    hSharedSession;
    ASMLIB_SD_SIGNALING_DATA_EXT        *p_signaling_data;
	ASMLIB_SD_EVENT_EXT *p_event_ext;	
} SD_REQ_PARSED_NEW_SIGNAL;

typedef struct _SD_REQ_PROCEED_NEW_SIGNAL
{
	ASM_COMMON_SESSION_HANDLE hSession;
	ASMLIB_SHARED_SESSION_HANDLE hSharedSession;
	ASM_SESSION_EVENT_TYPE eEventType;
	uint8_t *pSectionData; 
	uint32_t nSectionLength;
} SD_REQ_PROCEED_NEW_SIGNAL;

typedef struct _SD_REQ_CHANGE_SESSION_STATE
{
	ASM_COMMON_SESSION_HANDLE    hSession;
	ASMLIB_SHARED_SESSION_HANDLE hSharedSession;
	ASMLIB_SD_ASM_SESSION_STATE eSessionState;
} SD_REQ_CHANGE_SESSION_STATE;

typedef struct _SD_REQUEST
{
    SD_REQUEST_TAG  tag;
    union
    {
		SD_REQ_OPEN_SESSION      open_session;
		SD_REQ_CLOSE_SESSION     close_session;
		SD_REQ_CHANGE_SESSION_STATE     change_session_state;
		SD_REQ_RAISE_EVENT_DONE     raise_event_done;
		SD_REQ_INPOINT_ALARM		inpoint_alarm;
		SD_REQ_PARSED_NEW_SIGNAL	parsed_new_signal;
		SD_REQ_PROCEED_NEW_SIGNAL   proceed_new_signal;
		SD_REQ_RASP_EVENT			rasp_event;
    } params;

} SD_REQUEST;

typedef struct _SD_RESPONSE
{
    SD_REQUEST_TAG   tag;
    SYSTEM_STATUS          status;
} SD_RESPONSE;

typedef void (*SD_REACTOR_NFY_FUNC)(SD_REACTOR_NFY_DATA data);

typedef struct _SD_REACTOR_OUT_PARAMS
{
    SD_REQUEST_TAG tag;
    SD_SHARED_SESSION    *p_session;
} SD_REACTOR_OUT_PARAMS;

/** @}
 * End of group belonging
 */

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/
/** @addtogroup SD_INTERNAL_API
 * The following public functions are part of SD_API group.
 *  @{
 */

/** 
 * @brief Callback function to be registered. Called by the reactor
 *        thread main function, when it gets to handle the required message.
 * @pre SD_REACTOR_Init
 * 
 * @param SD_REACTOR_NFY_DONE_CB callback function pointer
 * 
 * @return void
 * 
 * @temporal asynchronous, long 
 * @sa SD_REACTOR_CallMeNow
 */
typedef void (*SD_REACTOR_NFY_DONE_CB)(
    const SD_REACTOR_OUT_PARAMS *p_params,
    SYSTEM_STATUS                status);

/** 
 * @brief Init thread
 * 
 * @return XSTATUS_OK upon success
 *         XSTATUS_ERROR otherwise
 * 
 * @temporal asynchronous, long 
 * @sa SD_REACTOR_Term
 */
SYSTEM_STATUS SD_REACTOR_Init(void);

/** 
 * @brief Terminate thread
 * @pre SD_REACTOR_Init
 * 
 * 
 * @temporal synchronous, long 
 * @sa SD_REACTOR_Init
 */
SYSTEM_STATUS SD_REACTOR_Term(void);

/** 
 * @brief Registration to get a callback on the SD_REACTOR thread.
 *        Sends message to the thread's pipe
 * @pre SD_REACTOR_Init
 * 
 * @param nfy_func the callback function to be called
 * @param p_user_data private data to move with the callback
 * @param p_arg arguments to move to the callback
 * @param arg_size length of the arguments to be read from the thread's pipe
 * @param p_res action result status
 * 
 * @return XSTATUS_OK upon success
 *         XSTATUS_ERROR otherwise
 * 
 * @temporal asynchronous, long 
 * @sa SD_REACTOR_NFY_FUNC
 */
SYSTEM_STATUS SD_REACTOR_CallMeNow(
     SD_REACTOR_NFY_FUNC nfy_func,
     void               *p_user_data,
     const SD_REQUEST               *p_arg,
     uint32_t        arg_size);

/**
* @brief Whether the calling thread is the Reactor thread 
*/
void SD_REACTOR_AmIReactor(
    bool *p_is_reactor);

/** @}
 * End of group belonging
 */

#endif /* SD_REACTOR_H */



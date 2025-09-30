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
 
/** @addtogroup sd_session_list sd_session_list
 * @{
 */
/**
 * 
 * @file   sd_session_list.c
 * @author Keren Tal
 * @date   Fri Mar 20 00:48:32 2009
 * 
 * @brief  Module handles a static array of sessions
 */

/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */
#include <string.h>

/* project include files */ 
#include "asmlib_sd_common.h"
#include "asmlib_sd_shared_session_list.h"
#include "asmlib_sd_shared_session.h"
#include "asmlib_sd_caps.h"
#include "asmlib_sd_os_port.h"

/*****************************************************************************\
  \Definitions
\*****************************************************************************/
typedef struct _SD_SHARED_SESSION_ENTRY
{
    bool       is_valid;
    SD_SHARED_SESSION  session;
} SD_SHARED_SESSION_ENTRY;

typedef struct _SD_SHARED_SESSION_LIST
{
    SD_SHARED_SESSION_ENTRY  *entries;
    uint32_t             num_entries;
    uint32_t             num_valid_entries;
} SD_SHARED_SESSION_LIST;

typedef struct _SD_SHARED_SESSION_CAPS
{
    uint32_t max_sessions;
    uint32_t buffer_size;
} SD_SHARED_SESSION_CAPS;

/*****************************************************************************\
\Constants
\*****************************************************************************/

/*****************************************************************************\
\Variables
\*****************************************************************************/
static SD_SHARED_SESSION_LIST SessionList;
static MEMMAN_API_MemoryPoolHandle* DsdMemoryPool = NULL;
static MEMMAN_API_Allocator* DsdSharedSessionListAllocator = NULL;
static uint32_t sd_max_sessions=0u;

ASM_DEFINE_LOGGING_ID

/*****************************************************************************\
\Functions prototypes
\*****************************************************************************/
static void SessionClosedCallback(
    const SD_REACTOR_OUT_PARAMS *p_params,
    SYSTEM_STATUS                return_status);

/*****************************************************************************\
\Functions bodies
\*****************************************************************************/

/*===========================================================================*/
SYSTEM_STATUS SD_SHARED_SESSION_LIST_Init(void)
{
    SYSTEM_STATUS status = ASM_COMMON_STATUS_OK;
    uint32_t  i = 0u;

	DIAG_DECLARE_FUNCTION("SD_SHARED_SESSION_LIST_Init");
	
	DsdMemoryPool = GetDsdMemoryPoolHandle();
	sd_max_sessions=SD_GetMaxAsmlibSessions();
	DsdSharedSessionListAllocator = MEMMAN_API_CreateAllocatorP(DsdMemoryPool,(((uint32_t)sizeof(SD_SHARED_SESSION_ENTRY)))/* elemSize */,
		sd_max_sessions/* elemNumber */, 0U  /* numberIncrement - we do not allow any further memory use*/);
	if(DsdSharedSessionListAllocator == NULL)
	{
		status = ASM_COMMON_SESSION_STATUS_MEMORY_ALLOCATION_FAIL;
		ASM_ASSERT(SYSTEM_STATUS_IS_OK(status));
		ASM_ERR_OK_GO(status);
	}
	SessionList.entries = MEMMAN_API_AllocElementP(DsdMemoryPool,DsdSharedSessionListAllocator);
	if(SessionList.entries == NULL)
	{
		status = ASM_COMMON_SESSION_STATUS_MEMORY_ALLOCATION_FAIL;
		ASM_ASSERT(SYSTEM_STATUS_IS_OK(status));
		ASM_ERR_OK_GO(status);
	}
	
    /* initialize the array */
    SessionList.num_entries = sd_max_sessions;
    SessionList.num_valid_entries = 0u;
    memset((void*)(SessionList.entries), 0, (size_t)((SessionList.num_entries)*sizeof(SD_SHARED_SESSION_ENTRY))); 
	
    for (i = 0u; i < sd_max_sessions; i++)
    {
		status = SD_SHARED_SESSION_InitSession(&(SessionList.entries[i].session));
		ASM_ERR_AB(SYSTEM_STATUS_IS_OK(status));
    }

	ASM_EXIT_POINT
	
    return status;    
}

/*===========================================================================*/
SYSTEM_STATUS SD_SHARED_SESSION_LIST_Term(void)
{
    SYSTEM_STATUS status = ASM_COMMON_STATUS_OK;
	uint32_t i=0u;

	DIAG_DECLARE_FUNCTION("SD_SHARED_SESSION_LIST_Term");

    /* validate that sessions array is empty */
    if (SessionList.num_valid_entries > 0u)
    {
	ASM_ERR_RAISE(status, ASM_COMMON_STATUS_FAILURE);
    }

	for (i = 0u; i < sd_max_sessions; i++)
    {
		status = SD_SHARED_SESSION_TermSession(&(SessionList.entries[i].session));
		ASM_ERR_AB(SYSTEM_STATUS_IS_OK(status));
    }

    /* terminate the item */
    status = SD_SHARED_SESSION_Term();
    ASM_ERR_AB(SYSTEM_STATUS_IS_OK(status));

	/* validity check */
	if((DsdMemoryPool == NULL) || (SessionList.entries == NULL) || (DsdSharedSessionListAllocator == NULL))
	{
		status = ASM_COMMON_SESSION_STATUS_INVALID_PARAMS;
		ASM_ASSERT(SYSTEM_STATUS_IS_OK(status));
		ASM_ERR_OK_GO(status);
	}
	/* deallocate SdEventsPool */
	status = MEMMAN_API_FreeElementP(DsdMemoryPool, DsdSharedSessionListAllocator, SessionList.entries);
	ASM_ASSERT(SYSTEM_STATUS_IS_OK(status));
	SessionList.entries=NULL;
	status = MEMMAN_API_DestroyAllocatorP(DsdMemoryPool, DsdSharedSessionListAllocator);
	ASM_ASSERT(SYSTEM_STATUS_IS_OK(status));
	DsdSharedSessionListAllocator = NULL;

	DsdMemoryPool = NULL;
	sd_max_sessions=0u;

ASM_EXIT_POINT
    return status;
}

/*===========================================================================*/
SYSTEM_STATUS SD_SHARED_SESSION_LIST_NewSession(SD_SHARED_SESSION  **pp_session,
                                                ASMLIB_SHARED_SESSION_HANDLE hSharedSession)
{
    SYSTEM_STATUS status = ASM_COMMON_STATUS_OK;
    uint32_t  i = 0u;
 
	DIAG_DECLARE_FUNCTION("SD_SHARED_SESSION_LIST_NewSession");

    *pp_session = NULL;

	ASM_LOG_LOW_REPORT_2("Start.SessionList.num_entries=%d num_valid=%d",
		SessionList.num_entries,SessionList.num_valid_entries);

    /* validate that sessions array was allocated and the given shared session handle is valid*/
    if ((SessionList.num_entries <= 0u) || (hSharedSession == ASMLIB_SHARED_SESSION_HANDLE_INVALID))
    {
		ASM_ERR_RAISE(status, ASM_COMMON_STATUS_FAILURE);
    }
    
    /* find the next available place in the sessions array */
    for (i = 0u; i < SessionList.num_entries; i++)
    {
		if (SessionList.entries[i].is_valid == false)
		{  
			ASM_LOG_LOW_REPORT_1("Opening new session at i=%d",i);
			status = SD_SHARED_SESSION_OpenSession(
				&(SessionList.entries[i].session), 
				hSharedSession);
			ASM_ERR_AB(SYSTEM_STATUS_IS_OK(status));
			
			SessionList.entries[i].is_valid = true;
			SessionList.num_valid_entries++;
			
			*pp_session = &(SessionList.entries[i].session);
			break;
		}
    }

	ASM_LOG_LOW_REPORT_1("End.SessionList.num_valid=%d",SessionList.num_valid_entries);
    if (*pp_session == NULL)
    {
	ASM_ERR_RAISE(status, ASM_COMMON_STATUS_FAILURE);
    }

ASM_EXIT_POINT
    return status;
}

/*===========================================================================*/
SYSTEM_STATUS SD_SHARED_SESSION_LIST_DeleteSession(SD_SHARED_SESSION *p_session)
{
    SYSTEM_STATUS           status          = ASM_COMMON_STATUS_OK;
    uint32_t            session_idx      =  SD_SHARED_SESSION_INDEX_INVALID;   

	DIAG_DECLARE_FUNCTION("SD_SHARED_SESSION_LIST_DeleteSession");

	ASM_LOG_LOW_REPORT_2("Start.SessionList.num_entries=%d num_valid=%d",
		SessionList.num_entries,SessionList.num_valid_entries);

    /* validate that sessions array was allocated */
    if ((SessionList.num_entries <= 0u) || (SessionList.num_valid_entries <= 0u))
    {
		ASM_ERR_RAISE(status, ASM_COMMON_STATUS_FAILURE);
    }
    
    status = SD_SHARED_SESSION_LIST_GetSharedSessionIndexByHandle(p_session->shared_session_handle,
                                                                   &session_idx);
    ASM_ERR_AB(SYSTEM_STATUS_IS_OK(status));

    /* async call, since the session waits till all the events
       raised to client are released, and only then close.
       we do not mind when it will be done, we just keep this
       session entry "valid" till the session is actually closed, 
       so it won't be allocated for another session */
	ASM_LOG_LOW_REPORT_1("Calling SD_SHARED_SESSION_CloseSession for index=%d",
		session_idx);
    status = SD_SHARED_SESSION_CloseSession(p_session, 
				     SessionClosedCallback);
    ASM_ERR_AB(SYSTEM_STATUS_IS_OK(status));
    
    if (session_idx > sd_max_sessions)
    {
		ASM_LOG_ERROR_1("Invalid session idx = %lu!", session_idx);
		ASM_ERR_RAISE(status, ASM_COMMON_STATUS_FAILURE);
    }

    SessionList.num_valid_entries--;
	ASM_LOG_LOW_REPORT_2("End.SessionList.num_entries=%d num_valid=%d",
		SessionList.num_entries,SessionList.num_valid_entries);

ASM_EXIT_POINT
    return status;
}

/*===========================================================================*/
SD_SHARED_SESSION *SD_SHARED_SESSION_LIST_GetSharedSessionByConnSession(ASM_COMMON_SESSION_HANDLE session)
{
    SD_SHARED_SESSION *p_session     = NULL;
    bool       found         = false;
    uint32_t      session_index = 0u;

	DIAG_DECLARE_FUNCTION("SD_SHARED_SESSION_LIST_GetSharedSessionByConnSession");

    ASM_LOG_HIGH_REPORT_3("session=%lu, session list: num_entries=%lu, "
		    "num_valid_entries=%lu.",
		    session,
		    SessionList.num_entries,
		    SessionList.num_valid_entries);

    ASM_JMP_GO_S((SessionList.num_entries > 0u) &&
	    (SessionList.num_valid_entries > 0u));

    for (session_index = 0u; 
	session_index < SessionList.num_entries; 
	session_index++)
    {
		if (SessionList.entries[session_index].is_valid) 
		{
			
			found = SD_SHARED_SESSION_IsSessionExist(
				&(SessionList.entries[session_index].session),
				session);
			
			if (found == true)
			{
				p_session = &(SessionList.entries[session_index].session);
				break;
			}
		}
	}

ASM_EXIT_POINT    
    return p_session;
}

SD_SHARED_SESSION *SD_SHARED_SESSION_LIST_GetSharedSessionByHandle(ASMLIB_SHARED_SESSION_HANDLE hSharedSession)
{
    SD_SHARED_SESSION *p_session     = NULL;
    bool       found         = false;
    uint32_t      session_index = 0u;

	DIAG_DECLARE_FUNCTION("SD_SHARED_SESSION_LIST_GetSharedSessionByHandle");

    ASM_LOG_HIGH_REPORT_3("hSharedSession=%lu, session list: num_entries=%lu, "
		    "num_valid_entries=%lu.",
		    hSharedSession,
		    SessionList.num_entries,
		    SessionList.num_valid_entries);

    ASM_JMP_GO_S((SessionList.num_entries > 0u) &&
	    (SessionList.num_valid_entries > 0u) &&
		(hSharedSession!=ASMLIB_SHARED_SESSION_HANDLE_INVALID));

    for (session_index = 0u; 
	session_index < SessionList.num_entries; 
	session_index++)
    {
		found = ((SessionList.entries[session_index].session.shared_session_handle==hSharedSession)
			&& (SessionList.entries[session_index].is_valid)) 
			? true : false;
				
		if (found == true)
		{
			p_session = &(SessionList.entries[session_index].session);
			break;
		}
	}

ASM_EXIT_POINT    
    return p_session;
}


SYSTEM_STATUS SD_SHARED_SESSION_LIST_GetSharedSessionIndexByHandle(ASMLIB_SHARED_SESSION_HANDLE hSharedSession,
                                                                   uint32_t *pIdx)
{
    bool       found         = false;
    uint32_t      session_index = 0u;
    SYSTEM_STATUS           status  = ASM_COMMON_STATUS_FAILURE;

	DIAG_DECLARE_FUNCTION("SD_SHARED_SESSION_LIST_GetSharedSessionIndexByHandle");

    ASM_LOG_HIGH_REPORT_3("hSharedSession=%lu, session list: num_entries=%lu, "
		    "num_valid_entries=%lu.",
		    hSharedSession,
		    SessionList.num_entries,
		    SessionList.num_valid_entries);

    ASM_JMP_GO_S(((SessionList.num_entries > 0u) && (hSharedSession!=ASMLIB_SHARED_SESSION_HANDLE_INVALID)) /*&&
	    (SessionList.num_valid_entries > 0u)*/); /*cannot check num_valid_entries since it decrement in SD_SHARED_SESSION_LIST_DeleteSession */

    for (session_index = 0u; 
	session_index < SessionList.num_entries; 
	session_index++)
    {
		found = ((SessionList.entries[session_index].session.shared_session_handle==hSharedSession)
			&& (SessionList.entries[session_index].is_valid)) 
			? true : false;
				
		if (found == true)
		{
			*pIdx = session_index;
			status  = ASM_COMMON_STATUS_OK;
			break;
		}
	}
  ASM_EXIT_POINT 
  return status;

}
/*****************************************************************************\
\Private Functions 
\*****************************************************************************/

/** 
 * @brief 
 * @pre 
 * 
 * @param p_params 
 * @param return_status 
 * 
 * @temporal synchronous/asynchronous, immediate/long 
 * @sa 
 */
static void SessionClosedCallback(
    const SD_REACTOR_OUT_PARAMS *p_params,
    SYSTEM_STATUS                return_status)
{
    uint32_t            session_idx      = SD_SHARED_SESSION_INDEX_INVALID;   
    SYSTEM_STATUS           status = ASM_COMMON_STATUS_FAILURE;

	DIAG_DECLARE_FUNCTION("SessionClosedCallback");
	
    ASM_ERR_AB(SYSTEM_STATUS_IS_OK(return_status));
    ASM_ERR_AB(p_params->tag == E_SD_REQ_CLOSE_SESSION);
    ASM_ERR_AB(p_params->p_session != NULL);
	status = ASM_COMMON_STATUS_OK;
	

    /* release the session entry in the list */
    if (p_params->p_session != NULL)
    {
		status = SD_SHARED_SESSION_LIST_GetSharedSessionIndexByHandle(p_params->p_session->shared_session_handle,
			&session_idx);
		ASM_ERR_AB(SYSTEM_STATUS_IS_OK(status));

		if (session_idx > sd_max_sessions)
		{
			ASM_LOG_ERROR_1("Invalid session idx = %lu!", session_idx);
			ASM_ERR_RAISE(status, ASM_COMMON_STATUS_FAILURE);
		}
		
		ASM_LOG_LOW_REPORT_1("SessionClosedCallback called for index=%d",
			session_idx);
		SessionList.entries[session_idx].is_valid = false;
		SessionList.entries[session_idx].session.shared_session_handle = ASMLIB_SHARED_SESSION_HANDLE_INVALID;
		
    }
	else
	{
		ASM_LOG_ERROR_0("ERROR! p_params->p_session=NULL!");
	}

ASM_EXIT_POINT
    return;
}


/** @} end addtogroup sd_session_list
 */






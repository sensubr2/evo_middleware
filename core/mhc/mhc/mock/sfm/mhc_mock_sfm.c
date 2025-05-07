/*
   Copyright (c) NDS Limited 2013

   P R O P R I E T A R Y  &  C O N F I D E N T I A L

   The copyright of this code and related documentation together with
   any other associated intellectual property rights are vested in
   NDS Limited and may not be used except in accordance with the terms
   of the licence that you have entered into with NDS Limited.
   Use of this material without an express licence from NDS Limited
   shall be an infringement of copyright and any other intellectual
   property rights that may be incorporated with this material.
*/

/**************************************************************************************************
 *  INCLUDES                                                                                      *
 **************************************************************************************************/

/* ANSI includes */
#include <stdio.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include <assert.h>
#include <stdarg.h>
#include <pthread.h>

/* Intermodule includes */
#include "diag.h"
#include "diag_log.h"
#include "systemtime.h"
#include "systemalarm.h"
#include "systemconfig_common.h"
#include "systemconfig.h"
#include "systemutil_thread.h"
#include "systemitc_api.h"
#include "memman_api.h"

/* FUSION SFM includes */
#include "sfm_api_session.h"
#include "sfm_api_mpeg.h"
#include "sfm_api.h"

/* SFM Mock includes */
#include "mhc_mock_sfm_internal.h"
#include "mhc_utils.h"
#include "mhc_test_internal.h"

#define MHC_DIAG_ID                 (g_mhc_mock_sfm_logging_id)
#define MHC_MOCK_SFM_TRACE_INFO     ("MOCK_SFM")

/**************************************************************************************************
 *  TYPEDEFS AND MACROS                                                                           *
 **************************************************************************************************/
#define MHC_MOCK_SFM_SECTIONS_IN_CALLBACK  (5u)          /* The number of sections in the callback array. */

#define MHC_MOCK_SFM_LOCK_SESSION_MUTEX()     if (SYSTEMUTIL_THR_MutexLock(&f_mhc_mock_sfm_session_mutex) != SYSTEMUTIL_STATUS_OK) \
                                              { \
                                                  MHC_LOG_ERROR(("SYSTEMUTIL_THR_MutexLock(&f_mhc_mock_sfm_session_mutex) FAILED")); \
                                              }

#define MHC_MOCK_SFM_UNLOCK_SESSION_MUTEX()   if (SYSTEMUTIL_THR_MutexUnlock(&f_mhc_mock_sfm_session_mutex) != SYSTEMUTIL_STATUS_OK) \
                                              { \
                                                  MHC_LOG_ERROR(("SYSTEMUTIL_THR_MutexUnlock(&f_mhc_mock_sfm_session_mutex) FAILED")); \
                                              }

#define MAX_SECTION_HANDLES                   (500)

#define MHC_MOCK_SFM_MALLOC(size)             malloc(size)
#define MHC_MOCK_SFM_FREE(ptr)                free(ptr)
#define MHC_MOCK_SFM_MEM_POOL_SIZE            (16384u)

typedef enum
{
    MHC_MOCK_SFM_HANDLE_TYPE_SESSION,
    MHC_MOCK_SFM_HANDLE_TYPE_REQUEST,
    MHC_MOCK_SFM_HANDLE_TYPE_SECTION
} MHC_MOCK_SFM_HANDLE_TYPE;

typedef struct mhc_mock_sfm_section_handle
{
    union
    {
        SFM_API_SECTION_HANDLE  section_handle;
        SFM_API_SESSION_HANDLE  session_handle;
        SFM_API_REQUEST_HANDLE  request_handle;
    } handle;

    MHC_MOCK_SFM_HANDLE_TYPE    handle_type;
    bool                        is_free;
} MHC_MOCK_SFM_SECTION_HANDLE;

#define MHC_MOCK_SFM_SESSION_INDEX_START        (0u)
#define MHC_MOCK_SFM_REQUEST_INDEX_START        (100u)
#define MHC_MOCK_SFM_SECTION_INDEX_START        (200u)

#define MHC_MOCK_SFM_SESSION_INDEX_END          (99u)
#define MHC_MOCK_SFM_REQUEST_INDEX_END          (199u)
#define MHC_MOCK_SFM_SECTION_INDEX_END          (499u)

/*******************************************************************************
*   EXTERN & GLOBAL VARIABLES                                                  *
*******************************************************************************/
extern SYSTEMUTIL_CTX_Context g_mhc_mock_sfm_thread_sysutil_context;
DIAG_LOG_uiSegmentId_t        g_mhc_mock_sfm_logging_id = DIAG_LOG_INVALID_SEGMENTID;

/**************************************************************************************************
 *  LOCAL VARIABLES                                                                               *
 **************************************************************************************************/
static MHC_MOCK_SFM_SESSION                 *f_p_mhc_mock_sfm_session_list  = NULL;  /**< List of SFM sessions */
static MHC_MOCK_REQUEST_CALLBACK            *f_p_mhc_mock_sfm_response_list = NULL;  /**< List of section request responses. */
static MHC_MOCK_SFM_USER_REQUEST_HANDLER     f_mhc_mock_sfm_user_request_cb = NULL;  /**< Callback function to be used for getting section data. */
static SYSTEMUTIL_THR_Mutex_t                f_mhc_mock_sfm_session_mutex;           /**< Mutex to protect SFM session list. */
static struct timespec                       f_mhc_mock_sfm_time_normaliser;         /* static to hold the value to normalise all time by. */

/*
 * Index 0-99: For session handle.
 * Index 100-199: For request handle.
 * Index 200-499: For section handle.
 */
static MHC_MOCK_SFM_SECTION_HANDLE           f_mhc_mock_sfm_section_handle_list[MAX_SECTION_HANDLES];

/*============================================================================*/
/*                          Mock SFM Internal Functions                       */
/*============================================================================*/

/**
 * @brief Get free handle for storing session/request/section type.
 *
 * @param[in]   handle_type     Handle type (session/request/section).
 *
 * @return Index from pool of request handles.
 */
static uint32_t MHC_mock_sfm_GetFreeHandle(MHC_MOCK_SFM_HANDLE_TYPE handle_type)
{
    uint32_t        request_index;
    uint32_t        start_index;
    uint32_t        last_index;

    MHC_LOG_FN_ENTRY("MHC_mock_sfm_GetFreeHandle");

    switch (handle_type)
    {
        case MHC_MOCK_SFM_HANDLE_TYPE_SESSION:
            start_index = MHC_MOCK_SFM_SESSION_INDEX_START;
            last_index  = MHC_MOCK_SFM_SESSION_INDEX_END;
            break;

        case MHC_MOCK_SFM_HANDLE_TYPE_REQUEST:
            start_index = MHC_MOCK_SFM_REQUEST_INDEX_START;
            last_index  = MHC_MOCK_SFM_REQUEST_INDEX_END;
            break;

        case MHC_MOCK_SFM_HANDLE_TYPE_SECTION:
            start_index = MHC_MOCK_SFM_SECTION_INDEX_START;
            last_index  = MHC_MOCK_SFM_SECTION_INDEX_END;
            break;

        default:
            MHC_LOG_ERROR(("Invalid handle type"));
            break;
    }

    for (request_index = start_index; request_index < last_index; request_index++)
    {
        if (true == f_mhc_mock_sfm_section_handle_list[request_index].is_free)
        {
            f_mhc_mock_sfm_section_handle_list[request_index].is_free     = false;
            f_mhc_mock_sfm_section_handle_list[request_index].handle_type = handle_type;
            break;
        }
    }

    if (MAX_SECTION_HANDLES == request_index)
    {
        MHC_LOG_ERROR(("No free handle available for handle type: %u", handle_type));
    }

    MHC_LOG_FN_EXITI(request_index);
    return request_index;
}

/**
 * @brief Free given session handle & release the node.
 *
 * @param[in]   session_handle      Session handle.
 *
 * @retval  #MHC_INT_STATUS_OK      If the session handle is freed successfully.
 * @retval  #MHC_INT_STATUS_NOT_OK  In case of failure.
 */
static MHC_INT_STATUS MHC_mock_sfm_FreeSessionHandle(SFM_API_SESSION_HANDLE session_handle)
{
    MHC_INT_STATUS  status = MHC_INT_STATUS_NOT_OK;
    uint32_t        handle_index;

    MHC_LOG_FN_ENTRY("MHC_mock_sfm_FreeSessionHandle");

    for (handle_index = MHC_MOCK_SFM_SESSION_INDEX_START; handle_index <= MHC_MOCK_SFM_SESSION_INDEX_END; handle_index++)
    {
        if (f_mhc_mock_sfm_section_handle_list[handle_index].handle.session_handle == session_handle)
        {
            if (false == f_mhc_mock_sfm_section_handle_list[handle_index].is_free)
            {
                f_mhc_mock_sfm_section_handle_list[handle_index].is_free               = true;
                f_mhc_mock_sfm_section_handle_list[handle_index].handle.session_handle = SFM_API_SESSION_HANDLE_INVALID;
                status = MHC_INT_STATUS_OK;
            }
            else
            {
                MHC_LOG_ERROR(("Session handle already deleted"));
            }
            break;
        }
    }

    if (MAX_SECTION_HANDLES == handle_index)
    {
        MHC_LOG_ERROR(("Session handle [0x%08X] is not valid", session_handle));
    }

    MHC_LOG_FN_EXITX(status);
    return status;
}

/**
 * @brief Free given request handle & release the node.
 *
 * @param[in]   request_handle      Request handle.
 *
 * @retval  #MHC_INT_STATUS_OK      If the request handle is freed successfully.
 * @retval  #MHC_INT_STATUS_NOT_OK  In case of failure.
 */
static MHC_INT_STATUS MHC_mock_sfm_FreeRequestHandle(SFM_API_REQUEST_HANDLE request_handle)
{
    MHC_INT_STATUS  status = MHC_INT_STATUS_NOT_OK;
    uint32_t        handle_index;

    MHC_LOG_FN_ENTRY("MHC_mock_sfm_FreeRequestHandle");

    for (handle_index = MHC_MOCK_SFM_REQUEST_INDEX_START; handle_index <= MHC_MOCK_SFM_REQUEST_INDEX_END; handle_index++)
    {
        if (f_mhc_mock_sfm_section_handle_list[handle_index].handle.request_handle == request_handle)
        {
            if (false == f_mhc_mock_sfm_section_handle_list[handle_index].is_free)
            {
                f_mhc_mock_sfm_section_handle_list[handle_index].is_free               = true;
                f_mhc_mock_sfm_section_handle_list[handle_index].handle.request_handle = SFM_API_REQUEST_HANDLE_INVALID;
                status = MHC_INT_STATUS_OK;
            }
            else
            {
                MHC_LOG_ERROR(("Request handle already deleted"));
            }
            break;
        }
    }

    if (MAX_SECTION_HANDLES == handle_index)
    {
        MHC_LOG_ERROR(("Request handle [0x%08X] is not valid", request_handle));
    }

    MHC_LOG_FN_EXITX(status);
    return status;
}

/**
 * @brief Free given section handle & release the node.
 *
 * @param[in]   section_handle      Section handle.
 *
 * @retval  #MHC_INT_STATUS_OK      If the section handle is freed successfully.
 * @retval  #MHC_INT_STATUS_NOT_OK  In case of failure.
 */
static MHC_INT_STATUS MHC_mock_sfm_FreeSectionHandle(SFM_API_SECTION_HANDLE section_handle)
{
    MHC_INT_STATUS  status = MHC_INT_STATUS_NOT_OK;
    uint32_t        handle_index;

    MHC_LOG_FN_ENTRY("MHC_mock_sfm_FreeSectionHandle");

    for (handle_index = MHC_MOCK_SFM_SECTION_INDEX_START; handle_index <= MHC_MOCK_SFM_SECTION_INDEX_END; handle_index++)
    {
        if (f_mhc_mock_sfm_section_handle_list[handle_index].handle.section_handle == section_handle)
        {
            if (false == f_mhc_mock_sfm_section_handle_list[handle_index].is_free)
            {
                f_mhc_mock_sfm_section_handle_list[handle_index].is_free               = true;
                f_mhc_mock_sfm_section_handle_list[handle_index].handle.section_handle = SFM_API_SECTION_HANDLE_INVALID;
                status = MHC_INT_STATUS_OK;
            }
            else
            {
                MHC_LOG_ERROR(("Section handle already freed"));
            }
            break;
        }
    }

    if (MAX_SECTION_HANDLES == handle_index)
    {
        MHC_LOG_ERROR(("Section handle [0x%08X] is not valid", section_handle));
    }

    MHC_LOG_FN_EXITX(status);
    return status;
}

/**
 * @brief Check if given session handle is valid.
 *
 * @param[in]   session_handle      Session handle.
 *
 * @return true     If session handle is valid.
 * @return false    If session handle is invalid.
 */
static bool MHC_mock_sfm_IsValidSessionHandle(SFM_API_SESSION_HANDLE session_handle)
{
    uint32_t    request_index;
    bool        session_valid = false;

    MHC_LOG_FN_ENTRY("MHC_mock_sfm_IsValidSessionHandle");

    for (request_index = MHC_MOCK_SFM_SESSION_INDEX_START; request_index <= MHC_MOCK_SFM_SESSION_INDEX_END; request_index++)
    {
        if (MHC_MOCK_SFM_HANDLE_TYPE_SESSION == f_mhc_mock_sfm_section_handle_list[request_index].handle_type)
        {
            if ((f_mhc_mock_sfm_section_handle_list[request_index].handle.session_handle == session_handle) &&
                (false == f_mhc_mock_sfm_section_handle_list[request_index].is_free))
            {
                session_valid = true;
                break;
            }
        }
    }
    MHC_LOG_FN_EXITB(session_valid);
    return session_valid;
}

/**
 * @brief Check if given request handle is valid.
 *
 * @param[in]   request_handle      Request handle.
 *
 * @return true     If request handle is valid.
 * @return false    If request handle is invalid.
 */
static bool MHC_mock_sfm_IsValidRequestHandle(SFM_API_REQUEST_HANDLE request_handle)
{
    uint32_t    request_index;
    bool        request_valid = false;

    MHC_LOG_FN_ENTRY("MHC_mock_sfm_IsValidSessionHandle");

    for (request_index = MHC_MOCK_SFM_REQUEST_INDEX_START; request_index <= MHC_MOCK_SFM_REQUEST_INDEX_END; request_index++)
    {
        if (MHC_MOCK_SFM_HANDLE_TYPE_REQUEST == f_mhc_mock_sfm_section_handle_list[request_index].handle_type)
        {
            if ((f_mhc_mock_sfm_section_handle_list[request_index].handle.request_handle == request_handle) &&
                (false == f_mhc_mock_sfm_section_handle_list[request_index].is_free))
            {
                request_valid = true;
                break;
            }
        }
    }

    MHC_LOG_FN_EXITB(request_valid);
    return request_valid;
}

/**
 * @brief Check if given section handle is valid.
 *
 * @param[in]   section_handle      Section handle.
 *
 * @return true     If section handle is valid.
 * @return false    If section handle is invalid.
 */
static bool MHC_mock_sfm_IsValidSectionHandle(SFM_API_SECTION_HANDLE section_handle)
{
    uint32_t    request_index;
    bool        section_valid = false;

    MHC_LOG_FN_ENTRY("MHC_mock_sfm_IsValidSessionHandle");

    for (request_index = MHC_MOCK_SFM_SECTION_INDEX_START; request_index <= MHC_MOCK_SFM_SECTION_INDEX_END; request_index++)
    {
        if (MHC_MOCK_SFM_HANDLE_TYPE_SECTION == f_mhc_mock_sfm_section_handle_list[request_index].handle_type)
        {
            if ((f_mhc_mock_sfm_section_handle_list[request_index].handle.section_handle == section_handle) &&
                (false == f_mhc_mock_sfm_section_handle_list[request_index].is_free))
            {
                section_valid = true;
                break;
            }
        }
    }

    MHC_LOG_FN_EXITB(section_valid);
    return section_valid;
}

/**
 * @brief Remove section handle created.
 *
 * @param[in]   section_handle  Destroy given section handle.
 */
static void MHC_mock_sfm_DestroySectionHandle(uint32_t section_handle)
{
    MHC_INT_STATUS          status;
    MHC_MOCK_SFM_SECTION    *p_section_data;

    MHC_LOG_FN_ENTRY("MHC_mock_sfm_DestroySectionHandle");

    if (SFM_API_SECTION_HANDLE_INVALID != section_handle)
    {
        if (true == MHC_mock_sfm_IsValidSectionHandle(section_handle))
        {
            status = MHC_mock_sfm_FreeSectionHandle(section_handle);
            if (MHC_INT_STATUS_OK == status)
            {
                p_section_data = (MHC_MOCK_SFM_SECTION *)section_handle;
                if (NULL != p_section_data)
                {
                    if (NULL != p_section_data->p_section_data)
                    {
                        MHC_MOCK_SFM_FREE(p_section_data->p_section_data);
                    }

                    MHC_MOCK_SFM_FREE(p_section_data);
                }
            }
        }
    }

    MHC_LOG_FN_EXITV();
}

/**
 * @brief Remove response structure.
 *
 * @param[in] p_resp_obj    Object to remove.
 */
static void MHC_mock_sfm_RemoveSectionResponse(MHC_MOCK_REQUEST_CALLBACK *p_resp_obj)
{
    MHC_LOG_FN_ENTRY("MHC_mock_sfm_RemoveSectionResponse");

    MHC_mock_sfm_DestroySectionHandle(p_resp_obj->section_handle);

    if (NULL != p_resp_obj->next)
    {
        p_resp_obj->next->prev = p_resp_obj->prev;
    }
    if (NULL != p_resp_obj->prev)
    {
        p_resp_obj->prev->next = p_resp_obj->next;
    }
    else
    {
        f_p_mhc_mock_sfm_response_list = p_resp_obj->next;
    }

    MHC_MOCK_SFM_FREE(p_resp_obj);
}

/**
 * @brief Internal function that searchs through the list of pending requested sections.
 * It removes all elements that are associated with a particular session_handle.
 *
 * @param[in] session_handle Remove all entries in the list that are on this session.
 */
static void MHC_mock_sfm_RemoveSessionFromResponseList(SFM_API_SESSION_HANDLE session_handle)
{
    MHC_MOCK_REQUEST_CALLBACK *p_resp_obj = f_p_mhc_mock_sfm_response_list;
    MHC_MOCK_REQUEST_CALLBACK *p_next_obj;

    MHC_LOG_FN_ENTRY("MHC_mock_sfm_RemoveSessionFromResponseList");

    /* Check if session handle is valid before removing it */
    while (p_resp_obj != NULL)
    {
        p_next_obj = p_resp_obj->next;

        if(p_resp_obj->session_handle == session_handle)
        {
            MHC_mock_sfm_RemoveSectionResponse(p_resp_obj);
        }

        p_resp_obj = p_next_obj;
    }

    MHC_LOG_FN_EXITV();
}

/**
 * @brief Get SFM session structure.
 *
 * @param[in]   session_handle      SFM session handle.
 *
 * @return  Structure corresponding to given session handle.
 */
static MHC_MOCK_SFM_SESSION* MHC_mock_sfm_GetSessionInfo(SFM_API_SESSION_HANDLE session_handle)
{
    MHC_MOCK_SFM_SESSION    *p_temp_session_info;

    MHC_LOG_FN_ENTRY("MHC_mock_sfm_GetSessionInfo");

    p_temp_session_info = f_p_mhc_mock_sfm_session_list;
    while (p_temp_session_info)
    {
        if (p_temp_session_info->session_handle == session_handle)
        {
            break;
        }

        p_temp_session_info = p_temp_session_info->next;
    }

    MHC_LOG_FN_EXITP(p_temp_session_info);
    return p_temp_session_info;
}

/**
 * @brief Create session information.
 *
 * @param[in]   max_buffer_size     The max size in Kbytes of memory that a session can use to store sections.
 * @param[in]   session_listener    A listener to be called as a result of certain events @ref SFM_API_SESSION_SECTION_LISTENER.
 * @param[in]   state_listener      A listener to be called as a result of state changes to a session @ref SFM_API_SESSION_STATE_LISTENER.
 * @param[out]  p_session_handle    A pointer to the session handle.
 *
 * @retval  #MHC_INT_STATUS_OK      If session information added successfully.
 * @retval  #MHC_INT_STATUS_NOT_OK  In case of failure.
 */
static MHC_INT_STATUS MHC_mock_sfm_CreateSessionInfo(uint32_t                         buffer_size,
                                                     SFM_API_SESSION_SECTION_LISTENER section_listener,
                                                     SFM_API_SESSION_STATE_LISTENER   state_listener,
                                                     SFM_API_SESSION_HANDLE           *p_session_handle)
{
    MHC_MOCK_SFM_SESSION *p_handle;
    MHC_INT_STATUS        status = MHC_INT_STATUS_NOT_OK;
    uint32_t              request_index;

    MHC_LOG_FN_ENTRY("MHC_mock_sfm_CreateSessionInfo");

    p_handle = (MHC_MOCK_SFM_SESSION *)calloc(1, sizeof(MHC_MOCK_SFM_SESSION));
    if (p_handle == NULL)
    {
        MHC_LOG_ERROR(("Failed to allocate memory"));
    }
    else
    {
        request_index = MHC_mock_sfm_GetFreeHandle(MHC_MOCK_SFM_HANDLE_TYPE_SESSION);
        if (MAX_SECTION_HANDLES != request_index)
        {
            memset(p_handle, 0, sizeof(MHC_MOCK_SFM_SESSION));

            p_handle->session_is_suspended = true;
            p_handle->session_handle       = (uint32_t) p_handle;
            p_handle->max_buffer_size      = buffer_size;
            p_handle->state_listener       = state_listener;
            p_handle->section_listener     = section_listener;
            p_handle->p_request            = NULL;

            /* Insert at front of queue */
            p_handle->next = f_p_mhc_mock_sfm_session_list;
            f_p_mhc_mock_sfm_session_list = p_handle;

            *p_session_handle = (SFM_API_SESSION_HANDLE) p_handle->session_handle;

            f_mhc_mock_sfm_section_handle_list[request_index].handle_type = MHC_MOCK_SFM_HANDLE_TYPE_SESSION;
            f_mhc_mock_sfm_section_handle_list[request_index].handle.session_handle = *p_session_handle;

            status = MHC_INT_STATUS_OK;
        }
    }

    MHC_LOG_FN_EXITX(status);
    return status;
}

/**
 * @brief Cleanup session list.
 *
 * @retval  #MHC_INT_STATUS_OK      If the status the list cleanup is successful.
 * @retval  #MHC_INT_STATUS_NOT_OK  In case of failure.
 */
static MHC_INT_STATUS MHC_mock_sfm_CleanupSessionList(void)
{
    MHC_MOCK_SFM_SESSION *p_session_info = f_p_mhc_mock_sfm_session_list;
    MHC_INT_STATUS        status = MHC_INT_STATUS_OK;
    uint32_t              session_handle;

    MHC_LOG_FN_ENTRY("MHC_mock_sfm_CleanupSessionList");

    while (p_session_info)
    {
        if (p_session_info->p_request != NULL)
        {
            MHC_LOG_ERROR(("WARNING: Requests still present for SFM session handle %u",
                           p_session_info->session_handle));
            status = MHC_INT_STATUS_NOT_OK;
            break;
        }

        session_handle = p_session_info->session_handle;
        p_session_info = p_session_info->next;

        status = MHC_MOCK_SFM_DestroySessionHandle(session_handle);
        if (status != MHC_INT_STATUS_OK)
        {
            MHC_LOG_ERROR(("MHC_MOCK_SFM_DestroySessionHandle()=0x%08X", status));
        }
    }

    MHC_LOG_FN_EXITX(status);
    return status;
}

/**
 * @brief Create table request.
 *
 * @param[in]   p_session           Session handle.
 * @param[in]   p_request           Request structure.
 * @param[out]  p_request_handle    Output request handle.
 *
 * @retval  #MHC_INT_STATUS_OK      Created request successfully.
 * @retval  #MHC_INT_STATUS_NOT_OK  In case of failure.
 */
static MHC_INT_STATUS MHC_mock_sfm_CreateRequest(MHC_MOCK_SFM_SESSION *p_session,
                                                 MHC_MOCK_SFM_REQUEST *p_in_request,
                                                 MHC_MOCK_SFM_REQUEST **p_request_handle)
{
    MHC_INT_STATUS status = MHC_INT_STATUS_NOT_OK;
    uint32_t       request_index;

    MHC_LOG_FN_ENTRY("MHC_mock_sfm_CreateRequest");


    *p_request_handle = (MHC_MOCK_SFM_REQUEST *)MHC_MOCK_SFM_MALLOC(sizeof(MHC_MOCK_SFM_REQUEST));
    if (*p_request_handle != NULL)
    {
        request_index = MHC_mock_sfm_GetFreeHandle(MHC_MOCK_SFM_HANDLE_TYPE_REQUEST);
        if (MAX_SECTION_HANDLES != request_index)
        {
            memset(*p_request_handle, 0, sizeof(MHC_MOCK_SFM_REQUEST));

            **p_request_handle                = *p_in_request;
            (**p_request_handle).request_handle = (uint32_t)*p_request_handle;

            /* Add the request handle to session request list */
            (*p_request_handle)->next = p_session->p_request;
            p_session->p_request      = *p_request_handle;

            f_mhc_mock_sfm_section_handle_list[request_index].handle_type           = MHC_MOCK_SFM_HANDLE_TYPE_REQUEST;
            f_mhc_mock_sfm_section_handle_list[request_index].handle.request_handle = (**p_request_handle).request_handle;

            status = MHC_INT_STATUS_OK;
        }
    }

    MHC_LOG_FN_EXITX(status);
    return status;
}

/**
 * @brief Get table request information.
 *
 * @param[in]   p_session_info      Session information.
 * @param[in]   request_handle      SFM request handle.
 * @param[out]  p_request_info      SFM request information.
 *
 * @retval  #MHC_INT_STATUS_OK      If the request information is found.
 * @retval  #MHC_INT_STATUS_NOT_OK  If the request information is not found.
 */
static MHC_MOCK_SFM_REQUEST *MHC_mock_sfm_GetSfmRequestInfo(MHC_MOCK_SFM_SESSION    *p_session,
                                                            uint32_t                request_handle)
{
    MHC_MOCK_SFM_REQUEST *p_request_list = p_session->p_request;
    MHC_INT_STATUS       status = MHC_INT_STATUS_NOT_OK;

    MHC_LOG_FN_ENTRY("MHC_mock_sfm_GetSfmRequestInfo");

    while (p_request_list)
    {
        if (p_request_list->request_handle == request_handle)
        {
            status = MHC_INT_STATUS_OK;
            break;
        }

        p_request_list = p_request_list->next;
    }

    if (p_request_list == NULL)
    {
        MHC_LOG_ERROR(("Failed to find request handle [0x%08X]", request_handle));
    }

    MHC_LOG_FN_EXITP(p_request_list);
    return p_request_list;
}

/**
 * @brief Create section request handle.
 *
 * @param[in]   p_section           Section data.
 * @param[out]  p_section_handle    Section handle created from section data.
 *
 * @retval  #MHC_INT_STATUS_OK      If section handle created successfully.
 * @retval  #MHC_INT_STATUS_NOT_OK  In case of failure.
 */
static MHC_INT_STATUS MHC_mock_sfm_CreateSectionHandle(MHC_MOCK_SFM_SECTION     *p_section,
                                                       SFM_API_SECTION_HANDLE   *p_section_handle)
{
    MHC_MOCK_SFM_SECTION    *p_section_node;
    MHC_INT_STATUS          status = MHC_INT_STATUS_NOT_OK;
    uint32_t                request_index;

    MHC_LOG_FN_ENTRY("MHC_mock_sfm_CreateSectionHandle");

    *p_section_handle = 0u;

    /* Copy the section & create handle */
    p_section_node = (MHC_MOCK_SFM_SECTION *)MHC_MOCK_SFM_MALLOC(sizeof(MHC_MOCK_SFM_SECTION));
    if (p_section_node != NULL)
    {
        memset(p_section_node, 0, sizeof(MHC_MOCK_SFM_SECTION));

        request_index = MHC_mock_sfm_GetFreeHandle(MHC_MOCK_SFM_HANDLE_TYPE_SECTION);
        if (MAX_SECTION_HANDLES == request_index)
        {
            MHC_LOG_ERROR(("Failed to get free section index"));
            MHC_MOCK_SFM_FREE(p_section_node);
        }
        else
        {
            p_section_node->next           = NULL;
            p_section_node->ms_delay       = p_section->ms_delay;
            p_section_node->section_length = p_section->section_length;
            p_section_node->status         = p_section->status;

            /* Calculate the time at which the section has to be sent */
            p_section_node->when = MHC_MOCK_SFM_GetCurrentTime() + p_section_node->ms_delay;
            *p_section_handle    = (SFM_API_SECTION_HANDLE)p_section_node;

            /* Copy section data */
            if (0u != p_section->section_length)
            {
                p_section_node->p_section_data = MHC_MOCK_SFM_MALLOC(p_section->section_length);
                if (NULL != p_section_node->p_section_data)
                {
                    memcpy(p_section_node->p_section_data,
                           p_section->p_section_data,
                           p_section->section_length);
                }
            }
            f_mhc_mock_sfm_section_handle_list[request_index].handle_type           = MHC_MOCK_SFM_HANDLE_TYPE_SECTION;
            f_mhc_mock_sfm_section_handle_list[request_index].handle.section_handle = *p_section_handle;

            status = MHC_INT_STATUS_OK;
        }
    }

    MHC_LOG_FN_EXITX(status);
    return status;
}

/**
 * @brief Add section response to list for notifying sections at absolute time.
 *
 * @param[in]   session_handle  SFM session handle.
 * @param[in]   request_handle  SFM request handle.
 * @param[in]   section_handle  Section data handle.
 * @param[in]   section_status  SFM section status.
 * @param[in]   when            When the section handle to be sent.
 * @param[in]   user_tag        User tag passed while creating sections request.
 *
 * @retval  #MHC_INT_STATUS_OK      If the response is added to list successfully.
 * @retval  #MHC_INT_STATUS_NOT_OK  If the response is not added to list.
 */
static MHC_INT_STATUS MHC_mock_sfm_AddSectionResponse(uint32_t  session_handle,
                                                      uint32_t  request_handle,
                                                      uint32_t  section_handle,
                                                      uint32_t  section_status,
                                                      uint32_t  when,
                                                      uint32_t  user_tag)
{
    MHC_MOCK_REQUEST_CALLBACK   *p_request_data;
    MHC_INT_STATUS              status = MHC_INT_STATUS_NOT_OK;

    MHC_LOG_FN_ENTRY("MHC_mock_sfm_AddSectionResponse");

    p_request_data = (MHC_MOCK_REQUEST_CALLBACK *) MHC_MOCK_SFM_MALLOC(sizeof(MHC_MOCK_REQUEST_CALLBACK));
    if (p_request_data != NULL)
    {
        memset(p_request_data, 0, sizeof(MHC_MOCK_REQUEST_CALLBACK));

        p_request_data->session_handle        = session_handle;
        p_request_data->request_handle        = request_handle;
        p_request_data->section_handle        = section_handle;
        p_request_data->section_return_status = section_status;
        p_request_data->when                  = when;
        p_request_data->user_tag              = user_tag;

        /* Add to top of the queue */
        p_request_data->prev = NULL;
        p_request_data->next = f_p_mhc_mock_sfm_response_list;
        if (NULL != f_p_mhc_mock_sfm_response_list)
        {
            f_p_mhc_mock_sfm_response_list->prev = p_request_data;
        }
        f_p_mhc_mock_sfm_response_list = p_request_data;

        status = MHC_INT_STATUS_OK;
    }

    MHC_LOG_FN_EXITX(status);
    return status;
}

/**
 * @brief Internal function that searchs through the list of pending requested sections.
 * When it finds a particular request it removes it from the list.
 * @param[in]      request_handle         handle for the request to be removed from the list..
 * @return NONE.
 */
static void MHC_mock_sfm_RemoveRequestFromResponseList(SFM_API_SESSION_HANDLE request_handle)
{
    MHC_MOCK_REQUEST_CALLBACK *p_resp_obj = f_p_mhc_mock_sfm_response_list;
    MHC_MOCK_REQUEST_CALLBACK *p_next_obj;

    MHC_LOG_FN_ENTRY("MHC_mock_sfm_RemoveRequestFromResponseList");

    while(p_resp_obj != NULL)
    {
        p_next_obj = p_resp_obj->next;

        if(p_resp_obj->request_handle == request_handle)
        {
            MHC_mock_sfm_RemoveSectionResponse(p_resp_obj);
        }

        p_resp_obj = p_next_obj;
    }

    MHC_LOG_FN_EXITV();
}

/**
 * @brief Destroy section request from the list.
 *
 * @param[in]   p_session       Session structure.
 * @param[in]   p_request       Request structure.
 *
 * @retval  #MHC_INT_STATUS_OK      If the request was removed successfully.
 * @retval  #MHC_INT_STATUS_NOT_OK  In case of failure.
 */
static MHC_INT_STATUS MHC_mock_sfm_RemoveRequest(MHC_MOCK_SFM_SESSION   *p_session,
                                                 MHC_MOCK_SFM_REQUEST   *p_request)
{
    MHC_MOCK_SFM_REQUEST    *p_temp_request = p_session->p_request;
    MHC_MOCK_SFM_REQUEST    *p_prev_request = NULL;
    MHC_INT_STATUS          status = MHC_INT_STATUS_NOT_OK;
    bool                    request_found = false;

    MHC_LOG_FN_ENTRY("MHC_mock_sfm_RemoveRequest");

    if (true == MHC_mock_sfm_IsValidRequestHandle(p_request->request_handle))
    {
        while (p_temp_request != NULL)
        {
            if (p_temp_request->request_handle == p_request->request_handle)
            {
                request_found = true;
                break;
            }
            p_prev_request = p_temp_request;
            p_temp_request = p_temp_request->next;
        }

        if (request_found == true)
        {
            if (p_prev_request == NULL)
            {
                /* First entry in the list */
                p_session->p_request = p_temp_request->next;
            }
            else
            {
                p_prev_request->next = p_temp_request->next;
            }

            /* Remove request handle from response list */
            MHC_mock_sfm_RemoveRequestFromResponseList(p_temp_request->request_handle);

            /* Free request index */
            MHC_mock_sfm_FreeRequestHandle(p_temp_request->request_handle);

            /* Free up the request */
            MHC_MOCK_SFM_FREE(p_temp_request);
            status = MHC_INT_STATUS_OK;
        }
        else
        {
            MHC_LOG_WARN(("Unable to find request [0x%08X]", p_request->request_handle));
        }
    }
    MHC_LOG_FN_EXITX(status);
    return status;
}

/**
 * @brief Remove all section requests for given session info.
 *
 * @param[in, out] p_session_info   Session information from which section requests
 *                                  should be removed.
 */
static void MHC_mock_sfm_RemoveAllRequests(MHC_MOCK_SFM_SESSION   *p_session_info)
{
    MHC_MOCK_SFM_REQUEST    *p_request;
    MHC_MOCK_SFM_REQUEST    *p_next_request;

    MHC_LOG_FN_ENTRY("MHC_mock_sfm_RemoveAllRequests");

    p_request = p_session_info->p_request;

    while (p_request)
    {
        p_next_request = p_request->next;

        /* Remove section responses for given request handle */
        MHC_mock_sfm_RemoveRequestFromResponseList(p_request->request_handle);

        /* Free up the request */
        MHC_MOCK_SFM_FREE(p_request);

        p_request = p_next_request;
    }

    p_session_info->p_request = NULL;

    MHC_LOG_FN_EXITV();
}

/**
 * @brief Handle section request.
 *
 * @param[in]   p_request   Request structure.
 * @param[out]  p_when      Earlier time to process the request.
 */
static void MHC_MOCK_SFM_HandleSectionRequest(MHC_MOCK_SFM_REQUEST   *p_request,
                                              uint32_t               *p_when)
{
    MHC_MOCK_SFM_SECTION     sections[MHC_MOCK_SFM_SECTIONS_IN_CALLBACK];
    MHC_MOCK_SFM_SESSION    *p_session;
    uint32_t                 number_of_items;
    uint32_t                 loopvar;
    SFM_API_SECTION_HANDLE   sfm_section_handle;
    MHC_INT_STATUS           status;
    uint32_t                 when;

    MHC_LOG_FN_ENTRY("MHC_MOCK_SFM_HandleSectionRequest");

    /* Initialise when to wait for ever */
    *p_when = 0xFFFFFFFFu;

    if (true == MHC_mock_sfm_IsValidRequestHandle(p_request->request_handle))
    {
        /* Get section data */
        p_session = MHC_mock_sfm_GetSessionInfo(p_request->session_handle);
        if (p_session != NULL)
        {
            if (p_session->session_is_suspended == false)
            {
                if (f_mhc_mock_sfm_user_request_cb != NULL)
                {
                    /* Get section data using the section request callback registered */
                    f_mhc_mock_sfm_user_request_cb(p_request->request_handle,
                                                   p_session->media_connection_handle,
                                                   p_request->filter_params.p_user,
                                                   &number_of_items,
                                                   &sections[0]);
                }
                else
                {
                    /* Setup default values for section request if no user request
                       callback is registered */
                    if (USER_DEFINED_REQUEST == p_request->filter_type)
                    {
                        sections[0].ms_delay = p_request->filter_params.p_user->timeout;
                    }
                    else
                    {
                        sections[0].ms_delay = p_request->filter_params.private->timeout;
                    }

                    sections[0].p_section_data = NULL;
                    sections[0].section_length = 0u;
                    sections[0].status         = SFM_API_STATUS_TIMEOUT;
                    number_of_items            = 1u;
                }

                /* Create section handle */
                for (loopvar = 0u; loopvar < number_of_items; loopvar++)
                {
                    status = MHC_mock_sfm_CreateSectionHandle(&sections[loopvar],
                                                              &sfm_section_handle);

                    if (status == MHC_INT_STATUS_OK)
                    {
                        /*
                         * Add current time with delay configured to send notification
                         * with configured timeout period.
                         */
                        when = sections[loopvar].ms_delay + MHC_MOCK_SFM_GetCurrentTime();

                        /* Add the request to response list */
                        status = MHC_mock_sfm_AddSectionResponse(p_session->session_handle,
                                                                 p_request->request_handle,
                                                                 (uint32_t)sfm_section_handle,
                                                                 sections[loopvar].status,
                                                                 when,
                                                                 p_request->usertag);
                        if (MHC_INT_STATUS_OK != status)
                        {
                            MHC_LOG_ERROR(("MHC_mock_sfm_AddSectionResponse()=0x%08X", status));
                        }

                        if (*p_when > when)
                        {
                            *p_when = when;
                        }
                    }
                }
            }
        }
    }

    MHC_LOG_FN_EXITV();
}

/**
 * @brief Reprocess requests to recalculate responses.
 *
 * @param[in]    session_handle        Handle to session to reprocess requests for.
 * @param[out]   p_when                The time of the next response to be sent.
 */
static void MHC_mock_sfm_ReprocessSessionsSectionRequests(SFM_API_SESSION_HANDLE  session_handle,
                                                          uint32_t               *p_when)
{
    MHC_MOCK_SFM_SESSION  *p_session;
    MHC_MOCK_SFM_REQUEST  *p_request;

    MHC_LOG_FN_ENTRY("MHC_mock_sfm_ReprocessSessionsSectionRequests");

    MHC_mock_sfm_RemoveSessionFromResponseList(session_handle);

    p_session = MHC_mock_sfm_GetSessionInfo(session_handle);
    if (NULL == p_session)
    {
        MHC_LOG_WARN(("Session(0x%08X) is no longer valid", session_handle));
    }
    else
    {
        p_request = p_session->p_request;
        while (NULL != p_request)
        {
            MHC_MOCK_SFM_HandleSectionRequest(p_request,
                                              p_when);
            p_request = p_request->next;
        }
    }

    MHC_LOG_FN_EXITV();
}

/*============================================================================*/
/*                          Mock SFM External Functions                       */
/*============================================================================*/

/** @link MHC_MOCK_SFM_Init() MHC_MOCK_SFM_Init() @endlink */
MHC_INT_STATUS  MHC_MOCK_SFM_Init(void)
{
    MHC_INT_STATUS  mhc_status = MHC_INT_STATUS_NOT_OK;
    SYSTEM_STATUS   sys_status;
    uint32_t        request_index;

    MHC_LOG_FN_ENTRY("MHC_MOCK_SFM_Init");

    /* Register SFM mock diag segment */
    if (DIAG_LOG_STATUS_SUCCESS == DIAG_LOG_RegisterTraceSegment(
                                        (const char*)MHC_MOCK_SFM_TRACE_INFO,
                                        (uint32_t)strlen((const char*)MHC_MOCK_SFM_TRACE_INFO),
                                        NULL,
                                        &g_mhc_mock_sfm_logging_id))
    {
        /* Get the initial time so we can normalise all times later to prevent overflows */
        (void)clock_gettime(CLOCK_REALTIME, &f_mhc_mock_sfm_time_normaliser);

        sys_status = SYSTEMUTIL_THR_MutexInit(&f_mhc_mock_sfm_session_mutex,
                                              NULL,
                                              g_mhc_mock_sfm_thread_sysutil_context);
        if (SYSTEMUTIL_STATUS_OK != sys_status)
        {
            MHC_LOG_ERROR(("SYSTEMUTIL_THR_MutexInit()=0x%08X FAILED", sys_status));
        }
        else
        {
            memset(f_mhc_mock_sfm_section_handle_list, 0, sizeof(f_mhc_mock_sfm_section_handle_list));

            for (request_index = 0u; request_index < MAX_SECTION_HANDLES; request_index++)
            {
                f_mhc_mock_sfm_section_handle_list[request_index].is_free = true;
            }

            mhc_status = MHC_INT_STATUS_OK;
        }
    }

    MHC_LOG_FN_EXITX(mhc_status);
    return mhc_status;
}

/** @link MHC_MOCK_SFM_Term() MHC_MOCK_SFM_Term() @endlink */
MHC_INT_STATUS MHC_MOCK_SFM_Term(void)
{
    SYSTEM_STATUS   sys_status;
    MHC_INT_STATUS  status = MHC_INT_STATUS_NOT_OK;

    MHC_LOG_FN_ENTRY("MHC_MOCK_SFM_Term");

    /* Cleanup session list */
    status = MHC_mock_sfm_CleanupSessionList();
    if (status != MHC_INT_STATUS_OK)
    {
        MHC_LOG_ERROR(("MHC_mock_sfm_CleanupSessionList() FAILED. Status = 0x%08X", status));
    }
    else
    {
        sys_status = SYSTEMUTIL_THR_MutexDestroy(&f_mhc_mock_sfm_session_mutex);
        if (SYSTEMUTIL_STATUS_OK != sys_status)
        {
            MHC_LOG_ERROR(("SYSTEMUTIL_THR_MutexDestroy()=0x%08X FAILED", sys_status));
        }
        else
        {
            /* Cleanup DIAG segment */
            if (DIAG_LOG_STATUS_SUCCESS != DIAG_LOG_UnregisterTraceSegment(g_mhc_mock_sfm_logging_id))
            {
                status = MHC_INT_STATUS_NOT_OK;
            }
        }
    }

    return status;
}

/** @link MHC_MOCK_SFM_RegisterUserRequestCb() MHC_MOCK_SFM_RegisterUserRequestCb() @endlink */
MHC_INT_STATUS MHC_MOCK_SFM_RegisterUserRequestCb(MHC_MOCK_SFM_USER_REQUEST_HANDLER user_request_cb)
{
    MHC_INT_STATUS  status = MHC_INT_STATUS_OK;

    MHC_LOG_FN_ENTRY("MHC_MOCK_SFM_RegisterUserRequestCb");

    MHC_MOCK_SFM_LOCK_SESSION_MUTEX();

    f_mhc_mock_sfm_user_request_cb = user_request_cb;

    MHC_MOCK_SFM_UNLOCK_SESSION_MUTEX();

    MHC_LOG_FN_EXITX(status);
    return status;
}

/** @link MHC_MOCK_SFM_UnRegisterUserRequestCb() MHC_MOCK_SFM_UnRegisterUserRequestCb() @endlink */
MHC_INT_STATUS MHC_MOCK_SFM_UnRegisterUserRequestCb(MHC_MOCK_SFM_USER_REQUEST_HANDLER user_request_cb)
{
    MHC_INT_STATUS  status;

    MHC_LOG_FN_ENTRY("MHC_MOCK_SFM_UnRegisterUserRequestCb");

    MHC_MOCK_SFM_LOCK_SESSION_MUTEX();

    if (user_request_cb == f_mhc_mock_sfm_user_request_cb)
    {
        f_mhc_mock_sfm_user_request_cb = NULL;
    }
    else
    {
        MHC_LOG_ERROR(("Wrong user request callback passed for un-register"));
    }

    MHC_MOCK_SFM_UNLOCK_SESSION_MUTEX();

    MHC_LOG_FN_EXITX(status);
    return status;
}

/** @link MHC_MOCK_SFM_GetCurrentTime() MHC_MOCK_SFM_GetCurrentTime() @endlink */
uint32_t MHC_MOCK_SFM_GetCurrentTime(void)
{
    struct timespec             ts;
    uint32_t                    ms;

    (void)clock_gettime(CLOCK_REALTIME, &ts);
    ms = (((uint32_t)ts.tv_sec - (uint32_t)f_mhc_mock_sfm_time_normaliser.tv_sec) * 1000u) + ((uint32_t)ts.tv_nsec / 1000000u);

    return ms;
}

/** @link MHC_MOCK_SFM_ProcessRequestList() MHC_MOCK_SFM_ProcessRequestList() @endlink */
MHC_INT_STATUS MHC_MOCK_SFM_ProcessRequestList(uint32_t *p_when)
{
    MHC_MOCK_REQUEST_CALLBACK  *p_resp_obj = f_p_mhc_mock_sfm_response_list;
    MHC_MOCK_REQUEST_CALLBACK  *p_next_resp_obj = f_p_mhc_mock_sfm_response_list;
    MHC_MOCK_SFM_SESSION       *p_session;
    MHC_MOCK_SFM_REQUEST       *p_request;
    MHC_INT_STATUS              status = MHC_INT_STATUS_OK;
    uint32_t                    current_time;
    bool                        session_handle_valid = false;
    bool                        request_handle_valid = false;

    MHC_LOG_FN_ENTRY("MHC_MOCK_SFM_ProcessRequestList");

    MHC_MOCK_SFM_LOCK_SESSION_MUTEX();

    current_time = MHC_MOCK_SFM_GetCurrentTime();
    *p_when      = 0xFFFFFFFFu;

    while (p_resp_obj)
    {
        p_next_resp_obj = p_resp_obj->next;

        if (current_time >= p_resp_obj->when)
        {
            /* Check if the session & request handle are valid for current response object */
            session_handle_valid = MHC_mock_sfm_IsValidSessionHandle(p_resp_obj->session_handle);
            request_handle_valid = MHC_mock_sfm_IsValidRequestHandle(p_resp_obj->request_handle);

            if ((true == session_handle_valid)&&
                (true == request_handle_valid))
            {
                p_session = MHC_mock_sfm_GetSessionInfo(p_resp_obj->session_handle);
                if (NULL != p_session)
                {
                    p_request = MHC_mock_sfm_GetSfmRequestInfo(p_session,
                                                               p_resp_obj->request_handle);
                    if (NULL == p_request)
                    {
                        MHC_LOG_WARN(("Request is no longer valid."));
                        MHC_mock_sfm_RemoveSectionResponse(p_resp_obj);
                    }
                    else if (NULL == p_session)
                    {
                        MHC_LOG_WARN(("Session is no longer valid."));

                        while ((NULL != p_next_resp_obj) &&
                               (p_resp_obj->request_handle == p_next_resp_obj->request_handle))
                        {
                            p_next_resp_obj = p_next_resp_obj->next;
                        }

                        MHC_mock_sfm_RemoveRequest(p_session,
                                                   p_request);
                    }
                    else
                    {
                        /* Session is still valid */
                        if (true != p_session->session_is_suspended)
                        {
                            /* Make the callback...
                               Mutex locking is recursive so there is no need to
                               unlock the mutex to allow calling back into the SFM
                               interface from the listener. */
                            p_session->section_listener(p_resp_obj->request_handle,
                                                        p_resp_obj->section_return_status,
                                                        p_resp_obj->user_tag,
                                                        p_resp_obj->section_handle);

                            if (SFM_API_STATUS_TIMEOUT != p_resp_obj->section_return_status)
                            {
                                p_resp_obj->section_handle = SFM_API_SECTION_HANDLE_INVALID;
                            }

                            /* Delete any one-shot requests. For private requests this
                               means they have returned SFM_API_STATUS_TABLE_COMPLETE,
                               but for user-defined requets, returning a section should
                               delete the one-shot request */
                            if(( PRIVATE_REQUEST == p_request->filter_type ) &&
                               ( SFM_API_STATUS_TABLE_COMPLETE == p_resp_obj->section_return_status ) &&
                               ( 0u != (p_request->filter_params.private->control & SFM_API_MPEG_COMMON_CONTROL_ONE_SHOT)))
                            {
                                while ((NULL != p_next_resp_obj) &&
                                       (p_resp_obj->request_handle == p_next_resp_obj->request_handle))
                                {
                                    p_next_resp_obj = p_next_resp_obj->next;
                                }

                                MHC_mock_sfm_RemoveRequest(p_session, p_request);
                            }
                            else if((USER_DEFINED_REQUEST == p_request->filter_type ) &&
                                    (SFM_API_STATUS_OK == p_resp_obj->section_return_status ) &&
                                    (true == MHC_FLAG_ISSET(p_request->filter_params.p_user->control, SFM_API_MPEG_COMMON_CONTROL_ONE_SHOT)))
                            {
                                while ((NULL != p_next_resp_obj) && (p_resp_obj->request_handle == p_next_resp_obj->request_handle))
                                {
                                    p_next_resp_obj = p_next_resp_obj->next;
                                }

                                MHC_mock_sfm_RemoveRequest(p_session,
                                                           p_request);
                            }
                            else
                            {
                                MHC_mock_sfm_RemoveSectionResponse(p_resp_obj);
                                MHC_MOCK_SFM_HandleSectionRequest(p_request,
                                                                  p_when);
                            }
                        }
                    }
                }
                else
                {
                    MHC_LOG_WARN(("Session handle not found: 0x%08X", p_resp_obj->section_handle));

                    /* Remove response object */
                    MHC_mock_sfm_RemoveSectionResponse(p_resp_obj);
                }
            }
            else
            {
                MHC_LOG_ERROR(("Session handle [0x%08X][%s] Request handle [0x%08X][%s]",
                               p_resp_obj->session_handle,
                               (session_handle_valid == true) ? "VALID" : "INVALID",
                               p_resp_obj->request_handle,
                               (request_handle_valid == true) ? "VALID" : "INVALID"));

                /* Remove response object */
                MHC_mock_sfm_RemoveSectionResponse(p_resp_obj);
            }
        }
        else
        {
            if (*p_when > p_resp_obj->when)
            {
                *p_when = p_resp_obj->when;
            }
        }

        p_resp_obj = p_next_resp_obj;
    }

    MHC_MOCK_SFM_UNLOCK_SESSION_MUTEX();

    MHC_LOG_FN_EXITX(status);
    return status;
}

/** @link MHC_MOCK_SFM_DestroySessionHandle() MHC_MOCK_SFM_DestroySessionHandle() @endlink */
MHC_INT_STATUS MHC_MOCK_SFM_DestroySessionHandle(SFM_API_SESSION_HANDLE session_handle)
{
    MHC_MOCK_SFM_SESSION    *p_session_list      = f_p_mhc_mock_sfm_session_list;
    MHC_MOCK_SFM_SESSION    *p_prev_session_list = NULL;
    MHC_INT_STATUS          status               = MHC_INT_STATUS_NOT_OK;
    bool                    session_info_found   = false;

    MHC_LOG_FN_ENTRY("MHC_MOCK_SFM_DestroySessionHandle");

    MHC_MOCK_SFM_LOCK_SESSION_MUTEX();

    if (true == MHC_mock_sfm_IsValidSessionHandle(session_handle))
    {
        while (p_session_list != NULL)
        {
            if (p_session_list->session_handle == session_handle)
            {
                /* Unlink current session info from the list */
                if (p_prev_session_list != NULL)
                {
                    p_prev_session_list->next = p_session_list->next;
                }

                if (f_p_mhc_mock_sfm_session_list == p_session_list)
                {
                    f_p_mhc_mock_sfm_session_list = p_session_list->next;
                }

                session_info_found = true;
                status = MHC_INT_STATUS_OK;
                break;
            }

            p_prev_session_list = p_session_list;
            p_session_list      = p_session_list->next;
        }

        if (session_info_found == true)
        {
            /* Free up responses queued for this session */
            MHC_mock_sfm_RemoveSessionFromResponseList(p_session_list->session_handle);

            /* Remove all the requests from this session */
            MHC_mock_sfm_RemoveAllRequests(p_session_list);

            p_session_list->state_listener(p_session_list->session_handle, SFM_API_STATUS_SESSION_DESTROYED);

            MHC_mock_sfm_FreeSessionHandle(session_handle);
            MHC_MOCK_SFM_FREE(p_session_list);

            status = MHC_INT_STATUS_OK;
        }
    }

    MHC_MOCK_SFM_UNLOCK_SESSION_MUTEX();

    MHC_LOG_FN_EXITX(status);
    return status;
}

/** @link MHC_MOCK_SFM_HandleSectionCancel() MHC_MOCK_SFM_HandleSectionCancel() @endlink */
void MHC_MOCK_SFM_HandleSectionCancel(uint32_t request_handle)
{
    MHC_MOCK_SFM_SESSION *p_session;
    MHC_MOCK_SFM_REQUEST *p_request;
    MHC_INT_STATUS       status;
    uint32_t             user_tag;

    MHC_LOG_FN_ENTRY("MHC_MOCK_SFM_HandleSectionCancel");

    MHC_MOCK_SFM_LOCK_SESSION_MUTEX();

    if (true == MHC_mock_sfm_IsValidRequestHandle(request_handle))
    {
        p_request = (MHC_MOCK_SFM_REQUEST *)request_handle;
        if (NULL != p_request)
        {
            p_session = MHC_mock_sfm_GetSessionInfo(p_request->session_handle);
            if (p_session != NULL)
            {
                user_tag = p_request->usertag;

                status = MHC_mock_sfm_RemoveRequest(p_session, p_request);
                if (status != MHC_INT_STATUS_OK)
                {
                    MHC_LOG_ERROR(("MHC_mock_sfm_RemoveRequest(0x%08X, 0x%08X)=0x%08X FAILED",
                                   p_session->session_handle,
                                   p_request->request_handle));
                }
                else
                {
                    /* Notify cancel successful */
                    p_session->section_listener(request_handle,
                                                SFM_API_STATUS_CANCEL_SUCCESSFUL,
                                                user_tag,
                                                SFM_API_SECTION_HANDLE_INVALID);
                }
            }
            else
            {
                MHC_LOG_ERROR(("Session handle [0x%08X] invalid", p_request->session_handle));
            }
        }
    }
    else
    {
        MHC_LOG_ERROR(("Invalid section request handle: 0x%08X", request_handle));
    }

    MHC_MOCK_SFM_UNLOCK_SESSION_MUTEX();

    MHC_LOG_FN_EXITV();
}

/*===========================================================================*/
/*                              SFM API's                                    */
/*===========================================================================*/

/*===========================================================================*/
/**  \brief Provides the user with a pointer to an SFM section.
  *  Allows the client to retrieve section data.
  *  The size of data is returned in *section_length and a pointer to the data
  *  is returned in *section_data.
  *  Returns SFM_API_STATUS_OK if section data is retrieved successfully,
  *  otherwise returns  SFM_API_STATUS_ERROR.
  *  The data is available until SFM_API_MPEG_DeleteSection is called.
  *
  *  \note This function must never be called from within the
  *        context of an SFM callback.
  *
  *  \param[in] section_handle The handle of the section to be copied.
  *  \param[out] section_length A ptr used to store the length of the retrieved data.
  *  \param[in] section_data Address of the pointer used to store
  *             pointer to the section data.
  *  \retval #SFM_API_STATUS_OK on successful completion
  *  \retval #SFM_API_STATUS_INVALID_HANDLE if the handle is invalid
  *  \retval #SFM_API_STATUS_FAILURE on any other failure
  *  \pre The user shall have been informed of the incoming section
  *       via the listener function.
  *
  */
/*===========================================================================*/
SYSTEM_STATUS SFM_API_MPEG_GetSection(SFM_API_SECTION_HANDLE section_handle,
                                      uint32_t *section_length,
                                      uint8_t **section_data)
{
    SYSTEM_STATUS           status = SFM_API_STATUS_FAILURE;
    MHC_MOCK_SFM_SECTION     *p_section;

    MHC_LOG_FN_ENTRY("SFM_API_MPEG_GetSection");

    MHC_MOCK_SFM_LOCK_SESSION_MUTEX();

    if (true == MHC_mock_sfm_IsValidSectionHandle(section_handle))
    {
        p_section = (MHC_MOCK_SFM_SECTION *) section_handle;
        if (p_section != NULL)
        {
            *section_data   = p_section->p_section_data;
            *section_length = p_section->section_length;

            status = SFM_API_STATUS_OK;
        }
    }
    else
    {
        MHC_LOG_ERROR(("Section handle invalid: 0x%08X", section_handle));
    }

    MHC_MOCK_SFM_UNLOCK_SESSION_MUTEX();

    MHC_LOG_FN_EXITX(status);
    return status;
}

/*===========================================================================*/
/**  \brief Request for an SFM section or table, using user defined filter bytes.
  *  This request sections/tables using the versatile mask, value, mode array to specify
  *  any combination of bytes to filter on.
  *
  *  \param[in] session_handle Handle to a session.
  *  \param[in] filter_params Pointer to the structure that contains the filter parameters.
  *             Note: What this pointer points to needs to remain valid until after the return of the
  *                   corresponding call to SFM_API_MPEG_CancelRequest, SFM_SESSION_CancelAllRequests or the corresponding
  *                   one shot filter has been acquired.
  *  \param[in] persistent_request If true, this request will remain on a section filter until it is explicitly
  *             cancelled by the client. If false, the request will be removed from the filter and requeued
  *             when a section is received. Note that incorrectly setting this to true can
  *             result in resource starvation for other clients and requests with the SFM.
  *  \param[out] request_handle A handle for the client to qualify listener.
  *  \retval #SFM_API_STATUS_OK on successful completion
  *  \retval #SFM_API_STATUS_INVALID_FILTER_PARAMETERS if the filter parameters are invalid
  *  \retval #SFM_API_STATUS_INVALID_HANDLE if the handle is invalid
  *  \retval #SFM_API_STATUS_FAILURE on any other failure
  *
  */
/*===========================================================================*/
SYSTEM_STATUS SFM_API_MPEG_UserDefinedSectionRequestEx(SFM_API_SESSION_HANDLE session_handle,
                                                       SFM_API_MPEG_UserDefinedSectionFilter *filter_params,
                                                       bool persistent_request,
                                                       SFM_API_REQUEST_HANDLE *request_handle)
{
    MHC_MOCK_SFM_REQUEST     request;
    MHC_MOCK_SFM_REQUEST    *p_mhc_mock_request_handle;
    MHC_MOCK_SFM_SESSION    *p_session_info;
    SYSTEM_STATUS            sfm_status = SFM_API_STATUS_OK;
    MHC_INT_STATUS           mhc_status;
    uint32_t                 when = 0xFFFFFFFFu;

    MHC_LOG_FN_ENTRY("SFM_API_MPEG_UserDefinedSectionRequestEx");

    MHC_TEST_UNREFERENCED_PARAMETER(persistent_request);

    MHC_MOCK_SFM_LOCK_SESSION_MUTEX();

    /* Check for session handle validity */
    p_session_info = MHC_mock_sfm_GetSessionInfo(session_handle);
    if (p_session_info != NULL)
    {
        request.filter_params.p_user = filter_params;
        request.filter_type          = USER_DEFINED_REQUEST;
        request.session_handle       = session_handle;
        request.usertag              = filter_params->usertag;

        /* Create SFM request handle */
        MHC_mock_sfm_CreateRequest(p_session_info,
                                   &request,
                                   &p_mhc_mock_request_handle);

        *request_handle = (uint32_t)p_mhc_mock_request_handle;
        if (false == p_session_info->session_is_suspended)
        {
            MHC_MOCK_SFM_HandleSectionRequest(p_mhc_mock_request_handle,
                                              &when);
            mhc_status = MHC_MOCK_SFM_THREAD_PostEvent(MHC_MOCK_SFM_EVENT_RECALC_TIMEOUT,
                                                       (const void *)&when,
                                                       sizeof(uint32_t));
            if (mhc_status != MHC_INT_STATUS_OK)
            {
                MHC_LOG_ERROR(("MHC_MOCK_SFM_THREAD_PostEvent()=0x%08X FAILED", mhc_status));
            }
        }
        sfm_status = SFM_API_STATUS_OK;
    }
    else
    {
        MHC_LOG_ERROR(("Invalid session handle [0x%08X]", session_handle));
        sfm_status = SFM_API_STATUS_INVALID_HANDLE;
    }

    MHC_MOCK_SFM_UNLOCK_SESSION_MUTEX();

    MHC_LOG_FN_EXITX(sfm_status);
    return sfm_status;
}

/*===========================================================================*/
/**  \brief Cancel Request.
  *  A call to this function shall cancel the request for a specific section, as specified by
  *  the parameter request_handle, and free any stored sections associated with that request.
  *  \note This function need not be called for single shot requests which have completed.
  *  \note This function must never be called from within the context of an SFM callback.
  *  \param[in] request_handle The handle of the Request that is required to be cancelled.
  *  \retval #SFM_API_STATUS_OK on successful completion
  *  \retval #SFM_API_STATUS_INVALID_HANDLE if the handle is invalid
  *  \retval #SFM_API_STATUS_FAILURE on any other failure
  *  \pre A request, associated with request_handle shall have been created and not already cancelled.
  *
  */
 /*===========================================================================*/
SYSTEM_STATUS SFM_API_MPEG_CancelRequest(SFM_API_REQUEST_HANDLE request_handle)
{
    MHC_INT_STATUS       mhc_status;
    SYSTEM_STATUS        status = SFM_API_STATUS_FAILURE;

    MHC_LOG_FN_ENTRY("SFM_API_MPEG_CancelRequest");

    mhc_status = MHC_MOCK_SFM_THREAD_PostEvent(MHC_MOCK_SFM_SECTION_REQUEST_CANCEL,
                                               (const void *)&request_handle,
                                               sizeof(SFM_API_REQUEST_HANDLE));
    if (mhc_status != MHC_INT_STATUS_OK)
    {
        MHC_LOG_ERROR(("MHC_MOCK_SFM_THREAD_PostEvent(0x%08X)=0x%08X FAILED",
                       request_handle,
                       mhc_status));
    }
    else
    {
        status = SFM_API_STATUS_OK;
    }

    MHC_LOG_FN_EXITX(status);
    return status;
}

/*===========================================================================*/
/**  \brief Deletes a previously stored section.
  *  Deletes the section associated to the section_handle. Returns SFM_API_STATUS_OK if
  *  sucessful, SFM_API_STATUS_INVALID_HANDLE if the section_handle is invalid.
  *  Note, this function must never be called from within the context of an SFM callback.
  *
  *  \param[in] section_handle The handle of the section that can be deleted.
  *  \retval #SFM_API_STATUS_OK on successful completion
  *  \retval #SFM_API_STATUS_INVALID_HANDLE if the handle is invalid
  *  \retval #SFM_API_STATUS_FAILURE on any other failure
  *  \pre The user shall have been informed of the incoming section via the listener function.
  *
  */
/*===========================================================================*/
SYSTEM_STATUS SFM_API_MPEG_DeleteSection(SFM_API_SECTION_HANDLE section_handle)
{
    SYSTEM_STATUS         status = SFM_API_STATUS_OK;

    MHC_LOG_FN_ENTRY("SFM_API_MPEG_DeleteSection");

    MHC_MOCK_SFM_LOCK_SESSION_MUTEX();

    MHC_mock_sfm_DestroySectionHandle(section_handle);

    MHC_MOCK_SFM_UNLOCK_SESSION_MUTEX();

    MHC_LOG_FN_EXITX(status);
    return status;
}

/*===========================================================================*/
/**  \brief Creates a session between a client and the SFM & assigns media connection handle.
  *  Creates a session between a client and Section Filter Management.
  *  Assign a media connection handle to a created SFM session.
  *  \param[out] session_handle - A pointer to the session handle.
  *  \param[in]  section_listener - A listener to be called as a result of certain events \ref SFM_API_SESSION_SECTION_LISTENER.
  *  \param[in] media_connection_handle - A media connection handle to associate with this session
  *  \retval #SFM_API_STATUS_OK on successful completion
  *  \retval #SFM_API_STATUS_MEMORY_FAILURE on any memory allocation failure
  * \retval #SFM_API_STATUS_INVALID_MC_HANDLE on failure to retrieve the media connection details
  *  \retval #SFM_API_STATUS_FAILURE on any other failure
  *  \post The SFM session associated with session_handle shall enter the suspended state.
  *  \see \link SFM_API_SESSION_DestroySession SFM_API_SESSION_DestroySession \endlink.
  */
/*===========================================================================*/
SYSTEM_STATUS SFM_API_SESSION_CreateSession(uint32_t max_buffer_size,
                                            SFM_API_SESSION_HANDLE *session_handle,
                                            SFM_API_SESSION_SECTION_LISTENER section_listener,
                                            SFM_API_SESSION_STATE_LISTENER state_listener)
{
    MHC_INT_STATUS  mhc_status;
    SYSTEM_STATUS   status = SFM_API_STATUS_OK;

    MHC_LOG_FN_ENTRY("SFM_API_SESSION_CreateSession");

    MHC_MOCK_SFM_LOCK_SESSION_MUTEX();

    mhc_status = MHC_mock_sfm_CreateSessionInfo(max_buffer_size,
                                                section_listener,
                                                state_listener,
                                                session_handle);
    if (mhc_status != MHC_INT_STATUS_OK)
    {
        MHC_LOG_ERROR(("MHC_mock_sfm_CreateSessionInfo()=0x%08X FAILED", mhc_status));
        status = SFM_API_STATUS_FAILURE;
    }

    MHC_MOCK_SFM_UNLOCK_SESSION_MUTEX();

    MHC_LOG_FN_EXITX(status);
    return status;
}

/*===========================================================================*/
/** @brief Place the session in the suspended state.
  * Place a session in the suspended state, and disassociate the current session
  * from it's media connection. During the suspended state no sections shall be filtered for, but
  * all requests shall be maintained. The session may be moved back in to the active state with
  * a call to SFM_API_SESSION_AssignConnection(), at which point all section filtering shall resume.
  *
  * @param[in] session_handle - A unique identifier of this session
  * @retval #SFM_API_STATUS_OK on successful completion
  * @retval #SFM_API_STATUS_INVALID_HANDLE if the handle passed is invalid
  * @retval #SFM_API_STATUS_FAILURE on any other failure
  * @pre The SFM session associated with session_handle shall be in the active state
  * @post The SFM session associated with session_handle shall be in the suspended state
  */
/*===========================================================================*/
SYSTEM_STATUS SFM_API_SESSION_Suspend(SFM_API_SESSION_HANDLE session_handle)
{
    MHC_MOCK_SFM_SESSION    *p_session;
    SYSTEM_STATUS           status = SFM_API_STATUS_FAILURE;

    MHC_LOG_FN_ENTRY("SFM_API_SESSION_Suspend");

    MHC_MOCK_SFM_LOCK_SESSION_MUTEX();

    p_session = MHC_mock_sfm_GetSessionInfo(session_handle);
    if (p_session != NULL)
    {
        if (false == p_session->session_is_suspended)
        {
            p_session->session_is_suspended = true;
            status = SFM_API_STATUS_OK;

            /* Notify client the session is suspended */
            p_session->state_listener(session_handle,
                                      SFM_API_STATUS_SESSION_SUSPENDED);
        }
    }

    MHC_MOCK_SFM_UNLOCK_SESSION_MUTEX();

    MHC_LOG_FN_EXITX(status);
    return status;
}

/*===========================================================================*/
/** @brief Assign a media connection handle to an SFM session.
  * This function shall associate an SFM session with a specific media connection handle. This function may only
  * be called in the suspended state. Upon calling this function SFM shall transition to the active state.
  * SFM shall use parameters defined in the SFM configuration file to configure the underlying hardware to
  * fulfill requests on this session.  Two or more sessions can share the same media connection.
  *
  * @param[in] session_handle - A unique identifier of this session, see @ref SFM_API_SESSION_CreateSession
  * @param[in] media_connection_handle - A media connection handle to associate with this session
  * @param[in] flow_rate - The suggested rate of flow of incoming sections. This shall be mapped to values in the configuration
  *                         file, to define various hardware configuration settings.
  * @retval #SFM_API_STATUS_OK on successful completion
  * @retval #SFM_API_STATUS_INVALID_HANDLE if the handle passed is invalid
  * @retval #SFM_API_STATUS_INVALID_MC_HANDLE on failure to retrieve the media connection details
  * @retval #SFM_API_STATUS_FAILURE on any other failure
  * @pre The SFM session associated with session_handle shall be in the suspended state
  * @post The SFM session associated with session_handle shall be in the active state
  */
/*===========================================================================*/
SYSTEM_STATUS SFM_API_SESSION_AssignConnection(SFM_API_SESSION_HANDLE session_handle,
                                               MCM_MEDIACONN_HANDLE media_connection_handle,
                                               SFM_API_SESSION_Flow flow_rate)
{
    MHC_MOCK_SFM_SESSION *p_session;
    SYSTEM_STATUS        status = SFM_API_STATUS_FAILURE;
    MHC_INT_STATUS       mhc_status;
    uint32_t             when = 0xFFFFFFFFu;

    MHC_LOG_FN_ENTRY("SFM_API_SESSION_AssignConnection");

    MHC_MOCK_SFM_LOCK_SESSION_MUTEX();

    p_session = MHC_mock_sfm_GetSessionInfo(session_handle);
    if (p_session != NULL)
    {
        if (p_session->session_is_suspended == true)
        {
            p_session->session_is_suspended    = false;
            p_session->media_connection_handle = media_connection_handle;
            p_session->flow_rate               = flow_rate;

            MHC_mock_sfm_ReprocessSessionsSectionRequests(session_handle, &when);

            mhc_status = MHC_MOCK_SFM_THREAD_PostEvent(MHC_MOCK_SFM_EVENT_RECALC_TIMEOUT,
                                                       (const void *)&when,
                                                       sizeof(uint32_t));
            if (MHC_INT_STATUS_OK != mhc_status)
            {
                MHC_LOG_WARN(("MHC_MOCK_SFM_THREAD_PostEvent()=0x%08X FAILED", mhc_status));
            }

            status = SFM_API_STATUS_OK;
        }
    }

    MHC_MOCK_SFM_UNLOCK_SESSION_MUTEX();

    MHC_LOG_FN_EXITX(status);
    return status;
}

/*===========================================================================*/
/**  \brief Destroys a previous created session.
  *  Destroys a previously created session between a client and the SFM.
  *  If a valid session_handle is provided then this will also remove any requests
  *  associated with this session and any memory also associated with this session.
  *
  *  \param[in] session_handle - The handle of the section to destroy.
  *  \retval #SFM_API_STATUS_OK on successful completion
  *  \retval #SFM_API_STATUS_INVALID_HANDLE if the handle passed is invalid
  *  \retval #SFM_API_STATUS_FAILURE on any other failure
  *  \pre The session shall exist and be in the suspended or active states
  */
/*===========================================================================*/
SYSTEM_STATUS SFM_API_SESSION_DestroySession(SFM_API_SESSION_HANDLE session_handle)
{
    SYSTEM_STATUS        status = SFM_API_STATUS_FAILURE;
    MHC_INT_STATUS       mhc_status;

    MHC_LOG_FN_ENTRY("SFM_API_SESSION_DestroySession");

    mhc_status = MHC_MOCK_SFM_THREAD_PostEvent(MHC_MOCK_SFM_SESSION_DESTROY,
                                               (const void *)&session_handle,
                                               sizeof(SFM_API_SESSION_HANDLE));
    if (MHC_INT_STATUS_OK != mhc_status)
    {
        MHC_LOG_ERROR(("MHC_MOCK_SFM_THREAD_PostEvent()=0x%08X FAILED", mhc_status));
    }
    else
    {
        status = SFM_API_STATUS_OK;
    }

    MHC_LOG_FN_EXITX(status);
    return status;
}


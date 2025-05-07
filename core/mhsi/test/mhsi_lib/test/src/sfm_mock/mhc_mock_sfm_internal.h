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
#include <pthread.h>

#include "diag_log.h"
#include "diag_common.h"
#include "sfm_api_mpeg.h"
#include "apimhc.h"
#include "mhc_internal.h"
#include "mhc_mock_sfm.h"

/**************************************************************************************************
 *  TYPEDEFS AND MACROS                                                                           *
 **************************************************************************************************/

/* SFM Session related events */
#define MHC_MOCK_SFM_SESSION_CREATE             (0x10000001u)   /**< Request for creating SFM session. */
#define MHC_MOCK_SFM_SESSION_SUSPEND            (0x10000002u)   /**< Request for suspend SFM session. */
#define MHC_MOCK_SFM_SESSION_RESUME             (0x10000003u)   /**< Request for resume SFM session. */
#define MHC_MOCK_SFM_SESSION_DESTROY            (0x10000004u)   /**< Request for destroy SFM session. */

/* SFM Section request related events */
#define MHC_MOCK_SFM_PROCESS_SECTION_REQUEST    (0x20000001u)   /**< Process all queued up SFM section requests. */
#define MHC_MOCK_SFM_SECTION_REQUEST_CANCEL     (0x20000002u)   /**< Request for cancelling SFM section request. */
#define MHC_MOCK_SFM_EVENT_RECALC_TIMEOUT       (0x20000003u)   /**< Recalculate time until next SFM callback. */

/* SFM thread control events */
#define MHC_MOCK_SFM_THREAD_EXIT                (0x30000001u)   /**< Request to terminate mock SFM thread. */

/* The type of filter the original request was */
typedef enum
{
    PRIVATE_REQUEST,
    USER_DEFINED_REQUEST
} FILTER_TYPE;

/* Pointers to the filter parameters */
typedef union
{
    SFM_API_MPEG_PrivateSectionFilter       *private;   /**< Private section request filter parameters. */
    SFM_API_MPEG_UserDefinedSectionFilter   *p_user;    /**< User defined section request filter parameters. */
} FILTER_PARAMS;

/* Structure to represent a request details in */
typedef struct mhc_mock_sfm_request_tag
{
    struct mhc_mock_sfm_request_tag    *next;                   /**< Next request in the list. */
    FILTER_TYPE                         filter_type;            /**< Indicates whether the request was a user defined request, or a private request. */
    FILTER_PARAMS                       filter_params;          /**< The filter parameters specified on the request. */
    uint32_t                            usertag;                /**< The usertag passed in in the filter params. */
    uint32_t                            session_handle;         /**< The handle of the session the request was made on. */
    uint32_t                            request_handle;         /**< The handle of this request. */
} MHC_MOCK_SFM_REQUEST;

/* Structure to represent a session in the mock */
typedef struct mhc_mock_sfm_session_tag
{
    struct mhc_mock_sfm_session_tag    *next;                       /**< Next session in the list. */
    uint32_t                            session_handle;             /**< The handle to this session. */
    SFM_API_SESSION_SECTION_LISTENER    section_listener;           /**< The callback to call for this session section data. */
    SFM_API_SESSION_STATE_LISTENER      state_listener;             /**< The callback to call for this sessions state info. */
    MHC_MOCK_SFM_REQUEST                *p_request;                 /**< Pointer to the first p_request in the list of requests associated with this session. */
    MCM_MEDIACONN_HANDLE                media_connection_handle;    /**< The media connection currently being used by this session. */
    uint32_t                            max_buffer_size;            /**< The buffer size specified for the session. */
    SFM_API_SESSION_Flow                flow_rate;                  /**< The flow rate specified for the session. */
    bool                                session_is_suspended;       /**< Indicates whether the session is suspended, or active. */
    bool                                misused;                    /**< Session was mis-used. I.e. suspended when already suspended or made active when already active. */
} MHC_MOCK_SFM_SESSION;

/* Structure to hold section response object */
typedef struct mhc_mock_request_callback
{
    struct mhc_mock_request_callback *next;
    struct mhc_mock_request_callback *prev;
    SYSTEM_STATUS                    section_return_status;         /**< Section return status. */
    uint32_t                         section_handle;                /**< Section handle. */
    uint32_t                         when;                          /**< Absolute time to send callback. */
    uint32_t                         request_handle;                /**< SFM request handle. */
    uint32_t                         session_handle;                /**< Session handle. */
    uint32_t                         user_tag;                      /**< User tag passed while creating section request. */
} MHC_MOCK_REQUEST_CALLBACK;

/**************************************************************************************************
 *  External interfaces.
 **************************************************************************************************/

/**
 * @brief Return the the current time in milli seconds.
 *
 * @return millisecond tick value.
 *
 * Returns a 32 bit millisecond tick time value. This has been normalised to make
 * sure that no overflows occur.
 */
uint32_t MHC_MOCK_SFM_GetCurrentTime(void);

/**
 * @brief Process list of SFM requests. This function will be called every second
 *        for sending section data.
 *
 * @param[out]  p_when  Earliest time for a request to be serviced.
 */
MHC_INT_STATUS MHC_MOCK_SFM_ProcessRequestList(uint32_t *p_when);

/**
 * @brief Destory given session information.
 *
 * @param[in]   session_handle  Session handle to be destroyed.
 *
 * @retval  #MHC_INT_STATUS_OK      If session handle is destroyed successfully.
 * @retval  #MHC_INT_STATUS_NOT_OK  In case of failure.
 */
MHC_INT_STATUS MHC_MOCK_SFM_DestroySessionHandle(SFM_API_SESSION_HANDLE session_handle);

/**
 * @brief Handle section request cancel & notify cancel successful.
 *
 * @param[in]   request_handle  SFM request handle.
 *
 * @retval  #MHC_INT_STATUS_OK      If the request is removed successfully.
 * @retval  #MHC_INT_STATUS_NOT_OK  In case of any failure.
 */
void MHC_MOCK_SFM_HandleSectionCancel(uint32_t request_handle);

/**
 * @brief Post event to SFM mock thread.
 *
 * @param[in]   event           Event.
 * @param[in]   p_payload       Payload corresponding to event.
 * @param[in]   payload_size    Size of event payload @a p_payload.
 *
 * @retval  #MHC_INT_STATUS_OK      If the event is posted successfully.
 * @retval  #MHC_INT_STATUS_NOT_OK  If the event posting has failed.
 */
MHC_INT_STATUS MHC_MOCK_SFM_THREAD_PostEvent(uint32_t       event,
                                             const void    *p_payload,
                                             uint32_t       payload_size);

/**
 * @brief Handle section request. Call the section handler registered for
 *        retrieving section data.
 *
 * @param[in]   p_request           Section request.
 */
void MHC_MOCK_SFM_ProcessSectionRequest(MHC_MOCK_SFM_REQUEST   *p_request);


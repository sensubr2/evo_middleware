/*!******************************************************************************
*  Copyright (c) NDS Limited 2011-2012
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this code and related documentation together with
*  any other associated intellectual property rights are vested in
*  NDS Limited and may not be used except in accordance with the terms
*  of the license that you have entered into with NDS Limited.
*  Use of this material without an express license from NDS Limited
*  shall be an infringement of copyright and any other intellectual
*  property rights that may be incorporated with this material.
********************************************************************************
*
*  Project Name         : MDM
*  Task/Module Name     : Cache Manager
*  File Name            : mdm_cache_mgr.c
*  Author               : Sirajbabu S
*  Originated           : 22/01/13
*
*  Description          : This file will have all the internal MDM implementation
*                         for cache manager - for downloading toc and images,
*                         and store them into storage. And also it will
*                         do updations, deletions of toc/images
*******************************************************************************/
/*lint -e19 -e612 -e49 -e601 -e10 -e652 -e129 -e101 -e132 -e830 */
/* ANSI includes */
#include <string.h>
#include <stdbool.h>
#include <nds/xstd.h>
#include "stdio.h"
/* lint +e19 +e612 +e49 +e601 +e10 +e652 +e129 +e101 +e132 +e830 */

/* CMCF Includes */
#include "system_common.h"
#include "systemtime.h"
#include "systemconfig_common.h"
#include "systemconfig.h"
#include "systemitc_common.h"
#include "systemutil_thread.h"
#include "systemstring.h"
#include "system_common.h"
#include "systemalarm.h"
#include "dbengine_api.h"
#include "systemlocator.h"
#include "diag_log.h"

/* MDM API Includes */
#include "apimdm.h"
#include "apiofs.h"

/* External includes */
/*lint -e760 */
#include "deviceman.h"
#include "content_util.h"
#include "sam.h"
#include "ucos.h"
/*lint +e760 */


/* Intermodule includes */
#include "mdm_internal.h"
#include "mdm_interface.h"
#include "mdm_mdxcim_interface.h"
#include "mdm_dbe_sqlite.h"
#include "mdm_cache_mgr.h"
#include "mdm_mda_interface.h"
#include "mdm_log.h"
#include "mdm_utils.h"
#include "mdm_storage.h"

/* get toc session struct info */
#define MDM_GET_TOC_INFO(session_handle)    (f_cm_toc_session_info + MDM_GET_SESSION_NO(session_handle))

/* Max number of background caching and ondemand request*/
static  uint32_t  f_max_fg_session_count = 0;
static  uint32_t  f_max_file_session_count = 0;
static  uint32_t  f_max_toc_session_count = 0;
static  uint32_t  f_max_metadata_session_count;

/* this will tell, whether cache manager got initialized or not */
static  uint32_t   f_init_complete   = false;

/* The session information for ondemand request and caching */
static MDM_CM_FG_SESSION_INFO*      f_cm_fg_session_info  = NULL;
static MDM_CM_TOC_INFO*             f_cm_toc_session_info = NULL;
static MDM_CM_FILE_SESSION_INFO*     f_cm_file_session_info = NULL;

/* Source status */
static MDM_INT_SOURCE_STATUS f_mdm_cm_source_status = MDM_INT_SOURCE_STATUS_START;

/* The session information for ondemand metadata request */
static MDM_METADATA_INFO*           f_cm_metadata_info = NULL;

static SYSTEMALARM_ALARM_HANDLE     f_alarm_handle = SYSTEMALARM_HANDLE_ILLEGAL;

/* this variable used to know which feature(TNL/CHL/EVTL) is working with CM */
static MDM_CM_CLIENT_TYPE     f_cm_active_client_type = MDM_CM_CLIENT_TYPE_UNDEF;

/* Internal api prototype <START> */
static MDM_INT_STATUS MDM_CM_StartIndexFileDownload(
                            MDM_CM_SESSION_HANDLE session_handle);

static MDM_INT_STATUS MDM_CM_ProcessIndexFileDownload(
                            MDM_CM_SESSION_HANDLE session_handle);

static MDM_INT_STATUS  MDM_CM_DownloadAssetInfo(
                            MDM_CM_SESSION_HANDLE session_handle);

static MDM_INT_STATUS MDM_CM_HandleFGDownload(
                            MDM_CM_SESSION_HANDLE session_handle);

static MDM_INT_STATUS MDM_CM_HandleFileDownload(
                            MDM_CM_SESSION_HANDLE session_handle);

static MDM_INT_STATUS MDM_CM_InitiateFileStorage(
                                        MDM_PL_FILE_DOWNLOAD_INFO*  image_payload,
                                        uint32_t                    msg_event);

static MDM_INT_STATUS MDM_CM_HandleHeaderData(
                                        MDM_PL_HTTP_HEADER_OBJECTS*  header_data_payload);

static MDM_INT_STATUS MDM_CM_HandleFileRetry(
                                        MDM_CM_FILE_SESSION_INFO*     file_session_info);

static MDM_INT_STATUS MDM_CM_RemoveFile(
                                    uint8_t*        hask_key,
                                    uint8_t*        storage_type,
                                    uint8_t*        directroy_name);

static MDM_INT_STATUS MDM_CM_InitiateBGAssetStorage(
                                        MDM_PL_FILE_DOWNLOAD_INFO*  image_payload,
                                        uint32_t                    msg_event);

static MDM_INT_STATUS MDM_CM_InitiateFGAssetStorage(
                                        MDM_PL_FILE_DOWNLOAD_INFO*  image_payload,
                                        uint32_t                    msg_event);

static MDM_TOC_COLLECTION_DATA*  MDM_CM_GetIndexFileData(
                                            MDM_TOC_COLLECTION_DATA*   filter_list,
                                            MDM_COLLECTION_STATUS       collection_status);

static MDM_INT_STATUS MDM_CM_FileDownloadCallback(
                                MDM_CM_SESSION_HANDLE   session_handle,
                                uint32_t                response_handle,
                                uint32_t                mda_event,
                                void *                  payload,
                                uint32_t                payload_size,
                                API_MDM_RETRIEVAL_SOURCE retrieval_src);

static MDM_INT_STATUS MDM_CM_BindValues(
                                    MDM_DB_HANDLE *             db_file_handle,
                                    MDM_IMAGE_DOWNLOAD_STATUS   bind_value,
                                    uint16_t                    query_stmt );

static MDM_INT_STATUS  MDM_CM_AddRecord(
                                        MDM_CM_TOC_INFO*    toc_session_info,
                                            void*               toc_data);

#ifdef ENABLE_LP64_SUPPORT
static MDM_INT_STATUS MDM_CM_RetrieveIndexFile(
                                        MDM_CM_SESSION_HANDLE   session_handle,
                                        uint32_t                num_records_in_source,
                                        uintptr_t                response_handle);

static MDM_INT_STATUS MDM_CM_IndexFileCallback(
                                        MDM_CM_SESSION_HANDLE   session_handle,
                                        uintptr_t                client_src_handle,
                                        uint32_t                mda_event,
                                        void *                  payload,
                                        uint32_t                payload_size,
                                        API_MDM_RETRIEVAL_SOURCE retrieval_src);

#else
static MDM_INT_STATUS MDM_CM_RetrieveIndexFile(
                                        MDM_CM_SESSION_HANDLE   session_handle,
                                        uint32_t                num_records_in_source,
                                        uint32_t                response_handle);

static MDM_INT_STATUS MDM_CM_IndexFileCallback(
                                        MDM_CM_SESSION_HANDLE   session_handle,
                                        uint32_t                client_src_handle,
                                        uint32_t                mda_event,
                                        void *                  payload,
                                        uint32_t                payload_size,
                                        API_MDM_RETRIEVAL_SOURCE retrieval_src);
#endif /* ENABLE_LP64_SUPPORT */

static MDM_INT_STATUS MDM_CM_HandleAssetDownloadStatus(
                                            MDM_PL_FILE_DOWNLOAD_INFO* image_payload,
                                            uint32_t                    msg_event);

static MDM_INT_STATUS MDM_CM_BuildIndexFile(
                                        uint32_t    session_handle,
                                        uint8_t*    file_name);

static MDM_INT_STATUS MDM_CM_DownloadAsset(
                                MDM_CM_SESSION_HANDLE  session_handle);

static MDM_INT_STATUS MDM_CM_DeleteRecords(
                                    MDM_CM_SESSION_HANDLE               session_handle,
                                    MDM_TOC_IMAGE_COLLECTION_STATUS     img_download_req);

static MDM_INT_STATUS MDM_CM_EvaluateDeletionOfRecords(
                                    MDM_CM_SESSION_HANDLE           session_handle,
                                    MDM_TOC_IMAGE_COLLECTION_STATUS toc_collection_status);

#ifdef ENABLE_LP64_SUPPORT
static void MDM_CM_MetadataCallback(
                                        uint32_t    session_handle,
                                        uintptr_t    client_src_handle,
                                        uint32_t    mda_event,
                                        void *      payload,
                                        uint16_t    payload_size);

#else
static void MDM_CM_MetadataCallback(
                                        uint32_t    session_handle,
                                        uint32_t    client_src_handle,
                                        uint32_t    mda_event,
                                        void *      payload,
                                        uint16_t    payload_size);
#endif /* ENABLE_LP64_SUPPORT */

static MDM_INT_STATUS MDM_CM_ActionAlarmHandler(
                                        MDM_PL_EV_ALARM *payload);

static MDM_INT_STATUS MDM_CM_HandleChunkAvailability(
                                        MDM_PL_CHUNK_ACQUIRED* chunk_acqd_payload);

static MDM_INT_STATUS MDM_CM_ImageCachingCompleted(
                                        MDM_CM_SESSION_HANDLE   session_handle);

static MDM_INT_STATUS MDM_CM_HandleIndexFileDldError(
                                        MDM_CM_SESSION_HANDLE   session_handle,
                                        uint32_t                client_handle,
                                        uint32_t                error_status,
                                        uint32_t                event);

#ifdef ENABLE_LP64_SUPPORT
static MDM_INT_STATUS MDM_CM_HandleIndexFileRetrial(
                                        MDM_CM_SESSION_HANDLE   session_handle, uintptr_t error_status);
#else
static MDM_INT_STATUS MDM_CM_HandleIndexFileRetrial(
                                        MDM_CM_SESSION_HANDLE   session_handle, uint32_t error_status);
#endif /* ENABLE_LP64_SUPPORT */

static MDM_INT_STATUS MDM_CM_UpdateLastActivityTime(
                                        uint32_t session_handle);

static MDM_INT_STATUS MDM_CM_ActionRescueTimerHandling(void);

/* Internal api prototype <END> */

/*****************************************************************************
 *  Function Name : MDM_CM_Init
 *****************************************************************************/
 /*!
 *  \brief          This Api used to initializes the Cache Manager by
 *                  allocating max session for TOC and FG(OnDemand) session.
 *
 *  \param[in]      max_toc_clients         max toc client can use CM
 *  \param[in]      max_on_demand_session   maximum on demand session can be used by CM client
 *
 *  \return         Returns the status of the request as MDM_INT_STATUS.
 *                  possible values are
 *                  MDM_INT_STATUS_OK - Request executed successfully.
 *                  MDM_INT_STATUS_INVALID_PARAM - Invalid parameter.
 *                  MDM_INT_STATUS_NOT_OK - Unknown error occurred.
 *
 *****************************************************************************/
MDM_INT_STATUS MDM_CM_Init(
                    uint32_t max_toc_clients,
                    uint32_t max_on_demand_session,
                    uint32_t max_metadata_sessions,
                    uint32_t max_file_sessions)
{
    MDM_INT_STATUS  mdm_status = MDM_INT_STATUS_NOT_OK;

    MDM_DECLARE_FUNCTION("MDM_CM_Init");
    MDM_LOG_FN_ENTRY();

    MDM_LOG_PARAMS(("toc_client:%u OnDemand_value:%u",
                        max_toc_clients,
                        max_on_demand_session));
    do
    {
        /* all are zero, then no need to init anything */
        if(!(max_toc_clients || max_on_demand_session || max_metadata_sessions))
        {
            MDM_LOG_ERROR(("Invalid param passed"));
            mdm_status = MDM_INT_STATUS_NOT_OK;
            break;
        }
        else if(!f_init_complete)
        {
            if(max_toc_clients)
            {
                 mdm_status = MDM_CTRL_AllocateMemory(
                                             sizeof(MDM_CM_TOC_INFO) * max_toc_clients,
                                             (void **)&f_cm_toc_session_info);

                 if(NULL != f_cm_toc_session_info)
                 {
                    /* initialize all variable as Zero by default */
                    memset(f_cm_toc_session_info, 0x00, sizeof(MDM_CM_TOC_INFO) * max_toc_clients);
                    f_max_toc_session_count = max_toc_clients;
                 }
                 else
                 {
                     MDM_LOG_FATAL(("malloc failed for TOC session size:%u",
                                                      sizeof(MDM_CM_TOC_INFO) * max_toc_clients));
                    break;
                 }
            }
            if(max_on_demand_session)
            {
                mdm_status = MDM_CTRL_AllocateMemory(
                                            sizeof(MDM_CM_FG_SESSION_INFO) * max_on_demand_session,
                                            (void **)&f_cm_fg_session_info);

                if(NULL != f_cm_fg_session_info)
                {
                    /* initialize all variable as Zero by default */
                    memset(f_cm_fg_session_info, 0x00, sizeof(MDM_CM_FG_SESSION_INFO) * max_on_demand_session);
                    f_max_fg_session_count = max_on_demand_session;
                }
                else
                {
                    MDM_LOG_FATAL(("malloc failed for Ondemand session size:%u",
                                                     sizeof(MDM_CM_FG_SESSION_INFO) * max_on_demand_session));
                    break;
                }
            }

            if(max_file_sessions)
            {
                mdm_status = MDM_CTRL_AllocateMemory(
                                            sizeof(MDM_CM_FILE_SESSION_INFO) * max_file_sessions,
                                            (void **)&f_cm_file_session_info);

                if(NULL != f_cm_file_session_info)
                {
                    /* initialize all variable as Zero by default */
                    memset(f_cm_file_session_info, 0x00, sizeof(MDM_CM_FILE_SESSION_INFO) * max_file_sessions);
                    f_max_file_session_count = max_file_sessions;
                }
                else
                {
                    MDM_LOG_FATAL(("malloc failed for Ondemand session size:%u",
                                                     sizeof(MDM_CM_FILE_SESSION_INFO) * max_file_sessions));
                    break;
                }
            }

            if(max_metadata_sessions)
            {
                mdm_status = MDM_CTRL_AllocateMemory(
                                            sizeof(MDM_METADATA_INFO) * max_metadata_sessions,
                                            (void **)&f_cm_metadata_info);

                if(NULL != f_cm_metadata_info)
                {
                    /* initialize all variable as Zero by default */
                    memset(f_cm_metadata_info, 0x00, sizeof(MDM_METADATA_INFO) * max_metadata_sessions);
                    f_max_metadata_session_count = max_metadata_sessions;
                }
                else
                {
                    MDM_LOG_FATAL(("malloc failed for Ondemand session size:%u",
                                                     sizeof(MDM_METADATA_INFO) * max_metadata_sessions));
                    break;
                }
            }
            /* mark as init to avoid multiple init */
            f_init_complete = true;
        }
        else
        {
            MDM_LOG_ERROR(("Alrady CM initiated"));
            mdm_status = MDM_INT_STATUS_OK;
        }
    } while(false);

    if(MDM_INT_STATUS_OK != mdm_status)
    {
        /* return as NOT_OK */
        MDM_CM_Term( );
    }

    MDM_LOG_FN_EXIT(mdm_status);
    return (mdm_status);
}

/*****************************************************************************
 *  Function Name : MDM_CM_Term
 *****************************************************************************/
 /*!
 *  \brief          This will free all the TOC/OnDemand buffer which we allocated
 *                  during MDM_CM_Init. Basically it will used to terminate the CM
 *
 *  \return         Returns the status of the request as MDM_INT_STATUS.
 *                  possible values are
 *                  MDM_INT_STATUS_OK - Request executed successfully.
 *
 *****************************************************************************/
MDM_INT_STATUS MDM_CM_Term( void )
{
    MDM_INT_STATUS  mdm_status  = MDM_INT_STATUS_OK;

    MDM_DECLARE_FUNCTION("MDM_CM_Term");
    MDM_LOG_FN_ENTRY();

    if(f_init_complete)
    {
        if(NULL != f_cm_fg_session_info)
        {
            MDM_CTRL_FreeMemory(f_cm_fg_session_info);
            f_cm_fg_session_info = NULL;
            f_max_fg_session_count = 0U;
        }
        if(NULL != f_cm_toc_session_info)
        {
            MDM_CTRL_FreeMemory(f_cm_toc_session_info);
            f_cm_toc_session_info = NULL;
            f_max_toc_session_count = 0U;
        }
        if(NULL != f_cm_metadata_info)
        {
            MDM_CTRL_FreeMemory(f_cm_metadata_info);
            f_cm_metadata_info = NULL;
            f_max_metadata_session_count = 0U;
        }

        f_init_complete = false;
    }

    MDM_LOG_FN_EXIT(mdm_status);
    return (mdm_status);
}

/*****************************************************************************
 *  Function Name : MDM_CM_CreateSession
 *****************************************************************************/
 /*!
 *  \brief          This api used to create a session for TOC/OnDemand
 *
 *  \param[in]      client_type         It can be TNL,CHL,...
 *  \param[in]      MDM_CM_SESSION_TYPE It can be MDM_CM_SESSION_TYPE_FG/MDM_CM_SESSION_TYPE_TOC
 *
 *  \param[out]     session_handle      Session handle will be returned by CM.
 *                                      Further more communication for this request
 *                                      should be communicated by this session handle
 *                                      with CM.
 *  \return
 *                  MDM_INT_STATUS_OK - Request executed successfully.
 *                  MDM_INT_STATUS_NOT_OK - No free slot or Invalid session type.
 *
 *****************************************************************************/
MDM_INT_STATUS MDM_CM_CreateSession(
                            MDM_CM_CLIENT_TYPE      client_type,
                            MDM_CM_SESSION_TYPE     session_type,
                            MDM_CM_SESSION_HANDLE*  session_handle)
{
    MDM_INT_STATUS      mdm_status      = MDM_INT_STATUS_NOT_OK;
    uint32_t            session_no      = 0U;
    static uint32_t     unique_handle   = 0U;
    static uint32_t     mdm_metadata_unique_handle   = 0U;

    MDM_DECLARE_FUNCTION("MDM_CM_CreateSession");
    MDM_LOG_FN_ENTRY();

    if(MDM_CM_SESSION_TYPE_FG == session_type)
    {   /* create a session for Ondemand */
        for(session_no = 0U; session_no < f_max_fg_session_count; ++session_no)
        {
            if(MDM_CM_SLOT_FREE == f_cm_fg_session_info[session_no].availability)
            {
                *session_handle = MDM_GET_SESSION_HANDLE(
                                                    (uint8_t)client_type,
                                                    (uint32_t)session_type,
                                                    unique_handle,
                                                    0x00,
                                                    session_no);

                MDM_GET_NEXT_UNIQUE_SESSION_HANDLE(unique_handle);

                memset(&f_cm_fg_session_info[session_no], 0x00, sizeof(MDM_CM_FG_SESSION_INFO));

                f_cm_fg_session_info[session_no].availability = MDM_CM_SLOT_USED;
                /* store the session handle for verification */
                f_cm_fg_session_info[session_no].session_handle = *session_handle;
                MDM_LOG_INFO1(("FG Session created hdl:0x%X", *session_handle));
                mdm_status = MDM_INT_STATUS_OK;
                break;
            }
        }
    }

    else if(MDM_CM_SESSION_TYPE_FILE == session_type)
    {   /* create a session for File */
        for(session_no = 0U; session_no < f_max_file_session_count; ++session_no)
        {
            if(MDM_CM_SLOT_FREE == f_cm_file_session_info[session_no].availability)
            {
                *session_handle = MDM_GET_SESSION_HANDLE(
                                                    (uint8_t)client_type,
                                                    (uint32_t)session_type,
                                                    unique_handle,
                                                    0x00,
                                                    session_no);

                MDM_GET_NEXT_UNIQUE_SESSION_HANDLE(unique_handle);

                memset(&f_cm_file_session_info[session_no], 0x00, sizeof(MDM_CM_FILE_SESSION_INFO));

                f_cm_file_session_info[session_no].availability = MDM_CM_SLOT_USED;
                /* store the session handle for verification */
                f_cm_file_session_info[session_no].session_handle = *session_handle;
                MDM_LOG_INFO1(("File Session created hdl:0x%X", *session_handle));
                mdm_status = MDM_INT_STATUS_OK;
                break;
            }
        }
    }

    else if(MDM_CM_SESSION_TYPE_TOC == session_type)
    {   /* create a session for TOC */
        for(session_no = 0U; session_no < f_max_toc_session_count; ++session_no)
        {
           if(MDM_CM_SLOT_FREE == f_cm_toc_session_info[session_no].availability)
           {
                *session_handle =
                        MDM_GET_SESSION_HANDLE((uint8_t)client_type, (uint32_t)session_type, unique_handle, 0x00, session_no);

                MDM_GET_NEXT_UNIQUE_SESSION_HANDLE(unique_handle); /* VOD client can have two sessions at the same time. So unique handle is required.  */

                memset(&f_cm_toc_session_info[session_no], 0x00, sizeof(MDM_CM_TOC_INFO));

                f_cm_toc_session_info[session_no].availability       = MDM_CM_SLOT_USED;
                /* store the session handle for verification */
                f_cm_toc_session_info[session_no].session_handle    = *session_handle;

                /* update the last activity time */
                f_cm_toc_session_info[session_no].last_activity_time = ( OSTimeGet( )/ NUMBER_OF_OS_TICKS_PER_SECOND);

                MDM_LOG_INFO1(("BG Session created hdl:0x%X", *session_handle));
                mdm_status = MDM_INT_STATUS_OK;

                break;
            }
        }
    }
    else if(MDM_CM_SESSION_TYPE_METADATA == session_type)
    {
        for(session_no = 0U; session_no < f_max_metadata_session_count; ++session_no)
        {
           if(MDM_CM_SLOT_FREE == f_cm_metadata_info[session_no].availability)
           {
                *session_handle = MDM_GET_SESSION_HANDLE(
                                        (uint8_t)client_type,
                                        (uint32_t)session_type,
                                        mdm_metadata_unique_handle,
                                        0x00,
                                        session_no);

                MDM_GET_NEXT_UNIQUE_SESSION_HANDLE(mdm_metadata_unique_handle);

                memset(&f_cm_metadata_info[session_no], 0x00, sizeof(MDM_METADATA_INFO));

                f_cm_metadata_info[session_no].availability = MDM_CM_SLOT_USED;

                /* store the session handle for verification */
                f_cm_metadata_info[session_no].session_handle = *session_handle;

                MDM_LOG_INFO1(("Metadata Session created hdl:0x%X", *session_handle));
                mdm_status = MDM_INT_STATUS_OK;
                break;
            }
        }
        if(session_no == f_max_metadata_session_count)
        {
            MDM_LOG_FATAL(("No free slot to for Metadata session"));

            mdm_status = MDM_INT_STATUS_NOT_OK;
        }
    }
    else
    {
        MDM_LOG_WARN(("invalid session type:%u", session_type));
        mdm_status = MDM_INT_STATUS_INVALID_PARAM;
    }

    MDM_LOG_INFO1(("session type:%u max_fg_count:%u max_toc_count:%u sessionno:%u",
                                session_type, session_no, f_max_fg_session_count, f_max_toc_session_count));

    MDM_LOG_FN_EXIT(mdm_status);
    return (mdm_status);
}

/*****************************************************************************
 *  Function Name : MDM_CM_DestroySession
 *****************************************************************************/
 /*!
 *  \brief          Used to free the particular TOC/OnDemand Session
 *
 *  \param[in]      session_handle - Used to identify the particular session
 *
 *  \return         Returns the status of the request as MDM_INT_STATUS.
 *                  possible values are
 *                  MDM_INT_STATUS_OK - Request executed successfully.
 *                  MDM_INT_STATUS_INVALID_PARAM - Invalid parameter.
 *                  MDM_INT_STATUS_NOT_OK - Unknown error occurred.
 *
 *****************************************************************************/
MDM_INT_STATUS MDM_CM_DestroySession(
                        MDM_CM_SESSION_HANDLE    session_handle)
{
    MDM_CM_SESSION_TYPE         session_type;
    uint32_t                    session_no;
    MDM_INT_STATUS              mdm_status = MDM_INT_STATUS_OK;
    MDM_CM_TOC_INFO*            toc_session_info;
    MDM_TOC_COLLECTION_DATA *   toc_collection_data;
    MDM_TOC_COLLECTION_DATA *   temp_data;

    MDM_DECLARE_FUNCTION("MDM_CM_DestroySession");
    MDM_LOG_FN_ENTRY();

    session_type    = (MDM_CM_SESSION_TYPE)MDM_GET_SESSION_TYPE(session_handle);
    session_no      =  MDM_GET_SESSION_NO(session_handle);

    MDM_LOG_INFO1(("session_handle: 0x%X", session_handle));

    if( (MDM_CM_SESSION_TYPE_FG == session_type) &&
        (session_no < f_max_fg_session_count) &&
        (MDM_CM_SLOT_USED == f_cm_fg_session_info[session_no].availability) &&
        (MDM_CM_SAME_SESSION_HANDLE(session_handle,f_cm_fg_session_info[session_no].session_handle)))
    {
        memset(&f_cm_fg_session_info[session_no], 0x00, sizeof(MDM_CM_FG_SESSION_INFO));
    }
    else if((MDM_CM_SESSION_TYPE_FILE == session_type) &&
        (session_no < f_max_file_session_count) &&
        (MDM_CM_SLOT_USED == f_cm_file_session_info[session_no].availability) &&
        (MDM_CM_SAME_SESSION_HANDLE(session_handle,f_cm_file_session_info[session_no].session_handle)))
    {
        memset(&f_cm_file_session_info[session_no], 0x00, sizeof(MDM_CM_FILE_SESSION_INFO));
    }
    else if((MDM_CM_SESSION_TYPE_TOC == session_type) &&
            (session_no < f_max_toc_session_count) &&
            (MDM_CM_SLOT_USED == f_cm_toc_session_info[session_no].availability) &&
            (MDM_CM_SAME_SESSION_HANDLE(session_handle,f_cm_toc_session_info[session_no].session_handle)))
    {
        toc_session_info = MDM_GET_TOC_INFO(session_handle);

        toc_collection_data = toc_session_info->toc_collection_data;

        /* cancel the timer which CM registered for TOC retry/TOC retrieval */
        if(SYSTEMALARM_HANDLE_ILLEGAL != f_alarm_handle)
        {
            SYSTEMALARM_Cancel(f_alarm_handle);
            f_alarm_handle = SYSTEMALARM_HANDLE_ILLEGAL;
            MDM_LOG_INFO1(("CM timer canceled..."));
        }

        while(toc_collection_data)
        {
            temp_data = toc_collection_data->next;

            mdm_status = toc_session_info->schema_cbk.free_data_cbk(
                                                    toc_collection_data,
                                                    MDM_CM_FREE_DATA_TYPE_CLIENT_DATA);
            if(MDM_INT_STATUS_OK != mdm_status)
            {
                MDM_LOG_ERROR(("client callback failed fo free data"));
                break;
            }

            MDM_CTRL_FreeMemory(toc_collection_data);
            toc_collection_data = temp_data;
            MDM_LOG_INFO1(("Free the linked list data"));
        }

        memset(&f_cm_toc_session_info[session_no], 0x00, sizeof(MDM_CM_TOC_INFO));
    }
    else if((MDM_CM_SESSION_TYPE_METADATA == session_type) &&
            (MDM_CM_SLOT_USED == f_cm_metadata_info[session_no].availability) &&
            (session_no < f_max_metadata_session_count ) &&
            (session_handle == f_cm_metadata_info[session_no].session_handle) &&
            (MDM_CM_SAME_SESSION_HANDLE(session_handle,f_cm_metadata_info[session_no].session_handle)))
    {
        mdm_status = MDM_MDA_ClearDataFromSource(
                                session_handle,
                                f_cm_metadata_info[session_no].metadata_retrieval_source);

        memset(&f_cm_metadata_info [session_no], 0x00, sizeof(MDM_METADATA_INFO));
    }
    else
    {
        MDM_LOG_INFO1(("invalid session handle passed:0x%X session no:%u", session_handle, session_no));
        mdm_status = MDM_INT_STATUS_INVALID_PARAM;
    }

    MDM_LOG_FN_EXIT(mdm_status);
    return (mdm_status);
}

/*****************************************************************************
 *  Function Name : MDM_CM_ProcessMsg
 *****************************************************************************/
 /*!
 *  \brief          Action handler for Cache manager events. This api will call
 *                  corresponding function based on given  received message event
 *
 *  \param[in]      event           - message event value.
 *  \param[in]      event_payload   - event payload.
 *
 *  \return         Returns the status of the request as MDM_INT_STATUS.
 *                  possible values are
 *                  MDM_INT_STATUS_OK - Request executed successfully.
 *                  MDM_INT_STATUS_NOT_OK - Unknown error occurred.
 *
 *****************************************************************************/
MDM_INT_STATUS MDM_CM_ProcessMsg(
                            uint32_t    event,
                            void *      event_payload)
{
    MDM_INT_STATUS              mdm_status = MDM_INT_STATUS_NOT_OK;
    MDM_PL_EV_TOC_ACQUIRED*     toc_acquired_payload;
    MDM_PL_EV_TOC_RETRY_ERROR*  toc_retry_error;
    MDM_PL_FILE_DOWNLOAD_INFO*  mdm_pl_file;
    MDM_CM_PL_REMOVE_RECORD*    payload;
    MDM_PL_SOURCE_STATUS*       pl_source;
    MDM_PL_TOC_FILE_ACQUIRED*   pl_toc_file_acq;
    MDM_PL_EV_ALARM *           timer_payload;
    uint32_t                    session_handle = MDM_CM_INVALID_SESSION_HANDLE;
    MDM_CM_DOWNLOAD_TYPE        download_type = MDM_CM_DOWNLOAD_TYPE_UNDEF;
    MDM_CM_TOC_INFO*            toc_session_info = NULL;
    MDM_ALARM_INFO*             alarm_info = NULL;
    API_MDM_RETRIEVAL_SOURCE    retrieval_type = API_MDM_RETRIEVAL_SOURCE_UNDEF;
    MDM_PL_HTTP_HEADER_OBJECTS*  pl_header_data = NULL;

    MDM_DECLARE_FUNCTION("MDM_CM_ProcessMsg");
    MDM_LOG_FN_ENTRY();

    do
    {
        MDM_LOG_INFO1(("CM msg:0x%x",event));

        if(NULL == event_payload)
        {
            MDM_LOG_FATAL(("event_payload is NULL"));
            break;
        }

        /* extract only 16 bits to get exact event */
        switch(MDM_GET_EVENT(event))
        {
            case MDM_INT_EV_TOC_ACQUIRED:
            {
                toc_acquired_payload = event_payload;

                session_handle = toc_acquired_payload->session_handle;

                mdm_status = MDM_CM_RetrieveIndexFile(
                                                toc_acquired_payload->session_handle,
                                                toc_acquired_payload->total_available_assets,
                                                toc_acquired_payload->client_src_handle);
            }
            break;

            case MDM_INT_EV_TOC_FILE_ACQUIRED:
            {
                pl_toc_file_acq = event_payload;
                session_handle  = pl_toc_file_acq->session_handle;

                mdm_status = MDM_CM_BuildIndexFile(
                                                pl_toc_file_acq->session_handle,
                                                pl_toc_file_acq->file_name);
            }
            break;

            case MDM_INT_EV_TOC_RETRY_ERROR:
            {
                toc_retry_error = event_payload;
                session_handle  = toc_retry_error->session_handle;

                /* CM need client src handle to destroy CMDC request and property collection
                 * handles incase of retry failed as well . During error case also we need
                 * proper client_src_handle to destroy cmdc request handle*/
                mdm_status = MDM_CM_RetrieveIndexFile(
                                                toc_retry_error->session_handle,
                                                toc_retry_error->total_available_assets,
                                                toc_retry_error->client_src_handle);
            }
            break;

            case MDM_INT_EV_FILE_DOWNLOAD_SUCCESS:
            case MDM_INT_EV_FILE_DOWNLOAD_FAILED:
            {
                mdm_pl_file = event_payload;
                session_handle = mdm_pl_file->session_handle;

                if(MDM_CM_SESSION_TYPE_FG != (MDM_CM_SESSION_TYPE) MDM_GET_SESSION_TYPE(mdm_pl_file->session_handle)
                    && MDM_CM_SESSION_TYPE_FILE != (MDM_CM_SESSION_TYPE) MDM_GET_SESSION_TYPE(mdm_pl_file->session_handle))
                {
                    toc_session_info = MDM_GET_TOC_INFO(mdm_pl_file->session_handle);
                    if((MDM_INT_EV_FILE_DOWNLOAD_FAILED == MDM_GET_EVENT(event)) &&
                        ((uint32_t)MDM_CM_FILE_STATE_TOC_INPROGRESS == toc_session_info->file_state))
                    {
                        MDM_LOG_INFO1(("Index File download failure error status %d",mdm_pl_file->download_error_status));

                        mdm_status = MDM_CM_HandleIndexFileDldError(
                                                                mdm_pl_file->session_handle,
                                                                mdm_pl_file->response_handle,
                                                                mdm_pl_file->download_error_status,
                                                                event);
                    }
                    /* MDM requested CHUNK for mlist file and it is failed. Hence the failure msg
                     * will posted to MDM Low priority Q. In meanwhile, Wifio/Ethernet got removed
                     * and the source removed status will be posted to MDM High Priority Q.
                     * Source removal msg will be processed from High priority Q and it will
                     * mark the file_state variable as IDLE after that Low priorty Q msg will be
                     * taken and CHUNK failure msg will be processed. In this case, this should
                     * go and handle TOC. But it was going to Image handling and trying to de-refer
                     * image url. Obviously image Url will be Null. Because image url will be filled
                     * only incase of image downloading and not during TOC downloading. So, It is crashing
                     * by De-referring NULL image url. Now we handled this use case based on
                     * file state and also freeing resource
                     */
                    else if((uint32_t)MDM_CM_FILE_STATE_IDLE == toc_session_info->file_state)
                    {
                        MDM_LOG_INFO1(("File State is IDLE", retrieval_type));

                        /* if image_acquired_mask is non zero, then request should belongs to image .
                         * otherwise it should be belongs to TOC */
                        if(toc_session_info->image_acquired_mask)
                        {
                            retrieval_type = toc_session_info->bg_download_info.image_retrieval_type;
                            MDM_LOG_INFO1(("IMAGE retrieval type:%u", retrieval_type));
                        }
                        else
                        {
                            retrieval_type = toc_session_info->toc_param.retrieval_type;
                            MDM_LOG_INFO1(("TOC retrieval type:%u", retrieval_type));
                        }

                        /* free the resource of source like HTTP/CMDC */
                        mdm_status = MDM_MDA_CloseDownload(
                                                        mdm_pl_file->session_handle,
                                                        retrieval_type,
                                                        mdm_pl_file->response_handle);
                    }
                    else
                    {
                        mdm_status = MDM_CM_HandleAssetDownloadStatus(
                                                        mdm_pl_file,
                                                        MDM_GET_EVENT(event));
                    }
                }
                else
                {
                    mdm_status = MDM_CM_HandleAssetDownloadStatus(
                                                        mdm_pl_file,
                                                        MDM_GET_EVENT(event));
                }
            }
            break;

            case MDM_INT_EV_HEADER_DATA_ACQUIRED:
            {
                pl_header_data = (MDM_PL_HTTP_HEADER_OBJECTS*)event_payload;
                if(NULL != pl_header_data)
                {
                    if((MDM_CM_SESSION_TYPE_FILE == (MDM_CM_SESSION_TYPE) MDM_GET_SESSION_TYPE(pl_header_data->session_handle))
                        || (MDM_CM_SESSION_TYPE_TOC == (MDM_CM_SESSION_TYPE) MDM_GET_SESSION_TYPE(pl_header_data->session_handle)))
                    {
                        mdm_status = MDM_CM_HandleHeaderData(pl_header_data);
                    }
                }

            }
            break;

            case MDM_INT_EV_PARTIAL_RECORDS_DELETED:
            {
                payload = event_payload;

                session_handle = payload->session_handle;

                mdm_status = MDM_CM_DeleteRecords(
                                            payload->session_handle,
                                            payload->image_collection_status);
            }
            break;

            case MDM_INT_EV_ALL_RECORDS_DELETED:
            {
                payload = event_payload;

                session_handle = payload->session_handle;

                mdm_status = MDM_INT_STATUS_OK;

                if(MDM_IMAGE_COLLECTION_REQUIRED == payload->image_collection_status)
                {
                    download_type = MDM_CM_DOWNLOAD_TYPE_IMAGES;
                }
                else if(MDM_TOC_COLLECTION_REQUIRED == payload->image_collection_status)
                {
                    download_type = MDM_CM_DOWNLOAD_TYPE_TOC_AND_IMAGES;
                }

                if(MDM_TOC_IMAGE_COLLECTION_UNDEF != payload->image_collection_status)
                {
                    /* start image download */
                    mdm_status = MDM_CM_StartDownload(session_handle, download_type);
                }
            }
            break;

            case MDM_INT_EV_SOURCE_ACTIVE_STATUS:
            {
                pl_source = event_payload;

                /* inform cm about source active/inactive status */
                mdm_status = MDM_CM_ProcessClientEvent(
                                            MDM_CM_EVENT_INFO_TYPE_SOURCE,
                                            pl_source->source_status);
            }
            break;

            case MDM_INT_EV_MEDIA_CHUNK_ACQUIRED:
            {
                MDM_PL_CHUNK_ACQUIRED* pl_chunk_acqd =
                                        (MDM_PL_CHUNK_ACQUIRED*)event_payload;

                session_handle = pl_chunk_acqd->session_handle;

                mdm_status = MDM_CM_HandleChunkAvailability(pl_chunk_acqd);
            }
            break;

            case MDM_INT_EV_FILE_ACQUIRED:
            {
                MDM_PL_FILE_ACQUIRED_INFO* file_acq_info =
                                        (MDM_PL_FILE_ACQUIRED_INFO*)event_payload;

                session_handle = file_acq_info->session_handle;

                mdm_status = MDM_CM_BuildIndexFile(
                                            file_acq_info->session_handle,
                                            file_acq_info->file_name);
            }
            break;

            case MDM_INT_EV_ALARM:
            {
                timer_payload = (MDM_PL_EV_ALARM*)event_payload;

                mdm_status = MDM_CM_ActionAlarmHandler(timer_payload);

                /* extract session handle from alarm info */
                alarm_info = (MDM_ALARM_INFO *) timer_payload->user_tag;
                session_handle = alarm_info->session_handle;
            }
            break;

            case MDM_INT_EV_RESCUE_TIMER:
            {
                mdm_status = MDM_CM_ActionRescueTimerHandling( );
            }
            break;

            default:
            {
                MDM_LOG_ERROR(("***INVALID msg posted to CM ****"));
            }
            break;
        }
    } while(false);

    if(MDM_INT_EV_RESCUE_TIMER != MDM_GET_EVENT(event))
    {
        MDM_CM_UpdateLastActivityTime(session_handle);
    }

    if(MDM_INT_STATUS_OK != mdm_status)
    {
       MDM_LOG_ERROR(("Failed to process Evt:0x%X", MDM_GET_EVENT(event)));
    }

    MDM_LOG_FN_EXIT(mdm_status);
    return(mdm_status);
}

/*****************************************************************************
 *  Function Name : MDM_CM_StartDownload
 *****************************************************************************/
 /*!
 *  \brief          Used to download TOC, BG or FG ( Ondemand ) files or images
 *
 *  \param[in]      session_handle  - Used to identify the particular session
 *  \param[in]      download_type  - It can be TOC & images OR IMAGES
 *
 *  \return         Returns the status of the request as MDM_INT_STATUS.
 *                  possible values are
 *                  MDM_INT_STATUS_OK - Request executed successfully.
 *                  MDM_INT_STATUS_INVALID_PARAM - Invalid parameter.
 *                  MDM_INT_STATUS_NOT_OK - Unknown error occurred.
 *
 *****************************************************************************/
MDM_INT_STATUS MDM_CM_StartDownload(
                        MDM_CM_SESSION_HANDLE   session_handle,
                        MDM_CM_DOWNLOAD_TYPE    download_type)
{
    MDM_INT_STATUS      mdm_status = MDM_INT_STATUS_INVALID_PARAM;
    MDM_CM_SESSION_TYPE session_type;

    MDM_DECLARE_FUNCTION("MDM_CM_StartDownload");
    MDM_LOG_FN_ENTRY();

    MDM_LOG_INFO1(("SessionType:0x%x", session_handle));

    session_type = (MDM_CM_SESSION_TYPE)MDM_GET_SESSION_TYPE(session_handle);

    if( (MDM_CM_SESSION_TYPE_TOC == session_type) &&
        ((uint32_t)download_type & (uint32_t)MDM_CM_DOWNLOAD_TYPE_CFG))
    {
        MDM_CM_SetCurrentClientType((MDM_CM_CLIENT_TYPE)(MDM_GET_CLIENT_TYPE(session_handle)));
        /* This is to avoid Marking the records to delete for vod client's cfg request with secondary session */
        mdm_status = MDM_CM_ProcessIndexFileDownload(session_handle);
    }
    else if( (MDM_CM_SESSION_TYPE_TOC == session_type) &&
        ((uint32_t)download_type & (uint32_t)MDM_CM_DOWNLOAD_TYPE_TOC_AND_IMAGES))
    {
        /* extract client type from session and set as current active feature */
        MDM_CM_SetCurrentClientType((MDM_CM_CLIENT_TYPE)(MDM_GET_CLIENT_TYPE(session_handle)));
        mdm_status = MDM_CM_StartIndexFileDownload(session_handle);
    }
    else if((MDM_CM_SESSION_TYPE_TOC == session_type) &&
            ((uint32_t)download_type & (uint32_t)MDM_CM_DOWNLOAD_TYPE_IMAGES))
    {
        mdm_status = MDM_CM_DownloadAsset(session_handle);
    }
    else if(MDM_CM_SESSION_TYPE_FG == session_type)
    {
        mdm_status = MDM_CM_HandleFGDownload(session_handle);
    }
    else if(MDM_CM_SESSION_TYPE_FILE == session_type)
    {
        mdm_status = MDM_CM_HandleFileDownload(session_handle);
    }
    else
    {
        MDM_LOG_WARN(("Invalid input:0x%X OnlyImgDl:%d",
                                    session_handle,
                                    download_type));
    }

    MDM_LOG_FN_EXIT(mdm_status);
    return (mdm_status);
}

/*****************************************************************************
 *  Function Name : MDM_CM_DownloadAsset
 *****************************************************************************/
 /*!
 *  \brief          this function will retrieve records from database and go for
 *                  image download with correspoding source like http/mhc
 *
 *  \param[in]      session_handle  - Used to identify the particular session
 *
 *  \return         Returns the status of the request as MDM_INT_STATUS.
 *                  possible values are
 *                  MDM_INT_STATUS_OK - Request executed successfully.
 *                  MDM_INT_STATUS_INVALID_PARAM - Invalid parameter.
 *                  MDM_INT_STATUS_NOT_OK - Unknown error occurred.
 *
 *****************************************************************************/
static MDM_INT_STATUS MDM_CM_DownloadAsset(
                            MDM_CM_SESSION_HANDLE session_handle)
{
    MDM_INT_STATUS              mdm_status      = MDM_INT_STATUS_OK;
    uint32_t                    request_index   = 0U;
    uint8_t*                    image_url       = NULL;
    MDM_CM_TOC_INFO*            toc_session_info= NULL;
    MDM_CM_BG_SESSION_INFO*     download_info   = NULL;
    bool                        reset_query_stmnt = true;

    MDM_DECLARE_FUNCTION("MDM_CM_DownloadAsset");
    MDM_LOG_FN_ENTRY();

    toc_session_info = MDM_GET_TOC_INFO(session_handle);

    if(MDM_CM_SAME_SESSION_HANDLE(session_handle, toc_session_info->session_handle) && (toc_session_info->image_acquired_mask == 0))
    {
        toc_session_info->file_state = (uint32_t)MDM_CM_FILE_STATE_IMAGE_COLLECTION_IN_PROGRESS;

        if(MDM_CM_INT_STATE_RUNNING == toc_session_info->state)
        {
            download_info = &toc_session_info->bg_download_info;

            /* reset acquired mask */
            toc_session_info->image_acquired_mask = 0U;

            /* Bind every time before retrieving the next record for downloading */
            mdm_status = MDM_CM_BindValues(
                                toc_session_info->toc_param.db_file_handle,
                                MDM_IMAGE_STATUS_NOT_DOWNLOADED,
                                download_info->query_statement);
            if(MDM_INT_STATUS_OK != mdm_status)
            {
                MDM_LOG_ERROR(("CM bind failed"));
            }
            else
            {
                for(request_index = 0U; request_index < download_info->max_image_request_count; ++request_index)
                {
                    mdm_status = MDM_DBE_GetNextRecord(
                                                toc_session_info->toc_param.dbe_handle,
                                                toc_session_info->toc_param.db_file_handle,
                                                download_info->query_statement,
                                                (void *)download_info->download_toc_info[request_index]);

                    if(MDM_INT_STATUS_OK == mdm_status)
                    {
                        image_url = download_info->url_cbk(
                                                        (void*)download_info->download_toc_info[request_index],
                                                        MDM_CM_SESSION_TYPE_BG);
                        if(NULL != image_url)
                        {
                            /* reset request index*/
                            MDM_CM_RESET_REQUEST_INDEX(session_handle);

                            /* store request index in LSB mask */
                            session_handle |= request_index;

                            MDM_LOG_INFO1(("Download Image Url: %s \n", (int8_t*)image_url));
                            mdm_status = MDM_MDA_DownloadAsset(
                                                        session_handle,
                                                        toc_session_info->bg_download_info.image_retrieval_type,
                                                        (MDM_MDA_ASSET_DOWNLOAD_STATUS_CALLBACK)MDM_CM_FileDownloadCallback,
                                                        (int8_t*)image_url,
                                                        toc_session_info->bg_download_info.mda_download_info,
                                                        MDM_CM_IMAGE_PRIORITY_TYPE_MEDIUM);

                            if(MDM_INT_STATUS_OK != mdm_status)
                            {
                                MDM_LOG_INFO1(("Image download start failed status:0x%X", mdm_status));
                                break;
                            }

                            /* set corresponding bit mask */
                            toc_session_info->image_acquired_mask |= (1U << request_index);
                        }
                        else
                        {
                            MDM_LOG_ERROR(("uri is null"));
                        }
                    }
                    else if(MDM_INT_STATUS_DB_READ_OVER == mdm_status)
                    {
                        /* No need for resetting the statement as the same is released for this status */
                        reset_query_stmnt = false;
                        MDM_RESET_FLAG(toc_session_info->file_state, (uint32_t)MDM_CM_FILE_STATE_IMAGE_COLLECTION_IN_PROGRESS);

                        /* set image collection status as completed */
                        toc_session_info->file_state = (uint32_t)MDM_CM_FILE_STATE_IMAGE_COLLECTION_COMPLETED;

                        /* no more record to read from toc file */
                        MDM_LOG_INFO1(("record read is over"));

                        if(0U == request_index)
                        {
                            /* inform to client about image caching completed */
                            mdm_status = MDM_CM_ImageCachingCompleted(session_handle);
                        }
                        break;
                    }
                    else
                    {
                        mdm_status = MDM_INT_STATUS_NOT_OK;
                        MDM_LOG_WARN(("record read is problem"));
                        break;
                    }
                }
                if(reset_query_stmnt)
                {
                    /* Reset the statement so the it can be binded for next record */
                    MDM_DBE_ResetStmt(toc_session_info->toc_param.db_file_handle, download_info->query_statement);


                    /* We want to change the status flag from NOT_DOWNLOADED TO DOWNLOAD_FAILED.
                                   This is a prevention measure, so that we do not end in the Repeated Query Issue.
                                   We tend to enter into Repeated Query issue, when the record status is NOT_DOWNLOADED
                                   Since we have fired for asking the Image, change the record status to DOWNLOAD_FAILED
                                   from NOT_DOWNLOADED */

                    for(request_index = 0U; request_index < download_info->max_image_request_count; ++request_index)
                    {
                        MDM_LOG_INFO1(("set status flag to DOWNLOAD_FAILED.."));

                        /* call client callback to update toc record as not downloaded */
                        toc_session_info->schema_cbk.mark_toc_record_cbk(
                                                (void*)(download_info->download_toc_info[request_index]),
                                                0U,
                                                MDM_IMAGE_STATUS_DOWNLOAD_FAILED,
                                                MDM_CM_SESSION_TYPE_BG);
                    }
                }
            }
        }
        else
        {
            MDM_LOG_WARN(("Cache Manager is suspended..."));
        }
    }
    else
    {
        MDM_LOG_ERROR(("Wrong session handle passed h1:0x%x h2:0x%x", session_handle, toc_session_info->session_handle));
    }

    MDM_LOG_FN_EXIT(mdm_status);
    return (mdm_status);
}

/*****************************************************************************
 *  Function Name : MDM_CM_StartIndexFileDownload
 *****************************************************************************/
 /*!
 *  \brief          This api used to download TOC( table of content) and remove
 *                  record info as well..This api will work based on action type.
 *                  action type could be any one of the following.
 *
 *                  MDM_CM_ACTION_TYPE_REMOVE   -> remove particular region records info
 *                  MDM_CM_ACTION_TYPE_ADD      -> download toc for this region
 *
 *                  if both are configured, this will check, whether any param has
 *                  configured for removal. if removal configured, then it will remove
 *                  the record at first and go for toc download if congiured by client.
 *
 *  \param[in]      session_handle  - Used to identify the particular session
 *
 *  \return         Returns the status of the request as MDM_INT_STATUS.
 *                  possible values are
 *                  MDM_INT_STATUS_OK - Request executed successfully.
 *                  MDM_INT_STATUS_INVALID_PARAM - Invalid parameter.
 *                  MDM_INT_STATUS_NOT_OK - Unknown error occurred.
 *
 *****************************************************************************/
static MDM_INT_STATUS MDM_CM_StartIndexFileDownload(
                                    MDM_CM_SESSION_HANDLE session_handle)
{
    MDM_INT_STATUS              mdm_status  = MDM_INT_STATUS_OK;
    MDM_TOC_COLLECTION_DATA*    temp_filter = NULL;
    MDM_CM_TOC_INFO*            toc_session_info    = NULL;
    MDM_TOC_COLLECTION_DATA*    toc_collection_data = NULL;
    MDM_TOC_IMAGE_COLLECTION_STATUS toc_collection_status = MDM_TOC_IMAGE_COLLECTION_UNDEF;
    bool                        record_to_be_deleted = false;
    bool                        any_data_collection_compelted = false;
    bool                        record_to_be_removed = false;
    bool                        is_toc_inprogress = false;

    MDM_DECLARE_FUNCTION("MDM_CM_StartIndexFileDownload");
    MDM_LOG_FN_ENTRY();

    toc_session_info = MDM_GET_TOC_INFO(session_handle);

    if(MDM_CM_SAME_SESSION_HANDLE(session_handle, toc_session_info->session_handle))
    {
        if(MDM_CM_INT_STATE_RUNNING == toc_session_info->state)
        {
            toc_session_info->file_state = (uint32_t)MDM_CM_FILE_STATE_TOC_STARTED;

            toc_collection_data = toc_session_info->toc_collection_data;

            /* check if there is any collection params are set as remove.
             * if yes, call the client calback to mark as all the relevant
             * records as removed
             */
            while(toc_collection_data)
            {
                if(MDM_CM_ACTION_TYPE_REMOVE == toc_collection_data->action_type)
                {
                    /* delete all toc/image information */
                    mdm_status = toc_session_info->schema_cbk.mark_all_removed_cbk(
                                                                        toc_collection_data->client_data,
                                                                        MDM_CM_SET_AS_REMOVE);
                    if(MDM_INT_STATUS_OK != mdm_status)
                    {
                        MDM_LOG_ERROR(("failed to mark record as removed"));
                        break;
                    }
                    record_to_be_removed = true;
                }
                else if(MDM_COLLECTION_NOT_STARTED == toc_collection_data->collection_status)
                {
                    /* let say, we have R1 and R2. and both region toc/images are collected.
                     * Now, client is removing only R1. in this case, CM should not called
                     * for MDM_CM_StartDownload. if we call, again CM will start toc collection
                     * for R2 which is already downloaded . But actually CM is waiting for
                     * monitor call to check update from client
                     */
                    toc_collection_status = MDM_TOC_COLLECTION_REQUIRED;
                }
                else if(MDM_CM_ACTION_TYPE_DELETE == toc_collection_data->action_type)
                {
                    /* delete only internal data structure of CM */
                   record_to_be_deleted = true;
                }
                else if(MDM_COLLECTION_COMPLETED == toc_collection_data->collection_status)
                {
                    any_data_collection_compelted = true;
                }
                else
                {
                    /* nothing to do */
                }
                toc_collection_data = toc_collection_data->next;
            }

            if(record_to_be_deleted)
            {
                /* remove the node from linked list which are set as remove */
                toc_collection_data = toc_session_info->toc_collection_data;

                while(toc_collection_data)
                {
                    if( MDM_CM_ACTION_TYPE_DELETE == toc_collection_data->action_type)
                    {
                        /* move to next node before free */
                        temp_filter = toc_collection_data->next;

                        mdm_status = toc_session_info->schema_cbk.free_data_cbk(
                                                                toc_collection_data,
                                                                MDM_CM_FREE_DATA_TYPE_CLIENT_DATA);
                        if(MDM_INT_STATUS_OK != mdm_status)
                        {
                            MDM_LOG_ERROR(("failed to mark record as delete"));
                            break;
                        }

                        /*lint -save -e740 */
                        (void)MDM_Utils_RemoveNode(
                                            (MDM_NODE **)(&toc_session_info->toc_collection_data),
                                            (MDM_NODE *)(toc_collection_data));

                         /*lint -restore */
                         toc_collection_data = temp_filter;
                         MDM_LOG_INFO1(("Node Deleted from CM"));
                    }
                    else
                    {
                        toc_collection_data = toc_collection_data->next;
                    }
                }
            }
            if(record_to_be_removed)
            {
                mdm_status = MDM_CM_EvaluateDeletionOfRecords(session_handle, toc_collection_status);
            }
            /* check any region is already inprogress of TOC collection . if so, dont disturb.
             * Once inprogress region toc collected, then automatically new region will be picked
             * for toc collection */
            else if( NULL == MDM_CM_GetIndexFileData(
                                            toc_session_info->toc_collection_data,
                                            MDM_COLLECTION_INPROGRESS))
            {
                /* one or more regions are added dynamically by client
                 * pick only that region for toc collection.
                 */
                toc_collection_data = MDM_CM_GetIndexFileData(
                                                    toc_session_info->toc_collection_data,
                                                    MDM_COLLECTION_NOT_STARTED);

                if( any_data_collection_compelted && (NULL != toc_collection_data))
                {
                    /* still we need to collect toc for some other regions.
                     * so, pls call asset info download to collect toc */
                }
                else
                {
                    /* before going for monitor, mark all the records as removed.
                     * so that we can identify the records which are really removed
                     * from server. This is kind of UPDATE Mode
                     */
                    toc_collection_data = toc_session_info->toc_collection_data;

                    while(toc_collection_data)
                    {
                        toc_collection_data->collection_status = MDM_COLLECTION_NOT_STARTED;

                        /* call the CM client callback to mark all the records as removed in toc */
                        mdm_status = toc_session_info->schema_cbk.mark_all_removed_cbk(
                                                                            toc_collection_data->client_data,
                                                                            MDM_CM_SET_AS_REMOVE);

                        if(MDM_INT_STATUS_OK != mdm_status)
                        {
                            MDM_LOG_ERROR(("failed to mark record as removed"));
                            break;
                        }
                        toc_collection_data = toc_collection_data->next;
                    }
                }
            }
            else
            {
                /* if any toc collection is in-progress, then we should not start again.
                   Because, the new TOC data will be taken for collection after completion
                   of current toc (InProgress) collection */
                is_toc_inprogress = true;
            }

            /* we dont have any regions to delete. so, we can go for toc download */
            if( (MDM_INT_STATUS_OK == mdm_status) &&
                (!record_to_be_removed) &&
                (!is_toc_inprogress))
            {
                /* start TOC download */
                mdm_status = MDM_CM_ProcessIndexFileDownload(session_handle);
            }
        }
        else
        {
            MDM_LOG_WARN(("Cache Manager is in suspended state..."));
        }
    }
    else
    {
        MDM_LOG_ERROR(("Wrong session handle passed h1:0x%x h2:0x%x", session_handle, toc_session_info->session_handle));
        mdm_status  = MDM_INT_STATUS_NOT_OK;
    }

    MDM_LOG_FN_EXIT(mdm_status);
    return (mdm_status);
}

/*****************************************************************************
 *  Function Name : MDM_CM_EvaluateDeletionOfRecords
 *****************************************************************************/
 /*!
 *
 *   \brief        This function will delete data structure of Cache Manager
 *                 and bind MDM_IMAGE_STATUS_REMOVED enum with toc for deletion.
 *
 *  \param[in]      session_handle        - Used to identify the particular session
 *  \param[in]      toc_collection_status - after deletion is over, this status will
 *                                          tell what to do ( toc/image collection)
 *
 *  \return         Returns the status of the request as MDM_INT_STATUS.
 *                  possible values are
 *                  MDM_INT_STATUS_OK - Request executed successfully.
 *                  MDM_INT_STATUS_INVALID_PARAM - Invalid parameter.
 *                  MDM_INT_STATUS_NOT_OK - Unknown error occurred.
 *****************************************************************************/
static MDM_INT_STATUS MDM_CM_EvaluateDeletionOfRecords(
                                    MDM_CM_SESSION_HANDLE           session_handle,
                                    MDM_TOC_IMAGE_COLLECTION_STATUS toc_collection_status)
{
    MDM_INT_STATUS            mdm_status  = MDM_INT_STATUS_NOT_OK;
    MDM_TOC_COLLECTION_DATA * toc_collection_data = NULL;
    MDM_TOC_COLLECTION_DATA * temp_filter = NULL;
    MDM_CM_TOC_INFO *         toc_session_info;

    MDM_DECLARE_FUNCTION("MDM_CM_EvaluateDeletionOfRecords");
    MDM_LOG_FN_ENTRY();

    toc_session_info = MDM_GET_TOC_INFO(session_handle);

    if(MDM_CM_SAME_SESSION_HANDLE(session_handle, toc_session_info->session_handle))
    {
        /* remove the node from linked list which are set as remove */
        toc_collection_data = toc_session_info->toc_collection_data;
        while(toc_collection_data)
        {
            if( MDM_CM_ACTION_TYPE_REMOVE == toc_collection_data->action_type)
            {
                /* move to next node before free */
                temp_filter = toc_collection_data->next;

                mdm_status = toc_session_info->schema_cbk.free_data_cbk(
                                                        toc_collection_data,
                                                        MDM_CM_FREE_DATA_TYPE_CLIENT_DATA);
                if(MDM_INT_STATUS_OK != mdm_status)
                {
                    MDM_LOG_ERROR(("failed to mark record as removed"));
                    break;
                }

                /*lint -save -e740 */
                (void)MDM_Utils_RemoveNode(
                                    (MDM_NODE **)(&toc_session_info->toc_collection_data),
                                    (MDM_NODE *)(toc_collection_data));

                 /*lint -restore */
                 toc_collection_data = temp_filter;
                 MDM_LOG_INFO1(("Node removed from CM"));
            }
            else
            {
                toc_collection_data = toc_collection_data->next;
            }
        }

        /* delete the records and assets as well */
        mdm_status = MDM_CM_DeleteRecords(session_handle, toc_collection_status);
    }
    else
    {
        MDM_LOG_ERROR(("session handle mismatch 0x%X 0x%X", session_handle, toc_session_info->session_handle));
    }

    MDM_LOG_FN_EXIT(mdm_status);
    return (mdm_status);
}

/*****************************************************************************
 *  Function Name : MDM_CM_ProcessIndexFileDownload
 *****************************************************************************/
 /*!
 *  \brief          This api used to do below things
 *
 *  1. Check whether any toc collection is inprogress or not
 *     if inprogress, it will take the same param and go for toc
 *     download( because from mda, we will be getting only x records
 *     out of n). so, this same api to collect x records again for the
 *     same region info
 *
 *  2. If particular region collection over ( it means it collected n
 *     records),it will check whether do we have any other data to
 *     collect toc. if so, it will take that and go for toc collection
 *
 * 3.  Once toc collected for all region, it will check, whether any records
 *     has to be removed. Because from ther server side, there could be
 *     removal. so it will does that work
 *
 *  \param[in]      session_handle  - Used to identify the particular session
 *
 *  \return         Returns the status of the request as MDM_INT_STATUS.
 *                  possible values are
 *                  MDM_INT_STATUS_OK - Request executed successfully.
 *                  MDM_INT_STATUS_INVALID_PARAM - Invalid parameter.
 *                  MDM_INT_STATUS_NOT_OK - Unknown error occurred.
 *
 *****************************************************************************/
static MDM_INT_STATUS MDM_CM_ProcessIndexFileDownload(
                                        MDM_CM_SESSION_HANDLE session_handle)
{
    MDM_INT_STATUS              mdm_status  = MDM_INT_STATUS_OK;
    MDM_CM_TOC_INFO*            toc_session_info    = NULL;
    MDM_TOC_COLLECTION_DATA*    toc_filter  = NULL;

    MDM_DECLARE_FUNCTION("MDM_CM_ProcessIndexFileDownload");
    MDM_LOG_FN_ENTRY();

    toc_session_info = MDM_GET_TOC_INFO(session_handle);

    if(MDM_CM_SAME_SESSION_HANDLE(session_handle, toc_session_info->session_handle))
    {
        /* check for inprogress one */
        toc_filter  = MDM_CM_GetIndexFileData(
                                toc_session_info->toc_collection_data,
                                MDM_COLLECTION_INPROGRESS);

        /* if inprogress region is not there, then check for not started */
        if(NULL == toc_filter)
        {
            /* reset the collection variable status */
            toc_session_info->total_records_in_source   = 0U;
            toc_session_info->num_records_collected     = 0U;
            toc_session_info->response_handle           = API_MDM_INVALID_HANDLE;

            MDM_LOG_INFO1(("Check for other filters to collect toc"));

            toc_filter = MDM_CM_GetIndexFileData(
                                toc_session_info->toc_collection_data,
                                MDM_COLLECTION_NOT_STARTED);
        }
        if(toc_filter)
        {
            /* mark corresponding region collection status as inprogress */
            toc_filter->collection_status = MDM_COLLECTION_INPROGRESS;

            toc_session_info->file_state = (uint32_t)MDM_CM_FILE_STATE_TOC_INPROGRESS;

            mdm_status = MDM_CM_DownloadAssetInfo(session_handle);
        }
        else
        {
            /* we do not have any region to collect. because all the regions
             * which are in the queue has collected. so we can made the
             * toc collection status as COMPLETED.*/

            toc_session_info->file_state = (uint32_t)MDM_CM_FILE_STATE_TOC_COMPLETED;

            MDM_LOG_INFO1(("TOC collected for all filters"));

            /* delete the records which are marked as remove. because those records are
            * really removed from source
            */
            mdm_status = MDM_CM_DeleteRecords( session_handle, MDM_IMAGE_COLLECTION_REQUIRED);
        }
    }
    else
    {
        MDM_LOG_ERROR(("Wrong session handle passed h1:0x%x h2:0x%x", session_handle, toc_session_info->session_handle));
        mdm_status  = MDM_INT_STATUS_NOT_OK;
    }

    MDM_LOG_FN_EXIT(mdm_status);
    return (mdm_status);
}

/*****************************************************************************
 *  Function Name : MDM_CM_DownloadAssetInfo
 *****************************************************************************/
 /*!
 *  \brief          API used to talk with MDA to download the TOC file
 *                  TOC can be downloaded by two ways.
 *                  1. By Region id/catalogue_id ( usually followed by TNL, CHL II way )
 *                  2. Service descriptor ( usually followed by CHL I way)
 *
 *  \param[in]      session_handle  - Used to identify the particular session
 *
 *  \return         Returns the status of the request as MDM_INT_STATUS.
 *                  possible values are
 *                  MDM_INT_STATUS_OK - Request executed successfully.
 *                  MDM_INT_STATUS_INVALID_PARAM - Invalid parameter.
 *                  MDM_INT_STATUS_NOT_OK - Unknown error occurred.
 *
 *****************************************************************************/
static MDM_INT_STATUS  MDM_CM_DownloadAssetInfo(
                                    MDM_CM_SESSION_HANDLE session_handle)
{
    MDM_INT_STATUS              mdm_status      = MDM_INT_STATUS_OK;
    MDM_TOC_COLLECTION_DATA*    filter_param    = NULL;
    MDM_CM_TOC_INFO*            toc_session_info= NULL;

    MDM_DECLARE_FUNCTION("MDM_CM_DownloadAssetInfo");
    MDM_LOG_FN_ENTRY();

    toc_session_info = MDM_GET_TOC_INFO(session_handle);

    if(MDM_CM_SAME_SESSION_HANDLE(session_handle, toc_session_info->session_handle))
    {
        if(MDM_CM_INT_STATE_RUNNING == toc_session_info->state)
        {
            filter_param = MDM_CM_GetIndexFileData(
                                    toc_session_info->toc_collection_data,
                                    MDM_COLLECTION_INPROGRESS);
            if(filter_param)
            {
                /* give all filters to MDA to build toc */
                mdm_status = MDM_MDA_RequestAssetInfo(
                                                session_handle,
                                                toc_session_info->toc_param.retrieval_type,
                                                toc_session_info->toc_param.retrieval_mode,
                                                MDM_CM_IndexFileCallback,
                                                filter_param->source_data);
            }
        }
        else
        {
            MDM_LOG_WARN(("CM state is suspended"));
        }
    }
    else
    {
        MDM_LOG_ERROR(("Wrong session handle passed h1:0x%x h2:0x%x", session_handle, toc_session_info->session_handle));
        mdm_status  = MDM_INT_STATUS_NOT_OK;
    }

    MDM_LOG_FN_EXIT(mdm_status);
    return (mdm_status);
}

/*****************************************************************************
 *  Function Name : MDM_CM_RetrieveIndexFile
 *****************************************************************************/
 /*!
 *  \brief          Once we got a callback from MDA, this api will be called.
 *                  to retrieve n records from MDA and also it will check whether
 *                  it got collected all records for particular region. If it is
 *                  collected, it will update the collection status as completed
 *                  for the particular region and call destroy to destroy all
 *                   mda results
 *
 *  \param[in]      session_handle          - Used to identify the particular session
 *  \param[in]      num_records_in_source   - Total records present in server for the particular
 *                                            request(region id/service desc )
 *  \param[in]      response_handle         - response handle of MDA
 *
 *  \return         Returns the status of the request as MDM_INT_STATUS.
 *                  possible values are
 *                  MDM_INT_STATUS_OK - Request executed successfully.
 *                  MDM_INT_STATUS_INVALID_PARAM - Invalid parameter.
 *                  MDM_INT_STATUS_NOT_OK - Unknown error occurred.
 *
 *****************************************************************************/
#ifdef ENABLE_LP64_SUPPORT
static MDM_INT_STATUS MDM_CM_RetrieveIndexFile(
                                    MDM_CM_SESSION_HANDLE   session_handle,
                                    uint32_t                num_records_in_source,
                                    uintptr_t                response_handle)
#else
static MDM_INT_STATUS MDM_CM_RetrieveIndexFile(
                                    MDM_CM_SESSION_HANDLE   session_handle,
                                    uint32_t                num_records_in_source,
                                    uint32_t                response_handle)
#endif /* ENABLE_LP64_SUPPORT */
{
    MDM_INT_STATUS              mdm_status  = MDM_INT_STATUS_OK;
    uint32_t                    loop_index  = 0U;
#ifdef ENABLE_LP64_SUPPORT
    uintptr_t*                   toc_data    = NULL;
#else
    uint32_t*                   toc_data    = NULL;
#endif /* ENABLE_LP64_SUPPORT */
    MDM_CM_TOC_INFO*            toc_session_info= NULL;
    MDM_TOC_COLLECTION_DATA*    toc_filter  = NULL;
    void*                       toc_record_schema = NULL;
    uint32_t                    num_asset_in_response;

    MDM_DECLARE_FUNCTION("MDM_CM_RetrieveIndexFile");
    MDM_LOG_FN_ENTRY();

    toc_session_info = MDM_GET_TOC_INFO(session_handle);

    if(MDM_CM_SAME_SESSION_HANDLE(session_handle, toc_session_info->session_handle))
    {
        if(API_MDM_INVALID_HANDLE == toc_session_info->response_handle)
        {
            /* store total number of records from source for particular request */
            toc_session_info->total_records_in_source = num_records_in_source;
        }
        num_asset_in_response = 0U;

        toc_session_info->response_handle = response_handle;

        if(num_records_in_source)
        {
            mdm_status = MDM_CTRL_AllocateMemory(
                                        (sizeof(uint32_t*) * toc_session_info->toc_param.max_toc_request_count),
                                        (void **)&toc_data);
            if(NULL != toc_data)
            {
                num_asset_in_response = toc_session_info->toc_param.max_toc_request_count;

                /* num_asset_in_response is a IN and OUT param. which can be changed by MDA based on
                 * no of record they have. this variable value will be changed by MDA only incase of
                 * num_asset_in_response > remaining_record_in_source
                 * get all toc records from this api and those are filled in toc_data variable
                 */
                if(MDM_INT_STATUS_OK == MDM_MDA_RetrieveAssetInfo(
                                                    session_handle,
                                                    toc_session_info->toc_param.retrieval_type,
                                                    response_handle,
                                                    &num_asset_in_response,
                                                    NULL,
                                                    toc_data))
                {
                    for(loop_index = 0; loop_index < num_asset_in_response; ++loop_index)
                    {
                        toc_record_schema = (void*)toc_data[loop_index];

                        if(MDM_INT_STATUS_OK != MDM_CM_AddRecord(
                                                                toc_session_info,
                                                                toc_record_schema))
                        {
                            MDM_LOG_ERROR(("Check & add record failed"));
                            /* Dont capture return value to mdm_status. This can be ignored */
                            /* Edited reason: Returns error even if it fails to delete file which is not present */
                        }
                    }
                }
                else
                {
                    MDM_LOG_ERROR(("retrieval failed from mda"));
                    mdm_status = MDM_INT_STATUS_NOT_OK;
                }
            }
            else
            {
                MDM_LOG_FATAL(("memory allocation failed Size:%u ",
                                    (sizeof(uint32_t*) * toc_session_info->toc_param.max_toc_request_count)));

                mdm_status = MDM_INT_STATUS_NOT_OK;
            }
        }

        MDM_CTRL_FreeMemory(toc_data);
        toc_data = NULL;

        /* clear the memory and cmdc request and response handle. Because we will
         * clear all the data structure once we collected all records from cmdc */
        MDM_MDA_DestroyAssetInfoResponse(
                                    session_handle,
                                    toc_session_info->toc_param.retrieval_type,
                                    response_handle,
                                    MDM_MDA_DESTROY_TYPE_BOTH);

        if(mdm_status == MDM_INT_STATUS_OK)
        {
            /* increase the no of records to check, whether we received all records from server or not */
            toc_session_info->num_records_collected += toc_session_info->toc_param.max_toc_request_count;

            MDM_LOG_INFO1(("Total Records:%u Collected:%u",
                                    toc_session_info->total_records_in_source,
                                    toc_session_info->num_records_collected));

            if( (0U == num_records_in_source) ||
                (toc_session_info->num_records_collected >= toc_session_info->total_records_in_source))
            {
                /* dont mark as toc completed. because we may have some other region to collect */
                toc_filter = MDM_CM_GetIndexFileData(
                                        toc_session_info->toc_collection_data,
                                        MDM_COLLECTION_INPROGRESS);

                if(toc_filter)
                {
                    /* incase of moniotoring mode, CM will mark all record as removed and then
                     * CM will go for toc requet. In such case, if there is any problem in
                     * collecting toc, then we should reset the all REMOVE status for the
                     * particular filter. Otherwise all records and images will be removed
                     */
                    if(!num_records_in_source)
                    {
                        MDM_LOG_INFO1(("TOC collection timedout. Reseting the REMOVED status"));

                        /* call the CM client callback to reset REMOVE status to inprogress one */
                        if( MDM_INT_STATUS_OK != toc_session_info->schema_cbk.mark_all_removed_cbk(
                                                                                    toc_filter->client_data,
                                                                                    MDM_CM_RESET_REMOVE))
                        {
                            MDM_LOG_ERROR(("failed to mark record as removed"));
                        }
                    }
                    /* mark current region status as completed */
                    toc_filter->collection_status       = MDM_COLLECTION_COMPLETED;

                    /* reset all collection variables */
                    toc_session_info->total_records_in_source   = 0U;
                    toc_session_info->num_records_collected     = 0U;
                    toc_session_info->response_handle           = API_MDM_INVALID_HANDLE;

                    /* clear all MDA data and slot. Because CM collected all toc data and slots are required no more */
                    MDM_MDA_ClearDataFromSource(
                                    session_handle,
                                    toc_session_info->toc_param.retrieval_type);
                }
                else
                {
                    MDM_LOG_ERROR(("no inprogress toc data"));
                }
            }
            mdm_status = MDM_CM_ProcessIndexFileDownload(session_handle);
        }
        else
        {
            MDM_LOG_ERROR(("failed to request toc"));
        }
    }
    else
    {
        MDM_LOG_ERROR(("Wrong session handle passed h1:0x%x h2:0x%x", session_handle, toc_session_info->session_handle));
        mdm_status  = MDM_INT_STATUS_NOT_OK;
    }

    MDM_LOG_FN_EXIT(mdm_status);
    return (mdm_status);
}

/*****************************************************************************
 *  Function Name : MDM_CM_HandleIndexFileDldError
 *****************************************************************************/
 /*!
 *  \brief          This function handles setting the alarm for retrying the
 *                  asset info download after failure
 *
 *  \param[in]      session_handle      - Used to identify the particular session

 *  \param[in]      client_handle       - Used to identify the particular client data structure
 *
 *  \param[in]      error_status       - Used to identify the download error status
 *
 *  \return         Returns the status of the request as MDM_INT_STATUS.
 *                  possible values are
 *                  MDM_INT_STATUS_OK - Request executed successfully.
 *                  MDM_INT_STATUS_NOT_OK - Unknown error occurred.
 *
 *****************************************************************************/
static MDM_INT_STATUS MDM_CM_HandleIndexFileDldError(
                                    MDM_CM_SESSION_HANDLE   session_handle,
                                    uint32_t                client_handle,
                                    uint32_t                error_status,
                                    uint32_t                event)
{
    MDM_INT_STATUS              mdm_status      = MDM_INT_STATUS_OK;
    MDM_CM_TOC_INFO*            toc_session_info    = NULL;

    MDM_DECLARE_FUNCTION("MDM_CM_HandleIndexFileDldError");
    MDM_LOG_FN_ENTRY();
    toc_session_info = MDM_GET_TOC_INFO(session_handle);

    mdm_status = MDM_MDA_CloseDownload(
                                        session_handle,
                                        toc_session_info->toc_param.retrieval_type,
                                        client_handle);

    if(toc_session_info->is_header_acquired == false)
    {
        /* response code when no header */
        toc_session_info->response_code = 1;
        toc_session_info->file_retry = true;
        mdm_status = MDM_CM_HandleIndexFileRetrial(session_handle, error_status);
        if (MDM_INT_STATUS_OK != mdm_status)
        {
            MDM_LOG_ERROR(("File retry failed"));
            mdm_status      = MDM_INT_STATUS_NOT_OK;
        }
    }


    MDM_LOG_FN_EXIT(mdm_status);
    return (mdm_status);
}


/*****************************************************************************
 *  Function Name : MDM_CM_HandleIndexFileRetrial
 *****************************************************************************/
 /*!
 *  \brief          This function handles setting the alarm for retrying the
 *                  asset info download after failure
 *
 *  \param[in]      session_handle      - Used to identify the particular session
 *
 *  \return         Returns the status of the request as MDM_INT_STATUS.
 *                  possible values are
 *                  MDM_INT_STATUS_OK - Request executed successfully.
 *                  MDM_INT_STATUS_INVALID_PARAM - Invalid parameter.
 *                  MDM_INT_STATUS_NOT_OK - Unknown error occurred.
 *
 *****************************************************************************/
#ifdef ENABLE_LP64_SUPPORT
static MDM_INT_STATUS MDM_CM_HandleIndexFileRetrial(
                                    MDM_CM_SESSION_HANDLE   session_handle, uintptr_t error_status)
#else
static MDM_INT_STATUS MDM_CM_HandleIndexFileRetrial(
                                    MDM_CM_SESSION_HANDLE   session_handle, uint32_t error_status)
#endif /* ENABLE_LP64_SUPPORT */
{
    MDM_INT_STATUS              mdm_status = MDM_INT_STATUS_OK;
    MDM_ALARM_INFO*             alarm_handle = NULL;
    MDM_TIMER_EVENTS            timer_events = MDM_TIMER_EVENTS_UNDEF;
    static MDM_ALARM_PAYLOAD    alarm_payload;
    MDM_CM_TOC_INFO*            toc_session_info    = NULL;
    MDM_TOC_COLLECTION_DATA*    toc_filter  = NULL;
    MDM_CM_CLIENT_TYPE_STATUS   cm_file_status = {0};
    static uint32_t             retrial_count = 0;
    uint32_t                    timeout = 0;
    static uint32_t             multiplier_factor = 1;
    bool                        to_be_retried = true;

    MDM_DECLARE_FUNCTION("MDM_CM_HandleIndexFileRetrial");
    MDM_LOG_FN_ENTRY();
    toc_session_info = MDM_GET_TOC_INFO(session_handle);

    /*For HTTP error 403/404 - and if maximum retrys reached -
     * No need to retry, inform client for the failure
     */
    if((toc_session_info->file_retry == false)||
        (retrial_count >= toc_session_info->toc_param.index_file_retrial_count))
    {
        to_be_retried = false;
    }

    if(!to_be_retried)
    {
        MDM_LOG_INFO1(("Inform Client about download failure"));
        /* On Download Failed, need to notify the client about the Download failed */
        if(MDM_CM_SAME_SESSION_HANDLE(session_handle, toc_session_info->session_handle))
        {   /* check whether CM is running state or not */
            if(MDM_CM_INT_STATE_RUNNING == toc_session_info->state)
            {
                cm_file_status.acquired_status = false;
                cm_file_status.data = toc_session_info;
                cm_file_status.session_handle = session_handle;
                cm_file_status.error_status = error_status;
                toc_session_info->schema_cbk.client_notification_cbk(&cm_file_status, 
                                                MDM_CM_NOTIFY_CLIENT_TYPE_FILE_DWLD_FAILED);
            }
        }
        MDM_LOG_INFO1(("Reseting remove status in toc"));

        /* reset timer handle to invalid.Because, during ethernet removal CM will cancel the timer based
         * f_alarm_handle value. if we did not reset, we might call cancel for some other component timer*/
        f_alarm_handle = SYSTEMALARM_HANDLE_ILLEGAL;
        retrial_count = 0;
        multiplier_factor = 1;

        MDM_LOG_INFO1(("Index file download failed. Reseting the REMOVED status"));

        toc_filter = MDM_CM_GetIndexFileData(
                                toc_session_info->toc_collection_data,
                                MDM_COLLECTION_INPROGRESS);
        if(toc_filter)
        {
            /* call the CM client callback to reset REMOVE status to inprogress one */
            if( MDM_INT_STATUS_OK != toc_session_info->schema_cbk.mark_all_removed_cbk(
                                                                        toc_filter->client_data,
                                                                        MDM_CM_RESET_REMOVE))
            {
                MDM_LOG_ERROR(("failed to mark record as removed"));
            }

            /* mark current region status as completed */
            toc_filter->collection_status = MDM_COLLECTION_COMPLETED;
        }
    }
    else
    {
        /* On failure of first download, it will try a backup algorithm
         * re try with randomization of 10 mins, 20 mins, 40 mins and
         * stop and notify the final failyre to client
         */
        /* On Download Failed, need to notify the client about the Download failed */
        if(MDM_CM_SAME_SESSION_HANDLE(session_handle, toc_session_info->session_handle))
        {   /* check whether CM is running state or not */
            if(MDM_CM_INT_STATE_RUNNING == toc_session_info->state)
            {
                cm_file_status.acquired_status= true;
                cm_file_status.data = toc_session_info;
                cm_file_status.session_handle = session_handle;
                cm_file_status.error_status = error_status;
                toc_session_info->schema_cbk.client_notification_cbk(&cm_file_status,
                                                MDM_CM_NOTIFY_CLIENT_TYPE_FILE_DWLD_FAILED);
            }
        }

        MDM_LOG_INFO1(("index_file_retrial_count:%u index_file_timeout_val:%u",
                        toc_session_info->toc_param.index_file_retrial_count,
                        toc_session_info->toc_param.index_file_timeout_val));

        if(retrial_count < toc_session_info->toc_param.index_file_retrial_count)
        {
            mdm_status = MDM_CTRL_AllocateMemory(
                                    sizeof(MDM_ALARM_INFO),
                                    (void**)&alarm_handle);
            timer_events = MDM_TIMER_EVENTS_CHECK_FOR_INDEX_DATA_FAILURE_RETRIEVAL;

        if(NULL != alarm_handle)
        {
            memset(&alarm_payload, 0x00, sizeof(MDM_ALARM_PAYLOAD));
            alarm_payload.client_type      = 0;
#ifdef ENABLE_LP64_SUPPORT
            alarm_payload.client_user_tag  = (uintptr_t)alarm_handle;
#else
            alarm_payload.client_user_tag  = (uint32_t)alarm_handle;
#endif /* ENABLE_LP64_SUPPORT */
            alarm_handle->evt_msg           = (uint32_t)timer_events;
            alarm_handle->session_handle    = session_handle;

                /* Every retry timeout has to be a multiple of configured value
                 * e.g. 10,20,40,80 seconds and so on
                */
                MDM_LOG_INFO1(("Index file retrial multiplier_factor %d timeout_val %d",
                        multiplier_factor,toc_session_info->toc_param.index_file_timeout_val));

                timeout = (toc_session_info->toc_param.index_file_timeout_val *
                            multiplier_factor);

                MDM_LOG_INFO1(("final timeout:%u",timeout));

                multiplier_factor =
                        multiplier_factor * toc_session_info->toc_param.indx_retrial_multiplier_value;

                /* If it reaches max retries and still a failure, set the timer for update scenario timeout.*/
                mdm_status = MDM_Alarmset(
                                        timeout,
#ifdef ENABLE_LP64_SUPPORT
                                        (uintptr_t)&alarm_payload,
#else
                                        (uint32_t)&alarm_payload,
#endif                                        
                                        &f_alarm_handle,
                                        (SYSTEMALARM_Callback)MDM_AlarmCallback);
                retrial_count++;
            }
            if (MDM_INT_STATUS_OK != mdm_status)
            {
                MDM_LOG_FATAL(("Failed to Set alaram for update Mode "));
            }
        }
        else
        {
            /* reset timer handle to invalid.Because, during ethernet removal CM will cancel the timer based
             * f_alarm_handle value. if we did not reset, we might call cancel for some other component timer*/
            f_alarm_handle = SYSTEMALARM_HANDLE_ILLEGAL;
            retrial_count = 0;
            multiplier_factor = 1;

            MDM_LOG_INFO1(("Index file retrial failed. Reseting the REMOVED status"));

            toc_filter = MDM_CM_GetIndexFileData(
                                    toc_session_info->toc_collection_data,
                                    MDM_COLLECTION_INPROGRESS);
            if(toc_filter)
            {
                /* call the CM client callback to reset REMOVE status to inprogress one */
                if( MDM_INT_STATUS_OK != toc_session_info->schema_cbk.mark_all_removed_cbk(
                                                                            toc_filter->client_data,
                                                                            MDM_CM_RESET_REMOVE))
                {
                    MDM_LOG_ERROR(("failed to mark record as removed"));
                }

                /* mark current region status as completed */
                toc_filter->collection_status = MDM_COLLECTION_COMPLETED;
            }

            mdm_status = MDM_CM_ProcessIndexFileDownload(session_handle);
        }
    }
    MDM_LOG_FN_EXIT(mdm_status);
    return (mdm_status);
}

/*****************************************************************************
 *  Function Name : MDM_CM_HandleFGDownload
 *****************************************************************************/
 /*!
 *  \brief          used to start the OnDemand image Download. if image is already
 *                  stored in storage, then client call back will be updated with
 *                  corresponding image buffer. Otherwise this function will
 *                  request corresponding soure(http/mhc) to download the requested
 *                  image by client
 *
 *  \param[in]      session_handle      - Used to identify the particular session
 *
 *  \return         Returns the status of the request as MDM_INT_STATUS.
 *                  possible values are
 *                  MDM_INT_STATUS_OK - Request executed successfully.
 *                  MDM_INT_STATUS_INVALID_PARAM - Invalid parameter.
 *                  MDM_INT_STATUS_NOT_OK - Unknown error occurred.
 *
 *****************************************************************************/
static MDM_INT_STATUS MDM_CM_HandleFGDownload(
                                    MDM_CM_SESSION_HANDLE session_handle)
{
    MDM_INT_STATUS              mdm_status      = MDM_INT_STATUS_OK;
    uint32_t                    request_index   = 0U;
    uint8_t*                    image_url       = NULL;
    uint8_t*                    image_buffer    = NULL;
    uint8_t*                    unaligned_buffer = NULL;
    uint32_t                    image_size      = 0U;
    MDM_CM_FG_SESSION_INFO*     fg_download_info= NULL;
    uint8_t                     file_name[MDM_MAX_STORAGE_FILE_LENGTH] = {0};
    MDM_CM_FILE_DETAILS*        cm_file_details = NULL;

    MDM_DECLARE_FUNCTION("MDM_CM_HandleFGDownload");
    MDM_LOG_FN_ENTRY();

    fg_download_info = f_cm_fg_session_info + MDM_GET_SESSION_NO(session_handle);

    if(MDM_CM_SAME_SESSION_HANDLE(session_handle, fg_download_info->session_handle))
    {
        /* reset acquired mask */
        fg_download_info->req_asset_info.image_acquired_mask = 0U;

        for(request_index = 0U; request_index < fg_download_info->req_asset_info.num_locator; ++request_index)
        {
            image_size = 0U;
            image_buffer = NULL;

            if(FALSE == fg_download_info->force_to_go_ondemand)
            {
                cm_file_details = fg_download_info->file_details_cbk(
                                             (void*) fg_download_info->req_asset_info.locator_details[request_index],
                                             MDM_CM_SESSION_TYPE_FG);
            }
            if(cm_file_details)
            {
                sprintf((char*)file_name,
                       "%s://%s%s%s",
                       fg_download_info->image_storage_type,
                       fg_download_info->directroy_name,
                       URL_SLASH_CHAR,
                       cm_file_details->hash_key);

                image_size = cm_file_details->file_size;
            }
            if(image_size)
            {
                MDM_LOG_INFO1(("OnDemand Image:[%s] ifcc_handle [%ld] present on HDD size:%u", cm_file_details->hash_key, fg_download_info->req_asset_info.user_context, image_size));
                /* allocate a memory based on image size */
                mdm_status = MDM_CTRL_AllocateMemory((image_size + fg_download_info->alignment_size), (void **)&unaligned_buffer);
                if(MDM_INT_STATUS_OK == mdm_status)
                {
#ifdef ENABLE_LP64_SUPPORT
                    image_buffer = (uint8_t*)(uintptr_t)unaligned_buffer + \
                                        fg_download_info->alignment_size - \
                                        (((uintptr_t)unaligned_buffer) % fg_download_info->alignment_size);
#else
                    image_buffer = (uint8_t*)(unsigned int)unaligned_buffer + \
                                        fg_download_info->alignment_size - \
                                        (((unsigned int)unaligned_buffer) % fg_download_info->alignment_size);
#endif /* ENABLE_LP64_SUPPORT */

                    if(MDM_INT_STATUS_OK != MDM_SE_ReadData(file_name,image_buffer, image_size))
                    {
                        /* free the allocated memory */
                        MDM_CTRL_FreeMemory(unaligned_buffer);
                        unaligned_buffer = NULL;
                        image_buffer = NULL;
                        image_size = 0U;
                        MDM_LOG_ERROR(("file read is failed filename:%s",file_name));
                    }
                }
                else
                {
                    MDM_LOG_FATAL(("Failed to allocate memory size:%u",image_size));
                    /* image has not written into storage. so mark the size as 0 and update toc */
                    image_size = 0U;
                }

                /* update the user callback with correspoding data */
                mdm_status = fg_download_info->update_payload_cbk(
                                                            session_handle,
                                                            &fg_download_info->req_asset_info,
                                                            image_buffer,
                                                            unaligned_buffer,
                                                            image_size,
                                                            request_index);

                /* free the url which is present inside MDM_CONTENT_REF*. this is valid for tnl..
                 * like that each client free their own allocated memory if any */
                fg_download_info->free_data_cbk(
                                ((void*)fg_download_info->req_asset_info.locator_details[request_index]),
                                MDM_CM_FREE_DATA_TYPE_FG_DATA);

                if(MDM_INT_STATUS_OK != mdm_status)
                {
                    MDM_LOG_ERROR(("failed to update user callback"));
                    break;
                }
            }
            else
            {
                /* some time user does not pass url in the given structure. so,
                 * client responsiblity to give url from the TOC based on hash key.
                 * In channel logo I , II , client wont pass any URL. so using the hash key
                 * client should give url to CM from TOC. But incase of TNL,url will be
                 * there with user given structure.
                 */
                image_url = fg_download_info->url_cbk(
                                            (void*)fg_download_info->req_asset_info.locator_details[request_index],
                                            MDM_CM_SESSION_TYPE_FG);
                if(NULL != image_url)
                {
                    /* reset request index */
                    MDM_CM_RESET_REQUEST_INDEX(session_handle);

                    session_handle |= request_index;

                    mdm_status = MDM_MDA_DownloadAsset(
                                                session_handle,
                                                fg_download_info->retrieval_type,
                                                (MDM_MDA_ASSET_DOWNLOAD_STATUS_CALLBACK)MDM_CM_FileDownloadCallback,
                                                (int8_t*)image_url,
                                                 fg_download_info->mda_download_info,
                                                 MDM_CM_IMAGE_PRIORITY_TYPE_HIGH);

                    if(MDM_INT_STATUS_OK == mdm_status)
                    {
                        /* set corresponding bit mask */
                        fg_download_info->req_asset_info.image_acquired_mask |= (1U << request_index);

                        MDM_LOG_INFO1(("FG fetch from HTTP request RequestIndex:%u IFCC_Handle:%u ", request_index, fg_download_info->req_asset_info.user_context));
                    }

                    fg_download_info->free_data_cbk( (void*)image_url, MDM_CM_FREE_DATA_TYPE_FG_URL);
                }
                else
                {
                    MDM_LOG_ERROR(("Null url passed"));
                }

                if( (MDM_INT_STATUS_OK != mdm_status) ||
                    (NULL == image_url))
                {
                    MDM_LOG_ERROR(("CM Failed to get URL from Client status:%u", mdm_status));

                    /* update the user callback with NULL. because CM failed to get URL from Client */
                    mdm_status = fg_download_info->update_payload_cbk(
                                                                session_handle,
                                                                &fg_download_info->req_asset_info,
                                                                NULL,
                                                                NULL,
                                                                0U,
                                                                request_index);

                /* free the url which is present inside MDM_CONTENT_REF*. this is valid for tnl..
                 * like that each client free their own allocated memory if any */
                    fg_download_info->free_data_cbk(
                                    ((void*)fg_download_info->req_asset_info.locator_details[request_index]),
                                    MDM_CM_FREE_DATA_TYPE_FG_DATA);

                    if(MDM_INT_STATUS_OK != mdm_status)
                    {
                        MDM_LOG_ERROR(("failed to update user callback"));
                        break;
                    }
                }
            }
        }
    }
    else
    {
        MDM_LOG_ERROR(("Wrong session handle passed h1:0x%x h2:0x%x", session_handle, fg_download_info->session_handle));
        mdm_status  = MDM_INT_STATUS_NOT_OK;
    }

    MDM_LOG_FN_EXIT(mdm_status);
    return (mdm_status);
}

/*****************************************************************************
 *  Function Name : MDM_CM_HandleAssetDownloadStatus
 *****************************************************************************/
 /*!
 *  \brief          This api will be called when image got downloaded.
 *
 *  \param[in]      image_payload   - reference will hold image information like
 *                                      image size/image data pointer/session_handle
 *
 *  \param[in]      event_status    - like IMAGE downloaded failed/success
 *
 *  \return         Returns the status of the request as MDM_INT_STATUS.
 *                  possible values are
 *                  MDM_INT_STATUS_OK - Request executed successfully.
 *                  MDM_INT_STATUS_INVALID_PARAM - Invalid parameter.
 *                  MDM_INT_STATUS_NOT_OK - Unknown error occurred.
 *
 *****************************************************************************/
MDM_INT_STATUS MDM_CM_HandleAssetDownloadStatus(
                                MDM_PL_FILE_DOWNLOAD_INFO*  image_payload,
                                uint32_t                    msg_event)
{

    MDM_INT_STATUS      mdm_status = MDM_INT_STATUS_NOT_OK;
    MDM_CM_SESSION_TYPE session_type;

    MDM_DECLARE_FUNCTION("MDM_CM_HandleAssetDownloadStatus");
    MDM_LOG_FN_ENTRY();

    session_type = (MDM_CM_SESSION_TYPE)MDM_GET_SESSION_TYPE(image_payload->session_handle);

    if(MDM_CM_SESSION_TYPE_TOC == session_type)
    {
        mdm_status = MDM_CM_InitiateBGAssetStorage(image_payload, msg_event);
    }
    else if(MDM_CM_SESSION_TYPE_FG == session_type)
    {
        mdm_status = MDM_CM_InitiateFGAssetStorage(image_payload, msg_event);;
    }
    else if(MDM_CM_SESSION_TYPE_FILE == session_type)
    {
        mdm_status = MDM_CM_InitiateFileStorage(image_payload, msg_event);;
    }
    else
    {
        MDM_LOG_WARN(("Invalid session handle:%u",session_type));
    }

    MDM_LOG_FN_EXIT(mdm_status);
    return (mdm_status);
}

/*****************************************************************************
 *  Function Name : MDM_CM_DeleteRecords
 *****************************************************************************/
 /*!
 *  \brief          This API used to delete records which are marked as TO_BE_REMOVED
 *
 *  \param[in]      session_handle  - Used to identify the particular session
 *
 *  \param[in]      toc_collection_status  - which will tell, after deletion done, what CM has to do
 *
 *                  MDM_TOC_IMAGE_COLLECTION_INVALID -> do nothing
 *                  MDM_TOC_COLLECTION_REQUIRED      -> call MDM_CM_StartDownload for toc collection
 *                  MDM_IMAGE_COLLECTION_REQUIRED    -> call MDM_CM_StartDownload for image collection
 *
 *  \return         Returns the status of the request as MDM_INT_STATUS.
 *                  possible values are
 *                  MDM_INT_STATUS_OK - Request executed successfully.
 *                  MDM_INT_STATUS_INVALID_PARAM - Invalid parameter.
 *                  MDM_INT_STATUS_NOT_OK - Unknown error occurred.
 *
 *****************************************************************************/
static MDM_INT_STATUS MDM_CM_DeleteRecords(
                                MDM_CM_SESSION_HANDLE               session_handle,
                                MDM_TOC_IMAGE_COLLECTION_STATUS     toc_collection_status)
{
    MDM_INT_STATUS              mdm_status  = MDM_INT_STATUS_NOT_OK;
    uint8_t*                    hask_key    = 0U;
    uint32_t                    msg_event   = 0U;
    uint32_t                    del_count   = 0U;
    uint32_t                    file_size   = 0U;
    MDM_CM_TOC_INFO*            toc_session_info    = NULL;
    void*                       toc_data    = NULL;
    MDM_CM_PL_REMOVE_RECORD     pl_records_removed;
    MDM_DBE_CLIENT_TYPE         mdm_dbe_client_type;
    uint8_t                     file_name[MDM_MAX_STORAGE_FILE_LENGTH] = {0};
    bool                        reset_query_stmnt = true;

    MDM_DECLARE_FUNCTION("MDM_CM_DeleteRecords");
    MDM_LOG_FN_ENTRY();

    toc_session_info = MDM_GET_TOC_INFO(session_handle);

    if(MDM_CM_SAME_SESSION_HANDLE(session_handle, toc_session_info->session_handle))
    {
        toc_data = toc_session_info->toc_param.toc_record_for_del;

        MDM_LOG_INFO1(("Record del cnt:%u img_download_req:%x session:0x%x",
                                    toc_session_info->toc_param.max_record_del_cnt,
                                    toc_collection_status,
                                    session_handle));
        if(NULL != toc_data)
        {
            /* Bind every time before retrieving the next record for deleting */
            mdm_status = MDM_CM_BindValues(
                            toc_session_info->toc_param.db_file_handle,
                            MDM_IMAGE_STATUS_REMOVED,
                            toc_session_info->bg_download_info.query_statement);
            if(MDM_INT_STATUS_OK != mdm_status)
            {
                MDM_LOG_FATAL(("Bind failed"));
            }
            else
            {
                for(del_count = 0; del_count < toc_session_info->toc_param.max_record_del_cnt; ++del_count)
                {
                    /* get record which are marked as REMOVED */
                    mdm_status = MDM_DBE_GetNextRecord(
                                                toc_session_info->toc_param.dbe_handle,
                                                toc_session_info->toc_param.db_file_handle,
                                                toc_session_info->bg_download_info.query_statement,
                                                toc_data);

                    if(MDM_INT_STATUS_OK == mdm_status)
                    {
                        /* get client type */
                        mdm_dbe_client_type = MDM_DBE_GetClientType(
                                                            toc_session_info->toc_param.db_file_handle);

                        /* Release the mutex since client may take same lock to get hash key if hash key is present in database */
                        MDM_DBE_UnLockDbAccessMutex(mdm_dbe_client_type);

                        /* gethash key from client using corresponding schema callback */
                        hask_key = toc_session_info->schema_cbk.hash_cbk(toc_data , MDM_CM_SESSION_TYPE_BG);

                        /* Mark the same record as MDM_IMAGE_STATUS_TO_BE_DELETED to get next record */
                        toc_session_info->schema_cbk.update_download_status_cbk(toc_data, MDM_IMAGE_STATUS_TO_BE_DELETED);

                        /* lock db access again to avoid misuse of same query handle*/
                        MDM_DBE_LockDbAccessMutex(mdm_dbe_client_type);

                        if(hask_key)
                        {
                            sprintf(
                                    (char*)file_name,
                                    "%s://%s%s%s",
                                    toc_session_info->bg_download_info.storage_type,
                                    toc_session_info->directroy_name,
                                    URL_SLASH_CHAR,
                                    hask_key);

                            if(MDM_INT_STATUS_OK != MDM_SE_DeleteData(file_name))
                            {
                                MDM_LOG_WARN(("Img remove failed file:%s",file_name));
                            }
                            else
                            {
                                file_size = toc_session_info->schema_cbk.get_file_size_cbk(toc_data,MDM_CM_SESSION_TYPE_BG);

                                MDM_SE_HandleQuota(toc_session_info->bg_download_info.storage_type,
                                                   file_size,
                                                   &toc_session_info->toc_param.quota_size,
                                                   MDM_SE_QUOTA_VAL_ADD);

                                MDM_LOG_INFO1(("quota vailable :%d file size:%d",
                                                            toc_session_info->toc_param.quota_size,file_size));
                            }
                            /* this callback should free all other pointers memory which has allocated in sql callback
                            * like memory will be allocated for URL in sql callback
                            */
                            toc_session_info->schema_cbk.free_data_cbk(toc_data, MDM_CM_FREE_DATA_TYPE_URL);
                        }
                        else
                        {
                            MDM_LOG_ERROR(("Invalid hash key"));
                            break;
                        }
                    }
                    else if(MDM_INT_STATUS_DB_READ_OVER == mdm_status)
                    {
                        /* No need for resetting the statement as the same is released for this status */
                        reset_query_stmnt = false;
                        MDM_LOG_INFO1(("All records are removed"));

                        if(MDM_INT_STATUS_OK == MDM_CM_BindValues(
                                                        toc_session_info->toc_param.db_file_handle,
                                                        MDM_IMAGE_STATUS_TO_BE_DELETED,
                                                        toc_session_info->toc_param.del_query_stmt))
                        {
                            /* delete all records which are marked as removed */
                            if(MDM_INT_STATUS_OK == MDM_DBE_Execute(
                                                        toc_session_info->toc_param.dbe_handle,
                                                        toc_session_info->toc_param.db_file_handle,
                                                        toc_session_info->toc_param.del_query_stmt,
                                                        NULL))
                            {
                                msg_event |= MDM_INT_EV_ALL_RECORDS_DELETED;

                                MDM_SET_PRIORITY(msg_event, MDM_EVENT_PRIORITY_TYPE_LOW);

                                pl_records_removed.session_handle           = session_handle;
                                pl_records_removed.image_collection_status  = toc_collection_status;

                                /* Post event to Control task to handle the this event */
                                MDM_PostEventToMDM(
                                                msg_event,
                                                &pl_records_removed,
                                                sizeof(pl_records_removed));

                                mdm_status = MDM_INT_STATUS_OK;
                                break;
                            }
                        }
                    }
                    else
                    {
                        mdm_status = MDM_INT_STATUS_NOT_OK;
                        MDM_LOG_FATAL(("record read is problem"));
                        break;
                    }
                }
                if(reset_query_stmnt)
                {
                    /* Reset the query statement so the it can be binded for next record */
                    MDM_DBE_ResetStmt(
                                    toc_session_info->toc_param.db_file_handle,
                                    toc_session_info->bg_download_info.query_statement);
                }

                if(del_count == toc_session_info->toc_param.max_record_del_cnt)
                {
                    pl_records_removed.session_handle           = session_handle;
                    pl_records_removed.image_collection_status  = toc_collection_status;

                    MDM_SET_PRIORITY(msg_event, MDM_EVENT_PRIORITY_TYPE_LOW);

                    msg_event |= MDM_INT_EV_PARTIAL_RECORDS_DELETED;

                    /* Post event to Control task to handle the this event */
                    MDM_PostEventToMDM(
                                msg_event,
                                &pl_records_removed,
                                sizeof(pl_records_removed));

                    mdm_status =   MDM_INT_STATUS_OK;
                }
            }
        }
        else
        {
            MDM_LOG_ERROR(("toc data is NULL"));
        }
    }
    else
    {
        MDM_LOG_ERROR(("Wrong session handle passed h1:0x%x h2:0x%x", session_handle, toc_session_info->session_handle));
    }

    MDM_LOG_FN_EXIT(mdm_status);
    return (mdm_status);
}

/*****************************************************************************
 *  Function Name : MDM_CM_SetFilterParam
 *****************************************************************************/
/*!
 * \brief           used to set TOC & image download filter params
 *
 * \param[in]       session_handle  - Used to identify the particular session
 * \param[in]       filter_params   - which has all filter params to download toc /images
 * \param[in]       num_data_params - num of records present inside the reference
 *
 *  \return         Returns the status of the request as MDM_INT_STATUS.
 *                  possible values are
 *                  MDM_INT_STATUS_OK - Request executed successfully.
 *                  MDM_INT_STATUS_INVALID_PARAM - Invalid parameter.
 *                  MDM_INT_STATUS_NOT_OK - Unknown error occurred.
 *****************************************************************************/
MDM_INT_STATUS MDM_CM_SetFilterParam(
                            MDM_CM_SESSION_HANDLE   session_handle,
                            void*                   data_params,
                            uint32_t                num_data_params)
{
    MDM_INT_STATUS              mdm_status  = MDM_INT_STATUS_OK;
    MDM_CM_TOC_INFO*            toc_session_info    = NULL;
    MDM_TOC_COLLECTION_DATA*    toc_params  = NULL;
    MDM_CM_SESSION_TYPE         session_type;
    MDM_CM_FG_SESSION_INFO*     fg_session= NULL;
    MDM_CM_FG_SESSION_INFO*     fg_user_data= NULL;
    MDM_CM_FILE_SESSION_INFO*     file_session= NULL;
    MDM_CM_FILE_SESSION_INFO*     file_user_data= NULL;
    MDM_CM_FILTER_PARAM*        filter_params;
    uint32_t                    loop_index;

    MDM_DECLARE_FUNCTION("MDM_CM_SetFilterParam");
    MDM_LOG_FN_ENTRY();

    MDM_LOG_PARAMS(("Session_hdl:0x%X data_params:0x%x num_param:%u",
                session_handle, data_params, num_data_params));

    session_type = (MDM_CM_SESSION_TYPE)MDM_GET_SESSION_TYPE(session_handle);

    if( (NULL == data_params) ||
        (!num_data_params))
    {
        MDM_LOG_INFO1(("invalid input param num_param:%u", num_data_params));
        mdm_status  = MDM_INT_STATUS_INVALID_PARAM;
    }
    else if(MDM_CM_SESSION_TYPE_TOC == session_type)
    {
        filter_params = (MDM_CM_FILTER_PARAM *)data_params;

        for(loop_index = 0; loop_index < num_data_params; ++loop_index)
        {
            filter_params = filter_params + loop_index;

            toc_session_info = MDM_GET_TOC_INFO(session_handle);

            if(MDM_CM_ACTION_TYPE_ADD == filter_params->action_type)
            {
                mdm_status = MDM_CTRL_AllocateMemory(
                                        sizeof(MDM_TOC_COLLECTION_DATA),
                                        (void**)&toc_params);
                if (MDM_INT_STATUS_OK == mdm_status)
                {
                    toc_params->client_data         = filter_params->client_data;
                    toc_params->source_data         = filter_params->source_data;
                    toc_params->action_type         = MDM_CM_ACTION_TYPE_ADD;
                    toc_params->collection_status   = MDM_COLLECTION_NOT_STARTED;
                    toc_params->next                = NULL;

                    /* node addition */
                    toc_params->next = toc_session_info->toc_collection_data;
                    toc_session_info->toc_collection_data = toc_params;
                }
                else
                {
                    MDM_LOG_FATAL(("malloc failed size:%u", sizeof(MDM_TOC_COLLECTION_DATA)));
                    break;
                }
            }
            else if(MDM_CM_ACTION_TYPE_REMOVE == filter_params->action_type)
            {
                toc_params = toc_session_info->toc_collection_data;
                while(toc_params)
                {
                    /* user has to give, whether both param are same like
                     * comparing region id/catalog id/instance/module name .....
                     * this comparision upto client logic */
                    if(toc_session_info->schema_cbk.filter_param_matched_cbk(filter_params,toc_params))
                    {
                        toc_params->action_type = MDM_CM_ACTION_TYPE_REMOVE;
                    }
                    toc_params = toc_params->next;
                }
            }
            else if(MDM_CM_ACTION_TYPE_DELETE == filter_params->action_type)
            {
                toc_params = toc_session_info->toc_collection_data;
                while(toc_params)
                {
                    if(toc_session_info->schema_cbk.filter_param_matched_cbk(filter_params,toc_params))
                    {
                        toc_params->action_type = MDM_CM_ACTION_TYPE_DELETE;
                    }
                    toc_params = toc_params->next;
                }
            }
            else
            {
                MDM_LOG_ERROR(("invalid action_type given:%u", filter_params->action_type));
                mdm_status  = MDM_INT_STATUS_NOT_OK;
            }
        }
    }
    else if(MDM_CM_SESSION_TYPE_FG == session_type)
    {
        fg_session = f_cm_fg_session_info + MDM_GET_SESSION_NO(session_handle);
        fg_user_data = (MDM_CM_FG_SESSION_INFO *)data_params;
        /* assign all user fg details to CM to download required images */
        *fg_session = *fg_user_data;
        fg_session->availability     = MDM_CM_SLOT_USED;
        fg_session->session_handle  = session_handle;
    }
    else if(MDM_CM_SESSION_TYPE_FILE == session_type)
    {
        file_session = f_cm_file_session_info + MDM_GET_SESSION_NO(session_handle);
        file_user_data = (MDM_CM_FILE_SESSION_INFO *)data_params;
        /* assign all user fg details to CM to download required images */
        *file_session = *file_user_data;
        file_session->availability     = MDM_CM_SLOT_USED;
        file_session->session_handle  = session_handle;
    }
    else
    {
        MDM_LOG_ERROR(("Invalid session type:%u sess.Handle:0x0X", session_type, session_handle));
        mdm_status  = MDM_INT_STATUS_NOT_OK;
    }

    MDM_LOG_FN_EXIT(mdm_status);
    return (mdm_status);
}

/*****************************************************************************
 *  Function Name : MDM_CM_GetIndexFileData
 *****************************************************************************/
/*!
 * \brief           This api will return the region list if give collection status
 *                  matches with existing set of region list
 *
 * \param[in]       region_list             set of region list registered by CM client
 * \param[in]       region_coll_status      collection status of region
 *
 * \return          MDM_INT_STATUS_OK   On success
 *                  MDM_INT_STATUS_NOT_OK - Unknown error occurred.
 *****************************************************************************/
static MDM_TOC_COLLECTION_DATA*  MDM_CM_GetIndexFileData(
                                        MDM_TOC_COLLECTION_DATA*    toc_data_list,
                                        MDM_COLLECTION_STATUS       collection_status)
{
    MDM_DECLARE_FUNCTION("MDM_CM_GetIndexFileData");
    MDM_LOG_FN_ENTRY();

    while(toc_data_list)
    {
        if(collection_status == toc_data_list->collection_status)
        {
            break;
        }
        toc_data_list = toc_data_list->next;
    }

    MDM_LOG_FN_EXIT(toc_data_list);
    return toc_data_list;
}

/*****************************************************************************
 *  Function Name : MDM_CM_ProcessClientEvent
 *****************************************************************************/
/*!
 * \brief           This api will process the client event. it could be suspend or resume
 *                  of any source/storage
 *
 * \param[in]       session_handle  This is handle for the particular session
 * \param[in]       event_info      This could be active or Inactive
 *
 * \return          MDM_INT_STATUS_OK   On success
 *                  MDM_INT_STATUS_NOT_OK - Unknown error occurred.
 *****************************************************************************/
MDM_INT_STATUS MDM_CM_ProcessClientEvent(
                                   MDM_CM_EVENT_INFO_TYPE       event_info,
                                   MDM_SOURCE_STORAGE_STATUS    status)
{
    MDM_INT_STATUS              mdm_status  = MDM_INT_STATUS_NOT_OK;
    MDM_CM_TOC_INFO*            toc_session_info    = NULL;
    MDM_METADATA_INFO*          metadata_info;
    MDM_CLIENT_SOURCE_CALLBACK  source_callbk;
    uint32_t                    session_no;
    uint32_t                    post_event;
    MDM_CM_IMG_DL_COMPLETED     pl_image_downloaded = {0};

    MDM_DECLARE_FUNCTION("MDM_CM_ProcessClientEvent");
    MDM_LOG_FN_ENTRY();

    switch(status)
    {
        case MDM_SOURCE_STORAGE_STATUS_INACTIVE:
        {
            /* stop the corresponding cm process incase of source/storage suspended */
            if( (MDM_CM_EVENT_INFO_TYPE_SOURCE == event_info) ||
                (MDM_CM_EVENT_INFO_TYPE_STORAGE == event_info))
            {
                /* suspend all the session which are active */
                for(session_no = 0U; session_no < f_max_toc_session_count; ++session_no)
                {
                   if(MDM_CM_SLOT_USED == f_cm_toc_session_info[session_no].availability)
                   {
                       toc_session_info = f_cm_toc_session_info + session_no;
                       MDM_LOG_INFO1(("CM suspended..."));
                       toc_session_info->state = MDM_CM_INT_STATE_SUSPEND;

                        if(MDM_CM_EVENT_INFO_TYPE_SOURCE == event_info)
                        {
                            /* if user wants to know the source status callback, then ack to client */
                            if(toc_session_info->schema_cbk.source_status_cbk)
                            {
                                toc_session_info->schema_cbk.source_status_cbk(MDM_CM_INT_STATE_SUSPEND);
                                MDM_LOG_INFO1(("suspend informed to client"));
                            }

                            /* cancel the timer which CM registered for TOC retry/TOC retrieval */
                            if(SYSTEMALARM_HANDLE_ILLEGAL != f_alarm_handle)
                            {
                                SYSTEMALARM_Cancel(f_alarm_handle);
                                f_alarm_handle = SYSTEMALARM_HANDLE_ILLEGAL;
                                MDM_LOG_INFO1(("CM timer canceled..."));
                            }

                            /* mark toc file state as idle. */
                            toc_session_info->file_state = (uint32_t)MDM_CM_FILE_STATE_IDLE;

                            post_event = MDM_INT_EV_TOC_IMAGE_DOWNLOAD_COMPLETED;
                            MDM_SET_CLIENT_TYPE(post_event, MDM_GET_CLIENT_TYPE(toc_session_info->session_handle));
                            MDM_SET_PRIORITY(post_event, MDM_EVENT_PRIORITY_TYPE_LOW);

                            pl_image_downloaded.session_handle = toc_session_info->session_handle;
                            MDM_RESET_FLAG(toc_session_info->file_state, (uint32_t)MDM_CM_FILE_STATE_IMAGE_COLLECTION_COMPLETED);
                            MDM_PostEventToMDM(post_event, &pl_image_downloaded, sizeof(pl_image_downloaded));
                        }
                   }
                }
                if(MDM_CM_EVENT_INFO_TYPE_SOURCE == event_info)
                {
                    f_mdm_cm_source_status = MDM_INT_SOURCE_STATUS_INACTIVE;

                    for(session_no = 0U; session_no < f_max_metadata_session_count; ++session_no)
                    {
                       if(MDM_CM_SLOT_USED == f_cm_metadata_info[session_no].availability)
                       {
                            metadata_info = f_cm_metadata_info + session_no;
                            MDM_LOG_INFO1(("CM suspended..."));
                            if(metadata_info->source_status_callback)
                            {
                                source_callbk = metadata_info->source_status_callback;
                                source_callbk(MDM_CM_INT_STATE_SUSPEND);
                            }
                       }
                    }
                }

                mdm_status  = MDM_INT_STATUS_OK;
            }
            else
            {
                MDM_LOG_INFO1(("Invalid event info:%u", event_info));
            }
        }
        break;

        case MDM_SOURCE_STORAGE_STATUS_ACTIVE:
        {
            if( (MDM_CM_EVENT_INFO_TYPE_SOURCE == event_info)||
                (MDM_CM_EVENT_INFO_TYPE_STORAGE == event_info))
            {
                /* resume all the session */
                for(session_no = 0U; session_no < f_max_toc_session_count; ++session_no)
                {
                   if(MDM_CM_SLOT_USED == f_cm_toc_session_info[session_no].availability)
                   {
                        toc_session_info = f_cm_toc_session_info + session_no;

                        toc_session_info->state = MDM_CM_INT_STATE_RUNNING;

                        if(MDM_IS_FLAG_SET(toc_session_info->file_state, (uint32_t)MDM_CM_FILE_STATE_TOC_INPROGRESS))
                        {
                            MDM_SET_SESSION_TYPE(toc_session_info->session_handle, MDM_CM_SESSION_TYPE_TOC);

                            mdm_status = MDM_CM_DownloadAssetInfo(toc_session_info->session_handle);

                            MDM_LOG_INFO1(("CM resumed on source with toc collection..."));
                        }
                        else if(MDM_IS_FLAG_SET(toc_session_info->file_state, (uint32_t)MDM_CM_FILE_STATE_IMAGE_COLLECTION_IN_PROGRESS))
                        {
                            MDM_SET_SESSION_TYPE(toc_session_info->session_handle, MDM_CM_SESSION_TYPE_TOC);

                            mdm_status = MDM_CM_DownloadAsset(toc_session_info->session_handle);

                            MDM_LOG_INFO1(("CM resumed on source with image collection..."));
                        }
                        else
                        {
                            /* nop */
                        }

                       /* if user wants to know the source status callback, then ack to client */
                        if(toc_session_info->schema_cbk.source_status_cbk)
                        {
                            toc_session_info->schema_cbk.source_status_cbk(MDM_CM_INT_STATE_RUNNING);
                            MDM_LOG_INFO1(("resume informed to client"));
                        }
                    }
                }
                if(MDM_CM_EVENT_INFO_TYPE_SOURCE == event_info)
                {
                    f_mdm_cm_source_status = MDM_INT_SOURCE_STATUS_ACTIVE;

                    for(session_no = 0U; session_no < f_max_metadata_session_count; ++session_no)
                    {
                       if(MDM_CM_SLOT_USED == f_cm_metadata_info[session_no].availability)
                       {
                            metadata_info = f_cm_metadata_info + session_no;
                            MDM_LOG_INFO1(("CM resumed..."));
                            if(metadata_info->source_status_callback)
                            {
                                if(metadata_info->source_status_callback)
                                {
                                    source_callbk = metadata_info->source_status_callback;

                                    source_callbk(MDM_CM_INT_STATE_RUNNING);
                                }
                            }
                       }
                    }
                }

                mdm_status  = MDM_INT_STATUS_OK;
            }
            else
            {
                MDM_LOG_INFO1(("Invalid event info:%u", event_info));
            }
        }
        break;

        default:
        {
            MDM_LOG_ERROR(("Invalid status:%u", status));
        }
        break;
    }

    MDM_LOG_FN_EXIT(mdm_status);
    return (mdm_status);
}

/*****************************************************************************
 *  Function Name : MDM_CM_InitiateBGAssetStorage
 *****************************************************************************/
/*!
 * \brief           Once background image downloaded/failed, then this api
 *                  will be called to handle store that image and start the
 *                  image download again if all toc images are not downloaded
 *
 * \param[in]       msg_event       it will tell, whether image download is success or failed
 * \param[in]       image_payload   reference will have image_size/image_buffer/session_handle
 *
 * \return          MDM_INT_STATUS_OK       OnSucess
 *                  MDM_INT_STATUS_NOT_OK - Unknown error occurred.
 *****************************************************************************/
static MDM_INT_STATUS MDM_CM_InitiateBGAssetStorage(
                                        MDM_PL_FILE_DOWNLOAD_INFO *  image_payload,
                                        uint32_t                     msg_event)
{
    MDM_INT_STATUS              mdm_status      = MDM_INT_STATUS_NOT_OK;
    MDM_CM_TOC_INFO*            toc_session_info= NULL;
    MDM_CM_BG_SESSION_INFO*     bg_session_info = NULL;
    uint32_t                    request_index   = 0U;
    uint32_t                    file_size       = 0U;
    uint8_t*                    hash_key        = NULL;
    uint8_t                     file_name[MDM_MAX_STORAGE_FILE_LENGTH] = {0};
    MDM_CM_RECORD_STATUS        record_status   = MDM_CM_RECORD_STATUS_UNDEF;
    MDM_ALARM_INFO*             alarm_handle    = NULL;
    static MDM_ALARM_PAYLOAD    alarm_payload;

    MDM_DECLARE_FUNCTION("MDM_CM_InitiateBGAssetStorage");
    MDM_LOG_FN_ENTRY();

    if(NULL != image_payload)
    {
        toc_session_info    = MDM_GET_TOC_INFO(image_payload->session_handle);

        /* Since Image download is an async call we should check for image we recieved is for the required handle.
         * This scenario will hit if we are not going for TOC updates on all ENC DB updates.*/
        if(MDM_CM_SAME_SESSION_HANDLE(image_payload->session_handle, toc_session_info->session_handle))
        {
            request_index       = MDM_GET_REQUEST_INDEX(image_payload->session_handle);
            bg_session_info     = &toc_session_info->bg_download_info;


            if( MDM_SE_IsStorageActive(bg_session_info->storage_type) &&
                MDM_SE_IsStorageActive(toc_session_info->toc_param.storage_type))
            {
                hash_key = toc_session_info->schema_cbk.hash_cbk(
                                                        (void*)bg_session_info->download_toc_info[request_index],
                                                        MDM_CM_SESSION_TYPE_BG);


                /* Check with Client and Get the Actual Record Status */
                mdm_status = toc_session_info->schema_cbk.get_record_status_cbk(
                                                                     (void*)bg_session_info->download_toc_info[request_index],
                                                                     &record_status,
                                                                     MDM_CM_SESSION_TYPE_BG);


                /* We want to Handle a Condition, where the HTTP has come back with Poster, but we do not have a
                             Corresponding Record existing in TOC. if the Record does not exist in TOC, then we do not store the Poster at All into HDD/USB */

                /* No need to do any condition check for mdm_status, since record_status itself will take care */
                if(MDM_CM_RECORD_STATUS_NO_CHANGE & record_status)
                {
                    MDM_LOG_INFO1(("Valid Record. Write to Disk "));

                   /* check whether storage is active or not. it if active and image download status
                                    is downloaded , then go for image write. otherwise consider as failed */
                    if( (MDM_INT_EV_FILE_DOWNLOAD_SUCCESS == msg_event) && (hash_key))
                    {

                        sprintf(
                                (char*)file_name,
                                "%s://%s%s%s",
                                toc_session_info->bg_download_info.storage_type,
                                toc_session_info->directroy_name,
                                URL_SLASH_CHAR,
                                hash_key);

                        mdm_status =  MDM_SE_HandleQuota(toc_session_info->bg_download_info.storage_type,
                                                          image_payload->size,
                                                          &file_size,
                                                          MDM_SE_QUOTA_VAL_ADD);

                        if (MDM_INT_STATUS_OK == mdm_status)
                        {
                            mdm_status =  MDM_SE_HandleQuota(toc_session_info->bg_download_info.storage_type,
                                           file_size,
                                           &toc_session_info->toc_param.quota_size,
                                           MDM_SE_QUOTA_VAL_COMPARE);

                            if (MDM_INT_STATUS_OK == mdm_status)
                            {
                                mdm_status = MDM_SE_WriteData(file_name, image_payload->data_ptr, image_payload->size);
                                if(MDM_INT_STATUS_OK == mdm_status)
                                {
                                    /* call client callback to update toc record like downloaded/not downloaded */
                                    mdm_status = toc_session_info->schema_cbk.mark_toc_record_cbk(
                                                            (void*)(bg_session_info->download_toc_info[request_index]),
                                                            image_payload->size,
                                                            MDM_IMAGE_STATUS_DOWNLOADED,
                                                            MDM_CM_SESSION_TYPE_BG);
                                    if (MDM_INT_STATUS_NON_UPDATABLE_RECORD_DELETED  == mdm_status)
                                    {
                                        /* Row Got deleted..So delete the image from the Storage also
                                                                       This is to Prevent the Creation of Stale Images
                                                                        Do not  Bother About the Return Status of this, since we do not
                                                                        care of the return */

                                        /* Also the mdm_status will get Re-set when the MDM_CTRL_FreeMemory()
                                                                       is invoked in down this  Function Execution. Hence no need to worry
                                                                        about the mdm_status remaining as MDM_INT_STATUS_NON_UPDATABLE_RECORD_DELETED
                                                                         here */
                                        MDM_LOG_INFO1(("Invoking MDM_SE_DeleteData() for file_name = %s \n", file_name));
                                        MDM_SE_DeleteData(file_name);
                                    }
                                    else
                                    {
                                        mdm_status =  MDM_SE_HandleQuota(toc_session_info->bg_download_info.storage_type,
                                                       image_payload->size,
                                                       &toc_session_info->toc_param.quota_size,
                                                       MDM_SE_QUOTA_VAL_SUB);

                                        MDM_LOG_INFO1(("quota vailable :%d org_file size:%d rev_file_size:%d",
                                        toc_session_info->toc_param.quota_size,image_payload->size, file_size));
                                    }
                                }
                            }
                            else
                            {
                                MDM_LOG_INFO1(("Quota Full.. Reset Record status to DOWNLOAD_FAILED"));
                                toc_session_info->schema_cbk.update_record_status(
                                                MDM_IMAGE_STATUS_NOT_DOWNLOADED,
                                                MDM_IMAGE_STATUS_DOWNLOAD_FAILED,
                                                MDM_CM_SESSION_TYPE_BG);
                            }
                        }
                    }
                    /* call client to know about image failure as well */
                    else if( (MDM_INT_EV_FILE_DOWNLOAD_FAILED == msg_event) && (hash_key))
                    {
                    /* call client callback to update toc record as not downloaded */
                        toc_session_info->schema_cbk.mark_toc_record_cbk(
                                                (void*)(bg_session_info->download_toc_info[request_index]),
                                                0U,
                                                MDM_IMAGE_STATUS_DOWNLOAD_FAILED,
                                                MDM_CM_SESSION_TYPE_BG);
                    }
                    else
                    {
                        MDM_LOG_ERROR(("invalid msg posted:%u", msg_event));
                    }
                }
                else
                {
                    MDM_LOG_INFO1(("---> Record not present. Do not download "));
                }
            }
            else
            {
                MDM_LOG_WARN(("Storage not enabled"));
            }

            /* call close download of source. so that only they can free their resoure
             * which was allocated for downloading this image
             */
            MDM_MDA_CloseDownload(
                            image_payload->session_handle,
                            toc_session_info->bg_download_info.image_retrieval_type,
                            image_payload->response_handle);

            mdm_status =  MDM_CTRL_FreeMemory(image_payload->unaligned_data_ptr);
            if(MDM_INT_STATUS_OK != mdm_status)
            {
                MDM_LOG_WARN(("MEMM Freeing failed:0x%x",image_payload->unaligned_data_ptr));
            }

            /* reset the corresponding downloaded image mask */
            toc_session_info->image_acquired_mask &= ~(1U << request_index);

            if(0U == toc_session_info->image_acquired_mask)
            {
                /* we have to free all url's memory which has allocated in sql cb */

                for(request_index = 0U; request_index < bg_session_info->max_image_request_count; ++request_index)
                {
                    /* call the client callback to free the memory . Because in toc structure,
                     * we may have some pointer. memory would have been allocated for those pointer
                     * whenever getting record from Sql. Those pointer memory will be freed
                     * by this client callback.
                     */
                    mdm_status = toc_session_info->schema_cbk.free_data_cbk
                                                    ((void*)bg_session_info->download_toc_info[request_index], MDM_CM_FREE_DATA_TYPE_URL);
                }

                if(MDM_IS_FLAG_SET(toc_session_info->file_state, (uint32_t)MDM_CM_FILE_STATE_IMAGE_COLLECTION_COMPLETED))
                {
                    /* inform to client about image caching completed */
                    mdm_status = MDM_CM_ImageCachingCompleted(
                                                    image_payload->session_handle);
                }
                else
                {
                    /* Download image after some time to avoid system HOG if image downloading is not complete */
                    mdm_status = MDM_CTRL_AllocateMemory(sizeof(MDM_ALARM_INFO), (void**)&alarm_handle);

                if(NULL != alarm_handle)
                {
                    memset(&alarm_payload, 0x00, sizeof(MDM_ALARM_PAYLOAD));
                    alarm_payload.client_type       = 0;
#ifdef ENABLE_LP64_SUPPORT
                    alarm_payload.client_user_tag   = (uintptr_t)alarm_handle;
#else
                    alarm_payload.client_user_tag   = (uint32_t)alarm_handle;
#endif /* ENABLE_LP64_SUPPORT */
                    alarm_handle->evt_msg           = (uint32_t)MDM_TIMER_EVENTS_CONTINUE_IMAGE_DOWNLOADING;
                    alarm_handle->session_handle    = image_payload->session_handle;

                        MDM_LOG_INFO1(("setting timer to continue image download Time out:%u", bg_session_info->img_dwld_hog_timeout_val));

                        /* Download images based on timeout to avoid system hog incase of fast reply from Server */
                        mdm_status = MDM_Alarmset(
                                                bg_session_info->img_dwld_hog_timeout_val,
#ifdef ENABLE_LP64_SUPPORT
                                            (uintptr_t)&alarm_payload,
#else
                                            (uint32_t)&alarm_payload,
#endif /* ENABLE_LP64_SUPPORT */
                                                &f_alarm_handle,
                                                (SYSTEMALARM_Callback)MDM_AlarmCallback);
                    }
                    if (MDM_INT_STATUS_OK != mdm_status)
                    {
                        /* pursue image download to avoid stuck */
                        MDM_LOG_FATAL(("Failed to Set alaram for update Mode "));
                        mdm_status = MDM_CM_DownloadAsset(image_payload->session_handle);
                    }
                }
            }
        }
        else
        {
             /* call close download of source. so that only they can free their resoure
             * which was allocated for downloading this image
             */
            MDM_MDA_CloseDownload(
                            image_payload->session_handle,
                            API_MDM_RETRIEVAL_SOURCE_HTTP,
                            image_payload->response_handle);

            mdm_status =  MDM_CTRL_FreeMemory(image_payload->unaligned_data_ptr);
        }
    }
    else
    {
        MDM_LOG_ERROR(("image payload is NULL"));
    }

    MDM_LOG_FN_EXIT(mdm_status);
    return (mdm_status);
}

/*****************************************************************************
 *  Function Name : MDM_CM_ImageCachingCompleted
 *****************************************************************************/
/*!
 * \brief           Once background image collection completed, then CM will inform
 *                  to the corresponding client by posting msg with total no of images
 *                  & downloaded image count. Based on this count, let client will decide
 *                  for image retry based on cfg configuration
 *
 * \param[in]       msg_event       it will tell, whether image download is success or failed
 * \param[in]       image_payload   reference will have image_size/image_buffer/session_handle
 *
 * \return          MDM_INT_STATUS_OK       OnSucess
 *                  MDM_INT_STATUS_NOT_OK - Unknown error occurred.
 *****************************************************************************/
static MDM_INT_STATUS MDM_CM_ImageCachingCompleted(
                                            MDM_CM_SESSION_HANDLE   session_handle)
{
    MDM_INT_STATUS              mdm_status  = MDM_INT_STATUS_NOT_OK;
    MDM_CM_TOC_INFO*            toc_session_info    = NULL;
    uint32_t                    post_event;
    MDM_CM_IMG_DL_COMPLETED     pl_image_downloaded = {0};
    uint32_t                    failed_image_cnt = 0;

    MDM_DECLARE_FUNCTION("MDM_CM_ImageCachingCompleted");
    MDM_LOG_FN_ENTRY();

    toc_session_info = MDM_GET_TOC_INFO(session_handle);

    if(MDM_CM_SAME_SESSION_HANDLE(session_handle, toc_session_info->session_handle))
    {
        if(MDM_INT_STATUS_OK != MDM_CM_BindValues(
                                    toc_session_info->toc_param.db_file_handle,
                                    MDM_IMAGE_STATUS_DOWNLOAD_FAILED,
                                    toc_session_info->toc_param.row_count_by_status_stmt))
        {
            MDM_LOG_ERROR(("failed to bind"));
        }

        /* get total toc row count */
        if(MDM_INT_STATUS_OK == MDM_DBE_GetRowCount(
                                            toc_session_info->toc_param.db_file_handle,
                                            &failed_image_cnt,
                                            toc_session_info->toc_param.row_count_by_status_stmt))
        {
            if( MDM_INT_STATUS_OK != MDM_CM_BindValues(
                                                toc_session_info->toc_param.db_file_handle,
                                                MDM_IMAGE_STATUS_DOWNLOADED,
                                                toc_session_info->toc_param.row_count_by_status_stmt))
            {
                MDM_LOG_ERROR(("failed to bind"));
            }
            else if(MDM_INT_STATUS_OK == MDM_DBE_GetRowCount(
                                                toc_session_info->toc_param.db_file_handle,
                                                &pl_image_downloaded.downloaded_image_cnt,
                                                toc_session_info->toc_param.row_count_by_status_stmt))
            {
                post_event = MDM_INT_EV_TOC_IMAGE_DOWNLOAD_COMPLETED;
                MDM_SET_CLIENT_TYPE(post_event, MDM_GET_CLIENT_TYPE(session_handle));
                MDM_SET_PRIORITY(post_event, MDM_EVENT_PRIORITY_TYPE_LOW);

                pl_image_downloaded.session_handle = session_handle;
                pl_image_downloaded.total_image_cnt = failed_image_cnt + pl_image_downloaded.downloaded_image_cnt;
                MDM_RESET_FLAG(toc_session_info->file_state, (uint32_t)MDM_CM_FILE_STATE_IMAGE_COLLECTION_COMPLETED);
                MDM_PostEventToMDM(post_event, &pl_image_downloaded, sizeof(pl_image_downloaded));

                mdm_status  = MDM_INT_STATUS_OK;
            }
            else
            {
                MDM_LOG_ERROR(("failed to get failed row count from toc client:%u", MDM_GET_CLIENT_TYPE(session_handle)));
            }
        }
        else
        {
            MDM_LOG_ERROR(("failed to get total row count from toc client:%u", MDM_GET_CLIENT_TYPE(session_handle)));
        }
    }
    else
    {
        MDM_LOG_ERROR(("Wrong session handle passed h1:0x%x h2:0x%x", session_handle, toc_session_info->session_handle));
    }

    MDM_LOG_FN_EXIT(mdm_status);
    return (mdm_status);
}

/*****************************************************************************
 *  Function Name : MDM_CM_InitiateFGAssetStorage
 *****************************************************************************/
/*!
 * \brief           Once Ondemand image downloaded sucess/failed, then this api
 *                  will be called to handle store that image/inform client
 *                  about image downloaded status. If it is downloaded success,
 *                  it will check need to store flag. if it true, it will check
 *                  duplicate/new record to store them.
 *                  Otherwise it wont go for image storage
 *
 * \param[in]       msg_event       it will tell, whether image download is success or failed
 * \param[in]       image_payload   reference will have image_size/image_buffer/session_handle
 *
 * \return          MDM_INT_STATUS_OK OnSucess
 *                  MDM_INT_STATUS_NOT_OK - Unknown error occurred.
 *****************************************************************************/
static MDM_INT_STATUS MDM_CM_InitiateFGAssetStorage(
                                        MDM_PL_FILE_DOWNLOAD_INFO*  image_payload,
                                        uint32_t                    msg_event)
{

    MDM_INT_STATUS              mdm_status      = MDM_INT_STATUS_OK;
    MDM_CM_FG_SESSION_INFO*     fg_session_info = NULL;
    uint32_t                    request_index   = 0U;
    uint8_t *                   temp_data_ptr   = NULL;
    MDM_IMAGE_DOWNLOAD_STATUS   image_downloaded_status = MDM_IMAGE_STATUS_NOT_DOWNLOADED;
    uint8_t                     file_name[MDM_MAX_STORAGE_FILE_LENGTH] = {0};
    uint32_t                    image_size = 0U;
    MDM_CM_RECORD_STATUS        record_status = MDM_CM_RECORD_STATUS_UNDEF;
    MDM_CM_FILE_DETAILS*        cm_file_details;

    MDM_DECLARE_FUNCTION("MDM_CM_InitiateFGAssetStorage");
    MDM_LOG_FN_ENTRY();

    fg_session_info = f_cm_fg_session_info + MDM_GET_SESSION_NO(image_payload->session_handle);

    if(MDM_CM_SAME_SESSION_HANDLE(image_payload->session_handle, fg_session_info->session_handle))
    {
        request_index   = MDM_GET_REQUEST_INDEX(image_payload->session_handle);

        MDM_LOG_INFO1(("FG RequestIndex:%u", request_index));


        /* call the callback to inform about image status to caller */
        mdm_status = fg_session_info->update_payload_cbk(
                                                    image_payload->session_handle,
                                                    &fg_session_info->req_asset_info,
                                                    image_payload->data_ptr,
                                                    image_payload->unaligned_data_ptr,
                                                    image_payload->size,
                                                    request_index);
        /* check storage type of toc & image. because both can be present in different storage type */
        if( (fg_session_info->req_asset_info.acquistion_mask & (uint32_t)API_MDM_ACQ_MASK_TYPE_TO_BE_STORED) &&
            (MDM_INT_EV_FILE_DOWNLOAD_SUCCESS == msg_event) &&
            (MDM_SE_IsStorageActive(fg_session_info->image_storage_type)) &&
            (MDM_SE_IsStorageActive(fg_session_info->toc_storage_type)))
        {
            image_size = 0U;

            cm_file_details = fg_session_info->file_details_cbk(
                                            (void*)fg_session_info->req_asset_info.locator_details[request_index],
                                            MDM_CM_SESSION_TYPE_FG);

            /* client will tell us, whether the recors is new or duplicate one */
            mdm_status = fg_session_info->get_record_status_cbk(
                                                    (void*)fg_session_info->req_asset_info.locator_details[request_index],
                                                    &record_status,
                                                    MDM_CM_SESSION_TYPE_FG);
            if( (MDM_INT_STATUS_OK != mdm_status) ||
                (MDM_CM_RECORD_STATUS_UNDEF == record_status) ||
                (NULL == cm_file_details) ||
                (NULL == cm_file_details->hash_key))
            {
                MDM_LOG_ERROR(("get record status failed"));
                mdm_status = MDM_INT_STATUS_NOT_OK;
            }
            /* TODO: need to handle addion case */
            else if((uint32_t)record_status & (uint32_t)MDM_CM_RECORD_STATUS_DUPLICATE)
            {
                image_downloaded_status = MDM_IMAGE_STATUS_DUPLICATE;

                /* remove the existing image if it is there */
                MDM_CM_RemoveFile(
                                cm_file_details->hash_key,
                                fg_session_info->image_storage_type,
                                fg_session_info->directroy_name);
            }
            else
            {
                sprintf(
                        (char*)file_name,
                        "%s://%s%s%s",
                        fg_session_info->image_storage_type,
                        fg_session_info->directroy_name,
                        URL_SLASH_CHAR,
                        cm_file_details->hash_key);

                /* write image into storage */
                mdm_status = MDM_SE_WriteData(file_name, temp_data_ptr, image_payload->size);

                if(MDM_INT_STATUS_OK == mdm_status)
                {
                    /* assign proper value to update toc file incase of image write success */
                    image_downloaded_status = MDM_IMAGE_STATUS_DOWNLOADED;

                    /* update asset_szie into toc file incase of image write success */
                    image_size              = image_payload->size;
                }
            }

            /* update the toc if image written successfully */
            if( MDM_INT_STATUS_OK == mdm_status)
            {
                fg_session_info->mark_toc_record_cbk(
                                                (void*)fg_session_info->req_asset_info.locator_details[request_index],
                                                image_size,
                                                image_downloaded_status,
                                                MDM_CM_SESSION_TYPE_FG);
            }
        }

        /* free the url which is present inside MDM_CONTENT_REF*. this is valid for tnl..
         * like that each client free their own allocated memory if any */
        fg_session_info->free_data_cbk(
                            ((void*)fg_session_info->req_asset_info.locator_details[request_index]),
                            MDM_CM_FREE_DATA_TYPE_FG_DATA);

        MDM_MDA_CloseDownload(
                        image_payload->session_handle,
                        fg_session_info->retrieval_type,
                        image_payload->response_handle);
    }
    else
    {

        if (NULL != image_payload->unaligned_data_ptr)
        {
            mdm_status = MDM_CTRL_FreeMemory(image_payload->unaligned_data_ptr);
            if (MDM_INT_STATUS_OK != mdm_status)
            {
                MDM_LOG_ERROR(("Freeing Memory failed:ptr: 0x%x",image_payload->unaligned_data_ptr));
                mdm_status = MDM_INT_STATUS_NOT_OK;
            }
        }

        mdm_status = MDM_MDA_CloseDownload(
                                    image_payload->session_handle,
                                    image_payload->retrieval_src,
                                    image_payload->response_handle);

        MDM_LOG_ERROR(("Wrong session handle passed h1:0x%x h2:0x%x", image_payload->session_handle, fg_session_info->session_handle));
    }

    MDM_LOG_FN_EXIT(mdm_status);
    return (mdm_status);
}

/*****************************************************************************
 *  Function Name : MDM_CM_RemoveFile
 *****************************************************************************/
/*!
 * \brief           API Used to delete only images based on given hash key. Mostly this api
 *                  will be called, whenever CM finds the duplicate record entry. if CM find
 *                  exiting enry as duplicate, then it will delete an image for existing record
 *
 * \param[in]       hask_key        This is a file name which we are going to delete
 * \param[in]       storage_type    The given file is stored on this storage type.( like HDD,FLASH,...)
 * \param[in]       directroy_name  Directory which has file.(like MDMCL,MDMTNL,...)
 *
 * \return          MDM_INT_STATUS_OK               OnSucess
 *                  MDM_INT_STATUS_INVALID_PARAM    if Invalid param given
 *****************************************************************************/
static MDM_INT_STATUS MDM_CM_RemoveFile(
                                uint8_t * hask_key,
                                uint8_t * storage_type,
                                uint8_t * directroy_name)
{
    MDM_INT_STATUS  mdm_status  = MDM_INT_STATUS_INVALID_PARAM;
    uint8_t         file_name[MDM_MAX_STORAGE_FILE_LENGTH] = {0};

    MDM_DECLARE_FUNCTION("MDM_CM_RemoveFile");
    MDM_LOG_FN_ENTRY();

    /* check given param is valid or not */
    if(hask_key && storage_type && directroy_name)
    {
        sprintf(
                (char*)file_name,
                "%s://%s%s%s",
                storage_type,
                directroy_name,
                URL_SLASH_CHAR,
                hask_key);

        /* if image is not there, then this will fail */
        mdm_status = MDM_SE_DeleteData(file_name);

        if(MDM_INT_STATUS_OK != mdm_status)
        {
            MDM_LOG_WARN(("Img remove failed file:%s", file_name));
        }
    }

    MDM_LOG_FN_EXIT(mdm_status);
    return (mdm_status);
}

/*****************************************************************************
 *  Function Name : MDM_CM_FileDownloadCallback
 *****************************************************************************/
 /*!
 *  \brief          This api will be registered with MDA. Whenever image got
 *                  downloaded/failed from source CMDC/HTTP/MHC
 *                  then this api will be called and priority will be decided based
 *                  on Ondeman/BG. mostly all the images which are related to OnDemand
 *                  which will be consider that high priority and
 *                  msg will be posted to MDM controller task.
 *
 *  \param[in]      session_handle  This is handle for the particular session(BF/FG)
 *
 *  \param[in]      response_handle This is response handle of source and the same handle
 *                                  has to be passed to destroy the response
 *
 *  \param[in]      mda_event       staus of image like downloaded/failed
 *
 *  \param[in]      payload         reference will hold the information about image(size,data pointer)
 *
 *  \param[in]      payload_size    size of payload
 *
 *
 *  \return         Returns the status of the request as MDM_INT_STATUS.
 *                  possible values are
 *                  MDM_INT_STATUS_OK - Request executed successfully.
 *                  MDM_INT_STATUS_INVALID_PARAM - Invalid parameter.
 *                  MDM_INT_STATUS_NOT_OK - Unknown error occurred.
 *
 *****************************************************************************/
static MDM_INT_STATUS MDM_CM_FileDownloadCallback(
                                    MDM_CM_SESSION_HANDLE   session_handle,
                                    uint32_t                response_handle,
                                    uint32_t                mda_event,
                                    void *                  payload,
                                    uint32_t                payload_size,
                                    API_MDM_RETRIEVAL_SOURCE retrieval_src)
{
    uint32_t                     priority    = (uint32_t)MDM_EVENT_PRIORITY_TYPE_LOW;
    MDM_INT_STATUS               mdm_status  = MDM_INT_STATUS_NOT_OK;
    MDM_PL_FILE_DOWNLOAD_INFO    pl_downloaded_info;
    MDM_PL_ASSET_DOWNLOAD_FAILURE_INFO*    pl_download_failure_payload;    
    void*                        msg_event = NULL;
    uint16_t                     msg_event_size = 0U;
    MDM_PL_CHUNK_ACQUIRED*       chunk_acq_payload;
    MDM_PL_CHUNK_ACQUIRED        chunk_acq_info;
    MDM_PL_HTTP_HEADER_ACQUIRED* header_resp_payload;
    MDM_PL_HTTP_HEADER_ACQUIRED  header_resp_info;
    MDM_PL_HTTP_HEADER_OBJECTS* header_data_resp_payload;
    MDM_PL_HTTP_HEADER_OBJECTS header_data_resp_info = {0};
    uint32_t                     mdm_event = 0;
    MDM_PL_ASSET_DOWNLOAD_COMPLETE_INFO* mda_payload = payload;
    MDM_CM_FILE_SESSION_INFO*     file_session_info= NULL;

    MDM_DECLARE_FUNCTION("MDM_CM_FileDownloadCallback");
    MDM_LOG_FN_ENTRY();

    payload_size = payload_size;

    if (NULL != payload)
    {
        mdm_event = MDM_GET_EVENT(mda_event);

        MDM_LOG_INFO1(("mdm:event:%x mda:event%x",mdm_event,mda_event));

        switch(mdm_event)
        {
           /* Handle Oject Acquired Event */
            case MDM_INT_EV_FILE_DOWNLOAD_SUCCESS:
            {
                MDM_LOG_INFO1(("Object Acquired"));

                pl_downloaded_info.session_handle   = session_handle;
                pl_downloaded_info.size             = mda_payload->size;
                pl_downloaded_info.data_ptr         = mda_payload->data_ptr;
                pl_downloaded_info.unaligned_data_ptr = mda_payload->unaligned_data_ptr;
                pl_downloaded_info.response_handle  = response_handle;
                pl_downloaded_info.retrieval_src    = retrieval_src;

                msg_event = &pl_downloaded_info;
                msg_event_size = sizeof(MDM_PL_FILE_DOWNLOAD_INFO);
                mdm_status  = MDM_INT_STATUS_OK;
            }
            break;

            case MDM_INT_EV_FILE_DOWNLOAD_FAILED:
            {
                MDM_LOG_INFO1(("Object Not Acquired"));

                pl_download_failure_payload = (MDM_PL_ASSET_DOWNLOAD_FAILURE_INFO*)payload;

                pl_downloaded_info.session_handle   = session_handle;
                pl_downloaded_info.size             = 0U;
                pl_downloaded_info.data_ptr         = NULL;
                pl_downloaded_info.response_handle  = response_handle;
                pl_downloaded_info.retrieval_src    = retrieval_src;
                pl_downloaded_info.download_error_status = pl_download_failure_payload->download_error_status;

                msg_event = &pl_downloaded_info;
                msg_event_size = sizeof(MDM_PL_FILE_DOWNLOAD_INFO);
                mdm_status  = MDM_INT_STATUS_OK;
            }
            break;

            case MDM_INT_EV_CHUNK_ACQUIRED:
            {
                chunk_acq_payload = (MDM_PL_CHUNK_ACQUIRED*)payload;

                chunk_acq_info.session_handle = session_handle;
                chunk_acq_info.client_src_handle = response_handle;
                chunk_acq_info.chunk_size = chunk_acq_payload->chunk_size;
                chunk_acq_info.chunk_start_address = chunk_acq_payload->chunk_start_address;
                chunk_acq_info.flag = chunk_acq_payload->flag;

                msg_event = &chunk_acq_info;
                msg_event_size = sizeof(MDM_PL_CHUNK_ACQUIRED);
                mdm_status  = MDM_INT_STATUS_OK;
            }
            break;

            case MDM_INT_EV_HTTP_HEADER_ACQUIRED:
            {
                MDM_LOG_INFO1(("header event 0x%X session_handle 0x%X",MDM_GET_EVENT(mda_event),session_handle));
                header_resp_payload = (MDM_PL_HTTP_HEADER_ACQUIRED*)payload;

                header_resp_info.session_handle = session_handle;
                header_resp_info.client_src_handle = response_handle;
                header_resp_info.header_ptr = header_resp_payload->header_ptr;
                header_resp_info.header_size = header_resp_payload->header_size;

                msg_event = &header_resp_info;
                msg_event_size = sizeof(MDM_PL_HTTP_HEADER_ACQUIRED);

                /* Header acquired is required for retry logic */
                if(MDM_CM_SESSION_TYPE_FILE == (MDM_CM_SESSION_TYPE) MDM_GET_SESSION_TYPE(session_handle))
                {
                    file_session_info = f_cm_file_session_info + MDM_GET_SESSION_NO(session_handle);
                    if(MDM_CM_SAME_SESSION_HANDLE(session_handle, file_session_info->session_handle))
                    {
                        file_session_info->is_header_acquired = true;
                    }
                }
                mdm_status  = MDM_INT_STATUS_OK;
            }
            break;
            case MDM_INT_EV_HEADER_DATA_ACQUIRED:
            {
                MDM_LOG_INFO1(("header event 0x%X session_handle 0x%X",MDM_GET_EVENT(mda_event),session_handle));
                header_data_resp_payload = (MDM_PL_HTTP_HEADER_OBJECTS*)payload;

                header_data_resp_info.session_handle = session_handle;
                header_data_resp_info.client_src_handle = response_handle;
                header_data_resp_info.response_code = header_data_resp_payload->response_code;
                header_data_resp_info.content_length = header_data_resp_payload->content_length;

                msg_event = &header_data_resp_info;
                msg_event_size = sizeof(MDM_PL_HTTP_HEADER_OBJECTS);
                mdm_status  = MDM_INT_STATUS_OK;
            }
            break;

            default:
            {
                mdm_status  = MDM_INT_STATUS_NOT_OK;
                MDM_LOG_WARN(("invalid msg received from mda"));
            }
            break;
        }
    }
    if(MDM_INT_STATUS_OK == mdm_status)
    {
       /* decide the priority based on Ondemand/background */
        if(MDM_CM_SESSION_TYPE_FG == (MDM_CM_SESSION_TYPE) MDM_GET_SESSION_TYPE(session_handle)
            ||MDM_CM_SESSION_TYPE_FILE == (MDM_CM_SESSION_TYPE) MDM_GET_SESSION_TYPE(session_handle))
        {
            priority = (uint32_t)MDM_EVENT_PRIORITY_TYPE_HIGH;
        }

        /* set the priority into mda_event */
        MDM_SET_PRIORITY(mda_event, priority);

        /* Post event to Control task to handle the this event */
        MDM_PostEventToMDM(
                    mda_event,
                    msg_event,
                    msg_event_size);
    }

    MDM_LOG_FN_EXIT(mdm_status);
    return (mdm_status);
}

/*****************************************************************************
 *  Function Name : MDM_CM_IndexFileCallback
 *****************************************************************************/
 /*!
 *  \brief          This api will be registered with MDA. Whenever toc
 *                  acquired from source then this api will be called and
 *                  priority will be decided based on Ondeman/BG. finally
 *                  msg will be posted to MDM controller task.
 *
 *  \param[in]      session_handle  This is handle for the particular session(BF/FG)
 *  \param[in]      client_src_handle   This is response handle of source and the same handle
 *                                      has to be passed to destroy the response
 *  \param[in]      mda_event           staus of toc/image like downloaded/failed/file acquired
 *  \param[in]      payload             reference will hold information about toc like total_count ..
 *  \param[in]      payload_size    size of payload
 *
 *  \return         Returns the status of the request as MDM_INT_STATUS.
 *                  possible values are
 *                  MDM_INT_STATUS_OK - Request executed successfully.
 *                  MDM_INT_STATUS_INVALID_PARAM - Invalid parameter.
 *                  MDM_INT_STATUS_NOT_OK - Unknown error occurred.
 *
 *****************************************************************************/
#ifdef ENABLE_LP64_SUPPORT
static MDM_INT_STATUS MDM_CM_IndexFileCallback(
                                MDM_CM_SESSION_HANDLE   session_handle,
                                uintptr_t                client_src_handle,
                                uint32_t                mda_event,
                                void *                  payload,
                                uint32_t                payload_size,
                                API_MDM_RETRIEVAL_SOURCE retrieval_src)
#else
static MDM_INT_STATUS MDM_CM_IndexFileCallback(
                                MDM_CM_SESSION_HANDLE   session_handle,
                                uint32_t                client_src_handle,
                                uint32_t                mda_event,
                                void *                  payload,
                                uint32_t                payload_size,
                                API_MDM_RETRIEVAL_SOURCE retrieval_src)
#endif /* ENABLE_LP64_SUPPORT */
{
    uint32_t                                priority    = (uint32_t)MDM_EVENT_PRIORITY_TYPE_LOW;
    MDM_INT_STATUS                          mdm_status  = MDM_INT_STATUS_OK;
    MDM_PL_EV_TOC_ACQUIRED*                 pl_toc_acquired;
    MDM_PL_EV_TOC_ACQUIRED                  toc_acquired;
    MDM_PL_EV_TOC_RETRY_ERROR*              pl_toc_retry_error;
    MDM_PL_EV_TOC_RETRY_ERROR               toc_retry_error;
    MDM_PL_EV_TOC_ERROR*                    toc_error_payload;
    MDM_PL_EV_TOC_ERROR                     toc_error;
    MDM_PL_TOC_FILE_ACQUIRED*               toc_file_acq;
    MDM_PL_TOC_FILE_ACQUIRED                file_acq;
    MDM_PL_DATA_CLEAR_FOR_TOC_ERROR*        toc_data_clear_payload;
    MDM_PL_DATA_CLEAR_FOR_TOC_ERROR         toc_data_payload;
    MDM_PL_ASSET_DOWNLOAD_COMPLETE_INFO*    pl_file_acquire_info;
    MDM_PL_ASSET_DOWNLOAD_COMPLETE_INFO     file_acquire_info;
    MDM_PL_ASSET_DOWNLOAD_FAILURE_INFO*     pl_file_dwld_failure;
    MDM_PL_HTTP_HEADER_ACQUIRED*            header_resp_payload;
    MDM_PL_HTTP_HEADER_ACQUIRED             header_resp_info;
    MDM_PL_HTTP_HEADER_OBJECTS*             header_data_resp_payload;
    MDM_PL_HTTP_HEADER_OBJECTS              header_data_resp_info = {0};
    MDM_PL_CHUNK_RESPONSE*                  chunk_resp_payload;
    MDM_PL_CHUNK_RESPONSE                   chunk_resp_info;
    MDM_PL_CHUNK_ACQUIRED*                  chunk_acq_payload;
    MDM_PL_CHUNK_ACQUIRED                   chunk_acq_info;
    MDM_PL_FILE_DOWNLOAD_INFO               pl_downloaded_info;
    uint32_t                                message_event;
    void*                                   msg_event = NULL;
    uint16_t                                msg_event_size = 0U;
    MDM_CM_TOC_INFO*                        toc_session_info = NULL;
    bool                                    media_acq= false;

    MDM_DECLARE_FUNCTION("MDM_CM_IndexFileCallback");
    MDM_LOG_FN_ENTRY();

    payload_size = payload_size;

    toc_session_info = MDM_GET_TOC_INFO(session_handle);

    if ((NULL != payload) && (toc_session_info->session_handle == session_handle))
    {
        message_event = mda_event;

        /* MDM_INT_EV_FILE_DOWNLOAD_SUCCESS  should be processed by client.
         * if the session type is TOC */
        if((MDM_INT_EV_FILE_DOWNLOAD_SUCCESS == MDM_GET_EVENT(mda_event)) &&
            (MDM_CM_SESSION_TYPE_TOC == (MDM_CM_SESSION_TYPE)MDM_GET_SESSION_TYPE(session_handle)))
        {
            /* set the client type in message_event */
            MDM_SET_CLIENT_TYPE(
                        message_event,
                        MDM_GET_CLIENT_TYPE(session_handle));
        }

        /* set the priority into message_event */
        MDM_SET_PRIORITY(message_event, priority);

        if(MDM_INT_EV_TOC_RETRY_ERROR == mda_event)
        {
            pl_toc_retry_error = payload;

            toc_retry_error.session_handle          = session_handle;
            toc_retry_error.client_src_handle       = client_src_handle;
            toc_retry_error.total_available_assets  = pl_toc_retry_error->total_available_assets;

            msg_event = &toc_retry_error;
            msg_event_size = sizeof(MDM_PL_EV_TOC_RETRY_ERROR);

            MDM_LOG_INFO1(("TOC retry error... Total:%u",
                                            pl_toc_retry_error->total_available_assets));
        }
        else if(MDM_INT_EV_TOC_ACQUIRED == mda_event)
        {
            pl_toc_acquired = payload;

            /* fill the mda response */
            toc_acquired.session_handle         = session_handle;
            toc_acquired.client_src_handle      = client_src_handle;
            toc_acquired.total_available_assets = pl_toc_acquired->total_available_assets;

            msg_event = &toc_acquired;
            msg_event_size = sizeof(MDM_PL_EV_TOC_ACQUIRED);

            MDM_LOG_INFO1(("TOC Acquired... Total:%u", pl_toc_acquired->total_available_assets));
        }
        else if(MDM_INT_EV_TOC_ERROR == MDM_GET_EVENT(mda_event))
        {
            toc_error_payload = payload;

            toc_error = *toc_error_payload;

            msg_event = &toc_error;
            msg_event_size = sizeof(MDM_PL_EV_TOC_ERROR);

            MDM_LOG_INFO1(("TOC error"));
        }
        else if(MDM_INT_EV_TOC_FILE_ACQUIRED == mda_event)
        {
            toc_file_acq = payload;

            file_acq = *toc_file_acq;

            msg_event = &file_acq;
            msg_event_size = sizeof(MDM_PL_TOC_FILE_ACQUIRED);

            MDM_LOG_INFO1(("file acquired path:%s",file_acq.file_name));
        }
        else if(MDM_INT_EV_CLEAR_DATA_FOR_TOC_ERROR == MDM_GET_EVENT(mda_event))
        {
            toc_data_clear_payload = payload;
            toc_data_payload = *toc_data_clear_payload;

            msg_event = &toc_data_payload;
            msg_event_size = sizeof(MDM_PL_DATA_CLEAR_FOR_TOC_ERROR);
        }
        else if(MDM_INT_EV_FILE_DOWNLOAD_SUCCESS == MDM_GET_EVENT(mda_event))
        {
            pl_file_acquire_info = (MDM_PL_ASSET_DOWNLOAD_COMPLETE_INFO*)payload;

            file_acquire_info.session_handle = session_handle;
            file_acquire_info.client_src_handle = client_src_handle;
            file_acquire_info.data_ptr = pl_file_acquire_info->data_ptr;
            file_acquire_info.size = pl_file_acquire_info->size;

            msg_event = &file_acquire_info;
            msg_event_size = sizeof(MDM_PL_ASSET_DOWNLOAD_COMPLETE_INFO);
        }
        else if(MDM_INT_EV_FILE_DOWNLOAD_FAILED == MDM_GET_EVENT(mda_event))
        {
            MDM_LOG_INFO1(("Index file failure event 0x%X session_handle 0x%X",MDM_GET_EVENT(mda_event),session_handle));

            pl_file_dwld_failure = (MDM_PL_ASSET_DOWNLOAD_FAILURE_INFO*)payload;

            pl_downloaded_info.session_handle   = session_handle;
            pl_downloaded_info.size             = 0U;
            pl_downloaded_info.data_ptr         = NULL;
            pl_downloaded_info.response_handle  = pl_file_dwld_failure->handle;
            pl_downloaded_info.download_error_status = pl_file_dwld_failure->download_error_status;

            msg_event = &pl_downloaded_info;
            msg_event_size = sizeof(MDM_PL_FILE_DOWNLOAD_INFO);
        }


        else if(MDM_INT_EV_HTTP_HEADER_ACQUIRED == MDM_GET_EVENT(mda_event))
        {

            MDM_LOG_INFO1(("header event 0x%X session_handle 0x%X",MDM_GET_EVENT(mda_event),session_handle));
            header_resp_payload = (MDM_PL_HTTP_HEADER_ACQUIRED*)payload;

            header_resp_info.session_handle = session_handle;
            header_resp_info.client_src_handle = client_src_handle;
            header_resp_info.header_ptr = header_resp_payload->header_ptr;
            header_resp_info.header_size = header_resp_payload->header_size;

            msg_event = &header_resp_info;
            msg_event_size = sizeof(MDM_PL_HTTP_HEADER_ACQUIRED);

            /* Header acquired is required for http error codes and retry logic */
            if(MDM_CM_SESSION_TYPE_TOC == (MDM_CM_SESSION_TYPE) MDM_GET_SESSION_TYPE(session_handle))
            {
                toc_session_info = MDM_GET_TOC_INFO(session_handle);
                if(MDM_CM_SAME_SESSION_HANDLE(session_handle, toc_session_info->session_handle))
                {
                    toc_session_info->is_header_acquired = true;
                }
            }
        }
	else if(MDM_INT_EV_HEADER_DATA_ACQUIRED == MDM_GET_EVENT(mda_event))
        {
            MDM_LOG_INFO1(("header event 0x%X session_handle 0x%X",MDM_GET_EVENT(mda_event),session_handle));

            header_data_resp_payload = (MDM_PL_HTTP_HEADER_OBJECTS*)payload;

            header_data_resp_info.session_handle = session_handle;
            header_data_resp_info.client_src_handle = client_src_handle;
            header_data_resp_info.response_code = header_data_resp_payload->response_code;

            msg_event = &header_data_resp_info;
            msg_event_size = sizeof(MDM_PL_HTTP_HEADER_OBJECTS);
            mdm_status  = MDM_INT_STATUS_OK;
        }
        else if(MDM_INT_EV_CHUNK_RESPONSE == MDM_GET_EVENT(mda_event))
        {
            chunk_resp_payload = (MDM_PL_CHUNK_RESPONSE*)payload;

            chunk_resp_info.session_handle = session_handle;
            chunk_resp_info.client_src_handle = client_src_handle;
            chunk_resp_info.handle = chunk_resp_payload->handle;
            msg_event = &chunk_resp_info;
            msg_event_size = sizeof(MDM_PL_CHUNK_RESPONSE);
        }
        else if(MDM_INT_EV_CHUNK_ACQUIRED == MDM_GET_EVENT(mda_event))
        {
            chunk_acq_payload = (MDM_PL_CHUNK_ACQUIRED*)payload;

            chunk_acq_info.session_handle = session_handle;
            chunk_acq_info.client_src_handle = client_src_handle;
            chunk_acq_info.chunk_size = chunk_acq_payload->chunk_size;
            chunk_acq_info.chunk_start_address = chunk_acq_payload->chunk_start_address;
            chunk_acq_info.flag = chunk_acq_payload->flag;
            chunk_acq_info.chunk_unaligned_buffer = chunk_acq_payload->chunk_unaligned_buffer;
            if(MDM_CM_SESSION_TYPE_TOC == (MDM_CM_SESSION_TYPE)MDM_GET_SESSION_TYPE(session_handle))
            {
                toc_session_info->schema_cbk.update_index_acq_params_cbk(session_handle, &media_acq); /* session_handle is required for vod client as it can have two sessions at the same time */
                if ((uint32_t)MDM_CM_FILE_STATE_TOC_INPROGRESS == toc_session_info->file_state && true == media_acq)
                {
                    /* set the client type in message_event */
                    MDM_SET_CLIENT_TYPE(
                                message_event,
                                MDM_GET_CLIENT_TYPE(session_handle));
                    message_event = MDM_INT_EV_MEDIA_CHUNK_ACQUIRED;
                }
            }
            msg_event = &chunk_acq_info;
            msg_event_size = sizeof(MDM_PL_CHUNK_ACQUIRED);
        }
        else
        {
            MDM_LOG_ERROR(("Invalid msg from mda event:0x%x message_event:0x%x", mda_event, message_event));
            mdm_status  = MDM_INT_STATUS_NOT_OK;
        }

        if(MDM_INT_STATUS_OK == mdm_status)
        {
            /* Post event to Control task to handle the this event */
            MDM_PostEventToMDM(message_event, msg_event, msg_event_size);
        }
    }
    else
    {
        MDM_LOG_ERROR(("NULL buffer from mda or Session is not active Session handle: 0x%x", session_handle));
        mdm_status  = MDM_INT_STATUS_NOT_OK;
    }

    MDM_LOG_FN_EXIT(mdm_status);
    return (mdm_status);
}

/*****************************************************************************
 *  Function Name : MDM_CM_SetInitialConfig
 *****************************************************************************/
 /*!
 *  \brief          This api will be called only once to register all callback with
 *                  CM. Because all callback must be same for all filters.So no need
 *                  to register callback with CM every time for all filters. Instead,
 *                  they can call only once to register callback
 *
 *  \param[in]       session_handle - Used to identify the particular session
 *  \param[in]       filter_params  - set filter data with CM
 *  \param[in]       directroy_name - directory name of TOC & IMAGE

 *  \return         Returns the status of the request as MDM_INT_STATUS.
 *                  possible values are
 *                  MDM_INT_STATUS_OK - freed the strucuture successfully.
 *                  MDM_INT_STATUS_INVALID_PARAM - Invalid parameter.
 *
 *****************************************************************************/
 MDM_INT_STATUS MDM_CM_SetInitialConfig(
                                    MDM_CM_SESSION_HANDLE       session_handle,
                                    MDM_CM_FILTER_PARAM*        filter_params,
                                    uint8_t *                   directroy_name)
{
    MDM_INT_STATUS      mdm_status  = MDM_INT_STATUS_INVALID_PARAM;
    MDM_CM_TOC_INFO*    toc_session_info    = NULL;

    MDM_DECLARE_FUNCTION("MDM_CM_SetInitialConfig");
    MDM_LOG_FN_ENTRY();

    if(filter_params)
    {
        toc_session_info                    = MDM_GET_TOC_INFO(session_handle);
        toc_session_info->toc_param         = filter_params->toc_param_data;
        toc_session_info->bg_download_info  = filter_params->bg_download_info;
        toc_session_info->schema_cbk        = filter_params->schema_cbk;
        toc_session_info->state             = MDM_CM_INT_STATE_RUNNING;
        toc_session_info->directroy_name    = directroy_name;

        mdm_status  = MDM_INT_STATUS_OK;
    }
    else
    {
        MDM_LOG_ERROR(("Invalid param"));
    }

    MDM_LOG_FN_EXIT(mdm_status);
    return (mdm_status);
}

/*****************************************************************************
 *  Function Name : MDM_CM_BindValues
 *****************************************************************************/
 /*!
 *  \brief          This api will do binding with given query statement and bind value
 *                  to given db file handle
 *
 *  \param[in]       db_file_handle - db file handle. could be TOC
 *  \param[in]       bind_value     - image value like DOWNLOADED/REMOVED
 *  \param[in]       query_stmt     - The given value will be binded with this stmt.
 *
 *  \return         Returns the status of the request as MDM_INT_STATUS.
 *                  possible values are
 *                  MDM_INT_STATUS_OK - freed the strucuture successfully.
 *                  MDM_INT_STATUS_INVALID_PARAM - Invalid parameter.
 *
 *****************************************************************************/
static MDM_INT_STATUS MDM_CM_BindValues(
                                    MDM_DB_HANDLE *             db_file_handle,
                                    MDM_IMAGE_DOWNLOAD_STATUS   bind_value,
                                    uint16_t                    query_stmt )
{
    MDM_INT_STATUS  mdm_status  = MDM_INT_STATUS_INVALID_PARAM;
    MDM_DBE_BIND    binds;
    DBE_BIND_INFO   bind_info;

    MDM_DECLARE_FUNCTION("MDM_CM_BindValues");
    MDM_LOG_FN_ENTRY();

    if(NULL != db_file_handle)
    {
        binds.type          = MDM_BIND_TYPE_INTEGER;
        binds.value.integer = (uint32_t)bind_value;

        bind_info.num_binds = 1;
        bind_info.binds     = &binds;

        /* bind image status flag key */
        mdm_status = MDM_DBE_ExecBind(
                                db_file_handle,
                                &bind_info,
                                query_stmt);
    }
    else
    {
        MDM_LOG_ERROR(("Invalid db handle"));
    }

    MDM_LOG_FN_EXIT(mdm_status);
    return (mdm_status);
}

/*****************************************************************************
 *  Function Name : MDM_CM_BuildIndexFile
 *****************************************************************************/
 /*!
 *  \brief          Once we got a callback from MDA for files, this api will be called.
 *                  As CM does not aware of file schema, we will call client callback to
 *                  get each record. Each record will be compared with existing record and
 *                  if it is new record, then will add them into db
 *
 *  \param[in]      session_handle          - Used to identify the particular session
 *  \param[in]      file_name               - name of the XML/URL file path name
 *
 *  \return         Returns the status of the request as MDM_INT_STATUS.
 *                  possible values are
 *                  MDM_INT_STATUS_OK - Request executed successfully.
 *                  MDM_INT_STATUS_INVALID_PARAM - Invalid parameter.
 *                  MDM_INT_STATUS_NOT_OK - Unknown error occurred.
 *
 *****************************************************************************/
static MDM_INT_STATUS MDM_CM_BuildIndexFile(
                            MDM_CM_SESSION_HANDLE   session_handle,
                            uint8_t*                file_name)
{
    MDM_INT_STATUS              mdm_status  = MDM_INT_STATUS_OK;
    void*                       toc_data    = NULL;
    MDM_CM_TOC_INFO*            toc_session_info    = NULL;
    MDM_TOC_COLLECTION_DATA*    toc_collection_data  = NULL;
    MDM_ALARM_INFO*             alarm_handle    = NULL;
    MDM_TIMER_EVENTS            timer_events    = MDM_TIMER_EVENTS_UNDEF;
    static MDM_ALARM_PAYLOAD    alarm_payload;
    uint32_t                    num_data_retrieval = 0;
    uint32_t                    loop_indx;
    uint32_t                    file_length = 0;
    uint8_t*                    temp_file_name = NULL;
    uint8_t                     version_changed = false;
    bool                        alarm_set = false;
    bool                        is_toc_required = TRUE;
    MDM_CM_CLIENT_TYPE_STATUS   cm_file_status= {0};

    MDM_DECLARE_FUNCTION("MDM_CM_BuildIndexFile");
    MDM_LOG_FN_ENTRY();

    toc_session_info = MDM_GET_TOC_INFO(session_handle);

    if(MDM_CM_SAME_SESSION_HANDLE(session_handle, toc_session_info->session_handle))
    {   /* check whether CM is running state or not */
        if(MDM_CM_INT_STATE_RUNNING == toc_session_info->state)
        {
            cm_file_status.acquired_status= true;
            cm_file_status.data = NULL;
            cm_file_status.session_handle = session_handle;
            /* For the clients which require preprocessing on file acquistion before building index file */            
            toc_session_info->schema_cbk.client_notification_cbk(&cm_file_status, MDM_CM_NOTIFY_CLIENT_TYPE_FILE_COMPLETE);

            toc_session_info->schema_cbk.is_version_changed_cbk(file_name, &version_changed);

            /* dont mark as toc completed. because we may have some other region to collect */
            toc_collection_data = MDM_CM_GetIndexFileData(
                                            toc_session_info->toc_collection_data,
                                            MDM_COLLECTION_INPROGRESS);
           toc_session_info->schema_cbk.is_toc_building_required_cbk(&is_toc_required);
            if(FALSE == is_toc_required)
            {
                if(NULL != toc_collection_data)
                {
                    /* before going to update, CM would have marked all the records
                     * as removed. now, there is no change in version. so, reset all REMOVED
                     * status from toc for all records
                     */
                    mdm_status = toc_session_info->schema_cbk.mark_all_removed_cbk(
                                                                    toc_collection_data->client_data,
                                                                    MDM_CM_RESET_REMOVE);

                    /* mark current region status as completed */
                    toc_collection_data->collection_status = MDM_COLLECTION_COMPLETED;
                }
                alarm_set = TRUE; /* This variable is setting it to FALSE , so that it TOC building should not start*/
                MDM_CM_ImageCachingCompleted(session_handle);
            }
            else if( true == version_changed)
            {
                toc_session_info->schema_cbk.get_data_cbk(&num_data_retrieval,NULL,
                                    MDM_CM_CONTENT_TYPE_NUM_DATA_RETRIEVAL,MDM_INVALID_HANDLE);

                for (loop_indx = 0; loop_indx < num_data_retrieval; loop_indx++)
                {
                    MDM_LOG_INFO1(("adding record : %d", loop_indx));

                    toc_data = toc_session_info->schema_cbk.get_next_record_cbk( );



                    if (NULL == toc_data)
                    {
                        MDM_LOG_INFO1(("End of data"));
                        break;
                    }

                    mdm_status = MDM_CM_AddRecord( toc_session_info, toc_data);

                    if (MDM_INT_STATUS_OK != mdm_status)
                    {
                        MDM_LOG_WARN(("Check and add record Failed"));
                    }
                }

                if(toc_session_info->toc_param.set_alram_for_toc_creation && (NULL != toc_data))
                {
                    timer_events = MDM_TIMER_EVENTS_CHECK_FOR_INDEX_DATA_RETRIEVAL;

                    mdm_status = MDM_CTRL_AllocateMemory(
                                            sizeof(MDM_ALARM_INFO),
                                            (void**)&alarm_handle);

                    if(NULL != alarm_handle)
                    {
                        if (NULL != file_name)
                        {
                            file_length = strlen((char *)file_name);

                            mdm_status = MDM_CTRL_AllocateMemory(
                                            file_length+1,
                                            (void**)&temp_file_name);

                            strncpy((char *)temp_file_name,(const char*)file_name,file_length);
                        }

                        alarm_payload.client_type       = 0;
#ifdef ENABLE_LP64_SUPPORT
                        alarm_payload.client_user_tag   = (uintptr_t)alarm_handle;
#else
                        alarm_payload.client_user_tag   = (uint32_t)alarm_handle;
#endif /* ENABLE_LP64_SUPPORT */
                        alarm_handle->evt_msg           = (uint32_t)timer_events;
                        alarm_handle->session_handle    = session_handle;
                        alarm_handle->file_name         = NULL;

                        if (temp_file_name)
                        {
                            alarm_handle->file_name     = temp_file_name;
                        }

                       /* If it reaches max retries and still a failure, set the timer for update scenario timeout.*/
                        mdm_status = MDM_Alarmset(
                                            toc_session_info->toc_param.timeout_val,
#ifdef ENABLE_LP64_SUPPORT
                                            (uintptr_t)&alarm_payload,
#else
                                            (uint32_t)&alarm_payload,
#endif /* ENABLE_LP64_SUPPORT */
                                            &f_alarm_handle,
                                            (SYSTEMALARM_Callback)MDM_AlarmCallback);
                    }

                    if (MDM_INT_STATUS_OK != mdm_status)
                    {
                        MDM_LOG_FATAL(("Failed to Set alaram for update Mode "));
                    }
                    alarm_set = true;
                }

            }
            else if(toc_collection_data)
            {

                MDM_LOG_INFO1(("Reseting remove status in toc"));

                /* before going to update, CM would have marked all the records
                 * as removed. now, there is no change in version. so, reset all REMOVED
                 * status from toc for all records
                 */
                mdm_status = toc_session_info->schema_cbk.mark_all_removed_cbk(
                                                                toc_collection_data->client_data,
                                                                MDM_CM_RESET_REMOVE);
            }
            else
            {
                /* this print should not come */
                MDM_LOG_ERROR(("illegal operation"));
            }

            if(!alarm_set)
            {
                /* reset timer handle to invalid.Because, during ethernet removal CM will cancel the timer based
                 * f_alarm_handle value. if we did not reset, we might call cancel for some other component timer*/
                f_alarm_handle = SYSTEMALARM_HANDLE_ILLEGAL;

                if(toc_collection_data)
                {
                    /* mark current region status as completed */
                    toc_collection_data->collection_status = MDM_COLLECTION_COMPLETED;
                }
                mdm_status = MDM_CM_ProcessIndexFileDownload(session_handle);
            }
        }
        else
        {
            MDM_LOG_INFO1(("CM Suspended.toc building stopped"));
        }
    }
    else
    {
        MDM_LOG_ERROR(("Wrong session handle passed h1:0x%x h2:0x%x", session_handle, toc_session_info->session_handle));
        mdm_status  = MDM_INT_STATUS_NOT_OK;
    }

    MDM_LOG_FN_EXIT(mdm_status);
    return (mdm_status);
}

/*****************************************************************************
 *  Function Name : MDM_CM_AddRecord
 *****************************************************************************/
 /*!
 *  \brief          whenever CM got data from source(CMDC), it will call this api
 *                  to check, whether this data is new/existing. To get new/existing
 *                  record status, it will talk to CM client by registerd callback.
 *
 *        NEW RECORD        -> call the Client callback to insert a record into TOC
 *        DUPLICATE RECORD  -> delete an image forexisting record and mark existing
 *                                      record as DUPLICATE
 *        CONTENT_CHANGED   -> call the Client callback to update the record
 *        EXISTING RECORD   -> call the Client callback to get the file size. if file size
 *                             is not 0, then record status will be set as DOWNLOADED. Otherwise
 *                             NOT_DOWNLOADED
 *
 *  \param[in]       toc_session_info - reference will hold all the information about toc
 *  \param[in]       toc_data - record which CM got from source(CMDC)
 *  \param[in]       query_stmt     - The given value will be binded with this stmt.
 *
 *  \return         Returns the status of the request as MDM_INT_STATUS.
 *                  possible values are
 *                  MDM_INT_STATUS_OK - freed the strucuture successfully.
 *                  MDM_INT_STATUS_INVALID_PARAM - Invalid parameter.
 *
 *****************************************************************************/
static MDM_INT_STATUS  MDM_CM_AddRecord(
                                    MDM_CM_TOC_INFO*    toc_session_info,
                                    void*               toc_data)
{
    MDM_INT_STATUS              mdm_status        = MDM_INT_STATUS_INVALID_PARAM;
    uint8_t*                    hask_key          = 0U;
    uint32_t                    file_size         = 0U;
    MDM_CM_RECORD_STATUS        record_status     = MDM_CM_RECORD_STATUS_UNDEF;
    MDM_TOC_COLLECTION_DATA*    current_coll_data = NULL;

    MDM_DECLARE_FUNCTION("MDM_CM_AddRecord");
    MDM_LOG_FN_ENTRY();

    if( (NULL != toc_session_info) &&
        (NULL != toc_data) )
    {
        /* client will tell us, whether the recors is new or duplicate one */
        mdm_status = toc_session_info->schema_cbk.get_record_status_cbk(
                                                            toc_data,
                                                            &record_status,
                                                            MDM_CM_SESSION_TYPE_TOC);

        if( (MDM_INT_STATUS_OK !=  mdm_status) ||
            (MDM_CM_RECORD_STATUS_UNDEF == record_status))
        {
            MDM_LOG_ERROR(("Get record status failed"));
        }
        else if((uint32_t)record_status & (uint32_t)MDM_CM_RECORD_STATUS_NEW) /* new record */
        {
            if(NULL != (current_coll_data = MDM_CM_GetIndexFileData(
                                                toc_session_info->toc_collection_data,
                                                MDM_COLLECTION_INPROGRESS)))
            {
                /* user responsible to add a record into TOC with
                 * image_status = NOT_DOWNLOADED and image size = 0 */
                mdm_status = toc_session_info->schema_cbk.add_record_cbk(
                                                                toc_data,
                                                                current_coll_data->client_data);
            }
            else
            {
                MDM_LOG_ERROR(("No inprogress toc data"));
            }
        }
        else if ((uint32_t)record_status & (uint32_t)MDM_CM_RECORD_STATUS_DUPLICATE)
        {
            hask_key = toc_session_info->schema_cbk.hash_cbk(toc_data, MDM_CM_SESSION_TYPE_TOC);

            /* mark existing record as duplicate */
            mdm_status = toc_session_info->schema_cbk.mark_toc_record_cbk(
                                                                    toc_data,
                                                                    0U,
                                                                    MDM_IMAGE_STATUS_DUPLICATE,
                                                                    MDM_CM_SESSION_TYPE_TOC);

            /* remove the existing image if it is there */
            if(MDM_INT_STATUS_OK !=  MDM_CM_RemoveFile(
                                                hask_key,
                                                toc_session_info->bg_download_info.storage_type,
                                                toc_session_info->directroy_name))
            {
                MDM_LOG_ERROR(("image remove failed in duplicate case"));
                mdm_status = MDM_INT_STATUS_NOT_OK;
            }
            else
            {

                file_size = toc_session_info->schema_cbk.get_file_size_cbk(toc_data,MDM_CM_SESSION_TYPE_TOC);
                mdm_status =  MDM_SE_HandleQuota(toc_session_info->bg_download_info.storage_type,
                                                          file_size,
                                                          &toc_session_info->toc_param.quota_size,
                                                          MDM_SE_QUOTA_VAL_ADD);

                MDM_LOG_INFO1(("quota vailable :%d file size:%d",
                                                toc_session_info->toc_param.quota_size,file_size));
            }
        }
        else if((uint32_t)record_status & (uint32_t)MDM_CM_RECORD_STATUS_UPDATE)
        {
            MDM_LOG_INFO1(("Record content changed"));

            hask_key = toc_session_info->schema_cbk.hash_cbk(toc_data, MDM_CM_SESSION_TYPE_TOC);

            /* call the client callback to update the corresponding info with new info */
            mdm_status = toc_session_info->schema_cbk.update_record_cbk(
                                                                toc_data,
                                                                MDM_CM_SESSION_TYPE_TOC);

            /* remove the existing image if it is there */
             if(MDM_INT_STATUS_OK !=  MDM_CM_RemoveFile(
                                                hask_key,
                                                toc_session_info->bg_download_info.storage_type,
                                                toc_session_info->directroy_name))
             {
                 MDM_LOG_ERROR(("image remove failed in url change case"));
                 mdm_status = MDM_INT_STATUS_NOT_OK;
             }
             else
             {

                mdm_status =  MDM_SE_HandleQuota(toc_session_info->bg_download_info.storage_type,
                                                                    file_size,
                                                                    &toc_session_info->toc_param.quota_size,
                                                                    MDM_SE_QUOTA_VAL_ADD);

                MDM_LOG_INFO1(("quota vailable :%d file size:%d",  toc_session_info->toc_param.quota_size,file_size));

             }
        }
        else
        {
            /* existing record . so get the file size and reset the status from REMOVED */
            file_size = toc_session_info->schema_cbk.get_file_size_cbk(toc_data,MDM_CM_SESSION_TYPE_TOC);

            if(file_size)
            {
                mdm_status = toc_session_info->schema_cbk.mark_toc_record_cbk(
                                                                    toc_data,
                                                                    file_size,
                                                                    MDM_IMAGE_STATUS_DOWNLOADED,
                                                                    MDM_CM_SESSION_TYPE_TOC);
            }
            else
            {
                mdm_status = toc_session_info->schema_cbk.mark_toc_record_cbk(
                                                                        toc_data,
                                                                        0U,
                                                                        MDM_IMAGE_STATUS_NOT_DOWNLOADED,
                                                                        MDM_CM_SESSION_TYPE_TOC);
            }
        }
    }

    MDM_LOG_FN_EXIT(mdm_status);
    return (mdm_status);
}

/*****************************************************************************
 *  Function Name : MDM_CM_DestroyOnDemandData
 *****************************************************************************/
 /*!
 *  \brief          This api will be called to destroy OnDemand related things.
 *                  During OnDemand api call, OnDemand session will be created and
 *                  memory will be allocated for locaters and images. Those memory
 *                  will be freed and OnDemand session will be destroy.
 *
 *  \param[in]       ondemand_data - reference will hold data to be freed.inside this
 *                                   reference data_ptr will be there. If it is NULL, then
 *                                   we have to free all the memory which are related to this
 *                                   session handle. Otherwis, we have to free only given memory
 *
 *  \return         Returns the status of the request as MDM_INT_STATUS.
 *                  possible values are
 *                  MDM_INT_STATUS_OK - freed the strucuture successfully.
 *                  MDM_INT_STATUS_INVALID_PARAM - Invalid parameter.
 *
 *****************************************************************************/
MDM_INT_STATUS MDM_CM_DestroyOnDemandData(
                            MDM_PL_DESTROY_ONDEMAND *ondemand_data)
{
    MDM_INT_STATUS          mdm_status = MDM_INT_STATUS_NOT_OK;
    MDM_CM_FG_SESSION_INFO* fg_session_info = NULL;
    uint32_t                indx_loop;
    uint8_t *               data_ptr = NULL;
    MDM_REQUEST_ASSET_INFO  *req_info;
    uint8_t**               unaligned_ptr = NULL;
    MDM_CM_CONTENT_TYPE_UNALIGN_INFO unaligned_data;

    MDM_DECLARE_FUNCTION("MDM_CM_DestroyOnDemandData");
    MDM_LOG_FN_ENTRY();

    do
    {
        fg_session_info = f_cm_fg_session_info + MDM_GET_SESSION_NO(ondemand_data->session_handle);

        if(!MDM_CM_SAME_SESSION_HANDLE(ondemand_data->session_handle, fg_session_info->session_handle))
        {
            MDM_LOG_ERROR(("Wrong session handle passed h1:0x%x h2:0x%x",
                                ondemand_data->session_handle, fg_session_info->session_handle));
            break;
        }

        req_info = &fg_session_info->req_asset_info;
        data_ptr = ondemand_data->data_ptr;

        for(indx_loop = 0; indx_loop < req_info->num_locator; indx_loop++ )
        {
            if(NULL == req_info->data_payload)
            {
                MDM_LOG_INFO1(("MDM datapayload is NULL "));
                req_info->num_deleted_locator = req_info->num_locator;
                break;
            }
            if(NULL != data_ptr)
            {
                if (req_info->data_payload[indx_loop].data == data_ptr)
                {
                    req_info->data_payload[indx_loop].data = NULL;
                    req_info->num_deleted_locator++;
                    break;
                }
            }
            else
            {
                if (NULL == req_info->data_payload[indx_loop].data)
                {
                    MDM_LOG_ERROR(("MDM releasing request memory data_ptr NULL "));
                    req_info->num_deleted_locator++;
                    continue;
                }
                req_info->data_payload[indx_loop].data = NULL;
                req_info->num_deleted_locator++;
            }
        }

        if (req_info->num_deleted_locator == req_info->num_locator)
        {
            if (NULL != req_info->data_payload)
            {
                mdm_status = MDM_CTRL_FreeMemory(req_info->data_payload);

                if(MDM_INT_STATUS_OK != mdm_status)
                {
                    MDM_LOG_ERROR(("MDM releasing requestmemory data_payload"
                            " failed status:0x%X",mdm_status));
                }
            }
            req_info->data_payload = NULL;

            if (NULL != req_info->locator_details)
            {
                for (indx_loop = 0;indx_loop < req_info->num_locator; indx_loop++)
                {
                    unaligned_data.req_index = indx_loop;
                    unaligned_data.req_info = req_info;
                    fg_session_info->get_data_cbk(&unaligned_ptr,&unaligned_data,MDM_CM_CONTENT_TYPE_UNALIGNED_DATA,MDM_INVALID_HANDLE);
                    MDM_LOG_ERROR(("unaligned_ptr:0x%X",unaligned_ptr));

                    if (NULL != unaligned_ptr)
                    {
                        mdm_status = MDM_CTRL_FreeMemory((void*)unaligned_ptr);
                        if(MDM_INT_STATUS_OK != mdm_status)
                        {
                            MDM_LOG_ERROR(("releasing unaligned_data failed status:0x%X",mdm_status));
                        }
                        unaligned_ptr = NULL;
                    }
                }

                /* free the locator details memory which we allocated continiously for MDM_IP_SERVICE_REF */
                mdm_status = MDM_CTRL_FreeMemory((void*)req_info->locator_details[0]);
                if(MDM_INT_STATUS_OK != mdm_status)
                {
                    MDM_LOG_ERROR(("releasing locator_details failed status:0x%X",mdm_status));
                }

                mdm_status = MDM_CTRL_FreeMemory(req_info->locator_details);

                if(MDM_INT_STATUS_OK != mdm_status)
                {
                    MDM_LOG_ERROR(("MDM releasing request locator memory failed status:0x%X",mdm_status));
                }
            }

            req_info->locator_details = NULL;

            mdm_status = MDM_CM_DestroySession(ondemand_data->session_handle);

            if(MDM_INT_STATUS_OK != mdm_status)
            {
                MDM_LOG_ERROR(("FG Destroy Session failed status:0x%X",mdm_status));
            }
        }
    }while(false);

    MDM_LOG_FN_EXIT(mdm_status);
    return (mdm_status);
}

/*****************************************************************************
 *  Function Name : MDM_CM_GetSourceStatus
 *****************************************************************************/
 /*!
 *  \brief          This api will be called by MDA whenever source goes UP/DOWN.
 *                  User can disconnect/connect ethernet. that time this api will
 *                  be called and msg will be posted. Based on that, client
 *                  will say SOURCE ACTIVE/INACTIVE to CM
 *
 *  \param[in]      source_type - what kind of source like HTTP/MHC
 *
 *  \param[in]      source_status - source_status
 *
 *  \return         NONE
 *****************************************************************************/
void MDM_CM_GetSourceStatus(
                API_MDM_RETRIEVAL_SOURCE    source_type,
                MDM_INT_SOURCE_STATUS       source_status)
{
    uint32_t            msg_event = MDM_INT_EV_SOURCE_ACTIVE_STATUS;
    MDM_PL_SOURCE_STATUS pl_source_status = {0};
    static MDM_INT_SOURCE_STATUS prev_http_source_status = MDM_INT_SOURCE_STATUS_INACTIVE;

    MDM_DECLARE_FUNCTION("MDM_CM_GetSourceStatus");
    MDM_LOG_FN_ENTRY();

    MDM_LOG_INFO1(("source_type %d, source_status %d, prev_http_source_status %d", \
                        source_type, source_status, prev_http_source_status));

    if((source_type == API_MDM_RETRIEVAL_SOURCE_HTTP) && (prev_http_source_status != source_status))
    {
        prev_http_source_status = source_status;
        pl_source_status.source_status  = (MDM_SOURCE_STORAGE_STATUS)source_status;

        MDM_SET_PRIORITY(msg_event, MDM_EVENT_PRIORITY_TYPE_HIGH);

        /* Post event to Control task to handle the this event */
        MDM_PostEventToMDM(
                    msg_event,
                    &pl_source_status,
                    sizeof(MDM_PL_SOURCE_STATUS));
    }
    else
    {
        MDM_LOG_WARN(("Invalid msg posted from mda source_type:%u", source_type));
    }
}

/*****************************************************************************
 *  Function Name : MDM_CM_UpdateLastActivityTime
 *****************************************************************************/
 /*!
 *  \brief          This api will be called for each activity of CM.
 *                  This will update the last activity time of corresponding session.
 *                  becuse MDM_CM_ActionRescueTimerHandling ( ) will monitor the last_activity_time
 *                  of each session and post a message to client with delta time.
 *
 *  \param[in]      session_handle - session handle of particular session
 *
 *  \return         Returns the status of the request as MDM_INT_STATUS.
 *                  possible values are
 *                  MDM_INT_STATUS_OK - freed the strucuture successfully.
 *                  MDM_INT_STATUS_NOT_OK - failed to update last activity time.
 *****************************************************************************/
static MDM_INT_STATUS MDM_CM_UpdateLastActivityTime(
                                            uint32_t session_handle)
{
    MDM_CM_TOC_INFO *   toc_session_info;
    MDM_INT_STATUS      mdm_status = MDM_INT_STATUS_NOT_OK;

    MDM_DECLARE_FUNCTION("MDM_CM_UpdateLastActivityTime");
    MDM_LOG_FN_ENTRY();

    if( (MDM_CM_INVALID_SESSION_HANDLE != session_handle) &&
        (0U != session_handle))
    {
        toc_session_info = MDM_GET_TOC_INFO(session_handle);

        if(MDM_CM_SAME_SESSION_HANDLE(session_handle, toc_session_info->session_handle))
        {
            /* update the last activity time */
            toc_session_info->last_activity_time = (OSTimeGet( )/ NUMBER_OF_OS_TICKS_PER_SECOND);
            mdm_status = MDM_INT_STATUS_OK;
        }
        else
        {
            MDM_LOG_ERROR(("Wrong session handle passed h1:0x%x h2:0x%x", session_handle, toc_session_info->session_handle));
        }
    }
    else
    {
        MDM_LOG_ERROR(("Invalid session handle passed h1:0x%x", session_handle));
    }

    MDM_LOG_FN_EXIT(mdm_status);
    return (mdm_status);
}

/*****************************************************************************
 *  Function Name : MDM_CM_ActionRescueTimerHandling
 *****************************************************************************/
 /*!
 *  \brief          This api will calculate the idle time out of each session and
 *                  it gives the idle time to the client by registered callback.
 *                  This api will be called periodically ( each 1min) and calculate the
 *                  IDLE time and it will be given to client.
 *
 *  \return         Returns the status of the request as MDM_INT_STATUS.
 *                  possible values are
 *                  MDM_INT_STATUS_OK - freed the strucuture successfully.
 *                  MDM_INT_STATUS_NOT_OK - failed to update last activity time.
 *****************************************************************************/
static MDM_INT_STATUS MDM_CM_ActionRescueTimerHandling(void)
{

    MDM_INT_STATUS      mdm_status  = MDM_INT_STATUS_OK;
    MDM_CM_TOC_INFO *   toc_session_info    = NULL;
    uint32_t            session_no;
    ULONG               current_time = 0;
    ULONG               no_activity_time = 0;

    MDM_DECLARE_FUNCTION("MDM_CM_ActionRescueTimerHandling");
    MDM_LOG_FN_ENTRY();

    for(session_no = 0U; session_no < f_max_toc_session_count; ++session_no)
    {
        if(MDM_CM_SLOT_USED == f_cm_toc_session_info[session_no].availability)
        {
            toc_session_info = f_cm_toc_session_info + session_no;

            /* get the current time in seconds */
            current_time =  (OSTimeGet( )/ NUMBER_OF_OS_TICKS_PER_SECOND);

            /* find the idle time for the particular session */
            no_activity_time = current_time - toc_session_info->last_activity_time;

            /* give idle time to the corresponding client if they really wants to know */
            if(toc_session_info->schema_cbk.client_notification_cbk != NULL )
            {
            
                toc_session_info->schema_cbk.client_notification_cbk(
                                                &no_activity_time,
                                                MDM_CM_NOTIFY_CLIENT_TYPE_RESCUE_TIMER);

                MDM_LOG_INFO1(("session:0x%X last_activity_time:%lu sec current_time:%lu sec difference:%lu sec",
                                                                f_cm_toc_session_info[session_no].session_handle,
                                                                toc_session_info->last_activity_time,
                                                                current_time,
                                                                no_activity_time));
            }
            else
            {
                MDM_LOG_WARN(("client did not register callback for Rescue Timer hdl:0X%X", toc_session_info->session_handle));
            }
        }
    }

    MDM_LOG_FN_EXIT(mdm_status);
    return (mdm_status);
}

/* RMD api <START> */
/*****************************************************************************
 *  Function Name : MDM_CM_CloseDownload
 *****************************************************************************/
/*!
 * \brief           Used to clear the response for TOC session
 *
 *  \param[in]      session_handle  - Used to identify the particular session
 *  \param[in]      client_src_handle  - Used to identify the source handle
 *
 *  \return         Returns the status of the request as MDM_INT_STATUS.
 *                  possible values are
 *                  MDM_INT_STATUS_OK - Request executed successfully.
 *                  MDM_INT_STATUS_INVALID_PARAM - Invalid parameter.
 *                  MDM_INT_STATUS_NOT_OK - Unknown error occurred.
 *****************************************************************************/
#ifdef ENABLE_LP64_SUPPORT
MDM_INT_STATUS MDM_CM_CloseDownload(
                                    uint32_t session_handle,
                                    uintptr_t client_src_handle)
#else
MDM_INT_STATUS MDM_CM_CloseDownload(
                                    uint32_t session_handle,
                                    uint32_t client_src_handle)
#endif /* ENABLE_LP64_SUPPORT */
{
    MDM_INT_STATUS     mdm_status  = MDM_INT_STATUS_NOT_OK;
    MDM_CM_TOC_INFO*   toc_session_info;

    MDM_DECLARE_FUNCTION("MDM_CM_CloseDownload");
    MDM_LOG_FN_ENTRY();

    toc_session_info = f_cm_toc_session_info + MDM_GET_SESSION_NO(session_handle);

    if(!MDM_CM_SAME_SESSION_HANDLE(toc_session_info->session_handle, session_handle))
    {
        MDM_LOG_ERROR(("Wrong session handle passed h1:0x%x h2:0x%x",
                            toc_session_info->session_handle, session_handle));
    }
    else
    {
        mdm_status = MDM_MDA_CloseDownload(
                                        session_handle,
                                        toc_session_info->toc_param.retrieval_type,
                                        client_src_handle);
    }

    MDM_LOG_FN_EXIT(mdm_status);
    return (mdm_status);
}

/*****************************************************************************
 *  Function Name : MDM_CM_SetCacheConfigurationForMetadata
 *****************************************************************************/
/*!
 * \brief           Used to set configuration for Metadata Acquisition
 *
 * \param[in]       session_handle  - Used to identify the particular session
 *
 * \param[in]       filter_params   - which has all filter params to download toc /images
 *
 *  \return         Returns the status of the request as MDM_INT_STATUS.
 *                  possible values are
 *                  MDM_INT_STATUS_OK - Request executed successfully.
 *                  MDM_INT_STATUS_INVALID_PARAM - Invalid parameter.
 *                  MDM_INT_STATUS_NOT_OK - Unknown error occurred.
 *****************************************************************************/
MDM_INT_STATUS MDM_CM_SetCacheConfigurationForMetadata(
                                                uint32_t    session_handle,
                                                void*       data_params)
{
    MDM_INT_STATUS              mdm_status  = MDM_INT_STATUS_OK;
    MDM_CM_SESSION_TYPE         session_type;
    MDM_METADATA_INFO*          metadata_session= NULL;
    MDM_METADATA_INFO*          metadata_user_data = NULL;

    MDM_DECLARE_FUNCTION("MDM_CM_SetCacheConfigurationForMetadata");
    MDM_LOG_FN_ENTRY();

    MDM_LOG_PARAMS(("Session_hdl:0x%X data_params:0x%X",
                                    session_handle, data_params));

    session_type = (MDM_CM_SESSION_TYPE)MDM_GET_SESSION_TYPE(session_handle);

    if(NULL == data_params)
    {
        MDM_LOG_INFO1(("invalid input param"));
    }
    else if(MDM_CM_SESSION_TYPE_METADATA == session_type)
    {
        metadata_session = f_cm_metadata_info + MDM_GET_SESSION_NO(session_handle);

        metadata_user_data = (MDM_METADATA_INFO *)data_params;

        MDM_LOG_INFO1(("metadata_user_data 0x%X", metadata_user_data));

        memcpy(metadata_session, metadata_user_data, sizeof(MDM_METADATA_INFO));
        metadata_session->availability    = MDM_CM_SLOT_USED;
        metadata_session->session_handle = session_handle;
    }
    else
    {
        MDM_LOG_ERROR(("Invalid session type:%u session Handle:0x0X", session_type, session_handle));
        mdm_status  = MDM_INT_STATUS_INVALID_PARAM;
    }

    MDM_LOG_FN_EXIT(mdm_status);
    return (mdm_status);
}

/*****************************************************************************
 *  Function Name : MDM_CM_RequestMetadata
 *****************************************************************************/
 /*!
 *  \brief          Used to initiate metadata request for a particular session handle
 *
 *  \param[in]      session_handle  - Used to identify the particular session
 *
 *  \return         Returns the status of the request as MDM_INT_STATUS.
 *                  possible values are
 *                  MDM_INT_STATUS_OK - Request executed successfully.
 *                  MDM_INT_STATUS_INVALID_PARAM - Invalid parameter.
 *                  MDM_INT_STATUS_NOT_OK - Unknown error occurred.
 *
 *****************************************************************************/
MDM_INT_STATUS MDM_CM_RequestMetadata(
                            uint32_t session_handle)
{
    MDM_INT_STATUS      mdm_status = MDM_INT_STATUS_INVALID_PARAM;
     MDM_METADATA_INFO*  metadata_info;

    MDM_DECLARE_FUNCTION("MDM_CM_RequestMetadata");
    MDM_LOG_FN_ENTRY();

    MDM_LOG_INFO1(("Session handle:0x%x", session_handle));

    metadata_info = f_cm_metadata_info + MDM_GET_SESSION_NO(session_handle);

    if((metadata_info->source_status_callback != NULL) &&
        (MDM_INT_SOURCE_STATUS_INACTIVE == f_mdm_cm_source_status))
    {
        mdm_status = MDM_INT_STATUS_SOURCE_INACTIVE;
    }
    else
    {
        mdm_status = MDM_MDA_RequestAssetInfo(
                            session_handle,
                            metadata_info->metadata_retrieval_source,
                            metadata_info->retrieval_mode,
                        (MDM_CM_METADATA_CALLBACK)MDM_CM_MetadataCallback,
                            metadata_info->metadata_info);
        if(MDM_INT_STATUS_OK != mdm_status)
        {
            MDM_LOG_ERROR(("Failed to request for metadata"));
        }
    }

    MDM_LOG_FN_EXIT(mdm_status);
    return (mdm_status);
}

/*****************************************************************************
 *  Function Name : MDM_CM_RetrieveAssetObjectCount
 *****************************************************************************/
 /*!
 *  \brief          Used to retrieve number of objects for the metadata
 *
 *  \param[in]      session_handle      - Used to identify the particular session
 *  \param[in]      client_src_handle   - Used to identify the source handle
 *  \param[in]      object_in_params    - pinput parameters secific for the metadata
 *                                        for which the object info is requested for
 *  \param[out]     num_of_objects      - Number of objects for the specific metadata
 *
 *  \return         Returns the status of the request as MDM_INT_STATUS.
 *                  possible values are
 *                  MDM_INT_STATUS_OK - Request executed successfully.
 *                  MDM_INT_STATUS_INVALID_PARAM - Invalid parameter.
 *                  MDM_INT_STATUS_NOT_OK - Unknown error occurred.
 *
 *****************************************************************************/
#ifdef ENABLE_LP64_SUPPORT
MDM_INT_STATUS MDM_CM_RetrieveAssetObjectCount(
                                            uint32_t    session_handle,
                                            uintptr_t    client_src_handle,
                                            void*       object_in_params,
                                            uint32_t*   num_of_objects)
#else
MDM_INT_STATUS MDM_CM_RetrieveAssetObjectCount(
                                            uint32_t    session_handle,
                                            uint32_t    client_src_handle,
                                            void*       object_in_params,
                                            uint32_t*   num_of_objects)
#endif /* ENABLE_LP64_SUPPORT */
{
    MDM_INT_STATUS          mdm_status = MDM_INT_STATUS_INVALID_PARAM;
    MDM_METADATA_INFO*      metadata_info;

    MDM_DECLARE_FUNCTION("MDM_CM_RetrieveAssetObjectCount");
    MDM_LOG_FN_ENTRY();

    MDM_LOG_INFO1(("Session handle:0x%x", session_handle));

    metadata_info = f_cm_metadata_info + MDM_GET_SESSION_NO(session_handle);

    mdm_status = MDM_MDA_RetrieveAssetObjectCount(
                                    session_handle,
                                    metadata_info->metadata_retrieval_source,
                                    client_src_handle,
                                    object_in_params,
                                    num_of_objects);
    if(MDM_INT_STATUS_OK != mdm_status)
    {
        MDM_LOG_ERROR(("Failed to retrieve for metadata count"));
    }

    MDM_LOG_FN_EXIT(mdm_status);
    return (mdm_status);
}

/*****************************************************************************
 *  Function Name : MDM_CM_RetrieveAssetObjectHandles
 *****************************************************************************/
 /*!
 *  \brief          Used to retrieve the handles for the metadata objects
 *
 *  \param[in]      session_handle      - Used to identify the particular session
 *  \param[in]      client_src_handle   - Used to identify the source handle
 *  \param[in]      object_handle_in_params  - input parameters secific for the metadata
 *                                        for which the object  handle info is requested for
 *  \param[in/out]  num_of_handles_requested - Number of objects handles for the specific metadata
 *  \param[out]     p_metadata_sub_handle    - handles
 *
 *  \return         Returns the status of the request as MDM_INT_STATUS.
 *                  possible values are
 *                  MDM_INT_STATUS_OK - Request executed successfully.
 *                  MDM_INT_STATUS_INVALID_PARAM - Invalid parameter.
 *                  MDM_INT_STATUS_NOT_OK - Unknown error occurred.
 *
 *****************************************************************************/
#ifdef ENABLE_LP64_SUPPORT
MDM_INT_STATUS MDM_CM_RetrieveAssetObjectHandles(
                                            uint32_t    session_handle,
                                            uintptr_t                client_src_handle,
                                            void*                   object_handle_in_params,
                                            uint32_t*               num_of_handles_requested,
                                            API_MDM_Object_Handle*  p_metadata_sub_handle)
#else
MDM_INT_STATUS MDM_CM_RetrieveAssetObjectHandles(
                                            uint32_t                session_handle,
                                            uint32_t                client_src_handle,
                                            void*                   object_handle_in_params,
                                            uint32_t*               num_of_handles_requested,
                                            API_MDM_Object_Handle*  p_metadata_sub_handle)
#endif /* ENABLE_LP64_SUPPORT */
{
    MDM_INT_STATUS      mdm_status = MDM_INT_STATUS_INVALID_PARAM;
    MDM_METADATA_INFO*  metadata_info;

    MDM_DECLARE_FUNCTION("MDM_CM_RetrieveAssetObjectHandles");
    MDM_LOG_FN_ENTRY();

    MDM_LOG_INFO1(("Session handle:0x%x", session_handle));

    metadata_info = f_cm_metadata_info + MDM_GET_SESSION_NO(session_handle);

    mdm_status = MDM_MDA_RetrieveAssetObjectHandles(
                                        session_handle,
                                        metadata_info->metadata_retrieval_source,
                                        client_src_handle,
                                        object_handle_in_params,
                                        num_of_handles_requested,
                                        p_metadata_sub_handle);

    if(MDM_INT_STATUS_OK != mdm_status)
    {
        MDM_LOG_ERROR(("Failed to retrieve for metadata count"));
    }

    MDM_LOG_FN_EXIT(mdm_status);
    return (mdm_status);
}

/*****************************************************************************
 *  Function Name : MDM_CM_RetrieveMetadata
 *****************************************************************************/
 /*!
 *  \brief          Used to retrieve the handles for the metadata objects
 *
 *  \param[in]      session_handle      - Used to identify the particular session
 *  \param[in]      client_src_handle   - Used to identify the source handle
 *  \param[in]      num_of_metadata_properties  - Number of metadata properties
 *  \param[in]      retrieval_in_params - input params for retrieving the metadata
 *  \param[out]     retrieval_out_params    - metadata info for the requested property
 *
 *  \return         Returns the status of the request as MDM_INT_STATUS.
 *                  possible values are
 *                  MDM_INT_STATUS_OK - Request executed successfully.
 *                  MDM_INT_STATUS_INVALID_PARAM - Invalid parameter.
 *                  MDM_INT_STATUS_NOT_OK - Unknown error occurred.
 *
 *****************************************************************************/
#ifdef ENABLE_LP64_SUPPORT
MDM_INT_STATUS MDM_CM_RetrieveMetadata(
                                        uint32_t    session_handle,
                                        uintptr_t    client_src_handle,
                                        uint32_t*   num_of_metadata_properties,
                                        void*       retrieval_in_params,
                                        void*       retrieval_out_params)
#else
MDM_INT_STATUS MDM_CM_RetrieveMetadata(
                                        uint32_t    session_handle,
                                        uint32_t    client_src_handle,
                                        uint32_t*   num_of_metadata_properties,
                                        void*       retrieval_in_params,
                                        void*       retrieval_out_params)
#endif /* ENABLE_LP64_SUPPORT */
{
    MDM_INT_STATUS      mdm_status = MDM_INT_STATUS_INVALID_PARAM;
    MDM_METADATA_INFO*  metadata_info;

    MDM_DECLARE_FUNCTION("MDM_CM_RetrieveMetadata");
    MDM_LOG_FN_ENTRY();

    MDM_LOG_INFO1(("Session handle:0x%x", session_handle));

    metadata_info = f_cm_metadata_info + MDM_GET_SESSION_NO(session_handle);

    mdm_status = MDM_MDA_RetrieveAssetInfo(
                                session_handle,
                                metadata_info->metadata_retrieval_source,
                                client_src_handle,
                                num_of_metadata_properties,
                                retrieval_in_params,
                                retrieval_out_params);
    if(MDM_INT_STATUS_OK != mdm_status)
    {
        MDM_LOG_ERROR(("Failed to retrieve for metadata count"));
    }

    MDM_LOG_FN_EXIT(mdm_status);
    return (mdm_status);
}

/*****************************************************************************
 *  Function Name : MDM_CM_RetrieveMetadataByName
 *****************************************************************************/
 /*!
 *  \brief            This function is used to retrieve metadata property by name
 *
 *  \param[in]      session_handle  - Used to identify the particular session
 *
 *  \return         Returns the status of the request as MDM_INT_STATUS.
 *                  possible values are
 *                  MDM_INT_STATUS_OK - Request executed successfully.
 *                  MDM_INT_STATUS_INVALID_PARAM - Invalid parameter.
 *                  MDM_INT_STATUS_NOT_OK - Unknown error occurred.
 *
 *****************************************************************************/
#ifdef ENABLE_LP64_SUPPORT
MDM_INT_STATUS MDM_CM_RetrieveMetadataByName(
                                        uint32_t    session_handle,
                                        uintptr_t    client_src_handle,
                                        void*       name_medata_param)
#else
MDM_INT_STATUS MDM_CM_RetrieveMetadataByName(
                                        uint32_t    session_handle,
                                        uint32_t    client_src_handle,
                                        void*       name_medata_param)
#endif /* ENABLE_LP64_SUPPORT */
{
    MDM_INT_STATUS          mdm_status = MDM_INT_STATUS_INVALID_PARAM;
    MDM_METADATA_INFO*      metadata_info;

    MDM_DECLARE_FUNCTION("MDM_CM_RetrieveMetadataByName");
    MDM_LOG_FN_ENTRY();

    MDM_LOG_INFO1(("Session handle:0x%x", session_handle));

    metadata_info = f_cm_metadata_info + MDM_GET_SESSION_NO(session_handle);

    mdm_status = MDM_MDA_RetrieveMetadataByName(
                                session_handle,
                                metadata_info->metadata_retrieval_source,
                                client_src_handle,
                                name_medata_param);
    if(MDM_INT_STATUS_OK != mdm_status)
    {
        MDM_LOG_ERROR(("Failed to retrieve for metadata count"));
    }

    MDM_LOG_FN_EXIT(mdm_status);
    return (mdm_status);
}

/*****************************************************************************
 *  Function Name : MDM_CM_DestroyMetadataSet
 *****************************************************************************/
 /*!
 *  \brief            Based on the source Destroy the Metadata Handle.
 *
 *  \param[in]        metadata_handle        - Metadata Handle to be Destroyed
 *  \param[in]        mdm_ret_src      - Source details for the data retrieval
 *
 *  \return         Returns the status of the request as MDM_INT_STATUS.
 *                  possible values are
 *                  MDM_INT_STATUS_OK - Request executed successfully.
 *                  MDM_INT_STATUS_INVALID_PARAM - Invalid parameter.
 *                  MDM_INT_STATUS_NOT_OK - Unknown error occurred.
 *
 *****************************************************************************/
MDM_INT_STATUS MDM_CM_DestroyMetadataSet(
        API_MDM_MetadataSet_Handle              metadata_handle,
        API_MDM_RETRIEVAL_SOURCE                mdm_ret_src)
{
    MDM_INT_STATUS      mdm_status = MDM_INT_STATUS_INVALID_PARAM;

    MDM_DECLARE_FUNCTION("MDM_CM_DestroyMetadataSet");
    MDM_LOG_FN_ENTRY();

    mdm_status = MDM_MDA_DestroyMetadataSet(
                                metadata_handle,
                                mdm_ret_src);
    if(MDM_INT_STATUS_OK != mdm_status)
    {
        MDM_LOG_ERROR(("Failed to retrieve for metadata count"));
    }

    MDM_LOG_FN_EXIT(mdm_status);
    return (mdm_status);
}

/*****************************************************************************
 *  Function Name : MDM_CM_ClearMetadata
 *****************************************************************************/
 /*!
 *  \brief          Used to clear the response from the source for the appropriate handle
 *
 *  \param[in]      session_handle      - Used to identify the particular session
 *  \param[in]      client_src_handle   - Used to identify the source handle
 *  \param[in]        destroy_type      - For Destroy request & Clear the Response
 *
 *  \return         Returns the status of the request as MDM_INT_STATUS.
 *                  possible values are
 *                  MDM_INT_STATUS_OK - Request executed successfully.
 *                  MDM_INT_STATUS_INVALID_PARAM - Invalid parameter.
 *                  MDM_INT_STATUS_NOT_OK - Unknown error occurred.
 *
 *****************************************************************************/
#ifdef ENABLE_LP64_SUPPORT
MDM_INT_STATUS MDM_CM_ClearMetadata(
                            uint32_t                session_handle,
                            uintptr_t                client_src_handle,
                            MDM_MDA_DESTROY_TYPE    destroy_type)
#else
MDM_INT_STATUS MDM_CM_ClearMetadata(
                            uint32_t                session_handle,
                            uint32_t                client_src_handle,
                            MDM_MDA_DESTROY_TYPE    destroy_type)
#endif /* ENABLE_LP64_SUPPORT */
{
    MDM_INT_STATUS          mdm_status = MDM_INT_STATUS_INVALID_PARAM;
    MDM_METADATA_INFO*      metadata_info;

    MDM_DECLARE_FUNCTION("MDM_CM_ClearMetadata");
    MDM_LOG_FN_ENTRY();

    MDM_LOG_INFO1(("Session handle:0x%x", session_handle));

    metadata_info = f_cm_metadata_info + MDM_GET_SESSION_NO(session_handle);

    mdm_status = MDM_MDA_DestroyAssetInfoResponse(
                                session_handle,
                                metadata_info->metadata_retrieval_source,
                                client_src_handle,
                                destroy_type);

    MDM_LOG_FN_EXIT(mdm_status);
    return (mdm_status);
}

/*****************************************************************************
 *  Function Name : MDM_CM_CancelMetadata
 *****************************************************************************/
 /*!
 *  \brief          Used to Cancel the request from the source for the
 *                  appropriate handle
 *
 *  \param[in]      session_handle      - Used to identify the particular session
 *
 *  \return         Returns the status of the request as MDM_INT_STATUS.
 *                  possible values are
 *                  MDM_INT_STATUS_OK - Request executed successfully.
 *                  MDM_INT_STATUS_INVALID_PARAM - Invalid parameter.
 *                  MDM_INT_STATUS_NOT_OK - Unknown error occurred.
 *
 *****************************************************************************/
MDM_INT_STATUS MDM_CM_CancelMetadata(
                            uint32_t    session_handle)
{
    MDM_INT_STATUS          mdm_status = MDM_INT_STATUS_INVALID_PARAM;
    MDM_METADATA_INFO*      metadata_info;

    MDM_DECLARE_FUNCTION("MDM_CM_CancelMetadata");
    MDM_LOG_FN_ENTRY();

    MDM_LOG_INFO1(("Session handle:0x%x", session_handle));

    metadata_info = f_cm_metadata_info + MDM_GET_SESSION_NO(session_handle);

    mdm_status = MDM_MDA_CancelMetadataRequest(
                                session_handle,
                                metadata_info->metadata_retrieval_source);

    MDM_LOG_FN_EXIT(mdm_status);
    return (mdm_status);
}

/*****************************************************************************
 *  Function Name : MDM_CM_HandleChunkAvailability
 *****************************************************************************/
 /*!
 *  \brief          Handle Chunk response from the MDA source
 *
 *  \param[in]      chunk_acqd_payload - Acquired chunk response data
 *
 *  \return         Returns the status of the request as MDM_INT_STATUS.
 *                  possible values are
 *                  MDM_INT_STATUS_OK - Request executed successfully.
 *                  MDM_INT_STATUS_INVALID_PARAM - Invalid parameter.
 *                  MDM_INT_STATUS_NOT_OK - Unknown error occurred.
 *
 *****************************************************************************/
static MDM_INT_STATUS MDM_CM_HandleChunkAvailability(
                                    MDM_PL_CHUNK_ACQUIRED* chunk_acqd_payload)
{
    MDM_INT_STATUS              mdm_status = MDM_INT_STATUS_OK;
    MDM_CM_TOC_INFO*            toc_session_info    = NULL;
    MDM_PL_FILE_ACQUIRED_INFO   file_acq_info_payload;
    static OBJ_TAG              obj_handle = 0xFFFFF;

    MDM_DECLARE_FUNCTION("MDM_CM_HandleChunkAvailability");
    MDM_LOG_FN_ENTRY();

    do
    {
        toc_session_info = f_cm_toc_session_info + MDM_GET_SESSION_NO(chunk_acqd_payload->session_handle);

        if(!MDM_CM_SAME_SESSION_HANDLE(toc_session_info->session_handle, chunk_acqd_payload->session_handle))
        {
            MDM_LOG_ERROR(("Wrong session handle passed h1:0x%x h2:0x%x",
                             toc_session_info->session_handle, chunk_acqd_payload->session_handle));
            mdm_status = MDM_INT_STATUS_NOT_OK;
            break;
        }

        if(MDM_CM_INT_STATE_SUSPEND == toc_session_info->state)
        {
            MDM_LOG_WARN(("CM state is suspended"));
            mdm_status = MDM_INT_STATUS_OK;
            break;
        }
        if (0xFFFFF == obj_handle)
        {

                mdm_status = MDM_SE_Open(
                                (UBYTE *)toc_session_info->toc_param.toc_storage_path,
                                (uint8_t *)"w",
                                &obj_handle);
            if(MDM_INT_STATUS_OK != mdm_status)
            {
                MDM_LOG_ERROR(("Failed to open"));
                break;
            }
        }
        mdm_status = MDM_SE_Write(
                            (UBYTE *)toc_session_info->toc_param.toc_storage_path,
                            (const UBYTE *)(chunk_acqd_payload->chunk_start_address),
                            chunk_acqd_payload->chunk_size,
                            obj_handle);

        if(MDM_INT_STATUS_OK != mdm_status)
        {
            MDM_LOG_ERROR(("Failed to Write Data"));
            break;
        }

        mdm_status =  MDM_SE_HandleQuota(toc_session_info->bg_download_info.storage_type,
                                                               chunk_acqd_payload->chunk_size,
                                                               &toc_session_info->toc_param.quota_size,
                                                               MDM_SE_QUOTA_VAL_SUB);

        MDM_LOG_INFO1(("quota vailable :%d chunk size:%d",
                toc_session_info->toc_param.quota_size,chunk_acqd_payload->chunk_size));

        /* free the unaligned memory which was allocated for APIOfsReadObject */
        MDM_CTRL_FreeMemory(chunk_acqd_payload->chunk_unaligned_buffer);
        chunk_acqd_payload->chunk_unaligned_buffer = NULL;

        if(MDM_HTTP_LAST_CHUNK != chunk_acqd_payload->flag)
        {
            mdm_status =  MDM_MDA_RequestAssetInfoMediaList(
                                    chunk_acqd_payload->client_src_handle,
                                    chunk_acqd_payload->session_handle);
        }
        else
        {
            mdm_status = MDM_SE_Close(obj_handle);
            if(MDM_INT_STATUS_OK != mdm_status)
            {
                MDM_LOG_ERROR(("Failed to close"));
            }
            obj_handle = 0xFFFFF;

            file_acq_info_payload.file_name = NULL;
            file_acq_info_payload.session_handle = chunk_acqd_payload->session_handle;

            mdm_status = MDM_MDA_CloseDownload(
                                                  chunk_acqd_payload->session_handle,
                                                  toc_session_info->toc_param.retrieval_type,
                                                  chunk_acqd_payload->client_src_handle);
            MDM_PostEventToMDM(
                        MDM_INT_EV_FILE_ACQUIRED,
                        &file_acq_info_payload,
                        sizeof(MDM_PL_FILE_ACQUIRED_INFO));
        }
    }while(0);



    MDM_LOG_FN_EXIT(mdm_status);
    return (mdm_status);
}

/*****************************************************************************
 *  Function Name : MDM_CM_ActionAlarmHandler
 *****************************************************************************/
 /*!
 *  \brief          This function will be called whenever we got response from timer
 *                  Timer trigger for both things likeTOC data retrieval from HDD
 *
 *  \param[in]      payload -> which will have information like for what purpose
 *                              it got triggered like UPDATE/RETRY
 *
 *  \return         Returns the status of the request as MDM_INT_STATUS.
 *                  possible values are
 *                  MDM_INT_STATUS_OK - Request executed successfully.
 *                  MDM_INT_STATUS_INVALID_PARAM - Invalid parameter.
 *                  MDM_INT_STATUS_NOT_OK - Unknown error occurred.
 *
 *****************************************************************************/
static MDM_INT_STATUS MDM_CM_ActionAlarmHandler(
                                    MDM_PL_EV_ALARM *payload)
{
    MDM_INT_STATUS  mdm_status = MDM_INT_STATUS_OK;
    MDM_ALARM_INFO* pl_alarm = NULL;

    MDM_DECLARE_FUNCTION("MDM_CM_ActionAlarmHandler");
    MDM_LOG_FN_ENTRY();

    if(f_alarm_handle != payload->handle)
    {
        MDM_LOG_ERROR(("Alarm Handle is not matched TNL:%u Timer:%u",
                f_alarm_handle,
                payload->handle));
    }
    else if(SYSTEMALARM_HANDLE_ILLEGAL != payload->handle)
    {
        pl_alarm = (MDM_ALARM_INFO *) payload->user_tag;

        if(NULL != pl_alarm)
        {
            if((uint32_t)MDM_TIMER_EVENTS_CHECK_FOR_INDEX_DATA_RETRIEVAL == pl_alarm->evt_msg)
            {
                mdm_status = MDM_CM_BuildIndexFile(
                                            pl_alarm->session_handle,
                                            pl_alarm->file_name);

                MDM_CTRL_FreeMemory(pl_alarm->file_name);
                MDM_CTRL_FreeMemory(pl_alarm);

                pl_alarm = NULL;
            }
            else if((uint32_t)MDM_TIMER_EVENTS_CHECK_FOR_INDEX_DATA_FAILURE_RETRIEVAL == pl_alarm->evt_msg)
            {
                mdm_status = MDM_CM_DownloadAssetInfo(pl_alarm->session_handle);
                MDM_CTRL_FreeMemory(pl_alarm);
                pl_alarm = NULL;
            }
            else if((uint32_t)MDM_TIMER_EVENTS_CONTINUE_IMAGE_DOWNLOADING == pl_alarm->evt_msg)
            {
                mdm_status = MDM_CM_DownloadAsset(pl_alarm->session_handle);
                MDM_CTRL_FreeMemory(pl_alarm);
                pl_alarm = NULL;
            }
        }
        else
        {
            MDM_LOG_WARN(("NULL pointer received from timer"));
            mdm_status = MDM_INT_STATUS_NOT_OK;
        }
    }

    MDM_LOG_FN_EXIT(mdm_status);
    return (mdm_status);
}

/*****************************************************************************
 *  Function Name : MDM_CM_MetadataCallback
 *****************************************************************************/
 /*!
 *  \brief          This api will be registered with MDA. Whenever metadata is acquired
 *                  or acquisition fails, the event will be posted or a callback will
 *                  be initiated to inform CM client
 *
 *  \param[in]      session_handle  This is handle for the particular session(BF/FG)
 *
 *  \param[in]      client_src_handle   This is response handle of source and the same handle
 *                                      has to be passed to destroy the response
 *  \param[in]      mda_event           staus of toc/image like downloaded/failed/file acquired
 *
 *  \param[in]      payload             reference will hold information about toc like total_count ..
 *
 *  \param[in]      payload_size    size of payload
 *
 *
 *  \return         Returns the status of the request as MDM_INT_STATUS.
 *                  possible values are
 *                  MDM_INT_STATUS_OK - Request executed successfully.
 *                  MDM_INT_STATUS_INVALID_PARAM - Invalid parameter.
 *                  MDM_INT_STATUS_NOT_OK - Unknown error occurred.
 *
 *****************************************************************************/
#ifdef ENABLE_LP64_SUPPORT
static void MDM_CM_MetadataCallback(
                                            uint32_t    session_handle,
                                            uintptr_t    client_src_handle,
                                            uint32_t    mda_event,
                                            void *      payload,
                                uint16_t    payload_size)

#else
static void MDM_CM_MetadataCallback(
                                            uint32_t    session_handle,
                                            uint32_t    client_src_handle,
                                            uint32_t    mda_event,
                                            void *      payload,
                                uint16_t    payload_size)
#endif /* ENABLE_LP64_SUPPORT */
{
    uint32_t                            priority    = (uint32_t)MDM_EVENT_PRIORITY_TYPE_LOW;
    MDM_INT_STATUS                      mdm_status  = MDM_INT_STATUS_OK;
    MDM_METADATA_INFO*                  metadata_info = NULL;
    MDM_PL_EV_METADATA_AVAILABLE *      metadata_avaialble;
    MDM_PL_EV_METADATA_ERROR *          metadata_error;
    API_MDM_NOTIFY_RESPONSE             rmd_response =
                                            {API_MDM_INVALID_HANDLE, API_MDM_INVALID_HANDLE, API_MDM_RETRIEVAL_TYPE_UNDEF,
                                             API_MDM_INVALID_TAG, API_MDM_STATUS_NOT_OK, 0, NULL};
    MDM_RMD_CALLBACK                    mdm_rmd_callback;

    MDM_DECLARE_FUNCTION("MDM_CM_MetadataCallback");
    MDM_LOG_FN_ENTRY();

    payload_size = payload_size;

    MDM_LOG_INFO1(("mda_event 0x%X payload 0x%X size 0x%X session_handle: 0x%X",
                             mda_event, payload, payload_size, session_handle));

    do
    {
        if(NULL == payload)
        {
            MDM_LOG_ERROR(("Invalid event_handler_type:0x%X",
                                    metadata_info->event_handler_type));
            mdm_status = MDM_INT_STATUS_NOT_OK;
            break;
        }

        metadata_info = f_cm_metadata_info + MDM_GET_SESSION_NO(session_handle);

        if(MDM_EVENT_HANDLER_TYPE_EVENT_POSTING == metadata_info->event_handler_type)
        {
            MDM_SET_CLIENT_TYPE(
                            mda_event,
                            MDM_GET_CLIENT_TYPE(session_handle));

            /* set the priority into mda_event */
            MDM_SET_PRIORITY(mda_event, priority);

            /* Post event to Control task to handle the this event */
            MDM_PostEventToMDM(
                        mda_event,
                        payload,
                        payload_size);
        }
        else if(MDM_EVENT_HANDLER_TYPE_CALLBACK == metadata_info->event_handler_type)
        {
            /* Call Application Callback */
            if(metadata_info->cm_client_callback)
            {
                switch(metadata_info->metadata_retrieval_source)
                {
                    case API_MDM_RETRIEVAL_SOURCE_CMDC:
                    {
                        if((uint32_t)MDM_MDA_RESPONSE_TYPE_OK == mda_event)
                        {
                            metadata_avaialble  = (MDM_PL_EV_METADATA_AVAILABLE *)payload;

                            rmd_response.request_handle     = metadata_avaialble->request_handle;
                            rmd_response.response_handle    = metadata_avaialble->response_handle;
                            rmd_response.retrieval_type     = metadata_avaialble->metadata_retrieval_type;
                            rmd_response.status             = API_MDM_STATUS_OK;
                            rmd_response.error_response     = NULL;;
                        }
                        else
                        {
                            metadata_error      = (MDM_PL_EV_METADATA_ERROR *)payload;

                            rmd_response.request_handle     = metadata_error->request_handle;
                            rmd_response.response_handle    = API_MDM_INVALID_HANDLE;
                            rmd_response.status             = metadata_error->mdm_status;
                            rmd_response.total              = metadata_error->total_errors;
                            rmd_response.error_response     = metadata_error->error_response;
                        }
                    }
                    break;

                    case API_MDM_RETRIEVAL_SOURCE_MRDVR:
                    case API_MDM_RETRIEVAL_SOURCE_PCDB:
                    {
                        /* Copy the Payload into RMD Response Structure */
                        memcpy(&rmd_response, payload, sizeof(API_MDM_NOTIFY_RESPONSE));
                    }
                    break;

                    default:
                    {
                        MDM_LOG_ERROR(("Invalid metadata_retrieval_source:0x%X",
                                                metadata_info->metadata_retrieval_source));
                        mdm_status = MDM_INT_STATUS_NOT_OK;
                    }
                    break;
                }

                if(MDM_INT_STATUS_OK == mdm_status)
                {
                    /*lint -save -e611*/
                    mdm_rmd_callback = (MDM_RMD_CALLBACK)metadata_info->cm_client_callback;
                    /* Call RMD Client Callback */
                    /*lint -restore*/

                    mdm_rmd_callback(
                                session_handle,
                                client_src_handle,
                                &rmd_response);
                }
            }
            else
            {
                MDM_LOG_ERROR(("cm_client_callback is NULL"));
            }
        }
    } while(false);

    MDM_LOG_FN_EXIT(mdm_status);
}


/*****************************************************************************
 *  Function Name : MDM_CM_DestroyMetadata
 *****************************************************************************/
 /*!
 *  \brief          This api used to destroy the all metadata information
 *                  based on source type(CMDC,MRDVR)
 *
 *  \param[in]      session_handle    - This is handle for the particular session of RMD
 *
 *  \param[in]      destroy_type      - For Destroy request & Clear the Response
 *
 *  \return         Returns the status of the request as MDM_INT_STATUS.
 *                  possible values are
 *                  MDM_INT_STATUS_OK - Request executed successfully.
 *                  MDM_INT_STATUS_INVALID_PARAM - Invalid parameter.
 *                  MDM_INT_STATUS_NOT_OK - Unknown error occurred.
 *
 *****************************************************************************/
MDM_INT_STATUS MDM_CM_DestroyMetadata(
                            uint32_t                session_handle,
                            MDM_MDA_DESTROY_TYPE    destroy_type)
{
    MDM_INT_STATUS      mdm_status  = MDM_INT_STATUS_NOT_OK;
    MDM_METADATA_INFO * metadata_info = NULL;
    uint32_t *          client_src_handle =NULL;

    MDM_DECLARE_FUNCTION("MDM_CM_DestroyMetadata");
    MDM_LOG_FN_ENTRY();

    MDM_LOG_INFO1(("Session handle:0x%x", session_handle));

    metadata_info = f_cm_metadata_info + MDM_GET_SESSION_NO(session_handle);

    if(metadata_info->session_handle == session_handle)
    {
        MDM_MDA_GetClientHandle(
                        session_handle,
                        metadata_info->metadata_retrieval_source,
                        &client_src_handle);

        mdm_status = MDM_MDA_DestroyAssetInfoResponse(
                                            session_handle,
                                            metadata_info->metadata_retrieval_source,
#ifdef ENABLE_LP64_SUPPORT
                                            (uintptr_t)client_src_handle,
#else
                                            (uint32_t)client_src_handle,
#endif /* ENABLE_LP64_SUPPORT */
                                            destroy_type);
    }
    else
    {
        MDM_LOG_ERROR(("wrong Session handle passed h1:0x%X h2:0x%X", session_handle, metadata_info->session_handle));
    }
    MDM_LOG_FN_EXIT(mdm_status);
    return(mdm_status);
}

/* RMD API (END> */

/*****************************************************************************
 *  Function Name : MDM_CM_RetrieveSourceStatus
 *****************************************************************************/
 /*!
 *  \brief          This api will be called to get source status Cache Manager.
 *
 *  \return         Source status of CM ( active, inactive)
 *****************************************************************************/
MDM_INT_SOURCE_STATUS MDM_CM_RetrieveSourceStatus(void)
{
    MDM_DECLARE_FUNCTION("MDM_CM_RetrieveSourceStatus");
    MDM_LOG_FN_ENTRY();

    return (f_mdm_cm_source_status);
}

/*****************************************************************************
 *  Function Name : MDM_CM_ClearSessionData
 *****************************************************************************/
 /*!
 *  \brief          This api used to free all CM Releated data structure as well as
 *                  CMDC request/response/property collection handles and all
 *                  MDA data which are related to particular session handle
 *
 *  \param[in]      session_handle - Used to identify the particular session
 *
 *  \return         Returns the status of the request as MDM_INT_STATUS.
 *                  possible values are
 *                  MDM_INT_STATUS_OK - Request executed successfully.
 *                  MDM_INT_STATUS_INVALID_PARAM - Invalid parameter.
 *                  MDM_INT_STATUS_NOT_OK - Unknown error occurred.
 *
 *****************************************************************************/
MDM_INT_STATUS MDM_CM_ClearSessionData(
                        MDM_CM_SESSION_HANDLE    session_handle)
{
    MDM_CM_SESSION_TYPE         session_type;
    uint32_t                    session_no;
    MDM_INT_STATUS              mdm_status = MDM_INT_STATUS_OK;
    MDM_CM_TOC_INFO*            toc_session_info;
    MDM_TOC_COLLECTION_DATA *   toc_collection_data;
    MDM_TOC_COLLECTION_DATA *   temp_data;

    MDM_DECLARE_FUNCTION("MDM_CM_ClearSessionData");
    MDM_LOG_FN_ENTRY();

    session_type    = (MDM_CM_SESSION_TYPE)MDM_GET_SESSION_TYPE(session_handle);
    session_no      =  MDM_GET_SESSION_NO(session_handle);

    MDM_LOG_INFO1(("session_handle: 0x%X", session_handle));

    if((MDM_CM_SESSION_TYPE_TOC == session_type) &&
        (session_no < f_max_toc_session_count) &&
        (MDM_CM_SLOT_USED == f_cm_toc_session_info[session_no].availability) &&
        (MDM_CM_SAME_SESSION_HANDLE(session_handle,f_cm_toc_session_info[session_no].session_handle)))
    {
        toc_session_info = MDM_GET_TOC_INFO(session_handle);

        toc_collection_data = toc_session_info->toc_collection_data;

        while(toc_collection_data)
        {
            temp_data = toc_collection_data->next;

            toc_session_info->schema_cbk.free_data_cbk(
                                                toc_collection_data,
                                                MDM_CM_FREE_DATA_TYPE_CLIENT_DATA);

            MDM_CTRL_FreeMemory(toc_collection_data);
            toc_collection_data = temp_data;
            MDM_LOG_INFO1(("Free the linked list data"));
        }
        toc_session_info->toc_collection_data = NULL;


        MDM_LOG_INFO1(("clear session response handle:0x%X", toc_session_info->response_handle));

        /* clear the memory and cmdc request and response handle. Because we will
         * clear all the data structure once we collected all records from cmdc */
        MDM_MDA_DestroyAssetInfoResponse(
                                    session_handle,
                                    toc_session_info->toc_param.retrieval_type,
                                    toc_session_info->response_handle,
                                    MDM_MDA_DESTROY_TYPE_BOTH);

        /* reset all collection variables */
        toc_session_info->total_records_in_source   = 0U;
        toc_session_info->num_records_collected     = 0U;
        toc_session_info->response_handle           = API_MDM_INVALID_HANDLE;

        /* clear all MDA data and slot. Because CM collected all toc data and slots are required no more */
        MDM_MDA_ClearDataFromSource(
                        session_handle,
                        toc_session_info->toc_param.retrieval_type);
    }
    else
    {
        MDM_LOG_INFO1(("invalid session handle passed:0x%X session no:%u", session_handle, session_no));
        mdm_status = MDM_INT_STATUS_INVALID_PARAM;
    }

    MDM_LOG_FN_EXIT(mdm_status);
    return (mdm_status);
}

/*****************************************************************************
 *  Function Name : MDM_CM_SetCurrentClientType
 *****************************************************************************/
 /*!
 *  \brief          This api used to set the current feature with CM. So that
 *                  Each client will check before start its collection with CM
 *
 *  \param[in]      client_type - set this client as current working feature
 *
 *****************************************************************************/
void MDM_CM_SetCurrentClientType( MDM_CM_CLIENT_TYPE client_type)
{
    MDM_DECLARE_FUNCTION("MDM_CM_SetCurrentClientType");
    MDM_LOG_FN_ENTRY();

    MDM_LOG_ERROR(("[Client] Existing:%d New:%u", f_cm_active_client_type, client_type));

    f_cm_active_client_type = client_type;

    MDM_LOG_FN_EXIT(MDM_INT_STATUS_OK);
}

/*****************************************************************************
 *  Function Name : MDM_CM_GetCurrentClientType
 *****************************************************************************/
 /*!
 *  \brief          This api used to Get the current feature with CM. So that
 *                  Each client will check before start collection with CM. if
 *                  any other feature is already runing with CM, then client will
 *                  make sure to put it into pending list.
 *
 *  \return         Return the current CM runing client(MDM_CM_CLIENT_TYPE)
 *****************************************************************************/
MDM_CM_CLIENT_TYPE MDM_CM_GetCurrentClientType(void)
{
    MDM_DECLARE_FUNCTION("MDM_CM_GetCurrentClientType");
    MDM_LOG_FN_ENTRY();

    MDM_LOG_FN_EXIT(f_cm_active_client_type);
    return f_cm_active_client_type;
}

/*****************************************************************************
 *  Function Name : MDM_CM_UpdateStoragePath
 *****************************************************************************/
 /*!
 *  \brief          This function is for client to update the storage path where it is dynamically
 *                      getting updated.
 *
 *  \return         Returns MDM_INT_STATUS - MDM_INT_STATUS_OK/MDM_INT_STATUS_NOT_OK
 *****************************************************************************/
MDM_INT_STATUS MDM_CM_UpdateStoragePath(
                                            uint32_t session_handle,
                                            uint8_t * storage_path)
{
    MDM_CM_TOC_INFO *   toc_session_info;
    MDM_INT_STATUS      mdm_status = MDM_INT_STATUS_NOT_OK;

    MDM_DECLARE_FUNCTION("MDM_CM_UpdateStoragePath");
    MDM_LOG_FN_ENTRY();
    if( (MDM_CM_INVALID_SESSION_HANDLE != session_handle) &&
        (0U != session_handle))
    {
        toc_session_info = MDM_GET_TOC_INFO(session_handle);
        if(MDM_CM_SAME_SESSION_HANDLE(session_handle, toc_session_info->session_handle))
        {
            /* update the storage path */
           memcpy( toc_session_info->toc_param.toc_storage_path, storage_path, strlen((const char *)storage_path));
            mdm_status = MDM_INT_STATUS_OK;
        }
        else
        {
            MDM_LOG_ERROR(("Wrong session handle passed h1:0x%x h2:0x%x", session_handle, toc_session_info->session_handle));
        }
    }
    else
    {
        MDM_LOG_ERROR(("Invalid session handle passed h1:0x%x", session_handle));
    }

    MDM_LOG_FN_EXIT(mdm_status);
    return (mdm_status);
}

/*****************************************************************************
 *  Function Name : MDM_CM_UpdateConfigParams
 *****************************************************************************/
 /*!
 *  \brief          This function is for client to update the configuration parameters
 *                  where it is dynamically getting updated.
 *
 *  \return         Returns MDM_INT_STATUS - MDM_INT_STATUS_OK/MDM_INT_STATUS_NOT_OK
 *****************************************************************************/
MDM_INT_STATUS MDM_CM_UpdateConfigParams(
                                            MDM_CM_CONFIG_INFO  config_info,
                                            uint32_t            session_handle,
                                            void*               config_value)
{
    MDM_CM_TOC_INFO *   toc_session_info;
    MDM_INT_STATUS      mdm_status = MDM_INT_STATUS_NOT_OK;

    MDM_DECLARE_FUNCTION("MDM_CM_UpdateConfigParams");
    MDM_LOG_FN_ENTRY();

    MDM_LOG_INFO1(("session handle passed:0x%X config_info no:%u", session_handle, config_info));

    if( (MDM_CM_INVALID_SESSION_HANDLE != session_handle) &&
        (0U != session_handle))
    {
        toc_session_info = MDM_GET_TOC_INFO(session_handle);
        if(MDM_CM_SAME_SESSION_HANDLE(session_handle, toc_session_info->session_handle))
        {
            switch(config_info)
            {
                case MDM_CM_CONFIG_INFO_INDEX_RETRIAL_COUNT:
                {
                    MDM_LOG_INFO1(("config_value:%u", *((uint32_t*)config_value)));
                    toc_session_info->toc_param.index_file_retrial_count = *((uint32_t*)config_value);
                    mdm_status = MDM_INT_STATUS_OK;
                }
                break;

                default:
                break;
            }
        }
        else
        {
            MDM_LOG_ERROR(("Wrong session handle passed h1:0x%x h2:0x%x", session_handle, toc_session_info->session_handle));
        }
    }
    else
    {
        MDM_LOG_ERROR(("Invalid session handle passed h1:0x%x", session_handle));
    }

    MDM_LOG_FN_EXIT(mdm_status);
    return (mdm_status);
}


/*****************************************************************************
 *  Function Name : MDM_CM_InitiateTOCAndImageCollection
 *****************************************************************************/
 /*!
 *  \brief          This function is for vod client to initiate just TOC and Image collection without
 *                      VOD DB download.
 *
 *  \return         Returns MDM_INT_STATUS - MDM_INT_STATUS_OK/MDM_INT_STATUS_NOT_OK
 *****************************************************************************/
MDM_INT_STATUS MDM_CM_InitiateTOCAndImageCollection(
                                            uint32_t session_handle,
                                            uint8_t * file_name)
{
    MDM_INT_STATUS      mdm_status = MDM_INT_STATUS_OK;
    MDM_CM_TOC_INFO*            toc_session_info    = NULL;

    MDM_DECLARE_FUNCTION("MDM_CM_InitiateTOCAndImageCollection");
    MDM_LOG_FN_ENTRY();

    if( (MDM_CM_INVALID_SESSION_HANDLE != session_handle) &&
        (0U != session_handle))
    {
        toc_session_info = MDM_GET_TOC_INFO(session_handle);

        if(MDM_CM_SAME_SESSION_HANDLE(session_handle, toc_session_info->session_handle))
        {   /* check whether CM is running state or not */
            if(MDM_CM_INT_STATE_RUNNING == toc_session_info->state)
            {
                toc_session_info->toc_collection_data->collection_status = MDM_COLLECTION_INPROGRESS;
                MDM_CM_BuildIndexFile( session_handle, file_name);
            }
        }
    }
    else
    {
        MDM_LOG_ERROR(("Invalid session handle passed h1:0x%x", session_handle));
    }
    MDM_LOG_FN_EXIT(mdm_status);
    return (mdm_status);
}
/* RMD API (END> */

#ifdef MDM_MOCK_ENABLED
uint32_t MDM_CM_GetFileState(
                MDM_CM_SESSION_HANDLE session_handle)
{
    MDM_CM_TOC_INFO*   toc_session_info;

    MDM_DECLARE_FUNCTION("MDM_CM_GetFileState");
    MDM_LOG_FN_ENTRY();

    toc_session_info = MDM_GET_TOC_INFO(session_handle);

   // MDM_LOG_INFO1(("FileState:%u session:0x%x",toc_session_info->file_state, session_handle));

    MDM_LOG_FN_EXIT(MDM_INT_STATUS_OK);
    return (toc_session_info->file_state);
}
#endif /* MDM_MOCK_ENABLED */

/*****************************************************************************
 *  Function Name : MDM_CM_HandleFileDownload
 *****************************************************************************/
 /*!
 *  \brief          Used to start the ondmeand file Download. This function will
 *                  request corresponding soure(http/mhc) to download the requested
 *                  file by client
 *
 *  \param[in]      session_handle      - Used to identify the particular session
 *
 *  \return         Returns the status of the request as MDM_INT_STATUS.
 *                  possible values are
 *                  MDM_INT_STATUS_OK - Request executed successfully.
 *                  MDM_INT_STATUS_INVALID_PARAM - Invalid parameter.
 *                  MDM_INT_STATUS_NOT_OK - Unknown error occurred.
 *
 *****************************************************************************/
static MDM_INT_STATUS MDM_CM_HandleFileDownload(
                                    MDM_CM_SESSION_HANDLE session_handle)
{
    MDM_INT_STATUS              mdm_status      = MDM_INT_STATUS_OK;
    uint8_t*                    image_url       = NULL;
    MDM_CM_FILE_SESSION_INFO*     file_download_info= NULL;

    MDM_DECLARE_FUNCTION("MDM_CM_HandleFileDownload");
    MDM_LOG_FN_ENTRY();

    file_download_info = f_cm_file_session_info + MDM_GET_SESSION_NO(session_handle);
    if(MDM_CM_SAME_SESSION_HANDLE(session_handle, file_download_info->session_handle))
    {
        image_url = file_download_info->req_file_info.path;
        if(NULL != image_url)
        {
            mdm_status = MDM_MDA_DownloadAsset(
                                        session_handle,
                                        file_download_info->retrieval_type,
                                        (MDM_MDA_ASSET_DOWNLOAD_STATUS_CALLBACK)MDM_CM_FileDownloadCallback,
                                        (int8_t*)image_url,
                                         file_download_info->mda_download_info,
                                         MDM_CM_IMAGE_PRIORITY_TYPE_HIGH);

            if(MDM_INT_STATUS_OK == mdm_status)
            {
                MDM_LOG_INFO1(("FG session:0x%X", session_handle));
            }
        }
        else
        {
            MDM_LOG_ERROR(("Null url passed"));
        }

        if( (MDM_INT_STATUS_OK != mdm_status) ||
            (NULL == image_url))
        {
            MDM_LOG_ERROR(("CM Failed to get URL from Client status:%u", mdm_status));
        }
    }
    else
    {
        MDM_LOG_ERROR(("Wrong session handle passed h1:0x%x h2:0x%x", session_handle, file_download_info->session_handle));
        mdm_status  = MDM_INT_STATUS_NOT_OK;
    }

    MDM_LOG_FN_EXIT(mdm_status);
    return (mdm_status);
}

/*****************************************************************************
 *  Function Name : MDM_CM_InitiateFileStorage
 *****************************************************************************/
/*!
 * \brief           Once Ondemand file downloaded sucess/failed, then this api
 *                  will be called to handle store that file/inform client
 *                  about file downloaded status. If it is downloaded success,
 *                  it will check need to store flag.
 *
 * \param[in]       msg_event       it will tell, whether image download is success or failed
 * \param[in]       file_payload   reference will have file_size/file_buffer/session_handle
 *
 * \return          MDM_INT_STATUS_OK OnSucess
 *                  MDM_INT_STATUS_NOT_OK - Unknown error occurred.
 *****************************************************************************/
static MDM_INT_STATUS MDM_CM_InitiateFileStorage(
                                        MDM_PL_FILE_DOWNLOAD_INFO*  file_payload,
                                        uint32_t                    msg_event)
{
    MDM_INT_STATUS              mdm_status      = MDM_INT_STATUS_OK;
    MDM_CM_FILE_SESSION_INFO*     file_session_info = NULL;
    uint8_t                     file_name[MDM_MAX_STORAGE_FILE_LENGTH] = {0};
    MDM_CM_CLIENT_TYPE_STATUS         cm_file_status = {0};
    ULONG notify_type = MDM_CM_NOTIFY_CLIENT_TYPE_FILE_DWLD_FAILED;

    MDM_DECLARE_FUNCTION("MDM_CM_InitiateFileStorage");
    MDM_LOG_FN_ENTRY();

    file_session_info = f_cm_file_session_info + MDM_GET_SESSION_NO(file_payload->session_handle);
    if(MDM_CM_SAME_SESSION_HANDLE(file_payload->session_handle, file_session_info->session_handle))
    {
        cm_file_status.data = NULL;
        file_session_info->download_status = false;
       /* check storage type of toc & image. because both can be present in different storage type */
        if( (file_session_info->req_file_info.acquistion_mask & (uint32_t)API_MDM_ACQ_MASK_TYPE_TO_BE_STORED) &&
            (MDM_INT_EV_FILE_DOWNLOAD_SUCCESS == msg_event) &&
            (MDM_SE_IsStorageActive(file_session_info->file_storage_type)))
        {
            sprintf(
                    (char*)file_name,
                    "%s://%s%s%s",
                    file_session_info->file_storage_type,
                    file_session_info->directroy_name,
                    URL_SLASH_CHAR,
                    file_session_info->file_name);

            file_session_info->file_size = file_payload->size;
            file_session_info->download_status = true;
            cm_file_status.data = file_session_info;
            cm_file_status.session_handle = file_session_info->session_handle;
            /* write image into storage */
            mdm_status = MDM_SE_WriteData(file_name, file_payload->data_ptr, file_payload->size);
            if(MDM_INT_STATUS_OK != mdm_status)
            {
                cm_file_status.acquired_status= false;
                /* In case if the client want specific File writing related error code, need to update */
                MDM_LOG_ERROR(("Writing file to storage failed: %u",mdm_status));
            }
            else
            {
                cm_file_status.acquired_status= true;
                notify_type = MDM_CM_NOTIFY_CLIENT_TYPE_FILE_COMPLETE;
            }
            file_session_info->client_notification_cbk(&cm_file_status, notify_type);
        }
        else if(MDM_INT_EV_FILE_DOWNLOAD_FAILED == msg_event)
        {
            /* Notify failed when retry count has reached zero */
            if(file_session_info->is_header_acquired == false)
            {
                file_session_info->content_length = 0;
                /* response code when no header */
                file_session_info->response_code = 1;
                file_session_info->file_retry = true;
                file_session_info->error_status = file_payload->download_error_status;
                mdm_status = MDM_CM_HandleFileRetry(file_session_info);
                if (MDM_INT_STATUS_OK != mdm_status)
                {
                    MDM_LOG_ERROR(("File retry failed"));
                    mdm_status      = MDM_INT_STATUS_NOT_OK;
                }
            }
        }
    }

    if (NULL != file_payload->unaligned_data_ptr)
    {
        mdm_status = MDM_CTRL_FreeMemory(file_payload->unaligned_data_ptr);
        if (MDM_INT_STATUS_OK != mdm_status)
        {
            MDM_LOG_ERROR(("Freeing Memory failed:ptr: 0x%x",file_payload->unaligned_data_ptr));
            mdm_status = MDM_INT_STATUS_NOT_OK;
        }
    }

    mdm_status = MDM_MDA_CloseDownload(
                            file_payload->session_handle,
                            file_payload->retrieval_src,
                            file_payload->response_handle);
    MDM_LOG_INFO1(("session handle passed h1:0x%x h2:0x%x", file_payload->session_handle, file_session_info->session_handle));


    MDM_LOG_FN_EXIT(mdm_status);
    return (mdm_status);
}

/*****************************************************************************
 *  Function Name : MDM_CM_HandleHeaderData
 *****************************************************************************/
/*!
 * \brief           Once Header data is available retry file will happen based on download status
 *
 * \param[in]       header_data_payload - Header acquired response
 *
 * \return          MDM_INT_STATUS_OK OnSucess
 *                  MDM_INT_STATUS_NOT_OK - Unknown error occurred.
 *****************************************************************************/
static MDM_INT_STATUS MDM_CM_HandleHeaderData(
                                        MDM_PL_HTTP_HEADER_OBJECTS*  header_data_payload)
{
    MDM_INT_STATUS  mdm_status = MDM_INT_STATUS_NOT_OK;
    MDM_CM_FILE_SESSION_INFO*   file_session_info = NULL;
    MDM_CM_TOC_INFO*            toc_session_info    = NULL;
    MDM_CM_CLIENT_TYPE_STATUS   cm_header_status = {0};

    MDM_DECLARE_FUNCTION("MDM_CM_HandleHeaderData");
    MDM_LOG_FN_ENTRY();
    do
    {

        if(MDM_CM_SESSION_TYPE_FILE == (MDM_CM_SESSION_TYPE) MDM_GET_SESSION_TYPE(header_data_payload->session_handle))
        {
            file_session_info = f_cm_file_session_info + MDM_GET_SESSION_NO(header_data_payload->session_handle);
            if(MDM_CM_SAME_SESSION_HANDLE(header_data_payload->session_handle, file_session_info->session_handle))
            {
                cm_header_status.data = NULL;
                file_session_info->content_length = header_data_payload->content_length;
                file_session_info->response_code = header_data_payload->response_code;
                cm_header_status.acquired_status = true;
                cm_header_status.data = file_session_info;
                cm_header_status.session_handle = file_session_info->session_handle;               
                file_session_info->client_notification_cbk(&cm_header_status, MDM_CM_NOTIFY_CLIENT_TYPE_HEADER_DATA_ACQUIRED);

                if(file_session_info->download_status == false &&
                    file_session_info->is_header_acquired == true)
                {
                    /*error_status is non HTTP header error. Can be set here, if needed*/
                    file_session_info->error_status = 0;
                    mdm_status = MDM_CM_HandleFileRetry(file_session_info);
                    if (MDM_INT_STATUS_OK != mdm_status)
                    {
                        MDM_LOG_ERROR(("File retry failed"));
                        mdm_status      = MDM_INT_STATUS_NOT_OK;
                    }
                }
                else
                {
                    MDM_LOG_INFO1(("download success"));
                    mdm_status      = MDM_INT_STATUS_OK;
                }
                file_session_info->is_header_acquired = false;
            }
            else
            {
                MDM_LOG_ERROR(("Wrong session handle passed h1:0x%x h2:0x%x", header_data_payload->session_handle, file_session_info->session_handle));
            }
        }
        else if(MDM_CM_SESSION_TYPE_TOC == (MDM_CM_SESSION_TYPE) MDM_GET_SESSION_TYPE(header_data_payload->session_handle))
        {
            toc_session_info = f_cm_toc_session_info + MDM_GET_SESSION_NO(header_data_payload->session_handle);
            if(MDM_CM_SAME_SESSION_HANDLE(header_data_payload->session_handle, toc_session_info->session_handle))
            {
                cm_header_status.data = NULL;
                toc_session_info->response_code = header_data_payload->response_code;
                cm_header_status.acquired_status = true;
                cm_header_status.data = toc_session_info;
                cm_header_status.session_handle = toc_session_info->session_handle;
                toc_session_info->schema_cbk.client_notification_cbk(&cm_header_status, MDM_CM_NOTIFY_CLIENT_TYPE_HEADER_DATA_ACQUIRED);

                if(toc_session_info->download_status == false &&
                    toc_session_info->is_header_acquired == true)
                {                
                    mdm_status = MDM_CM_HandleIndexFileRetrial(header_data_payload->session_handle, 0);
                    if (MDM_INT_STATUS_OK != mdm_status)
                    {
                        MDM_LOG_ERROR(("File retry failed"));
                        mdm_status      = MDM_INT_STATUS_NOT_OK;
                    }
                }
                else
                {
                    MDM_LOG_INFO1(("download success"));
                    mdm_status      = MDM_INT_STATUS_OK;
                }
                toc_session_info->is_header_acquired = false;
            }
            else
            {
                MDM_LOG_ERROR(("Wrong session handle passed h1:0x%x h2:0x%x", header_data_payload->session_handle, toc_session_info->session_handle));
            }
        }
    }    while(false);
    MDM_LOG_FN_EXIT(mdm_status);
    return (mdm_status);
}

/*****************************************************************************
 *  Function Name : MDM_CM_HandleFileRetry
 *****************************************************************************/
/*!
 * \brief           Once Header data is available retry file download
 *
 * \param[in]       file_session_info
 * \param[in]       cm_file_status - contains the file status
 *
 * \return          MDM_INT_STATUS_OK OnSucess
 *                  MDM_INT_STATUS_NOT_OK - Unknown error occurred.
 *****************************************************************************/
static MDM_INT_STATUS MDM_CM_HandleFileRetry(
                                        MDM_CM_FILE_SESSION_INFO*     file_session_info)
{
    MDM_INT_STATUS              mdm_status      = MDM_INT_STATUS_OK;
    MDM_CM_CLIENT_TYPE_STATUS   cm_file_status = {0};
    uint32_t                    retry_count = 0U;

    MDM_DECLARE_FUNCTION("MDM_CM_HandleFileRetry");
    MDM_LOG_FN_ENTRY();
    do
    {
        if(retry_count < file_session_info->file_retrial_count
            && file_session_info->file_retry)
        {
            file_session_info->url_cbk(
                                (void*)file_session_info,
                                MDM_CM_SESSION_TYPE_FILE);

            mdm_status = MDM_CM_HandleFileDownload(file_session_info->session_handle);
            file_session_info->file_retrial_count = file_session_info->file_retrial_count - 1;
        }
        else
        {
            cm_file_status.acquired_status = false;
            cm_file_status.data = file_session_info;
            cm_file_status.session_handle = file_session_info->session_handle;
            cm_file_status.error_status = file_session_info->error_status;
            file_session_info->client_notification_cbk(&cm_file_status, MDM_CM_NOTIFY_CLIENT_TYPE_FILE_DWLD_FAILED);
        }
    }    while(false);

    MDM_LOG_FN_EXIT(mdm_status);
    return (mdm_status);
}


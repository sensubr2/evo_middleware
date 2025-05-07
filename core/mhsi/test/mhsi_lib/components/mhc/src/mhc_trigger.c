/*****************************************************************************
*  Copyright (c) 2001       : NDS
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Limited without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        : MH Core
*  Task/Module Name    : MHC Trigger file
*  File Name           : mhc_trigger.c
*  Author              : D. G. Patel
*  Originated          : 6/4/2009
*
*  Description         : All client interfaces are defined here
*
*
******************************************************************************/
#include <string.h>
#include <stdint.h>
#include <stdbool.h>
#include "system_common.h"
#include "diag.h"
#include "diag_log.h"
#include "systemtime.h"
#include "systemalarm.h"
#include "systemconfig_common.h"
#include "systemconfig.h"
#include "systemutil_thread.h"
#include "systemitc_api.h"
#include "memman_api.h"
#include "apimhc.h"
#include "mhc_port.h"
#include "mhc_internal.h"
#include "mhc_port_internal.h"
#include "mhc_free_list.h"
#include "mhc_utils.h"

/* PMT header */
typedef struct _MHC_PMT_HEADER_
{
    uint16_t  end_of_section;         /* End of PMT section */
    uint16_t  service_id;             /* service_id */
    uint16_t  end_of_program_info;    /* End of program info */

} MHC_PMT_HEADER;

/* PMT Descriptor header */
typedef struct _MHC_PMT_DESCRIPTOR_HEAD_
{
    uint8_t   tag;                /* PMT descriptor void * */
    uint8_t   length;             /* descriptor length */
    uint16_t  end_of_descriptor;  /* End of descriptor */

} MHC_PMT_DESCRIPTOR_HEAD;

/* File static variables */
static MHC_MC_INFO *        f_mc_info_head = NULL;
static MHC_FREE_LIST        f_mc_free_list = { NULL, 0 };
static MHC_FREE_LIST        f_service_free_list = { NULL, 0 };
static MHC_FREE_LIST        f_root_free_list = { NULL, 0 };
static MHC_API_CLIENT_INFO  f_mhc_core_client_info = { {0}, NULL, MHC_API_INVALID_USER_CONTEXT};
static MHC_API_HANDLE       f_mhc_core_client_handle = MHC_API_INVALID_HANDLE;
static uint8_t              f_root_client_name[] = "ROOT";
/*
 * MHC will inform the system events to middlware if this listener
 * get registered. This registeration is optional and its middleware/project
 * interest
 */
static MHC_API_SYSTEM_LISTENER_CALLBACK f_mhc_system_listener_cb = NULL;


/* Static function prototypes */
static MHC_API_STATUS MHC_TRIGGER_McAdd (
                            MHC_API_MEDIA_CONNECTION    media_conn,
                            MHC_MC_INFO **              mc_new_info );

static MHC_API_STATUS MHC_TRIGGER_McGetInfo (
                            MHC_API_MEDIA_CONNECTION    media_conn,
                            MHC_MC_INFO **              mc_info );

static MHC_API_STATUS MHC_TRIGGER_McRemove (
                                MHC_MC_INFO *   mc_info );

static MHC_API_STATUS MHC_TRIGGER_ServiceAdd (
                            MHC_SERVICE_INFO **     service_info_head,
                            uint16_t                new_service_id,
                            MHC_SERVICE_INFO **     service_info );

static MHC_API_STATUS MHC_TRIGGER_ServiceGetInfo (
                            MHC_MC_INFO *           mc_info,
                            uint16_t                service_id,
                            MHC_SERVICE_INFO **     service_info );

static MHC_API_STATUS MHC_TRIGGER_ServiceRemove (
                            MHC_SERVICE_INFO **     service_info_head,
                            MHC_SERVICE_INFO *      service_info );

static MHC_API_STATUS MHC_TRIGGER_ServiceUpdateRootsInfo (
                            MHC_API_MEDIA_CONNECTION    media_connection,
                            MHC_ROOT_INFO **            root_info_head,
                            MHC_ROOT_INFO **            new_root_info_head );

static MHC_API_STATUS MHC_TRIGGER_RootAdd (
                            MHC_ROOT_INFO **        root_info_head,
                            uint16_t                new_root_pid,
                            MHC_ROOT_INFO **        root_info );

static MHC_API_STATUS MHC_TRIGGER_RootGetInfo (
                            MHC_ROOT_INFO *         root_info_head,
                            uint16_t                root_pid,
                            MHC_ROOT_INFO **        root_info );

static MHC_API_STATUS MHC_TRIGGER_RootEnableAcquisition (
                            MHC_API_MEDIA_CONNECTION    media_connection,
                            MHC_ROOT_INFO *             root_info );

static MHC_API_STATUS MHC_TRIGGER_RootRemove (
                            MHC_ROOT_INFO **  root_info_head,
                            MHC_ROOT_INFO *   root_info );

static MHC_API_STATUS MHC_TRIGGER_RootGetInfoByModuleHandle (
                            MHC_SERVICE_INFO *  service_info,
                            MHC_API_HANDLE      module_handle,
                            MHC_ROOT_INFO **    root_info);

static MHC_API_STATUS MHC_TRIGGER_PMTExtractRootInformations (
                            uint8_t *               pmt_ptr,
                            uint16_t                pmt_length,
                            uint16_t *              service_id,
                            MHC_ROOT_INFO **        root_info_head );

static void MHC_TRIGGER_ClientListener (
                            uint32_t            user_context,
                            MHC_API_HANDLE_TYPE handle_type,
                            MHC_API_HANDLE      handle,
                            MHC_API_EVENT       event,
                            MHC_API_TAG         payload );

static void MHC_TRIGGER_ExtractPmtHeader (
                            uint8_t *           section,
                            uint16_t *          bits_processed,
                            MHC_PMT_HEADER *    pmt_header );

static void MHC_TRIGGER_ProcessEsHeader (
                            uint8_t *     section,
                            uint16_t *    bits_processed,
                            uint16_t *    es_pid,
                            uint16_t *    es_info_length );

static void MHC_TRIGGER_ExtractDescriptorHeader (
                            uint8_t *                     section,
                            uint16_t *                    bits_processed,
                            MHC_PMT_DESCRIPTOR_HEAD *     descriptor_header );

static MHC_API_STATUS MHC_TRIGGER_ExtractAppInfoAndNotify (
                            MHC_INT_CLIENT_INFO *       client_info,
                            uint16_t                    index_offset,
                            uint16_t *                  index_count,
                            uint8_t                     num_of_app_info,
                            bool                        notify_client,
                            MHC_API_APPLICATION_INFO *  app_info,
                            uint8_t *                   total_app_info,
                            MHC_MC_INFO *               mc_info,
                            MHC_SERVICE_INFO *          service_info,
                            MHC_ROOT_INFO *             root_info );

/******************************************************************************
 *  Function Name : MHC_TRIGGER_Init
 *****************************************************************************/
 /*!
 *  \brief        : Create ROOT client with MHC that shall acquire root
 *                  for every media connection.
 *
 *  \param[in]    : None
 *
 *  \return       : MHC_API_STATUS
 *
 *****************************************************************************/
MHC_API_STATUS MHC_TRIGGER_Init (void)
{
    MHC_API_STATUS return_status = MHC_API_STATUS_NOT_OK;

    DIAG_DECLARE_FUNCTION("MHC_TRIGGER_Init");
    DIAG_LOG_FN_ENTRY(MHC_TRACE_INFO);

    /* Create ROOT client with MHC to acquire root on every media connection. */
    strcpy((char *)f_mhc_core_client_info.app_name,
            (const char*)f_root_client_name);
    f_mhc_core_client_info.user_context = 0;
    f_mhc_core_client_info.listener = MHC_TRIGGER_ClientListener;

    return_status = MHC_API_CLIENT_CreateClient(
                        &f_mhc_core_client_info,
                        &f_mhc_core_client_handle );
    if (MHC_API_STATUS_OK != return_status)
    {
        DIAG_LOG_FATAL(MHC_TRACE_INFO,
            ("MHC client creation failed with Status: 0x%X",
            return_status));
    }
    else
    {
        DIAG_LOG_INFO(MHC_TRACE_INFO,
           ("MHC client created successfully with handle: 0x%X",
            f_mhc_core_client_handle));
    }

    DIAG_LOG_FN_EXIT(MHC_TRACE_INFO, return_status);
    return (return_status);
}

/******************************************************************************
 *  Function Name : MHCX_MediaConnectionUpdate
 *****************************************************************************/
 /*!
 *  \brief        : This function is registered with middleware to get media
 *                  connection state changes.
 *
 *  \param[in]    : media_connection - Media connection.
 *  \param[in]    : media_connection_type - Media connection type.
 *  \param[in]    : new_state - New state of the given media connection.
 *
 *  \return       : MHC_API_STATUS
 *
 *****************************************************************************/
MHC_API_STATUS MHCX_MediaConnectionUpdate (
                    MHC_API_MEDIA_CONNECTION media_connection,
                    MHC_MEDIA_CONN_TYPE      media_connection_type,
                    MHC_MEDIA_CONN_STATE     new_state )
{
    MHC_PL_SESSION_MEDIA_CONN_CHANGED xcon_update;
    MHC_API_STATUS                    return_status;

    DIAG_DECLARE_FUNCTION("MHCX_MediaConnectionUpdate");
    DIAG_LOG_FN_ENTRY(MHC_TRACE_INFO);

    DIAG_LOG_INFO(MHC_TRACE_INFO,
       ("media_connection: 0x%X media_connection_type: 0x%X new_state: 0x%X",
       media_connection, media_connection_type, new_state));

    xcon_update.media_connection = media_connection;
    xcon_update.media_connection_type = media_connection_type;
    xcon_update.new_state = new_state;

    return_status = MHC_PostEventToMHC(
                          MHC_INT_EV_SESSION_MEDIA_CONN_CHANGED,
                          &xcon_update,
                          sizeof(MHC_PL_SESSION_MEDIA_CONN_CHANGED) );

    DIAG_LOG_FN_EXIT(MHC_TRACE_INFO, return_status);
    return(return_status);
}

/******************************************************************************
 *  Function Name :MHC_TRIGGER_MediaConnectionUpdate
 *****************************************************************************/
 /*!
 *  \brief        : This function would serve the media connection state
 *                  change event. Currently it handles only media connection
 *                  state NOT_OK, on which MHC will suspend the session for
 *                  existing clients and would delete the MC information.
 *
 *                  Here it should take care to notify the middleware back
 *                  with event MHC_API_SYSTEM_EVT_MEDIA_CONN_STOPPED_OK. It is
 *                  MUST.
 *  \param[in]    : event_payload - Event payload.
 *
 *  \return       : MHC_API_STATUS
 *
 *****************************************************************************/
MHC_API_STATUS MHC_TRIGGER_MediaConnectionUpdate (
                    MHC_PL_SESSION_MEDIA_CONN_CHANGED * event_payload )
{
    MHC_API_STATUS      return_status = MHC_API_STATUS_OK;
    MHC_MC_INFO *       mc_info = NULL;

    DIAG_DECLARE_FUNCTION("MHC_TRIGGER_MediaConnectionUpdate");
    DIAG_LOG_FN_ENTRY(MHC_TRACE_INFO);

    do
    {
        /* Parameter check */
        if (NULL == event_payload)
        {
            return_status = MHC_API_STATUS_INVALID_PARAMETER;
            DIAG_LOG_ERROR(MHC_TRACE_INFO,
                         ("Payload is NULL"));
            break;
        }

        DIAG_LOG_INFO(MHC_TRACE_INFO,
           ("media_connection: 0x%X media_connection_type: 0x%X new_state: 0x%X",
           event_payload->media_connection,
           event_payload->media_connection_type,
           event_payload->new_state));

        /* MHC takes action only for NOT OK state */
        if (event_payload->new_state == MHC_MEDIA_CONN_STATE_NOT_OK)
        {
            /* Remove this mc's notification nodes from all the client handles */
            MHC_CLIENT_RemoveClientNotificationInfo(event_payload->media_connection, NULL);

            /* Till we get empty mc slot */
            do
            {
                return_status = MHC_TRIGGER_McGetInfo (
                                        event_payload->media_connection,
                                        &mc_info );
                if (return_status != MHC_API_STATUS_OK)
                {
                    DIAG_LOG_ERROR(MHC_TRACE_INFO,
                        ("MHC_TRIGGER_McGetInfo() Failed for MC: 0x%X status:0x%x",
                        event_payload->media_connection,
                        return_status));
                    break;
                }
                /* Added proper check to avoid ERROR logs if ROOT session is absent */
                else if (NULL != mc_info)
                {
                    /* Needs to remove all service and root for this MC */
                    return_status = MHC_TRIGGER_McRemove (mc_info);
                    if (return_status != MHC_API_STATUS_OK)
                    {
                        DIAG_LOG_ERROR(MHC_TRACE_INFO,
                            ("MHC_TRIGGER_McRemove() Failed for MC: 0x%X status:0x%x",
                            event_payload->media_connection,
                            return_status));
                        break;
                    }
                }
            } while(NULL != mc_info);

            /* CQ 597338
             * Moved down the suspend activity after resetting root PID since MHC
             * SHOULD complete internal cleanup activities before notifiing clients.
             * Else, it leads to unprotected access of module info by client task
             * when MHC task update the same object.
             */
            /* Suspend all the sessions */
            return_status = MHC_SESSION_SuspendSessionsForClientAndMC (
                                MHC_API_INVALID_HANDLE,
                                event_payload->media_connection,
                                MHC_SESSION_FLAG_SUSPEND_XCONN_LOST);
            if (return_status != MHC_API_STATUS_OK)
            {
                DIAG_LOG_FATAL(MHC_TRACE_INFO,
                    ("MHC_SESSION_SuspendSessionsForMC() Failed for MC: 0x%X status:0x%x",
                    event_payload->media_connection,
                    return_status));
            }

            /*
             * destroy section filter manager(SFM) session, only if the
             * relevant mediaconnection goes down.
             */
            return_status = MHC_SFM_SessionDestroy(event_payload->media_connection);
            if (return_status != MHC_API_STATUS_OK)
            {
                DIAG_LOG_WARN(MHC_TRACE_INFO,
                    ("no SFM session exists to delete for MC: 0x%X status:0x%x",
                    event_payload->media_connection,
                    return_status));
            }
        }
    } while (false);

    DIAG_LOG_FN_EXIT(MHC_TRACE_INFO, return_status);
    return (return_status);
}

/******************************************************************************
 *  Function Name : MHCX_PmtUpdate
 *****************************************************************************/
 /*!
 *  \brief        : This function is used to get nofication from middleware
 *                  on PMT update.
 *
 *  \param[in]    : media_connection - Media connection.
 *  \param[in]    : media_connection_type - Media connection type.
 *  \param[in]    : pmt_data_length - length of PMT data being provided.
 *  \param[in]    : pmt_data - PMT data (raw)
 *  \param[in]    : pmt_version - PMT version acquired on the given media
 *                  connection.
 *
 *  \return       : MHC_API_STATUS
 *
 *****************************************************************************/
MHC_API_STATUS MHCX_PmtUpdate (
                    MHC_API_MEDIA_CONNECTION    media_connection,
                    MHC_MEDIA_CONN_TYPE         media_connection_type,
                    uint16_t                    pmt_data_length,
                    uint8_t *                   pmt_data,
                    uint8_t                     pmt_version )
{
    MHC_API_STATUS           return_status = MHC_API_STATUS_NOT_OK;
    MHC_PL_CLIENT_PMT_UPDATE pmt_update;

    DIAG_DECLARE_FUNCTION("MHCX_PmtUpdate");
    DIAG_LOG_FN_ENTRY(MHC_TRACE_INFO);

    DIAG_LOG_INFO(MHC_TRACE_INFO,
       ("media_connection: 0x%X media_connection_type: 0x%X "
       "pmt_data_length: 0x%X pmt_data: 0x%X pmt_version: 0x%X",
       media_connection, media_connection_type,
       pmt_data_length, pmt_data, pmt_version));

    pmt_update.media_connection =       media_connection;
    pmt_update.media_connection_type =  media_connection_type;
    pmt_update.pmt_version =            pmt_version;
    pmt_update.pmt_data_length =        pmt_data_length;

    /* Request for memory (size of pmt data) */
    return_status = MHC_MEM_POOL_AllocateMemory(
                        pmt_data_length,
                        &pmt_update.pmt_data_ptr);
    if (MHC_API_STATUS_OK != return_status)
    {
        DIAG_LOG_ERROR(MHC_TRACE_INFO,
            ("MHCP_Malloc failed for media_conn: 0x%X, type: 0x%X, ver: 0x%X len: 0x%X",
            media_connection,
            media_connection_type,
            pmt_version,
            pmt_data_length));
    }
    else
    {
        DIAG_LOG_PARAMS(MHC_TRACE_INFO,
            ("MHCP_Malloc success for media_conn: 0x%X, type: 0x%X, ver: 0x%X len: 0x%X tag: 0x%X",
            media_connection,
            media_connection_type,
            pmt_version,
            pmt_data_length,
            pmt_update.pmt_data_ptr));

        (void)memcpy(
                (uint8_t *)pmt_update.pmt_data_ptr,
                pmt_data,
                (size_t)(pmt_data_length));

        return_status = MHC_PostEventToMHC(
                          MHC_INT_EV_CLIENT_PMT_UPDATE,
                          &pmt_update,
                          sizeof(MHC_PL_CLIENT_PMT_UPDATE) );

    }

    DIAG_LOG_FN_EXIT(MHC_TRACE_INFO,return_status);
    return(return_status);
}
/******************************************************************************
 *  Function Name : MHC_TRIGGER_PmtUpdate
 *****************************************************************************/
 /*!
 *  \brief        : This function will create client/session/module for
 *                  acquiring root on extraction of mhc pid, which could be
 *                  acquired for the first time or if mhc pid is changed
 *                  accordingly on pmt update.
 *
 *  \param[in]    : payload MHC_PL_CLIENT_PMT_UPDATE contains:
 *                  media_connection - Media connection.
 *                  media_connection_type - Media connection type.
 *                  pmt_data_length - length of PMT data being provided.
 *                  pmt_data - PMT data(raw).
 *                  pmt_version - PMT version acquired on the given media
 *                  connection.
 *
 *  \return       : MHC_API_STATUS
 *
 *****************************************************************************/
MHC_API_STATUS MHC_TRIGGER_PmtUpdate (MHC_PL_CLIENT_PMT_UPDATE *  payload)
{
    MHC_API_APPLICATION_INFO    app_info;
    MHC_API_STATUS              return_status = MHC_API_STATUS_NOT_OK;
    MHC_MC_INFO *               mc_info = NULL;
    MHC_SERVICE_INFO *          service_info = NULL;
    MHC_ROOT_INFO *             new_root_info_list = NULL;
    uint16_t                    new_service_id = 0;
    bool                        free_flag = true; /* CQ 855558 */

    DIAG_DECLARE_FUNCTION("MHC_TRIGGER_PmtUpdate");
    DIAG_LOG_FN_ENTRY(MHC_TRACE_INFO);

    do
    {
        /* Parameter check */
        if (NULL == payload)
        {
            return_status = MHC_API_STATUS_INVALID_PARAMETER;
            DIAG_LOG_ERROR(MHC_TRACE_INFO,
                         ("Payload is NULL"));
            break;
        }

        DIAG_LOG_INFO(MHC_TRACE_INFO,
           ("media_connection: 0x%X media_connection_type: 0x%X "
           "pmt_data_length: 0x%X pmt_data: 0x%X pmt_version: 0x%X",
           payload->media_connection, payload->media_connection_type,
           payload->pmt_data_length, payload->pmt_data_ptr, payload->pmt_version));

        /*
         * Extract MHC root details from the PMT. This return memman tag
         * to the list of root info, if there are no root info than it shall
         * set out param to NULL. This function should written only unique
         * root pid value (avoid duplicate entries if any in the pmt).
         */
        return_status = MHC_TRIGGER_PMTExtractRootInformations (
                                    payload->pmt_data_ptr,
                                    payload->pmt_data_length,
                                    &new_service_id,
                                    &new_root_info_list );
        if (MHC_API_STATUS_OK != return_status )
        {
            DIAG_LOG_ERROR(MHC_TRACE_INFO,
                ("MHC_TRIGGER_PMTExtractRootInformations() failed for "
                "media_connection: 0x%X media_connection_type: 0x%X "
                "pmt_data_length: 0x%X pmt_data: 0x%X pmt_version: 0x%X",
                payload->media_connection, payload->media_connection_type,
                payload->pmt_data_length, payload->pmt_data_ptr, payload->pmt_version));
            break;
        }

        /* Check if root list is null */
        if (new_root_info_list == NULL)
        {
            /* Get MC info if available */
            return_status = MHC_TRIGGER_McGetInfo(
                                payload->media_connection,
                                &mc_info);
            if (return_status != MHC_API_STATUS_OK)
            {
                 DIAG_LOG_ERROR(MHC_TRACE_INFO,
                    ("MHC_TRIGGER_McGetInfo() failed for "
                    "media_connection: 0x%X media_connection_type: 0x%X "
                    "pmt_data_length: 0x%X pmt_data: 0x%X pmt_version: 0x%X",
                    payload->media_connection, payload->media_connection_type,
                    payload->pmt_data_length, payload->pmt_data_ptr, payload->pmt_version));
                break;
            }

            /* Check if MC is found */
            if (mc_info != NULL)
            {
                /* Get Service info if available */
                return_status = MHC_TRIGGER_ServiceGetInfo (
                                    mc_info,
                                    new_service_id,
                                    &service_info );
                if (return_status != MHC_API_STATUS_OK)
                {
                     DIAG_LOG_ERROR(MHC_TRACE_INFO,
                        ("MHC_TRIGGER_ServiceGetInfo() failed for "
                        "media_connection: 0x%X media_connection_type: 0x%X "
                        "pmt_data_length: 0x%X pmt_data: 0x%X pmt_version: 0x%X",
                        payload->media_connection, payload->media_connection_type,
                        payload->pmt_data_length, payload->pmt_data_ptr, payload->pmt_version));
                    break;
                }

                /* Check if service is found */
                if (service_info != NULL)
                {
                    /* Check and delete service for a given media conn */
                    return_status = MHC_TRIGGER_ServiceRemove (
                                        &(mc_info->service_info),
                                        service_info );
                    if (return_status != MHC_API_STATUS_OK)
                    {
                         DIAG_LOG_ERROR(MHC_TRACE_INFO,
                            ("MHC_TRIGGER_ServiceRemove() failed for "
                            "media_connection: 0x%X media_connection_type: 0x%X "
                            "pmt_data_length: 0x%X pmt_data: 0x%X pmt_version: 0x%X",
                            payload->media_connection, payload->media_connection_type,
                            payload->pmt_data_length, payload->pmt_data_ptr, payload->pmt_version));
                        break;
                    }

                    /* Check if there are no service than remove MC also */
                    if (mc_info->service_info == NULL)
                    {
                        return_status = MHC_TRIGGER_McRemove(mc_info);
                        if (return_status != MHC_API_STATUS_OK)
                        {
                             DIAG_LOG_ERROR(MHC_TRACE_INFO,
                                ("MHC_TRIGGER_McRemove() failed for "
                                "media_connection: 0x%X media_connection_type: 0x%X "
                                "pmt_data_length: 0x%X pmt_data: 0x%X pmt_version: 0x%X",
                                payload->media_connection, payload->media_connection_type,
                                payload->pmt_data_length, payload->pmt_data_ptr, payload->pmt_version));
                            break;
                        }
                    }
                }
            }

            /* CQ 858298 */
            /* Since PMT didn't find proper MHC data, send application not found
                to the clients when none of the PMTs of this media connection
                has the application and the app not found was not sent recently */
            app_info.media_connection = payload->media_connection;
            MHC_CLIENT_NotifyAppFoundNotFoundForAllClients (
                                     MHC_API_HANDLE_TYPE_CLIENT,
                                     MHC_CLIENT_NOTIFICATION_STATE_NOT_FOUND,
                                     &app_info,
                                     (bool)true);

            break;
        }

        /* Check if MC info available */
        return_status = MHC_TRIGGER_McGetInfo(
                            payload->media_connection,
                            &mc_info);
        if (return_status != MHC_API_STATUS_OK)
        {
             DIAG_LOG_ERROR(MHC_TRACE_INFO,
                ("MHC_TRIGGER_McGetInfo() failed for "
                "media_connection: 0x%X media_connection_type: 0x%X "
                "pmt_data_length: 0x%X pmt_data: 0x%X pmt_version: 0x%X",
                payload->media_connection, payload->media_connection_type,
                payload->pmt_data_length, payload->pmt_data_ptr, payload->pmt_version));
            break;
        }

        /* Check if new MC */
        if (mc_info == NULL)
        {
            /* MC info is not available case, so create new one. */
            return_status = MHC_TRIGGER_McAdd(
                                payload->media_connection,
                                &mc_info);
            if (return_status != MHC_API_STATUS_OK)
            {
                 DIAG_LOG_ERROR(MHC_TRACE_INFO,
                    ("MHC_TRIGGER_McAdd() failed for "
                    "media_connection: 0x%X media_connection_type: 0x%X "
                    "pmt_data_length: 0x%X pmt_data: 0x%X pmt_version: 0x%X",
                    payload->media_connection, payload->media_connection_type,
                    payload->pmt_data_length, payload->pmt_data_ptr, payload->pmt_version));
                break;
            }

            /* Set the service tag as null, as we need to add new service */
            service_info = NULL;
        }
        else
        {
            /* MC info available case, search for service. */
            return_status = MHC_TRIGGER_ServiceGetInfo (
                                mc_info,
                                new_service_id,
                                &service_info);
            if (return_status != MHC_API_STATUS_OK)
            {
                 DIAG_LOG_ERROR(MHC_TRACE_INFO,
                    ("MHC_TRIGGER_ServiceGetInfo() failed for "
                    "media_conn: 0x%X, type: 0x%X, ver: 0x%X, new_service_id: 0x%X",
                    payload->media_connection,
                    payload->media_connection_type,
                    payload->pmt_version,
                    new_service_id));
                break;
            }
        }

        /* Check if service tag is null, than create new one */
        if (service_info == NULL)
        {
            return_status = MHC_TRIGGER_ServiceAdd (
                                &(mc_info->service_info),
                                new_service_id,
                                &service_info);
            if (return_status != MHC_API_STATUS_OK)
            {
                 DIAG_LOG_ERROR(MHC_TRACE_INFO,
                    ("MHC_TRIGGER_ServiceAdd() failed for "
                    "media_conn: 0x%X, type: 0x%X, ver: 0x%X, new_service_id: 0x%X",
                    payload->media_connection,
                    payload->media_connection_type,
                    payload->pmt_version,
                    new_service_id));
                break;
            }
        }

         /* CQ 855558 */
        /* Need to free the pmt data for PMT version change also in failure case */
        if (service_info->pmt_data_ptr != NULL)
        {
            MHC_MEM_POOL_FreeMemory((void *)service_info->pmt_data_ptr);
            service_info->pmt_data_ptr = NULL;
        }

        /* Update the pmt data of the service */
        service_info->pmt_data_ptr = payload->pmt_data_ptr;

        free_flag = false;

        /* Check and remove the deleted root pid information */
        return_status = MHC_TRIGGER_ServiceUpdateRootsInfo (
                            payload->media_connection,
                            &(service_info->root_info),
                            &new_root_info_list );
        if (return_status != MHC_API_STATUS_OK)
        {
             DIAG_LOG_ERROR(MHC_TRACE_INFO,
                ("MHC_TRIGGER_ServiceUpdateRootsInfo() failed for "
                "media_conn: 0x%X, type: 0x%X, ver: 0x%X, new_service_id: 0x%X",
                payload->media_connection,
                payload->media_connection_type,
                payload->pmt_version,
                new_service_id));
            break;
        }
    } while(false);

    if(true == free_flag)
    {
        if ((NULL != payload) && (payload->pmt_data_ptr != NULL))
        {
            MHC_MEM_POOL_FreeMemory((void *)payload->pmt_data_ptr);
            payload->pmt_data_ptr = NULL;
        }
    }

    DIAG_LOG_FN_EXIT(MHC_TRACE_INFO,return_status);
    return (return_status);
}


/******************************************************************************
 *  Function Name : MHC_TRIGGER_FindApplication
 *****************************************************************************/
 /*!
 *  \brief          Finds an application is present or not in a media connection
 *
 *  \param[in]      client_info - Pointer to internal strucure of client info.
 *  \param[in]      root_info - Pointer to ROOT info.
 *  \param[out]     app_found - set to true if found else false
 *
 *  \return         MHC_API_STATUS.
 *
 *****************************************************************************/
MHC_API_STATUS MHC_TRIGGER_FindApplication(
                    MHC_INT_CLIENT_INFO *       client_info,
                    MHC_API_MEDIA_CONNECTION    media_connection,
                    bool *                      app_found )
{
    MHC_API_STATUS              return_status = MHC_API_STATUS_NOT_OK;
    MHC_INT_MODULE_INFO *       module_info = NULL;
    MHC_SERVICE_INFO *          serv_info_loop = NULL;
    MHC_ROOT_INFO *             root_info_loop = NULL;
    MHC_MC_INFO *               mc_info_loop = NULL;
    uint8_t *                   root_container_data = NULL;
    uint8_t *                   appln_list_sc_data = NULL;
    uint8_t *                   bin_rep_sc_data = NULL;
    uint16_t                    bin_rep_sc_length = 0;
    uint16_t                    appln_list_sc_length = 0;
    uint16_t                    bits_processed = 0;
    uint16_t                    app_index = 0;
    uint16_t                    app_name_offset = 0;
    uint8_t                     num_of_app = 0;

    DIAG_DECLARE_FUNCTION("MHC_TRIGGER_FindApplication");
    DIAG_LOG_FN_ENTRY(MHC_TRACE_INFO);

    do
    {
        *app_found = false;
        return_status = MHC_TRIGGER_McGetInfo(media_connection, &mc_info_loop);
        if (return_status != MHC_API_STATUS_OK)
        {
            DIAG_LOG_ERROR(MHC_TRACE_INFO,
                ("Failed to get MC info for media_connection: 0x%X status:0x%x",
                media_connection,
                return_status));
            break;
        }
        /* If Private section is not having root information then MC info is NULL */
        if(NULL == mc_info_loop)
        {
            break;
        }
        /* Browse through entire Serivce list (of the given MC) */
        serv_info_loop = mc_info_loop->service_info;
        while (serv_info_loop)
        {
            root_info_loop = serv_info_loop->root_info;
            while (root_info_loop)
            {
                /* Check for the required application */
                module_info = MHC_MODULE_GetModuleInfo(root_info_loop->module_handle);

                if( (NULL == module_info ) ||
                    (NULL == module_info->module_storage_ptr) ||
                    !MHC_IS_FLAG_SET(module_info->flag, MHC_MODULE_FLAG_ACQUIRED))
                {
                    return_status = MHC_API_STATUS_OK;
                    break;
                }

                root_container_data = (uint8_t *)module_info->module_storage_ptr;
                if (root_container_data == NULL)
                {
                    return_status = MHC_API_STATUS_NOT_OK;
                    DIAG_LOG_ERROR(MHC_TRACE_INFO,
                        ("root_container_data is failed"));
                    break;
                }

                return_status = MHC_CONTAINER_GetSCDataPtrByType(
                                       root_container_data,
                                       MHC_API_SC_TYPE_APPLICATION_LIST,
                                       &appln_list_sc_length,
                                       &appln_list_sc_data);
                if(MHC_API_STATUS_OK != return_status)
                {
                    return_status = MHC_API_STATUS_INVALID_PARAMETER;
                    DIAG_LOG_ERROR(MHC_TRACE_INFO,
                        ("Failed to get application list sc data. status:0x%0X",
                         return_status));
                    break;
                }

                return_status = MHC_CONTAINER_GetSCDataPtrByType(
                   root_container_data,
                   MHC_API_SC_TYPE_BINARY_REPOSITORY,
                   &bin_rep_sc_length,
                   &bin_rep_sc_data);
                if(MHC_API_STATUS_OK != return_status)
                {
                    return_status = MHC_API_STATUS_INVALID_PARAMETER;
                    DIAG_LOG_ERROR(MHC_TRACE_INFO,
                        ("Failed to get binary repository sc data. status:0x%0X",
                        return_status));
                    break;
                }

                bits_processed = 0;
                num_of_app = MHC_RetrieveByteFromData (
                                                appln_list_sc_data,
                                                &bits_processed );
                for (app_index = 0; app_index < num_of_app; app_index++ )
                {
                    app_name_offset = MHC_RetrieveShortFromData (
                                                appln_list_sc_data,
                                                &bits_processed );
                    if(strcmp(
                              (const char*)(  bin_rep_sc_data +
                                                app_name_offset ),
                              (const char*)   client_info->info.app_name)
                                    == 0)
                    {
                        *app_found = true;
                        break;
                    }
                    else
                    {
                        bits_processed = MHC_BITS_APPLICATION_ID +
                                            MHC_BITS_RESERVED_3 +
                                            MHC_BITS_COMPONENT_TAG_BIT +
                                            MHC_BITS_IN_THREE_NIBBLES +
                                            MHC_BITS_IN_BYTE;
                    }
                }

                if (*app_found == true)
                {
                    break;
                }

                root_info_loop = root_info_loop->next;
            }

            if (*app_found == true)
            {
                break;
            }
            serv_info_loop = serv_info_loop->next;
        }
    } while (false);

    DIAG_LOG_FN_EXIT(MHC_TRACE_INFO,return_status);
    return (return_status);
}
/******************************************************************************
 *  Function Name : MHC_TRIGGER_GetApplicationInfo
 *****************************************************************************/
 /*!
 *  \brief          This function will be used  to get the list of
 *                  media connections on which the application is
 *                  found by MHC. It provides the details of
 *                  the application information like id, block_size, pid,
 *                  root pid and root timeout.It notifies the client depending
 *                  on boolean notification value
 *
 *  \param[in]      client_handle - Handle to client.
 *  \param[in]      index_offset - from index offset to the app_info_count the
 *                  application is scanned for each of the media connection.
 *  \param[out]     app_info - Pointer to the list of application information
 *                      structure found for the given client application.
 *                      There will be one instance of this structure per
 *                      media connection. Caller needs to provide enough buffer
 *                      to hold the application information details per
 *                      media connection.
 *  \param[in]      num_of_app_info - This parameter will specify the number
 *                      of application information structure memory assigned by
 *                      the caller to the app_info parameter.
 *  \param[out]     total_app_info - Once MHC fills application information,
 *                      it would update this parameter with the actual number
 *                      of media connections on which client application
 *                      is found.
 *  \param[in]      notify_client - Boolean value to determine to notify or not.
 *
 *  \return         MHC_API_STATUS_OK,
 *                  MHC_API_STATUS_NOT_OK,
 *                  MHC_API_STATUS_MHC_NOT_INITIALIZED,
 *                  MHC_API_STATUS_INVALID_HANDLE.
 *                  MHC_API_STATUS_INVALID_PARAMETER
 *                  MHC_API_STATUS_BUFFER_INSUFFICIENT
 *
 *****************************************************************************/
MHC_API_STATUS MHC_TRIGGER_GetApplicationInfo (
                    MHC_API_HANDLE              client_handle,
                    uint16_t                    index_offset,
                    MHC_API_APPLICATION_INFO *  app_info,
                    uint8_t                     num_of_app_info,
                    uint8_t *                   total_app_info,
                    bool                        notify_client )

{
    MHC_API_STATUS            return_status = MHC_API_STATUS_OK;
    MHC_INT_CLIENT_INFO *     client_info;
    MHC_MC_INFO *             mc_info_loop = f_mc_info_head;
    MHC_SERVICE_INFO *        service_info_loop = NULL;
    MHC_ROOT_INFO *           root_info_loop = NULL;
    uint16_t                  index_count = 0;

    DIAG_DECLARE_FUNCTION("MHC_TRIGGER_GetApplicationInfo");
    DIAG_LOG_FN_ENTRY(MHC_TRACE_INFO);

    do
    {
        client_info = MHC_CLIENT_GetClientInfo(
                            client_handle,
                            MHC_CLIENT_STATE_INVALID);
        if (client_info == NULL)
        {
            return_status = MHC_API_STATUS_INVALID_PARAMETER;
            DIAG_LOG_ERROR(MHC_TRACE_INFO, ("Invalid client handle"));
            break;
        }

        DIAG_LOG_INFO(MHC_TRACE_INFO,
            ("Application_name: %s Client Handle: 0x%08X ",
            client_info->info.app_name, client_info->handle));

        /* Reset the total application found */
        *total_app_info = 0;

        /* Loop through the entire MC list */
        while (mc_info_loop != NULL)
        {
            DIAG_LOG_INFO(MHC_TRACE_INFO,("MC: media_conn: 0x%X "
                "service_info: 0x%X next: 0x%X",
                mc_info_loop->media_conn,
                mc_info_loop->service_info,
                mc_info_loop->next));

            if (mc_info_loop->service_info != NULL)
            {
                /* Loop through the entire service list */
                service_info_loop = mc_info_loop->service_info;
                while (service_info_loop != NULL)
                {
                    DIAG_LOG_INFO(MHC_TRACE_INFO,("SERVICE: service_id: 0x%X "
                        "pmt_data_ptr: 0x%X root_info: 0x%X next: 0x%X",
                        service_info_loop->service_id,
                        service_info_loop->pmt_data_ptr,
                        service_info_loop->root_info,
                        service_info_loop->next));

                    if (service_info_loop->root_info != NULL)
                    {
                        /* Loop through the entire MHC slot list */
                        root_info_loop = service_info_loop->root_info;
                        while (root_info_loop != NULL)
                        {
                            DIAG_LOG_INFO(MHC_TRACE_INFO,("ROOT: root_pid: 0x%X "
                                "session_handle: 0x%X module_handle: 0x%X next: 0x%X",
                                root_info_loop->root_pid,
                                root_info_loop->session_handle,
                                root_info_loop->module_handle,
                                root_info_loop->next));

                            return_status = MHC_TRIGGER_ExtractAppInfoAndNotify(
                                                client_info,
                                                index_offset,
                                                &index_count,
                                                num_of_app_info,
                                                notify_client,
                                                app_info,
                                                total_app_info,
                                                mc_info_loop,
                                                service_info_loop,
                                                root_info_loop);

                            if (return_status != MHC_API_STATUS_OK)
                            {
                                DIAG_LOG_FATAL(MHC_TRACE_INFO,("MHC_TRIGGER_ExtractAppInfoAndNotify() failed info for"
                                    "root_info_loop: 0x%X root_pid: 0x%X",
                                    root_info_loop, root_info_loop->root_pid));
                                break;
                            }
                            root_info_loop = root_info_loop->next;
                        }
                    }

                    if (return_status != MHC_API_STATUS_OK)
                    {
                        DIAG_LOG_FATAL(MHC_TRACE_INFO,("MHC_TRIGGER_ExtractApplicationInfo() failed info for"
                            "root_info_loop: 0x%X root_pid: 0x%X",
                            root_info_loop, root_info_loop->root_pid));
                        break;
                    }
                    service_info_loop = service_info_loop->next;
                }
            }

            if (return_status != MHC_API_STATUS_OK)
            {
                DIAG_LOG_FATAL(MHC_TRACE_INFO,("MHC_TRIGGER_ExtractApplicationInfo() failed info for"
                    "root_info_loop: 0x%X root_pid: 0x%X",
                    root_info_loop, root_info_loop->root_pid));
                break;
            }
            mc_info_loop = mc_info_loop->next;
        }
    } while (false);

    DIAG_LOG_INFO(MHC_TRACE_INFO,
                        ("Num Of Media connections found: 0x%X with status 0x%0X",
                        *total_app_info, return_status));
    DIAG_LOG_FN_EXIT(MHC_TRACE_INFO,return_status);

    return return_status;
}

/******************************************************************************
 *  Function Name : MHC_TRIGGER_ExtractAppInfoAndNotify
 *****************************************************************************/
 /*!
 *  \brief          This will search all the applications of given root pid.
 *                  This will also notify clients about app found / not found
 *                  based on notification param.
 *
 *  \param[in]      client_info - Pointer to internal strucure of client info.
 *  \param[in]      index_offset - From index offset to the app_info_count the
 *                  application is scanned for each of the media connection.
 *  \param[in/out]  index_count - Current index value in the traversal.
 *  \param[in]      num_of_app_info - This parameter will specify the number
 *                      of application information structure memory assigned by
 *                      the caller to the app_info parameter.
 *  \param[in]      notify_client - Boolean value to determine to notify or not.
 *  \param[out]     app_info - Pointer to the list of application information
 *                      structure found for the given client application.
 *                      There will be one instance of this structure per
 *                      media connection. Caller needs to provide enough buffer
 *                      to hold the application information details per
 *                      media connection.
 *  \param[out]     total_app_info - Once MHC fills application information,
 *                      it would update this parameter with the actual number
 *                      of media connections on which client application
 *                      is found.
 * \param[in]       mc_info - Pointer to MC info.
 * \param[in]       service_info - Pointer to Service info.
 * \param[in]       root_info - Pointer to ROOT info.
 *
 *  \return         MHC_API_STATUS.
 *
 *****************************************************************************/
static MHC_API_STATUS MHC_TRIGGER_ExtractAppInfoAndNotify (
                            MHC_INT_CLIENT_INFO *       client_info,
                            uint16_t                    index_offset,
                            uint16_t *                  index_count,
                            uint8_t                     num_of_app_info,
                            bool                        notify_client,
                            MHC_API_APPLICATION_INFO *  app_info,
                            uint8_t *                   total_app_info,
                            MHC_MC_INFO *               mc_info,
                            MHC_SERVICE_INFO *          service_info,
                            MHC_ROOT_INFO *             root_info )
{
    MHC_API_STATUS              return_status = MHC_API_STATUS_NOT_OK;
    MHC_INT_MODULE_INFO *       module_info;
    MHC_API_APPLICATION_INFO    local_app_info = {0};
    uint8_t *                   appln_list_sc_data;
    uint8_t *                   bin_rep_sc_data;
    uint16_t                    bin_rep_sc_length;
    uint16_t                    appln_list_sc_length;
    uint16_t                    bits_processed = 0;
    uint16_t                    app_index;
    uint16_t                    app_name_offset;
    uint8_t                     num_of_app;
    uint8_t                     component_tag_encoded;
    uint8_t                     component_tag;
    bool                        app_not_found = false;

    DIAG_DECLARE_FUNCTION("MHC_TRIGGER_ExtractAppInfoAndNotify");
    DIAG_LOG_FN_ENTRY(MHC_TRACE_INFO);

    do
    {
        module_info = MHC_MODULE_GetModuleInfo( root_info->module_handle );

        if( (NULL == module_info ) ||
            (NULL == module_info->module_storage_ptr) ||
            !MHC_IS_FLAG_SET(module_info->flag, MHC_MODULE_FLAG_ACQUIRED))
        {
            return_status = MHC_API_STATUS_OK;
            break;
        }

        return_status = MHC_CONTAINER_GetSCDataPtrByType(
                               (uint8_t *)module_info->module_storage_ptr,
                               MHC_API_SC_TYPE_APPLICATION_LIST,
                               &appln_list_sc_length,
                               &appln_list_sc_data);
        if(MHC_API_STATUS_OK != return_status)
        {
            return_status = MHC_API_STATUS_INVALID_PARAMETER;
            DIAG_LOG_ERROR(MHC_TRACE_INFO,
                ("Failed to get application list sc data. status:0x%0X",
                 return_status));
            break;
        }

        return_status = MHC_CONTAINER_GetSCDataPtrByType(
                           (uint8_t *)module_info->module_storage_ptr,
                           MHC_API_SC_TYPE_BINARY_REPOSITORY,
                           &bin_rep_sc_length,
                           &bin_rep_sc_data);
        if(MHC_API_STATUS_OK != return_status)
        {
            return_status = MHC_API_STATUS_INVALID_PARAMETER;
            DIAG_LOG_ERROR(MHC_TRACE_INFO,
                ("Failed to get binary repository sc data. status:0x%0X",
                return_status));
            break;
        }

        bits_processed = 0;
        num_of_app = MHC_RetrieveByteFromData (
                            appln_list_sc_data,
                            &bits_processed );
        for (app_index = 0; app_index < num_of_app; app_index++ )
        {
            app_name_offset = MHC_RetrieveShortFromData (
                                    appln_list_sc_data,
                                    &bits_processed );
            if(strcmp(
                      (const char*)(  bin_rep_sc_data +
                                        app_name_offset ),
                      (const char*)   client_info->info.app_name)
                            == 0)
            {
                if (*index_count >= index_offset &&
                    *total_app_info < num_of_app_info )
                {
                    DIAG_LOG_INFO(MHC_TRACE_INFO,
                                ("*total_app_info: 0x%X index_offset: 0x%X "
                                "*index_count: 0x%X num_of_app_info: 0x%X",
                                *total_app_info,index_offset, *index_count,
                                num_of_app_info));
                    local_app_info.media_connection = mc_info->media_conn;

                    /* Copy the application name in payload structure */
                    strcpy((char *)local_app_info.app_name,
                            (const char*)client_info->info.app_name);

                    local_app_info.app_id = MHC_RetrieveByteFromData (
                                                appln_list_sc_data,
                                                &bits_processed);

                    bits_processed += MHC_BITS_RESERVED_3;
                    component_tag_encoded = MHC_RetrieveByteBitsFromData(
                                                appln_list_sc_data,
                                                &bits_processed,
                                                MHC_BITS_COMPONENT_TAG_BIT);

                    local_app_info.app_block_size = MHC_RetrieveThreeNibblesFromData(
                                                        appln_list_sc_data,
                                                        &bits_processed);

                    local_app_info.root_pid = root_info->root_pid;

                    if(component_tag_encoded)
                    {
                        component_tag = MHC_RetrieveByteFromData(
                                            appln_list_sc_data,
                                            &bits_processed);

                        /* Parse the PMT to get app pid */
                        return_status = MHC_TRIGGER_FindAppPID (
                                            component_tag,
                                            service_info,
                                            &local_app_info.app_pid );
                    }
                    else
                    {
                        component_tag =
                                     MHC_API_INVALID_COMPONENT_TAG;
                        bits_processed += MHC_BITS_RESERVED_8;
                        local_app_info.app_pid =
                                          local_app_info.root_pid;
                    }

                    if(notify_client)
                    {
                        /* Check if the applicantion block is > 0,
                         * then it is found */
                        if (local_app_info.app_block_size > 0)
                        {
                            DIAG_LOG_INFO(MHC_TRACE_INFO,
                            ("Applicantion Found [%s] -> 0x%X.0x%X.0x%X.0x%X.0x%X.0x%X",
                                    local_app_info.app_name,
                                    local_app_info.media_connection,
                                    local_app_info.root_pid,
                                    local_app_info.root_timeout_in_ms,
                                    local_app_info.app_id,
                                    local_app_info.app_block_size,
                                    local_app_info.app_pid));


                            return_status = MHC_CLIENT_NotifyAppFoundNotFound (
                                    MHC_API_HANDLE_TYPE_CLIENT,
                                    MHC_CLIENT_GET_ARRAY_INDEX(client_info->handle),
                                    MHC_CLIENT_NOTIFICATION_STATE_FOUND,
                                    (MHC_API_TAG) &local_app_info,
                                    true,
                                    app_not_found);
                            if (MHC_API_STATUS_OK != return_status)
                            {
                                DIAG_LOG_ERROR(MHC_TRACE_INFO,
                                   ( "Not able to notify client for client"
                                    " handle: 0x%X",
                                    client_info->handle));
                                break;
                            }
                        }
                        else /* Application not found */
                        {
                            DIAG_LOG_INFO(MHC_TRACE_INFO,
                                 ("Applicantion Not Found [%s]",
                                local_app_info.app_name));

                            return_status = MHC_CLIENT_NotifyAppFoundNotFound (
                                    MHC_API_HANDLE_TYPE_CLIENT,
                                    MHC_CLIENT_GET_ARRAY_INDEX(client_info->handle),
                                    MHC_CLIENT_NOTIFICATION_STATE_NOT_FOUND,
                                    (MHC_API_TAG) &local_app_info,
                                    true,
                                    app_not_found);
                            if (MHC_API_STATUS_OK != return_status)
                            {
                                DIAG_LOG_ERROR(MHC_TRACE_INFO,
                                    ("Not able to notify client for"
                                    " client handle: 0x%X",
                                    client_info->handle));
                                break;
                            }
                        }
                    }
                    else if(NULL != app_info)
                    {
                        app_info[*total_app_info] = local_app_info;
                    }
                }
                else
                {
                    bits_processed = MHC_BITS_APPLICATION_ID +
                                        MHC_BITS_RESERVED_3 +
                                        MHC_BITS_COMPONENT_TAG_BIT +
                                        MHC_BITS_IN_THREE_NIBBLES +
                                        MHC_BITS_IN_BYTE;
                }
                (*index_count)++;
                (*total_app_info)++;
            }
            else
            {
                bits_processed = MHC_BITS_APPLICATION_ID +
                                    MHC_BITS_RESERVED_3 +
                                    MHC_BITS_COMPONENT_TAG_BIT +
                                    MHC_BITS_IN_THREE_NIBBLES +
                                    MHC_BITS_IN_BYTE;
            }
        }
    } while (false);

    DIAG_LOG_FN_EXIT(MHC_TRACE_INFO,return_status);
    return (return_status);
}

/******************************************************************************
 *  Function Name : MHC_TRIGGER_FindAppPID
 *****************************************************************************/
 /*!
 *  \brief          Extracts the application pid from PMT
 *
 *  \param[in]      component_tag
 *  \param[in]      media_connection
 *  \param[out]     app_pid
 *
 *  \return         MHC_API_STATUS_OK
 *
 *****************************************************************************/
MHC_API_STATUS MHC_TRIGGER_FindAppPID (
                    uint8_t                     component_tag,
                    MHC_SERVICE_INFO *          service_info,
                    uint16_t *                  app_pid )
{
    MHC_API_STATUS              return_status = MHC_API_STATUS_NOT_OK;
    MHC_PMT_DESCRIPTOR_HEAD     desc;
    MHC_PMT_HEADER              pmt_head;
    uint16_t                    es_info_length;
    uint16_t                    pmt_es_pid = MHC_PID_NOT_PRESENT;
    uint16_t                    bits_processed = 0;
    uint8_t                     pmt_stream_type;
    uint8_t                     new_component_tag;

    DIAG_DECLARE_FUNCTION("MHC_TRIGGER_FindAppPID");
    DIAG_LOG_FN_ENTRY(MHC_TRACE_INFO);

    do
    {
        if (service_info == NULL || app_pid == NULL)
        {
            return_status = MHC_API_STATUS_INVALID_PARAMETER;
            DIAG_LOG_ERROR(MHC_TRACE_INFO, ("One of the paramter is not valid "
             "service_info: 0x%X app_pid: 0x%X",
             service_info, app_pid));
            break;
        }

        if (service_info->pmt_data_ptr == NULL)
        {
            return_status = MHC_API_STATUS_INVALID_PARAMETER;
            DIAG_LOG_ERROR(MHC_TRACE_INFO, ("One of the paramter is not valid "
             "service_info: 0x%X pmt_data_ptr: 0x%X app_pid: 0x%X",
             service_info, service_info->pmt_data_ptr, app_pid));
            break;
        }

        /* Extracts the PMT header info such as end_of_section,service_id etc */
        MHC_TRIGGER_ExtractPmtHeader (
                service_info->pmt_data_ptr,
                &bits_processed,
                &pmt_head );
        bits_processed = pmt_head.end_of_program_info;
        while(bits_processed < pmt_head.end_of_section)
        {
            /* Get the stream type */
            pmt_stream_type = MHC_RetrieveByteFromData(
                                    service_info->pmt_data_ptr,
                                    &bits_processed);
            MHC_TRIGGER_ProcessEsHeader(
                service_info->pmt_data_ptr,
                &bits_processed,
                &pmt_es_pid,
                &es_info_length);
            if(MHC_PRIVATE_SECTIONS == pmt_stream_type)
            {
                while( (bits_processed < es_info_length) &&
                    (MHC_API_STATUS_OK != return_status) )
                {
                    /* Extracts the Desc header info such as void *,length & end of desc */
                    MHC_TRIGGER_ExtractDescriptorHeader(
                        service_info->pmt_data_ptr,
                        &bits_processed,
                        &desc);

                     DIAG_LOG_INFO(MHC_TRACE_INFO,
                         ("desc void * 0x%X", desc.tag));

                    /* Check whether the component void * present in root is
                     *   matching with the component void * in STREAM_IDENTIFIER
                     *  Desc void *.If it matches,then application pid is
                     *  the pmt es pid */
                    if((uint8_t)MHC_DESC_TAG_STREAM_IDENTIFIER == desc.tag)
                    {
                        new_component_tag = MHC_RetrieveByteFromData(
                                                service_info->pmt_data_ptr,
                                                &bits_processed);
                        if(component_tag == new_component_tag)
                        {
                            *app_pid = pmt_es_pid;
                            return_status = MHC_API_STATUS_OK;
                        }
                    }
                    bits_processed = desc.end_of_descriptor;
                }
            }
            bits_processed = es_info_length;
        }
    } while (false);

    DIAG_LOG_FN_EXIT(MHC_TRACE_INFO,return_status);
    return (return_status);
}

/******************************************************************************
 *  Function Name : MHC_TRIGGER_McAdd
 *****************************************************************************/
 /*!
 *  \brief        : Creates a new node for the given media connection. It is
 *                  assumed that the node with given media connection is not
 *                  available.
 *                  This function does not check for duplication.
 *
 *  \param[in]    : media_conn - Unique media connection.
 *  \param[out]   : mc_new_info - Pointer to the new MC info structure.
 *
 *  \changes      : f_mhc_slots_head
 *
 *  \return       : MHC_API_STATUS.
 *
 *****************************************************************************/
static MHC_API_STATUS MHC_TRIGGER_McAdd (
                            MHC_API_MEDIA_CONNECTION    media_conn,
                            MHC_MC_INFO **              mc_new_info )
{
    MHC_API_STATUS  return_status = MHC_API_STATUS_NOT_OK;

    DIAG_DECLARE_FUNCTION("MHC_TRIGGER_McAdd");
    DIAG_LOG_FN_ENTRY(MHC_TRACE_INFO);

    DIAG_LOG_INFO(MHC_TRACE_INFO,("media_conn: 0x%X mc_new_info: 0x%X",
            media_conn,
            mc_new_info));

    do
    {
        /* Parameter check */
        if (    (media_conn == MHC_API_INVALID_MEDIA_CONNECTION) ||
                (mc_new_info == NULL) )
        {
            return_status = MHC_API_STATUS_INVALID_PARAMETER;
            DIAG_LOG_ERROR(MHC_TRACE_INFO,("One or more invalid pameter for "
                "media_conn: 0x%X mc_new_info: 0x%X",
                media_conn, mc_new_info));
            break;
        }

        *mc_new_info = (MHC_MC_INFO *)MHC_FREE_LIST_Pop(&f_mc_free_list);
        if (*mc_new_info == NULL)
        {
            DIAG_LOG_ERROR(MHC_TRACE_INFO,("MHC_FREE_LIST_Pop() failed for "
                "media_conn: 0x%X mc_new_info: 0x%X",
                media_conn, mc_new_info));
            break;
        }
        (*mc_new_info)->media_conn = media_conn;

        /* Add this slot to the head of the list */
        (*mc_new_info)->next = f_mc_info_head;
        f_mc_info_head = (*mc_new_info);

        return_status = MHC_API_STATUS_OK;
    }while (false);

    DIAG_LOG_FN_EXIT(MHC_TRACE_INFO,return_status);

    return (return_status);
}

/******************************************************************************
 *  Function Name : MHC_TRIGGER_GetSlotInfo
 *****************************************************************************/
 /*!
 *  \brief        : Gets the mc info for the given media connection.
 *
 *  \param[in]    : media_conn - Unique media connection.
 *  \param[out]   : mhc_info - Pointer to MC info for the given media_conn.
 *
 *  \changes      : None.
 *
 *  \return       : MHC_API_STATUS.
 *
 *****************************************************************************/
static MHC_API_STATUS MHC_TRIGGER_McGetInfo (
                            MHC_API_MEDIA_CONNECTION    media_conn,
                            MHC_MC_INFO **              mc_info )
{
    MHC_API_STATUS      return_status = MHC_API_STATUS_NOT_OK;
    MHC_MC_INFO *       mc_info_loop = f_mc_info_head;

    DIAG_DECLARE_FUNCTION("MHC_TRIGGER_McGetInfo");
    DIAG_LOG_FN_ENTRY(MHC_TRACE_INFO);

    DIAG_LOG_INFO(MHC_TRACE_INFO,("media_conn: 0x%X mc_info: 0x%X", media_conn, mc_info));

    do
    {
        /* Parameter check */
        if (    (mc_info == NULL) ||
                (media_conn == MHC_API_INVALID_MEDIA_CONNECTION) )
        {
            return_status = MHC_API_STATUS_INVALID_PARAMETER;
            DIAG_LOG_ERROR(MHC_TRACE_INFO,("One or more invalid pameter for "
                "media_conn: 0x%X mc_info: 0x%X",
                media_conn, mc_info));
            break;
        }

        /* Reset the out param */
        *mc_info = NULL;

        /* Loop through the entire MC list */
        while (mc_info_loop != NULL)
        {
            if (mc_info_loop->media_conn == media_conn)
            {
                *mc_info = mc_info_loop;
                return_status = MHC_API_STATUS_OK;
                break;
            }
            else
            {
                mc_info_loop = mc_info_loop->next;
            }
        }

        /* Make the status OK, even if we dont find MC info as return value
         * will be set to NULL, so caller needs to check status as well as
         * out param value. */
        if (mc_info_loop == NULL)
        {
            return_status = MHC_API_STATUS_OK;
        }
    }while (false);

    DIAG_LOG_FN_EXIT(MHC_TRACE_INFO,return_status);
    return (return_status);
}

/******************************************************************************
 *  Function Name : MHC_TRIGGER_McRemove
 *****************************************************************************/
 /*!
 *  \brief        : Removes the given mc info along with all its services.
 *
 *  \param[in]    : mc_info - Pointer to MC info.
 *
 *  \changes      : None.
 *
 *  \return       : MHC_API_STATUS.
 *
 *****************************************************************************/
static MHC_API_STATUS MHC_TRIGGER_McRemove (
                                MHC_MC_INFO *   mc_info )
{
    MHC_API_STATUS          return_status = MHC_API_STATUS_NOT_OK;
    MHC_MC_INFO *           mc_info_loop = NULL;
    MHC_SERVICE_INFO *      service_info_loop = NULL;
    MHC_SERVICE_INFO *      service_info_loop_next = NULL;

    DIAG_DECLARE_FUNCTION("MHC_TRIGGER_McRemove");
    DIAG_LOG_FN_ENTRY(MHC_TRACE_INFO);

    do
    {
        if (mc_info == NULL)
        {
            return_status = MHC_API_STATUS_INVALID_PARAMETER;
            DIAG_LOG_ERROR(MHC_TRACE_INFO,
                ("Invalid parameter mc_info: 0x%X",
                mc_info));
            break;
        }

        /* Check and remove services of this mc */
        service_info_loop = mc_info->service_info;
        while (service_info_loop != NULL)
        {
            service_info_loop_next = service_info_loop->next;
            return_status = MHC_TRIGGER_ServiceRemove (
                                &(mc_info->service_info),
                                service_info_loop );
            if (return_status != MHC_API_STATUS_OK)
            {
                DIAG_LOG_ERROR(MHC_TRACE_INFO,("Could not remove service find given MC info "
                    "mc_info: 0x%X service_info_loop: 0x%X",
                    mc_info, service_info_loop));
                break;
            }
            else
            {
                service_info_loop = service_info_loop_next;
            }
        }

        /* If service not found than change the status */
        if (service_info_loop != NULL)
        {
            break;
        }

        /* Check if this is the first node in the list */
        if (mc_info == f_mc_info_head)
        {
            f_mc_info_head = mc_info->next;
        }
        else
        {
            /* Loop through the MC info nodes and update link list */
            mc_info_loop = f_mc_info_head;
            while (mc_info_loop != NULL)
            {
                if (mc_info_loop->next == mc_info)
                {
                    /* Update the link list */
                    mc_info_loop->next = mc_info->next;
                    break;
                }
                else
                {
                    mc_info_loop = mc_info_loop->next;
                }
            }
        }

        /* Add mc to free list */
        MHC_FREE_LIST_Push(&f_mc_free_list, (void *)mc_info, sizeof(MHC_MC_INFO));
        return_status = MHC_API_STATUS_OK;
    } while (false);

    DIAG_LOG_FN_EXIT(MHC_TRACE_INFO,return_status);
    return (return_status);
}

/******************************************************************************
 *  Function Name : MHC_TRIGGER_ServiceAdd
 *****************************************************************************/
 /*!
 *  \brief        : Creates a new node for the given service id. It is
 *                  assumed that the node with given service is not
 *                  available.
 *                  This function does not check for duplication.
 *
 *  \param[in/out]: service_info_head - Head of the service info.
 *  \param[in]    : new_service_id - New service ID.
 *  \param[out]   : service_info - Pointer to the new service info structure.
 *
 *  \changes      : None
 *
 *  \return       : MHC_API_STATUS.
 *
 *****************************************************************************/
static MHC_API_STATUS MHC_TRIGGER_ServiceAdd (
                            MHC_SERVICE_INFO **     service_info_head,
                            uint16_t                new_service_id,
                            MHC_SERVICE_INFO **     service_info )
{
    MHC_API_STATUS          return_status = MHC_API_STATUS_NOT_OK;

    DIAG_DECLARE_FUNCTION("MHC_TRIGGER_ServiceAdd");
    DIAG_LOG_FN_ENTRY(MHC_TRACE_INFO);

    DIAG_LOG_PARAMS(MHC_TRACE_INFO,("adding service id:0x%X",new_service_id));

    do
    {
        /* Check for parameter */
        if (    (service_info_head == NULL) ||
                (service_info == NULL) )
        {
            return_status = MHC_API_STATUS_INVALID_PARAMETER;
            DIAG_LOG_ERROR(MHC_TRACE_INFO,("One or more parameter invalid "
                "service_info_head: 0x%X service_info: 0x%X",
                service_info_head, service_info));
            break;
        }

        /* Reset the out param */
        *service_info = (MHC_SERVICE_INFO *)MHC_FREE_LIST_Pop(&f_service_free_list);
        if (*service_info == NULL)
        {
            DIAG_LOG_ERROR(MHC_TRACE_INFO,("MHC_FREE_LIST_Pop() failed for "
                "new_service_id: 0x%X",
                new_service_id));
            break;
        }
        (*service_info)->service_id = new_service_id;

        /* Add this slot to the head of the list */
        (*service_info)->next = *service_info_head;
        *service_info_head = *service_info;

        return_status = MHC_API_STATUS_OK;
    } while (false);

    DIAG_LOG_FN_EXIT(MHC_TRACE_INFO,return_status);
    return(return_status);
}

/******************************************************************************
 *  Function Name : MHC_TRIGGER_ServiceGetInfo
 *****************************************************************************/
 /*!
 *  \brief        : Gets the service information for the given serice ID.
 *
 *  \param[in]    : mc_info - MC info.
 *  \param[in]    : service_id - Service id to be searched.
 *  \param[out]   : service_info - Pointer to the found service info structure.
 *
 *  \changes      : None.
 *
 *  \return       : MHC_API_STATUS.
 *
 *****************************************************************************/
static MHC_API_STATUS MHC_TRIGGER_ServiceGetInfo (
                            MHC_MC_INFO *           mc_info,
                            uint16_t                service_id,
                            MHC_SERVICE_INFO **     service_info )
{
    MHC_API_STATUS      return_status = MHC_API_STATUS_NOT_OK;
    MHC_SERVICE_INFO *  service_info_loop = NULL;

    DIAG_DECLARE_FUNCTION("MHC_TRIGGER_ServiceGetInfo");
    DIAG_LOG_FN_ENTRY(MHC_TRACE_INFO);

    do
    {
        /* Validate the parameter */
        if ( (mc_info == NULL) ||
             (service_info == NULL) )
        {
            return_status = MHC_API_STATUS_INVALID_PARAMETER;
            DIAG_LOG_ERROR(MHC_TRACE_INFO,("One or more parameter invalid "
                "mc_info: 0x%X service_id: 0x%X service_info: 0x%X",
                mc_info, service_id, service_info));
            break;
        }

        /* Reset the out param */
        *service_info = NULL;

        /* Loop through the entire service list */
        service_info_loop = mc_info->service_info;
        while (service_info_loop != NULL)
        {
            if (service_info_loop->service_id == service_id)
            {
                *service_info = service_info_loop;
                return_status = MHC_API_STATUS_OK;
                break;
            }
            else
            {
                service_info_loop = service_info_loop->next;
            }
        }
        /* Could not find the service so change the status */
        if (service_info_loop == NULL)
        {
            return_status = MHC_API_STATUS_OK;
        }
    }while (false);

    DIAG_LOG_FN_EXIT(MHC_TRACE_INFO,return_status);
    return (return_status);
}

/******************************************************************************
 *  Function Name : MHC_TRIGGER_ServiceRemove
 *****************************************************************************/
 /*!
 *  \brief        : Removes the given service along with all root data.
 *
 *  \param[in]    : service_info_head - Pointer to head of service info.
 *  \param[in]    : service_info - Service info to be removed.
 *
 *  \changes      : None.
 *
 *  \return       : MHC_API_STATUS.
 *
 *****************************************************************************/
static MHC_API_STATUS MHC_TRIGGER_ServiceRemove (
                                MHC_SERVICE_INFO **     service_info_head,
                                MHC_SERVICE_INFO *      service_info )
{
    MHC_API_STATUS          return_status = MHC_API_STATUS_NOT_OK;
    MHC_SERVICE_INFO *      service_info_loop = NULL;
    MHC_ROOT_INFO *         root_info_loop = NULL;
    MHC_ROOT_INFO *         root_info_loop_next = NULL;

    DIAG_DECLARE_FUNCTION("MHC_TRIGGER_ServiceRemove");
    DIAG_LOG_FN_ENTRY(MHC_TRACE_INFO);

    do
    {
        /* Validate the parameter */
        if (service_info_head == NULL || service_info == NULL)
        {
            return_status = MHC_API_STATUS_INVALID_PARAMETER;
            DIAG_LOG_ERROR(MHC_TRACE_INFO,("One or more parameter invalid "
                "service_info_head: 0x%X service_info: 0x%X",
                service_info_head, service_info));
            break;
        }

        /* Remove all the roots of this service */
        root_info_loop = service_info->root_info;
        while (root_info_loop != NULL)
        {
            root_info_loop_next = root_info_loop->next;
            return_status = MHC_TRIGGER_RootRemove(
                                &(service_info->root_info),
                                root_info_loop);
            if (return_status != MHC_API_STATUS_OK)
            {
                DIAG_LOG_ERROR(MHC_TRACE_INFO,("Could not remove root for given service info "));
                break;
            }
            else
            {
                root_info_loop = root_info_loop_next;
            }
        }

        /* Not traversed completely, there might be some error. */
        if (root_info_loop != NULL)
        {
            break;
        }

        /* Check if given service is first node */
        if (*service_info_head == service_info)
        {
            *service_info_head = service_info->next;
        }
        else
        {
            service_info_loop = *service_info_head;
            while (service_info_loop != NULL)
            {
                if (service_info_loop->next == service_info)
                {
                    service_info_loop->next = service_info->next;
                    break;
                }
                else
                {
                    service_info_loop = service_info_loop->next;
                }
            }
        }

        /* CQ 855558 */
        /* Freeing pmt data pointer */
        if (service_info->pmt_data_ptr != NULL)
        {
            MHC_MEM_POOL_FreeMemory((void *)service_info->pmt_data_ptr);
            service_info->pmt_data_ptr = NULL;
        }

        /* Push service node back to free list */
        MHC_FREE_LIST_Push(&f_service_free_list, (void *)service_info, sizeof(MHC_SERVICE_INFO));
        return_status = MHC_API_STATUS_OK;
    }while (false);

    DIAG_LOG_FN_EXIT(MHC_TRACE_INFO,return_status);
    return (return_status);
}

/******************************************************************************
 *  Function Name : MHC_TRIGGER_ServiceUpdateRootsInfo
 *****************************************************************************/
 /*!
 *  \brief        : This function does:
 *                      1. Delete all the roots removed in new list.
 *                      2. Add new ROOT pid present in new list.
 *                      3. Update the root info head.
 *
 *  \param[in]    : media_connection - Media connection.
 *  \param[in/out]: root_info_head - Head of the current root list.
 *  \param[in/out]: new_root_info_head - Head of the new root list.
 *
 *  \changes      : None.
 *
 *  \return       : MHC_API_STATUS.
 *
 *****************************************************************************/
static MHC_API_STATUS MHC_TRIGGER_ServiceUpdateRootsInfo (
                            MHC_API_MEDIA_CONNECTION    media_connection,
                            MHC_ROOT_INFO **            root_info_head,
                            MHC_ROOT_INFO **            new_root_info_head )
{
    MHC_API_STATUS          return_status = MHC_API_STATUS_NOT_OK;
    MHC_ROOT_INFO *         root_info_loop = NULL;
    MHC_ROOT_INFO *         root_info_loop_next = NULL;
    MHC_ROOT_INFO *         root_info = NULL;

    DIAG_DECLARE_FUNCTION("MHC_TRIGGER_ServiceUpdateRootsInfo");
    DIAG_LOG_FN_ENTRY(MHC_TRACE_INFO);

    do
    {
        if (    (media_connection == MHC_API_INVALID_MEDIA_CONNECTION) ||
                (root_info_head == NULL) ||
                (new_root_info_head == NULL) )
        {
            return_status = MHC_API_STATUS_INVALID_PARAMETER;
            DIAG_LOG_ERROR(MHC_TRACE_INFO,("One or more parameter invalid "
                "media_connection: 0x%X root_info_head: 0x%X new_root_info_head: 0x%X",
                media_connection, root_info_head, new_root_info_head));
            break;
        }

        /* Remove the root which are not present in new list, this will free
         * section filter request by disabling unwanted root request, next
         * loop will add new root pid in the list */
        root_info_loop = *root_info_head;
        while (root_info_loop != NULL)
        {
            DIAG_LOG_INFO(MHC_TRACE_INFO,("INFO: root_pid: 0x%X "
                "session_handle: 0x%X module_handle: 0x%X next: 0x%X",
                root_info_loop->root_pid,
                root_info_loop->session_handle,
                root_info_loop->module_handle,
                root_info_loop->next));
            root_info_loop_next = root_info_loop->next;

            /* Check if root pid is present in new list */
            return_status = MHC_TRIGGER_RootGetInfo (
                                *new_root_info_head,
                                root_info_loop->root_pid,
                                &root_info );
            if (return_status != MHC_API_STATUS_OK)
            {
                DIAG_LOG_ERROR(MHC_TRACE_INFO,(
                    "MHC_TRIGGER_RootGetInfo() failed for "
                    "new_root_info_head: 0x%X root_pid: 0x%X",
                    new_root_info_head,
                    root_info_loop->root_pid));
                break;
            }
            else if (root_info == NULL)
            {
                /* Given root pid is not present in new list, so remove it. */
                return_status = MHC_TRIGGER_RootRemove (
                                    root_info_head,
                                    root_info_loop );
                if (return_status != MHC_API_STATUS_OK)
                {
                    DIAG_LOG_FATAL(MHC_TRACE_INFO,
                        ("MHC_TRIGGER_RootRemove() failed for pid 0x%X",
                        root_info_loop->root_pid));
                    break;
                }

                /* CQ: 893603 */
                /* Notify those client with app_not_found to those got removed
                from Root Container, & suspend the session */
                return_status = MHC_Client_NotifyNotFoundAndSuspendSession(
                                            media_connection);
                if (return_status != MHC_API_STATUS_OK)
                {
                    DIAG_LOG_ERROR(MHC_TRACE_INFO,
                        ("MHC_Client_NotifyNotFoundAndSuspendSession Failed"));
                    break;
                }

            }
            else
            {
                /* Given root pid is already present in the service list, so
                 * remove it from the new list (this will avoid unecessary traversal
                 * for the new loop */
                 return_status = MHC_TRIGGER_RootRemove (
                                    new_root_info_head,
                                    root_info );
                if (return_status != MHC_API_STATUS_OK)
                {
                    DIAG_LOG_FATAL(MHC_TRACE_INFO,
                        ("MHC_TRIGGER_RootRemove() failed for pid 0x%X",
                        root_info_loop->root_pid));
                    break;
                }
            }

            /* Update the next tags */
            root_info_loop = root_info_loop_next;
        }

        /* Loop through the entire new root list and add all this info to the
         * given service, in previous loop we would have removed all the root
         * info node which were present in the current list. So there is no
         * check required, we need add all this root nodes to the existing
         * service. */
        root_info_loop = *new_root_info_head;
        while (root_info_loop != NULL)
        {
            DIAG_LOG_INFO(MHC_TRACE_INFO,("INFO: root_pid: 0x%X "
                "session_handle: 0x%X module_handle: 0x%X next: 0x%X",
                root_info_loop->root_pid,
                root_info_loop->session_handle,
                root_info_loop->module_handle,
                root_info_loop->next));
            root_info_loop_next = root_info_loop->next;

            /* Add this root node to the list */
            return_status = MHC_TRIGGER_RootAdd (
                                root_info_head,
                                root_info_loop->root_pid,
                                &root_info );
            if (return_status != MHC_API_STATUS_OK)
            {
                DIAG_LOG_ERROR(MHC_TRACE_INFO,(
                    "MHC_TRIGGER_RootAdd() failed for "
                    "root_info_head: 0x%X root_pid: 0x%X",
                    root_info_head,
                    root_info_loop->root_pid));
                break;
            }

            /* Enable the session and modules for this ROOT node */
            return_status = MHC_TRIGGER_RootEnableAcquisition (
                                    media_connection,
                                    root_info );
            if (return_status != MHC_API_STATUS_OK)
            {
                DIAG_LOG_ERROR(MHC_TRACE_INFO,(
                    "MHC_TRIGGER_RootEnableAcquisition() failed for "
                    "root_info_head: 0x%X root_pid: 0x%X root_info: 0x%X",
                    root_info_head,
                    root_info_loop->root_pid,
                    root_info));
                break;
            }

            /* Given root pid is added to the service list, so
             * remove it from the new list. */
            return_status = MHC_TRIGGER_RootRemove (
                                new_root_info_head,
                                root_info_loop );
            if (return_status != MHC_API_STATUS_OK)
            {
                DIAG_LOG_FATAL(MHC_TRACE_INFO,
                    ("MHC_TRIGGER_RootRemove() failed for pid 0x%X",
                    root_info_loop->root_pid));
                break;
            }

            /* Update the next tags */
            root_info_loop = root_info_loop_next;
        }


        /* Check new root is NULL than nothing to do just return OK */
        if (*new_root_info_head == NULL)
        {
            return_status = MHC_API_STATUS_OK;
        }
        else
        {
            return_status = MHC_API_STATUS_NOT_OK;
        }
    } while (false);

    DIAG_LOG_FN_EXIT(MHC_TRACE_INFO,return_status);
    return (return_status);
}

/******************************************************************************
 *  Function Name : MHC_TRIGGER_ServiceGetInfoByModuleHandle
 *****************************************************************************/
 /*!
 *  \brief        : It does:
 *                      1. Get the MC info by using Media Connection
 *                      2. Get the Service info by using Module Handle
 *
 *  \param[in]    :media_conn - Media Connection value.
 *  \param[in]   : module_handle - Module handle for which Service info
 *                  need to requested.
 *  \param[out]   : service_info - Service Info for given module_handle.
 *
 *  \return       : MHC_API_STATUS
 *
 *****************************************************************************/
MHC_API_STATUS MHC_TRIGGER_ServiceGetInfoByModuleHandle (
                        MHC_API_MEDIA_CONNECTION    media_conn,
                        MHC_API_HANDLE              module_handle,
                        MHC_SERVICE_INFO**          service_info)
{
    MHC_API_STATUS          return_status       = MHC_API_STATUS_NOT_OK;
    MHC_MC_INFO *           mc_info             = NULL;
    MHC_SERVICE_INFO *      service_info_loop   = NULL;
    MHC_ROOT_INFO *         root_info           = NULL;

    DIAG_DECLARE_FUNCTION("MHC_TRIGGER_ServiceGetInfoByModuleHandle");
    DIAG_LOG_FN_ENTRY(MHC_TRACE_INFO);

    do
    {
        if (MHC_API_INVALID_MEDIA_CONNECTION == media_conn)
        {
            return_status = MHC_API_STATUS_INVALID_PARAMETER;
            DIAG_LOG_ERROR(MHC_TRACE_INFO,("One or more parameter invalid "
                "media_conn: 0x%X module_handle: 0x%X",
                media_conn, module_handle));
            break;
        }

        /* Get MC info if available */
        return_status = MHC_TRIGGER_McGetInfo(
                            media_conn,
                            &mc_info);
        if (return_status != MHC_API_STATUS_OK)
        {
             DIAG_LOG_ERROR(MHC_TRACE_INFO,
                ("failed to get Media connection info for media_conn: 0x%X "
                "module_handle: 0x%X",
                media_conn, module_handle));
            break;
        }

        /* Initialise return value to NULL */
        *service_info = NULL;

        if(NULL != mc_info)
        {
             /* Loop through the entire service list */
            service_info_loop = mc_info->service_info;

            while (service_info_loop != NULL)
            {
                return_status =  MHC_TRIGGER_RootGetInfoByModuleHandle (
                                            service_info_loop,
                                            module_handle,
                                            &root_info);
                if((MHC_API_STATUS_OK == return_status) &&
                   (NULL != root_info))
                {
                        /* Service info Acquired */
                        *service_info = service_info_loop;
                        DIAG_LOG_INFO(MHC_TRACE_INFO,
                        ("Service info Acquired for media_conn: 0x%X "
                        "module_handle: 0x%X", media_conn, module_handle));
                        break;
                 }

               service_info_loop = service_info_loop->next;
            }
        }
        else
        {
            return_status = MHC_API_STATUS_NOT_OK;
            DIAG_LOG_ERROR(MHC_TRACE_INFO,
               ("- get service info failed because mc_info is NULL "));
        }
    }while(false);

    DIAG_LOG_FN_EXIT(MHC_TRACE_INFO,return_status);
    return (return_status);
}

/******************************************************************************
 *  Function Name : MHC_TRIGGER_RootAdd
 *****************************************************************************/
 /*!
 *  \brief        : This function add a new root info to the given list.
 *                  It does not check for duplication.
 *
 *  \param[in/out]: root_info_head - Head of root list to which new root info
 *                  needs to be added. This cannot be null.
 *  \param[in]    : new_root_pid - New root pid.
 *  \param[out]   : root_info - Pointer to root info.
 *
 *  \return       : MHC_API_STATUS
 *
 *****************************************************************************/
static MHC_API_STATUS MHC_TRIGGER_RootAdd (
                            MHC_ROOT_INFO **        root_info_head,
                            uint16_t                new_root_pid,
                            MHC_ROOT_INFO **        root_info )
{
    MHC_API_STATUS          return_status = MHC_API_STATUS_NOT_OK;

    DIAG_DECLARE_FUNCTION("MHC_TRIGGER_RootAdd");
    DIAG_LOG_FN_ENTRY(MHC_TRACE_INFO);

    do
    {
        /* Check for parameter */
        if (root_info_head == NULL || root_info == NULL)
        {
            return_status = MHC_API_STATUS_INVALID_PARAMETER;
            DIAG_LOG_ERROR(MHC_TRACE_INFO,("One or more parameter invalid "
                "root_info_head: 0x%X new_root_pid: 0x%X root_info: 0x%X",
                root_info_head, new_root_pid, root_info));
            break;
        }

        /* Get free node */
        *root_info = (MHC_ROOT_INFO *)MHC_FREE_LIST_Pop(&f_root_free_list);
        if (*root_info == NULL)
        {
            DIAG_LOG_ERROR(MHC_TRACE_INFO,("MHC_FREE_LIST_Pop() failed for "
                "new_root_pid: 0x%X",
                new_root_pid));
            break;
        }
        (*root_info)->root_pid = new_root_pid;

        /* Add this to the head of the list */
        (*root_info)->next = *root_info_head;
        *root_info_head = *root_info;

        return_status = MHC_API_STATUS_OK;
    } while (false);

    DIAG_LOG_FN_EXIT(MHC_TRACE_INFO,return_status);
    return(return_status);
}

/******************************************************************************
 *  Function Name : MHC_TRIGGER_RootGetInfo
 *****************************************************************************/
 /*!
 *  \brief        : Gets the root information for the given mhc pid and root
 *                  list.
 *
 *  \param[in]    : root_list_head - Pointer to the head of root list.
 *  \param[in]    : root_pid - ROOT  PID to be searched.
 *  \param[out]   : root_info - Pointer to the found root info node.
 *                      It will be set to NULL, if not root info is found for
 *                      given pid.
 *
 *  \changes      : None.
 *
 *  \return       : MHC_API_STATUS.
 *
 *****************************************************************************/
static MHC_API_STATUS MHC_TRIGGER_RootGetInfo (
                            MHC_ROOT_INFO *         root_info_head,
                            uint16_t                root_pid,
                            MHC_ROOT_INFO **        root_info )
{
    MHC_API_STATUS      return_status = MHC_API_STATUS_NOT_OK;
    MHC_ROOT_INFO *     root_info_loop = NULL;

    DIAG_DECLARE_FUNCTION("MHC_TRIGGER_RootGetInfo");
    DIAG_LOG_FN_ENTRY(MHC_TRACE_INFO);

    do
    {
        /* Validate the parameter */
        if (root_info == NULL)
        {
            return_status = MHC_API_STATUS_INVALID_PARAMETER;
            DIAG_LOG_ERROR(MHC_TRACE_INFO,("One or more parameter invalid "
                "root_info_head: 0x%X root_pid: 0x%X root_info: 0x%X",
                root_info_head, root_pid, root_info));
            break;
        }

        /* Reset the out param */
        *root_info = NULL;

        /* Loop through the entire MHC slot list */
        root_info_loop = root_info_head;
        while (root_info_loop != NULL)
        {
            if (root_info_loop->root_pid == root_pid)
            {
                *root_info = root_info_loop;
                return_status = MHC_API_STATUS_OK;
                break;
            }
            else
            {
                root_info_loop = root_info_loop->next;
            }
        }

        /* Could not find the root so change the status */
        if (root_info_loop == NULL)
        {
            return_status = MHC_API_STATUS_OK;
        }
    }while (false);

    DIAG_LOG_FN_EXIT(MHC_TRACE_INFO,return_status);
    return (return_status);
}

/******************************************************************************
 *  Function Name : MHC_TRIGGER_RootEnableAcquisition
 *****************************************************************************/
 /*!
 *  \brief        : Creates session and module to acquire ROOT for the given
 *                  root info.
 *
 *  \param[in]    : media_connection - Media connection.
 *  \param[in]    : root_info - Pointer to the root info node.
 *
 *  \changes      : None.
 *
 *  \return       : MHC_API_STATUS.
 *
 *****************************************************************************/
static MHC_API_STATUS MHC_TRIGGER_RootEnableAcquisition (
                                MHC_API_MEDIA_CONNECTION    media_connection,
                                MHC_ROOT_INFO *             root_info )
{
    MHC_API_STATUS          return_status = MHC_API_STATUS_NOT_OK;
    MHC_API_SESSION_INFO    session_info;
    MHC_API_MODULE_INFO     module_info;
    MHC_INT_MODULE_INFO *   module_info_pointer = NULL;

    DIAG_DECLARE_FUNCTION("MHC_TRIGGER_RootEnableAcquisition");
    DIAG_LOG_FN_ENTRY(MHC_TRACE_INFO);

    do
    {
        if (    (media_connection == MHC_API_INVALID_MEDIA_CONNECTION) ||
                (root_info == NULL) )
        {
            return_status = MHC_API_STATUS_INVALID_PARAMETER;
            DIAG_LOG_ERROR(MHC_TRACE_INFO,("One or more parameter invalid "
                "media_connection: 0x%X root_info: 0x%X",
                media_connection, root_info));
            break;
        }

        /* Check for root pid value */
        if (root_info->root_pid == 0)
        {
            return_status = MHC_API_STATUS_INVALID_PARAMETER;
            DIAG_LOG_ERROR(MHC_TRACE_INFO,("Invalid root pid for "
                "media_connection: 0x%X root_info: 0x%X root_info->root_pid: 0x%X",
                media_connection, root_info, root_info->root_pid));
            break;
        }

        memset(&session_info, 0, sizeof(MHC_API_SESSION_INFO));
        /* Create a new session using root client */
        session_info.app_id = MHC_ROOT_APPLICATION_ID;
        session_info.app_pid = root_info->root_pid;
        session_info.max_open_files = 0;
        session_info.media_connection = media_connection;
        MHC_RESET_FLAG(session_info.flags,
                           (uint32_t)MHC_API_SESSION_FLAG_ACQUIRE_AC);

        return_status = MHC_API_SESSION_CreateSession (
                            f_mhc_core_client_handle,
                            &(root_info->session_handle),
                            &session_info );
        if (MHC_API_STATUS_OK != return_status)
        {
            DIAG_LOG_ERROR(MHC_TRACE_INFO,
                ("MHC_API_SESSION_CreateSession() failed for media_conn: 0x%X,"
                "root_info: 0x%X root_info->root_pid: 0x%X",
                media_connection, root_info, root_info->root_pid));
            break;
        }

        module_info.module_id               = MHC_ROOT_APPL_MODULE_ID; /* root container module id is 0 */
        module_info.size.lsb                = 0; /* size unknown */
        module_info.size.msb                = 0; /* size unknown */
        module_info.block_size              = 0; /* block size unknown */
        module_info.section_timeout_in_ms   = 0;
        module_info.total_timeout_in_ms     =
                           MHC_API_DEFAULT_MODULE_TIMEOUT; /* 1 Min */
        module_info.storage_type            =
                        MHC_API_MODULE_STORAGE_TYPE_RAM;

        return_status = MHC_API_MODULE_OpenModule(
                                root_info->session_handle,
                                &(root_info->module_handle),
                                &module_info);
        if (MHC_API_STATUS_OK != return_status )
        {
            DIAG_LOG_ERROR(MHC_TRACE_INFO,
                ("MHC_API_MODULE_OpenModule() failed for session_handle: 0x%X,"
                "with status: 0x%X",
                root_info->session_handle,
                return_status));
            break;
        }

        /* Set flag to MHC_REQUEST to process root internally*/
        module_info_pointer = MHC_MODULE_GetModuleInfo( root_info->module_handle );
        if (module_info_pointer == NULL )
        {
            return_status = MHC_API_STATUS_INVALID_HANDLE;
            DIAG_LOG_ERROR(MHC_TRACE_INFO,
                ("MHC_MODULE_GetModuleInfo() failed for module_handle: 0x%X,"
                "with status: 0x%X",
                root_info->module_handle,
                return_status));
            break;
        }

        MHC_SET_FLAG(module_info_pointer->flag, MHC_MODULE_FLAG_INTERNAL);
    } while (false);

    DIAG_LOG_FN_EXIT(MHC_TRACE_INFO,return_status);
    return (return_status);
}

/******************************************************************************
 *  Function Name : MHC_TRIGGER_RootRemove
 *****************************************************************************/
 /*!
 *  \brief        : Removes the given root along with all session & module data.
 *
 *  \param[in]    : root_info_head - Pointer to head of root info.
 *  \param[in]    : root_info - Root info to be removed.
 *
 *  \changes      : None.
 *
 *  \return       : MHC_API_STATUS.
 *
 *****************************************************************************/
static MHC_API_STATUS MHC_TRIGGER_RootRemove (
                            MHC_ROOT_INFO **  root_info_head,
                            MHC_ROOT_INFO *   root_info )
{
    MHC_API_STATUS          return_status = MHC_API_STATUS_NOT_OK;
    MHC_ROOT_INFO *         root_info_loop = NULL;
    MHC_INT_SESSION_INFO *  session_info = NULL;

    DIAG_DECLARE_FUNCTION("MHC_TRIGGER_RootRemove");
    DIAG_LOG_FN_ENTRY(MHC_TRACE_INFO);

    do
    {
        /* Parameter check */
        if (root_info_head == NULL || root_info == NULL)
        {
            return_status = MHC_API_STATUS_INVALID_PARAMETER;
            DIAG_LOG_ERROR(MHC_TRACE_INFO,("Invalid parameter "
                "root_info_head: 0x%X root_info: 0x%X",
                root_info_head, root_info));
            break;
        }

        /* Check and destroy session */
        if (root_info->session_handle != MHC_API_INVALID_HANDLE)
        {
            /* Get session info */
            session_info = MHC_SESSION_GetSessionInfo(
                                root_info->session_handle,
                                MHC_SESSION_STATE_INVALID);
            if (NULL == session_info)
            {
                return_status = MHC_API_STATUS_INVALID_PARAMETER;
                DIAG_LOG_ERROR(MHC_TRACE_INFO,("MHC_SESSION_GetSessionInfo() failed for "
                    "root_info: 0x%X session_handle: 0x%X",
                    root_info, root_info->session_handle));
                break;
            }

            return_status = MHC_SESSION_DestroySession(
                                session_info->handle,
                                true,
                                false);
            if (return_status != MHC_API_STATUS_OK)
            {
                return_status = MHC_API_STATUS_INVALID_PARAMETER;
                DIAG_LOG_ERROR(MHC_TRACE_INFO,("MHC_SESSION_DestroySession() failed for "
                    "root_info: 0x%X session_handle: 0x%X",
                    root_info, root_info->session_handle));
                break;
            }
        }

        /* Update the root list */
        if (*root_info_head == root_info)
        {
            (*root_info_head) = root_info->next;
        }
        else
        {
            root_info_loop = (*root_info_head);
            while(root_info_loop != NULL)
            {
                if (root_info_loop->next == root_info)
                {
                    root_info_loop->next = root_info->next;
                    break;
                }
                else
                {
                    root_info_loop = root_info_loop->next;
                }
            }
        }

        /* Push the root node */
        MHC_FREE_LIST_Push(&f_root_free_list, (void *)root_info, sizeof(MHC_ROOT_INFO));
        return_status = MHC_API_STATUS_OK;
    }while (false);

    DIAG_LOG_FN_EXIT(MHC_TRACE_INFO,return_status);
    return (return_status);
}

/******************************************************************************
 *  Function Name : MHC_TRIGGER_RootGetInfoByModuleHandle
 *****************************************************************************/
 /*!
 *  \brief        : This function check the module_handle in the given service_info by traversing
 *                    through the root_info lists.
 *
 *  \param[in]    :service_info - Pointer to the Service Info.
 *  \param[in]   : module_handle - Module handle to check that, it is present in the given
 *                      service info root lists.
 *  \param[out]   : root_info - Pointer to the found root info node.
 *                      It will be set to NULL, if not root info is found for
 *                      given module_handle.
 *
 *  \return       : MHC_API_STATUS
 *
 *****************************************************************************/
static MHC_API_STATUS MHC_TRIGGER_RootGetInfoByModuleHandle (
                            MHC_SERVICE_INFO *  service_info,
                            MHC_API_HANDLE      module_handle,
                            MHC_ROOT_INFO **    root_info)
{
    MHC_API_STATUS          return_status       = MHC_API_STATUS_NOT_OK;
    MHC_ROOT_INFO *         root_info_loop      = NULL;

    DIAG_DECLARE_FUNCTION("MHC_TRIGGER_RootGetInfoByModuleHandle");
    DIAG_LOG_FN_ENTRY(MHC_TRACE_INFO);

    do
    {
        if (NULL == service_info)
        {
            return_status = MHC_API_STATUS_INVALID_PARAMETER;
            DIAG_LOG_ERROR(MHC_TRACE_INFO,("service_info is NULL"));
            break;
        }

        /* Initialise return value to NULL */
        *root_info = NULL;

        if (service_info->root_info != NULL)
        {
            root_info_loop = service_info->root_info;

            /* Loop through the entire Root list */
            while (root_info_loop != NULL)
            {
                if (module_handle == root_info_loop->module_handle)
                {
                    *root_info = root_info_loop;
                    return_status = MHC_API_STATUS_OK;
                    break;
                }
                root_info_loop = root_info_loop->next;
            }
        }

        /* Could not find the root with given module handle */
        /* so change the status */
        if(NULL == *root_info)
        {
            return_status = MHC_API_STATUS_OK;
        }
    }while(false);

    DIAG_LOG_FN_EXIT(MHC_TRACE_INFO,return_status);
    return (return_status);
}

/******************************************************************************
 *  Function Name : MHC_TRIGGER_PMTExtractRootInformations
 *****************************************************************************/
 /*!
 *  \brief        : This function extracts the MHC Root information from the
 *                  PMT section data.
 *                  It return MEMMAN tag to the list of root info.
 *                  It removes the duplicate root PID in PMT data.
 *                  If no root pid is found than it returns NULL in out param.
 *
 *  \param[in]    : pmt_tag - MEMMAN tag to PMT section data.
 *  \param[in]    : section_length - PMT section length.
 *  \param[out]   : service_id - Service id extracted from PMT data.
 *  \param[out]   : root_info_list - Pointer to list of root info found.
 *                      Shall be set to NULL, if no root info is found.
 *
 *  \return       : MHC_API_STATUS
 *
 *****************************************************************************/
static MHC_API_STATUS MHC_TRIGGER_PMTExtractRootInformations (
                            uint8_t *               pmt_ptr,
                            uint16_t                pmt_length,
                            uint16_t *              service_id,
                            MHC_ROOT_INFO **        root_info_head )
{
    MHC_API_STATUS              return_status = MHC_API_STATUS_NOT_OK;
    MHC_PMT_DESCRIPTOR_HEAD     descriptor_header;
    MHC_PMT_HEADER              pmt_header;
    MHC_ROOT_INFO *             new_root_info = NULL;
    uint16_t                    pmt_es_pid = MHC_PID_NOT_PRESENT;
    uint16_t                    bits_processed = 0;
    uint16_t                    es_info_length;
    uint16_t                    data_broad_caster_id;
    uint8_t                     section_type;
    uint8_t                     section_data_length;
    uint8_t                     reserved_root_xtvflags;
    uint8_t                     pmt_stream_type;

    DIAG_DECLARE_FUNCTION("MHC_TRIGGER_PMTExtractRootInformations");
    DIAG_LOG_FN_ENTRY(MHC_TRACE_INFO);

    /* To Avoid PC Lint Warning */
       pmt_length = pmt_length;

    do {
        /* Parameter check */
        if (pmt_ptr == NULL || service_id == NULL || root_info_head == NULL)
        {
            return_status = MHC_API_STATUS_INVALID_PARAMETER;
            DIAG_LOG_ERROR(MHC_TRACE_INFO,("One or more parameter invalid "
                "pmt_ptr: 0x%X service_id: 0x%X root_info_head: 0x%X",
                pmt_ptr, service_id, root_info_head));
            break;
        }

        /* Initialise return value to NULL */
        *root_info_head = NULL;

        /* Extract PMT header */
        MHC_TRIGGER_ExtractPmtHeader (
            pmt_ptr,
            &bits_processed,
            &pmt_header );
        *service_id = pmt_header.service_id;
        bits_processed = pmt_header.end_of_program_info;

        /* Initialise the status to OK */
        return_status = MHC_API_STATUS_OK;

        /* Loop through the descriptor slot_loop */
        while ( (return_status == MHC_API_STATUS_OK) &&
                (bits_processed < pmt_header.end_of_section) )
        {
            /* Extract stream type */
            pmt_stream_type = MHC_RetrieveByteFromData (
                                    pmt_ptr,
                                    &bits_processed );

            /* Process ES header */
            MHC_TRIGGER_ProcessEsHeader (
                pmt_ptr,
                &bits_processed,
                &pmt_es_pid,
                &es_info_length );
            if (MHC_PRIVATE_SECTIONS == pmt_stream_type)
            {
                while ( (return_status == MHC_API_STATUS_OK) &&
                        (bits_processed < es_info_length) )
                {
                    /* Process descriptor header */
                    MHC_TRIGGER_ExtractDescriptorHeader (
                        pmt_ptr,
                        &bits_processed,
                        &descriptor_header );

                    DIAG_LOG_INFO(MHC_TRACE_INFO,
                        ("descriptor_header void *: 0x%X length: 0x%X",
                        descriptor_header.tag, descriptor_header.length));

                    if(MHC_DESC_TAG_DATA_BROADCAST_ID == descriptor_header.tag)
                    {
                        data_broad_caster_id =
                            MHC_RetrieveShortFromData (
                                pmt_ptr,
                                &bits_processed );

                        DIAG_LOG_INFO(MHC_TRACE_INFO,
                            ("data_broad_caster_id 0x%X", data_broad_caster_id));

                        if(MHC_NDS_DATA_BROADCASTER_ID == data_broad_caster_id)
                        {
                            while(  (return_status == MHC_API_STATUS_OK) &&
                                    (bits_processed <
                                        descriptor_header.end_of_descriptor) )
                            {
                                /* Section type and data length */
                                section_type = MHC_RetrieveByteFromData (
                                                    pmt_ptr,
                                                    &bits_processed );
                                section_data_length = MHC_RetrieveByteFromData (
                                                            pmt_ptr,
                                                            &bits_processed );

                                /*
                                 * 'Usage' field 16 bits not used to find MHC Root
                                 * container.
                                 */
                                bits_processed += MHC_BITS_IN_SHORT;

                                /*
                                 * Reserved 3 bits, containes root 1 bit and xtv
                                 * flags 4 bits.
                                 */
                                reserved_root_xtvflags = MHC_RetrieveByteFromData (
                                                                pmt_ptr,
                                                                &bits_processed );

                                /*
                                 * Check is it MHC and it is having root
                                 * container.
                                 */
                                if( (MHC_DATA_BROADCASTER_ID_SECTION_TYPE ==
                                          section_type) &&
                                    ( (reserved_root_xtvflags >> MHC_SHIFT_4BITS) &
                                          MHC_LOWER_BIT_MASK) )
                                {
                                    /* Check and add root info node */
                                    DIAG_LOG_INFO(MHC_TRACE_INFO,
                                        ("MHC Root Container PID Found pid 0x%X",
                                        pmt_es_pid));

                                    /* Search for Root pid in the list */
                                    return_status = MHC_TRIGGER_RootGetInfo (
                                                        *root_info_head,
                                                        pmt_es_pid,
                                                        &new_root_info );
                                    if (return_status != MHC_API_STATUS_OK)
                                    {
                                        DIAG_LOG_ERROR(MHC_TRACE_INFO,(
                                            "MHC_TRIGGER_RootGetInfo() "
                                            "failed for root_info_head: 0x%X "
                                            "pmt_es_pid: 0x%X",
                                            root_info_head, pmt_es_pid));
                                        break;
                                    }

                                    if (new_root_info == NULL)
                                    {
                                        return_status = MHC_TRIGGER_RootAdd (
                                                            root_info_head,
                                                            pmt_es_pid,
                                                            &new_root_info );
                                        if (return_status != MHC_API_STATUS_OK)
                                        {
                                            DIAG_LOG_FATAL(MHC_TRACE_INFO,
                                                ("Could not add root info node "
                                                "for pid 0x%X",
                                                pmt_es_pid));
                                            break;
                                        }
                                    }
                                    else
                                    {
                                        DIAG_LOG_WARN(MHC_TRACE_INFO,(
                                            "MHC_TRIGGER_RootGetInfo() "
                                            "Found duplicate roots in PMT for "
                                            "pmt_es_pid: 0x%X",
                                            pmt_es_pid));
                                    }
                                }

                                /* Increament bits processed */
                                bits_processed = bits_processed +
                                                 ( section_data_length *
                                                   MHC_BITS_IN_BYTE );
                            }
                        }
                    }
                    bits_processed = descriptor_header.end_of_descriptor;
                }
            }

            /* Increment bit processed to go to next es info */
            bits_processed = es_info_length;
        }
    } while (false);

    DIAG_LOG_FN_EXIT(MHC_TRACE_INFO,return_status);
    return(return_status);
}

/******************************************************************************
 *  Function Name : MHC_TRIGGER_ClientListener
 *****************************************************************************/
 /*!
 *  \brief        : Listener registered for the MHC client for ROOT container.
 *                  Gets the notification from MHC for the root container.
 *
 *  \param[in]    : handle_type - Type of the handle i.e., client/session/module.
 *  \param[in]    : handle - Unique handle to identify client/session/module
 *                  uniquely.
 *  \param[in]    : event - Event, possible value are all defines (above) that
 *                  starts with MHC_API_EVENT_XXX.
 *  \param[in]    : payload - Extra parameter to carry the data associated with
 *                  event. This has to type caste to the appropriate pointer
 *                  or value based on the event. Check each event description
 *                  for more details on payload values.MHC_API_HANDLE_TYPE.
 *
 *  \return       : none.
 *
 *****************************************************************************/
static void MHC_TRIGGER_ClientListener (
                    uint32_t            user_context,
                    MHC_API_HANDLE_TYPE handle_type,
                    MHC_API_HANDLE      handle,
                    MHC_API_EVENT       event,
                    MHC_API_TAG         payload )
{
    DIAG_DECLARE_FUNCTION("MHC_TRIGGER_ClientListener");
    DIAG_LOG_FN_ENTRY(MHC_TRACE_INFO);

    DIAG_LOG_INFO(MHC_TRACE_INFO,
        ("INTERNAL NOTIFICATION Called for with Handle 0x%08X Event 0x%08X "
        "payload 0x%08X",
        handle, event, (uint32_t *)payload));

    /* DO NOTHING */

    /* To Avoid PC Lint Warning */
    user_context = user_context;
    handle_type  = handle_type;
    handle       = handle;
    event        = event;
    payload      = payload;

    DIAG_LOG_FN_EXIT(MHC_TRACE_INFO,0);
}

/******************************************************************************
 *  Function Name : MHC_TRIGGER_ExtractPmtHeader
 *****************************************************************************/
 /*!
 *  \brief        : Extracts PMT header info in to a structure.
 *
 *  \param[in]    : section - Pointer to section data.
 *  \param[in/out]: bits_processed - Bits processed.
 *  \param[out]   : pmt_header - Extracted pmt header info.
 *
 *  \return       : none
 *
 *****************************************************************************/
static void MHC_TRIGGER_ExtractPmtHeader (
                    uint8_t *           section,
                    uint16_t *          bits_processed,
                    MHC_PMT_HEADER *    pmt_header )
{
    /* Skip table id + sec syntax indicator + reserved bits */
    bits_processed[0] = ( MHC_BITS_TABLE_ID +
                          MHC_BITS_SECTION_SYNTAX_IND +
                          MHC_BITS_RESERVED_3 );

    /*
     * Get the section length and set to end of the section. This value is
     * changed below.
     */
    pmt_header->end_of_section =
        MHC_RetrieveThreeNibblesFromData(section, bits_processed);

    /* Get the service id from PMT */
    pmt_header->service_id = MHC_RetrieveShortFromData(section, bits_processed);

    /* Skip unwanted info */
    bits_processed[0] += ( MHC_BITS_RESERVED_2 +
                           MHC_BITS_VERSION_NUMBER +
                           MHC_BITS_CURRENT_NEXT +
                           MHC_BITS_SECTION_NUMBER +
                           MHC_BITS_LAST_SECTION_NUM +
                           MHC_BITS_RESERVED_3 +
                           MHC_BITS_PCR_PID +
                           MHC_BITS_RESERVED_4 );

    /* Store end of program info */
    pmt_header->end_of_program_info =
        MHC_RetrieveThreeNibblesFromData(section, bits_processed);
    pmt_header->end_of_program_info =
        (uint16_t)((pmt_header->end_of_program_info * MHC_BITS_IN_BYTE) +
        bits_processed[0]);

    /* Correct end of section field */
    pmt_header->end_of_section =
        (uint16_t)(((pmt_header->end_of_section  - MHC_LEN_CRC) + MHC_LEN_SEC_START) *
        MHC_BITS_IN_BYTE );
}

/******************************************************************************
 *  Function Name : MHC_TRIGGER_ProcessEsHeader
 *****************************************************************************/
 /*!
 *  \brief        : Processes ES header to extract the pid and updated the bits
 *                  processed value.
 *
 *  \param[in]    : section - Pointer to section data.
 *  \param[in/out]: bits_processed - Bits processed.
 *  \param[out]   : es_pid - ES PID.
 *  \param[out]   : es_info_length - ES info length.
 *
 *  \return       : none.
 *
 *****************************************************************************/
static void MHC_TRIGGER_ProcessEsHeader (
                uint8_t *     section,
                uint16_t *    bits_processed,
                uint16_t *    es_pid,
                uint16_t *    es_info_length )
{
    /* Skip reserve bits */
    bits_processed[0] += MHC_BITS_RESERVED_3;

    /* Extract the pid value */
    *es_pid =
        MHC_RetrieveShortBitsFromData(section, bits_processed, MHC_BITS_PID);

    /* Skip reserve bits */
    bits_processed[0] += MHC_BITS_RESERVED_4;

    /* Extract es_info_length */
    es_info_length[0] =
        MHC_RetrieveThreeNibblesFromData(section, bits_processed);
    es_info_length[0] =
        (uint16_t)(bits_processed[0] + (es_info_length[0] * MHC_BITS_IN_BYTE));
}

/******************************************************************************
 *  Function Name : MHC_TRIGGER_ExtractDescriptorHeader
 *****************************************************************************/
 /*!
 *  \brief        : Extracts descriptor details like void *, length and end of
 *                  descriptor.
 *
 *  \param[in]    : section - Pointer to section data.
 *  \param[in/out]: bits_processed - Bits processed.
 *  \param[out]   : descriptor_header - descriptor header with details.
 *
 *  \return       : none
 *
 *****************************************************************************/
static void MHC_TRIGGER_ExtractDescriptorHeader (
                    uint8_t *                     section,
                    uint16_t *                    bits_processed,
                    MHC_PMT_DESCRIPTOR_HEAD *     descriptor_header )
{
    /* Extract descriptor void * */
    descriptor_header->tag = MHC_RetrieveByteFromData(section, bits_processed);

    /* Extract descriptor length */
    descriptor_header->length = MHC_RetrieveByteFromData(section, bits_processed);

    /* Extract end of descriptor */
    descriptor_header->end_of_descriptor =
        bits_processed[0] + (descriptor_header->length * MHC_BITS_IN_BYTE);
}

/******************************************************************************
 *  Function Name : MHC_TRIGGER_MaxMediaConnSetAndAllocate
 *****************************************************************************/
 /*!
 *  \brief        : It does:
 *                      1. Allocates memory, locks based on max value.
 *                      2. Builds the free list with this locked memory.
 *                  The memory locked by this function is never unlocked or
 *                  freed.
 *
 *  \param[in]    : max_media_conn - Max media connection to be supported. This
 *                      value is read from mhc config file.
 *
 *  \return       : MHC_API_STATUS
 *
 *****************************************************************************/
MHC_API_STATUS MHC_TRIGGER_MaxMediaConnSetAndAllocate(
                            uint8_t max_media_conn )
{
    MHC_API_STATUS          return_status = MHC_API_STATUS_NOT_OK;
    uint8_t                 index_loop;

    DIAG_DECLARE_FUNCTION("MHC_TRIGGER_MaxMediaConnSetAndAllocate");
    DIAG_LOG_FN_ENTRY(MHC_TRACE_INFO);

    DIAG_LOG_PARAMS(MHC_TRACE_INFO, ("max_media_conn: 0x%08X", max_media_conn));

    do
    {
        if (max_media_conn == 0)
        {
            return_status = MHC_API_STATUS_INVALID_PARAMETER;
            DIAG_LOG_FATAL(MHC_TRACE_INFO, ("Invalid media conn value: 0x%X", max_media_conn));
            break;
        }

        return_status = MHC_MEM_POOL_AllocateMemory(
                            max_media_conn * sizeof(MHC_MC_INFO),
                            (void **)&f_mc_info_head);
        if (MHC_API_STATUS_OK != return_status)
        {
            DIAG_LOG_FATAL(MHC_TRACE_INFO, ("MHC_MEM_POOL_AllocateMemory() failed for size : 0x%X",
                max_media_conn * sizeof(MHC_MC_INFO)));
            break;
        }

        for( index_loop = 0; index_loop < max_media_conn; index_loop++)
        {
            MHC_FREE_LIST_Push(
                &f_mc_free_list,
                (void *)&f_mc_info_head[index_loop],
                sizeof(MHC_MC_INFO));
        }

        /* All is well */
        f_mc_info_head = NULL;
        return_status = MHC_API_STATUS_OK;
    } while (false);

    DIAG_LOG_FN_EXIT(MHC_TRACE_INFO,return_status);
    return (return_status);
}

/******************************************************************************
 *  Function Name : MHC_TRIGGER_MaxServiceSetAndAllocate
 *****************************************************************************/
 /*!
 *  \brief        : It does:
 *                      1. Allocates memory, locks based on max value.
 *                      2. Builds the free list with this locked memory.
 *                  The memory locked by this function is never unlocked or
 *                  freed.
 *
 *  \param[in]    : max_service - Max service to be supported. This
 *                      value is read from mhc config file.
 *
 *  \return       : MHC_API_STATUS
 *
 *****************************************************************************/
MHC_API_STATUS MHC_TRIGGER_MaxServiceSetAndAllocate (
                                uint8_t max_service )
{
    MHC_API_STATUS          return_status = MHC_API_STATUS_NOT_OK;
    MHC_SERVICE_INFO *      service_info = NULL;
    uint8_t                 index_loop;

    DIAG_DECLARE_FUNCTION("MHC_TRIGGER_MaxServiceSetAndAllocate");
    DIAG_LOG_FN_ENTRY(MHC_TRACE_INFO);

    DIAG_LOG_PARAMS(MHC_TRACE_INFO, ("max_service: 0x%08X", max_service));

    do
    {
        if (max_service == 0)
        {
            return_status = MHC_API_STATUS_INVALID_PARAMETER;
            DIAG_LOG_FATAL(MHC_TRACE_INFO, ("Invalid services value: 0x%X", max_service));
            break;
        }

        return_status = MHC_MEM_POOL_AllocateMemory(
                            max_service * sizeof(MHC_SERVICE_INFO),
                            (void **)&service_info);
        if (MHC_API_STATUS_OK != return_status)
        {
            DIAG_LOG_FATAL(MHC_TRACE_INFO, ("MHC_MEM_POOL_AllocateMemory() failed for size : 0x%X",
                max_service * sizeof(MHC_SERVICE_INFO)));
            break;
        }

        for( index_loop = 0; index_loop < max_service; index_loop++)
        {
            MHC_FREE_LIST_Push(
                &f_service_free_list,
                (void *)&service_info[index_loop],
                sizeof(MHC_SERVICE_INFO));
        }

        /* All is well */
        return_status = MHC_API_STATUS_OK;
    } while (false);

    DIAG_LOG_FN_EXIT(MHC_TRACE_INFO,return_status);
    return (return_status);
}

/******************************************************************************
 *  Function Name : MHC_TRIGGER_MaxRootSetAndAllocate
 *****************************************************************************/
 /*!
 *  \brief        : It does:
 *                      1. Allocates memory, locks based on max value.
 *                      2. Builds the free list with this locked memory.
 *                  The memory locked by this function is never unlocked or
 *                  freed.
 *
 *  \param[in]    : max_root - Max root to be supported. This
 *                      value is read from mhc config file.
 *
 *  \return       : MHC_API_STATUS
 *
 *****************************************************************************/
MHC_API_STATUS MHC_TRIGGER_MaxRootSetAndAllocate (
                                uint8_t max_root )
{
    MHC_API_STATUS          return_status = MHC_API_STATUS_NOT_OK;
    MHC_ROOT_INFO *         root_info = NULL;
    uint8_t                 index_loop;

    DIAG_DECLARE_FUNCTION("MHC_TRIGGER_MaxRootSetAndAllocate");
    DIAG_LOG_FN_ENTRY(MHC_TRACE_INFO);

    DIAG_LOG_PARAMS(MHC_TRACE_INFO, ("max_root: 0x%08X", max_root));

    do
    {
        if (max_root == 0)
        {
            return_status = MHC_API_STATUS_INVALID_PARAMETER;
            DIAG_LOG_FATAL(MHC_TRACE_INFO, ("Invalid services value: 0x%X", max_root));
            break;
        }

        return_status = MHC_MEM_POOL_AllocateMemory(
                            max_root * sizeof(MHC_ROOT_INFO),
                            (void **)&root_info);
        if (MHC_API_STATUS_OK != return_status)
        {
            DIAG_LOG_FATAL(MHC_TRACE_INFO, ("MHC_MEM_POOL_AllocateMemory() failed for size : 0x%X",
                max_root * sizeof(MHC_ROOT_INFO)));
            break;
        }

        for( index_loop = 0; index_loop < max_root; index_loop++)
        {
            MHC_FREE_LIST_Push(
                &f_root_free_list,
                (void *)&root_info[index_loop],
                sizeof(MHC_ROOT_INFO));
        }

        /* All is well */
        return_status = MHC_API_STATUS_OK;
    } while (false);

    DIAG_LOG_FN_EXIT(MHC_TRACE_INFO,return_status);
    return (return_status);
}

/******************************************************************************
*  Function Name : MHC_TRIGGER_GetRootClientName
*****************************************************************************/
/*!
*  \brief
*
*  \param[in]
*
*  \return         void
*
****************************************************************************/

void MHC_TRIGGER_GetRootClientName (
                    uint8_t *   root_client_name)
{
    strcpy((char *)root_client_name,
            (const char*)f_root_client_name);
}

/******************************************************************************
*  Function Name : MHC_API_Listener_Register
*****************************************************************************/
/*!
*  \brief          This function shall be used by middleware to register the
*                  listener callback with MHC to get the required system
*                  related updates from MHC.
*                  Currently we have single generic listener for middleware as:
*                  SYSTEM_LISTENER_CALLBACK: This listener can be implemented
*                  and registered so that MHC will post events for
*                  various type of system updates as explained in
*                  MHC_API_SYSTEM_EVENT
*
*  \param[in]      system_listener - function pointer to register
*                    middleware listener.
*
*  \return         Returns the status of the request as MHC_API_STATUS.
*                  Possible values are
*                      MHC_API_STATUS_OK - Request executed successfully.
*                      MHC_API_STATUS_NOT_OK - Unknown error occurred.
*
****************************************************************************/
MHC_API_STATUS MHC_API_Listener_Register (
                       MHC_API_SYSTEM_LISTENER_CALLBACK system_listener )
{
    MHC_API_STATUS  mhc_status = MHC_API_STATUS_NOT_OK;

    if (NULL != system_listener)
    {
        f_mhc_system_listener_cb = system_listener;
        mhc_status = MHC_API_STATUS_OK;
    }

    return mhc_status;
}

/******************************************************************************
*  Function Name : MHC_NotifyMiddlewareSystemEvents
*****************************************************************************/
/*!
*  \brief          This function shall validate and then post the
*                  system events to middlwares, if the listener registered
*
*  \param[in]      media_connection - mediaconnection number
*                  system_Event  - system event that need to posted to MW
*                  event_payload - pointer to payload struct which is
*                                  optional according to the event
*                  payload_length - length of payload if exist
*
*  \return         void
*                  since MHC is not interested on its failures.
*
****************************************************************************/
void MHC_NotifyMiddlewareSystemEvents (
                        MHC_API_MEDIA_CONNECTION media_connection,
                        MHC_API_SYSTEM_EVENT system_event,
                        void *             event_payload,
                        uint16_t           payload_length )
{
    DIAG_DECLARE_FUNCTION("MHC_NotifyMiddlewareSystemEvents");
    DIAG_LOG_FN_ENTRY(MHC_TRACE_INFO);

    DIAG_LOG_INFO(MHC_TRACE_INFO,("media connection: 0x%X Event:0x%X",
            media_connection,
            system_event));
    do
    {
        /* 1. skip if listener is not registered */
        if (NULL == f_mhc_system_listener_cb)
        {
        	break; /* not an error; no debug needed */
        }
        /* 2. skip if it is invalid MC */
        /* 3. skip if it is invalid system event */
        /* 4. skip for invalid payload length, when payload is not NULL */
        if ((MHC_API_INVALID_MEDIA_CONNECTION == media_connection)
            || ((MHC_API_SYSTEM_EVT_START >= system_event)||(MHC_API_SYSTEM_EVT_END <= system_event))
            || ((NULL != event_payload)&&(0 == payload_length)))
        {
            DIAG_LOG_WARN(MHC_TRACE_INFO, ("Invalid params - skipping event post to MW"));
            break;
        }

        /*
         * 5. for some system events, its possible for NULL payload. So,
         * here payload should not be checked against NULL
         */
        DIAG_LOG_PARAMS(MHC_TRACE_INFO,
                ("media connection: 0x%X Event:0x%X evt_p: 0x%X payload_length: %d",
                media_connection,
                system_event,
                event_payload,
                payload_length));

        /* everything is fine. notify the middleware */
        (void)f_mhc_system_listener_cb( media_connection,
                                        system_event,
                                        event_payload,
                                        payload_length);
    } while(false);

    DIAG_LOG_FN_EXIT(MHC_TRACE_INFO,MHC_API_STATUS_OK);
}

/******************************************************************************
*
*   BELOW CODE WILL ONLY BE USED IN COMPONENT UNIT TEST
*
*******************************************************************************/


/*lint -e553*/ /* To block following mock code */
#if MHC_MOCK_ENABLED
/******************************************************************************
 *  Function Name : MHC_TRIGGER_DBG_PrintDetails
 *****************************************************************************/
 /*!
 *  \brief        : Prints details about all MC, service and roots.
 *
 *  \return       : none
 *
 *****************************************************************************/
void MHC_TRIGGER_DBG_PrintDetails()
{
    MHC_MC_INFO *       mc_info_loop = f_mc_info_head;
    MHC_SERVICE_INFO *  service_info_loop = NULL;
    MHC_ROOT_INFO *     root_info_loop = NULL;
    uint32_t            mc_index = 0;
    uint32_t            service_index = 0;
    uint32_t            root_index = 0;

    DIAG_DECLARE_FUNCTION("MHC_TRIGGER_DBG_PrintDetails");
    DIAG_LOG_FN_ENTRY(MHC_TRACE_INFO);

    DIAG_LOG_INFO(MHC_TRACE_INFO,("****** CURRENT STATUS OF MHC TRIGGER DATA [STARTS] *****"));

    if (mc_info_loop == NULL)
    {
        DIAG_LOG_INFO(MHC_TRACE_INFO,("WARNING: No media connection information"));
    }
    else
    {
        /* Loop through the entire MC list */
        while (mc_info_loop != NULL)
        {
            DIAG_LOG_INFO(MHC_TRACE_INFO,("INFO: mc_index: 0x%X media_conn: 0x%X "
                "service_info: 0x%X next: 0x%X",
                mc_index, mc_info_loop->media_conn,
                mc_info_loop->service_info,
                mc_info_loop->next));

            if (mc_info_loop->service_info != NULL)
            {
                /* Loop through the entire service list */
                service_index = 0;
                service_info_loop = mc_info_loop->service_info;
                while (service_info_loop != NULL)
                {
                    DIAG_LOG_INFO(MHC_TRACE_INFO,("\tINFO: service_index: 0x%X service_id: 0x%X "
                        "pmt_data_ptr: 0x%X root_info: 0x%X next: 0x%X",
                        service_index, service_info_loop->service_id,
                        service_info_loop->pmt_data_ptr,
                        service_info_loop->root_info,
                        service_info_loop->next));

                    if (service_info_loop->root_info != NULL)
                    {
                        /* Loop through the entire MHC slot list */
                        root_index = 0;
                        root_info_loop = service_info_loop->root_info;
                        while (root_info_loop != NULL)
                        {
                            DIAG_LOG_INFO(MHC_TRACE_INFO,("\t\tINFO: root_index: 0x%X root_pid: 0x%X "
                                "session_handle: 0x%X module_handle: 0x%X next: 0x%X",
                                root_index, root_info_loop->root_pid,
                                root_info_loop->session_handle,
                                root_info_loop->module_handle,
                                root_info_loop->next));

                            root_info_loop = root_info_loop->next;
                            root_index++;
                        }
                    }
                    service_info_loop = service_info_loop->next;
                    service_index++;
                }
            }
            mc_info_loop = mc_info_loop->next;
            mc_index++;
        }
    }

    DIAG_LOG_INFO(MHC_TRACE_INFO,("****** CURRENT STATUS OF MHC TRIGGER DATA [ENDS] *****"));

    DIAG_LOG_FN_EXIT(MHC_TRACE_INFO,0);
}

/******************************************************************************
 *  Function Name : MHC_TRIGGER_DBG_McGetCount
 *****************************************************************************/
 /*!
 *  \brief        : Get the total number of MC present with MHC.
 *
 *  \return       : uint32_t - Number of MC available.
 *
 *****************************************************************************/
uint32_t MHC_TRIGGER_DBG_McGetCount()
{
    MHC_MC_INFO *       mc_info_loop = f_mc_info_head;
    uint32_t            mc_index = 0;

    DIAG_DECLARE_FUNCTION("MHC_TRIGGER_DBG_McGetCount");
    DIAG_LOG_FN_ENTRY(MHC_TRACE_INFO);

    if (mc_info_loop == NULL)
    {
        DIAG_LOG_WARN(MHC_TRACE_INFO,("WARNING: No media connection information"));
    }
    else
    {
        /* Loop through the entire MC list */
        while (mc_info_loop != NULL)
        {
            mc_info_loop = mc_info_loop->next;
            mc_index++;
        }
    }

    DIAG_LOG_FN_EXIT(MHC_TRACE_INFO,mc_index);

    return mc_index;
}

/******************************************************************************
 *  Function Name : MHC_TRIGGER_DBG_McGetNumber
 *****************************************************************************/
 /*!
 *  \brief        : Get the MC number based on start index.
 *
 *  \return       : uint32_t - MC value.
 *
 *****************************************************************************/
uint32_t MHC_TRIGGER_DBG_McGetNumber(uint32_t mc_start_index)
{
    MHC_MC_INFO *       mc_info_loop = f_mc_info_head;
    uint32_t            mc_index = mc_start_index;
    uint32_t            mc_number = MHC_API_INVALID_MEDIA_CONNECTION;

    DIAG_DECLARE_FUNCTION("MHC_TRIGGER_DBG_McGetNumber");
    DIAG_LOG_FN_ENTRY(MHC_TRACE_INFO);

    if (mc_info_loop == NULL)
    {
        DIAG_LOG_WARN(MHC_TRACE_INFO,("WARNING: No media connection information"));
    }
    else
    {
        /* Loop through the entire MC list */
        while (mc_info_loop != NULL)
        {
            if (mc_index == 0)
            {
                mc_number = mc_info_loop->media_conn;
                break;
            }
            mc_info_loop = mc_info_loop->next;
            mc_index--;
        }
    }

    DIAG_LOG_FN_EXIT(MHC_TRACE_INFO,mc_index);

    return mc_number;
}

/******************************************************************************
 *  Function Name : MHC_TRIGGER_DBG_ServiceGetCount
 *****************************************************************************/
 /*!
 *  \brief        : Get the total number of service present for given MC.
 *
 *  \return       : uint32_t - Number of service.
 *
 *****************************************************************************/
uint32_t MHC_TRIGGER_DBG_ServiceGetCount (uint32_t mc)
{
    MHC_MC_INFO *       mc_info_loop = f_mc_info_head;
    MHC_SERVICE_INFO *  service_info_loop = NULL;
    uint32_t            mc_index = 0;
    uint32_t            service_index = 0;

    DIAG_DECLARE_FUNCTION("MHC_TRIGGER_DBG_ServiceGetCount");
    DIAG_LOG_FN_ENTRY(MHC_TRACE_INFO);

    if (mc_info_loop == NULL)
    {
        DIAG_LOG_WARN(MHC_TRACE_INFO,("WARNING: No media connection information"));
    }
    else
    {
        /* Loop through the entire MC list */
        while (mc_info_loop != NULL)
        {
            DIAG_LOG_INFO(MHC_TRACE_INFO,("INFO: mc_index: 0x%X media_conn: 0x%X "
                "service_info: 0x%X next: 0x%X",
                mc_index, mc_info_loop->media_conn,
                mc_info_loop->service_info,
                mc_info_loop->next));

            if (mc_info_loop->media_conn == mc && mc_info_loop->service_info != NULL)
            {
                /* Loop through the entire service list */
                service_index = 0;
                service_info_loop = mc_info_loop->service_info;
                while (service_info_loop != NULL)
                {
                    service_info_loop = service_info_loop->next;
                    service_index++;
                }
            }

            mc_info_loop = mc_info_loop->next;
            mc_index++;
        }
    }

    DIAG_LOG_FN_EXIT(MHC_TRACE_INFO,0);
    return (service_index);
}

/******************************************************************************
 *  Function Name : MHC_TRIGGER_DBG_ServiceGetId
 *****************************************************************************/
 /*!
 *  \brief        : Get the service id based on mc & start index.
 *
 *  \return       : uint32_t - ervice id.
 *
 *****************************************************************************/
uint32_t MHC_TRIGGER_DBG_ServiceGetId (
                    uint32_t mc,
                    uint32_t service_start_index )
{
    MHC_MC_INFO *       mc_info_loop = f_mc_info_head;
    MHC_SERVICE_INFO *  service_info_loop = NULL;
    uint32_t            mc_index = 0;
    uint32_t            service_index = service_start_index;
    uint32_t            service_id = 0;

    DIAG_DECLARE_FUNCTION("MHC_TRIGGER_DBG_ServiceGetId");
    DIAG_LOG_FN_ENTRY(MHC_TRACE_INFO);

    if (mc_info_loop == NULL)
    {
        DIAG_LOG_WARN(MHC_TRACE_INFO,("WARNING: No media connection information"));
    }
    else
    {
        /* Loop through the entire MC list */
        while (mc_info_loop != NULL)
        {
            DIAG_LOG_INFO(MHC_TRACE_INFO,("INFO: mc_index: 0x%X media_conn: 0x%X "
                "service_info: 0x%X next: 0x%X",
                mc_index, mc_info_loop->media_conn,
                mc_info_loop->service_info,
                mc_info_loop->next));

            if (mc_info_loop->media_conn == mc && mc_info_loop->service_info != NULL)
            {
                /* Loop through the entire service list */
                service_info_loop = mc_info_loop->service_info;
                while (service_info_loop != NULL)
                {
                    if (service_index == 0)
                    {
                        service_id = service_info_loop->service_id;
                        break;
                    }
                    service_info_loop = service_info_loop->next;
                    service_index--;
                }
            }
            mc_info_loop = mc_info_loop->next;
            mc_index++;
        }
    }

    DIAG_LOG_FN_EXIT(MHC_TRACE_INFO,0);
    return (service_id);
}

/******************************************************************************
 *  Function Name : MHC_TRIGGER_DBG_RootGetCount
 *****************************************************************************/
 /*!
 *  \brief        : Get the total number of roots present for given MC & service.
 *
 *  \return       : uint32_t - Number of root.
 *
 *****************************************************************************/
uint32_t MHC_TRIGGER_DBG_RootGetCount (
                    uint32_t mc,
                    uint32_t service_id )
{
    MHC_MC_INFO *       mc_info_loop = f_mc_info_head;
    MHC_SERVICE_INFO *  service_info_loop = NULL;
    MHC_ROOT_INFO *     root_info_loop = NULL;
    uint32_t            mc_index = 0;
    uint32_t            service_index = 0;
    uint32_t            root_index = 0;

    DIAG_DECLARE_FUNCTION("MHC_TRIGGER_DBG_RootGetCount");
    DIAG_LOG_FN_ENTRY(MHC_TRACE_INFO);

    if (mc_info_loop == NULL)
    {
        DIAG_LOG_WARN(MHC_TRACE_INFO,("WARNING: No media connection information"));
    }
    else
    {
        /* Loop through the entire MC list */
        while (mc_info_loop != NULL)
        {
            DIAG_LOG_INFO(MHC_TRACE_INFO,("INFO: mc_index: 0x%X media_conn: 0x%X "
                "service_info: 0x%X next: 0x%X",
                mc_index, mc_info_loop->media_conn,
                mc_info_loop->service_info,
                mc_info_loop->next));

            if (mc_info_loop->media_conn == mc && mc_info_loop->service_info != NULL)
            {
                /* Loop through the entire service list */
                service_index = 0;
                service_info_loop = mc_info_loop->service_info;
                while (service_info_loop != NULL)
                {
                    DIAG_LOG_INFO(MHC_TRACE_INFO,("\tINFO: service_index: 0x%X service_id: 0x%X "
                        "pmt_data_ptr: 0x%X root_info: 0x%X next: 0x%X",
                        service_index, service_info_loop->service_id,
                        service_info_loop->pmt_data_ptr,
                        service_info_loop->root_info,
                        service_info_loop->next));

                    if (service_info_loop->service_id == service_id && service_info_loop->root_info != NULL)
                    {
                        /* Loop through the entire MHC slot list */
                        root_index = 0;
                        root_info_loop = service_info_loop->root_info;
                        while (root_info_loop != NULL)
                        {
                            DIAG_LOG_INFO(MHC_TRACE_INFO,("\t\tINFO: root_index: 0x%X root_pid: 0x%X "
                                "session_handle: 0x%X module_handle: 0x%X next: 0x%X",
                                root_index, root_info_loop->root_pid,
                                root_info_loop->session_handle,
                                root_info_loop->module_handle,
                                root_info_loop->next));
                            root_info_loop = root_info_loop->next;
                            root_index++;
                        }
                    }
                    service_info_loop = service_info_loop->next;
                    service_index++;
                }
            }
            mc_info_loop = mc_info_loop->next;
            mc_index++;
        }
    }

    DIAG_LOG_FN_EXIT(MHC_TRACE_INFO,0);
    return (root_index);
}

/******************************************************************************
 *  Function Name : MHC_TRIGGER_DBG_RootGetPid
 *****************************************************************************/
 /*!
 *  \brief        : Get the root pid based on mc, service & start index.
 *
 *  \return       : uint32_t - root pid.
 *
 *****************************************************************************/
uint32_t MHC_TRIGGER_DBG_RootGetPid (
                    uint32_t mc,
                    uint32_t service_id,
                    uint32_t root_start_index )
{
    MHC_MC_INFO *       mc_info_loop = f_mc_info_head;
    MHC_SERVICE_INFO *  service_info_loop = NULL;
    MHC_ROOT_INFO *     root_info_loop = NULL;
    uint32_t            mc_index = 0;
    uint32_t            service_index = 0;
    uint32_t            root_index = root_start_index;
    uint32_t            root_pid = 0;

    DIAG_DECLARE_FUNCTION("MHC_TRIGGER_DBG_RootGetPid");
    DIAG_LOG_FN_ENTRY(MHC_TRACE_INFO);

    if (mc_info_loop == NULL)
    {
        DIAG_LOG_WARN(MHC_TRACE_INFO,("WARNING: No media connection information"));
    }
    else
    {
        /* Loop through the entire MC list */
        while (mc_info_loop != NULL)
        {
            DIAG_LOG_INFO(MHC_TRACE_INFO,("INFO: mc_index: 0x%X media_conn: 0x%X "
                "service_info: 0x%X next: 0x%X",
                mc_index, mc_info_loop->media_conn,
                mc_info_loop->service_info,
                mc_info_loop->next));

            if (mc_info_loop->media_conn == mc && mc_info_loop->service_info != NULL)
            {
                /* Loop through the entire service list */
                service_index = 0;
                service_info_loop = mc_info_loop->service_info;
                while (service_info_loop != NULL)
                {
                    DIAG_LOG_INFO(MHC_TRACE_INFO,("\tINFO: service_index: 0x%X service_id: 0x%X "
                        "pmt_data_ptr: 0x%X root_info: 0x%X next: 0x%X",
                        service_index, service_info_loop->service_id,
                        service_info_loop->pmt_data_ptr,
                        service_info_loop->root_info,
                        service_info_loop->next));

                    if (service_info_loop->service_id == service_id && service_info_loop->root_info != NULL)
                    {
                        /* Loop through the entire MHC slot list */
                        root_info_loop = service_info_loop->root_info;
                        while (root_info_loop != NULL)
                        {
                            DIAG_LOG_INFO(MHC_TRACE_INFO,("\t\tINFO: root_index: 0x%X root_pid: 0x%X "
                                "session_handle: 0x%X module_handle: 0x%X next: 0x%X",
                                root_index, root_info_loop->root_pid,
                                root_info_loop->session_handle,
                                root_info_loop->module_handle,
                                root_info_loop->next));
                            if (root_index == 0)
                            {
                                root_pid = root_info_loop->root_pid;
                                break;
                            }
                            root_info_loop = root_info_loop->next;
                            root_index--;
                        }
                    }
                    service_info_loop = service_info_loop->next;
                    service_index++;
                }
            }
            mc_info_loop = mc_info_loop->next;
            mc_index++;
        }
    }

    DIAG_LOG_FN_EXIT(MHC_TRACE_INFO,0);
    return (root_pid);
}

#endif
/*lint +e553*/ /* To block following mock code */


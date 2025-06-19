/*******************************************************************************
 *            Copyright (c) 2019       : Synamedia                             *
 *                                                                             *
 *            P R O P R I E T A R Y       C O N F I D E N T I A L              *
 *******************************************************************************
 * The copyright of this document is vested in Synamedia                       *
 * without whose prior written permission its contents must not be published,  *
 * adapted or reproduced in any form or disclosed or issued to any third party.*
 ******************************************************************************/

/*! \file lps_event.c
 *  \brief Event handlings in LPS.
 *
 *  This module is responsible for handling the XCATALOG and XRCM notifications
 *  and propagating processed events to clients
 *
 *  \see lpsapi_event.h
 *  \see lps_event.h
 *
 *  $$Author: Chinnusamy R $
 */

/*******************************************************************************
 *                            File Header includes                             *
 ******************************************************************************/
#include "string.h"

#include "type.h"
#include "device.h"

#include "xtv1_037.h"
#include "xsignup.h"

#ifdef  ENABLE_SAFEC_LIB_SUPPORT
#include "safe_types.h"
#include "safe_lib_errno.h"
#include "safec_str_lib.h"
#endif /* ENABLE_SAFEC_LIB_SUPPORT */

#include "apitype.h"
#include "apigui.h"
#include "apisvm.h"
#include "apiofs.h"
#include "apiinit.h"
#include "apisienq.h"
#include "apidbm.h"
#include "apicagen.h"
#include "apicaprv.h"
#include "api_ffs.h"
#include "apiprov.h"
#include "apicontext.h"
#include "coredbg.h"
#include "apixdbg.h"
#include "locator.h"
#include "memcfg.h"

#include "psclite_nvram.h"
#include "storage_api.h"
#include "client_cfg.h"

#include "service_common.h"

#ifdef FEATURE_PPVR_SUPPORT
#include "system_common.h"
#include "db_client_api.h"
#include "dp_db_planner.h"
#endif /* FEATURE_PPVR_SUPPORT */

/* internal module headers */
#include "xwrap_rcm.h"
#include "lpsapi_common.h"
#include "lpsapi_signup.h"
#include "lpsapi_book.h"
#include "lpsapi_event.h"
#include "lpsapi_init.h"
#include "lpsapi_list.h"

#include "lps_util.h"
#include "lps_xctlgser.h"
#include "lps_init.h"
#include "lps_signup.h"
#include "lps_event.h"
#include "lps_debug.h"
#include "dvr_rcm.h"

/*******************************************************************************
 *                               Defines                                       *
 ******************************************************************************/
#define CONSTRUCT_LPS_CLIENT_ID(x,y) ((((++x)&0xFFFFF)<<12) | (y&0xFF) )

/*******************************************************************************
*                            Structure Definiions                              *
********************************************************************************/
typedef struct _XTV_EVENT_INFO
{
    XPROGRAM_ID prog_id;
    XTV_BOOKING_TYPE  booking_type;
} XTV_EVENT_INFO;

/*******************************************************************************
 *                            Static Variables                                 *
 ******************************************************************************/
static LPS_XTVNotificationFun f_notifyXTVEvents = NULL;

/* Hold status of whether the delete event is notified or not on series delete */
static BOOLEAN f_is_delete_notified_to_EPG = TRUE;
static BOOLEAN f_is_updated_notified_to_EPG = TRUE;

/* Stores the program id and booking type of the last deleted event */
static XTV_EVENT_INFO f_xtv_last_deleted_event = {0};

static LPS_CLIENT_t f_lps_client[LPS_MAX_CLIENTS] = {{0}};
static ULONG f_lps_client_count = 0;

/*******************************************************************************
*                        Local Function Prototypes                             *
*******************************************************************************/
static BOOLEAN IsLastUpdatedSeriesEvent(_in_ LOCATOR *xtv_event_loc);
#ifdef FEATURE_PPVR_SUPPORT
static void InternalNotificationClBk(DBC_CLIENT_HANDLE   client_handle,       void * payload);
static void MapEMDPropToCatalogProp(EMD_PLANNER_PROP emd_prop, XULONG *p_catalog_prop);
#ifdef FEATURE_IMAGE_CACHING_OF_BOOKED_PROGRAM
static void DeletePoster(LOCATOR *xtv_locator, UBYTE *media_string,
                            USHORT string_length);
static void ProcessPosterDeletion(LOCATOR *xtv_locator);
#endif /* FEATURE_IMAGE_CACHING_OF_BOOKED_PROGRAM */
#endif /* FEATURE_PPVR_SUPPORT */
#ifdef FEATURE_SYNC_AND_GO
static void ProcessTranscodeEventUpdate(_in_ XULONG property_type, _in_ LOCATOR *xtv_locator,
    _out_ BOOLEAN *is_notify, _out_ XPROGRAM_ID *record_program_id);
static BOOLEAN IsTranscodeEvent(_in_ LOCATOR *xtv_locator);
#endif /* FEATURE_SYNC_AND_GO */

/*******************************************************************************
 *                        Public Function Definition                           *
 ******************************************************************************/
void LPS_API_RegisterLPSEventNotificationClBk(_in_ LPS_CLIENT_ID lps_client_id,
                                              _in_ ULONG event_mask,
                                              _in_ LPS_NotifyLPSEventFun clbkFunc)
{
    UBYTE loop = 0;

    LPS_FUNC_ENTRY((CORE_SEVERITY_ENTRY,  INS_FILE_LINE, "LPS_API_RegisterLPSEventNotificationClBk", "Entry"));
    LPS_MUTEX_LOCK;

    if(LPS_INVALID_CLIENT_ID != lps_client_id)
    {
        for (loop=0; loop < LPS_MAX_CLIENTS;loop++)
        {
            if(f_lps_client[loop].client_id == lps_client_id)
            {
                f_lps_client[loop].event_mask = event_mask;
                f_lps_client[loop].f_notifyLPSEvents= clbkFunc;
                LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "LPS_API_RegisterLPSEventNotificationClBk:",
                    "Updating client to LPS[%s], with clinet_id[0x%X], event_mask[0x%X] @ index[%d]",
                    f_lps_client[loop].client_name,lps_client_id,event_mask,loop));
                break;
            }
        }
    }

    LPS_MUTEX_UNLOCK;
    LPS_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE, "LPS_API_RegisterLPSEventNotificationClBk", "Exit"));
    return;
}

void LPS_API_RegisterXTVEventNotificationClBk(_in_ LPS_XTVNotificationFun clbkFunc)
{

    LPS_FUNC_ENTRY((CORE_SEVERITY_ENTRY,  INS_FILE_LINE, "LPS_API_RegisterXTVEventNotificationClBk", "Entry"));
    LPS_MUTEX_LOCK;

    f_notifyXTVEvents = clbkFunc;
    LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
        "LPS_API_RegisterXTVEventNotificationClBk:",
        "f_notifyXTVEvents[%lu]", f_notifyXTVEvents));

    LPS_MUTEX_UNLOCK;
    LPS_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE, "LPS_API_RegisterLPSEventNotificationClBk", "Exit"));
    return;
}

/*! \brief Adds new client in list. Generates & returns the unique client identifier to user
 *  \param client_name: client's unique name
 *  \param lps_client_id: reference of client_id which will be generated  and returned by LPS
 *  \retval OK if success else ERROR
 */
STATUS LPS_API_AddClient (_in_ UBYTE *client_name, _out_ LPS_CLIENT_ID *lps_client_id)
{
    STATUS lps_status = ERROR;
    UBYTE  loop = 0;
    static ULONG lps_unique_ID = 0;

    if( (client_name == NULL) || (lps_client_id == NULL))
    {
        LPS_ERR((CORE_SEVERITY_FATAL, INS_FILE_LINE, "LPS_API_AddClient: ", "Input arguments are not proper"));
        return lps_status;
    }
    LPS_MUTEX_LOCK;
    if(f_lps_client_count < LPS_MAX_CLIENTS)
    {
        for(loop = 0; loop < LPS_MAX_CLIENTS; loop++)
        {
            if(LPS_INVALID_CLIENT_ID == f_lps_client[loop].client_id)
            {
                strncpy((char *)(f_lps_client[loop].client_name), (char *)client_name,LPS_CLIENT_NAME_MAX_LENGTH-1);
#ifdef ENABLE_LP64_SUPPORT // -array-bound option Array out of bound check
                                f_lps_client[loop].client_name[LPS_CLIENT_NAME_MAX_LENGTH-1]='\0';  //NK
#else
                f_lps_client[loop].client_name[LPS_CLIENT_NAME_MAX_LENGTH]='\0';
#endif
                f_lps_client[loop].client_id = CONSTRUCT_LPS_CLIENT_ID(lps_unique_ID, loop);
                *lps_client_id = f_lps_client[loop].client_id;
                f_lps_client_count++;
                lps_status = OK;
                LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "LPS_API_AddClient:",
                    "Added client to LPS[%s], with clinet_id=0x%X",
                    f_lps_client[loop].client_name,*lps_client_id));
                break;
            }
        }
    }
    else
    {
        LPS_ERR((CORE_SEVERITY_FATAL, INS_FILE_LINE, "LPS_API_AddClient: ",
            "Failed to Add client[%s]",
            client_name));
    }

    LPS_MUTEX_UNLOCK;
    return lps_status;
}


/*! \brief Removes the client from list.
 *  \param lps_client_id: The id of client to delete
 *  \retval OK if success else ERROR
 */
STATUS LPS_API_RemoveClient (_in_ LPS_CLIENT_ID lps_client_id)
{
    UBYTE loop = 0;
    STATUS lps_status = ERROR;

    LPS_MUTEX_LOCK;
    if(LPS_INVALID_CLIENT_ID!=lps_client_id)
    {
        for (loop = 0; loop < LPS_MAX_CLIENTS; loop++)
        {
            if(f_lps_client[loop].client_id == lps_client_id)
            {
                LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "LPS_API_RemoveClient:",
                    "Removing client to LPS[%s], with clinet_id[0x%X] @ index[%d]",
                    f_lps_client[loop].client_name,lps_client_id,loop));
                f_lps_client[loop].client_id = LPS_INVALID_CLIENT_ID;
                f_lps_client[loop].event_mask = LPS_EV_NONE;
                f_lps_client[loop].f_notifyLPSEvents = NULL;
                f_lps_client[loop].client_name[0] = '\0';
                f_lps_client_count--;
                lps_status = OK;
                break;
            }
        }
    }
    if((LPS_INVALID_CLIENT_ID == lps_client_id) || (lps_status != OK))
    {
        LPS_ERR((CORE_SEVERITY_FATAL, INS_FILE_LINE, "LPS_API_RemoveClient: ",
            "Failed to Remove client[0x%X]", lps_client_id));
    }
    LPS_MUTEX_UNLOCK;
    return lps_status;
}

#ifdef FEATURE_PPVR_SUPPORT

static void MapEMDPropToCatalogProp(EMD_PLANNER_PROP emd_prop, XULONG *p_catalog_prop)
{
    switch (emd_prop)
    {
        case EMD_PLANNER_PROP_SAVE_FROM_RB:
            *p_catalog_prop = E_XCATALOG_PROP_SAVE_FROM_RB;
            break;

        case EMD_PLANNER_PROP_PURCHASE_PACKET:
            *p_catalog_prop = E_XCATALOG_PROP_PURCHASE_PACKETS;
            break;

        case EMD_PLANNER_PROP_KEEP_FLAG:
            *p_catalog_prop = E_XCATALOG_PROP_KEEP;
            break;
        case EMD_PLANNER_PROP_BOOKING_TYPE:
            *p_catalog_prop = E_XCATALOG_PROP_BOOKING_TYPE;
            break;

        default:
            *p_catalog_prop = E_XCATALOG_PROP_SAVE_FROM_RB;
            break;
    }
}

#if ((defined FEATURE_IMAGE_CACHING_OF_BOOKED_PROGRAM) && !(defined ENABLE_IBSI_SUPPORT))
/* in IBSI, poster deletion is taken care as part of content entry deletion in data provider */
static void DeletePoster(LOCATOR *xtv_locator, UBYTE *media_string,
                            USHORT string_length)
{
    char *poster_path = NULL;
    char *last_char = NULL;
    STATUS ofs_status = ERROR;
#ifdef ENABLE_SAFEC_LIB_SUPPORT
    int indicator = 0;
#endif

    do
    {
        poster_path = APIMalloc(POSTER_FILE_PATH_LEN);
        if (NULL == poster_path)
        {
            LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "DeletePoster: ",
                    "APIMalloc failed for poster_path"));
            break;
        }
        memset(poster_path, 0, POSTER_FILE_PATH_LEN);

#ifdef ENABLE_SAFEC_LIB_SUPPORT
        if (EOK != strncmp_s((char *)media_string, string_length,
                             LOCAL_POSTER_URL_PREFIX, strnlen_s(LOCAL_POSTER_URL_PREFIX, (size_t)string_length),
                             &indicator)
                    || indicator != 0)
        {
            break;
        }
        if (EOK != strlastchar_s((char *)media_string, (rsize_t)string_length, '/', &last_char))
        {
            break;
        }
#else
        if (0 != strncmp(media_string, LOCAL_POSTER_URL_PREFIX, strlen(LOCAL_POSTER_URL_PREFIX))
                || (NULL == (last_char = strrchr((char *)media_string, '/'))))
        {
            break;
        }
#endif /* ENABLE_SAFEC_LIB_SUPPORT */

        last_char++;

        sprintf((char *)poster_path, POSTER_FILE_PATH_FORMAT, xtv_locator->loc.xtv_prog_id, last_char);
        LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "DeletePoster: ",
                "Going to remove [%s] Poster", poster_path));
        ofs_status = APIOfsObjectRemove((const UBYTE *)poster_path);
        ofs_status = ofs_status;
        LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "DeletePoster: ",
                "Remove poster status : %d", ofs_status));
    } while (0);

    APIFree(poster_path);
}

static void ProcessPosterDeletion(LOCATOR *xtv_locator)
{
    UBYTE *media_string = NULL;
    USHORT string_length = PVR_DB_MEDIA_OBJECT_LEN - 1;
    STATUS ofs_status = ERROR;
    OFS_DIRECTORY_PARAMS directory_params = {{0}};

    do
    {
        if (NULL == (media_string = APIMalloc(PVR_DB_MEDIA_OBJECT_LEN)))
        {
            break;
        }
        if (XSTATUS_OK != LPS_API_DPGetStringProperty(xtv_locator->loc.xtv_prog_id,
                                              EMD_PLANNER_PROP_EVENT_MEDIA,
                                              media_string,
                                              &string_length) && string_length > 0)
        {
            LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "ProcessPosterDeletion: ",
                    "Get Media string from planner failed"));
            break;
        }
        DeletePoster(xtv_locator, media_string, string_length);
    }while (0);

    memset(media_string, 0, PVR_DB_MEDIA_OBJECT_LEN);
    sprintf((char *)media_string, POSTER_DIR_PATH_FORMAT, xtv_locator->loc.xtv_prog_id);
    directory_params.remove_dir.pdir_delete_path = (UBYTE *)media_string;
    ofs_status = APIOfsDirectoryAction(REMOVE_DIRECTORY, directory_params);
    ofs_status = ofs_status;
    LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "ProcessPosterDeletion: ",
        "Remove Directory status : %d", ofs_status));
    APIFree(media_string);
}
#endif /* FEATURE_IMAGE_CACHING_OF_BOOKED_PROGRAM && !(ENABLE_IBSI_SUPPORT)*/

/* Call back function for PSC to LPS Communication */
XSTATUS LPSEVENT_PSCServerNotificationClBk(_in_ XCLIENT_ID client_id,
    _in_ XCLIENT_notifyParams *notification_payload)
{
    LOCATOR                 xtv_locator         = {0}   ;
    XSTATUS                 xstatus             = XSTATUS_ERROR         ;
    XRCM_CONFLICT_TYPE      conflict_type       = E_XRCM_TYPE_UNDEF;
    LPS_XTV_NOTIFY_PARAMS   lps_xtv_payload     = {0};
    BOOLEAN                 is_notify           = TRUE;
#ifdef FEATURE_RICH_METADATA_STORAGE_IN_DISK
    PCDB_RMD_MEDIA_DATA media_data = {0};
    STATUS              ofs_status = OK;
    XSTATUS             xdbstatus  = XSTATUS_ERROR;
#endif  /* FEATURE_RICH_METADATA_STORAGE_IN_DISK */
#ifdef FEATURE_SYNC_AND_GO
    XPROGRAM_ID         record_program_id = 0;
#endif /* FEATURE_SYNC_AND_GO */

    if(notification_payload != NULL)
    {
        xtv_locator.loc_type = LOCATOR_TYPE_XTV_EVENT;
        xtv_locator.loc.xtv_prog_id = notification_payload->identifier;
        LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "LPSEVENT_PSCServerNotificationClBk: ",
            "for progid = %ld reason = %ld & extra_data = %d",
            xtv_locator.loc.xtv_prog_id,notification_payload->reason,
            notification_payload->result.unsigned_val));

        switch(notification_payload->reason)
        {
            /* RCM: conflict notifications */
            case E_XRCM_NOTIFY_CONFLICT_OPENED:
            case E_XRCM_NOTIFY_CONFLICT_RESOLVED:
                memcpy(&(lps_xtv_payload.payload.conflict_payload.xtv_payload),
                    notification_payload, sizeof(XNOTIFY_PAYLOAD));
                lps_xtv_payload.handlerFunc = LPSEVENT_XRCMEventHandler;
                lps_xtv_payload.notification_source = NOTIFICATION_SOURCE_XCONFLICT;
                xstatus = XWRAP_RCM_GetConflictType(notification_payload->identifier, &conflict_type);
                LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "LPSEVENT_PSCServerNotificationClBk : ",
                    "XWRAP_RCM_GetConflictType status is : [%d]",xstatus));
                if (xstatus == XSTATUS_OK)
                {
                    lps_xtv_payload.payload.conflict_payload.conflict_type = conflict_type;
                }
                else
                {
                    lps_xtv_payload.payload.conflict_payload.conflict_type = E_XRCM_TYPE_UNDEF;
                }
                break;

            case E_XRCM_NOTIFY_CONFLICT_UPDATED         :
                /* CQ#168298, We are not doing any thing so no post an event */
                is_notify = FALSE;
                break;

#ifdef FEATURE_SYNC_AND_GO
            case E_XCATALOG_NOTIFY_PROGRAM_UPDATED:
                if ((notification_payload->result.unsigned_val == E_XCATALOG_PROP_TRANSCODE_BOOKING_STATUS) ||
                    (notification_payload->result.unsigned_val == E_XCATALOG_PROP_IS_BEING_TRANSFERRED) ||
                    (notification_payload->result.unsigned_val == E_XCATALOG_PROP_TOTAL_TRANSFER_COUNT) ||
                    (notification_payload->result.unsigned_val == E_XCATALOG_PROP_IS_FAILED))
                {
                    ProcessTranscodeEventUpdate(notification_payload->result.unsigned_val,
                        &xtv_locator, &is_notify, &record_program_id);

                    if ((is_notify == TRUE) &&
                        (FALSE == IsLastUpdatedSeriesEvent(&xtv_locator)))
                    {
                        lps_xtv_payload.notification_source = NOTIFICATION_SOURCE_XCATALOG_PROGRAM;
                        lps_xtv_payload.payload.pl.reason = notification_payload->reason;
                        lps_xtv_payload.payload.pl.identifier = record_program_id;
                        lps_xtv_payload.payload.pl.result.unsigned_val = notification_payload->result.unsigned_val;
                        lps_xtv_payload.extra_data[0] = xtv_locator.loc.xtv_prog_id;
                        lps_xtv_payload.handlerFunc = LPSEVENT_XCatalogEventHandler;
                    }
                    else
                    {
                        is_notify = FALSE;
                    }
                }
                else
                {
                    is_notify = FALSE;
                    LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "LPSEVENT_PSCServerNotificationClBk: ",
                        "E_XCATALOG_NOTIFY_PROGRAM_UPDATED: not posting property updates"));
                }
                break;
#endif /* FEATURE_SYNC_AND_GO */

            default:
                is_notify = FALSE;
                LPS_ERR((CORE_SEVERITY_FATAL, INS_FILE_LINE, "PSCServerToLPSNotificationClBk :",
                    "Unknown Type Notify message reason: %ld",notification_payload->reason));
                break;
        }

        if ((TRUE == is_notify) && (NULL != f_notifyXTVEvents))
        {
            f_notifyXTVEvents(&lps_xtv_payload);
        }
    }
    return XSTATUS_OK;
}

void PVRDBPNotificationClBk(DBC_CLIENT_HANDLE   client_handle,
                            uint32_t            event,
                            void *              payload)
{
    switch(event) {
        case EVENT_DBP_DB_CREATED:
            break;
        case EVENT_DBP_DB_CLOSED:
            DBP_ConfirmStopDeviceActivity();
            break;
        default:
            InternalNotificationClBk(client_handle, payload);
            break;
    }
}

void InternalNotificationClBk(DBC_CLIENT_HANDLE   client_handle,
                            void *              payload)
{
    LOCATOR                 xtv_locator         = {0};
    XSTATUS                 xstatus             = XSTATUS_ERROR;
    XTV_BOOKING_TYPE        booking_type        = XTV_BOOKING_TYPE_UNKNOWN;
    LPS_XTV_NOTIFY_PARAMS   lps_xtv_payload     = {0};
    BOOLEAN                 is_notify           = TRUE;
#ifdef FEATURE_RICH_METADATA_STORAGE_IN_DISK
    DP_RMD_MEDIA_LIST media_data = {0};
    STATUS              ofs_status = OK;
    XSTATUS             xdbstatus  = XSTATUS_ERROR;
#endif  /* FEATURE_RICH_METADATA_STORAGE_IN_DISK */
    DBP_NOTIFY_PL    *pl = (DBP_NOTIFY_PL *)payload;

    if(pl != NULL)
    {
        xtv_locator.loc_type = LOCATOR_TYPE_XTV_EVENT;
        xtv_locator.loc.xtv_prog_id = pl->identifier;
        LPS_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "PVRDBPNotificationClBk: ",
            "for progid = %ld reason = %ld & extra_data = %d",
            xtv_locator.loc.xtv_prog_id, pl->reason,
            pl->result.unsigned_val));

        switch(pl->reason)
        {
            /* CATALOG: Event added/deleted/changed notifications */
            case E_XCATALOG_NOTIFY_PROGRAM_DELETED:
                lps_xtv_payload.notification_source = NOTIFICATION_SOURCE_XCATALOG_PROGRAM;
                LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "PVRDBPNotificationClBk: ",
                    "Received E_XCATALOG_NOTIFY_PROGRAM_DELETED unsigned_val[%d]",
                    (pl->result).unsigned_val));

                if((pl->result).unsigned_val == XFALSE)
                {
                    is_notify = FALSE;
                    LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "PVRDBPNotificationClBk: ",
                        "[E_XCATALOG_NOTIFY_PROGRAM_DELETED] Notify for xtv prog id = %ld",
                        xtv_locator.loc.xtv_prog_id));

#if ((defined FEATURE_IMAGE_CACHING_OF_BOOKED_PROGRAM) && !(defined ENABLE_IBSI_SUPPORT))
                    ProcessPosterDeletion(&xtv_locator);
#endif /* FEATURE_IMAGE_CACHING_OF_BOOKED_PROGRAM */
                    /*No need to check for xtv booking type if db type is PVRDB_DB_TYPE_TRANSCODE.*/
                    if(pl->db_type != PVRDB_DB_TYPE_TRANSCODE)
                    {
                        xstatus = LPS_API_GetXTVEventBookingType(&xtv_locator,&booking_type);
                        if(xstatus == XSTATUS_OK)
                        {
                            f_xtv_last_deleted_event.booking_type = booking_type;
                            f_xtv_last_deleted_event.prog_id = xtv_locator.loc.xtv_prog_id;

                            LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                                "PVRDBPNotificationClBk: ", "booking_type[%d] "
                                "xtv_locator.loc.xtv_prog_id[%ld]", booking_type,
                                xtv_locator.loc.xtv_prog_id));
                        }
                    }

#ifdef FEATURE_RICH_METADATA_STORAGE_IN_DISK
                       if(XTV_BOOKING_TYPE_CONTENT_DOWNLOAD == booking_type)
                        {
                           xdbstatus = LPSBOOK_GetEventImageData(&xtv_locator,&media_data);
                            if(xdbstatus == XSTATUS_OK)
                            {
                                LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "PVRDBPNotificationClBk: ",
                                    "File retrieved from xcatalog [%s] is of media type [%d]",
                                    media_data.media_list[0].uri,media_data.media_list[0].media_type));
                                /* OFS call to remove the file from HDD using SAM module*/
                                ofs_status = APIOfsObjectRemove(media_data.media_list[0].uri);
                                if(OK != ofs_status)
                                {
                                    LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "PVRDBPNotificationClBk: ",
                                        "Failed to Remove the file, Status: 0x%X", ofs_status));
                                }
                                else
                                {
                                    LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "PVRDBPNotificationClBk: ",
                                        "Removd file [%s] from HDD, Status: 0x%X", media_data.media_list[0].uri,ofs_status));
                                }
                            }
                        }
#endif  /* FEATURE_RICH_METADATA_STORAGE_IN_DISK */
                }
                else
                {
                    LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                        "PVRDBPNotificationClBk: ", "f_is_delete_notified_to_EPG=[%d]",
                        f_is_delete_notified_to_EPG));

                    /* ULive00455820
                     * When user deletes all the episodes in a series,
                     * then XTV sends E_XCATALOG_NOTIFY_PROGRAM_DELETED notification to APPEngine for each episode
                     * presented in that series. In this case Engine needs to be post only one notification to EPG,
                     * to avoid Engine queue overflow.
                     */
                    if (XTV_BOOKING_TYPE_SERIES == f_xtv_last_deleted_event.booking_type)
                    {
                        LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "PVRDBPNotificationClBk: ",
                            "booking_type is XTV_BOOKING_TYPE_SERIES"));

                        if(FALSE == f_is_delete_notified_to_EPG)
                        {
                            LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "PVRDBPNotificationClBk: ",
                                "Mark f_is_delete_notified_to_EPG as notified and post notification to EPG"));
                            f_is_delete_notified_to_EPG = TRUE;
                            is_notify = TRUE;
                        }
                        else
                        {
                            LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "PVRDBPNotificationClBk: ",
                                "Don't post delete event. Delete series event was already posted to EPG"));
                            is_notify = FALSE;
                        }
                    }
                }

                if (TRUE == is_notify)
                {
                    lps_xtv_payload.payload.pl = *pl;
                    lps_xtv_payload.handlerFunc = LPSEVENT_XCatalogEventHandler;
                }
                break;

            case E_XCATALOG_NOTIFY_PROGRAM_UPDATED:
                /* CQ#168298, post an event only when it meets the criteria  */
                /* During series property(keep)updation,all the episodes notification
                   to be ignored,Engine do selfposts only one notification to Appengine,
                   which in turn passes the status to the EPG */
                if((pl->result.unsigned_val == EMD_PLANNER_PROP_SAVE_FROM_RB) ||
                   (pl->result.unsigned_val == EMD_PLANNER_PROP_PURCHASE_PACKET) ||
                   (pl->result.unsigned_val == EMD_PLANNER_PROP_BOOKING_TYPE) ||
                   ((pl->result.unsigned_val == EMD_PLANNER_PROP_KEEP_FLAG) &&
                    (FALSE == IsLastUpdatedSeriesEvent(&xtv_locator) ) ) )
                {
                    lps_xtv_payload.notification_source = NOTIFICATION_SOURCE_XCATALOG_PROGRAM;
                    lps_xtv_payload.payload.pl.reason = pl->reason;
                    lps_xtv_payload.payload.pl.identifier = pl->identifier;

                    MapEMDPropToCatalogProp((EMD_PLANNER_PROP)pl->result.unsigned_val,
                                            &(lps_xtv_payload.payload.pl.result.unsigned_val));

                    lps_xtv_payload.handlerFunc = LPSEVENT_XCatalogEventHandler;
                    LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "PVRDBPNotificationClBk: ",
                            "E_XCATALOG_NOTIFY_PROGRAM_UPDATED: Posting %lu ", pl->result.unsigned_val));
                }
                else
                {
                    is_notify = FALSE;
                    LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "PVRDBPNotificationClBk: ",
                        "E_XCATALOG_NOTIFY_PROGRAM_UPDATED: not posting property updates"));
                }
                break;

            case E_XCATALOG_NOTIFY_PROGRAM_ADDED:
                lps_xtv_payload.notification_source = NOTIFICATION_SOURCE_XCATALOG_PROGRAM;
                lps_xtv_payload.payload.pl = *pl;
                lps_xtv_payload.handlerFunc = LPSEVENT_XCatalogEventHandler;
                break;

            /* CATALOG: Event PVR state notifications */
            case E_XCATALOG_NOTIFY_PROGRAM_RECORD_START:
            case E_XCATALOG_NOTIFY_PROGRAM_RECORD_STOP:
            case E_XCATALOG_NOTIFY_PROGRAM_RECORD_FAIL:
                lps_xtv_payload.notification_source = NOTIFICATION_SOURCE_XCATALOG_RECORD;
                lps_xtv_payload.payload.pl = *pl;
                lps_xtv_payload.handlerFunc = LPSEVENT_XCatalogEventHandler;
                break;

            /* CATALOG: Event Reminding state notifications */
            case E_XCATALOG_NOTIFY_PROGRAM_REMINDER:
                lps_xtv_payload.notification_source = NOTIFICATION_SOURCE_XCATALOG_REMINDER;
                lps_xtv_payload.payload.pl = *pl;
                lps_xtv_payload.handlerFunc = LPSEVENT_XCatalogEventHandler;
                break;

            case E_XPUSH_NOTIFY_SIGNUP_UPDATED:
                lps_xtv_payload.notification_source = NOTIFICATION_SOURCE_XCATALOG_PROGRAM;
                lps_xtv_payload.payload.pl = *pl;
                lps_xtv_payload.handlerFunc = LPSEVENT_XCatalogEventHandler;
                break;

            default:
                is_notify = FALSE;
                LPS_ERR((CORE_SEVERITY_FATAL, INS_FILE_LINE, "PVRDBPNotificationClBk :",
                    "Unknown Type Notify message reason: %ld", pl->reason));
                break;
        }

        if ((TRUE == is_notify) && (NULL != f_notifyXTVEvents))
        {
            f_notifyXTVEvents(&lps_xtv_payload);
        }
    }
}

#else

/* Call back function for PSC to LPS Communication */
XSTATUS LPSEVENT_PSCServerNotificationClBk(_in_ XCLIENT_ID client_id,
    _in_ XCLIENT_notifyParams *notification_payload)
{
    LOCATOR                 xtv_locator         = {0}   ;
    XSTATUS                 xstatus             = XSTATUS_ERROR         ;
    XTV_BOOKING_TYPE        booking_type        = XTV_BOOKING_TYPE_UNKNOWN;
    XRCM_CONFLICT_TYPE      conflict_type       = E_XRCM_TYPE_UNDEF;
    LPS_XTV_NOTIFY_PARAMS   lps_xtv_payload     = {0};
    BOOLEAN                 is_notify           = TRUE;
#ifdef FEATURE_RICH_METADATA_STORAGE_IN_DISK
    PCDB_RMD_MEDIA_DATA media_data = {0};
    STATUS              ofs_status = OK;
    XSTATUS             xdbstatus  = XSTATUS_ERROR;
#endif  /* FEATURE_RICH_METADATA_STORAGE_IN_DISK */
#ifdef FEATURE_SYNC_AND_GO
    XPROGRAM_ID         record_program_id = 0;
#endif /* FEATURE_SYNC_AND_GO */

    if(notification_payload != NULL)
    {
        xtv_locator.loc_type = LOCATOR_TYPE_XTV_EVENT;
        xtv_locator.loc.xtv_prog_id = notification_payload->identifier;

        LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "LPSEVENT_PSCServerNotificationClBk: ",
            "for progid = %ld reason = %ld & extra_data = %d",
            xtv_locator.loc.xtv_prog_id,notification_payload->reason,
            notification_payload->result.unsigned_val));

        switch(notification_payload->reason)
        {
            /* RCM: conflict notifications */
            case E_XRCM_NOTIFY_CONFLICT_OPENED:
            case E_XRCM_NOTIFY_CONFLICT_RESOLVED:
                memcpy(&(lps_xtv_payload.payload.conflict_payload.xtv_payload),
                    notification_payload, sizeof(XNOTIFY_PAYLOAD));
                lps_xtv_payload.handlerFunc = LPSEVENT_XRCMEventHandler;
                lps_xtv_payload.notification_source = NOTIFICATION_SOURCE_XCONFLICT;
                xstatus = XWRAP_RCM_GetConflictType(notification_payload->identifier, &conflict_type);
                LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "LPSEVENT_PSCServerNotificationClBk : ",
                    "XWRAP_RCM_GetConflictType status is : [%d]",xstatus));
                if (xstatus == XSTATUS_OK)
                {
                    lps_xtv_payload.payload.conflict_payload.conflict_type = conflict_type;
                }
                else
                {
                    lps_xtv_payload.payload.conflict_payload.conflict_type = E_XRCM_TYPE_UNDEF;
                }
                break;

            case E_XRCM_NOTIFY_CONFLICT_UPDATED         :
                /* CQ#168298, We are not doing any thing so no post an event */
                is_notify = FALSE;
                break;

            /* SIGNUP delete notification */
            case E_XPUSH_NOTIFY_SIGNUP_UPDATED:
                lps_xtv_payload.notification_source = NOTIFICATION_SOURCE_XCATALOG_PROGRAM;
                lps_xtv_payload.payload.xtv_payload = *notification_payload;
                lps_xtv_payload.handlerFunc = LPSEVENT_XCatalogEventHandler;
                break;
#ifdef E_XCATALOG_NOTIFY_PROPERTY_SET_UPDATED
            case E_XCATALOG_NOTIFY_PROPERTY_SET_UPDATED:
                lps_xtv_payload.notification_source = NOTIFICATION_SOURCE_XCATALOG_PROGRAM;
                lps_xtv_payload.payload.xtv_payload = *notification_payload;
                lps_xtv_payload.handlerFunc = LPSEVENT_XCatalogEventHandler;
                break;
#endif
            /* CATALOG: Event added/deleted/changed notifications */
            case E_XCATALOG_NOTIFY_PROGRAM_DELETED:
                lps_xtv_payload.notification_source = NOTIFICATION_SOURCE_XCATALOG_PROGRAM;
                LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "LPSEVENT_PSCServerNotificationClBk: ",
                    "Received E_XCATALOG_NOTIFY_PROGRAM_DELETED unsigned_val[%d]",
                    (notification_payload->result).unsigned_val));

                if((notification_payload->result).unsigned_val == XFALSE)
                {
                    is_notify = FALSE;
                    LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "LPSEVENT_PSCServerNotificationClBk: ",
                        "[E_XCATALOG_NOTIFY_PROGRAM_DELETED] Notify for xtv prog id = %ld",
                        xtv_locator.loc.xtv_prog_id));

#ifdef FEATURE_RICH_METADATA_STORAGE_IN_DISK
                        xdbstatus = LPSBOOK_GetEventImageData(&xtv_locator,&media_data);
                        if(xdbstatus == XSTATUS_OK)
                        {
                            LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "LPSEVENT_PSCServerNotificationClBk: ",
                                "File retrieved from xcatalog [%s] is of media type [%d]",
                                media_data.media_uri,media_data.media_type));
                            /* OFS call to remove the file from HDD using SAM module */
                            ofs_status = APIOfsObjectRemove(media_data.media_uri);
                            if(OK != ofs_status)
                            {
                                LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "LPSEVENT_PSCServerNotificationClBk: ",
                                    "Failed to Remove the file, Status: 0x%X", ofs_status));
                            }
                            else
                            {
                                LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "LPSEVENT_PSCServerNotificationClBk: ",
                                    "Removd file [%s] from HDD, Status: 0x%X", media_data.media_uri,ofs_status));
                            }
                        }
#endif  /* FEATURE_RICH_METADATA_STORAGE_IN_DISK */

                    xstatus = LPSBOOK_GetXTVEventBookingType(&xtv_locator,&booking_type);

                    if(xstatus == XSTATUS_OK)
                    {
                        f_xtv_last_deleted_event.booking_type = booking_type;
                        f_xtv_last_deleted_event.prog_id = xtv_locator.loc.xtv_prog_id;

                        LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                            "LPSEVENT_PSCServerNotificationClBk: ", "booking_type[%d] "
                            "xtv_locator.loc.xtv_prog_id[%ld]", booking_type,
                            xtv_locator.loc.xtv_prog_id));
                    }

                }
                else
                {
                    LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                        "LPSEVENT_PSCServerNotificationClBk: ", "f_is_delete_notified_to_EPG=[%d]",
                        f_is_delete_notified_to_EPG));

                    /* ULive00455820
                     * When user deletes all the episodes in a series,
                     * then XTV sends E_XCATALOG_NOTIFY_PROGRAM_DELETED notification to APPEngine for each episode
                     * presented in that series. In this case Engine needs to be post only one notification to EPG,
                     * to avoid Engine queue overflow.
                     */
                    if (XTV_BOOKING_TYPE_SERIES == f_xtv_last_deleted_event.booking_type)
                    {
                        LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "LPSEVENT_PSCServerNotificationClBk: ",
                            "booking_type is XTV_BOOKING_TYPE_SERIES"));

                        if(FALSE == f_is_delete_notified_to_EPG)
                        {
                            LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "LPSEVENT_PSCServerNotificationClBk: ",
                                "Mark f_is_delete_notified_to_EPG as notified and post notification to EPG"));
                            f_is_delete_notified_to_EPG = TRUE;
                        }
                        else
                        {
                            LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "LPSEVENT_PSCServerNotificationClBk: ",
                                "Don't post delete event. Delete series event was already posted to EPG"));
                            is_notify = FALSE;
                        }
                    }
                }

                if (TRUE == is_notify)
                {
                    lps_xtv_payload.payload.xtv_payload = *notification_payload;
                    lps_xtv_payload.handlerFunc = LPSEVENT_XCatalogEventHandler;
                }
                break;

            case E_XCATALOG_NOTIFY_PROGRAM_UPDATED:
                /* CQ#168298, post an event only when it meets the criteria  */
                /* During series property(keep)updation,all the episodes notification
                   to be ignored,Engine do selfposts only one notification to Appengine,
                   which in turn passes the status to the EPG */
                if((notification_payload->result.unsigned_val == E_XCATALOG_PROP_SAVE_FROM_RB) ||
                   (notification_payload->result.unsigned_val == E_XCATALOG_PROP_PURCHASE_PACKETS) ||
                   (notification_payload->result.unsigned_val == E_XCATALOG_PROP_BOOKING_TYPE) ||
                   (notification_payload->result.unsigned_val == E_XCATALOG_PROP_ARCHIVE_CONTENT) ||
                   ((notification_payload->result.unsigned_val == E_XCATALOG_PROP_KEEP) &&
                    (FALSE == IsLastUpdatedSeriesEvent(&xtv_locator) ) ) )
                {
                    lps_xtv_payload.notification_source = NOTIFICATION_SOURCE_XCATALOG_PROGRAM;
                    lps_xtv_payload.payload.xtv_payload = *notification_payload;
                    lps_xtv_payload.handlerFunc = LPSEVENT_XCatalogEventHandler;
                    LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "LPSEVENT_PSCServerNotificationClBk: ",
                            "E_XCATALOG_NOTIFY_PROGRAM_UPDATED: Posting E_XCATALOG_PROP_KEEP "));
                }
#ifdef FEATURE_SYNC_AND_GO
                else if ( (notification_payload->result.unsigned_val == E_XCATALOG_PROP_TRANSCODE_BOOKING_STATUS) ||
                    (notification_payload->result.unsigned_val == E_XCATALOG_PROP_IS_BEING_TRANSFERRED) ||
                    (notification_payload->result.unsigned_val == E_XCATALOG_PROP_TOTAL_TRANSFER_COUNT) ||
                    (notification_payload->result.unsigned_val == E_XCATALOG_PROP_IS_FAILED) )
                {
                    ProcessTranscodeEventUpdate(notification_payload->result.unsigned_val,
                        &xtv_locator, &is_notify, &record_program_id);

                    if ( (is_notify == TRUE) &&
                        (FALSE == IsLastUpdatedSeriesEvent(&xtv_locator) ) )
                    {
                        lps_xtv_payload.notification_source = NOTIFICATION_SOURCE_XCATALOG_PROGRAM;
                        lps_xtv_payload.payload.xtv_payload = *notification_payload;
                        lps_xtv_payload.payload.xtv_payload.identifier = record_program_id;
                        lps_xtv_payload.extra_data[0] = xtv_locator.loc.xtv_prog_id;
                        lps_xtv_payload.handlerFunc = LPSEVENT_XCatalogEventHandler;
                    }
                    else
                    {
                        is_notify = FALSE;
                    }
                }
#endif /* FEATURE_SYNC_AND_GO */
#ifdef FEATURE_REMOTEDIAG_PANORAMA
                 /* client notification for Real duration update
                    from XTV is required for Panorama feature
                    to handle event logging for RB scenarios     */
                else if (notification_payload->result.unsigned_val == E_XCATALOG_PROP_DURATION_REAL)
                {
                   is_notify = TRUE;
                   lps_xtv_payload.notification_source = NOTIFICATION_SOURCE_XCATALOG_PROGRAM;
                   lps_xtv_payload.payload.xtv_payload = *notification_payload;
                   lps_xtv_payload.handlerFunc = LPSEVENT_XCatalogEventHandler;
                   LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "LPSEVENT_PSCServerNotificationClBk: ",
                           "E_XCATALOG_NOTIFY_PROGRAM_UPDATED: posting for duration updates"));
                }
#endif
                else
                {
                    is_notify = FALSE;
                    LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "LPSEVENT_PSCServerNotificationClBk: ",
                        "E_XCATALOG_NOTIFY_PROGRAM_UPDATED: not posting property updates"));
                }
                break;

            case E_XCATALOG_NOTIFY_PROGRAM_ADDED:
                lps_xtv_payload.notification_source = NOTIFICATION_SOURCE_XCATALOG_PROGRAM;
                lps_xtv_payload.payload.xtv_payload = *notification_payload;
                lps_xtv_payload.handlerFunc = LPSEVENT_XCatalogEventHandler;
                break;

            /* CATALOG: Event PVR state notifications */
            case E_XCATALOG_NOTIFY_PROGRAM_RECORD_START:
            case E_XCATALOG_NOTIFY_PROGRAM_RECORD_STOP:
            case E_XCATALOG_NOTIFY_PROGRAM_RECORD_FAIL:
                lps_xtv_payload.notification_source = NOTIFICATION_SOURCE_XCATALOG_RECORD;
                lps_xtv_payload.payload.xtv_payload = *notification_payload;
                lps_xtv_payload.handlerFunc = LPSEVENT_XCatalogEventHandler;
                break;

            /* CATALOG: Event Reminding state notifications */
            case E_XCATALOG_NOTIFY_PROGRAM_REMINDER:
                lps_xtv_payload.notification_source = NOTIFICATION_SOURCE_XCATALOG_REMINDER;
                lps_xtv_payload.payload.xtv_payload = *notification_payload;
                lps_xtv_payload.handlerFunc = LPSEVENT_XCatalogEventHandler;
                break;

            default:
                is_notify = FALSE;
                LPS_ERR((CORE_SEVERITY_FATAL, INS_FILE_LINE, "PSCServerToLPSNotificationClBk :",
                    "Unknown Type Notify message reason: %ld",notification_payload->reason));
                break;
        }

        if ((TRUE == is_notify) && (NULL != f_notifyXTVEvents))
        {
            f_notifyXTVEvents(&lps_xtv_payload);
        }
    }
    return XSTATUS_OK;
}

#endif /* FEATURE_PPVR_SUPPORT */

void LPSEVENT_ResetDeleteNotifiedToEPGFlag(void)
{
    f_is_delete_notified_to_EPG = FALSE;
}

void LPSEVENT_ResetUpdatedNotifiedToEPGFlag(void)
{
    f_is_updated_notified_to_EPG = FALSE;
    LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
        "LPSEVENT_ResetUpdatedNotifiedToEPGFlag: ", " f_is_updated_notified_to_EPG = FALSE"));
}

/*Function to get last deleted event information*/
void LPSEVENT_GetXTVLastDeletedEventInfo(_out_ XPROGRAM_ID *deleted_event_prog_id,
    _out_ LONG *deleted_event_booking_type)
{
    *deleted_event_prog_id = f_xtv_last_deleted_event.prog_id;
    *deleted_event_booking_type = f_xtv_last_deleted_event.booking_type;
}

STATUS LPSEVENT_SignupDBReadyClbk(void)
{
    LPS_XTV_NOTIFY_PARAMS lps_xtv_payload = {0};
    STATUS status = ERROR;

    lps_xtv_payload.notification_source = NOTIFICATION_SOURCE_XSIGNUP;
    lps_xtv_payload.handlerFunc = LPSSIGNUP_Handler;

    if (NULL != f_notifyXTVEvents)
    {
        status = f_notifyXTVEvents(&lps_xtv_payload);
    }
    else
    {
        status = OK;
    }

    return status;
}

#ifdef FEATURE_PPVR_SUPPORT

STATUS LPSEVENT_NotifyXTVReminderToApp(DBP_NOTIFY_PL *pl)
{
    LPS_XTV_NOTIFY_PARAMS lps_xtv_payload = {0};
    STATUS status = ERROR;

    lps_xtv_payload.notification_source = NOTIFICATION_SOURCE_XCATALOG_REMINDER;
    lps_xtv_payload.payload.pl = *pl;
    lps_xtv_payload.handlerFunc = LPSEVENT_XCatalogEventHandler;

    if (NULL != f_notifyXTVEvents)
    {
    	status = f_notifyXTVEvents(&lps_xtv_payload);
    }

    return status;
}

#else

STATUS LPSEVENT_NotifyXTVReminderToApp(XNOTIFY_PAYLOAD *xtv_payload)
{
    LPS_XTV_NOTIFY_PARAMS lps_xtv_payload = {0};
    STATUS status = ERROR;

    lps_xtv_payload.notification_source = NOTIFICATION_SOURCE_XCATALOG_REMINDER;
    lps_xtv_payload.payload.xtv_payload = *xtv_payload;
    lps_xtv_payload.handlerFunc = LPSEVENT_XCatalogEventHandler;

    if (NULL != f_notifyXTVEvents)
	{
    	status = f_notifyXTVEvents(&lps_xtv_payload);
	}
    return status;
}

#endif /* FEATURE_PPVR_SUPPORT */

STATUS LPSEVENT_XCatalogEventHandler(void *payload, BOOLEAN is_propagate_to_app)
{
    STATUS status = ERROR;
    /* PPM Mutex added in xcatalog handler to serialize get/set calls b/w AppEngine
       & PPM to avoid dead-lock scenarios for acquiring PPM mutex & XCatalog Lock */
    LPS_MUTEX_LOCK;
    status = LPSXCTLGSER_HandleXTVNotifications(payload, is_propagate_to_app);
    LPS_MUTEX_UNLOCK;
    return status;
}

STATUS LPSEVENT_XRCMEventHandler(void *payload, BOOLEAN is_propagate_to_app)
{
    LPS_EVENT_NOTIFY_PAYLOAD lps_prog_payload = {0};
    LPS_NOTIFY_CONFLICT_PAYLOAD *conflict_payload = NULL;
    LPS_XRCM_NOTIFICATION_PAYLOAD *rcm_payload = NULL;
    LPS_XTV_NOTIFY_PARAMS *lps_xtv_params = NULL;
    UBYTE loop = 0;

    LPS_MUTEX_LOCK;
    lps_xtv_params = (LPS_XTV_NOTIFY_PARAMS *)payload;
    for (loop=0; loop < LPS_MAX_CLIENTS;loop++)
    {
        if((f_lps_client[loop].client_id != LPS_INVALID_CLIENT_ID) &&
           ((f_lps_client[loop].event_mask & LPS_EV_XCONFLICT_NOTIFY) == LPS_EV_XCONFLICT_NOTIFY) &&
           (f_lps_client[loop].f_notifyLPSEvents != NULL))
        {
            lps_prog_payload.lps_event_id = LPS_EV_XCONFLICT_NOTIFY;
            conflict_payload = &lps_prog_payload.payload.conflict_payload;
            rcm_payload = &(lps_xtv_params->payload.conflict_payload);
            if(NULL != rcm_payload)
            {
                conflict_payload->conflict_handle = rcm_payload->xtv_payload.identifier;
                conflict_payload->notify_type = (XNOTIFY_TYPE)rcm_payload->xtv_payload.reason;
                conflict_payload->conflict_type = (XTV_CONFLICT_TYPE)(rcm_payload->conflict_type);
                conflict_payload->conflict_reason = ((rcm_payload->xtv_payload.result).unsigned_short_val[1]);
            }
            f_lps_client[loop].f_notifyLPSEvents(f_lps_client[loop].client_id,&lps_prog_payload, is_propagate_to_app);
        }
    }

    LPS_MUTEX_UNLOCK;
    return OK;
}

void LPSEVENT_NotifyLPSProgramEvents(LOCATOR *loc, XULONG notification_reason,
    XULONG extra_data, XULONG prop_type, BOOLEAN is_propagate)
{
    LPS_EVENT_NOTIFY_PAYLOAD lps_prog_payload = {0};
    LPS_NOTIFY_PROGRAM_PAYLOAD *prog_payload = NULL;
    UBYTE loop = 0;

    LPS_MUTEX_LOCK;

    for (loop=0; loop < LPS_MAX_CLIENTS;loop++)
    {
        if((f_lps_client[loop].client_id != LPS_INVALID_CLIENT_ID) &&
           ((f_lps_client[loop].event_mask & LPS_EV_XCATALOG_NOTIFY_PROGRAM) == LPS_EV_XCATALOG_NOTIFY_PROGRAM) &&
           (f_lps_client[loop].f_notifyLPSEvents != NULL))
        {
            lps_prog_payload.lps_event_id = LPS_EV_XCATALOG_NOTIFY_PROGRAM;
            prog_payload = &lps_prog_payload.payload.prog_payload;
            prog_payload->notification_reason = notification_reason;
            prog_payload->xtv_locator = *loc;
            prog_payload->extra_data.xproperty_type = prop_type;
            prog_payload->pl_extra_data[0] = extra_data;

            f_lps_client[loop].f_notifyLPSEvents(f_lps_client[loop].client_id,&lps_prog_payload, is_propagate);
        }
    }
    LPS_MUTEX_UNLOCK;
    return;
}

void LPSEVENT_NotifyLPSRecordEvents(LOCATOR *loc, XULONG notification_reason,
    XULONG exra_data, BOOLEAN is_propagate, BOOLEAN is_push_srv)
{
    LPS_EVENT_NOTIFY_PAYLOAD lps_prog_payload = {0};
    LPS_NOTIFY_RECORD_PAYLOAD *rec_payload = NULL;
    UBYTE loop = 0;

    LPS_MUTEX_LOCK;

    for (loop=0; loop < LPS_MAX_CLIENTS;loop++)
    {
        if((f_lps_client[loop].client_id != LPS_INVALID_CLIENT_ID) &&
           ((f_lps_client[loop].event_mask & LPS_EV_XCATALOG_NOTIFY_RECORD) == LPS_EV_XCATALOG_NOTIFY_RECORD) &&
           (f_lps_client[loop].f_notifyLPSEvents != NULL)&& (FALSE == is_push_srv))
        {
            lps_prog_payload.lps_event_id = LPS_EV_XCATALOG_NOTIFY_RECORD;
            rec_payload = &lps_prog_payload.payload.rec_payload;
            rec_payload->notification_reason = notification_reason;
            rec_payload->xtv_locator = *loc;
            rec_payload->extra_data.record_failure_reason = exra_data;
            f_lps_client[loop].f_notifyLPSEvents(f_lps_client[loop].client_id,&lps_prog_payload, is_propagate);
        }
    }

    LPS_MUTEX_UNLOCK;
    return;
}

STATUS LPSEVENT_NotifyReminderToApplication(_in_ LPS_NOTIFY_REMINDER_PAYLOAD *payload)
{
    LPS_EVENT_NOTIFY_PAYLOAD lps_prog_payload = {0};
    STATUS status = OK;
    UBYTE loop = 0;

    LPS_MUTEX_LOCK;

    for (loop=0; loop < LPS_MAX_CLIENTS;loop++)
    {
        if((f_lps_client[loop].client_id != LPS_INVALID_CLIENT_ID) &&
           ((f_lps_client[loop].event_mask & LPS_EV_XCATALOG_NOTIFY_REMIND) == LPS_EV_XCATALOG_NOTIFY_REMIND) &&
           (f_lps_client[loop].f_notifyLPSEvents != NULL))
        {
            lps_prog_payload.lps_event_id = LPS_EV_XCATALOG_NOTIFY_REMIND;
            lps_prog_payload.payload.rem_payload = *payload;
            status = f_lps_client[loop].f_notifyLPSEvents(f_lps_client[loop].client_id,&lps_prog_payload, TRUE);
        }
    }

    LPS_MUTEX_UNLOCK;
    return status;
}

STATUS LPS_API_MonitorReminderNotification(_in_ BOOLEAN start_monitor)
{
    STATUS status = OK;

    LPS_MUTEX_LOCK;

    LPS_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
                    "LPS_API_MonitorReminderNotification",
                    "Entry"));

    if (start_monitor == TRUE)
    {
#ifdef FEATURE_USB_XTVLITE
        /*Start sending the reminder notification to the application, by recreating the reminder notify list*/
        LPSXCTLGSER_ResendReminderNotification();
#endif /* FEATURE_USB_XTVLITE */
    }

    LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "LPS_API_MonitorReminderNotification:",
                    "start_monitor[%d]", start_monitor));

    LPS_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,
                   "LPS_API_MonitorReminderNotification",
                   "status = %u", status));

    LPS_MUTEX_UNLOCK;

    return status;
}


/* This function is used to check whether the series event notification required
or not */
static BOOLEAN IsLastUpdatedSeriesEvent(_in_ LOCATOR *xtv_event_loc)
{
    BOOLEAN is_last_updated_collection_event = FALSE;
    XTV_COLLECTION_TYPE collection_type = XTV_COLLECTION_TYPE_SERIES_PLUS_MANUAL_RECORD_RECURRENCE;
    XSIGNUP_HANDLE collection_signup_handle = {0};
    BOOLEAN is_in_collection = FALSE;
    static XULONG signup_id = XSIGNUP_ILLEGAL_ID;

    is_in_collection = LPSSIGNUP_GetSignupHandleFromXtvLocator(xtv_event_loc, &collection_type, &collection_signup_handle);

    LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "IsLastUpdatedSeriesEvent: ",
        "signup_id[%d],collection_info.signup_id[%d]",signup_id,collection_signup_handle.id));

    if (collection_type == XTV_COLLECTION_TYPE_SERIES || collection_type == XTV_COLLECTION_TYPE_MANUAL_RECORD_RECURRENCE)
    {
        if (f_is_updated_notified_to_EPG == FALSE)
        {
            f_is_updated_notified_to_EPG = TRUE;
        }
        else if (signup_id == collection_signup_handle.id)
        {
            is_last_updated_collection_event = TRUE;
        }
        signup_id = collection_signup_handle.id;
    }
    LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "IsLastUpdatedSeriesEvent: ",
        "is_last_updated_Event [%d]",is_last_updated_collection_event));

    return is_last_updated_collection_event;
}

#ifdef FEATURE_SYNC_AND_GO
static void ProcessTranscodeEventUpdate(_in_ XULONG property_type, _in_ LOCATOR *xtv_locator,
    _out_ BOOLEAN *is_notify, _out_ XPROGRAM_ID *record_program_id)
{
    XSTATUS      xstatus        = XSTATUS_ERROR;
    XCATHANDLE   catalog_handle = XCATHANDLE_ILLEGAL;
    XPROGHANDLE  program_handle = XPROGHANDLE_ILLEGAL;

    /*E_XCATALOG_PROP_IS_FAILED will be updated for both recording and transcoding failure.
    so whenever this property is updated we need to check whether it is transcoding failure
    or not. If it is transcoding failure then only engine needs to post it to the application*/
    if ( (property_type == E_XCATALOG_PROP_IS_FAILED) &&
        (IsTranscodeEvent(xtv_locator) == FALSE) )
    {
        *is_notify = FALSE;
    }
    else
    {
        catalog_handle = LPSXCTLGSER_GetXTVGeneralCatalogHandle();

        xstatus = LPSXCTLGSER_GetXTVEventProgramHandler(catalog_handle, xtv_locator, &program_handle);
        if (xstatus == XSTATUS_OK)
        {
            xstatus |= LPSXCTLGSER_GetXTVEventSourceProgramID(catalog_handle, program_handle,
                record_program_id);
        }
    }
    LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "ProcessTranscodeEventUpdate: ",
        "is_notify [%d], record_program_id [%d]",*is_notify, *record_program_id));
}

static BOOLEAN IsTranscodeEvent(_in_ LOCATOR *xtv_locator)
{
    XSTATUS xstatus = XSTATUS_ERROR;
    BOOLEAN is_transcode_event = FALSE;
    XCATHANDLE   catalog_handle = XCATHANDLE_ILLEGAL;
    XPROGHANDLE  program_handle = XPROGHANDLE_ILLEGAL;
    F_XBOOKING_TYPE xbooking_type = F_XBOOKING_TYPE_UNDEF;

    catalog_handle = LPSXCTLGSER_GetXTVGeneralCatalogHandle();
    xstatus = LPSXCTLGSER_GetXTVEventProgramHandler(catalog_handle, xtv_locator, &program_handle);
    if(xstatus == XSTATUS_OK)
    {
        xstatus |= LPSXCTLGSER_GetXTVEventBookingTypeProperty(catalog_handle, program_handle,
            &xbooking_type);
    }
    if ( (xstatus == XSTATUS_OK) &&
        ( (xbooking_type & F_XBOOKING_TYPE_TRANSCODE) == F_XBOOKING_TYPE_TRANSCODE) )
    {
        is_transcode_event = TRUE;
    }

    LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "IsTranscodeEvent: ",
        "is_transcode_event [%d]", is_transcode_event));

    return is_transcode_event;
}
#endif /* FEATURE_SYNC_AND_GO */

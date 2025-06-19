#include <time.h>
#include <string.h>
#include "type.h"
#include "device.h"

#if defined (FEATURE_XPUSH) || defined (DAI_BDL_DELIVERY)
/* XTV specific headers */
#include "xtv1_037.h"
#include "xsignup.h"
#include "xpush_types.h"

/* Middle ware specific headers */
#include "apitype.h"
#include "apisvm.h"
#include "apisienq.h"
#include "apidbm.h"
#include "apicagen.h"
#include "apirtc.h"
#include "apicaprv.h"
#include "apicontext.h"
#include "apiofs.h"
#include "apiprov.h"
#include "api_ffs.h"
#include "apigui.h"
#include "apiinit.h"
#include "api_srs.h"
#include "coredbg.h"
#include "apixdbg.h"
#include "locator.h"
#include "service_common.h"

/* Nvram */
#include "memcfg.h"
#include "psclite_nvram.h"
#include "storage_api.h"
#include "client_cfg.h"

#include "lpsapi_common.h"
#include "lpsapi_book.h"
#include "lpsapi_signup.h"
#include "lpsapi_init.h"
#include "lpsapi_list.h"
#include "lpsapi_xpush.h"
#include "lpsapi_util.h"

#include "lps_util.h"
#include "lps_init.h"
#include "lps_xctlgser.h"
#include "lps_signup.h"
#include "lps_xpush.h"
#include "lps_service.h"
#include "lps_dvbeim.h"
#include "lps_config.h"
#include "lps_debug.h"

#ifdef FEATURE_PPVR_SUPPORT
#include "system_common.h"
#include "dp_api.h"
#include "dp_db_planner.h"
#include "pvr_db.h"
#include "dp_db_util.h"
#include "lps_dp_filters.h"
#endif /* FEATURE_PPVR_SUPPORT */

#ifdef FEATURE_PPVR_SUPPORT
#define LPS_XPUSH_LIST_SQL_STR_LEN                (512)

static BOOLEAN ValidateGenreMatch(_in_ XTV_COLLECTION_EVENT_FILTER *xtv_collection_event_filter, _out_ UBYTE *sql_query);

static BOOLEAN ValidateServiceFilterMatch(_in_ XTV_COLLECTION_EVENT_FILTER *xtv_collection_event_filter, _out_ UBYTE *sql_query);

static BOOLEAN ValidatePrivateEPGDataMatch(_in_ XTV_COLLECTION_EVENT_FILTER *xtv_collection_event_filter, _out_ UBYTE *sql_query);
#else
static BOOLEAN ValidateGenreMatch(_in_ XCATHANDLE catalog_handle,
                                  _in_ XPROGHANDLE prog_handle,
                                  _in_ XTV_COLLECTION_EVENT_FILTER *xtv_collection_event_filter);

static BOOLEAN ValidateServiceFilterMatch(_in_ XCATHANDLE catalog_handle,
                                          _in_ XPROGHANDLE prog_handle,
                                          _in_ XTV_COLLECTION_EVENT_FILTER *xtv_collection_event_filter);

static BOOLEAN ValidatePrivateEPGDataMatch(_in_ XCATHANDLE catalog_handle,
                                           _in_ XPROGHANDLE prog_handle,
                                           _in_ XTV_COLLECTION_EVENT_FILTER *xtv_collection_event_filter);
#endif /* FEATURE_PPVR_SUPPORT */

static XSTATUS SetSignupResDefaults(void);

/* @brief : Add XPUSH EMM to processed list */
static void AddEMMToProcessedList(ULONG emm_id);

static XSTATUS ProcessEMMSignupDelete(_in_ XTV_COLLECTION_TYPE collection_type,
                        EMM_PUSH_PAYLOAD push_message);

static STATUS ProcessContentDelete(EMM_PUSH_PAYLOAD push_message);

#ifdef FEATURE_TARGETTED_PUSH
static XSTATUS ProcessSignupJoin(_in_ XTV_SIGNUP_PROP signup_prop, EMM_PUSH_PAYLOAD push_message);
#else
static XBOOL    IsPushService(_in_ LOCATOR* push_loc);
static BOOLEAN  IsAllowedXpushService(LOCATOR* event_locator);
#endif

/* @brief : Is network quota available */
static XBOOL f_nw_quota_present = XFALSE;
/* @brief : EMM id cache, to check if XPUSH EMM is already processed */
static ULONG f_emm_push_emm_id_collection[EPGE_MAX_EMM_PUSH_SUPPORTED];
/* @brief : Index / count of XPUSH EMM cache */
static UBYTE f_emm_push_counter = 0;

/* @brief : Function to initialize unitialized global variables */
void LPSXPUSH_InitGlobals(void)
{
    LPS_FUNC_ENTRY((CORE_SEVERITY_ENTRY,  INS_FILE_LINE,
                    "LPSXPUSH_InitGlobals", "Entry"));

    memset(f_emm_push_emm_id_collection, 0, EPGE_MAX_EMM_PUSH_SUPPORTED * sizeof(ULONG));

    LPS_FUNC_EXIT((CORE_SEVERITY_ENTRY,  INS_FILE_LINE,
                   "LPSXPUSH_InitGlobals", "Exit"));
}

/* @brief : Initialize XPUSH */
XSTATUS LPSXPUSH_Init(void)
{
    XSTATUS             xstatus                 = XSTATUS_ERROR;

    LPS_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
                    "LPSXPUSH_Init", "Entry"));

    xstatus = SetSignupResDefaults();
    if (xstatus == OK)
    {
        xstatus = XQUOTA_IsPresent(XQUOTA_ID_NETWORK, &f_nw_quota_present);

        LPS_MSG((CORE_SEVERITY_ENTRY,  INS_FILE_LINE,
                 "LPSXPUSH_Init",
                 "XQUOTA_IsPresent xstatus [%d] f_nw_quota_present = [%d]",
                 xstatus, f_nw_quota_present));
    }
    else
    {
        LPS_ERR((CORE_SEVERITY_ENTRY,  INS_FILE_LINE,
                 "LPSXPUSH_Init", "SetSignupResDefaults xstatus [%d]",
                 xstatus));
    }

    LPS_FUNC_EXIT((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
                   "LPSXPUSH_Init", "Exit"));

    return (xstatus);
}

XSTATUS LPS_API_XpushDeleteXtvEvent(_in_ LOCATOR *xtv_locator)
{
    XCATHANDLE          catalog_handle          = XCATHANDLE_ILLEGAL;
    XPROGHANDLE         program_handle          = XPROGHANDLE_ILLEGAL ;
    XSTATUS             xstatus = XSTATUS_ERROR;

    LPS_MUTEX_LOCK;
    catalog_handle = LPSXCTLGSER_GetXTVFilterCatalogHandle();

    if (NULL != xtv_locator)
    {
        LPSXCTLGSER_GetXTVEventProgramHandler(catalog_handle, xtv_locator, &program_handle);
        if (XPROGHANDLE_ILLEGAL != program_handle)
        {
            xstatus = LPSXCTLGSER_DeleteXTVEventFromCatalog(catalog_handle,program_handle);
        }
    }

    LPS_MUTEX_UNLOCK;
    return xstatus;
}

BOOLEAN LPS_API_IsXpushEnabled( void )
{
    BOOLEAN xpush_enbaled = FALSE;

    /* Read only property (updated over initialization),
       LOCK and UNLONCK is not required */
    if (f_nw_quota_present == XTRUE)
    {
        xpush_enbaled = TRUE;
    }

    return xpush_enbaled;
}

XSTATUS LPS_API_XpushContentDelete(_in_ EMM_PUSH_PAYLOAD push_message,
                        _in_ LOCATOR *xtv_locator)
{
    XSTATUS             xstatus                 = XSTATUS_ERROR;

    LPS_MUTEX_LOCK;
    xstatus = LPS_API_XpushDeleteXtvEvent(xtv_locator);

    if ((xstatus == XSTATUS_OK) || (xstatus == XSTATUS_ASYNCHRONOUS))
    {
        AddEMMToProcessedList(push_message.emm_id);
    }

    LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
             "LPS_API_XpushContentDelete", "xstatus [%d]", xstatus));

    LPS_MUTEX_UNLOCK;
    return xstatus;
}

/* @brief : Check if XPUSH EMM is already processed */
BOOLEAN LPS_API_IsXpushEMMProcessed(ULONG emm_id)
{
    BOOLEAN             is_processed            = FALSE;
    UBYTE               emm_index               = 0;

    LPS_MUTEX_LOCK;

    for (emm_index = 0; emm_index < f_emm_push_counter; emm_index++)
    {
        if (f_emm_push_emm_id_collection[emm_index] == emm_id)
        {
            is_processed = TRUE;
            break;
        }
    }

    LPS_MSG((CORE_SEVERITY_ENTRY,  INS_FILE_LINE,
             "LPS_API_IsXpushEMMProcessed",
             "emm_id[%d] is_processed [%d]", emm_id, is_processed));

    LPS_MUTEX_UNLOCK;
    return (is_processed);
}

STATUS LPS_API_IsXPushEventDeleteCriteriaMet(_in_ EMM_PUSH_PAYLOAD push_message,
    _in_ LOCATOR *xtv_locator, _out_ BOOLEAN *allow_delete)
{
    XSTATUS             xstatus                 = XSTATUS_OK;
    ANSI_TIME           ansi_time_palyoad       = {0};
    ANSI_TIME           ansi_time_xtv           = {0};
    ULONG               evt_start_time          = 0;

    LPS_MUTEX_LOCK;
    LPS_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
                    "LPS_API_IsXPushEventDeleteCriteriaMet", "Entry"));

    do {
        if ((NULL == xtv_locator) || (NULL == allow_delete))
        {
            xstatus = XSTATUS_INVALID_PARAMS;
            LPS_ERR((CORE_SEVERITY_ENTRY,  INS_FILE_LINE,
                     "LPS_API_IsXPushEventDeleteCriteriaMet", "XSTATUS_INVALID_PARAMS",
                     xstatus));
            break;
        }

        /* 01. Check if start time match is required for xpush event deletion */
        if (CLIENT_IsXPUSHStartTimeBasedDeletionSupported())
        {
            /* Start time match IS REQUIRED for deletion */

            /* 02. If the start date, time is not set in EMM payload, allow deletion */
            if (push_message.group_name_length == 0)
            {
                *allow_delete = TRUE;
                LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                         "LPS_API_IsXPushEventDeleteCriteriaMet", "Start Date, time is not set in EMM, allow_delete"));
                break;
            }

            /* 03. Get Event start time */
            if (XSTATUS_OK ==
                (xstatus = LPS_API_XCtlgGetXTVEventStartTime(xtv_locator, &evt_start_time)))
            {
                xstatus =
                    LPS_UTIL_ConvertAnsiTimeToAnsiTM(push_message.group_name_length,
                                                     &ansi_time_palyoad);
                xstatus |=
                    LPS_UTIL_ConvertAnsiTimeToAnsiTM(evt_start_time,
                                                     &ansi_time_xtv);

                LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                         "LPS_API_IsXPushEventDeleteCriteriaMet", "ConvertAnsiTimeToAnsiTM xstatus [%d]", xstatus));
                LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                         "LPS_API_IsXPushEventDeleteCriteriaMet", "ansi_time_xtv = [%d/%d/%d]",
                         ansi_time_xtv.tm_mday, (ansi_time_xtv.tm_mon + 1), (ansi_time_xtv.tm_year + 1900)));
                LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                         "LPS_API_IsXPushEventDeleteCriteriaMet", "ansi_time_palyoad = [%d/%d/%d]",
                         ansi_time_palyoad.tm_mday, (ansi_time_palyoad.tm_mon + 1), (ansi_time_palyoad.tm_year + 1900)));

                /* 04. Allow deletion if the given start time is matching with payload start time */
                if ((xstatus == XSTATUS_OK)
                    && (ansi_time_xtv.tm_year == ansi_time_palyoad.tm_year)
                    && (ansi_time_xtv.tm_mon == ansi_time_palyoad.tm_mon)
                    && (ansi_time_xtv.tm_mday == ansi_time_palyoad.tm_mday))
                {
                    *allow_delete = TRUE;
                    LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                             "LPS_API_IsXPushEventDeleteCriteriaMet", "Start Date, time MATCH, allow_delete"));
                }
            }
        }
        else
        {
            /* Start time match is NOT REQUIRED for deletion */
            *allow_delete = TRUE;
            LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                     "LPS_API_IsXPushEventDeleteCriteriaMet",
                     "CLIENT_IsXPUSHStartTimeBasedDeletionSupported [DISABLED], allow_delete"));
        }
    } while( FALSE );

    LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
             "LPS_API_IsXPushEventDeleteCriteriaMet", "xstatus = [%d]", xstatus));

    LPS_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,
                    "LPS_API_IsXPushEventDeleteCriteriaMet", "Exit"));
    LPS_MUTEX_UNLOCK;

    return (xstatus);
}

/**************************************************
* EMM FORMAT for FEATURE TARGETTED PUSH in this order
* Field                       Length
* Unique EMM Identifier       32 bits
* Code                        8 bits
* UCRID/UPID                  32 bits
* Group Id                    32 bits
* Group Type                  8 bits
* First Broadcast Date        32 bits
*******************************************************/
STATUS LPS_API_ParseXpushEMM(_in_ UBYTE * payload, _out_ EMM_PUSH_PAYLOAD* push_message)
{
    STATUS              status                  = ERROR;
    USHORT              payload_offset          = 1 ;

    LPS_MUTEX_LOCK;
    LPS_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
                    "LPS_API_ParseXpushEMM", "Entry"));

    if (payload != NULL)
    {
        /** Unique EMM Identifier from payload */
        PAYLOAD_COPY(&(push_message->emm_id), (payload + payload_offset), payload_offset, (sizeof(ULONG)));
        LPS_API_UTIL_ChangeEndianLong(&(push_message->emm_id),sizeof(ULONG));

        /* Copy code from payload */
        PAYLOAD_COPY(&(push_message->code), (payload + payload_offset), payload_offset, (sizeof(UBYTE)));
        LPS_MSG((CORE_SEVERITY_ENTRY,  INS_FILE_LINE,
                 "LPS_API_ParseXpushEMM", "push_message->code [%d]", push_message->code));

        if (push_message->code == EMM_PUSH_CODE_CONTENT_DELETE)
        {
            /** Copy URID from payload */
            PAYLOAD_COPY(&(push_message->ucrid), (payload + payload_offset), payload_offset, (sizeof(ULONG)));
            LPS_API_UTIL_ChangeEndianLong(&(push_message->ucrid),sizeof(ULONG));
        }

        /* Copy Group Id from payload  */
        PAYLOAD_COPY(&(push_message->group_id), (payload + payload_offset), payload_offset, (sizeof(ULONG)));
        LPS_API_UTIL_ChangeEndianLong(&(push_message->group_id),sizeof(ULONG));
        LPS_MSG((CORE_SEVERITY_ENTRY,  INS_FILE_LINE,
                 "LPS_API_ParseXpushEMM", "push_message->group_id [%d]", push_message->group_id));

        /* Copy Group Type from payload */
        PAYLOAD_COPY(&(push_message->group_type), (payload + payload_offset), payload_offset, (sizeof(UBYTE)));
        LPS_MSG((CORE_SEVERITY_ENTRY,  INS_FILE_LINE,
                 "LPS_API_ParseXpushEMM", "push_message->group_type [%d]", push_message->group_type));

        if (push_message->code == EMM_PUSH_CODE_CONTENT_DELETE)
        {
            PAYLOAD_COPY(&(push_message->group_name_length), (payload + payload_offset), payload_offset, (sizeof(ULONG)));
            APPBASE_ChangeEndianLong(&(push_message->group_name_length),sizeof(ULONG));
            LPS_MSG((CORE_SEVERITY_ENTRY,  INS_FILE_LINE,
                     "LPS_API_ParseXpushEMM", "push_message->group_name_length [%d]", push_message->group_name_length));
        }
        else
        {
             if (push_message->group_id != GROUP_PROGRAMME_ID_ILLEGAL)
             {
                 /* Copy group name lenght  */
                 PAYLOAD_COPY(&(push_message->group_name_length), (payload + payload_offset), payload_offset, (sizeof(UBYTE)));

                 /* Copy the group name  */
                 push_message->group_name = payload + payload_offset;
             }
        }
        status =OK;
    }

    LPS_MSG((CORE_SEVERITY_HIGH_REPORT,  INS_FILE_LINE,
             "LPS_API_ParseXpushEMM", "status [%d]", status));

    LPS_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,
                    "LPS_API_ParseXpushEMM", "Exit"));

    LPS_MUTEX_UNLOCK;
    return status;
}

STATUS LPS_API_XPUSH_ProcessEMMPushRequest(_in_ UBYTE *payload)
{
    STATUS              status                  = ERROR;
    XSTATUS             xstatus                 = XSTATUS_ERROR;
    XTV_SIGNUP_PROP     signup_prop             = {0};
    EMM_PUSH_PAYLOAD    push_message            = {0};

    LPS_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
                    "LPS_API_XPUSH_ProcessEMMPushRequest", "Entry"));

    /* Digiboxes shall discard the EMMs. */
    if (TRUE == LPSCONFIG_IsXTVSupported())
    {
        LPS_MSG((CORE_SEVERITY_ENTRY,  INS_FILE_LINE,
                 "LPS_API_XPUSH_ProcessEMMPushRequest",
                 "f_nw_quota_present = %d", f_nw_quota_present));

        if (LPS_API_IsXpushEnabled() == TRUE)
        {
            if (LPS_API_ParseXpushEMM(payload, &push_message) == OK)
            {
                signup_prop.group_id            = push_message.group_id;
                signup_prop.collection_type     = XTV_COLLECTION_TYPE_XPUSH;

                /* check for the group type of EMM. valid only if the group type is PUSH */
                if (push_message.group_type == EMM_GROUP_TYPE_PUSH)
                {
                    /* Read collection name only if it is not a delete EMM */
                    if (push_message.code != EMM_PUSH_CODE_CONTENT_DELETE)
                    {
                /*If the client define is set for SI, engine writes "0" to group name.When a new event gets added to catalog,
                engine checks the group name already in the catalog,If it has a leading "0",engine picks the group name from
                current SI tables and sets it in signup data base.This is only applicable for Tagetted xpush */
#ifdef FEATURE_TARGETTED_PUSH
                        if (PUSH_GROUP_NAME_SOURCE_SI == CLIENT_GetTargetedPushGroupNameSource())
                        {
                            LPS_MSG((CORE_SEVERITY_ENTRY,  INS_FILE_LINE,
                                     "LPS_API_XPUSH_ProcessEMMPushRequest",
                                     "TargetedPushGroupNamesource:SI"));

                            memset(signup_prop.collection_name, 0, MAX_SERIES_EVENT_NAME);
                        }
                        else
#endif /* FEATURE_TARGETTED_PUSH */
                        {
                            LPS_MSG((CORE_SEVERITY_ENTRY,  INS_FILE_LINE,
                                     "LPS_API_XPUSH_ProcessEMMPushRequest",
                                     "TargetedPushGroupNamesource:EMM"));
                                if (push_message.group_name_length > MAX_SERIES_EVENT_NAME )
                                {
                                    push_message.group_name_length = MAX_SERIES_EVENT_NAME;
                                }
                                memcpy(signup_prop.collection_name, push_message.group_name,
                                       push_message.group_name_length);
                        }
                    }
                    /** Check for Array whether EMM is present or not */
                    /* If present then just discard the EMM else proceed further */
                    if (!(LPS_API_IsXpushEMMProcessed(push_message.emm_id)))
                    {
                        switch(push_message.code)
                        {
                         case EMM_PUSH_CODE_SIGN_UP_DELETE:
                            LPS_MSG((CORE_SEVERITY_ENTRY,  INS_FILE_LINE,
                                     "LPS_API_XPUSH_ProcessEMMPushRequest",
                                     "[EMM_PUSH_CODE_SIGN_UP_DELETE]"));

                            xstatus =
                                ProcessEMMSignupDelete(signup_prop.collection_type,
                                                       push_message);

                            if (xstatus == XSTATUS_OK)
                            {
                                status = OK;
                                LPS_MSG((CORE_SEVERITY_ENTRY,  INS_FILE_LINE,
                                         "LPS_API_XPUSH_ProcessEMMPushRequest",
                                         "[EMM_PUSH_CODE_SIGN_UP_DELETE] : Success"));
                            }
                            break;

                         case EMM_PUSH_CODE_CONTENT_DELETE:
                            LPS_MSG((CORE_SEVERITY_ENTRY,  INS_FILE_LINE,
                                     "LPS_API_XPUSH_ProcessEMMPushRequest",
                                     "[EMM_PUSH_CODE_CONTENT_DELETE]"));

                            status = ProcessContentDelete(push_message);
                            if (status == OK)
                            {
                                LPS_MSG((CORE_SEVERITY_ENTRY,  INS_FILE_LINE,
                                         "LPS_API_XPUSH_ProcessEMMPushRequest",
                                         "[EMM_PUSH_CODE_CONTENT_DELETE] : Success"));
                            }
                            break;

#ifdef FEATURE_TARGETTED_PUSH
                         case EMM_PUSH_CODE_SIGN_UP_JOIN:
                            LPS_MSG((CORE_SEVERITY_ENTRY,  INS_FILE_LINE,
                                     "LPS_API_XPUSH_ProcessEMMPushRequest",
                                     "[EMM_PUSH_CODE_SIGN_UP_JOIN]"));

                            xstatus = ProcessSignupJoin(signup_prop, push_message);
                            if (xstatus == XSTATUS_OK)
                            {
                                status = OK;
                            }
                            break;
#endif

                         default:
                            status = OK;
                            AddEMMToProcessedList(push_message.emm_id);
                            LPS_ERR((CORE_SEVERITY_ENTRY,  INS_FILE_LINE,
                                     "LPS_API_XPUSH_ProcessEMMPushRequest",
                                     "[default] : Invalid Code in Targetted Push EMM"));
                            break;
                        }
                    }
                    else
                    {
                        LPS_ERR((CORE_SEVERITY_ENTRY,  INS_FILE_LINE,
                                 "LPS_API_XPUSH_ProcessEMMPushRequest",
                                 "EMM is already Processed!, ignoring repeat EMM"));
                    }
                }
                else
                {
                    LPS_ERR((CORE_SEVERITY_ENTRY,  INS_FILE_LINE,
                             "LPS_API_XPUSH_ProcessEMMPushRequest",
                             "It is not a PUSH EMM. Wrong Group Type."));
                }
            }
            else
            {
                LPS_ERR((CORE_SEVERITY_ENTRY,  INS_FILE_LINE,
                         "LPS_API_XPUSH_ProcessEMMPushRequest",
                         "Unable to parse Push EMM"));
            }
        }
    }
    else
    {
        LPS_ERR((CORE_SEVERITY_ENTRY,  INS_FILE_LINE,
                 "LPS_API_XPUSH_ProcessEMMPushRequest",
                 "XTV bit is not set in card... Not Parsing EMM"));
    }

    LPS_MSG((CORE_SEVERITY_ENTRY,  INS_FILE_LINE,
             "LPS_API_XPUSH_ProcessEMMPushRequest", "status [%d]", status));

    LPS_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,
                   "LPS_API_XPUSH_ProcessEMMPushRequest", "Exit"));
    return status;
}

#if (!defined (FEATURE_TARGETTED_PUSH)) || defined (DAI_BDL_DELIVERY)
STATUS LPS_API_XPUSH_CridHandler(_in_ const void *payload)
{
    XSTATUS             xstatus                 = XSTATUS_ERROR;
    XTV_SIGNUP_PROP     signup_prop             = {0};
    XSIGNUP_HANDLE      signup_handle           = XSIGNUP_ILLEGAL_HANDLE;
    PL_NEW_PUSH_CRID    *push_crid              =(PL_NEW_PUSH_CRID*)payload;
    USHORT              event_name_size         = MAX_SERIES_EVENT_NAME - 1;
#ifdef FEATURE_USB_XTVLITE
    BOOLEAN     pluggable_device_allow_xpush    = LPSCONFIG_IsPVRFeatureAllowed(
                                                            LPS_PLUGGABLE_DEVICE_FEATURE_XPUSH);
#endif

    LPS_MUTEX_LOCK;
    LPS_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
                    "LPS_API_XPUSH_CridHandler", "Entry"));

    /* Digiboxes shall discard the event for new push crid. */
    if (TRUE == LPSCONFIG_IsXTVSupported())
    {
        LPS_MSG((CORE_SEVERITY_ENTRY,  INS_FILE_LINE,
                 "LPS_API_XPUSH_CridHandler", "f_nw_quota_present [%d]",
                 f_nw_quota_present));

        if (f_nw_quota_present == XTRUE)
        {
#ifdef FEATURE_USB_XTVLITE
            if (TRUE == pluggable_device_allow_xpush)
#endif
            {
                if (LPS_TIMEUTIL_IsTimeExpired(push_crid->exp_date) == FALSE)
                {
                    signup_prop.group_id            = push_crid->push_id;

                    LPS_MSG((CORE_SEVERITY_WARNING,  INS_FILE_LINE,
                             "LPS_API_XPUSH_CridHandler", "signup_prop.group_id [%d]",
                             signup_prop.group_id));

                    signup_prop.collection_exp_date = 0;
                    signup_prop.locator.loc.evt_ref = push_crid->event_ref;
                    signup_prop.locator.loc_type    = LOCATOR_TYPE_DVB_EVENT;
                    signup_prop.collection_type     = XTV_COLLECTION_TYPE_XPUSH;

#if !defined (DAI_BDL_DELIVERY)
                    if (LPSSIGNUP_IsPushService(&(signup_prop.locator)) && IsAllowedXpushService(&(signup_prop.locator)))
#endif
                    {
                        if (LPS_API_XSignupValidate(&signup_prop, &signup_handle) == XSTATUS_OK)
                        {
#ifdef FEATURE_UPNP_MEDIASERVER
                            LPS_API_REMOTESRSACTION_NotifySignupActions(signup_handle.id,
                                            SRS_NOTIFY_SIGNUPS_ADDED, signup_prop.collection_type);
#endif
                            xstatus =
                                LPS_API_XSignupCreateSignupProperties(&signup_prop.locator, &signup_prop);

#if !defined (DAI_BDL_DELIVERY)
                             /* For XPUSH via CRID, event name should be read from EIT */
                             xstatus =
                                LPSDVBEIM_GetEventName(&signup_prop.locator,
                                                       signup_prop.collection_name,
                                                       &event_name_size);
#endif
                            LPS_MSG((CORE_SEVERITY_WARNING,  INS_FILE_LINE,
                                     "LPS_API_XPUSH_CridHandler",
                                     "Locator[N%d:T%d:S%d:E%d], xstatus = [%d], collection_name = [%s]",
                                     signup_prop.locator.loc.evt_ref.original_network_id,
                                     signup_prop.locator.loc.evt_ref.transport_stream_id,
                                     signup_prop.locator.loc.evt_ref.service_id,
                                     signup_prop.locator.loc.evt_ref.event_id,
                                     xstatus, signup_prop.collection_name));

                            if (xstatus == XSTATUS_OK)
                            {
                                xstatus =
                                    LPS_API_XSignupProcessSignupAction(&signup_prop, signup_handle);
                            }
                            else
                            {
                                LPS_ERR((CORE_SEVERITY_WARNING,  INS_FILE_LINE,
                                         "LPS_API_XPUSH_CridHandler", "LPS_API_XSignupCreateSignupProperties Failed!"));
                            }
                        }
                        else
                        {
                            LPS_ERR((CORE_SEVERITY_WARNING,  INS_FILE_LINE,
                                     "LPS_API_XPUSH_CridHandler", "LPS_API_XSignupValidate Failed!"));
                        }
                    }
#if !defined (DAI_BDL_DELIVERY)
                    else
                    {
                        LPS_ERR((CORE_SEVERITY_WARNING,  INS_FILE_LINE,
                                 "LPS_API_XPUSH_CridHandler", "It is not a valid  push service"));
                    }
#endif
                }
                else
                {
                    LPS_ERR((CORE_SEVERITY_WARNING,  INS_FILE_LINE,
                             "LPS_API_XPUSH_CridHandler", "Signup is already expired"));
                }
            }
        }
    }
    else
    {
        LPS_ERR((CORE_SEVERITY_WARNING,  INS_FILE_LINE,
                 "LPS_API_XPUSH_CridHandler",
                 "XTV bit is not set in card... Not handling event for new push crid"));
    }

    LPS_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,
                    "LPS_API_XPUSH_CridHandler", "Exit"));

    LPS_MUTEX_UNLOCK;
    return xstatus;
}
#endif /* FEATURE_TARGETTED_PUSH */

/*******************************************************************************************
                                INERNAL LPS FUNCTIONS
 *****************************************************************************************/
#ifdef FEATURE_PPVR_SUPPORT
XSTATUS LPSXPUSH_GetGenreMatchedSignupInfo(_in_  XTV_COLLECTION_INFO *push_signup_info,
                                           _in_  XTV_COLLECTION_EVENT_FILTER *xtv_collection_event_filter,
                                           _out_ BOOLEAN *sign_up_add_to_list)
{
    DBP_CONTENT_REQUEST_RESULT req_res  = INITIALIZE_DBP_CONTENT_REQUEST_RESULT;
    DBP_CONTENT_REQUEST content_request = INITIALIZE_DBP_CONTENT_REQUEST;
    DBP_CONTENT_RESULT content_result   = INITIALIZE_DBP_CONTENT_RESULT;
    DBP_CONTENT_RES_PROP_VALUE  ppvr_result_prop[1] = {INITIALIZE_DBP_CONTENT_RES_PROP_VALUE};
    SYSTEM_STATUS sstatus               = DP_API_STATUS_NOT_OK;
    EMD_PLANNER_PROP pvr_property_id    = EMD_PLANNER_PROP_PARENTAL_RATING;
    ULONG max_parental_rating           = 0;
    UBYTE sql_query[LPS_XPUSH_LIST_SQL_STR_LEN] = {0};
    USHORT len = 0;

    LPS_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE, " LPSXPUSH_GetGenreMatchedSignupInfo ", "Entry"));
    LPS_MUTEX_LOCK;

    /* filter Push Screen events */
    if (SYSTEM_STATUS_IS_OK(LPS_DP_FILTER_AppendXPushEvents(sql_query, 0)))
    {
        sprintf((char *)(sql_query + strlen((const char *)sql_query)), SQL_AND);
        sstatus |= DP_UTIL_AddInt(PVRDB_DB_TYPE_PLANNER, sql_query, EMD_PLANNER_PROP_SIGNUP_HDL_ID, push_signup_info->signup_id, NULL);
    }

    /* Add User filter */
    if (xtv_collection_event_filter != NULL)
    {
        LPS_MSG((CORE_SEVERITY_FATAL, INS_FILE_LINE, "LPSXPUSH_GetGenreMatchedSignupInfo : ",
            "filter_mask [0x%x] negation[%d] event_category[0x%x] event_category_mask[0x%x] dvb_filter_mask[0x%x] serv_type_mask[0x%x]",
            xtv_collection_event_filter->filter_mask, xtv_collection_event_filter->negation,
            xtv_collection_event_filter->event_category, xtv_collection_event_filter->event_category_mask,
            xtv_collection_event_filter->dvb_service_filter.filter_mask,
            xtv_collection_event_filter->dvb_service_filter.serv_type_mask));

        len = strlen((const char *)sql_query);
        len += sprintf((char *)(sql_query + len), SQL_AND);

        if (TRUE == ValidateGenreMatch(xtv_collection_event_filter, sql_query + len))
        {
            len = strlen((const char *)sql_query);
            len += sprintf((char *)(sql_query + len), SQL_AND);
        }

        if (TRUE == ValidateServiceFilterMatch(xtv_collection_event_filter, sql_query + len))
        {
            len = strlen((const char *)sql_query);
            len += sprintf((char *)(sql_query + len), SQL_AND);
        }

        if (FALSE == ValidatePrivateEPGDataMatch(xtv_collection_event_filter, sql_query + len))
        {
            len = strlen((const char *)sql_query);
            sql_query[len - strlen((char *)SQL_AND)] = '\0';
        }
    }

    req_res.request = &content_request;
    req_res.result = &content_result;
    content_request.filter_str = &sql_query[0];

    /* Number of recorded events in the given signup id */
    if (SYSTEM_STATUS_IS_OK(sstatus = DBP_GetContentCountEx(&req_res)))
    {
        push_signup_info->number_of_push_recordings = content_result.total_available_results;
    }

    /* On valid event get maximum PR value */
    if (0 != content_result.total_available_results)
    {
        if ((sign_up_add_to_list != NULL) && (*sign_up_add_to_list == FALSE))
        {
            *sign_up_add_to_list = TRUE;
        }

        /* To get maximum PR value */
        sprintf((char *)(sql_query + strlen((const char *)sql_query)),
            SQL_ORDER_BY"%s"SQL_DESCENDING, DP_DB_GetPropertyName(PVRDB_DB_TYPE_PLANNER, pvr_property_id));

        /* Initialize the request properties */
        content_request.num_of_req_results = 1;
        content_request.content_req_prop.prop_id_list = (ULONG *)&pvr_property_id;
        content_result.content_res_props = &ppvr_result_prop[0];

        DBP_UPDATE_INT_CONTENT_RES_PROP(ppvr_result_prop, &max_parental_rating, content_request.content_req_prop.num_props);

        /* Maxium parental rating among recorded events in the given signup id */
        if (SYSTEM_STATUS_IS_OK(sstatus = DBP_GetContent(&content_request, &content_result)))
        {
            push_signup_info->max_parental_rating = (XUSHORT)max_parental_rating;
        }
    }
    else
    {
        /* Filtered catalog is empty */
        sstatus = DP_API_STATUS_OK;

        /* If The genre mask is not set then return add to list as true */
        if ((sign_up_add_to_list != NULL) && (xtv_collection_event_filter != NULL) &&
                ((xtv_collection_event_filter->filter_mask & COLLECTION_LIST_FILTER_EVENT_CATEGORY_MASK) == 0))
        {
            *sign_up_add_to_list = TRUE;
        }
    }

    LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, " LPSXPUSH_GetGenreMatchedSignupInfo ",
        "sstatus=0x%x *num_of_signup %ld PR %d",
        sstatus, push_signup_info->number_of_push_recordings, push_signup_info->max_parental_rating));

    LPS_MUTEX_UNLOCK;
    LPS_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE, " LPSXPUSH_GetGenreMatchedSignupInfo ", "Exit"));
    return DP_DB_MapSystemStatusToXstatus(sstatus);
}
#else
XSTATUS LPSXPUSH_GetGenreMatchedSignupInfo(_in_  XTV_COLLECTION_INFO *push_signup_info,
                                           _in_  XTV_COLLECTION_EVENT_FILTER *xtv_collection_event_filter,
                                           _out_ BOOLEAN *sign_up_add_to_list)
{
    XSTATUS             xstatus                 = XSTATUS_ERROR;
    XCATHANDLE          catalog_handle          = XCATHANDLE_ILLEGAL;
    XPROGHANDLE         curr_prog_handle        = XPROGHANDLE_ILLEGAL ;
    XPROGHANDLE         next_prog_handle        = XPROGHANDLE_ILLEGAL   ;
    XSIGNUP_HANDLE      xsignup_handle          = XSIGNUP_ILLEGAL_HANDLE;
    XUSHORT             num_recordings          = 0;
    XUCHAR              rating                  = 0;
    XUSHORT             max_parental_rating     = 0;
    BOOLEAN             found_reqd_signup       = FALSE;
    BOOLEAN             can_be_added            = TRUE;

    /* Get the filtered catalog handler */
    catalog_handle = LPSXCTLGSER_GetXTVFilterCatalogHandle();

    /* Set the Filter type and Sort type*/
    if ((xstatus = LPSXCTLGSER_SetXTVCatalogFilterAndSort(catalog_handle, E_XFILTER_PUSH_SCREEN, E_XSORT_SIGNUP_HANDLE)) != XSTATUS_OK)
    {
        LPS_ERR((CORE_SEVERITY_FATAL, INS_FILE_LINE, "\n LPSXCTLGSER_SetXTVCatalogFilterAndSort: ",
            "Illegal XTV Filter/Sort Type"));
    }
    else
    {
        /* Get the first program handle from filterd catalog*/
        xstatus = LPSXCTLGSER_OpenXTVEventList(catalog_handle, E_XSORT_NONE, &curr_prog_handle);

        if (curr_prog_handle == XPROGHANDLE_ILLEGAL)
        {
            /* Filtered catalog is empty */
            xstatus = XSTATUS_OK;

            /* If The genre mask is not set then return add to list as true */
            if ((sign_up_add_to_list != NULL) && (xtv_collection_event_filter != NULL) &&
            ((xtv_collection_event_filter->filter_mask & COLLECTION_LIST_FILTER_EVENT_CATEGORY_MASK) == 0))
            {
                *sign_up_add_to_list = TRUE;
            }
        }

        while ((curr_prog_handle != XPROGHANDLE_ILLEGAL) && (xstatus == XSTATUS_OK))
        {
            /* get the signup id for the given program handle */
            xstatus = LPSXCTLGSER_GetXTVEventSignupHandle(catalog_handle,curr_prog_handle,&xsignup_handle);

            if ((xstatus == XSTATUS_OK) && (push_signup_info->signup_id == xsignup_handle.id))
            {
                /* get the parenatal rating for the given program handle */
                xstatus = LPSXCTLGSER_GetXTVEventRating(catalog_handle,curr_prog_handle,&rating);
                found_reqd_signup = TRUE;

                if (xtv_collection_event_filter != NULL)
                {
                    /* Check for Genre match */
                    can_be_added = ValidateGenreMatch(catalog_handle,
                            curr_prog_handle, xtv_collection_event_filter);

                    if (can_be_added == TRUE)
                    {
                        /* Check for Service filter match */
                        can_be_added = ValidateServiceFilterMatch(catalog_handle,
                                curr_prog_handle, xtv_collection_event_filter);
                    }

                    if (can_be_added == TRUE)
                    {
                        /* Check for Service EPG Private info bytes match */
                        can_be_added = ValidatePrivateEPGDataMatch(catalog_handle,
                                curr_prog_handle, xtv_collection_event_filter);
                    }
                }

                if (can_be_added == TRUE)
                {
                    num_recordings++;
                    if (rating > max_parental_rating)
                    {
                        max_parental_rating = rating;
                    }
                    if ((sign_up_add_to_list != NULL) && (*sign_up_add_to_list == FALSE))
                    {
                        *sign_up_add_to_list = can_be_added;
                    }
                }
            }
            else if (found_reqd_signup)
            {
                /* We have populated all the recorded items for given signup id... break from while*/
                break;
            }
            /* Get the next program handle from filterd catalog*/
            xstatus = LPSXCTLGSER_GetXTVEventListNextProgramHandler(catalog_handle,curr_prog_handle, &next_prog_handle);

            if ((xstatus != XSTATUS_OK) || (next_prog_handle == XPROGHANDLE_ILLEGAL))
            {
                /* We havereached end of filtered catalog ... break from while*/
                xstatus = XSTATUS_OK;
                break;
            }
            curr_prog_handle = next_prog_handle;
            next_prog_handle = XPROGHANDLE_ILLEGAL;
        }

        /* Number of recorded events in the given signup id*/
        push_signup_info->number_of_push_recordings = num_recordings;

        /* Maxium parental rating among recoeded events in the given signup id*/
        push_signup_info->max_parental_rating = max_parental_rating;
    }

    return xstatus;
}
#endif /* FEATURE_PPVR_SUPPORT */

/*******************************************************************************************
                                STATIC FUNCTIONS
 *****************************************************************************************/
#ifdef FEATURE_PPVR_SUPPORT
static BOOLEAN ValidateGenreMatch(_in_ XTV_COLLECTION_EVENT_FILTER *xtv_collection_event_filter, _out_ UBYTE *sql_query)
{
    BOOLEAN is_filter_added = FALSE;

    if (((xtv_collection_event_filter->filter_mask &
            COLLECTION_LIST_FILTER_EVENT_CATEGORY_MASK) == COLLECTION_LIST_FILTER_EVENT_CATEGORY_MASK) &&
            ((xtv_collection_event_filter->event_category & GENRE_MASK) != 0))
    {
        if (((xtv_collection_event_filter->filter_mask &
                COLLECTION_LIST_FILTER_NEGATION_CATEGORY_MASK) == COLLECTION_LIST_FILTER_NEGATION_CATEGORY_MASK) &&
                (xtv_collection_event_filter->negation == TRUE))
        {
            /* Confusing logic impl as MATCH_GENRE */
            /* Genre:4bits and Sub-Genre:4bits */
            sprintf((char *)(sql_query + strlen((const char *)sql_query)),
                "((((%s & %d) & %d) != %d) %s (((%s & %d) & %d) != %d))",
                (char *)DP_DB_GetPropertyName(PVRDB_DB_TYPE_PLANNER, EMD_PLANNER_PROP_GENRE), FIRST_NIBBLE,
                ((xtv_collection_event_filter->event_category_mask >> SIZE_OF_NIBBLE) & FIRST_NIBBLE),
                (((xtv_collection_event_filter->event_category >> SIZE_OF_NIBBLE) & FIRST_NIBBLE) &
                ((xtv_collection_event_filter->event_category_mask >> SIZE_OF_NIBBLE) & FIRST_NIBBLE)),
                SQL_OR,
                (char *)DP_DB_GetPropertyName(PVRDB_DB_TYPE_PLANNER, EMD_PLANNER_PROP_SUBGENRE), FIRST_NIBBLE,
                (xtv_collection_event_filter->event_category_mask & FIRST_NIBBLE),
                ((xtv_collection_event_filter->event_category & FIRST_NIBBLE) &
                ((xtv_collection_event_filter->event_category_mask & FIRST_NIBBLE))));
        }
        else
        {
            sprintf((char *)(sql_query + strlen((const char *)sql_query)),
                "((((%s & %d) & %d) == %d) %s (((%s & %d) & %d) == %d))",
                (char *)DP_DB_GetPropertyName(PVRDB_DB_TYPE_PLANNER, EMD_PLANNER_PROP_GENRE), FIRST_NIBBLE,
                ((xtv_collection_event_filter->event_category_mask >> SIZE_OF_NIBBLE) & FIRST_NIBBLE),
                (((xtv_collection_event_filter->event_category >> SIZE_OF_NIBBLE) & FIRST_NIBBLE) &
                ((xtv_collection_event_filter->event_category_mask >> SIZE_OF_NIBBLE) & FIRST_NIBBLE)),
                SQL_AND,
                (char *)DP_DB_GetPropertyName(PVRDB_DB_TYPE_PLANNER, EMD_PLANNER_PROP_SUBGENRE), FIRST_NIBBLE,
                (xtv_collection_event_filter->event_category_mask & FIRST_NIBBLE),
                ((xtv_collection_event_filter->event_category & FIRST_NIBBLE) &
                (xtv_collection_event_filter->event_category_mask & FIRST_NIBBLE)));
        }
        is_filter_added = TRUE;
    }
    return is_filter_added;
}

static BOOLEAN ValidateServiceFilterMatch(_in_ XTV_COLLECTION_EVENT_FILTER *xtv_collection_event_filter, _out_ UBYTE *sql_query)
{
    USHORT query_index = strlen((char *)sql_query);
    ULONG serv_type_mask = SERV_TYPE_MASK_DIGITAL_TV;
    ULONG service_type = 0;
    BOOLEAN is_filter_added = FALSE;

    LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "ValidateServiceFilterMatch ",
        "ServiceMaskToSQL SQL before %s %d, mask[%x]", sql_query, query_index,
        xtv_collection_event_filter->dvb_service_filter.serv_type_mask));

    if (((xtv_collection_event_filter->filter_mask & COLLECTION_LIST_FILTER_SERVICE_MASK)
            == COLLECTION_LIST_FILTER_SERVICE_MASK) &&
        ((xtv_collection_event_filter->dvb_service_filter.filter_mask & DVB_SERVICE_FILTER_MASK_SERVICE_TYPE)
            == DVB_SERVICE_FILTER_MASK_SERVICE_TYPE) &&
        (SERV_TYPE_MASK_ALL != xtv_collection_event_filter->dvb_service_filter.serv_type_mask))
    {
        while (serv_type_mask <= SERV_TYPE_MASK_LAST)
        {
            if (((xtv_collection_event_filter->dvb_service_filter.serv_type_mask & serv_type_mask) > 0) &&
                ((service_type = LPSSERVICE_GetServTypeFromMask(serv_type_mask)) > 0))
            {
                if (FALSE == is_filter_added)
                {
                    is_filter_added = TRUE;
                    query_index += sprintf((char *)&sql_query[query_index], SQL_OPEN_PARENTHESIS);
                }

                query_index = strlen((char *)sql_query);

                DP_UTIL_AddInt(PVRDB_DB_TYPE_PLANNER, sql_query + query_index,
                    EMD_PLANNER_PROP_SERVICE_TYPE, service_type, SQL_OR);
            }
            serv_type_mask = serv_type_mask << 1;
        }

        if (TRUE == is_filter_added)
        {
            /* Removing the last OR */
            query_index -= strlen((char *)SQL_OR);
            sprintf((char *)&sql_query[query_index], SQL_CLOSE_PARENTHESIS);
        }
    }

    LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "ValidateServiceFilterMatch ",
        "ServiceMaskToSQL SQL AFTER %s", sql_query));

    return is_filter_added;
}

static BOOLEAN ValidatePrivateEPGDataMatch(_in_ XTV_COLLECTION_EVENT_FILTER *xtv_collection_event_filter, _out_ UBYTE *sql_query)
{
    DBP_CONTENT_ELEMENT filter_content_element  = INITIALIZE_DBP_CONTENT_ELEMENT;
    DBP_CONTENT_PROPERTY filter_property[1]     = {INITIALIZE_DBP_CONTENT_PROPERTY};
    BOOLEAN is_filter_added = FALSE;

    if ((xtv_collection_event_filter->filter_mask &
            COLLECTION_LIST_FILTER_EPG_INFO_MASK) == COLLECTION_LIST_FILTER_EPG_INFO_MASK)
    {
        filter_content_element.content_property = &filter_property[0];

        DBP_UPDATE_PRIV_CONTENT_PROP(filter_property, EMD_PLANNER_PROP_EPG_PRIVATE_DATA,
            xtv_collection_event_filter->epg_info_mask, EPGE_MAX_EPG_BIT_INFO_LENGTH,
            filter_content_element.num_of_properties);

        DBP_FormatContentQueryEx(PVRDB_DB_TYPE_PLANNER, &filter_content_element,
            (UBYTE *)SQL_EQUALS, NULL, (UBYTE *)(sql_query + strlen((const char *)sql_query)));

        is_filter_added = TRUE;
    }
    return is_filter_added;
}

#else

static BOOLEAN ValidateGenreMatch(_in_ XCATHANDLE catalog_handle,
                                  _in_ XPROGHANDLE prog_handle,
                                  _in_ XTV_COLLECTION_EVENT_FILTER *xtv_collection_event_filter)
{
    XSTATUS             xstatus                 = XSTATUS_ERROR;
    XUCHAR              genre                   = 0;
    BOOLEAN             matched                 = TRUE;

    if ((xtv_collection_event_filter->filter_mask &
                COLLECTION_LIST_FILTER_EVENT_CATEGORY_MASK) == COLLECTION_LIST_FILTER_EVENT_CATEGORY_MASK)
    {
        if (( xstatus = LPSXCTLGSER_GetXTVEventGenere(catalog_handle,prog_handle,&genre)) == XSTATUS_OK)
        {
            if (((xtv_collection_event_filter->filter_mask &
                COLLECTION_LIST_FILTER_NEGATION_CATEGORY_MASK) == COLLECTION_LIST_FILTER_NEGATION_CATEGORY_MASK) &&
                (xtv_collection_event_filter->negation == TRUE))
            {
                matched = !(MATCH_GENRE(xtv_collection_event_filter->event_category,
                            genre, xtv_collection_event_filter->event_category_mask));
            }
            else
            {
                matched = MATCH_GENRE(xtv_collection_event_filter->event_category,
                            genre, xtv_collection_event_filter->event_category_mask);
            }
        }
    }
    return matched;
}

static BOOLEAN ValidateServiceFilterMatch(_in_ XCATHANDLE catalog_handle,
                                          _in_ XPROGHANDLE prog_handle,
                                          _in_ XTV_COLLECTION_EVENT_FILTER *xtv_collection_event_filter)
{
    ULONG               svc_type_mask           = SERV_TYPE_MASK_UNKNOWN;
    BOOLEAN             matched                 = TRUE;
    SERVICE_TYPE        dvb_service_type        = SRVC_TYPE_NDS_ALL_TYPES;

    if ((xtv_collection_event_filter->filter_mask &
            COLLECTION_LIST_FILTER_SERVICE_MASK) == COLLECTION_LIST_FILTER_SERVICE_MASK)
    {
        if ((xtv_collection_event_filter->dvb_service_filter.filter_mask &
            DVB_SERVICE_FILTER_MASK_SERVICE_TYPE) == DVB_SERVICE_FILTER_MASK_SERVICE_TYPE)
        {
            if (LPSXCTLGSER_GetXTVEventDVBServiceType(catalog_handle, prog_handle,
                    &dvb_service_type) == XSTATUS_OK)
            {
                svc_type_mask = LPSSERVICE_GetServTypeMaskFromServType(dvb_service_type);

                if ((svc_type_mask & xtv_collection_event_filter->dvb_service_filter.serv_type_mask) != svc_type_mask)
                {
                    matched = FALSE;
                }
            }
        }
    }
    return matched;
}

static BOOLEAN ValidatePrivateEPGDataMatch(_in_ XCATHANDLE catalog_handle,
                                           _in_ XPROGHANDLE prog_handle,
                                           _in_ XTV_COLLECTION_EVENT_FILTER *xtv_collection_event_filter)
{
    BOOLEAN             match_epginfo           = TRUE;
    XSTATUS             xstatus                 = XSTATUS_ERROR;
    UBYTE               xtv_catalog_private_data[XCATALOG_EPG_PRIVATE_DATA_MAX_LEN] = {0};
    USHORT              length                  = 0;
    USHORT              counter                 = 0;
    LOCATOR             xtv_locator             = {0};

    if ((xtv_collection_event_filter->filter_mask &
        COLLECTION_LIST_FILTER_EPG_INFO_MASK) == COLLECTION_LIST_FILTER_EPG_INFO_MASK)
    {
        xstatus = LPSXCTLGSER_GetXTVEventLocator(catalog_handle, prog_handle, &xtv_locator);

        if (xstatus == XSTATUS_OK)
        {
            LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "ValidatePrivateEPGDataMatch ",
                        "[mask COLLECTION_LIST_FILTER_EPG_INFO_MASK set]"));
            xstatus = LPSXCTLGSER_GetXTVEventPrivateData(&xtv_locator,
                        XTV_EPG_INFO_BIT, xtv_catalog_private_data, &length);

            if (xstatus == XSTATUS_OK)
            {
                for (counter = 0; counter < length; counter++)
                {
                    if (!((((ULONG)(xtv_catalog_private_data[counter]))&(xtv_collection_event_filter->epg_info_mask[counter])) == xtv_collection_event_filter->epg_info_mask[counter]))
                    {
                        match_epginfo = FALSE;
                        LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "ValidatePrivateEPGDataMatch ",
                            "[match_epginfo = FALSE]"));
                        break;
                    }
                 }
            }
        }
        else
        {
            LPS_ERR((CORE_SEVERITY_FATAL, INS_FILE_LINE, "ValidatePrivateEPGDataMatch ",
                "[XTVSIM_GetXTVEventPrivateData xstatus =%d]",xstatus));
        }
    }
    return match_epginfo;
}
#endif /* FEATURE_PPVR_SUPPORT */

static XSTATUS SetSignupResDefaults(void)
{
    STATUS              status                  = OK;
    ULONG               jit_window              = 0;
    ULONG               quick_search_duration   = 0;

    jit_window            = CLIENT_GetJitWindow();
    quick_search_duration = CLIENT_GetQuickSearchDuration();

    if (jit_window != 0)
    {
        status = APISignupResSetJITWindow(jit_window);
        LPS_MSG((CORE_SEVERITY_ENTRY,  INS_FILE_LINE,
                 "SetSignupResDefaults",
                 "APISignupResSetJITWindow status [%d]", status));
    }

    if ((status == OK) && (quick_search_duration != 0))
    {
        status =
            APISignupResSetQuickSearchInterval(quick_search_duration);
    }

    LPS_MSG((CORE_SEVERITY_ENTRY,  INS_FILE_LINE,
             "SetSignupResDefaults", "status [%d], jit_window = [%d], search_duration = [%d]",
              status, jit_window, quick_search_duration));

    return status;
}

/* @brief : Add XPUSH EMM to processed list */
static void AddEMMToProcessedList(ULONG emm_id)
{
    UBYTE               emm_index               = 0;

    if (f_emm_push_counter < EPGE_MAX_EMM_PUSH_SUPPORTED)
    {
        f_emm_push_emm_id_collection[f_emm_push_counter] = emm_id;
        f_emm_push_counter++;
    }
    else
    {
        /* Removing the first item from the array, which is the oldest one.
         * Shifting all other items down so that new emm_id can be stored
         *  at the last index */
        for (emm_index = 0; emm_index < (EPGE_MAX_EMM_PUSH_SUPPORTED - 1);
             emm_index++)
        {
            f_emm_push_emm_id_collection[emm_index] =
                        f_emm_push_emm_id_collection[emm_index + 1];
        }
        /* Store the emm_id at last index */
        f_emm_push_emm_id_collection[emm_index] = emm_id;
    }
}

static XSTATUS ProcessEMMSignupDelete(_in_ XTV_COLLECTION_TYPE collection_type,
                        EMM_PUSH_PAYLOAD push_message)
{
    XSTATUS             xstatus                 = XSTATUS_ERROR;
    XSIGNUP_ID         *xsignup_id              = NULL;
    XULONG              num_of_signups          = 0;
#ifdef FEATURE_UPNP_MEDIASERVER
    XSIGNUP_ID          removed_signup_id       = XSIGNUP_ILLEGAL_ID;
    XULONG              sign_up_index           = 0;
#endif
    if (push_message.group_id == GROUP_PROGRAMME_ID_ILLEGAL)
    {
#ifdef FEATURE_UPNP_MEDIASERVER
        LPS_API_XSignupGetNumOfSignups(collection_type, &num_of_signups);
        xsignup_id = (XSIGNUP_ID *)APIMalloc(num_of_signups * (sizeof(XSIGNUP_ID)));
#endif
        xstatus =
            LPS_API_XSignupDeleteAll(collection_type,
                                     XTV_EVENT_CANCEL_OPTION_DELETE_ALL_EPISODE_RETAIN_SAVED,
                                     xsignup_id, &num_of_signups);

        if (XSTATUS_OK == xstatus)
        {
            LPS_MSG((CORE_SEVERITY_ENTRY,  INS_FILE_LINE,
                     "ProcessEMMSignupDelete",
                     "[LPS_API_XSignupDeleteAll] : group ID is FF. Deleted all signup!"));

            AddEMMToProcessedList(push_message.emm_id);
        }
        else
        {
            LPS_MSG((CORE_SEVERITY_ENTRY,  INS_FILE_LINE,
                     "ProcessEMMSignupDelete",
                     "[LPS_API_XSignupDeleteAll] : xstatus = %d", xstatus));
        }
#ifdef FEATURE_UPNP_MEDIASERVER
        if (NULL != xsignup_id)
        {
            for (;sign_up_index < num_of_signups; sign_up_index++)
            {
                LPS_API_REMOTESRSACTION_NotifySignupActions(xsignup_id[sign_up_index],
                        SRS_NOTIFY_SIGNUPS_REMOVED, collection_type);
            }
            APIFree(xsignup_id);
        }
#endif
    }
    else
    {
#ifdef FEATURE_UPNP_MEDIASERVER
        xsignup_id = &removed_signup_id;
#endif
        xstatus =
            LPS_API_XSignupDelete(collection_type, push_message.group_id,
                                  XTV_EVENT_CANCEL_OPTION_DELETE_ALL_EPISODE_RETAIN_SAVED,
                                  xsignup_id);

#ifdef FEATURE_UPNP_MEDIASERVER
        if (XSTATUS_OK == xstatus)
        {
            LPS_API_REMOTESRSACTION_NotifySignupActions(removed_signup_id,
                        SRS_NOTIFY_SIGNUPS_REMOVED, collection_type);
        }
#endif /* FEATURE_UPNP_MEDIASERVER */

        if (xstatus == XSTATUS_OK)
        {
            LPS_MSG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
                     "ProcessEMMSignupDelete",
                     "[LPS_API_XSignupDelete] : successful for the group = %d",
                     push_message.group_id));

            AddEMMToProcessedList(push_message.emm_id);
        }
        else
        {
            LPS_MSG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
                     "ProcessEMMSignupDelete",
                     "[LPS_API_XSignupDelete] : xstatus = %d", xstatus));
        }
    }

    return xstatus;
}

static STATUS ProcessContentDelete(EMM_PUSH_PAYLOAD push_message)
{
    LOCATOR             xtv_locator             = { 0 };
    XSTATUS             xstatus                 = XSTATUS_ERROR;
    BOOLEAN             is_playback             = FALSE;
    STATUS              status                  = ERROR;
    BOOLEAN             allow_delete            = FALSE;

    if (push_message.group_id != GROUP_PROGRAMME_ID_ILLEGAL)
    {
#ifdef FEATURE_XPUSH    
        /* 1. Get XTV locator given the crid */
        xstatus =
            LPS_API_XCtlgGetXTVLocatorByUCrid(push_message.ucrid, &xtv_locator);
#endif
    }
    else
    {
        LPS_ERR((CORE_SEVERITY_WARNING, INS_FILE_LINE,
                 "ProcessContentDelete",
                 "Group ID in the EMM is illegal"));
        xstatus = XSTATUS_ERROR;
    }

    if (xstatus == XSTATUS_OK)
    {
        do {
            /* 2. Check if XPUSH delete criteria is met */
            xstatus =
                LPS_API_IsXPushEventDeleteCriteriaMet(push_message, &xtv_locator,
                                                      &allow_delete);

            LPS_MSG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                     "ProcessContentDelete",
                     "LPS_API_IsXPushEventDeleteCriteriaMet xstatus [%d], allow_delete = [%d]",
                      xstatus, allow_delete));

            if ((XSTATUS_OK != xstatus) || (allow_delete == FALSE))
            {
                break;
            }

            /* 3. Check if XPUSH event playback is in progress */
            xstatus = LPS_API_GetPlaybackStatus(&xtv_locator, &is_playback);
            LPS_MSG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                     "ProcessContentDelete",
                     "LPS_API_GetPlaybackStatus xstatus [%d]", xstatus));

            if ((is_playback == FALSE) && xstatus == XSTATUS_OK)
            {
                /* 4. If playback is NOT in progress and XPUSH delete criteria is met,
                      delete XPUSH content */
                xstatus = LPS_API_XpushContentDelete(push_message, &xtv_locator);
                LPS_MSG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                         "ProcessContentDelete",
                         "LPS_API_XpushDeleteXtvEvent xstatus [%d]", xstatus));
            }
            else
            {
                /* 3.1. Playback is in progress, LPS cant delete since playback has to be stopped. */
                /*      To delete this content Sotop decoder from AppEngine and call               */
                /*      LPS_API_XpushContentDelete directly.                                       */
                LPS_MSG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                         "ProcessContentDelete",
                         "is_playback = [%d], xstatus = [%d]", is_playback, xstatus));

                if (xstatus == XSTATUS_OK)
                {
                    /* Wrap status to NOT_HANDLED, so AppEngine can process it when PPM is OFF */
                    status = STATUS_NOT_HANDLED;
                }
            }
        } while (FALSE);
    }

    /* Map xstatus to status */
    if (status == STATUS_NOT_HANDLED)
    {
        /* Do nothing, status is already updated */
    }
    else if (xstatus != XSTATUS_OK)
    {
        status = ERROR;
    }
    else
    {
        status = OK;
    }

    LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
             "ProcessContentDelete", "status [%d]", status));

    return (status);
}

#ifdef FEATURE_TARGETTED_PUSH
static XSTATUS ProcessSignupJoin(_in_ XTV_SIGNUP_PROP signup_prop,
                        _in_ EMM_PUSH_PAYLOAD push_message)
{
    XSTATUS             xstatus                 = XSTATUS_ERROR;
    XSIGNUP_HANDLE      signup_handle           = XSIGNUP_ILLEGAL_HANDLE;

    do {
        xstatus = LPS_API_XSignupValidate(&signup_prop, &signup_handle);

        if (XSTATUS_OK != xstatus)
        {
            LPS_ERR((CORE_SEVERITY_WARNING, INS_FILE_LINE,
                     "ProcessSignupJoin",
                     "LPS_API_XSignupValidate Failed! xstatus [%d]", xstatus));
            break;
        }

#ifdef FEATURE_UPNP_MEDIASERVER
        LPS_API_REMOTESRSACTION_NotifySignupActions(signup_handle.id,
                        SRS_NOTIFY_SIGNUPS_ADDED, signup_prop.collection_type);
#endif

        xstatus = LPS_API_XSignupCreateSignupProperties(NULL, &signup_prop);

        if (XSTATUS_OK != xstatus)
        {
            LPS_ERR((CORE_SEVERITY_WARNING, INS_FILE_LINE,
                     "ProcessSignupJoin",
                     "LPS_API_XSignupCreateSignupProperties Failed! xstatus [%d]",
                     xstatus));
            break;
        }

        /* Do the Sign up for XPUSH */
        xstatus =
            LPS_API_XSignupProcessSignupAction(&signup_prop, signup_handle);

        if (XSTATUS_OK != xstatus)
        {
            LPS_ERR((CORE_SEVERITY_WARNING, INS_FILE_LINE,
                     "ProcessSignupJoin",
                     "LPS_API_XSignupProcessSignupAction Failed! xstatus [%d]",
                     xstatus));
            break;
        }

        /* Should we consider already booked scenarios too ? */
        if (xstatus == XSTATUS_OK)
        {
            AddEMMToProcessedList(push_message.emm_id);
        }
    } while (0);

    LPS_MSG((CORE_SEVERITY_WARNING, INS_FILE_LINE,
             "ProcessSignupJoin", "xstatus [%d]", xstatus));

    return (xstatus);
}
#else
/* This function checks if XPush sign up booking is allowed on the transmitted
    service type. Added this for CQ#ULive00992811 */
static BOOLEAN IsAllowedXpushService(LOCATOR* event_locator)
{
    BOOLEAN             enabled                 = TRUE;
    STATUS              status                  = ERROR;
    LOCATOR             push_srv_locator        = {0};
    SERVICE_TYPE_MASK   client_type_mask        = SERV_TYPE_MASK_UNKNOWN;
    SERVICE_TYPE_MASK   push_service_type_mask  = SERV_TYPE_MASK_UNKNOWN;
    DVB_SERVICE_INFO    service_info            = {0};

    client_type_mask = CLIENT_GetPushBlockedServiceTypeMask();

    LPS_MSG((CORE_SEVERITY_ENTRY,  INS_FILE_LINE,
             "IsAllowedXpushService", "CLIENT_GetPushBlockedServiceTypeMask [%d]",
             client_type_mask));

    /* This logic is required only if client has overridden the default value
        of SERV_TYPE_MASK_UNKNOWN */
    if (client_type_mask != SERV_TYPE_MASK_UNKNOWN)
    {
        push_srv_locator.loc_type = LOCATOR_TYPE_DVB_SERVICE;
        push_srv_locator.loc.srv_ref.service_id =
                        event_locator->loc.evt_ref.service_id;
        push_srv_locator.loc.srv_ref.transport_stream_id =
                        event_locator->loc.evt_ref.transport_stream_id;
        push_srv_locator.loc.srv_ref.original_network_id =
                        event_locator->loc.evt_ref.original_network_id;

        status = LPSSERVICE_GetDVBServiceInfo(&push_srv_locator, &service_info);

        LPS_MSG((CORE_SEVERITY_HIGH_REPORT,  INS_FILE_LINE,
                 "IsAllowedXpushService",
                 "DVBSIM_getDVBServiceInfo status = [%d]", status));

        if ( status == OK )
        {
            push_service_type_mask =
                LPSSERVICE_GetServTypeMaskFromServType(service_info.serv_type);

            if ((client_type_mask & push_service_type_mask) == push_service_type_mask)
            {
                enabled = FALSE;
                LPS_MSG((CORE_SEVERITY_HIGH_REPORT,  INS_FILE_LINE,
                         "IsAllowedXpushService", "NotAllowedXpushServiceType"));
            }
        }
    }

    LPS_MSG((CORE_SEVERITY_HIGH_REPORT,  INS_FILE_LINE,
             "IsAllowedXpushService", "enabled=[%d]", enabled));

    return (enabled);
}

#endif /* FEATURE_TARGETTED_PUSH */

#endif


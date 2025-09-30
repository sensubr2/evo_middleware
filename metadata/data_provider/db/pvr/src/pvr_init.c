/*****************************************************************************
*  Copyright (c) 2010       : CISCO
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in CISCO without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name         : Evolution PVR Metadata
*  Task/Module Name     : PVR
*  File Name            : pvr_init.c
*  Author               :
*  Originated           :
*
*  Description          : PVR db initialization
*
******************************************************************************/
#ifdef __cplusplus

    extern "C" {

#endif

/* ANSI Includes */
#include <string.h>

/* General Includes */
#include "type.h"
#include "xtvtypes.h"
#include "xtv1_037.h"
#include "device.h"

/* Middleware specific headers */
#include "apitype.h"
#include "apisvm.h"
#include "apiinit.h"
#include "apiofs.h"
#include "apiprov.h"
#include "apisienq.h"
#include "apidbm.h"
#include "apigui.h"
#include "apicagen.h"
#include "apicaprv.h"
#include "apirtc.h"
#include "api_cmm.h"
#include "apimodem.h"
#include "apidld.h"
#include "coredbg.h"
#include "apixdbg.h"
#include "apicontext.h"
#include "api_ffs.h"
#include "locator.h"
#include "service_common.h"

/* API includes */
#include "systemstring.h"
#include "systemconfig.h"
#include "systemconfig_common.h"

/* Nvram */
/*lint -e322 -e7 */
#include "memcfg.h"
/*lint +e322 +e7 */

/* Service includes */
#include "db_client_api.h"
#include "db_client_internal.h"
#include "dp_api.h"
#include "dp_internal.h"

#include "dp_db_planner.h"
#include "pvr_access.h"
#include "pvr_cfg.h"
#include "pvr_internal.h"
#include "pvr_db.h"
#include "signup_db.h"
#include "pvrwrap_ctlg.h"
#include "psclite_nvram.h"
#include "storage_api.h"
#include "pvrquery.h"
#include "pvrxctlg.h"
#include "pvrnvctlg.h"
#include "pvr_init.h"
#include "pvr_log.h"
#include "dp_xtvutil.h"
#include "pvr_util.h"
#include "dp_db_util.h"
#if ((defined FEATURE_USB_XTVLITE) && (defined FEATURE_BOOKED_PROGRAMS_IN_NVRAM))
#include "dvrctlg.h"
#endif

/* SafeC includes */
#include "safe_types.h"
#include "safe_lib_errno.h"
#include "safec_str_lib.h"
#include "safec_mem_lib.h"

STOP_DEVICE_ACTIVITY_INFO g_stop_dev_activity_info = {0};

/* Global diag trace for service DB */
DIAG_LOG_uiSegmentId_t g_pvr_logging_id = DIAG_LOG_INVALID_SEGMENTID;

PVR_CONFIGURATIONS g_pvr_configurations = {0};
DB_MIGRATION_CONFIG   g_db_migration_config = {0};
PVR_CONFIGURATIONS g_signup_configurations = {0};
static DVR_SYSTEM_MODE f_dvr_system_mode = DVR_SYSTEM_MODE_NONE;
static DVR_SYSTEM_MODE f_current_dvr_mode = DVR_SYSTEM_MODE_NONE;
extern DP_DB_INFO g_plannerdb_info;
REF_LIB_CONFIGURATIONS g_ref_lib_configurations;
static BOOLEAN f_is_hdd_active = FALSE;
static USHORT f_num_pvr_clients_notified = 0;

/*static decalrations*/
static SYSTEM_STATUS InitConfigValues(void);
static SYSTEM_STATUS InitPlannerConfigValues(void);
static void SetPlannerCurrentSystemMode(DVR_SYSTEM_MODE new_mode);
static SYSTEM_STATUS NotifyDBReadyToClients(DVR_SYSTEM_MODE new_mode);

#ifdef PPVR_SERIES_SUPPORTED
static SYSTEM_STATUS InitSignupConfigValues(void);
static void SetSignupCurrentSystemMode(DVR_SYSTEM_MODE new_mode);
#endif

static SYSTEM_STATUS PostInitEvent(void);
#if IS_DVRLITE_OR_PVR
void SynchroniseXDBWithPlannerDB(DBP_DB_TYPE db_type);
#endif
/* PVR InSetPlannerCurrentSystemModeit */
static SYSTEM_STATUS InitRefLibConfigValues(SYSTEMCONFIG_HANDLE cfg_hdl);
static SYSTEM_STATUS ReadConfigSettings(SYSTEMCONFIG_HANDLE cfg_hdl,
                                        REF_LIB_CFG_TYPE cfg_type);
static SYSTEM_STATUS ReadGenreSettings(SYSTEMCONFIG_HANDLE cfg_hdl);

static SYSTEM_STATUS ReadRefDBIndexConfigValues(SYSTEMCONFIG_HANDLE cfg_hdl,
                                                           PVR_CONFIGURATIONS *configs,
                                                           const char * section,
                                                           DBP_DB_TYPE db_type);
XSTATUS DP_HDD_DeviceStopCallback(XULONG  device_handle,
                                  XINIT_STOP_DEVICE_REASON reason,
                                  XULONG user_data);

void DBP_SetCurrentSystemMode(DBP_DB_TYPE db_type, DVR_SYSTEM_MODE new_mode)
{
    if (PVRDB_DB_TYPE_PLANNER == db_type)
    {
        SetPlannerCurrentSystemMode(new_mode);
    }
#ifdef PPVR_SERIES_SUPPORTED
    else
    {
        SetSignupCurrentSystemMode(new_mode);
    }
#endif
}

static void SetPlannerCurrentSystemMode(DVR_SYSTEM_MODE new_mode)
{
    SYSTEM_STATUS   sstatus = DP_API_STATUS_NOT_OK;
    DP_DB_INFO      *pvrdb_info = NULL;

    PVR_DECLARE_FUNCTION("SetPlannerCurrentSystemMode");

    PVR_LOG_INFO1(("mode[%d]", new_mode));

    if (f_dvr_system_mode != new_mode)
    {
        if (new_mode == DVR_SYSTEM_MODE_PVR)
        {
#if IS_DVRLITE_OR_PVR
            /* Intializing the booking which will add DP as client of XTV
             * and registers for required notifications */
            if (DP_API_STATUS_OK == (sstatus = PVRXTVUTIL_InitializeBooking()))
            {
                /* Opening the catalog view and gettig the handles to serve clietns of DP */
                PVRXCTLG_OpenXTVCatalogs();
            }
#endif

            sstatus = PVRDB_PlannerInit(DVR_SYSTEM_MODE_PVR);
            PVR_LOG_INFO1(("Done planner init in DVR_SYSTEM_MODE_PVR status[%d]",
                           sstatus));

            PVRDB_PlannerShutdown(DVR_SYSTEM_MODE_LIVE);

            PVR_LOG_INFO1(("Done planner shutdown DVR_SYSTEM_MODE_LIVE status[%d]",
                           sstatus));
            if(DP_API_STATUS_OK == sstatus)
            {
                /*
                 * During the box bootup, SetPlannerCurrentSystemMode( ) is called with DVR_SYSTEM_MODE_PVR and SynchroniseXDBWithPlannerDB( )
                 * called from inside SetPlannerCurrentSystemMode( ).Till this, DBP_GetCurrentSystemMode( ) is LIVE and PVR Mode is not yet set.
                 * SynchroniseXDBWithPlannerDB( ) function called and which is calling PVRDB_SyncXDBProps( ) inside of it.
                 * Inside PVRDB_SyncXDBProps( ) --> PVRDB_Prepared_Stmt_GetHandle( ) which is failed and this PVRDB_SyncXDBProps returned
                 * without doing any sync between xcatalog and plannerDb.

                 * PVRDB_Prepared_Stmt_GetHandle( ) is failed to retrieve DP_DB_AcquireReadHandle with DBP_GetCurrentSystemMode( ) as
                 * DBP_GetCurrentSystemMode ( ) returns mode as LIVE not PVR.
                 * So, this functionality(sync between xcatalog and plannerDb) is completely failed to perform during box bootup.

                 * Due to this, we are seeing lot of data(planner entry) inconsistency between plannerDb and xcatalog and also
                 * Temp and Deleted records failed to remove from plannerDb as  PVRDB_Prepared_Stmt_GetHandle( ) failed
                 * because of mode is LIVE in below sequence.
                 * PVRDB_RemoveTempRecords( ) --> PVRDB_Prepared_Stmt_GetHandle( )--> DP_DB_AcquireReadHandle(db_type, DBP_GetCurrentSystemMode() )

                 * Due to this sync failure between plannerDb and xcatalog, We are seeing past events in Scheduled Swimlane as those are failed
                 * to remove/clean up from plannerDb during sync in box bootup.
                 * In this problematic scenario, PVR db has some event which xcatalog db does not have. But these kind of problems/records are
                 * cleaned up during bootup by calling this sync functionality only which is failed due to this,
                 * We are seeing past events in Scheduled Swimlane

                 * To handle above issue/use case, we are setting DBP_SetSystemMode( ) as PVR at here.
                 * So that, DP_DB_AcquireReadHandle ( ) will be success as DBP_GetCurrentSystemMode( ) returns mode as PVR.
                 * But setting this as PVR,  Will lead problem to dCTAP.  Because dCTAP can query box mode PVR/LIVEvia device REF API.

                 * Here we are setting mode as PVR after planner init itself and signup db yet to be initialise.
                 * So, dCTAP should not assume that both planner and signup dbs are ready.
                 * During this case, if dCTAP request system mode via ref api, it will return as PVR and attaching signup db will be fail
                 * as sign up is not yet enabled from data_provider side.

                 * To avoid this problem in dCTAP perspective, We have introduced one more function called DBP_GetCurrentDVRSystemMode()
                 * which can be used other than data_provider or REF API.
                 * DBP_GetCurrentDVRSystemMode( ) used by dCTAP and other applications to get to know about DVR system mode ( LIVE or PVR).
                 */
                DBP_SetSystemMode(DVR_SYSTEM_MODE_PVR);
#if IS_DVRLITE_OR_PVR
                if (DP_API_STATUS_OK == sstatus)
                {
                    /* Making synchronization of Planner DB entries with XDB */
                    SynchroniseXDBWithPlannerDB(PVRDB_DB_TYPE_PLANNER);
#if ENABLE_SYNC_AND_GO
                    SynchroniseXDBWithPlannerDB(PVRDB_DB_TYPE_TRANSCODE);
#endif
                }
#endif
                PVR_WRAP_CTLG_Synchronize(NULL);
                pvrdb_info = DP_DB_GetDataBaseInfo(PVRDB_DB_TYPE_PLANNER, new_mode);
                pvrdb_info->db_state = PVRDB_STATE_SYNCHRONIZED;

                PVR_LOG_INFO1(("Copy DB[%d]",sstatus));

            }
            PVR_LOG_INFO1(("Mode changed to PVR sstatus[%d]",sstatus));
        }
        else if (new_mode == DVR_SYSTEM_MODE_LIVE)
        {
            sstatus  = PVRDB_PlannerShutdown(DVR_SYSTEM_MODE_PVR);
            PVR_LOG_INFO1(("status of PVRDB_PlannerShutdown [0x%x]",sstatus));

            sstatus = PVRDB_PlannerInit(DVR_SYSTEM_MODE_LIVE);
            if ((sstatus == DP_API_STATUS_ALREADY_EXIST) || (sstatus == DP_API_STATUS_OK))
            {
                DBP_SetSystemMode(DVR_SYSTEM_MODE_LIVE);
                DBP_SetCurrentDVRSystemMode(DVR_SYSTEM_MODE_LIVE);
                sstatus = DP_API_STATUS_OK;
            }
            PVR_LOG_INFO1(("Done planner init in DVR_SYSTEM_MODE_LIVE status[%d]",
                           sstatus));
            if(DP_API_STATUS_OK == sstatus)
            {
                PVR_WRAP_CTLG_Synchronize(NULL);
                pvrdb_info = DP_DB_GetDataBaseInfo(PVRDB_DB_TYPE_PLANNER, new_mode);
                pvrdb_info->db_state = PVRDB_STATE_SYNCHRONIZED;
            }
            PVR_LOG_INFO1(("Mode changed to LIVE sstatus[%d]",sstatus));
        }

        /*Send the DB created sucess as all init are well*/
        if (DP_API_STATUS_OK == sstatus)
        {
            /* If PPVR_SERIES_SUPPORTED is enabled, send DB ready notification once signup DB is ready */
#ifndef PPVR_SERIES_SUPPORTED
            if (DP_API_STATUS_OK != (sstatus = NotifyDBReadyToClients(new_mode)))
            {
                PVR_LOG_ERROR(("NotifyDBReadyToClients Failed status [0x%x]", sstatus));
            }
#elif !defined(ENABLE_INFINITE_UX_SUPPORT)
            if (new_mode == DVR_SYSTEM_MODE_LIVE)
            {
                if (DP_API_STATUS_OK != (sstatus = NotifyDBReadyToClients(new_mode)))
                {
                    PVR_LOG_ERROR(("NotifyDBReadyToClients Failed status [0x%x]", sstatus));
                }
            }
#endif
#if defined (FEATURE_IMAGE_CACHING_OF_BOOKED_PROGRAM) || defined (ENABLE_CDVR_CACHE_SUPPORT)
                PVR_PostEventToPVRTask(EMD_PLANNER_EVENT_MODE_CHANGED, (void *)&new_mode,
                    sizeof(new_mode));
#endif

            PVR_LOG_INFO1(("DBC_NotifyClient return_status[0x%x]", sstatus));
       }
    }
    else
    {
        pvrdb_info = DP_DB_GetDataBaseInfo(PVRDB_DB_TYPE_PLANNER, new_mode);
        if(pvrdb_info->db_state == PVRDB_STATE_INITIALIZED)
        {
            /* Sync Ctlg */
            PVR_WRAP_CTLG_Synchronize(NULL);
            pvrdb_info->db_state = PVRDB_STATE_SYNCHRONIZED;
            /* If PPVR_SERIES_SUPPORTED is enabled, send DB ready notification once signup DB is ready */
#ifndef PPVR_SERIES_SUPPORTED
            if (DP_API_STATUS_OK != (sstatus = NotifyDBReadyToClients(new_mode)))
            {
                PVR_LOG_ERROR(("NotifyDBReadyToClients Failed status [0x%x]", sstatus));
            }
#elif !defined(ENABLE_INFINITE_UX_SUPPORT)
            if (new_mode == DVR_SYSTEM_MODE_LIVE)
            {
                if (DP_API_STATUS_OK != (sstatus = NotifyDBReadyToClients(new_mode)))
                {
                    PVR_LOG_ERROR(("NotifyDBReadyToClients Failed status [0x%x]", sstatus));
                }
            }
#endif
        }
    }

    PVR_LOG_INFO1(("f_dvr_system_mode[%d] ",f_dvr_system_mode));
}

static SYSTEM_STATUS NotifyDBReadyToClients(DVR_SYSTEM_MODE new_mode)
{
    SYSTEM_STATUS   sstatus = DP_API_STATUS_NOT_OK;
    DP_DB_INFO      *pvrdb_info = NULL;
    DBC_NOTIFY_PL   payload;

    PVR_DECLARE_FUNCTION("SetSignupCurrentSystemMode");

    pvrdb_info = DP_DB_GetDataBaseInfo(PVRDB_DB_TYPE_PLANNER, new_mode);
    payload.event_id = EVENT_DBP_DB_CREATED;
    payload.pl = pvrdb_info->file_name[PVRDB_INDEX_PRIMARY];
    payload.size_of_payload = strlen(pvrdb_info->file_name[PVRDB_INDEX_PRIMARY]);
    payload.source_db = DBC_SOURCE_DB_PVR;

    if (DP_API_STATUS_OK != (sstatus =
        DBC_NotifyClient(DP_API_INVALID_HANDLE, EVENT_DBP_DB_CREATED, &payload)))
    {
        PVR_LOG_ERROR(("DBC_NotifyClient Failed status [0x%x]", sstatus));
    }

    PVR_LOG_FN_EXIT (sstatus);
    return (sstatus);
}

#ifdef PPVR_SERIES_SUPPORTED
static void SetSignupCurrentSystemMode(DVR_SYSTEM_MODE new_mode)
{
    SYSTEM_STATUS   sstatus = DP_API_STATUS_OK;

    PVR_DECLARE_FUNCTION("SetSignupCurrentSystemMode");

    if (new_mode == DVR_SYSTEM_MODE_PVR)
    {
        sstatus = SIGNUPDB_Init(DVR_SYSTEM_MODE_PVR);
        if(DP_API_STATUS_OK == sstatus)
        {
            DBP_SetSystemMode(DVR_SYSTEM_MODE_PVR);
            DBP_SetCurrentDVRSystemMode(DVR_SYSTEM_MODE_PVR);
            sstatus = SIGNUPDB_SynchronizeSignupWithXSignup();
            if(DP_API_STATUS_OK != sstatus)
            {
                PVR_LOG_ERROR(("sinchorinzation has failed status [0x%x]", sstatus));
            }
        }
        else
        {
            PVR_LOG_ERROR(("signup init failed status [0x%x]", sstatus));
        }

        if(DP_API_STATUS_OK == sstatus)
        {
            if (DP_API_STATUS_OK != (sstatus = NotifyDBReadyToClients(new_mode)))
            {
                PVR_LOG_ERROR(("NotifyDBReadyToClients Failed status [0x%x]", sstatus));
            }
        }
    }
    else if (new_mode == DVR_SYSTEM_MODE_LIVE)
    {
        PVR_LOG_ERROR(("NOT supported for LIVE mode now"));
        /* Need to close all the database handles. */
        SIGNUPDB_Shutdown(DVR_SYSTEM_MODE_PVR);
    }

    PVR_LOG_INFO1(("f_dvr_system_mode[%d] ",f_dvr_system_mode));
}
#endif

void DBP_SetSystemMode(DVR_SYSTEM_MODE new_mode)
{
    PVR_DECLARE_FUNCTION("DBP_SetSystemMode");
    f_dvr_system_mode = new_mode;
    PVR_LOG_INFO1(("setting f_dvr_system_mode[%d] ",f_dvr_system_mode));
}

/******************************************************************************
 *  Function Name : DBP_GetCurrentSystemMode
 *****************************************************************************/
 /*!
 *  \brief  : This API can be called by middleware component only to get to know about DVR system status
 *
 *  \param  : void
 *
 *  \return : DVR_SYSTEM_MODE_LIVE/ DVR_SYSTEM_MODE_PVR.
 *
 *****************************************************************************/
DVR_SYSTEM_MODE DBP_GetCurrentSystemMode(void)
{
    PVR_DECLARE_FUNCTION("DBP_GetCurrentSystemMode");
    PVR_LOG_INFO1(("DBP_GetCurrentSystemMode: f_dvr_system_mode[%d] ",f_dvr_system_mode));
    return f_dvr_system_mode;
}

void DBP_SetCurrentDVRSystemMode(DVR_SYSTEM_MODE new_mode)
{
    PVR_DECLARE_FUNCTION("DBP_SetCurrentDVRSystemMode");
    f_current_dvr_mode = new_mode;
    PVR_LOG_INFO1(("setting DBP_SetCurrentDVRSystemMode[%d] ",f_current_dvr_mode));
}

/******************************************************************************
 *  Function Name : DBP_GetCurrentDVRSystemMode
 *****************************************************************************/
 /*!
 *  \brief  : This API can be called by other than middleware component(like dCTAP via REF API )
 *            to get to know about DVR system status
 *
 *  \param  : void
 *
 *  \return : DVR_SYSTEM_MODE_LIVE/ DVR_SYSTEM_MODE_PVR.
 *
 *****************************************************************************/
DVR_SYSTEM_MODE DBP_GetCurrentDVRSystemMode(void)
{
    PVR_DECLARE_FUNCTION("DBP_GetCurrentDVRSystemMode");
    PVR_LOG_INFO1(("DBP_GetCurrentDVRSystemMode: f_current_dvr_mode[%d] ",f_current_dvr_mode));
    return f_current_dvr_mode;
}

SYSTEM_STATUS DBP_Init(void)
{
    SYSTEM_STATUS           return_status = DP_API_STATUS_NOT_OK;

    PVR_DECLARE_FUNCTION("DBP_Init");
    PVR_LOG_FN_ENTRY();

    if (!SYSTEM_STATUS_IS_OK((return_status = DIAG_LOG_Init())))
    {
        PVR_LOG_FATAL(("DIAG_LOG_Init() failed with 0x%08X", return_status));

        return_status = DP_API_STATUS_NOT_OK;
    }
    else if (!SYSTEM_STATUS_IS_OK((return_status = DIAG_LOG_RegisterTraceSegment(
                                            (const char*)PVR_COMP_NAME,
                                            (uint32_t)strlen((const char*)PVR_COMP_NAME),
                                            NULL,
                                            &g_pvr_logging_id))))
    {
        PVR_LOG_FATAL(("DIAG_LOG_RegisterTraceSegment(Comp name: '%s') failed with 0x%08X",
            PVR_COMP_NAME, return_status));

        return_status = DP_API_STATUS_NOT_OK;
    }
    else if (!SYSTEM_STATUS_IS_OK((return_status = InitConfigValues())))
    {
        PVR_LOG_FATAL(("InitConfigValues() failed with 0x%08X", return_status));

        return_status = DP_API_STATUS_NOT_OK;
    }
    else if (!SYSTEM_STATUS_IS_OK((return_status = PVR_InitAccess())))
    {
        PVR_LOG_FATAL(("DBP_InitAccess() creation failed"));

        return_status = DP_API_STATUS_NOT_OK;
    }
#if defined (FEATURE_IMAGE_CACHING_OF_BOOKED_PROGRAM) || defined (ENABLE_CDVR_CACHE_SUPPORT)
    else if (!SYSTEM_STATUS_IS_OK(return_status = PVR_CreateQueue()))
    {
        PVR_LOG_FATAL(("PVR_CreateQueue failed with 0x%08X", return_status));

        return_status = DP_API_STATUS_NOT_OK;
    }
    else if (!SYSTEM_STATUS_IS_OK(return_status = PVR_CreateTask()))
    {
        PVR_LOG_FATAL(("PVR_CreateTask failed with 0x%08X", return_status));

        return_status = DP_API_STATUS_NOT_OK;
    }
    else if (!SYSTEM_STATUS_IS_OK(return_status = PVRDB_RegisterWithDBC()))
    {
        PVR_LOG_FATAL(("PVRDB_RegisterWithDBC failed with 0x%08X", return_status));

        return_status = DP_API_STATUS_NOT_OK;
    }
#endif /* FEATURE_IMAGE_CACHING_OF_BOOKED_PROGRAM || ENABLE_CDVR_CACHE_SUPPORT */

    /* For both pvr and dvrlite boxes, call PVRDB_PlannerInit with live mode */
    else if (!SYSTEM_STATUS_IS_OK(return_status = PVRDB_PlannerInit(DVR_SYSTEM_MODE_LIVE)))
    {
        PVR_LOG_FATAL(("PVRDB_PlannerInit failed with 0x%08X", return_status));

        return_status = DP_API_STATUS_NOT_OK;
    }
    else if (!SYSTEM_STATUS_IS_OK(return_status = PostInitEvent()))
    {
        PVR_LOG_FATAL(("PostInitEvent failed with 0x%08X", return_status));

        return_status = DP_API_STATUS_NOT_OK;
    }
    else
    {
        return_status = DP_API_STATUS_OK;
    }
    PVR_WRAP_CTLG_Init();
    PVR_LOG_INFO1(("DBP_Init retrun status 0x%08X", return_status));
    PVR_LOG_FN_EXIT (return_status);
    return (return_status);
}

static SYSTEM_STATUS InitConfigValues(void)
{
    SYSTEM_STATUS sstatus = SYSTEM_STATUS_NOT_OK;

    sstatus = InitPlannerConfigValues();
#ifdef PPVR_SERIES_SUPPORTED
    sstatus |= InitSignupConfigValues();
#endif

    return sstatus;
}

#ifdef PPVR_SERIES_SUPPORTED
/* Static APIs */
static SYSTEM_STATUS InitSignupConfigValues(void)
{
    SYSTEM_STATUS       return_status = DP_API_STATUS_NOT_OK;
    SYSTEMCONFIG_HANDLE cfg_handle;
    uint32_t            string_length = DBP_FILE_NAME_LENGTH;
    BOOLEAN             is_file_opened = TRUE;

    PVR_DECLARE_FUNCTION("InitSignupConfigValues");
    PVR_LOG_FN_ENTRY();

    memset(&g_signup_configurations, 0x00, sizeof(PVR_CONFIGURATIONS));

    if (!SYSTEM_STATUS_IS_OK((return_status = SYSTEMCONFIG_OpenFile(
                                                        (char *)PVR_CONFIG_FILE,
                                                        &cfg_handle))))
    {
        PVR_LOG_FATAL(("SYSTEMCONFIG_OpenFile('%s') failed with 0x%08X",
                PVR_CONFIG_FILE, return_status));

        /* This statement is to avoid empty block in case of release mode */
        return_status = DP_API_STATUS_NOT_OK;
        is_file_opened = FALSE;
    }
    else if (!SYSTEM_STATUS_IS_OK((return_status = SYSTEMCONFIG_GetIntegerValue(
                                                        cfg_handle,
                                                        SIGNUP_DB_GENERAL,
                                                        SIGNUP_DB_SCHEMA_VERSION,
                                                        (uint32_t *)&(g_signup_configurations.schema_version)))))
    {
        PVR_LOG_FATAL(("SYSTEMCONFIG_GetIntegerValue('%s', '%s') " \
                "failed with 0x%08X", SIGNUP_DB_GENERAL, SIGNUP_DB_SCHEMA_VERSION, return_status));

        /* This statement is to avoid empty block in case of release mode */
        return_status = DP_API_STATUS_NOT_OK;
    }
    else if (!SYSTEM_STATUS_IS_OK((return_status = SYSTEMCONFIG_GetStringValue(
                                                        cfg_handle,
                                                        SIGNUP_DB_GENERAL,
                                                        SIGNUP_DB_FILE_NAME,
                                                        &string_length,
                                                        (char *)&g_signup_configurations.db_file_name))))
    {
        PVR_LOG_FATAL(("SYSTEMCONFIG_GetIntegerValue('%s', '%s') " \
                "failed with 0x%08X", SIGNUP_DB_GENERAL, SIGNUP_DB_FILE_NAME, return_status));

        /* This statement is to avoid empty block in case of release mode */
        return_status = DP_API_STATUS_NOT_OK;
    }
    else if (!SYSTEM_STATUS_IS_OK((return_status = SYSTEMCONFIG_GetStringValue(
                                                        cfg_handle,
                                                        SIGNUP_DB_SETTINGS,
                                                        SIGNUP_DB_STORAGE_FORMAT,
                                                        &string_length,
                                                        (char *)(g_signup_configurations.storage_format)))))
    {
        PVR_LOG_FATAL(("SYSTEMCONFIG_GetStringValue('%s', '%s') " \
                "failed with 0x%08X", SIGNUP_DB_SETTINGS, SIGNUP_DB_STORAGE_FORMAT, return_status));

        /* This statement is to avoid empty block in case of release mode */
        return_status = DP_API_STATUS_NOT_OK;
    }
    else if (!SYSTEM_STATUS_IS_OK((return_status = SYSTEMCONFIG_GetIntegerValue(
                                                        cfg_handle,
                                                        SIGNUP_DB_SETTINGS,
                                                        SIGNUP_DB_PARTITION_SIZE,
                                                        (uint32_t *)&(g_signup_configurations.partition_size)))))
    {
        PVR_LOG_FATAL(("SYSTEMCONFIG_GetIntegerValue('%s', '%s') " \
                "failed with 0x%08X", SIGNUP_DB_SETTINGS, SIGNUP_DB_PARTITION_SIZE, return_status));

        /* This statement is to avoid empty block in case of release mode */
        return_status = DP_API_STATUS_NOT_OK;
    }
    else if (!SYSTEM_STATUS_IS_OK((return_status = SYSTEMCONFIG_GetIntegerValue(cfg_handle,
                                     SIGNUP_DB_GENERAL,
                                     SIGNUP_DB_READ_HANDLE_SIZE,
                                     (uint32_t *)&g_signup_configurations.number_of_read_handles))))
    {
        PVR_LOG_FATAL(("SYSTEMCONFIG_GetIntegerValue(read handle size)failed with 0x%08X", return_status));
        g_signup_configurations.number_of_read_handles = DEFAULT_SIGNUP_DB_HANDLE_POOL_SIZE;
        return_status = DP_API_STATUS_OK;
    }
    else
    {
        return_status = DP_API_STATUS_OK;
    }

    if (DP_API_STATUS_OK == return_status)
    {
        /*Indexes are optional configuration, a project may have them or not.
         * This function takes care of setting the appropriate default values.*/
        ReadRefDBIndexConfigValues(cfg_handle,
                                   &g_signup_configurations,
                                   SIGNUP_DB_SIGNUP_INDEXING,
                                   PVRDB_DB_TYPE_SIGNUP);
    }

    if (TRUE == is_file_opened)
    {
        if (!SYSTEM_STATUS_IS_OK((return_status = SYSTEMCONFIG_CloseFile(cfg_handle))))
        {
            PVR_LOG_FATAL(("SYSTEMCONFIG_CloseFile(cfg_handle: 0x%08x) failed with 0x%08X",
                    cfg_handle, return_status));

            /* This statement is to avoid empty block in case of release mode */
            return_status = DP_API_STATUS_NOT_OK;
        }
        else
        {
            PVR_LOG_INFO1(("g_signup_configurations - version:[%d] file_name:[%s]"
                           " storage_format:[%s] partition_size:[%u] number_of_read_handles[%d]",
                    g_signup_configurations.schema_version, g_signup_configurations.db_file_name,
                    g_signup_configurations.storage_format, g_signup_configurations.partition_size,
                    g_signup_configurations.number_of_read_handles));

            return_status = DP_API_STATUS_OK;
        }
    }

    PVR_LOG_FN_EXIT(return_status);
    return (return_status);
}
#endif

/* Static APIs */
static SYSTEM_STATUS InitPlannerConfigValues(void)
{
    SYSTEM_STATUS       return_status = DP_API_STATUS_NOT_OK;
    SYSTEMCONFIG_HANDLE cfg_handle;
    uint32_t            string_length = DBP_FILE_NAME_LENGTH;
    uint16_t            str_length = MIGRATION_FLAG_LENGTH;
    BOOLEAN             is_file_opened = TRUE;
    uint32_t            delimiter_length = DBP_SERIES_EPISODE_DELIMITER_LENGTH;

    PVR_DECLARE_FUNCTION("InitPlannerConfigValues");
    PVR_LOG_FN_ENTRY();

    memset(&g_pvr_configurations, 0x00, sizeof(PVR_CONFIGURATIONS));
    memset(&g_db_migration_config, 0x00, sizeof(DB_MIGRATION_CONFIG));

    if (!SYSTEM_STATUS_IS_OK((return_status = SYSTEMCONFIG_OpenFile(
                                                        (char *)PVR_CONFIG_FILE,
                                                        &cfg_handle))))
    {
        PVR_LOG_FATAL(("SYSTEMCONFIG_OpenFile('%s') failed with 0x%08X",
                PVR_CONFIG_FILE, return_status));

        /* This statement is to avoid empty block in case of release mode */
        return_status = DP_API_STATUS_NOT_OK;
        is_file_opened = FALSE;
    }
    else if (!SYSTEM_STATUS_IS_OK((return_status = SYSTEMCONFIG_GetIntegerValue(
                                                        cfg_handle,
                                                        PVR_DB_GENERAL,
                                                        PVR_DB_SCHEMA_VERSION,
                                                        (uint32_t *)&(g_pvr_configurations.schema_version)))))
    {
        PVR_LOG_FATAL(("SYSTEMCONFIG_GetIntegerValue('%s', '%s') " \
                "failed with 0x%08X", PVR_DB_GENERAL, PVR_DB_SCHEMA_VERSION, return_status));

        /* This statement is to avoid empty block in case of release mode */
        return_status = DP_API_STATUS_NOT_OK;
    }
    else if (!SYSTEM_STATUS_IS_OK((return_status = SYSTEMCONFIG_GetStringValue(
                                                        cfg_handle,
                                                        PVR_DB_GENERAL,
                                                        PVR_DB_FILE_NAME,
                                                        &string_length,
                                                        (char *)&g_pvr_configurations.db_file_name))))
    {
        PVR_LOG_FATAL(("SYSTEMCONFIG_GetIntegerValue('%s', '%s') " \
                "failed with 0x%08X", PVR_DB_GENERAL, PVR_DB_FILE_NAME, return_status));

        /* This statement is to avoid empty block in case of release mode */
        return_status = DP_API_STATUS_NOT_OK;
    }
    else if (!SYSTEM_STATUS_IS_OK((return_status = SYSTEMCONFIG_GetStringValue(
                                                        cfg_handle,
                                                        PVR_DB_SETTINGS,
                                                        PVR_DB_STORAGE_FORMAT,
                                                        &string_length,
                                                        (char *)(g_pvr_configurations.storage_format)))))
    {
        PVR_LOG_FATAL(("SYSTEMCONFIG_GetStringValue('%s', '%s') " \
                "failed with 0x%08X", PVR_DB_SETTINGS, PVR_DB_STORAGE_FORMAT, return_status));

        /* This statement is to avoid empty block in case of release mode */
        return_status = DP_API_STATUS_NOT_OK;
    }
    else if (!SYSTEM_STATUS_IS_OK((return_status = SYSTEMCONFIG_GetIntegerValue(
                                                        cfg_handle,
                                                        PVR_DB_SETTINGS,
                                                        PVR_DB_PARTITION_SIZE,
                                                        (uint32_t *)&(g_pvr_configurations.partition_size)))))
    {
        PVR_LOG_FATAL(("SYSTEMCONFIG_GetIntegerValue('%s', '%s') " \
                "failed with 0x%08X", PVR_DB_SETTINGS, PVR_DB_PARTITION_SIZE, return_status));

        /* This statement is to avoid empty block in case of release mode */
        return_status = DP_API_STATUS_NOT_OK;
    }
    else if (!SYSTEM_STATUS_IS_OK((return_status = SYSTEMCONFIG_GetIntegerValue(cfg_handle,
                                     PVR_DB_GENERAL,
                                     PVR_DB_READ_HANDLE_SIZE,
                                     (uint32_t *)&g_pvr_configurations.number_of_read_handles))))
    {
        PVR_LOG_FATAL(("SYSTEMCONFIG_GetIntegerValue(read handle size)failed with 0x%08X", return_status));
        g_pvr_configurations.number_of_read_handles = DEFAULT_PLANNER_DB_HANDLE_POOL_SIZE;
        return_status = DP_API_STATUS_OK;
    }
#ifdef ENABLE_REF_API_SUPPORT
   else if (!SYSTEM_STATUS_IS_OK(return_status = InitRefLibConfigValues(cfg_handle)))
    {
        PVR_LOG_FATAL(("InitRefLibConfigValues failed with 0x%08X", return_status));
        /* This statement is to avoid empty block in case of release mode
           status is intentionally returned as DP_API_STATUS_OK*/
        return_status = DP_API_STATUS_OK;
    }
#endif
    else if(!SYSTEM_STATUS_IS_OK((return_status = SYSTEMCONFIG_GetStringValue(
                                                        cfg_handle,
                                                        PVR_DB_GENERAL,
                                                        FORCEFUL_DB_MIGRATION,
                                                        &str_length,
                                                        (char *)g_db_migration_config.forceful_db_migration))))
    {
        PVR_LOG_FATAL(("SYSTEMCONFIG_GetStringValue('%s', '%s') " \
                "failed with 0x%08X", PVR_DB_GENERAL, FORCEFUL_DB_MIGRATION, return_status));
        strncpy((const char *)g_db_migration_config.forceful_db_migration, PVR_DB_NOT_DO_FORCEFUL_MIGRATION, MIGRATION_FLAG_LENGTH - 1);
        return_status = DP_API_STATUS_OK;
    }
    else
    {
        return_status = DP_API_STATUS_OK;
    }

    if (DP_API_STATUS_OK == return_status)
    {
        /*Indexes are optional configuration, a project may have them or not.
         * This function takes care of setting the appropriate default values.*/
        ReadRefDBIndexConfigValues(cfg_handle,
                                   &g_pvr_configurations,
                                   PVR_DB_PLANNER_INDEXING,
                                   PVRDB_DB_TYPE_PLANNER);

#ifdef ENABLE_SYNC_AND_GO
        ReadRefDBIndexConfigValues(cfg_handle,
                                   &g_pvr_configurations,
                                   PVR_DB_TRANSCODE_INDEXING,
                                   PVRDB_DB_TYPE_TRANSCODE);
#endif

        /* below configuration values are not mandatory */
        if (!SYSTEM_STATUS_IS_OK(SYSTEMCONFIG_GetIntegerValue( cfg_handle,
                PVR_DB_GENERAL,
                DBP_SERIES_PREFIX1_EPISODE_DELIMITER,
                (uint32_t *)&g_pvr_configurations.series_prefix1_episode_delimiter)))
        {
            PVR_LOG_FATAL(("SYSTEMCONFIG_GetIntegerValue('%s', '%s') " \
                "failed", PVR_DB_GENERAL, DBP_SERIES_PREFIX1_EPISODE_DELIMITER));
        }
        else if(!SYSTEM_STATUS_IS_OK(SYSTEMCONFIG_GetStringValue( cfg_handle,
                PVR_DB_GENERAL,
                DBP_SERIES_PREFIX2_EPISODE_DELIMITER,
                &delimiter_length,
                (char *)g_pvr_configurations.series_prefix2_episode_delimiter)))
        {
            PVR_LOG_FATAL(("SYSTEMCONFIG_GetStringValue('%s', '%s') " \
                "failed", PVR_DB_GENERAL, DBP_SERIES_PREFIX2_EPISODE_DELIMITER));
        }
        else
        {
            PVR_LOG_INFO1(("series episode delimter configured values[%x][%s]",
                g_pvr_configurations.series_prefix1_episode_delimiter,
                g_pvr_configurations.series_prefix2_episode_delimiter));
        }
    }

    if (TRUE == is_file_opened)
    {
        if (!SYSTEM_STATUS_IS_OK((return_status = SYSTEMCONFIG_CloseFile(cfg_handle))))
        {
            PVR_LOG_FATAL(("SYSTEMCONFIG_CloseFile(cfg_handle: 0x%08x) failed with 0x%08X",
                    cfg_handle, return_status));

            /* This statement is to avoid empty block in case of release mode */
            return_status = DP_API_STATUS_NOT_OK;
        }
        else
        {
            PVR_LOG_INFO1(("g_pvr_configurations - version:[%d] file_name:[%s]"
                           " storage_format:[%s] partition_size:[%u] number_of_read_handles[%d]",
                    g_pvr_configurations.schema_version, g_pvr_configurations.db_file_name,
                    g_pvr_configurations.storage_format, g_pvr_configurations.partition_size,
                    g_pvr_configurations.number_of_read_handles));

            return_status = DP_API_STATUS_OK;
        }
    }

    PVR_LOG_FN_EXIT(return_status);
    return (return_status);
}

/******************************************************************************
 *  Function Name : PostInitEvent
 *****************************************************************************/
 /*!
 *  \brief
 *
 *  \param
 *
 *  \return         None.
 *
 *****************************************************************************/
static SYSTEM_STATUS PostInitEvent(void)
{
    SYSTEM_STATUS    ret_status  = DP_API_STATUS_NOT_OK;

    PVR_DECLARE_FUNCTION("PostInitEvent");
    PVR_LOG_FN_ENTRY();

    if(SYSTEMSTRING_STATUS_OK != SYSTEMSTRING_Init())
    {
        PVR_LOG_FATAL(("SYSTEMSTRING_Init failed"));
    }
    else
    {
        /* All is Well */
        ret_status = DP_API_STATUS_OK;
    }
    PVR_LOG_FN_EXIT(ret_status);
    return ret_status;
}

uint32_t PVRDB_CFG_GetReadHandleCount(void)
{
    return g_pvr_configurations.number_of_read_handles;
}

uint32_t SIGNUP_CFG_GetReadHandleCount(void)
{
    return g_signup_configurations.number_of_read_handles;
}

#if IS_DVRLITE_OR_PVR
void SynchroniseXDBWithPlannerDB(DBP_DB_TYPE db_type)
{
    SYSTEM_STATUS       sstatus     = SYSTEM_STATUS_OK;
    ULONG               num_items   = 0;
    CAT_PROGRAM_DETAILS *prog_list  = NULL;

    /* Updating with XTV that Synchronisation starts */
    CATALOG_SetDPSyncInProgress(TRUE);

    if(db_type == PVRDB_DB_TYPE_PLANNER)
    {
        /* Removing Temp/Deletion marked records from Planner DB and XDB */
        PVRDB_RemoveTempRecords();
    }

    sstatus = PVRXCTLG_GetXcatalogNumProgs(db_type, &num_items);
    if (num_items > 0)
    {
        prog_list = (CAT_PROGRAM_DETAILS *)DP_Malloc(num_items * sizeof(CAT_PROGRAM_DETAILS));
        /* TODO : is using general catalog handle to read all the entries wrong?
            can this delete the RB entries or some hidden entries? check!!! */
        sstatus = PVRXCTLG_GetXcatalogProgList(db_type, &num_items, prog_list);
    }

    /* Synchronising the properties from Planner DB to XDB */
    PVRDB_SyncXDBProps(db_type, num_items, prog_list);

    /* Updating with XTV that Synchronisation ends in DP */
    CATALOG_SetDPSyncInProgress(FALSE);
    if (NULL != prog_list)
    {
        DP_Free(prog_list);
    }
}
#endif

XSTATUS DP_HDD_DeviceStopCallback(XULONG  device_handle,
                                            XINIT_STOP_DEVICE_REASON reason,
                                            XULONG user_data)
{
    SYSTEM_STATUS sys_status = DP_API_STATUS_OK;
    XSTATUS                  status = XSTATUS_ASYNCHRONOUS;
    PVR_DECLARE_FUNCTION("DP_HDD_DeviceStopCallback");
    PVR_LOG_FN_ENTRY();
    if (reason == (XINIT_STOP_DEVICE_REASON)E_XINIT_STOP_REASON_ORDERLY_DISCONNECTION)
    {
        PVR_LOG_INFO1(("stop reason:%d",reason));
        g_stop_dev_activity_info.xtv_device_handle = device_handle;
        g_stop_dev_activity_info.stop_reason = E_XINIT_STOP_REASON_ORDERLY_DISCONNECTION;
        DBP_StopDeviceActivity(0);
    }
    PVR_LOG_FN_EXIT(status);
    return status;
}
void DBP_StopDeviceActivity(USHORT old_state)
{
    /* This status variable is  only used for debugging. */
    SYSTEM_STATUS   sstatus = DP_API_STATUS_NOT_OK;

    f_num_pvr_clients_notified = DBC_GetNumPvrClients();

    sstatus = DBC_NotifyClient(DP_API_INVALID_HANDLE, EVENT_DBP_DB_CLOSED, NULL);

    if (sstatus != DP_API_STATUS_OK) {
        PVR_LOG_FATAL(("DBC_NotifyClient Failed"));
    }

    g_stop_dev_activity_info.old_state= old_state;

#ifndef ENABLE_IBSI_SUPPORT
    DBP_ConfirmStopDeviceActivity();
#endif/*ENABLE_IBSI_SUPPORT*/

}

void DBP_ConfirmStopDeviceActivity(void)
{
    /* This status variable is  only used for debugging. */
    SYSTEM_STATUS   sstatus = DP_API_STATUS_NOT_OK;

    sstatus = PVRDB_PlannerShutdown(DVR_SYSTEM_MODE_PVR);

    if (sstatus != DP_API_STATUS_OK) {
        PVR_LOG_FATAL(("PVRDB_PlannerShutdown failed"));
    }

    if (DP_API_STATUS_OK != PVR_AcquireDBAccess(DBC_DB_ACCESS_TYPE_READ))
    {
        PVR_LOG_FATAL(("DBC_DB_ACCESS_TYPE_READ failed"));
        return;
    }
    f_num_pvr_clients_notified--;
    PVR_ReleaseDBAccess(DBC_DB_ACCESS_TYPE_READ);
#ifdef PPVR_SERIES_SUPPORTED
    sstatus = SIGNUPDB_Shutdown(DVR_SYSTEM_MODE_PVR);

    if (sstatus != DP_API_STATUS_OK) {
        PVR_LOG_FATAL(("SIGNUPDB_Shutdown failed "));
    }

#endif

#if IS_DVRLITE_OR_PVR
    if(f_num_pvr_clients_notified == 0)
    {
        if(g_stop_dev_activity_info.stop_reason == (XINIT_STOP_DEVICE_REASON)E_XINIT_STOP_REASON_ORDERLY_DISCONNECTION)
        {
            g_stop_dev_activity_info.stop_reason = 0;
            XINIT_ClientStoppedDevice(g_stop_dev_activity_info.xtv_user_handle, g_stop_dev_activity_info.xtv_device_handle, XSTATUS_OK);
            g_stop_dev_activity_info.xtv_device_handle = 0xff;
        }
        else
        {
            XINIT_DeviceAccessStoppedCallback (g_stop_dev_activity_info.old_state);
        }
    }
#endif
PVR_LOG_FN_EXIT(sstatus);
}

void DBP_SetStorageState(BOOLEAN is_storage_active)
{
    if(f_is_hdd_active != is_storage_active )
    {
        f_is_hdd_active = is_storage_active;
    }
}

void DBP_GetStorageState(BOOLEAN *is_storage_active)
{
    *is_storage_active = f_is_hdd_active;
}

static SYSTEM_STATUS InitRefLibConfigValues(SYSTEMCONFIG_HANDLE cfg_hdl)
{
    int cfg_type = REF_LIB_CFG_PARENTAL_RATING;

    memset(&g_ref_lib_configurations, 0x00, sizeof(REF_LIB_CONFIGURATIONS));
    for (; cfg_type < REF_LIB_CFG_LAST_VALUE; cfg_type++)
    {
        ReadConfigSettings(cfg_hdl, cfg_type);
    }
    ReadGenreSettings(cfg_hdl);
    return DP_API_STATUS_OK;
}

/* This is a generic function to read (name, value) pairs from the config file */
static SYSTEM_STATUS ReadConfigSettings(SYSTEMCONFIG_HANDLE cfg_hdl,
                                        REF_LIB_CFG_TYPE cfg_type)
{
    SYSTEM_STATUS cfg_status = DP_API_STATUS_NOT_OK;
    REF_LIB_CFG_SETTINGS *cfg_to_read = NULL;
    const char* section = NULL;
    const char* loop_keyword = NULL;
    uint32_t string_length = MAX_STR_LEN;
    ULONG *max_num_cfg = NULL;
    USHORT loop_idx = 0;
    UBYTE temp_str[MAX_STR_LEN] = {0};
    uint32_t max_size = 0;

    switch (cfg_type)
    {
    case REF_LIB_CFG_PARENTAL_RATING:
        memset(&g_ref_lib_configurations.par_rat, 0x00, sizeof(REF_LIB_CFG_SETTINGS));
        section = PARENTAL_RATING;
        loop_keyword = MAX_NUM_OF_PG_VALUES;
        cfg_to_read = (REF_LIB_CFG_SETTINGS*)&(g_ref_lib_configurations.par_rat);
        max_num_cfg = &(g_ref_lib_configurations.max_num_pg_ratings);
        max_size = MAX_NUM_PG_RATINGS;
        break;

    case REF_LIB_CFG_AUDIO_FORMAT:
        memset(&g_ref_lib_configurations.audio_format, 0x00, sizeof(REF_LIB_CFG_SETTINGS));
        section = AUDIO_FORMAT;
        loop_keyword = MAX_NUM_OF_AUDIO_FORMAT_VALUES;
        cfg_to_read = (REF_LIB_CFG_SETTINGS*)&(g_ref_lib_configurations.audio_format);
        max_num_cfg = &(g_ref_lib_configurations.max_num_audio_formats);
        max_size = MAX_NUM_AUDIO_FORMATS;
        break;

    case REF_LIB_CFG_VIDEO_FORMAT:
        memset(&g_ref_lib_configurations.video_format, 0x00, sizeof(REF_LIB_CFG_SETTINGS));
        section = VIDEO_FORMAT;
        loop_keyword = MAX_NUM_OF_VIDEO_FORMAT_VALUES;
        cfg_to_read = (REF_LIB_CFG_SETTINGS*)&(g_ref_lib_configurations.video_format);
        max_num_cfg = &(g_ref_lib_configurations.max_num_video_formats);
        max_size = MAX_NUM_VIDEO_FORMATS;
        break;

    case REF_LIB_CFG_CHANNEL_TYPE:
        memset(&g_ref_lib_configurations.channel_types, 0x00, sizeof(REF_LIB_CFG_SETTINGS));
        section = CHANNEL_TYPE;
        loop_keyword = MAX_NUM_OF_CHANNEL_TYPE_VALUES;
        cfg_to_read = (REF_LIB_CFG_SETTINGS*)&(g_ref_lib_configurations.channel_types);
        max_num_cfg = &(g_ref_lib_configurations.max_num_channel_types);
        max_size = MAX_NUM_CHANNEL_TYPES;
        break;

    case REF_LIB_CFG_CONTENT_ADVISORY:
        memset_s(&g_ref_lib_configurations.content_advisory, sizeof(REF_LIB_CFG_SETTINGS), 0x00, sizeof(REF_LIB_CFG_SETTINGS));
        section = CONTENT_ADVISORY;
        loop_keyword = MAX_NUM_OF_CONTENT_ADVISORY_VALUES;
        cfg_to_read = (REF_LIB_CFG_SETTINGS*)&(g_ref_lib_configurations.content_advisory);
        max_num_cfg = &(g_ref_lib_configurations.max_num_content_advisory);
        max_size = MAX_NUM_CONTENT_ADVISORY;
        break;

   default:
        PVR_LOG_FATAL(("ReadConfigSettings not supported for cfg_type = %d",cfg_type));
        break;
    }

    if (SYSTEM_STATUS_IS_OK((cfg_status = SYSTEMCONFIG_GetIntegerValue(cfg_hdl,
                                                                        (const char*)section,
                                                                        (const char*)loop_keyword,
                                                                        (uint32_t *)max_num_cfg))))
    {
        /* Max value from cfg file is more than that of allocated from code */
        if (*max_num_cfg > max_size)
        {
            *max_num_cfg = max_size;
        }
    }
    else
    {
        *max_num_cfg = max_size;
    }

    for (loop_idx = 0; loop_idx < *max_num_cfg; loop_idx++)
    {
        string_length = MAX_STR_LEN;
        memset(temp_str, 0, MAX_STR_LEN);
        /* Create the keyword to be fetched from config ex: AUDIO_FORMAT_0_VALUE */
        sprintf((char*) temp_str, "%s_%d_%s", section, loop_idx, CFG_VALUE);
        if (!SYSTEM_STATUS_IS_OK((cfg_status = SYSTEMCONFIG_GetIntegerValue(cfg_hdl,
                                                                            (const char*)section,
                                                                            (const char*)temp_str,
                                                                            (uint32_t *)&cfg_to_read[loop_idx].value))))
        {
            PVR_LOG_FATAL(("SYSTEMCONFIG_GetIntegerValue('%s', '%s') " \
                    "failed with 0x%08X", section, temp_str, cfg_status));
            break;
        }

        memset(temp_str, 0, MAX_STR_LEN);
        sprintf((char*) temp_str, "%s_%d_%s", section, loop_idx, CFG_NAME);
        if (!SYSTEM_STATUS_IS_OK((cfg_status = SYSTEMCONFIG_GetStringValue(cfg_hdl,
                                                                            (const char*)section,
                                                                            (const char*)temp_str,
                                                                            &string_length,
                                                                            (char *)cfg_to_read[loop_idx].name))))
        {
            PVR_LOG_FATAL(("SYSTEMCONFIG_GetStringValue('%s', '%s') " \
                    "failed with 0x%08X", section, temp_str, cfg_status));
            break;
        }
    }

    if (!SYSTEM_STATUS_IS_OK(cfg_status))
    {
        cfg_status = DP_API_STATUS_OK;

        /* if some values are read and further values are not read */
        if (loop_idx >= 0)
        {
            *max_num_cfg = loop_idx;
        }
    }

    return cfg_status;
}

static SYSTEM_STATUS ReadGenreSettings(SYSTEMCONFIG_HANDLE cfg_hdl)
{
    SYSTEM_STATUS cfg_status = DP_API_STATUS_NOT_OK;
    uint32_t string_length = 0;
    USHORT genre_idx = 0;
    USHORT sub_genre_idx = 0;
    UBYTE temp_str[MAX_STR_LEN] = {0};
    ULONG *max_num_genre = NULL;
    ULONG *max_num_subgenre = NULL;
    uint32_t max_genre_size = MAX_NUM_GENRE;
    uint32_t max_subgenre_size = MAX_NUM_SUB_GENRE;

    max_num_genre = &(g_ref_lib_configurations.max_num_genre_settings);
    if (SYSTEM_STATUS_IS_OK((cfg_status = SYSTEMCONFIG_GetIntegerValue(cfg_hdl,
                                                                        (const char*)GENRE,
                                                                        (const char*)MAX_NUM_OF_GENRE_VALUES,
                                                                        (uint32_t *)max_num_genre))))
    {
        /* Max value from cfg file is more than that of allocated from code */
        if (*max_num_genre > max_genre_size)
        {
            *max_num_genre = max_genre_size;
            PVR_LOG_WARN(("SYSTEMCONFIG_GetStringValue('%s', '%s') " \
                    "failed with 0x%08X. setting max_genre: %d",
                    GENRE, temp_str, cfg_status, *max_num_genre));
        }
    }
    else
    {
        *max_num_genre = max_genre_size;
    }

    /* Outer for loop is to fetch the genre values */
    for (genre_idx = 0; genre_idx < *max_num_genre; genre_idx++)
    {
        memset(temp_str, 0, MAX_STR_LEN);
        /* Create the keyword to be fetched from config ex: GENRE_0_VALUE */
        sprintf((char*) temp_str, "%s_%d_%s", GENRE, genre_idx, CFG_VALUE);
        if (!SYSTEM_STATUS_IS_OK((cfg_status = SYSTEMCONFIG_GetIntegerValue(cfg_hdl,
                                                                            (const char*)GENRE,
                                                                            (const char*)temp_str,
                                                                            (uint32_t *)&g_ref_lib_configurations.genre_values[genre_idx].value))))
        {
            PVR_LOG_FATAL(("SYSTEMCONFIG_GetIntegerValue('%s', '%s') " \
                    "failed with 0x%08X", GENRE, temp_str, cfg_status));
            break;
        }

        memset(temp_str, 0, MAX_STR_LEN);
        sprintf((char*) temp_str, "%s_%d_%s", GENRE, genre_idx, CFG_NAME);
        string_length = MAX_STR_LEN;
        if (!SYSTEM_STATUS_IS_OK((cfg_status = SYSTEMCONFIG_GetStringValue(cfg_hdl,
                                                                            (const char*)GENRE,
                                                                            (const char*)temp_str,
                                                                            &string_length,
                                                                            (char *)g_ref_lib_configurations.genre_values[genre_idx].name))))
        {
            PVR_LOG_FATAL(("SYSTEMCONFIG_GetStringValue('%s', '%s') " \
                    "failed with 0x%08X", GENRE, temp_str, cfg_status));
            break;
        }

        /* Next find out the number of sub genre values associated with this genre. */
        memset(temp_str, 0, MAX_STR_LEN);
        sprintf((char*) temp_str, "%s_%d_%sS", MAX_NUM_OF_SUBGENRE, genre_idx, CFG_VALUE);
        string_length = MAX_STR_LEN;

        max_num_subgenre = &(g_ref_lib_configurations.max_num_sub_genre_settings[genre_idx]);
        if (SYSTEM_STATUS_IS_OK((cfg_status = SYSTEMCONFIG_GetIntegerValue(cfg_hdl,
                                                                    (const char*)SUBGENRE,
                                                                    (const char*)temp_str,
                                                                    (uint32_t *)max_num_subgenre))))
        {
            /* Max value from cfg file is more than that of allocated from code */
            if (*max_num_subgenre > max_subgenre_size)
            {
                *max_num_subgenre = max_subgenre_size;
                PVR_LOG_WARN(("SYSTEMCONFIG_GetStringValue('%s', '%s') " \
                    "failed with 0x%08X. setting max sub_genre: %d",
                    SUBGENRE, temp_str, cfg_status, *max_num_subgenre));
            }
        }
        else
        {
            *max_num_subgenre = max_subgenre_size;
        }

        /* Loop on the Genre Index & fetch sub genre values */
        for (sub_genre_idx = 0; sub_genre_idx < *max_num_subgenre; sub_genre_idx++)
        {
            memset(temp_str, 0, MAX_STR_LEN);
            /* Create the keyword to be fetched from config ex: GENRE_0_VALUE */
            sprintf((char*) temp_str, "%s_%d_%d_%s", SUBGENRE, genre_idx, sub_genre_idx, CFG_VALUE);
            if (!SYSTEM_STATUS_IS_OK((cfg_status = SYSTEMCONFIG_GetIntegerValue(cfg_hdl,
                                                                                (const char*)SUBGENRE,
                                                                                (const char*)temp_str,
                                                                                (uint32_t *)&g_ref_lib_configurations.sub_genre_values[genre_idx][sub_genre_idx].value))))
            {
                PVR_LOG_FATAL(("SYSTEMCONFIG_GetIntegerValue('%s', '%s') " \
                        "failed with 0x%08X", SUBGENRE, temp_str, cfg_status));
                break;
            }

            memset(temp_str, 0, MAX_STR_LEN);
            sprintf((char*) temp_str, "%s_%d_%d_%s", SUBGENRE, genre_idx, sub_genre_idx, CFG_NAME);
            string_length = MAX_STR_LEN;
            if (!SYSTEM_STATUS_IS_OK((cfg_status = SYSTEMCONFIG_GetStringValue(cfg_hdl,
                                                                                (const char*)SUBGENRE,
                                                                                (const char*)temp_str,
                                                                                &string_length,
                                                                                (char *)g_ref_lib_configurations.sub_genre_values[genre_idx][sub_genre_idx].name))))
            {
                PVR_LOG_FATAL(("SYSTEMCONFIG_GetStringValue('%s', '%s') " \
                        "failed with 0x%08X", SUBGENRE, temp_str, cfg_status));
                break;
            }
        }

        if (!SYSTEM_STATUS_IS_OK(cfg_status))
        {
            cfg_status = DP_API_STATUS_OK;

            /* if some values are read and further values are not read */
            if (sub_genre_idx >= 0)
            {
                *max_num_subgenre = sub_genre_idx;
            }
        }
    }

    if (!SYSTEM_STATUS_IS_OK(cfg_status))
    {
        cfg_status = DP_API_STATUS_OK;

        /* if some values are read and further values are not read */
        if (genre_idx >= 0)
        {
            *max_num_genre = genre_idx;
        }
    }

    return cfg_status;
}

static SYSTEM_STATUS ReadRefDBIndexConfigValues(SYSTEMCONFIG_HANDLE cfg_hdl,PVR_CONFIGURATIONS *configs, const char * section, DBP_DB_TYPE db_type)
{
    SYSTEM_STATUS cfg_status = DP_API_STATUS_OK;
    USHORT   loop_idx = 0;
    UBYTE    temp_str[MAX_STR_LEN] = {0};
    USHORT   index_count = 0, offset = configs->number_of_indexes;

    if (SYSTEM_STATUS_IS_OK((cfg_status = SYSTEMCONFIG_GetIntegerValue(cfg_hdl,
                                                                        (const char*)section,
                                                                        (const char*)INDEX_COUNT,
                                                                        (uint32_t *)&index_count))))
    {
        /*planner and transcoding tables use a common configuration 'g_pvr_configurations'
         * so total number of indexes = planner index count + transcode index count*/
        configs->number_of_indexes += index_count;
        configs->number_of_indexes = (configs->number_of_indexes > MAX_DP_DB_INDEXES ?
                                      MAX_DP_DB_INDEXES : configs->number_of_indexes);

        for (loop_idx = offset; loop_idx < configs->number_of_indexes; loop_idx++)
        {
            memset(temp_str, 0, MAX_STR_LEN);
            /* Create the keyword to be fetched from config ex: INDEX_0_VALUE */
            sprintf((char*) temp_str, "%s_%d_%s", INDEX_PREFIX, loop_idx, CFG_VALUE);
            configs->indexes[loop_idx].db_type = PVRDB_DB_TYPE_MAX;
            if (!SYSTEM_STATUS_IS_OK((cfg_status = SYSTEMCONFIG_GetIntegerValue(cfg_hdl,
                                                                                (const char*)section,
                                                                                (const char*)temp_str,
                                                                                (uint32_t *)&configs->indexes[loop_idx].value))))
            {
                PVR_LOG_FATAL(("SYSTEMCONFIG_GetIntegerValue('%s', '%s') " \
                        "failed with 0x%08X", section, temp_str, cfg_status));

                /* This statement is to avoid empty block in case of release mode */
                configs->indexes[loop_idx].db_type = PVRDB_DB_TYPE_MAX;
            }
            else
            {
                configs->indexes[loop_idx].db_type = db_type;
                /*checking if atleast one config is read successfuly*/
            }
            cfg_status = DP_API_STATUS_OK;
        }
    }
    else
    {
        PVR_LOG_WARN(("SYSTEMCONFIG_GetIntegerValue('%s', '%s') " \
                "failed with 0x%08X", section,INDEX_COUNT,cfg_status));
        configs->number_of_indexes = 0;
        cfg_status = DP_API_STATUS_OK;
    }

    return cfg_status;
}

#ifdef __cplusplus

}

#endif


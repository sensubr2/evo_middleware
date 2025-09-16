/******************************************************************************
*           Copyright (c) 2006       : CISCO
*                                                                             *
*            P R O P R I E T A R Y       C O N F I D E N T I A L              *
*******************************************************************************
* The copyright of this document is vested in CISCO
* without whose prior written permission its contents must not be published,  *
* adapted or reproduced in any form or disclosed or issued to any third party.*
*******************************************************************************
*                                                                             *
*  Project Name        :                                                      *
*  Task/Module Name    :                                                      *
*  File Name           :
*  Author              :
*  Originated          :                                                      *
*                                                                             *
*  Description         :                                                      *
*                      :                                                      *
*                                                                             *
*******************************************************************************/

/*****************************************************************************\
  \Include files
\*****************************************************************************/
#include <stdio.h>
#include <stdlib.h>
#include <stddef.h>
#include <stdint.h>
#include <time.h>

#include "xdebug_ng.h"
#include "sqlite3.h"
#include "x37_ctlg_proj.h"
#include "x37_ctlg.h"
#include "xtvtypes.h"
#include "xsignup.h"
#include "xdebug.h"
#include "xdebug_runtime.h"
#include "xtvser_common.h"
#include "x37_common.h"
#include "xinfo.h"
#include "ctlg.h"
#include "fusion_migration.h"
#include "systemlang.h"
#include "systemstring.h"
#include "sam.h"
#include "xinit_int.h"
#include "x37_init.h"

#ifdef ENABLE_SAFEC_LIB_SUPPORT
/* SafeC includes */
#include "safe_types.h"
#include "safe_lib_errno.h"
#include "safec_str_lib.h"
#include "safec_mem_lib.h"
#endif

#include "db_client_api.h"
#include "dp_api.h"

#include "apitype.h"
#include "apisienq.h"

#define FUSION_MIGRATION_COMP_NAME  "FUSN_MIGRATION"
#define FUSION_MIGRATION_VERSION    "0.0.1"

const char *FUSION_MIGRATION_VersionString = XTVSER_VERSION_STRING(FUSION_MIGRATION_COMP_NAME, FUSION_MIGRATION_VERSION);

/* debug definitions */
XDEBUG_DEFINE_VAR(FUSION_MIGRATION)
XDEBUG_DEFINE_FILE("fusion_migration.c", FUSION_MIGRATION)

#define FUSION_DB_FILE_NAME_LENGTH  (16)
#define VFX_ID_LEN                  (10)
#define PCAT_QUERY_SIZE             (8 * 1024)
#define FUSION_MIGRATION_CATALOG_GENERAL_NAME "MIGRATION_GENERAL"

/* Same client ID as configured in sam.cfg for SQL client */
#define SAM_CLIENT_ID_SQL               16

static XCATHANDLE f_general_cat_handle = XCATHANDLE_ILLEGAL;
static DBC_CLIENT_HANDLE    f_fusion_migration_dbc_handle = DP_API_INVALID_HANDLE;

static XULONG f_last_planner_program_id  = 0;
static XBOOL  is_service_list_ready = XFALSE;
const char g_migration_done_file_name[] = "\\JopaMig0.txt";
const char g_xsi_conv_done_file_name[] = "\\JopaMig1.txt";

typedef struct XUTIL_FUSION_DB_INFO_
{
    sqlite3 *db_handle;
    XCHAR    file_name[FUSION_DB_FILE_NAME_LENGTH];
    XCHAR    vfx_id[VFX_ID_LEN];
} XUTIL_FUSION_DB_INFO;

static XUTIL_PCAT_FILTER_DATA pcat_filter_data[XUTIL_PCAT_FITLER_TYPE_MAX];

XUTIL_PLANNER_DB_IMPORT_PROP g_planner_db_add_item_prop[] = {
{"EVENT_LOCATOR",           FUSION_PCAT_TABLE_ITEM,             XTV_DATATYPE_DATA,      E_XCATALOG_PROP_LOCATOR_EVENT},
{"START_TIME",              FUSION_PCAT_TABLE_ITEM,             XTV_DATATYPE_NUMBER,    E_XCATALOG_PROP_START_TIME},
{"DURATION",                FUSION_PCAT_TABLE_ITEM,             XTV_DATATYPE_NUMBER,    E_XCATALOG_PROP_DURATION},
{"RECORD_STATUS",           FUSION_PCAT_TABLE_BOOKING_JOBS,     XTV_DATATYPE_NUMBER,    E_XCATALOG_PROP_RECORD_BOOKING_STATUS},
{"EVENT_NAME",              FUSION_PCAT_TABLE_ITEM,             XTV_DATATYPE_STRING,    E_XCATALOG_PROP_EVENT_NAME},
{"BOOKING_TIME",            FUSION_PCAT_TABLE_BOOKING_JOBS,     XTV_DATATYPE_NUMBER,    E_XCATALOG_PROP_BOOKING_TIME}
};

XUTIL_PLANNER_DB_IMPORT_PROP g_planner_db_add_pdl_item_prop[] = {
{"EVENT_LOCATOR",           FUSION_PCAT_TABLE_ITEM,             XTV_DATATYPE_DATA,      E_XCATALOG_PROP_LOCATOR_EVENT},
{"BOOKING_TIME",            FUSION_PCAT_TABLE_BOOKING_JOBS,     XTV_DATATYPE_NUMBER,    E_XCATALOG_PROP_START_TIME},
{"DURATION",                FUSION_PCAT_TABLE_ITEM,             XTV_DATATYPE_NUMBER,    E_XCATALOG_PROP_DURATION},
{"RECORD_STATUS",           FUSION_PCAT_TABLE_BOOKING_JOBS,     XTV_DATATYPE_NUMBER,    E_XCATALOG_PROP_RECORD_BOOKING_STATUS},
{"EVENT_NAME",              FUSION_PCAT_TABLE_ITEM,             XTV_DATATYPE_STRING,    E_XCATALOG_PROP_EVENT_NAME},
{"BOOKING_TIME",            FUSION_PCAT_TABLE_BOOKING_JOBS,     XTV_DATATYPE_NUMBER,    E_XCATALOG_PROP_BOOKING_TIME}
};

XUTIL_PLANNER_DB_IMPORT_PROP g_planner_db_tbr_add_item_prop[] = {
{"SERVICE_LOCATOR",         FUSION_PCAT_TABLE_ITEM,             XTV_DATATYPE_DATA,      E_XCATALOG_PROP_LOCATOR_EVENT},
{"START_TIME",              FUSION_PCAT_TABLE_ITEM,             XTV_DATATYPE_NUMBER,    E_XCATALOG_PROP_START_TIME},
{"DURATION",                FUSION_PCAT_TABLE_ITEM,             XTV_DATATYPE_NUMBER,    E_XCATALOG_PROP_DURATION},
{"RECORD_STATUS",           FUSION_PCAT_TABLE_BOOKING_JOBS,     XTV_DATATYPE_NUMBER,    E_XCATALOG_PROP_RECORD_BOOKING_STATUS},
{"EVENT_NAME",              FUSION_PCAT_TABLE_ITEM,             XTV_DATATYPE_STRING,    E_XCATALOG_PROP_EVENT_NAME},
{"BOOKING_TIME",            FUSION_PCAT_TABLE_BOOKING_JOBS,     XTV_DATATYPE_NUMBER,    E_XCATALOG_PROP_BOOKING_TIME}
};

XUTIL_PLANNER_DB_IMPORT_PROP g_planner_db_general_prop[] = {
{"PARTIAL_CONTENT_STATUS",  FUSION_PCAT_TABLE_BOOKING_INFO,     XTV_DATATYPE_NUMBER,    E_XCATALOG_PROP_CONTENT_PARTIAL_STATUS},
{"CHANNEL_NAME",            FUSION_PCAT_TABLE_ITEM,             XTV_DATATYPE_STRING,    E_XCATALOG_PROP_CHANNEL_NAME},
{"LOGICAL_CHANNEL",         FUSION_PCAT_TABLE_ITEM,             XTV_DATATYPE_NUMBER,    E_XCATALOG_PROP_LOGICAL_CHANNEL},
{"LOCAL_START_TIME",        FUSION_PCAT_TABLE_ITEM,             XTV_DATATYPE_NUMBER,    E_XCATALOG_PROP_RECORD_TIME},
{"SEASON_NUMBER",           FUSION_PCAT_TABLE_ITEM,             XTV_DATATYPE_NUMBER,    E_XCATALOG_PROP_SEASON_NUMBER},
{"EPISODE_NUMBER",          FUSION_PCAT_TABLE_ITEM,             XTV_DATATYPE_NUMBER,    E_XCATALOG_PROP_EPISODE_NUMBER},
{"SYNOPSIS",                FUSION_PCAT_TABLE_ITEM,             XTV_DATATYPE_STRING,    E_XCATALOG_PROP_EXT_EVENT_DESCR},
{"EXTENDED_SYNOPSIS",       FUSION_PCAT_TABLE_ITEM,             XTV_DATATYPE_STRING,    E_XCATALOG_PROP_EXTENDED_EVENT_INFO},
{"IS_DISAPPEARED",          FUSION_PCAT_TABLE_ITEM,             XTV_DATATYPE_BOOL,      E_XCATALOG_PROP_DISAPPEARED},
{"KEEP",                    FUSION_PCAT_TABLE_BOOKING_INFO,     XTV_DATATYPE_BOOL,      E_XCATALOG_PROP_KEEP},
{"PARENTAL_RATING_DEFAULT_NULL",FUSION_PCAT_TABLE_ITEM,         XTV_DATATYPE_SHORT,     E_XCATALOG_PROP_RATING},
{"JOB_IS_FAILED",           FUSION_PCAT_TABLE_BOOKING_JOBS,     XTV_DATATYPE_BOOL,      E_XCATALOG_PROP_IS_FAILED}
};


XUTIL_PLANNER_DB_IMPORT_PROP g_planner_db_recorded_item_prop[] = {
{"IS_VIEWED",               FUSION_PCAT_TABLE_AV_CONTENT,       XTV_DATATYPE_BOOL,      E_XCATALOG_PROP_VIEWED},
{"ACTUAL_DURATION",         FUSION_PCAT_TABLE_AV_CONTENT,       XTV_DATATYPE_NUMBER,    E_XCATALOG_PROP_DURATION_REAL},
{"SHREC_LOCATOR",           FUSION_PCAT_TABLE_AV_CONTENT,       XTV_DATATYPE_STRING,    E_XCATALOG_PROP_FILE_NAME},
{"VFILE_LOCATOR",           FUSION_PCAT_TABLE_AV_CONTENT,       XTV_DATATYPE_DATA,      E_XCATALOG_PROP_FUSION_VFILE_LOCATOR}
};

XUTIL_PLANNER_DB_IMPORT_PROP g_planner_db_pdl_item_prop[] = {
{"BOOKING_JOB_EXPIRATION_TIME",   FUSION_PCAT_TABLE_BOOKING_JOBS,  XTV_DATATYPE_NUMBER,     E_XCATALOG_PROP_EXPIRATION_TIME}
};


typedef  void* Fusion_Systemstring_Handle;

typedef struct Fusion_Systemstring_Header_
{
    uint16_t byteLength; /*!<@brief byteLength*/
    uint8_t nbIndexbytes;/*!<@brief Index bytes*/
    uint8_t encoding;	 /*!<@brief encoding*/
    uint8_t clonable;	 /*!<@brief clonable*/
}Fusion_Systemstring_Header;

typedef struct Fusion_Systemstring_HandleTag
{
    Fusion_Systemstring_Header header;
    SYSTEMLANG_ISO639 language;
    uint8_t object[1];
}Fusion_Systemstring_Handle_t;

#define FUSION_SYSTEMSTRING_OBJECT_OFFSET offsetof(struct Fusion_Systemstring_HandleTag, object)

#define FUSION_SYSTEMSTRING_NULL_HANDLE ((Fusion_Systemstring_Handle) NULL)

XUTIL_FUSION_DB_INFO g_pcat_db_info = {NULL,
                                      "PCAT.DB",
                                      "xfs://"
                                      };


PRVFUNC void InitFusionPcatFilters(void);

PRVFUNC sqlite3 * GetPcatDBHandle(void);

PRVFUNC XCATHANDLE GetCatalogHandle(void);

PRVFUNC void GetImportPropStruct(XUTIL_PCAT_IMPORT_PROP import_prop_num,XUTIL_PLANNER_DB_IMPORT_PROP **import_prop);

PRVFUNC XULONG GetImportPropStructSize(XUTIL_PCAT_IMPORT_PROP import_prop_num);

PRVFUNC XUCHAR* GetFusionPcatTableName(XUTIL_FUSION_PCAT_TABLE_TYPE table_type);

PRVFUNC XUCHAR* GetFusionPcatTableNameAlias(XUTIL_FUSION_PCAT_TABLE_TYPE table_type);

PRVFUNC XSTATUS ApplyPragma(sqlite3 *db_handle);

PRVFUNC XSTATUS OpenFusionDBAndApplyPragma(const char *file_name,
                                                sqlite3 **db_handle,
                                                int flags,
                                                const char *vfx_id);

PRVFUNC XSTATUS ImportFusionPlannerData(void);

PRVFUNC XSTATUS MarkPlannerMigrationAsCompleted(void);

PRVFUNC XBOOL IsFusionDbMalformed(XUCHAR *db_name);

PRVFUNC XSTATUS HandleFusionDbRecovery(XUCHAR *src_db_name, XUCHAR *dest_db_name);

PRVFUNC XSTATUS CheckFusionDbIntegrityAndHandleRecovery(XUCHAR *db_name);

PRVFUNC XSTATUS SqliteExec(const char * filename,const char *stmt, sqlite3_callback callback, void* arg);

PRVFUNC XSTATUS UpdateCatalogItemForPcatProgram(XULONG prog_index,XULONG *prog_id,XUTIL_PCAT_FITLER_TYPE type);

PRVFUNC XSTATUS AddCatalogItemForPcatProgram(XULONG prog_index,XULONG *prog_id,XUTIL_PCAT_FITLER_TYPE type,XBOOL *is_new_program);

PRVFUNC XSTATUS GetPcatContentCount(XULONG *count,XUTIL_PCAT_FITLER_TYPE type);

PRVFUNC XSTATUS RestoreLastAssignedProgID(void);

PRVFUNC XSTATUS GetNewProgramId(XULONG *prog_id);

PRVFUNC XSTATUS CreateQueryToImportData(XUCHAR *sql_query,
                                        XUTIL_PCAT_CONTENT_REQUEST_PROP *p_request_prop,
                                        XULONG prog_index,
                                        XBOOL is_add);

PRVFUNC XSTATUS SetPropsInCatalog(XCATHANDLE cat_handle,
                                        XPROGHANDLE prog_handle,
                                        XCATALOG_PROP xtv_prop,
                                        XUTIL_XTV_DATATYPE xtv_datatype,
                                        char *arg);

PRVFUNC void GetTimeString(XTIME *time, XUCHAR *time_str);

PRVFUNC XSTATUS SetNumPropInCatalog(XCATHANDLE cat_handle,XPROGHANDLE prog_handle,XCATALOG_PROP prop, char *arg);

PRVFUNC XSTATUS SetShortPropInCatalog(XCATHANDLE cat_handle,XPROGHANDLE prog_handle,XCATALOG_PROP prop, char *arg);

PRVFUNC XSTATUS SetBoolPropInCatalog(XCATHANDLE cat_handle,XPROGHANDLE prog_handle,XCATALOG_PROP prop, char *arg);

PRVFUNC XSTATUS SetStringPropInCatalog(XCATHANDLE cat_handle,XPROGHANDLE prog_handle,XCATALOG_PROP prop, char *arg);

PRVFUNC XSTATUS SetDataPropInCatalog(XCATHANDLE cat_handle,XPROGHANDLE prog_handle,XCATALOG_PROP prop, char *arg);

PRVFUNC XSTATUS SetFileNameInCatalog(XCATHANDLE cat_handle,XPROGHANDLE prog_handle, char *arg);

PRVFUNC XSTATUS SetGeneralStringPropInCatalog(XCATHANDLE cat_handle,XPROGHANDLE prog_handle,XCATALOG_PROP prop, char *arg, XUTIL_PCAT_FITLER_TYPE filter_type);

PRVFUNC XSTATUS Fusion_Systemstring_DeSerialize(Fusion_Systemstring_Handle *handle,
                                              const uint8_t *buffer,
                                              uint32_t *bufferLength);

PRVFUNC XSTATUS Fusion_Systemstring_DeSerializeLangObject(const uint8_t *buffer,
                                     SYSTEMLANG_ISO639 *language,
                                     int *size);

PRVFUNC void pcat_hex2bin2(const char *p_hex, uint32_t hex_len, uint8_t *p_buf, uint32_t buf_len, uint32_t *bin_len);

PRVFUNC XSTATUS RegisterWithDBC(void);

PRVFUNC void FusionMigrationDBCCallback(DBC_CLIENT_HANDLE handle, ULONG event, void *payload);

PRVFUNC XBOOL CheckIfFileExists(char *file_name);

PRVFUNC XSTATUS ExtractAndStoreVLSCFlagsAndEventName(XCATHANDLE cat_handle,XPROGHANDLE prog_handle, XUCHAR *full_str, XUTIL_PCAT_FITLER_TYPE filter_type);

PUBFUNC XSTATUS Fusion_Migration_Init(void)
{
    XDEBUG_DEFINE_FUNC("Fusion_Migration_Init")

    XSTATUS stat=X_OK;  /*function status*/

#if (XDEBUG_CONFIG_COMPILE_LEVEL+1u > XDEBUG_LEVEL_NONE+1u) /* if some debug code needs to be generated */
    char * version_str = (char *) FUSION_MIGRATION_VersionString; /* for compilers that may optimize away variables that are not used */
#ifdef XDEBUG_CONFIG_RUNTIME_SUPPORT
    stat = XDEBUG_REGISTER(FUSION_MIGRATION, XFALSE, EXTRA_DEBUG, version_str, XDEBUG_UNIT_TEST_NONE);
#else
    stat = XDEBUG_REGISTER(FUSION_MIGRATION, XTRUE, EXTRA_DEBUG, version_str, XDEBUG_UNIT_TEST_NONE);
#endif
#endif /* (XDEBUG_CONFIG_COMPILE_LEVEL > XDEBUG_LEVEL_NONE) */

    InitFusionPcatFilters();

    stat = RegisterWithDBC();

    XDEBUG_LOW_REPORT_1(0u,"stat = %d\n", stat);
    return stat;
}

PRVFUNC XSTATUS RegisterWithDBC(void)
{
    XDEBUG_DEFINE_FUNC(RestoreLastAssignedProgID)

    XSTATUS status = XSTATUS_ERROR;
    DBC_CLIENT_INFO client_info = {{0}};

    client_info.callback = (DBC_CallbackFunction)FusionMigrationDBCCallback;
    client_info.db_mask = DBC_DB_SERVICE_MASK;
    strcpy(client_info.name, (const UBYTE*) FUSION_MIGRATION_COMP_NAME);

    if (DP_API_STATUS_NOT_OK == (status =
            DBC_RegisterClient(&client_info, &f_fusion_migration_dbc_handle)))
    {
        XDEBUG_ERROR_0(0u, "DBC_RegisterClient Failed..");
    }
    else
    {
        status = XSTATUS_OK;
    }

    return status;
}

PRVFUNC void FusionMigrationDBCCallback(DBC_CLIENT_HANDLE handle, ULONG event, void *payload)
{
    XDEBUG_DEFINE_FUNC(FusionMigrationDBCCallback)
    XMESSAGE_INFO msg_info;
    XINIT_MODE_BITMASK current_mode = E_XINIT_MODE_UNDEF;

    if(event == EVENT_DBS_BAT_UPDATED)
    {
        XDEBUG_LOW_REPORT_0(0u, "received EVENT_DBS_BAT_UPDATED");
        is_service_list_ready = XTRUE;

        XINIT_GetCurrentMode(&current_mode);

        if(XINIT_MODE_FULL_PVR == current_mode)
        {
            if(CheckIfFileExists(g_xsi_conv_done_file_name) == XFALSE)
            {
                XInitChangeToBgContext(XTV_INIT_CONVERT_XSI_LOCATOR_TO_DVBSI_FOR_FUSION_REC, msg_info);
            }
        }
    }
}

PUBFUNC XSTATUS XUTIL_ConvertXSIToDVBSIByProgHandle(XCATHANDLE cat_handle, XPROGHANDLE prog_handle)
{
    XDEBUG_DEFINE_FUNC(XUTIL_ConvertXSIToDVBSIByProgHandle)

    XSTATUS     stat = XSTATUS_ERROR;
    XBOOL       is_fusion_rec = XFALSE;
    XBOOL       is_ndvb = XFALSE;
    XULONG      record_stat = E_XRECORD_BOOKING_STATUS_ILLEGAL;
    MW_EVENT_REF      event_ref;
    XLOCATOR_EVENT    event_locator;
    SERVICE_REF       service_ref = {0,0,0};
    XDATA             data;
    XBOOL             is_valid_id;

    XDEBUG_LOW_REPORT_1(0u,"prog_handle = %d\n", prog_handle);

    stat = XCATALOG_GetPropBool(cat_handle, prog_handle, E_XCATALOG_PROP_IS_EVENT_REF_NOT_DVB_SI, &is_ndvb);

    if(stat==X_OK)
    {
        stat = XCATALOG_GetPropBool(cat_handle, prog_handle, E_XCATALOG_PROP_IS_FUSION_RECORDING, &is_fusion_rec);
    }

    if(stat==X_OK)
    {
        stat = XCATALOG_GetPropNumber (cat_handle, prog_handle, E_XCATALOG_PROP_RECORD_BOOKING_STATUS, &record_stat);
    }

    XDEBUG_LOW_REPORT_4(0u, "is_service_list_ready[%d] is_fusion_rec[%d] is_ndvb[%d] record_stat[%d]\n",
        is_service_list_ready,is_fusion_rec,is_ndvb,record_stat);

    if((is_service_list_ready) && (E_XRECORD_BOOKING_STATUS_TO_RECORD == record_stat)
            && (XTRUE == is_fusion_rec) && (XTRUE == is_ndvb))
    {

        if(stat==X_OK)
        {
            data.data=(XUCHAR*)&event_locator;
            data.length=sizeof(event_locator);
            stat = XCATALOG_GetPropData (cat_handle,
                                         prog_handle,
                                         E_XCATALOG_PROP_LOCATOR_EVENT,
                                         &data);
        }

        if(stat==X_OK)
        {
            stat = XMW_LOCATOR_EVENT_Read(&event_locator,&is_valid_id,&event_ref);
        }

        XDEBUG_LOW_REPORT_4 (
            0u,
            "BEFORE CONVERSION: service_id:%d transport_stream_id:%d original_network_id:%d event_id:%d\n",
            event_ref.service_id,
            event_ref.transport_stream_id,
            event_ref.original_network_id,
            event_ref.event_id );

        if(stat==X_OK)
        {
            /*
             * The unique identifier between XSI and DVB SI is the service ID.
             * Once the service list is available, query the service triplet from service db
             * based on the service ID to get the service triplet.
             */
            if(OK == APIGetServiceRefFromSubBouquetByServiceKey(event_ref.service_id,&service_ref))
            {
                /* Once the service triplet is fetched, convert the XSI event ref to DVB SI event ref */
                event_ref.original_network_id = service_ref.original_network_id;
                event_ref.transport_stream_id = service_ref.transport_stream_id;
                event_ref.service_id = service_ref.service_id;
                event_ref.event_id = event_ref.event_id;

                XDEBUG_LOW_REPORT_4 (
                    0u,
                    "AFTER CONVERSION: service_id:%d transport_stream_id:%d original_network_id:%d event_id:%d\n",
                    event_ref.service_id,
                    event_ref.transport_stream_id,
                    event_ref.original_network_id,
                    event_ref.event_id );

                stat = XMW_LOCATOR_EVENT_Make(
                    XTRUE,
                    event_ref,
                    &event_locator);

                if(stat==X_OK)
                {
                    stat = CATALOG_SetEventRef (cat_handle, prog_handle, event_locator);
                }

                if(stat==X_OK)
                {
                    stat = XCATALOG_SetPropBool(cat_handle, prog_handle, E_XCATALOG_PROP_IS_EVENT_REF_NOT_DVB_SI, XFALSE);
                }

                if(stat==X_OK)
                {
                    stat = XCATALOG_SetPropBool(cat_handle, prog_handle, E_XCATALOG_PROP_IS_FUSION_RECORDING, XFALSE);
                }
            }
            else
            {
                XDEBUG_ERROR_0(0u, "APIGetServiceRefFromSubBouquetByServiceKey() failed ");
            }
        }
    }

    XDEBUG_LOW_REPORT_1(0u,"stat = %d\n", stat);

    return stat;
}

PUBFUNC XSTATUS XUTIL_ConvertXSIToDVBSIForFutureFusionBookings(void)
{
    XDEBUG_DEFINE_FUNC(XUTIL_ConvertXSIToDVBSIForFutureFusionBookings)

    XSTATUS     stat = XSTATUS_ERROR;
    XSTATUS     cat_lock_stat=X_ERROR;
    XCATHANDLE  cat_handle = XCATHANDLE_ILLEGAL;
    XPROGHANDLE prog_handle = XPROGHANDLE_ILLEGAL;
    XLONG       i=0;
    XULONG      num=0;

    stat = XCATALOG_Open(&cat_handle,(XUCHAR *)FUSION_MIGRATION_CATALOG_GENERAL_NAME);

    XDEBUG_LOW_REPORT_2(0u,"XCATALOG_Open() returned stat = %d, handle = 0x%x\n", stat,cat_handle);
    if(stat == XSTATUS_OK)
    {
        stat = XCATALOG_FilterSortType(cat_handle,E_XFILTER_JOPA_NONE,E_XSORT_TIME);
    }

    /*lock*/
    if (stat==X_OK){
        cat_lock_stat=XCATALOG_Lock (cat_handle);
    }
    if ((cat_lock_stat!=X_OK)&&(stat==X_OK)){
        stat=cat_lock_stat;
    }

    if (stat==X_OK){
        stat=XCATALOG_GetNumItems (cat_handle,&num);
        if (stat==X_OK){
            i=(XLONG) num-1;
            XDEBUG_LOW_REPORT_1(0u, "loop from %d to 0\n",i);
        }
    }
    XDEBUG_LOW_REPORT_2(0u, "num:%d, stat:%d\n",num,stat);

    while ((stat==X_OK)&&(i>=0))
    {
        stat=XCATALOG_GetItem (cat_handle,&prog_handle,(XULONG) i);

        if(stat==X_OK)
        {
            stat = XUTIL_ConvertXSIToDVBSIByProgHandle(cat_handle,prog_handle);
        }
        XDEBUG_LOW_REPORT_2(0u, "i:%d,stat:%d\n",i,stat);

        prog_handle = XPROGHANDLE_ILLEGAL;
        i--;
    }

    /*unlock*/
    if (cat_lock_stat==X_OK){
        cat_lock_stat=XCATALOG_Unlock (cat_handle);
    }
    if ((cat_lock_stat!=X_OK)&&(stat==X_OK)){
        stat=cat_lock_stat;
    }

    if(XCATHANDLE_ILLEGAL != cat_handle)
    {
        stat = XCATALOG_Close(cat_handle);
        XDEBUG_LOW_REPORT_1 (0u, "XCATALOG_Close() returned status=%d",stat );
    }

    if(stat==X_OK)
    {
        stat = MarkPlannerMigrationAsCompleted();
    }

    return stat;
}


PRVFUNC XSTATUS RestoreLastAssignedProgID(void)
{
    XDEBUG_DEFINE_FUNC(RestoreLastAssignedProgID)
    XSTATUS status = XSTATUS_ERROR;
    XULONG  prog_id = 0;

    status = XINFO_GetLastAssignedSequenceIdInJopa(&prog_id);

    XDEBUG_LOW_REPORT_2(0u, "XINFO_GetLastAssignedSequenceIdInJopa() returned \
        status = %d, last_planner_program_id = %lu ",status,prog_id);

    if(XSTATUS_OK == status)
    {
        f_last_planner_program_id = prog_id;
    }

    FUSION_MIGRATION_MIL(("f_last_planner_program_id:%lu ",f_last_planner_program_id));
    return status;
}

PRVFUNC XSTATUS GetNewProgramId(XULONG *prog_id)
{
    XDEBUG_DEFINE_FUNC(GetNewProgramId)
    XSTATUS status = XSTATUS_ERROR;

    if(NULL != prog_id)
    {
        *prog_id = ++f_last_planner_program_id;
        XDEBUG_LOW_REPORT_1(0u, "prog_id = %lu ",*prog_id);
        status = XSTATUS_OK;
    }

    return status;
}

PRVFUNC void InitFusionPcatFilters(void)
{
    XDEBUG_DEFINE_FUNC(InitFusionPcatFilters)

    pcat_filter_data[XUTIL_PCAT_FITLER_TYPE_TO_BE_RECORDED].import_prop[0] = XUTIL_PCAT_IMPORT_PROP_ADD_ITEM;
    pcat_filter_data[XUTIL_PCAT_FITLER_TYPE_TO_BE_RECORDED].import_prop[1] = XUTIL_PCAT_IMPORT_PROP_GENERAL;
    pcat_filter_data[XUTIL_PCAT_FITLER_TYPE_TO_BE_RECORDED].import_prop[2] = XUTIL_PCAT_IMPORT_PROP_PDL_XPUSH;
    pcat_filter_data[XUTIL_PCAT_FITLER_TYPE_TO_BE_RECORDED].tables_in_filter[0] = FUSION_PCAT_TABLE_BOOKING_JOBS;
    pcat_filter_data[XUTIL_PCAT_FITLER_TYPE_TO_BE_RECORDED].tables_in_filter[1] = FUSION_PCAT_TABLE_BOOKING_INFO;
    pcat_filter_data[XUTIL_PCAT_FITLER_TYPE_TO_BE_RECORDED].tables_in_filter[2] = FUSION_PCAT_TABLE_ITEM;
    pcat_filter_data[XUTIL_PCAT_FITLER_TYPE_TO_BE_RECORDED].tables_key[0] = "A.BOOKING_ID = B.BOOKING_ID";
    pcat_filter_data[XUTIL_PCAT_FITLER_TYPE_TO_BE_RECORDED].tables_key[1] = "B.EVENT_ID = D.EVENT_ID";
    pcat_filter_data[XUTIL_PCAT_FITLER_TYPE_TO_BE_RECORDED].tables_key[2] = "B.AV_CONTENT_ID = 0"; /* AV_CONTENT_ID is 0 in BOOKING_INFO table for future bookings */
    pcat_filter_data[XUTIL_PCAT_FITLER_TYPE_TO_BE_RECORDED].tables_key[3] = "A.RECORD_STATUS = 1"; /* RECORD_STATUS = E_XRECORD_BOOKING_STATUS_TO_RECORD */
    pcat_filter_data[XUTIL_PCAT_FITLER_TYPE_TO_BE_RECORDED].tables_key[4] = "B.BASE_TYPE = 2"; /* Migrate only event based future bookings.
                                                                                                  BASE_TYPE = 1 -> time-based booking
                                                                                                  BASE_TYPE = 2 -> event-based booking */
    pcat_filter_data[XUTIL_PCAT_FITLER_TYPE_TO_BE_RECORDED].tables_key[5] = "B.SYSTEM_SIGNUP_JOB_ID = 0"; /* SYSTEM_SIGNUP_JOB_ID will be set in case of XPUSH.
                                                                                                          which is not needed to be migrated */
    pcat_filter_data[XUTIL_PCAT_FITLER_TYPE_TO_BE_RECORDED].tables_key[6] = "A.VRM_STATUS = 2"; /* Select only the events which are committed to record. PCAT_CAT_VRM_RECORD_STATUS is
                                                                                                    the enum in fusion */

    pcat_filter_data[XUTIL_PCAT_FITLER_TYPE_RECORDED].import_prop[0] = XUTIL_PCAT_IMPORT_PROP_ADD_ITEM;
    pcat_filter_data[XUTIL_PCAT_FITLER_TYPE_RECORDED].import_prop[1] = XUTIL_PCAT_IMPORT_PROP_GENERAL;
    pcat_filter_data[XUTIL_PCAT_FITLER_TYPE_RECORDED].import_prop[2] = XUTIL_PCAT_IMPORT_PROP_RECORDED_ITEM;
    pcat_filter_data[XUTIL_PCAT_FITLER_TYPE_RECORDED].tables_in_filter[0] = FUSION_PCAT_TABLE_BOOKING_JOBS;
    pcat_filter_data[XUTIL_PCAT_FITLER_TYPE_RECORDED].tables_in_filter[1] = FUSION_PCAT_TABLE_BOOKING_INFO;
    pcat_filter_data[XUTIL_PCAT_FITLER_TYPE_RECORDED].tables_in_filter[2] = FUSION_PCAT_TABLE_AV_CONTENT;
    pcat_filter_data[XUTIL_PCAT_FITLER_TYPE_RECORDED].tables_in_filter[3] = FUSION_PCAT_TABLE_ITEM;
    pcat_filter_data[XUTIL_PCAT_FITLER_TYPE_RECORDED].tables_key[0] = "A.BOOKING_ID = B.BOOKING_ID";
    pcat_filter_data[XUTIL_PCAT_FITLER_TYPE_RECORDED].tables_key[1] = "B.EVENT_ID=D.EVENT_ID";
    pcat_filter_data[XUTIL_PCAT_FITLER_TYPE_RECORDED].tables_key[2] = "B.AV_CONTENT_ID = C.AV_CONTENT_ID";
    pcat_filter_data[XUTIL_PCAT_FITLER_TYPE_RECORDED].tables_key[3] = "D.PURCHASE_PACKETS_INFO_ID = 0";
    pcat_filter_data[XUTIL_PCAT_FITLER_TYPE_RECORDED].tables_key[4] = "B.BASE_TYPE = 2";

    pcat_filter_data[XUTIL_PCAT_FITLER_TYPE_PDL].import_prop[0] = XUTIL_PCAT_IMPORT_PROP_ADD_PDL_ITEM;
    pcat_filter_data[XUTIL_PCAT_FITLER_TYPE_PDL].import_prop[1] = XUTIL_PCAT_IMPORT_PROP_GENERAL;
    pcat_filter_data[XUTIL_PCAT_FITLER_TYPE_PDL].import_prop[2] = XUTIL_PCAT_IMPORT_PROP_RECORDED_ITEM;
    pcat_filter_data[XUTIL_PCAT_FITLER_TYPE_PDL].import_prop[3] = XUTIL_PCAT_IMPORT_PROP_PDL_XPUSH;
    pcat_filter_data[XUTIL_PCAT_FITLER_TYPE_PDL].tables_in_filter[0] = FUSION_PCAT_TABLE_BOOKING_JOBS;
    pcat_filter_data[XUTIL_PCAT_FITLER_TYPE_PDL].tables_in_filter[1] = FUSION_PCAT_TABLE_BOOKING_INFO;
    pcat_filter_data[XUTIL_PCAT_FITLER_TYPE_PDL].tables_in_filter[2] = FUSION_PCAT_TABLE_AV_CONTENT;
    pcat_filter_data[XUTIL_PCAT_FITLER_TYPE_PDL].tables_in_filter[3] = FUSION_PCAT_TABLE_ITEM;
    pcat_filter_data[XUTIL_PCAT_FITLER_TYPE_PDL].tables_in_filter[4] = FUSION_PCAT_TABLE_PURCHASE_PACKETS;
    pcat_filter_data[XUTIL_PCAT_FITLER_TYPE_PDL].tables_key[0] = "A.BOOKING_ID = B.BOOKING_ID";
    pcat_filter_data[XUTIL_PCAT_FITLER_TYPE_PDL].tables_key[1] = "B.EVENT_ID=D.EVENT_ID";
    pcat_filter_data[XUTIL_PCAT_FITLER_TYPE_PDL].tables_key[2] = "B.AV_CONTENT_ID = C.AV_CONTENT_ID";
    pcat_filter_data[XUTIL_PCAT_FITLER_TYPE_PDL].tables_key[3] = "D.PURCHASE_PACKETS_INFO_ID = E.PURCHASE_PACKETS_INFO_ID";
    pcat_filter_data[XUTIL_PCAT_FITLER_TYPE_PDL].tables_key[4] = "B.BASE_TYPE = 3";

    pcat_filter_data[XUTIL_PCAT_FITLER_TYPE_TBR].import_prop[0] = XUTIL_PCAT_IMPORT_PROP_TBR_ADD_ITEM;
    pcat_filter_data[XUTIL_PCAT_FITLER_TYPE_TBR].import_prop[1] = XUTIL_PCAT_IMPORT_PROP_GENERAL;
    pcat_filter_data[XUTIL_PCAT_FITLER_TYPE_TBR].import_prop[2] = XUTIL_PCAT_IMPORT_PROP_RECORDED_ITEM;
    pcat_filter_data[XUTIL_PCAT_FITLER_TYPE_TBR].tables_in_filter[0] = FUSION_PCAT_TABLE_BOOKING_JOBS;
    pcat_filter_data[XUTIL_PCAT_FITLER_TYPE_TBR].tables_in_filter[1] = FUSION_PCAT_TABLE_BOOKING_INFO;
    pcat_filter_data[XUTIL_PCAT_FITLER_TYPE_TBR].tables_in_filter[2] = FUSION_PCAT_TABLE_AV_CONTENT;
    pcat_filter_data[XUTIL_PCAT_FITLER_TYPE_TBR].tables_in_filter[3] = FUSION_PCAT_TABLE_ITEM;
    pcat_filter_data[XUTIL_PCAT_FITLER_TYPE_TBR].tables_key[0] = "A.BOOKING_ID = B.BOOKING_ID";
    pcat_filter_data[XUTIL_PCAT_FITLER_TYPE_TBR].tables_key[1] = "B.EVENT_ID=D.EVENT_ID";
    pcat_filter_data[XUTIL_PCAT_FITLER_TYPE_TBR].tables_key[2] = "B.AV_CONTENT_ID = C.AV_CONTENT_ID";
    pcat_filter_data[XUTIL_PCAT_FITLER_TYPE_TBR].tables_key[3] = "D.PURCHASE_PACKETS_INFO_ID = 0";
    pcat_filter_data[XUTIL_PCAT_FITLER_TYPE_TBR].tables_key[4] = "B.BASE_TYPE = 1";

    pcat_filter_data[XUTIL_PCAT_FITLER_TYPE_XPUSH].import_prop[0] = XUTIL_PCAT_IMPORT_PROP_ADD_ITEM;
    pcat_filter_data[XUTIL_PCAT_FITLER_TYPE_XPUSH].import_prop[1] = XUTIL_PCAT_IMPORT_PROP_GENERAL;
    pcat_filter_data[XUTIL_PCAT_FITLER_TYPE_XPUSH].import_prop[2] = XUTIL_PCAT_IMPORT_PROP_RECORDED_ITEM;
    pcat_filter_data[XUTIL_PCAT_FITLER_TYPE_XPUSH].import_prop[3] = XUTIL_PCAT_IMPORT_PROP_PDL_XPUSH;
    pcat_filter_data[XUTIL_PCAT_FITLER_TYPE_XPUSH].tables_in_filter[0] = FUSION_PCAT_TABLE_BOOKING_JOBS;
    pcat_filter_data[XUTIL_PCAT_FITLER_TYPE_XPUSH].tables_in_filter[1] = FUSION_PCAT_TABLE_BOOKING_INFO;
    pcat_filter_data[XUTIL_PCAT_FITLER_TYPE_XPUSH].tables_in_filter[2] = FUSION_PCAT_TABLE_AV_CONTENT;
    pcat_filter_data[XUTIL_PCAT_FITLER_TYPE_XPUSH].tables_in_filter[3] = FUSION_PCAT_TABLE_ITEM;
    pcat_filter_data[XUTIL_PCAT_FITLER_TYPE_XPUSH].tables_in_filter[4] = FUSION_PCAT_TABLE_PURCHASE_PACKETS;
    pcat_filter_data[XUTIL_PCAT_FITLER_TYPE_XPUSH].tables_in_filter[5] = FUSION_PCAT_TABLE_ENTITLEMENT;
    pcat_filter_data[XUTIL_PCAT_FITLER_TYPE_XPUSH].tables_key[0] = "A.BOOKING_ID = B.BOOKING_ID";
    pcat_filter_data[XUTIL_PCAT_FITLER_TYPE_XPUSH].tables_key[1] = "B.EVENT_ID=D.EVENT_ID";
    pcat_filter_data[XUTIL_PCAT_FITLER_TYPE_XPUSH].tables_key[2] = "B.AV_CONTENT_ID = C.AV_CONTENT_ID";
    pcat_filter_data[XUTIL_PCAT_FITLER_TYPE_XPUSH].tables_key[3] = "D.PURCHASE_PACKETS_INFO_ID = E.PURCHASE_PACKETS_INFO_ID";
    pcat_filter_data[XUTIL_PCAT_FITLER_TYPE_XPUSH].tables_key[4] = "D.ENTITLEMENT_ID = F.ENTITLEMENT_ID";
    pcat_filter_data[XUTIL_PCAT_FITLER_TYPE_XPUSH].tables_key[5] = "B.BASE_TYPE = 2";

    /* Xpush content which aren't purchased and has to be deleted is filtered by XUTIL_PCAT_FITLER_TYPE_XPUSH_TO_BE_DELETED
    considering that they will have PURCHASE_PACKETS_INFO_ID but not ENTITLEMENT_ID    */
    pcat_filter_data[XUTIL_PCAT_FITLER_TYPE_XPUSH_TO_BE_DELETED].import_prop[0] = XUTIL_PCAT_IMPORT_PROP_ADD_ITEM;
    pcat_filter_data[XUTIL_PCAT_FITLER_TYPE_XPUSH_TO_BE_DELETED].import_prop[1] = XUTIL_PCAT_IMPORT_PROP_GENERAL;
    pcat_filter_data[XUTIL_PCAT_FITLER_TYPE_XPUSH_TO_BE_DELETED].import_prop[2] = XUTIL_PCAT_IMPORT_PROP_RECORDED_ITEM;
    pcat_filter_data[XUTIL_PCAT_FITLER_TYPE_XPUSH_TO_BE_DELETED].tables_in_filter[0] = FUSION_PCAT_TABLE_BOOKING_JOBS;
    pcat_filter_data[XUTIL_PCAT_FITLER_TYPE_XPUSH_TO_BE_DELETED].tables_in_filter[1] = FUSION_PCAT_TABLE_BOOKING_INFO;
    pcat_filter_data[XUTIL_PCAT_FITLER_TYPE_XPUSH_TO_BE_DELETED].tables_in_filter[2] = FUSION_PCAT_TABLE_AV_CONTENT;
    pcat_filter_data[XUTIL_PCAT_FITLER_TYPE_XPUSH_TO_BE_DELETED].tables_in_filter[3] = FUSION_PCAT_TABLE_ITEM;
    pcat_filter_data[XUTIL_PCAT_FITLER_TYPE_XPUSH_TO_BE_DELETED].tables_in_filter[4] = FUSION_PCAT_TABLE_PURCHASE_PACKETS;
    pcat_filter_data[XUTIL_PCAT_FITLER_TYPE_XPUSH_TO_BE_DELETED].tables_key[0] = "B.EVENT_ID=D.EVENT_ID";
    pcat_filter_data[XUTIL_PCAT_FITLER_TYPE_XPUSH_TO_BE_DELETED].tables_key[1] = "B.AV_CONTENT_ID = C.AV_CONTENT_ID";
    pcat_filter_data[XUTIL_PCAT_FITLER_TYPE_XPUSH_TO_BE_DELETED].tables_key[2] = "B.BOOKING_ID = A.BOOKING_ID";
    pcat_filter_data[XUTIL_PCAT_FITLER_TYPE_XPUSH_TO_BE_DELETED].tables_key[3] = "D.PURCHASE_PACKETS_INFO_ID = E.PURCHASE_PACKETS_INFO_ID";
    pcat_filter_data[XUTIL_PCAT_FITLER_TYPE_XPUSH_TO_BE_DELETED].tables_key[4] = "D.ENTITLEMENT_ID = 0";
    pcat_filter_data[XUTIL_PCAT_FITLER_TYPE_XPUSH_TO_BE_DELETED].tables_key[5] = "B.BASE_TYPE = 2";

    FUSION_MIGRATION_MIL(("***************FILTER TYPES***************"));
    FUSION_MIGRATION_MIL(("%d FITLER_TYPE_TO_BE_RECORDED",XUTIL_PCAT_FITLER_TYPE_TO_BE_RECORDED));
    FUSION_MIGRATION_MIL(("%d FITLER_TYPE_RECORDED",XUTIL_PCAT_FITLER_TYPE_RECORDED));
    FUSION_MIGRATION_MIL(("%d FITLER_TYPE_PDL",XUTIL_PCAT_FITLER_TYPE_PDL));
    FUSION_MIGRATION_MIL(("%d FITLER_TYPE_TBR",XUTIL_PCAT_FITLER_TYPE_TBR));
    FUSION_MIGRATION_MIL(("%d FITLER_TYPE_XPUSH",XUTIL_PCAT_FITLER_TYPE_XPUSH));
    FUSION_MIGRATION_MIL(("%d FITLER_TYPE_XPUSH_TO_BE_DELETED",XUTIL_PCAT_FITLER_TYPE_XPUSH_TO_BE_DELETED));
    FUSION_MIGRATION_MIL(("******************************************"));

}

PRVFUNC XUCHAR* GetFusionPcatTableName(XUTIL_FUSION_PCAT_TABLE_TYPE table_type)
{
    XDEBUG_DEFINE_FUNC(GetFusionPcatTableName)

    XUCHAR *table_name = NULL;
    switch(table_type)
    {
        case FUSION_PCAT_TABLE_BOOKING_JOBS:
            table_name = (XUCHAR *) PCAT_BOOKING_JOBS_TABLE;
            break;
        case FUSION_PCAT_TABLE_BOOKING_INFO:
            table_name = (XUCHAR *) PCAT_BOOKING_INFO_TABLE;
            break;
        case FUSION_PCAT_TABLE_AV_CONTENT:
            table_name = (XUCHAR *) PCAT_AV_CONTENT_TABLE;
            break;
        case FUSION_PCAT_TABLE_ITEM:
            table_name = (XUCHAR *) PCAT_ITEM_TABLE;
            break;
        case FUSION_PCAT_TABLE_PURCHASE_PACKETS:
            table_name = (XUCHAR *) PCAT_PURCHASE_PACKETS_TABLE;
            break;
        case FUSION_PCAT_TABLE_ENTITLEMENT:
            table_name = (XUCHAR *) PCAT_ENTITLEMENT_TABLE;
            break;
        default:
            XDEBUG_ERROR_1(0u,"Unknown table_type = %d\n",table_type);
            break;
    }
    return table_name;
}

PRVFUNC void GetImportPropStruct(XUTIL_PCAT_IMPORT_PROP import_prop_num,XUTIL_PLANNER_DB_IMPORT_PROP **import_prop)
{
    XDEBUG_DEFINE_FUNC(GetImportPropStruct)

    switch(import_prop_num)
    {
        case XUTIL_PCAT_IMPORT_PROP_ADD_ITEM:
            *import_prop = g_planner_db_add_item_prop;
            break;
        case XUTIL_PCAT_IMPORT_PROP_ADD_PDL_ITEM:
            *import_prop = g_planner_db_add_pdl_item_prop;
            break;
        case XUTIL_PCAT_IMPORT_PROP_GENERAL:
            *import_prop = g_planner_db_general_prop;
            break;
        case XUTIL_PCAT_IMPORT_PROP_RECORDED_ITEM:
            *import_prop = g_planner_db_recorded_item_prop;
            break;
        case XUTIL_PCAT_IMPORT_PROP_PDL_XPUSH:
            *import_prop = g_planner_db_pdl_item_prop;
            break;
        case XUTIL_PCAT_IMPORT_PROP_TBR_ADD_ITEM:
            *import_prop = g_planner_db_tbr_add_item_prop;
            break;
        default :
            XDEBUG_ERROR_1(0u,"Invalid import_prop_num = %d\n",import_prop_num);
            break;
    }

    XDEBUG_LOW_REPORT_1(0u, "import_prop 0X%x ",*import_prop);
}

PRVFUNC XULONG GetImportPropStructSize(XUTIL_PCAT_IMPORT_PROP import_prop_num)
{
    XDEBUG_DEFINE_FUNC(GetImportPropStructSize)
    XULONG import_prop_size = 0;

    switch(import_prop_num)
    {
        case XUTIL_PCAT_IMPORT_PROP_ADD_ITEM:
            import_prop_size = sizeof(g_planner_db_add_item_prop)/sizeof(g_planner_db_add_item_prop[0]);;
            break;
        case XUTIL_PCAT_IMPORT_PROP_ADD_PDL_ITEM:
            import_prop_size = sizeof(g_planner_db_add_pdl_item_prop)/sizeof(g_planner_db_add_pdl_item_prop[0]);;
            break;
        case XUTIL_PCAT_IMPORT_PROP_GENERAL:
            import_prop_size = sizeof(g_planner_db_general_prop)/sizeof(g_planner_db_general_prop[0]);
            break;
        case XUTIL_PCAT_IMPORT_PROP_RECORDED_ITEM:
            import_prop_size = sizeof(g_planner_db_recorded_item_prop)/sizeof(g_planner_db_recorded_item_prop[0]);
            break;
        case XUTIL_PCAT_IMPORT_PROP_PDL_XPUSH:
            import_prop_size = sizeof(g_planner_db_pdl_item_prop)/sizeof(g_planner_db_pdl_item_prop[0]);
            break;
        case XUTIL_PCAT_IMPORT_PROP_TBR_ADD_ITEM:
            import_prop_size = sizeof(g_planner_db_tbr_add_item_prop)/sizeof(g_planner_db_tbr_add_item_prop[0]);
            break;
        default :
            XDEBUG_ERROR_1(0u,"Invalid import_prop = %d\n",import_prop_num);
            break;
    }
    return import_prop_size;
}

PRVFUNC XUCHAR* GetFusionPcatTableNameAlias(XUTIL_FUSION_PCAT_TABLE_TYPE table_type)
{
    XDEBUG_DEFINE_FUNC(GetFusionPcatTableNameAlias)

    XUCHAR *alias_name = NULL;
    switch(table_type)
    {
        case FUSION_PCAT_TABLE_BOOKING_JOBS:
            alias_name = (XUCHAR *) PCAT_BOOKING_JOBS_TABLE_ALIAS;
            break;
        case FUSION_PCAT_TABLE_BOOKING_INFO:
            alias_name = (XUCHAR *) PCAT_BOOKING_INFO_TABLE_ALIAS;
            break;
        case FUSION_PCAT_TABLE_AV_CONTENT:
            alias_name = (XUCHAR *) PCAT_AV_CONTENT_TABLE_ALIAS;
            break;
        case FUSION_PCAT_TABLE_ITEM:
            alias_name = (XUCHAR *) PCAT_ITEM_TABLE_ALIAS;
            break;
        case FUSION_PCAT_TABLE_PURCHASE_PACKETS:
            alias_name = (XUCHAR *) PCAT_PURCHASE_PACKETS_TABLE_ALIAS;
            break;
        case FUSION_PCAT_TABLE_ENTITLEMENT:
                alias_name = (XUCHAR *) PCAT_ENTITLEMENT_TABLE_ALIAS;
                break;
        default:
            XDEBUG_ERROR_1(0u,"Unknown table_type = %d\n",table_type);
            break;
    }
    return alias_name;
}

PRVFUNC XSTATUS OpenFusionDBAndApplyPragma(const char *file_name,
                                                sqlite3 **db_handle,
                                                int flags,
                                                const char *vfx_id)
{
    XDEBUG_DEFINE_FUNC(OpenFusionDBAndApplyPragma)

    int32_t         sqlite_status = SQLITE_ERROR;
    XSTATUS         status = XSTATUS_ERROR;

    if (SQLITE_OK != (sqlite_status = sqlite3_open_v2(file_name, db_handle, flags, vfx_id)))
    {
        XDEBUG_ERROR_2(0u, "Sqlite open Error [%s] sqlite_status[%d]", sqlite3_errmsg(*db_handle), sqlite_status);
        sqlite3_close_v2(*db_handle);
        *db_handle = NULL;
    }
    else if(XSTATUS_OK != ApplyPragma(*db_handle))
    {
        XDEBUG_ERROR_0(0u, "ApplyPragma() failed ");
        sqlite3_close_v2(*db_handle);
        *db_handle = NULL;
    }
    else
    {
        status = XSTATUS_OK;
    }

    XDEBUG_LOW_REPORT_1(0u, "status = %d ",status);

    FUSION_MIGRATION_MIL(("file_name:%s status:%d ",file_name,status));
    return status;
}

PRVFUNC XSTATUS ApplyPragma(sqlite3 *db_handle)
{
    XDEBUG_DEFINE_FUNC(ApplyPragma)

    int32_t         sqlite_status = SQLITE_ERROR;
    XSTATUS         status = XSTATUS_ERROR;
    XCHAR           *sqlite_message = NULL;

    if (SQLITE_OK != (sqlite_status = sqlite3_exec(
                                                db_handle,
                                                "PRAGMA read_uncommitted=true;",
                                                NULL,
                                                NULL,
                                                (char **)&sqlite_message)))
    {
        XDEBUG_ERROR_3(0u, "sqlite3_exec(db_handle: 0x%08X, 'PRAGMA read_uncommitted=true;') \
                failed with 0x%08X [%s]", db_handle, sqlite_status, sqlite_message);
        sqlite3_free(sqlite_message);
    }
    else if (SQLITE_OK != (sqlite_status = sqlite3_exec(
                                            db_handle,
                                            "PRAGMA cache_size=100;",
                                            NULL,
                                            NULL,
                                            (char **)&sqlite_message)))
    {
        XDEBUG_ERROR_3(0u, "sqlite3_exec(db_handle: 0x%08X, 'PRAGMA cache_size=100;') \
                failed with 0x%08X [%s]", db_handle, sqlite_status, sqlite_message);
        sqlite3_free(sqlite_message);
    }
    else if (SQLITE_OK != (sqlite_status = sqlite3_exec(
                                            db_handle,
                                            "PRAGMA journal_mode=OFF;",
                                            NULL,
                                            NULL,
                                            (char **)&sqlite_message)))
    {
        XDEBUG_ERROR_3(0u, "sqlite3_exec(db_handle: 0x%08X, 'PRAGMA journal_mode=OFF;') \
                failed with 0x%08X [%s]", db_handle, sqlite_status, sqlite_message);
        sqlite3_free(sqlite_message);
    }
    else if (SQLITE_OK != (sqlite_status = sqlite3_exec(
                                            db_handle,
                                            "PRAGMA synchronous=OFF;",
                                            NULL,
                                            NULL,
                                            (char **)&sqlite_message)))
    {
        XDEBUG_ERROR_3(0u, "sqlite3_exec(db_handle: 0x%08X, 'PRAGMA synchronous=OFF;') \
                failed with 0x%08X [%s]", db_handle, sqlite_status, sqlite_message);
        sqlite3_free(sqlite_message);
    }
    else if (SQLITE_OK != (sqlite_status = sqlite3_exec(
                                            db_handle,
                                            "PRAGMA locking_mode=EXCLUSIVE;",
                                            NULL,
                                            NULL,
                                            (char **)&sqlite_message)))
    {
        XDEBUG_ERROR_3(0u, "sqlite3_exec(db_handle: 0x%08X, 'PRAGMA locking_mode=EXCLUSIVE;') \
                failed with 0x%08X [%s]", db_handle, sqlite_status, sqlite_message);
        sqlite3_free(sqlite_message);
    }
    else
    {
        status = XSTATUS_OK;
    }
    return status;
}


PRVFUNC sqlite3 * GetPcatDBHandle(void)
{
    return (g_pcat_db_info.db_handle);
}

PRVFUNC XCATHANDLE GetCatalogHandle(void)
{
    return f_general_cat_handle;
}

PUBFUNC int GetContentCountCB(XULONG *num_of_elements,
                         int argc,
                         char** argv,
                         char** azColName)
{
    char    *endptr = NULL;

    XDEBUG_DEFINE_FUNC(GetContentCountCB);
    if (argv[0])
    {
        *num_of_elements = strtoul(argv[0], &endptr, 0);
    }
    XDEBUG_LOW_REPORT_1(0u, "num_of_elements = %lu", *num_of_elements);
    return XSTATUS_OK;
}

PRVFUNC XSTATUS GetPcatContentCount(XULONG *count,XUTIL_PCAT_FITLER_TYPE type)
{
    XDEBUG_DEFINE_FUNC(GetPcatContentCount)
    XSTATUS         status = XSTATUS_ERROR;
    XUCHAR          sql_query[PCAT_SQL_QUERY_SIZE_512] = {0};
    XULONG          query_len = 0,idx = 0;
    int32_t         sqlite_status = SQLITE_ERROR;
    XCHAR           *sqlite_message = NULL;

    *count = 0;

    query_len = sprintf((char *)sql_query,"SELECT COUNT (*) FROM ");

    for(idx = 0; idx < MAX_TABLES_IN_JOIN; idx++)
    {
         if(pcat_filter_data[type].tables_in_filter[idx] != FUSION_PCAT_TABLE_INVALID)
         {
             query_len += sprintf((char *)(sql_query + query_len),"%s%s AS %s ",((0 != idx) ? "," : ""),
                            GetFusionPcatTableName(pcat_filter_data[type].tables_in_filter[idx]),
                            GetFusionPcatTableNameAlias(pcat_filter_data[type].tables_in_filter[idx]));
         }
    }

    query_len += sprintf((char *)(sql_query + query_len)," WHERE ");

    for(idx = 0; idx < MAX_TABLES_IN_JOIN; idx++)
    {
         if(pcat_filter_data[type].tables_key[idx] != NULL)
         {
             query_len += sprintf((char *)(sql_query + query_len),"%s%s ",((0 != idx) ? "AND " : ""),
                            pcat_filter_data[type].tables_key[idx]);
         }
    }

    XDEBUG_LOW_REPORT_2(0u, "sql_query[%s] query_len[%d]\n",sql_query,query_len);

    if (SQLITE_OK != (sqlite_status = sqlite3_exec(
                                GetPcatDBHandle(),
                                (char *)sql_query,
                                (void *)GetContentCountCB,
                                count,
                                (char **)&sqlite_message)))
    {
        XDEBUG_ERROR_4(0u, "sqlite3_exec(db_handle: 0x%08X, '%s') \
                failed with 0x%08X [%s]", GetPcatDBHandle(),sql_query, sqlite_status, sqlite_message);
        sqlite3_free(sqlite_message);
    }
    else
    {
        status = XSTATUS_OK;
    }

    return status;
}

PRVFUNC XSTATUS Fusion_Systemstring_DeSerializeLangObject(const uint8_t *buffer,
                                     SYSTEMLANG_ISO639 *language,
                                     int *size)
{
    XDEBUG_DEFINE_FUNC(Fusion_Systemstring_DeSerializeLangObject)
    XSTATUS status = XSTATUS_ERROR;

    /* MISRA */
    buffer = buffer;

    if((buffer != NULL) && (language != NULL) && (size != NULL))
    {
        if(*size >= SYSTEMLANG_MIN_SERIALIZE_BUFFER_SIZE)
        {
            *language = (uint16_t)buffer[0] + (uint16_t)((uint16_t)buffer[1] << 8);

            *size = SYSTEMLANG_MIN_SERIALIZE_BUFFER_SIZE;
            status = XSTATUS_OK;
        }
        else
        {
            status = XSTATUS_INVALID_PARAMS;
        }
    }
    return status;
}

PRVFUNC XSTATUS Fusion_Systemstring_DeSerialize(Fusion_Systemstring_Handle *handle,
                                              const uint8_t *buffer,
                                              uint32_t *bufferLength)
{
    XDEBUG_DEFINE_FUNC(Fusion_Systemstring_DeSerialize)
    XSTATUS         status = XSTATUS_ERROR;
    Fusion_Systemstring_Handle_t *handleTemp = NULL;
    register uint32_t buf_index = 0U;
    uint32_t buf_index2;
    uint32_t size = 0U;

    do
    {
        if (handle == NULL)
        {
            XDEBUG_ERROR_0(0u, "handle is NULL ");
            status = XSTATUS_NULL_POINTER;
            break;
        }

        if (( bufferLength == NULL ) || ( buffer == NULL ) || ( handle == NULL ) )
        {
            XDEBUG_ERROR_0(0u, "INVALID_PARAMETER");
            status = XSTATUS_INVALID_PARAMS;
            break;
        }

        if (buffer[3] >= 254U) /*then buffer[2] is SYSTEMSTRING clonable field */
        {
            size = ( FUSION_SYSTEMSTRING_OBJECT_OFFSET + (uint32_t)buffer[0] + (uint32_t)buffer[1] );
        }
        else if (buffer[3] <= 25U) /*then buffer[2] is SYSTEMSTRING encoding field -> long string */
        {
            size = (FUSION_SYSTEMSTRING_OBJECT_OFFSET + ((((uint32_t)buffer[0] & 0xFFU )<<8U)| ((uint32_t)buffer[1] & 0xFFU ))+ (uint32_t)buffer[2]);
        }
        else
        {
            /* misra */
            size = 0U;
        }

        /* Allocate buffer for object */

        handleTemp = (Fusion_Systemstring_Handle_t*)xcalloc(size,1);
        //#err dont forget to freeup handleTemp at the end after getting the string
        if ((void *) handleTemp == NULL)
        {
            *bufferLength = 0U;
            XDEBUG_ERROR_0(0u, "NO_MEMORY");
            status = XSTATUS_ERROR;
            break;
        }

        /* Deserialize header */
        if (buffer[3] >= 254U)
        {
            handleTemp->header.byteLength = buffer[buf_index];
            buf_index += sizeof(handleTemp->header.byteLength) - 1U;
        }
        else if (buffer[3] <= 25U)
        {
            ((handleTemp->header).byteLength) = ((uint16_t)(((uint16_t)((uint16_t)buffer[buf_index]) & 0xFFU ) << (uint16_t)8 )|((uint16_t)buffer[buf_index + 1U] & 0xFFU ));
            buf_index += sizeof(handleTemp->header.byteLength);
        }
        else
        {
            /* misra */
        }

        handleTemp->header.nbIndexbytes = buffer[buf_index++];
        handleTemp->header.encoding   = buffer[buf_index++];
        handleTemp->header.clonable   = (uint8_t)(buffer[buf_index++] & 0x01U);

        buf_index2 = *bufferLength - buf_index;

        status = Fusion_Systemstring_DeSerializeLangObject(&buffer[buf_index], &handleTemp->language, (int *) &buf_index2);
        if (status != XSTATUS_OK)
        {
            *bufferLength = 0U;
            xcfree(handleTemp);
            break;
        }
        buf_index += buf_index2;

        if (((uint16_t)handleTemp->header.byteLength > 0U ) || ( ( uint16_t)handleTemp->header.nbIndexbytes > 0U))
        {
            /* Deserialize string */
            memcpy((uint8_t *)handleTemp->object, &buffer[buf_index], ((size_t)((handleTemp->header).byteLength )+ (handleTemp->header).nbIndexbytes));
        }
        /* Check object */
        if ( ( ((SYSTEMSTRING_Encoding)handleTemp->header.encoding) >= SYSTEMSTRING_ENCODING_LastValue )
                || ((uint32_t)(FUSION_SYSTEMSTRING_OBJECT_OFFSET + (uint32_t)((handleTemp->header).byteLength) +(uint32_t)( (handleTemp->header).nbIndexbytes)) != size))
        {
            *bufferLength = 0U;
            xcfree(handleTemp);
            XDEBUG_ERROR_0(0u, "INVALID_PARAMETER");
            status = XSTATUS_INVALID_PARAMS;
            break;
        }

        *handle = (void*)handleTemp;
        *bufferLength = buf_index + (handleTemp->header).byteLength + (handleTemp->header).nbIndexbytes;

        XDEBUG_LOW_REPORT_2(0u, "handle[0X%x] status[%d]\n",handle,status);
    }while(0);

    return status;
}

PRVFUNC XSTATUS SetNumPropInCatalog(XCATHANDLE cat_handle,XPROGHANDLE prog_handle,XCATALOG_PROP prop, char *arg)
{
    XDEBUG_DEFINE_FUNC(SetNumPropInCatalog)

    XSTATUS status = XSTATUS_ERROR;
    char    *endptr = NULL;
    XULONG  prop_val;
    prop_val = strtoul(arg, &endptr, 0);

    status = XCATALOG_SetPropNumber(cat_handle, prog_handle, prop, prop_val);
    XDEBUG_LOW_REPORT_3(0u, "prop[%d] prop_val[%ld] status[%d]\n",prop,prop_val,status);
    return status;
}

PRVFUNC XSTATUS SetShortPropInCatalog(XCATHANDLE cat_handle,XPROGHANDLE prog_handle,XCATALOG_PROP prop, char *arg)
{
    XDEBUG_DEFINE_FUNC(SetShortPropInCatalog)

    XSTATUS status = XSTATUS_ERROR;
    char    *endptr = NULL;
    XUSHORT  prop_val;
    prop_val = strtoul(arg, &endptr, 0);

    status = XCATALOG_SetPropShort(cat_handle, prog_handle, prop, prop_val);

    XDEBUG_LOW_REPORT_3(0u, "prop[%d] prop_val[%d] status[%d]\n",prop,prop_val,status);
    return status;
}

PRVFUNC XSTATUS SetBoolPropInCatalog(XCATHANDLE cat_handle,XPROGHANDLE prog_handle,XCATALOG_PROP prop, char *arg)
{
    XDEBUG_DEFINE_FUNC(SetBoolPropInCatalog)

    XSTATUS status = XSTATUS_ERROR;
    char    *endptr = NULL;
    XBOOL  prop_val;
    prop_val = strtoul(arg, &endptr, 0);

    status = XCATALOG_SetPropBool(cat_handle, prog_handle, prop, prop_val);

    XDEBUG_LOW_REPORT_3(0u, "prop[%d] prop_val[%d] status[%d]\n",prop,prop_val,status);
    return status;
}

PRVFUNC void pcat_hex2bin2(const char *p_hex, uint32_t hex_len, uint8_t *p_buf, uint32_t buf_len, uint32_t *bin_len)
{
    uint8_t val = 0U;
    uint32_t len = 0U;

    if (NULL != bin_len)
    {
        *bin_len = 0U;
    }

    if ((NULL != p_hex) && (NULL != p_buf) && (NULL != bin_len))
    {
        while ((len < hex_len) && (*bin_len < buf_len))
        {
            if ((*p_hex >= 'a') && (*p_hex <= 'f'))
            {
                val = ((uint8_t)*p_hex - (uint8_t)'a') + 10U;
            }
            else if ((*p_hex >= 'A') && (*p_hex <= 'F'))
            {
                val = ((uint8_t)*p_hex - (uint8_t)'A') + 10U;
            }
            else if ((*p_hex >= '0') && (*p_hex <= '9'))
            {
                val = ((uint8_t)*p_hex - (uint8_t)'0');
            }
            else
            {
                /* non hex char */
                break;
            }

            p_hex++;
            len++;

            if (len >= hex_len)
            {
                /* odd length */
                break;
            }

            if ((*p_hex >= 'a') && (*p_hex <= 'f'))
            {
                *p_buf = (uint8_t)((uint8_t)(val << 4U) | (((uint8_t)*p_hex - (uint8_t)'a') + 10U));
            }
            else if ((*p_hex >= 'A') && (*p_hex <= 'F'))
            {
                *p_buf = (uint8_t)((uint8_t)(val << 4U) | (((uint8_t)*p_hex - (uint8_t)'A') + 10U));
            }
            else if ((*p_hex >= '0') && (*p_hex <= '9'))
            {
                *p_buf = (uint8_t)((uint8_t)(val << 4U) | ((uint8_t)*p_hex - (uint8_t)'0'));
            }
            else
            {
                /* non hex char */
                break;
            }

            p_hex++;
            len++;
            p_buf++;
            (*bin_len)++;
        }
    }
}

PRVFUNC XSTATUS SetStringPropInCatalog(XCATHANDLE cat_handle,XPROGHANDLE prog_handle,XCATALOG_PROP prop, char *arg)
{
    XDEBUG_DEFINE_FUNC(SetStringPropInCatalog)

    XSTATUS status = XSTATUS_ERROR;
    switch(prop)
    {
        case E_XCATALOG_PROP_FILE_NAME:
            status = SetFileNameInCatalog(cat_handle,prog_handle,arg);
            break;
        default:
            status = SetGeneralStringPropInCatalog(cat_handle,prog_handle,prop,arg,XUTIL_PCAT_FITLER_TYPE_MAX);
            break;
    }
    return status;
}

PRVFUNC XSTATUS SetFileNameInCatalog(XCATHANDLE cat_handle,XPROGHANDLE prog_handle, char *arg)
{
    XDEBUG_DEFINE_FUNC(SetFileNameInCatalog)

    XSTATUS status = XSTATUS_ERROR;
    XUCHAR *tkn_str = NULL;
    XUCHAR *old_tkn_str = NULL;
    if(arg!=NULL)
    {
        tkn_str = strtok(arg, ":");

        while( tkn_str != NULL ) {
           old_tkn_str = tkn_str;
           tkn_str = strtok(NULL, ":");
        }
        tkn_str = strtok(old_tkn_str,"%");

        XDEBUG_LOW_REPORT_1(0u, "file_name[%s]\n",tkn_str);

        tkn_str[0] = tkn_str[0]-32;
        status = XCATALOG_SetPropString(cat_handle, prog_handle, E_XCATALOG_PROP_FILE_NAME, tkn_str);
        XDEBUG_LOW_REPORT_1(0u, "after E_XCATALOG_PROP_FILE_NAME ,status = %d \n",status);
    }

    return status;
}

PRVFUNC XSTATUS SetDataPropInCatalog(XCATHANDLE cat_handle,XPROGHANDLE prog_handle,XCATALOG_PROP prop, char *arg)
{
    XDEBUG_DEFINE_FUNC(SetDataPropInCatalog)

    XSTATUS status = XSTATUS_ERROR;
    XCDATA  vfile_data = {NULL,0};
    XUCHAR  vfile[100] = "\0";
    XUCHAR *tkn_str = NULL;

    if(arg!=NULL)
    {
        switch(prop)
        {
            case E_XCATALOG_PROP_FUSION_VFILE_LOCATOR:
                tkn_str = strtok(arg, "%");
                strcpy(vfile,tkn_str);
                strcat(vfile,"%%");
                while( tkn_str != NULL )
                {
                   tkn_str = strtok(NULL, "%");
                   if(tkn_str!=NULL)
                   {
                    strcat(vfile,tkn_str);
                   }
                }
                strcat(vfile,"\0");
                vfile_data.data = vfile;
                vfile_data.length = FUSION_VFILE_LOCATOR_LEN;
                status = XCATALOG_SetPropData(cat_handle, prog_handle, prop, &vfile_data);
                XDEBUG_LOW_REPORT_1(0u, "after E_XCATALOG_PROP_FUSION_VFILE_LOCATOR ,status = %d \n",status);
                break;

            default:
                XDEBUG_ERROR_1(0u, "Not handled!!! prop:%d",prop);
                break;
        }

    }

    return status;
}

PRVFUNC XSTATUS ExtractAndStoreVLSCFlagsAndEventName(XCATHANDLE cat_handle,XPROGHANDLE prog_handle, XUCHAR *full_str, XUTIL_PCAT_FITLER_TYPE filter_type)
{
    XDEBUG_DEFINE_FUNC(ExtractAndStoreVLSCFlagsAndEventName)

    XSTATUS status = XSTATUS_ERROR;
    XULONG  vlsc_value = 0x0;
    XUSHORT idx = 0;
    XUCHAR  *event_name_str = NULL;
    char    *endptr = NULL;

    XDEBUG_LOW_REPORT_2(0u, "full_str[%s] filter_type[%d]\n",full_str,filter_type);

    /* In case of PDL, censorship warnings are stored as a string in event name. Eg: [[VS]]Rookie Blue S01 */
    if(XUTIL_PCAT_FITLER_TYPE_PDL == filter_type)
    {
        if(full_str[0] == FUSION_VLSC_START_DELIMITER && full_str[1] == FUSION_VLSC_START_DELIMITER)
        {
            for(idx = 2; full_str[idx] != FUSION_VLSC_END_DELIMITER; idx++)
            {
                switch(full_str[idx])
                {
                    case 'V':
                        vlsc_value |= 0x01;
                        break;
                    case 'S':
                        vlsc_value |= 0x02;
                        break;
                    case 'L':
                        vlsc_value |= 0x04;
                        break;
                    case 'C':
                        vlsc_value |= 0x08;
                        break;
                }
            }

            if(full_str[idx] == FUSION_VLSC_END_DELIMITER && full_str[++idx] == FUSION_VLSC_END_DELIMITER)
            {
                event_name_str = &full_str[++idx];
            }
            else
            {
                event_name_str = full_str;
                vlsc_value = 0;
            }
        }
        else
        {
            event_name_str = full_str;
        }
    }
    /* For all other contents, censorship values are stored as hexadecimal values. Eg: [[0E]]Playboy Channel */
    else
    {
        if((full_str[0] == FUSION_VLSC_START_DELIMITER) && (full_str[1] == FUSION_VLSC_START_DELIMITER))
        {
            vlsc_value = strtoul((const char*)(&full_str[2]), &endptr, 16);

            if((endptr[0] == FUSION_VLSC_END_DELIMITER) && (endptr[1] == FUSION_VLSC_END_DELIMITER))
            {
                event_name_str = (XUCHAR*)(&endptr[2]);
            }
            else
            {
                event_name_str = full_str;
                vlsc_value = 0;
            }
        }
        else
        {
            event_name_str = full_str;
        }
    }

    status = XCATALOG_SetPropNumber(cat_handle, prog_handle, E_XCATALOG_PROP_FLAGS, vlsc_value);

    if(XSTATUS_OK == status)
    {
        status = XCATALOG_SetPropString(cat_handle,
                                            prog_handle,
                                            E_XCATALOG_PROP_EVENT_NAME,
                                            (XUCHAR*)event_name_str);
    }

    XDEBUG_LOW_REPORT_4(0u, "full_str[%s] event_name_str[%s] vlsc_value[%d] status[%d]\n",full_str,event_name_str,vlsc_value,status);

    return status;
}

PRVFUNC XSTATUS SetGeneralStringPropInCatalog(XCATHANDLE cat_handle,XPROGHANDLE prog_handle,XCATALOG_PROP prop, char *arg, XUTIL_PCAT_FITLER_TYPE filter_type)
{
    XDEBUG_DEFINE_FUNC(SetGeneralStringPropInCatalog)

    XSTATUS status = XSTATUS_ERROR;
    Fusion_Systemstring_Handle sysstr_hdl = FUSION_SYSTEMSTRING_NULL_HANDLE;
    uint32_t bufferLength = 0U;
    uint8_t * bin_buffer = NULL;
    Fusion_Systemstring_Handle_t *handleTemp;
    XUCHAR *str = NULL;
    bufferLength = strlen(arg);
    bufferLength = (bufferLength / 2U) + 1U;

    if(NULL == (bin_buffer = xcalloc(bufferLength,1)))
    {
        XDEBUG_ERROR_0(0u, "xcalloc() failed.. NO_MEMORY");
        status = XSTATUS_ERROR;
    }
    else
    {
        pcat_hex2bin2(arg, 0xffffffffUL, bin_buffer, bufferLength, &bufferLength);
        bin_buffer[bufferLength] = 0U;

        status = Fusion_Systemstring_DeSerialize(&sysstr_hdl,bin_buffer,&bufferLength);
    }

    if(NULL != bin_buffer)
    {
        xcfree(bin_buffer);
    }

    if((XSTATUS_OK == status) && (NULL != sysstr_hdl))
    {
        handleTemp = (Fusion_Systemstring_Handle_t *)sysstr_hdl;

        XDEBUG_LOW_REPORT_6(0u, "language[%d] object[%s] byteLength[%d] nbIndexbytes[%d] encoding[%d] clonable[%d]\n",
                                handleTemp->language,handleTemp->object,
                                handleTemp->header.byteLength,handleTemp->header.nbIndexbytes,
                                handleTemp->header.encoding,handleTemp->header.clonable);

        str = xcalloc(sizeof(XUCHAR),(handleTemp->header.byteLength + 1));
        if(str!=NULL)
        {
            memcpy(str,handleTemp->object,handleTemp->header.byteLength);
            str[handleTemp->header.byteLength] = '\0';

            if(prop == E_XCATALOG_PROP_EVENT_NAME)
            {
                /* Extract and store the VLSC flags and event name from event name string retrieved from PCAT */
                status = ExtractAndStoreVLSCFlagsAndEventName(cat_handle,prog_handle,str,filter_type);
            }
            else
            {
                status = XCATALOG_SetPropString(cat_handle,
                                                prog_handle,
                                                prop,
                                                (XUCHAR*)str);
                XDEBUG_LOW_REPORT_3(0u, "prop[%d] prop_val[%s] status[%d]\n",prop,str,status);
            }

            xcfree(str);
        }
        xcfree(sysstr_hdl);
    }
    return status;
}

PRVFUNC void GetTimeString(XTIME *time, XUCHAR *time_str)
{
    XDEBUG_DEFINE_FUNC(GetTimeString)

    NDS_TIME nds_start_time = {0};
    struct tm  ts;

    ConvertTimeStampToNdsTime(time->time,&nds_start_time);
    ConvertUtcTimeToLocalTime(&nds_start_time);
    ConvertNdsTimeToAnsiTime(&nds_start_time, &ts);

    (void)strftime((char*)time_str, MW_MAX_EVENT_NAME, "%I:%M%p %d/%m/%Y", &ts); /* Eg: 05:53AM 12/08/2018 */

    XDEBUG_LOW_REPORT_2(0u, "time:%lu time_str:%s\n",time->time,time_str);
}

PRVFUNC XSTATUS SetPropsInCatalog(XCATHANDLE cat_handle,
                                        XPROGHANDLE prog_handle,
                                        XCATALOG_PROP xtv_prop,
                                        XUTIL_XTV_DATATYPE xtv_datatype,
                                        char *arg)
{
    XDEBUG_DEFINE_FUNC(SetPropsInCatalog)

    XSTATUS status = XSTATUS_OK;

    XDEBUG_LOW_REPORT_4(0u, "cat_handle[0X%x] prog_handle[0X%x] xtv_prop[%d] xtv_datatype[%d]\n",cat_handle,prog_handle,xtv_prop,xtv_datatype);

    switch(xtv_datatype)
    {
        case XTV_DATATYPE_NUMBER:
            status = SetNumPropInCatalog(cat_handle,prog_handle,xtv_prop,arg);
            break;
        case XTV_DATATYPE_SHORT:
            status = SetShortPropInCatalog(cat_handle,prog_handle,xtv_prop,arg);
            break;
        case XTV_DATATYPE_BOOL:
            status = SetBoolPropInCatalog(cat_handle,prog_handle,xtv_prop,arg);
            break;
        case XTV_DATATYPE_STRING:
            status = SetStringPropInCatalog(cat_handle,prog_handle,xtv_prop,arg);
            break;
        case XTV_DATATYPE_DATA:
            status = SetDataPropInCatalog(cat_handle,prog_handle,xtv_prop,arg);
            break;
        default:
             XDEBUG_ERROR_2(0u, "unhandled datatype %d for xtv_prop [%d] ",xtv_datatype, xtv_prop);
            status = XSTATUS_ERROR;
            break;
    }

    return status;
}

PUBFUNC int ImportPcatDataAddCatalogItemCB(XUTIL_PCAT_CONTENT_REQUEST_PROP *request_prop, int argc, char **argv,
                    char **azColName)
{
    XDEBUG_DEFINE_FUNC(ImportPcatDataAddCatalogItemCB)
    int idx = 0;
    XSTATUS status = XSTATUS_OK,handle_status=XSTATUS_ERROR;
    XCATHANDLE cat_handle = XCATHANDLE_ILLEGAL;
    XPROGHANDLE prog_handle = XPROGHANDLE_ILLEGAL;
    char    *endptr = NULL;
    XCATALOG_PROP xtv_prop;
    XULONG network_id = 0;
    XULONG transport_stream_id = 0;
    XULONG service_key = 0;
    XULONG event_id = 0;
    XULONG  prog_id = 0;
    XULONG  booking_time = 0,tmp_booking_time = 0;
    XUCHAR *event_name_str = NULL;
    XUCHAR event_name_time_str[MW_MAX_EVENT_NAME] = {'\0'};
    XBOOL  is_fusion_rec = XFALSE;
    XBOOL  is_ndvb = XTRUE;
    MW_EVENT_REF      event_ref;
    XLOCATOR_EVENT    event_locator;
    XTIME             Time = {0,0};
    SERVICE_REF       service_ref = {0,0,0};
    XDURATION         duration = 0;
    XBOOKING_STRATEGY strategy = F_XBOOKING_STRATEGY_RECORD;
    XRECORD_BOOKING_STATUS  record_stat = E_XRECORD_BOOKING_STATUS_ILLEGAL;
    XUTIL_PLANNER_DB_IMPORT_PROP *import_prop = NULL;
    *(request_prop->is_new_prog) = XFALSE;

    XDEBUG_LOW_REPORT_3(0u, "type[%d] num_props[%ld] argc[%d]\n",request_prop->type,request_prop->num_props,argc);

    cat_handle = GetCatalogHandle();
    CATALOG_SetDPSyncInProgress(XTRUE);

    if(XSTATUS_OK == status)
    {
        GetImportPropStruct(pcat_filter_data[request_prop->type].import_prop[0],&import_prop);

        /* Parse and fill the parameters */
        for (idx = 0; idx < request_prop->num_props; idx++)
        {
            XDEBUG_LOW_REPORT_3(0u, "%d) %s = %s\n",idx, azColName[idx], argv[idx] ? argv[idx] : "NULL");

            FUSION_MIGRATION_MIL(("%d) %s = %s\n",idx, azColName[idx], argv[idx] ? argv[idx] : "NULL"));

            if(NULL != argv[idx])
            {
                xtv_prop = import_prop[idx].xtv_property_index;
                switch(xtv_prop)
                {
                    case E_XCATALOG_PROP_START_TIME:
                        Time.time = strtoul(argv[idx], &endptr, 0);
                        break;

                    case E_XCATALOG_PROP_DURATION:
                        duration = strtoul(argv[idx], &endptr, 0);
                        break;

                    case E_XCATALOG_PROP_LOCATOR_EVENT:
                        sscanf(argv[idx],"locator:%x:%x:%x:%x",&network_id,&transport_stream_id,&service_key,&event_id);

                        event_ref.original_network_id = (XUSHORT)network_id;
                        event_ref.transport_stream_id = (XUSHORT)transport_stream_id;
                        event_ref.service_id = (XUSHORT)service_key;
                        event_ref.event_id = (XUSHORT)event_id;
                        break;

                    case E_XCATALOG_PROP_RECORD_BOOKING_STATUS:
                        record_stat = strtoul(argv[idx], &endptr, 0);
                        break;

                    case E_XCATALOG_PROP_BOOKING_TIME:
                        booking_time = strtoul(argv[idx], &endptr, 0);
                        break;

                    case E_XCATALOG_PROP_EVENT_NAME:
                        event_name_str = xcalloc(sizeof(XUCHAR),strlen(argv[idx]));
                        if(event_name_str==NULL)
                        {
                            XDEBUG_ERROR_0(0u, "xcalloc() failed.. NO_MEMORY");
                        }
                        else
                        {
                            strcpy(event_name_str,argv[idx]);
                        }
                        break;

                    default:
                        break;
                }
            }
        }

        /* If the migrated event is to be recorded, convert the XSI locator of that event to DVBSI locator */
        if((is_service_list_ready) && (E_XRECORD_BOOKING_STATUS_TO_RECORD == record_stat))
        {
            if(OK == APIGetServiceRefFromSubBouquetByServiceKey(service_key,&service_ref))
            {
                event_ref.original_network_id = service_ref.original_network_id;
                event_ref.transport_stream_id = service_ref.transport_stream_id;
                event_ref.service_id = service_ref.service_id;
                event_ref.event_id = (XUSHORT)event_id;

                is_ndvb = XFALSE;
            }
            else
            {
                XDEBUG_ERROR_0(0u, "APIGetServiceRefFromSubBouquetByServiceKey() failed ");
            }
        }

        status = XMW_LOCATOR_EVENT_Make(
            XTRUE,
            event_ref,
            &event_locator);

        XDEBUG_LOW_REPORT_4(0u, "time[%lu] duration[%lu] is_ndvb[%d] record_stat[%d]\n",Time.time,duration,is_ndvb,record_stat);

        FUSION_MIGRATION_MIL(("time[%lu] duration[%lu] is_ndvb[%d] record_stat[%d]\n",Time.time,duration,is_ndvb,record_stat));

        XDEBUG_LOW_REPORT_4 (
            0u,
            "event_ref : (%d,%d,%d,%d)\n",
            event_ref.service_id,
            event_ref.transport_stream_id,
            event_ref.original_network_id,
            event_ref.event_id );

        FUSION_MIGRATION_MIL(("event_ref : (%d,%d,%d,%d) is_ndvb:%d",
            event_ref.original_network_id,
            event_ref.transport_stream_id,
            event_ref.service_id,
            event_ref.event_id,
            is_ndvb));
    }

    /* Check if the program already exists */
    handle_status = XCATALOG_FindByRef(cat_handle,&prog_handle,&event_locator,&Time);
    XDEBUG_LOW_REPORT_2(0u, "XCATALOG_FindByRef() returned stat=%d, prog_handle=0X%x\n",handle_status,prog_handle);

    if((XSTATUS_OK == handle_status) && (XPROGHANDLE_ILLEGAL != prog_handle))
    {
        status = XCATALOG_GetPropNumber (cat_handle, prog_handle, E_XCATALOG_PROP_BOOKING_TIME, &tmp_booking_time);

        if((XSTATUS_OK == status) && (tmp_booking_time != booking_time))
        {
            *(request_prop->is_new_prog) = XTRUE;
        }
    }
    else if(XCATALOG_WARN_DIDNT_FIND_BY_ID == handle_status)
    {
        *(request_prop->is_new_prog) = XTRUE;
    }

    /*
     *Step 1: if the program doesnt exist already, add a new one
     */
    if ((XSTATUS_OK == status) && (*(request_prop->is_new_prog) == XTRUE))
    {
        status = GetNewProgramId(&prog_id);
        *(request_prop->prog_id) = prog_id;

        if (XSTATUS_OK == status)
        {
            status = XCATALOG_AddItemEx(cat_handle,prog_id,&prog_handle,&event_locator,
                    &Time,
                    duration,
                    strategy);
        }

        XDEBUG_LOW_REPORT_2(0u, "XCATALOG_AddItemEx() returned status=%d prog_handle = 0X%x \n",status,prog_handle);

        FUSION_MIGRATION_MIL(("XCATALOG_AddItemEx() returned status:%d prog_handle:0X%x prog_id:%lu\n",status,prog_handle,prog_id));

        if (XSTATUS_OK == status)
        {
            status = XCATALOG_SetPropNumber(cat_handle, prog_handle, E_XCATALOG_PROP_SHOW_ITEM, XTRUE);
        }

        if (XSTATUS_OK == status)
        {
            status = XCATALOG_SetPropBool(cat_handle, prog_handle, E_XCATALOG_PROP_TEMP, XFALSE);
        }

        if (XSTATUS_OK == status)
        {
            status = XCATALOG_SetPropBool(cat_handle, prog_handle, E_XCATALOG_PROP_IS_DELETED, XFALSE);
        }

        if (XSTATUS_OK == status)
        {
            status = XCATALOG_SetPropBool(cat_handle, prog_handle, E_XCATALOG_PROP_IS_EVENT_REF_NOT_DVB_SI, is_ndvb);
        }
    }

    /*
     *Step 2: If the program exists, check if it is fully migrated.
     *        This can be checked by checking E_XCATALOG_PROP_IS_FUSION_RECORDING
     *        is set to XTRUE. (E_XCATALOG_PROP_IS_FUSION_RECORDING is the last property that is set
     *        to XTRUE once all properties are imported).
     *        If it is not fully migrated, set is_new_prog as XTRUE so that migration of that program continues.
     */
    else if((XSTATUS_OK == status) && (XPROGHANDLE_ILLEGAL != prog_handle))
    {
        status = XCATALOG_GetPropNumber (cat_handle, prog_handle, E_XCATALOG_PROP_PROGRAM_ID, &prog_id);

        if (XSTATUS_OK == status)
        {
            status = XCATALOG_GetPropBool(cat_handle, prog_handle, E_XCATALOG_PROP_IS_FUSION_RECORDING, &is_fusion_rec);
        }

        if ((XSTATUS_OK == status) && (XFALSE == is_fusion_rec))
        {
            *(request_prop->prog_id) = prog_id;
            *(request_prop->is_new_prog) = XTRUE;
        }
    }

    if (XSTATUS_OK == status)
    {
        status = XCATALOG_SetPropNumber(cat_handle, prog_handle, E_XCATALOG_PROP_RECORD_BOOKING_STATUS, record_stat);
    }

    if (XSTATUS_OK == status)
    {
        status = CATALOG_SetPropNumberInternal(cat_handle, prog_handle, E_XCATALOG_PROP_BOOKING_TIME, booking_time,XFALSE);
    }

    if (XSTATUS_OK == status)
    {
        if(event_name_str != NULL)
        {
            status = SetGeneralStringPropInCatalog(cat_handle,prog_handle,E_XCATALOG_PROP_EVENT_NAME,event_name_str,request_prop->type);
            xcfree(event_name_str);
        }
        /* In case of TBR, if user defined event-name or actual event-name (in case of radio TBR) is not available,
           store the event start time as event name. The time will be in NZ timezone(UTC + 12). Eg: 05:53AM 12/08/2018
           This behavior is same as how FUSION-SKYNZ display the event name if event name is not available */
        else if(request_prop->type == XUTIL_PCAT_FITLER_TYPE_TBR)
        {
            GetTimeString(&Time,event_name_time_str);

            XDEBUG_LOW_REPORT_1(0u, "event_name_time_str=%s\n",event_name_time_str);
            status = XCATALOG_SetPropString(cat_handle,
                                        prog_handle,
                                        E_XCATALOG_PROP_EVENT_NAME,
                                        event_name_time_str);
        }
    }

    CATALOG_SetDPSyncInProgress(XFALSE);

    XDEBUG_LOW_REPORT_1(0u, "EXIT stat %d\n",status);

    return 0;
}

PUBFUNC int ImportPcatDataCB(XUTIL_PCAT_CONTENT_REQUEST_PROP *request_prop, int argc, char **argv,
                    char **azColName)
{
    XDEBUG_DEFINE_FUNC(ImportPcatDataCB)
    int idx,idx1;
    XSTATUS status = XSTATUS_OK;
    XULONG prog_id = 0,import_prop_size = 0,updated_props_count = 0;
    XCATHANDLE cat_handle = XCATHANDLE_ILLEGAL;
    XPROGHANDLE prog_handle = XPROGHANDLE_ILLEGAL;
    XULONG  content_stat = E_XCONTENT_STATUS_ILLEGAL;
    XULONG  record_stat = E_XRECORD_BOOKING_STATUS_ILLEGAL;
    XULONG  booking_stat = E_XEVENT_STAT_ILLEGAL;
    XULONG  internal_record_stat = E_INTERNAL_REC_NONE;
    XBOOL  is_fusion_rec;
    XBOOL  is_ndvb = XTRUE;
    XUTIL_PLANNER_DB_IMPORT_PROP *import_prop = NULL;
    prog_id = *(request_prop->prog_id);

    XDEBUG_LOW_REPORT_3(0u, "prog_id[%lu] num_props[%ld] argc[%d]\n",prog_id,request_prop->num_props,argc);

    cat_handle = GetCatalogHandle();

    status = XCATALOG_FindById(cat_handle, &prog_handle, prog_id);

    XDEBUG_LOW_REPORT_1(0u, "prog_handle = 0X%x \n",prog_handle);
    do
    {
        if(XPROGHANDLE_ILLEGAL == prog_handle)
        {
            break;
        }

        CATALOG_SetDPSyncInProgress(XTRUE);
        for(idx1 = 1;updated_props_count<request_prop->num_props;idx1++)
        {
            if(pcat_filter_data[request_prop->type].import_prop[idx1] != XUTIL_PCAT_IMPORT_PROP_INVALID)
            {
                GetImportPropStruct(pcat_filter_data[request_prop->type].import_prop[idx1],&import_prop);
                import_prop_size = GetImportPropStructSize(pcat_filter_data[request_prop->type].import_prop[idx1]);

                for (idx = 0; idx < import_prop_size; idx++)
                {
                    XDEBUG_LOW_REPORT_3(0u, "%d) %s = %s\n",updated_props_count+idx, azColName[updated_props_count+idx], argv[updated_props_count+idx] ? argv[updated_props_count+idx] : "NULL");

                    FUSION_MIGRATION_MIL(("%d) %s = %s\n",updated_props_count+idx, azColName[updated_props_count+idx], argv[updated_props_count+idx] ? argv[updated_props_count+idx] : "NULL"));

                    XDEBUG_LOW_REPORT_4(0u, "pcat_db_column_name [%s]\n pcat_db_table_type  [%ld]\n xtv_datatype        [%ld]\n xtv_property_index  [%ld]",import_prop[idx].pcat_db_column_name,
                        import_prop[idx].pcat_db_table_type,
                        import_prop[idx].xtv_datatype,
                        import_prop[idx].xtv_property_index);

                    if(NULL != argv[updated_props_count+idx])
                    {
                        status = SetPropsInCatalog(cat_handle,
                                                     prog_handle,
                                                     import_prop[idx].xtv_property_index,
                                                     import_prop[idx].xtv_datatype,
                                                     argv[updated_props_count+idx]);
                    }
                }
                status = XCATALOG_GetPropNumber(cat_handle,prog_handle, E_XCATALOG_PROP_RECORD_BOOKING_STATUS,&record_stat);

                if(request_prop->type == XUTIL_PCAT_FITLER_TYPE_PDL){
                    record_stat = E_XRECORD_BOOKING_STATUS_ENDED;
                }

                updated_props_count+=import_prop_size;
                import_prop_size = 0;
                import_prop = NULL;
            }
        }

        status = XCATALOG_GetPropNumber(cat_handle,prog_handle, E_XCATALOG_PROP_CONTENT_PARTIAL_STATUS,&content_stat);

        switch(record_stat)
        {
            case E_XRECORD_BOOKING_STATUS_STARTING_RECORD:
            case E_XRECORD_BOOKING_STATUS_RECORDING:
            case E_XRECORD_BOOKING_STATUS_ENDING_RECORD:
            case E_XRECORD_BOOKING_STATUS_ENDED:
                switch(content_stat)
                {
                    case E_XCONTENT_STATUS_ALL:
                        internal_record_stat = E_INTERNAL_REC_RECORDED;
                        booking_stat = E_XEVENT_STAT_RECORDED;
                        break;
                    case E_XCONTENT_STATUS_PARTIAL:
                        internal_record_stat = E_INTERNAL_REC_RECORDED;
                        booking_stat = E_XEVENT_STAT_PARTIAL_RECORDED;
                        break;
                    case E_XCONTENT_STATUS_CORRUPTED:
                        booking_stat = E_XEVENT_STAT_FAILED_RECORDING_CORRUPTED;
                        break;
                    case E_XCONTENT_STATUS_NO_CONTENT:
                        internal_record_stat = E_INTERNAL_REC_RECORDED;
                        booking_stat = E_XEVENT_STAT_FAILED_RECORDING;
                        break;
                    default:
                        XDEBUG_ERROR_2(0u, "Invalid content stat %d for record_stat %d\n",content_stat,record_stat);
                        break;
                }
                record_stat = E_XRECORD_BOOKING_STATUS_ENDED;
                break;

            case E_XRECORD_BOOKING_STATUS_SUSPENDED:
                switch(content_stat)
                {
                    case E_XCONTENT_STATUS_CORRUPTED:
                        booking_stat = E_XEVENT_STAT_SUSPENDED_RECORDING;
                        break;
                    default:
                        XDEBUG_ERROR_2(0u, "Invalid content stat %d for record_stat %d\n",content_stat,record_stat);
                        break;
                }
                break;

            case E_XRECORD_BOOKING_STATUS_TO_RECORD:
                switch(content_stat)
                {
                    case E_XCONTENT_STATUS_NO_CONTENT:
                        internal_record_stat = E_INTERNAL_REC_TO_RECORD;
                        booking_stat = E_XEVENT_STAT_RECORD;
                        break;
                    default:
                        XDEBUG_ERROR_2(0u, "Invalid content stat %d for record_stat %d\n",content_stat,record_stat);
                        break;
                }
                break;
            default:
                XDEBUG_ERROR_1(0u, "Invalid record_stat %d\n",record_stat);
                break;
        }
        if (XSTATUS_OK == status)
        {
            status = XCATALOG_SetPropNumber(cat_handle, prog_handle, E_XCATALOG_PROP_RECORD_BOOKING_STATUS, record_stat);
        }

        if (XSTATUS_OK == status)
        {
            status = XCATALOG_SetPropNumber(cat_handle, prog_handle, E_XCATALOG_PROP_EVENT_STATUS, booking_stat);
        }

        if (XSTATUS_OK == status)
        {
            status = XCATALOG_SetPropNumber(cat_handle, prog_handle, E_XCATALOG_PROP_INTERNAL_RECORD_STATUS, internal_record_stat);
        }

        if(XSTATUS_OK == status)
        {
            status = XCATALOG_GetPropBool(cat_handle, prog_handle, E_XCATALOG_PROP_IS_EVENT_REF_NOT_DVB_SI, &is_ndvb);
        }

        /*
         * For all recorded contents, E_XCATALOG_PROP_IS_FUSION_RECORDING will be set to XTRUE
         *
         * For events to be recorded, E_XCATALOG_PROP_IS_FUSION_RECORDING will be set to XTRUE only if
         *      XSI to DVBSI locator conversion has not happened.
         */

        if (XSTATUS_OK == status)
        {
            if((XFALSE == is_ndvb) && (E_XRECORD_BOOKING_STATUS_TO_RECORD == record_stat))
            {
                is_fusion_rec = XFALSE;
            }
            else
            {
                is_fusion_rec = XTRUE;
            }

            status = XCATALOG_SetPropBool(cat_handle, prog_handle, E_XCATALOG_PROP_IS_FUSION_RECORDING, is_fusion_rec);
        }

        /*all xpush contents which are not purchased are not migrated.Hence calling XCATALOG_CommitDeleteItemEx below
        which will delete the file which contains all unpurchased xpush events and will mark for deletion (but not delete file)
        if same file contains purchased xpush events(migrated before this filter contents)*/
        if(request_prop->type == XUTIL_PCAT_FITLER_TYPE_XPUSH_TO_BE_DELETED)
        {
            XDEBUG_LOW_REPORT_1(0u,"calling XCATALOG_CommitDeleteItemEx for prog_handle %d",prog_handle);
            XCATALOG_CommitDeleteItemEx(cat_handle, prog_handle);
        }

        CATALOG_SetDPSyncInProgress(XFALSE);
    }while(XFALSE);

    XDEBUG_LOW_REPORT_0(0u, "EXIT \n");

    return 0;
}

PRVFUNC XSTATUS CreateQueryToImportData(XUCHAR *sql_query,
                                        XUTIL_PCAT_CONTENT_REQUEST_PROP *p_request_prop,
                                        XULONG prog_index,
                                        XBOOL is_add)
{
    XDEBUG_DEFINE_FUNC(CreateQueryToImportData)
    XSTATUS         status = XSTATUS_ERROR;
    XULONG          query_len = 0, idx = 0, prop_idx = 0, import_prop_size = 0;
    XUTIL_PLANNER_DB_IMPORT_PROP *import_prop = NULL;
    XUTIL_PCAT_FITLER_TYPE type = p_request_prop->type;

    /*                                      SAMPLE QUERY
     *
     *SELECT
     *A.RECORD_STATUS ,B.PARTIAL_CONTENT_STATUS ,D.EVENT_NAME_SORT ,D.CHANNEL_NAME ,D.LOGICAL_CHANNEL ,A.BOOKING_TIME ,
     *D.LOCAL_START_TIME ,D.SEASON_NUMBER ,D.EPISODE_NUMBER ,D.SYNOPSIS ,D.EXTENDED_SYNOPSIS ,D.IS_DISAPPEARED ,B.KEEP ,
     *D.PARENTAL_RATING_DEFAULT_NULL ,A.JOB_IS_FAILED
     *FROM
     *BOOKING_JOBS AS A ,BOOKING_INFO AS B ,ITEM AS D
     *WHERE
     *A.BOOKING_ID = B.BOOKING_ID AND B.EVENT_ID=D.EVENT_ID AND B.AV_CONTENT_ID = 0 AND A.RECORD_STATUS = 1 AND B.SYSTEM_SIGNUP_JOB_ID = 0
     *LIMIT 0,1
     */

    if(NULL != sql_query)
    {
        if(is_add == XTRUE)
        {
            idx = 0; /* idx 0 contains the props for adding an item in catalog */
        }
        else
        {
            idx = 1; /* in case of update, start from idx 1 */
        }

        query_len += sprintf((char *)(sql_query + query_len),"SELECT ");

        do
        {
            if(pcat_filter_data[type].import_prop[idx] != XUTIL_PCAT_IMPORT_PROP_INVALID)
            {
                GetImportPropStruct(pcat_filter_data[type].import_prop[idx],&import_prop);
                XDEBUG_LOW_REPORT_3(0u, "pcat_filter_data[type].import_prop[%d] = %d,import_prop = 0X%x",idx,pcat_filter_data[type].import_prop[idx],import_prop);

                if(import_prop != NULL)
                {
                    import_prop_size = GetImportPropStructSize(pcat_filter_data[type].import_prop[idx]);

                    XDEBUG_LOW_REPORT_3(0u, "pcat_filter_data[type].import_prop[%d] = %d,import_prop_size = %d",idx,pcat_filter_data[type].import_prop[idx],import_prop_size);

                    if((idx>1) && (import_prop_size > 0))
                    {
                        query_len += sprintf((char *)(sql_query + query_len),", ");
                    }

                    for(prop_idx = 0; prop_idx < import_prop_size; prop_idx++)
                    {
                        if(NULL != import_prop[prop_idx].pcat_db_column_name)
                        {
                            query_len += sprintf((char *)(sql_query + query_len),"%s%s.%s ",((0 != prop_idx) ? "," : ""),
                                            GetFusionPcatTableNameAlias(import_prop[prop_idx].pcat_db_table_type),
                                            import_prop[prop_idx].pcat_db_column_name);
                            p_request_prop->num_props++;
                        }
                    }
                }
            }
            idx++;
        }while((XFALSE == is_add) && (idx<XUTIL_PCAT_IMPORT_PROP_MAX));

        query_len += sprintf((char *)(sql_query + query_len)," FROM ");

        for(idx = 0; idx < MAX_TABLES_IN_JOIN; idx++)
        {
             if(pcat_filter_data[type].tables_in_filter[idx] != FUSION_PCAT_TABLE_INVALID)
             {
                 query_len += sprintf((char *)(sql_query + query_len),"%s%s AS %s ",((0 != idx) ? "," : ""),
                                GetFusionPcatTableName(pcat_filter_data[type].tables_in_filter[idx]),
                                GetFusionPcatTableNameAlias(pcat_filter_data[type].tables_in_filter[idx]));
             }
        }

        query_len += sprintf((char *)(sql_query + query_len)," WHERE ");

        for(idx = 0; idx < MAX_TABLES_IN_JOIN; idx++)
        {
             if(pcat_filter_data[type].tables_key[idx] != NULL)
             {
                 query_len += sprintf((char *)(sql_query + query_len),"%s%s ",((0 != idx) ? "AND " : ""),
                                pcat_filter_data[type].tables_key[idx]);
             }
        }

        query_len += sprintf((char *)(sql_query + query_len)," LIMIT %d,1 ",prog_index);

        status = XSTATUS_OK;
        XDEBUG_LOW_REPORT_3(0u, "status = %d,sql_query = [%s],num_props = %d",status,sql_query,p_request_prop->num_props);
    }
    return status;
}

PRVFUNC XSTATUS UpdateCatalogItemForPcatProgram(XULONG prog_index,XULONG *prog_id,XUTIL_PCAT_FITLER_TYPE type)
{
    XDEBUG_DEFINE_FUNC(UpdateCatalogItemForPcatProgram)
    XSTATUS         status = XSTATUS_ERROR;
    XUCHAR          *sql_query;
    int32_t         sqlite_status = SQLITE_ERROR;
    XCHAR           *sqlite_message = NULL;
    XUTIL_PCAT_CONTENT_REQUEST_PROP request_prop = {0,0,XUTIL_PCAT_FITLER_TYPE_MAX};
    request_prop.prog_id = prog_id;
    request_prop.type = type;

    if(NULL == (sql_query = xcalloc(sizeof(XUCHAR),PCAT_QUERY_SIZE)))
    {
        XDEBUG_ERROR_0(0u, "xcalloc() for sql query failed ");
    }

    else if(XSTATUS_OK != (status = CreateQueryToImportData(sql_query,&request_prop,prog_index,XFALSE)))
    {
        XDEBUG_ERROR_0(0u, "CreateQueryToImportData() for importing program properties failed ");
    }
    else if (SQLITE_OK != (sqlite_status = sqlite3_exec(
                                GetPcatDBHandle(),
                                (char *)sql_query,
                                (void *)ImportPcatDataCB,
                                &request_prop,
                                (char **)&sqlite_message)))
    {
        XDEBUG_ERROR_4(0u, "sqlite3_exec(db_handle: 0x%08X, '%s') \
                failed with 0x%08X [%s]", GetPcatDBHandle(),sql_query, sqlite_status, sqlite_message);
        sqlite3_free(sqlite_message);
    }
    else
    {
        status = XSTATUS_OK;
    }

    if(NULL != sql_query)
    {
        xcfree(sql_query);
    }
    return status;
}

PRVFUNC XSTATUS AddCatalogItemForPcatProgram(XULONG prog_index,XULONG *prog_id,XUTIL_PCAT_FITLER_TYPE type,XBOOL *is_new_program)
{
    XDEBUG_DEFINE_FUNC(AddCatalogItemForPcatProgram)
    XSTATUS         status = XSTATUS_ERROR;
    XUCHAR          *sql_query;
    int32_t         sqlite_status = SQLITE_ERROR;
    XCHAR           *sqlite_message = NULL;
    XUTIL_PCAT_CONTENT_REQUEST_PROP request_prop = {NULL,0,XUTIL_PCAT_FITLER_TYPE_MAX,NULL};

    request_prop.prog_id = prog_id;
    request_prop.type = type;
    request_prop.is_new_prog = is_new_program;

    if(NULL == (sql_query = xcalloc(sizeof(XUCHAR),PCAT_QUERY_SIZE)))
    {
        XDEBUG_ERROR_0(0u, "xcalloc() for sql query failed ");
        status = XSTATUS_ERROR;
    }
    else if(XSTATUS_OK != (status = CreateQueryToImportData(sql_query,&request_prop,prog_index,XTRUE)))
    {
        XDEBUG_ERROR_0(0u, "CreateQueryToImportData() for adding a catalog item failed ");
    }
    else if (SQLITE_OK != (sqlite_status = sqlite3_exec(
                                GetPcatDBHandle(),
                                (char *)sql_query,
                                (void *)ImportPcatDataAddCatalogItemCB,
                                &request_prop,
                                (char **)&sqlite_message)))
    {
        XDEBUG_ERROR_4(0u, "sqlite3_exec(db_handle: 0x%08X, '%s') \
                failed with 0x%08X [%s]", GetPcatDBHandle(),sql_query, sqlite_status, sqlite_message);
        sqlite3_free(sqlite_message);
    }
    else
    {
        status = XSTATUS_OK;
    }

    if(NULL != sql_query)
    {
        xcfree(sql_query);
    }
    return status;
}

PRVFUNC XSTATUS ImportFusionPlannerData(void)
{
    XDEBUG_DEFINE_FUNC(ImportFusionPlannerData)
    XSTATUS         status = XSTATUS_ERROR;
    XULONG          count,idx1,idx2;
    XULONG          prog_id = 0;
    XBOOL           is_new = XFALSE;

    for(idx1 = 0;idx1<XUTIL_PCAT_FITLER_TYPE_MAX;idx1++)
    {
        count = 0;
        status = GetPcatContentCount(&count,idx1);

        XDEBUG_LOW_REPORT_3(0u, "GetPcatContentCount() for filtertype[%d] returned status = %d,count = %lu",idx1,status,count);

        FUSION_MIGRATION_MIL(("GetPcatContentCount() for filtertype[%d] returned status = %d,count = %lu",idx1,status,count));

        if(XSTATUS_OK == status)
        {
            for(idx2 = 0;idx2<count;idx2++)
            {
                status = AddCatalogItemForPcatProgram(idx2,&prog_id,idx1,&is_new);
                XDEBUG_LOW_REPORT_2(0u, "prog_id = %d,is_new = %d",prog_id,is_new);
                if(XTRUE == is_new)
                {
                    status |= UpdateCatalogItemForPcatProgram(idx2,&prog_id,idx1);
                }
                /* reset for next program */
                prog_id = 0;
                is_new = XFALSE;
            }
        }
    }
    return status;
}

PRVFUNC XSTATUS MarkPlannerMigrationAsCompleted(void)
{
    XDEBUG_DEFINE_FUNC(MarkPlannerMigrationAsCompleted)
    XTVFSSTATUS     fs_stat = XTVFS_ERROR;
    XSTATUS         status = XSTATUS_ERROR;
    xtvfsFile       file_handle = 0xFFFFFFFF;
    XBOOL           should_rename = XFALSE;
    char            *file_name;

    /* If g_migration_done_file_name exists, rename it to g_xsi_conv_done_file_name */
    should_rename = CheckIfFileExists(g_migration_done_file_name);

    if(should_rename == XFALSE)
    {
        if(is_service_list_ready == XTRUE)
        {
            file_name = g_xsi_conv_done_file_name;
        }
        else
        {
            file_name = g_migration_done_file_name;
        }

        fs_stat = XTVFS_Open(file_name, XFS_MODE_CREATE|XFS_MODE_RDWR, 0, &file_handle);

        if((XTVFS_SUCCEED==fs_stat)&&(file_handle!=0xFFFFFFFF))
        {
            XDEBUG_LOW_REPORT_1 (0u, "%s file created successfully",file_name );

            FUSION_MIGRATION_MIL(("%s file created successfully",file_name));

            fs_stat = XTVFS_Close(file_handle);
            status = XSTATUS_OK;
        }
        else
        {
            XDEBUG_ERROR_2 (0u, "failed to create %s stat[%d]",file_name,fs_stat );
        }
    }
    else
    {
        fs_stat = XTVFS_Rename(g_migration_done_file_name,g_xsi_conv_done_file_name);

        XDEBUG_LOW_REPORT_1 (0u, "XTVFS_Rename() returned fs_stat:0X%x",fs_stat );

        if(XTVFS_SUCCEED==fs_stat)
        {
            FUSION_MIGRATION_MIL(("renamed %s to %s successfully",g_migration_done_file_name,g_xsi_conv_done_file_name));

            status = XSTATUS_OK;
        }
    }

    XDEBUG_LOW_REPORT_1 (0u, "status:%d",status );

    return status;
}

PUBFUNC int PragmaIntegrityCheckCB(XBOOL *result,
                         int argc,
                         char** argv,
                         char** azColName)
{
    XDEBUG_DEFINE_FUNC(PragmaIntegrityCheckCB)

    /* if the integrity check is ok, the result is a single column that include the string "ok"
     * If the database is corrupted, the result will be a description of the problem and the name of
     * the index, table where the problem appears
     */
    if ( argv[0] != NULL  )
    {
        if (strcmp(argv[0],"ok") !=0)
        {
            XDEBUG_ERROR_0(0u, "Integrity check failed.. the DB is corrupted ");
            *result = XTRUE ;
        }
    }
    return XSTATUS_OK ;
}


PUBFUNC int GetSingleValueCB(XULONG *value,
                         int argc,
                         char** argv,
                         char** azColName)
{
    XDEBUG_DEFINE_FUNC(PragmaIntegrityCheckCB)

    if ((argc > 0U) && (argv[0]!= NULL) )
    {
        *value = (XULONG)strtol(argv[0],NULL,10);
    }

    XDEBUG_LOW_REPORT_1(0u, "value = %lu", *value);
    return XSTATUS_OK;
}

PRVFUNC XSTATUS SqliteExec(const char * filename,const char *stmt, sqlite3_callback callback, void* arg)
{
    int32_t status = SQLITE_OK;
    sqlite3 * db_temp = NULL;
    char * errmsg = NULL;

    XDEBUG_DEFINE_FUNC(SqliteExec)

    status =sqlite3_open_v2(filename,
                         &db_temp,
                        SQLITE_OPEN_READWRITE,
                        (const char *)g_pcat_db_info.vfx_id);

    if (status == SQLITE_OK)
    {
        status = sqlite3_exec(db_temp,stmt,callback,arg,&errmsg);

        if (errmsg!=NULL)
        {
            sqlite3_free(errmsg);
        }
    }

    if(db_temp != NULL){
        status=sqlite3_close_v2(db_temp);
    }
    return (status==SQLITE_OK)?XSTATUS_OK:XSTATUS_ERROR;
}

PRVFUNC XBOOL IsFusionDbMalformed(XUCHAR *db_name)
{
    XDEBUG_DEFINE_FUNC(IsFusionDbMalformed)

    XBOOL   is_db_malformed = XFALSE, result = XFALSE;
    int32_t sqlite_status = SQLITE_ERROR;
    sqlite3 *db_handle = NULL;

    sqlite_status = sqlite3_open_v2(db_name,
                            (sqlite3 ** )&db_handle,
                            SQLITE_OPEN_READWRITE,
                            (const char *)g_pcat_db_info.vfx_id);

    if(SQLITE_OK == sqlite_status)
    {
        /* Boolean variable-result is enough since if we get at least a single error it should be different from string "ok" */
        sqlite_status = sqlite3_exec(db_handle, "PRAGMA INTEGRITY_CHECK=1",PragmaIntegrityCheckCB,&result,NULL);
    }

    if ((sqlite_status !=SQLITE_OK) || (result == XTRUE))
    {
        is_db_malformed = XTRUE;
    }

    if(db_handle != NULL)
    {
        sqlite3_close_v2(db_handle);
    }

    return is_db_malformed;
}

PRVFUNC XSTATUS HandleFusionDbRecovery(XUCHAR *src_db_name, XUCHAR *dest_db_name)
{
    XDEBUG_DEFINE_FUNC(HandleFusionDbRecovery)

    SAM_STATUS      sam_status = SAM_ERROR;
    XSTATUS         status = XSTATUS_ERROR;
    XBOOL           is_dir = XFALSE;
    int32_t         sqlite_status = SQLITE_ERROR;
    int32_t         src_sqlite_status = SQLITE_ERROR;
    int32_t         dest_sqlite_status = SQLITE_ERROR;
    sqlite3         *src_db_handle = NULL, *dest_db_handle = NULL;
    sqlite3_backup  *bkp = NULL;

    /* 1. (If exists,) delete the corrupted primary DB */
    sam_status = SAM_IsDir(SAM_CLIENT_ID_SQL,
                        (XCHAR *)dest_db_name, &is_dir);

    if (SAM_OK == sam_status)
    {
        sam_status = SAM_Delete(SAM_CLIENT_ID_SQL, (XCHAR *)dest_db_name);
        if (SAM_OK == sam_status)
        {
            status = XSTATUS_OK;
        }
        else
        {
            XDEBUG_ERROR_1(0u, "SAM_Delete() Failed!!!! sam_status[%d]", sam_status);
            status = XSTATUS_ERROR;
        }
    }
    else if (SAM_NOENT == sam_status)
    {
        XDEBUG_LOW_REPORT_0(0u, "SAM_IsDir() returned SAM_NOENT, so no need to delete");
        status = XSTATUS_OK;
    }
    else
    {
        XDEBUG_ERROR_1(0u, "SAM_IsDir() Failed!!!! sam_status[%d]", sam_status);
        status = XSTATUS_ERROR;
    }

    /* 2. Create new primary DB */
    if(status == XSTATUS_OK)
    {
        dest_sqlite_status = sqlite3_open_v2(dest_db_name,
                                    (sqlite3 ** )&dest_db_handle,
                                    SQLITE_OPEN_READWRITE | SQLITE_OPEN_CREATE,
                                    (const char *)g_pcat_db_info.vfx_id);

        status = ApplyPragma(dest_db_handle);
        XDEBUG_LOW_REPORT_3(0u, "ApplyPragma() for %s(hdl:0x%x) returned status:%d",dest_db_name,dest_db_handle,status);

        src_sqlite_status = sqlite3_open_v2(src_db_name,
                                    (sqlite3 ** )&src_db_handle,
                                    SQLITE_OPEN_READONLY,
                                    (const char *)g_pcat_db_info.vfx_id);
        XDEBUG_LOW_REPORT_4(0u, "src_db_handle[0x%x] src_sqlite_status[%d] dest_db_handle[0x%x] dest_sqlite_status[%d]",
            src_db_handle,src_sqlite_status,dest_db_handle,dest_sqlite_status);

        /* 3. Copy backup DB to primary DB */
        if((dest_sqlite_status == SQLITE_OK) && (src_sqlite_status == SQLITE_OK))
        {
            bkp = sqlite3_backup_init(dest_db_handle, "main", src_db_handle, "main");

            if (NULL != bkp)
            {
                (void) sqlite3_backup_step(bkp, -1);
                (void) sqlite3_backup_finish(bkp);
            }

            dest_sqlite_status = sqlite3_errcode(dest_db_handle);
            XDEBUG_LOW_REPORT_3(0u, "dest_db_handle[0x%x] sqlite_status[0x%x] %s",
                dest_db_handle, dest_sqlite_status,sqlite3_errmsg(dest_db_handle));

            src_sqlite_status = sqlite3_errcode(src_db_handle);
            XDEBUG_LOW_REPORT_3(0u, "src_db_handle[0x%x] sqlite_status[0x%x] %s",
                src_db_handle, src_sqlite_status,sqlite3_errmsg(src_db_handle));

            if (dest_sqlite_status || src_sqlite_status)
            {
                status = XSTATUS_ERROR;
            }
        }
        else
        {
            XDEBUG_ERROR_2(0u, "sqlite open Failed!!!! src_sqlite_status[%d] dest_sqlite_status[%d]",
                src_sqlite_status,dest_sqlite_status);
            status = XSTATUS_ERROR;
        }
    }

    XDEBUG_LOW_REPORT_1(0u, "EXIT: status[%d]", status);
    return status;
}

PRVFUNC XSTATUS CheckFusionDbIntegrityAndHandleRecovery(XUCHAR *db_name)
{
    XDEBUG_DEFINE_FUNC(CheckFusionDbIntegrityAndHandleRecovery)

    SAM_STATUS      sam_status = SAM_ERROR;
    XSTATUS         status = XSTATUS_ERROR;
    XLONG           file_handle = SAM_INVALID_FILE_HANDLE,bck_file_handle = SAM_INVALID_FILE_HANDLE;
    XUCHAR          bck_db_name[FUSION_DB_FILE_NAME_LENGTH] = {};
    int             i = 0,db_name_len = 0;
    XBOOL           is_backup_ended_correctly = XFALSE, is_malformed_db = XTRUE, is_recovery_needed = XFALSE;
    XULONG          num_of_schemas = 0;
    XI64            file_size;

    do
    {
        if(NULL == db_name)
        {
            XDEBUG_ERROR_0(0u, "Invalid db_name");
            break;
        }

        /* Form backup DB name */
        db_name_len = strlen(db_name);
        memset(bck_db_name,'\0',FUSION_DB_FILE_NAME_LENGTH);

        for (i=0;i<(db_name_len-3);i++)
        {
            bck_db_name[i]=db_name[i];
        }
        i++;
        strcat(bck_db_name,"B.DB");

        /*
         *1. Check if backup DB exists. If exists, check if backup is done correctly.
         *   If it doesnt exist, just return XSTATUS_OK
         */
        sam_status = SAM_Open(SAM_CLIENT_ID_SQL,bck_db_name, XFS_MODE_RDWR, &file_size, &bck_file_handle);

        if((SAM_OK==sam_status)&&(bck_file_handle!=SAM_INVALID_FILE_HANDLE))
        {
            status = SqliteExec(bck_db_name, "SELECT BACKUP_FINISHED FROM BACKUP_PROCESS_STATE",GetSingleValueCB,&is_backup_ended_correctly) ;

            if(status == XSTATUS_OK)
            {
                status = SqliteExec(bck_db_name, "SELECT COUNT(*) FROM SQLITE_MASTER",GetSingleValueCB,&num_of_schemas) ;
                if(status == XSTATUS_OK)
                {
                    if (num_of_schemas <= 4 ) /* since the recovery creates 2 tables +sqlte_master tables it shoudl be at least 4 tables*/
                    {
                        is_backup_ended_correctly = XFALSE; /* It means that backup file has not been backuped correctly, is empty */
                    }
                    num_of_schemas = 0; /* reset */
                }
            }

            if((status == XSTATUS_OK) && (is_backup_ended_correctly == XTRUE))
            {
                /*
                 * 2. Check if primary DB exists. If exists, check if the DB is proper. If not, mark is_recovery_needed as XTRUE.
                 *    If the DB doesnt exist, just mark is_recovery_needed as XTRUE so that recovery will take place.
                 */
                sam_status = SAM_Open(SAM_CLIENT_ID_SQL,db_name, XFS_MODE_RDWR, &file_size, &file_handle);

                if((SAM_OK==sam_status)&&(file_handle!=SAM_INVALID_FILE_HANDLE))
                {
                    is_malformed_db = IsFusionDbMalformed(db_name);

                    if(is_malformed_db == XTRUE)
                    {
                        is_recovery_needed = XTRUE;
                    }
                    else
                    {
                        status = SqliteExec(bck_db_name, "SELECT COUNT(*) FROM SQLITE_MASTER",GetSingleValueCB,&num_of_schemas) ;

                        if((status != XSTATUS_OK) || (num_of_schemas <= 4 )) /* since the recovery creates 2 tables +sqlte_master tables it shoudl be at least 4 tables*/
                        {
                            is_recovery_needed = XTRUE;
                        }
                    }

                    if(file_handle!=SAM_INVALID_FILE_HANDLE)
                    {
                        sam_status = SAM_Close(SAM_CLIENT_ID_SQL,file_handle);
                    }
                }
                else if(SAM_NOENT==sam_status)
                {
                    is_recovery_needed = XTRUE;
                }

                /*
                 * 3. If recovery is needed, check if backup db is not malformed.
                 */
                if(is_recovery_needed == XTRUE)
                {
                    is_malformed_db = XFALSE; /* reset */
                    is_malformed_db = IsFusionDbMalformed(bck_db_name);

                    if ( is_malformed_db == XTRUE) /* if the backup file is malformed !!! WE DON'T WANT to recover */
                    {
                        is_recovery_needed = XFALSE;
                        XDEBUG_ERROR_0(0u, "Both primary and backup DBs are malformed");
                        status = XSTATUS_OK;
                    }
                }

                /*
                 * 4. If backup DB is not malformed, copy backup DB to primary DB.
                 */
                if(is_recovery_needed == XTRUE)
                {
                    status = HandleFusionDbRecovery(bck_db_name,db_name);
                }
            }

            if(bck_file_handle!=SAM_INVALID_FILE_HANDLE)
            {
                sam_status = SAM_Close(SAM_CLIENT_ID_SQL,bck_file_handle);
            }
        }
        else if(SAM_NOENT==sam_status)
        {
            status = XSTATUS_OK; /* Backup DB doesnot exist. Return OK */
        }

    }while(0);

    return status;
}

PUBFUNC XSTATUS XUTIL_HandleFusionPlannerDBMigration(void)
{
    XDEBUG_DEFINE_FUNC(XUTIL_HandleFusionPlannerDBMigration)
    XSTATUS     status = XSTATUS_ERROR;
    SAM_STATUS  sam_status = SAM_ERROR;
    XLONG       file_handle = SAM_INVALID_FILE_HANDLE;
    XI64        file_size;
    FUSION_MIGRATION_MIL(("ENTRY"));

    status = CheckFusionDbIntegrityAndHandleRecovery(g_pcat_db_info.file_name);
    XDEBUG_LOW_REPORT_1(0u,"CheckFusionDbIntegrityAndHandleRecovery for PCAT.DB returned stat = %d\n", status);

    status = CheckFusionDbIntegrityAndHandleRecovery("MFS.DB");
    XDEBUG_LOW_REPORT_1(0u,"CheckFusionDbIntegrityAndHandleRecovery for MFS.DB returned stat = %d\n", status);

    if(!SYSTEM_STATUS_IS_OK(DBS_DB_IsServiceListAvailable(&is_service_list_ready)))
    {
        XDEBUG_ERROR_0(0u, "DBS_DB_IsServiceListAvailable() failed! ");
    }

    FUSION_MIGRATION_MIL(("is_service_list_ready = %d\n", is_service_list_ready));

    XDEBUG_LOW_REPORT_1(0u,"is_service_list_ready = %d\n", is_service_list_ready);

    /*
     * Check if the PCAT.DB is present. If present, import the data and mark migration as completed.
     * Else, just mark migration as completed.
     */
    sam_status = SAM_Open(SAM_CLIENT_ID_SQL,g_pcat_db_info.file_name, XFS_MODE_RDWR, &file_size, &file_handle);

    if((SAM_OK==sam_status)&&(file_handle!=SAM_INVALID_FILE_HANDLE))
    {
        status = XCATALOG_Open(&f_general_cat_handle,(XUCHAR *)FUSION_MIGRATION_CATALOG_GENERAL_NAME);

        XDEBUG_LOW_REPORT_2(0u,"XCATALOG_Open() returned stat = %d, handle = 0x%x\n", status,f_general_cat_handle);
        if(status == XSTATUS_OK)
        {
            status = XCATALOG_FilterSortType(f_general_cat_handle,E_XFILTER_JOPA_NONE,E_XSORT_TIME);
        }

        if(XSTATUS_OK != (status = OpenFusionDBAndApplyPragma((const char *)g_pcat_db_info.file_name,
                                                &(g_pcat_db_info.db_handle),
                                                (SQLITE_OPEN_READWRITE),
                                                (const char *)g_pcat_db_info.vfx_id)))
        {
            XDEBUG_ERROR_0(0u, "OpenFusionDBAndApplyPragma() failed ");
        }
        else if(XSTATUS_OK != (status = RestoreLastAssignedProgID()))
        {
            XDEBUG_ERROR_0(0u, "RestoreLastAssignedProgID() failed ");
        }
        else if(XSTATUS_OK != (status = ImportFusionPlannerData()))
        {
            XDEBUG_ERROR_0(0u, "ImportFusionPlannerData() failed ");
        }
        else if(XSTATUS_OK != (status = MarkPlannerMigrationAsCompleted()))
        {
            XDEBUG_ERROR_0(0u, "MarkPlannerMigrationAsCompleted() failed ");
        }
        else
        {
            sqlite3_close_v2(GetPcatDBHandle());
        }

        if(XCATHANDLE_ILLEGAL != f_general_cat_handle)
        {
            status = XCATALOG_Close(f_general_cat_handle);
            XDEBUG_LOW_REPORT_1 (0u, "XCATALOG_Close() returned status=%d",status );
        }
    }
    else if(SAM_NOENT==sam_status)
    {
        status = MarkPlannerMigrationAsCompleted();
    }

    if(file_handle!=SAM_INVALID_FILE_HANDLE)
    {
        sam_status = SAM_Close(SAM_CLIENT_ID_SQL,file_handle);
    }

    FUSION_MIGRATION_MIL(("EXIT"));

    return status;
}

PUBFUNC void XUTIL_CheckIfPlannerMigrationIsDone(XBOOL *pIsPlannerMigrationDone)
{
    XDEBUG_DEFINE_FUNC(XUTIL_CheckIfPlannerMigrationIsDone)

    *pIsPlannerMigrationDone = CheckIfFileExists(g_xsi_conv_done_file_name);
    XDEBUG_LOW_REPORT_2 (0u, "pIsJopaMigrationDone %d,file_name: %s",*pIsPlannerMigrationDone,g_xsi_conv_done_file_name );

    if(*pIsPlannerMigrationDone == XFALSE)
    {
        *pIsPlannerMigrationDone = CheckIfFileExists(g_migration_done_file_name);
        XDEBUG_LOW_REPORT_2 (0u, "pIsJopaMigrationDone %d,file_name: %s",*pIsPlannerMigrationDone,g_migration_done_file_name );
    }

    XDEBUG_LOW_REPORT_1 (0u, "pIsJopaMigrationDone %d",*pIsPlannerMigrationDone );

    FUSION_MIGRATION_MIL(("pIsJopaMigrationDone %d",*pIsPlannerMigrationDone));
}

PRVFUNC XBOOL CheckIfFileExists(char *file_name)
{
    XDEBUG_DEFINE_FUNC(CheckIfFileExists)
    XTVFSSTATUS     fs_stat = XTVFS_ERROR;
    xtvfsFile       file_handle = 0xFFFFFFFF;
    XBOOL           is_file_exist = XFALSE;

    fs_stat = XTVFS_Open(file_name, XFS_MODE_RD_ONLY, 0, &file_handle);

    if((XTVFS_SUCCEED==fs_stat)&&(file_handle!=0xFFFFFFFF))
    {
        XDEBUG_LOW_REPORT_1 (0u, "%s file opened successfully",file_name );
        is_file_exist = XTRUE;

        fs_stat = XTVFS_Close(file_handle);
    }
    FUSION_MIGRATION_MIL(("does %s exist: %d",file_name,is_file_exist));

    return is_file_exist;
}

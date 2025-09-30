/*****************************************************************************
*  Copyright (c) 2009  : NDS
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS . without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        : Core 4.5
*  Task/Module Name    : Compact Database
*  File Name           : cdbctrl_emd.c
*  Author              : Karthick R
*  Creation Date       :
*
*  Description         : Interface to compact data base
*
******************************************************************************/
/*lint -e607 -e641 -e309*/

/* ANSI includes */
#include <string.h>
#include <stdio.h>

/* General includes */
#include "ucos.h"
#include "type.h"
#include "xtvtypes.h"
#include "device.h"
#include "system_common.h"


/* API includes */
#include "apitype.h"
#include "apisienq.h"
#include "apidbm.h"
#include "apievent.h"
#include "apicdb.h"
#include "apixdbg.h"
#ifdef EITSC_FLASH_STORAGE
#include "api_ffs.h"
#endif /* EITSC_FLASH_STORAGE */
#include "apisvm.h"
#include "apirtc.h"


/* Intermodule includes */
#include "coretask.h"
#include "coredbg.h"
#include "cmi_cmm.h"
#include "database.h"
#include "ca_core.h"
#include "mhcmwif.h"
#include "dbmevent.h"
#include "eitscan.h"
#include "eitsc.h"
#include "crcommon.h"
#include "dbengine_api.h"
#include "sqlite3.h"
#include "mem_obj.h"
#include "rtc.h"
#include "sienq.h"
#include "si_nq.h"
#include "oob.h"
#ifdef IP_CMDC_SI_CLIENT
#include "cal_sienq.h"
#include "cal_event.h"
#endif
#include "cdb.h"
#include "bfs.h"
#include "cdbevent.h"

#include "tv_core.h"
#include "sienq.h"
#include "si_nq.h"
#include "rtc.h"
#include "cdbconfig.h"
#include "dbconfig.h"
#include "cdbcomn.h"

/* CMCF Includes */
#include "system_common.h"
#include "systemconfig_common.h"
#include "systemconfig.h"
#include "systemutil_thread.h"
#include "semaphore.h"

#include "azsearch.h"
#include "advsearc.h"
#include "proggrid.h"
#include "event_db.h"

#include "dp_common.h"
#include "dp_api.h"
#include "dp_internal.h"
#include "db_client_api.h"
#include "event_internal.h"
#include "event_api.h"
#include "service_db_cfg.h"
#include "service_cfg.h"
#include "service_internal.h"
#include "service_db.h"
#include "db_util.h"
#include "dpa_native.h"
#include "dvbeim_api.h"

#ifdef FEATURE_PPVR_SUPPORT
#define SEARCH_QUERY_EVENT_NUM              (20)
#define ONE_DAY_INTERVAL_IN_SECS            (24 * 60 * 60)    /*1 day*/
#define SECONDS_IN_MINUTE                   (60)
#define IMMEDIATE_SEARCH_SLICE_WINDOW       (6 * 60 * 60) /* 6 Hours */
#endif /*FEATURE_PPVR_SUPPORT*/
/*lint +e607 +e309*/
#ifndef CDB_UBYTES_TO_USHORT
#define CDB_UBYTES_TO_USHORT(_BYTE_0_,_BYTE_1_)                       (USHORT)((((USHORT)(_BYTE_0_)) << 8) | ((USHORT)(_BYTE_1_)))
#define CDB_UBYTES_TO_ULONG(_BYTE_0_, _BYTE_1_, _BYTE_2_, _BYTE_3_)   (((_BYTE_0_) << 24) | ((_BYTE_1_) << 16) | ((_BYTE_2_) << 8) | (_BYTE_3_))
#endif

#define CDB_USHORT_TO_UBYTES(_SHORT_VAR_,_BYTE_PTR_,_INDEX_)                            \
                                do{                                                     \
                                    _BYTE_PTR_[_INDEX_] = (_SHORT_VAR_ & 0xFF00)>>8;    \
                                    _BYTE_PTR_[++_INDEX_] = (_SHORT_VAR_ & 0xFF);         \
                                }while(0)

/* From eit sc days to actual number of days */
#define CDB_EIT_SCH_DAYS_TO_ACTUAL_DAYS(__DAYS__)   (((UBYTE)__DAYS__) << 2)   /* multiple by four */
#define CDB_EIT_SCH_DAYS_TO_END_DAY(__DAYS__)       ((((UBYTE)(__DAYS__)) << 2) + 3)   /* multiple by four + 3 */

/*Hash key is calculated on service ID; If servID is 0xABCD, hash value is A^B^C^D*/
#define HASH_VALUE(sid)                 (((sid & 0xF000) >> 12) \
                                        ^ ((sid & 0x0F00) >> 8) \
                                        ^ ((sid & 0x00F0) >> 4) \
                                        ^ (sid & 0x000F))

#define CAL_IP_EIT_SCHEDULE                 (0xFF)

#ifdef NO_DURATION_ROUNDING
#define DIS_RATING_MASK                     (0x000000FF)
#define DIS_DURATION_OFFSET                 (1)
#define DIS_DURATION_MASK                   (0xFFFFFF00)
#define DIS_DURATION_SHIFT                  (8)
#else
#define DIS_RATING_MASK                     (0x000F)
#define DIS_DURATION_OFFSET                 (30)
#define DIS_DURATION_MASK                   (0xFFF0)
#define DIS_DURATION_SHIFT                  (4)
#endif

/* Memory recovery cycle levels */
typedef enum tagCdbMemCycle
{
    CDB_MEM_CYCLE_RUN_VACUUM,       /* try vacuum the db */
    CDB_MEM_CYCLE_DROP_SYNOPSIS,    /* try dropping synopsis */
    CDB_MEM_CYCLE_DROP_DB,          /* drop complete day of events */
    CDB_MEM_CYCLE_RESTART_CDB       /* try restarting DB */

}CDB_MEM_CYCLE;


/* CDB Control information */
typedef struct tagCdbControl
{
    ULONG               largest_db_size;            /* size in bytes of the largest db */
    CDB_SCHEMA_CLASS*   schema_methods;              /*Schema functions class*/
    CDB_SCHEMA_TYPE     schema_type;                /* eit storage schema */
    CDB_MEM_CYCLE       next_mem_gain_method;       /* memory gaining method on next trail */
    UBYTE               day_indx_with_ei;               /* days of ei currently stored in cdb based on memory availability. Day starts from 0 */
    UBYTE               day_indx_with_synop;            /* days of synopsis stored in cdb based on memory availability. Day starts from 0 */
    UBYTE               days_of_ei_to_store;        /* Application configured no of days of ei to store in cdb. Day Starts from 1 */
    BOOLEAN             is_synop_dropped;           /* is cdb dropped synopsis of any day */
    BOOLEAN             is_db_dropped;              /* is cdb dropped any day of ei */
    BOOLEAN             access_allowed;             /* is accessed to cdb allowed */

}CDB_CONTROL;


typedef enum tagCdbSearchSessionStatus
{
    CDB_SEARCH_SESSION_INACTIVE,    /* Search sesion is not used */
    CDB_SEARCH_SESSION_ACTIVE       /* Search sesion is active */

}CDB_SEARCH_SESSION_STATUS;


/* search session for any type of schema*/
typedef struct tagCdbSearchSession
{
    void*                                           result_buffer;                                 /*Buffer containing the search results*/
    CDB_SEARCH_SESSION_STATUS   session_status;     /* session status */
    CDB_SCHEMA_TYPE         schema;                 /* schema type of the current search */
    char                    query[CDB_QUERY_MAX_LENGTH];  /* current search query */
    USHORT                  max_search_results;     /* maximum allowed results in single search */
    USHORT                  current_row;            /* current row browsed by application */
    USHORT                  num_of_results;         /* no of results available for the current search */

}CDB_SEARCH_SESSION;


static CDB_SEARCH_SESSION f_cdb_search[NUM_OF_SEARCH_SESSIONS];


typedef struct tagCdbServiceHashTable
{
    USHORT head;
    USHORT tail;
}CDB_SERVICE_HASH_TABLE;

/*Function Declarations START*/
STATUS CDB_CC_Init_SearchBuffer(CDB_SCHEMA_TYPE schema_type, USHORT max_search_results);
void CDB_CC_FreeSearchBuffer(void);

/*Function Declarations END*/


#ifdef STORE_EITSC_ONLY_IN_CDB

typedef struct tagCdbServiceEventsStatus
{
    /* service reference for which event update has arrived */
    SERVICE_REF             serv_ref;

    /*For this service, the EIT data loading stage for each subtable*/
    ULONG      st_load_stg[CDB_MAX_EIT_SUBTABLES];

    /*For easy access of service, the next service that belongs to this hash table entry*/
    USHORT              next_link;

    /*The storage bit which should is currently used for storing the primary data for each subtable*/
    UBYTE               valid_bit[CDB_MAX_EIT_SUBTABLES];

}CDB_SERVICE_EVENTS_STATUS;


#else

/* event status for advanced and az search schemas */
typedef struct tagCdbServiceEventsStatus
{
    SERVICE_REF serv_ref;               /* service reference for which event update has arrived */
    USHORT      max_subtables_required; /* Maximum no of eit subtables needed for the service */
    USHORT      acquried_subtable_count;/* no of subtables acquired by database manager */
    USHORT                 next_link;                           /* For easy access of service, the next service that
                                                                                belongs to this hash table entry*/
    BOOLEAN     new_version_in_cmm;     /* new version of ei available in CMM */

}CDB_SERVICE_EVENTS_STATUS;

extern STATUS DVBSI_SchEventServiceGroup(SERVICE_REF * service_reference, UBYTE present_following, UBYTE max_size, GENRE_SCH_GRID_EVENT * grid_event, UBYTE * num_events, BOOLEAN use_on_demand_requests);

#endif


 #ifdef ENABLE_CDB_DIAG

/* Diagnostic Information */
typedef struct tagCdbEiDiag
{
    ULONG       last_updated;
    ULONG       last_deleted;
    ULONG       num_events;
    ULONG       start_date;
}CDB_EI_DIAG;


typedef struct tagCdbDiag
{
    ULONG   mem_recovery_tried;     /* no of memory recovery trails */
    ULONG   vacuums_tried;
    ULONG   vacuums_failed;
    ULONG   events_added_by_serv[CDB_MAX_NUM_SERVICES];
    ULONG   events_added_by_day[CDB_EI_MAX_NUMBER_OF_DAYS];
    CDB_EI_DIAG     serv_ei_diag[CDB_MAX_NUM_SERVICES][(CDB_EI_MAX_NUMBER_OF_DAYS + 3) >> 2];

}CDB_DIAG;

static CDB_DIAG f_cdb_diag = { 0 };

#endif /* ENABLE_CDB_DIAG */


#ifdef EITSC_FLASH_STORAGE


/* loading services from flash */
#define CDB_SERVICE_IN_FLASH                        (0x01)                  /* Service found in flash */
#define CDB_SERVICE_IN_BAT                            (0x02)                  /* Service found in BAT */
#define CDB_SERVICE_READY_TO_DISCARD        (0x04)
#define CDB_SERVICE_PRESENT_IN_FLASH        (0xFFFE)

/* Max Number of consolidated services */
#define CDB_MAX_CONSOLIDATED_SERVICES        (2*CDB_MAX_NUM_SERVICES)

typedef struct tagCdbConsolidatedService
{
    SERVICE_REF     serv_ref;                       /* service reference */
    UBYTE           presence;                       /* mask to hold the service availablity */

}CDB_CONSOLIDATED_SERVICE;

typedef struct tagCdbFlashControl
{
    ULONG                       used_flash_size;            /* flash occupied by cdb currently */
    USHORT                      num_of_cons_serv;           /* no of consolidated services */
    USHORT                      num_serv_in_flash;          /* no of services stored in flash */
    /* consolidated service list */
    CDB_CONSOLIDATED_SERVICE    consolidated_serv_list[CDB_MAX_CONSOLIDATED_SERVICES];
    BOOLEAN                     loaded_from_flash;          /* is ei loaded from flash */

}CDB_FLASH_CONTROL;

typedef struct _flash_eit_header
{
    NDS_TIME    nds_time;                                   /* time in nds format. */
    USHORT      num_of_services;                            /* no of services stored. */
    ULONG       ser_ref_checksum;                           /* check sum for the service references stored. */
     /* check sum for each day db */
    ULONG         eit_checksum[CDB_MAX_DAYS_OF_EIT_STORAGE];
    ULONG       flash_eit_db_language;                      /* langauge code of event info stored */
    USHORT      flash_eit_db_version;                       /* db version stored in flash */
    UBYTE       reserved[22];                               /* reserved for future use */

}FLASH_EIT_HEADER;

static CDB_FLASH_CONTROL            f_cdb_flash_ctrl;

static void CDB_FC_Init(void);
static void CDB_FC_InitLoadStagenPrimDataBitForServices(UBYTE num_of_days_loaded);
static STATUS CDB_FC_EitscStoreLoad(EITSC_OPERATION op);
static STATUS CDBGetEitscFlashStatus(EITSC_FLASH_COMMAND  *flash_return);
static STATUS CDBPostScheduleMessage(void);
static  STATUS CDB_FC_ConsolidateServiceList(SERVICE_REF *start_p, SERVICE_REF *end_p, TABLE_TYPE table_type);
static STATUS CDB_FC_GetServiceListFromFlash(void);
static STATUS CDB_FC_ReadFlashEITHeader(FLASH_EIT_HEADER *eit_header);
static STATUS CDB_FC_LoadEitFromFlash(CDB_LOAD_EITSC_TRIGGER triggered_by);
static STATUS CDB_FC_StoreEitInFlash(void);
static STATUS CDB_FC_StoreServiceListHeaderInFlash(void);
#ifdef IP_CMDC_SI_CLIENT
static void FormatContentDataForCAL(CAL_EVENT_INFO *p_service_events_info,UBYTE * content,CAL_SERVICE_DELIVERY_TYPE delivery_type);
#endif
extern EITSC_FLASH_ACCESS EitScGetFlashState(void);
extern FFS_ERROR COREFFS_Open(const UBYTE *filename,OPEN_MODE open_mode, const ULONG file_size,
                       const BOOLEAN create,  ULONG *file_id, const ULONG open_flag);
extern FFS_ERROR COREFFS_Close(const ULONG file_id);
extern FFS_ERROR COREFFS_Write(const ULONG file_id, const ULONG offset, const UBYTE *data,
                        const ULONG length,const ULONG write_flag);
extern FFS_ERROR COREFFS_Read(const ULONG file_id, const ULONG offset, UBYTE *data,  ULONG * length);
extern FFS_ERROR COREFFS_Delete(const UBYTE *filename);

#endif /* EITSC_FLASH_STORAGE */

static ULONG CDB_GetLargestDBSize(USHORT num_of_dbs);
extern STATUS PostScheduleMessage(const SERVICE_REF *service_ref, TABLE_TYPE table);

static CDB_SERVICE_EVENTS_STATUS    f_cdb_service_list[CDB_MAX_NUM_SERVICES];
static USHORT                       f_cdb_total_no_of_serv = 0;

static CDB_CONTROL  f_cdb_ctrl =
{
    0,  /* Largest DB Size */
    NULL,   /*CDB schema methods*/
    CDB_AZ_SCHEMA,              /* cdb schema */
    CDB_MEM_CYCLE_RUN_VACUUM,    /* level of memory cycle to start recover memory */
    0,  /* Number of days with event information */
    0,  /* Number of days with synopsis */
    0,  /* number of days of event information to be stored. */
    FALSE,  /* is event synopsis dropped */
    FALSE,  /* is any day db dropped */
    TRUE    /* data insertion into tables allowed or not */
};

/*******************************************************************************
 *
 *  Function Name : CDBSetDBAccessState
 *  Description   : to set the db access state by other tasks than cdb task
 *
 *  Parameters    : access_allowed
 *
 *
 *  Changes       :
 *  Returns       : void
 *
 ******************************************************************************/
static void CDBSetDBAccessState(BOOLEAN access_allowed)
{
    DBE_AcquireDBAccess(DBC_DB_ACCESS_TYPE_WRITE);

    f_cdb_ctrl.access_allowed    = access_allowed;

    DBE_ReleaseDBAccess(DBC_DB_ACCESS_TYPE_WRITE);
}

/*******************************************************************************
 *
 *  Function Name : CDBSetNextMemCycleLevel
 *  Description   : to set the next memory recovery cycle level on the next trial
 *
 *  Parameters    : mem_gain_method
 *
 *
 *  Changes       :
 *  Returns       : void
 *
 ******************************************************************************/
static void CDBSetNextMemCycleLevel(CDB_MEM_CYCLE  mem_gain_method)
{
    f_cdb_ctrl.next_mem_gain_method = mem_gain_method;
}

#ifdef ENABLE_EMD_SUPPORT
UBYTE CDBGetDaysOfEitToStore(void)
{
    return f_cdb_ctrl.days_of_ei_to_store;
}
#endif

#ifdef STORE_EITSC_ONLY_IN_CDB
/*******************************************************************************
 *
 *  Function Name : CDBRecoverMemory
 *  Description   : memory recovery process
 *
 *  Parameters    : none
 *  Changes       : none
 *  Returns       : none
 *
 ******************************************************************************/
static void CDBRecoverMemory (void)
{
    ULONG           free_mem= 0, prev_free_mem = 0, overhead_mem;
    STATUS          status = NOT_OK;
    BOOLEAN         memory_recovered = FALSE;

    /* Before recovering get the current file system memory stats */
    f_cdb_ctrl.schema_methods->CDB_GetMemoryStatus(&prev_free_mem,&overhead_mem,f_cdb_ctrl.day_indx_with_ei);

    CDB_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "CDBRecoverMemory", "Try Memory Recovery (mem left out %u, largest %u)", prev_free_mem,f_cdb_ctrl.largest_db_size));

    while (memory_recovered == FALSE)
    {
#ifdef ENABLE_CDB_DIAG
        CDB_BFSStats("Before Recovery");
        ++f_cdb_diag.mem_recovery_tried;
#endif /* ENABLE_CDB_DIAG */

        switch (f_cdb_ctrl.next_mem_gain_method)
        {
            case CDB_MEM_CYCLE_RUN_VACUUM:
                CDB_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "CDBRecoverMemory", "Vacuum [schema %u] Process Started", f_cdb_ctrl.schema_type));

                /* Try running Vacuum in all the databases. This will recovery memory as much as possible. */
                f_cdb_ctrl.schema_methods->CDB_DoVacuum(f_cdb_total_no_of_serv);

                CDB_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "CDBRecoverMemory", "Vacuum [schema %u] Process End", f_cdb_ctrl.schema_type));

                /* Once vacuum is memory_recovered. until any update on dbs', running vacuum again will not recover memory. so move the mem cycle to drop synopsis. */
                CDBSetNextMemCycleLevel(CDB_MEM_CYCLE_DROP_SYNOPSIS);
                break;


            case CDB_MEM_CYCLE_DROP_SYNOPSIS:
                /*Drop synopsis day by day except the current day.
                * Synopsis of a give day is dropped once, there after sysnopsis wont be stored for that day.*/
                if (f_cdb_ctrl.day_indx_with_synop > 0)
                {
                    /* Check performed to be sure that drop synopsis recovery method is supported by current schema*/
                    if(f_cdb_ctrl.schema_methods->CDBDropSynopsis != NULL)
                    {
                        CDB_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "CDBRecoverMemory", "Drop Synopsis [schema %u] for day index %u", f_cdb_ctrl.schema_type, f_cdb_ctrl.day_indx_with_synop));
                        status = f_cdb_ctrl.schema_methods->CDBDropSynopsis(f_cdb_total_no_of_serv, f_cdb_ctrl.day_indx_with_synop);
                        if(status == OK)
                        {
                            f_cdb_ctrl.is_synop_dropped = TRUE;
                            --f_cdb_ctrl.day_indx_with_synop;
                        }
                    }
                }
                else
                {
                    CDBSetNextMemCycleLevel(CDB_MEM_CYCLE_DROP_DB);
                }

                if (status == NOT_OK)
                {
                    /* All day synopsis are dropped/nothing to drop. So on next trail drop tables. */
                    CDBSetNextMemCycleLevel(CDB_MEM_CYCLE_DROP_DB);
                }
                break;


            case CDB_MEM_CYCLE_DROP_DB:
                /*Drop synopsis day by day except the current day.*/
                /*Once events of a day is dropped events wont be stored for that day.*/
                f_cdb_ctrl.is_db_dropped = TRUE;

                if (f_cdb_ctrl.day_indx_with_ei > 0U)
                {
                    /* Check performed to be sure that drop database recovery method is supported by current schema*/
                    if(f_cdb_ctrl.schema_methods->CDBDropDay != NULL)
                    {
                        CDB_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "CDBRecoverMemory", "Drop database [schema %u] for day index %u", f_cdb_ctrl.schema_type, f_cdb_ctrl.day_indx_with_ei));
                        status = f_cdb_ctrl.schema_methods->CDBDropDay(f_cdb_ctrl.day_indx_with_ei);
                    }
                }
                else
                {
                    /* assign status as NOT OK incase we dont have any db's to be deleted. Otherwise
                       it will be in loop(hang) */
                    status = NOT_OK;
                }

                if (status == NOT_OK)
                {
                    /* Nothing to drop try to restart the database. on next trail restart the DB. */
                    CDBSetNextMemCycleLevel(CDB_MEM_CYCLE_RESTART_CDB);
                }
                else
                {
                    if(0 != (f_cdb_ctrl.day_indx_with_ei))/*This check is for roll over*/
                    {
                        --(f_cdb_ctrl.day_indx_with_ei);
                    }
                }
                break;

            case CDB_MEM_CYCLE_RESTART_CDB:
                /* worst case. Should not come here. */
                CDB_ERR((CORE_SEVERITY_NONE, INS_FILE_LINE, "CDBRecoverMemory", "FATAL!!! This case should not come!"));
                memory_recovered = TRUE;
                break;


            default:
                CDB_ERR((CORE_SEVERITY_NONE, INS_FILE_LINE, "CDBRecoverMemory", "FATAL!!! should not come here!"));
                memory_recovered = TRUE;
                break;
        }

        f_cdb_ctrl.largest_db_size  = CDB_GetLargestDBSize(f_cdb_ctrl.days_of_ei_to_store);

#ifdef ENABLE_CDB_DIAG
        CDB_BFSStats("On one Recovery");
#endif /* ENABLE_CDB_DIAG */

        if (memory_recovered == FALSE)
        {
            /* After Recovery check the memory stats */
            f_cdb_ctrl.schema_methods->CDB_GetMemoryStatus(&free_mem,&overhead_mem,f_cdb_ctrl.day_indx_with_ei);

            CDB_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "CDBRecoverMemory", "After One Cycle Free Mem (prev %u, curr %u)", prev_free_mem, free_mem));

            /* Got enough memory in the file system to allow */
            if ((prev_free_mem < free_mem)
            && ((free_mem - prev_free_mem) >= CDB_MINIMUM_MEMORY_TO_BE_RECOVERED))
            {
                memory_recovered = TRUE;

                status = DBE_OpenEventDBs(TRUE,FALSE,FALSE,f_cdb_ctrl.is_db_dropped,
                                          f_cdb_ctrl.days_of_ei_to_store);

                f_cdb_ctrl.is_db_dropped = FALSE;
                f_cdb_ctrl.is_synop_dropped = FALSE;
            }
        }
    }
}

/*******************************************************************************
 *
 *  Function Name : ActionCDBEitScAcquisitionStopped
 *  Description   : event handler to handle acquisition stopped from DBMAN
 *
 *  Parameters    : payload
 *
 *
 *
 *  Changes       :
 *  Returns       : STATUS
 *
 ******************************************************************************/
void ActionCDBEitScAcquisitionStopped(void *payload)
{
    STATUS      status = OK;
    CDB_PL_EITSC_AQUISITION_STOPPED *pl = (CDB_PL_EITSC_AQUISITION_STOPPED *)payload;
    DBM_PL_EITSC_START_ACQUIRE      eitsc_start_payload;

    eitsc_start_payload.restart_acquisition = FALSE;

    switch (pl->halt_on)
    {
        case CDB_HALT_ON_MEM_RECOVERY:

            CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,
            "ActionCDBEitScAcquisitionStopped",
            " Triggering Vacuum "));

            CDBRecoverMemory();
            CDBSetDBAccessState(TRUE);

            break;

#ifdef EITSC_FLASH_STORAGE
        case CDB_HALT_ON_FLASH_OPERATION:

            (void)CDB_FC_EitscStoreLoad(pl->eitsc_oper);
            if (pl->eitsc_oper == EIT_LOAD_FROM_FLASH)
            {
                eitsc_start_payload.restart_acquisition = TRUE;
            }
            break;

#endif /* EITSC_FLASH_STORAGE */

        default:
            break;
    }


    status = OSQEasyPost(
                &eitsc_start_payload,
                sizeof (eitsc_start_payload),
                DBM_EV_QUEUE,
                CDB_TASK,
                DBM_TASK,
                DBM_EV_EITSC_START_ACQUIRE);

    if (status != OK)
    {
        CDB_ERR((CORE_SEVERITY_NONE, INS_FILE_LINE,
            "ActionCDBEitScAcquisitionStopped",
            "post DBM_EV_EITSC_START_ACQUIRE failed with %u", status));
    }
}
#endif

/*******************************************************************************
 *
 *  Function Name : CDBSetDBAccessState
 *  Description   : to Get the db access state by other tasks than cdb task
 *
 *  Parameters    : access_allowed
 *
 *
 *  Changes       :
 *  Returns       : void
 *
 ******************************************************************************/
BOOLEAN CDBGetDBAccessState(void)
{
    BOOLEAN     access_allowed;

    DBE_AcquireDBAccess(DBC_DB_ACCESS_TYPE_WRITE);

    access_allowed = f_cdb_ctrl.access_allowed;

    DBE_ReleaseDBAccess(DBC_DB_ACCESS_TYPE_WRITE);

    return access_allowed;
}

/*******************************************************************************
 *
 *  Function Name : ConvertCDBErrorToCORE
 *  Description   : Returns CORE equivalent error codes
 *
 *  Parameters    : USHORT status
 *  Changes       : none
 *  Returns       : STATUS
 *
 ******************************************************************************/
static STATUS ConvertCDBErrorToCORE(USHORT status)
{
    STATUS  core_status  = ERROR;

    switch (status)
    {
        case E_CDB_BAD_PARAMETER:
            core_status = ILLEGAL_PARAMETER;
            break;

        case E_CDB_BAD_HANDLE:
            core_status = INVALID_TAG;
            break;

        case E_CDB_DATABASE_OPEN_ERROR:
        case E_CDB_SCHEMA_CREATE_FAILED:
        case E_CDB_INTERNAL_ERROR:
        case E_CDB_NO_MEMORY:
        case E_CDB_IO_ERROR:
        case E_CDB_BUSY:
        case E_CDB_INVALID_SEARCH_SESSION:
        case E_CDB_NO_MORE_SEARCH_SESSIONS:
        case E_CDB_ACCESS_NOT_ALLOWED:
        case E_CDB_SERVICE_NOT_ADDED:
        case E_CDB_INVALID_PARAM:
            core_status = ERROR;
            break;

        case E_CDB_INVALID_FEATURE:
            core_status = ILLEGAL_FEATURE;
            break;
        case E_CDB_NOT_AVAILABLE:
            core_status = WARN_NOT_AVAILABLE;
            break;

        case OK:
            core_status = OK;
            break;

        default:
            /* do nothing */
            break;
    }

    return core_status;
}

/*******************************************************************************
 *
 *  Function Name : CDB_CCI_DisableService
 *  Description   : Discard all the services from DB
 *
 *  Parameters    : Shutdown the dbs and start them again
 *  Changes       : none
 *  Returns       : STATUS
 *
 ******************************************************************************/
STATUS CDB_CCI_DisableService(SERVICE_REF *service_ref, USHORT serv_index)
{
    STATUS  status = NOT_OK;
    UBYTE bit = CDB_INVALID_BYTE;

    serv_index = serv_index; /* Unused */

    if (CDBGetDBAccessState() == TRUE)
    {
        CDB_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "CDB_CCI_DisableService", "CDB Disable service for service ref (0x%X, 0x%X, 0x%X)",
                    service_ref->original_network_id,
                    service_ref->transport_stream_id,
                    service_ref->service_id));

        /* Delete all primary and secondary data for this service because storage bit passed is CDB_INVALID_BYTE*/
        status = f_cdb_ctrl.schema_methods->CDB_DeleteData(service_ref, bit, CDB_EIT_SCH_DAYS_TO_ACTUAL_DAYS(CDB_DAY0), CDB_EIT_SCH_DAYS_TO_END_DAY((CDB_DAY0)+1));
        if (status == OK)
        {
            /* Some events discarded; Mark next recovery cycle as Vaccum */
            CDBSetNextMemCycleLevel(CDB_MEM_CYCLE_RUN_VACUUM);
        }
    }
    else
    {
        status = (STATUS)E_CDB_ACCESS_NOT_ALLOWED;
    }

    if (status != OK)
    {
        status = ConvertCDBErrorToCORE(status);
        CDB_ERR((CORE_SEVERITY_NONE, INS_FILE_LINE, "CDB_CCI_DisableService", "failed with [%u]", status));
    }
    else
    {
        CDB_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "CDB_CCI_DisableService", "CDB Discard Events serv SUCCESS"));
    }

    return status;
}

/*******************************************************************************
 *
 *  Function Name : CDB_CCI_DiscardAllServicesFromDB
 *  Description   : Discard all the services from DB
 *
 *  Parameters    : EIT_LIST_TYPE eit_list_types
 *  Changes       : none
 *  Returns       : STATUS
 *
 ******************************************************************************/
STATUS CDB_CCI_DiscardAllServicesFromDB (ULONG eit_list_types)
{
    STATUS  status = OK;

    status = CDB_CCI_DeleteAllEventDBs();

    /* avoid warnings */
    eit_list_types = eit_list_types;

    return status;
}


/*******************************************************************************
 *
 *  Function Name : CDBConsolidateServiceList
 *  Description   :
 *
 *  Parameters    : ser_ref, table_type
 *  Changes       : none
 *  Returns       : STATUS
 *
 ******************************************************************************/
STATUS CDB_CCI_UpdateBATServiceList(SERVICE_REF *start_p, SERVICE_REF *end_p, TABLE_TYPE table_type)
{
    STATUS      status = OK;
    SERVICE_REF *serv_ref = NULL;

    for (serv_ref = start_p; serv_ref < end_p; serv_ref++)
    {
        status |= PostScheduleMessage(serv_ref, table_type);
    }
    return status;
}

static STATUS CDB_CC_Init(USHORT no_of_hours_to_store, CDB_SCHEMA_TYPE schema_type)
{
    STATUS status = OK;

    f_cdb_ctrl.days_of_ei_to_store  = (UBYTE)(no_of_hours_to_store / HOURS_IN_DAY);
    f_cdb_ctrl.schema_type          = schema_type;

    switch(f_cdb_ctrl.schema_type)
    {
        case CDB_EMD_EVENTS_SCHEMA:
            DBE_GetSchemaMethods(&f_cdb_ctrl.schema_methods);
            break;

        default:
            CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                "CDB_CC_Init", " This Schema 0x%X is not supported in EMD",
                f_cdb_ctrl.schema_type));

            status = (STATUS)E_CDB_INVALID_FEATURE;
            break;
    }

#ifdef ENABLE_CDB_DIAG
        memset (&f_cdb_diag, 0, sizeof (f_cdb_diag));
#endif /* ENABLE_CDB_DIAG */

    return status;
}

/*******************************************************************************
 *
 *  Function Name : CDBInitSearchSession
 *  Description   : Initialise a new search session
 *                  NOTE : Only one Search session is supported currently.
 *                          To support more than one search session requires interface changes.
 *                          but the data structures remains unchanged.
 *  Parameters    : max_search_results    maximum search result on a single request.
 *  Changes       :
 *  Returns       : STATUS
 *
 ******************************************************************************/
STATUS CDB_CC_Init_SearchBuffer(CDB_SCHEMA_TYPE schema_type, USHORT max_search_results)
{
    STATUS status = OK;

    if ( max_search_results > 0 && (NULL != f_cdb_ctrl.schema_methods->CDB_InitSearchResultBuffer))
    {
        /*Allocate the memory to store search results based on the schema type*/
        status = f_cdb_ctrl.schema_methods->CDB_InitSearchResultBuffer(max_search_results, &(f_cdb_search[0].result_buffer));

        /* Initialise the other session params to default. */
        f_cdb_search[0].schema = schema_type;
        f_cdb_search[0].max_search_results  = max_search_results;
        f_cdb_search[0].session_status      = CDB_SEARCH_SESSION_INACTIVE;
        f_cdb_search[0].current_row         = 0;
        f_cdb_search[0].num_of_results      = 0;
        strncpy(f_cdb_search[0].query , "\0", 1);
    }
    else
    {
        f_cdb_search[0].result_buffer = NULL;
    }

    return status;
}

/*******************************************************************************
 *
 *  Function Name : CDB_CC_FreeSearchBuffer
 *  Description   : Terminate all search sessions
 *
 *  Parameters    : none
 *  Changes       :
 *  Returns       : STATUS
 *
 ******************************************************************************/
void CDB_CC_FreeSearchBuffer(void)
{
    /* Release the resource allocated for search session. */
    if (f_cdb_search[0].result_buffer != NULL)
    {
        f_cdb_ctrl.schema_methods->CDB_FreeSearchResultBuffer(&(f_cdb_search[0].result_buffer));
        f_cdb_search[0].max_search_results  = 0;
        CDB_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "CDB_CC_FreeSearchBuffer", "Search Session %u Terminated", 0));
    }
}

/*******************************************************************************
 *
 *  Function Name : CDB_EI_GetSearchResultCount
 *  Description   : get the no of events shortlisted by the search
 *
 *  Parameters    : search_handle       handle of the search
 *                  result_count        no of events
 *  Changes       : none
 *  Returns       : STATUS
 *
 ******************************************************************************/
STATUS CDB_CCI_GetSearchResultCount(TAG search_handle, USHORT *result_count)
{
    CDB_SEARCH_SESSION *curr_session = (CDB_SEARCH_SESSION *)search_handle;
    STATUS status = OK;

    if (curr_session != NULL)
    {
        if (curr_session->session_status == CDB_SEARCH_SESSION_INACTIVE)
        {
            status = ERROR;
        }
        else
        {
            *result_count = curr_session->num_of_results;
            status = OK;
        }
    }
    else
    {
        status = ERROR;
    }
    return status;
}

/*******************************************************************************
 *
 *  Function Name : CDB_PostResultToApp
 *  Description   : Once search is complete, Post an event to application
 *
 *  Parameters    :
 *  Changes       : none
 *  Returns       : STATUS
 *
 ******************************************************************************/
static void CDB_CCI_PostResultToApp(CDB_SEARCH_PARAMS *search_params, CDB_SEARCH_TYPE type, USHORT status)
{
    PL_AZ_DATA_AVAILABLE az_search_pl;
    PL_ADVSEARCH_STATUS adv_search_pl;

    adv_search_pl.result_count  = 0;
    adv_search_pl.search_handle = NULL;
    adv_search_pl.status        = status;

    az_search_pl.no_of_events   = 0;

    if (status == OK)
    {
        adv_search_pl.search_handle = *search_params->search_handle;
        CDB_CCI_GetSearchResultCount(adv_search_pl.search_handle, &az_search_pl.no_of_events);
        adv_search_pl.result_count = az_search_pl.no_of_events;
    }

    if (type == CDB_AZ_SEARCH)
    {
        status = OSQEasyPost( &az_search_pl,
                              sizeof(PL_AZ_DATA_AVAILABLE),
                              APP_EV_QUEUE,
                              CDB_TASK,
                              APP_TASK,
                              EV_AZ_LIST_SEARCH_RESULT_READY);
    }
    else
    {
        status = OSQEasyPost(&adv_search_pl,
                             sizeof(PL_ADVSEARCH_STATUS),
                             APP_EV_QUEUE,
                             CDB_TASK,
                             APP_TASK,
                             EV_CDB_SEARCH_COMPLETE);
    }
}


/*******************************************************************************
 *
 *  Function Name : CDB_EI_CancelEventSearch
 *  Description   : to cancel the current search.
 *
 *  Parameters    : search_handle       handle of the search
 *  Changes       : none
 *  Returns       : STATUS
 *
 ******************************************************************************/
STATUS CDB_CCI_CancelEventSearch(TAG search_handle)
{
    STATUS status = OK;
    CDB_SEARCH_SESSION *curr_session = (CDB_SEARCH_SESSION *)search_handle;

    //CDB_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "CDB_CCI_CancelEventSearch", "Event search CANCEL triggered from APP"));

    if (curr_session == NULL)
    {
        status = (STATUS)E_CDB_BAD_HANDLE;
    }
    else if (curr_session->session_status == CDB_SEARCH_SESSION_INACTIVE)
    {
        status = (STATUS)E_CDB_INVALID_SEARCH_SESSION;
    }
    else
    {
        f_cdb_ctrl.schema_methods->CDB_CancelSearch();
        curr_session->session_status = CDB_SEARCH_SESSION_INACTIVE;
    }

    if(status != OK)
    {
        CDB_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "CDB_CCI_CancelEventSearch", "CANCEL search failed with status:%d", status));
        status = ConvertCDBErrorToCORE(status);
    }
    return status;
}



/*******************************************************************************
 *
 *  Function Name : CDBGetSearchResults
 *  Description   : To get the event information from the search result.
 *
 *  Parameters    : curr_session    search session from where the event information is required
 *                  get_n_items     number of events for which information is required
 *                  search_results  buffer to store the event information
 *  Changes       :
 *  Returns       : STATUS
 *
 ******************************************************************************/
static STATUS CDBGetSearchResults(CDB_SEARCH_SESSION *curr_session, USHORT *get_n_items, CDB_SEARCH_RESULT *search_results)
{
    STATUS      status = OK;
    void* input = NULL;

    /* input validation */
    if (((curr_session->current_row) + *get_n_items) > curr_session->num_of_results)
    {
        /* there are less number of events than expected. so update it with the proper value */
        *get_n_items = curr_session->num_of_results - curr_session->current_row;
    }

    input = curr_session->result_buffer;

    status = f_cdb_ctrl.schema_methods->CDB_GetSearchResults(input, curr_session->current_row, get_n_items, search_results, f_cdb_ctrl.schema_methods->CDBSearchResultsCB);

    CDB_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "CDBGetSearchResults", "Search Results %u Found", *get_n_items));

    status = ConvertCDBErrorToCORE(status);

    return status;
}

/*******************************************************************************
 *
 *  Function Name : CDBGetFreeSearchSession
 *  Description   : Get an unused search session
 *
 *  Parameters    : free_session pointer to store the free search session
 *  Changes       :
 *  Returns       : STATUS
 *
 ******************************************************************************/
static STATUS CDBGetFreeSearchSession(CDB_SEARCH_SESSION **free_session)
{
    STATUS      status;
    UBYTE       session_index;

    /* Parameter validation */
    if (free_session == NULL)
    {
        CDB_ERR((CORE_SEVERITY_NONE, INS_FILE_LINE, "CDBGetFreeSearchSession", "Invalid param for Free search Session"));
        status  = (STATUS)E_CDB_BAD_HANDLE;
    }
    else
    {
        /* Look for an unused search session */
        for (session_index = 0; session_index < NUM_OF_SEARCH_SESSIONS; session_index++)
        {
            if (f_cdb_search[session_index].session_status == CDB_SEARCH_SESSION_INACTIVE)
            {
                /* We got a free session */
                break;
            }
        }

        if (session_index < NUM_OF_SEARCH_SESSIONS)
        {
            CDB_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "CDBGetFreeSearchSession", "Free search session %u", session_index));
            f_cdb_search[session_index].session_status  = CDB_SEARCH_SESSION_ACTIVE;
            *free_session   = &f_cdb_search[session_index];
            status  = OK;
        }
        else
        {
            /* Maximum limit reached. Report error */
            CDB_ERR((CORE_SEVERITY_NONE, INS_FILE_LINE, "CDBGetFreeSearchSession", "MAX Free search session [%u] reached", session_index));
            status  = (STATUS)E_CDB_NO_MORE_SEARCH_SESSIONS;
        }
    }

    return status;
}

/*******************************************************************************
 *
 *  Function Name : CDB_CCI_GetSearchResults
 *  Description   : to get the events information from search result
 *
 *  Parameters    : search_handle       handle of the search
 *                  search_results      buffer to store the search results
 *                  search_direction    direction of user navigation
 *                  no_of_items_to_skip no of search results to skip
 *                  get_n_items         information for no of events.
 *  Changes       : none
 *  Returns       : STATUS
 *
 ******************************************************************************/
STATUS CDB_CCI_GetSearchResults(TAG search_handle, CDB_SEARCH_RESULT *search_results,
            SEARCH_DIRECTION search_direction, USHORT no_of_items_to_skip, USHORT *get_n_items)
{
    STATUS status = OK;
    USHORT  temp_index;
    CDB_SEARCH_SESSION *curr_session = (CDB_SEARCH_SESSION *)search_handle;

    if (curr_session == NULL)
    {
        status = (STATUS)E_CDB_BAD_HANDLE;
    }
    else if (curr_session->session_status == CDB_SEARCH_SESSION_INACTIVE)
    {
        status = (STATUS)E_CDB_INVALID_SEARCH_SESSION;
    }
    else
    {
        CDB_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "CDB_CCI_GetSearchResults", "Get Search Events Called"));

        switch (search_direction)
        {
            case NEXT_RESULT_SET:
                if ((curr_session->current_row + no_of_items_to_skip) > (curr_session->num_of_results - 1))
                {
                    curr_session->current_row = 0;
                }
                else
                {
                    curr_session->current_row += no_of_items_to_skip;
                }

                status = CDBGetSearchResults(curr_session, get_n_items, search_results);
                break;

            case PREV_RESULT_SET:
                if ((curr_session->current_row - no_of_items_to_skip) < 0)
                {
                    curr_session->current_row = curr_session->num_of_results - (no_of_items_to_skip - curr_session->current_row);
                }
                else
                {
                    curr_session->current_row -= no_of_items_to_skip;
                }

                status = CDBGetSearchResults(curr_session, get_n_items, search_results);
                break;

            default: /* act as offset case */
                temp_index = curr_session->current_row;
                curr_session->current_row   = no_of_items_to_skip;
                status = CDBGetSearchResults(curr_session, get_n_items, search_results);
                curr_session->current_row   = temp_index;
                break;
        }
    }


    if (status != OK)
    {
        CDB_ERR((CORE_SEVERITY_NONE, INS_FILE_LINE, "CDB_CCI_GetSearchResults", "FAILED with %u", status));
        status = ConvertCDBErrorToCORE(status);
    }

    return status;
}


/*******************************************************************************
 *
 *  Function Name : CDB_CCI_SearchEvents
 *  Description   : to search event information from cdb
 *
 *  Parameters    : search_params       search parameters
 *                  search_type         search type
 *  Changes       : none
 *  Returns       : STATUS
 *
 ******************************************************************************/
STATUS CDB_CCI_SearchEvents(CDB_SEARCH_PARAMS_EX *search_params, CDB_SEARCH_TYPE search_type, void *reserved)
{
    STATUS status = OK;
    CDB_PL_START_SEARCH cdb_search_payload;
    CDB_SEARCH_SESSION  *new_session = NULL;

    (void)reserved;
    if ((search_params != NULL) && (search_params->search_criteria != NULL) && ( f_cdb_search[0].result_buffer != NULL ) )
    {
        CDB_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "CDB_CCI_SearchEvents", "Event search triggered from APP"));

        /* to make sure -- intialise */
        memset(&cdb_search_payload, 0, sizeof (CDB_PL_START_SEARCH));

        /* copy into local payload */
        memcpy(&cdb_search_payload.cdb_search_params, search_params, sizeof(CDB_SEARCH_PARAMS));
        memcpy(&cdb_search_payload.search_criteria, search_params->search_criteria, sizeof(CDB_SEARCH_CRITERIA));

        cdb_search_payload.cdb_search_params.search_criteria = &cdb_search_payload.search_criteria;

        /* copy input string to global buffer, cannot be part of payload, as payload exceeds size */
        cdb_search_payload.search_criteria.input_string = (char *)PseudoMalloc(CDB_MAX_INPUT_STRING_LENGTH + 1);

        if (cdb_search_payload.search_criteria.input_string == NULL)
        {
            return ConvertCDBErrorToCORE((USHORT)E_CDB_NO_MEMORY);
        }

        /* CAUTION!!! copy the string to buffer without knowing the length */
        sprintf(cdb_search_payload.search_criteria.input_string, "%s", search_params->search_criteria->input_string);

        /* set the search_type - internal to CORE - To distinguish between AZ and AdvancedSearch */
        cdb_search_payload.search_type = search_type;

        status = CDBGetFreeSearchSession(&new_session);

        if(status == OK)
        {
            *search_params->search_handle   = new_session;

            /* update the search handle */
            cdb_search_payload.search_handle = new_session;

            CDBTaskSemPost();

            status = OSQEasyPost(&cdb_search_payload, sizeof(CDB_PL_START_SEARCH), CDB_EV_QUEUE,
                                OSGetTaskID(), CDB_TASK, CDB_EV_START_SEARCH);
        }

        if(status != OK)
        {
              PseudoFree(cdb_search_payload.search_criteria.input_string);
        }
    }
    else
    {
        status = (STATUS)E_CDB_BAD_PARAMETER;
    }

    if (status != OK)
    {
        CDB_ERR((CORE_SEVERITY_NONE, INS_FILE_LINE, "CDB_CCI_SearchEvents", "request FAILED with %u", status));
        status = ConvertCDBErrorToCORE(status);
    }
    return status;
}

/*******************************************************************************
 *
 *  Function Name : ActionCDBEventSearch
 *  Description   : Perform various search operations on Event database
 *
 *  Parameters    :
 *  Changes       : none
 *  Returns       : STATUS
 *
 ******************************************************************************/
void ActionCDBEventSearch(void *payload)
{
    STATUS status = NOT_OK;

    CDB_SEARCH_PARAMS *search_params;
    CDB_PL_START_SEARCH *pl = NULL;
    CDB_SEARCH_SESSION *curr_session = NULL;

    pl = (CDB_PL_START_SEARCH*)payload;

    curr_session = pl->search_handle;

    /* extract the payload contents */
    search_params = &pl->cdb_search_params;

    if (curr_session->session_status != CDB_SEARCH_SESSION_INACTIVE)
    {
        search_params->search_criteria = &pl->search_criteria;

        curr_session->num_of_results = curr_session->max_search_results;

        status = f_cdb_ctrl.schema_methods->CDB_SearchEvents(search_params, curr_session->result_buffer, &curr_session->num_of_results);

        /* free the allocated memory of input_string */
          PseudoFree(search_params->search_criteria->input_string);
        curr_session->current_row    = 0;
    }
    else
    {
        /* No search could be performed but free the allocated memory of input_string; */
        /* NULL pointer chekc takern care at the caller side*/
        PseudoFree(search_params->search_criteria->input_string);
    }

    CDB_CCI_PostResultToApp(search_params, pl->search_type, status);
}



/*******************************************************************************
 *
 *  Function Name : CDB_EI_Config
 *  Description   : Configure the database
 *
 *  Parameters    : no_of_hours_to_store    hours of event info to be stored in cdb
 *                  schema_type             schema type application needs
 *                  schema_fields           not supported.
 *                  max_search_results      maximum number of search results
 *  Changes       :
 *  Returns       : STATUS
 *
 ******************************************************************************/
STATUS CDB_CCI_Config(USHORT no_of_hours_to_store, CDB_SCHEMA_TYPE schema_type, CDB_SCHEMA_FIELDS schema_fields, USHORT max_search_results)
{
    STATUS      status = OK;
    CDB_CONFIG  db_conf = {0};

    schema_fields   = schema_fields;

    CDB_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "CDB_CCI_Config", "CDB Startup [Schema %u] max days %u [mem %u]", schema_type, db_conf.days_of_ei_to_store, BFS_MAX_MEMORY_ALLOCATED_PARTITION_A));

    /* Check whether CDB is configured already */
    if (f_cdb_ctrl.days_of_ei_to_store == 0)
    {
        /* Init CDB controller sturcture*/
        status = CDB_CC_Init(no_of_hours_to_store, schema_type);

        /* Initialise search session */
        if((OK == status) && (CDB_CC_Init_SearchBuffer(schema_type, max_search_results) == OK))
        {
            db_conf.days_of_ei_to_store = f_cdb_ctrl.days_of_ei_to_store;
            db_conf.max_memory          = 0;

            /*Start up the databases*/
            status = f_cdb_ctrl.schema_methods->CDB_Init(&db_conf);
            if (status != OK)
            {
                /*terminate search session*/
                CDB_CC_FreeSearchBuffer();
            }
        }

        if(OK == status)
        {

#ifdef EITSC_FLASH_STORAGE
            CDB_FC_Init();
#endif /* EITSC_FLASH_STORAGE */

        }
        CDB_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "CDB_CCI_Config", "CDB Startup [schema %u] max days %u [mem %u]-> %u", schema_type, db_conf.days_of_ei_to_store, BFS_MAX_MEMORY_ALLOCATED_PARTITION_A, status));

        status  = ConvertCDBErrorToCORE(status);

    }
    else
    {
        /* Still send the status as OK; check this*/
        CDB_ERR((CORE_SEVERITY_NONE, INS_FILE_LINE, "CDB_CCI_Config", "CDB doesnt support multiple schemas"));
    }

    return (status);
}

/*******************************************************************************
 *
 *    Function Name : CDB_CCI_GetServiceRefForServIndex
 *    Description   : Checks if the service is push service or not depending on
 *                  : PUSH_MASK present for current event or not.
 *                  : THIS LOGIC MAY BE REFINED IN FUTURE.
 *    Parameters    :
 *    Changes       : none
 *    Returns       : BOOLEAN
 *
 ******************************************************************************/
void CDB_CCI_GetServiceRefForServIndex(USHORT servindex, SERVICE_REF* serv_ref)
{
    /*NOTE! Database access state not to be checked here; since this function is meant
    to be called frok wothin the CDB module */
    *serv_ref = f_cdb_service_list[servindex].serv_ref;
}


#ifndef STORE_EITSC_ONLY_IN_CDB

/*******************************************************************************
 *
 *    Function Name : CDBIsPushService
 *    Description   : Checks if the service is push service or not depending on
 *                  : PUSH_MASK present for current event or not.
 *                  : THIS LOGIC MAY BE REFINED IN FUTURE.
 *    Parameters    :
 *    Changes       : none
 *    Returns       : BOOLEAN
 *
 ******************************************************************************/
static BOOLEAN CDBIsPushService(USHORT serv_list_index)
{
    NDS_TIME time_info;
    UBYTE num_of_events_to_extract;
    GENRE_SCH_GRID_EVENT grid_event;
    STATUS status = NOT_OK;
    BOOLEAN is_push_service = TRUE; /* Push service by default. If we are not able to add this to CDB in current run because of
                                       non availability of current event, it will always be added in next run. */
    DVB_EVENT_REF event_ref;
    DATA_IN_EX_INFO data_in_ex_info;

    UBYTE crid_data_block[EXTENDED_DATA_LENGTH] = {0};

    data_in_ex_info.data = crid_data_block;
    data_in_ex_info.length = EXTENDED_DATA_LENGTH;

    status = GetUtcNdsCurrentTime(&time_info);

    if (status == OK)
    {
        grid_event.event_name = NULL;
        grid_event.event_start_day = time_info.mjd;
        grid_event.event_start_time = time_info.mutc;
        num_of_events_to_extract = 1;

        status = DVBSI_SchEventServiceGroup(&f_cdb_service_list[serv_list_index].serv_ref,
                                            SI_PRESENT_EVENT,
                                            CDB_MAX_EVENT_NAME_LENGTH,
                                            &grid_event,
                                            (UBYTE*)&num_of_events_to_extract,
                                            TRUE);
        if ( status != OK )
        { /* if error, try to get following event */
            num_of_events_to_extract = 1;
            status = DVBSI_SchEventServiceGroup(&f_cdb_service_list[serv_list_index].serv_ref,
                                                SI_FOLLOWING_EVENT,
                                                CDB_MAX_EVENT_NAME_LENGTH,
                                                &grid_event,
                                                (UBYTE*)&num_of_events_to_extract,
                                                TRUE);
        }

        if (status == OK)
        {
            event_ref.event_id      = grid_event.event_id;
            event_ref.service_id    = f_cdb_service_list[serv_list_index].serv_ref.service_id;

            event_ref.transport_stream_id   = f_cdb_service_list[serv_list_index].serv_ref.transport_stream_id;
            event_ref.original_network_id   = f_cdb_service_list[serv_list_index].serv_ref.original_network_id;

            /* Get the extended info */
            if ((ExtractExtendedInfo(event_ref, &data_in_ex_info) == OK) && ((data_in_ex_info.data[0] & PUSH_MASK) == 0))
            {
                is_push_service = FALSE;
            }
        }
    }

    return (is_push_service);
}

/*******************************************************************************
 *
 *  Function Name : CDB_EI_ExtractEventsFromCMM
 *  Description   : extracts events from CMM and inserts into cdb
 *
 *  Parameters    : void
 *
 *
 *
 *  Changes       :
 *  Returns       : STATUS
 *
 ******************************************************************************/
void CDB_EI_ExtractEventsFromCMM (void)
{
    STATUS status = NOT_OK;
    GENRE_SCH_GRID_EVENT    grid_event;
    CDB_EVENT_TABLE_DATA event_info_to_store;
    DVB_EVENT_REF   event_ref;
    NDS_TIME    time_info;
    USHORT      serv_list_index;
    USHORT      todays_date = 0;
    UBYTE       num_of_events_to_extract;
    UBYTE       max_synopsis_size;

    DBE_AcquireDBAccess(DBC_DB_ACCESS_TYPE_WRITE);

    /* get the current time */
    status = GetUtcNdsCurrentTime(&time_info);

    if (status == OK)
    {
        for (serv_list_index = 0; serv_list_index < f_cdb_total_no_of_serv; serv_list_index++)
        {
            if (f_cdb_service_list[serv_list_index].new_version_in_cmm == TRUE)
            {
                if (CDBIsPushService(serv_list_index) != TRUE)
                {
                    todays_date = time_info.mjd;
                    time_info.mutc = 0; /* try to start extracting from 12AM */


                    grid_event.event_start_day = time_info.mjd;
                    grid_event.event_start_time = time_info.mutc;

                    while (((grid_event.event_start_day - todays_date) < f_cdb_ctrl.days_of_ei_to_store) && (status == OK))
                    {
                        num_of_events_to_extract = 1;
                        memset(&event_info_to_store, 0, sizeof(CDB_NORMAL_EVENT_INFO));

                        grid_event.event_name       = (UBYTE*)event_info_to_store.event_name;
                        grid_event.event_start_day  = time_info.mjd;
                        grid_event.event_start_time = time_info.mutc;

                        /* first, try to get present event */
                        status = DVBSI_SchEventServiceGroup(&f_cdb_service_list[serv_list_index].serv_ref,
                                                            SI_PRESENT_EVENT,
                                                            CDB_MAX_EVENT_NAME_LENGTH,
                                                            &grid_event,
                                                            (UBYTE*)&num_of_events_to_extract,
                                                            TRUE);

                        if (status != OK)
                        {
                            num_of_events_to_extract = 1;
                            status = DVBSI_SchEventServiceGroup(&f_cdb_service_list[serv_list_index].serv_ref,
                                                                SI_FOLLOWING_EVENT,
                                                                CDB_MAX_EVENT_NAME_LENGTH,
                                                                &grid_event,
                                                                (UBYTE*)&num_of_events_to_extract,
                                                                TRUE);
                        }


                        if (status == OK)
                        {
                            event_ref.event_id      = grid_event.event_id;
                            event_ref.service_id    = f_cdb_service_list[serv_list_index].serv_ref.service_id;

                            event_ref.original_network_id   = f_cdb_service_list[serv_list_index].serv_ref.original_network_id;
                            event_ref.transport_stream_id   = f_cdb_service_list[serv_list_index].serv_ref.transport_stream_id;
                            event_info_to_store.synopsis[0] = '\0';
                            max_synopsis_size = CDB_MAX_EVENT_SYNOPSIS_LENGTH;
                            status = DVBSI_SchEventDescription(&event_ref,
                                                            &time_info,
                                                            (UBYTE*)&event_info_to_store.synopsis[0],
                                                            (UBYTE*)&max_synopsis_size,
                                                            (BOOLEAN)FALSE);

                            event_info_to_store.synopsis[max_synopsis_size] = '\0';
                            event_info_to_store.service_ref_index = serv_list_index;
                            event_info_to_store.event_name_length = (USHORT)strlen(event_info_to_store.event_name);
                            event_info_to_store.event_synopsis_length = max_synopsis_size;


                            event_info_to_store.event_id = grid_event.event_id;
                            event_info_to_store.start_day = grid_event.event_start_day;
                            event_info_to_store.start_time = grid_event.event_start_time;
                            event_info_to_store.duration = grid_event.event_duration;
                            event_info_to_store.event_gcre = ((ULONG)(grid_event.event_genre << CDB_GENRE_SHIFT) |
                                                            (ULONG)(grid_event.event_content << CDB_CONTENT_SHIFT) |
                                                            (ULONG)(grid_event.event_rating << CDB_RATING_SHIFT) | 0);

                            switch (f_cdb_ctrl.schema_type)
                            {
                                case CDB_ADVSRCH_SCHEMA:
                                    (void)CDB_ADV_StoreEvent((UBYTE)(grid_event.event_start_day - todays_date), &event_info_to_store);
                                    break;

                                case CDB_AZ_SCHEMA:
                                    (void)CDB_AZ_StoreEvent((UBYTE)(grid_event.event_start_day - todays_date), &event_info_to_store);
                                    break;

                                default:
                                    break;
                            }
                            /* The end of this current start of next event is the  */
                            time_info.mjd = grid_event.event_start_day;
                            time_info.mutc = grid_event.event_start_time;

                            (void)AddSecondsToNdsTime(&time_info, (LONG)grid_event.event_duration);
                        }

                        f_cdb_service_list[serv_list_index].new_version_in_cmm = FALSE;
                        break; /* break here, only one service at a time */
                    }
                }
            }
        }
    }
    else
    {
        CDB_ERR((CORE_SEVERITY_NONE, INS_FILE_LINE, "CDB_EI_ExtractEventsFromCMM", "GetUtcTime Failed"));
        CDBTaskSemPost();
    }

    DBE_ReleaseDBAccess(DBC_DB_ACCESS_TYPE_WRITE);

}


/*******************************************************************************
 *
 *  Function Name : CDBProcessEITSubtableComplete
 *  Description   : to handle an EIT SC subtable complete, informed by DBMAN
 *
 *  Parameters    : serv_ref       service which the subtable belongs to
 *                  current_subtable    subtable which is complete
 *                  last_subtable       last subtable for this service
 *  Changes       : none
 *  Returns       : none
 *
 ******************************************************************************/
static void CDBProcessEITSubtableComplete(SERVICE_REF *serv_ref, EIT_SCHED_DAYS current_subtable, EIT_SCHED_DAYS last_subtable)
{
    USHORT  service_index = CDB_INVALID_ID;
    STATUS status = OK;
    UBYTE bit = CDB_INVALID_BYTE;

    (void)CDB_CC_GetServiceIndex(serv_ref, &service_index);

    if (service_index != CDB_INVALID_ID)
    {
        if (f_cdb_service_list[service_index].max_subtables_required == 0)
        {
            f_cdb_service_list[service_index].max_subtables_required    = (((UBYTE)last_subtable) > (f_cdb_ctrl.days_of_ei_to_store >> 2))
                                                                            ? (f_cdb_ctrl.days_of_ei_to_store >> 2)
                                                                            : ((UBYTE)last_subtable);
        }

        if ((USHORT)current_subtable <= f_cdb_service_list[service_index].max_subtables_required)
        {
            if (f_cdb_service_list[service_index].new_version_in_cmm == FALSE)
            {
                ++f_cdb_service_list[service_index].acquried_subtable_count;

                if (f_cdb_service_list[service_index].max_subtables_required == f_cdb_service_list[service_index].acquried_subtable_count)
                {
                    f_cdb_service_list[service_index].new_version_in_cmm = TRUE;

                    status = f_cdb_ctrl.schema_methods->CDB_DeleteData(serv_ref, bit, CDB_EIT_SCH_DAYS_TO_ACTUAL_DAYS(CDB_DAY0), CDB_EIT_SCH_DAYS_TO_END_DAY((CDB_DAY0)+1));
                    if (status == OK)
                    {
                        CDBSetNextMemCycleLevel(CDB_MEM_CYCLE_RUN_VACUUM);

#ifdef ENABLE_CDB_DIAG
                        f_cdb_diag.serv_ei_diag[service_index][days].last_deleted  = OSTimeGet();
                        f_cdb_diag.serv_ei_diag[service_index][days].num_events    = 0;
#endif /* ENABLE_CDB_DIAG */

                    }

                }
            }
            else
            {
                /* We got a valid sub table. even after new_version_in_cmm is set to true. */
                f_cdb_service_list[service_index].acquried_subtable_count = 1;
                f_cdb_service_list[service_index].new_version_in_cmm = FALSE;
            }
        }
    }
}

/*******************************************************************************
 *
 *  Function Name : ActionEitScSubtableComplete
 *  Description   : event handler to handle subtable complete from DBMAN
 *
 *  Parameters    : payload
 *
 *
 *
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
void ActionEitScSubtableComplete (void *payload)
{
    CDB_PL_SUBTABLE_COMPLETE    *pl;

    pl = (CDB_PL_SUBTABLE_COMPLETE *)payload;

    CDBProcessEITSubtableComplete(
                &pl->s_ref,
                pl->current_4_day_set,
                pl->last_4_day_set);
}

#else

/*******************************************************************************
 *
 *  Function Name : CDBUpdateLargestDB
 *  Description   : Update largest db against the specified db
 *
 *  Parameters    : day_index    day of event info.
 *  Changes       :
 *  Returns       : STATUS
 *
 ******************************************************************************/
static void CDB_CC_UpdateLargestDB(UBYTE day_index)
{
    STATUS status = OK;
    unsigned int dbsize;

    status = f_cdb_ctrl.schema_methods->CDB_GetDBSize((USHORT)day_index, &dbsize);
    if(status == OK)
    {
        if (dbsize > f_cdb_ctrl.largest_db_size)
        {
            f_cdb_ctrl.largest_db_size  = dbsize;
        }
    }
}

/*******************************************************************************
 *
 *  Function Name : ActionEitScSubtableComplete
 *  Description   : event handler to handle subtable complete from DBMAN
 *
 *  Parameters    : payload
 *
 *
 *
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
static STATUS CDB_CC_ConvertToSchemaSynopsisData(CDB_NORMAL_EVENT_INFO *normal_event, UBYTE *content, CDB_EVENT_TABLE_DATA* data )
{
    USHORT  length_to_copy;
    content  = content;

    if (normal_event->shrt_event_info.synopsis != NULL && normal_event->shrt_event_info.synopsis_length != 0)
    {
        length_to_copy = (normal_event->shrt_event_info.synopsis_length >= ( CDB_MAX_EVENT_SYNOPSIS_LENGTH - 2 ) ) ? ( CDB_MAX_EVENT_SYNOPSIS_LENGTH - 2 ) : normal_event->shrt_event_info.synopsis_length;
#ifdef FEATURE_VWS_SUPPORT
       /* Handling special charcters in short synopsis is needed by KEPG only
         In JEPG , there is no need to handle the special characters while storing into db */
        if(TRUE == g_dp_configurations.handle_control_chars)
        {
            DB_UTIL_HandleSpecialCharacters(normal_event->shrt_event_info.synopsis,
                                                                (UBYTE *)data->synopsis,
                                                                &length_to_copy);
        }
        else
#endif
        {
            memcpy(data->synopsis, normal_event->shrt_event_info.synopsis, length_to_copy);
        }
        data->event_synopsis_length = length_to_copy;
    }

#if defined(STORE_EITSC_ONLY_IN_CDB) && defined(DVB_EXTENDED_INFO_SUPPORT)
    if ((normal_event->extended_info_data != NULL) && (normal_event->extended_info_length >= CDB_MAX_DVB_EXTENDED_EVENT_INFO_LENGTH))
    {
        CDB_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "CDB_CC_ConvertToSchemaSynopsisData", "extn info length limit crossed %u of %u", normal_event->extended_info_length, CDB_MAX_DVB_EXTENDED_EVENT_INFO_LENGTH));
        normal_event->extended_info_length = ( CDB_MAX_DVB_EXTENDED_EVENT_INFO_LENGTH - 2 );
    }

    if ((normal_event->extended_info_data != NULL) && (normal_event->extended_info_length != 0))
    {
#ifdef FEATURE_VWS_SUPPORT
       /* Handling special charcters in long synopsis is needed by KEPG only
         In JEPG , there is no need to handle the special characters while storing into db */
        if(TRUE == g_dp_configurations.handle_control_chars)
        {
            DB_UTIL_HandleSpecialCharacters(normal_event->extended_info_data,
                                                                (UBYTE *)data->extended_synp,
                                                                &(normal_event->extended_info_length));
            data->extended_info_length = normal_event->extended_info_length;
        }
        else
#endif
        {
            data->extended_info_length = normal_event->extended_info_length;
#ifdef FEATURE_VWS_SUPPORT
           memcpy(data->extended_synp, normal_event->extended_info_data, normal_event->extended_info_length);
#else
           data->extended_synp = normal_event->extended_info_data;
#endif
           data->extended_synp[normal_event->extended_info_length] = '\0'; /* to make sure */
        }
    }
#endif /* defined(STORE_EITSC_ONLY_IN_CDB) && defined(DVB_EXTENDED_INFO_SUPPORT) */

    return OK;
}

/*******************************************************************************
 *
 *  Function Name : CDB_CC_ConvertToSchemaData
 *  Description   : event handler to handle subtable complete from DBMAN
 *
 *  Parameters    : payload
 *
 *
 *
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
static STATUS CDB_CC_ConvertToSchemaData(CDB_NORMAL_EVENT_INFO *normal_event, UBYTE *content, CDB_EVENT_TABLE_DATA* data)
{
    UBYTE temp_epg_info[MAX_NUM_EPG_INFO_BYTES] = {0};
    USHORT length_to_copy;
    USHORT bytes_processed = 0;
    USHORT evt_group_type = 0;

    /* Null pointer check for data not required; called from within the module */
    data->event_id           = normal_event->norm_event.event_id;
    data->start_day          = normal_event->start_day;

    /*CQ773470
      While reading the start time from the section it is divided by 2 to make it fit into a USHORT.
      This was done for non-CDB cases. In case of CDB, we are again multiplying this by 2 before storing.
      If the start_time is in an ODD second, then we will lose one second while doing this.
      because of this divide by 2 and multiply by 2 results in 1 sec gap.
    */
    data->start_time         = normal_event->norm_event.start_time;
    data->duration           = (normal_event->norm_event.duration_rating & 0xFFFFFFF0) >> 4;

    if (normal_event->norm_event.free_ca_mode)
    {
        data->flags              = BIT_EVENT_FLAGS_FREE_CA_MODE_MASK;
    }
    else
    {
        data->flags              = 0;
    }

    if(data->duration != 0)
    {
#if defined(EPG_INFO_BITS)
        memcpy(temp_epg_info, normal_event->norm_event.epg_info, MAX_NUM_EPG_INFO_BYTES);
#endif
        data->event_gcre =((ULONG)(normal_event->norm_event.genre << CDB_GENRE_SHIFT) | (ULONG)(normal_event->norm_event.content << CDB_CONTENT_SHIFT) | ((ULONG)(normal_event->norm_event.duration_rating & 0x000F) << CDB_RATING_SHIFT) |(ULONG)temp_epg_info[0]);

#if defined(OPPV_IDENTIFIER)
        data->content_type = (UBYTE)OPPV_CONTENT_IDENTIFIER;
        memcpy(data->oppv_content_identifier, normal_event->norm_event.content_identifier.oppv_content_identifier, 5);
#endif

        if ((normal_event->shrt_event_info.name != NULL) && (normal_event->shrt_event_info.name_length != 0))
        {
            if (normal_event->shrt_event_info.name_length <= ( CDB_MAX_EVENT_NAME_LENGTH - 2 ))
            {
                length_to_copy = normal_event->shrt_event_info.name_length;
            }
            else if (DVB_UNICODE_PRE == normal_event->shrt_event_info.name[0])
            {
                /*If the event name string is in Unicode, it will always be of odd length. This is because the string will begin with the unicode prefix
                i.e 0x11 and then followed by 2 bytes for each character. If we truncte the string to an even length, the end of the string will always
                have a language prefix only (1st byte) without the character code (2nd byte).This sometimes results in a junk caharater being displayed.
                To avoid this, we ensure that for unicode strings, odd-length truncation is done.*/

                length_to_copy = CDB_MAX_EVENT_NAME_LENGTH - 3;
            }
            else
            {
                length_to_copy = CDB_MAX_EVENT_NAME_LENGTH - 2;
            }
#ifdef FEATURE_VWS_SUPPORT
                DB_UTIL_HandleSpecialCharacters(normal_event->shrt_event_info.name,(UBYTE *)data->event_name,&length_to_copy);
#else
            memcpy(data->event_name, normal_event->shrt_event_info.name, length_to_copy);
#endif
            data->event_name_length = length_to_copy;
        }

        if (content != NULL)
        {
            /* Not considerd event repeat info and PULL as it not used ? */
            evt_group_type = content[bytes_processed]; /* content_tag to identify the type of event, i.e., UPID,SERIES,PUSH */
            bytes_processed += 1;

            if (evt_group_type & UPID_MASK)
            {
                data->event_group_type = EMDE_GROUP_UPID;
                /* In Broadcast expiry date is 16 bit only, but in CMDC it is 64 bits but while
                   querying this field, make sure we are using %lld to read it */
                data->upid_exp_date =
                            CDB_UBYTES_TO_USHORT(content[bytes_processed], content[bytes_processed + 1]);
                data->upid =
                            CDB_UBYTES_TO_ULONG(content[bytes_processed + 2], content[bytes_processed + 3],
                                                content[bytes_processed + 4], content[bytes_processed + 5]);
                bytes_processed += BYTES_UPID_DATA;
            }

            if (evt_group_type & SERIES_MASK)
            {
                data->event_group_type |= EMDE_GROUP_SERIES;
                /* In Broadcast expiry date is 16 bit only, but in CMDC it is 64 bits but while
                   querying this field, make sure we are using %lld to read it */
                data->group_exp_date =
                            CDB_UBYTES_TO_USHORT(content[bytes_processed], content[bytes_processed + 1]);
                data->group_id =
                            CDB_UBYTES_TO_USHORT(content[bytes_processed + 2], content[bytes_processed + 3]);
                bytes_processed += BYTES_SERIES_DATA;

            }

            if(evt_group_type & PUSH_MASK)
            {
                data->event_group_type |= EMDE_GROUP_PUSH;

                /* skip no of push events field */
                bytes_processed+=1;

                /* As of now in EMD, we are supporting only one push id per event as per the design */
                data->group_exp_date =
                           CDB_UBYTES_TO_USHORT(content[bytes_processed], content[bytes_processed + 1]);
                data->group_id =
                           CDB_UBYTES_TO_ULONG(content[bytes_processed + 2], content[bytes_processed + 3],
                                                content[bytes_processed + 4], content[bytes_processed + 5]);
                bytes_processed += MIN_BYTES_PUSH_DATA;
            }

            if(evt_group_type & PULL_MASK)
            {
             bytes_processed = bytes_processed + (MIN_BYTES_PULL_DATA * (UBYTE)content[bytes_processed]);
             bytes_processed += 1;
            }

            if (evt_group_type & REPEAT_INFO_MASK)
            {
                bytes_processed = bytes_processed + (MAX_REPEAT_INFO_LENGTH * (UBYTE)content[bytes_processed]);
                bytes_processed+=1;
            }

            if (evt_group_type & EXTENDED_INFO_MASK)
            {
                bytes_processed += 2;
            }

            if (evt_group_type & BDL_INFO_MASK)
            {
                bytes_processed += MAX_BDL_INFO_LENGTH;
            }

            if (evt_group_type & RECORD_REPLAY_INFO_MASK)
            {
                /* Record Replay Descriptor Available In The Stream */
                data->flags |= BIT_EVENT_FLAGS_RECORD_REPLAY_DESC_AVAILABLE_MASK;

                data->flags |= ((content[bytes_processed] & DP_BIT_MASK_RECORDABLE) << BIT_EVENT_FLAGS_IS_RECORDABLE_SHIFT);

                if (content[bytes_processed] & DP_BIT_MASK_CATCHUP)
                {
                    data->flags |= BIT_EVENT_FLAGS_CATCHUP_AVAILABLE_MASK;
                }

                if (content[bytes_processed] & DP_BIT_MASK_NPVR)
                {
                    data->flags |= BIT_EVENT_FLAGS_NPVR_AVAILABLE_MASK;
                }

                if (content[bytes_processed] & DP_BIT_MASK_RESTARTABLE)
                {
                    data->flags |= BIT_EVENT_FLAGS_RESTART_AVAILABLE_MASK;
                }
            }
        }
        data->media_obj = normal_event->media_obj;
        data->media_obj_length = normal_event->media_obj_length;

        memcpy(data->content_id,normal_event->content_id,strlen((const char*)normal_event->content_id)+1);
        memcpy(data->instance_id,normal_event->instance_id,strlen((const char*)normal_event->instance_id)+1);

    }
    return OK;
}

/*******************************************************************************
 *
 *  Function Name : ActionEitScSubtableComplete
 *  Description   : event handler to handle subtable complete from DBMAN
 *
 *  Parameters    : payload
 *
 *
 *
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
STATUS CDB_CCI_SubtableTimeout(SERVICE_REF* serv_ref, EIT_SCHED_DAYS subtable_days, USHORT start_date)
{
    STATUS  status = NOT_OK;
    UBYTE bit = 0;

    start_date = start_date;

    if (CDBGetDBAccessState() == TRUE)
    {
        status = f_cdb_ctrl.schema_methods->CDB_DeleteData(serv_ref, bit, CDB_EIT_SCH_DAYS_TO_ACTUAL_DAYS(subtable_days), CDB_EIT_SCH_DAYS_TO_END_DAY(subtable_days));
        if (status == OK)
        {
            CDBSetNextMemCycleLevel(CDB_MEM_CYCLE_RUN_VACUUM);

#ifdef ENABLE_CDB_DIAG
            f_cdb_diag.serv_ei_diag[serv_index][subtable_days].last_deleted  = OSTimeGet();
            f_cdb_diag.serv_ei_diag[serv_index][subtable_days].num_events    = 0;
#endif /* ENABLE_CDB_DIAG */
        }
    }
    else
    {
        status = (STATUS)E_CDB_ACCESS_NOT_ALLOWED;
    }

    if (status != OK)
    {
        CDB_ERR((CORE_SEVERITY_NONE, INS_FILE_LINE, "CDB_CCI_SubtableTimeout", "failed with %u", status));
        status = ConvertCDBErrorToCORE(status);
    }
    else
    {
        CDB_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "CDB_CCI_SubtableTimeout", "CDB Discard Events serv SUCCESS"));
    }

    return status;
}


/*******************************************************************************
 *
 *  Function Name : CDB_CC_IsMemoryRecoveryRequired
 *  Description   : To find out if memory recovery is required
 *
 *  Parameters    : serv_ref            service reference
 *                  days                EIT SC number of days
 *                  subtable_start_date start date of subtable
 *                  normal_event        event information
 *                  content             content data
 *
 *  Changes       : none
 *  Returns       : STATUS
 *
 ******************************************************************************/
static void CDB_CC_IsMemoryRecoveryRequired( )
{
    ULONG free_mem = 0, overhead_memory = 0;
    CDB_PL_EITSC_AQUISITION_STOPPED pl;

    f_cdb_ctrl.schema_methods->CDB_GetMemoryStatus(&free_mem, &overhead_memory, f_cdb_ctrl.day_indx_with_ei);

    if (free_mem <= (f_cdb_ctrl.largest_db_size + overhead_memory))
    {
        CDB_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "CDB_CC_IsMemoryRecoveryRequired",
                 "Try Memory Recovery (mem left out %u, largest %u)",
                 free_mem ,f_cdb_ctrl.largest_db_size));

        pl.halt_on  = CDB_HALT_ON_MEM_RECOVERY;

        /* Inform DB man to stop acquiring */
        if (OSQEasyPost(&pl, sizeof (CDB_PL_EITSC_AQUISITION_STOPPED), DBM_EV_QUEUE,
                        OSGetTaskID(), DBM_TASK, DBM_EV_EITSC_STOP_ACQUIRE) == OK)
        {
            CDBSetDBAccessState(FALSE);
        }
    }
}

#ifdef IP_CMDC_SI_CLIENT
/*******************************************************************************
 *
 *  Function Name : CalDisableServiceInCDB
 *  Description   : To disable the service in CDB
 *
 *  Parameters    : serv_ref      service to be disabled
 *  Changes       : none
 *  Returns       : STATUS
 *
 ******************************************************************************/

STATUS CalDisableServiceInCDB(SERVICE_REF* serv_ref)
{
    STATUS status = NOT_OK;

    status = CDB_CCI_DisableService(serv_ref, CDB_INVALID_ID);

    return status;
}

/*******************************************************************************
 *
 *  Function Name : CalNotifyEventsToCDB
 *  Description   : To notify CDB about new event data arrival
 *
 *  Parameters    : serv_ref      service the event belongs to
 *                  version_flag  to notify arrival of 1st event or all events
 *                  start_date    start date of first event of the service
 *  Changes       : none
 *  Returns       : STATUS
 *
 ******************************************************************************/

STATUS CalNotifyEventsToCDB(SERVICE_REF* serv_ref, BOOLEAN version_flag, USHORT start_date)
{
    STATUS status = NOT_OK;
    EIT_SCHED_DAYS subtable_days = DAYS_0_3;/* assuming events from Cal/CMDC will be within first 4 days*/

    CDB_MSG(( CORE_SEVERITY_NONE, INS_FILE_LINE, "CalNotifyEventsToCDB", "on_id:%d, ts_id:%d, serv_id:%d",
              serv_ref->original_network_id, serv_ref->transport_stream_id, serv_ref->service_id ));

    if(version_flag == TRUE)
    {
        status = CDB_CCI_NewVersion(serv_ref, subtable_days, start_date);
    }

    return status;
}

/*******************************************************************************
 *
 *  Function Name : FormatContentDataForCAL
 *  Description   : This function shall format the content data
 *  to suit cdb format.
 *  Parameters    :
 *                  p_service_events_info  event data to store
 *                  content *  : data pointer
 *  Changes       : none
 *  Returns       : STATUS
 *
 ******************************************************************************/

static void FormatContentDataForCAL(CAL_EVENT_INFO *p_service_events_info,UBYTE * content,CAL_SERVICE_DELIVERY_TYPE delivery_type)
{
    UBYTE content_tag=0;
    UBYTE bytes_formatted=0;

    /* add all upid,series,push etc here later  */
    if((p_service_events_info->crid_info.series_id != 0x00) && (delivery_type != CAL_SERVICE_DEL_ABR))
    {
        content_tag|=SERIES_MASK;
        /* Copy 2byte series expiry MSB first */
        bytes_formatted++;
        CDB_USHORT_TO_UBYTES(p_service_events_info->crid_info.series_exp_date,content,bytes_formatted);

        /* Copy 2byte series id MSB first */
        bytes_formatted++;
        CDB_USHORT_TO_UBYTES(p_service_events_info->crid_info.series_id,content,bytes_formatted);

        CDB_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "FormatContentDataForCAL",
            "for Event: %d SERIES id: %d",p_service_events_info->event_id,p_service_events_info->crid_info.series_id));
    }

    /* add all upid,series,push etc here later  */
    if(p_service_events_info->record_replay_access_info)
    {

        content_tag|=RECORD_REPLAY_INFO_MASK;
        content[++bytes_formatted]=p_service_events_info->record_replay_access_info;
        CDB_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "FormatContentDataForCAL", "for Event %d record_replay flag is %d",p_service_events_info->event_id,content[bytes_formatted]));

    }

    content[0]=content_tag;
}
/*******************************************************************************
*
*  Function Name : CalStoreEventInCDB
*  Description   : To format the CAL event into CDB event  structure and store
*                  it into program grid db on the given day
*
*  Parameters    : serv_ref               service the event belongs to
*                  p_service_events_info  event data to store
*
*  Changes       : none
*  Returns       : STATUS
*
******************************************************************************/

STATUS CalStoreEventInCDB(SERVICE_REF serv_ref, CAL_EVENT_INFO *p_service_events_info)
{
    EIT_SCHED_DAYS  days;
    CDB_NORMAL_EVENT_INFO cdb_event={0};
    UBYTE           content[255] = {0};  /* change it later when more info is added. now only for record replay desc */
    STATUS          status = NOT_OK;
    ULONG           eit_start_day = 0;
    NDS_TIME        nds_time_now;
    static NDS_TIME nds_time_curr_day;
    CAL_SERVICE_DELIVERY_TYPE delivery_type = CAL_SERVICE_DEL_INVALID;
#if defined (FEATURE_UNIFIED_PROFILE_SUPPORT)
    USHORT installation_mode = INVALID_MODE;
#endif

    days = DAYS_0_3;/*assuming we never get more than 4 days data from CMDC */

#if defined (FEATURE_UNIFIED_PROFILE_SUPPORT)
    if ( OK != APIGetInstallationMode(&installation_mode))
    {
        return NOT_OK;
    }
#endif

    /*ULive02333248 : start day of inband events are calculated in
        order to support for 4 days event population*/

    if ((OK == DBE_GetEITStartDay(&eit_start_day)) && (eit_start_day != 0))
    {
        GetUtcNdsCurrentTime(&nds_time_now);
    }
    else
    {
        /* ULive02357699: Subtable Start date MJD is assigned the current MJD instead of the Event Startday MJD as it might not be same as current MJD */
        GetUtcNdsCurrentTime(&nds_time_now);
        DBE_SetEITStartDay(nds_time_now.mjd);
        nds_time_curr_day.mjd = nds_time_now.mjd;
    }


/* This workaround will be removed after implementing logic for storing day_crossover event into DB
  * based on EVENT_END_TIME instead of EVENT_START_TIME.
  *
  *
  * NOTE:  For Hybrid box also, we have seen modification of "START_DAY", "START_TIME" and "DURATION"
  * for "DAY_CROSSOVER_EVENT" ending in current day.
  */

#ifdef IP_CMDC_EIT_CLIENT
#if defined (FEATURE_UNIFIED_PROFILE_SUPPORT)
    if ( IPMC_OTT_MODE == installation_mode)
    {
#endif
        /* Below condition will take care of the Real Day Cross Over Events Only.
         * It will not consider the past events which are not day cross-over
         * Instead of that, only consider events which are real day cross-over.
         */
        if( (p_service_events_info->event_start_day < nds_time_now.mjd)
            && ((p_service_events_info->event_start_time + p_service_events_info->event_duration) > END_OF_DAY) )
        {
            // ****** CALCULATION FOR "DAY_CROSSOVER_EVENT" *****
            // 1. CURRENT EVENT_DURATION = [ TOTAL_EVENT_DURATION - EVENT_TIME ELAPSED TILL NOW ]
            // 2. CURRENT EVENT_START_TIME = 0
            // 3. CURRENT EVENT_START_DAY = CURRENT_DAY
            p_service_events_info->event_duration = p_service_events_info->event_duration- \
                                                    (END_OF_DAY - p_service_events_info->event_start_time) - \
                                                    (END_OF_DAY*(nds_time_now.mjd-p_service_events_info->event_start_day-1));
            p_service_events_info->event_start_time  = 0;
            p_service_events_info->event_start_day = nds_time_now.mjd;
        }
#if defined (FEATURE_UNIFIED_PROFILE_SUPPORT)
    }
#endif
#endif


    cdb_event.start_day = p_service_events_info->event_start_day;
    cdb_event.table_type = CAL_IP_EIT_SCHEDULE;
    cdb_event.norm_event.event_id = p_service_events_info->event_id;
    cdb_event.norm_event.free_ca_mode = p_service_events_info->free_ca_mode;
    cdb_event.norm_event.start_time = p_service_events_info->event_start_time;
#ifdef NO_DURATION_ROUNDING
    cdb_event.norm_event.duration_rating = (p_service_events_info.duration / DIS_DURATION_OFFSET);
#else
    cdb_event.norm_event.duration_rating = p_service_events_info->event_duration;
#endif
    cdb_event.norm_event.duration_rating <<= DIS_DURATION_SHIFT;
    cdb_event.norm_event.duration_rating += (p_service_events_info->event_rating & DIS_RATING_MASK);
    cdb_event.norm_event.genre = p_service_events_info->event_genre;
    cdb_event.norm_event.content = p_service_events_info->event_content;
    cdb_event.shrt_event_info.name = p_service_events_info->event_name; //memcpy to be done

    cdb_event.shrt_event_info.name_length = p_service_events_info->event_title_length;
    cdb_event.shrt_event_info.synopsis = p_service_events_info->synopsis_mem_block.ptr;/* need to check if it include string terminator */
    cdb_event.shrt_event_info.synopsis_length = p_service_events_info->synopsis_length;/*does it include string terminator */

    memcpy(cdb_event.content_id,p_service_events_info->content_id,strlen((const char*)p_service_events_info->content_id)+1);
    memcpy(cdb_event.instance_id,p_service_events_info->instance_id,strlen((const char*)p_service_events_info->instance_id)+1);


    /* Deletion and Renaming of EventDBs should strictly in only one place
     * either DistillSection of DVB or Inband CAL Response.
     * Projects that receive event info via DVB DistillSection shall _NOT_
     * define IP_CMDC_EIT_CLIENT
     */
#ifdef IP_CMDC_EIT_CLIENT
#if defined (FEATURE_UNIFIED_PROFILE_SUPPORT)
    if ( IPMC_OTT_MODE == installation_mode)
    {
#endif
        if (0 != eit_start_day)
        {
            /* Day Change */
            if ( (nds_time_now.mjd != 0U) &&
                 (nds_time_curr_day.mjd != nds_time_now.mjd))
            {
                nds_time_curr_day.mjd = nds_time_now.mjd;

                /* Check for 21 days wrap */
                if ( (nds_time_now.mjd - eit_start_day) > DBE_MAX_EVENT_DURATION_OFFSET)
                {
                    EIT_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "CalStoreEventInCDB",
                            "MAX event duration offset reached and delete all DBs"));

                    if (OK != CDB_CCI_DeleteAllEventDBs( ))
                    {
                        EIT_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "Validate_And_AddSectionCRCInfoToDB",
                            "CDB_CCI_DeleteAllEventDBs() failed"));
                    }
                }
                else
                {
                    CDB_CCI_RenameAllDBs( );

                    /* New day rename all DB and update CRC db */
                    EIT_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "CalStoreEventInCDB",
                        "New Day mjd %lu mutc %lu",
                        nds_time_now.mjd, nds_time_now.mutc));
                }
            }
        }
#if defined (FEATURE_UNIFIED_PROFILE_SUPPORT)
    }
#endif
#endif

    /* event_day takes a val of 0-6
     * Assumptions
     * 1. Inband-EIT will always be requested for MAX 0-3 days
     *      and hence subtable_start_day will be current_day
     * 2. OOB-EIT(4-6 days) will _NOT_ use this interface
     *      for storing info in EventDB.
     */
    cdb_event.event_day = p_service_events_info->event_start_day - nds_time_now.mjd;
    memset(content,0,255);

    (void) Cal_GetServiceDeliveryType(&serv_ref, &delivery_type);
    FormatContentDataForCAL(p_service_events_info,&content[0],delivery_type);

    cdb_event.media_obj_length = p_service_events_info->media_obj_length;
    cdb_event.media_obj = p_service_events_info->media_obj;
    cdb_event.source = SOURCE_IP;

    status = CDB_CCI_StoreEvent(serv_ref, days, nds_time_now.mjd, &cdb_event, &content[0]);

    if (p_service_events_info->media_obj)
    {
        DP_Free(p_service_events_info->media_obj);
        p_service_events_info->media_obj = NULL;
    }
    /* Releasing the synopsis memory.*/
    if (p_service_events_info->synopsis_mem_block.ptr != NULL)
    {
        ReleaseMemory(&p_service_events_info->synopsis_mem_block);
    }
    return status;
}

#endif

/*******************************************************************************
 *
 *  Function Name : CDB_CCI_StoreEvent
 *  Description   : to store the normal event information in to cdb
 *
 *  Parameters    : serv_ref            service reference
 *                  days                EIT SC number of days
 *                  subtable_start_date start date of subtable
 *                  normal_event        event information
 *                  content             content data
 *
 *  Changes       : none
 *  Returns       : STATUS
 *
 ******************************************************************************/

STATUS CDB_CCI_StoreEvent(SERVICE_REF serv_ref, EIT_SCHED_DAYS days, USHORT subtable_start_date, CDB_NORMAL_EVENT_INFO *normal_event, UBYTE *content)
{
    STATUS                  status = OK;
    STATUS                  synop_status = NOT_OK;
    CDB_EVENT_TABLE_DATA    data;
    UBYTE                   bit = CDB_INVALID_BYTE;
    UBYTE                   db_day = CDB_INVALID_DBDAY;
    USHORT                  schema_extra_info;
    ULONG                   eit_start_day;

    if (OK != (status = DBE_GetEITStartDay(&eit_start_day)))
    {
        CDB_ERR((CORE_SEVERITY_NONE, INS_FILE_LINE, "CDB_CCI_StoreEvent", "DBE_GetEITStartDay() failed"));
        status = NOT_OK;
    }
    if (f_cdb_ctrl.days_of_ei_to_store == 0)
    {
        CDB_ERR((CORE_SEVERITY_NONE, INS_FILE_LINE, "CDB_CCI_StoreEvent", "Not yet configured!"));
        status = NOT_OK;
    }
    /* check for data insertion state */
    if ((status == OK)
         && (CDBGetDBAccessState() == TRUE))
    {
        DBE_AcquireDBAccess(DBC_DB_ACCESS_TYPE_WRITE);

        if((normal_event->event_day < f_cdb_ctrl.days_of_ei_to_store)
            && ((f_cdb_ctrl.is_db_dropped == FALSE)
            || (normal_event->event_day <= f_cdb_ctrl.day_indx_with_ei)))
        {
            memset (&data, 0, sizeof (CDB_EVENT_TABLE_DATA));

            /* Set service reference */
            data.db_service_ref = &serv_ref;

            status = CDB_CC_ConvertToSchemaData(normal_event, content, &data);

            /* Get actual day where schema shall store the data */
            db_day = (UBYTE)(f_cdb_ctrl.schema_methods->CDB_GetDBDay(
                                    normal_event->event_day,
                                    subtable_start_date,
                                    &data,
                                    &schema_extra_info));

            /* Check performed one more time to see if actual database where
             * event would be stored is not dropped; store only if that
             * database is not dropped */
            if ( (status == OK) &&
                 ( (f_cdb_ctrl.is_db_dropped == FALSE) ||
                   (db_day <= f_cdb_ctrl.day_indx_with_ei) ) )
            {
                /* check whether synopsis can be stored for this day or not. */
                if ((f_cdb_ctrl.is_synop_dropped == FALSE)
                    || (db_day <= f_cdb_ctrl.day_indx_with_synop))
                {
                    synop_status = CDB_CC_ConvertToSchemaSynopsisData(normal_event, content, &data);
                }

                data.table_type = normal_event->table_type;
                data.source = normal_event->source;

                status = f_cdb_ctrl.schema_methods->CDB_StoreEvent(subtable_start_date, bit, normal_event->event_day, &data);
                if (status == OK)
                {
                    /* Update the highest day of si stored in db */
                    if (f_cdb_ctrl.day_indx_with_ei < db_day)
                    {
                        f_cdb_ctrl.day_indx_with_ei = db_day;
                    }

                    /* Update the highest day of synopsis stored in db */
                    if (synop_status == OK
                        && (f_cdb_ctrl.day_indx_with_synop < db_day))
                    {
                        f_cdb_ctrl.day_indx_with_synop = db_day;
                    }

                    /* Update the largest db size */
                    CDB_CC_UpdateLargestDB(db_day);

                    DBE_ReleaseDBAccess(DBC_DB_ACCESS_TYPE_WRITE);

                    CDB_CC_IsMemoryRecoveryRequired();

                    DBE_AcquireDBAccess(DBC_DB_ACCESS_TYPE_WRITE);
                }
            }
        }
        else
        {
            /*
             * CQ963006
             * EITSC Timesout if the schedule day depth configured in CDB,
             * is less than that of the actually transmitted days info.
             * Since we retun OK from here, the SECTION_ACQUIRED bit field
             * for this particular section will be reset.
             */
            status = OK;
        }
        DBE_ReleaseDBAccess(DBC_DB_ACCESS_TYPE_WRITE);
    }
    else
    {
        status = NOT_OK;
    }

    if (status != OK)
    {
        CDB_ERR((CORE_SEVERITY_NONE, INS_FILE_LINE, "CDB_CCI_StoreEvent", "FAILED with %u", status));
        status = NOT_OK;
    }
    else
    {
#ifdef ENABLE_CDB_DIAG
        ++f_cdb_diag.events_added_by_serv[data.service_ref_index];
        ++f_cdb_diag.serv_ei_diag[data.service_ref_index][db_day / 4].num_events;
        ++f_cdb_diag.events_added_by_day[db_day];
        f_cdb_diag.serv_ei_diag[data.service_ref_index][days].start_date = subtable_start_date;
        f_cdb_diag.serv_ei_diag[data.service_ref_index][db_day  / 4].last_updated  = OSTimeGet();
#endif  /*ENABLE_CDB_DIAG */

    }

    return status;
}


/*******************************************************************************
 *
 *  Function Name : CDB_CCI_NewVersion
 *  Description   : to inform CDB that new version arrived fro this service
 *
 *  Parameters    : serv_ref            service reference
 *                  subtable_days       EIT Subtable no
 *                  start_date          start date of subtable
 *
 *  Changes       : none
 *  Returns       : STATUS
 *
 ******************************************************************************/

STATUS CDB_CCI_NewVersion(SERVICE_REF* serv_ref, EIT_SCHED_DAYS subtable_days, USHORT start_date)
{
    STATUS status = OK;

    if(serv_ref)
    {
        DBS_DB_GetAndUpdateLoadingStage(*serv_ref, (ULONG)EIT_SCHED);
    }
    else
    {
        status = NOT_OK;
    }

    return status;
}

/*******************************************************************************
 *
 *  Function Name : CDB_CCI_NewVersionPF
 *  Description   : to inform CDB that new version PF arrived fro this service
 *
 *  Parameters    : serv_ref            service reference
 *                  subtable_days       EIT Subtable no
 *                  start_date          start date of subtable
 *
 *  Changes       : none
 *  Returns       : STATUS
 *
 ******************************************************************************/

STATUS CDB_CCI_NewVersionPF(SERVICE_REF* serv_ref, EIT_SCHED_DAYS subtable_days, USHORT start_date)
{
    STATUS status = OK;

    if(serv_ref != NULL)
    {
        DBS_DB_GetAndUpdateLoadingStage(*serv_ref, (ULONG)EIT_PF);

        /* Version over version update; delete incomplete secondary data */
        CDB_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "CDB_CCI_NewVersionPF", " for serv(0x%X, 0x%X, 0x%X), subtabledays[%d]",
                serv_ref->original_network_id,
                serv_ref->transport_stream_id,
                serv_ref->service_id,
                subtable_days));
    }
    else
    {
        status = NOT_OK;
    }

    return status;
}

/*******************************************************************************
 *
 *  Function Name : CDB_CCI_GetGridWindowInBandEvents
 *  Description   : to get list of events information within particular duration  from CDB proggrid schema
 *
 *  Parameters    :IN grid_flags
 *                      : IN *grid_req
 *
 *  Changes       : *grid_resp
 *  Returns       : status
 *
 ******************************************************************************/
STATUS CDB_CCI_GetGridWindowInBandEvents(
                                UBYTE           grid_flags,
                                GRID_WINDOW_REQ     *grid_req,
                                GRID_WINDOW_RESP    *grid_resp)
{
    CDB_PG_EVENT_SEARCH   input;
    CDB_GRID_WINDOW       payload;
    GRID_SERVICE_INFO   *p_grid_resp_serv = NULL;
    STATUS      status = NOT_OK;
    UBYTE       run;

    CDB_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "CDB_CCI_GetGridWindowInBandEvents",
                    "entry(mjd %u mutc %u)",
                    grid_req->start_date_time.mjd,
                    grid_req->start_date_time.mutc));

    if (CDBGetDBAccessState() == TRUE)
    {
        p_grid_resp_serv = grid_resp->grid_resp_serv;

        if (p_grid_resp_serv != NULL)
        {
            input.start_time         = grid_req->start_date_time.mutc;
            input.callback            = f_cdb_ctrl.schema_methods->CDB_GridWindowInBandEventsCB;
            input.result               = &payload;

            payload.request_end_time = ConvertNdsTimeToTimeStamp(&(grid_req->start_date_time))
                                                                    + grid_req->window_duration;

            for (run = 0; run < grid_resp->num_services; run++)
            {
                p_grid_resp_serv->no_of_events = grid_resp->no_of_events;

                input.num_events    = p_grid_resp_serv->no_of_events;
                input.start_date    = grid_req->start_date_time.mjd;

                payload.grid_req    = grid_req;
                payload.grid_resp   = grid_resp;
                payload.grid_serv   = p_grid_resp_serv;

                status = f_cdb_ctrl.schema_methods->CDB_SelectEvent(&input);

                p_grid_resp_serv->no_of_events = (UBYTE)input.num_events;

                CDB_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "CDB_CCI_GetGridWindowInBandEvents", "Num of events found: %u", p_grid_resp_serv->no_of_events));

                p_grid_resp_serv++;

                if ((status != OK) && (grid_flags & (UBYTE)GRID_FLAG_OUT_OF_BAND)&&
                ((grid_flags & (UBYTE)GRID_FLAG_SYNC)
                || (grid_flags & (UBYTE)GRID_FLAG_ASYNC)))
                {
                    break;
                }
            }
        }
        else
        {
            status = (STATUS)E_CDB_BAD_PARAMETER;
        }
    }
    else
    {
        status = (STATUS)E_CDB_ACCESS_NOT_ALLOWED;
    }

    if(status != OK)
    {
        CDB_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "CDB_CCI_GetGridWindowInBandEvents", "Failed return status %u", status));
        status = NOT_OK;
    }
    return status;
}



/*******************************************************************************
 *
 *  Function Name : CDB_EI_SchEventServiceGroup
 *  Description   : to get a list of event information from CDB program grid schema
 *
 *  Parameters    : service_reference   service reference
 *                  max_size            maximum length of event name
 *                  grid_event          buffer to store event info
 *                  num_events          number of events to be stored
 *  Changes       : none
 *  Returns       : STATUS
 *
 ******************************************************************************/
STATUS CDB_CCI_SchEventServiceGroup(SERVICE_REF *service_reference,
                            UBYTE max_event_name_length,
                            GENRE_SCH_GRID_EVENT *grid_event,
                            UBYTE *num_events)
{
    CDB_SCH_GRID_EVENT  payload;
    CDB_PG_EVENT_SEARCH event_search;
    STATUS              status = ERROR;

    CDB_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "CDB_CCI_SchEventServiceGroup", "entry(<0x%X,0x%X,0x%X> s_date %u s_time %u), events asked for(%d)",
            service_reference->original_network_id,
            service_reference->transport_stream_id,
            service_reference->service_id,
            grid_event->event_start_day,
            grid_event->event_start_time,
            *num_events));

    if (CDBGetDBAccessState() == TRUE)
    {
        payload.grid_event  = grid_event;
        payload.num_events  = *num_events;
        payload.max_event_name_length    = max_event_name_length;

        event_search.num_events = *num_events;
        event_search.result     = (void*)&payload;
        event_search.start_date =  grid_event->event_start_day;
        event_search.start_time = grid_event->event_start_time;
        event_search.callback   = f_cdb_ctrl.schema_methods->CDB_GridEventCB;

        status = f_cdb_ctrl.schema_methods->CDB_SelectEvent(&event_search);

        *num_events = (UBYTE)event_search.num_events;

        if (*num_events == 0)
        {
            status = (STATUS)E_CDB_NOT_AVAILABLE;
        }
        else
        {
            status = OK;
        }
    }
    else
    {
        *num_events = 0;
        status = (STATUS)E_CDB_ACCESS_NOT_ALLOWED;
    }

    if(OK != status)
    {
        CDB_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "CDB_CCI_SchEventServiceGroup", "Failed return status %u", status));
        status = ConvertCDBErrorToCORE(status);
    }
    else
    {
        CDB_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "CDB_CCI_SchEventServiceGroup", "events found:%d ", *num_events));
    }

    return status;
}

/*******************************************************************************
 *
 *  Function Name : CDB_EI_SchGetEventInfoForEventIdList
 *  Description   : to get a list of event information from CDB program grid schema
 *
 *  Parameters    : event_id_list       list of event ids
 *                  num_events          no of events to be searched
 *                  service_ref         service reference
 *                  max_size            maximum length of event name
 *  Changes       : none
 *  Returns       : STATUS
 *
 ******************************************************************************/
STATUS CDB_CCI_SchGetEventInfoForEventIdList(USHORT *event_id_list,
                                        USHORT *num_events,
                                        SERVICE_REF *service_ref,
                                        GENRE_SCH_GRID_EVENT *event_info_list,
                                        UBYTE   max_event_name_length)
{
    CDB_PG_EVENT_ID_SEARCH      event_desc;

    CDB_SCH_GRID_EVENT  payload;
    USHORT              event_index;
    USHORT              result;
    STATUS              status = NOT_OK;

    result  = 0;

    if (CDBGetDBAccessState() == TRUE)
    {
        for (event_index = 0; event_index < *num_events; event_index++)
        {
            payload.grid_event  = event_info_list;
            payload.max_event_name_length    = max_event_name_length;
            payload.num_events  = 1;

            event_desc.callback         = f_cdb_ctrl.schema_methods->CDB_GridEventCB;
            event_desc.result           = &payload;
            event_desc.query_fields     = CDB_Q_EVT_SYN;
            event_desc.event_id         = event_id_list[event_index];

            status = f_cdb_ctrl.schema_methods->CDB_SelectEventByID(&event_desc);
            if (status == OK)
            {
                result++;
                event_info_list++;
            }
        }

        if (result > 0)
        {
            status = OK;
        }
    }
    else
    {
        status = (STATUS)E_CDB_ACCESS_NOT_ALLOWED;
    }

    *num_events = result;

    if(OK != status)
    {
        CDB_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "CDB_CCI_SchGetEventInfoForEventIdList", "Failed return status %u", status));
        status = NOT_OK;
    }
    return status;
}


/*******************************************************************************
 *
 *  Function Name : CDB_CCI_SchEventDescription
 *  Description   : to get an event description from CDB program grid schema
 *
 *  Parameters    : dvb_event_ref       event reference
 *                  event_description   buffer to store event desc
 *                  max_size            maximum length of event desc
 *  Changes       : none
 *  Returns       : STATUS
 *
 ******************************************************************************/
STATUS CDB_CCI_SchEventDescription(const DVB_EVENT_REF *dvb_event_ref,
                                                                            UBYTE *event_description,
                                                                            UBYTE *max_size)
{
    CDB_PG_EVENT_ID_SEARCH  event_desc;
    CDB_SCH_EVENT_DESC      payload = {0};
    STATUS                  status = NOT_OK;
    SERVICE_REF             serv_ref;

    if (CDBGetDBAccessState() == TRUE)
    {
        serv_ref.service_id = dvb_event_ref->service_id;
        serv_ref.transport_stream_id    = dvb_event_ref->transport_stream_id;
        serv_ref.original_network_id    = dvb_event_ref->original_network_id;

        payload.event_description   = event_description;
        payload.max_length            = *max_size;

        event_desc.callback         = f_cdb_ctrl.schema_methods->CDB_EventDescriptionCB;
        event_desc.query_fields     = CDB_Q_EVT_SYN;
        event_desc.result           = &payload;
        event_desc.event_id         = dvb_event_ref->event_id;

        status = f_cdb_ctrl.schema_methods->CDB_SelectEventByID(&event_desc);
    }
    else
    {
        status = (STATUS)E_CDB_ACCESS_NOT_ALLOWED;
    }

    if (status != OK)
    {
        CDB_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "CDB_CCI_SchEventDescription", "Failed return status %u", status));
        status = NOT_OK;
        *max_size = 0;
    }
    else
    {
        *max_size = (UBYTE)payload.max_length;
    }

    return status;
}

/*******************************************************************************
 *
 *  Function Name : CDB_EI_GetSchEpgInformation
 *  Description   : to get a list of event epg info from CDB program grid schema
 *
 *  Parameters    : serv_ref            service reference
 *                  event_id            event id
 *                  epg_info            buffer to store epg info
 *                  epg_info_length     epg info length to store
 *  Changes       : none
 *  Returns       : STATUS
 *
 ******************************************************************************/
STATUS CDB_CCI_GetSchEpgInformation(SERVICE_REF *serv_ref, USHORT event_id, UBYTE *epg_info, UBYTE epg_info_length)
{
    CDB_PG_EVENT_ID_SEARCH  event_desc;
    STATUS                  status = NOT_OK;

    epg_info_length = epg_info_length;

    if (CDBGetDBAccessState() == TRUE)
    {
        event_desc.callback         = f_cdb_ctrl.schema_methods->CDB_PgEpgInformationCB;
        event_desc.result           = epg_info;
        event_desc.event_id         = event_id;
        event_desc.query_fields   = CDB_Q_EVT_SYN;

        status = f_cdb_ctrl.schema_methods->CDB_SelectEventByID(&event_desc);
    }
    else
    {
        status = (STATUS)E_CDB_ACCESS_NOT_ALLOWED;
    }

    if(status != OK)
    {
        CDB_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "CDB_CCI_GetSchEpgInformation", "Failed return status %u", status));
        status = NOT_OK;
    }
    return status;
}


#ifdef DVB_EXTENDED_INFO_SUPPORT

/*******************************************************************************
 *
 *  Function Name : CDB_CCI_SchExtendedEventDescription
 *  Description   : to get an extended event description from CDB program grid extended schema
 *
 *  Parameters    : dvb_event_ref       event reference
 *                  event_description   buffer to store event desc
 *                  max_size            maximum length of event desc
 *  Changes       : none
 *  Returns       : STATUS
 *
 ******************************************************************************/
STATUS CDB_CCI_SchExtendedEventDescription(const DVB_EVENT_REF *dvb_event_ref, UBYTE *event_description, USHORT *max_length)
{
    CDB_PG_EVENT_ID_SEARCH  event_desc;
    CDB_SCH_EVENT_DESC            payload = {0};
    STATUS                        status = NOT_OK;
    SERVICE_REF                   serv_ref;

    if (CDBGetDBAccessState() == TRUE)
    {
        serv_ref.service_id = dvb_event_ref->service_id;
        serv_ref.transport_stream_id    = dvb_event_ref->transport_stream_id;
        serv_ref.original_network_id    = dvb_event_ref->original_network_id;

        payload.event_description   = event_description;
        payload.max_length            = *max_length;

        event_desc.callback         = f_cdb_ctrl.schema_methods->CDB_ExtendedEventDescriptionCB;
        event_desc.query_fields     = CDB_Q_EVT_EXTSYN;
        event_desc.result           = &payload;
        event_desc.event_id         = dvb_event_ref->event_id;

        status = f_cdb_ctrl.schema_methods->CDB_SelectEventByID(&event_desc);
    }
    else
    {
        status = (STATUS)E_CDB_ACCESS_NOT_ALLOWED;
    }

    if (status != OK)
    {
        CDB_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "CDB_CCI_SchExtendedEventDescription", "Failed return status %u", status));
        *max_length = 0;
        status = NOT_OK;
    }
    else
    {
        *max_length = (USHORT)payload.max_length;
    }

    return status;
}
#endif /* DVB_EXTENDED_INFO_SUPPORT */


/*******************************************************************************
 *
 *  Function Name : CDB_EI_GetExtendedEventInfo
 *  Description   : to get an extended event information from CDB program grid schema
 *
 *  Parameters    : service_reference   service reference
 *                  event_id            event id
 *                  event_info          buffer to store extended event info
 *  Changes       : none
 *  Returns       : STATUS
 *
 ******************************************************************************/
STATUS CDB_CCI_GetExtendedEventInfo(SERVICE_REF *service_reference,
                                USHORT event_id,
                                EXTENDED_EVENT_INFO *event_info)
{
    CDB_PG_EVENT_ID_SEARCH      event_desc;
    STATUS                      status = NOT_OK;


    if (CDBGetDBAccessState() == TRUE)
    {
        event_desc.callback         = f_cdb_ctrl.schema_methods->CDB_ExtendedEventInfoCB;
        event_desc.result           = event_info;
        event_desc.query_fields = CDB_Q_EVT_SYN;
        event_desc.event_id         = event_id;

        status = f_cdb_ctrl.schema_methods->CDB_SelectEventByID(&event_desc);
    }
    else
    {
        status = (STATUS)E_CDB_ACCESS_NOT_ALLOWED;
    }

    if(status != OK)
    {
        CDB_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "CDB_CCI_GetExtendedEventInfo", "Failed return status %u", status));
        status = NOT_OK;
    }
    return status;
}

/*******************************************************************************
 *
 *  Function Name : CDB_EI_GetExtendedCRIDInfo
 *  Description   : to get extended crid information from CDB program grid schema
 *
 *  Parameters    : dvb_event_ref       event reference
 *                  data_in_ex_info     buffer to store crid info
 *  Changes       : none
 *  Returns       : STATUS
 *
 ******************************************************************************/
STATUS CDB_CCI_GetExtendedCRIDInfo(DVB_EVENT_REF *dvb_event_ref, DATA_IN_EX_INFO *data_in_ex_info)
{
    CDB_PG_EVENT_ID_SEARCH  event_desc;
    STATUS                  status = NOT_OK;
    SERVICE_REF             serv_ref;

    if (CDBGetDBAccessState() == TRUE)
    {
        serv_ref.service_id = dvb_event_ref->service_id;
        serv_ref.transport_stream_id    = dvb_event_ref->transport_stream_id;
        serv_ref.original_network_id    = dvb_event_ref->original_network_id;

        event_desc.callback         = f_cdb_ctrl.schema_methods->CDB_ExtendedCRIDInfoCB;
        event_desc.result           = data_in_ex_info;
        event_desc.event_id         = dvb_event_ref->event_id;
        event_desc.query_fields   =     CDB_Q_EVT_SYN;

        status = f_cdb_ctrl.schema_methods->CDB_SelectEventByID(&event_desc);
    }
    else
    {
        status = (STATUS)E_CDB_ACCESS_NOT_ALLOWED;
    }
    if(status != OK)
    {
        CDB_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "CDB_CCI_GetExtendedCRIDInfo", "Failed return status %u", status));
        status = NOT_OK;
    }
    return status;
}

/*******************************************************************************
 *
 *  Function Name : CDB_EI_SchGetEventRecordReplayAccessInfo
 *  Description   : to get the event record replay access info
 *
 *  Parameters    : event_ref           event reference
 *                  access_info         buffer to store access information
 *  Changes       : none
 *  Returns       : STATUS
 *
 ******************************************************************************/
STATUS CDB_CCI_SchGetEventRecordReplayAccessInfo(DVB_EVENT_REF *event_ref, UBYTE *access_info, UBYTE num_bytes)
{
#ifdef SERIES_LINK
    CDB_PG_EVENT_ID_SEARCH      event_desc;
    STATUS                      status = NOT_OK;
    SERVICE_REF                 serv_ref;
    CDB_PG_REC_REPLAY_DESC_INFO access_info_bytes = {0};

    if (CDBGetDBAccessState() == TRUE)
    {
        serv_ref.service_id            = event_ref->service_id;
        serv_ref.transport_stream_id   = event_ref->transport_stream_id;
        serv_ref.original_network_id   = event_ref->original_network_id;
        access_info_bytes.access_info  = access_info;
        access_info_bytes.num_bytes    = num_bytes;

        event_desc.callback         = f_cdb_ctrl.schema_methods->CDB_EventRecordReplayAccessInfoCB;
        event_desc.result           = (void*)&access_info_bytes;
        event_desc.event_id         = event_ref->event_id;
        event_desc.query_fields     = CDB_Q_EVT_SYN;

        status = f_cdb_ctrl.schema_methods->CDB_SelectEventByID(&event_desc);
    }
    else
    {
        status = (STATUS)E_CDB_ACCESS_NOT_ALLOWED;
    }

    if(status != OK)
    {
        CDB_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "CDB_CCI_SchGetEventRecordReplayAccessInfo", "Failed return status %u", status));
        status = NOT_OK;
    }

    return status;
#else
    return OK;
#endif
}

/*******************************************************************************
 *
 *  Function Name : CDB_EI_GetEventRepeatInfo
 *  Description   : to get the first event info from the time specified
 *
 *  Parameters    : event_ref           event reference
 *                  event_repeat_info   buffer to store event repeat info
 *  Changes       : none
 *  Returns       : STATUS
 *
 ******************************************************************************/
STATUS CDB_CCI_GetEventRepeatInfo(const DVB_EVENT_REF *event_ref, EVENT_REPEAT_INFO *event_repeat_info)
{
#ifdef SERIES_LINK
    CDB_PG_EVENT_ID_SEARCH      event_desc;
    STATUS                      status = NOT_OK;
    SERVICE_REF                 serv_ref;

    if (CDBGetDBAccessState() == TRUE)
    {
        serv_ref.service_id = event_ref->service_id;
        serv_ref.transport_stream_id    = event_ref->transport_stream_id;
        serv_ref.original_network_id    = event_ref->original_network_id;

        event_desc.callback         = f_cdb_ctrl.schema_methods->CDB_EventRecordReplayAccessInfoCB;
        event_desc.result           = event_repeat_info;
        event_desc.event_id         = event_ref->event_id;
        event_desc.query_fields   = CDB_Q_EVT_SYN;
        status = f_cdb_ctrl.schema_methods->CDB_SelectEventByID(&event_desc);
    }
    else
    {
        status = (STATUS)E_CDB_ACCESS_NOT_ALLOWED;
    }
    if(status != OK)
    {
        CDB_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "CDB_CCI_GetEventRepeatInfo", "Failed return status %u", status));
        status = NOT_OK;
    }

    return status;
#else
    return OK;
#endif
}

/*******************************************************************************
 *
 *  Function Name : CDB_EI_SchFirstEventInfo
 *  Description   : to get the first event info from the time specified
 *
 *  Parameters    : serv_ref            service reference
 *                  event_start_time    event start time
 *                  event_data          buffer to store event data
 *  Changes       : none
 *  Returns       : STATUS
 *
 ******************************************************************************/
STATUS CDB_CCI_SchFirstEventInfo(SERVICE_REF *serv_ref, ULONG event_start_time, CR_EVENT_DATA* event_data)
{
#ifdef SERIES_LINK
    STATUS  status = OK;
    CDB_PG_EVENT_SEARCH event_search;
    NDS_TIME            temp_time;
    CDB_EVENT_BY_TIME_SEARCH    result_payload;

    if((serv_ref != NULL) && (event_data != NULL))
    {
        if ((OK == status) && (CDBGetDBAccessState() == TRUE))
        {
            event_data->service_id              = (XUSHORT)(serv_ref->service_id);
            event_data->transport_stream_id     = serv_ref->transport_stream_id;
            event_data->original_network_id     = serv_ref->original_network_id;

            ConvertTimeStampToNdsTime(event_start_time, &temp_time);

            event_search.callback       = f_cdb_ctrl.schema_methods->CDB_EventInfoCB;
            event_search.start_date     = temp_time.mjd;
            event_search.start_time     = temp_time.mutc;
            event_search.num_events     = 1;

            result_payload.prev_event_time_check = FALSE;
            result_payload.result   = event_data;

            event_search.result           = &result_payload;

            status = f_cdb_ctrl.schema_methods->CDB_SelectEvent(&event_search);
            if(event_search.num_events == 0)
            {
                status = NOT_OK;
            }
        }
        else
        {
            status = (STATUS)E_CDB_ACCESS_NOT_ALLOWED;
        }
    }
    else
    {
        status = (STATUS)E_CDB_BAD_PARAMETER;
    }

    if(status != OK)
    {
        CDB_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "CDB_CCI_SchFirstEventInfo", "Failed return status %u", status));
        status = NOT_OK;
    }
    return status;
#else
    return OK;
#endif
}

/*******************************************************************************
 *
 *  Function Name : CDB_EI_SchNextEventInfo
 *  Description   : to get the next event from the current event specified
 *
 *  Parameters    : event_data      to store the next event info.
 *                                  [this has to carry the current event ref]
 *  Changes       : none
 *  Returns       : STATUS
 *
 ******************************************************************************/
STATUS CDB_CCI_SchNextEventInfo(CR_EVENT_DATA* event_data)
{
#ifdef SERIES_LINK
    STATUS  status = NOT_OK;
    CDB_PG_EVENT_SEARCH event_search;
    NDS_TIME            temp_time;
    SERVICE_REF         serv_ref;
    CDB_EVENT_BY_TIME_SEARCH    result_payload;

    if (CDBGetDBAccessState() == TRUE)
    {
        serv_ref.service_id = event_data->service_id;
        serv_ref.transport_stream_id    = event_data->transport_stream_id;
        serv_ref.original_network_id    = event_data->original_network_id;

        result_payload.prev_event_time_check = TRUE;
        result_payload.prev_event_time = event_data->start_time.time;
        result_payload.result   = event_data;

        ConvertTimeStampToNdsTime(event_data->start_time.time, &temp_time);

        /* last event's data - use according to requirement */
        temp_time.mutc += event_data->duration;

        if (temp_time.mutc > END_OF_DAY)
        {
            temp_time.mutc -= END_OF_DAY;
            temp_time.mjd += 1; /* increment day */
        }

        event_search.callback       = f_cdb_ctrl.schema_methods->CDB_EventInfoCB;
        event_search.start_date     = temp_time.mjd;
        event_search.start_time     = temp_time.mutc;
        event_search.num_events     = 1;
        event_search.result           = &result_payload;

        status = f_cdb_ctrl.schema_methods->CDB_SelectEvent(&event_search);
        if(event_search.num_events == 0)
        {
            status = NOT_OK;
        }
    }
    else
    {
        status = (STATUS)E_CDB_ACCESS_NOT_ALLOWED;
    }

    if(status != OK)
    {
        CDB_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "CDB_CCI_SchNextEventInfo", "Failed return status %u", status));
        status = NOT_OK;
    }

    return status;
#else
    return OK;
#endif
}

#if defined(OPPV_IDENTIFIER)
/*******************************************************************************
 *
 *  Function Name : CDB_CCI_SchGetContentIdentifier
 *  Description   : To get a list of event information from CDB program grid schema
 *
 *  Parameters    : service_reference   service reference
 *                  event_id            event id
 *                  content_identifier_type     content identifier type
 *                  content_identifier          buffer to store the content identifier
 *  Changes       : none
 *  Returns       : STATUS
 *
 ******************************************************************************/
STATUS CDB_CCI_SchGetContentIdentifier(SERVICE_REF  *service_ref,
                                    USHORT      event_id,
                                    CONTENT_IDENTIFIER_TYPE content_identifier_type,
                                    CONTENT_IDENTIFIER      *content_identifier)
{
    CDB_CONTENT_IDENTIFIER_SEARCH identifier_search;
    STATUS  status = NOT_OK;

    CDB_PG_EVENT_ID_SEARCH      event_desc;

    identifier_search.identifier_type = content_identifier_type;
    identifier_search.result = content_identifier;

    if (CDBGetDBAccessState() == TRUE)
    {
        event_desc.callback         = f_cdb_ctrl.schema_methods->CDB_ContentIdentifierCB;
        event_desc.event_id         = event_id;
        event_desc.result           = &identifier_search;
        event_desc.query_fields   = CDB_Q_EVT_SYN;

        status = f_cdb_ctrl.schema_methods->CDB_SelectEventByID(&event_desc);
    }
    else
    {
        status = (STATUS)E_CDB_ACCESS_NOT_ALLOWED;
    }

    if(status != OK)
    {
        CDB_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "CDB_CCI_SchGetContentIdentifier", "Failed return status %u", status));
        status = NOT_OK;
    }

    return status;
}
#endif

#ifdef SERIES_LINK
/*******************************************************************************
 *
 *  Function Name : CDB_EI_SchGetSeriesCridInfo
 *  Description   : This function gets the series CRID info.
 *
 *  Parameters    : event_ref   event reference
 *                  crid_info   crid info - series id, upid id
 *  Changes       : none
 *  Returns       : STATUS
 *
 ******************************************************************************/
STATUS CDB_CCI_SchGetSeriesCridInfo(DVB_EVENT_REF *event_ref, CRID_INFO *crid_info)
{
    CDB_PG_EVENT_ID_SEARCH      event_desc;
    STATUS                      status = NOT_OK;
    SERVICE_REF                 serv_ref;

    if (CDBGetDBAccessState() == TRUE)
    {
        serv_ref.service_id = event_ref->service_id;
        serv_ref.transport_stream_id    = event_ref->transport_stream_id;
        serv_ref.original_network_id    = event_ref->original_network_id;

        event_desc.callback         = f_cdb_ctrl.schema_methods->CDB_SeriesCridInfoCB;
        event_desc.result           = crid_info;
        event_desc.event_id         = event_ref->event_id;
        event_desc.query_fields  = CDB_Q_EVT_SYN;

        status = f_cdb_ctrl.schema_methods->CDB_SelectEventByID(&event_desc);
    }
    else
    {
        status = (STATUS)E_CDB_ACCESS_NOT_ALLOWED;
    }

    if(status != OK)
    {
        CDB_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "CDB_CCI_SchGetSeriesCridInfo", "Failed return status %u", status));
        status = NOT_OK;
    }
    return status;
}
#endif
#endif /* !STORE_EITSC_ONLY_IN_CDB */


#ifdef EITSC_FLASH_STORAGE
/*******************************************************************************
 *
 *  Function Name : CDBGetEitDatabaseVersion
 *  Description   : gets the present CDB database version number.
 *                  version number has to be incremented if CDB schema is changed
 *
 *  Parameters    : none
 *  Changes       : none
 *  Returns       : DB version
 *
 ******************************************************************************/
static USHORT CDB_FC_GetEitDatabaseVersion(void)
{
    return (CORE_EITSC_DATABASE_VERSION);
}


/*******************************************************************************
 *
 *  Function Name : CDBPrepareFlashServiceList
 *  Description   : extract service ref from flash, and populate the list
 *
 *  Parameters    : service_ref_p, num_of_services
 *  Changes       : f_flash_service_list
 *  Returns       : STATUS
 *
 ******************************************************************************/
static STATUS CDB_FC_PrepareFlashServiceList(SERVICE_REF *service_ref_p, USHORT num_of_services)
{
    USHORT indx;
    USHORT num_of_serv_to_copy;

    f_cdb_flash_ctrl.num_serv_in_flash = 0U;

    if(num_of_services > CDB_MAX_CONSOLIDATED_SERVICES)
    {
        num_of_serv_to_copy = CDB_MAX_CONSOLIDATED_SERVICES;
    }
    else
    {
        num_of_serv_to_copy = num_of_services;
    }

    for (indx = 0; indx < num_of_serv_to_copy; indx++)
    {
        (void)memcpy((void *)&f_cdb_flash_ctrl.consolidated_serv_list[indx].serv_ref,
                    (void *)&service_ref_p[indx],
                    sizeof(SERVICE_REF));

        EIT_FLASH_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "CDB_PrepareFlashServiceList",
                            "[indx=%d] Serv_id=0x%x,ts_id=0x%x,nw_id=0x%x",
                            indx,
                            f_cdb_flash_ctrl.consolidated_serv_list[indx].serv_ref.service_id,
                            f_cdb_flash_ctrl.consolidated_serv_list[indx].serv_ref.transport_stream_id,
                            f_cdb_flash_ctrl.consolidated_serv_list[indx].serv_ref.original_network_id));

        f_cdb_flash_ctrl.consolidated_serv_list[indx].presence   = CDB_SERVICE_IN_FLASH;

        ++f_cdb_flash_ctrl.num_serv_in_flash;
    }

    f_cdb_flash_ctrl.num_of_cons_serv  = f_cdb_flash_ctrl.num_serv_in_flash;

    return OK;
}


/*******************************************************************************
 *
 *  Function Name : CDBDeleteEitscFromFlash
 *  Description   : posts an event to delete eit from the flash
 *
 *  Parameters    : none
 *  Changes       : none
 *  Returns       : STATUS
 *
 ******************************************************************************/
static STATUS CDB_FC_DeleteEitscFromFlash(void)
{
    STATUS status = NOT_OK;

    ULONG               response_event;
    CDB_PL_SYNC_RETURN  sync_response;

    sync_response.status = NOT_OK;

    status = OSQEasyPostSyncTimeout(NULL,
                        0,
                        CDB_EV_QUEUE,
                        APP_TASK,
                        CDB_TASK,
                        CDB_EV_EITSC_DELETE_DATA,
                        &response_event,
                        &sync_response,
                        sizeof (sync_response),
                        OS_NO_TIMEOUT);

    if (status != OK)
    {
        CDB_ERR((CORE_SEVERITY_NONE, INS_FILE_LINE, "CDBDeleteEitscFromFlash", "Posting Event Failed %u",status));
        status = NOT_OK;
    }
    else
    {
        status = sync_response.status;
    }

    CDB_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,"CDBDeleteEitscFromFlash",
        "posting CDB_EV_EITSC_DELETE_DATA to CDB task,status=%d", status));

    return status;
}

/*******************************************************************************
 *
 *  Function Name : CDBGetServiceListFromFlash
 *  Description   : get service ref from flash, and populate the list
 *
 *  Parameters    : none
 *  Changes       : none
 *  Returns       : STATUS
 *
 ******************************************************************************/
static STATUS CDB_FC_GetServiceListFromFlash(void)
{
    ULONG   file_id;
    ULONG   length=0;
    ULONG   checksum = 0;
    STATUS  ret_status = NOT_OK;
    FFS_ERROR   ffs_status;
    SERVICE_REF *serlist_store = NULL;
    FLASH_EIT_HEADER eit_header = {{0}};

    CDB_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,"CDBGetServiceListFromFlash", "Entry"));

    ffs_status = COREFFS_Open( (UBYTE *)CDB_FLASH_STORAGE_INFO_FILE_NAME, O_RDONLY, 0, FALSE, &file_id, 0 );

    if ( ffs_status == FFS_ERR_OK )
    {
        /*read eit flash header*/
        length = sizeof(FLASH_EIT_HEADER);

        ffs_status = COREFFS_Read(file_id, 0, (UBYTE *)&eit_header, &length);
        if ( ffs_status == FFS_ERR_OK )
        {
            length = eit_header.num_of_services * sizeof(SERVICE_REF);

            /*allocate temp buffer*/
            serlist_store = PseudoMalloc(length);
            if( serlist_store != NULL )
            {
                /*read service ref from flash*/
                ffs_status = COREFFS_Read( file_id, sizeof(FLASH_EIT_HEADER), (UBYTE *)&serlist_store[0], &length );
                (void)COREFFS_Close(file_id);
                if(ffs_status == FFS_ERR_OK)
                {
                    ret_status = CDB_CalculateChecksum((UBYTE *)&serlist_store[0], length, &checksum);
                    if(ret_status == OK)
                    {
                        /*If checksum or eit db version or eit db language doesnt match then delete eit from the flash*/
                        if((checksum == eit_header.ser_ref_checksum) &&
                          (CDB_FC_GetEitDatabaseVersion() == eit_header.flash_eit_db_version) &&
                          (GetPreferredStorageLanguage()== eit_header.flash_eit_db_language))
                        {
                            ret_status = CDB_FC_PrepareFlashServiceList(serlist_store, eit_header.num_of_services);
                        }
                        else
                        {
                            CDB_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,"CDBGetServiceListFromFlash",
                                            "EIT flash file is corrupted or software version not matched"));

                            (void)CDB_FC_DeleteEitscFromFlash();

                            ret_status = NOT_OK;
                        }
                    }
                }
                /*free the buffer*/
                PseudoFree(serlist_store);
            }
        }
    }

    CDB_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,"CDBGetServiceListFromFlash",
                                                        "ret_status=%d",ret_status));
    return ret_status;
}

static void CDB_FC_Init(void)
{
    f_cdb_flash_ctrl.loaded_from_flash  = FALSE;
}

/*******************************************************************************
 *
 *  Function Name : CDBRemoveEitDataFromFlash
 *  Description   : Delete all the eit files and service ref files from the flash
 *
 *  Parameters    : none
 *  Changes       : none
 *  Returns       : STATUS
 *
 ******************************************************************************/
STATUS CDB_FC_RemoveEitDataFromFlash(void)
{
    UBYTE file_name[CDB_DB_FILE_NAME_MAX_LENGTH + 1];
    FFS_ERROR   ffs_error;
    USHORT      indx;

    /* Delete service ref file and day wise flash files here */
    ffs_error = COREFFS_Delete((UBYTE *)CDB_FLASH_STORAGE_INFO_FILE_NAME);
    if (ffs_error)
    {
        CDB_ERR((CORE_SEVERITY_NONE, INS_FILE_LINE, "CDBRemoveEitDataFromFlash", "ffs_error=%d", ffs_error));
    }

    for (indx = 0 ; indx < CDB_NUM_EIT_FLASH_STORAGE_DAYS; indx++)
    {
        (void)sprintf((char *)file_name, (const char *)"%s%d.%s", CDB_FLASH_FILE_PREFIX, indx, CDB_FLASH_FILE_NAME_EXTN);

        ffs_error = COREFFS_Delete(file_name);
        if (ffs_error)
        {
            CDB_ERR((CORE_SEVERITY_NONE, INS_FILE_LINE, "CDBRemoveEitDataFromFlash", "ffs_error=%d",ffs_error));
        }
    }

    /*reset the size of EIT data stored in flash*/
    f_cdb_flash_ctrl.used_flash_size    = 0;

    return OK;
}

/*******************************************************************************
 *
 *  Function Name : CDBSendEitscAcqStopRequest
 *  Description   : posts event to DBM to stop eit aquisition
 *
 *  Parameters    : payload
 *  Changes       : none
 *  Returns       : STATUS
 *
 ******************************************************************************/
STATUS CDBSendEitscAcqStopRequest(CDB_PL_EITSC_AQUISITION_STOPPED *payload)
{
    STATUS status = NOT_OK;

    CDB_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,"CDBSendEitscAcqStopRequest","%s",
            (payload->eitsc_oper)?"EIT_STORE_IN_FLASH":"EIT_LOAD_FROM_FLASH"));

    status = OSQEasyPost(payload,
                        sizeof(CDB_PL_EITSC_AQUISITION_STOPPED),
                        DBM_EV_QUEUE,
                        CDB_TASK,
                        DBM_TASK,
                        DBM_EV_EITSC_STOP_ACQUIRE);
    return status;
}

/*******************************************************************************
 *
 *  Function Name : CDB_FC_InitLoadStagenPrimDataBitForServices
 *  Description   : posts event to DBM to stop eit aquisition
 *
 *  Parameters    : payload
 *  Changes       : none
 *  Returns       : STATUS
 *
 ******************************************************************************/
static void CDB_FC_InitLoadStagenPrimDataBitForServices(UBYTE num_of_days_loaded)
{
    USHORT serv_index = CDB_INVALID_ID;
    USHORT subtbl_indx = 0;
    USHORT subtables_loaded = 0;

    if(num_of_days_loaded > 0)
    {
        subtables_loaded = (num_of_days_loaded %4) ? (num_of_days_loaded/4) + 1
                                                    :(num_of_days_loaded/4);

        for(subtbl_indx = 0; subtbl_indx < subtables_loaded; subtbl_indx++)
        {
            for (serv_index = 0; serv_index < f_cdb_total_no_of_serv; serv_index++)
            {
                /*NOTE! Using EIT_SCHED_DAYS enum limits the number of subtables. In case more than 8 days of
                storage are required, need to extend this enum as well*/
                DBS_DB_SetLoadingStage(serv_index, (EIT_SCHED_DAYS)subtbl_indx, CDB_LD_SUBTABLE_COMPLETE);
            }
        }
    }
}


/*******************************************************************************
 *
 *  Function Name : CDBGetEitFromFlash
 *  Description   : Load EIT SC shored in Flash into CDB.
 *
 *  Parameters    :
 *  Changes       : none
 *  Returns       : STATUS
 *
 ******************************************************************************/
static STATUS CDB_FC_GetEitFromFlash(void)
{
    USHORT      flash_index;
    UBYTE       day_index = 0;
    USHORT      days_diff;
    NDS_TIME    nds_time;
    STATUS      status = NOT_OK;
    ULONG       file_checksum;
    FLASH_EIT_HEADER    eit_header;
    char        compressed_file[CDB_DB_FILE_NAME_MAX_LENGTH + 1];

    /*
    * Load eit from flash only if current date and time are updated ie.only if Tdt is acquired,
    * the below check is done to make sure that expired eit data is not loaded into RAM database
    */
    status = GetUtcNdsCurrentTime(&nds_time);

    if (status == OK)
    {
        f_cdb_flash_ctrl.loaded_from_flash = TRUE;

        status  = CDB_FC_ReadFlashEITHeader(&eit_header);
        if (status == OK)
        {
            day_index   = 0;
            days_diff   = (nds_time.mjd - eit_header.nds_time.mjd);

            /*TODO: For china headends if flash storage is enabled, this logic is not going to work. */
            /* This will be taken up later*/
            for (flash_index = days_diff; flash_index < CDB_NUM_EIT_FLASH_STORAGE_DAYS; flash_index++)
            {
                sprintf (compressed_file, (const char *)"%s%d.%s", CDB_FLASH_FILE_PREFIX, flash_index, CDB_FLASH_FILE_NAME_EXTN);

                status = CDB_ReadFlashFile((UBYTE *)compressed_file, (UBYTE *)compressed_file);
                if (status == OK)
                {
                    file_checksum = 0;

                    status = CDB_CalculateChecksumForBFSFile((UBYTE *)compressed_file, &file_checksum);

                    if ((status == OK) && (file_checksum == eit_header.eit_checksum[flash_index]))
                    {
                        f_cdb_ctrl.schema_methods->CDB_UpdateDBFile(day_index, compressed_file);
                        ++day_index;
                    }

                    (void)BFS_API_Delete((char *)compressed_file);
                }
            }
        }
        if(status == OK)
        {
            CDB_FC_InitLoadStagenPrimDataBitForServices(day_index);
        }
    }

    return status;
}


/*******************************************************************************
 *
 *  Function Name : CDBSendFlashOperationStatusToApp
 *  Description   : sends flash operation status to application
 *
 *  Parameters    : operation, eitsc_operation_status
 *  Changes       : none
 *  Returns       : STATUS
 *
 ******************************************************************************/
static STATUS CDBSendFlashOperationStatusToApp(EITSC_OPERATION operation, USHORT eitsc_operation_status)
{
    STATUS ret_status = NOT_OK;
    PL_EITSC_FLASH_STATUS payload;

    payload.eit_operation = operation;
    payload.status = eitsc_operation_status;
    ret_status = OSQEasyPost(&payload,
                         sizeof(PL_EITSC_FLASH_STATUS),
                         APP_EV_QUEUE,
                         CDB_TASK,
                         APP_TASK,
                         EV_CDB_EITSC_FLASH_OPERATION_STATUS);

    CDB_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,"CDB_SendFlashOperationStatusToApp",
                "posting EV_CDB_EITSC_FLASH_STATUS to APP task,status=%d",ret_status));

    return ret_status;
}

/*******************************************************************************
 *
 *  Function Name : CDBEitscStoreLoad
 *  Description   : based on the payload load or store in flash is triggered
 *
 *  Parameters    : payload
 *  Changes       : none
 *  Returns       : STATUS
 *
 ******************************************************************************/
static STATUS CDB_FC_EitscStoreLoad(EITSC_OPERATION op)
{
    STATUS status = NOT_OK;

    switch(op)
    {
        case EIT_LOAD_FROM_FLASH:
            status = CDB_FC_GetEitFromFlash();
            break;

        case EIT_STORE_IN_FLASH:
            status = CDB_FC_StoreEitInFlash();
            status = CDBSendFlashOperationStatusToApp(EIT_STORE_IN_FLASH, status);
            break;

        default:
            break;
    }

    return status;
}



/*******************************************************************************
 *
 *  Function Name : CDBUpdateFlashFileChecksum
 *  Description   : to update the checksum (in file header) of a file stored in Flash
 *
 *  Parameters    : day_index, checksum
 *  Changes       : none
 *  Returns       : STATUS
 *
 ******************************************************************************/
static STATUS CDB_FC_UpdateFlashFileChecksum(UBYTE day_index, ULONG checksum)
{
    STATUS  status = NOT_OK;
    FFS_ERROR   ffs_status;
    ULONG       header_length;
    ULONG       file_id;
    FLASH_EIT_HEADER    eit_header;

    ffs_status = COREFFS_Open( (UBYTE *)CDB_FLASH_STORAGE_INFO_FILE_NAME, O_RDWR, 0, FALSE, &file_id, 0 );

    if (ffs_status == FFS_ERR_OK)
    {
        header_length = sizeof (FLASH_EIT_HEADER);

        ffs_status = COREFFS_Read(file_id, 0, (UBYTE *)&eit_header, &header_length);
        eit_header.eit_checksum[day_index] = checksum;

        ffs_status = COREFFS_Write(file_id, 0, (UBYTE *)&eit_header, sizeof(FLASH_EIT_HEADER), 0);

        if (ffs_status == FFS_ERR_OK)
        {
            status = OK;
        }

        ffs_status = COREFFS_Close(file_id);
    }

    return status;
}

/*******************************************************************************
 *
 *  Function Name : CDBReadFlashEITHeader
 *  Description   : reads the eit header from the flash
 *
 *  Parameters    : eit_header
 *  Changes       : none
 *  Returns       : STATUS
 *
 ******************************************************************************/
static STATUS CDB_FC_ReadFlashEITHeader(FLASH_EIT_HEADER *eit_header)
{
    STATUS  status = NOT_OK;

    FFS_ERROR   ffs_status;
    ULONG       header_length;
    ULONG       file_id;

    ffs_status = COREFFS_Open( (UBYTE *)CDB_FLASH_STORAGE_INFO_FILE_NAME, O_RDONLY, 0, FALSE, &file_id, 0);

    if (ffs_status == FFS_ERR_OK)
    {
        header_length = sizeof (FLASH_EIT_HEADER);

        ffs_status = COREFFS_Read(file_id, 0, (UBYTE *)eit_header, &header_length);

        if (ffs_status == FFS_ERR_OK)
        {
            status = OK;
        }

        ffs_status = COREFFS_Close(file_id);
    }

    return status;
}

/*******************************************************************************
 *
 *  Function Name : CDBMarkServiceForDiscard
 *  Description   : Mark the service triplet as invalid and discard the eit for the service.
 *
 *  Parameters    : none
 *  Changes       : none
 *  Returns       : none
 *
 ******************************************************************************/
static void CDB_FC_MarkServiceAndDiscard(void)
{
    USHORT indx;
    USHORT service_index = 0;
    BOOLEAN found = FALSE;
    STATUS status = NOT_OK;

    CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "CDB_FC_MarkServiceAndDiscard", "Entry"));
    for (indx = 0; indx < f_cdb_flash_ctrl.num_of_cons_serv; indx++)
    {
        /* Check the service only in flash */
        if ((f_cdb_flash_ctrl.consolidated_serv_list[indx].presence & CDB_SERVICE_IN_FLASH)&&
            (f_cdb_flash_ctrl.consolidated_serv_list[indx].presence & CDB_SERVICE_READY_TO_DISCARD))
        {
            /*Need to discard eit for the services which are present only in flash*/
            found = CDB_CC_GetServiceIndex(&f_cdb_flash_ctrl.consolidated_serv_list[indx].serv_ref, &service_index);
            if(found == TRUE)
            {
                /*ULive00893993*/
                status = CDB_CCI_DisableService(&f_cdb_service_list[service_index].serv_ref, service_index);

                CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "CDB_FC_MarkServiceAndDiscard",
                    "Discard and set as Invalid(0x%X, 0x%X, 0x%X) status=%d",
                    f_cdb_service_list[service_index].serv_ref.service_id,
                    f_cdb_service_list[service_index].serv_ref.transport_stream_id,
                    f_cdb_service_list[service_index].serv_ref.original_network_id,
                    status));

                f_cdb_service_list[service_index].serv_ref.original_network_id = CDB_SERVICE_PRESENT_IN_FLASH;
                f_cdb_service_list[service_index].serv_ref.transport_stream_id = CDB_SERVICE_PRESENT_IN_FLASH;
                f_cdb_service_list[service_index].serv_ref.service_id = CDB_SERVICE_PRESENT_IN_FLASH;
            }
        }
    }
}

/*******************************************************************************
 *
 *  Function Name : CDBStoreEitInFlash
 *  Description   : stores EIT info and extended eit info in flash
 *
 *  Parameters    : none
 *  Changes       : none
 *  Returns       : STATUS
 *
 ******************************************************************************/
static STATUS CDB_FC_StoreEitInFlash(void)
{
    UBYTE   indx;
    STATUS  status = NOT_OK;
    ULONG   comp_db_size = 0;
    char    comp_db_name [CDB_DB_FILE_NAME_MAX_LENGTH + 1];
    ULONG   file_check_sum;
    UBYTE   days_to_store;
    USHORT serv_index = 0;
    UBYTE   storage_bit[CDB_MAX_NUM_SERVICES][CDB_MAX_EIT_SUBTABLES];

    (void)CDB_FC_RemoveEitDataFromFlash();
    CDB_FC_MarkServiceAndDiscard();

    status = CDB_FC_StoreServiceListHeaderInFlash();
    if (status == OK)
    {

        /* Determine the days of event information can actually be stored */
        days_to_store   = CDB_NUM_EIT_FLASH_STORAGE_DAYS;

        if (f_cdb_ctrl.is_db_dropped == TRUE)
        {
            /*
             * Few days of event information are dropped.
             * So select the minimum of actual days of event information in hand and CDB_NUM_EIT_FLASH_STORAGE_DAYS
             */
            days_to_store = (f_cdb_ctrl.day_indx_with_ei < CDB_NUM_EIT_FLASH_STORAGE_DAYS) ? (f_cdb_ctrl.day_indx_with_ei + 1) : CDB_NUM_EIT_FLASH_STORAGE_DAYS;
        }
        else
        {
            /* Select the minimum of actual days of event information in hand and CDB_NUM_EIT_FLASH_STORAGE_DAYS */
            days_to_store = (f_cdb_ctrl.days_of_ei_to_store < CDB_NUM_EIT_FLASH_STORAGE_DAYS) ? f_cdb_ctrl.days_of_ei_to_store : CDB_NUM_EIT_FLASH_STORAGE_DAYS;
        }

        /*num of days for which eit is to be stored in flash*/
        for (indx = 0; indx < days_to_store; indx++)
        {
            sprintf (comp_db_name, "%s%d.%s", CDB_FLASH_FILE_PREFIX, indx, CDB_FLASH_FILE_NAME_EXTN);

            f_cdb_ctrl.schema_methods->CDB_PrepareDBToStoreInFlash(indx, f_cdb_total_no_of_serv, storage_bit, comp_db_name, &comp_db_size);

            if (f_cdb_flash_ctrl.used_flash_size + comp_db_size <= EIT_MAX_FLASH_MEMORY_ALLOCATED)
            {
                file_check_sum = 0;
                status  = CDB_CalculateChecksumForBFSFile((UBYTE*)comp_db_name, &file_check_sum);

                if (status == OK)
                {
                    (void)CDB_WriteFlashFile((UBYTE*)comp_db_name, (UBYTE*)comp_db_name);
                    (void)CDB_FC_UpdateFlashFileChecksum(indx ,file_check_sum);
                }
                BFS_API_Delete(comp_db_name);
            }
            else
            {
                /* CDB FLASH LIMIT REACHED. */
                BFS_API_Delete(comp_db_name);
                break;
            }
        }
    }

    CDB_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,"CDB_StoreEitInFlash",
                                "storing eit in flash, status=%d", status));

    return status;
}

/*******************************************************************************
 *
 *  Function Name : CDBSendFlashOperationStatusToApp
 *  Description   : sends flash operation status to application
 *
 *  Parameters    : operation, eitsc_operation_status
 *  Changes       : none
 *  Returns       : STATUS
 *
 ******************************************************************************/
static STATUS CDB_FC_StoreServiceListHeaderInFlash(void)
{
    USHORT indx;
    ULONG file_id = 0;
    ULONG file_size = 0;
    STATUS ret_status = NOT_OK;
    FFS_ERROR ffs_status;
    SERVICE_REF *serlist_store = NULL;
    FLASH_EIT_HEADER eit_header = {{0}};

    /*To remove PCLint*/
    eit_header.reserved[0] = 0;

    /* calculate service list file size */
    file_size = (f_cdb_total_no_of_serv * sizeof(SERVICE_REF)) + sizeof(FLASH_EIT_HEADER);

    ffs_status = COREFFS_Open(
                        (UBYTE *)CDB_FLASH_STORAGE_INFO_FILE_NAME,
                        O_RDWR,
                        file_size,
                        TRUE,
                        &file_id,
                        0);

    if (ffs_status == FFS_ERR_OK)
    {
        /*allocate temp buffer*/
        serlist_store = PseudoMalloc(f_cdb_total_no_of_serv * sizeof(SERVICE_REF));

        if (serlist_store != NULL)
        {
            for (indx = 0; indx < f_cdb_total_no_of_serv; indx++)
            {
                serlist_store[indx].service_id = f_cdb_service_list[indx].serv_ref.service_id;
                serlist_store[indx].transport_stream_id = f_cdb_service_list[indx].serv_ref.transport_stream_id;
                serlist_store[indx].original_network_id = f_cdb_service_list[indx].serv_ref.original_network_id;
            }

            ret_status = CDB_CalculateChecksum(
                            (UBYTE *)&serlist_store[0],
                            f_cdb_total_no_of_serv * sizeof(SERVICE_REF),
                            &eit_header.ser_ref_checksum);


            if (ret_status == OK)
            {
                eit_header.num_of_services = f_cdb_total_no_of_serv;
                (void)GetUtcNdsCurrentTime(&eit_header.nds_time);
                eit_header.flash_eit_db_version = CDB_FC_GetEitDatabaseVersion();
                eit_header.flash_eit_db_language = GetPreferredStorageLanguage();

                CDB_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "CDB_StoreServiceListHeaderInFlash",
                                                        "no.of.services=%d,mutc=%d,mjd=%d",
                                                        eit_header.num_of_services,
                                                        eit_header.nds_time.mutc,
                                                        eit_header.nds_time.mjd));

                CDB_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "CDB_StoreServiceListHeaderInFlash",
                                                        "flash db version=%d,language=0x%x,crc=0x%x",
                                                        eit_header.flash_eit_db_version,
                                                        eit_header.flash_eit_db_language,
                                                        eit_header.ser_ref_checksum));


                ffs_status = COREFFS_Write(
                                    file_id,
                                    0,
                                    (UBYTE *)&eit_header,
                                    sizeof(FLASH_EIT_HEADER),
                                    0);


                if (ffs_status == FFS_ERR_OK)
                {
                    ffs_status = COREFFS_Write(
                                        file_id,
                                        sizeof(FLASH_EIT_HEADER),
                                        (const UBYTE *)&serlist_store[0],
                                        sizeof(SERVICE_REF) * f_cdb_total_no_of_serv,
                                        0);
                }

                /* free the temp buffer */
                PseudoFree(serlist_store);

                (void)COREFFS_Close(file_id);
            }
        }
    }

    if (ffs_status == FFS_ERR_OK)
    {
        ret_status = OK;
    }

    CDB_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "CDB_StoreServiceListHeaderInFlash",
            "status=%d", ret_status));


    return ret_status;
}


/*******************************************************************************
 *
 *  Function Name : CDBStoreEitscInFlash
 *  Description   : post an event to store eit in the flash
 *
 *  Parameters    : none
 *  Changes       : none
 *  Returns       : STATUS
 *
 ******************************************************************************/
static STATUS CDB_FC_StoreEitscInFlash(void)
{
    STATUS status = NOT_OK;
    CDB_PL_EITSC_AQUISITION_STOPPED payload;

    payload.halt_on     = CDB_HALT_ON_FLASH_OPERATION;
    payload.eitsc_oper  = EIT_STORE_IN_FLASH;

    status = OSQEasyPost(&payload,
                        sizeof(CDB_PL_EITSC_AQUISITION_STOPPED),
                        CDB_EV_QUEUE,
                        APP_TASK,
                        CDB_TASK,
                        CDB_EV_EITSC_STORE_DATA);

    CDB_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,"CDBStoreEitscInFlash",
                    "posting CDB_EV_EITSC_STORE_DATA to CDB task,status=%d",status));

    return status;
}

/*******************************************************************************
 *
 *  Function Name : CDBPostScheduleMessage
 *  Description   : post schedule message for the modified service list
 *
 *  Parameters    : none
 *  Changes       : none
 *  Returns       : STATUS
 *
 ******************************************************************************/
static STATUS CDBPostScheduleMessage(void)
{
    USHORT serv_index;
    STATUS status = NOT_OK;

    /*
    1. On bootup, seeing the CDB_SERVICE_PRESENT_IN_FLASH for the serivice refs,
        the same service references would be reused.
    2. Services for which eit is not enabled by engine, present in flash are marked
        as ready to discard, so that they can be stored with Invalid ser refs.
    3. For newly added services in BAT, the existing invalid serivice ref indexes are
        reused.
    4. For Services which are present only in flash, add them to the service list but
        do not schedule.
    5. While storing eitsc in flash, services for which eit is not enabled by engine and
        present in flash are stored as CDB_SERVICE_PRESENT_IN_FLASH.
    */

    for (serv_index = 0; serv_index < f_cdb_flash_ctrl.num_of_cons_serv; ++serv_index)
    {
        EIT_FLASH_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "CDBPostScheduleMessage", "[serv_index=%d](0x%X, 0x%X, 0x%X)",
        serv_index,
        f_cdb_flash_ctrl.consolidated_serv_list[serv_index].serv_ref.service_id,
        f_cdb_flash_ctrl.consolidated_serv_list[serv_index].serv_ref.transport_stream_id,
        f_cdb_flash_ctrl.consolidated_serv_list[serv_index].serv_ref.original_network_id));

        if ((f_cdb_flash_ctrl.consolidated_serv_list[serv_index].presence == CDB_SERVICE_IN_FLASH) &&
            (f_cdb_flash_ctrl.consolidated_serv_list[serv_index].serv_ref.service_id != CDB_SERVICE_PRESENT_IN_FLASH) &&
            (f_cdb_flash_ctrl.consolidated_serv_list[serv_index].serv_ref.transport_stream_id != CDB_SERVICE_PRESENT_IN_FLASH) &&
            (f_cdb_flash_ctrl.consolidated_serv_list[serv_index].serv_ref.original_network_id != CDB_SERVICE_PRESENT_IN_FLASH))
        {
            EIT_FLASH_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "CDBPostScheduleMessage","Present in Flash Valid service_ref"));
            f_cdb_flash_ctrl.consolidated_serv_list[serv_index].presence |= CDB_SERVICE_READY_TO_DISCARD;
            status = OK;
        }
        else
        {
            /* ULive00893993
               1. Service present only in BAT
               2. Service present in both BAT and Flash.
            */
            EIT_FLASH_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "CDBPostScheduleMessage","Present in BAT or BAT & FLASH"));
            status = PostScheduleMessage(&f_cdb_flash_ctrl.consolidated_serv_list[serv_index].serv_ref, EIT_SCHED);
        }
    }

    return status;
}

/*******************************************************************************************
 *
 *  Function Name : CDBConsolidateServiceList
 *  Description   : consolidates the BAT services against the services available in the flash
 *                  This function will find the first hole available and try to reuse it. If no holes
 *                  are found service entry is added to the end of the list.
 *
 *  Parameters    : start_p, end_p, table_type
 *  Changes       : none
 *  Returns       : STATUS
 *
 *******************************************************************************************/
static  STATUS CDB_FC_ConsolidateServiceList(SERVICE_REF *start_p, SERVICE_REF *end_p, TABLE_TYPE table_type)
{
    STATUS status = NOT_OK;
    SERVICE_REF *curr_p = NULL;
    SERVICE_REF unused_ser_ref = {CDB_SERVICE_PRESENT_IN_FLASH, CDB_SERVICE_PRESENT_IN_FLASH, CDB_SERVICE_PRESENT_IN_FLASH};
    USHORT      serv_index;
    USHORT      next_free_index;

    /* consolidated_serv_list should contain only the service refs present in the flash before consolidation */
    if (table_type == EIT_SCHED)
    {
        /* For each service in BAT list check whether its present in the list of services in flash */
        for (curr_p = start_p; curr_p < end_p; curr_p++)
        {
            /*ULive00893993*/
            next_free_index = f_cdb_flash_ctrl.num_of_cons_serv;

            for (serv_index = 0; serv_index < f_cdb_flash_ctrl.num_of_cons_serv; serv_index++)
            {
                if (memcmp(&f_cdb_flash_ctrl.consolidated_serv_list[serv_index].serv_ref,
                            &unused_ser_ref,
                            sizeof (SERVICE_REF)) == 0)
                {
                    if (next_free_index == f_cdb_flash_ctrl.num_of_cons_serv)
                    {
                        next_free_index = serv_index;
                    }
                }
                else if (memcmp(&f_cdb_flash_ctrl.consolidated_serv_list[serv_index].serv_ref,
                        curr_p,
                        sizeof (SERVICE_REF)) == 0)
                {
                    /* BAT service is found in flash service list. so just update the presence in bat */
                    f_cdb_flash_ctrl.consolidated_serv_list[serv_index].presence |= CDB_SERVICE_IN_BAT;
                    EIT_FLASH_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"CDBConsolidateServiceList", "<0x%X,0x%X,0x%X> found in BAT and FLASH",
                            f_cdb_flash_ctrl.consolidated_serv_list[serv_index].serv_ref.service_id,
                            f_cdb_flash_ctrl.consolidated_serv_list[serv_index].serv_ref.transport_stream_id,
                            f_cdb_flash_ctrl.consolidated_serv_list[serv_index].serv_ref.original_network_id));
                    status = OK;
                    break;
                }
            }

            /* check whether the BAT service is not present in the flash service list */
            if (serv_index >= f_cdb_flash_ctrl.num_of_cons_serv)
            {
                /* BAT service is not present in the flash service list so append at the end of the consolidated list */
                if (f_cdb_flash_ctrl.num_of_cons_serv < CDB_MAX_CONSOLIDATED_SERVICES)
                {
                    (void)memcpy((void *)&f_cdb_flash_ctrl.consolidated_serv_list[next_free_index].serv_ref,
                                (void *)curr_p,
                                sizeof(SERVICE_REF));

                    EIT_FLASH_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"CDBConsolidateServiceList", "<0x%X,0x%X,0x%X> found in only in BAT",
                            f_cdb_flash_ctrl.consolidated_serv_list[next_free_index].serv_ref.service_id,
                            f_cdb_flash_ctrl.consolidated_serv_list[next_free_index].serv_ref.transport_stream_id,
                            f_cdb_flash_ctrl.consolidated_serv_list[next_free_index].serv_ref.original_network_id));

                    f_cdb_flash_ctrl.consolidated_serv_list[next_free_index].presence = CDB_SERVICE_IN_BAT;

                    if (next_free_index >= f_cdb_flash_ctrl.num_of_cons_serv)
                    {
                        f_cdb_flash_ctrl.num_of_cons_serv++;
                    }
                    status = OK;
                }
                else
                {
                    break;
                }

            }
        }
    }

    return status;
}



/*******************************************************************************
 *
 *  Function Name : CDBGetEitscFlashStatus
 *  Description   : gets the present status of the flash
 *
 *  Parameters    : flash_return
 *  Changes       : flash_return
 *  Returns       : STATUS
 *
 ******************************************************************************/
static STATUS CDBGetEitscFlashStatus(EITSC_FLASH_COMMAND  *flash_return)
{
    STATUS status = OK;

    flash_return->flash_data.flash_access_status = EitScGetFlashState();

    return status;
}

/*******************************************************************************
 *
 *  Function Name : CDBGetEitscFlashStorageDateTime
 *  Description   : gets the last storage date and time of eit in the flash
 *
 *  Parameters    : flash_return
 *  Changes       : flash_return
 *  Returns       : STATUS
 *
 ******************************************************************************/
static STATUS CDBGetEitscFlashStorageDateTime(EITSC_FLASH_COMMAND  *flash_return)
{
    STATUS status = NOT_OK;
    FLASH_EIT_HEADER eit_header = {{0}};

    status = CDB_FC_ReadFlashEITHeader(&eit_header);

    if (status == OK)
    {
        flash_return->flash_data.nds_time.mutc = eit_header.nds_time.mutc;
        flash_return->flash_data.nds_time.mjd = eit_header.nds_time.mjd;
    }

    CDB_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,"CDBGetEitscFlashStorageDateTime",
                                            "mutc=%d, mjd=%d,status=%d",
                                            flash_return->flash_data.nds_time.mutc,
                                            flash_return->flash_data.nds_time.mjd,
                                            status));
    return status;
}



/*******************************************************************************
 *
 *  Function Name : CDB_EI_StorageControl
 *  Description   :
 *
 *  Parameters    :
 *  Changes       : none
 *  Returns       : STATUS
 *
 ******************************************************************************/
STATUS CDB_FCI_StorageControl(EITSC_FLASH_COMMAND *command)
{
    STATUS status = NOT_OK;

    if (command != NULL)
    {
        switch (command->eitsc_command)
        {
            case STORE_EITSC_IN_FLASH:
                status = CDB_FC_StoreEitscInFlash();
                break;

            case LOAD_EITSC_FROM_FLASH:
                status = CDB_FC_LoadEitFromFlash(CDB_LOAD_EITSC_BY_APP);
                break;

            case DELETE_EITSC_FROM_FLASH:
                status = CDB_FC_DeleteEitscFromFlash();
                break;

            case GET_EITSC_FLASH_DB_ACCESS_STATUS:
                status = CDBGetEitscFlashStatus(command);
                break;

            case GET_EITSC_STORAGE_DATE_TIME:
                status = CDBGetEitscFlashStorageDateTime(command);
                break;

            default:
                status = ILLEGAL_FEATURE;
                break;
        }
    }
    else
    {
        status = ILLEGAL_PARAMETER;
    }

    return status;
}

/*******************************************************************************
 *
 *  Function Name : CDB_SYS_NotifyTDTAvailable
 *  Description   : load Eit from flash on NewTdt
 *
 *  Parameters    : none
 *  Changes       : none
 *  Returns       : STATUS
 *
 ******************************************************************************/
void CDB_SYS_NotifyTDTAvailable(void)
{
    STATUS status = OK;

#ifdef EITSC_FLASH_STORAGE

    /* If EITSC is not loaded on BAT notification, load it from here on NewTdt arrival */

    if (f_cdb_flash_ctrl.loaded_from_flash == FALSE)
    {
        status = CDB_FC_LoadEitFromFlash(CDB_LOAD_EITSC_BY_CORE);

        if (status != OK)
        {
            CDB_ERR((CORE_SEVERITY_NONE, INS_FILE_LINE,"CDB_SYS_NotifyTDTAvailable","Request to Load EI from Flash Failed with %u", status));
        }
    }
#endif /* EITSC_FLASH_STORAGE */

    CDB_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,"CDB_SYS_NotifyTDTAvailable","TDT Arrival notified to CDB", status));
}


/*******************************************************************************
 *
 *  Function Name : CDBLoadEitFromFlash
 *  Description   : Read db version and db language from the flash and compares with
 *                  present s/w parameters, if matched posts event to cdb to retrieve
 *                  data from flash.
 *
 *  Parameters    : none
 *  Changes       : none
 *  Returns       : STATUS
 *
 ******************************************************************************/
static STATUS CDB_FC_LoadEitFromFlash(CDB_LOAD_EITSC_TRIGGER triggered_by)
{
    STATUS  status = NOT_OK;

    CDB_PL_EITSC_RETRIEVE_DATA payload;

    payload.triggered_by    = triggered_by;

    status = OSQEasyPost(&payload,
                        sizeof(CDB_PL_EITSC_RETRIEVE_DATA),
                        CDB_EV_QUEUE,
                        APP_TASK,
                        CDB_TASK,
                        CDB_EV_EITSC_RETRIEVE_DATA);

    CDB_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,"CDBLoadEitFromFlash","status=%d",status));

    return status;
}



/*******************************************************************************
 *
 *  Function Name : ActionCDBRetrieveEventInfoFromFlash
 *  Description   : event handler to handle retrieve data from flash
 *
 *  Parameters    : payload
 *
 *
 *
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
void ActionCDBRetrieveEventInfoFromFlash(CDB_PL_EITSC_RETRIEVE_DATA *payload)
{
    STATUS  status = NOT_OK;
    FLASH_EIT_HEADER eit_header = {{0}};
    CDB_PL_EITSC_AQUISITION_STOPPED stop_acq;

    static  UBYTE   load_triggers = 0;

    load_triggers |= (UBYTE)(payload->triggered_by);

    EIT_FLASH_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"ActionCDBRetrieveEventInfoFromFlash", "EIT LOAD trigger mask 0x%X",load_triggers));

    /*
     * EIT from flash can be retrieved only after TDT arrival.
     * Retrieve data will be triggered from core on TDT arrival.
     */
    if ((load_triggers & (UBYTE)CDB_LOAD_EITSC_BY_APP)
        && (load_triggers & (UBYTE)CDB_LOAD_EITSC_BY_CORE))
    {
        EIT_FLASH_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"ActionCDBRetrieveEventInfoFromFlash", "EIT LOAD initiated!!!"));
        status = CDB_FC_ReadFlashEITHeader(&eit_header);

        if (status == OK)
        {
            if ((CDB_FC_GetEitDatabaseVersion() == eit_header.flash_eit_db_version)
                && (GetPreferredStorageLanguage() == eit_header.flash_eit_db_language))
            {
                stop_acq.halt_on     = CDB_HALT_ON_FLASH_OPERATION;
                stop_acq.eitsc_oper  = EIT_LOAD_FROM_FLASH;

                status = CDBSendEitscAcqStopRequest(&stop_acq);

                if (status)
                {
                    CDB_ERR((CORE_SEVERITY_NONE, INS_FILE_LINE,"ActionCDBRetrieveEventInfoFromFlash","Post failed with status=%d",status));
                }
            }
            else
            {
                CDB_ERR((CORE_SEVERITY_NONE, INS_FILE_LINE,"ActionCDBRetrieveEventInfoFromFlash",
                        "EIT db version or storage language not matched"));
            }
        }
    }
    else
    {
        EIT_FLASH_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"ActionCDBRetrieveEventInfoFromFlash", "EIT LOAD not started"));
    }
}


#endif /* EITSC_FLASH_STORAGE */



#ifdef CDB_DAIG_KEY_HANDLER
void CDB_HandleKey (ULONG key_to_handle)
{
    static BOOLEAN  handle_key = FALSE;
    EITSC_FLASH_COMMAND flash_command;

    if (key_to_handle == EV_IR_KEY_MUTE)
    {
        handle_key = TRUE - handle_key;
        CDB_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "CDB_HandleKey", "CDB Key Handler Enabled"));
    }

    if (handle_key)
    {
        switch (key_to_handle)
        {
            case EV_IR_KEY_BLUE:
                CDBPrintDayEvents();
                break;

            case EV_IR_KEY_RED:
                CDB_PrintDiags();
                break;

            case EV_IR_KEY_YELLOW:
                CDB_PrintServiceDiags();
                break;

            case EV_IR_KEY_VOLUME_DN:
                CDB_BFSStats("On Volume Down key");
                break;

            case EV_IR_KEY_VOLUME_UP:
                break;

            default:
                break;
        }
    }
}
#endif /* CDB_DAIG_KEY_HANDLER */



#ifdef ENABLE_CDB_DIAG

#ifdef CDB_DUMP_PATH
    static char *f_cdb_dump_path = CDB_DUMP_PATH;
#else
static char f_cdb_dump_path[32] = "./";
#endif /* CDB_DUMP_PATH */


void CDB_EI_DumpDb(void)
{
    CDB_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "CDBDumpDb", "CDB database Dumping started"));
    CDBSetDBAccessState(FALSE);

    /* Shut down the databases */
    switch(f_cdb_ctrl.schema_type)
    {
        case CDB_PROGRAM_GRID_SCHEMA:
        case CDB_PROGRAM_GRID_EXT_INFO_SCHEMA:
            CDB_PG_DumpDB((UBYTE *)f_cdb_dump_path);
            break;
#ifdef ENABLE_SARFT_SUPPORT
        case CDB_PROGRAM_GRID_NGB_SARFT_SCHEMA:
            CDB_PG_NGB_DumpDB((UBYTE *)f_cdb_dump_path);
            break;
#endif /* ENABLE_SARFT_SUPPORT */

        default:
            break;
    }

    CDBSetDBAccessState(TRUE);
    CDB_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "CDBDumpDb", "CDB Database Dumping Finished"));
}



/*******************************************************************************
 *
 *  Function Name : CDB_BFSStats
 *  Description   : to print the bfs status
 *
 *  Parameters    : msg     message to print along with stats
 *  Changes       : none
 *  Returns       : STATUS
 *
 ******************************************************************************/
void CDB_BFSStats(char *msg)
{
    unsigned int    bfs_free_size;
    unsigned int    bfs_used_size;
    char db_file_name[CDB_DB_FILE_NAME_MAX_LENGTH + 1];
    USHORT  day_index = 0;

    CDB_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "CDB_BFSStats", "STATISTICS[%s]-------------------------",msg));

    for (day_index = 0; day_index < f_cdb_ctrl.days_of_ei_to_store; day_index++)
    {
        sprintf ((char*)db_file_name, "%s_%d.%s", CDB_FILE_NAME_PREFIX, day_index, CDB_FILE_NAME_EXTN);
        BFS_API_GetFileSize(db_file_name, &bfs_used_size);
        CDB_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "CDB_BFSStats", "[%s] Size %u", db_file_name, bfs_used_size));

    }

    for (day_index = 0; day_index < f_cdb_ctrl.days_of_ei_to_store; day_index++)
    {
        sprintf ((char*)db_file_name, "v_%s_%d.%s", CDB_FILE_NAME_PREFIX, day_index, CDB_FILE_NAME_EXTN);
        BFS_API_GetFileSize(db_file_name, &bfs_used_size);
        CDB_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "CDB_BFSStats", "[%s] Size %u", db_file_name, bfs_used_size));

    }

    BFS_API_MemoryStatus(BFS_PARTITION_A, &bfs_free_size, &bfs_used_size);
    CDB_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "CDB_BFSStats", "BFS> Grown as Free %u used %u", bfs_free_size, bfs_used_size));

}

void CDB_CCI_UpdateSchemaDiags(CDB_DIAG_PARAM param, void* param_data)
{
    switch(param)
    {
        case VACUUM_PROCESS:
            f_cdb_diag.vacuums_tried++;
            if(*((int*)param_data) != OK)
            {
                f_cdb_diag.vacuums_failed++;
            }
            break;
    }
}

void CDBFormDay(ULONG date, char *buffer)
{
    USHORT year;
    UBYTE month;
    UBYTE day;

    MjdToYMD(date, &year, &month, &day);

    sprintf (buffer, "[%u/%u/%u]", day, month + 1, year + 1900);
}

void CDBGetServiceName(USHORT serv_index, char *buffer)
{
    SERVICE_REF serv_ref;

    buffer[0] = 0;

    if (serv_index <= f_cdb_total_no_of_serv)
    {
        serv_ref.service_id = f_cdb_service_list[serv_index].serv_ref.service_id;
        serv_ref.transport_stream_id = f_cdb_service_list[serv_index].serv_ref.transport_stream_id;
        serv_ref.original_network_id = f_cdb_service_list[serv_index].serv_ref.original_network_id;
    }

    ExtractServiceName( &serv_ref, (UBYTE *) buffer, 64);
}

void CDB_PrintServiceDiags(void)
{
    USHORT  run;

    for (run = 0; run < f_cdb_total_no_of_serv; run++)
    {
        CDB_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "CDB_EI_PrintDiag", "[0x%X,0x%X,0x%X] ST 0 up %u, mod %u eve %u | ST 1 up %u, mod %u eve %u",
                    f_cdb_service_list[run].serv_ref.original_network_id,
                    f_cdb_service_list[run].serv_ref.transport_stream_id,
                    f_cdb_service_list[run].serv_ref.service_id,
                    f_cdb_diag.serv_ei_diag[run][0].last_updated,
                    f_cdb_diag.serv_ei_diag[run][0].last_deleted,
                    f_cdb_diag.serv_ei_diag[run][0].num_events,
                    f_cdb_diag.serv_ei_diag[run][1].last_updated,
                    f_cdb_diag.serv_ei_diag[run][1].last_deleted,
                    f_cdb_diag.serv_ei_diag[run][1].num_events));

    }
}


void CDBPrintDayEvents (void)
{
    static int day_index = 0;
    GENRE_SCH_GRID_EVENT    grid;
    char                    name[128];

    grid.event_name = name;

    CDB_PG_PrintDayEvents(day_index, &grid, CDBEventPrintCB);

    ++day_index;

    if(day_index > f_cdb_ctrl.day_indx_with_ei)
    {
        day_index = 0;
    }
}

/*******************************************************************************
 *
 *  Function Name : CDB_PG_PrintDiag
 *  Description   : To print the diagnostics of program grid schema
 *
 *  Parameters    :
 *  Changes       : none
 *  Returns       : STATUS
 *
 ******************************************************************************/
static void CDB_PrintDiags(void)
{
    USHORT  run1;
    USHORT  run2;
    char    buffer1[128];
    char    buffer2[128];

    CDB_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "CDB_PrintDiags", "SCHEMA DIAGNOSTICS"));

    CDB_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "CDB_PrintDiags", "1. Subtable Information"));

    for (run1 = 0; run1 < CDB_MAX_NUM_SERVICES; run1++)
    {
        for (run2 = 0; run2 < ((CDB_EI_MAX_NUMBER_OF_DAYS + 3) >> 2); run2++)
        {
            if (f_cdb_diag.serv_ei_diag[run1][run2].start_date)
            {
                CDBFormDay(f_cdb_diag.serv_ei_diag[run1][run2].start_date, buffer1);
                CDBGetServiceName(run1, buffer2);
                CDB_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "CDB_PrintDiags", "ServIndex[%u][Name:%s] subtable startdate [%s]", run1, buffer2, buffer1));
            }
        }
    }

    CDB_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "CDB_PrintDiags", "2. EVENT Information"));

    for (run1 = 0; run1 < CDB_MAX_NUM_SERVICES; run1++)
    {
            CDBGetServiceName(run1, buffer1);
            CDB_MSG ((CORE_SEVERITY_NONE, INS_FILE_LINE, "CDB_PrintDiags", "[%u]Serv [%s] Events added [%u]", run1, buffer1, f_cdb_diag.events_added_by_serv[run1]));
    }

    for (run1 = 0; run1 < CDB_EI_MAX_NUMBER_OF_DAYS; run1++)
    {
            CDB_MSG ((CORE_SEVERITY_NONE, INS_FILE_LINE, "CDB_PrintDiags", "Day [%u] Events added [%u]", run1, f_cdb_diag.events_added_by_day[run1]));
    }

    CDB_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "CDB_PrintDiags", "3. Memory Recovery"));
    CDB_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "CDB_PrintDiags", "Vacuum tried %u failed %u", f_cdb_diag.vacuums_tried, f_cdb_diag.vacuums_failed));
}


#endif /* ENABLE_CDB_DIAG */


/*******************************************************************************
 *
 *  Function Name : CDB_GetLargestDBSize
 *  Description   : To get largest database size
 *
 *  Parameters    : num_of_dbs - number of databases
 *  Changes       : none
 *  Returns       : ULONG   db size in bfs
 *
 ******************************************************************************/
static ULONG CDB_GetLargestDBSize(USHORT num_of_dbs)
{
    unsigned int    large_db_size = 0;
    unsigned int    db_size;
    USHORT  day_index = 0;

    for (day_index = 0; day_index < num_of_dbs; day_index++)
    {
        db_size = 0;
        f_cdb_ctrl.schema_methods->CDB_GetDBSize((USHORT)day_index, &db_size);

        if (db_size > large_db_size)
        {
            large_db_size = db_size;
        }
    }

    return (ULONG)large_db_size;
}

/*******************************************************************************
 *
 *  Function Name : CDB_Init_DB
 *  Description   : Initialize all event related activities like db creation, prepare stmt..
 *
 *  Parameters    : NONE
 *  Changes       : NONE
 *  Returns       : void
 *
 ******************************************************************************/
void CDB_Init_DB()
{
    CDB_CONFIG db_conf = {0};

    db_conf.days_of_ei_to_store = f_cdb_ctrl.days_of_ei_to_store;
    db_conf.max_memory          = 0;

    f_cdb_ctrl.schema_methods->CDB_Init(&db_conf);
}

/*******************************************************************************
 *
 *  Function Name : CDB_CCI_DeleteSectionEvents
 *  Description   : delete the events which are cross over a day
 *
 *  Parameters    : serv_reference -> delete for a prticular service reference
 *                  sub_table_number -> which subtable the section is belongs to
 *                  section_number -> used to calculte the segement start time *
 *                  start_time -> start time of event which to be considered for deletion
 *                  end_time -> end time of event which to be considered for deletion
 *
 *  Changes       : none
 *  Returns       : STATUS
 *
 ******************************************************************************/
STATUS CDB_CCI_DeleteSectionEvents(
                    SERVICE_REF *     serv_reference,
                    UBYTE             sub_table_number,
                    UBYTE             section_number,
                    ULONG             start_time,
                    ULONG             end_time)
{
    return f_cdb_ctrl.schema_methods->CDB_DeleteSectionEvents(
                                                        serv_reference,
                                                        sub_table_number,
                                                        section_number,
                                                        start_time ,
                                                        end_time);
}

/*******************************************************************************
 *
 *  Function Name : CDB_CCI_RenameAllDBs
 *  Description   : used to delete the first day database event
 *
 *  Parameters    :
 *  Changes       : none
 *  Returns       : STATUS
 *
 ******************************************************************************/
STATUS CDB_CCI_RenameAllDBs(void)
{
    return f_cdb_ctrl.schema_methods->CDB_RenameAllDBs();
}

/*******************************************************************************
 *
 *  Function Name : CDB_CCI_DeleteAllEventDBs
 *  Description   : Delete all the DBs
 *
 *  Parameters    :
 *  Changes       : none
 *  Returns       : STATUS
 *
 ******************************************************************************/
STATUS CDB_CCI_DeleteAllEventDBs(void)
{
    /* reset the largest db size value */
    f_cdb_ctrl.largest_db_size = 0U;

    return f_cdb_ctrl.schema_methods->CDB_DeleteAllEventDBs();
}

/*******************************************************************************
 *
 *  Function Name : CDB_CCI_UpdateCRC_Section_Number
 *  Description   : Update the CRC for delete events in crc database
 *
 *  Parameters    :
 *  Changes       : none
 *  Returns       : STATUS
 *
 ******************************************************************************/
STATUS CDB_CCI_UpdateCRC_Section_Number(void)
{
    return f_cdb_ctrl.schema_methods->CDB_UpdateCRC_Section_Number();
}
#ifdef ENHANCED_DB_CRID_SEARCH
#ifdef FEATURE_PPVR_SUPPORT

/*******************************************************************************
 *
 *  Function Name : DBP_ImmSearchSchGetCridEventInfo
 *  Description   : This function gets the Event Info which matches with CRID ID
 *
 *  Parameters    : SRS_REQUEST_ITEM *requestItem
 *                  USHORT result_limit
 *  Changes       : none
 *  Returns       : STATUS
 *
 ******************************************************************************/
STATUS DBP_ImmSearchSchGetCridEventInfo(IMM_SERIES_CDB_REQUEST_ITEM *request_item)
{
    STATUS status = OK;
    NDS_TIME nds_time;
    ULONG curr_time;

    INPUT_GROUP_INFO_BY_CRID input_criteria = {0};
    CR_EVENT_DATA_OUTPUT output;
    USHORT match_idx = 0;

    /*store result*/
    CR_EVENT_DATA event_data[SEARCH_QUERY_EVENT_NUM];

    GetUtcNdsCurrentTime(&nds_time);
    curr_time = (ULONG)ConvertNdsTimeToTimeStamp(&nds_time);

    /*search for the particular id*/
    input_criteria.type = request_item->request_item.type;
    input_criteria.num_of_events = SEARCH_QUERY_EVENT_NUM; /*search for 20 events each time*/
    input_criteria.start_time = curr_time;
    input_criteria.end_time = curr_time + IMMEDIATE_SEARCH_SLICE_WINDOW;
    input_criteria.start_index = 0;
    input_criteria.group_ids = &request_item->request_item.crid_id;
    input_criteria.num_of_group_ids = 1; /* Only one group id to search */
    output.data = (void *)&event_data[0];
    do
    {
        memset(event_data, 0x00, (sizeof(CR_EVENT_DATA) * SEARCH_QUERY_EVENT_NUM));
        status = DBE_API_GetGroupInformation(&input_criteria, &output);
        if (OK == status)
        {
            input_criteria.start_index += output.num_of_results;
            request_item->total_result = output.num_of_results;
            for (match_idx = 0; match_idx < output.num_of_results; match_idx++)
            {
                /*Store retrieved events in f_matching_event_store*/
                request_item->DoSeariesEventMatches(event_data[match_idx],request_item->request_item.type);

                CDB_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,"DBP_ImmSearchSchGetCridEventInfo", "Found matching event [%d %d %d %d]",
                    event_data[match_idx].event_id,event_data[match_idx].service_id,
                    event_data[match_idx].transport_stream_id,event_data[match_idx].original_network_id));
            }
        }
        else
        {
            CDB_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,"DBP_ImmSearchSchGetCridEventInfo", "status: 0x%X",
                                                  status));
        }
    } while ((output.num_of_results == SEARCH_QUERY_EVENT_NUM) && (OK == status));

    return status;
}
/*******************************************************************************
 *
 *  Function Name : DBP_PeriodicSearchSchGetCridEventInfo
 *  Description   : This function gets the Event Info which matches with CRID ID
 *
 *  Parameters    : SRS_REQUEST_ITEM *requestItem
 *                  USHORT result_limit
 *  Changes       : none
 *  Returns       : STATUS
 *
 ******************************************************************************/
STATUS DBP_PeriodicSearchSchGetCridEventInfo(PERIODIC_SERIES_CDB_REQUEST_ITEM *request_item)
{
    STATUS status = OK;
    NDS_TIME nds_time;

    INPUT_GROUP_INFO_BY_CRID input_criteria = {0};
    CR_EVENT_DATA_OUTPUT output;
    USHORT loop_idx = 0;

    /*store result*/
    CR_EVENT_DATA event_data[SEARCH_QUERY_EVENT_NUM];

    do
    {
        input_criteria.group_ids = DP_Malloc(sizeof(ULONG) * request_item->number_of_crid);

        if (NULL == input_criteria.group_ids)
        {
            status = ERROR;
            CDB_ERR((CORE_SEVERITY_NONE, INS_FILE_LINE,"DBP_PeriodicSearchSchGetCridEventInfo", "DP_Malloc Failed"));
            break;
        }

        GetUtcNdsCurrentTime(&nds_time);

        input_criteria.num_of_group_ids = 0;
        /*search for the group ids requested from caller */
        for (loop_idx = 0;loop_idx < request_item->number_of_crid;loop_idx++)
        {
            input_criteria.group_ids[loop_idx] = request_item->request_item[loop_idx].crid_id;
        }

        input_criteria.num_of_group_ids = request_item->number_of_crid;

        input_criteria.type = request_item->request_item[0].type;
        input_criteria.num_of_events = SEARCH_QUERY_EVENT_NUM;
        input_criteria.start_time = ((request_item->day_index + (nds_time.mjd - MJD_01JAN1970)) * ONE_DAY_INTERVAL_IN_SECS);
        /* Searching from 00::00::00 to 23::59::00 hrs*/
        input_criteria.end_time = (input_criteria.start_time + (ONE_DAY_INTERVAL_IN_SECS - SECONDS_IN_MINUTE));
        input_criteria.start_index = 0;

        output.data = (void *)&event_data[0];
        do
        {
            memset(event_data, 0x00, (sizeof(CR_EVENT_DATA) * SEARCH_QUERY_EVENT_NUM));
            status = DBE_API_GetGroupInformation(&input_criteria, &output);
            if (OK == status)
            {
                input_criteria.start_index += output.num_of_results;
                for (loop_idx = 0; loop_idx < output.num_of_results; loop_idx++)
                {
                    /* Store retrieved events in f_matching_event_store */
                    request_item->DoSeariesEventMatches(event_data[loop_idx],request_item->request_item[0].type);

                    CDB_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,"DBP_PeriodicSearchSchGetCridEventInfo", "Found matching event [%d %d %d %d]",
                        event_data[loop_idx].event_id,event_data[loop_idx].service_id,
                        event_data[loop_idx].transport_stream_id,event_data[loop_idx].original_network_id));
                }
            }
            else
            {
                CDB_ERR((CORE_SEVERITY_NONE, INS_FILE_LINE,"DBP_PeriodicSearchSchGetCridEventInfo", "status: 0x%X",
                                                      status));
            }
        } while ((output.num_of_results == SEARCH_QUERY_EVENT_NUM) && (OK == status));

    } while(FALSE);

    if (NULL != input_criteria.group_ids)
    {
        DP_Free(input_criteria.group_ids);
    }

    return status;
}

#ifdef XPUSH_USED
/*******************************************************************************
 *
 *  Function Name : DBP_PeriodicSearchSchGetPushCridEventInfo
 *  Description   : This function gets the XPush Event Info from Event Db
 *
 *  Parameters    : PUSH_REQUEST_ITEM *requestItem
 *
 *  Changes       : none
 *  Returns       : STATUS
 *
 ******************************************************************************/
STATUS DBP_PeriodicSearchSchGetPushCridEventInfo(PUSH_CDB_REQUEST_ITEM *request_item)
{
    STATUS status = OK;
    USHORT loop_idx = 0;
    NDS_TIME nds_time;
    INPUT_GROUP_INFO_BY_CRID input_criteria = {0};
    CR_EVENT_DATA_OUTPUT output = {0};

    /* store result */
    CR_PUSH_EVENT_DATA *push_event_data = NULL;
    CR_EVENT_DATA event_data = {0};

    do
    {
        push_event_data = DP_Malloc(sizeof(CR_PUSH_EVENT_DATA) * SEARCH_QUERY_EVENT_NUM);
        if (NULL == push_event_data)
        {
            status = ERROR;
            CDB_ERR((CORE_SEVERITY_NONE, INS_FILE_LINE,"DBP_PeriodicSearchSchGetPushCridEventInfo", "DP_Malloc Failed for Event Data"));
            break;
        }
        output.data = (void *)push_event_data;

        /* Inorder to get XPUSH events , using Search Type as INPUT_GROUP_INFO_BY_CRID_TYPE_PUSH_INFO */
        input_criteria.type = INPUT_GROUP_INFO_BY_CRID_TYPE_PUSH_INFO;

        /* Getting all the events in one shot, may cuase DB hang issues, hence getting data in bunches */
        input_criteria.num_of_events = SEARCH_QUERY_EVENT_NUM;

        GetUtcNdsCurrentTime(&nds_time);
        /* 24 Hrs window : Searching from 00::00::00 to 23::59::00 hrs */
        input_criteria.start_time = ((request_item->day_index + (nds_time.mjd - MJD_01JAN1970)) * ONE_DAY_INTERVAL_IN_SECS);
        input_criteria.end_time = (input_criteria.start_time + (ONE_DAY_INTERVAL_IN_SECS - SECONDS_IN_MINUTE));
        input_criteria.start_index = 0;

        /* Checking if we have reached uppper bound */
        while (input_criteria.start_index <= request_item->total_result)
        {
            /* Getting XPUSH events */
            status = DBE_API_GetGroupInformation(&input_criteria, &output);

            /* Break in case of no result found */
            if ((OK == status) && (output.num_of_results == 0))
            {
                CDB_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,"DBP_PeriodicSearchSchGetPushCridEventInfo", "Reached END status: 0x%X",
                                              status));
            }
            else if (OK == status)
            {
                input_criteria.start_index += output.num_of_results;
                for (loop_idx = 0; loop_idx < output.num_of_results; loop_idx++)
                {
                    CheckForPushCrid(push_event_data[loop_idx], CR_P_CRID);

                    memset(&event_data, 0x00, sizeof(CR_EVENT_DATA));
                    event_data.event_id = push_event_data[loop_idx].event_id;
                    event_data.service_id = push_event_data[loop_idx].service_id;
                    event_data.transport_stream_id = push_event_data[loop_idx].transport_stream_id;
                    event_data.original_network_id = push_event_data[loop_idx].original_network_id;
                    event_data.start_time = push_event_data[loop_idx].start_time;
                    event_data.duration = push_event_data[loop_idx].duration;
                    event_data.push_id = push_event_data[loop_idx].push_id;
                    event_data.ucrid = push_event_data[loop_idx].ucrid;
                    event_data.exp_time = push_event_data[loop_idx].exp_time;

                    /* Store retrieved events in f_matching_event_store */
                    request_item->DoPushCridCheck(event_data, CR_P_CRID);

                    CDB_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,"DBP_PeriodicSearchSchGetPushCridEventInfo", "Found matching event [%d %d %d %d] Push_id[%d]",
                            event_data.event_id, event_data.service_id, event_data.transport_stream_id,
                            event_data.original_network_id, event_data.push_id));
                }
            }
            else
            {
                CDB_ERR((CORE_SEVERITY_NONE, INS_FILE_LINE,"DBP_PeriodicSearchSchGetPushCridEventInfo", "status: 0x%X",
                                                  status));
                break;
            }
        }

    } while(FALSE);

    if ( push_event_data )
    {
        DP_Free(push_event_data);
    }

    return status;
}

#endif /* XPUSH_USED */
#endif /*FEATURE_PPVR_SUPPORT*/
#endif /*ENHANCED_DB_CRID_SEARCH*/


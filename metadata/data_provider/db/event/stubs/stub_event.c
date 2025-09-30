/*****************************************************************************
*  Copyright (c) 2017       : Cisco Video Technologies India Pvt Ltd
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in Cisco Limited without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name         : Evolution
*  Task/Module Name     : Stubs for Event Queries for DB
*  File Name            : event_stub.c
*  Author               :
*  Originated           : 27-Jan-2017
*
*  Description          : Provides stub for DB queries of grid event.
*
******************************************************************************/
/* ANSI Includes */
#include <stdio.h>
#include <string.h>
#include <sys/stat.h>

/* General includes */
#include "type.h"
#include "device.h"
#include "xtvtypes.h"
#include "ucos.h"

/* API includes */
#include "apitype.h"
#include "apidbm.h"
#include "apixdbg.h"
#include "apicdb.h"
#include "apisienq.h"
#include "dbm_svm.h"
#include "apirtc.h"
#include "apisvm.h"
#include "api_cmm.h"
#include "locator.h"
#include "service_common.h"

/* CMCF Includes */
#include "system_common.h"
#include "systemconfig_common.h"
#include "systemconfig.h"
#include "systemutil_thread.h"
#include "dbengine_api.h"

/* Intermodule includes */
#include "sqlite3.h"
#include "crcommon.h"
#include "cdbconfig.h"
#include "cdbcomn.h"
#include "dbconfig.h"
#include "rtc.h"
#include "db_client_api.h"
#include "event_db.h"
#include "event_log.h"
#include "dp_api.h"
#include "dp_internal.h"
#include "dp_db_event.h"
#include "db_init.h"
#include "db_master.h"
#include "db_client_internal.h"
#include "event_cfg.h"
#include "dpa_native.h"
#include "event_internal.h"
#include "crc_db.h"
#include "pkn_query.h"
#include "gridquery.h"
#include "dbo_search_handler.h"
#include "mem_obj.h"
#include "oob.h"
#include "sienq.h"
#include "si_nq.h"
#include "system_common.h"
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

/* Global Diag log ID */
DIAG_LOG_uiSegmentId_t g_dbe_logging_id;

void DBE_CopyEventsToGridDB(ULONG                  session_handle,
                            GLOBAL_SEARCH_FILTER   *gs_filter)
{
    return;
}

SYSTEM_STATUS DBE_AcquireDBAccess(DBC_DB_ACCESS_TYPE  access_type)
{
return 1;
}

SYSTEM_STATUS DBE_ReleaseDBAccess(DBC_DB_ACCESS_TYPE  access_type)
{
    return DP_API_STATUS_NOT_OK;
}

SYSTEM_STATUS DBE_Init(void)
{
    return OK;
}

uint32_t DBE_GetNumberOfDaysOfEI(void)
{
    return NOT_OK;
}
STATUS DBE_GetEITStartDay(ULONG *eit_start_day)
{
    *eit_start_day = 0;
    return OK;
}

void GRIDQUERY_GetCachedDBInfo(sqlite3      **db_handle,
                               sqlite3_stmt **insert_stmt,
                               sqlite3_stmt **retrieval_stmt)
{
	return;
}

BOOLEAN DBE_IsDataAvailableInCache(GLOBAL_SEARCH_FILTER *gs_filter, USHORT *total_event_count)
{
	return FALSE;
}

STATUS CDB_CCI_DiscardAllServicesFromDB (ULONG eit_list_types)
{
	return NOT_OK;
}

#ifdef IP_CMDC_SI_CLIENT
STATUS CalDisableServiceInCDB(SERVICE_REF* serv_ref)
{
    return NOT_OK;
}

STATUS CalNotifyEventsToCDB(SERVICE_REF* serv_ref, BOOLEAN version_flag, USHORT start_date)
{
	return NOT_OK;
}

STATUS CalStoreEventInCDB(SERVICE_REF serv_ref, CAL_EVENT_INFO *p_service_events_info)
{
   return NOT_OK;
}
#endif

void ActionCDBEitScAcquisitionStopped(void *payload)
{
	return;
}

/*****************************************************************************
*  Copyright (c) 2010       : NDS
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Limited without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name         : Evolution Metadata (EMD)
*  Task/Module Name     : Service
*  File Name            : service_task.c
*  Author               : Pravallika Choudhary T
*  Originated           : 22-Aug-2013
*
*  Description          : Handles Creation of EMD service task
*
******************************************************************************/
#ifdef __cplusplus

    extern "C" {

#endif

/* ANSI Includes */
#include <stdio.h>
#include <stdint.h>
#include <string.h>
#include <semaphore.h>

/* General Includes */
#include "type.h"
#include "device.h"
#include "xtvtypes.h"

/* XTV includes */
#include "x37_ctlg.h"

/* API includes */
#include "apitype.h"
#include "apisvm.h"
#include "api_ffs.h"
#include "apievent.h"
#include "apisienq.h"
#include "apiofs.h"
#include "apigui.h"
#include "apiinit.h"
#include "apiprov.h"
#include "locator.h"

/* Nvram */
#include "memcfg.h"
#include "psclite_nvram.h"
#include "storage_api.h"
#include "client_cfg.h"

/* CMCF Includes */
#include "system_common.h"
#include "diag_log.h"
#include "systemitc_api.h"
#include "systemutil_thread.h"
#include "systemconfig_common.h"

/* Service includes */
#include "dp_api.h"
#include "dp_common.h"
#include "dp_internal.h"
#include "service_log.h"
#include "service_cfg.h"
#include "service_db_cfg.h"
#include "service_internal.h"
#include "service_onsdb.h"
#include "service_onsutil.h"

/* AppEngine includes */
#include "cfg.h"
#include "appbase.h"
#include "appevent.h"
#include "transportstream.h"
#include "dvbsim.h"
#include "dvbeim.h"
#include "xtvsim.h"
#include "x37_priorities.h"
#include "x37_pvr.h"
#include "apicagen.h"
#include "apicontext.h"
#include "apidld.h"
#include "epgads.h"
#include "gimtypes.h"
#include "remotebook.h"
#include "parental.h"
#include "videoguard.h"
#include "states.h"
#include "onsim.h"
#include "favourites.h"
#include "system.h"
#include "streamstate.h"
#include "simonitoring.h"
#include "housekeeping.h"
#include "storage.h"
#include "parambagtypes.h"
#include "parambagapi.h"
#include "navitypes.h"
#include "naviapi.h"
#include "dlna.h"
#include "clientdef.h"

/* Global semaphores for lock & unlock */
static sem_t f_dbs_write_access_semaphore = {{0}};
static sem_t f_dbs_read_access_semaphore = {{0}};


/* Check if init is completed */
static bool f_dbs_access_initialized = FALSE;

SYSTEM_STATUS DBS_InitAccess()
{
    SYSTEM_STATUS return_status = DP_API_STATUS_NOT_OK;

    DBS_DECLARE_FUNCTION("DBS_InitAccess");
    DBS_LOG_FN_ENTRY();

    if (FALSE == f_dbs_access_initialized)
    {
        if (0 != sem_init(&f_dbs_write_access_semaphore, 0, 1))
        {
            DBS_LOG_FATAL(("sem_init() failed"));
            return_status = DP_API_STATUS_NOT_OK;
        }
        else if (0 != sem_init(&f_dbs_read_access_semaphore, 0, 1))
        {
            DBS_LOG_FATAL(("sem_init() failed"));
            return_status = DP_API_STATUS_NOT_OK;
        }
        else
        {
            f_dbs_access_initialized = TRUE;
            return_status = DP_API_STATUS_OK;
        }
    }
    else
    {
        DBS_LOG_WARN(("This is not expected in the system"));
        return_status = DP_API_STATUS_OK;
    }

    DBS_LOG_FN_EXIT(return_status);
    return (return_status);
}

SYSTEM_STATUS DBS_AcquireDBAccess(
                    DBC_DB_ACCESS_TYPE  access_type)
{
    SYSTEM_STATUS return_status = DP_API_STATUS_NOT_OK;

    DBS_DECLARE_FUNCTION("DBS_AcquireDBAccess");
    DBS_LOG_FN_ENTRY();

    if (TRUE != f_dbs_access_initialized)
    {
        DBS_LOG_FATAL(("Semaphores not initialized " \
            "f_dbs_write_access_semaphore: 0x%08X",
                f_dbs_write_access_semaphore));
        return_status = DP_API_STATUS_NOT_INITIALIZED;
    }
    else if ( (access_type <= DBC_DB_ACCESS_TYPE_UNDEF) ||
              (access_type >= DBC_DB_ACCESS_TYPE_LAST) )
    {
        DBS_LOG_ERROR(("access_type: %d is invalid",
            access_type));

        /* This statement is to avoid empty block in case of release mode */
        return_status = DP_API_STATUS_INVALID_PARAMETER;
    }
    else
    {
        switch (access_type)
        {
            case DBC_DB_ACCESS_TYPE_WRITE:
            case DBC_DB_ACCESS_TYPE_UPDATE:
            case DBC_DB_ACCESS_TYPE_DELETE:
            case DBC_DB_ACCESS_TYPE_VACUUM:
            case DBC_DB_ACCESS_TYPE_SWAP_STORAGE_BIT:
                if (0 != sem_wait(&f_dbs_write_access_semaphore))
                {
                    DBS_LOG_FATAL(("sem_wait(f_dbs_write_access_semaphore) failed"));
                    return_status = DP_API_STATUS_NOT_OK;
                }
                else
                {
                    return_status = DP_API_STATUS_OK;
                }
                break;

            case DBC_DB_ACCESS_TYPE_READ:
                if (0 != sem_wait(&f_dbs_read_access_semaphore))
                {
                    DBS_LOG_FATAL(("sem_wait(f_dbs_read_access_semaphore) failed"));
                    return_status = DP_API_STATUS_NOT_OK;
                }
                else
                {
                    return_status = DP_API_STATUS_OK;
                }
                break;

            default:
                DBS_LOG_FATAL(("Invalid access_type: %d", access_type));
                return_status = DP_API_STATUS_NOT_OK;
                break;
        }
    }

    DBS_LOG_FN_EXIT(return_status);
    return (return_status);
}

SYSTEM_STATUS DBS_ReleaseDBAccess(
                    DBC_DB_ACCESS_TYPE  access_type)
{
    SYSTEM_STATUS return_status = DP_API_STATUS_NOT_OK;

    DBS_DECLARE_FUNCTION("DBS_ReleaseDBAccess");
    DBS_LOG_FN_ENTRY();

    if (TRUE != f_dbs_access_initialized)
    {
        DBS_LOG_FATAL(("Semaphores not initialized " \
            "f_dbs_write_access_semaphore: 0x%08X",
                f_dbs_write_access_semaphore));
        return_status = DP_API_STATUS_NOT_INITIALIZED;
    }
    else if ( (access_type <= DBC_DB_ACCESS_TYPE_UNDEF) ||
              (access_type >= DBC_DB_ACCESS_TYPE_LAST) )
    {
        DBS_LOG_ERROR(("access_type: %d is invalid",
            access_type));

        /* This statement is to avoid empty block in case of release mode */
        return_status = DP_API_STATUS_INVALID_PARAMETER;
    }
    else
    {
        switch (access_type)
        {
            case DBC_DB_ACCESS_TYPE_WRITE:
            case DBC_DB_ACCESS_TYPE_UPDATE:
            case DBC_DB_ACCESS_TYPE_DELETE:
            case DBC_DB_ACCESS_TYPE_VACUUM:
            case DBC_DB_ACCESS_TYPE_SWAP_STORAGE_BIT:
                if (0 != sem_post(&f_dbs_write_access_semaphore))
                {
                    DBS_LOG_FATAL(("sem_post() failed"));
                    return_status = DP_API_STATUS_NOT_OK;
                }
                else
                {
                    return_status = DP_API_STATUS_OK;
                }
                break;

            case DBC_DB_ACCESS_TYPE_READ:
                if (0 != sem_post(&f_dbs_read_access_semaphore))
                {
                    DBS_LOG_FATAL(("sem_post() failed"));
                    return_status = DP_API_STATUS_NOT_OK;
                }
                else
                {
                    return_status = DP_API_STATUS_OK;
                }
                break;

            default:
                DBS_LOG_FATAL(("Invalid access_type: %d", access_type));
                return_status = DP_API_STATUS_NOT_OK;
                break;
        }
    }

    DBS_LOG_FN_EXIT(return_status);
    return (return_status);
}


#ifdef __cplusplus

}

#endif

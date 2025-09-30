/*****************************************************************************
*  Copyright (c) 2003  : NDS
*
*  P R O P R I E T A R Y    &     C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS . without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        : Embedded MetaData
*  Task/Module Name    : EMD Event
*  File Name           : emd_event.c
*  Author              : Johnson
*  Creation Date       : 17.07.2013
*
*  Description         : This file defines functions related to EMD event DB
*                        related functionalities
*
******************************************************************************/
/*lint -e641 */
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
#include "dp_internal.h"
#include "db_client_api.h"
#include "event_log.h"
#include "event_internal.h"

/*lint +e607 */

/* Global semaphores for lock & unlock */
static sem_t f_dbe_access_read_semaphore = {{0}};
static sem_t f_dbe_access_write_semaphore = {{0}};

/* Check if init is completed */
static bool f_dbe_access_initialized = FALSE;

SYSTEM_STATUS DBE_InitAccess(void)
{
    SYSTEM_STATUS return_status = DP_API_STATUS_NOT_OK;

    DBE_DECLARE_FUNCTION("DBE_InitAccess");
    DBE_LOG_FN_ENTRY();

    if (FALSE == f_dbe_access_initialized)
    {
        if (0 != sem_init(&f_dbe_access_read_semaphore, 0, 1))
        {
            DBE_LOG_FATAL(("sem_init(f_dbe_access_read_semaphore) failed"));
            return_status = DP_API_STATUS_NOT_OK;
        }
        else if (0 != sem_init(&f_dbe_access_write_semaphore, 0, 1))
        {
            DBE_LOG_FATAL(("sem_init(f_dbe_access_write_semaphore) failed"));
            return_status = DP_API_STATUS_NOT_OK;
        }
        else
        {
            f_dbe_access_initialized = TRUE;
            return_status = DP_API_STATUS_OK;
        }
    }
    else
    {
        DBE_LOG_WARN(("This is not expected in the system"));
        return_status = DP_API_STATUS_OK;
    }

    DBE_LOG_FN_EXIT(return_status);
    return (return_status);
}

SYSTEM_STATUS DBE_AcquireDBAccess(DBC_DB_ACCESS_TYPE  access_type)
{
    SYSTEM_STATUS   return_status = DP_API_STATUS_NOT_OK;

    DBE_DECLARE_FUNCTION("DBE_AcquireDBAccess");
    DBE_LOG_FN_ENTRY();

    DBE_LOG_PARAMS(("access_type: %d", access_type));

    if (TRUE != f_dbe_access_initialized)
    {
        DBE_LOG_FATAL(("Semaphores not initialized " \
            "f_dbe_access_initialized: 0x%08X",
                f_dbe_access_initialized));
        return_status = DP_API_STATUS_NOT_INITIALIZED;
    }
    else if ( (access_type <= DBC_DB_ACCESS_TYPE_UNDEF) ||
              (access_type >= DBC_DB_ACCESS_TYPE_LAST) )
    {
        DBE_LOG_ERROR(("access_type: %d is invalid",
            access_type));

        /* This statement is to avoid empty block in case of release mode */
        return_status = DP_API_STATUS_INVALID_PARAMETER;
    }
    else
    {
        switch (access_type)
        {
            case DBC_DB_ACCESS_TYPE_READ:
                if (0 != sem_wait(&f_dbe_access_read_semaphore))
                {
                    DBE_LOG_FATAL(("sem_wait(f_dbe_access_read_semaphore) failed"));
                    return_status = DP_API_STATUS_NOT_OK;
                }
                else
                {
                    return_status = DP_API_STATUS_OK;
                }
                break;

            case DBC_DB_ACCESS_TYPE_WRITE:
            case DBC_DB_ACCESS_TYPE_UPDATE:
            case DBC_DB_ACCESS_TYPE_DELETE:
                if (0 != sem_wait(&f_dbe_access_write_semaphore))
                {
                    DBE_LOG_FATAL(("sem_wait(f_dbe_access_write_semaphore) failed"));
                    return_status = DP_API_STATUS_NOT_OK;
                }
                else
                {
                    return_status = DP_API_STATUS_OK;
                }
                break;

            case DBC_DB_ACCESS_TYPE_VACUUM:
            case DBC_DB_ACCESS_TYPE_SWAP_STORAGE_BIT:
                if (0 != sem_wait(&f_dbe_access_read_semaphore))
                {
                    DBE_LOG_FATAL(("sem_wait(f_dbe_access_read_semaphore) failed"));
                    return_status = DP_API_STATUS_NOT_OK;
                }
                else if (0 != sem_wait(&f_dbe_access_write_semaphore))
                {
                    DBE_LOG_FATAL(("sem_wait(f_dbe_access_write_semaphore) failed"));
                    return_status = DP_API_STATUS_NOT_OK;
                }
                else
                {
                    return_status = DP_API_STATUS_OK;
                }
                break;

            default:
                DBE_LOG_ERROR(("Invalid access_type: %d", access_type));
                return_status = DP_API_STATUS_INVALID_PARAMETER;
                break;
        }
    }

    DBE_LOG_FN_EXIT(return_status);
    return (return_status);
}

SYSTEM_STATUS DBE_ReleaseDBAccess(DBC_DB_ACCESS_TYPE  access_type)
{
    SYSTEM_STATUS   return_status = DP_API_STATUS_NOT_OK;

    DBE_DECLARE_FUNCTION("DBE_ReleaseDBAccess");
    DBE_LOG_FN_ENTRY();

    DBE_LOG_PARAMS(("access_type: %d", access_type));

    if (TRUE != f_dbe_access_initialized)
    {
        DBE_LOG_FATAL(("Semaphores not initialized " \
            "f_dbe_access_initialized: 0x%08X",
                f_dbe_access_initialized));
        return_status = DP_API_STATUS_NOT_INITIALIZED;
    }
    else if ( (access_type <= DBC_DB_ACCESS_TYPE_UNDEF) ||
              (access_type >= DBC_DB_ACCESS_TYPE_LAST) )
    {
        DBE_LOG_ERROR(("access_type: %d is invalid",
            access_type));

        /* This statement is to avoid empty block in case of release mode */
        return_status = DP_API_STATUS_INVALID_PARAMETER;
    }
    else
    {
        switch (access_type)
        {
            case DBC_DB_ACCESS_TYPE_READ:
                if (0 != sem_post(&f_dbe_access_read_semaphore))
                {
                    DBE_LOG_FATAL(("sem_post(f_dbe_access_read_semaphore) failed"));
                    return_status = DP_API_STATUS_NOT_OK;
                }
                else
                {
                    return_status = DP_API_STATUS_OK;
                }
                break;

            case DBC_DB_ACCESS_TYPE_WRITE:
            case DBC_DB_ACCESS_TYPE_UPDATE:
            case DBC_DB_ACCESS_TYPE_DELETE:
                if (0 != sem_post(&f_dbe_access_write_semaphore))
                {
                    DBE_LOG_FATAL(("sem_post(f_dbe_access_write_semaphore) failed"));
                    return_status = DP_API_STATUS_NOT_OK;
                }
                else
                {
                    return_status = DP_API_STATUS_OK;
                }
                break;

            case DBC_DB_ACCESS_TYPE_VACUUM:
            case DBC_DB_ACCESS_TYPE_SWAP_STORAGE_BIT:
                if (0 != sem_post(&f_dbe_access_read_semaphore))
                {
                    DBE_LOG_FATAL(("sem_post(f_dbe_access_read_semaphore) failed"));
                    return_status = DP_API_STATUS_NOT_OK;
                }
                else if (0 != sem_post(&f_dbe_access_write_semaphore))
                {
                    DBE_LOG_FATAL(("sem_post(f_dbe_access_write_semaphore) failed"));
                    return_status = DP_API_STATUS_NOT_OK;
                }
                else
                {
                    return_status = DP_API_STATUS_OK;
                }
                break;

            default:
                DBE_LOG_ERROR(("Invalid access_type: %d", access_type));
                return_status = DP_API_STATUS_INVALID_PARAMETER;
                break;
        }
    }

    DBE_LOG_FN_EXIT(return_status);
    return (return_status);
}

#ifdef __cplusplus

}

#endif

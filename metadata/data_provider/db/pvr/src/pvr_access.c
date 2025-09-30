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
*  Project Name         : PVR access
*  Task/Module Name     :
*  File Name            : pvr_access.c
*  Author               :
*  Originated           :
*
*  Description          : Handles accessing pvr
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
#include "db_client_api.h"
#include "dp_internal.h"
#include "dp_query.h"
#include "pvr_access.h"
#include "pvr_log.h"
#if (defined(ENABLE_CDVR_CACHE_SUPPORT) && defined(ENABLE_NOTIFICATION_SERVICES_SUPPORT))
#include "cdvr_notification_hdl_tb.h"
#endif /* ENABLE_CDVR_CACHE_SUPPORT &&  ENABLE_NOTIFICATION_SERVICES_SUPPORT */

/*
 * Global semaphores for write access.
 */
static sem_t f_write_access_semaphore;

/*
 * Global semaphores to get read handle.
 */
static sem_t f_read_access_semaphore;

#ifdef PPVR_SERIES_SUPPORTED
/*
 * Global semaphores for write access.
 */
static sem_t f_signup_write_access_semaphore;

/*
 * Global semaphores to get read handle.
 */
static sem_t f_signup_read_access_semaphore;

/*
 * Global semaphores to get read handle for pvr+signup attached db.
 */
static sem_t f_pvr_signup_read_access_semaphore;
#endif

/*
 * Global semaphores to get read handle for reminder attached db.
 */
static sem_t f_reminder_read_access_semaphore;

/* Check if init is completed */

SYSTEM_STATUS PVR_InitAccess(void)
{
    SYSTEM_STATUS return_status = DP_API_STATUS_OK;

    PVR_DECLARE_FUNCTION("PVR_InitAccess");
    PVR_LOG_FN_ENTRY();

    if (0 != sem_init(&f_write_access_semaphore, 0, 1))
    {
        PVR_LOG_FATAL(("sem_init(write) failed"));
        return_status = DP_API_STATUS_NOT_OK;
    }
    else if (0 != sem_init(&f_read_access_semaphore, 0, 1))
    {
        PVR_LOG_FATAL(("sem_init(read) failed"));
        return_status = DP_API_STATUS_NOT_OK;
    }
#ifdef PPVR_SERIES_SUPPORTED
    else if (0 != sem_init(&f_signup_write_access_semaphore, 0, 1))
    {
        PVR_LOG_FATAL(("sem_init(signup write) failed"));
        return_status = DP_API_STATUS_NOT_OK;
    }
    else if (0 != sem_init(&f_signup_read_access_semaphore, 0, 1))
    {
        PVR_LOG_FATAL(("sem_init(signup read) failed"));
        return_status = DP_API_STATUS_NOT_OK;
    }
    else if (0 != sem_init(&f_pvr_signup_read_access_semaphore, 0, 1))
    {
        PVR_LOG_FATAL(("sem_init(pvr+signup read) failed"));
        return_status = DP_API_STATUS_NOT_OK;
    }
#endif
    else if (0 != sem_init(&f_reminder_read_access_semaphore, 0, 1))
    {
        PVR_LOG_FATAL(("sem_init(pvr+signup read) failed"));
        return_status = DP_API_STATUS_NOT_OK;
    }

    PVR_LOG_FN_EXIT(return_status);
    return (return_status);
}

SYSTEM_STATUS PVR_AcquireDBAccess(DBC_DB_ACCESS_TYPE  access_type)
{
    SYSTEM_STATUS return_status = DP_API_STATUS_NOT_OK;

    PVR_DECLARE_FUNCTION("PVR_AcquireDBAccess");

    if ((access_type <= DBC_DB_ACCESS_TYPE_UNDEF) ||
             (access_type >= DBC_DB_ACCESS_TYPE_LAST))
    {
        PVR_LOG_ERROR(("access_type: %d is invalid",
            access_type));

        /* This statement is to avoid empty block in case of release mode */
        return_status = DP_API_STATUS_INVALID_PARAMETER;
    }
    else
    {
        switch (access_type)
        {
            case DBC_DB_ACCESS_TYPE_READ:
                if (0 != sem_wait(&f_read_access_semaphore))
                {
                    PVR_LOG_FATAL(("sem_wait(read) failed"));
                }
                else
                {
                    return_status = DP_API_STATUS_OK;
                }
                break;
            case DBC_DB_ACCESS_TYPE_WRITE:
            case DBC_DB_ACCESS_TYPE_UPDATE:
            case DBC_DB_ACCESS_TYPE_DELETE:
            case DBC_DB_ACCESS_TYPE_SWAP_STORAGE_BIT:
                if (0 != sem_wait(&f_write_access_semaphore))
                {
                    PVR_LOG_FATAL(("sem_wait(write) failed"));
                }
                else
                {
                    return_status = DP_API_STATUS_OK;
                }
                break;

            case DBC_DB_ACCESS_TYPE_VACUUM:
                if (0 != sem_wait(&f_write_access_semaphore))
                {
                    PVR_LOG_FATAL(("sem_wait(write) failed"));
                }
                else if (0 != sem_wait(&f_read_access_semaphore))
                {
                    PVR_LOG_FATAL(("sem_wait(read) failed"));
                }
                else
                {
                    return_status = DP_API_STATUS_OK;
                }
                break;

            default:
                PVR_LOG_FATAL(("Invalid access_type: %d", access_type));
                break;
        }
    }

    return (return_status);
}

SYSTEM_STATUS PVR_ReleaseDBAccess(DBC_DB_ACCESS_TYPE  access_type)
{
    SYSTEM_STATUS return_status = DP_API_STATUS_NOT_OK;

    PVR_DECLARE_FUNCTION("PVR_ReleaseDBAccess");

    if ((access_type <= DBC_DB_ACCESS_TYPE_UNDEF) ||
             (access_type >= DBC_DB_ACCESS_TYPE_LAST))
    {
        PVR_LOG_ERROR(("access_type: %d is invalid", access_type));

        /* This statement is to avoid empty block in case of release mode */
        return_status = DP_API_STATUS_INVALID_PARAMETER;
    }
    else
    {
        switch (access_type)
        {
            case DBC_DB_ACCESS_TYPE_READ:
                if (0 != sem_post(&f_read_access_semaphore))
                {
                    PVR_LOG_FATAL(("sem_post(read) failed"));
                }
                else
                {
                    return_status = DP_API_STATUS_OK;
                }
                break;
            case DBC_DB_ACCESS_TYPE_WRITE:
            case DBC_DB_ACCESS_TYPE_UPDATE:
            case DBC_DB_ACCESS_TYPE_DELETE:
            case DBC_DB_ACCESS_TYPE_SWAP_STORAGE_BIT:
                if (0 != sem_post(&f_write_access_semaphore))
                {
                    PVR_LOG_FATAL(("sem_post(write) failed"));
                }
                else
                {
                    return_status = DP_API_STATUS_OK;
                }
                break;

            case DBC_DB_ACCESS_TYPE_VACUUM:
                if (0 != sem_post(&f_read_access_semaphore))
                {
                    PVR_LOG_FATAL(("sem_post(read) failed"));
                }
                else if (0 != sem_post(&f_write_access_semaphore))
                {
                    PVR_LOG_FATAL(("sem_post(write) failed"));
                }
                else
                {
                    return_status = DP_API_STATUS_OK;
                }
                break;

            default:
                PVR_LOG_FATAL(("Invalid access_type: %d", access_type));
                break;
        }
    }

    return (return_status);
}

#ifdef PPVR_SERIES_SUPPORTED
SYSTEM_STATUS PVR_SignupAcquireDBAccess(DBC_DB_ACCESS_TYPE  access_type)
{
    SYSTEM_STATUS return_status = DP_API_STATUS_NOT_OK;

    PVR_DECLARE_FUNCTION("PVR_SignupAcquireDBAccess");

    if ((access_type <= DBC_DB_ACCESS_TYPE_UNDEF) ||
             (access_type >= DBC_DB_ACCESS_TYPE_LAST))
    {
        PVR_LOG_ERROR(("access_type: %d is invalid",
            access_type));

        /* This statement is to avoid empty block in case of release mode */
        return_status = DP_API_STATUS_INVALID_PARAMETER;
    }
    else
    {
        switch (access_type)
        {
            case DBC_DB_ACCESS_TYPE_READ:
                if (0 != sem_wait(&f_signup_read_access_semaphore))
                {
                    PVR_LOG_FATAL(("sem_wait(read) failed"));
                }
                else
                {
                    return_status = DP_API_STATUS_OK;
                }
                break;
            case DBC_DB_ACCESS_TYPE_WRITE:
            case DBC_DB_ACCESS_TYPE_UPDATE:
            case DBC_DB_ACCESS_TYPE_DELETE:
            case DBC_DB_ACCESS_TYPE_SWAP_STORAGE_BIT:
                if (0 != sem_wait(&f_signup_write_access_semaphore))
                {
                    PVR_LOG_FATAL(("sem_wait(write) failed"));
                }
                else
                {
                    return_status = DP_API_STATUS_OK;
                }
                break;

            case DBC_DB_ACCESS_TYPE_VACUUM:
                if (0 != sem_wait(&f_signup_write_access_semaphore))
                {
                    PVR_LOG_FATAL(("sem_wait(write) failed"));
                }
                else if (0 != sem_wait(&f_signup_read_access_semaphore))
                {
                    PVR_LOG_FATAL(("sem_wait(read) failed"));
                }
                else
                {
                    return_status = DP_API_STATUS_OK;
                }
                break;

            default:
                PVR_LOG_FATAL(("Invalid access_type: %d", access_type));
                break;
        }
    }

    return (return_status);
}

SYSTEM_STATUS PVR_SignupReleaseDBAccess(DBC_DB_ACCESS_TYPE  access_type)
{
    SYSTEM_STATUS return_status = DP_API_STATUS_NOT_OK;

    PVR_DECLARE_FUNCTION("PVR_SignupReleaseDBAccess");

    if ((access_type <= DBC_DB_ACCESS_TYPE_UNDEF) ||
             (access_type >= DBC_DB_ACCESS_TYPE_LAST))
    {
        PVR_LOG_ERROR(("access_type: %d is invalid", access_type));

        /* This statement is to avoid empty block in case of release mode */
        return_status = DP_API_STATUS_INVALID_PARAMETER;
    }
    else
    {
        switch (access_type)
        {
            case DBC_DB_ACCESS_TYPE_READ:
                if (0 != sem_post(&f_signup_read_access_semaphore))
                {
                    PVR_LOG_FATAL(("sem_post(read) failed"));
                }
                else
                {
                    return_status = DP_API_STATUS_OK;
                }
                break;
            case DBC_DB_ACCESS_TYPE_WRITE:
            case DBC_DB_ACCESS_TYPE_UPDATE:
            case DBC_DB_ACCESS_TYPE_DELETE:
            case DBC_DB_ACCESS_TYPE_SWAP_STORAGE_BIT:
                if (0 != sem_post(&f_signup_write_access_semaphore))
                {
                    PVR_LOG_FATAL(("sem_post(write) failed"));
                }
                else
                {
                    return_status = DP_API_STATUS_OK;
                }
                break;

            case DBC_DB_ACCESS_TYPE_VACUUM:
                if (0 != sem_post(&f_signup_read_access_semaphore))
                {
                    PVR_LOG_FATAL(("sem_post(read) failed"));
                }
                else if (0 != sem_post(&f_signup_write_access_semaphore))
                {
                    PVR_LOG_FATAL(("sem_post(write) failed"));
                }
                else
                {
                    return_status = DP_API_STATUS_OK;
                }
                break;

            default:
                PVR_LOG_FATAL(("Invalid access_type: %d", access_type));
                break;
        }
    }

    return (return_status);
}


SYSTEM_STATUS PVR_PvrSignupAcquireDBReadAccess()
{
    SYSTEM_STATUS return_status = DP_API_STATUS_NOT_OK;

    PVR_DECLARE_FUNCTION("PVR_PvrSignupAcquireDBReadAccess");

    if (0 != sem_wait(&f_pvr_signup_read_access_semaphore))
    {
        PVR_LOG_FATAL(("sem_wait(read) failed"));
    }
    else
    {
        return_status = DP_API_STATUS_OK;
    }

    return (return_status);
}

SYSTEM_STATUS PVR_PvrSignupReleaseDBReadAccess()
{
    SYSTEM_STATUS return_status = DP_API_STATUS_NOT_OK;

    PVR_DECLARE_FUNCTION("PVR_PvrSignupReleaseDBReadAccess");
    if (0 != sem_post(&f_pvr_signup_read_access_semaphore))
    {
        PVR_LOG_FATAL(("sem_post(read) failed"));
    }
    else
    {
        return_status = DP_API_STATUS_OK;
    }

    return (return_status);
}

#endif  /* PPVR_SERIES_SUPPORTED */
SYSTEM_STATUS PVR_ReminderAcquireDBReadAccess()
{
    SYSTEM_STATUS return_status = DP_API_STATUS_NOT_OK;

    PVR_DECLARE_FUNCTION("PVR_ReminderAcquireDBReadAccess");

    if (0 != sem_wait(&f_reminder_read_access_semaphore))
    {
        PVR_LOG_FATAL(("sem_wait(read) failed"));
    }
    else
    {
        return_status = DP_API_STATUS_OK;
    }

    return (return_status);
}

SYSTEM_STATUS PVR_ReminderReleaseDBReadAccess()
{
    SYSTEM_STATUS return_status = DP_API_STATUS_NOT_OK;

    PVR_DECLARE_FUNCTION("PVR_ReminderReleaseDBReadAccess");
    if (0 != sem_post(&f_reminder_read_access_semaphore))
    {
        PVR_LOG_FATAL(("sem_post(read) failed"));
    }
    else
    {
        return_status = DP_API_STATUS_OK;
    }

    return (return_status);
}


#ifdef __cplusplus

}

#endif


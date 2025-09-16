/*
    Copyright (c) NDS Limited 2006

    P R O P R I E T A R Y  & C O N F I D E N T I A L

    The copyright of this code and related documentation together with
    any other associated intellectual property rights are vested in
    NDS Limited and may not be used except in accordance with the terms
    of the licence that you have entered into with NDS Limited.
    Use of this material without an express licence from NDS Limited
    shall be an infringement of copyright and any other intellectual
    property rights that may be incorporated with this material.
*/


/******************************************************************************\
  \Include files
\******************************************************************************/
#include "system_common.h"
#include "mfs_init.h"
#include "mfs_low.h"
#include "msm_mfs_internal.h"
#include "mfs_low_internal.h"
#include "mfs_disk_man.h"
#include "mfs_storage.h"
#include "msm_mfs.h"
#include "mfs_version.h"
#include "mfs_util.h"
#include "sysinit_api.h"


/******************************************************************************\
 \MODULE-LEVEL DATA
\******************************************************************************/

static const char *MFS_VersionString    = "@(#)"MODULE_NAME" "MODULE_VERSION;

static SYSINIT_RunLevelRequest currentState_ = SYSINIT_RunLevelRequestUndef;

XDEBUG_DEFINE_FILE_INFO(E_XDEBUG_MFS_INIT_FILE_ID, "MFS_INIT");


/******************************************************************************\
  \Functions bodies
\******************************************************************************/


/*----------------------------------------------------------------------------*\
  mfs_init.h functions
\*----------------------------------------------------------------------------*/
const char *GetMfsVersionString(void);
const char *GetMfsVersionString(void)
{
    return MFS_VersionString;
}

/*===========================================================================*/

SYSTEM_STATUS MFS_RunLevelRequest(SYSINIT_RunLevelRequest newstate,
                                  SYSINIT_ComponentHandle handle)
{
    SYSTEM_STATUS   sysStatus = MSM_MFS_STATUS_OK;  /*function status*/
    XBOOL isZapper = XFALSE;

    XDEBUG_DEFINE_FUNC_INFO("MFS_RunLevelRequest");

    XDEBUG_TRACE1_1("starting %s ", MFS_VersionString);

    switch (newstate)
    {
    case SYSINIT_RunLevelRequestPrepare:
        sysStatus = MFS_STORAGE_Init();

        if (!SYSTEM_STATUS_IS_OK(sysStatus))
        {
            XDEBUG_ERR1_0("Failed to Init MFS Storage");
        }
        else
        {
            XDEBUG_TRACE1_0("MFS_STORAGE Init OK..");
        }

        if (SYSTEM_STATUS_IS_OK(sysStatus))
        {
            sysStatus = MFS_LOW_INTERNAL_Init();
            if (!SYSTEM_STATUS_IS_OK(sysStatus))
            {
                XDEBUG_ERR1_1("Failed to init mfs low status=%d", sysStatus);
            }
            else
            {
                XDEBUG_TRACE1_0("MFS_LOW_INTERNAL_Init OK..");
            }
        }
        if (SYSTEM_STATUS_IS_OK(sysStatus))
        {
            sysStatus = MFS_HIGH_INTERNAL_Init();
            if (SYSTEM_STATUS_IS_OK(sysStatus))
            {
                XDEBUG_TRACE1_0("MFS High Init OK..");
            }
            else
            {
                XDEBUG_ERR1_1("MFS_HIGH Failed to init with status=%d", sysStatus);
            }
        }

        currentState_ = newstate;
        break;

    case SYSINIT_RunLevelRequestActive:

        sysStatus = MFS_DISKMAN_DetectIsZapper(&isZapper);

        if (SYSTEM_STATUS_IS_OK(sysStatus))
        {
            if (XTRUE == isZapper) /* if Zapper without ext disk - init DB at active run level */
            {
                if (XFALSE == MFS_STORAGE_GetIsDbInitalized())
                {
                    sysStatus = MFS_STORAGE_InitDatabase();
                    XDEBUG_IF_ERROR_0(sysStatus, "MFS_STORAGE_InitDatabase failed !");

                    if (SYSTEM_STATUS_IS_OK(sysStatus))
                    {
                        sysStatus = MFS_DISKMAN_InitPrimaryDisk();
                    }
                }
            }
            else /* else PVR */
            {
                /* terminate if currently at PVR run level and going to active */
                if ((XTRUE == MFS_STORAGE_GetIsDbInitalized()) && (currentState_ == SYSINIT_RunLevelRequestPVR))
                {
                    /* In case of failure, return OK anyway since there is nothing to do with the failure.
                       Just print an error message. */
                    if (!SYSTEM_STATUS_IS_OK( MFS_STORAGE_TermDatabase() ))
                    {
                        XDEBUG_ERR2_0("MFS_STORAGE_TermDatabase failed in transition to Active !");
                    }
                }
            }
        }

        currentState_ = newstate;
        break;

    case SYSINIT_RunLevelRequestPVR:

        if (XFALSE == MFS_STORAGE_GetIsDbInitalized()) /* if DB is not initialized yet - do it now */
        {
            sysStatus = MFS_STORAGE_InitDatabase();
            XDEBUG_IF_ERROR_0(sysStatus, "MFS_STORAGE_InitDatabase failed !");

            if (SYSTEM_STATUS_IS_OK(sysStatus))
            {
                sysStatus = MFS_DISKMAN_InitPrimaryDisk();
            }
        }

        currentState_ = newstate;
        break;

    case SYSINIT_RunLevelRequestShutdown:

        if (XTRUE == MFS_STORAGE_GetIsDbInitalized())
        {
            sysStatus = MFS_STORAGE_TermDatabase();
            XDEBUG_IF_ERROR_0(sysStatus, "MFS_STORAGE_TermDatabase failed !");
        }

        /* Term */
        sysStatus = MFS_HIGH_INTERNAL_Term();
        XDEBUG_IF_ERROR_1(sysStatus, " MFS_HIGH_INTERNAL_RunLevelRequest with newState=%d failed !",
            newstate);

        sysStatus = MFS_LOW_INTERNAL_Term();
        XDEBUG_IF_ERROR_0(sysStatus, " MFS_LOW_INTERNAL_Term failed !");

        sysStatus = MFS_STORAGE_Term();
        XDEBUG_IF_ERROR_0(sysStatus, " MFS_STORAGE_Term failed !");

        currentState_ = newstate;
        break;

    default:
        break;
    }

    return sysStatus;
}

/*===========================================================================*/
SYSTEM_STATUS MFS_ActionRequest(SYSINIT_API_ACTION_TYPE             actionType,
                                SYSINIT_API_ACTION_ROUND            actionRound,
                                SYSINIT_API_ACTION_PARAM_HANDLE     paramHandle,
                                SYSTEM_EXCEPTION_Type              *pSysException)
{
    SYSTEM_STATUS sysStatus = MSM_MFS_STATUS_OK;
#ifdef PVR_EXTERNAL_DISK_EXPANSION
    SYSTEMCOMMON_DEVICE_HANDLE      deviceHandle;
#endif

    XDEBUG_DEFINE_FUNC_INFO("MFS_ActionRequest");

#ifdef PVR_EXTERNAL_DISK_EXPANSION
    XDEBUG_TRACE1_2("actionType=%d, actionRound=%d", actionType, actionRound);

    switch (actionType)
    {
    case SYSINIT_API_ACTION_TYPE_ActivateDisk:
        if(actionRound == SYSINIT_API_ACTION_ROUND_START)
        {
            sysStatus = SYSINIT_API_ACTION_Param_GetDeviceHandle(paramHandle, &deviceHandle);
            XDEBUG_IF_ERROR_0(sysStatus, " SYSINIT_API_ACTION_Param_GetDeviceHandle failed !");

            if (SYSTEM_STATUS_IS_OK(sysStatus))
            {
                sysStatus = MFS_DISKMAN_ActivateDisk(deviceHandle);
            }
        }
        break;

    case SYSINIT_API_ACTION_TYPE_DeactivateDisk:
        if(actionRound == SYSINIT_API_ACTION_ROUND_FINISH)
        {
            sysStatus = SYSINIT_API_ACTION_Param_GetDeviceHandle(paramHandle, &deviceHandle);
            XDEBUG_IF_ERROR_0(sysStatus, " SYSINIT_API_ACTION_Param_GetDeviceHandle failed !");

            if (SYSTEM_STATUS_IS_OK(sysStatus))
            {
                sysStatus = MFS_DISKMAN_DeactivateDisk(deviceHandle);
            }
        }
        break;

    default:
        XDEBUG_ERR2_1(" unknown action type: actionType=%d", actionType);
        sysStatus = MSM_MFS_STATUS_ERROR;
        break;
    }


#else

    XDEBUG_WARN1_0(" External Disk feature isn't supported !");
    sysStatus = MSM_MFS_STATUS_NOT_SUPPORTED;

#endif

    if (!SYSTEM_STATUS_IS_OK(sysStatus))
    {
        *pSysException = SYSTEM_EXCEPTION_TYPE_UNDEF;
    }

    return sysStatus;
}

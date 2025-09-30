/*****************************************************************************\
  Copyright (C) 2007  : NDS Ltd.
  
  P R O P R I E T A R Y        C O N F I D E N T I A L
  
  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.
  
  ===========================================================================
  \Implementation details: This component is an implementation for campaign 
	data base so it will be called in shourt CDB (insted of ATM_MPL_CAT) 

  ===========================================================================
  VSS file:    $Workfile: $    $Revision: $
  VSS last change:    $Author: $    $Date: $    $Modtime: $
  
\*****************************************************************************/

/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */
#include "nds/xstd.h"
#include "atm_debug.h"
#include "string.h"

/* project include files */
#include "atmlib_mpl_disk_man.h"
#include "systemconfig.h"
#if 0
/* ANBU TRACE:   fatal error: pdm_fs.h: No such file or directory */
#include "pdm_fs.h"
#endif
/*****************************************************************************\
  \Definitions
\*****************************************************************************/

ATM_DEFINE_LOGGING_ID


/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/

/*****************************************************************************/
/***********************		API functions	  	   ***********************/
/*****************************************************************************/
/*===========================================================================*/
SYSTEM_STATUS ATMLIB_MPL_DISK_MAN_FS_GetMountPoint( const uint8_t *partition, uint8_t *mountPoint, size_t bufferSize )
{
    ATM_DEBUG_DEFINE_FUNC(ATMLIB_MPL_DISK_MAN_FS_GetMountPoint)
    SYSTEM_STATUS status    = ATMLIB_MPL_DISK_MAN_STATUS_OK;

    ATM_LOG_FN_ENTRY();

    ATM_LOG_LOW_REPORT_1("Start - DB Partition: %s", (char*) partition);

    if(strcmp((char*)partition,"DATA") == 0)
    {
        /*Provide the path including File system Identifier - This will be used in DBENGINE while opening db file*/
        strcpy((char*)mountPoint, "unix:///tmp");
    }

    if(strcmp((char*)partition,"TEMP") == 0)
    {
        /*Provide tmp path - This will be used for campaign data cache file operations*/
        strcpy((char*)mountPoint, "/tmp");
    }

    ATM_LOG_LOW_REPORT_1("DB mount point is: %s", (char*) mountPoint);

    ATM_LOG_FN_EXIT(status);
    return status;
}

/*===========================================================================*/
SYSTEM_STATUS ATMLIB_MPL_DISK_MAN_Init(DISK_MAN_DiskStateListener listener_func)
{
    ATM_DEBUG_DEFINE_FUNC(ATMLIB_MPL_DISK_MAN_Init)
    ATM_LOG_LOW_REPORT_0("Start");
    return ATMLIB_MPL_DISK_MAN_STATUS_OK;
}

/*===========================================================================*/
SYSTEM_STATUS ATMLIB_MPL_DISK_MAN_Term(void)
{
    ATM_DEBUG_DEFINE_FUNC(ATMLIB_MPL_DISK_MAN_Term)
    ATM_LOG_LOW_REPORT_0("Start");
    return ATMLIB_MPL_DISK_MAN_STATUS_OK;
}

/*===========================================================================*/
SYSTEM_STATUS ATMLIB_MPL_DISK_MAN_GetDirtyFlag(bool * is_dirty)
{
    ATM_DEBUG_DEFINE_FUNC(ATMLIB_MPL_DISK_MAN_GetDirtyFlag)
    SYSTEM_STATUS status    = ATMLIB_MPL_DISK_MAN_STATUS_OK;

    ATM_LOG_FN_ENTRY();

    ATM_LOG_LOW_REPORT_0("Start - GetDirtyFlag");
    *is_dirty = false;
    ATM_LOG_LOW_REPORT_1("Return Dirty flag as %s", (*is_dirty)?"TRUE":"FALSE");

    ATM_LOG_FN_EXIT(status);
    return status;
}

/*===========================================================================*/
SYSTEM_STATUS ATMLIB_MPL_DISK_MAN_DiskRequest(bool requested)
{
    ATM_DEBUG_DEFINE_FUNC(ATMLIB_MPL_DISK_MAN_DiskRequest)
    ATM_LOG_LOW_REPORT_0("Start");
    return ATMLIB_MPL_DISK_MAN_STATUS_OK;
}

/*===========================================================================*/
SYSTEM_STATUS ATMLIB_MPL_DISK_MAN_IsDiskInActiveState(bool *is_disk_active)
{
    ATM_DEBUG_DEFINE_FUNC(ATMLIB_MPL_DISK_MAN_IsDiskInActiveState)
    ATM_LOG_LOW_REPORT_0("Start");
    return ATMLIB_MPL_DISK_MAN_STATUS_OK;
}

/*===========================================================================*/
SYSTEM_STATUS ATMLIB_MPL_DISK_MAN_DiskStateHandleComplete(ATMLIB_MPL_DISK_MAN_STATE disk_state)
{
    ATM_DEBUG_DEFINE_FUNC(ATMLIB_MPL_DISK_MAN_DiskStateHandleComplete)
    ATM_LOG_LOW_REPORT_0("Start");
    return ATMLIB_MPL_DISK_MAN_STATUS_OK;
}

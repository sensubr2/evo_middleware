/*****************************************************************************\
  Copyright (C) 2005  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  \Implementation details:

  ===========================================================================
  VSS file:    $Workfile: $    $Revision: $
  VSS last change:    $Author: $    $Date: $    $Modtime: $

\*****************************************************************************/


/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */
#include <string.h>

#ifdef XTVSER_FEATURE_LINUX_FILESYSTEM_SUPPORT
#include <unistd.h>
#include <stdio.h>
#include <stdlib.h>
#include <sys/wait.h>
#include <sys/time.h>
#include <assert.h>
#include <string.h>
#include <errno.h>
#endif


#include <stdarg.h>
#include <stdio.h>
/* project include files */
#include "xdebug_ng.h" 
#include "xutils_common.h"
#ifdef XTVSER_FEATURE_EXTx_FILESYSTEM_SUPPORT
#include "sam.h"
#endif
#include "xtvfsapi.h"
#include "xtvhdtests.h"
#include "xt_t048.h"
#include "xtv1_037.h"
#include "xsetup.h"
#include "xutils.h"
#include "xinfo.h"
#include "ctlg.h"
#include "xutil_disk.h"
#include "x37_utils_high.h"
#include "xdevman_xtv.h"
#include "x37_xdevman.h"

#ifdef XTVSER_CONFIG_PDM_ON
    #include "pdmapi.h"
#endif/*XTVSER_CONFIG_PDM_ON*/

#include "xinfo.h"
#include "ctlg.h"
#include "xinit_int.h"
#include "alarm.h"
#include "fsm.h"
#include "tdate.h"
#include "xclient.h"




extern XSTATUS PANEL_DeleteFile  (_in_  XCHAR* file_name);

/*****************************************************************************\
  \Definitions
\*****************************************************************************/

XDEBUG_DEFINE_FILE(__FILE__, UTLH)

/* disk drive name */
#define XTV_DRIVE "A:\\"

#define XUTIL_DISK_TEST_ID      info.c[1]
#define XUTIL_DISK_TEST_RES     info.c[2]
#define XUTIL_DISK_TEST_INTERP  info.c[3]



#ifndef UNUSED_ARG
#define UNUSED_ARG(a) {(void)(a);}
#endif

#define XUTILS_HIGH_SAM_CLIENT_ID (15)
/*****************************************************************************\
  \Constants
\*****************************************************************************/


/*****************************************************************************\
  \Variables
\*****************************************************************************/


/* handle of finite state machine */
static XHANDLE          Xutils_diskFsm = 0;
static int                  Xtvfs_context = 0;

extern XDEVMAN_USER_HANDLE XutilsHighDeviceUser;

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/
PRVFUNC XSTATUS XUTIL_DISK_FsSizeToPscSize (XI64 fs_size, XULONG *size);

PRVFUNC XSTATUS XUTIL_DISK_ConvertDriveLetterToIndexAndDeviceHandle(XCHAR driveLetter, XUSHORT *diskIndex, XDEVMAN_LOGICAL_DEVICE_HANDLE * device_handle);
PRVFUNC XSTATUS XUTIL_ConvertSizeToSeconds (_in_ XULONG size,
                                            _out_ XDURATION *duration);
PRVFUNC XSTATUS XUTIL_TotalDiskSizeInKB (_out_ XULONG *totalSpace,
                                        _out_ XULONG *freeSpace);

PUBFUNC void XUTIL_DISK_Init(void)
{
    XDEBUG_DEFINE_FUNC(XUTIL_DISK_Init)

}

/*===========================================================================*/
PUBFUNC XSTATUS XUTIL_DISK_Term(void)
{
    XDEBUG_DEFINE_FUNC(XUTIL_DISK_Term)

    XSTATUS stat = X_OK;
    return stat;
}

/*===========================================================================*/
PUBFUNC XSTATUS XUTIL_DISK_ReceiveMessage (XMSG *pMsg)
{
    XDEBUG_DEFINE_FUNC(XUTIL_DISK_ReceiveMessage)

    XSTATUS stat = X_OK;

    return stat;
}
/*===========================================================================*/
PUBFUNC XSTATUS XUTIL_DISK_ComputeApproxSizeByBitrate(XDURATION duration,
                                                      XULONG max_bitrate,
                                                      XULONG ave_bitrate,
                                                      XULONG* size _out_)
{

    XDEBUG_DEFINE_FUNC(XUTIL_DISK_ComputeApproxSizeByBitrate)

    XSTATUS stat = X_OK;

    UNUSED_ARG(max_bitrate)

    /* ave_bitrate is bits per second. to make it kilobyte per second ,
    we need to divide it by bit per kilo byte (8*1024)
    then we can use duration*ave_bitrate.*/

    ave_bitrate = ave_bitrate / BIT_PER_KILO_BYTE;

    if (duration*ave_bitrate > 0) {
        *size = (XULONG) (duration * ave_bitrate);
    }
    else {
        /* In case of overflow */
        *size = 0;
    }

    return stat;
}

/*===========================================================================*/
PUBFUNC XSTATUS XUTIL_DISK_ComputeApproxDurationByBitrate (XULONG size,
                                                           XULONG max_bitrate,
                                                           XULONG ave_bitrate,
                                                           XDURATION *duration _out_)
{

    XDEBUG_DEFINE_FUNC(XUTIL_DISK_ComputeApproxDurationByBitrate)
    XSTATUS stat = X_OK;
    XULONG internal_ave_bitrate = 1;
    UNUSED_ARG(max_bitrate)

    /* ave_bitrate is bits per second. to make it kilobyte per second ,
    we need to divide it by bit per kilo byte (8*1024)
    then we can use size/ave_bitrate.    */
    if (ave_bitrate == 0) {
        XDEBUG_ASSERT_ZERO ("bad param - ave_bitrate is zero(0) !!");
        stat = X_ERROR;
    }
    if (stat == X_OK) {
        internal_ave_bitrate = ave_bitrate;
        ave_bitrate = ave_bitrate / BIT_PER_KILO_BYTE;
        if (ave_bitrate != 0) {
            *duration = (XDURATION) size / ave_bitrate;
        } else {
            /* ave_bitrate may be zerro, this will happen since ave_bitrate is of type ulong, and while we devide 
               we may get a result smaller than 1 resulting in 0 */
            XDEBUG_WARNING_0(0u,"ave_bitrate is now zero(0) !!");
            if (size < internal_ave_bitrate){
                *duration = (XDURATION) (size * BIT_PER_KILO_BYTE) / internal_ave_bitrate;  
            } else {
                *duration = (XDURATION) (size / internal_ave_bitrate) * BIT_PER_KILO_BYTE;
            } 
        }
    } /* if (stat == X_OK) */
    return stat;
}

#ifdef XTVSER_FEATURE_LINUX_FILESYSTEM_SUPPORT  

static unsigned long timevaldiff(struct timeval * end, struct timeval * start)
{
    XDEBUG_DEFINE_FUNC(timevaldiff)
        
    unsigned long t_sec = 0;
    unsigned long t_usec = 0;

    if(end->tv_sec >= start->tv_sec )
    {

        if(end->tv_sec > start->tv_sec || end->tv_usec >= start->tv_usec)
        {
            t_sec  = end->tv_sec - start->tv_sec;
            if(end->tv_usec < start->tv_usec)
            {
                t_sec--;
                /*Calcuation in micro seconds*/
                t_usec = 1000*1000 - (start->tv_usec-end->tv_usec);
            }
            else
                t_usec = end->tv_usec - start->tv_usec;
        }
        else
        {
            /*wrap around ?! */
            XDEBUG_LOW_REPORT_0(0u, "PROFILE_DISK_ACCESS: how did we get here?" );
            assert(0);
        }   
    }
    else
    {
            /*wrap around ?! */ 
        XDEBUG_LOW_REPORT_0(0u, "PROFILE_DISK_ACCESS: how did we get here");
        assert(0);

    }
    /* FIXME : DIFF of moer than 2500 seconds can not be returned. But if u want to return more than 2500 seconds here, you have a bigger problem.*/
    return (t_sec*1000*1000 + t_usec);

}

/* This is the ext2 version which completely bypasses XDevman for now.*/
/*===========================================================================*/
PUBFUNC XSTATUS XUTIL_DiskFormat(void)
{

    XDEBUG_DEFINE_FUNC(XUTIL_DiskFormat)

    XSTATUS stat = X_OK;

    return stat;

}


#else /*XTVSER_FEATURE_LINUX_FILESYSTEM_SUPPORT*/

/*===========================================================================*/
PUBFUNC XSTATUS XUTIL_DiskFormat(void)
{

    XDEBUG_DEFINE_FUNC(XUTIL_DiskFormat)

  XSTATUS stat = X_OK;

  return stat;
}
#endif /*XTVSER_FEATURE_LINUX_FILESYSTEM_SUPPORT*/
#ifdef XTVSER_ENABLE_MULTIPLE_DEVICES_SUPPORT
PUBFUNC XSTATUS XUTIL_FormatLogicalDevice(_in_ XDEVMAN_LOGICAL_DEVICE_HANDLE hLDeviceHandle,_in_ XULONG Capability_Flag )
{
    XDEBUG_DEFINE_FUNC(XUTIL_FormatLogicalDevice)
    XSTATUS stat = X_OK;

    return stat;

}
#endif
/*===========================================================================*/
PUBFUNC XSTATUS XUTIL_DiskCleanUp(void)
{

    XDEBUG_DEFINE_FUNC(XUTIL_DiskCleanUp)

    XSTATUS    stat = X_OK;

    return stat;
}
/*===========================================================================*/
PUBFUNC XSTATUS XUTIL_DISK_RegisterCleanupProcess(_in_ PRE_CLEANUP_PROCESS_FUNC pre_cleanup_func,
                                                  _in_ CHECK_IS_IN_DB_FUNC is_in_db_func,
                                                  _in_ POST_CLEANUP_PROCESS_FUNC post_cleanup_func)
{
    XSTATUS      stat = X_OK;
    return stat;
}
/*===========================================================================*/
PUBFUNC XSTATUS XUTIL_DISK_CleanUpProcess()
{
    XDEBUG_DEFINE_FUNC(XUTIL_DISK_CleanUpProcess)

    XSTATUS      stat = X_OK;

    return stat;
}

/*===========================================================================*/
PUBFUNC XSTATUS XUTIL_DiskSizeInKB (_out_ XULONG *size)
{
    XDEBUG_DEFINE_FUNC(XUTIL_DiskSizeInKB)

    XULONG freeSpace;
    XSTATUS stat = X_OK;

    XDEBUG_EAPIENTER_0(0u, "");

    stat = XUTIL_TotalDiskSizeInKB (size,&freeSpace);

    XDEBUG_EAPIEXIT_2(0u, "size:%u, status:%d", *size, stat);

    return(stat);
}

/*===========================================================================*/
PUBFUNC XSTATUS XUTIL_DiskFreeSizeInKB (_out_ XULONG *size)
{
    XDEBUG_DEFINE_FUNC(XUTIL_DiskFreeSizeInKB)

    XULONG totalSpace;
    XSTATUS stat = X_OK;

    XDEBUG_EAPIENTER_0(0u, "");

    stat = XUTIL_TotalDiskSizeInKB (&totalSpace,size);

    XDEBUG_EAPIEXIT_2(0u, "size:%u, status:%d", *size, stat);

    return(stat);
}

/*===========================================================================*/
PUBFUNC XSTATUS XUTIL_DiskUsedSizeInKB (_out_ XULONG *size)
{
    XDEBUG_DEFINE_FUNC(XUTIL_DiskUsedSizeInKB)

    XSTATUS stat;
    XULONG totalSpace;
    XULONG freeSpace;

    XDEBUG_EAPIENTER_0(0u, "");

    stat = XUTIL_TotalDiskSizeInKB (&totalSpace,&freeSpace);

    if(stat == XSTATUS_OK) {
        *size = totalSpace - freeSpace;
    }

    XDEBUG_EAPIEXIT_2(0u, "size:%u, status:%d", *size, stat);

    return(stat);
}

/*===========================================================================*/
PUBFUNC XSTATUS XUTIL_DiskSizeInSeconds (_out_ XDURATION *duration)
{
    XDEBUG_DEFINE_FUNC(XUTIL_DiskSizeInSeconds)

    XULONG size;
    XSTATUS stat = X_OK;

    XDEBUG_EAPIENTER_0(0u, "");

    *duration = 0;

    stat = XUTIL_DiskSizeInKB (&size);
    if (stat == X_OK) {
        stat = XUTIL_ConvertSizeToSeconds (size,duration);
    }

    XDEBUG_EAPIEXIT_2(0u, "duration:%u, status:%d", *duration, stat);

    return(stat);
}

/*===========================================================================*/
PUBFUNC XSTATUS XUTIL_DiskFreeSizeInSeconds (_out_ XDURATION *duration)
{
    XDEBUG_DEFINE_FUNC(XUTIL_DiskFreeSizeInSeconds)

    XULONG size;
    XSTATUS stat = X_OK;

    XDEBUG_EAPIENTER_0(0u, "");

    *duration = 0;

    stat = XUTIL_DiskFreeSizeInKB (&size);
    if (stat == X_OK) {
        stat = XUTIL_ConvertSizeToSeconds (size,duration);
    }

    XDEBUG_EAPIEXIT_2(0u, "duration:%u, status:%d", *duration, stat);

    return(stat);
}

/*===========================================================================*/
PUBFUNC XSTATUS XUTIL_DiskUsedSizeInSeconds (_out_ XDURATION *duration)
{
    XDEBUG_DEFINE_FUNC(XUTIL_DiskUsedSizeInSeconds)

    XULONG size;
    XSTATUS stat = X_OK;

    XDEBUG_EAPIENTER_0(0u, "");

    *duration = 0;

    stat = XUTIL_DiskUsedSizeInKB (&size);

    if (stat == X_OK) {
        stat = XUTIL_ConvertSizeToSeconds (size,duration);
    }

    XDEBUG_EAPIEXIT_2(0u, "duration:%u, status:%d", *duration, stat);

    return(stat);
}

/*===========================================================================*/
PUBFUNC XSTATUS XUTIL_DISK_PrintDiskContent(void)
{

    XDEBUG_DEFINE_FUNC(XUTIL_DISK_PrintDiskContent)

    XSTATUS stat = X_OK;
    return stat;
}


/*===========================================================================*/
PUBFUNC XSTATUS XUTIL_DISK_ExecuteTest(_in_ XUCHAR* drive_id, _in_ XULONG test_id, _in_ XCDATA *pData)
{
    XDEBUG_DEFINE_FUNC(XUTIL_DISK_ExecuteTest)
    XSTATUS                             stat = X_OK;
    return stat;
}


/*===========================================================================*/
PUBFUNC XSTATUS XUTIL_DISK_AbortTest(_in_ XUCHAR* drive_id, _out_ XULONG *pResult) {

    XDEBUG_DEFINE_FUNC(XUTIL_DISK_AbortTest)
    XSTATUS     stat = X_OK;
    return stat;
}

/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS XUTIL_DISK_FsSizeToPscSize (_in_ XI64 fs_size,_out_ XULONG *size)
/*!<
  \Description: convert file system size in bytes,to catalog size in kilo bytes
  \Parameters:
  \Returns:
\*---------------------------------------------------------------------------*/
{
    //XDEBUG_DEFINE_FUNC_INFO("XUTIL_DISK_FsSizeToPscSize");
    XDEBUG_DEFINE_FUNC(XUTIL_DISK_FsSizeToPscSize)

    XLONG high;

    XI64ShiftR(&fs_size, &fs_size, 10);
    XI64GetLong(&fs_size, &high, size);

    return X_OK;
}

/*---------------------------------------------------------------------------*/

/*===========================================================================*/
PUBFUNC XSTATUS XUTIL_DISK_DisplayDiskSizes (void)
{

    XDEBUG_DEFINE_FUNC(XUTIL_DISK_DisplayDiskSizes)

    XSTATUS stat = X_OK;

    return stat;
}


/* disk drive name */
/*===========================================================================*/
PRVFUNC XSTATUS XUTIL_DISK_ConvertDriveLetterToIndexAndDeviceHandle(XCHAR driveLetter, XUSHORT *diskIndex, XDEVMAN_LOGICAL_DEVICE_HANDLE *device_handle )
{
    XDEBUG_DEFINE_FUNC(XUTIL_DISK_ConvertDriveLetterToIndexAndDeviceHandle)

    XSTATUS stat = X_OK;
    XDEVMAN_LOGICAL_DEVICE_HANDLE existingDisks[XDEVMAN_MAX_DEVICES];
    XUSHORT existingDiskCount;
    XUSHORT i = 0;
    XDEVMAN_LOGICAL_DEVICE_INFO devInfo;

    *diskIndex = XDEVMAN_MAX_DEVICES;
    stat = XDEVMAN_GetConnectedDevices(E_XDEVMAN_LOGICAL_DEVICE_TYPE_ALL,&(existingDisks[0]),&existingDiskCount);
    XERR_GO(stat == XSTATUS_OK);
    
    for(i = 0; i < existingDiskCount; i++) 
    {
        stat = XDEVMAN_GetDeviceInfo(existingDisks[i],&devInfo);
        if(stat == XSTATUS_OK) {    
            if(devInfo.deviceSpec.diskInfo.driveLetter[0] == driveLetter) {
                *diskIndex = i;
                *device_handle = existingDisks[i];
                break;
            }
        }
    }

    XDEBUG_EXIT_POINT;
    if((*diskIndex == XDEVMAN_MAX_DEVICES) && (stat == X_OK)) {
        stat = XSTATUS_ERROR;
    }
    return stat;
}

/*===========================================================================*/

PUBFUNC XSTATUS XUTIL_DriveSizeInKB (_in_ XCHAR *drvString,_out_ XULONG *size)
{
    XDEBUG_DEFINE_FUNC(XUTIL_DriveSizeInKB)

    XTVFSSpaceInfo disk;
    XSTATUS status = X_OK;
    XDEVMAN_LOGICAL_DEVICE_HANDLE logical_devHandle = XDEVMAN_ILLEGAL_HANDLE;
    
    XUSHORT i =0, diskIndex = 0;
    static XBOOL initDone = XFALSE;
    XBOOL  firsttime = XFALSE;
    static XULONG lastDriveSize[XDEVMAN_MAX_DEVICES];
    
    if(initDone == XFALSE){
    for(i = 0; i < XDEVMAN_MAX_DEVICES; i++) {
            lastDriveSize[i] = 0;
       }
        status = XUTIL_DISK_ConvertDriveLetterToIndexAndDeviceHandle(drvString[0], &diskIndex , &logical_devHandle);
        XERR_GO(status == XSTATUS_OK);

        status = XDEVMAN_SetDeviceNeed(XutilsHighDeviceUser, logical_devHandle, XDEVMAN_DEVICE_NEED_SHARE);
        XERR_GO(status == XSTATUS_OK);
    
        status = XDEVMAN_WaitForDeviceIsReadyForUser(XutilsHighDeviceUser, logical_devHandle, 60000);
        XERR_GO(status == XSTATUS_OK);
        initDone = XTRUE;
        firsttime = XTRUE;
    }

    *size = 0;

    
      status = SAM_DiskFreeSpace(XUTILS_HIGH_SAM_CLIENT_ID  ,(char *)drvString, &disk);
    if (status == XTVFS_E_POWER) /* disk power is off */
    {
        *size = lastDriveSize[diskIndex];
         XDEBUG_WARNING_2(0u,"XTVFS_DiskFreeSpace returned XTVFS_E_POWER for %s! lastDriveSize=%ld\n",drvString, *size);
        status = X_OK;
    }
    else if(status == XSTATUS_OK) {
        status = XUTIL_DISK_FsSizeToPscSize(disk.disktotalspace, size);
        if (status == XSTATUS_OK) {
            lastDriveSize[diskIndex] = *size;   /* save last value to be used for queries when the disk power is off */
    }
        
    }
    if(status == X_OK && firsttime == XTRUE){
         status = XDEVMAN_SetDeviceNeed(XutilsHighDeviceUser, logical_devHandle, XDEVMAN_DEVICE_NEED_NONE);
    }
    XDEBUG_EXIT_POINT;
    XDEBUG_HIGH_REPORT_2(0u,"Finished. status=%d size=%ld \n", status,  *size);
    return status;
}

/*===========================================================================*/
PUBFUNC XSTATUS XUTIL_DriveFreeSizeInKB (_in_ XCHAR *drvString, _out_ XULONG *size)
{
    XDEBUG_DEFINE_FUNC(XUTIL_DriveFreeSizeInKB)

    XTVFSSpaceInfo disk;
    XSTATUS stat = X_OK;
    XDEVMAN_LOGICAL_DEVICE_HANDLE logical_devHandle = XDEVMAN_ILLEGAL_HANDLE;
    XUSHORT i =0, diskIndex = 0;
    XBOOL  firsttime = XFALSE;
    static XBOOL initDone = XFALSE;
    static XULONG lastFreeSizeKb[XDEVMAN_MAX_DEVICES];

    if(initDone == XFALSE) {
        for(i = 0; i < XDEVMAN_MAX_DEVICES; i++) {
            lastFreeSizeKb[i] = 0;
        }
        initDone = XTRUE;
        stat = XUTIL_DISK_ConvertDriveLetterToIndexAndDeviceHandle(drvString[0], &diskIndex , &logical_devHandle);
        XERR_GO(stat == X_OK);

        stat = XDEVMAN_SetDeviceNeed(XutilsHighDeviceUser, logical_devHandle, XDEVMAN_DEVICE_NEED_SHARE);
        XERR_GO(stat == X_OK);
    
        stat = XDEVMAN_WaitForDeviceIsReadyForUser(XutilsHighDeviceUser, logical_devHandle, 60000);
        XERR_GO(stat == X_OK);
        firsttime = XTRUE;
    
    }
     *size = 0;
    
        stat = SAM_DiskFreeSpace( XUTILS_HIGH_SAM_CLIENT_ID ,(char *)drvString, &disk);

        if (stat == XTVFS_E_POWER) /* disk power is off */
        {
        
            *size = lastFreeSizeKb[diskIndex];
            
            XDEBUG_WARNING_2(0u,"XTVFS_DiskFreeSpace returned XTVFS_E_POWER for %s! lastFreeSizeKb=%ld\n",drvString, *size);
            stat = X_OK;
        }
    else if (stat == X_OK)
    {
        stat = XUTIL_DISK_FsSizeToPscSize(disk.diskfreespace, size);
            if (stat == X_OK)
                lastFreeSizeKb[diskIndex] = *size;
        }
    if(stat == X_OK && firsttime == XTRUE){
        stat = XDEVMAN_SetDeviceNeed(XutilsHighDeviceUser, logical_devHandle, XDEVMAN_DEVICE_NEED_NONE);
     }
    
    XDEBUG_EXIT_POINT;
    XDEBUG_HIGH_REPORT_2(0u,"Finished. stat=%d size=%ld \n", stat,  *size);

    return stat;
}

/*===========================================================================*/
PUBFUNC XSTATUS XUTIL_DriveUsedSizeInKB (_in_ XCHAR *drvString,_out_ XULONG *size)
{
    XDEBUG_DEFINE_FUNC(XUTIL_DriveUsedSizeInKB)

    XULONG size1, size2;
    XSTATUS stat;
    stat = X_OK;

    if (stat == X_OK)
        stat = XUTIL_DriveSizeInKB (drvString,&size1);
    if (stat == X_OK)
        stat = XUTIL_DriveFreeSizeInKB (drvString,&size2);
    if (stat == X_OK)
        *size = size1 - size2;
    return stat;
}

/*===========================================================================*/
PUBFUNC XSTATUS XUTIL_DriveFormat(_in_ XCHAR *drvString)
{

    return X_OK;
}
/*===========================================================================*/
PUBFUNC XSTATUS XUTIL_DRIVE_PrintDiskContent(_in_ XCHAR *drvString)
{

    return X_OK;
}


/*===========================================================================*/
PUBFUNC XSTATUS XUTIL_DRIVE_DisplayDiskSizes (void)
{

    XDEBUG_DEFINE_FUNC(XUTIL_DRIVE_DisplayDiskSizes)
    XSTATUS stat = X_OK;
    return stat;
}

/*===========================================================================*/

/*---------------------------------------------------------------------------*/

PRVFUNC XSTATUS XUTIL_TotalDiskSizeInKB (_out_ XULONG *totalSpace,
                                        _out_ XULONG *freeSpace)
/** @brief Calculates total size of all disk provided by xdevman
  * @param[out] totalSpace Pointer to total space
  * @param[out] freeSpace Pointer to free space
  * @returns XSTATUS
  */
/*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC(XUTIL_TotalDiskSizeInKB)
    XSTATUS stat = X_OK;
    XDEVMAN_LOGICAL_DEVICE_HANDLE existingDisks[XDEVMAN_MAX_DEVICES];
    XUSHORT existingDiskCount;
    XDEVMAN_LOGICAL_DEVICE_INFO devInfo;
    XTVFSSpaceInfo disk;
    XBOOL firsttime = XFALSE;
    XULONG dtotal = 0;
    XULONG dfree = 0;
    /* last values to be used when disk is off */
    static XULONG last_dtotal[XDEVMAN_MAX_DEVICES];
    static XULONG last_dfree[XDEVMAN_MAX_DEVICES];
    static XBOOL initDone = XFALSE;
    XUSHORT i = 0;
    
    if(initDone == XFALSE) {
       for(i = 0; i < XDEVMAN_MAX_DEVICES; i++) {
           last_dtotal[i] = 0;
           last_dfree[i] = 0;
       }
       initDone = XTRUE;
       firsttime = XTRUE;
    }
    

    *totalSpace = 0;
    *freeSpace = 0;

    stat = XDEVMAN_GetConnectedDevices(E_XDEVMAN_LOGICAL_DEVICE_TYPE_ALL,&(existingDisks[0]),&existingDiskCount);
    XERR_GO(stat == XSTATUS_OK);

    for(i = 0; i < existingDiskCount; i++) {
        stat = XDEVMAN_GetDeviceInfo(existingDisks[i],&devInfo);
        XERR_GO(stat == XSTATUS_OK);

        /* only for hard disk types */
        if( (devInfo.deviceType != E_XDEVMAN_LOGICAL_DEVICE_TYPE_DISK_INTERNAL) && 
            (devInfo.deviceType != E_XDEVMAN_LOGICAL_DEVICE_TYPE_DISK_RAM) &&
                (devInfo.deviceType != E_XDEVMAN_LOGICAL_DEVICE_TYPE_DISK_EXTERNAL_EXPANSION) )  {
            continue;
        }

        if(devInfo.DeviceStates.DiskStates.ActivationState != XDEVMAN_DISK_ACTIVATION_STATE_ACTIVE) {
            continue;
        }
        /*consider only disks with PVR capability*/
        if(!(devInfo.nCapabilitiesFlags & XDEVMAN_LD_CAPABILITY_PVR)) {
            continue;
        }
        if(firsttime == XTRUE){
            if (stat == X_OK)
                stat = XDEVMAN_SetDeviceNeed(XutilsHighDeviceUser, existingDisks[i], XDEVMAN_DEVICE_NEED_SHARE);
            if(stat == X_OK)
                stat = XDEVMAN_WaitForDeviceIsReadyForUser(XutilsHighDeviceUser, existingDisks[i], 60000);
        }
        if(stat == X_OK)
            stat = SAM_DiskFreeSpace( XUTILS_HIGH_SAM_CLIENT_ID ,(char *)devInfo.deviceSpec.diskInfo.driveLetter, &disk);
        {
        XERR_GO(stat == XSTATUS_OK);

        stat = XUTIL_DISK_FsSizeToPscSize(disk.disktotalspace,&dtotal);
        XERR_GO(stat == XSTATUS_OK);
            last_dtotal[existingDisks[i]] = dtotal;

        stat = XUTIL_DISK_FsSizeToPscSize(disk.diskfreespace,&dfree);
        XERR_GO(stat == XSTATUS_OK);
            last_dfree[existingDisks[i]] = dfree;
        }

        *totalSpace += dtotal;
        *freeSpace += dfree;
        if(firsttime == XTRUE)
        stat = XDEVMAN_SetDeviceNeed(XutilsHighDeviceUser, existingDisks[i], XDEVMAN_DEVICE_NEED_NONE);
          
        XDEBUG_HIGH_REPORT_4(0u,"devHandle %x Total: %d  Free: %d stat=%d\n",existingDisks[i],dtotal,dfree,stat);
    }

XDEBUG_EXIT_POINT;
    return stat;
}

/*---------------------------------------------------------------------------*/

PRVFUNC XSTATUS XUTIL_ConvertSizeToSeconds (_in_ XULONG size,
                                            _out_ XDURATION *duration)
/** @brief Converts disk size to seconds of recording time
  * @param[in] size Free size of disk(s)
  * @param[out] duration Pointer to the recording time available
  * @returns XSTATUS
  */
/*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC(XUTIL_ConvertSizeToSeconds)

    XULONG max_average = 0;
    XULONG max_bitrate = 0;
    XSTATUS stat;

    *duration = 0;

    stat = XSETUP_GetDefaultMaxBitrate (&max_bitrate);
    XERR_GO(stat == XSTATUS_OK);

    stat = XSETUP_GetDefaultAverageBitrate (&max_average);
    XERR_GO(stat == XSTATUS_OK);

    stat = XUTIL_DISK_ComputeApproxDurationByBitrate (size,max_bitrate, max_average, duration);

    XDEBUG_HIGH_REPORT_4(0u,"Size: %d  MaxBitrate: %d  MaxAvg: %d Duration: %d\n",size,max_bitrate,max_average,*duration);

XDEBUG_EXIT_POINT;
    return stat;
}
/*---------------------------------------------------------------------------*/

/* XUTIL_DISK_RunGhostFilesCleanup  () */
PUBFUNC XSTATUS  XUTIL_DISK_RunGhostFilesCleanup ( void )
/*---------------------------------------------------------------------------*/

{
    return XSTATUS_OK;
}
/*---------------------------------------------------------------------------*/
PUBFUNC XSTATUS  XUTIL_DISK_AbortGhostFilesCleanup ( void )
/*---------------------------------------------------------------------------*/
{

    return X_OK;
}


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

#include "msm_mfs_internal.h"
#include "msm_mfs.h"
#include "mfs_stubs.h"

/******************************************************************************\
  \Functions bodies
\******************************************************************************/

/*===========================================================================*/
SYSTEM_STATUS MSM_MFS_Shrec_StartRecordSession (MSM_MFS_SHREC_HANDLE    shrec_handle)
{

    SYSTEM_STATUS   sysStatus;

    XDEBUG_DEFINE_FUNC_INFO("MSM_MFS_Shrec_StartRecordSession");

    XDEBUG_TRACE1_0(" is starting ...");

    sysStatus = MSM_MFS_STATUS_OK;


    /* First of all check if the client calls with a write handle.
       If not, it doesn't have the required permissions to create
       a locator for the shrec.
    */
    if(!MSM_MFS_INTERNAL_IS_WRITE_HANDLE(shrec_handle))
    {
        sysStatus = MSM_MFS_STATUS_NO_PERMISSIONS;

        XDEBUG_ERR1_1(" wrong permissions to start the record session: handle = %#x!!",
            shrec_handle);
    }
    else
    {
        sysStatus = MSM_MFS_STATUS_OK;

        XDEBUG_TRACE1_1(" record session successfully started for the shrec: handle=%#x!!",
            shrec_handle);
    }

    return sysStatus;

}


/*===========================================================================*/
SYSTEM_STATUS MSM_MFS_Shrec_RecordSession_Running (MSM_MFS_SHREC_HANDLE shrec_handle)
{

    SYSTEM_STATUS   sysStatus;

    XDEBUG_DEFINE_FUNC_INFO("MSM_MFS_Shrec_RecordSession_Running");

    XDEBUG_TRACE1_0(" is starting ...");

    sysStatus = MSM_MFS_STATUS_OK;


    /* First of all check if the client calls with a write handle.
       If not, it doesn't have the required permissions to create
       a locator for the shrec.
    */
    if(!MSM_MFS_INTERNAL_IS_WRITE_HANDLE(shrec_handle))
    {
        sysStatus = MSM_MFS_STATUS_NO_PERMISSIONS;

        XDEBUG_ERR1_1(" wrong permissions: handle = %#x!!",
            shrec_handle);
    }
    else
    {
        sysStatus = MSM_MFS_STATUS_OK;

        XDEBUG_TRACE1_1(" record session is running for the shrec: handle=%#x!!",
            shrec_handle);
    }

    return sysStatus;
}


/*===========================================================================*/
SYSTEM_STATUS MSM_MFS_Shrec_RecordSession_Stopped (MSM_MFS_SHREC_HANDLE shrec_handle)
{

    SYSTEM_STATUS   sysStatus;


    XDEBUG_DEFINE_FUNC_INFO("MSM_MFS_Shrec_RecordSession_Stopped");

    XDEBUG_TRACE1_0(" is starting ...");

    sysStatus = MSM_MFS_STATUS_OK;


    /* First of all check if the client calls with a write handle.
       If not, it doesn't have the required permissions to create
       a locator for the shrec.
    */
    if(!MSM_MFS_INTERNAL_IS_WRITE_HANDLE(shrec_handle))
    {
        sysStatus = MSM_MFS_STATUS_NO_PERMISSIONS;

        XDEBUG_ERR1_1(" wrong permissions: handle = %#x!!",
            shrec_handle);
    }
    else
    {
        sysStatus = MSM_MFS_STATUS_OK;

        XDEBUG_TRACE1_1(" record session stopped for the shrec: handle=%#x!!",
            shrec_handle);
    }

    return sysStatus;

}


/*===========================================================================*/
SYSTEM_STATUS MSM_MFS_Shrec_EndRecordSession (MSM_MFS_SHREC_HANDLE  shrec_handle)
{
    SYSTEM_STATUS   sysStatus;


    XDEBUG_DEFINE_FUNC_INFO("MSM_MFS_Shrec_EndRecordSession");

    XDEBUG_TRACE1_0(" is starting ...");

    printf("MSM_MFS_Shrec_EndRecordSession");

    sysStatus = MSM_MFS_STATUS_OK;


    /* First of all check if the client calls with a write handle.
       If not, it doesn't have the required permissions to create
       a locator for the shrec.
    */
    if(!MSM_MFS_INTERNAL_IS_WRITE_HANDLE(shrec_handle))
    {
        sysStatus = MSM_MFS_STATUS_NO_PERMISSIONS;

        XDEBUG_ERR1_1(" wrong permissions: handle = %#x!!",
            shrec_handle);
    }
    else
    {
        sysStatus = MSM_MFS_STATUS_OK;

        XDEBUG_TRACE1_1(" record session ended for the shrec: handle=%#x!!",
            shrec_handle);
    }

    return sysStatus;
}


/*===========================================================================*/
SYSTEM_STATUS MSM_MFS_Vfile_StartPlaybackSession (MSM_MFS_VFILE_HANDLE  vfile_handle)
{

    SYSTEM_STATUS   sysStatus;


    XDEBUG_DEFINE_FUNC_INFO("MSM_MFS_Vfile_StartPlaybackSession");

    sysStatus = MSM_MFS_STATUS_OK;


    XDEBUG_TRACE1_1(" playback session started for the vfile: handle=%#x!!",
        vfile_handle);


    return sysStatus;

}


/*===========================================================================*/
SYSTEM_STATUS MSM_MFS_Vfile_PlaybackSession_Running (MSM_MFS_VFILE_HANDLE   vfile_handle)
{

    SYSTEM_STATUS   sysStatus;


    XDEBUG_DEFINE_FUNC_INFO("MSM_MFS_Vfile_PlaybackSession_Running");

    sysStatus = MSM_MFS_STATUS_OK;


    XDEBUG_TRACE1_1(" playback session is running for the vfile: handle=%#x!!",
            vfile_handle);


    return sysStatus;

}

/*===========================================================================*/
SYSTEM_STATUS MSM_MFS_Vfile_PlaybackSession_Stopped (MSM_MFS_VFILE_HANDLE   vfile_handle)
{

    SYSTEM_STATUS   sysStatus;


    XDEBUG_DEFINE_FUNC_INFO("MSM_MFS_Vfile_PlaybackSession_Stopped");


    sysStatus = MSM_MFS_STATUS_OK;


    XDEBUG_TRACE1_1(" playback session stopped for the vfile: handle=%#x!!",
            vfile_handle);


    return sysStatus;
}

/*===========================================================================*/
SYSTEM_STATUS MSM_MFS_Vfile_EndPlaybackSession (MSM_MFS_VFILE_HANDLE    vfile_handle)
{

    SYSTEM_STATUS   sysStatus;


    XDEBUG_DEFINE_FUNC_INFO("MSM_MFS_Vfile_EndPlaybackSession");

    sysStatus = MSM_MFS_STATUS_OK;


    XDEBUG_TRACE1_1(" playback ended for the vfile: handle=%#x!!",
            vfile_handle);

    return sysStatus;

}

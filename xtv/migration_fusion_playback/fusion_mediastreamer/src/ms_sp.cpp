/*****************************************************************************\
  Copyright (C) 2003  : NDS Ltd.
  
  P R O P R I E T A R Y        C O N F I D E N T I A L
  
  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.
  
  ===========================================================================
  \Implementation details:

  this file includes all the implementation for the MS_SP API. it simply calls the 
  relevant function in ms_fusion.cpp for all calls.
  ===========================================================================
  VSS file:    $Workfile: $    $Revision: $
  VSS last change:    $Author: $    $Date: $    $Modtime: $
 
\*****************************************************************************/

#include "item.hpp"
#include "ms_fusion.hpp"

using namespace MSCPP;

extern "C"
{
#include "ms_sp.h"
}
SYSTEM_STATUS MS_SP_Init(void)
{
    return MS_FUSION::Init();
}
SYSTEM_STATUS MS_SP_Term(void)
{
    return MS_FUSION::Init();
}
SYSTEM_STATUS MS_SP_SetSpeed(
    MCM_MEDIACONN_HANDLE h_media_connection,
    int32_t       speed)
{
    return MS_FUSION::SetSpeed(h_media_connection,speed);
}
SYSTEM_STATUS MS_SP_GetSpeed(
    MCM_MEDIACONN_HANDLE h_media_connection)
{
    return MS_FUSION::GetSpeed(h_media_connection);
}
SYSTEM_STATUS MS_SP_SetPosition(
    MCM_MEDIACONN_HANDLE h_media_connection,
    MS_SP_REF_POINT      reference_point,
    xint64_t             offset_in_milli)
{
    return MS_FUSION::SetPosition(h_media_connection,reference_point,offset_in_milli);
}
SYSTEM_STATUS MS_SP_GetPosition(
    MCM_MEDIACONN_HANDLE h_media_connection)
{
    return MS_FUSION::GetPosition(h_media_connection);
}
SYSTEM_STATUS MS_SP_AdvaceFrames(
    MCM_MEDIACONN_HANDLE h_media_connection,
    int32_t              num_frames)
{
    return MS_FUSION::AdvaceFrames(h_media_connection,num_frames);
}
SYSTEM_STATUS MS_SP_CreateMonitor(
    MCM_MEDIACONN_HANDLE      h_media_connection,
    MS_SP_MONITOR_EVENT_LISTENER   callback,
    MS_SP_MONITOR            *p_monitor,
    uint32_t                  user_data,
    uint32_t                  *p_monitor_id)
{
    return MS_FUSION::CreateMonitor(h_media_connection,
				    callback,
				    p_monitor,
				    user_data,
				    p_monitor_id);
}
SYSTEM_STATUS MS_SP_StartMonitor(
    uint32_t             monitor_id)
{
    return MS_FUSION::StartMonitor(monitor_id);
}
SYSTEM_STATUS MS_SP_StopMonitor(
    uint32_t             monitor_id)
{
    return MS_FUSION::StopMonitor(monitor_id);
}
SYSTEM_STATUS MS_SP_DestroyMonitor(
    uint32_t             monitor_id)
{
    return MS_FUSION::DestroyMonitor(monitor_id);
}
SYSTEM_STATUS MS_SP_RegisterSpeedListener(
    MS_SP_SPEED_LISTENER speed_listener)
{
    return MS_FUSION::RegisterSpeedListener(speed_listener);
}
SYSTEM_STATUS MS_SP_UnregisterSpeedListener(
    MS_SP_SPEED_LISTENER speed_listener)
{
    return MS_FUSION::UnregisterSpeedListener(speed_listener);
}
SYSTEM_STATUS MS_SP_RegisterPositionListener(
    MS_SP_POSITION_LISTENER position_listener)
{
    return MS_FUSION::RegisterPositionListener(position_listener);
}
SYSTEM_STATUS MS_SP_UnregisterPositionListener(
    MS_SP_POSITION_LISTENER position_listener)
{
    return MS_FUSION::UnregisterPositionListener(position_listener);
}
SYSTEM_STATUS MS_SP_RegisterFramesAdvancedListener(
    MS_SP_FRAMES_ADVANCED_LISTENER frames_advanced_listener)
{
    return MS_FUSION::RegisterFramesAdvancedListener(frames_advanced_listener);
}
SYSTEM_STATUS MS_SP_UnregisterFramesAdvancedListener(
    MS_SP_FRAMES_ADVANCED_LISTENER  frames_advanced_listener)
{
    return MS_FUSION::UnregisterFramesAdvancedListener(frames_advanced_listener);
}
SYSTEM_STATUS MS_SP_GetDuration(MCM_MEDIACONN_HANDLE h_media_connection)
{
	return MS_FUSION::GetDuration(h_media_connection);
}
SYSTEM_STATUS MS_SP_RegisterDurationListener(
    MS_SP_DURATION_LISTENER duration_listener)
{
	return MS_FUSION::RegisterDurationListener(duration_listener);
}
SYSTEM_STATUS MS_SP_UnregisterDurationListener(
    MS_SP_DURATION_LISTENER duration_listener)
{
	return MS_FUSION::UnregisterDurationListener(duration_listener);
}


void MS_SP_SetStreamPlayInfo(
    MCM_MEDIACONN_HANDLE    h_media_connection,
    XI64                    stream_offset,
    SYSTEMLOCATOR_Handle    vfile_locator)
{
    MS_FUSION_SetStreamPlayInfo(h_media_connection,
				stream_offset,
				vfile_locator); 
}
 

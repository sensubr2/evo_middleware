/*****************************************************************************\
  Copyright (C) 2004  : NDS Ltd.
 
  P R O P R I E T A R Y        C O N F I D E N T I A L
 
  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.
 
  ===========================================================================
  \Purpose: header file to override the real MSM_RANGE API 
            with MSM_RANGE_SIM API.
 
  ===========================================================================
  VSS file:    $Workfile:  $    $Revision:  $
  VSS last change:    $Author:  $    $Date: $    $Modtime: $
 
\*****************************************************************************/

#ifndef MSM_RANGE_SIM_H
#define MSM_RANGE_SIM_H




#define MSM_RANGE_RegisterListeners MSM_RANGE_SIM_RegisterListeners
#define MSM_RANGE_OpenPlaybackSession MSM_RANGE_SIM_OpenPlaybackSession
#define MSM_RANGE_ClosePlaybackSession MSM_RANGE_SIM_ClosePlaybackSession
#define MSM_RANGE_RequestRange MSM_RANGE_SIM_RequestRange
#define MSM_RANGE_PrepareRange MSM_RANGE_SIM_PrepareRange
#define MSM_RANGE_ActivateRange MSM_RANGE_SIM_ActivateRange
#define MSM_RANGE_ReleaseRange MSM_RANGE_SIM_ReleaseRange
#define MSM_RANGE_ActivationData MSM_RANGE_SIM_ActivationData

SYSTEM_STATUS MSM_RANGE_SIM_RegisterListeners(MSM_RANGE_LISTENERS   *pListeners);
SYSTEM_STATUS MSM_RANGE_SIM_OpenPlaybackSession(
    MCM_MEDIACONN_HANDLE        MCM_handle,
    MSM_RANGE_USER_COOKIE       cookie);
SYSTEM_STATUS MSM_RANGE_SIM_ClosePlaybackSession( 
    MSM_RANGE_SESSION_HANDLE   session_handle);
SYSTEM_STATUS MSM_RANGE_SIM_RequestRange(
    MSM_RANGE_SESSION_HANDLE    session_handle, 
    uint16_t                    stream_component,
    xint64_t                    range_start_by_packet,
    xint64_t                    range_end_by_packet,
    MSM_RANGE_DIRECTION         direction,
    uint16_t                    max_num_of_ranges);
SYSTEM_STATUS MSM_RANGE_SIM_PrepareRange(
    MSM_RANGE_SESSION_HANDLE    session_handle,
    MSM_RANGE_HANDLE           *pPrepare_ranges_array,
    uint16_t                    prepare_ranges_array_size);
SYSTEM_STATUS MSM_RANGE_SIM_ActivateRange(
    MSM_RANGE_SESSION_HANDLE    session_handle,
    MSM_RANGE_HANDLE           *pActive_ranges_array,
    uint16_t                    active_ranges_array_size); 
SYSTEM_STATUS MSM_RANGE_SIM_ReleaseRange (
    MSM_RANGE_SESSION_HANDLE    session_handle,
    MSM_RANGE_HANDLE           *pRelease_ranges_array,
    uint16_t                    release_ranges_array_size);
SYSTEM_STATUS MSM_RANGE_SIM_ActivationData (
    MSM_RANGE_SESSION_HANDLE    session_handle,
    uint16_t                    stream_component);



#endif /* MSM_RANGE_SIM_H */

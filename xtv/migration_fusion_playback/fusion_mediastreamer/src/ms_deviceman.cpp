/*****************************************************************************\
  Copyright (C) 2003  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  \Implementation details:

  this file includes all the implementation for the MS_DEVICEMAN API. it simply calls the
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
#include "ms_deviceman.h"

SYSTEM_STATUS MS_DEVICEMAN_Init(void)
{
    return MS_FUSION::Init();
}
SYSTEM_STATUS MS_DEVICEMAN_Term(void)
{
    return MS_FUSION::Term();
}

SYSTEM_STATUS MS_DEVICEMAN_Open(
    MCM_MEDIACONN_HANDLE h_media_connection,
    MCM_MEDIACONN_HANDLE h_replace_mc,
    MCM_MEDIACONN_TYPE mc_type,
    SYSTEMLOCATOR_Handle source_locator,
    SYSTEMLOCATOR_Handle destination_locator/*,
    MSM_PARAMS_BAG_CONN_PARAMS_BAG *p_ms_media_connection_pbag*/)
{
    return MS_FUSION::Open(h_media_connection,
			   h_replace_mc,
			   mc_type,
			   source_locator,
			   destination_locator/*,
			   p_ms_media_connection_pbag*/);
}

SYSTEM_STATUS MS_DEVICEMAN_Prepare(
    MCM_MEDIACONN_HANDLE h_media_connection,
    MSM_DEVICEMAN_Activity activity,
    const char *item_ext_info/*,
    MSM_PARAMS_BAG_CONN_PARAMS_BAG *p_ms_media_connection_pbag*/)
{
    return MS_FUSION::Prepare(h_media_connection,activity, item_ext_info/*,p_ms_media_connection_pbag*/);
}

SYSTEM_STATUS MS_DEVICEMAN_ItemConfigComponent (
    MCM_MEDIACONN_HANDLE              h_media_connection,
    MS_COMPONENT_CONFIG_OPERATION     operation,
    MS_COMPONENT_TYPE                 component,
    MS_COMPONENT_PARAMS_BAG          *p_component_params_bag)
{
    return MS_FUSION::ItemConfigComponent(h_media_connection,operation,component,p_component_params_bag);
}

SYSTEM_STATUS MS_DEVICEMAN_ItemControlComponent (
    MCM_MEDIACONN_HANDLE    h_media_connection,
    XBOOL                   is_enabled,
    MS_COMPONENT_TYPE       component)
{
    return MS_FUSION::ItemControlComponent(h_media_connection,is_enabled,component);
}

SYSTEM_STATUS MS_DEVICEMAN_Run(
    MCM_MEDIACONN_HANDLE h_media_connection/*,
    MSM_PARAMS_BAG_CONN_PARAMS_BAG *p_ms_media_connection_pbag*/)
{
    return MS_FUSION::Run(h_media_connection/*,p_ms_media_connection_pbag*/);
}
SYSTEM_STATUS MS_DEVICEMAN_Stop(
    MCM_MEDIACONN_HANDLE h_media_connection)
{
    return MS_FUSION::Stop(h_media_connection);
}
SYSTEM_STATUS MS_DEVICEMAN_Free(
    MCM_MEDIACONN_HANDLE h_media_connection,
    MSM_DEVICEMAN_Activity activity)
{
    return MS_FUSION::Free(h_media_connection,activity);
}
SYSTEM_STATUS MS_DEVICEMAN_Close(
    MCM_MEDIACONN_HANDLE h_media_connection)
{
    return MS_FUSION::Close(h_media_connection);
}

SYSTEM_STATUS MS_DEVICEMAN_SetSpeed(
    MCM_MEDIACONN_HANDLE h_media_connection,
    int32_t       speed)
{
    return MS_FUSION::SetSpeed(h_media_connection, speed);
}

SYSTEM_STATUS MS_DEVICEMAN_SetPosition(
    MCM_MEDIACONN_HANDLE h_media_connection,
    MS_SP_REF_POINT     reference_point,
    xint64_t             offset_in_milli)
{
    return MS_FUSION::SetPosition(h_media_connection, reference_point, offset_in_milli);
}

SYSTEM_STATUS MS_DEVICEMAN_GetPosition(
    MCM_MEDIACONN_HANDLE h_media_connection)
{
    return MS_FUSION::GetPosition(h_media_connection);
}

SYSTEM_STATUS MS_DEVICEMAN_TruncateSegmentedDownload(
    MCM_MEDIACONN_HANDLE h_media_connection,
    MS_SEGMENTED_DOWNLOAD_TRUNCATE_TYPE truncate_type)
{
    return MS_FUSION::TruncateSegmentedDownload(h_media_connection,truncate_type);
}

SYSTEM_STATUS MS_DEVICEMAN_RegisterActivityResponseListener(
    MS_DEVICEMAN_ACTIVITY_RESPONSE_LISTENER listener)
{
    return MS_FUSION::RegisterActivityResponseListener(listener);
}
SYSTEM_STATUS MS_DEVICEMAN_UnRegisterActivityResponseListener(
    MS_DEVICEMAN_ACTIVITY_RESPONSE_LISTENER listener)
{
    return MS_FUSION::UnRegisterActivityResponseListener(listener);
}
SYSTEM_STATUS MS_DEVICEMAN_RegisterListenerMso(
    MS_DEVICEMAN_MSO_LISTENER listener)
{
    return MS_FUSION::RegisterListenerMso(listener);
}
SYSTEM_STATUS MS_DEVICEMAN_UnRegisterListenerMso(
    MS_DEVICEMAN_MSO_LISTENER listener)
{
    return MS_FUSION::UnRegisterListenerMso(listener);
}

SYSTEM_STATUS MS_DEVICEMAN_RegisterListenerSegmentedDownloadTruncate(
    MS_DEVICEMAN_TRUNCATE_SEGMENTED_DOWNLOAD_LISTENER listener)
{
    return MS_FUSION::RegisterListenerSegmentedDownloadTruncate(listener);
}

SYSTEM_STATUS MS_DEVICEMAN_UnRegisterListenerSegmentedDownloadTruncate()
{
    return MS_FUSION::UnRegisterListenerSegmentedDownloadTruncate();
}

SYSTEM_STATUS MS_DEVICEMAN_UpdateMediaSelectionObject(
    MCM_MEDIACONN_HANDLE h_media_connection,
    SYSTEMOBJECT_HANDLE mso_handle)
{
     return MS_FUSION::UpdateMediaSelectionObject(h_media_connection,mso_handle);
}

SYSTEM_STATUS MS_DEVICEMAN_RegisterNfyConfigComponent(MSNFY_ConfigComponent func)
{
    return MS_FUSION::RegisterNfyConfigComponent(func);
}

SYSTEM_STATUS MS_DEVICEMAN_RegisterNfyControlComponent(MSNFY_ControlComponent func)
{
    return MS_FUSION::RegisterNfyControlComponent(func);
}

} /* extern C  */

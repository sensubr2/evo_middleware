/**********************************************************************
*
* Copyright (c) Cisco Systems Inc. 2016
*
* P R O P R I E T A R Y  &  C O N F I D E N T I A L
*
* The copyright of this code and related documentation together with any other
* associated intellectual property rights are vested in Cisco Systems and may
* not be used except in accordance with the terms of the license that you have
* entered into with Cisco Systems Inc.. Use of this material without an express
* license from Cisco Systems Inc. shall be an infringement of copyright and any
* other intellectual property rights that may be incorporated with this
* material.
*
***********************************************************************
*
* Project Name     : MHC SDLM Dbus Init
* Task/Module Name :
* File Name        : sdlm_dbus_init.h
* Author           : SHIV KEDIA
* Description      :
*
***********************************************************************/
#ifndef MHC_SDLM_CLIENT_DBUS_INIT_
#define MHC_SDLM_CLIENT_DBUS_INIT_
#ifdef __cplusplus
extern "C" {
#endif

#include "sdlm_internal.h"

void* SDLM_DBusThread(void* param);

void MHC_SDLM_CLIENT_NotifyVsCVT(const char * vscvtMsg);

void MHC_SDLM_CLIENT_NotifyDownloadStatus(const char * packageId, const int32_t * status);
void MHC_SDLM_CLIENT_NotifyHDDFormatStarted(const char * vscvtMsg);
void MHC_SDLM_CLIENT_NotifyPackageSignatureVerificationStatus(const char * packageId, const int32_t status);
void MHC_SDLM_CLIENT_NotifySACStatus(const int32_t status, const int32_t swdlBootStrapDelay);
void MHC_SDLM_CLIENT_NotifyDeploymentMode(const int32_t deploymentMode);
void MHC_SDLM_CLIENT_NotifyAppInstallationComplete(const int32_t appInstallationStatus);
void MHC_SDLM_CLIENT_NotifyWaitingRoomStatus(const bool inWaitingRoom);

#ifdef __cplusplus
}
#endif
#endif  // MHC_SDLM_CLIENT_DBUS_INIT_

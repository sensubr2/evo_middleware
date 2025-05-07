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
* Project Name             : MHC SDLM CLIENT [MSC]
* Task/Module Name         : MSC DBus Initlization
* File Name                : sdlm_dbus_init.cpp
* Author                   : SHIV KEDIA
* Description              : Create DBus thread for MHC SDLM CLIENT.
*
***********************************************************************/

#include <string.h>
#include "type.h"
#include "hditype.h"
#if API >= 40
#include "xtvtypes.h"
#endif
#include "apitype.h"

#include "ucos.h"
#include "coretask.h"

#include "systemconfig.h"
#include "systemutil_thread.h"
#include "sdlm_internal.h"

/* SDLM API Includes  */
#include "apisdlm.h"
#include "sdlm_log.h"
#include "sdlm_internal.h"
#include "sdlm_memman.h"


#include "msc_dbus_server.h"
#include "sdlm_dbus_init.h"


static const char *DBUS_SERVER_PATH = "/cisco/ib"; /*MSC : MHC SDLM Client*/
static const char *DBUS_SERVER_NAME = "cisco.ib";

static DBus::BusDispatcher dispatcher;
static MSCDbusServer* f_mscDbusServer = NULL;


void* SDLM_DBusThread(void* param)
{
    uint8_t err = 0;

    SDLM_DECLARE_FUNCTION("SDLM_DBusThread");


    SDLM_LOG_INFO(("MHC SDLM CLIENT SDLM_DBusThread Enter "));
    /* Wait for the task syncronisation semaphore */
    OSSemPend (task_sync_sem, 0,  &err);

    DBus::default_dispatcher = &dispatcher;
    DBus::Connection bus = DBus::Connection::SessionBus();
    bus.request_name(DBUS_SERVER_NAME);

    MSCDbusServer mscDbusServer(bus, DBUS_SERVER_PATH);

    mscDbusServer.setDBusServerInstance(&mscDbusServer);
    f_mscDbusServer = &mscDbusServer;

    /* Now return the semaphore back to the system */
    OSSemPost(task_sync_sem);

    SDLM_LOG_INFO(("MHC SDLM CLIENT SDLM_DBusThread Entering in Loop for MHC SDLM DBus Msgs "));
    // Wait for DBUS messages
    dispatcher.enter();

    SDLM_LOG_INFO(("MHC SDLM CLIENT SDLM_DBusThread Exit "));

    return NULL;
}


void MHC_SDLM_CLIENT_NotifyVsCVT(const char * vscvtMsg)
{
    SDLM_DECLARE_FUNCTION("MHC_SDLM_CLIENT_NotifyVsCVT");

    if ( f_mscDbusServer != NULL && vscvtMsg != NULL )
    {
        SDLM_LOG_INFO(("MHC_SDLM_CLIENT_NotifyVsCVT vscvtMsg:%s ", vscvtMsg));
        f_mscDbusServer->notifyVsCVT(vscvtMsg);
    }
    else
    {
        SDLM_LOG_ERROR(("MHC_SDLM_CLIENT_NotifyVsCVT null params f_mscDbusServer:%x vscvtMsg:%x ",
            f_mscDbusServer, vscvtMsg));
    }
}

void MHC_SDLM_CLIENT_NotifyDownloadStatus(const char * packageId, const int32_t * status)
{
    SDLM_DECLARE_FUNCTION("MHC_SDLM_CLIENT_NotifyVsCVT");

    if ( f_mscDbusServer != NULL && packageId != NULL && status != NULL )
    {
        SDLM_LOG_INFO(("MHC_SDLM_CLIENT_NotifyDownloadStatus packageId:%s status:%d ", packageId, *status));
        f_mscDbusServer->notifyDownloadStatus(packageId, (const int32_t &)*status);
    }
    else
    {
        SDLM_LOG_ERROR(("MHC_SDLM_CLIENT_NotifyDownloadStatus null params f_mscDbusServer:%x packageId:%x status:%x ",
            f_mscDbusServer, packageId, status));
    }
}

void MHC_SDLM_CLIENT_NotifySACStatus(const int32_t status, const int32_t swdlBootStrapDelay)
{
    SDLM_DECLARE_FUNCTION("MHC_SDLM_CLIENT_NotifySACStatus");

    if ( f_mscDbusServer != NULL)
    {
        SDLM_LOG_INFO(("MHC_SDLM_CLIENT_NotifySACStatus status : %d swdlBootStrapDelay : %d ", status, swdlBootStrapDelay));
        f_mscDbusServer->notifySACStatus(status, swdlBootStrapDelay);
    }
    else
    {
        SDLM_LOG_ERROR(("MHC_SDLM_CLIENT_NotifySACStatus null params f_mscDbusServer : %x status : %x swdlBootStrapDelay :%x ",
            f_mscDbusServer, status, swdlBootStrapDelay));
    }
}


void MHC_SDLM_CLIENT_NotifyDeploymentMode(const int32_t deploymentMode)
{
    SDLM_DECLARE_FUNCTION("MHC_SDLM_CLIENT_NotifyDeploymentMode");

    if ( f_mscDbusServer != NULL)
    {
        SDLM_LOG_INFO(("MHC_SDLM_CLIENT_NotifyDeploymentMode  deploymentMode:: %d ", deploymentMode));
        f_mscDbusServer->notifyDeploymentMode(deploymentMode);
    }
    else
    {
        SDLM_LOG_ERROR(("MHC_SDLM_CLIENT_NotifyDeploymentMode null params f_mscDbusServer:%x deploymentMode:%d ",
        f_mscDbusServer, deploymentMode));
    }
}

void MHC_SDLM_CLIENT_NotifyAppInstallationComplete(const int32_t appInstallationStatus)
{
    SDLM_DECLARE_FUNCTION("MHC_SDLM_CLIENT_NotifyAppInstallationComplete");

    if ( f_mscDbusServer != NULL)
    {
        SDLM_LOG_INFO(("MHC_SDLM_CLIENT_NotifyAppInstallationComplete  appInstallationStatus:: %d ", appInstallationStatus));
        f_mscDbusServer->notifyAppInstallationComplete(appInstallationStatus);
    }
    else
    {
        SDLM_LOG_ERROR(("appInstallationStatus null params f_mscDbusServer:%x appInstallationStatus:%d ",
        f_mscDbusServer, appInstallationStatus));
    }
}

void MHC_SDLM_CLIENT_NotifyWaitingRoomStatus(const bool inWaitingRoom)
{
    SDLM_DECLARE_FUNCTION("MHC_SDLM_CLIENT_NotifyWaitingRoomStatus");
    if ( f_mscDbusServer != NULL)
    {
        SDLM_LOG_INFO(("Notifying waitingroom status: %d ",inWaitingRoom));
        f_mscDbusServer->notifyWaitingRoomStatus(inWaitingRoom);
    }
    else
    {
        SDLM_LOG_ERROR(("Notifying waitingroom status, null params f_mscDbusServer:%x inWaitingRoom:%d ",
        f_mscDbusServer, inWaitingRoom));
    }
}

void MHC_SDLM_CLIENT_NotifyPackageSignatureVerificationStatus(const char * packageId, const int32_t status)
{
    SDLM_DECLARE_FUNCTION("MHC_SDLM_CLIENT_NotifyPackageSignatureVerificationStatus");
    SDLM_LOG_INFO(("MHC_SDLM_CLIENT_NotifyPackageSignatureVerificationStatus packageId:%s status:%d ", packageId, status));

    if ( f_mscDbusServer != NULL && packageId != NULL)
    {
        SDLM_LOG_INFO(("MHC_SDLM_CLIENT_NotifyPackageSignatureVerificationStatus packageId:%s status:%d ", packageId, status));
        f_mscDbusServer->notifyPackageSignatureVerificationStatus(packageId, status);
    }
    else
    {
        SDLM_LOG_ERROR(("MHC_SDLM_CLIENT_NotifyPackageSignatureVerificationStatus null params f_mscDbusServer:%x packageId:%x status:%x ",
            f_mscDbusServer, packageId, status));
    }
}

void MHC_SDLM_CLIENT_NotifyHDDFormatStarted(const char * vscvtMsg)
{
    SDLM_DECLARE_FUNCTION("MHC_SDLM_CLIENT_NotifyHDDFormatStarted");
    if ( f_mscDbusServer != NULL )
    {
        SDLM_LOG_INFO(("vscvtMsg:%s ", vscvtMsg));
        f_mscDbusServer->notifyHDDFormatStarted(vscvtMsg);
    }
    else
    {
        SDLM_LOG_ERROR(("NotifyHDDFormatStarted null params f_mscDbusServer:%x",f_mscDbusServer));
    }
}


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
* Project Name     : MHC SDLM CLIENT (MSC)
* Task/Module Name : MSC DBus server
* File Name        : msc_dbus_server.cpp
* Author           : SHIV KEDIA
* Description      : DBUS Interface Implementatio for MHC SDLM CLIENT
*
***********************************************************************/
#include <iostream>
#include <string>
#include <cstring>
#include "type.h"
#include "hditype.h"
#if API >= 40
#include "xtvtypes.h"
#endif
#include "apitype.h"
#include <stdbool.h>
#include "systemconfig.h"
#include "systemutil_thread.h"
#include "apimhc.h"

/* SDLM API Includes  */
#include "apisdlm.h"
#include "sdlm_log.h"

/* Intermodule Includes */
#include "sdlm_internal.h"
#include "sdlm_cc_internal.h"

/* Intermodule Includes */
#include "sdlm_mhch_if.h"

/* Intramodule Includes */
#include "sdlm_mhch_int.h"
#include "sdlm_module_handler.h"
#include "sdlm_memman.h"
#include "sdlm_sam.h"
#include "msc_dbus_server.h"

#ifdef SDLM_FLASH
#include "sdlm_flash.h"
#endif

extern SDLM_MHCH_INT_MODULE g_sdlm_module_info;

MSCDbusServer::MSCDbusServer(DBus::Connection &connection,
    const std::string& serverpath):
    DBus::IntrospectableAdaptor(),
    DBus::ObjectAdaptor(connection, serverpath)
{
    SDLM_DECLARE_FUNCTION("MSCDbusServer::MSCDbusServer");

    SDLM_LOG_INFO(("MSCDbusServer Object Created.."));
}

int32_t MSCDbusServer::startDownload(const int32_t& clientHandle, const std::string& packageId, const std::string& location)
{
    SDLM_API_STATUS status = SDLM_API_STATUS_INVALID_PARAMETER;

    SDLM_DECLARE_FUNCTION("MSCDbusServer::startDownload");

    if ( (!packageId.empty()) && (!location.empty()) )
    {
        SDLM_LOG_INFO(("startDownload packageId : %s  location : %s", packageId.c_str(), location.c_str()));
        SDLM_LOG_INFO((" clientHandle: %x", clientHandle ));

        status = SDLM_API_StartDownload(clientHandle, (uint8_t*)packageId.c_str(), (uint8_t*)location.c_str());

        SDLM_LOG_INFO(("SDLM_API_StartDownload returns status: %d", status));
    }
    else
    {
        SDLM_LOG_ERROR(("startDownload received empty params "));
    }
    return (int32_t)status;
}

int32_t MSCDbusServer::stopDownload(const int32_t& clientHandle, const std::string& packageId)
{
    SDLM_API_STATUS status = SDLM_API_STATUS_INVALID_PARAMETER;

    SDLM_DECLARE_FUNCTION("MSCDbusServer::stopDownload");

    if ( !packageId.empty() )
    {
        SDLM_LOG_INFO(("stopDownload packageId :%s ",packageId.c_str()));
        SDLM_LOG_INFO((" clientHandle: %x", clientHandle));
        status = SDLM_API_StopDownload(clientHandle,(uint8_t*) packageId.c_str());

        SDLM_LOG_INFO(("SDLM_API_StopDownload returns status:%d ",status));

    }
    else
    {
        SDLM_LOG_ERROR(("stopDownload received empty params "));
    }
    return (int32_t)status;
}

int32_t MSCDbusServer::getDownloadStatus(const int32_t& clientHandle, const std::string& packageId)
{
    SDLM_API_STATUS          status;
    SDLM_API_DOWNLOAD_STATUS down_status = SDLM_API_DOWNLOAD_UNKNOWN;

    SDLM_DECLARE_FUNCTION("MSCDbusServer::getDownloadStatus");

    if ( !packageId.empty() )
    {
        SDLM_LOG_INFO(("getDownloadStatus packageId :%s ",packageId.c_str()));
        SDLM_LOG_INFO((" clientHandle:%x", clientHandle));

        status = SDLM_API_GetDownloadStatus(clientHandle, (uint8_t*)packageId.c_str(), &down_status);
        if(status == SDLM_API_STATUS_OK)
        {
            SDLM_LOG_INFO(("SDLM_API_GetDownloadStatus returns down_status:%d ",down_status));
        }
        else
        {
            SDLM_LOG_ERROR(("SDLM_API_GetDownloadStatus failed, status:%d ", status));
        }
    }
    else
    {
        SDLM_LOG_ERROR(("getDownloadStatus received empty params "));
    }
    return (int32_t)down_status;
}

std::string MSCDbusServer::getPlatformVersion(const int32_t& clientHandle)
{

    SDLM_API_STATUS     status;
    SDLM_API_PLATFORM_VERSION_INFO ver_info = {0};
    std::string   platformVersion;

    SDLM_DECLARE_FUNCTION("MSCDbusServer::getPlatformVersion");

    SDLM_LOG_INFO(("clientHandle:%x ", clientHandle ));
    status = SDLM_API_GetPlatformVersion(clientHandle,&ver_info);
    if(status == SDLM_API_STATUS_OK)
    {
         platformVersion = ver_info.version;
         SDLM_LOG_INFO(("SDLM_API_GetPlatformVersion returns platformVersion:%s ", platformVersion.c_str()));
    }
    else
    {
        SDLM_LOG_ERROR(("SDLM_API_GetPlatformeVersion failed, status:%d ",status));
    }

    return platformVersion;
}

int32_t MSCDbusServer::getPaitStatus(const int32_t& clientHandle)
{

    SDLM_API_STATUS     status = SDLM_API_STATUS_INVALID_PARAMETER;
    SDLM_PAIT_MODULE_STATUS pait_status = SDLM_NO_MODULE_EVENTS_RECIEVED ;

    SDLM_DECLARE_FUNCTION("MSCDbusServer::getPaitStatus");
    SDLM_LOG_INFO(("clientHandle:%x ", clientHandle ));

    status = SDLM_API_GetPAITStatus(clientHandle,&pait_status);
    if(status == SDLM_API_STATUS_OK)
    {
         SDLM_LOG_INFO(("SDLM_API_GetPAITStatus returns pait_status : %d",pait_status));
    }
    else
    {
        SDLM_LOG_ERROR(("SDLM_API_GetPAITStatus failed, status:%d ",status));
    }

    return pait_status;
}


int32_t MSCDbusServer::getDownloadPercent(const int32_t& clientHandle, const std::string& packageId)
{
    SDLM_API_STATUS status;
    uint16_t download_percent = 0;

    SDLM_DECLARE_FUNCTION("MSCDbusServer::getDownloadPercent");

    if ( !packageId.empty() )
    {
        SDLM_LOG_INFO(("getDownloadPercent packageId :%s ", packageId.c_str()));
        SDLM_LOG_INFO(("clientHandle: %x", clientHandle ));

        status = SDLM_API_GetDownloadPercent(clientHandle,(uint8_t*) packageId.c_str(),&download_percent);
        if (status == SDLM_API_STATUS_OK)
        {
            SDLM_LOG_INFO(("SDLM_API_GetDownloadPercent returns download_percent in 0x:%x ", download_percent));
        }
        else
        {
            SDLM_LOG_ERROR(("SDLM_API_GetDownloadPercent failed, status:%d",status ));
        }
    }
    else
    {
        SDLM_LOG_ERROR(("getDownloadPercent received empty params "));
    }
    return (int32_t)download_percent;
}

void MSCDbusServer::setDBusServerInstance(MSCDbusServer* dbus_server)
{
    _dbus_server = dbus_server;
}

int32_t MSCDbusServer::createClient(const std::string& clientName)
{
    SDLM_API_CLIENT_INFO client_info = {0};
    SDLM_API_HANDLE      client_handle;
    SDLM_API_STATUS      status;
    uint32_t             client_name_len = 0;

    SDLM_DECLARE_FUNCTION("MSCDbusServer::createClient");

    if ( (!clientName.empty()))
    {
        SDLM_LOG_INFO(("MSCDbusServer createClient entered clientName:%s  ", clientName.c_str()));
        client_name_len = strlen(clientName.c_str());
        client_name_len = (client_name_len < SDLM_API_MAX_APPLICATION_NAME_LENGTH) ? client_name_len :
                               (SDLM_API_MAX_APPLICATION_NAME_LENGTH-1);
        strncpy (client_info.app_name, clientName.c_str(), client_name_len);

        status = SDLM_API_RegisterClient(&client_info, &client_handle);
        SDLM_LOG_INFO(("SDLM_API_RegisterClient status %d client_handle:%x ", status, client_handle));
    }
    else
    {
        SDLM_LOG_ERROR(("createClient received empty params "));
    }

    return client_handle;
}

void MSCDbusServer::deleteDownload(const int32_t& clientHandle, const std::string& sourceType, const std::string& packageUrl, const bool &subLevelsOnly)
{
    SDLM_API_STATUS      status = SDLM_API_STATUS_NOT_OK;
    STATUS delete_status = ERROR;

#ifdef ENABLE_LP64_SUPPORT
    std::cout <<"MSCDbusServer::deleteDownload";
    std::cout <<"deleteDownload method called";
#else
    SDLM_DECLARE_FUNCTION("MSCDbusServer::deleteDownload");
    SDLM_LOG_INFO(("deleteDownload method called"));
#endif /*ENABLE_LP64_SUPPORT*/

    if ( (!packageUrl.empty()))
    {
#ifdef ENABLE_LP64_SUPPORT
    std::cout <<"deleteDownload package path  : %s", packageUrl.c_str();
    std::cout <<"clientHandle  : %x", clientHandle;

#else
        SDLM_LOG_INFO(("deleteDownload package path  : %s", packageUrl.c_str()));
        SDLM_LOG_INFO(("clientHandle  : %x", clientHandle));
#endif
        status = SDLM_API_deleteDownload(clientHandle, (uint8_t*)packageUrl.c_str(), (BOOLEAN)subLevelsOnly);
#ifdef SDLM_FLASH
        if ((SDLM_API_STATUS_OK == status) &&
            (0 == strcmp(sourceType.c_str(), SDLM_MSG_SOURCE_TYPE_FLASH))) {
            SDLM_LOG_INFO(("deleteDownload success\n"));
            /* Update the number of processed packages and emit the signal if all packages are processed */
            SDLM_FLASH_Update_Packages_Processed();
        }
#endif

#ifdef ENABLE_LP64_SUPPORT
        std::cout <<"SDLM_API_deleteDownload retruns : "<< status;
#else
        SDLM_LOG_INFO(("SDLM_API_deleteDownload retruns %d", status));
#endif /*ENABLE_LP64_SUPPORT*/
    }
    else
    {
#ifdef ENABLE_LP64_SUPPORT
        std::cout <<"deleteDownload received empty params";
#else
        SDLM_LOG_ERROR(("deleteDownload received empty params "));
#endif /*ENABLE_LP64_SUPPORT*/
    }
}

void MSCDbusServer::destroyClient(const int32_t& clientHandle)
{
    SDLM_API_STATUS status;
    SDLM_API_HANDLE client_handle = clientHandle;

    SDLM_DECLARE_FUNCTION("MSCDbusServer::destroyClient");

    SDLM_LOG_INFO(("MSCDbusServer destroyClient with client_handle:%x ", client_handle));
    status = SDLM_API_UnRegisterClient(client_handle);
    SDLM_LOG_INFO(("SDLM_API_RegisterClient returns status:%d ", status));
}

void MSCDbusServer::notifyVsCVT(const std::string& vscvtMsg)
{
    SDLM_DECLARE_FUNCTION("MSCDbusServer::notifyVsCVT");

    if ( (!vscvtMsg.empty()))
    {
        ((MSC_adaptor*)this)->notifyVsCVT(vscvtMsg);
    }
    else
    {
        SDLM_LOG_ERROR(("notifyVsCVT received empty params "));
    }
}

void MSCDbusServer::notifyDownloadStatus(const std::string& packageId, const int32_t& status)
{
    SDLM_DECLARE_FUNCTION("MSCDbusServer::notifyDownloadStatus");

    if ( (!packageId.empty()))
    {
        ((MSC_adaptor*)this)->notifyDownloadStatus(packageId, status);
    }
    else
    {
        SDLM_LOG_ERROR(("notifyDownloadStatus received empty params "));
    }
}

void MSCDbusServer::notifySACStatus(const int32_t& status, const int32_t& swdlBootStrapDelay)
{
    SDLM_DECLARE_FUNCTION("MSCDbusServer::notifySACStatus");
    ((MSC_adaptor*)this)->notifySACStatus(status, swdlBootStrapDelay);
}

void MSCDbusServer::notifyDeploymentMode(const int32_t& deploymentMode)
{
    SDLM_DECLARE_FUNCTION("MSCDbusServer::notifydeploymentMode");
    ((MSC_adaptor*)this)->notifyDeploymentMode(deploymentMode);
}

void MSCDbusServer::notifyAppInstallationComplete(const int32_t& appInstallationStatus)
{
    SDLM_DECLARE_FUNCTION("MSCDbusServer::notifyAppInstallationComplete");
    ((MSC_adaptor*)this)->notifyAppInstallationComplete(appInstallationStatus);
}

void MSCDbusServer::notifyWaitingRoomStatus(const bool& inWaitingRoom)
{
    SDLM_DECLARE_FUNCTION("MSCDbusServer::notifyWaitingRoomStatus");
    ((MSC_adaptor*)this)->notifyWaitingRoomStatus(inWaitingRoom);
}

void MSCDbusServer::notifyPackageSignatureVerificationStatus(const std::string& packageId, const int32_t& status)
{
    SDLM_DECLARE_FUNCTION("MSCDbusServer::notifyPackageSignatureVerificationStatus");

    if ( (!packageId.empty()))
    {
        ((Authorization_adaptor*)this)->notifyPackageSignatureVerificationStatus(packageId, status);
    }
    else
    {
        SDLM_LOG_ERROR(("notifyPackageSignatureVerificationStatus received empty params "));
    }
}

void MSCDbusServer::setHDDPowerState(const int32_t& clientHandle, const bool& powerState)
{
    SDLM_API_HANDLE client_handle = clientHandle;
    SDLM_API_STATUS status = SDLM_API_STATUS_NOT_OK;

    SDLM_DECLARE_FUNCTION("MSCDbusServer::setHDDPowerState");

    SDLM_LOG_INFO(("MSCDbusServer setHDDPowerState with client_handle:%x ", client_handle));
    status = SDLM_API_setHDDPowerState(client_handle,(BOOLEAN)powerState);
    SDLM_LOG_INFO(("SDLM_API_setHDDPowerState returns status:%d ", status));

}

int32_t MSCDbusServer::backupInstaller(const int32_t& clientHandle, const std::string& packageUrl)
{
    STATUS status = SDLM_API_STATUS_NOT_OK;
    int8_t urlPayload[SDLM_MAX_PAYLOAD_SIZE] = {0};
    uint32_t urlLengh = 0;
    SDLM_DECLARE_FUNCTION("MSCDbusServer::backupInstaller");

    do {
        if (packageUrl.empty())
        {
            SDLM_LOG_ERROR(("backupInstaller received invalid packageUrl"));
            break;
        }
        urlLengh = strlen(packageUrl.c_str());

        if ( urlLengh > (SDLM_MAX_PAYLOAD_SIZE-1) )
        {
            SDLM_LOG_ERROR(("backupInstaller received longer url[%d] max[%d] ", urlLengh, (SDLM_MAX_PAYLOAD_SIZE-1)));
            break;
        }

        strncpy ((char*)urlPayload, packageUrl.c_str(), urlLengh);
        urlPayload[urlLengh] = '\0';
        status = SDLM_API_STATUS_OK;

        SDLM_PostEventToSDLMTask(SDLM_CC_MHCH_EV_BACKUP_INSTALLER, (void*)urlPayload, (urlLengh+1));

    } while (false);

    SDLM_LOG_INFO(("SDLM_SAM_BackupInstaller returns status:%d ", status));
    return (int32_t) status;
}

int32_t MSCDbusServer::deleteInstaller(const int32_t& clientHandle, const std::string& packageUrl)
{
    STATUS status = ERROR;
    SDLM_DECLARE_FUNCTION("MSCDbusServer::deleteInstaller");

#ifdef XTVSER_FEATURE_SAM
    if (!packageUrl.empty())
    {
        status = SDLM_SAM_DeleteInstaller((char *)packageUrl.c_str());

        SDLM_LOG_INFO(("deleteInstaller returns status: %d", status));
    }
    else
    {
        SDLM_LOG_ERROR(("deleteInstaller received invalid packageUrl"));
    }
#endif
    SDLM_LOG_INFO(("SDLM_SAM_DeleteInstaller returns status:%d ", status));
    return (int32_t) status;
}

int32_t MSCDbusServer::verifyPackageSignature(const int32_t& clientHandle, const std::string& packageId, const std::string& packageUrl)
{
    SDLM_API_STATUS status = SDLM_API_STATUS_OK;

    SDLM_DECLARE_FUNCTION("MSCDbusServer::verifyPackageSignature");

    if ( (!packageUrl.empty()) && (!packageId.empty()))
    {
        SDLM_LOG_INFO((" clientHandle: %x", clientHandle ));
        SDLM_LOG_INFO(("package id : %s", packageId.c_str()));
        SDLM_LOG_INFO(("parseCRX path : %s", packageUrl.c_str()));

        status = SDLM_API_VerifyPackageSignature(clientHandle, (uint8_t*)packageId.c_str(), (uint8_t*)packageUrl.c_str());

        SDLM_LOG_INFO(("verifyPackageSignature returns status: %d", status));
    }
    else
    {
        SDLM_LOG_ERROR(("verifyPackageSignature received invalid params "));
        status = SDLM_API_STATUS_NOT_OK;
    }
    return (int32_t)status;
}

int32_t MSCDbusServer::OTAUpdateStatus(const int32_t& clientHandle, const int32_t& otaUpdateStatus)
{
    SDLM_API_STATUS status = SDLM_API_STATUS_OK;
    SDLM_DECLARE_FUNCTION("MSCDbusServer::OTAUpdateStatus");
    SDLM_LOG_INFO((" otaUpdateStatus: %d", otaUpdateStatus ));
#ifdef SDLM_NOTIFY_OTA_UPDATE
    status = SDLM_API_SetOTA_Updated_Status(clientHandle, (SDLM_API_OTA_UPDATED_STATUS)otaUpdateStatus);
#endif
    return (int32_t)status;
}

int32_t MSCDbusServer::setSDLMPackageInfo(const int32_t& clientHandle,const std::string& pkgInfo )
{
    SDLM_API_STATUS status = SDLM_API_STATUS_NOT_OK;
    SDLM_DECLARE_FUNCTION("MSCDbusServer::SWDLInfoUpdate");
    status = SDLM_API_Set_SDLM_Package_Info(clientHandle,(uint8_t *)pkgInfo.c_str());
    return (int32_t)status;

}

int32_t MSCDbusServer::SWDLInfoUpdate(const int32_t& clientHandle, const std::string& pkgUrl )
{
    SDLM_API_STATUS status = SDLM_API_STATUS_OK;
    SDLM_DECLARE_FUNCTION("MSCDbusServer::SWDLInfoUpdate");
    status = SDLM_API_SetOTA_InfoUpdate(clientHandle, (uint8_t*)pkgUrl.c_str());
    return (int32_t)status;
}


void MSCDbusServer::acknowledgeDiskSuspend(const bool& isAllowed)
{
    SDLM_API_STATUS status = SDLM_API_STATUS_NOT_OK;
    SDLM_DECLARE_FUNCTION("MSCDbusServer::acknowledgeDiskSuspend");
    status = SDLM_API_acknowledgeDiskSuspend((BOOLEAN)isAllowed);
    SDLM_LOG_INFO(("SDLM_API_acknowledgeDiskSuspend returns status:%d ", status));
}

void MSCDbusServer::notifyHDDFormatStarted(const std::string& vscvtMsg)
{
    SDLM_DECLARE_FUNCTION("MSCDbusServer::notifyHDDFormatStarted");
    if ( (!vscvtMsg.empty()))
    {
        ((HDD_adaptor*)this)->notifyHDDFormatStarted(vscvtMsg);
    }
    else
    {
        SDLM_LOG_ERROR(("notifyVsCVT received empty params "));
    }
    SDLM_LOG_INFO(("event HDDFormatStarted"));
}

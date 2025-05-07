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
* Project Name           : MHC SDLM CLIENT (MSC)
* Task/Module Name  : MSC DBus Interface defination
* File Name                : msc_dbu_sserver.h
* Author                     : SHIV KEDIA
* Description              : DBus Interface definations for MHC SDLM CLIENT
*
***********************************************************************/
#ifndef MSC_CODE_DBUS_INTERFACE_MSC_DBUS_SERVER_H_
#define MSC_CODE_DBUS_INTERFACE_MSC_DBUS_SERVER_H_

#include <iostream>
#include <string>
#include "dbus-c++/dbus.h"

#include "dbusserverstub.h" /*Auto genrated header file*/

class MSCDbusServer : public cisco::ib::MSC_adaptor,
                                 cisco::ib::HDD_adaptor,
                                 cisco::ib::Authorization_adaptor,
                                 DBus::IntrospectableAdaptor,
                                 DBus::ObjectAdaptor{
    public:
        MSCDbusServer(DBus::Connection &connection, const std::string& serverpath);

    virtual int32_t startDownload(const int32_t& clientHandle, const std::string& packageId, const std::string& location);

    virtual int32_t stopDownload(const int32_t& clientHandle, const std::string& packageId);

    virtual int32_t getDownloadStatus(const int32_t& clientHandle, const std::string& packageId);

    virtual std::string getPlatformVersion(const int32_t& clientHandle);

    virtual int32_t getDownloadPercent(const int32_t& clientHandle, const std::string& packageId);

    virtual int32_t createClient(const std::string& clientName);

    virtual int32_t getPaitStatus(const int32_t& clientHandle);

    virtual void deleteDownload(const int32_t& clientHandle, const std::string& sourceType, const std::string& packageUrl, const bool &subLevelsOnly);

    virtual void destroyClient(const int32_t& clientHandle);

    virtual int32_t verifyPackageSignature(const int32_t& clientHandle, const std::string& pckageId, const std::string& packageUrl);

    virtual int32_t OTAUpdateStatus(const int32_t& clientHandle, const int32_t& otaUpdateStatus);

    virtual int32_t SWDLInfoUpdate(const int32_t& clientHandle,  const std::string& url);

    void setDBusServerInstance(MSCDbusServer* dbus_server);

    void notifyVsCVT(const std::string& vscvtMsg);

    void notifyDownloadStatus(const std::string& packageId, const int32_t& status);

    void notifySACStatus(const int32_t& status, const int32_t& swdlBootStrapDelay);

    void notifyDeploymentMode(const int32_t& deploymentMode);

    void notifyAppInstallationComplete(const int32_t& appInstallationStatus);

    virtual int32_t setSDLMPackageInfo(const int32_t& clientHandle, const std::string& pkgInfo );

    void notifyWaitingRoomStatus (const bool& inWaitingRoom);

    void notifyPackageSignatureVerificationStatus(const std::string& packageId, const int32_t& status);

    virtual void setHDDPowerState(const int32_t& clientHandle, const bool& powerState);

    virtual void acknowledgeDiskSuspend(const bool& isAllowed);

    void notifyHDDFormatStarted(const std::string& vscvtMsg);

    virtual int32_t backupInstaller(const int32_t& clientHandle, const std::string& packageUrl);

    virtual int32_t deleteInstaller(const int32_t& clientHandle, const std::string& packageUrl);

    private:
        MSCDbusServer* _dbus_server;
};

#endif  /*MSC_CODE_DBUS_INTERFACE_MSC_DBUS_SERVER_H_ */

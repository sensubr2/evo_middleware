/*****************************************************************************
*  Copyright (c) 2018 : Cisco Video Technologies India Pvt Ltd
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in Cisco Video Technologies India Pvt Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name            : RFRemoteApp
*  Task/Module Name        : Quickset
*  File Name               : qs_adaptor.hpp
*  Author                  : Uvaraja Pandian
*  Originated              :
*  Description             : Headers for the DBUS services exposed for the qucikset
*
******************************************************************************/

#ifndef __QS_ADAPTOR__
#define __QS_ADAPTOR__

#include "quickset_adaptor.h"

class QSServiceAdaptor : public cisco::RF4CE::Quickset_adaptor,
                         public DBus::IntrospectableAdaptor,
                         public DBus::ObjectAdaptor
{
    private:
        /*Singleton object*/
        static QSServiceAdaptor *instance;

        /*Private constructor*/
        QSServiceAdaptor(DBus::Connection &connection, const std::string & serverpath);

    public:
        /*****************************************************************************
        * Function Name :   QSServiceAdaptor::getInstance
        * Description   :   API to get the singleton instance of the QSServieAdaptor.
        * Parameters    :   [IN] DBus::Connection bus - Bus instance
        *                   [IN} char *server_path - Server path
        * Changes       :
        * Returns       :   On success, it returns the instanse of the class QSServiceAdaptor.
        *****************************************************************************/
        static QSServiceAdaptor* getInstance(DBus::Connection bus, const char *server_path);

        /*****************************************************************************
        * Function Name :   QSServiceAdaptor::createSession
        * Description   :   API to create the session.
        * Parameters    :   [IN] targetDeviceID - Vector array of Device ID
        *                   [IN} deviceType - The device which has to be configured. Such as TV/AMP/Default
        *                   [IN] edid - HDMI EDID information.
        *                   [OUT] sessionHandle - On success, it returns the valid session handle.
        *                   [OUT] statusInfo - Returns the API status and in case of internal failure
        *                         extended status will give more information.
        * Changes       :
        * Returns       :   Nothing
        *****************************************************************************/
        virtual void createSession(const std::vector< uint8_t >& targetDeviceID, const uint32_t& deviceType,
                                        const std::vector< uint8_t >& edid,
                                        uint32_t& sessionHandle, ::DBus::Struct< uint32_t, uint32_t >& statusInfo);

        /*****************************************************************************
        * Function Name :   QSServiceAdaptor::destroySession
        * Description   :   API to destroy the session.
        * Parameters    :   [IN] sessionHandle - valid session handle.
        * Changes       :
        * Returns       :   Returns the API status and in case of internal failure
        *                         extended status will give more information.
        *****************************************************************************/
        virtual ::DBus::Struct< uint32_t, uint32_t > destroySession(const uint32_t& sessionHandle);

        /*****************************************************************************
        * Function Name :   QSServiceAdaptor::getDeviceInfo
        * Description   :   Method to get the device information.
        *                   This method should be called after notifySelectDevice.
        *                   Based on the signal notifySelectDevice, the start offset and request count can be decided.
        * Parameters    :   [IN] sessionHandle - valid session handle.
        *                   [IN] startOffset - Start offset
        *                   [IN] requestCount - Total no of items required.
        *                   [OUT] deviceInfo - Array of Device information will be sent.
        *                         It will have device name, index and type of the device.
        *                   [OUT] status - API status.
        * Changes       :
        * Returns       :   Returns the API status and in case of internal failure
        *                         callback will have more information on the failure.
        *****************************************************************************/
        virtual void getDeviceInfo(const uint32_t& sessionHandle, const uint32_t& startOffset,
                                            const uint32_t& requestCount,
                                            std::vector< ::DBus::Struct< uint32_t, uint32_t, std::string > >& deviceInfo,
                                            uint32_t& status);

        /*****************************************************************************
        * Function Name :   QSServiceAdaptor::addDevice
        * Description   :   Method to add the device information to quickset
        * Parameters    :   [IN] sessionHandle - valid session handle.
        *                   [IN] deviceInfo - Device information.
        *                        It will have device name, index and type of the device.
        * Changes       :
        * Returns       :   Returns the API status and in case of internal failure
        *                         callback will have more information on the failure.
        *****************************************************************************/
        virtual uint32_t addDevice(const uint32_t& sessionHandle, const ::DBus::Struct< uint32_t, uint32_t, std::string >& deviceInfo);

        /*****************************************************************************
        * Function Name :   QSServiceAdaptor::prepareBrandList
        * Description   :   Method to prepare the brand list.
        *                   This method should be called after notifySelectBrand.
        *                   Based on the signal notifySelectBrand, the brandType can be decided.
        * Parameters    :   [IN] sessionHandle - valid session handle.
        *                   [IN] brandType - Type of the list to be used (POPULAR/OTHER) brands.
        *                   [IN] filterStr - Filter string.
        *                   [OUT] totalBrandCount - Total brands available for the given input.
        *                   [OUT] status - API status and in case of internal failure
        *                         callback will have more information on the failure.
        * Changes       :
        * Returns       :   Nothing
        *****************************************************************************/
        virtual void prepareBrandList(const uint32_t& sessionHandle, const uint32_t& brandType,
                                            const std::string& filterStr, uint32_t& totalBrandCount,
                                            uint32_t& status);

        /*****************************************************************************
        * Function Name :   QSServiceAdaptor::getBrandInfo
        * Description   :   Method to get the brand information.
        *                   This method should be called after prepareBrandList.
        *                   Based on the prepareBrandList method, the start offset and request count can be decided
        * Parameters    :   [IN] sessionHandle - valid session handle.
        *                   [IN] brandType - Type of the list to be used (POPULAR/OTHER) brands.
        *                   [IN] startOffset - Start offset.
        *                   [IN] requestCount - Requested count
        *                   [OUT] brandInfo - Brand Information which consists of Brand Name and index.
        *                   [OUT] status - API status and in case of internal failure
        *                         callback will have more information on the failure.
        * Changes       :
        * Returns       :   Nothing
        *****************************************************************************/
        virtual void getBrandInfo(const uint32_t& sessionHandle, const uint32_t& brandType,
                                        const uint32_t& startOffset, const uint32_t& requestCount,
                                        std::vector< ::DBus::Struct< uint32_t, std::string > >& brandInfo,
                                        uint32_t& status);

        /*****************************************************************************
        * Function Name :   QSServiceAdaptor::selectBrand
        * Description   :   Method to select the brand information.
        *                   Based on the prepareBrandList method, the start offset and request count can be decided
        * Parameters    :   [IN] sessionHandle - valid session handle.
        *                   [IN] brandType - Type of the list to be used (POPULAR/OTHER) brands.
        *                   [IN] brandInfo - Brand Information which consists of Brand Name and index.
        * Changes       :
        * Returns       :   API status and in case of internal failure
        *                   callback will have more information on the failure.
        *****************************************************************************/
        virtual uint32_t selectBrand(const uint32_t& sessionHandle, const uint32_t& brandType,
                                        const ::DBus::Struct< uint32_t, std::string >& brandInfo);

        /*****************************************************************************
        * Function Name :   QSServiceAdaptor::confirmWakeup
        * Description   :   Method to update the quickset that the remote device is wake up completed
        *                   This method should be called after notifyWakeupDevice.
        * Parameters    :   [IN] sessionHandle - valid session handle.
        * Changes       :
        * Returns       :   API status and in case of internal failure
        *                   callback will have more information on the failure.
        *****************************************************************************/
        virtual uint32_t confirmWakeup(const uint32_t& sessionHandle);

        /*****************************************************************************
        * Function Name :   QSServiceAdaptor::keyValidationResult
        * Description   :   Method to update the whether the key validation
        *                   This method should be called after notifyValidateKey.
        * Parameters    :   [IN] sessionHandle - valid session handle.
        *                   [IN] valStatus - Validation status
        * Changes       :
        * Returns       :   API status and in case of internal failure
        *                   callback will have more information on the failure.
        *****************************************************************************/
        virtual uint32_t keyValidationResult(const uint32_t& sessionHandle, const bool& valStatus);

        /*****************************************************************************
        * Function Name :   QSServiceAdaptor::doRestore
        * Description   :   Method to restore back to the old remote state, on failure scenarios
        *                   This method should be called after notifyValidateKey.
        * Parameters    :   [IN] sessionHandle - valid session handle.
        *                   [OUT] restoreRequired - Whether the restore is required or not.
        *                   [OUT] status - API status.
        * Changes       :
        *****************************************************************************/
        virtual void doRestore(const uint32_t& sessionHandle, bool& restoreRequired, uint32_t& status);

        /*****************************************************************************
        * Function Name :   QSServiceAdaptor::getVendorInfo
        * Description   :   Method to get vendor info
        * Parameters    :   [OUT] infoStr - null terminated info string
        *                   [OUT] statusInfo - Returns the API status and in case of internal failure
        *                         extended status will give more information.
        * Changes       :
        *****************************************************************************/
        virtual void getVendorInfo(std::string& infoStr, ::DBus::Struct< uint32_t, uint32_t >& statusInfo);

        /*****************************************************************************
        * Function Name :   QSServiceAdaptor::triggerDiagInfo
        * Description   :   Method to trigger get Dignostic information from remote
        * Parameters    :   [IN] targetDeviceID - remote mac address
        *                   [OUT] statusInfo - Returns the API status and in case of internal failure
        *                         extended status will give more information.
        * Changes       :
        *****************************************************************************/
        virtual ::DBus::Struct< uint32_t, uint32_t > triggerDiagInfo(const std::vector< uint8_t >& targetDeviceID);

        /*****************************************************************************
        * Function Name :   QSServiceAdaptor::getDiagInfo
        * Description   :   Method to get vendor info
        * Parameters    :   [IN] targetDeviceID - remote mac address
        *                   [OUT] diagInfo - Returns the quickset diagnostic information
        *                   [OUT] statusInfo - Returns the API status and in case of internal failure
        * Changes       :
        *****************************************************************************/
        virtual void getDiagInfo(const std::vector< uint8_t >& targetDeviceID, ::DBus::Struct< std::string, std::string, std::string >& diagInfo, ::DBus::Struct< uint32_t, uint32_t >& statusInfo);

        /*****************************************************************************
        * Function Name :   QSServiceAdaptor::reset
        * Description   :   Method to reset paried information of all devices from quickset library
        * Parameters    :   None
        * Changes       :
        * Returns       :   API status and in case of internal failure
        *****************************************************************************/
        virtual ::DBus::Struct< uint32_t, uint32_t > reset();

};

#endif /*__QS_ADAPTOR__*/


/*****************************************************************************
*  Copyright (c) 2015  : Cisco Systems.
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in Cisco Systems. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  DBS
*  Task/Module Name    :  SWUpgrade
*  File Name           :  swupgradeservice_proxy.cpp
*  Author              :  apradiph
*  Originated          :
*
*  Description         : Interfaces Set/Get the Proxy instances
*
*
******************************************************************************/

#ifdef ENABLE_DEBUG
#include <iostream>
#endif

#include <cstring>
#include "system_common.h"
#include "systemutil_common.h"
#include "systemitc_common.h"
#include "systemutil_ctx.h"
#include "systemutil_thread.h"

/* Gerneral includes */
#include "xtvtypes.h"
#include "ucos.h"

/* HDI includes */
#include "type.h"
#include "device.h"
#include "hditype.h"
#include "hdievent.h"
#include "hdiether.h"
#include "hdicore.h"
#include "hdidrive.h"
#ifdef CDI
#include "hdishim_common.h"
#include "hdishim_rf4ce.h"
#include "hdishim_genericrw.h"
#include "shim_vendor_data.h"
#endif

/* API includes */
#include "apitype.h"
#include "api_cmm.h"
#include "coredbg.h"
#include "apixdbg.h"
#include "dbus_utils.h"
#include "api_dev_swupgrade.h"

/* SafeC includes */
#include "safe_types.h"
#include "safe_lib_errno.h"
#include "safec_str_lib.h"

/* Module specific includes */
#include "SWUpgrade_Proxy.hpp"
#include "SWUpgradeService.hpp"

SWUpgradeServiceProxy* SWUpgradeServiceProxy::_proxy_instance = NULL;



SWUpgradeServiceProxy::SWUpgradeServiceProxy(DBus::Connection &connection, const char *path, const char *name)
    : DBus::ObjectProxy(connection, path, name)
{

}

/******************************************************************************************
 * Function: setSWUpgradeProxyInstance
 ******************************************************************************************/
/*!
 *
 * \brief      This API is sets the SWUpgradeServiceProxy instance
 *
 * \param[in]  pointer to SWUpgradeServiceProxy class
 * \param[out] None
 *
 *
 * \return     None
******************************************************************************************/
void SWUpgradeServiceProxy::setSWUpgradeProxyInstance(SWUpgradeServiceProxy* proxy_instance)
{
    RF4CEOTA_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "setSWUpgradeProxyInstance", "ENTRY!!!"));

    _proxy_instance = proxy_instance;

    RF4CEOTA_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "setSWUpgradeProxyInstance","EXIT!!!"));
}

/******************************************************************************************
 * Function: getSWUpgradeProxyInstance
 ******************************************************************************************/
/*!
 *
 * \brief      This API is gets the SWUpgradeServiceProxy instance
 *
 * \param[in]  None
 * \param[out] None
 *
 *
 * \return     pointer to SWUpgradeServiceProxy class
******************************************************************************************/
SWUpgradeServiceProxy* SWUpgradeServiceProxy::getSWUpgradeProxyInstance()
{
    RF4CEOTA_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "getSWUpgradeProxyInstance", "ENTRY!!!"));

    return _proxy_instance;
}

/***********************************************************************************************
 * Function: getDeviceSWVersion
 **********************************************************************************************/
/*!
 *
 * \brief                                            This API is to Get the device software version
 *
 * \param[in]   deviceId                             Device Index
 * \param[in]   versionStringLenMax                  Max length of the version string
                                                     to be considred by the application providing this info

 * \param[out]  versionString                        Version string
 *
 *
 * \return                                           None
 ***********************************************************************************************/
void SWUpgradeServiceProxy:: getDeviceSWVersion(const std::vector< uint8_t >& deviceId, const uint32_t& versionStringLenMax, std::string& versionString, uint32_t& status)
{
    uint32_t ret_status = 0;
    DBUS_ERROR_ID bus_err = DBUS_ERROR_ID_UNKNOWN;

    SWUPGRADE_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "SWUpgradeServiceProxy getDeviceSWVersion", "ENTRY!!!"));

    try
    {
        SWUpgrade_proxy::getDeviceSWVersion(deviceId, versionStringLenMax, versionString, ret_status);
        status = MapRf4ceAppStatusToSwupgradeStatus(ret_status);
    }

    catch(DBus::Error e)
    {
        bus_err = DBUS_UTILS_MapErrStringToId(e.name());
        status = MapRf4ceAppStatusToSwupgradeStatus(bus_err);

    }
    SWUPGRADE_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "SWUpgradeServiceProxy getDeviceSWVersion","EXIT!!!"));
}

/***********************************************************************************************
 * Function: checkDeviceSWUpgradeRequired
 ************************** *******************************************************************/
/*!
 *
 * \brief                                            This API is to check devivces swupgrade required
 * \param[in]   deviceId                             Device Index
 * \param[in]   upgradeSrcType                       type of the source for SW Upgrade  - refer enum SWUPGRADE_SOURCE_TYPE
 * \param[in]   upgradeSrc                           Upgrade source parameter
 * \param[in]   upgradeMode                          Forced or Normal - refer enum UPGRADEMODE
 *
 * \return                                           None
 ***********************************************************************************************/
void SWUpgradeServiceProxy::checkDeviceSWUpgradeRequired(const std::vector< uint8_t >& deviceId, const uint32_t& upgradeSrcType, const std::vector< uint8_t >& upgradeSrc, const uint32_t& upgradeMode, ::DBus::Struct< uint32_t, uint32_t, std::string >& statusInfo, uint32_t& status)
{
    uint32_t ret_status = 0;
    DBUS_ERROR_ID bus_err = DBUS_ERROR_ID_UNKNOWN;

    SWUPGRADE_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "SWUpgradeServiceProxy checkDeviceSWUpgradeRequired", "ENTRY!!!"));

    try
    {
        SWUpgrade_proxy::checkDeviceSWUpgradeRequired(deviceId, upgradeSrcType, upgradeSrc, upgradeMode, statusInfo, ret_status);
        status = MapRf4ceAppStatusToSwupgradeStatus(ret_status);
    }

    catch(DBus::Error e)
    {
        bus_err = DBUS_UTILS_MapErrStringToId(e.name());
        status = MapRf4ceAppStatusToSwupgradeStatus(bus_err);

    }
    SWUPGRADE_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "SWUpgradeServiceProxy checkDeviceSWUpgradeRequired","EXIT!!!"));
}

/***********************************************************************************************
 * Function: SetSWUpgradeParams
 **********************************************************************************************/
/*!
 *
 * \brief                                            This API is to set the upgrade params of the device
 *
 * \param[in]   deviceId                             Device Address
 * \param[in]   upgradeSrcType                       type of the source for SW Upgrade  - refer enum SWUPGRADE_SOURCE_TYPE
 * \param[in]   upgradeSrc                           Upgrade source parameter
 * \param[in]   upgradeMode                          Forced or Normal - refer enum UPGRADEMODE
 *
 * \return                                           status
 ***********************************************************************************************/
uint32_t SWUpgradeServiceProxy::setSWUpgradeParams(const std::vector< uint8_t >& deviceId, const uint32_t& upgradeSrcType,
                                                        const std::vector< uint8_t >& upgradeSrc, const uint32_t& upgradeMode)
{
    uint32_t ret_status = SW_UPGRADE_STATUS_NOT_OK;
    DBUS_ERROR_ID bus_err = DBUS_ERROR_ID_UNKNOWN;

    SWUPGRADE_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "SWUpgradeServiceProxy setSWUpgradeParams", "ENTRY!!!"));

    try
    {
        ret_status = SWUpgrade_proxy::setSWUpgradeParams(deviceId, upgradeSrcType, upgradeSrc, upgradeMode);
        ret_status = MapRf4ceAppStatusToSwupgradeStatus(ret_status);
    }

    catch(DBus::Error e)
    {
        bus_err = DBUS_UTILS_MapErrStringToId(e.name());
        ret_status = MapRf4ceAppStatusToSwupgradeStatus(bus_err);

    }
    SWUPGRADE_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "SWUpgradeServiceProxy setSWUpgradeParams","EXIT!!!"));
    return ret_status;
}

/***********************************************************************************************
 * Function: UpgradeDeviceSW
 **********************************************************************************************/
/*!
 *
 * \brief                                            This API initiates the Upgradation of the device software
 *
 * \param[in]   deviceId                             Device Index
 *
 * \return                                           status
 ***********************************************************************************************/
uint32_t SWUpgradeServiceProxy::upgradeDeviceSW(const std::vector< uint8_t >& deviceId)
{
    uint32_t ret_status = SW_UPGRADE_STATUS_NOT_OK;
    DBUS_ERROR_ID bus_err = DBUS_ERROR_ID_UNKNOWN;

    SWUPGRADE_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "SWUpgradeServiceProxy setSWUpgradeParams", "ENTRY!!!"));

    try
    {

        ret_status = SWUpgrade_proxy::upgradeDeviceSW(deviceId);
        ret_status = MapRf4ceAppStatusToSwupgradeStatus(ret_status);
    }

    catch(DBus::Error e)
    {
        bus_err = DBUS_UTILS_MapErrStringToId(e.name());
        ret_status = MapRf4ceAppStatusToSwupgradeStatus(bus_err);

    }
    SWUPGRADE_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "SWUpgradeServiceProxy setSWUpgradeParams","EXIT!!!"));
    return ret_status;
}

/***********************************************************************************************
 * Function: GetDeviceSWUpgradeStatus
 ***********************************************************************************************/
/*!
 *
 * \brief                                            This API gets the upgrade status of the swdownload
 *
 * \param[IN]   deviceId                             Device Index
 * \param[IN]   adaptor_instance                     Pointer to the SWUpgradeServiceAdaptor class
 *
 *
 * \return                                           None
 ***********************************************************************************************/
void SWUpgradeServiceProxy:: getDeviceSWUpgradeStatus(const std::vector< uint8_t >& deviceId, ::DBus::Struct< uint32_t, uint32_t, uint32_t, std::string, ::DBus::Struct< uint32_t, uint32_t, std::string > >& upgradestatus, uint32_t& status)
{
    uint32_t ret_status = 0;
    DBUS_ERROR_ID bus_err = DBUS_ERROR_ID_UNKNOWN;

    SWUPGRADE_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "SWUpgradeServiceProxy getDeviceSWUpgradeStatus", "ENTRY!!!"));

    try
    {
            SWUpgrade_proxy::getDeviceSWUpgradeStatus(deviceId,upgradestatus, ret_status);
            status = MapRf4ceAppStatusToSwupgradeStatus(ret_status);
    }

    catch(DBus::Error e)
    {
        bus_err = DBUS_UTILS_MapErrStringToId(e.name());
        status = MapRf4ceAppStatusToSwupgradeStatus(bus_err);

    }
    SWUPGRADE_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "SWUpgradeServiceProxy getDeviceSWUpgradeStatus","EXIT!!!"));
}

/***********************************************************************************************
 * Function: setSWupgradeCancel
 **********************************************************************************************/
/*!
 *
 * \brief                                            This API icancel the Upgradation of the device software
 *
 * \param[in]   deviceId                             Device Index
 *
 * \return                                           status
 ***********************************************************************************************/
uint32_t SWUpgradeServiceProxy::setSWupgradeCancel(const std::vector< uint8_t >& deviceId)
{
    uint32_t ret_status = SW_UPGRADE_STATUS_NOT_OK;
    DBUS_ERROR_ID bus_err = DBUS_ERROR_ID_UNKNOWN;

    SWUPGRADE_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "SWUpgradeServiceProxy setSWupgradeCancel", "ENTRY!!!"));

    try
    {
        ret_status = SWUpgrade_proxy::setSWupgradeCancel(deviceId);
        ret_status = MapRf4ceAppStatusToSwupgradeStatus(ret_status);
    }

    catch(DBus::Error e)
    {
        bus_err = DBUS_UTILS_MapErrStringToId(e.name());
        ret_status = MapRf4ceAppStatusToSwupgradeStatus(bus_err);

    }
    SWUPGRADE_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "SWUpgradeServiceProxy setSWupgradeCancel","EXIT!!!"));
    return ret_status;
}

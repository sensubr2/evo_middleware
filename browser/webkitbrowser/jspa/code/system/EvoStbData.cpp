/*****************************************************************************
*  Copyright (c) 2014  : Cisco Systems.
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in Cisco Systems. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  QT Browser
*  Task/Module Name    :  JSPA
*  File Name           :  EvoStbData.cpp
*  Author              :  Murali M
*
*  Description         :  gets the STB related Information
*
******************************************************************************/
extern "C" {
#include "type.h"
#if API >= 40
#include "xtvtypes.h"
#endif
#include "xtv1_037.h"
#include "hditype.h"
#include "apitype.h"
#include "apigui.h"
#include "apiinit.h"
#include "apiofs.h"
#include "apidlddg.h"
#include "apicagen.h"
#include "api_cmm.h"
#include "device.h"
#include "apisienq.h"
#include "apisvm.h"
#include "appmgr.h"
#include "apiprov.h"
#include "api_ffs.h"
#include "apidld.h"
#include "locator.h"
#include "api_dvci.h"

/* Nvram Includes */
#include "memcfg.h"
#include "psclite_nvram.h"
#include "storage_api.h"
#include "client_cfg.h"

/* AppEngine specific headers */
#include "appbase.h"
#include "dvbsim.h"
#include "stream.h"
#include "transportstream.h"
#include "diagnostics.h"
#include "parental.h"
#include "videoguard.h"

#include "storage.h"
#include "system.h"
#include "wkdebug.h"
#include "wkmemory.h"
}

#include <QString>
#include <QLatin1String>
#include "EvoSystemInjectable.h"
#include "EvoStringListWrapper.h"

#define WK_DBG(x) WK_JSPA_SYS_DBG(x)

typedef USHORT (*stbInjectGetMethods)(QVariantMap& jsonObj, USHORT propertyID);

typedef struct _WK_SYSTEM_STB_METHODS
{
    const char* propertyName;
    stbInjectGetMethods getter;
} WK_SYSTEM_STB_METHODS;

static USHORT getManufacturerName(QVariantMap& jsonObj, USHORT propertyID);
static USHORT getModelName(QVariantMap& jsonObj, USHORT propertyID);
static USHORT getHardwareVersion(QVariantMap& jsonObj, USHORT propertyID);
static USHORT getSerialNo(QVariantMap& jsonObj, USHORT propertyID);
static USHORT getChipsetId(QVariantMap& jsonObj, USHORT propertyID);
static USHORT getSoftwareVersion(QVariantMap& jsonObj, USHORT propertyID);
static USHORT getLastSWUpdateDate(QVariantMap& jsonObj, USHORT propertyID);
static USHORT getCountry(QVariantMap& jsonObj, USHORT propertyID);
static USHORT getRegion(QVariantMap& jsonObj, USHORT propertyID);
static USHORT getStbId(QVariantMap& jsonObj, USHORT propertyID);

// STB Info related properties
static WK_SYSTEM_STB_METHODS f_stbMethods[] =
{
    {"manufacturerName", getManufacturerName},
    {"modelName", getModelName},
    {"hardwareVersion", getHardwareVersion},
    {"serialNo", getSerialNo},
    {"chipsetId", getChipsetId},
    {"softwareVersion", getSoftwareVersion},
    {"lastSWUpdateDate", getLastSWUpdateDate},
    {"country", getCountry},
    {"region", getRegion},
    {"stbId", getStbId}
};

int getStbData(QVariantMap& jsonObj, const QVariantList& options)
{
    EvoStringListWrapper optionsList = options;
    USHORT result = ErrorType::ERROR_NONE;
    USHORT stbPropSize = 0,
           loopCounter = 0;

    WK_ENTRY_DBG();

    stbPropSize = sizeof(f_stbMethods)/sizeof(WK_SYSTEM_STB_METHODS);

    /* parsing the System methods for valid property */
    for (loopCounter = 0; loopCounter < stbPropSize; ++loopCounter) {
        if ((result == ErrorType::ERROR_NONE)
            && optionsList.contains(f_stbMethods[loopCounter].propertyName)) {
            WK_DBG(("getStbData : valid property name [%s]", f_stbMethods[loopCounter].propertyName));
            if (f_stbMethods[loopCounter].getter) {
                result = f_stbMethods[loopCounter].getter(jsonObj, loopCounter);
            } else {
                WK_ERROR_DBG(("getStbData: getter is NULL"));
            }
        } else if (result != ErrorType::ERROR_NONE) {
            WK_ERROR_DBG(("getStbData failed: [%d]", result));
            break;
        }
    }

    WK_DBG(("getStbData status : [%d]", result));

    WK_EXIT_DBG();

    return result;
}

static USHORT getManufacturerName(QVariantMap& jsonObj, USHORT propertyID)
{
    STATUS status = ERROR;
    UBYTE data[MAX_STB_PROP_DATA_LENGTH] = {0};
    ULONG length = 0;
    USHORT result = ErrorType::ERROR_NONE;

    status = ENGAPIDiagnosticsGetSTBProperty(PROPERTY_MANUFACTURER_NAME, data, &length);
    if (status == OK) {
        WK_DBG(("MANUFACTURER_NAME [%s] length [%d]", data, length));
        jsonObj.insert(QLatin1String(f_stbMethods[propertyID].propertyName),
                       QVariant(QLatin1String(reinterpret_cast<const char*>(data))));
    } else {
        WK_ERROR_DBG(("getManufacturerName: Failed status [%d] ", status));
        result = ErrorType::ERROR_INFORMATION_UNAVAILABLE;
    }

    return result;
}

static USHORT getModelName(QVariantMap& jsonObj, USHORT propertyID)
{
    STATUS status = ERROR;
    UBYTE data[MAX_STB_PROP_DATA_LENGTH] = {0};
    ULONG length = 0;
    USHORT result = ErrorType::ERROR_NONE;

    status = ENGAPIDiagnosticsGetSTBProperty(PROPERTY_MODEL_NAME, data, &length);
    if (status == OK) {
        WK_DBG(("MODEL_NAME [%s] length [%d]", data, length));
        jsonObj.insert(QLatin1String(f_stbMethods[propertyID].propertyName),
                       QVariant(QLatin1String(reinterpret_cast<const char*>(data))));
    } else {
        WK_ERROR_DBG(("getModelName: Failed return [%d]", status));
        result = ErrorType::ERROR_INFORMATION_UNAVAILABLE;
    }

    return result;
}

static USHORT getHardwareVersion(QVariantMap& jsonObj, USHORT propertyID)
{
    STATUS status = ERROR;
    USHORT result = ErrorType::ERROR_NONE;
    DIAGNOSTICS_HARDWARE hwDiagnostics = {0};

    status = ENGAPIDiagnosticsGetHardwareDiagnostics(&hwDiagnostics);
    if (status == OK) {
        WK_DBG(("HARDWARE_VERSION [%d]", hwDiagnostics.hardwareID));
        jsonObj.insert(QLatin1String(f_stbMethods[propertyID].propertyName),
                       QVariant(QString::number(hwDiagnostics.hardwareID)));
    } else {
        WK_ERROR_DBG(("getHardwareVersion: Failed return [%d]", status));
        result = ErrorType::ERROR_INFORMATION_UNAVAILABLE;
    }

    return result;
}

static USHORT getSerialNo(QVariantMap& jsonObj, USHORT propertyID)
{
    STATUS status = ERROR;
    USHORT result = ErrorType::ERROR_NONE;
    DIAGNOSTICS_HARDWARE hwDiagnostics = {0};

    status = ENGAPIDiagnosticsGetHardwareDiagnostics(&hwDiagnostics);
    if (status == OK) {
        WK_DBG(("SERIAL_NO [%lu] ", hwDiagnostics.serialNumber));
        jsonObj.insert(QLatin1String(f_stbMethods[propertyID].propertyName),
                       QVariant(QString::number(hwDiagnostics.serialNumber)));
    } else {
        WK_ERROR_DBG(("getSerialNo: Failed return [%d]", status));
        result = ErrorType::ERROR_INFORMATION_UNAVAILABLE;
    }

    return result;
}

static USHORT getChipsetId(QVariantMap& jsonObj, USHORT propertyID)
{
    STATUS status = ERROR;
    USHORT result = ErrorType::ERROR_NONE;
    UBYTE data[CA_STB_MAX_DATA_LENGTH] = {0};
    ULONG length = 0;

    status = ENGAPIDiagnosticsGetCaChipId(data, &length);
    if (status == OK) {
        WK_DBG(("CHIPSET_ID [%s] length [%d]", data, length));
        jsonObj.insert(QLatin1String(f_stbMethods[propertyID].propertyName),
                       QVariant(QLatin1String(reinterpret_cast<const char*>(data))));
    } else {
        WK_ERROR_DBG(("getChipsetId: Failed return [%d]", status));
        result = ErrorType::ERROR_INFORMATION_UNAVAILABLE;
    }

    return result;
}

static USHORT getSoftwareVersion(QVariantMap& jsonObj, USHORT propertyID)
{
    STATUS status = ERROR;
    USHORT result = ErrorType::ERROR_NONE;
    ULONG releaseNum = 0;

    status = ENGAPIDiagnosticsGetOriginalReleaseNumber(&releaseNum);
    if (status == OK) {
        WK_DBG(("SOFTWARE_VERSION [%lu]", releaseNum));
        jsonObj.insert(QLatin1String(f_stbMethods[propertyID].propertyName),
                       QVariant(QString::number(releaseNum)));
    } else {
        WK_ERROR_DBG(("getSoftwareVersion: Failed return [%d]", status));
        result = ErrorType::ERROR_INFORMATION_UNAVAILABLE;
    }

    return result;
}

static USHORT getLastSWUpdateDate(QVariantMap& jsonObj, USHORT propertyID)
{
    STATUS status = ERROR;
    USHORT result = ErrorType::ERROR_NONE;
    DIAGNOSTICS_SOFTWARE swDiagnostics = {{0}};

    status = ENGAPIDiagnosticsGetSoftwareDiagnostics(&swDiagnostics, RECVSOFTWARE);
    if (status == OK) {
        WK_DBG(("LAST_SW_UPDATE_DATE [%lu]", swDiagnostics.componentVersionDate));
        jsonObj.insert(QLatin1String(f_stbMethods[propertyID].propertyName),
                       QVariant(QString::number(swDiagnostics.componentVersionDate)));
    } else {
        WK_ERROR_DBG(("getLastSWUpdateDate: Failed return [%d]", status));
        result = ErrorType::ERROR_INFORMATION_UNAVAILABLE;
    }

    return result;
}

static USHORT getCountry(QVariantMap& jsonObj, USHORT propertyID)
{
    STATUS status = ERROR;
    USHORT result = ErrorType::ERROR_NONE;
    COUNTRY_CODE countryCode = {{0}};
    UBYTE regionID = 0;
    UBYTE *data =0;
    ULONG length = 0;

    status = ENGAPIVideoguardGetCountryAndRegion(&countryCode, &regionID);
    if (status == OK) {
        data = (UBYTE *)WKMEMORY_Malloc(sizeof(countryCode.country)+1);
        if (data){
            memcpy(data, countryCode.country, sizeof(countryCode.country));
            length = sizeof(countryCode.country);
            data[length] = '\0';
            WK_DBG(("COUNTRY [%s] length [%d]", data, length));
            jsonObj.insert(QLatin1String(f_stbMethods[propertyID].propertyName),
                           QVariant(QLatin1String(reinterpret_cast<const char*>(data))));
        } else {
            WK_ERROR_DBG(("WKMEMORY_Malloc: failed size [%d]", (sizeof(countryCode.country)+1)));
            result = ErrorType::ERROR_INFORMATION_UNAVAILABLE;
        }
    } else {
        WK_ERROR_DBG(("getCountry: Failed return [%d]", status));
        result = ErrorType::ERROR_INFORMATION_UNAVAILABLE;
    }

    if (data) {
        WKMEMORY_Free(data);
        data = 0;
    }

    return result;
}

static USHORT getRegion(QVariantMap& jsonObj, USHORT propertyID)
{
    STATUS status = ERROR;
    USHORT result = ErrorType::ERROR_NONE;
    COUNTRY_CODE countryCode = {{0}};
    UBYTE regionID = 0;

    status = ENGAPIVideoguardGetCountryAndRegion(&countryCode, &regionID);
    if (status == OK) {
        WK_DBG(("REGION [%ld]", regionID));
        jsonObj.insert(QLatin1String(f_stbMethods[propertyID].propertyName),
                       QVariant(QString::number(regionID)));
    } else {
        WK_ERROR_DBG(("getRegion: Failed return [%d]", status));
        result = ErrorType::ERROR_INFORMATION_UNAVAILABLE;
    }

    return result;
}

static USHORT getStbId(QVariantMap& jsonObj, USHORT propertyID)
{
    STATUS status = ERROR;
    USHORT result = ErrorType::ERROR_NONE;
    char data[CA_STB_MAX_DATA_LENGTH] = {0};
    ULONG length = 0;

    status = ENGAPIDiagnosticsGetCaStbId((UBYTE*)data, &length);
    if (status == OK) {
        QString stbId(QByteArray::fromRawData(data, length).toHex());

        WK_DBG(("STBID [%s] length [%d]", qPrintable(stbId), stbId.length()));
        jsonObj.insert(QLatin1String(f_stbMethods[propertyID].propertyName),
                       QVariant(stbId));
    } else {
        WK_ERROR_DBG(("getStbId: Failed return [%d]", status));
        result = ErrorType::ERROR_INFORMATION_UNAVAILABLE;
    }
    return result;
}




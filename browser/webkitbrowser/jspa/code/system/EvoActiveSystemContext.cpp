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
*  File Name           :  EvoActiveSystemContext.cpp
*  Author              :  Murali M
*
*  Description         :  gets the System Context related Information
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
#include "dvbeim.h"
#include "stream.h"
#include "context.h"
#include "transportstream.h"
#include "diagnostics.h"
#include "parental.h"
#include "videoguard.h"

#include "storage.h"
#include "system.h"
#include "system.h"
#include "wkdebug.h"
}

#include <QString>
#include "EvoSystemInjectable.h"
#include "EvoStringListWrapper.h"

#define WK_DBG(x)              WK_JSPA_SYS_DBG(x)
#define SERVICE_ID_MAX_BUFFER  (255)

typedef USHORT (*systemContextInjectGetMethods)(QVariantMap& jsonObj, USHORT propertyID);

typedef struct _WK_SYSTEM_CONTEXT_METHODS
{
    const char* propertyName;
    systemContextInjectGetMethods getter;
} WK_SYSTEM_CONTEXT_METHODS;

static USHORT getUserProfileID(QVariantMap& jsonObj, USHORT propertyID);
static USHORT getServiceId(QVariantMap& jsonObj, USHORT propertyID);
static USHORT getContentId(QVariantMap& jsonObj, USHORT propertyID);
static USHORT getContentInstanceId(QVariantMap& jsonObj, USHORT propertyID);
static XSTATUS getGetCurrentDecoderInfo(XCONNECTION * xConnection, STREAM_TYPE * streamType);

// System Context Info related properties
static WK_SYSTEM_CONTEXT_METHODS f_systemContextMethods[] =
{
    {"userProfileID", getUserProfileID},
    {"serviceId", getServiceId},
    {"contentId", getContentId},
    {"contentInstanceId", getContentInstanceId}
};

int getActiveSystemContextData(QVariantMap& jsonObj, const QVariantList& options)
{
    EvoStringListWrapper optionsList = options;
    USHORT result = ErrorType::ERROR_NONE;
    USHORT systemContextPropSize = 0,
           loopCounter = 0;

    WK_ENTRY_DBG();

    systemContextPropSize = sizeof(f_systemContextMethods)/sizeof(WK_SYSTEM_CONTEXT_METHODS);

    /* parsing the System methods for valid property */
    for (loopCounter = 0; loopCounter < systemContextPropSize; ++loopCounter) {
        if ((result == ErrorType::ERROR_NONE)
            && optionsList.contains(f_systemContextMethods[loopCounter].propertyName)) {
            WK_DBG(("getActiveSystemContextData : valid property name [%s]",
                f_systemContextMethods[loopCounter].propertyName));
            if (f_systemContextMethods[loopCounter].getter) {
                result = f_systemContextMethods[loopCounter].getter(jsonObj, loopCounter);
            } else {
                WK_ERROR_DBG(("getActiveSystemContextData: getter is NULL"));
            }
        } else if (result != ErrorType::ERROR_NONE) {
            WK_ERROR_DBG(("getActiveSystemContextData failed: [%d]", result));
            break;
        }
    }

    WK_DBG(("getActiveSystemContextData status : [%d]", result));

    WK_EXIT_DBG();

    return result;
}

static USHORT getUserProfileID(QVariantMap& jsonObj, USHORT propertyID)
{
    STATUS status = ERROR;
    USHORT result = ErrorType::ERROR_NONE;
    USHORT userID = 0xFFFF;

    /* TODO: UPM profile case need to handle. */
    status = ENGAPIStorageGetActiveUser(&userID);
    if (status == OK) {
        WK_DBG(("UserID [%d]", userID));
        jsonObj.insert(QLatin1String(f_systemContextMethods[propertyID].propertyName),
                       QVariant(QString::number(userID)));
    } else {
        WK_ERROR_DBG(("getUserProfileID: Failed status [%d] ", status));
        result = ErrorType::ERROR_INFORMATION_UNAVAILABLE;
    }

    return result;
}

static USHORT getServiceId(QVariantMap& jsonObj, USHORT propertyID)
{
    USHORT result = ErrorType::ERROR_INFORMATION_UNAVAILABLE;
    LOCATOR locator = { 0 };
    UBYTE dvbURL[SERVICE_ID_MAX_BUFFER + 1] = {'\0'};
    int dvbURLLength = 0;
    XSTATUS xStatus = ERROR;
    STREAM_TYPE streamType   = STREAM_TYPE_NONE;
    XCONNECTION decoderXconn = XCONNECTION_INVALID;

    xStatus = getGetCurrentDecoderInfo(&decoderXconn, &streamType);
    if ((XSTATUS_OK == xStatus)
        && (STREAM_TYPE_LIVE == streamType)) {
        xStatus  = ENGAPIStreamStateGetServiceLocator(decoderXconn, &locator);
        if (xStatus == XSTATUS_OK) {
            dvbURLLength = snprintf( reinterpret_cast<char*>(dvbURL), SERVICE_ID_MAX_BUFFER,
                           "dvb://%X.%X.%X", locator.loc.srv_ref.original_network_id,
                           locator.loc.srv_ref.transport_stream_id,
                           locator.loc.srv_ref.service_id );

            WK_DBG(("SerId [%s] copiedLen [%d]", dvbURL, dvbURLLength));

            jsonObj.insert(QLatin1String(f_systemContextMethods[propertyID].propertyName),
                           QVariant(QLatin1String(reinterpret_cast<const char*>(dvbURL))));

            result = ErrorType::ERROR_NONE;
        } else {
            WK_ERROR_DBG(("ENGAPIStreamStateGetServiceLocator: Failed return [%d]", xStatus));
        }
    } else if (XSTATUS_OK == xStatus) {
        /* TODO: Other stream type need to handle. */
        jsonObj.insert(QLatin1String(f_systemContextMethods[propertyID].propertyName),
                       QVariant(QLatin1String("")));

        result = ErrorType::ERROR_NONE;
    } else {
        WK_ERROR_DBG(("getGetCurrentDecoderInfo: Failed return [%d]", xStatus));
    }

    return result;
}

static USHORT getContentId(QVariantMap& jsonObj, USHORT propertyID)
{
    STATUS status = ERROR;
    USHORT result = ErrorType::ERROR_INFORMATION_UNAVAILABLE;
    LOCATOR locator = { 0 };
    PROGRAM_EVENT_INFO programEventInfo = { 0 };
    XSTATUS xStatus = ERROR;
    STREAM_TYPE streamType   = STREAM_TYPE_NONE;
    XCONNECTION decoderXconn = XCONNECTION_INVALID;

    xStatus = getGetCurrentDecoderInfo(&decoderXconn, &streamType);
    if ((XSTATUS_OK == xStatus)
        && (STREAM_TYPE_LIVE == streamType)) {
        xStatus = ENGAPIStreamStateGetServiceLocator(decoderXconn, &locator);
        if (xStatus == XSTATUS_OK) {
            status = ENGAPIDvbEimGetDVBEitPFProgramEventInfo(&locator.loc.srv_ref,
                                                             0,
                                                             &programEventInfo);
            if (OK != status) {
                WK_ERROR_DBG(("ENGAPIDvbEimGetDVBEitPFProgramEventInfo: Failed return [%d]", status));
            }
        } else {
            WK_ERROR_DBG(("ENGAPIStreamStateGetServiceLocator: Failed return [%d]", xStatus));
        }
    } else if (XSTATUS_OK != xStatus) {
        WK_ERROR_DBG(("getGetCurrentDecoderInfo: Failed return [%d]", xStatus));
    }

    if ((XSTATUS_OK == xStatus)
        && (OK == status)) {
        WK_DBG(("EventId [%d]", programEventInfo.event_id));
        result = ErrorType::ERROR_NONE;
        jsonObj.insert(QLatin1String(f_systemContextMethods[propertyID].propertyName),
                       QVariant(QString::number(programEventInfo.event_id)));
    } else if ((STREAM_TYPE_NONE != streamType)
                && (STREAM_TYPE_LIVE != streamType)) {
        /* TODO: Other stream type need to handle. */
        jsonObj.insert(QLatin1String(f_systemContextMethods[propertyID].propertyName),
                       QVariant(QLatin1String("")));
        result = ErrorType::ERROR_NONE;
    }

    return result;
}

static USHORT getContentInstanceId(QVariantMap& jsonObj, USHORT propertyID)
{
    STATUS status = ERROR;
    USHORT result = ErrorType::ERROR_NONE;

    /* Corresponding api need to call in future. Currently engine api is not there */
    status = OK;

    if (status == OK) {
        WK_DBG(("Content Instance ID [%d]", 0));
        jsonObj.insert(QLatin1String(f_systemContextMethods[propertyID].propertyName),
                       QVariant(QString::number(0)));
    } else {
        WK_ERROR_DBG(("getContentInstanceId: Failed return [%d]", status));
        result = ErrorType::ERROR_INFORMATION_UNAVAILABLE;
    }

    return result;
}

/* In IPC, ENGAPIStreamStateGetCurrentDecoderInfo is not available.
 * so that introduced one wrapper api for engine.
 */
static XSTATUS getGetCurrentDecoderInfo(XCONNECTION * xConnection, STREAM_TYPE * streamType)
{
    CONTEXT_ID contextId = CONTEXT_ID_INVALID;
    XSTATUS xStatus = XSTATUS_ERROR;

    if (OK == ENGAPIContextGetPrimaryContextID(&contextId)) {
        xStatus = ENGAPIStreamStateGetCurrentDecoderInfoEx(contextId, xConnection, streamType);
    }

    return xStatus;
}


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
*  File Name           :  EvoHdmi.cpp
*  Author              :  shivkumara
*
*  Description         :  gets and sets the HDMI status related Information
*
******************************************************************************/
extern "C" {
#include "type.h"
#include "device.h"
#if API >= 40
#include "xtvtypes.h"
#endif
#include "xtv1_037.h"
#include "hditype.h"
#include "hdivideo.h"
#include "apitype.h"
#include "apigui.h"
#include "apiinit.h"
#include "apiofs.h"
#include "apisvm.h"
#include "apihdtv.h"
#include "apicagen.h"
#include "apidlddg.h"
#include "api_cmm.h"
#include "device.h"
#include "apisienq.h"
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
#include "transportstream.h"
#include "parental.h"
#include "videoguard.h"
#include "corestubs.h"
#include "dvbsim.h"
#include "streamstate.h"
#include "diagnostics.h"
#include "applog.h"
#include "dvbsim.h"
#include "stream.h"
#include "storage.h"
#include "system.h"
#include "hidef.h" 
#include "wkmemory.h"
#include "wkdebug.h"
}

#include <QString>
#include "EvoSystemInjectable.h"
#include "EvoStringListWrapper.h"

#define WK_DBG(x) WK_JSPA_SYS_DBG(x)

#ifdef FEATURE_HDSUPPORT

/* HDMI status related defines */
#define PREFERRED_HD_RESOLUTION   "preferredHDResolution"
#define MANUFACTURE_NAME          "manufacturerName"
#define SERIAL_NO                 "serialNo"
#define HDMI_CONNECTION_STATE     "hdmiConnectionState"
#define HDCP_STATE                "hdcpState"

#define HDMI_SET_PROPERTIES        1

/* HDMI status related enums */
namespace HdcpState {
    enum {  
        HDCP_STATE_OFF = 1,
        HDCP_STATE_FAILED,
        HDCP_STATE_AUTHENTICATED,
        HDCP_STATE_NOT_COMPLIANT
    };
}

namespace HdmiConnectionState {
    enum {
        HDMI_STATE_NOT_CONNECTED = 1,
        HDMI_STATE_HDMI,
        HDMI_STATE_DVI
    };
}

namespace ResolutionType {
    enum {
        RES_1080p = 1,
        RES_1080i,
        RES_720p,
        RES_576p
    };
}

/* HDMI static API's */
static int getHdmiStatusinfo(QVariantMap& jsonObj, const EvoStringListWrapper& options);
static bool allocateMemoryForDiagParam(DIAGNOSTIC_PARAMETER* diagParam);
static void freeMemoryForDiagParam(DIAGNOSTIC_PARAMETER* diagParam);
static int getHdmiPreferredResolution(QVariantMap& jsonObj);
static int setHdmiPreferredResolution(const QVariantMap& jsonObj);
static int getHdmiConnectionStatus(STATUS hdmiConnectionStatus, USHORT* hdmiState);
static int getHdcpStatus(HDCP_STATUS hdcpStatus, USHORT* hdcpState);
static bool validateOptions(const QVariantList& options, bool* writeProp);

int getHdmiStatus(QVariantMap& jsonObj, const QVariantList& options)
{
    int result = ErrorType::ERROR_NONE;
    bool isValidate = false;
    bool writeProp  = false;
    EvoStringListWrapper optionsList = options;

    /* writeProp is not used in getter */
    isValidate = validateOptions(options, &writeProp);

    if (isValidate) { 
        if (optionsList.contains((const char*)PREFERRED_HD_RESOLUTION)) {
            result = getHdmiPreferredResolution(jsonObj);
        }

        if ((optionsList.contains((const char*)MANUFACTURE_NAME)
            || optionsList.contains((const char*)SERIAL_NO)
            || optionsList.contains((const char*)HDMI_CONNECTION_STATE)
            || optionsList.contains((const char*)HDCP_STATE))
            && result == ErrorType::ERROR_NONE) {
            result = getHdmiStatusinfo(jsonObj, optionsList);
        }
    } else {
         result = ErrorType::ERROR_INVALID_VALUE;
         WK_ERROR_DBG(("getHdmiStatus: property validation failed isValidate:[%d]", isValidate));
    }

    WK_DBG(("getHdmiStatus: result:[%d]", result));
    return result;
}

int setHdmiStatus(const QVariantMap& jsonObj)
{
    int result   = ErrorType::ERROR_NONE;
    bool isValidate = false;
    bool writeProp = true;
    QList<QString> checkList = jsonObj.keys();
    QVariantList list;

    for (int index = 0; index < checkList.size(); index++)
    list.append(checkList.at(index));

    isValidate = validateOptions(list, &writeProp);
    if (isValidate) {
        if (writeProp) {
            /* Checking for setter options */
            if (jsonObj.contains(QLatin1String(PREFERRED_HD_RESOLUTION))) {
                result = setHdmiPreferredResolution(jsonObj);
            }
        } else {
            WK_DBG(("setHdmiStatus: setter called for read only property writeProp:[%d]", writeProp));
            result = ErrorType::ERROR_READ_ONLY;
        }
    } else {
        result = ErrorType::ERROR_INVALID_VALUE;
        WK_ERROR_DBG(("setHdmiStatus: property validation failed isValidate:[%d]", isValidate));
    }
    WK_DBG(("setHdmiStatus: result:[%d]", result));
    return result;
} 

/***************************** static functions**************************************************/
static bool validateOptions(const QVariantList& options, bool* writeProp)
{
    bool validate = true;

    /* TODO: Below validations to be done in JS layer */
    /* Check for Read properties */
    for (int index = 0; index < options.size(); index++) {
        if (!((options[index] == QLatin1String(PREFERRED_HD_RESOLUTION))
         || (options[index] == QLatin1String(MANUFACTURE_NAME)) 
         || (options[index] == QLatin1String(SERIAL_NO))
         || (options[index] == QLatin1String(HDMI_CONNECTION_STATE)) 
         || (options[index] == QLatin1String(HDCP_STATE))
            )) {
            validate = false;
            break;
        }
    }
    if (validate && *writeProp) {
        /* check for Write properties */
        if (options.size() == HDMI_SET_PROPERTIES) {
            for(int index = 0; index < HDMI_SET_PROPERTIES; index++) {
                if (!(options[index] == QLatin1String(PREFERRED_HD_RESOLUTION))) 
                    *writeProp = false;
            }
         } else {
            *writeProp = false;
         }
         WK_DBG(("validateOptions: writeProp:[%d]", *writeProp));
    }
    WK_DBG(("validateOptions: size:[%d]", options.size()));
    return validate;
}

static int setHdmiPreferredResolution(const QVariantMap& jsonObj)
{
    int result           = ErrorType::ERROR_NONE;
    STATUS status        = ERROR;
    int prefHDResolution = 0;
    VIDEO_MODE videoMode;

    memset(&videoMode, 0, sizeof(VIDEO_MODE));

    prefHDResolution = jsonObj[QLatin1String(PREFERRED_HD_RESOLUTION)].toInt();

    switch (prefHDResolution) {
    case ResolutionType::RES_1080p:
        videoMode.resolution = DR_1920X1080P;
        break;

    case ResolutionType::RES_1080i:
        videoMode.resolution = DR_1920X1080I;
        break;

    case ResolutionType::RES_720p:
        videoMode.resolution = DR_1280X720P;
        break;

    case ResolutionType::RES_576p:
        videoMode.resolution = DR_720X576P;
        break;

    default:
        result = ErrorType::ERROR_INVALID_VALUE;
        break;
    }

    if (result != ErrorType::ERROR_INVALID_VALUE) {
        status = ENGAPIHIDEFSetActiveResolution(HDMI_AV_PORT, &videoMode);
        WK_DBG(("setHdmiStatus: ENGAPIHIDEFSetActiveResolution status:[%d]", status));
        if (status != OK) {
            result = ErrorType::ERROR_INVALID_VALUE;
        }
    }
    WK_DBG(("setHdmiStatus: result:[%d]", result));
    return result;
}

static int getHdmiPreferredResolution(QVariantMap& jsonObj)
{
    STATUS status = ERROR;
    VIDEO_MODE videoMode;
    USHORT preferredHDResolution = 0;
    int result = ErrorType::ERROR_NONE;
    
    status = ENGAPIHIDEFGetActiveResolution(HDMI_AV_PORT, &videoMode);
    if (status == OK) {
        switch (videoMode.resolution) {
        case DR_720X576P:
            preferredHDResolution = ResolutionType::RES_576p;
            break;
        case DR_1280X720P:
            preferredHDResolution = ResolutionType::RES_720p;
            break;
        case DR_1920X1080I:
            preferredHDResolution = ResolutionType::RES_1080i;
            break;
        case DR_1920X1080P:
            preferredHDResolution = ResolutionType::RES_1080p;
            break;
        default :
            result = ErrorType::ERROR_INVALID_VALUE;
        }
    } else {
        WK_ERROR_DBG(("getHdmiPreferredResolution: ENGAPIHIDEFGetActiveResolution status:[%d]", status));
        result = ErrorType::ERROR_INFORMATION_UNAVAILABLE;
    }
    
    if (result == ErrorType::ERROR_NONE)
        jsonObj.insert(QLatin1String(PREFERRED_HD_RESOLUTION), QVariant(preferredHDResolution));
    WK_DBG(("getHdmiPreferredResolution: result:[%d]", result));
    return result;
}

static int getHdmiStatusinfo(QVariantMap& jsonObj, const EvoStringListWrapper& optionsList)
{
    STATUS status              = ERROR;
    bool isAllocSuccess        = true;
    USHORT hdmiConnectionState = 0;
    USHORT hdcpState           = 0;
    DIAGNOSTIC_PARAMETER  diagParam = {{0}};
    int result = ErrorType::ERROR_NONE;

    /* Defining Local variables for properties */
    QLatin1String hdmiConnectionStateProp(HDMI_CONNECTION_STATE);
    QLatin1String hdcpStateProp(HDCP_STATE);
    QLatin1String manufactureNameProp(MANUFACTURE_NAME); 
    QLatin1String serialNoProp(SERIAL_NO);
    QLatin1String manufacturerName("undefined");
    QLatin1String serialNo("undefined");

    /* Allocating memory for eedid_diags.manufacturer
                             eedid_diags.model
                             eedid_diags.name
                             eedid_diags.vid_modes_supported */
    isAllocSuccess = allocateMemoryForDiagParam(&diagParam);

    if (isAllocSuccess) {
        status = ENGAPIDiagnosticsGetEDIDDiagnostics(&diagParam);
        WK_DBG(("getHdmiStatusinfo: ENGAPIDiagnosticsGetEDIDDiagnostics status:[%d]", status));
    } else {
        WK_ERROR_DBG(("getHdmiStatusinfo: allocateMemoryForDiagParam failed"));
        status = ERROR;
    }
    if (OK == status) {
        /* Getting manufacturere name */
        if (diagParam.eedid_diags.manufacturer) {
            manufacturerName = QLatin1String((const char*)diagParam.eedid_diags.manufacturer);
        } else {
            WK_ERROR_DBG(("getHdmiStatusinfo: getting manufacturer name failed"));
            result = ErrorType::ERROR_INVALID_VALUE;
        }

        /* Getting Model name */
        if (result != ErrorType::ERROR_INVALID_VALUE) {
            if (diagParam.eedid_diags.model) {
                serialNo = QLatin1String((const char*)diagParam.eedid_diags.model);
            } else {
                WK_ERROR_DBG(("getHdmiStatusinfo: getting Model name failed"));
                result = ErrorType::ERROR_INVALID_VALUE;
            }
        }

        /* Getting Hdmiconnection status */
        if (result != ErrorType::ERROR_INVALID_VALUE) {
            result = getHdmiConnectionStatus(diagParam.eedid_diags.hdmi_coonection_status, &hdmiConnectionState);
        }

        /* Getting Hdcp status */
        if (result != ErrorType::ERROR_INVALID_VALUE) {
            result = getHdcpStatus(diagParam.eedid_diags.hdcp_status, &hdcpState);
        }
        
        /* Filling the Json object with results */
        if (result != ErrorType::ERROR_INVALID_VALUE) {
            if (optionsList.contains(manufactureNameProp)) {
                jsonObj.insert(manufactureNameProp, QVariant(manufacturerName));
            }
            if(optionsList.contains(hdmiConnectionStateProp)) {
                jsonObj.insert(hdmiConnectionStateProp, QVariant(hdmiConnectionState));
            }
            if (optionsList.contains(hdcpStateProp)) {
                jsonObj.insert(hdcpStateProp, QVariant(hdcpState));
            }
            if (optionsList.contains(serialNoProp)) {
                jsonObj.insert(serialNoProp, QVariant(serialNo));
            }
        } else {
            WK_ERROR_DBG(("getHdmiStatusinfo: failed for one of the requested property"));
        }
    } else {
        result = ErrorType::ERROR_INFORMATION_UNAVAILABLE;
    }

    /* Freeing memory for diagParam */
    freeMemoryForDiagParam(&diagParam);
    WK_DBG(("getHdmiStatusinfo: result:[%d]", result));
    return result;
}

static int getHdmiConnectionStatus(STATUS hdmiConnectionStatus, USHORT *hdmiState)
{
    int result = ErrorType::ERROR_NONE;

    switch (hdmiConnectionStatus) {

        case HDMI_NOT_CONNECTED:
            *hdmiState = HdmiConnectionState::HDMI_STATE_NOT_CONNECTED;
            break;

        case HDMI_CONNECTED:
            *hdmiState = HdmiConnectionState::HDMI_STATE_HDMI;
            break;

        default:
            WK_ERROR_DBG(("getHdmiConnectionStatus: Invalid hdmiConnectionStatus"));
            result = ErrorType::ERROR_INVALID_VALUE;
            break;
    }
    WK_DBG(("getHdmiConnectionStatus: hdmiState:[%d] result:[%d]", *hdmiState, result));
    return result;
}

static int getHdcpStatus(HDCP_STATUS hdcpStatus, USHORT *hdcpState)
{
    int result = ErrorType::ERROR_NONE;

    /* TODO: Need to understand ENG API status values for mapping */
    switch (hdcpStatus) {
        
        case HDCP_DISABLED:
            *hdcpState = HdcpState::HDCP_STATE_OFF;
            break;

        case HDCP_OK:
            *hdcpState = HdcpState::HDCP_STATE_AUTHENTICATED;
            break;

        case HDCP_RX_NO_HDCP_SUPPORT:
            *hdcpState = HdcpState::HDCP_STATE_NOT_COMPLIANT;
            break;

        case HDCP_AUTHENTICATE_ERROR:
        case HDCP_RX_BKSV_ERROR:
        case HDCP_TX_AKSV_ERROR:
        case HDCP_REPEATER_AUTHENTICATE_ERROR:
        case HDCP_LINK_FAILURE:
        case HDCP_RX_DEVICES_EXCEEDED:
        case HDCP_REPEATER_DEPTH_EXCEEDED:
        case HDCP_NOT_ENOUGH_MEM:
        case HDCP_NO_AUTHENTICATED_LINK:
        case HDCP_REPEATER_FIFO_NOT_READY:
            *hdcpState = HdcpState::HDCP_STATE_FAILED;
            break;

        default:
            WK_ERROR_DBG(("getHdmiConnectionStatus: Invalid hdcpState"));
            result = ErrorType::ERROR_INVALID_VALUE;
            break;
        }
        WK_DBG(("getHdcpStatus: hdcpState:[%d] result:[%d]", *hdcpState, result));
        return result;
}

static bool allocateMemoryForDiagParam(DIAGNOSTIC_PARAMETER* diagParam)
{
    bool isSuccess = false;
    
    diagParam->eedid_diags.manufacturer = static_cast<BYTE*>(WKMEMORY_Malloc(EEDID_MANUFACTURER_SIZE + 1));
    if (diagParam->eedid_diags.manufacturer) {
        memset(diagParam->eedid_diags.manufacturer, 0, (EEDID_MANUFACTURER_SIZE  + 1));
    } else {
        WK_ERROR_DBG(("allocateMemoryForDiagParam: alloc failed" 
            "eedid_diags.manufacturer for %d bytes", (EEDID_MANUFACTURER_SIZE + 1)));
    }
    diagParam->eedid_diags.model= static_cast<BYTE*>(WKMEMORY_Malloc(EEDID_SERIAL_NUMBER_SIZE + 1));
    if (diagParam->eedid_diags.model) {
        memset(diagParam->eedid_diags.model, 0, (EEDID_SERIAL_NUMBER_SIZE + 1));
    } else {
        WK_ERROR_DBG(("allocateMemoryForDiagParam: alloc failed"
        "eedid_diags.model for %d bytes", (EEDID_SERIAL_NUMBER_SIZE + 1)));
    }
    diagParam->eedid_diags.name= static_cast<BYTE*>(WKMEMORY_Malloc(EEDID_NAME_SIZE + 1));
    if (diagParam->eedid_diags.name) {
        memset(diagParam->eedid_diags.name, 0, (EEDID_NAME_SIZE + 1));
    } else {
        WK_ERROR_DBG(("allocateMemoryForDiagParam: alloc failed"
        "eedid_diags.name for %d bytes", (EEDID_NAME_SIZE + 1)));
    }
    diagParam->eedid_diags.vid_modes_supported = static_cast<VIDEO_MODES_SUPPORTED*>(WKMEMORY_Malloc(sizeof(VIDEO_MODES_SUPPORTED)));
    if (diagParam->eedid_diags.vid_modes_supported) {
        memset(diagParam->eedid_diags.vid_modes_supported, 0, sizeof(VIDEO_MODES_SUPPORTED));
    } else {
        WK_ERROR_DBG(("allocateMemoryForDiagParam: alloc failed"
        "eedid_diags.vid_modes_supported for %d bytes", sizeof(VIDEO_MODES_SUPPORTED)));
    }

    if (diagParam->eedid_diags.manufacturer && diagParam->eedid_diags.model
            && diagParam->eedid_diags.name && diagParam->eedid_diags.vid_modes_supported ) {
        isSuccess = true;
    }
    return isSuccess;
}

static void freeMemoryForDiagParam(DIAGNOSTIC_PARAMETER* diagParam)
{
    if (diagParam->eedid_diags.manufacturer) {
        WKMEMORY_FreePtr((void**)&diagParam->eedid_diags.manufacturer);
    }
    if (diagParam->eedid_diags.model) {
        WKMEMORY_FreePtr((void**)&diagParam->eedid_diags.model);
    }
    if (diagParam->eedid_diags.name) {
        WKMEMORY_FreePtr((void**)&diagParam->eedid_diags.name);
    }
    if (diagParam->eedid_diags.vid_modes_supported) {
        WKMEMORY_FreePtr((void**)&diagParam->eedid_diags.vid_modes_supported);
    }
}

#endif /* FEATURE_HDSUPPORT */


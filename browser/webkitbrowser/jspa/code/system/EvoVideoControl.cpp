/*****************************************************************************
*  Copyright (c) 2013  : Cisco Systems.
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
*  File Name           :  EvoVideoControl.cpp
*  Author              :  prashanth
*
*  Description         :  gets and sets the Video related Information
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
#include "storage.h"
#include "system.h"
#include "wkdebug.h"
}

#include <QString>
#include "EvoSystemInjectable.h"

#define WK_DBG(x) WK_JSPA_SYS_DBG(x)

using namespace ErrorType;

// video control related defines
static const QLatin1String f_videoResolution("videoResolution");
static const QLatin1String f_videoOutputPrimary("videoOutputPrimary");
static const QLatin1String f_videoAspectRatio("videoAspectRatio");
static const QLatin1String f_videoFormat("videoFormat");

// video control related enums
namespace ResolutionType {
    enum {
        RESOLUTION_1080P = 1, 
        RESOLUTION_1080I = 2, 
        RESOLUTION_720P = 3, 
        RESOLUTION_576P = 4, 
        RESOLUTION_AUTOMATIC = 5,
        RESOLUTION_PREFERRED = 6
    };
}

namespace VideoOutputType {
    enum {  
        HDMI = 1, 
        COMPOSITE = 2, 
        AUTOMATIC = 3
    };

}

namespace AspectRatioType {
    enum {  
        ASPECT_RATIO_16_9 = 1,
        ASPECT_RATIO_4_3 = 2
    };
}

namespace VideoFormatType {
    enum  {  
        PAN_SCAN = 1,
        LETTER_BOX = 2,
        PILLER_BOX = 3,
        ZOOM = 4, 
        FULL_SCREEN = 5
    };
}

//video control related API's
static int getVideoResolution(QVariantMap& jsonObj);
static int setVideoResolution(const QVariantMap& jsonObj);
static int getVideoControlProperties(QVariantMap& jsonObj);
static int setVideoControlProperties(const QVariantMap& jsonObj);

int getVideoControl(QVariantMap& jsonObj, const QVariantList& options)
{
    int result = ErrorType::ERROR_NONE;
    bool isValidProp = false;

    if ((options.empty() || options.contains(f_videoResolution)) 
        && result == ErrorType::ERROR_NONE) {
            result |= getVideoResolution(jsonObj);
            isValidProp = true;
    }

    if ((options.empty() || options.contains(f_videoOutputPrimary)
        || options.contains(f_videoAspectRatio) || options.contains(f_videoFormat)) 
        && result == ErrorType::ERROR_NONE) {
            result |= getVideoControlProperties(jsonObj);
            isValidProp = true;
    }

    result = isValidProp ? result : ErrorType::ERROR_INVALID_VALUE;

    return result;
}

int setVideoControl(const QVariantMap& jsonObj)
{
    int result = ErrorType::ERROR_NONE;
    bool isValidProp = false;

    if (jsonObj.contains(f_videoResolution) && result == ErrorType::ERROR_NONE) {
        result |= setVideoResolution(jsonObj);
        isValidProp = true;
    }

    if ((jsonObj.contains(f_videoOutputPrimary) || jsonObj.contains(f_videoAspectRatio)
        || jsonObj.contains(f_videoFormat)) && result == ErrorType::ERROR_NONE) {
        result |= setVideoControlProperties(jsonObj);
        isValidProp = true;
    }

    result = isValidProp ? result : ErrorType::ERROR_INVALID_VALUE;

    return result;
}

static int getVideoResolution(QVariantMap& jsonObj)
{
    STATUS status = ERROR;
    USHORT resolution = 0;
    int result = ErrorType::ERROR_INFORMATION_UNAVAILABLE;
    int vidResolution = 0;

#ifdef ENABLE_MULTI_PROCESS
    status = APPMGR_GetInputResolution(&resolution);
    WK_DBG(("APPMGR_GetInputResolution status : [%d] resolution : [%d]", status, resolution));
#else
    status = APIDavinci_GetInputResolution(&resolution);
    WK_DBG(("APIDavinci_GetInputResolution status : [%d] resolution : [%d]", status, resolution));
#endif

    if (status == OK) {
        switch(resolution) {
        case DR_720X576P:
            vidResolution = ResolutionType::RESOLUTION_576P;
            break;
        case DR_1280X720P:
            vidResolution = ResolutionType::RESOLUTION_720P;
            break;
        case DR_1920X1080I:
            vidResolution = ResolutionType::RESOLUTION_1080I;            
            break;
        case DR_1920X1080P:
            vidResolution = ResolutionType::RESOLUTION_1080P;
            break;
        default :
            vidResolution = ResolutionType::RESOLUTION_PREFERRED;
        }
        WK_DBG(("videoResolution : [%d]", vidResolution));
        result = ErrorType::ERROR_NONE;
        jsonObj.insert(f_videoResolution, QVariant(vidResolution));  
    } 

    WK_DBG(("getVideoResolution status : [%d]", result));
    return result;
}

static int setVideoResolution(const QVariantMap& jsonObj)
{
    STATUS status = ERROR;
    ULONG resolution = 0;
    int result = ErrorType::ERROR_NONE; 
    int vidResolution = jsonObj[f_videoResolution].toInt();

    switch (vidResolution) {
    case ResolutionType::RESOLUTION_1080P:
        resolution = DR_1920X1080P;
        break;
    case ResolutionType::RESOLUTION_1080I:
        resolution = DR_1920X1080I;
        break;
    case ResolutionType::RESOLUTION_720P:
        resolution = DR_1280X720P;
        break;
    case ResolutionType::RESOLUTION_576P:
        resolution = DR_720X576P;
        break;
    default:
        resolution = DR_PASS_THROUGH;
    }

    WK_DBG(("videoResolution : [%d]", vidResolution));

#ifdef ENABLE_MULTI_PROCESS
    // TODO : need support from AppManager
    //status = APPMGR_SetInputResolution(resolution);
    //WK_DBG(("APPMGR_SetInputResolution status : [%d]", status));
#else
    // TODO : need to find API which will set the Video Resolution
    // not the OSD resolution
    //status = APIDavinci_SetInputResolution(resolution);
    //WK_DBG(("APIDavinci_SetInputResolution status : [%d]", status));
#endif

    if (status != OK)
        result = ErrorType::ERROR_INVALID_VALUE;

    WK_DBG(("setVideoResolution status : [%d]", result));
    return result;
}

static int getVideoControlProperties(QVariantMap& jsonObj)
{
    STATUS status = ERROR;
    int result = ErrorType::ERROR_INFORMATION_UNAVAILABLE;
    PERSISTENT_VIDEO_CONTROL videoControl = {{{{0}}}};

    status = ENGAPIStorageGetVideoControl(&videoControl);

    WK_DBG(("ENGAPIStorageGetVideoControl status : [%d]", status));

    if (status == OK) {
        int vidOutputPrimary = 0;
        int vidAspectRatio = 0;
        int vidFormat = 0;

        // update video output primary
        // TODO : hard coding the value to HDMI as of now, once we get Engine API's
        // need to get value from MW
#ifdef FEATURE_HDSUPPORT
        vidOutputPrimary = VideoOutputType::HDMI;
#else
        vidOutputPrimary = VideoOutputType::COMPOSITE;
#endif
        WK_DBG(("videoOutputPrimary : [%d]", vidOutputPrimary));

        if (result != ErrorType::ERROR_INVALID_VALUE)
            jsonObj.insert(f_videoOutputPrimary, QVariant(vidOutputPrimary));

        // update video aspect ratio
        // TODO : Engine is not updating tvAspectRatio, need to check which API to use
        switch (videoControl.tvAspectRatio) {
        case TV_4_3:
            vidAspectRatio = AspectRatioType::ASPECT_RATIO_4_3;
            break;
        case TV_16_9:
            vidAspectRatio = AspectRatioType::ASPECT_RATIO_16_9;
            break;
        default:
            result = ErrorType::ERROR_INVALID_VALUE;
            WK_ERROR_DBG(("tv aspect ratio is [%d]", videoControl.tvAspectRatio));
        }
        WK_DBG(("videoAspectRatio : [%d]", vidAspectRatio));

        if (result != ErrorType::ERROR_INVALID_VALUE)
            jsonObj.insert(f_videoAspectRatio, QVariant(vidAspectRatio));

        // update video format type
        // TODO : Engine is not updating displayModeType, need to check which API to use
        switch (videoControl.displayModeType) {
        case DISPLAY_MODE_HORIZ_PAN_SCAN:
        case DISPLAY_MODE_VERT_PAN_SCAN:
            vidFormat = VideoFormatType::PAN_SCAN;
            break;
        case DISPLAY_MODE_LETTERBOX:
            vidFormat = VideoFormatType::LETTER_BOX;
            break;
        case DISPLAY_MODE_PILLARBOX:
        case DISPLAY_MODE_PILLAR_BOX:
            vidFormat = VideoFormatType::PILLER_BOX;
            break;
        case DISPLAY_MODE_FIT_TO_SCREEN:
            vidFormat = VideoFormatType::FULL_SCREEN;
            break;
        default :
            result = ErrorType::ERROR_INVALID_VALUE;
            WK_ERROR_DBG(("display mode type is : [%d]", videoControl.displayModeType));
        }
        WK_DBG(("videoFormat : [%d]", vidFormat));

        if (result != ErrorType::ERROR_INVALID_VALUE)
            jsonObj.insert(f_videoFormat, QVariant(vidFormat));
    } 

    WK_DBG(("getVideoControlProperties status : [%d]", result));

    return result;
}

static int setVideoControlProperties(const QVariantMap& jsonObj)
{
    STATUS status = ERROR;
    int result = ErrorType::ERROR_NONE; 
    PERSISTENT_VIDEO_CONTROL videoControl = {{{{0}}}};

    // set video output primary
    if (jsonObj.contains(f_videoOutputPrimary)) {
        // TODO : making proprty Read Only, need Engine Support
        result |= ErrorType::ERROR_READ_ONLY;
    }

    // set video aspect ratio
    // TODO : Engine is not considering tvAspectRatio to set aspect_ratio, 
    // need to check which API to use
    if (jsonObj.contains(f_videoAspectRatio)) {
        int vidAspectRatio = jsonObj[f_videoAspectRatio].toInt();
        videoControl.commitMask = COMMIT_TV_ASPECT_RATIO_MASK;
        switch (vidAspectRatio) {
        case AspectRatioType::ASPECT_RATIO_16_9:
            videoControl.tvAspectRatio = TV_16_9;
            break;
        case AspectRatioType::ASPECT_RATIO_4_3:
            videoControl.tvAspectRatio = TV_4_3;
            break;
        default:
            result |= ErrorType::ERROR_INVALID_VALUE;
        }
        WK_DBG(("videoAspectRatio : [%d]", vidAspectRatio));
    }

    // set video format type
    // TODO : Engine is not considering displayModeType to set display mode type, 
    // need to check which API to use    
    if (jsonObj.contains(f_videoFormat)) {
        int vidFormat = jsonObj[QLatin1String(f_videoFormat)].toInt();
        videoControl.commitMask = COMMIT_DISPLAY_MODE_TYPE_MASK;
        switch (vidFormat) {   
        case VideoFormatType::PAN_SCAN:
            videoControl.displayModeType = DISPLAY_MODE_HORIZ_PAN_SCAN;
            break;
        case VideoFormatType::LETTER_BOX:
            videoControl.displayModeType = DISPLAY_MODE_LETTERBOX;
            break;
        case VideoFormatType::PILLER_BOX:
            videoControl.displayModeType = DISPLAY_MODE_PILLARBOX;
            break;
        case VideoFormatType::FULL_SCREEN:
            videoControl.displayModeType = DISPLAY_MODE_FIT_TO_SCREEN;
            break;
        default :
            result |= ErrorType::ERROR_INVALID_VALUE;
        }
    
        WK_DBG(("videoFormat : [%d]", vidFormat));
    }
    
    if (result != ErrorType::ERROR_INVALID_VALUE) {
        status = ENGAPIStorageSetVideoControl(&videoControl);

        WK_DBG(("ENGAPIStorageSetVideoControl status : [%d]", status));

        if (status |= OK)
            result = ErrorType::ERROR_INVALID_VALUE;
    }

    WK_DBG(("setVideoControl status : [%d]", result));
    return result;
}

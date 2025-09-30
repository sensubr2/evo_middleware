/*****************************************************************************
*  Copyright (c) 2000  : NDS Ltd.
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  Webkit Browser
*  Task/Module Name    :  Service Enquiry plugin
*  File Name           :  EvoServiceEnq.cpp
*  Author              :  prashanth
*
*  Description         :
*
******************************************************************************/
extern "C" {
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#include "type.h"
#if API >= 40
#include "xtvtypes.h"
#endif
#include "hditype.h"
#include "apitype.h"
#include "apigui.h"
#include "api_cmm.h"
#include "device.h"
#include "apisvm.h"
#include "apisienq.h"
#include "appmgr.h"
#include "apievent.h"
#include "apitype.h"
#include "apigfx.h"
#include "apirtc.h"
#include "apigui.h"
#include "api_dvci.h"
#include "davinciapi.h"
#include "apiofs.h"
    
#include "wkdebug.h"
}

#include "EvoPluginInstance.h"
#include "EvoLegacyPluginInstance.h"
#include "EvoNPObjBase.h"
#include "EvoLegacyPluginScript.h"
#include "EvoServiceEnq.h"
#include "EvoServiceInfo.h"
#include "EvoPluginUtility.h"

#define WK_DBG(x) WK_PLUGIN_SVC_ENQ_DBG(x)

// ************Scriptable properties of our scriptable object *************************
// one identifier per property
enum
{
    PropID_SRVC_TYPE_NDS_ALL_TYPES,
    PropID_SRVC_TYPE_DIGITAL_TV,
    PropID_SRVC_TYPE_DIGITAL_RADIO,
    PropID_SRVC_TYPE_TELETEXT,
    PropID_SRVC_TYPE_NVOD_REFERENCE,
    PropID_SRVC_TYPE_NVOD_TIME_SHIFT,
    PropID_SRVC_TYPE_MOSAIC,
    PropID_SRVC_TYPE_PAL_CODED,
    PropID_SRVC_TYPE_SECAM_CODED,
    PropID_SRVC_TYPE_D_D2_MAC_CODED,
    PropID_SRVC_TYPE_FM_RADIO,
    PropID_SRVC_TYPE_DATA_BROADCAST,
    PropID_SRVC_TYPE_NTSC_CODED,
    PropID_SRVC_TYPE_PURE_INTERACTIVE,
    PropID_CT_VIDEO,
    PropID_CT_AUDIO,
    PropID_CT_DATA,
    PropID_CT_SUBTITLES,
    PropID_CT_TELETEXT,
    PropID_CT_DSMCC,
    NUM_PROPERTY_IDENTIFIERS
};

//********************Scriptable methods of our scriptable object************************
// one identifier per method
enum
{
    METHODID_GET_CURRENT_SERVICE_INFORMATION,
    METHODID_GET_SERVICE_STATUS,
    NUM_METHOD_IDENTIFIERS
};

typedef enum _PLUGIN_SERVICE_STATUS_ 
{
    SERVICE_STATUS_OK = 0,
    SERVICE_STATUS_WAITING = 1,
    SERVICE_STATUS_ERROR = -1
} PLUGIN_SERVICE_STATUS;

static NPIdentifier f_pluginPropertyIdentifiers[NUM_PROPERTY_IDENTIFIERS];

static const NPUTF8 *f_pluginPropertyIdentifierNames[NUM_PROPERTY_IDENTIFIERS] = {
    "SRVC_TYPE_NDS_ALL_TYPES",
    "SRVC_TYPE_DIGITAL_TV",
    "SRVC_TYPE_DIGITAL_RADIO",
    "SRVC_TYPE_TELETEXT",
    "SRVC_TYPE_NVOD_REFERENCE",
    "SRVC_TYPE_NVOD_TIME_SHIFT",
    "SRVC_TYPE_MOSAIC",
    "SRVC_TYPE_PAL_CODED",
    "SRVC_TYPE_SECAM_CODED",
    "SRVC_TYPE_D_D2_MAC_CODED",
    "SRVC_TYPE_FM_RADIO",
    "SRVC_TYPE_NTSC_CODED"
    "SRVC_TYPE_DATA_BROADCAST",
    "SRVC_TYPE_PURE_INTERACTIVE",
    "CT_VIDEO",
    "CT_AUDIO",
    "CT_DATA", 
    "CT_SUBTITLES",
    "CT_TELETEXT",
    "CT_DSMCC"
};

static NPIdentifier f_pluginMethodIdentifiers[NUM_METHOD_IDENTIFIERS];

static const NPUTF8 *f_apluginMethodIdentifierNames[NUM_METHOD_IDENTIFIERS] = {
    "getCurrentServiceInformation",
    "getServiceStatus"
};

/*******************Scriptable object class**********************************/

EVO_INITIALIZE_NP_CLASS(EvoServiceEnq, _npclass);

NPObject* EvoServiceEnq::Allocate(NPP npp, NPClass *aClass)
{
    WK_ENTRY_DBG();
    EvoServiceEnq &obj = *new EvoServiceEnq();
    WK_EXIT_DBG();
    return &obj;
}

EvoServiceEnq::EvoServiceEnq()
{
    WK_ENTRY_DBG();

    static bool s_identifiersInitialized = false;

    // Initialize the internal (opaque) format of the arrays of names for the
    // properties and methods of our scriptable object.
    if (!s_identifiersInitialized) {
        s_identifiersInitialized = true;
        NPN_GetLegacyStringIdentifiers(f_pluginPropertyIdentifierNames,
                    NUM_PROPERTY_IDENTIFIERS, f_pluginPropertyIdentifiers);
        NPN_GetLegacyStringIdentifiers(f_apluginMethodIdentifierNames,
                    NUM_METHOD_IDENTIFIERS, f_pluginMethodIdentifiers);
    }

    WK_EXIT_DBG();
}

EvoServiceEnq::~EvoServiceEnq()
{
    WK_ENTRY_DBG();

    if (m_serviceInfoObj) {
        NPN_ReleaseLegacyObject(m_serviceInfoObj);
        m_serviceInfoObj = 0;
    }

    WK_EXIT_DBG();
}

bool EvoServiceEnq::hasProperty(NPIdentifier name)
{
    bool retValue = false;

    WK_ENTRY_DBG();

    WK_DBG(("NUM_PROPERTY_IDENTIFIERS : %d", NUM_PROPERTY_IDENTIFIERS));

    for (int idx = 0; idx < NUM_PROPERTY_IDENTIFIERS; idx++) {
        if (name == f_pluginPropertyIdentifiers[idx]) {
            retValue = true;
            break;
        }
    }

    if (retValue == false){
        WK_ERROR_DBG(("No Matching property"));
    }

    WK_EXIT_DBG();
    return retValue;
}

bool EvoServiceEnq::getProperty(NPIdentifier name, NPVariant* result)
{
    bool retValue = false;

    WK_ENTRY_DBG();

    for (int propId = 0; propId < NUM_PROPERTY_IDENTIFIERS; propId ++) {
        if (name == f_pluginPropertyIdentifiers[propId]){
            INT32_TO_NPVARIANT(propId, *result);
            retValue = true;
            break;
        }
    }

    if (!retValue) {
        WK_DBG(("No matching property"));
    }

    WK_EXIT_DBG();

    return retValue;
}

bool EvoServiceEnq::hasMethod(NPIdentifier name)
{
    bool retValue = false;

    WK_ENTRY_DBG();
    WK_DBG(("NUM_METHOD_IDENTIFIERS : [%d] ",NUM_METHOD_IDENTIFIERS));
    for (int idx = 0; idx < NUM_METHOD_IDENTIFIERS; idx++) {
        if (name == f_pluginMethodIdentifiers[idx]) {
            retValue = true;
            break;
        }
    }
    if (retValue == false){
        WK_ERROR_DBG(("No Matching Method"));
    }
    WK_EXIT_DBG();
    return retValue;
}

bool EvoServiceEnq::invoke(NPIdentifier name, const NPVariant* args, uint32_t argCount,
            NPVariant* result)
{
    bool retValue = false;

    WK_ENTRY_DBG();
    
    if (name == f_pluginMethodIdentifiers[METHODID_GET_CURRENT_SERVICE_INFORMATION]) {
        retValue = getCurrentServiceInformation(args, argCount, result);
    } else if (name == f_pluginMethodIdentifiers[METHODID_GET_SERVICE_STATUS]) {
        retValue = getServiceStatus(args, argCount, result);
    } else {
        // Nothing to do
        WK_ERROR_DBG(("No Mathcing Method"));
    }
    
    WK_EXIT_DBG();
    return retValue;
}

bool EvoServiceEnq::getCurrentServiceInformation(const NPVariant* args, uint32_t argCount, NPVariant* result)
{
    bool retValue = false;
    
    WK_ENTRY_DBG();
    
    m_serviceInfoObj = NPN_CreateLegacyObject(EvoLegacyPluginInstance::s_npp, &EvoServiceInfo::_npclass);
    if (m_serviceInfoObj) {
        retValue = true;
    }

    OBJECT_TO_NPVARIANT(m_serviceInfoObj, *result);

    WK_EXIT_DBG();

    return retValue;
}

bool EvoServiceEnq::getServiceStatus(const NPVariant* args, uint32_t argCount, NPVariant* result)
{
    bool retValue = true;
    TAG xconnection;
    SERVICE_STATUS serviceStatus = SS_SERVICE_UNAVAILABLE;
    SERVICE_REF serviceRef = {0};
    STATUS status = ERROR;
    
    WK_ENTRY_DBG();
    
    APPMGRGetCurrentXConnection(&xconnection);
    status = APPMGRServiceCurrentServiceStatus(&serviceRef, &serviceStatus, xconnection);

    WK_DBG(("APPMGRServiceCurrentServiceStatus status : [%d]", status));

    if (status == OK) {
        switch(serviceStatus) {
        case SS_SERVICE_RUNNING:
            INT32_TO_NPVARIANT(SERVICE_STATUS_OK, *result);  //OK
            break;
        case SS_STARTUP:
        case SS_AWAITING_SIGNAL_LOCK:
        case SS_AWAITING_SERVICE_INFORMATION:
            INT32_TO_NPVARIANT(SERVICE_STATUS_WAITING, *result);  // WAITING
            break;
        case SS_NO_SIGNAL_LOCK:
        case SS_NO_SERVICE_SELECTED:
        case SS_SERVICE_UNAVAILABLE:
        default:
            // Use default value of ERROR
            INT32_TO_NPVARIANT(SERVICE_STATUS_ERROR, *result);
            WK_ERROR_DBG(("Unknown service status property"));
            break;
        }
    }
    
    WK_EXIT_DBG();
    
    return retValue;
}

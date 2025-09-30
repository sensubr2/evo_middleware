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
*  File Name           :  EvoServiceInfo.cpp
*  Author              :  prashanth
*
*  Description         :
*
******************************************************************************/
#include <string>       
#include <iostream>     
#include <sstream>

extern "C" {
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#include "type.h"
#if API >= 40
#include "xtvtypes.h"
#endif
#include "xtv1_037.h"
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

#include "memcfg.h"
#include "appbase.h"
#include "dvbsim.h"

#include "wkstrutil.h"
#include "wkdebug.h"
}

#include "EvoUtils.h"
#include "EvoPluginInstance.h"
#include "EvoLegacyPluginInstance.h"
#include "EvoNPObjBase.h"
#include "EvoLegacyPluginScript.h"
#include "EvoServiceEnq.h"
#include "EvoServiceInfo.h"
#include "EvoPluginUtility.h"

#define WK_DBG(x) WK_PLUGIN_SVC_ENQ_DBG(x)

#define DVB_PREFIX(A) (UBYTE)( (((UBYTE)A>(UBYTE)0x1F) && ((UBYTE)A != (UBYTE)0x9F)) ?(UBYTE)0:(UBYTE)A)
#define SERVICE_ENQUIRY_MAX_NAME_BUFFER (255)
#define BOOLEAN_CHECK(string) (strcmp((char*)string, (char*)"true")? TRUE : FALSE)

// ************Scriptable properties of our scriptable object ******************
// one identifier per property
enum
{
    PropID_SRVC_NAME,
    PropID_SRVC_PROVIDER,
    PropID_SRVC_TYPE,
    PropID_SRVC_EITPF_FLAG,
    PropID_SRVC_EITSCH_FLAG,
    PropID_SRVC_FREE_CA_MODE,
    PropID_SRVC_URL,
    PropID_SRVC_PSEUDO_CHANNEL,
    NUM_PROPERTY_IDENTIFIERS
};

//********************Scriptable methods of our scriptable object***************
// one identifier per method
enum
{
    METHODID_GET_EVENT_INFORMATION,
    NUM_METHOD_IDENTIFIERS
};

static NPIdentifier f_pluginPropertyIdentifiers[NUM_PROPERTY_IDENTIFIERS];

static const NPUTF8 *f_pluginPropertyIdentifierNames[NUM_PROPERTY_IDENTIFIERS] = {
    "serviceName",
    "provider",
    "type",
    "eitPfFlag",
    "eitSchFlag",
    "freeCAMode",
    "url",
    "pseudoChannel"
};

static NPIdentifier f_pluginMethodIdentifiers[NUM_METHOD_IDENTIFIERS];

static const NPUTF8 *f_apluginMethodIdentifierNames[NUM_METHOD_IDENTIFIERS] = {
    "getEventInformation"
};

static bool setupFromCurrentService(SERVICE_REF *srv_ref);
static void createJSONObjectforEventInfo(GENRE_SCH_GRID_EVENT* gridEvent, NPVariant* outResult);

/*******************Scriptable object class**********************************/

EVO_INITIALIZE_NP_CLASS(EvoServiceInfo,_npclass);

NPObject* EvoServiceInfo::Allocate(NPP npp, NPClass *aClass)
{
    WK_ENTRY_DBG();

    EvoServiceInfo &obj = *new EvoServiceInfo();    
    
    WK_EXIT_DBG();
    return &obj;
}

EvoServiceInfo::EvoServiceInfo()
{
    bool status = false;
    
    WK_ENTRY_DBG();

    static bool s_identifiersInitialized = false;
    
    status = setupFromCurrentService(&m_serviceReference);
    
    if (!status) {
        WK_ERROR_DBG(("Failed to get current service data"));
    }
    
    if (!s_identifiersInitialized) {
        s_identifiersInitialized = true;
        NPN_GetLegacyStringIdentifiers(f_pluginPropertyIdentifierNames,
            NUM_PROPERTY_IDENTIFIERS, f_pluginPropertyIdentifiers);
        NPN_GetLegacyStringIdentifiers(f_apluginMethodIdentifierNames,
                            NUM_METHOD_IDENTIFIERS, f_pluginMethodIdentifiers);
    }
    
    WK_EXIT_DBG();
}

EvoServiceInfo::~EvoServiceInfo()
{

}

bool EvoServiceInfo::hasProperty(NPIdentifier name)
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

bool EvoServiceInfo::getProperty(NPIdentifier name, NPVariant* result)
{
    bool retValue = true;
    STATUS status = ERROR;
    DVB_SERVICE_INFO dvbServiceInfo = {0};
    LOCATOR servLoc = {0};
    USHORT servLength = SERVICE_ENQUIRY_MAX_NAME_BUFFER;
    
    WK_ENTRY_DBG();

    servLoc.loc_type = LOCATOR_TYPE_DVB_SERVICE;
    servLoc.loc.srv_ref = m_serviceReference;
        
    if (name == f_pluginPropertyIdentifiers[PropID_SRVC_NAME]) {
        UBYTE serviceName[SERVICE_ENQUIRY_MAX_NAME_BUFFER + 1] = {'\0'};
        UBYTE utf8String[SERVICE_ENQUIRY_MAX_NAME_BUFFER + 1] = {'\0'};
        
        WK_DBG(("PropID_SRVC_NAME "));

        status = ENGAPIDvbSimGetServiceName(&servLoc, serviceName, &servLength);
        
        if (status != OK) {
            WK_ERROR_DBG(("Service Name Query Failed !!!"));
            strcpy(reinterpret_cast<char *>(serviceName), "undefined");
        }
        
        EvoUtils::convertDvbToUTF8(serviceName, utf8String, (servLength + 1));
        ConvertStringNToNPVariant(utf8String, servLength, result);
        WK_DBG(("serviceName : [%s]", serviceName));
    
    } else if (name == f_pluginPropertyIdentifiers[PropID_SRVC_PROVIDER]) {
        UBYTE serviceProvider[4] = {'\0'};
        
        WK_DBG(("PropID_SRVC_PROVIDER"));        
        strcpy(reinterpret_cast<char *>(serviceProvider), "NDS");
        int serviceProvideLength = strlen(reinterpret_cast<const char*>(serviceProvider));
        ConvertStringNToNPVariant(serviceProvider, serviceProvideLength, result);
        WK_DBG(("serviceProvider : [%s]", serviceProvider)); 
    
    } else if (name == f_pluginPropertyIdentifiers[PropID_SRVC_TYPE]) {
        
        WK_DBG(("PropID_SRVC_TYPE"));

        status = ENGAPIDvbSimGetServiceInfo(&servLoc, &dvbServiceInfo);
        
        INT32_TO_NPVARIANT(dvbServiceInfo.serv_type, *result);
        WK_DBG(("serviceType : [%d]", dvbServiceInfo.serv_type));
    
    } else if (name == f_pluginPropertyIdentifiers[PropID_SRVC_EITPF_FLAG]) {

        WK_DBG(("PropID_SRVC_EITPF_FLAG"));
        
        status = ENGAPIDvbSimGetServiceInfo(&servLoc, &dvbServiceInfo);
        if (status == OK) {
            WK_DBG(("EITPF_FLAG : [%d]", dvbServiceInfo.serv_info.eitpf_flag));
            INT32_TO_NPVARIANT(dvbServiceInfo.serv_info.eitpf_flag, *result);
        } else {
            WK_ERROR_DBG(("ENGAPIDvbSimGetServiceInfo status : [%d]", status));
            INT32_TO_NPVARIANT(-1, *result);
        }
    
    } else if (name == f_pluginPropertyIdentifiers[PropID_SRVC_EITSCH_FLAG]) {
        
        WK_DBG(("PropID_SRVC_EITSCH_FLAG"));

        status = ENGAPIDvbSimGetServiceInfo(&servLoc, &dvbServiceInfo);
        if (status == OK) {
            WK_DBG(("EITSCH_FLAG : [%d]", dvbServiceInfo.serv_info.eitsc_flag));
            INT32_TO_NPVARIANT(dvbServiceInfo.serv_info.eitsc_flag, *result);
        } else {
            WK_ERROR_DBG(("ENGAPIDvbSimGetServiceInfo status : [%d]", status));
            INT32_TO_NPVARIANT(-1, *result);
        }
    
    } else if (name == f_pluginPropertyIdentifiers[PropID_SRVC_FREE_CA_MODE]) {
    
        WK_DBG(("PropID_SRVC_FREE_CA_MODE"));

        status = ENGAPIDvbSimGetServiceInfo(&servLoc, &dvbServiceInfo);
        if (status == OK) {
            WK_DBG(("FREE_CA_MODE : [%d]", dvbServiceInfo.serv_info.free_ca_mode));
            INT32_TO_NPVARIANT(dvbServiceInfo.serv_info.free_ca_mode, *result);
        } else {
            WK_ERROR_DBG(("ENGAPIDvbSimGetServiceInfo status : [%d]"));
            INT32_TO_NPVARIANT(-1, *result);
        }
    
    } else if (name == f_pluginPropertyIdentifiers[PropID_SRVC_URL]) {
    
        WK_DBG(("PropID_SRVC_URL"));
        
        UBYTE dvbURL[SERVICE_ENQUIRY_MAX_NAME_BUFFER + 1] = {'\0'};
        int dvbURLLength = snprintf( (char *)dvbURL, SERVICE_ENQUIRY_MAX_NAME_BUFFER,
                "dvb://%X.%X.%X", m_serviceReference.original_network_id,
                m_serviceReference.transport_stream_id,
                m_serviceReference.service_id );

        WK_DBG(("DVB_URL : [%s]", dvbURL));

        ConvertStringNToNPVariant(dvbURL, dvbURLLength, result);
    
    } else if (name == f_pluginPropertyIdentifiers[PropID_SRVC_PSEUDO_CHANNEL]) {
        
        WK_DBG(("PropID_SRVC_PSEUDO_CHANNEL"));
        
        status = ENGAPIDvbSimGetServiceInfo(&servLoc, &dvbServiceInfo);
        
        if (status == OK) {
            WK_DBG(("PSEUDO_CHANNEL : [%d]", dvbServiceInfo.pseudo_ch));
            INT32_TO_NPVARIANT(dvbServiceInfo.pseudo_ch, *result);
        } else {
            WK_ERROR_DBG(("ENGAPIDvbSimGetServiceInfo status : [%d]", status));
            INT32_TO_NPVARIANT(-1, *result);
        }
    } else {
        WK_ERROR_DBG(("No matching property"));
        retValue = false;
    }

    WK_EXIT_DBG();

    return retValue;
}

bool EvoServiceInfo::hasMethod(NPIdentifier name)
{
    bool retValue = false;

    WK_ENTRY_DBG();

    WK_DBG(("NUM_METHOD_IDENTIFIERS : %d ",NUM_METHOD_IDENTIFIERS));

    for (int idx = 0; idx < NUM_METHOD_IDENTIFIERS; idx++) {
        if (name == f_pluginMethodIdentifiers[idx]){
            retValue = true;
            break;
        }
    }

    if (retValue == false)
        WK_ERROR_DBG(("No match Return false "));

    WK_EXIT_DBG();
    return retValue;
}

bool EvoServiceInfo::invoke(NPIdentifier name, const NPVariant* args, uint32_t argCount,
            NPVariant* result)
{
    bool retValue = false;

    WK_ENTRY_DBG();
    
    if (name == f_pluginMethodIdentifiers[METHODID_GET_EVENT_INFORMATION]) {
        retValue = getEventInformation(args, argCount, result);
    } else {
        // Nothing to do
        WK_ERROR_DBG(("No Mathcing Method"));
    }
    
    WK_EXIT_DBG();
    return retValue;
}

bool EvoServiceInfo::getEventInformation(const NPVariant* args, uint32_t argCount, 
                        NPVariant* result)
{
    bool retValue = false;
    BOOLEAN isNextEvent = FALSE;
    STATUS status = ERROR;
    NDS_TIME ndsDateTime = {0};
    UBYTE  eventName[SERVICE_ENQUIRY_MAX_NAME_BUFFER + 1] = {'\0'};
    ULONG ansiTime =   0;
    GENRE_SCH_GRID_EVENT gridEvent = {0};
    
    WK_ENTRY_DBG();
    
    if (argCount == 1 && (NPVARIANT_IS_BOOLEAN(args[0]) || NPVARIANT_IS_STRING(args[0]))) {
        retValue = true;
        
        if (NPVARIANT_IS_BOOLEAN(args[0])) {
            if (args[0].value.boolValue == true)
                isNextEvent = TRUE;
            else
                isNextEvent = FALSE;
        } else if (NPVARIANT_IS_STRING(args[0])) {
            std::string next = stringFromNPVariant(args[0]);
            isNextEvent = BOOLEAN_CHECK(next.c_str());
        }

        getCurrentNDSTime(&ndsDateTime);
        
        gridEvent.event_start_day  = ndsDateTime.mjd;
        gridEvent.event_start_time = ndsDateTime.mutc;
        gridEvent.event_name       = eventName;
        gridEvent.event_id         = 0;
        
        status = APPMGRGenreSchEventEnq(&m_serviceReference, isNextEvent, APPMGR_MAX_EVENT_NAME_LEN, 
                    &gridEvent);

        WK_DBG(("APPMGRGenreSchEventEnq status : [%d]", status));

        if (status == OK) {
            ndsDateTime.mjd = gridEvent.event_start_day;
            ndsDateTime.mutc = gridEvent.event_start_time;
            convertNDSTimetoAnsiTime(&ndsDateTime, &ansiTime);   
            gridEvent.event_start_time = ansiTime;
            createJSONObjectforEventInfo(&gridEvent, result);
        }
    } else {
        WK_ERROR_DBG(("Invalid Arguments"));
    }
    
    WK_EXIT_DBG();

    return retValue;
}

static void createJSONObjectforEventInfo(GENRE_SCH_GRID_EVENT* gridEvent,
                        NPVariant* outResult)
{
    std::ostringstream jsonString;
    std::string outString;
    int event_content = -1, event_rating = -1, event_genre = -1;
    UBYTE utf8String[SERVICE_ENQUIRY_MAX_NAME_BUFFER + 1] = {'\0'};

    WK_ENTRY_DBG();

    event_content = gridEvent->event_content;
    event_rating = gridEvent->event_rating;
    event_genre = gridEvent->event_genre;

    EvoUtils::convertDvbToUTF8(gridEvent->event_name, utf8String, (SERVICE_ENQUIRY_MAX_NAME_BUFFER + 1));
    
    jsonString <<"({"<<"\"name\":\""<< utf8String
               <<"\""<<",\"date\":"<< gridEvent->event_start_time
                     <<", \"duration\":"<< gridEvent->event_duration 
                     <<", \"id\":"<< gridEvent->event_id
                     <<", \"genre\":"<< event_genre
                     <<", \"content\":"<< event_content
                     <<", \"rating\":"<< event_rating
               <<"})";

    outString.append(jsonString.str());
    
    WK_DBG((" jsonString : %s", outString.c_str()));
    
    bool evalStatus = evaluateJson(outString.c_str(), outResult);

    WK_DBG(("evaluateJson status : [%d]", evalStatus));
    
    if (evalStatus == false) {
        NULL_TO_NPVARIANT(*outResult);
    }

    WK_EXIT_DBG();
}

static bool setupFromCurrentService(SERVICE_REF *srv_ref)
{
    SERVICE_STATUS  srv_status;
    TAG xconn;
    SERVICE_REF serv_ref = {0};
    STATUS status = ERROR;
    bool retStatus = false;

    APPMGRGetCurrentXConnection(&xconn);
    
    status = APPMGRServiceCurrentServiceStatus(&serv_ref, &srv_status, xconn);

    WK_DBG(("service_id[%d] transport_stream_id[%d] network_id[%d]",
        serv_ref.service_id, serv_ref.transport_stream_id, serv_ref.original_network_id));

    if (status == OK) {
        memcpy(srv_ref, &serv_ref, sizeof(SERVICE_REF));
        retStatus = true;
    }

    return retStatus;
}


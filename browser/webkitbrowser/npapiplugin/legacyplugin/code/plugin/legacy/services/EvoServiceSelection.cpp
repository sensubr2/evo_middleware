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
*  Task/Module Name    :  Service selection plugin
*  File Name           :  EvoServiceSelection.cpp
*  Author              :
*
*  Description         :
*
******************************************************************************/
#define WK_DBG_LEVEL 3
extern "C" {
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
#include "apigfx.h"
#include "api_dvci.h"
#include "apiinit.h"
#include "apicontext.h"
#include "davinciapi.h"
#include "apiofs.h"
#include "apirtc.h"
#include "apicagen.h"
#include "apimodem.h"
#include "apicaprv.h"
#include "apidld.h"
#include "apiprov.h"
#include "api_ffs.h"
#include "locator.h"

/* Nvram Includes */
#include "memcfg.h"
#include "psclite_nvram.h"
#include "storage_api.h"
#include "client_cfg.h"

/* AppEngine */
#include "cfg.h"
#include "memcfg.h"
#include "appbase.h"
#include "dvbsim.h"
#include "context.h"
#include "appevent.h"
#include "stream.h"
#include "transportstream.h"
#include "storage.h"
#include "onsim.h"
#include "ofs.h"

#include "wkdebug.h"
#include "wkevent.h"
}

#include "EvoPluginInstance.h"
#include "EvoLegacyPluginInstance.h"
#include "EvoLegacyPluginScript.h"
#include "EvoServiceSelection.h"
#include "EvoPluginUtility.h"

#define WK_DBG(x) WK_PLUGIN_SERVICE_SELECTION_DBG(x)

//************Scriptable properties of our scriptable object *************************
enum
{
    PROPID_SERVICE_NOT_SELECTED,
    PROPID_SERVICE_SELECTED,
    PROPID_SERVICE_SELECTED_WITH_URL,
    PROPID_SERVICE_SELECTED_URL_TIMEOUT,
    PROPID_NO_SIGNAL,
    PROPID_SERVICE_RUNNING,
    NUM_PROPERTY_IDENTIFIERS
};

//********************Scriptable methods of our scriptable object************************
// one identifier per method
enum
{
    METHODID_TUNE,
    METHODID_REGISTER_SERVICE_STATUS_HANDLER,
    METHODID_IS_SIGNAL_LOCKED,
    METHODID_TUNE_BY_DELIEVERY,
    METHODID_GET_COMPONENTS,
    METHODID_GET_CURRENT_ACTIVE_COMPONENTS,
    METHODID_SELECT_COMPONENT,
    METHODID_UNSELECT_COMPONENT,
    NUM_METHOD_IDENTIFIERS
};

typedef enum _SERVICE_SELECTION_EVENT
{
    SERVICE_STATUS_EVENT,
    SERVICE_URL_TRIGGER_EVENT,
    SERVICE_TIMER_START_EVENT,
    SERVICE_TIMER_RUNNING_EVENT
} SERVICE_SELECTION_EVENT;

//Service Declaration
typedef enum _APP_SERVICE_STATUS
{
    APP_SERVICE_UNAVAILABLE,
    APP_SERVICE_WITHOUT_DSMCC,
    APP_SERVICE_WITH_DSMCC,
    APP_SERVICE_DSMCC_TIMEOUT,
    APP_SERVICE_NO_SIGNAL,
    APP_SERVICE_RUNNING,
    APP_SERVICE_DEFAULT
} APP_SERVICE_STATUS;

#define NUMBER_OF_ARG_FOR_CABLE   (2)

//************Scriptable properties of our scriptable object *************************
static NPIdentifier f_pluginPropertyIdentifiers[NUM_PROPERTY_IDENTIFIERS];

static const NPUTF8 *f_pluginPropertyIdentifierNames[NUM_PROPERTY_IDENTIFIERS] = {
    "SERVICE_NOT_SELECTED",
    "SERVICE_SELECTED",
    "SERVICE_SELECTED_WITH_URL",
    "SERVICE_SELECTED_URL_TIMEOUT",
    "NO_SIGNAL",
    "SERVICE_RUNNING"
};

//********************Scriptable methods of our scriptable object************************
static NPIdentifier f_pluginMethodIdentifiers[NUM_METHOD_IDENTIFIERS];

static const NPUTF8 *f_pluginMethodIdentifierNames[NUM_METHOD_IDENTIFIERS] = {
    "tune",
    "registerServiceStatusHandler",
    "isSignalLocked",
    "tuneByDelivery",
    "getComponents",
    "getCurrentActiveComponents",
    "selectComponent",
    "unselectComponent"
};

//Callback
static STATUS handleServiceSelectionEvents(void* userData, ULONG event, void *payload);
static STATUS handleStartUrlTriggerEvents(void* userData, ULONG event, void *payload);
static STATUS handleSecondTickerEvents(void* userData, ULONG event, void *payload);
static STATUS checkDsmccStatus(void* userData, APPMGR_SERVICE_STATUS *svcStatus);

//*******************Scriptable object class**********************************

EVO_INITIALIZE_NP_CLASS(EvoServiceSelection, _npclass);

NPObject* EvoServiceSelection::Allocate(NPP npp, NPClass *aClass)
{
    WK_ENTRY_DBG();
    EvoServiceSelection &obj = *new EvoServiceSelection();
    WK_EXIT_DBG();
    return &obj;
}

EvoServiceSelection::EvoServiceSelection()
            : m_svcCbObj(0)
{
    static bool s_identifiersInitialized = false;

    WK_ENTRY_DBG();

    if (!s_identifiersInitialized) {
        s_identifiersInitialized = true;
        NPN_GetLegacyStringIdentifiers(f_pluginPropertyIdentifierNames,
                    NUM_PROPERTY_IDENTIFIERS, f_pluginPropertyIdentifiers);
        NPN_GetLegacyStringIdentifiers(f_pluginMethodIdentifierNames,
                    NUM_METHOD_IDENTIFIERS, f_pluginMethodIdentifiers);
    }

    WK_EXIT_DBG();
}

EvoServiceSelection::~EvoServiceSelection()
{
    WK_ENTRY_DBG();
    //Unregister Callback
    WKEVENT_RegisterServiceSelectionStatusHandler(reinterpret_cast<void*>(getId()), NULL, NULL, NULL);

    if (m_svcCbObj){
        NPN_ReleaseLegacyObject(m_svcCbObj);
        m_svcCbObj = NULL;
    }
    WK_EXIT_DBG();
}

bool EvoServiceSelection::hasProperty(NPIdentifier name)
{
    bool retValue = false;

    WK_ENTRY_DBG();

    WK_DBG(("NUM_PROPERTY_IDENTIFIERS : [%d]", NUM_PROPERTY_IDENTIFIERS));

    for (int idx = 0; idx < NUM_PROPERTY_IDENTIFIERS; idx++) {
        if (name == f_pluginPropertyIdentifiers[idx]) {
            retValue = true;
            break;
        }
    }

    if (retValue == false) {
        WK_ERROR_DBG(("property: No match return false"));
    }

    WK_EXIT_DBG();
    return retValue;
}

bool EvoServiceSelection::getProperty(NPIdentifier name, NPVariant *value)
{
    bool retValue = false;

    if (name == f_pluginPropertyIdentifiers[PROPID_SERVICE_NOT_SELECTED]) {
        WK_DBG((" PROPID_SERVICE_NOT_SELECTED "));
        INT32_TO_NPVARIANT(APP_SERVICE_UNAVAILABLE, *value);
        retValue = true;
    } else if(name == f_pluginPropertyIdentifiers[PROPID_SERVICE_SELECTED]) {
        WK_DBG((" PROPID_SERVICE_SELECTED "));
        INT32_TO_NPVARIANT(APP_SERVICE_WITHOUT_DSMCC, *value);
        retValue = true;
    } else if(name == f_pluginPropertyIdentifiers[PROPID_SERVICE_SELECTED_WITH_URL]) {
        WK_DBG((" PROPID_SERVICE_SELECTED_WITH_URL "));
        INT32_TO_NPVARIANT(APP_SERVICE_WITH_DSMCC, *value);
        retValue = true;
    } else if(name == f_pluginPropertyIdentifiers[PROPID_SERVICE_SELECTED_URL_TIMEOUT]) {
        WK_DBG((" PROPID_SERVICE_SELECTED_URL_TIMEOUT "));
        INT32_TO_NPVARIANT(APP_SERVICE_DSMCC_TIMEOUT, *value);
        retValue = true;
    } else if(name == f_pluginPropertyIdentifiers[PROPID_NO_SIGNAL]) {
        WK_DBG((" PROPID_NO_SIGNAL "));
        INT32_TO_NPVARIANT(APP_SERVICE_NO_SIGNAL, *value);
        retValue = true;
    } else if(name == f_pluginPropertyIdentifiers[PROPID_SERVICE_RUNNING]) {
        WK_DBG((" PROPID_SERVICE_RUNNING "));
        INT32_TO_NPVARIANT(APP_SERVICE_RUNNING, *value);
        retValue = true;
    } else {
        retValue = false;
    }

    return retValue;
}

bool EvoServiceSelection::hasMethod(NPIdentifier name)
{
    bool returnValue = false;

    WK_ENTRY_DBG();
    WK_DBG(("NUM_METHOD_IDENTIFIERS : [%d] ",NUM_METHOD_IDENTIFIERS));
    for (int idx = 0; idx < NUM_METHOD_IDENTIFIERS; idx++) {
        if (name == f_pluginMethodIdentifiers[idx]) {
            returnValue = true;
            break;
        }
    }
    if (returnValue == false){
        WK_ERROR_DBG(("EvoServiceSelection::_HasMethod: No Matching Method"));
    }
    WK_EXIT_DBG();
    return returnValue;
}

bool EvoServiceSelection::invoke(NPIdentifier name, const NPVariant* args,
                                    uint32_t argCount, NPVariant* result)
{
    bool returnValue = false;

    WK_ENTRY_DBG();

    if (name == f_pluginMethodIdentifiers[METHODID_TUNE]) {
        returnValue = tune(args, argCount, result);
    } else if (name == f_pluginMethodIdentifiers[METHODID_REGISTER_SERVICE_STATUS_HANDLER]) {
        returnValue = registerServiceStatusHandler(args, argCount, result);
    } else if (name == f_pluginMethodIdentifiers[METHODID_IS_SIGNAL_LOCKED]) {
        returnValue = isSignalLocked(args, argCount, result);
    } else if (name == f_pluginMethodIdentifiers[METHODID_TUNE_BY_DELIEVERY]) {
        returnValue = tuneByDeliveryDescriptor(args, argCount, result);
    } else if (name == f_pluginMethodIdentifiers[METHODID_GET_COMPONENTS]) {
        returnValue = false; /* Need to develop */
    } else if (name == f_pluginMethodIdentifiers[METHODID_GET_CURRENT_ACTIVE_COMPONENTS]) {
        returnValue = false; /* Need to develop */
    } else if (name == f_pluginMethodIdentifiers[METHODID_SELECT_COMPONENT]) {
        returnValue = false; /* Need to develop */
    } else if (name == f_pluginMethodIdentifiers[METHODID_UNSELECT_COMPONENT]) {
        returnValue = false; /* Need to develop */
    } else {
        WK_ERROR_DBG(("EvoServiceSelection::Invoke: No Matching Method"));
    }

    WK_EXIT_DBG();
    return returnValue;
}

bool EvoServiceSelection::tuneByDeliveryDescriptor(const NPVariant* args, uint32_t argCount, NPVariant* result)
{
    bool retValue                           = false;
    STATUS status                           = ERROR;
    XULONG conflictHandle                   = 0;
    XSTATUS xStatus                         = XSTATUS_ERROR;
    LOCATOR locator                         = {0};
    SERVICE_REF localServRef                = {0};
    DELIVERY_INFO deliveryInformations      = {0,0,{0}};
    DELIVERY_INFO_PARAM deliveryInfoParam   = {0};
    CONTEXT_ID  contextId                   = CONTEXT_ID_INVALID;
    TUNE_STATE tuneState                    = TUNE_STATE_NONE;
    NPVariant resultValue;

    WK_ENTRY_DBG();

    deliveryInfoParam.delivery_info_count = 1;
    deliveryInfoParam.delivery_info       = &deliveryInformations;

    if ((NUMBER_OF_ARG_FOR_CABLE == argCount) &&\
        NPVARIANT_IS_OBJECT(args[0])) {

        retValue = true;

        deliveryInformations.network_id = 0xFF;
        deliveryInformations.ts_id = 0xFF;

        NPN_GetProperty(EvoLegacyPluginInstance::s_npp, args[0].value.objectValue, NPN_GetStringIdentifier("type"), &resultValue);

        WK_DBG(("Type[%lf]", NPVARIANT_TO_DOUBLE(resultValue)));

        if (CABLE_DELIVERY_TAG == (int)NPVARIANT_TO_DOUBLE(resultValue)) {
            deliveryInformations.delivery_desc.tag                      = CABLE_DELIVERY_TAG;

            NPN_GetProperty(EvoLegacyPluginInstance::s_npp, args[0].value.objectValue, NPN_GetStringIdentifier("frequency"), &resultValue);
            deliveryInformations.delivery_desc.network.cable.frequency  = (ULONG)NPVARIANT_TO_DOUBLE(resultValue);

            WK_DBG(("Freq[%lf]", NPVARIANT_TO_DOUBLE(resultValue)));

            NPN_GetProperty(EvoLegacyPluginInstance::s_npp, args[0].value.objectValue, NPN_GetStringIdentifier("symbolRate"), &resultValue);
            deliveryInformations.delivery_desc.network.cable.symbol_rate= (ULONG)NPVARIANT_TO_DOUBLE(resultValue);

            WK_DBG(("SymRate[%lf]", NPVARIANT_TO_DOUBLE(resultValue)));

            NPN_GetProperty(EvoLegacyPluginInstance::s_npp, args[0].value.objectValue, NPN_GetStringIdentifier("modulation"), &resultValue);
            deliveryInformations.delivery_desc.network.cable.modulation = (UBYTE)NPVARIANT_TO_DOUBLE(resultValue);

            WK_DBG(("Mod[%lf]", NPVARIANT_TO_DOUBLE(resultValue)));

            NPN_GetProperty(EvoLegacyPluginInstance::s_npp, args[0].value.objectValue, NPN_GetStringIdentifier("FecInner"), &resultValue);
            deliveryInformations.delivery_desc.network.cable.FEC_inner  = (UBYTE)NPVARIANT_TO_DOUBLE(resultValue);

            WK_DBG(("FEC Inner[%lf]", NPVARIANT_TO_DOUBLE(resultValue)));

            NPN_GetProperty(EvoLegacyPluginInstance::s_npp, args[0].value.objectValue, NPN_GetStringIdentifier("FecOuter"), &resultValue);
            deliveryInformations.delivery_desc.network.cable.FEC_outer  = (UBYTE)NPVARIANT_TO_DOUBLE(resultValue);

            WK_DBG(("FEC Outer[%lf]", NPVARIANT_TO_DOUBLE(resultValue)));

            localServRef.service_id           = (UBYTE)NPVARIANT_TO_DOUBLE(args[1]);
            localServRef.transport_stream_id  = 0xFF;
            localServRef.original_network_id  = 0xFF;

            WK_DBG(("freq[%ld] Sr[%ld] Mod[%d] FECI[%d] FECO[%d] SI[%d] ",
                        deliveryInformations.delivery_desc.network.cable.frequency,
                        deliveryInformations.delivery_desc.network.cable.symbol_rate,
                        deliveryInformations.delivery_desc.network.cable.modulation,
                        deliveryInformations.delivery_desc.network.cable.FEC_inner,
                        deliveryInformations.delivery_desc.network.cable.FEC_outer,
                        localServRef.service_id ));

            /* Registering the Cable desc params */
            status = ENGAPIOnSimRegisterOtherNetworkNIT(&deliveryInfoParam);
            if (OK == status) {
                locator.loc_type = LOCATOR_TYPE_DVB_SERVICE;
                memcpy(&locator.loc.srv_ref, &localServRef, sizeof(SERVICE_REF));
                if (OK == ENGAPIContextGetPrimaryContextID(&contextId)) {
                    xStatus = ENGAPIStreamStateLiveTune(&locator, &conflictHandle, TRUE, &tuneState, FALSE, contextId);
                }
                if (XSTATUS_OK != xStatus) {
                    status = ERROR;
                    WK_ERROR_DBG(("ServiceSelection_tuneByDeliveryDescriptor:Tuning Failed"));
                }
            }
        } else {
            WK_DBG(("Delivery type Not supported"));
        }
    } else {
        WK_ERROR_DBG(("less arguments[%d]/wrong argument", argCount));
    }

    if (retValue == true) {
        BOOLEAN_TO_NPVARIANT(true, *result);
    } else {
        BOOLEAN_TO_NPVARIANT(false, *result);
    }

    WK_EXIT_DBG();
    return retValue;
}

bool EvoServiceSelection::isSignalLocked(const NPVariant* args, uint32_t argCount, NPVariant* result)
{
    TUNING_STATUS tuningStatus = TUNING_STATUS_NOT_AVAILABLE;

    WK_ENTRY_DBG();

    ENGAPITransportStreamGetCurrentTuningStatus(TUNER_0, &tuningStatus);
    if (tuningStatus != TUNING_STATUS_NOT_LOCKED) {
        BOOLEAN_TO_NPVARIANT(true, *result);
    } else {
        BOOLEAN_TO_NPVARIANT(false, *result);
    }

    WK_DBG(("tuningStatus : [%d] ",tuningStatus));

    WK_EXIT_DBG();

    return true;
}

bool EvoServiceSelection::registerServiceStatusHandler(const NPVariant* args, uint32_t argCount, NPVariant* result)
{
    bool retValue = false;

    WK_ENTRY_DBG();
    if (NPVARIANT_IS_OBJECT(*args)) {
        m_svcCbObj = NPVARIANT_TO_OBJECT(*args);
        NPN_RetainLegacyObject(m_svcCbObj);
        BOOLEAN_TO_NPVARIANT(true, *result);
        retValue = true;
        WKEVENT_RegisterServiceSelectionStatusHandler(reinterpret_cast<void*>(getId()),
                                                      handleServiceSelectionEvents,
                                                      handleStartUrlTriggerEvents,
                                                      handleSecondTickerEvents);
    } else if (NPVARIANT_IS_NULL(*args)) {
        // Remove the callback and release the object
        if (m_svcCbObj != NULL) {
            NPN_ReleaseLegacyObject(m_svcCbObj);
            WKEVENT_RegisterServiceSelectionStatusHandler(reinterpret_cast<void*>(getId()), NULL, NULL, NULL);
            m_svcCbObj = NULL;
        } else {
            // Callback not set, nothing to do
        }
        BOOLEAN_TO_NPVARIANT(true, *result);
        retValue = true;
    } else {
        BOOLEAN_TO_NPVARIANT(false, *result);
    }

    WK_EXIT_DBG();

    return retValue;
}

bool EvoServiceSelection::tune(const NPVariant* args, uint32_t argCount, NPVariant* result)
{
    NPPString dvbURL   = {0};
    STATUS    status   = ERROR;
    int       timeLine = 0;
    bool      ret      = false;

    WK_ENTRY_DBG();

    //tune has 2 parameters url and timeout
    if (argCount==2 && NPVARIANT_IS_STRING(args[0]) && NPVARIANT_IS_DOUBLE(args[1])) {

        ConvertNPVariantToCString(&args[0], &dvbURL);

        timeLine = DOUBLE_TO_INT32(args[1].value.doubleValue);
        WK_DBG(("tune_Timeout : [%d] ",timeLine));
        if (timeLine <= 0) {
            m_startPageDelay = 1;
        } else {
            m_startPageDelay = timeLine;
        }

        ret = true;

        WK_DBG(("DVB URL: [%s] ", (UBYTE*)dvbURL.UTF8Characters));

        status = APPMGRHandleDVBURL((UBYTE*)dvbURL.UTF8Characters);
        if (status != OK) {
            BOOLEAN_TO_NPVARIANT(false, *result);
        } else {
            BOOLEAN_TO_NPVARIANT(true, *result);
        }

        WK_DBG(("APPMGRHandleDVBURL status : [%d] ", status));

        if(dvbURL.UTF8Characters) {
            NPN_MemFree(dvbURL.UTF8Characters);
        }
    } else {
        WK_ERROR_DBG(("Invalid Number of Arguments/Expecting String and Number respectively"));
    }

    WK_EXIT_DBG();
    return ret;
}

void EvoServiceSelection::event(NPN_CALLBACK_PAYLOAD* payload)
{
    NPVariant callBackValue[2];
    NPVariant result;
    ULONG     servStatus;

    WK_ENTRY_DBG();

    if (payload && m_svcCbObj) {
        WK_DBG(("Received Event: 0x%x", payload->event));

        switch (payload->event) {
            case SERVICE_STATUS_EVENT:
            case SERVICE_URL_TRIGGER_EVENT:
                servStatus = payload->data.serviceSelection.serviceStatus;
                WK_DBG(("Service Status: 0x%x", servStatus));
                INT32_TO_NPVARIANT(servStatus, callBackValue[0]);

                if (SERVICE_URL_TRIGGER_EVENT == payload->event) {
                    STRINGZ_TO_NPVARIANT(payload->data.serviceSelection.dvbUrl, callBackValue[1]);
                } else {
                    NULL_TO_NPVARIANT(callBackValue[1]);
                }

                NPN_InvokeDefault(EvoLegacyPluginInstance::s_npp, m_svcCbObj, callBackValue, EVO_NPAPI_ARRAY_SIZE(callBackValue), &result);
                NPN_ReleaseVariantValue(&result);
                if (SERVICE_URL_TRIGGER_EVENT == payload->event) {
                    m_waitPageDelay = 0;
                    if (payload->data.serviceSelection.dvbUrl) {
                        NPN_MemFree(payload->data.serviceSelection.dvbUrl);
                        payload->data.serviceSelection.dvbUrl = 0;
                    }
                }
                break;
            case SERVICE_TIMER_START_EVENT:
                m_waitPageDelay = m_startPageDelay;
                break;

            case SERVICE_TIMER_RUNNING_EVENT:
                if (m_waitPageDelay) {
                    --m_waitPageDelay;
                    if (0 == m_waitPageDelay) {
                        servStatus = APP_SERVICE_DSMCC_TIMEOUT;
                        INT32_TO_NPVARIANT(servStatus, callBackValue[0]);
                        NULL_TO_NPVARIANT(callBackValue[1]);
                        NPN_InvokeDefault(EvoLegacyPluginInstance::s_npp, m_svcCbObj, callBackValue, EVO_NPAPI_ARRAY_SIZE(callBackValue), &result);
                        NPN_ReleaseVariantValue(&result);
                    }
                }
                break;
        }

        delete payload;
    }

    WK_EXIT_DBG();
}

//Callback from Middleware
static STATUS handleServiceSelectionEvents(void* userData,ULONG event, void *payload)
{
    NPN_CALLBACK_PAYLOAD* npnPayload = NULL;
    APPMGR_SERVICE_STATUS *svcStatus = (APPMGR_SERVICE_STATUS *)payload;
    STATUS status   = STATUS_DEFER_DEFAULT;

    if (svcStatus) {
        switch (svcStatus->status) {
            case SS_NO_SIGNAL_LOCK:
            case SS_SERVICE_UNAVAILABLE:
            case SS_SERVICE_RUNNING:
                npnPayload  = new NPN_CALLBACK_PAYLOAD();
                if (npnPayload) {
                    npnPayload->id    = reinterpret_cast<unsigned int>(userData);
                    npnPayload->event = SERVICE_STATUS_EVENT;

                    if (SS_NO_SIGNAL_LOCK == svcStatus->status) {
                        npnPayload->data.serviceSelection.serviceStatus= APP_SERVICE_NO_SIGNAL;
                        WK_DBG(("SS_NO_SIGNAL_LOCK "));
                    } else if (SS_SERVICE_UNAVAILABLE == svcStatus->status) {
                        npnPayload->data.serviceSelection.serviceStatus = APP_SERVICE_UNAVAILABLE;
                        WK_DBG(("SS_SERVICE_UNAVAILABLE "));
                    } else {
                         npnPayload->data.serviceSelection.serviceStatus = APP_SERVICE_RUNNING;
                         WK_DBG(("SS_SERVICE_RUNNING "));
                    }

                    npnPayload->data.serviceSelection.dvbUrl = 0;

                    EvoNPObjBase::PluginThreadAsyncCall(npnPayload);
                    status = OK;
                } else {
                    WK_ERROR_DBG(("Memory Allocation Failure"));
                }

                if (SS_SERVICE_RUNNING == svcStatus->status) {
                    status = checkDsmccStatus(userData, svcStatus);
                }
                break;

            default:
                WK_DBG(("DEFAULT "));
            break;
        }
    } else {
        WK_ERROR_DBG(("payload is NULL"));
    }

    return status;
}

static STATUS checkDsmccStatus(void* userData, APPMGR_SERVICE_STATUS *svcStatus)
{
    NPN_CALLBACK_PAYLOAD* npnPayloadForSerSelected = NULL;
    COMPONENT_STATUS componentStatus;
    TAG  tempConn   = NULL;

    if (svcStatus) {
        npnPayloadForSerSelected = new NPN_CALLBACK_PAYLOAD();
        if (npnPayloadForSerSelected) {
            npnPayloadForSerSelected->id    = reinterpret_cast<unsigned int>(userData);
            npnPayloadForSerSelected->event = SERVICE_STATUS_EVENT;

            APPMGRGetCurrentXConnection(&tempConn);

            if (APPMGRServiceCurrentComponentStatus(&svcStatus->serviceRef,
                         CT_DSMCC,&componentStatus,tempConn) == OK) {
                switch (componentStatus) {
                    case CS_AWAITING_CW_VALID:
                    case CS_WAITING_RUNNING:
                    case CS_RUNNING_TIMEOUT:
                    case CS_RUNNING:
                        WK_DBG(("CS_RUNNING|CS_RUNNING_TIMEOUT|CS_WAITING_RUNNING|CS_AWAITING_CW_VALID"));
                        npnPayloadForSerSelected->event = SERVICE_TIMER_START_EVENT;
                        break;

                    case CS_NOT_RUNNING:
                    default:
                        WK_DBG(("CS_NOT_RUNNING|default"));
                        npnPayloadForSerSelected->data.serviceSelection.serviceStatus = APP_SERVICE_WITHOUT_DSMCC;
                        break;
                }
            } else {
                WK_DBG(("APP_SERVICE_WITHOUT_DSMCC "));
                npnPayloadForSerSelected->data.serviceSelection.serviceStatus = APP_SERVICE_WITHOUT_DSMCC;
            }

            npnPayloadForSerSelected->data.serviceSelection.dvbUrl = 0;

            EvoNPObjBase::PluginThreadAsyncCall(npnPayloadForSerSelected);
        } else {
            WK_ERROR_DBG(("Memory Allocation Failure"));
        }
    } else {
        WK_ERROR_DBG(("svcStatus is NULL"));
    }

    return OK;
}

static STATUS handleStartUrlTriggerEvents(void* userData, ULONG event, void *payload)
{
    STATUS status = STATUS_DEFER_DEFAULT;
    NPN_CALLBACK_PAYLOAD* npnPayload = NULL;
    PL_OFS_START_URL_TRIGGER *pl = (PL_OFS_START_URL_TRIGGER *)payload;
    NPPString dvbURL   = {0};

    WK_DBG(("SERVICE_URL_TRIGGER_EVENT"));

    if (pl != NULL) {
        dvbURL.UTF8Characters = (NPUTF8 *)NPN_MemAlloc(pl->payload_len * sizeof(NPUTF8));
        if (dvbURL.UTF8Characters != NULL) {
            if (ENGAPIOfsReadStartUrlTriggerPayload(pl->tag, (UBYTE *)dvbURL.UTF8Characters, pl->payload_len) == OK) {
                npnPayload = new NPN_CALLBACK_PAYLOAD();
                if (npnPayload) {
                    npnPayload->id    = reinterpret_cast<unsigned int>(userData);
                    npnPayload->event = SERVICE_URL_TRIGGER_EVENT;
                    npnPayload->data.serviceSelection.serviceStatus = APP_SERVICE_WITH_DSMCC;
                    npnPayload->data.serviceSelection.dvbUrl = dvbURL.UTF8Characters;
                    EvoNPObjBase::PluginThreadAsyncCall(npnPayload);

                    status = OK;
                } else {
                    WK_ERROR_DBG(("Memory Allocation Failure"));
                }
            }

            if (OK != status) {
                NPN_MemFree(dvbURL.UTF8Characters);
                dvbURL.UTF8Characters = NULL;
            }
         } else {
             WK_ERROR_DBG(("Memory Allocation Failure"));
         }
    } else {
        WK_ERROR_DBG(("payload is NULL"));
    }

    return status;
}

static STATUS handleSecondTickerEvents(void* userData, ULONG event, void *payload)
{
    NPN_CALLBACK_PAYLOAD* npnPayload = NULL;
    STATUS status = STATUS_DEFER_DEFAULT;

    WK_DBG(("SERVICE_TIMER_RUNNING_EVENT"));

    npnPayload = new NPN_CALLBACK_PAYLOAD();
    if (npnPayload) {
        npnPayload->id    = reinterpret_cast<unsigned int>(userData);
        npnPayload->event = SERVICE_TIMER_RUNNING_EVENT;
        EvoNPObjBase::PluginThreadAsyncCall(npnPayload);
        status = OK;
    } else {
        WK_ERROR_DBG(("Memory Allocation Failure"));
    }

    return status;
}


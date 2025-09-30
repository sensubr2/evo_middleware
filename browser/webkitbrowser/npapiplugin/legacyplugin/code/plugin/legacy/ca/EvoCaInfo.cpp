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
*  Task/Module Name    :  CA info plugin
*  File Name           :  EvoCaInfo.cpp
*  Author              :
*
*  Description         :
*
******************************************************************************/
#define WK_DBG_LEVEL 3
#include <string.h>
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
#include "apicontext.h"
#include "apigfx.h"
#include "api_dvci.h"
#include "davinciapi.h"

/* Middleware specific headers */
#include "apitype.h"
#include "apisvm.h"
#include "apisienq.h"
#include "apicagen.h"
#include "apidlddg.h"
#include "apicaprv.h"
#include "apirtc.h"
#include "apigui.h"
#include "apimodem.h"
#include "apiinit.h"
#include "apiprov.h"
#include "apiofs.h"
#include "api_ffs.h"
#include "locator.h"

/* Nvram Includes */
#include "memcfg.h"
#include "psclite_nvram.h"
#include "storage_api.h"
#include "client_cfg.h"

/* AppEngine specific headers */
#include "appbase.h"
#include "transportstream.h"
#include "storage.h"
#include "dvbsim.h"
#include "favourites.h"
#include "corestubs.h"
#include "appevent.h"
#include "blocked.h"
#include "parental.h"
#include "context.h"
#include "videoguard.h"
#include "diagnostics.h"
#include "dvbsim.h"
#include "favourites.h"
#include "networksearch.h"
#include "onsim.h"
#include "wkdebug.h"
#include "wkevent.h"
}
#include "EvoPluginInstance.h"
#include "EvoLegacyPluginInstance.h"
#include "EvoNPObjBase.h"
#include "EvoLegacyPluginScript.h"
#include "EvoCaInfo.h"
#include "EvoPluginUtility.h"

#define WK_DBG(x) WK_PLUGIN_CA_INFO_DBG(x)

#define EVOCAINFO_CA_INFO_MAX_NO_DIGITS                     (12)
#define EVOCAINFO_CA_STB_ID_BOUNDARY_CHECK                  (3)
#define EVOCAINFO_CA_STB_ID_SPACE_INDEX                     (5)
#define EVOCAINFO_APP_CA_MSG_TEXT_MAX_SIZE                  (128)
#define EVOCAINFO_APP_MAX_NUM_OF_UNKNOWN_CA_SYSTEM_ID       (16)
#define EVOCAINFO_VERSION_ID_STRING_LENGTH                  (32)
#define EVOCAINFO_VERSION_STRING_SIZE                       (128)
#define EVOCAINFO_MAX_CA_DIAG_STRING_LENGTH                 (512)
#define EVOCAINFO_CA_INFO_CARD_PERSONAL_AREA_A_SIZE         (32)
#define EVOCAINFO_CA_INFO_CARD_PERSONAL_AREA_A              (0)
#define EVOCAINFO_WK_CA_STB_ID_MAX_DATA_LENGTH              (128)

// ************Scriptable properties of our scriptable object *************************
// one identifier per property
enum
{
    PropID_CARD_REMOVED,
    PropID_CARD_READY,
    PropID_CARD_FAILURE,
    PropID_CARD_INVALID,
    PropID_CARD_CLOSED,
    PropID_CARD_IN_TRANSITION,
    PropID_CARD_INSERTED,
    PropID_CARD_ERROR_UNKNOWN,
    NUM_PROPERTY_IDENTIFIERS
};

//********************Scriptable methods of our scriptable object************************
// one identifier per method
enum
{
    METHODID_GETCARDSTATUS,
    METHODID_GETCURRENTCASTATUS,
    METHODID_GETSMARTCARDID,
    METHODID_GETCASTBID,
    METHODID_GETPARENTALRATING,
    METHODID_GETCARDCHECKDIGIT,
    METHODID_GETREGIONBITSTATUS,
    METHODID_REGISTER_CARD_STATUS_HANDLER,
    METHODID_REGISTER_CA_STATUS_HANDLER,
    NUM_METHOD_IDENTIFIERS
};

typedef enum CARD_STATUS_INFO_
{
    CARD_STATUS_REMOVED,
    CARD_STATUS_READY,
    CARD_STATUS_FAILURE,
    CARD_STATUS_INVALID,
    CARD_STATUS_CLOSED,
    CARD_STATUS_IN_TRANSITION,
    CARD_STATUS_INSERTED,
    CARD_STATUS_ERROR_UNKNOWN
}CARD_STATUS;

static NPIdentifier f_pluginPropertyIdentifiers[NUM_PROPERTY_IDENTIFIERS];

static const NPUTF8 *f_pluginPropertyIdentifierNames[NUM_PROPERTY_IDENTIFIERS] = {
    "CARD_REMOVED",
    "CARD_READY",
    "CARD_FAILURE",
    "CARD_INVALID",
    "CARD_CLOSED",
    "CARD_IN_TRANSITION",
    "CARD_INSERTED",
    "CARD_ERROR_UNKNOWN"
};

static NPIdentifier f_pluginMethodIdentifiers[NUM_METHOD_IDENTIFIERS];

static const NPUTF8 *f_apluginMethodIdentifierNames[NUM_METHOD_IDENTIFIERS] = {
    "getCardStatus",
    "getCurrentCAStatus",
    "getSmartCardID",
    "getCaStbId",
    "getParentalRating",
    "getCardCheckDigit",
    "getRegionBitStatus",
    "registerCardStatusHandler",
    "registerCaStatusHandler"
};

#ifdef ENABLE_MULTI_PROCESS
extern "C" STATUS ENGAPIVideoguardReadCARegionBlockEx(UBYTE region_block_index,
                                         UBYTE* region_data_block,
                                         UBYTE region_block_size);
#endif

static STATUS HandleCaStatus(void* userData, ULONG event, void* payload);
static STATUS HandleCardStatus(void* userData, ULONG event, void* payload);

/*******************Scriptable object class**********************************/

EVO_INITIALIZE_NP_CLASS(EvoCaInfo, _npclass);

NPObject* EvoCaInfo::Allocate(NPP npp, NPClass *aClass)
{
    WK_ENTRY_DBG();
    WK_EXIT_DBG();
    return (new EvoCaInfo());
}


EvoCaInfo::EvoCaInfo()
      : m_cardStatusCb(0)
      , m_caEventCb(0)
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

EvoCaInfo::~EvoCaInfo()
{
    WK_ENTRY_DBG();

    //Unregister Callback
    if (m_caEventCb) {
        NPN_ReleaseLegacyObject(m_caEventCb);
        m_caEventCb = 0;
    }

    if (m_cardStatusCb) {
        NPN_ReleaseLegacyObject(m_cardStatusCb);
        m_cardStatusCb = 0;
    }

    WKEVENT_RegisterCardStatusHandler(reinterpret_cast<void*>(getId()), NULL);
    WKEVENT_RegisterCaStatusHandler(reinterpret_cast<void*>(getId()), NULL);

    WK_EXIT_DBG();
}

bool EvoCaInfo::hasProperty(NPIdentifier name)
{
    bool returnValue = false;

    WK_ENTRY_DBG();

    WK_DBG(("NUM_PROPERTY_IDENTIFIERS : %d", NUM_PROPERTY_IDENTIFIERS));

    for (int idx = 0; idx < NUM_PROPERTY_IDENTIFIERS; idx++) {
        if (name == f_pluginPropertyIdentifiers[idx]) {
            returnValue = true;
            break;
        }
    }

    if (returnValue == false){
        WK_ERROR_DBG(("No Matching property"));
    }

    WK_EXIT_DBG();
    return returnValue;
}

bool EvoCaInfo::getProperty(NPIdentifier name, NPVariant* result)
{
    bool retValue = false;

    WK_ENTRY_DBG();

    if (name == f_pluginPropertyIdentifiers[PropID_CARD_REMOVED]) {
        WK_DBG(("PropID_CARD_REMOVED "));
        INT32_TO_NPVARIANT(CARD_STATUS_REMOVED,*result);
        retValue = true;
    } else if(name == f_pluginPropertyIdentifiers[PropID_CARD_READY]) {
        WK_DBG(("PropID_CARD_READY "));
        INT32_TO_NPVARIANT(CARD_STATUS_READY,*result);
        retValue = true;
    } else if(name == f_pluginPropertyIdentifiers[PropID_CARD_FAILURE]) {
        WK_DBG(("PropID_CARD_FAILURE "));
        INT32_TO_NPVARIANT(CARD_STATUS_FAILURE,*result);
        retValue = true;
    } else if(name == f_pluginPropertyIdentifiers[PropID_CARD_INVALID]) {
        WK_DBG(("PropID_CARD_INVALID "));
        INT32_TO_NPVARIANT(CARD_STATUS_INVALID,*result);
        retValue = true;
    } else if(name == f_pluginPropertyIdentifiers[PropID_CARD_CLOSED]) {
        WK_DBG(("PropID_CARD_CLOSED "));
        INT32_TO_NPVARIANT(CARD_STATUS_CLOSED,*result);
        retValue = true;
    } else if(name == f_pluginPropertyIdentifiers[PropID_CARD_IN_TRANSITION]) {
        WK_DBG(("PropID_CARD_IN_TRANSITION "));
        INT32_TO_NPVARIANT(CARD_STATUS_IN_TRANSITION,*result);
        retValue = true;
    } else if(name == f_pluginPropertyIdentifiers[PropID_CARD_INSERTED]) {
        WK_DBG(("PropID_CARD_INSERTED "));
        INT32_TO_NPVARIANT(CARD_STATUS_INSERTED,*result);
        retValue = true;
    } else if(name == f_pluginPropertyIdentifiers[PropID_CARD_ERROR_UNKNOWN]) {
        WK_DBG(("PropID_CARD_ERROR_UNKNOWN "));
        INT32_TO_NPVARIANT(CARD_STATUS_ERROR_UNKNOWN,*result);
        retValue = true;
    } else {
        WK_DBG(("Not matched"));
        retValue = false;
    }

    WK_EXIT_DBG();

    return retValue;
}

bool EvoCaInfo::hasMethod(NPIdentifier name)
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
        WK_ERROR_DBG(("No Matching Method"));
    }
    WK_EXIT_DBG();
    return returnValue;
}

bool EvoCaInfo::invoke(NPIdentifier name, const NPVariant* args, uint32_t argCount,
            NPVariant* result)
{
    bool returnValue = false;

   WK_ENTRY_DBG();
    if (name == f_pluginMethodIdentifiers[METHODID_GETCARDSTATUS]) {
        returnValue = getCardStatus(args, argCount, result);
    } else if (name == f_pluginMethodIdentifiers[METHODID_GETSMARTCARDID]) {
        returnValue = getSmartCardID(args, argCount, result);
    } else if (name == f_pluginMethodIdentifiers[METHODID_GETCARDCHECKDIGIT]) {
        returnValue = getCardCheckDigit(args, argCount, result);
    } else if (name == f_pluginMethodIdentifiers[METHODID_GETPARENTALRATING]) {
        returnValue = getParentalRating(args, argCount, result);
    } else if (name == f_pluginMethodIdentifiers[METHODID_GETCASTBID]) {
        returnValue = getCaStbId(args, argCount, result);
    } else if (name == f_pluginMethodIdentifiers[METHODID_GETCURRENTCASTATUS]) {
        returnValue = getCurrentCAStatus(args, argCount, result);
    } else if (name == f_pluginMethodIdentifiers[METHODID_GETREGIONBITSTATUS]) {
        returnValue = getRegionBitStatus(args, argCount, result);
    } else if (name == f_pluginMethodIdentifiers[METHODID_REGISTER_CARD_STATUS_HANDLER]) {
        returnValue = registerCardStatusHandler(args, argCount, result);
    } else if (name == f_pluginMethodIdentifiers[METHODID_REGISTER_CA_STATUS_HANDLER]) {
        returnValue = registerCaStatusHandler(args, argCount, result);
    } else {
        // Nothing to do
        WK_ERROR_DBG(("No Mathcing Method"));
    }
    WK_EXIT_DBG();
    return returnValue;
}

bool EvoCaInfo::registerCardStatusHandler(const NPVariant* args,
    uint32_t argCount, NPVariant* result)
{
    bool retValue = true;

    WK_ENTRY_DBG();

    if (m_cardStatusCb != 0) {
        NPN_ReleaseLegacyObject(m_cardStatusCb);
        m_cardStatusCb = 0;
    }

    if (argCount == 1) {
        if (NPVARIANT_IS_OBJECT(*args)) {
            // Add the callback and retain the object
            m_cardStatusCb = NPVARIANT_TO_OBJECT(*args);
            NPN_RetainLegacyObject(m_cardStatusCb);
            BOOLEAN_TO_NPVARIANT(true, *result);
            WKEVENT_RegisterCardStatusHandler(reinterpret_cast<void*>(getId()), HandleCardStatus);
            WK_DBG(("Callback Registered"));
        } else if (NPVARIANT_IS_NULL(*args)) {
            BOOLEAN_TO_NPVARIANT(true, *result);
            WKEVENT_RegisterCardStatusHandler(reinterpret_cast<void*>(getId()), NULL);
            WK_DBG(("Callback De-Registered"));
        } else {
            retValue = false;
            WK_ERROR_DBG(("Invalid Parameter Type"));
        }
    } else {
        retValue = false;
        WK_ERROR_DBG(("Invalid Argument Count - argCount[%d]", argCount));
    }

    WK_EXIT_DBG();
    return retValue;
}

bool EvoCaInfo::registerCaStatusHandler(const NPVariant* args, uint32_t argCount, NPVariant* result)
{
    bool retValue = true;

    WK_ENTRY_DBG();

    if (m_caEventCb != 0) {
        NPN_ReleaseLegacyObject(m_caEventCb);
        m_caEventCb = 0;
    }

    if (argCount == 1) {
        if (NPVARIANT_IS_OBJECT(*args)) {
            // Add the callback and retain the object
            m_caEventCb = NPVARIANT_TO_OBJECT(*args);
            NPN_RetainLegacyObject(m_caEventCb);
            BOOLEAN_TO_NPVARIANT(true, *result);
            WKEVENT_RegisterCaStatusHandler(reinterpret_cast<void*>(getId()), HandleCaStatus);
        } else if (NPVARIANT_IS_NULL(*args)) {
            BOOLEAN_TO_NPVARIANT(true, *result);
            WKEVENT_RegisterCaStatusHandler(reinterpret_cast<void*>(getId()), NULL);
            WK_DBG(("Callback De-Registered"));
        } else {
            retValue = false;
            WK_ERROR_DBG(("Invalid Parameter Type"));
        }
    } else {
        retValue = false;
        WK_ERROR_DBG(("Invalid Argument Count - argCount[%d]", argCount));
    }

    WK_EXIT_DBG();
    return retValue;
}

bool EvoCaInfo::getCardStatus(const NPVariant* args, uint32_t argCount, NPVariant* result)
{
    STATUS status = ERROR;
     UBYTE    cardStatus    = 0;
    CARD_STATUS caStatusInfo = CARD_STATUS_ERROR_UNKNOWN;
    bool retValue = true;

    WK_ENTRY_DBG();

     status = ENGAPIVideoguardGetCardStatus(&cardStatus);

    WK_DBG(("cardStatus : 0x%x  ", cardStatus));
    if (status == OK) {
        switch(cardStatus) {

        case CA_CARD_REMOVED:
              caStatusInfo = CARD_STATUS_REMOVED;
              break;
        case CA_CARD_READY:
              caStatusInfo = CARD_STATUS_READY;
              break;
        case CA_CARD_FAILURE:
              caStatusInfo = CARD_STATUS_FAILURE;
              break;
        case CA_CARD_INVALID:
              caStatusInfo = CARD_STATUS_INVALID;
              break;
        case CA_CARD_CLOSED:
              caStatusInfo = CARD_STATUS_CLOSED;
              break;
        case CA_CARD_IN_TRANSITION:
              caStatusInfo = CARD_STATUS_IN_TRANSITION;
              break;
        case CA_CARD_INSERTED:
              caStatusInfo = CARD_STATUS_INSERTED;
              break;
        default:
              WK_ERROR_DBG(("Unhandled Case"));
              break;
        }
        INT32_TO_NPVARIANT(caStatusInfo, *result);
    }

    WK_EXIT_DBG(("retValue :[%d] status: [%d]", retValue, status));
    return retValue;
}

bool EvoCaInfo::getCurrentCAStatus(const NPVariant * args, uint32_t argCount, NPVariant * result)
{

    STATUS status = ERROR;
    VIDEOGUARD_CA_STATUS caStatus = {0};
    CONTEXT_ID contextId = CONTEXT_ID_INVALID;
    bool isConverted = false;
    int caStatuslength = 0;
    bool retValue = false;

    WK_ENTRY_DBG();
    status = ENGAPIContextGetPrimaryContextID(&contextId);
    if (status == OK) {
        status = ENGAPIVideoguardGetCAStatus(contextId, &caStatus);
    }

    if (status == OK) {

        switch (caStatus.msg_number){

        case APP_CA_MSG_PARENTAL_RATING_EXCEEDED:

            WK_DBG(("ACCESS_DENIED_PARENTAL_RATING... "));
            caStatuslength = strlen("ACCESS_DENIED_PARENTAL_RATING");
            isConverted = ConvertStringNToNPVariant(const_cast<char *>("ACCESS_DENIED_PARENTAL_RATING"), 
                                        caStatuslength, result);
            if (isConverted) {
                retValue = true;
            } else {
                WK_ERROR_DBG(("Conversion failed"));
            }
            break;

        case APP_CA_MSG_CHANNEL_BLOCKED:
        case APP_CA_MSG_SERVICE_BLOCKED:

            WK_DBG(("ACCESS_LOCKED... "));
            caStatuslength = strlen("ACCESS_LOCKED");
            isConverted = ConvertStringNToNPVariant(const_cast<char *>("ACCESS_LOCKED"), 
                            caStatuslength, result);
            if (isConverted) {
                retValue = true;
            } else {
                WK_ERROR_DBG(("Conversion failed"));
            }
            break;

        case APP_CA_MSG_CLEAR:

            WK_DBG(("ACCESS_FREE... "));
            caStatuslength = strlen("ACCESS_FREE");
            isConverted = ConvertStringNToNPVariant(const_cast<char *>("ACCESS_FREE"), 
                            caStatuslength, result);
            if (isConverted) {
              retValue = true;
            } else {
              WK_ERROR_DBG(("Conversion failed"));
            }
            break;

         default:

            WK_ERROR_DBG(("Unhandled Case %u ", caStatus.msg_number));
            WK_DBG(("UNDEFINED..."));
            caStatuslength = strlen("UNDEFINED");
            isConverted = ConvertStringNToNPVariant(const_cast<char *>("UNDEFINED"), 
                            caStatuslength, result);
            if (isConverted) {
                retValue = true;
            } else {
                WK_ERROR_DBG(("Conversion failed"));
            }
            break;
        }
    }

    WK_EXIT_DBG(("retValue: [%d] status: [%d]", retValue, status));
    return retValue;
}

bool EvoCaInfo::getSmartCardID(const NPVariant* args, uint32_t argCount, NPVariant* result)
{
    STATUS status = ERROR;
    DIAGNOSTICS_CA diagnostics = {0};
    UBYTE cardID[EVOCAINFO_CA_INFO_MAX_NO_DIGITS] = {'\0'};
    bool isConverted = false;
    bool retValue = false;

    WK_ENTRY_DBG();

    status = ENGAPIDiagnosticsGetCADiagnostics(&diagnostics);

    WK_DBG(("diagnostics.cardID: %u diagnostics.cardIDCheckdigit %d",
        diagnostics.cardID, diagnostics.cardIDCheckdigit));

    if (status == OK) {
        sprintf((char*)cardID, "%011u", (unsigned int)diagnostics.cardID);
        WK_DBG(("cardID: %s", cardID));
        isConverted = ConvertStringNToNPVariant(cardID, EVOCAINFO_CA_INFO_MAX_NO_DIGITS, result);
        if (isConverted) {
           retValue = true;
        } else {
            WK_ERROR_DBG(("Conversion failed"));
        }
    } else {
        WK_DBG(("ENGAPIDiagnosticsGetCADiagnostics status [%d]", status));
        NULL_TO_NPVARIANT(*result);
        retValue = true;
    }
    WK_EXIT_DBG(("retValue:[%d] status: [%d]", retValue, status));
    return retValue;
}

bool EvoCaInfo::getCaStbId(const NPVariant* args, uint32_t argCount, NPVariant* result)
{
    STATUS status = ERROR;
    ULONG validDigitNo = 0;
    ULONG stringCount = 0;
    ULONG validDigitCount = 0;
    UBYTE caStbId[EVOCAINFO_WK_CA_STB_ID_MAX_DATA_LENGTH]={'\0'};
    UBYTE caStbIdStr[EVOCAINFO_WK_CA_STB_ID_MAX_DATA_LENGTH]={'\0'};
    BOOLEAN isValid = TRUE;
    bool retValue = false;

    WK_ENTRY_DBG();
    status = ENGAPIDiagnosticsGetCaStbId(caStbId, &validDigitNo);
    if (status == OK) {
        for (validDigitCount = 0; validDigitCount < validDigitNo; ++validDigitCount) {
            if ((stringCount + EVOCAINFO_CA_STB_ID_BOUNDARY_CHECK) >= EVOCAINFO_WK_CA_STB_ID_MAX_DATA_LENGTH) {
                isValid = FALSE;
                WK_ERROR_DBG(("stringCount is out of index "));
                break;
            }

            if (0 == ((stringCount + 1) % EVOCAINFO_CA_STB_ID_SPACE_INDEX )) {
                caStbIdStr[stringCount++] = ' ';
            }

            sprintf((char *)&caStbIdStr[stringCount++], "%X",
                                ((caStbId[validDigitCount] & 0xF0) >> 4));
            sprintf((char *)&caStbIdStr[stringCount++], "%X",
                                        (caStbId[validDigitCount] & 0x0F));
        }
        caStbIdStr[stringCount] = '\0';
    } else {
        WK_ERROR_DBG(("ENGAPIDiagnosticsGetCaStbId status[%d]", status));
    }

    if (result != 0) {
        if ((validDigitNo > 0) && (isValid == TRUE)) {
            ConvertStringNToNPVariant(caStbIdStr, EVOCAINFO_WK_CA_STB_ID_MAX_DATA_LENGTH, result);
            retValue = true;
        } else {
            NULL_TO_NPVARIANT(*result);
            retValue = true;
        }
    } else {
        retValue = false;
    }

    WK_EXIT_DBG();
    return retValue;
}

bool EvoCaInfo::getCardCheckDigit(const NPVariant* args, uint32_t argCount, NPVariant* result)
{
    STATUS status = ERROR;
    DIAGNOSTICS_CA diagnostics = {0};
    signed short int cardCheckDigit = -1;
    bool retValue = false;

    WK_ENTRY_DBG();
    status = ENGAPIDiagnosticsGetCADiagnostics(&diagnostics);
    if (status == OK) {
        WK_DBG(("diagnostics.cardIDCheckdigit [%d]", diagnostics.cardIDCheckdigit));
        cardCheckDigit = diagnostics.cardIDCheckdigit;
    } else {
        WK_ERROR_DBG(("ENGAPIDiagnosticsGetCADiagnostics status [%d]", status));
    }

    if (result != 0) {
        INT32_TO_NPVARIANT(cardCheckDigit, *result);
        retValue = true;
    } else {
        retValue = false;
    }

    WK_EXIT_DBG(("retValue: [%d] status: [%d]", retValue, status));
    return retValue;
}

bool EvoCaInfo::getParentalRating(const NPVariant* args, uint32_t argCount, NPVariant* result)
{
    STATUS  status  =   ERROR;
    PERSISTENT_VIDEOGUARD_CONTROL   videoGuardControl   =   {{{{0}}}};
    bool retValue = false;

    WK_ENTRY_DBG();
    status = ENGAPIStorageGetVideoGuardControl(&videoGuardControl);
    if (status == OK) {
        INT32_TO_NPVARIANT((int)videoGuardControl.parentalRating, *result);
        WK_DBG(("parentalRating: %d ", (int)videoGuardControl.parentalRating));
        retValue = true;
    } else {
        INT32_TO_NPVARIANT(status,*result);
        retValue = true;
    }

    WK_EXIT_DBG(("retValue: [%d] status: [%d]", retValue, status));
    return retValue;
}

bool EvoCaInfo::getRegionBitStatus(const NPVariant* args, uint32_t argCount, NPVariant* result)
{
    STATUS status = ERROR;
    UBYTE regionBlockCount = 0;
    UBYTE regionBlockSize = 0;
    UBYTE *regionDataBlock = 0;
    UBYTE *regionDataByte = 0;
    USHORT bitPos = 0;
    bool retValue = false;
    NPPString regionBits = {0};

    WK_ENTRY_DBG();
    if (args[0].type  == NPVariantType_String) {
        ConvertNPVariantToCString(&args[0], &regionBits);
        bitPos = atoi((const char*)regionBits.UTF8Characters);
    } else if (args[0].type == NPVariantType_Int32){
        bitPos = (USHORT)NPVARIANT_TO_INT32(args[0]);
    } else if (args[0].type == NPVariantType_Double) {
        bitPos = (USHORT)NPVARIANT_TO_DOUBLE(args[0]);
    }

    WK_DBG(("bitPos : [%d]", bitPos));
    status = ENGAPIVideoguardGetCARegionBlockProperty(&regionBlockCount, &regionBlockSize);
    WK_DBG(("regionBlockCount: 0x%x, regionBlockSize: 0x%x", regionBlockCount, regionBlockSize));

    if(OK == status) {
        if ( (regionBlockSize > 0) && (regionBlockCount > 0)) {
            
            WK_DBG(("Allocating Memory of size : [%d]", regionBlockSize));
            regionDataBlock = (UBYTE*)NPN_MemAlloc(regionBlockSize);

            if (regionDataBlock != 0) {
#ifdef ENABLE_MULTI_PROCESS
                status = ENGAPIVideoguardReadCARegionBlockEx(EVOCAINFO_CA_INFO_CARD_PERSONAL_AREA_A,
                                                            regionDataBlock, regionBlockSize);
#else
                status = ENGAPIVideoguardReadCARegionBlock(EVOCAINFO_CA_INFO_CARD_PERSONAL_AREA_A,
                                                            regionDataBlock);
#endif

                if (status == OK) {
                    regionDataByte = regionDataBlock + (bitPos/8);
                    bitPos = (bitPos)% 8;
                    int temp = (((*regionDataByte) & (1 << (bitPos))) >> (bitPos));
                    INT32_TO_NPVARIANT(temp, *result);
                    WK_DBG(("bitPos: [%d]", bitPos));
                    retValue = true;
                } else {
                    INT32_TO_NPVARIANT(-1, *result);
                    WK_DBG(("ENGAPIVideoguardReadCARegionBlock status :[%d]", status));
                    retValue = true;
                }
                NPN_MemFree(regionDataBlock);
            } else {
                retValue = true;
                INT32_TO_NPVARIANT(-1, *result);
                WK_ERROR_DBG(("No Memory"));
            }
        } else {
            retValue = true;
            INT32_TO_NPVARIANT(-1, *result);
            WK_DBG(("Region Block Property Zero "));
        }
    } else {
        retValue = true;
        INT32_TO_NPVARIANT(-1, *result);
        WK_DBG(("ENGAPIVideoguardGetCARegionBlockProperty status: [%d]", status));
    }

    if (regionBits.UTF8Characters) {
        NPN_MemFree(regionBits.UTF8Characters);
    }

    WK_EXIT_DBG(("retValue : [%d] status:[%d]", retValue, status));
    return retValue;
}

void EvoCaInfo::event(NPN_CALLBACK_PAYLOAD* payload)
{
    bool resultStatus = false;
    NPVariant callBackValue;
    NPVariant result;
    UBYTE cardStatus = 0;

    WK_ENTRY_DBG();

    VOID_TO_NPVARIANT(callBackValue);
    
    if (payload) {
        WK_DBG(("Received Event: 0x%x", payload->event));

        switch (payload->event) {
        case EV_CA_CARD_STATUS:
            if (m_cardStatusCb != 0) {
                cardStatus = payload->data.pl_card_status.card_status;
                INT32_TO_NPVARIANT(cardStatus, callBackValue);
                resultStatus = NPN_InvokeDefault(EvoLegacyPluginInstance::s_npp, m_cardStatusCb, &callBackValue, 1, &result);
                NPN_ReleaseVariantValue(&result);
            }
            break;

        case AP_EV_EPG_RESTRICTION_PARENTAL_RATING:
        case EV_CA_EVENT_VIEWING_STATUS:
        case AP_EV_EPG_RESTRICTION_BLOCKED_CHANNEL:
            getCurrentCAStatus(0, 0, &callBackValue);
            resultStatus = NPN_InvokeDefault(EvoLegacyPluginInstance::s_npp, m_caEventCb, &callBackValue, 1, &result);
            NPN_ReleaseVariantValue(&result);
            NPN_ReleaseVariantValue(&callBackValue);
            break;

#if 0 // TODO: Will be changed based of thread priority and async behavior
        case AP_EV_EPG_RESTRICTION_PARENTAL_RATING:
            if (m_caEventCb != 0) {
                m_caStatus = payload->data.pl_ca_msg.msg_number;
                caStatuslength = strlen("ACCESS_DENIED_PARENTAL_RATING");
                isConverted = ConvertStringNToNPVariant(&callBackValue, caStatuslength,
                                               (char *)"ACCESS_DENIED_PARENTAL_RATING");
                if (isConverted) {
                    resultStatus = NPN_InvokeDefault(EvoLegacyPluginInstance::s_npp, m_caEventCb, &callBackValue, 1, &result);

                }
            }
            break;

        case EV_CA_EVENT_VIEWING_STATUS:
            if (m_caEventCb != 0) {
                // TODO: Better is to handle via AppEngine callback
                // TODO: Handling need to be enhanced for audion only services
                if (payload->data.pl_ca_viewing.stream_types & CA_STREAM_TYPE_VIDEO_MASK) {
                    // Viewing Problem for Viedeo
                    if (payload->data.pl_ca_viewing.viewing_problem & CA_PROBLEM_CARD_NOT_AUTHORISED_MASK) {
                        // Viewing Problem exists, send
                        caStatuslength = strlen("ACCESS_DENIED_CARD_NOT_AUTHORISED");
                        isConverted = ConvertStringNToNPVariant(&callBackValue, caStatuslength,
                             (char *)"ACCESS_DENIED_CARD_NOT_AUTHORISED");
                    }
                    else if (payload->data.pl_ca_viewing.viewing_problem &  CA_PROBLEM_SERVICE_NOT_AUTHORISED_MASK) {
                        caStatuslength = strlen("ACCESS_LOCKED");
                        isConverted = ConvertStringNToNPVariant(&callBackValue, caStatuslength,
                             (char *)"ACCESS_LOCKED");
                    }
                    else if (payload->data.pl_ca_viewing.viewing_problem &  CA_PROBLEM_CARD_NOT_PAIRED_MASK) {
                        caStatuslength = strlen("ACCESS_DENIED_INVALID_CARD");
                        isConverted = ConvertStringNToNPVariant(&callBackValue, caStatuslength,
                             (char *)"ACCESS_DENIED_INVALID_CARD");
                    }
                }
                if (isConverted) {
                    resultStatus = NPN_InvokeDefault(EvoLegacyPluginInstance::s_npp, m_caEventCb, &callBackValue, 1, &result);
                }
            }
            break;

        case AP_EV_EPG_RESTRICTION_BLOCKED_CHANNEL:
            if (m_caEventCb != 0) {
                m_caStatus = payload->data.pl_ca_msg.msg_number;
                caStatuslength = strlen("ACCESS_LOCKED");
                isConverted = ConvertStringNToNPVariant(&callBackValue, caStatuslength, (char *)"ACCESS_LOCKED");
                if (isConverted) {
                    resultStatus = NPN_InvokeDefault(EvoLegacyPluginInstance::s_npp, m_caEventCb, &callBackValue, 1, &result);
                }
            }
            break;
#endif
        default:
            break;
        }

        delete payload;
    } else {
        WK_ERROR_DBG(("payload is NULL"));
    }

    WK_EXIT_DBG();
}

static STATUS HandleCardStatus(void* userData, ULONG event, void* payload)
{
    STATUS status = STATUS_DEFER_DEFAULT;
    NPN_CALLBACK_PAYLOAD* npn_payload = NULL;
    PL_CA_CARD_STATUS* pl_card_status = (PL_CA_CARD_STATUS*)payload;

    if (pl_card_status) {
        npn_payload = new NPN_CALLBACK_PAYLOAD();
        if (npn_payload) {
            npn_payload->id = reinterpret_cast<unsigned int>(userData);
            npn_payload->event = event;
            npn_payload->data.pl_card_status = *pl_card_status;

            EvoNPObjBase::PluginThreadAsyncCall(npn_payload);
            status = OK;
        } else {
            WK_ERROR_DBG(("Memory allocation failure"));
        }

    } else {
        WK_ERROR_DBG(("payload is NULL"));
    }

    return status;
}

static STATUS HandleCaStatus(void* userData, ULONG event, void* payload)
{
    STATUS status = STATUS_DEFER_DEFAULT;
    NPN_CALLBACK_PAYLOAD* npn_payload = NULL;

    switch (event) {
        case AP_EV_EPG_RESTRICTION_PARENTAL_RATING:
        case EV_CA_EVENT_VIEWING_STATUS:
        case AP_EV_EPG_RESTRICTION_BLOCKED_CHANNEL:
            npn_payload = new NPN_CALLBACK_PAYLOAD();
            if (npn_payload) {
                npn_payload->id = reinterpret_cast<unsigned int>(userData);
                npn_payload->event = event;
                EvoNPObjBase::PluginThreadAsyncCall(npn_payload);
                status = OK;
            } else {
                WK_ERROR_DBG(("Memory allocation failure"));
            }
            break;
        default:
            break;
    }
    return status;
}


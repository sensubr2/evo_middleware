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
*  Task/Module Name    :  NPAPI Plugin - Key Configurator
*  File Name           :  EvoKeyConfigurator.c
*  Author              :
*
*  Description         :
*
******************************************************************************
*
*
******************************************************************************/
extern "C" {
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
#include "apicagen.h"
#include "wkdebug.h"
}

#include <QKeyEvent>
#include "EvoPluginInstance.h"
#include "EvoLegacyPluginInstance.h"
#include "EvoLegacyPluginScript.h"
#include "EvoKeyConfigurator.h"
#include "EvoPluginUtility.h"

#define WK_DBG(x) WK_PLUGIN_KEY_CONFIG_DBG(x)

#define IS_NUMERIC_KEYS(key)  (key >= 48 && key <= 58)? true:false
#define IS_ARROW_KEYS(key)    (key >= 37 && key <= 40)? true:false
#define IS_COLOR_KEYS(key)    (key >= 403 && key <= 406)? true:false
#define IS_PLAYBACK_KEYS(key) (((key >= 412 && key <= 417) && key != 414) || key == 19)? true:false

typedef enum _KEY_CONFIG_STATE_
{
    KEY_STATE_DEFAULT = 0,
    KEY_STATE_LIST,
    KEY_STATE_NULL
} KEY_CONFIG_STATE;

typedef enum _KEY_GROUP_
{
    KEY_GROUP_NONE = -1,
    KEY_GROUP_NUMERIC_KEYS = 5000,
    KEY_GROUP_COLOR_KEYS = 5001,
    KEY_GROUP_PLAYBACK_KEYS = 5002,
    KEY_GROUP_ARROW_KEYS = 5003
} KEY_GROUP;

//********************Scriptable methods of our scriptable object************************
// one identifier per method
enum
{
    METHODID_DEFAULTKEYHANDLING,
    METHODID_REGISTERKEYEVENTLIST,
    NUM_METHOD_IDENTIFIERS
};

static const NPUTF8 *f_apluginPropertyIdentifierNames[] = {
    "KEY_EVENT_ENTER",
    "KEY_EVENT_PAUSE",
    "KEY_EVENT_ESCAPE",
    "KEY_EVENT_LEFT",
    "KEY_EVENT_UP",
    "KEY_EVENT_RIGHT",
    "KEY_EVENT_DOWN",
    "KEY_EVENT_BACK_SPACE",
    "KEY_EVENT_0",
    "KEY_EVENT_1",
    "KEY_EVENT_2",
    "KEY_EVENT_3",
    "KEY_EVENT_4",
    "KEY_EVENT_5",
    "KEY_EVENT_6",
    "KEY_EVENT_7",
    "KEY_EVENT_8",
    "KEY_EVENT_9",
    "KEY_EVENT_HELP",
    "KEY_EVENT_RED",
    "KEY_EVENT_GREEN",
    "KEY_EVENT_YELLOW",
    "KEY_EVENT_BLUE",
    "KEY_EVENT_REWIND",
    "KEY_EVENT_STOP",
    "KEY_EVENT_PLAY",
    "KEY_EVENT_RECORD",
    "KEY_EVENT_FASTFORWARD",
    "KEY_EVENT_CHANNEL_UP",
    "KEY_EVENT_CHANNEL_DN",
    "KEY_EVENT_VOLUME_UP",
    "KEY_EVENT_VOLUME_DN",
    "KEY_EVENT_MUTE",
    "KEY_EVENT_INFO",
    "KEY_EVENT_GUIDE",
    "KEY_EVENT_TELETEXT",
    "KEY_EVENT_SUBTITLE",
    "KEY_EVENT_BACK",
    "KEY_EVENT_MENU",
    "NUMERIC_KEYS",
    "COLOR_KEYS",
    "PLAYBACK_KEYS",
    "ARROW_KEYS"
};
static NPIdentifier f_pluginPropertyIdentifiers[EVO_NPAPI_ARRAY_SIZE(f_apluginPropertyIdentifierNames)];
static NPIdentifier  f_pluginMethodIdentifiers[NUM_METHOD_IDENTIFIERS];
static const NPUTF8 *f_apluginMethodIdentifierNames[NUM_METHOD_IDENTIFIERS] = {
    "defaultKeyHandling",
    "registerKeyEventList"
};

static bool searchKeyFromTable(int mapKeyValue);
static int f_keyList[EVO_NPAPI_ARRAY_SIZE(f_apluginPropertyIdentifierNames)] = {0};
static USHORT f_keyListSize = 0;
static KEY_CONFIG_STATE f_keyState = KEY_STATE_DEFAULT;

typedef struct _QT_KEY_MAP_
{
    int qt_key;
    int mapValue;
} QT_KEY_MAP;

static QT_KEY_MAP f_keyVal[] = {{ Qt::Key_Return,                   13},
                                { Qt::Key_Pause,                    19},
                                { Qt::Key_Escape,                   27},
                                { Qt::Key_Left,                     37},
                                { Qt::Key_Up,                       38},
                                { Qt::Key_Right,                    39},
                                { Qt::Key_Down,                     40},
                                { Qt::Key_Backspace,                8},
                                { Qt::Key_0,                        48},
                                { Qt::Key_1,                        49},
                                { Qt::Key_2,                        50},
                                { Qt::Key_3,                        51},
                                { Qt::Key_4,                        52},
                                { Qt::Key_5,                        53},
                                { Qt::Key_6,                        54},
                                { Qt::Key_7,                        55},
                                { Qt::Key_8,                        56},
                                { Qt::Key_9,                        57},
                                { Qt::Key_Help,                     156},
                                { Qt::Key_F25,                      403},
                                { Qt::Key_F26,                      404},
                                { Qt::Key_F27,                      405},
                                { Qt::Key_F28,                      406},
                                { Qt::Key_AudioRewind,              412},
                                { Qt::Key_Stop,                     413},
                                { Qt::Key_Play,                     415},
                                { Qt::Key_MediaRecord,              416},
                                { Qt::Key_Forward,                  417},
                                { Qt::Key_KeyboardBrightnessUp,     427},
                                { Qt::Key_KeyboardBrightnessDown,   428},
                                { Qt::Key_VolumeUp,                 447},
                                { Qt::Key_VolumeDown,               448},
                                { Qt::Key_VolumeMute,               449},
                                { Qt::Key_Memo,                     457},
                                { Qt::Key_LaunchG,                  458},
                                { Qt::Key_News,                     459},
                                { Qt::Key_Subtitle,                 460},
                                { Qt::Key_Back,                     461},
                                { Qt::Key_Menu,                     462},
                                { KEY_GROUP_NUMERIC_KEYS,           5000},
                                { KEY_GROUP_COLOR_KEYS,             5001},
                                { KEY_GROUP_PLAYBACK_KEYS,          5002},
                                { KEY_GROUP_ARROW_KEYS,             5003}
                            };


/*******************Scriptable object class**********************************/

EVO_INITIALIZE_NP_CLASS(EvoKeyConfig, _npclass);

NPObject* EvoKeyConfig::Allocate(NPP, NPClass*)
{
    WK_ENTRY_DBG();
    EvoKeyConfig &obj = *new EvoKeyConfig();
    WK_EXIT_DBG();
    return &obj;
}

EvoKeyConfig::EvoKeyConfig()
{
    static bool s_identifiersInitialized = false;

    WK_ENTRY_DBG();

    if (!s_identifiersInitialized) {
        s_identifiersInitialized = true;
        NPN_GetLegacyStringIdentifiers(f_apluginPropertyIdentifierNames,
                        EVO_NPAPI_ARRAY_SIZE(f_apluginPropertyIdentifierNames),
                        f_pluginPropertyIdentifiers);
        NPN_GetLegacyStringIdentifiers(f_apluginMethodIdentifierNames,
                        NUM_METHOD_IDENTIFIERS, f_pluginMethodIdentifiers);
    }

    WK_EXIT_DBG();
}

EvoKeyConfig::~EvoKeyConfig()
{
    WK_ENTRY_DBG();
    keyConfigResetState();
    WK_EXIT_DBG();
}

bool EvoKeyConfig::hasProperty(NPIdentifier name)
{
    bool retValue = false;

    WK_ENTRY_DBG();

    WK_DBG(("NUM_PROPERTY_IDENTIFIERS : [%d]",EVO_NPAPI_ARRAY_SIZE(f_apluginPropertyIdentifierNames)));

    for (int idx = 0; idx < EVO_NPAPI_ARRAY_SIZE(f_apluginPropertyIdentifierNames); idx++) {
        if (name == f_pluginPropertyIdentifiers[idx]) {
            retValue = true;
            break;
        }
    }

    if (retValue == false) {
        WK_ERROR_DBG(("No match Return false"));
    }

    WK_EXIT_DBG();
    return retValue;
}

bool EvoKeyConfig::getProperty(NPIdentifier name, NPVariant* result)
{
    bool retValue = false;

    WK_ENTRY_DBG();

    for (int idx = 0; idx < EVO_NPAPI_ARRAY_SIZE(f_apluginPropertyIdentifierNames); idx++) {
        if (name == f_pluginPropertyIdentifiers[idx]) {
            retValue = true;
            INT32_TO_NPVARIANT(f_keyVal[idx].mapValue, *result);
            break;
        }
    }

    if (retValue == false) {
        WK_ERROR_DBG(("No match Return false"));
    }

    WK_EXIT_DBG();
    return retValue;
}

bool EvoKeyConfig::hasMethod(NPIdentifier name)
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

    if (retValue == false) {
        WK_ERROR_DBG(("No match Return false"));
    }

    WK_EXIT_DBG();
    return retValue;
}

bool EvoKeyConfig::invoke(NPIdentifier name, const NPVariant* args, uint32_t argCount,
                        NPVariant* result)
{
    bool retValue = false;

    WK_ENTRY_DBG();

    if (name == f_pluginMethodIdentifiers[METHODID_DEFAULTKEYHANDLING]) {
        retValue = defaultKeyHandling(args, argCount, result);
    } else if ((name == f_pluginMethodIdentifiers[METHODID_REGISTERKEYEVENTLIST])
               && (argCount > 0)) {
        retValue = registerKeyEventList(args, argCount, result);
    }

    WK_EXIT_DBG();
    return retValue;
}

bool EvoKeyConfig::defaultKeyHandling(const NPVariant* args, uint32_t argCount,
                                      NPVariant* result)
{
    bool retValue = true;

    WK_ENTRY_DBG();

    f_keyState = KEY_STATE_DEFAULT;
    memset(f_keyList, 0, EVO_NPAPI_ARRAY_SIZE(f_apluginPropertyIdentifierNames));
    f_keyListSize = 0;

    BOOLEAN_TO_NPVARIANT(true, *result);

    WK_EXIT_DBG();
    return retValue;
}

bool EvoKeyConfig::registerKeyEventList(const NPVariant* args, uint32_t argCount,
                                        NPVariant* result)
{
    bool retValue = true;
    int length = 0;

    if (!NPVARIANT_IS_NULL(args[0])) {
        NPObject* arrayObject = args->value.objectValue;
        NPVariant arrayLength;
        bool isLenValid = NPN_GetProperty(EvoLegacyPluginInstance::s_npp,
                    arrayObject, NPN_GetStringIdentifier("length"), &arrayLength);

        if (isLenValid) {
            length = static_cast<int>(arrayLength.value.doubleValue);
            WK_DBG(("arrayLength : [%d]", length));

            if (length > 0) {
                getArrayValue(length, arrayObject, result);
            } else {
                WK_ERROR_DBG(("arrayLength is zero"));
                defaultKeyHandling(0, 0, result);
                f_keyState = KEY_STATE_NULL;
            }
        } else {
            WK_ERROR_DBG(("Failed to get Length"));
            BOOLEAN_TO_NPVARIANT(false, *result);
        }
    } else {
        WK_DBG(("arguments are NULL"));
        defaultKeyHandling(0, 0, result);
        f_keyState = KEY_STATE_NULL;
    }

    return retValue;
}

void EvoKeyConfig::getArrayValue(int arrLength, NPObject* arrayObject,
                                 NPVariant* result)
{

    for (int loopCounter = 0; loopCounter < arrLength; loopCounter++) {
        NPVariant curValue;
        bool isArrValueValid = NPN_GetProperty(EvoLegacyPluginInstance::s_npp ,
                            arrayObject, NPN_GetIntIdentifier(loopCounter), &curValue);

        if (isArrValueValid) {
            int arrValue = static_cast<int>(curValue.value.doubleValue);
            f_keyList[loopCounter] = arrValue;
            f_keyListSize = loopCounter + 1;
        } else {
            WK_ERROR_DBG(("Failed to get Array value"));
            break;
        }
    }

    if (f_keyListSize == arrLength) {
        f_keyState = KEY_STATE_LIST;
        BOOLEAN_TO_NPVARIANT(true, *result);
    } else {
        BOOLEAN_TO_NPVARIANT(false, *result);
    }
}

void EvoKeyConfig::keyConfigResetState()
{
    f_keyState = KEY_STATE_DEFAULT;
    memset(f_keyList, 0, EVO_NPAPI_ARRAY_SIZE(f_apluginPropertyIdentifierNames));
    f_keyListSize = 0;
}

//Default Key List - Consumed by Default by the Webkit, Application can
//override the key list with custom list via plugin
//Non-Default Key List - Not consumed until the application explicitly
//registers for the key to be consumed

bool keyConfigSearchKeyFromList(int keyCode, bool isNonDefaultKey)
{
    bool isKeyFound  = false;
    int key = -1;

    WK_ENTRY_DBG();

    if (f_keyState == KEY_STATE_DEFAULT && isNonDefaultKey == false) {
        isKeyFound = true;
    } else if (f_keyState == KEY_STATE_NULL && isNonDefaultKey == false) {
        isKeyFound = false;
    } else {
        if (f_keyListSize > 0) {
            for (int loopIndex = 0; loopIndex < EVO_NPAPI_ARRAY_SIZE(f_apluginPropertyIdentifierNames);
                         loopIndex++) {
                if (keyCode == f_keyVal[loopIndex].qt_key) {
                    key = f_keyVal[loopIndex].mapValue;
                    break;
                }
            }

            if (key != -1) {
                isKeyFound = searchKeyFromTable(key);
            }
        }
    }

    WK_DBG(("isNonDefaultKey:[%d] isKeyFound:[%d]", isNonDefaultKey, isKeyFound));
    WK_EXIT_DBG();
    return isKeyFound;
}

static bool searchKeyFromTable(int mapKeyValue)
{
    bool keyFound = false;
    int keyGroup = KEY_GROUP_NONE;

    if (IS_NUMERIC_KEYS(mapKeyValue)) {
        keyGroup = KEY_GROUP_NUMERIC_KEYS;
    } else if (IS_ARROW_KEYS(mapKeyValue)) {
        keyGroup = KEY_GROUP_ARROW_KEYS;
    } else if (IS_COLOR_KEYS(mapKeyValue)) {
        keyGroup = KEY_GROUP_COLOR_KEYS;
    } else if (IS_PLAYBACK_KEYS(mapKeyValue)) {
        keyGroup = KEY_GROUP_PLAYBACK_KEYS;
    }

    for (int loopIndex = 0; loopIndex < f_keyListSize; loopIndex++) {
        if (mapKeyValue == f_keyList[loopIndex] || keyGroup == f_keyList[loopIndex]) {
            keyFound = true;
            break;
        }
    }

    return keyFound;
}


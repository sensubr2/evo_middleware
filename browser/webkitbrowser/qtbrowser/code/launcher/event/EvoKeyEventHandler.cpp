#include <stdio.h>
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
#include "wkengine.h"
#include "wkdebug.h"
#include "wkcommon.h"
#ifdef FEATURE_CMAF
#include "apiinit.h"
#include "apiplay.h"
#include "apigfx.h"
#include "apiofs.h"
#include "apirtc.h"
#include "apioig.h"
#include "apiprov.h"
#include "apierror.h"
#include "appmgr.h"
#endif
}


#include <QApplication>
#include <QKeyEvent>
#include <QWidget>
#include <QEvent>

#include "wkcfg.h"
#include "EvoKeyEventHandler.h"
#include "EvoUtils.h"
#include "EvoKeyConfigurator.h"
#include "wkengine.h"


#define WK_DBG(x) WK_EVENT_DBG(x)

#define IS_NUMERIC_KEYS(key)     (key >= 48 && key <= 58)? true:false
#define IS_ARROW_KEYS(key)        (key >= 37 && key <= 40)? true:false
#define IS_COLOR_KEYS(key)          (key >= 403 && key <= 406)? true:false
#define IS_PLAYBACK_KEYS(key)    (((key >= 412 && key <= 417) && key != 414) || key == 19)? true:false
#define MAX_KEY_LIST_SIZE           (100)
#define KEY_DEFAULT                      (0)


typedef enum _EvoKeyEventConfigState
{
    EvoKeyEventConfigState_Default = 0,
    EvoKeyEventConfigState_List,
    EvoKeyEventConfigState_Null
} EvoKeyEventConfigState;

typedef enum _EvoKeyEventGroup
{
    EvoKeyEventGroup_None = -1,
    EvoKeyEventGroup_NumericKeys = 5000,
    EvoKeyEventGroup_ColorKeys = 5001,
    EvoKeyEventGroup_PlaybackKeys = 5002,
    EvoKeyEventGroup_ArrowKeys = 5003
} EvoKeyEventGroup;

typedef struct _QtKeyMap
{
    int qtKey;
    int mapValue;
} QtKeyMap;

typedef struct _EvoKeyMap
{
    ULONG coreKey;
    Qt::Key  qtKey;
    int   unicode;
} EvoKeyMap;


#ifndef WEBKIT_DEFAULT_KEY_MAPPING
#define WEBKIT_DEFAULT_KEY_MAPPING                                          \
    {EV_IR_KEY_SELECT,                Qt::Key_Return,                  13},  \
    {EV_IR_KEY_CANCEL,                Qt::Key_Back,                    0},   \
    {EV_IR_KEY_UP,                    Qt::Key_Up,                      0},   \
    {EV_IR_KEY_DOWN,                  Qt::Key_Down,                    0},   \
    {EV_IR_KEY_LEFT,                  Qt::Key_Left,                    0},   \
    {EV_IR_KEY_RIGHT,                 Qt::Key_Right,                   0},   \
    {EV_IR_KEY_RED,                   Qt::Key_F25,                     0},   \
    {EV_IR_KEY_GREEN,                 Qt::Key_F26,                     0},   \
    {EV_IR_KEY_YELLOW,                Qt::Key_F27,                     0},   \
    {EV_IR_KEY_BLUE,                  Qt::Key_F28,                     0},   \
    {EV_IR_KEY_ZERO,                  Qt::Key_0,                       48},  \
    {EV_IR_KEY_ONE,                   Qt::Key_1,                       49},  \
    {EV_IR_KEY_TWO,                   Qt::Key_2,                       50},  \
    {EV_IR_KEY_THREE,                 Qt::Key_3,                       51},  \
    {EV_IR_KEY_FOUR,                  Qt::Key_4,                       52},  \
    {EV_IR_KEY_FIVE,                  Qt::Key_5,                       53},  \
    {EV_IR_KEY_SIX,                   Qt::Key_6,                       54},  \
    {EV_IR_KEY_SEVEN,                 Qt::Key_7,                       55},  \
    {EV_IR_KEY_EIGHT,                 Qt::Key_8,                       56},  \
    {EV_IR_KEY_NINE,                  Qt::Key_9,                       57},  \
    {EV_IR_KEY_PLAY,                  Qt::Key_Play,                    0},   \
    {EV_IR_KEY_PAUSE,                 Qt::Key_Pause,                   0},   \
    {EV_IR_KEY_STOP,                  Qt::Key_Stop,                    0},   \
    {EV_IR_KEY_RECORD,                Qt::Key_MediaRecord,             0},   \
    {EV_IR_KEY_FASTFORWARD,           Qt::Key_Forward,                 0},   \
    {EV_IR_KEY_REWIND,                Qt::Key_AudioRewind,             0},   \
    {EV_IR_KEY_MENU,                  Qt::Key_Menu,                    0},   \
    {EV_IR_KEY_INFO,                  Qt::Key_Memo,                    0},   \
    {EV_IR_KEY_CHANNEL_UP,            Qt::Key_KeyboardBrightnessUp,    0},   \
    {EV_IR_KEY_CHANNEL_DN,            Qt::Key_KeyboardBrightnessDown,  0},   \
    {EV_IR_KEY_VOLUME_UP,             Qt::Key_VolumeUp,                0},   \
    {EV_IR_KEY_VOLUME_DN,             Qt::Key_VolumeDown,              0},   \
    {EV_IR_KEY_GUIDE,                 Qt::Key_LaunchG,                 0},   \
    {EV_IR_KEY_MUTE,                  Qt::Key_VolumeMute,              0}
#endif

/*IMPORTANT NOTE : DO NOT MODIFY THE VALUES MAPPED TO KEYS. The values should be in sync with those
defined in ./webkit/Source/WebCore/platform/WindowsKeyboardCodes.h. Also check the mapped values
exposed to application via :
MH_VWS/src/platform/evo/server/src/service_provider/src/jspa/js/jspa_cmaf_key_event_codes.js*/
static QtKeyMap f_keyVal[] = {{ Qt::Key_Return,                     13},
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
                                { Qt::Key_Red,                      403},
                                { Qt::Key_Green,                    404},
                                { Qt::Key_Yellow,                   405},
                                { Qt::Key_Blue,                     406},
                                { Qt::Key_AudioRewind,              412},
                                { Qt::Key_MediaStop,                413},
                                { Qt::Key_Play,                     415},
                                { Qt::Key_MediaRecord,              416},
                                { Qt::Key_AudioForward,             417},
                                { Qt::Key_ChannelUp,                427},
                                { Qt::Key_ChannelDown,              428},
                                { Qt::Key_VolumeUp,                 447},
                                { Qt::Key_VolumeDown,               448},
                                { Qt::Key_VolumeMute,               449},
                                { Qt::Key_Memo,                     457},
                                { Qt::Key_LaunchG,                  458},
                                { Qt::Key_News,                     459},
                                { Qt::Key_Subtitle,                 460},
                                { Qt::Key_Back,                     461},
                                { Qt::Key_Menu,                     462},
                                { EvoKeyEventGroup_NumericKeys,     5000},
                                { EvoKeyEventGroup_ColorKeys,       5001},
                                { EvoKeyEventGroup_PlaybackKeys,    5002},
                                { EvoKeyEventGroup_ArrowKeys,       5003}
                            };

static bool searchKeyFromList(int keyCode, bool isNonDefaultKey);
static bool searchKeyFromTable(int mapKeyValue);
static STATUS searchKeyFromKeyMaps(ULONG keyCode,  Qt::Key *qtKey, int *unicode, bool *isNonDefaultKey);
static int f_keyList[MAX_KEY_LIST_SIZE] = {0};
static USHORT f_keyListSize = 0;
static EvoKeyEventConfigState f_keyState = EvoKeyEventConfigState_Default;

/* Default Key Map List */
static const EvoKeyMap f_defaultKeyMap[] = {WEBKIT_DEFAULT_KEY_MAPPING};
/* Non Default Key Map List */
static const EvoKeyMap f_nonDefaultKeyMap[] = {WEBKIT_CUSTOM_NON_DEFAULT_KEY_MAPPING};
static void exitIfNeeded(QKeyEvent& keyEvent);

EvoKeyEventHandler::EvoKeyEventHandler()
{
    // Register non primitive types with using qRegisterMetaType() so that Qt's Meta Object system can
    // able to queue the data, otherwise only direct call is possible.
    qRegisterMetaType<Qt::Key>("Qt::Key");
    qRegisterMetaType<QEvent::Type>("QEvent::Type");
    qRegisterMetaType<Qt::KeyboardModifiers>("Qt::KeyboardModifiers");    

    connect(this, SIGNAL(sendKeyEvent(Qt::Key, int, QEvent::Type, Qt::KeyboardModifiers)), this, SLOT(receiveKeyEvent(Qt::Key, int, QEvent::Type, Qt::KeyboardModifiers)));

    WK_DBG(("EvoKeyEventHandler Created"));
}

EvoKeyEventHandler::~EvoKeyEventHandler()
{
    WK_DBG(("EvoKeyEventHandler object destroyed."));
}

EvoKeyEventHandler& EvoKeyEventHandler::getInstance()
{
    static EvoKeyEventHandler& keyEventHandler = *new EvoKeyEventHandler();
    return keyEventHandler;
}

void EvoKeyEventHandler::receiveKeyEvent(Qt::Key key, int unicode, QEvent::Type type,  Qt::KeyboardModifiers modifiers)
{
    WK_DBG(("QT Keycode [%#x] Unicode [%d] QEvent::Type [%#x] KeyboardModifiers [%#x]", key, unicode, type, static_cast<unsigned>(modifiers)));

    // FIXME: Remove all these codes & use QWindowSystemInterface::handleKeyEvent(). It will take care
    // of sending events to active window & active widget.
    QWidget *focusWidget = QApplication::focusWidget();

/* TODO: After multi-app implementation, focus widget can be obtained easily from EvoViewManager.
   Till it is ready, this workaround will sufficient */
#ifdef ENABLE_QT5
    static QWidget *lastFocusedWidget;

    if (focusWidget) {
        lastFocusedWidget = focusWidget;
    } else {
        focusWidget = lastFocusedWidget;
        focusWidget->setFocus();
    }
#endif /* ENABLE_QT5 */

    if (focusWidget) {
        QString unicodeString = QString();
        if (unicode != 0) // Visible character
            unicodeString = QChar(unicode);

        QKeyEvent keyEvent(type, key, modifiers, unicodeString);
        QApplication::sendEvent(focusWidget, &keyEvent);
        WK_DBG(("Unicode string[%s] keyEvent.isAccepted[%d]",qPrintable(unicodeString), keyEvent.isAccepted()));

        // To Quit browser.
        exitIfNeeded(keyEvent);
    }
}

STATUS WKKEYEVENT_IsRegisteredKey(ULONG keyCode)
{
    USHORT      keyIndex;
    bool        isNonDefaultKey = false;
    Qt::Key     qtKey = Qt::Key_unknown;
    STATUS      status = STATUS_DEFER_DEFAULT;
    int         unicode = 0;

    WK_ENTRY_DBG();

    status = searchKeyFromKeyMaps(keyCode, &qtKey,&unicode,&isNonDefaultKey);
    if (status == OK) {
        bool isRegisteredKey;
        isRegisteredKey = searchKeyFromList(qtKey, isNonDefaultKey);
        if (!isRegisteredKey) {
            status = STATUS_DEFER_DEFAULT;
        }
    }

    WK_DBG(("keycode[%#x] is required[%d] ", keyCode, status == OK));
    WK_EXIT_DBG();
    return status;
}

STATUS WKKEYEVENT_Send(ULONG keyCode, KeyEventType type)
{
    STATUS status = STATUS_DEFER_DEFAULT;
    Qt::Key qtKey = Qt::Key_unknown;
    int     unicode = 0;
    bool isNonDefaultKey = false;

    WK_ENTRY_DBG();
    status = searchKeyFromKeyMaps(keyCode, &qtKey, &unicode, &isNonDefaultKey);
    if (qtKey != Qt::Key_unknown) {
        bool isRegisteredKey = true;
        // FIXME: what happens if multiple instance of browser presents?

        // As of today, we have all the keys as default, whereas NetFront has default
        // and non-default key list
        // Non-default key list will have key which are not given to application by
        // default, but given only if application registers for that key explicity
#ifdef FEATURE_WEBKIT_LEGACY_PLUGINS
        isRegisteredKey = keyConfigSearchKeyFromList(qtKey, isNonDefaultKey);
#else
        isRegisteredKey = searchKeyFromList(qtKey, isNonDefaultKey);
#endif
        if (isRegisteredKey) {
            Qt::KeyboardModifiers modifiers = Qt::NoModifier;
            if ((keyCode & EV_FP_KEY_MASK) == EV_FP_KEY) {
                modifiers |= Qt::KeypadModifier; // Front Panel key
            }
            emit EvoKeyEventHandler::getInstance().sendKeyEvent(qtKey, unicode,
                                          type == KEY_RELEASE ? QEvent::KeyRelease: QEvent::KeyPress, modifiers);
        } else {
            status = STATUS_DEFER_DEFAULT;
        }
    }

    WK_DBG(("keyCode[%#x] type[%d] isConsumed[%d]", keyCode, type, status == OK));
    WK_EXIT_DBG();
    return status;
}

static void exitIfNeeded(QKeyEvent& keyEvent)
{
    // Exit from browser if backspace key is not used by browser. If backspace key is used for
    // navigation with in the page(history count is 1) then web application should call preventDefault()
    // on keyevent to avoid the default action (which is exit here!!).
    if (QEvent::KeyPress == keyEvent.type() && !keyEvent.isAccepted()
            && (Qt::Key_Backspace == keyEvent.key() || Qt::Key_Back == keyEvent.key())) {
        WK_DBG(("Back key default action: Exit Browser"));
        keyEvent.setAccepted(true);
        WKENGINIT_Exit(WK_EXIT_STATE_CURRENT);
    }
}

void WKKEYEVENT_ResetConfigState(void)
{
    WK_ENTRY_DBG();
    f_keyState = EvoKeyEventConfigState_Default;
    memset(f_keyList, 0, MAX_KEY_LIST_SIZE);
    f_keyListSize = 0;
    WK_EXIT_DBG();
}


//Default Key List - Consumed by Default by the Webkit, Application can
//override the key list with custom list via plugin
//Non-Default Key List - Not consumed until the application explicitly
//registers for the key to be consumed

static bool searchKeyFromList(int keyCode, bool isNonDefaultKey)
{
    bool isKeyFound  = false;
    int key = -1;

    WK_ENTRY_DBG();
#ifdef FEATURE_ENABLE_CUSTOM_CONFIG_KEY_TO_OVERRIDE_KEY_LIST
    if (f_keyState == EvoKeyEventConfigState_Default && isNonDefaultKey == false) {
#else
    if (((f_keyState == EvoKeyEventConfigState_Default) || (f_keyState == EvoKeyEventConfigState_List) ) && isNonDefaultKey == false) {
#endif
        isKeyFound = true;
    } else if (f_keyState == EvoKeyEventConfigState_Null && isNonDefaultKey == false) {
        isKeyFound = false;
    } else {
        if (f_keyListSize > 0) {
            for (int loopIndex = 0; loopIndex < EVO_UTIL_ARRAY_SIZE(f_keyVal); loopIndex++) {
                if (keyCode == f_keyVal[loopIndex].qtKey) {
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
    int keyGroup = EvoKeyEventGroup_None;

    if (IS_NUMERIC_KEYS(mapKeyValue)) {
        keyGroup = EvoKeyEventGroup_NumericKeys;
    } else if (IS_ARROW_KEYS(mapKeyValue)) {
        keyGroup = EvoKeyEventGroup_ArrowKeys;
    } else if (IS_COLOR_KEYS(mapKeyValue)) {
        keyGroup = EvoKeyEventGroup_ColorKeys;
    } else if (IS_PLAYBACK_KEYS(mapKeyValue)) {
        keyGroup = EvoKeyEventGroup_PlaybackKeys;
    }

    for (int loopIndex = 0; loopIndex < f_keyListSize; loopIndex++) {
        if (mapKeyValue == f_keyList[loopIndex] || keyGroup == f_keyList[loopIndex]) {
            keyFound = true;
            break;
        }
    }

    return keyFound;
}

static STATUS searchKeyFromKeyMaps(ULONG keyCode,  Qt::Key *qtKey, int *unicode, bool *isNonDefaultKey)
{
    USHORT keyIndex;
    STATUS status = STATUS_DEFER_DEFAULT;

    do{
        if(qtKey == NULL || unicode == NULL || isNonDefaultKey == NULL){
            WK_ERROR_DBG(("Null params"));
            break;
        }

        if (f_keyState != EvoKeyEventConfigState_Default) {
            for (keyIndex = 0; keyIndex < EVO_UTIL_ARRAY_SIZE(f_nonDefaultKeyMap); keyIndex++) {
                if (f_nonDefaultKeyMap[keyIndex].coreKey == keyCode) {
                    *qtKey = f_nonDefaultKeyMap[keyIndex].qtKey;
                    *unicode = f_nonDefaultKeyMap[keyIndex].unicode;
                    *isNonDefaultKey = true;
                    status = OK;
                    WK_DBG(("Non Default QtKey[%#x] unicode[%d]", qtKey, unicode));
                    break;
                }
            }
        }

        if (status == STATUS_DEFER_DEFAULT) {
            for (keyIndex = 0; keyIndex < EVO_UTIL_ARRAY_SIZE(f_defaultKeyMap); keyIndex ++) {
                if (f_defaultKeyMap[keyIndex].coreKey == keyCode) {
                    *qtKey = f_defaultKeyMap[keyIndex].qtKey;
                    *unicode = f_defaultKeyMap[keyIndex].unicode;
                    status = OK;
                    WK_DBG(("Default QtKey[%#x] unicode[%d]", qtKey, unicode));
                    break;
                }
            }
        }
    }while(0);

    return status;
}


#ifdef FEATURE_CMAF
STATUS WKKEYEVENT_ConfigureKeysHandler(void *configureKeys)
{
    STATUS status = ERROR;
    UBYTE keyIndex;

    WK_ENTRY_DBG();

    if (configureKeys) {
        status = OK;
        APPMGR_CONFIGURE_KEYS_PARAMS *configure_Keys = (APPMGR_CONFIGURE_KEYS_PARAMS*)configureKeys;
        /* NOTE: The package_id and application_id fields are not used */
        WK_DBG(("WKKEYEVENT_ConfigureKeysHandler::pkgId:%p appId:%p keys_count:%d keys_list:%p",
                configure_Keys->package_id, configure_Keys->application_id,
                configure_Keys->keys_count, configure_Keys->keys_list));

        if (configure_Keys->keys_count == 0){
            /* EvoKeyEventConfigState_Null state allows no keys posted to app including
            standard numeric and arrows */
            WK_DBG(("WKKEYEVENT_ConfigureKeysHandler: set state:EvoKeyEventConfigState_Null"));
            memset(f_keyList, 0, MAX_KEY_LIST_SIZE);
            f_keyListSize = 0;
            f_keyState = EvoKeyEventConfigState_Null;
        }
        else if (configure_Keys->keys_count == 1 &&
                configure_Keys->keys_list[0] == KEY_DEFAULT)
                /* Refer CMAF APIs document for KEY_DEFAULT key mapping */{
            /* Reset to default state i.e, statically configured keys will posted to html app */
            WK_DBG(("WKKEYEVENT_configure_KeysHandler: set state:KEY_EVENT_DEFAULT"));
            WKKEYEVENT_ResetConfigState();
        }
        else {
            /* Dynamically configured keys only posted to app and overrides the static configure keys list*/
            memset(f_keyList, 0, MAX_KEY_LIST_SIZE);
            for (keyIndex = 0;
                (keyIndex < configure_Keys->keys_count) && (keyIndex< MAX_KEY_LIST_SIZE); keyIndex++){
                f_keyList[keyIndex] = configure_Keys->keys_list[keyIndex];
                WK_DBG(("WKKEYEVENT_ConfigureKeysHandler: keys[%d]:%d",
                        keyIndex, f_keyList[keyIndex]));
            }
            WK_DBG(("WKKEYEVENT_ConfigureKeysHandler: set state:EvoKeyEventConfigState_List"));
            f_keyListSize = keyIndex;
            f_keyState = EvoKeyEventConfigState_List;
        }
    }
    else {
        WK_ERROR_DBG(("WKKEYEVENT_ConfigureKeysHandler: configureKeys is null"));
    }

    WK_DBG(("WKKEYEVENT_ConfigureKeysHandler: status:%d", status));

    WK_EXIT_DBG();
    return status;
}

#endif /* FEATURE_CMAF */


#include "moc_EvoKeyEventHandler.cpp"

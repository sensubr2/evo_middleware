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
#include "wkcommon.h"
#include "wkengine.h"
#include "wkdebug.h"
}

#include <QLatin1String>
#include <QGenericPluginFactory>
#include "browserconfig.h"
#include "EvoDeviceEventHandler.h"

#define WK_DBG(x) WK_EVENT_DBG(x)

#define WEBKIT_BROWSER_DEVICE_NAME_PATH                  "/dev/input/event"
#define WEBKIT_BROWSER_MOUSE_PLUGIN_NAME                 "LinuxInputMouse:"
#define WEBKIT_BROWSER_KEYBOARD_PLUGIN_NAME              "LinuxInputKeyboard:"
#define WEBKIT_BROWSER_KEYBOARD_DEVICE_PROTOCOL          1
#define WEBKIT_BROWSER_MOUSE_DEVICE_PROTOCOL             2
#define WEBKIT_BROWSER_HID_DEVICE_CLASS                  3
#define WEBKIT_BROWSER_MAX_PLUGIN_NAME_AND_PARAMETER_LENGTH  128

EvoDeviceEventHandler::EvoDeviceEventHandler()
{
    /* Custom signal slot for sending Device Notification from QT Context */
    connect(this, SIGNAL(sigPostDeviceNotification(ulong, QString, ulong)),
            this, SLOT(slotReceiveDeviceNotification(ulong, QString, ulong)));
    WK_DBG(("EvoDeviceEventHandler Created"));
}

EvoDeviceEventHandler::~EvoDeviceEventHandler()
{
    WK_DBG(("EvoDeviceEventHandler object destroyed."));
}

EvoDeviceEventHandler& EvoDeviceEventHandler::getInstance()
{
    static EvoDeviceEventHandler& deviceEventHandler = *new EvoDeviceEventHandler();
    return deviceEventHandler;
}

int EvoDeviceEventHandler::deviceNotification(ulong protocol,
                                              unsigned char *deviceName,
                                              ulong eventType)
{
    int retVal = 0;
    QString str(QLatin1String(reinterpret_cast<const char*>(deviceName)));

    WK_ENTRY_DBG();

    if (str.contains(QLatin1String(WEBKIT_BROWSER_DEVICE_NAME_PATH))) {
        sigPostDeviceNotification(protocol, str, eventType);
    } else {
        WK_ERROR_DBG(("deviceNotification() is called device name is wrong"));
    }

    WK_EXIT_DBG();

    return retVal;
}

/* slot implementation to DeviceNotification the browser */
void EvoDeviceEventHandler::slotReceiveDeviceNotification(ulong protocol,
                                                          QString deviceName,
                                                          ulong eventType)
{
    QString str;
    WK_ENTRY_DBG();

    if (protocol == WEBKIT_BROWSER_MOUSE_DEVICE_PROTOCOL) {
        str = QLatin1String(WEBKIT_BROWSER_MOUSE_PLUGIN_NAME) + deviceName;

    } else if (protocol == WEBKIT_BROWSER_KEYBOARD_DEVICE_PROTOCOL) {
        str = QLatin1String(WEBKIT_BROWSER_KEYBOARD_PLUGIN_NAME) + deviceName;
    }

    WK_DBG(("str is null:%d str:%s", str.isNull(), qPrintable(str)));

    if (!str.isNull()) {
        loadOrUnloadPluginBasedOnParam(str, eventType);
    } else {
        WK_ERROR_DBG(("slotReceiveDeviceNotification() str is not filled"));
    }

    WK_EXIT_DBG();
}

void EvoDeviceEventHandler::loadPlugins()
{
    QStringList list = getAvailablePluginsDeviceName();

    WK_ENTRY_DBG();

    foreach (const QString &str, list) {
        WK_DBG(("loadPlugins pluginParam: %s", qPrintable(str)));
        loadOrUnloadPluginBasedOnParam(str,  EV_PNP_DEVICE_ATTACH);
    }

    WK_EXIT_DBG();
}

void EvoDeviceEventHandler::unloadPlugins()
{
    QMap<ulong, QObject*> ::iterator mapIterator;

    for (mapIterator = m_pluginMapObjects.begin();
         mapIterator !=  m_pluginMapObjects.end(); ++mapIterator) {
        delete mapIterator.value();
    }

    m_pluginMapObjects.clear();
}

QStringList EvoDeviceEventHandler::getAvailablePluginsDeviceName() const
{
    QStringList list;
    APPMGR_HID_DEVICE_INFO hid_dev_info[APPMGR_MAX_HID_DEVICE];
    USHORT num_of_device = APPMGR_MAX_HID_DEVICE;

    memset(hid_dev_info, 0, (APPMGR_MAX_HID_DEVICE*sizeof(APPMGR_HID_DEVICE_INFO)));

    APPMGRGetHIDDeviceInfo(hid_dev_info, &num_of_device);

    WK_DBG(("Num_of_device: %d", num_of_device));

    for (int loopCounter = 0; loopCounter < num_of_device; loopCounter++) {
        WK_DBG(("Devclass: %ld Protocol: %ld deviceName: %s",
                 hid_dev_info[loopCounter].device_class,
                 hid_dev_info[loopCounter].protocol,
                 hid_dev_info[loopCounter].device_name));

        if (hid_dev_info[loopCounter].device_class == WEBKIT_BROWSER_HID_DEVICE_CLASS &&
            hid_dev_info[loopCounter].protocol == WEBKIT_BROWSER_MOUSE_DEVICE_PROTOCOL) {

            list << (QLatin1String(WEBKIT_BROWSER_MOUSE_PLUGIN_NAME) +
                        QLatin1String(reinterpret_cast<const char*>(hid_dev_info[loopCounter].device_name)));

        } else if (hid_dev_info[loopCounter].device_class == WEBKIT_BROWSER_HID_DEVICE_CLASS &&
                   hid_dev_info[loopCounter].protocol == WEBKIT_BROWSER_KEYBOARD_DEVICE_PROTOCOL) {

            list << (QLatin1String(WEBKIT_BROWSER_KEYBOARD_PLUGIN_NAME) +
                        QLatin1String(reinterpret_cast<const char*>(hid_dev_info[loopCounter].device_name)));

        }
    }

    return list;
}

void EvoDeviceEventHandler::loadOrUnloadPluginBasedOnParam(QString pluginParam, ulong deviceActionType)
{
    bool pluginStatus = false;
    ulong protocolVaule = 0;

    WK_ENTRY_DBG();

    WK_DBG(("pluginParam: %s deviceActionType:%ld", qPrintable(pluginParam), deviceActionType));

    if (EV_PNP_DEVICE_ATTACH == deviceActionType) {
        if (BrowserConfig::shared().isCursorKeyHandlingEnabled() &&
            pluginParam.contains(QLatin1String(WEBKIT_BROWSER_MOUSE_PLUGIN_NAME)) &&
            pluginParam.contains(QLatin1String(WEBKIT_BROWSER_DEVICE_NAME_PATH)) &&
            (!m_pluginMapObjects.contains(WEBKIT_BROWSER_MOUSE_DEVICE_PROTOCOL))) {

            WK_DBG(("Loading Mouse plugin"));
            pluginStatus = true;
            protocolVaule = WEBKIT_BROWSER_MOUSE_DEVICE_PROTOCOL;
        }

        if (BrowserConfig::shared().isKeyboardKeyHandlingEnabled() &&
            pluginParam.contains(QLatin1String(WEBKIT_BROWSER_KEYBOARD_PLUGIN_NAME)) &&
            pluginParam.contains(QLatin1String(WEBKIT_BROWSER_DEVICE_NAME_PATH)) &&
            (!m_pluginMapObjects.contains(WEBKIT_BROWSER_KEYBOARD_DEVICE_PROTOCOL))) {

            WK_DBG(("Loading Keyboard plugin"));
            pluginStatus = true;
            protocolVaule = WEBKIT_BROWSER_KEYBOARD_DEVICE_PROTOCOL;
        }

        WK_DBG(("pluginStatus: %d", pluginStatus));

        if (pluginStatus) {
            int colonPos = pluginParam.indexOf(QLatin1Char(':'));
            if (colonPos > 0) {
                QObject *plugin = QGenericPluginFactory::create(pluginParam.mid(0, colonPos),
                                                                pluginParam.mid(colonPos+1));
                WK_DBG(("plugin <%s> <%s>",
                            qPrintable(pluginParam.mid(0, colonPos)),
                            qPrintable(pluginParam.mid(colonPos+1))));

                m_pluginMapObjects.insert(protocolVaule, plugin);
            }
        }
    } else if (EV_PNP_DEVICE_DETACH == deviceActionType) {

        if (pluginParam.contains(QLatin1String(WEBKIT_BROWSER_MOUSE_PLUGIN_NAME)) &&
            m_pluginMapObjects.contains(WEBKIT_BROWSER_MOUSE_DEVICE_PROTOCOL)) {
            delete m_pluginMapObjects.value(WEBKIT_BROWSER_MOUSE_DEVICE_PROTOCOL);
            m_pluginMapObjects.remove(WEBKIT_BROWSER_MOUSE_DEVICE_PROTOCOL);
            WK_DBG(("removing Mouse plugin"));
        }

        if (pluginParam.contains(QLatin1String(WEBKIT_BROWSER_KEYBOARD_PLUGIN_NAME)) &&
            m_pluginMapObjects.contains(WEBKIT_BROWSER_KEYBOARD_DEVICE_PROTOCOL)) {
            delete m_pluginMapObjects.value(WEBKIT_BROWSER_KEYBOARD_DEVICE_PROTOCOL);
            m_pluginMapObjects.remove(WEBKIT_BROWSER_KEYBOARD_DEVICE_PROTOCOL);
            WK_DBG(("removing Keyboard plugin"));
        }

        WK_DBG(("NoofItems available:%d", m_pluginMapObjects.count()));
    }

    WK_EXIT_DBG();
}

STATUS WKDEVICE_EventSend(ULONG protocol, UBYTE* deviceName, ULONG eventType)
{
    EvoDeviceEventHandler::getInstance().deviceNotification(protocol, deviceName, eventType);
    return OK;
}

#include "moc_EvoDeviceEventHandler.cpp"

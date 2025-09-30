/**
* Copyright (c) Synamedia Limited 2019
*
* P R O P R I E T A R Y & C O N F I D E N T I A L
*
* The copyright of this code and related documentation together with
* any other associated intellectual property rights are vested in
* Synamedia Limited and may not be used except in accordance with the terms
* of the licence that you have entered into with Synamedia Limited.
* Use of this material without an express license from Synamedia Limited
* shall be an infringement of copyright and any other intellectual
* property rights that may be incorporated with this material.
*/

/**
* ==================
* SettingsAndSystemStatusInterface.cpp
* ==================
* @brief  This File receives Settings and System status through DBUS, sent by NSClient.
 *        The notifications are in JSON format so parsing will be done here and.
 *        Since AFM(Application Framework Manager) demands the notification to be in 8bit
 *        string format, so that it can read easily and take decision based on notification state.
*/

#include "cmaflogger.h"
#include "AFMOsUtils.h"
#include "AFMUtils.h"
#include "AFMConfigDefs.h"
#include "SettingsAndSystemStatusInterface.h"
#include "SettingsAndSystemStatusParser.h"
#include "SettingsAndSystemStatusJSONFields.h"
#include "SettingsAndSystemStatusUtils.h"
#include "AFMConfiguration.h"
#include "AFMRPCClient.h"
#include <QJsonObject>
#include "safe_lib.h"

namespace cmaf_appframeworkmgr{
#define NOTIFICATIONS_DBUS_NAME "com.cisco.notification"
#define AFM_SPECIFIC_NOTIFICATIONS_DBUS_NAME "com.cisco.notification.AFM"
#define MEMSET_0(x) memset_s(&x, sizeof(x), 0, sizeof(x));
#define DELETE_NOTIFICATION_INSTANCE(x) if(x) { delete x; x = NULL; }
/**
  * @brief PRESENTATION_NOTIFICATION_PATH, defines Presentation notification path
  */
#define PRESENTATION_NOTIFICATION_PATH "/PresentationNotification"
/**
  * @brief BROADCAST_DATA_NOTIFICATION_PATH, defines BroadcastData notification path
  */
#define BROADCAST_DATA_NOTIFICATION_PATH "/BroadcastDataNotification"
/**
  * @brief TDT_UPDATE_NOTIFICATION_PATH, defines TdtUpdate notification path
  */
#define TDT_UPDATE_NOTIFICATION_PATH "/TdtUpdateNotification"
/**
  * @brief TOT_UPDATE_NOTIFICATION_PATH, defines TdtUpdate notification path
  */
#define TOT_UPDATE_NOTIFICATION_PATH "/TotUpdateNotification"
/**
  * @brief RECORD_STATUS_NOTIFICATION_PATH, defines RecordStatus notification path
  */
#define RECORD_STATUS_NOTIFICATION_PATH "/RecordStatusNotification"
/**
  * @brief CA_NOTIFICATION_PATH, defines CA notification path
  */
#define CA_NOTIFICATION_PATH "/CANotification"
/**
  * @brief CONFLICT_NOTIFICATION_PATH, defines Conflict notification path
  */
#define CONFLICT_NOTIFICATION_PATH "/ConflictNotification"
/**
  * @brief INTERACTIVE_NOTIFICATION_PATH, defines Interactive notification path
  */
#define INTERACTIVE_NOTIFICATION_PATH "/InteractiveNotification"
/**
  * @brief MEDIAGATEWAY_NOTIFICATION_PATH, defines MediaGateway notification path
  */
#define MEDIAGATEWAY_NOTIFICATION_PATH "/MediaGatewayNotification"
/**
  * @brief WIFI_NOTIFICATION_PATH, defines Wifi notification path
  */
#define WIFI_NOTIFICATION_PATH "/WifiNotification"
/**
  * @brief NETWORK_NOTIFICATION_PATH, defines Network notification path
  */
#define NETWORK_NOTIFICATION_PATH "/NetworkNotification"
/**
  * @brief NWM_NOTIFICATION_PATH, defines NWM notification path
  */
#define NWM_NOTIFICATION_PATH "/NWMNotification"
/**
  * @brief DEVICE_INFO_NOTIFICATION_PATH, defines DeviceInfo notification path
  */
#define DEVICE_INFO_NOTIFICATION_PATH "/DeviceInfoNotification"
/**
  * @brief PING_STATUS_NOTIFICATION_PATH, defines PingStatus notification path
  */
#define PING_STATUS_NOTIFICATION_PATH "/PingStatusNotification"
/**
  * @brief AUTO_STANDBY_NOTIFICATION_PATH, defines AutoStandby notification path
  */
#define AUTO_STANDBY_NOTIFICATION_PATH "/AutoStandbyNotification"
/**
  * @brief BLUETOOTH_NOTIFICATION_PATH, defines Bluetooth notification path
  */
#define BLUETOOTH_NOTIFICATION_PATH "/BluetoothNotification"
/**
  * @brief SIGNAL_QUALITY_NOTIFICATION_PATH, defines SignalQuality notification path
  */
#define SIGNAL_QUALITY_NOTIFICATION_PATH "/SignalQualityNotification"
/**
  * @brief SIGNAL_STATUS_NOTIFICATION_PATH, defines SignalStatus notification path
  */
#define SIGNAL_STATUS_NOTIFICATION_PATH "/SignalStatusNotification"
/**
  * @brief MGW_SYS_STATE_NOTIFICATION_PATH, defines MGWSysState notification path
  */
#define MGW_SYS_STATE_NOTIFICATION_PATH "/MGWSysStateNotification"
/**
  * @brief DEVICE_THERMAL_STATE_NOTIFICATION_PATH, defines DeviceThermalState notification path
  */
#define DEVICE_THERMAL_STATE_NOTIFICATION_PATH "/DeviceThermalStateNotification"
/**
  * @brief CA_SYSTEM_NOTIFICATION_PATH, defines CASystem notification path
  */
#define CA_SYSTEM_NOTIFICATION_PATH "/CASystemNotification"
/**
  * @brief SYSTEM_STATE_NOTIFICATION_PATH, defines SystemState notification path
  */
#define SYSTEM_STATE_NOTIFICATION_PATH "/SystemStateNotification"
/**
  * @brief STORAGE_DEVICE_STATUS_NOTIFICATION_PATH, defines StorageDeviceStatus notification path
  */
#define STORAGE_DEVICE_STATUS_NOTIFICATION_PATH "/StorageDeviceStatusNotification"
/**
  * @brief DEVICECONNECTIONSTATUS_NOTIFICATION_PATH, defines DeviceConnectionStatus notification path
  */
#define DEVICE_CONNECTION_STATUS_NOTIFICATION_PATH "/DeviceConnectionStatusNotification"
/**
  * @brief SETTINGS_NOTIFICATION_PATH, defines Settings notification path
  */
#define SETTINGS_NOTIFICATION_PATH "/SettingsNotification"
/**
  * @brief REMINDER_NOTIFICATION_PATH, defines Reminder notification path
  */
#define REMINDER_NOTIFICATION_PATH "/ReminderNotification"
/**
  * @brief PROVISION_STATUS_EVENT_NOTIFICATION_PATH , defines ProvisioningAppStatus notification path
  */
#define PROVISION_STATUS_EVENT_NOTIFICATION_PATH "/ProvisionStatusEventNotification"

/**
  * @brief CUSTOMER_INFO_NOTIFICATION_PATH , defines customer info notification path
  */
#define CUSTOMER_INFO_NOTIFICATION_PATH "/CustomerInfoNotification"

static NotificationPresentationNotifierInterface* presentationNotifierInstance = NULL;
static NotificationBroadcastDataNotifierInterface* broadcastDataNotifierInstance = NULL;
static NotificationTdtUpdateNotifierInterface* tdtUpdateNotifierInstance = NULL;
static NotificationTotUpdateNotifierInterface* totUpdateNotifierInstance = NULL;
static NotificationRecordStatusNotifierInterface* recordStatusNotifierInstance = NULL;
static NotificationCANotifierInterface* caNotifierInstance = NULL;
static NotificationConflictNotifierInterface* conflictNotifierInstance = NULL;
static NotificationInteractiveNotifierInterface* interactiveNotifierInstance = NULL;
static NotificationMediaGatewayNotifierInterface* mediaGatewayNotifierInstance = NULL;
static NotificationWifiNotifierInterface* wifiNotifierInstance = NULL;
static NotificationNetworkNotifierInterface* networkNotifierInstance = NULL;
static NotificationNWMNotifierInterface* NWMNotifierInstance = NULL;
static NotificationDeviceInfoNotifierInterface* DeviceInfoNotifierInstance = NULL;
static NotificationPingStatusNotifierInterface* PingStatusNotifierInstance = NULL;
static NotificationAutoStandbyNotifierInterface* AutoStandbyNotifierInstance = NULL;
static NotificationBluetoothNotifierInterface* BluetoothNotifierInstance = NULL;
static NotificationSignalQualityNotifierInterface* signalQualityNotifierInstance = NULL;
static NotificationSignalStatusNotifierInterface* signalStatusNotifierInstance = NULL;
static NotificationMGWSysStateNotifierInterface* MGWSysStateNotifierInstance = NULL;
static NotificationDeviceThermalStateNotifierInterface* DeviceThermalStateNotifierInstance = NULL;
static NotificationCASystemNotifierInterface* caSystemNotifierInstance = NULL;
static NotificationSystemStateNotifierInterface* SystemStateNotifierInstance = NULL;
static NotificationStorageDeviceStatusNotifierInterface* StorageDeviceStatusNotifierInstance = NULL;
static NotificationDeviceConnectionStatusNotifierInterface* DeviceConnectionStatusNotifierInstance = NULL;
static NotificationAFMSettingsNotifierInterface* SettingsNotifierInstance = NULL;
static NotificationReminderEventNotifierInterface* ReminderNotifierInstance = NULL;
static NotificationProvisionStatusNotifierInterface* ProvisionStatusNotifierInstance = NULL;
static NotificationCustomerInfoNotifierInterface* CustomerInfoNotifierInstance = NULL;

SettingsAndSystemStatusInterface::SettingsAndSystemStatusInterface()
{
    memset(&m_sysStatusNotifyInfo, 0, sizeof(tAFM_SysStateNotifyInfo));
    m_osUtilsInstance = NULL;
    m_sysStatusNotifyList.clear();
    memset(m_notificationPriority, 0, sizeof(m_notificationPriority));
    m_settingsList = QStringList();
}

SettingsAndSystemStatusInterface::~SettingsAndSystemStatusInterface()
{
}
/*
* @brief init() 1.Creates an instance of common OS utility functionality to access Message Queue
*                 that is accessible across Application Framework Manager Interfaces / Modules.
*               2.Establishes connection for the given System Notification list to
*                 the DBUS = "com.cisco.notification".
* @param sysStatusNotifyList - list of System Status Notifications AFM needs/has to handle.
* @param settingsList - list of System settings Notifications AFM handles.
* @param isProvisionSupported - whether App Provision supported or not.
* @return Returns AFM_STATUS_SUCCESS on Success & AFM_STATUS_FAILED on failure.
*/
eAFM_Status SettingsAndSystemStatusInterface::init (QList<int> sysStatusNotifyList,
                                                        QStringList settingsList,
                                                        bool isProvisionSupported)
{
    eAFM_Status status = AFM_STATUS_SUCCESS;

    do
    {
        status = setupOSUtils();
        if(status != AFM_STATUS_SUCCESS)
        {
            qWarning() <<"SettingsAndSystemStatusInterface::setupOSUtils: FAILED ..!!";
            break;
        }
        this->m_sysStatusNotifyList = sysStatusNotifyList;
        status = setupDBusConnection(sysStatusNotifyList);
        if(status != AFM_STATUS_SUCCESS)
        {
            qWarning() <<"SettingsAndSystemStatusInterface::setupDBusConnection: FAILED ..!!";
            break;
        }
        resetNotificationSendingPriorityToDefault();
        /* Initialize the settings */
        status = initSettings(settingsList);
        if(status != AFM_STATUS_SUCCESS)
        {
             qWarning() <<"SettingsAndSystemStatusInterface::initSettings: FAILED ..!!";
             break;
        }
        if(isProvisionSupported == true)
        {
            status = setupProvisionInfoDBusConnection();
            if(status != AFM_STATUS_SUCCESS)
            {
                qWarning() <<"SettingsAndSystemStatusInterface::setupProvisionInfoDBusConnection: FAILED ..!!";
                break;
            }
        }
    }while(0);
    if (status == AFM_STATUS_FAILED)
    {
         freeNotificationResource();
    }
    return status;
}

/*
* @brief initSettings - Initializes the settings list
* @param settingsList - list of System Settings List.
* @return Returns AFM_STATUS_SUCCESS on Success & AFM_STATUS_FAILED on failure.
*/
eAFM_Status SettingsAndSystemStatusInterface::initSettings (QStringList settingsList)
{
    eAFM_Status status = AFM_STATUS_SUCCESS;

    qInfo() <<"SettingsAndSystemStatusInterface::initSettings: Entry ..!!";;

    this->m_settingsList = settingsList;

    QObject::connect(getSettingsNotifierInstance(), SIGNAL(settingsChanged(QString)), this, SLOT(onSettingsChanged(QString)));
    QObject::connect(getSettingsNotifierInstance(), SIGNAL(settingsInitialized(QString)), this, SLOT(onSettingsInitialized(QString)));

    return status;
}
/*
* @brief term() Free all resources
* @return Returns AFM_STATUS_SUCCESS
*/
eAFM_Status SettingsAndSystemStatusInterface::term (void)
{
    eAFM_Status status = AFM_STATUS_SUCCESS;
    freeNotificationResource();
    status = termSettings();
    return status;
}

/*
* @brief freeNotificationResource() Free all resources
*                                       1. free common OS utility instance.
*                                       2. Disconnect Notification Instance with DBUS.
*                                       3. free those instances.
*                                       4. clear sysStatusNotifyList
*/
void SettingsAndSystemStatusInterface::freeNotificationResource(void)
{
    delete m_osUtilsInstance;
    m_osUtilsInstance = NULL;
    disconnectInstanceWithDBUSConnection();
    freeDBUSConnectionInstance();
    m_sysStatusNotifyList.clear();
}

/*
* @brief termSettings() Free all settings resources
* @return Returns AFM_STATUS_SUCCESS
*/
eAFM_Status SettingsAndSystemStatusInterface::termSettings (void)
{
    eAFM_Status status = AFM_STATUS_SUCCESS;
    m_settingsList.clear();

    if (SettingsNotifierInstance != NULL)
    {
         QObject::disconnect(SettingsNotifierInstance, NULL, NULL, NULL);
         DELETE_NOTIFICATION_INSTANCE(SettingsNotifierInstance);
    }

    return status;
}

/*
* @brief setupOSUtils() 1.Creates an instance of common OS utility functionality to access Message Queue
*                         that is accessible across Application Framework Manager Interfaces / Modules.
*                         Since Notification messsage needs to be posted to AFM task.
* @return Returns AFM_STATUS_SUCCESS on Success & AFM_STATUS_FAILED on failure.
*/
eAFM_Status SettingsAndSystemStatusInterface::setupOSUtils(void)
{
    eAFM_Status status = AFM_STATUS_SUCCESS;
    if(m_osUtilsInstance == NULL)
    {
        m_osUtilsInstance = new AFMOsUtils();
        if (NULL == m_osUtilsInstance)
        {
            status = AFM_STATUS_FAILED;
            qWarning() <<"setupOSUtils(): init: Failed to Create System Util Instance";
        }
        else
        {
            qWarning() <<"setupOSUtils(): init: Sucess to Create System Util Instance";
        }
    }
    return status;
}

/*
* @brief setupDBusConnection() Establishes connection for the given System Notification list to
*                               the DBUS = "com.cisco.notification".
* @param sysStatusNotifyList - list of System Status Notifications AFM needs/has to handle.
*/
eAFM_Status SettingsAndSystemStatusInterface::setupDBusConnection(QList<int> sysStatusNotifyList)
{
    eAFM_Status status = AFM_STATUS_SUCCESS;
    qInfo() << "SettingsAndSystemStatusInterface::init: Entry ..notificationList count = "  << sysStatusNotifyList.count();

    for( int i=0; i<sysStatusNotifyList.count(); ++i )
    {
        qInfo() << "SettingsAndSystemStatusInterface::setupDBusConnection: connect for notification = " << sysStatusNotifyList[i];
        switch (sysStatusNotifyList[i])
        {
            case AFM_PRESENTATION_NOTIFICATION_ID:
                QObject::connect(getPresentationNotifierInstance(), SIGNAL(presentationStatusChanged(QString)), this, SLOT(onPresentationStatusChanged(QString)));
                break;
            case AFM_BROADCASTDATA_NOTIFICATION_ID:
                QObject::connect(getBroadcastDataNotifierInstance(), SIGNAL(broadcastDataChanged(QString, QString)), this, SLOT(onBroadcastDataChanged(QString, QString)));
                break;
            case AFM_TDT_NOTIFICATION_ID:
                QObject::connect(getTdtUpdateNotifierInstance(), SIGNAL(tdtChanged(QString)), this, SLOT(onTdtChanged(QString)));
                break;
            case AFM_TOT_NOTIFICATION_ID:
                QObject::connect(getTotUpdateNotifierInstance(), SIGNAL(totChanged(int)), this, SLOT(onTotChanged(int)));
                break;
            case AFM_RECORD_NOTIFICATION_ID:
                QObject::connect(getRecordStatusNotifierInstance(), SIGNAL(recordStatusChanged(QString, QString, QString)), this, SLOT(onRecordStatusChanged(QString, QString, QString)));
                break;
            case AFM_CA_STATUS_NOTIFICATION_ID:
                QObject::connect(getCANotifierInstance(), SIGNAL(caStatusChanged(QString, QString)), this, SLOT(onCAStatusChanged(QString, QString)));
                break;
            case AFM_CONFLICT_NOTIFICATION_ID:
                QObject::connect(getConflictNotifierInstance(), SIGNAL(conflict(QString, QString)), this, SLOT(onConflict(QString, QString)));
                break;
            case AFM_INTERACTIVE_NOTIFICATION_ID:
                QObject::connect(getInteractiveNotifierInstance(), SIGNAL(interactiveStatusChanged(QString, QString)), this, SLOT(onInteractiveStatusChanged(QString, QString)));
                break;
            case AFM_MGW_NOTIFICATION_ID:
                QObject::connect(getMediaGatewayNotifierInstance(), SIGNAL(mediaGatewayStatusChanged(QString, QString)), this, SLOT(onMediaGatewayStatusChanged(QString, QString)));
                break;
            case AFM_WIFI_NOTIFICATION_ID:
                QObject::connect(getWifiNotifierInstance(), SIGNAL(wifiStatusChanged(QString)), this, SLOT(onWifiStatusChanged(QString)));
                break;
            case AFM_NETWORK_NOTIFICATION_ID:
                QObject::connect(getNetworkNotifierInstance(), SIGNAL(networkStatusChanged(QString)), this, SLOT(onNetworkStatusChanged(QString)));
                break;
            case AFM_NWM_NOTIFICATION_ID:
                QObject::connect(getNWMNotifierInstance(), SIGNAL(nwmStatusChanged(QString)), this, SLOT(onNWMStatusChanged(QString)));
                break;
            case AFM_DEV_INFO_NOTIFICATION_ID:
                QObject::connect(getDeviceInfoNotifierInstance(), SIGNAL(deviceInfoStatusChanged(QString, QString)), this, SLOT(onDeviceInfoStatusChanged(QString, QString)));
                break;
            case AFM_PING_NOTIFICATION_ID:
                QObject::connect(getPingStatusNotifierInstance(), SIGNAL(pingStatusChanged(QString, QString)), this, SLOT(onPingStatusChanged(QString, QString)));
                break;
            case AFM_AUTOSTANDBY_NOTIFICATION_ID:
                QObject::connect(getAutoStandbyNotifierInstance(), SIGNAL(autoStandbyStatusChanged(QString)), this, SLOT(onAutoStandbyStatusChanged(QString)));
                break;
            case AFM_SIGNAL_QUALITY_NOTIFICATION_ID:
                QObject::connect(getSignalQualityNotifierInstance(), SIGNAL(signalQualityStatusChanged(QString)), this, SLOT(onSignalQualityStatusChanged(QString)));
                break;
            case AFM_SIGNAL_STATUS_NOTIFICATION_ID:
                QObject::connect(getSignalStatusNotifierInstance(), SIGNAL(signalStatusChanged(QString)), this, SLOT(onSignalStatusChanged(QString)));
                break;
            case AFM_BLUETOOTH_NOTIFICATION_ID:
                QObject::connect(getBluetoothNotifierInstance(), SIGNAL(bluetoothStatusChanged(QString, QString)), this, SLOT(onBluetoothStatusChanged(QString, QString)));
                break;
            case AFM_MGW_SYS_STATE_NOTIFICATION_ID:
                QObject::connect(getMGWSysStateNotifierInstance(), SIGNAL(mgwSysStateChanged(QString)), this, SLOT(onMGWSysStateChanged(QString)));
                break;
            case AFM_DEV_THERMAL_STATE_NOTIFICATION_ID:
                QObject::connect(getDeviceThermalStateNotifierInstance(), SIGNAL(deviceThermalStateChanged(QString)), this, SLOT(onDeviceThermalStateChanged(QString)));
                break;
            case AFM_CA_SYS_STATUS_NOTIFICATION_ID:
                QObject::connect(getCASystemNotifierInstance(), SIGNAL(caSystemStatusChanged(QString, QString, QString)), this, SLOT(onCASystemStatusChanged(QString, QString, QString)));
                break;
            case AFM_SYS_STATE_NOTIFICATION_ID:
                    QObject::connect(getSystemStateNotifierInstance(), SIGNAL(systemStateChanged(QString)), this, SLOT(onSystemStateChanged(QString)));
                break;
            case AFM_DEVICE_CONNECTION_STATUS_NOTIFICATION_ID:
                QObject::connect(getDeviceConnectionStatusNotifierInstance(), SIGNAL(deviceConnectionStatusChanged(QString)), this, SLOT(onDeviceConnectionStatusChanged(QString)));
                break;
            case AFM_DISK_STATUS_NOTIFICATION_ID:
                QObject::connect(getStorageDeviceStatusNotifierInstance(), SIGNAL(storageDeviceStatusChanged(QString)), this, SLOT(onStorageDeviceStatusChanged(QString)));
                break;
            case AFM_REMINDER_NOTIFICATION_ID:
                QObject::connect(getReminderNotifierInstance(), SIGNAL(reminderEventReceived(QString)), this, SLOT(onReminderEventReceived(QString)));
                break;
            case AFM_CUSTOMER_INFO_NOTIFICATION_ID:
                QObject::connect(getCustomerInfoNotifierInstance(), SIGNAL(customerInfoChanged(QString)), this, SLOT(onCustomerInfoChanged(QString)));
                break;
            default:
                qWarning() << "SettingsAndSystemStatusInterface::setupDBusConnection() invalid notification = "
                           << sysStatusNotifyList[i] << ".So stop here, free all resorces and EXIT!!!";
                freeNotificationResource();
                return AFM_STATUS_FAILED;
        }
    }
    return status;
}

/*
* @brief setupProvisionInfoDBusConnection() Establishes connection for the Provision
*               Notification list to the DBUS = "com.cisco.notification".
*/
eAFM_Status SettingsAndSystemStatusInterface::setupProvisionInfoDBusConnection (void)
{
    eAFM_Status status = AFM_STATUS_SUCCESS;

    qInfo() <<"SettingsAndSystemStatusInterface::setupProvisionInfoDBusConnection: Entry ..!!";;
    QObject::connect(getProvisionStatusNotifierInstance(),
                        SIGNAL(provisionStatusChanged(QString)),
                        this,
                        SLOT(onProvisionStatusChanged(QString)));
    return status;
}

/*
* @brief updateNotificationSendingPriority() update given message queue priority for the given System Notification list
*                               This priority is used while sending notification message to AFM Task.
* @param sysStatusNotifyList - list of System Status Notifications
* @param priority - message queue priority like AFM_MSGQ_PRIO_LOW/AFM_MSGQ_PRIO_MEDIUM/AFM_MSGQ_PRIO_HIGH etc,
*/
void SettingsAndSystemStatusInterface::updateNotificationSendingPriority(QList<int> sysStatusNotifyList, eAFM_MsgQ_Priority priority)
{
    for( int i=0; i<sysStatusNotifyList.count(); ++i )
    {
        qInfo() << "updateNotificationSendingPriority:  notification = " << sysStatusNotifyList[i] << " Priority = " << priority;
        m_notificationPriority[sysStatusNotifyList[i]] = priority;
    }
}

/*
* @brief resetNotificationSendingPriorityToDefault() update all System Notifications msg queue
*                    priority to AFM_MSGQ_PRIO_DEFAULT. This priority is used while sending
*                    notification message to AFM Task.
*/
void SettingsAndSystemStatusInterface::resetNotificationSendingPriorityToDefault(void)
{
    for( int i=0; i < AFM_MAX_NOTIFICATION_ID; ++i )
    {
        qInfo() << "resetNotificationSendingPriorityToDefault:  notification = " << i << " Priority = " << AFM_MSGQ_PRIO_DEFAULT;
        m_notificationPriority[i] = AFM_MSGQ_PRIO_DEFAULT;
    }
}

/*
* @brief freeDBUSConnectionInstance() frees all valid Notifications instance that are connected to DBUS
*/
void SettingsAndSystemStatusInterface::freeDBUSConnectionInstance(void)
{
    freeSystemStatusDBUSConnectionInstance();
    freeProvisionStatusDBUSConnectionInstance();
}

/*
* @brief freeSystemStatusDBUSConnectionInstance() frees all valid System Status
*        Notifications instance that are connected to DBUS
*/
void SettingsAndSystemStatusInterface::freeSystemStatusDBUSConnectionInstance(void)
{
    for( int i=0; i<m_sysStatusNotifyList.count(); ++i )
    {
        qInfo() << "freeSystemStatusDBUSConnectionInstance: free notification = " << m_sysStatusNotifyList[i];
        switch (m_sysStatusNotifyList[i])
        {
            case AFM_PRESENTATION_NOTIFICATION_ID:
                DELETE_NOTIFICATION_INSTANCE(presentationNotifierInstance);
                break;
            case AFM_BROADCASTDATA_NOTIFICATION_ID:
                DELETE_NOTIFICATION_INSTANCE(broadcastDataNotifierInstance);
                break;
            case AFM_TDT_NOTIFICATION_ID:
                DELETE_NOTIFICATION_INSTANCE(tdtUpdateNotifierInstance);
                break;
            case AFM_TOT_NOTIFICATION_ID:
                DELETE_NOTIFICATION_INSTANCE(totUpdateNotifierInstance);
                break;
            case AFM_RECORD_NOTIFICATION_ID:
                DELETE_NOTIFICATION_INSTANCE(recordStatusNotifierInstance);
                break;
            case AFM_CA_STATUS_NOTIFICATION_ID:
                DELETE_NOTIFICATION_INSTANCE(caNotifierInstance);
                break;
            case AFM_CONFLICT_NOTIFICATION_ID:
                DELETE_NOTIFICATION_INSTANCE(conflictNotifierInstance);
                break;
            case AFM_INTERACTIVE_NOTIFICATION_ID:
                DELETE_NOTIFICATION_INSTANCE(interactiveNotifierInstance);
                break;
            case AFM_MGW_NOTIFICATION_ID:
                DELETE_NOTIFICATION_INSTANCE(mediaGatewayNotifierInstance);
                break;
            case AFM_WIFI_NOTIFICATION_ID:
                DELETE_NOTIFICATION_INSTANCE(wifiNotifierInstance);
                break;
            case AFM_NETWORK_NOTIFICATION_ID:
                DELETE_NOTIFICATION_INSTANCE(networkNotifierInstance);
                break;
            case AFM_NWM_NOTIFICATION_ID:
                DELETE_NOTIFICATION_INSTANCE(NWMNotifierInstance);
                break;
            case AFM_DEV_INFO_NOTIFICATION_ID:
                DELETE_NOTIFICATION_INSTANCE(DeviceInfoNotifierInstance);
                break;
            case AFM_PING_NOTIFICATION_ID:
                DELETE_NOTIFICATION_INSTANCE(PingStatusNotifierInstance);
                break;
            case AFM_AUTOSTANDBY_NOTIFICATION_ID:
                DELETE_NOTIFICATION_INSTANCE(AutoStandbyNotifierInstance);
                break;
            case AFM_SIGNAL_QUALITY_NOTIFICATION_ID:
                DELETE_NOTIFICATION_INSTANCE(signalQualityNotifierInstance);
                break;
            case AFM_SIGNAL_STATUS_NOTIFICATION_ID:
                DELETE_NOTIFICATION_INSTANCE(signalStatusNotifierInstance);
                break;
            case AFM_BLUETOOTH_NOTIFICATION_ID:
                DELETE_NOTIFICATION_INSTANCE(BluetoothNotifierInstance);
                break;
            case AFM_MGW_SYS_STATE_NOTIFICATION_ID:
                DELETE_NOTIFICATION_INSTANCE(MGWSysStateNotifierInstance);
                break;
            case AFM_DEV_THERMAL_STATE_NOTIFICATION_ID:
                DELETE_NOTIFICATION_INSTANCE(DeviceThermalStateNotifierInstance);
                break;
            case AFM_CA_SYS_STATUS_NOTIFICATION_ID:
                DELETE_NOTIFICATION_INSTANCE(caSystemNotifierInstance);
                break;
            case AFM_SYS_STATE_NOTIFICATION_ID:
                DELETE_NOTIFICATION_INSTANCE(SystemStateNotifierInstance);
                break;
            case AFM_DEVICE_CONNECTION_STATUS_NOTIFICATION_ID:
                DELETE_NOTIFICATION_INSTANCE(DeviceConnectionStatusNotifierInstance);
                break;
            case AFM_DISK_STATUS_NOTIFICATION_ID:
                DELETE_NOTIFICATION_INSTANCE(StorageDeviceStatusNotifierInstance);
                break;
            case AFM_REMINDER_NOTIFICATION_ID:
                DELETE_NOTIFICATION_INSTANCE(ReminderNotifierInstance);
                break;
            case AFM_CUSTOMER_INFO_NOTIFICATION_ID:
                DELETE_NOTIFICATION_INSTANCE(CustomerInfoNotifierInstance);
                break;
            default:
                qWarning() << "freeSystemStatusDBUSConnectionInstance::invalid notification = " << m_sysStatusNotifyList[i];
        }
    }
}

/*
* @brief freeProvisionStatusDBUSConnectionInstance() frees valid Provision Status
*        Notifications instance that are connected to DBUS
*/
void SettingsAndSystemStatusInterface::freeProvisionStatusDBUSConnectionInstance(void)
{
    DELETE_NOTIFICATION_INSTANCE(ProvisionStatusNotifierInstance);
}

/*
* @brief disconnectInstanceWithDBUSConnection() disconnects all valid connected
*       Notification instances to DBUS
*/
void SettingsAndSystemStatusInterface::disconnectInstanceWithDBUSConnection(void)
{
    disconnectSystemStatusInstanceWithDBUSConnection();
    disconnectProvisionStatusInstanceWithDBUSConnection();
}

/*
* @brief disconnectSystemStatusInstanceWithDBUSConnection() disconnects all valid connected
*       System Status Notification instances to DBUS
*/
void SettingsAndSystemStatusInterface::disconnectSystemStatusInstanceWithDBUSConnection(void)
{
    for( int i=0; i<m_sysStatusNotifyList.count(); ++i )
    {
        qInfo() << "disconnectSystemStatusInstanceWithDBUSConnection: free notification = " << m_sysStatusNotifyList[i];
        switch (m_sysStatusNotifyList[i])
        {
            case AFM_PRESENTATION_NOTIFICATION_ID:
                if(presentationNotifierInstance)
                    QObject::disconnect(presentationNotifierInstance, NULL, NULL, NULL);
                break;
            case AFM_BROADCASTDATA_NOTIFICATION_ID:
                if(broadcastDataNotifierInstance)
                    QObject::disconnect(broadcastDataNotifierInstance, NULL, NULL, NULL);
                break;
            case AFM_TDT_NOTIFICATION_ID:
                if(tdtUpdateNotifierInstance)
                    QObject::disconnect(tdtUpdateNotifierInstance, NULL, NULL, NULL);
                break;
            case AFM_TOT_NOTIFICATION_ID:
                if(totUpdateNotifierInstance)
                    QObject::disconnect(totUpdateNotifierInstance, NULL, NULL, NULL);
                break;
            case AFM_RECORD_NOTIFICATION_ID:
                if(recordStatusNotifierInstance)
                    QObject::disconnect(recordStatusNotifierInstance, NULL, NULL, NULL);
                break;
            case AFM_CA_STATUS_NOTIFICATION_ID:
                if(caNotifierInstance)
                    QObject::disconnect(caNotifierInstance, NULL, NULL, NULL);
                break;
            case AFM_CONFLICT_NOTIFICATION_ID:
                if(conflictNotifierInstance)
                    QObject::disconnect(conflictNotifierInstance, NULL, NULL, NULL);
                break;
            case AFM_INTERACTIVE_NOTIFICATION_ID:
                if(interactiveNotifierInstance)
                    QObject::disconnect(interactiveNotifierInstance, NULL, NULL, NULL);
                break;
            case AFM_MGW_NOTIFICATION_ID:
                if(mediaGatewayNotifierInstance)
                    QObject::disconnect(mediaGatewayNotifierInstance, NULL, NULL, NULL);
                break;
            case AFM_WIFI_NOTIFICATION_ID:
                if(wifiNotifierInstance)
                    QObject::disconnect(wifiNotifierInstance, NULL, NULL, NULL);
                break;
            case AFM_NETWORK_NOTIFICATION_ID:
                if(networkNotifierInstance)
                    QObject::disconnect(networkNotifierInstance, NULL, NULL, NULL);
                break;
            case AFM_NWM_NOTIFICATION_ID:
                if(NWMNotifierInstance)
                    QObject::disconnect(NWMNotifierInstance, NULL, NULL, NULL);
                break;
            case AFM_DEV_INFO_NOTIFICATION_ID:
                if(DeviceInfoNotifierInstance)
                    QObject::disconnect(DeviceInfoNotifierInstance, NULL, NULL, NULL);
                break;
            case AFM_PING_NOTIFICATION_ID:
                if(PingStatusNotifierInstance)
                    QObject::disconnect(PingStatusNotifierInstance, NULL, NULL, NULL);
                break;
            case AFM_AUTOSTANDBY_NOTIFICATION_ID:
                if(AutoStandbyNotifierInstance)
                    QObject::disconnect(AutoStandbyNotifierInstance, NULL, NULL, NULL);
                break;
            case AFM_SIGNAL_QUALITY_NOTIFICATION_ID:
                if(signalQualityNotifierInstance)
                    QObject::disconnect(signalQualityNotifierInstance, NULL, NULL, NULL);
                break;
            case AFM_SIGNAL_STATUS_NOTIFICATION_ID:
                if(signalStatusNotifierInstance)
                    QObject::disconnect(signalStatusNotifierInstance, NULL, NULL, NULL);
                break;
            case AFM_BLUETOOTH_NOTIFICATION_ID:
                if(BluetoothNotifierInstance)
                    QObject::disconnect(BluetoothNotifierInstance, NULL, NULL, NULL);
                break;
            case AFM_MGW_SYS_STATE_NOTIFICATION_ID:
                if(MGWSysStateNotifierInstance)
                    QObject::disconnect(MGWSysStateNotifierInstance, NULL, NULL, NULL);
                break;
            case AFM_DEV_THERMAL_STATE_NOTIFICATION_ID:
                if(DeviceThermalStateNotifierInstance)
                    QObject::disconnect(DeviceThermalStateNotifierInstance, NULL, NULL, NULL);
                break;
            case AFM_CA_SYS_STATUS_NOTIFICATION_ID:
                if(caSystemNotifierInstance)
                    QObject::disconnect(caSystemNotifierInstance, NULL, NULL, NULL);
                break;
            case AFM_SYS_STATE_NOTIFICATION_ID:
                if(SystemStateNotifierInstance)
                    QObject::disconnect(SystemStateNotifierInstance, NULL, NULL, NULL);
                break;
            case AFM_DEVICE_CONNECTION_STATUS_NOTIFICATION_ID:
                if(DeviceConnectionStatusNotifierInstance)
                    QObject::disconnect(DeviceConnectionStatusNotifierInstance, NULL, NULL, NULL);
                break;
            case AFM_DISK_STATUS_NOTIFICATION_ID:
                if(StorageDeviceStatusNotifierInstance)
                    QObject::disconnect(StorageDeviceStatusNotifierInstance, NULL, NULL, NULL);
                break;
            case AFM_REMINDER_NOTIFICATION_ID:
                if(ReminderNotifierInstance)
                    QObject::disconnect(ReminderNotifierInstance, NULL, NULL, NULL);
                break;
            case AFM_CUSTOMER_INFO_NOTIFICATION_ID:
                if(CustomerInfoNotifierInstance )
                    QObject::disconnect(CustomerInfoNotifierInstance , NULL, NULL, NULL);
                break;
            default:
                qWarning() << "disconnectSystemStatusInstanceWithDBUSConnection::invalid notification = " << m_sysStatusNotifyList[i];
        }
    }
}

/*
* @brief disconnectProvisionStatusInstanceWithDBUSConnection() disconnects valid connected
*       Provision Status Notification instances to DBUS
*/
void SettingsAndSystemStatusInterface::disconnectProvisionStatusInstanceWithDBUSConnection(void)
{
    if(ProvisionStatusNotifierInstance)
        QObject::disconnect(ProvisionStatusNotifierInstance, NULL, NULL, NULL);
}

NotificationPresentationNotifierInterface* SettingsAndSystemStatusInterface::getPresentationNotifierInstance()
{
    if (!presentationNotifierInstance)
    {
        presentationNotifierInstance = new NotificationPresentationNotifierInterface(NOTIFICATIONS_DBUS_NAME,
                                                                                        PRESENTATION_NOTIFICATION_PATH,
                                                                                        QDBusConnection::sessionBus(),
                                                                                        0);
    }

    return presentationNotifierInstance;
}

NotificationBroadcastDataNotifierInterface* SettingsAndSystemStatusInterface::getBroadcastDataNotifierInstance()
{
    if (!broadcastDataNotifierInstance)
    {
        broadcastDataNotifierInstance = new NotificationBroadcastDataNotifierInterface(NOTIFICATIONS_DBUS_NAME,
                                                                                        BROADCAST_DATA_NOTIFICATION_PATH,
                                                                                        QDBusConnection::sessionBus(),
                                                                                        0);
    }
    return broadcastDataNotifierInstance;
}

NotificationTdtUpdateNotifierInterface* SettingsAndSystemStatusInterface::getTdtUpdateNotifierInstance()
{
    if (!tdtUpdateNotifierInstance)
    {
        tdtUpdateNotifierInstance = new NotificationTdtUpdateNotifierInterface(NOTIFICATIONS_DBUS_NAME,
                                                                                TDT_UPDATE_NOTIFICATION_PATH,
                                                                                QDBusConnection::sessionBus(),
                                                                                0);
    }
    return tdtUpdateNotifierInstance;
}

NotificationTotUpdateNotifierInterface* SettingsAndSystemStatusInterface::getTotUpdateNotifierInstance()
{
    if (!totUpdateNotifierInstance)
    {
        totUpdateNotifierInstance = new NotificationTotUpdateNotifierInterface(NOTIFICATIONS_DBUS_NAME,
                                                                                TOT_UPDATE_NOTIFICATION_PATH,
                                                                                QDBusConnection::sessionBus(),
                                                                                0);
    }
    return totUpdateNotifierInstance;
}

NotificationRecordStatusNotifierInterface* SettingsAndSystemStatusInterface::getRecordStatusNotifierInstance()
{
    if (!recordStatusNotifierInstance)
    {
        recordStatusNotifierInstance = new NotificationRecordStatusNotifierInterface(NOTIFICATIONS_DBUS_NAME,
                                                                                        RECORD_STATUS_NOTIFICATION_PATH,
                                                                                        QDBusConnection::sessionBus(),
                                                                                        0);
    }
    return recordStatusNotifierInstance;
}

NotificationCANotifierInterface* SettingsAndSystemStatusInterface::getCANotifierInstance()
{
    if (!caNotifierInstance)
    {
        caNotifierInstance = new NotificationCANotifierInterface(NOTIFICATIONS_DBUS_NAME,
                                                                    CA_NOTIFICATION_PATH,
                                                                    QDBusConnection::sessionBus(),
                                                                    0);
    }
    return caNotifierInstance;
}

NotificationConflictNotifierInterface* SettingsAndSystemStatusInterface::getConflictNotifierInstance()
{
    if (!conflictNotifierInstance)
    {
        conflictNotifierInstance = new NotificationConflictNotifierInterface(NOTIFICATIONS_DBUS_NAME,
                                                                                CONFLICT_NOTIFICATION_PATH,
                                                                                QDBusConnection::sessionBus(),
                                                                                0);
    }
    return conflictNotifierInstance;
}


NotificationInteractiveNotifierInterface* SettingsAndSystemStatusInterface::getInteractiveNotifierInstance()
{
    if (!interactiveNotifierInstance)
    {
        interactiveNotifierInstance = new NotificationInteractiveNotifierInterface(NOTIFICATIONS_DBUS_NAME,
                                                                                    INTERACTIVE_NOTIFICATION_PATH,
                                                                                    QDBusConnection::sessionBus(),
                                                                                    0);
    }
    return interactiveNotifierInstance;
}

NotificationMediaGatewayNotifierInterface* SettingsAndSystemStatusInterface::getMediaGatewayNotifierInstance()
{
    if (!mediaGatewayNotifierInstance)
    {
        mediaGatewayNotifierInstance = new NotificationMediaGatewayNotifierInterface(NOTIFICATIONS_DBUS_NAME,
                                                                                        MEDIAGATEWAY_NOTIFICATION_PATH,
                                                                                        QDBusConnection::sessionBus(),
                                                                                        0);
    }
    return mediaGatewayNotifierInstance;
}

NotificationWifiNotifierInterface* SettingsAndSystemStatusInterface::getWifiNotifierInstance()
{
    if (!wifiNotifierInstance)
    {
        wifiNotifierInstance = new NotificationWifiNotifierInterface(NOTIFICATIONS_DBUS_NAME,
                                                                        WIFI_NOTIFICATION_PATH,
                                                                        QDBusConnection::sessionBus(),
                                                                        0);
    }
    return wifiNotifierInstance;
}

NotificationNetworkNotifierInterface* SettingsAndSystemStatusInterface::getNetworkNotifierInstance()
{
    if (!networkNotifierInstance)
    {
        networkNotifierInstance = new NotificationNetworkNotifierInterface(NOTIFICATIONS_DBUS_NAME,
                                                                            NETWORK_NOTIFICATION_PATH,
                                                                            QDBusConnection::sessionBus(),
                                                                            0);
    }
    return networkNotifierInstance;
}

NotificationNWMNotifierInterface* SettingsAndSystemStatusInterface::getNWMNotifierInstance()
{
    if (!NWMNotifierInstance)
    {
        NWMNotifierInstance = new NotificationNWMNotifierInterface(NOTIFICATIONS_DBUS_NAME,
                                                                    NWM_NOTIFICATION_PATH,
                                                                    QDBusConnection::sessionBus(),
                                                                    0);
    }
    return NWMNotifierInstance;
}

NotificationDeviceInfoNotifierInterface* SettingsAndSystemStatusInterface::getDeviceInfoNotifierInstance()
{
    if (!DeviceInfoNotifierInstance)
    {
        DeviceInfoNotifierInstance = new NotificationDeviceInfoNotifierInterface(NOTIFICATIONS_DBUS_NAME,
                                                                                    DEVICE_INFO_NOTIFICATION_PATH,
                                                                                    QDBusConnection::sessionBus(),
                                                                                    0);
    }
    return DeviceInfoNotifierInstance;
}

NotificationPingStatusNotifierInterface* SettingsAndSystemStatusInterface::getPingStatusNotifierInstance()
{
    if (!PingStatusNotifierInstance)
    {
        PingStatusNotifierInstance = new NotificationPingStatusNotifierInterface(NOTIFICATIONS_DBUS_NAME,
                                                                                    PING_STATUS_NOTIFICATION_PATH,
                                                                                    QDBusConnection::sessionBus(),
                                                                                    0);
    }
    return PingStatusNotifierInstance;
}

NotificationAutoStandbyNotifierInterface* SettingsAndSystemStatusInterface::getAutoStandbyNotifierInstance()
{
    if (!AutoStandbyNotifierInstance)
    {
        AutoStandbyNotifierInstance = new NotificationAutoStandbyNotifierInterface(NOTIFICATIONS_DBUS_NAME,
                                                                                    AUTO_STANDBY_NOTIFICATION_PATH,
                                                                                    QDBusConnection::sessionBus(),
                                                                                    0);
    }
    return AutoStandbyNotifierInstance;
}

NotificationBluetoothNotifierInterface* SettingsAndSystemStatusInterface::getBluetoothNotifierInstance()
{
    if (!BluetoothNotifierInstance)
    {
        BluetoothNotifierInstance = new NotificationBluetoothNotifierInterface(NOTIFICATIONS_DBUS_NAME,
                                                                                BLUETOOTH_NOTIFICATION_PATH,
                                                                                QDBusConnection::sessionBus(),
                                                                                0);
    }
    return BluetoothNotifierInstance;
}

NotificationSignalQualityNotifierInterface* SettingsAndSystemStatusInterface::getSignalQualityNotifierInstance()
{
    if (!signalQualityNotifierInstance)
    {
        signalQualityNotifierInstance = new NotificationSignalQualityNotifierInterface(NOTIFICATIONS_DBUS_NAME,
                                                                                        SIGNAL_QUALITY_NOTIFICATION_PATH,
                                                                                        QDBusConnection::sessionBus(),
                                                                                        0);
    }
    return signalQualityNotifierInstance;
}

NotificationSignalStatusNotifierInterface* SettingsAndSystemStatusInterface::getSignalStatusNotifierInstance()
{
    if (!signalStatusNotifierInstance)
    {
        signalStatusNotifierInstance = new NotificationSignalStatusNotifierInterface(NOTIFICATIONS_DBUS_NAME,
                                                                                        SIGNAL_STATUS_NOTIFICATION_PATH,
                                                                                        QDBusConnection::sessionBus(),
                                                                                        0);
    }
    return signalStatusNotifierInstance;
}

NotificationMGWSysStateNotifierInterface* SettingsAndSystemStatusInterface::getMGWSysStateNotifierInstance()
{
    if (!MGWSysStateNotifierInstance)
    {
        MGWSysStateNotifierInstance = new NotificationMGWSysStateNotifierInterface(NOTIFICATIONS_DBUS_NAME,
                                                                                    MGW_SYS_STATE_NOTIFICATION_PATH,
                                                                                    QDBusConnection::sessionBus(),
                                                                                    0);
    }
    return MGWSysStateNotifierInstance;
}

NotificationDeviceThermalStateNotifierInterface* SettingsAndSystemStatusInterface::getDeviceThermalStateNotifierInstance()
{
    if (!DeviceThermalStateNotifierInstance)
    {
        DeviceThermalStateNotifierInstance = new NotificationDeviceThermalStateNotifierInterface(NOTIFICATIONS_DBUS_NAME,
                                                                                                    DEVICE_THERMAL_STATE_NOTIFICATION_PATH,
                                                                                                    QDBusConnection::sessionBus(),
                                                                                                    0);
    }
    return DeviceThermalStateNotifierInstance;
}

NotificationCASystemNotifierInterface* SettingsAndSystemStatusInterface::getCASystemNotifierInstance()
{
    if (!caSystemNotifierInstance)
    {
        caSystemNotifierInstance = new NotificationCASystemNotifierInterface(NOTIFICATIONS_DBUS_NAME,
                                                                                CA_SYSTEM_NOTIFICATION_PATH,
                                                                                QDBusConnection::sessionBus(),
                                                                                0);
    }
    return caSystemNotifierInstance;
}

NotificationSystemStateNotifierInterface* SettingsAndSystemStatusInterface::getSystemStateNotifierInstance()
{
    if (!SystemStateNotifierInstance)
    {
        SystemStateNotifierInstance = new NotificationSystemStateNotifierInterface(NOTIFICATIONS_DBUS_NAME,
                                                                                    SYSTEM_STATE_NOTIFICATION_PATH,
                                                                                    QDBusConnection::sessionBus(),
                                                                                    0);
    }
    return SystemStateNotifierInstance;
}

NotificationStorageDeviceStatusNotifierInterface* SettingsAndSystemStatusInterface::getStorageDeviceStatusNotifierInstance()
{
    if (!StorageDeviceStatusNotifierInstance)
    {
        StorageDeviceStatusNotifierInstance = new NotificationStorageDeviceStatusNotifierInterface(NOTIFICATIONS_DBUS_NAME,
                                                                                                    STORAGE_DEVICE_STATUS_NOTIFICATION_PATH,
                                                                                                    QDBusConnection::sessionBus(),
                                                                                                    0);
    }
    return StorageDeviceStatusNotifierInstance;
}

NotificationDeviceConnectionStatusNotifierInterface* SettingsAndSystemStatusInterface::getDeviceConnectionStatusNotifierInstance()
{
    if (!DeviceConnectionStatusNotifierInstance)
    {
        DeviceConnectionStatusNotifierInstance = new NotificationDeviceConnectionStatusNotifierInterface(NOTIFICATIONS_DBUS_NAME,
                                                                                                            DEVICE_CONNECTION_STATUS_NOTIFICATION_PATH,
                                                                                                            QDBusConnection::sessionBus(),
                                                                                                            0);
    }
    return DeviceConnectionStatusNotifierInstance;
}

NotificationAFMSettingsNotifierInterface* SettingsAndSystemStatusInterface::getSettingsNotifierInstance()
{
    if (!SettingsNotifierInstance)
    {
        SettingsNotifierInstance = new NotificationAFMSettingsNotifierInterface(AFM_SPECIFIC_NOTIFICATIONS_DBUS_NAME,
                                                                                    SETTINGS_NOTIFICATION_PATH,
                                                                                    QDBusConnection::sessionBus(),
                                                                                    0);
    }
    return SettingsNotifierInstance;
}

NotificationReminderEventNotifierInterface* SettingsAndSystemStatusInterface::getReminderNotifierInstance()
{
    if (!ReminderNotifierInstance)
    {
        ReminderNotifierInstance = new NotificationReminderEventNotifierInterface(AFM_SPECIFIC_NOTIFICATIONS_DBUS_NAME,
                                                                                    REMINDER_NOTIFICATION_PATH,
                                                                                    QDBusConnection::sessionBus(),
                                                                                    0);
    }
    return ReminderNotifierInstance;
}

NotificationProvisionStatusNotifierInterface* SettingsAndSystemStatusInterface::getProvisionStatusNotifierInstance()
{
    if (!ProvisionStatusNotifierInstance)
    {
        ProvisionStatusNotifierInstance = new NotificationProvisionStatusNotifierInterface(NOTIFICATIONS_DBUS_NAME,
                                                                                            PROVISION_STATUS_EVENT_NOTIFICATION_PATH ,
                                                                                            QDBusConnection::sessionBus(),
                                                                                            0);
    }
    return ProvisionStatusNotifierInstance;
}

NotificationCustomerInfoNotifierInterface* SettingsAndSystemStatusInterface::getCustomerInfoNotifierInstance()
{
    if (!CustomerInfoNotifierInstance)
    {
        CustomerInfoNotifierInstance = new NotificationCustomerInfoNotifierInterface(NOTIFICATIONS_DBUS_NAME,
                                                                                    CUSTOMER_INFO_NOTIFICATION_PATH,
                                                                                    QDBusConnection::sessionBus(),
                                                                                    0);
    }
    return CustomerInfoNotifierInstance;
}

inline void SettingsAndSystemStatusInterface::notify(eAFM_SysStatusNotifyId event)
{
    m_sysStatusNotifyInfo.m_sysStatusNotifyId = event;
    sendNotificationEvent(AFM_EVENT_HANDLE_SYSTEM_STATUS_NOTIFICATION, m_notificationPriority[event]);
}
inline void SettingsAndSystemStatusInterface::notifyProvisionEvent(void)
{
    sendNotificationEvent(AFM_EVENT_HANDLE_PROVISION_STATUS_NOTIFICATION, AFM_MSGQ_PRIO_HIGH);
}

void SettingsAndSystemStatusInterface::onPresentationStatusChanged(const QString &signal)
{
    eAFM_Status status;
    qInfo() << "SettingsAndSystemStatusInterface::onPresentationStatusChanged: called from DBus, signal = " << signal.toUtf8().constData();
    MEMSET_0(m_sysStatusNotifyInfo.m_sysStatusNotifyPayload.m_presentationData);
    status = SettingsAndSystemStatusParser::parsingPresentationNotification(m_sysStatusNotifyInfo.m_sysStatusNotifyPayload.m_presentationData, signal);
    if(status == AFM_STATUS_SUCCESS)
        notify(AFM_PRESENTATION_NOTIFICATION_ID);
    else
    {
        qWarning() <<"parsingPresentationNotification():parsing Failed!!! it contains wrong/partial data, so skip notifying";
    }
}
void SettingsAndSystemStatusInterface::onBroadcastDataChanged(const QString &type, const QString &status)
{
    eAFM_Status errorStatus;
    qInfo() << "SettingsAndSystemStatusInterface::onBroadcastDataChanged: called from DBus, type = " << type.toUtf8().constData();
    qInfo() << "SettingsAndSystemStatusInterface::onBroadcastDataChanged: called from DBus, status = " << status.toUtf8().constData();
    MEMSET_0(m_sysStatusNotifyInfo.m_sysStatusNotifyPayload.m_broadcastData);
    errorStatus = SettingsAndSystemStatusParser::parsingBroadcastNotification(m_sysStatusNotifyInfo.m_sysStatusNotifyPayload.m_broadcastData, type, status);
    if(errorStatus == AFM_STATUS_SUCCESS)
        notify(AFM_BROADCASTDATA_NOTIFICATION_ID);
    else
    {
        qWarning() <<"parsingBroadcastNotification():parsing Failed!!! it contains wrong/partial data, so skip notifying";
    }
}
void SettingsAndSystemStatusInterface::onTdtChanged(const QString &state)
{
    eAFM_Status status;
    qInfo() << "SettingsAndSystemStatusInterface::onTdtChanged: called from DBus, state = " << state.toUtf8().constData();
    MEMSET_0(m_sysStatusNotifyInfo.m_sysStatusNotifyPayload.m_tdtData);
    status = SettingsAndSystemStatusParser::parsingTdtNotification(m_sysStatusNotifyInfo.m_sysStatusNotifyPayload.m_tdtData, state);
    if(status == AFM_STATUS_SUCCESS)
        notify(AFM_TDT_NOTIFICATION_ID);
    else
    {
        qWarning() <<"parsingTdtNotification():parsing Failed!!! it contains wrong/partial data, so skip notifying";
    }
}
void SettingsAndSystemStatusInterface::onTotChanged(const int offset)
{
    qInfo() << "SettingsAndSystemStatusInterface::onTotChanged: called from DBus, offset = " << offset;
    MEMSET_0(m_sysStatusNotifyInfo.m_sysStatusNotifyPayload.m_totData);
    SettingsAndSystemStatusParser::parsingTotNotification(m_sysStatusNotifyInfo.m_sysStatusNotifyPayload.m_totData, offset);
    notify(AFM_TOT_NOTIFICATION_ID);
}
void SettingsAndSystemStatusInterface::onRecordStatusChanged(const QString &type, const QString &reason, const QString &contentId)
{
    eAFM_Status status;
    qInfo() << "SettingsAndSystemStatusInterface::onRecordStatusChanged: called from DBus, type = " << type.toUtf8().constData();
    qInfo() << "SettingsAndSystemStatusInterface::onRecordStatusChanged: called from DBus, reason = " << reason.toUtf8().constData();
    qInfo() << "SettingsAndSystemStatusInterface::onRecordStatusChanged: called from DBus, contentId = " << contentId.toUtf8().constData();
    MEMSET_0(m_sysStatusNotifyInfo.m_sysStatusNotifyPayload.m_recordData);
    status = SettingsAndSystemStatusParser::parsingRecordNotification(m_sysStatusNotifyInfo.m_sysStatusNotifyPayload.m_recordData, type, reason, contentId);
    if(status == AFM_STATUS_SUCCESS)
        notify(AFM_RECORD_NOTIFICATION_ID);
    else
    {
        qWarning() <<"parsingRecordNotification():parsing Failed!!! it contains wrong/partial data, so skip notifying";
    }
}
void SettingsAndSystemStatusInterface::onCAStatusChanged(const QString &type, const QString &status)
{
    eAFM_Status errorStatus;
    qInfo() << "SettingsAndSystemStatusInterface::onCAStatusChanged: called from DBus, type = " << type.toUtf8().constData();
    qInfo() << "SettingsAndSystemStatusInterface::onCAStatusChanged: called from DBus, status = " << status.toUtf8().constData();
    MEMSET_0(m_sysStatusNotifyInfo.m_sysStatusNotifyPayload.m_caStatusData);
    errorStatus = SettingsAndSystemStatusParser::parsingCAStatusNotification(m_sysStatusNotifyInfo.m_sysStatusNotifyPayload.m_caStatusData, type, status);
    if(errorStatus == AFM_STATUS_SUCCESS)
        notify(AFM_CA_STATUS_NOTIFICATION_ID);
    else
    {
        qWarning() <<"parsingCAStatusNotification():parsing Failed!!! it contains wrong/partial data, so skip notifying";
    }
}
void SettingsAndSystemStatusInterface::onConflict(const QString &type, const QString &conflictInfo)
{
    eAFM_Status status;
    qInfo() << "SettingsAndSystemStatusInterface::onConflict: called from DBus, type = " << type.toUtf8().constData();
    qInfo() << "SettingsAndSystemStatusInterface::onConflict: called from DBus, conflictInfo = " << conflictInfo.toUtf8().constData();
    MEMSET_0(m_sysStatusNotifyInfo.m_sysStatusNotifyPayload.m_conflictData);
    status = SettingsAndSystemStatusParser::parsingConflictStatusNotification(m_sysStatusNotifyInfo.m_sysStatusNotifyPayload.m_conflictData, type, conflictInfo);
    if(status == AFM_STATUS_SUCCESS)
        notify(AFM_CONFLICT_NOTIFICATION_ID);
    else
    {
        qWarning() <<"parsingCAStatusNotification():parsing Failed!!! it contains wrong/partial data, so skip notifying";
    }
}
void SettingsAndSystemStatusInterface::onInteractiveStatusChanged(const QString &type, const QString &interactiveInfo)
{
    eAFM_Status status;
    qInfo() << "SettingsAndSystemStatusInterface::onInteractiveStatusChanged: called from DBus, type = " << type.toUtf8().constData();
    qInfo() << "SettingsAndSystemStatusInterface::onInteractiveStatusChanged: called from DBus, interactiveInfo = " << interactiveInfo.toUtf8().constData();
    MEMSET_0(m_sysStatusNotifyInfo.m_sysStatusNotifyPayload.m_interactiveData);
    status = SettingsAndSystemStatusParser::parsingInteractiveStatusNotification(m_sysStatusNotifyInfo.m_sysStatusNotifyPayload.m_interactiveData, type, interactiveInfo);
    if(status == AFM_STATUS_SUCCESS)
        notify(AFM_INTERACTIVE_NOTIFICATION_ID);
    else
    {
        qWarning() <<"parsingInteractiveStatusNotification():parsing Failed!!! it contains wrong/partial data, so skip notifying";
    }
}
void SettingsAndSystemStatusInterface::onMediaGatewayStatusChanged(const QString &state, const QString &mgwStatusInfo)
{
    eAFM_Status status;
    qInfo() << "SettingsAndSystemStatusInterface::onMediaGatewayStatusChanged: called from DBus, state = " << state.toUtf8().constData();
    qInfo() << "SettingsAndSystemStatusInterface::onMediaGatewayStatusChanged: called from DBus, mgwStatusInfo = " << mgwStatusInfo.toUtf8().constData();
    MEMSET_0(m_sysStatusNotifyInfo.m_sysStatusNotifyPayload.m_mgwData);
    status = SettingsAndSystemStatusParser::parsingMediaGatewayStatusNotification(m_sysStatusNotifyInfo.m_sysStatusNotifyPayload.m_mgwData, state, mgwStatusInfo);
    if(status == AFM_STATUS_SUCCESS)
        notify(AFM_MGW_NOTIFICATION_ID);
    else
    {
        qWarning() <<"parsingMediaGatewayStatusNotification():parsing Failed!!! it contains wrong/partial data, so skip notifying";
    }
}

void SettingsAndSystemStatusInterface::onWifiStatusChanged(const QString &state)
{
    eAFM_Status status;
    qInfo() << "SettingsAndSystemStatusInterface::onWifiStatusChanged: called from DBus, state = " << state.toUtf8().constData();
    MEMSET_0(m_sysStatusNotifyInfo.m_sysStatusNotifyPayload.m_wifiStatusData);
    status = SettingsAndSystemStatusParser::parsingWifiStatusNotification(m_sysStatusNotifyInfo.m_sysStatusNotifyPayload.m_wifiStatusData, state);
    if(status == AFM_STATUS_SUCCESS)
        notify(AFM_WIFI_NOTIFICATION_ID);
    else
    {
        qWarning() <<"parsingWifiStatusNotification():parsing Failed!!! it contains wrong/partial data, so skip notifying";
    }
}
void SettingsAndSystemStatusInterface::onNetworkStatusChanged(const QString &state)
{
    eAFM_Status status;
    qInfo() << "SettingsAndSystemStatusInterface::onNetworkStatusChanged: called from DBus, state = " << state.toUtf8().constData();
    MEMSET_0(m_sysStatusNotifyInfo.m_sysStatusNotifyPayload.m_networkData);
    status = SettingsAndSystemStatusParser::parsingNetworkStatusNotification(m_sysStatusNotifyInfo.m_sysStatusNotifyPayload.m_networkData, state);
    if(status == AFM_STATUS_SUCCESS)
        notify(AFM_NETWORK_NOTIFICATION_ID);
    else
    {
        qWarning() <<"parsingNetworkStatusNotification():parsing Failed!!! it contains wrong/partial data, so skip notifying";
    }
}
void SettingsAndSystemStatusInterface::onNWMStatusChanged(const QString &state)
{
    eAFM_Status status;
    qInfo() << "SettingsAndSystemStatusInterface::onNWMStatusChanged: called from DBus, state = " << state.toUtf8().constData();
    MEMSET_0(m_sysStatusNotifyInfo.m_sysStatusNotifyPayload.m_nwmData);
    status = SettingsAndSystemStatusParser::parsingNWMStatusNotification(m_sysStatusNotifyInfo.m_sysStatusNotifyPayload.m_nwmData, state);
    if(status == AFM_STATUS_SUCCESS)
        notify(AFM_NWM_NOTIFICATION_ID);
    else
    {
        qWarning() <<"parsingNWMStatusNotification():parsing Failed!!! it contains wrong/partial data, so skip notifying";
    }
}

void SettingsAndSystemStatusInterface::onDeviceInfoStatusChanged(const QString &state, const QString &deviceInfo)
{
    eAFM_Status status;
    qInfo() << "SettingsAndSystemStatusInterface::onDeviceInfoStatusChanged: called from DBus, state = " << state.toUtf8().constData();
    qInfo() << "SettingsAndSystemStatusInterface::onDeviceInfoStatusChanged: called from DBus, deviceInfo = " << deviceInfo.toUtf8().constData();
    MEMSET_0(m_sysStatusNotifyInfo.m_sysStatusNotifyPayload.m_DeviceInfoData);
    status = SettingsAndSystemStatusParser::parsingDeviceInfoStatusNotification(m_sysStatusNotifyInfo.m_sysStatusNotifyPayload.m_DeviceInfoData, state, deviceInfo);
    if(status == AFM_STATUS_SUCCESS)
        notify(AFM_DEV_INFO_NOTIFICATION_ID);
    else
    {
        qWarning() <<"parsingDeviceInfoStatusNotification():parsing Failed!!! it contains wrong/partial data, so skip notifying";
    }
}
void SettingsAndSystemStatusInterface::onPingStatusChanged(const QString &state, const QString &pingStatusInfo)
{
    eAFM_Status status;
    qInfo() << "SettingsAndSystemStatusInterface::onPingStatusChanged: called from DBus, state = " << state.toUtf8().constData();
    qInfo() << "SettingsAndSystemStatusInterface::onPingStatusChanged: called from DBus, pingStatusInfo = " << pingStatusInfo.toUtf8().constData();
    MEMSET_0(m_sysStatusNotifyInfo.m_sysStatusNotifyPayload.m_pingStatusData);
    status = SettingsAndSystemStatusParser::parsingPingStatusNotification(m_sysStatusNotifyInfo.m_sysStatusNotifyPayload.m_pingStatusData, state, pingStatusInfo);
    if(status == AFM_STATUS_SUCCESS)
        notify(AFM_PING_NOTIFICATION_ID);
    else
    {
        qWarning() <<"parsingPingStatusNotification():parsing Failed!!! it contains wrong/partial data, so skip notifying";
    }
}
void SettingsAndSystemStatusInterface::onAutoStandbyStatusChanged(const QString &state)
{
    eAFM_Status status;
    qInfo() << "SettingsAndSystemStatusInterface::onAutoStandbyStatusChanged: called from DBus, state = " << state.toUtf8().constData();
    MEMSET_0(m_sysStatusNotifyInfo.m_sysStatusNotifyPayload.m_autoStandbyData);
    status = SettingsAndSystemStatusParser::parsingAutoStandbyNotification(m_sysStatusNotifyInfo.m_sysStatusNotifyPayload.m_autoStandbyData, state);
    if(status == AFM_STATUS_SUCCESS)
        notify(AFM_AUTOSTANDBY_NOTIFICATION_ID);
    else
    {
        qWarning() <<"parsingAutoStandbyNotification():parsing Failed!!! it contains wrong/partial data, so skip notifying";
    }
}
void SettingsAndSystemStatusInterface::onBluetoothStatusChanged(const QString &state, const QString &bluetoothInfo)
{
    eAFM_Status status;
    qInfo() << "SettingsAndSystemStatusInterface::onBluetoothStatusChanged: called from DBus, state = " << state.toUtf8().constData();
    qInfo() << "SettingsAndSystemStatusInterface::onBluetoothStatusChanged: called from DBus, bluetoothInfo = " << bluetoothInfo.toUtf8().constData();
    MEMSET_0(m_sysStatusNotifyInfo.m_sysStatusNotifyPayload.m_bluetoothData);
    status = SettingsAndSystemStatusParser::parsingBluetoothStatusNotification(m_sysStatusNotifyInfo.m_sysStatusNotifyPayload.m_bluetoothData, state, bluetoothInfo);
    if(status == AFM_STATUS_SUCCESS)
        notify(AFM_BLUETOOTH_NOTIFICATION_ID);
    else
    {
        qWarning() <<"parsingBluetoothStatusNotification():parsing Failed!!! it contains wrong/partial data, so skip notifying";
    }
}
void SettingsAndSystemStatusInterface::onSignalQualityStatusChanged(const QString &state)
{
    eAFM_Status status;
    qInfo() << "SettingsAndSystemStatusInterface::onSignalQualityStatusChanged: called from DBus, state = " << state.toUtf8().constData();
    MEMSET_0(m_sysStatusNotifyInfo.m_sysStatusNotifyPayload.m_signalQualityData);
    status = SettingsAndSystemStatusParser::parsingSignalQualityStatusNotification(m_sysStatusNotifyInfo.m_sysStatusNotifyPayload.m_signalQualityData, state);
    if(status == AFM_STATUS_SUCCESS)
        notify(AFM_SIGNAL_QUALITY_NOTIFICATION_ID);
    else
    {
        qWarning() <<"parsingSignalQualityStatusNotification():parsing Failed!!! it contains wrong/partial data, so skip notifying";
    }
}
void SettingsAndSystemStatusInterface::onSignalStatusChanged(const QString &state)
{
    eAFM_Status status;
    qInfo() << "SettingsAndSystemStatusInterface::onSignalStatusChanged: called from DBus, state = " << state.toUtf8().constData();
    MEMSET_0(m_sysStatusNotifyInfo.m_sysStatusNotifyPayload.m_signalStatusData);
    status = SettingsAndSystemStatusParser::parsingSignalStatusNotification(m_sysStatusNotifyInfo.m_sysStatusNotifyPayload.m_signalStatusData, state);
    if(status == AFM_STATUS_SUCCESS)
        notify(AFM_SIGNAL_STATUS_NOTIFICATION_ID);
    else
    {
        qWarning() <<"parsingSignalStatusNotification():parsing Failed!!! it contains wrong/partial data, so skip notifying";
    }
}
void SettingsAndSystemStatusInterface::onMGWSysStateChanged(const QString &state)
{
    eAFM_Status status;
    qInfo() << "SettingsAndSystemStatusInterface::onMGWSysStateChanged: called from DBus, state = " << state.toUtf8().constData();
    MEMSET_0(m_sysStatusNotifyInfo.m_sysStatusNotifyPayload.m_mgwSysStateData);
    status = SettingsAndSystemStatusParser::parsingMGWSysStatusNotification(m_sysStatusNotifyInfo.m_sysStatusNotifyPayload.m_mgwSysStateData, state);
    if(status == AFM_STATUS_SUCCESS)
        notify(AFM_MGW_SYS_STATE_NOTIFICATION_ID);
    else
    {
        qWarning() <<"parsingMGWSysStatusNotification():parsing Failed!!! it contains wrong/partial data, so skip notifying";
    }
}
void SettingsAndSystemStatusInterface::onDeviceThermalStateChanged(const QString &state)
{
    eAFM_Status status;
    qInfo() << "SettingsAndSystemStatusInterface::onDeviceThermalStateChanged: called from DBus, state = " << state.toUtf8().constData();
    MEMSET_0(m_sysStatusNotifyInfo.m_sysStatusNotifyPayload.m_devThermalStateData);
    status = SettingsAndSystemStatusParser::parsingDeviceThermalNotification(m_sysStatusNotifyInfo.m_sysStatusNotifyPayload.m_devThermalStateData, state);
    if(status == AFM_STATUS_SUCCESS)
        notify(AFM_DEV_THERMAL_STATE_NOTIFICATION_ID);
    else
    {
        qWarning() <<"parsingDeviceThermalNotification():parsing Failed!!! it contains wrong/partial data, so skip notifying";
    }
}
void SettingsAndSystemStatusInterface::onCASystemStatusChanged(const QString &type, const QString &event, const QString &state)
{
    eAFM_Status status;
    errno_t safeCStatus = EOK;
    int difference = -1;

    qInfo() << "SettingsAndSystemStatusInterface::onCASystemStatusChanged: called from DBus, type = " << type.toUtf8().constData();
    qInfo() << "SettingsAndSystemStatusInterface::onCASystemStatusChanged: called from DBus, event = " << event.toUtf8().constData();
    qInfo() << "SettingsAndSystemStatusInterface::onCASystemStatusChanged: called from DBus, state = " << state.toUtf8().constData();

    MEMSET_0(m_sysStatusNotifyInfo.m_sysStatusNotifyPayload.m_caSysStatusData);
    status = SettingsAndSystemStatusParser::parsingCASystemStatusNotification(m_sysStatusNotifyInfo.m_sysStatusNotifyPayload.m_caSysStatusData, type, event, state);

    //TODO - PVR_AUTHORIZATION_MODIFIED needs to be handled
    //ignore any other notification except CA_CARD_CONFIG_MODIFIED and CA_PERSONAL_BIT_MODIFIED for now

    if (status == AFM_STATUS_SUCCESS)
    {
        safeCStatus = strncmp_s(m_sysStatusNotifyInfo.m_sysStatusNotifyPayload.m_caSysStatusData.m_caSysStatusEvent,
                                AFM_MAX_CA_SYS_STATUS_EVENT_SIZE,
                                AFM_CA_CARD_CONFIG_MODIFIED_EVENT_TYPE,
                                strnlen_s(AFM_CA_CARD_CONFIG_MODIFIED_EVENT_TYPE, AFM_MAX_CA_SYS_STATUS_EVENT_SIZE),
                                &difference);
        if (safeCStatus == EOK)
        {
            if (difference != 0)
            {
                safeCStatus = strncmp_s(m_sysStatusNotifyInfo.m_sysStatusNotifyPayload.m_caSysStatusData.m_caSysStatusEvent,
                                    AFM_MAX_CA_SYS_STATUS_EVENT_SIZE,
                                    AFM_CA_PERSONAL_BIT_MODIFIED_EVENT_TYPE,
                                    strnlen_s(AFM_CA_PERSONAL_BIT_MODIFIED_EVENT_TYPE, AFM_MAX_CA_SYS_STATUS_EVENT_SIZE),
                                    &difference);
            }
            else
            {
                qWarning() <<"SettingsAndSystemStatusInterface::onCASystemStatusChanged - not found in configured settings list";
            }
        }
        else
        {
            qWarning() <<"SettingsAndSystemStatusInterface::onCASystemStatusChanged - safec failure";
        }
    }
    else
    {
        qWarning() <<"SettingsAndSystemStatusInterface::onCASystemStatusChanged - parsing Failed!!! it contains wrong/partial data, so skip notifying";
    }


    if (difference == 0)
    {
        notify(AFM_CA_SYS_STATUS_NOTIFICATION_ID);
    }
    else
    {
        qWarning() <<"SettingsAndSystemStatusInterface::onCASystemStatusChanged - Notified setting not found in configured settings list";
    }
}
void SettingsAndSystemStatusInterface::onSystemStateChanged(const QString &state)
{
    eAFM_Status status;
    qInfo() << "SettingsAndSystemStatusInterface::onSystemStateChanged: called from DBus, state = " << state.toUtf8().constData();
    MEMSET_0(m_sysStatusNotifyInfo.m_sysStatusNotifyPayload.m_sysStateData);
    status = SettingsAndSystemStatusParser::parsingSystemStatusNotification(m_sysStatusNotifyInfo.m_sysStatusNotifyPayload.m_sysStateData, state);
    if(status == AFM_STATUS_SUCCESS)
        notify(AFM_SYS_STATE_NOTIFICATION_ID);
    else
    {
        qWarning() <<"parsingSystemStatusNotification():parsing Failed!!! it contains wrong/partial data, so skip notifying";
    }
}
void SettingsAndSystemStatusInterface::onDeviceConnectionStatusChanged(const QString &state)
{
    eAFM_Status status;
    qInfo() << "SettingsAndSystemStatusInterface::onDeviceConnectionStatusChanged: called from DBus, state = " << state.toUtf8().constData();
    MEMSET_0(m_sysStatusNotifyInfo.m_sysStatusNotifyPayload.m_deviceConnectionData);
    status = SettingsAndSystemStatusParser::parsingDeviceConnectionStatusNotification(m_sysStatusNotifyInfo.m_sysStatusNotifyPayload.m_deviceConnectionData, state);
    if(status == AFM_STATUS_SUCCESS)
        notify(AFM_DEVICE_CONNECTION_STATUS_NOTIFICATION_ID);
    else
    {
        qWarning() <<"parsingDeviceConnectionStatusNotification():parsing Failed!!! it contains wrong/partial data, so skip notifying";
    }
}
void SettingsAndSystemStatusInterface::onStorageDeviceStatusChanged(const QString &state)
{
    eAFM_Status status;
    qInfo() << "SettingsAndSystemStatusInterface::onStorageDeviceStatusChanged: called from DBus, state = " << state.toUtf8().constData();
    MEMSET_0(m_sysStatusNotifyInfo.m_sysStatusNotifyPayload.m_diSKStatusData);
    status = SettingsAndSystemStatusParser::parsingStorageDeviceStatusNotification(m_sysStatusNotifyInfo.m_sysStatusNotifyPayload.m_diSKStatusData, state);
    if(status == AFM_STATUS_SUCCESS)
        notify(AFM_DISK_STATUS_NOTIFICATION_ID);
    else
    {
        qWarning() <<"parsingStorageDeviceStatusNotification():parsing Failed!!! it contains wrong/partial data, so skip notifying";
    }
}

void SettingsAndSystemStatusInterface::onReminderEventReceived(const QString &eventDetails)
{
    eAFM_Status status = AFM_STATUS_FAILED;
    qInfo() << "SettingsAndSystemStatusInterface::onReminderEventReceived: called from DBus, eventDetails = " << eventDetails.toUtf8().constData();
    MEMSET_0(m_sysStatusNotifyInfo.m_sysStatusNotifyPayload.m_reminderData);
    status = SettingsAndSystemStatusParser::parsingReminderEventNotification(m_sysStatusNotifyInfo.m_sysStatusNotifyPayload.m_reminderData, eventDetails);
    if(status == AFM_STATUS_SUCCESS)
        notify(AFM_REMINDER_NOTIFICATION_ID);
    else
    {
        qWarning() <<"parsingStorageDeviceStatusNotification():parsing Failed!!! it contains wrong/partial data, so skip notifying";
    }
}

void SettingsAndSystemStatusInterface::onProvisionStatusChanged(const QString &provStatus)
{
    eAFM_Status status = AFM_STATUS_SUCCESS;
    qInfo() << "SettingsAndSystemStatusInterface::onProvisionStatusChanged: called from DBus, provStatus = " << provStatus;
    MEMSET_0(m_provisionStatusInfo);
    status = SettingsAndSystemStatusParser::parsingProvisionStatusChanged(m_provisionStatusInfo, provStatus);
    if(status == AFM_STATUS_SUCCESS)
    {
        notifyProvisionEvent();
    }
    else
    {
        qWarning() <<"onProvisionStatusChanged():parsing Failed!!! it contains wrong/partial data, so skip notifying";
    }
}

void SettingsAndSystemStatusInterface::onCustomerInfoChanged(const QString &customerInfo)
{
    eAFM_Status status = AFM_STATUS_FAILED;
    qInfo() << "SettingsAndSystemStatusInterface::onCustomerInfoChanged: called from DBus, customerInfo = " << customerInfo.toUtf8().constData();
    MEMSET_0(m_sysStatusNotifyInfo.m_sysStatusNotifyPayload.m_customerData);
    status = SettingsAndSystemStatusParser::parsingCustomerInfoChanged(m_sysStatusNotifyInfo.m_sysStatusNotifyPayload.m_customerData, customerInfo);
    if(status == AFM_STATUS_SUCCESS)
        notify(AFM_CUSTOMER_INFO_NOTIFICATION_ID);
    else
    {
        qWarning() <<"onCustomerInfoChanged():parsing Failed!!! it contains wrong/partial data, so skip notifying";
    }
}

/*
* @brief reportSTBSettingChangeEvent() : sends a STB Setting Change message to AFM Task to handle.
*/
void SettingsAndSystemStatusInterface::reportSTBSettingChangeEvent(const tAFM_STBSettingChangeEventInfo &stbSettingChangeInfo,
                                                                  eAFM_Event eventId)
{
    eAFM_Status status = AFM_STATUS_FAILED;

    if (m_osUtilsInstance != NULL)
    {
        mqd_t msgQueue = m_osUtilsInstance->msgQueueOpen(AFM_TASK_MSQ_INDEX);
        if (msgQueue != -1)
        {
            tAFM_EventInfo afmEventInfo;
            MEMSET_0(afmEventInfo.m_eventPayload.m_stbSettingChngEventData);

            afmEventInfo.m_eventId = eventId;
            afmEventInfo.m_eventPayload.m_stbSettingChngEventData = stbSettingChangeInfo;

            status = m_osUtilsInstance->msgQueueSend (msgQueue, &afmEventInfo, sizeof(afmEventInfo));

            if (status != AFM_STATUS_SUCCESS)
            {
                qWarning() << "Unable to send msg to queue, m_eventId = " << afmEventInfo.m_eventId ;
            }
            else
            {
                qInfo() << "Successfully Posted event info to AFM, m_eventId = " << afmEventInfo.m_eventId;
            }
            status = m_osUtilsInstance->msgQueueClose(&msgQueue);
        }
        else
        {
            qWarning() << "Invalid msg queue(AFM_TASK_MSQ_INDEX)" ;
        }
    }
    else
    {
        qWarning() << "OS Util Instance in Unavailable";
    }
}

void SettingsAndSystemStatusInterface::onSettingsChanged(const QString &state)
{
    eAFM_Status status;
    tAFM_STBSettingChangeEventInfo stbSettingsChangeInfo;

    qInfo() << "onSettingsChanged: Called from DBus, state = " << state.toUtf8().constData();

    status = SettingsAndSystemStatusParser::parsingSettingsChangedNotification(stbSettingsChangeInfo,
                                                                               state, m_settingsList);
    if(status == AFM_STATUS_SUCCESS)
    {
        reportSTBSettingChangeEvent(stbSettingsChangeInfo, AFM_EVENT_REPORT_STB_SETTINGS_CHANGE);
    }
    else
    {
        qWarning() << "onSettingsChanged: Input settings is not matching with the settings list supported for this profile" ;
    }
}

void SettingsAndSystemStatusInterface::onSettingsInitialized(const QString &settingsList)
{
    QJsonObject jObj = QJsonObject();
    tAFM_STBSettingChangeEventInfo stbSettingsChangeData;
    QByteArray jsonBytes = settingsList.toLocal8Bit();
    QJsonParseError error;
    QJsonDocument jsonDoc = QJsonDocument::fromJson(jsonBytes, &error);
    eAFM_Status status = AFM_STATUS_SUCCESS;
    int index = 0;

    MEMSET_0(stbSettingsChangeData);

    qInfo() << "onSettingsInitialized: called from DBus, state = " << settingsList.toUtf8().constData();

    if (jsonDoc.isNull() || jsonDoc.isEmpty()){
        if (jsonDoc.isNull())
            qWarning() << "onSettingsInitialized(): Failed to create JSON doc jsonDoc.isNull";
        else
            qWarning() << "onSettingsInitialized(): Failed to create jsonDoc.isEmpty ";
    }
    else
    {
        if (jsonDoc.isObject())
        {
            jObj = jsonDoc.object();
            if(jObj.isEmpty())
            {
                qWarning() << "onSettingsInitialized: json_obj.isEmpty";
            }
            else
            {
                QVariantMap parsedJson = jObj.toVariantMap();
                for (index=0; index < m_settingsList.size(); index++)
                {
                    if (m_settingsList.at(index).isEmpty() == false)
                    {
                        if (true == parsedJson.contains(m_settingsList.at(index)))
                        {
                            QString qStringVal = parsedJson.value(m_settingsList.at(index)).toString();
                            if (qStringVal.isEmpty() == false)
                            {
                                strncpy(stbSettingsChangeData.m_settingsValue,qStringVal.toUtf8(), (AFM_MAX_SYS_SETTING_VALUE_SIZE-1));
                                stbSettingsChangeData.m_settingsValue[AFM_MAX_SYS_SETTING_VALUE_SIZE-1] = '\0';

                                QString qStringKey = m_settingsList.at(index);
                                strncpy(stbSettingsChangeData.m_settingsName, qStringKey.toUtf8(), (AFM_MAX_SYS_SETTING_NAME_SIZE-1));
                                stbSettingsChangeData.m_settingsName[AFM_MAX_SYS_SETTING_NAME_SIZE-1] = '\0';

                                reportSTBSettingChangeEvent(stbSettingsChangeData, AFM_EVENT_REPORT_STB_SETTINGS_CHANGE);
                            }
                            else
                            {
                                qWarning() << "onSettingsInitialized: searched settings value is Empty for " << m_settingsList.at(index);
                                status = AFM_STATUS_FAILED;
                            }
                        }
                        else
                        {
                            qWarning() << "onSettingsInitialized: searched settings not present in the notified data";
                            status = AFM_STATUS_FAILED;
                        }
                    }
                    else
                    {
                        qWarning() << "onSettingsInitialized: setting to be searched is NULL";
                        status = AFM_STATUS_FAILED;
                    }
                }
                if (status == AFM_STATUS_SUCCESS)
                {
                    reportSTBSettingChangeEvent(stbSettingsChangeData, AFM_EVENT_BOOTUP_STB_SETTINGS_ACQUIRE_COMPLETE);
                }
                else
                {
                    qWarning() << "onSettingsInitialized: Not all or none of searched settings  present in the notified data";
                }
            }
        }
        else
        {
            qWarning() << "onSettingsInitialized: jsonDoc.isObject = NULL";
        }
    }
}

/*
* @brief sendNotificationEvent() : sends a Notification message(IPC) to AFM Task to handle.
*/
void SettingsAndSystemStatusInterface::sendNotificationEvent( eAFM_Event eventId,
                                                                    eAFM_MsgQ_Priority priority)
{
    eAFM_Status notificationStatus = AFM_STATUS_SUCCESS;

    if (m_osUtilsInstance != NULL)
    {
        mqd_t msgQueue = m_osUtilsInstance->msgQueueOpen(AFM_TASK_MSQ_INDEX);
        if (msgQueue != -1)
        {
            tAFM_EventInfo eventInfo;
            QString eventType;
            eventInfo.m_eventId = eventId;
            switch(eventId)
            {
                case AFM_EVENT_HANDLE_SYSTEM_STATUS_NOTIFICATION:
                {
                    eventInfo.m_eventPayload.m_sysStatusNotifyInfo =  m_sysStatusNotifyInfo;
                    eventType = "SYSTEM_STATUS";
                }
                break;

                case AFM_EVENT_HANDLE_PROVISION_STATUS_NOTIFICATION:
                {
                    eventInfo.m_eventPayload.m_provisionStatusInfo =  m_provisionStatusInfo;
                    eventType = "PROVISION_STATUS";
                }
                break;

                default:
                {
                    qWarning() << "Unable to send msg to queue, invalid eventId = " << eventId;
                    notificationStatus = AFM_STATUS_FAILED;
                }
                break;
            }
            if(notificationStatus == AFM_STATUS_SUCCESS)
            {
                uint32_t event_size = sizeof(eventInfo);
                notificationStatus = m_osUtilsInstance->msgQueueSend (msgQueue,
                                                                     &eventInfo,
                                                                     event_size,
                                                                     priority);
                if (notificationStatus != AFM_STATUS_SUCCESS)
                {
                    qWarning() << "Unable to send msg to queue, eventType = "<< eventType
                        << ", eventId = "<< eventId;
                }
                else
                {
                    qInfo() << "Successfully Posted notification to AFM, eventType = "<< eventType
                        << ", eventId = "<< eventId;
                }
            }
            notificationStatus = m_osUtilsInstance->msgQueueClose(&msgQueue);
        }
        else
        {
            qWarning() << "SettingsAndSystemStatusInterface::sendNotificationEvent():Invalid msg queue(AFM_MASTER_SERVER_INDEX), m_sysStatusNotifyId = " << m_sysStatusNotifyInfo.m_sysStatusNotifyId;
        }
    }
    else
    {
        qWarning() << "SettingsAndSystemStatusInterface::sendNotificationEvent():OS Util Instance in Unavailable, m_sysStatusNotifyId = " << m_sysStatusNotifyInfo.m_sysStatusNotifyId;
    }
}

/**
 * @brief enableBootupSettingsNotification() - Inform middleware to initiate the settings notification
 * @param None
 * @return Returns AFM_STATUS_SUCCESS on Success & AFM_STATUS_FAILED on failure.
 */
eAFM_Status SettingsAndSystemStatusInterface::enableBootupSettingsNotification (void)
{
    eAFM_Status status = AFM_STATUS_FAILED;

    AFMRPCClient* pafmRPCClientInstance = AFMRPCClient::getInstance();
    if (NULL == pafmRPCClientInstance)
    {
        qWarning() << "Invalid AFM RPC Client Instance";
    }
    else
    {
        status = pafmRPCClientInstance->enableBootupSettingsNotification();
    }

    return status;
}

/**
 * @brief notifyAppSettingsToSTB() - Inform middleware on App settings change.
 * @param settingName - Name of the setting
 * @param settingValue - Value of the setting
 * @return Returns AFM_STATUS_SUCCESS on Success & AFM_STATUS_FAILED on failure.
 */
eAFM_Status SettingsAndSystemStatusInterface::notifyAppSettingsToSTB(QString settingName, QString settingValue)
{
    eAFM_Status status = AFM_STATUS_FAILED;

    AFMRPCClient* pafmRPCClientInstance = AFMRPCClient::getInstance();
    if (NULL == pafmRPCClientInstance)
    {
        qWarning() << "Invalid AFM RPC Client Instance";
    }
    else
    {
        status = pafmRPCClientInstance->changeSTBSettings(settingName, settingValue);
    }

    return status;
}

}



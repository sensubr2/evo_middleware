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
* SettingsAndSystemStatusInterface.h
* ==================
* @brief  This File receives Settings and System status recieved through DBUS, sent by NSClient.
 *        The notifications are in JSON format so parsing will be done here and.
 *        Since AFM(Application Framework Manager) demands the notification to be in 8bit
 *        string format, so that it can read easily and take decision based on notification state.
*/

#ifndef SETTINGS_AND_SYSTEM_STATUS_INTERFACE_H
#define SETTINGS_AND_SYSTEM_STATUS_INTERFACE_H

#include <QObject>
#include "notification_interface.h"
#include "AFMDefs.h"
#include "AFMOsUtils.h"
#include "Configuration.h"

namespace cmaf_appframeworkmgr{

class SettingsAndSystemStatusInterface : public Configuration
{
    Q_OBJECT

public:
    SettingsAndSystemStatusInterface();
    ~SettingsAndSystemStatusInterface();
    eAFM_Status init (QList<int> sysStatusNotifyList, QStringList settingsList, bool isProvisionSupported);
    eAFM_Status term (void);
    void updateNotificationSendingPriority(QList<int> sysStatusNotifyList, eAFM_MsgQ_Priority priority);

    /**
     * @brief enableBootupSettingsNotification() - Inform middleware to initiate the Bootup settings notification
     * @param None
     * @return Returns AFM_STATUS_SUCCESS on Success & AFM_STATUS_FAILED on failure.
     */
    eAFM_Status enableBootupSettingsNotification (void);

    /**
     * @brief notifyAppSettingsToSTB() - Inform middleware on App settings change.
     * @param settingName - Name of the setting
     * @param settingValue - Value of the setting
     * @return Returns AFM_STATUS_SUCCESS on Success & AFM_STATUS_FAILED on failure.
     */
    eAFM_Status notifyAppSettingsToSTB(QString settingName, QString settingValue);

private:
    tAFM_SysStateNotifyInfo m_sysStatusNotifyInfo;
    tAFM_ProvisionStatusInfo m_provisionStatusInfo;

    AFMOsUtils *m_osUtilsInstance;
    QList<int> m_sysStatusNotifyList;       // List of Supported System Status Notifications
    eAFM_MsgQ_Priority m_notificationPriority[AFM_MAX_NOTIFICATION_ID];
    QStringList     m_settingsList;         // List of Supported settings

public :
Q_SIGNALS:
    void presentationStatusChanged(QString signal);
    void broadcastDataChanged(QString type, QString status);
    void tdtChanged(QString state);
    void totChanged(int offset);
    void recordStatusChanged(QString type, QString reason, QString contentId);
    void caStatusChanged(QString type, QString status);
    void conflict(QString type, QString conflictInfo);
    void interactiveStatusChanged(QString type,QString interactiveInfo);
    void mediaGatewayStatusChanged(QString state,QString mgwStatusInfo);
    void wifiStatusChanged(QString state);
    void networkStatusChanged(QString state);
    void nwmStatusChanged(QString state);
    void deviceInfoStatusChanged(QString state,QString deviceInfo);
    void pingStatusChanged(QString state,QString pingStatusInfo);
    void autoStandbyStatusChanged(QString state);
    void signalQualityStatusChanged(QString state);
    void signalStatusChanged(QString state);
    void bluetoothStatusChanged(QString state, QString bluetoothInfo);
    void mgwSysStateChanged(QString state);
    void deviceThermalStateChanged(QString state);
    void caSystemStatusChanged(QString type, QString event, QString state);
    void systemStateChanged(QString state);
    void deviceConnectionStatusChanged(const QString &state);
    void storageDeviceStatusChanged(const QString &state);
    void settingsChanged(const QString &state);
    void settingsInitialized(const QString &settingsList);
    void reminderEventReceived(const QString &eventDetails);
    void provisionStatusChanged(const QString &provStatus);
    void customerInfoChanged(const QString &customerInfo);

public slots:
    void onPresentationStatusChanged(const QString &signal);
    void onBroadcastDataChanged(const QString &type, const QString &status);
    void onTdtChanged(const QString &state);
    void onTotChanged(const int offset);
    void onRecordStatusChanged(const QString &type, const QString &reason, const QString &contentId);
    void onCAStatusChanged(const QString &type, const QString &status);
    void onConflict(const QString &type, const QString &conflictInfo);
    void onInteractiveStatusChanged(const QString &type, const QString &interactiveInfo);
    void onMediaGatewayStatusChanged(const QString &state, const QString &mgwStatusInfo);
    void onWifiStatusChanged(const QString &state);
    void onNetworkStatusChanged(const QString &state);
    void onNWMStatusChanged(const QString &state);
    void onDeviceInfoStatusChanged(const QString &state, const QString &deviceInfo);
    void onPingStatusChanged(const QString &state, const QString &pingStatusInfo);
    void onAutoStandbyStatusChanged(const QString &state);
    void onSignalQualityStatusChanged(const QString &state);
    void onSignalStatusChanged(const QString &state);
    void onBluetoothStatusChanged(const QString &state, const QString &bluetoothInfo);
    void onMGWSysStateChanged(const QString &state);
    void onDeviceThermalStateChanged(const QString &state);
    void onCASystemStatusChanged(const QString &type, const QString &event, const QString &state);
    void onSystemStateChanged(const QString &state);
    void onDeviceConnectionStatusChanged(const QString &state);
    void onStorageDeviceStatusChanged(const QString &state);
    void onSettingsChanged(const QString &state);
    void onSettingsInitialized(const QString &state);
    void onReminderEventReceived(const QString &eventDetails);
    void onProvisionStatusChanged(const QString &provStatus);
    void onCustomerInfoChanged(const QString &customerInfo);


private:
    NotificationPresentationNotifierInterface* getPresentationNotifierInstance();
    NotificationBroadcastDataNotifierInterface* getBroadcastDataNotifierInstance();
    NotificationTdtUpdateNotifierInterface* getTdtUpdateNotifierInstance();
    NotificationTotUpdateNotifierInterface* getTotUpdateNotifierInstance();
    NotificationRecordStatusNotifierInterface* getRecordStatusNotifierInstance();
    NotificationCANotifierInterface* getCANotifierInstance();
    NotificationConflictNotifierInterface* getConflictNotifierInstance();
    NotificationInteractiveNotifierInterface* getInteractiveNotifierInstance();
    NotificationMediaGatewayNotifierInterface* getMediaGatewayNotifierInstance();
    NotificationWifiNotifierInterface* getWifiNotifierInstance();
    NotificationNetworkNotifierInterface* getNetworkNotifierInstance();
    NotificationNWMNotifierInterface* getNWMNotifierInstance();
    NotificationDeviceInfoNotifierInterface* getDeviceInfoNotifierInstance();
    NotificationPingStatusNotifierInterface* getPingStatusNotifierInstance();
    NotificationAutoStandbyNotifierInterface* getAutoStandbyNotifierInstance();
    NotificationSignalQualityNotifierInterface* getSignalQualityNotifierInstance();
    NotificationSignalStatusNotifierInterface* getSignalStatusNotifierInstance();
    NotificationBluetoothNotifierInterface* getBluetoothNotifierInstance();
    NotificationMGWSysStateNotifierInterface* getMGWSysStateNotifierInstance();
    NotificationDeviceThermalStateNotifierInterface* getDeviceThermalStateNotifierInstance();
    NotificationCASystemNotifierInterface* getCASystemNotifierInstance();
    NotificationSystemStateNotifierInterface* getSystemStateNotifierInstance();
    NotificationStorageDeviceStatusNotifierInterface* getStorageDeviceStatusNotifierInstance();
    NotificationDeviceConnectionStatusNotifierInterface* getDeviceConnectionStatusNotifierInstance();
    NotificationAFMSettingsNotifierInterface* getSettingsNotifierInstance();
    NotificationReminderEventNotifierInterface* getReminderNotifierInstance();
    NotificationProvisionStatusNotifierInterface* getProvisionStatusNotifierInstance();
    NotificationCustomerInfoNotifierInterface* getCustomerInfoNotifierInstance();

    void notify(eAFM_SysStatusNotifyId event);
    void notifyProvisionEvent(void);

    /*
    * @brief sendNotificationEvent() : sends a Notification message(IPC) to AFM Task to handle.
    */
    void sendNotificationEvent(eAFM_Event eventId, eAFM_MsgQ_Priority priority);

    /*
    * @brief setupOSUtils() 1.Creates an instance of common OS utility functionality to access Message Queue
    *                         that is accessible across Application Framework Manager Interfaces / Modules.
    *                         Since Notification messsage needs to be posted to AFM task.
    * @return Returns AFM_STATUS_SUCCESS on Success & AFM_STATUS_FAILED on failure.
    */
    eAFM_Status setupOSUtils(void);

    /*
    * @brief setupDBusConnection() Establishes connection for the given System Notification list to
    *                               the DBUS = "com.cisco.notification".
    * @param sysStatusNotifyList - list of System Status Notifications AFM needs/has to handle.
    */
    eAFM_Status setupDBusConnection(QList<int> sysStatusNotifyList);

    /*
    * @brief freeDBUSConnectionInstance() frees all valid Notifications instance that are connected to DBUS
    */
    void freeDBUSConnectionInstance(void);

    /*
    * @brief freeDBUSConnectionInstance() frees all valid System Status
    *        Notifications instance that are connected to DBUS
    */
    void freeSystemStatusDBUSConnectionInstance(void);

    /*
    * @brief freeProvisionStatusDBUSConnectionInstance() frees valid Provision Status
    *        Notifications instance that are connected to DBUS
    */
    void freeProvisionStatusDBUSConnectionInstance(void);

    /*
    * @brief disconnectInstanceWithDBUSConnection() disconnects all valid connected
    *       Notification instances to DBUS
    */
    void disconnectInstanceWithDBUSConnection(void);

    /*
    * @brief disconnectSystemStatusInstanceWithDBUSConnection() disconnects all valid connected
    *       System Status Notification instances to DBUS
    */
    void disconnectSystemStatusInstanceWithDBUSConnection(void);

    /*
    * @brief disconnectProvisionStatusInstanceWithDBUSConnection() disconnects valid connected
    *       Provision Status Notification instances to DBUS
    */
    void disconnectProvisionStatusInstanceWithDBUSConnection(void);

    /*
    * @brief resetNotificationSendingPriorityToDefault() update all System Notifications msg queue
    *                    priority to AFM_MSGQ_PRIO_DEFAULT. This priority is used while sending
    *                    notification message to AFM Task.
    */
    void resetNotificationSendingPriorityToDefault(void);

    /*
    * @brief freeNotificationResource() Free all resources
    *                                       1. free common OS utility instance.
    *                                       2. Disconnect Notification Instance with DBUS.
    *                                       3. free those instances.
    *                                       4. clear sysStatusNotifyList
    */
    void freeNotificationResource(void);

    /*
    * @brief initSettings - Initializes the settings list
    * @param settingsList - list of System Settings List.
    * @return Returns AFM_STATUS_SUCCESS on Success & AFM_STATUS_FAILED on failure.
    */
    eAFM_Status initSettings(QStringList settingsList);

    /*
    * @brief termSettings() Free all settings resources
    * @return Returns AFM_STATUS_SUCCESS
    */
    eAFM_Status termSettings(void);

    /*
    * @brief reportSTBSettingChangeEvent() : sends a STB Setting Change message to AFM Task to handle.
    */
    void reportSTBSettingChangeEvent(const tAFM_STBSettingChangeEventInfo &stbSettingChangeInfo,
                                    eAFM_Event eventId);

    /*
    * @brief initSettings - Initializes the settings list
    * @return Returns AFM_STATUS_SUCCESS on Success & AFM_STATUS_FAILED on failure.
    */
    eAFM_Status setupProvisionInfoDBusConnection (void);
};

}

#endif // SETTINGS_AND_SYSTEM_STATUS_INTERFACE_H

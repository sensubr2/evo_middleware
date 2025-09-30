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
* SettingsAndSystemStatusParser.h
* ==================
* @brief  This File Parses the Settings and System status received through DBUS, sent by NSClient.
 *        The notifications are in JSON format, and parsing is required
 *        Since AFM(Application Framework Manager) demands the notification to be in 8bit
 *        string format, so that it can read easily and take decision based on notification state.
*/

#ifndef SETTINGS_AND_SYSTEM_STATUS_PARSER
#define SETTINGS_AND_SYSTEM_STATUS_PARSER

#include <QObject>
#include "AFMDefs.h"

namespace cmaf_appframeworkmgr{

    class SettingsAndSystemStatusParser : public QObject
    {
        Q_OBJECT

        private:
            SettingsAndSystemStatusParser();
            ~SettingsAndSystemStatusParser();
        public:
        static eAFM_Status parsingPresentationNotification(tAFM_PresentationInfo &presentationData,
                                                            const QString signal);
        static eAFM_Status parsingBroadcastNotification(tAFM_BroadcastDataInfo &broadcastData,
                                                        const QString type, const QString status);
        static eAFM_Status parsingTdtNotification(tAFM_TDTInfo &tdtData,
                                                const QString state);
        static void parsingTotNotification(tAFM_TOTInfo &totData,
                                                int offset);
        static eAFM_Status parsingRecordNotification(tAFM_RecordInfo &recordData,
                                                    const QString type,
                                                    const QString reason,
                                                    const QString contentId);
        static eAFM_Status parsingCAStatusNotification(tAFM_CAStatusInfo &caStatusData,
                                                    const QString type,
                                                    const QString status);
        static eAFM_Status parsingConflictStatusNotification(tAFM_ConflictInfo &conflictData,
                                                            const QString type,
                                                            const QString conflictInfo);
        static eAFM_Status parsingInteractiveStatusNotification(tAFM_InteractiveInfo &interactiveData,
                                                                const QString type,
                                                                const QString interactiveInfo);
        static eAFM_Status parsingMediaGatewayStatusNotification(tAFM_MGWInfo &mgwData,
                                                                    const QString type,
                                                                    const QString mgwStatusInfo);
        static eAFM_Status parsingWifiStatusNotification(tAFM_WifiStatusInfo &wifiStatusData,
                                                        const QString state);
        static eAFM_Status parsingNetworkStatusNotification(tAFM_NetworkInfo &networkData,
                                                            const QString state);
        static eAFM_Status parsingNWMStatusNotification(tAFM_NWMInfo &nwmData,
                                                            const QString state);
        static eAFM_Status parsingDeviceInfoStatusNotification(tAFM_DeviceInfo &deviceInfoData,
                                                                const QString state,
                                                                const QString deviceInfo);
        static eAFM_Status parsingPingStatusNotification(tAFM_PingStatusInfo &pingStatusData,
                                                        const QString state,
                                                        const QString pingStatusInfo);
        static eAFM_Status parsingAutoStandbyNotification(tAFM_AutoStandbyInfo &autoStandbyData,
                                                        const QString state);
        static eAFM_Status parsingBluetoothStatusNotification(tAFM_BluetoothInfo &bluetoothData,
                                                                const QString type,
                                                                const QString bluetoothInfo);
        static eAFM_Status parsingSignalQualityStatusNotification(tAFM_SignalQualityInfo &signalQualityData,
                                                                    const QString state);
        static eAFM_Status parsingSignalStatusNotification(tAFM_SignalStatusInfo &m_signalStatusData,
                                                            const QString qString);
        static eAFM_Status parsingMGWSysStatusNotification(tAFM_MGWSysStateInfo &mgwSysStateData,
                                                            const QString signal);
        static eAFM_Status parsingDeviceThermalNotification(tAFM_DevThermalStateInfo &devThermalStateData,
                                                                const QString qString);
        static eAFM_Status parsingCASystemStatusNotification(tAFM_CASysStatusInfo &caSysStatusData,
                                                                const QString type,
                                                                const QString event,
                                                                const QString state);
        static eAFM_Status parsingSystemStatusNotification(tAFM_SysStateInfo &sysStateData,
                                                            const QString state);
        static eAFM_Status parsingDeviceConnectionStatusNotification(tAFM_DeviceConnectionStatus &deviceConnection,
                                                                            const QString state);
        static eAFM_Status parsingStorageDeviceStatusNotification(tAFM_DiskStatus &diSKStatusData,
                                                            const QString state);
        static eAFM_Status parsingSettingsChangedNotification(tAFM_STBSettingChangeEventInfo &stbSettingChangeData,
                                                                            const QString state, QStringList settingsList);
        static eAFM_Status parsingReminderEventNotification(tAFM_ReminderInfo &reminderData,
                                                            const QString eventDetails);
        static eAFM_Status parsingProvisionStatusChanged(tAFM_ProvisionStatusInfo &provStatusInfo,
                                                                    const QString provStatus);
        static eAFM_Status parsingCustomerInfoChanged(tAFM_CustomerInfo &customerInfoData,
                                                                    const QString customerInfo);

    };
}
#endif /*SETTINGS_AND_SYSTEM_STATUS_PARSER*/


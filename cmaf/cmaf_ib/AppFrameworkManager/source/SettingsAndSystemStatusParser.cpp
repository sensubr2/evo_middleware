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
* SettingsAndSystemStatusParser.cpp
* ==================
* @brief  This File Parses the settings and system status received through DBUS, sent by NSClient.
 *        The notifications are in JSON format, and parsing is required
 *        Since AFM(Application Framework Manager) demands the notification to be in 8bit
 *        string format, so that it can read easily and take decision based on notification state.
 *        This file is created for parsing functionality and kept as saperate file for modularity.
 *        No need to create an object since it has only this functionlity.
 *
*/
#include <QObject>
#include <QJsonDocument>
#include <QDebug>
#include <QJsonObject>
#include <QJsonArray>
#include "SettingsAndSystemStatusParser.h"
#include "SettingsAndSystemStatusJSONFields.h"
#include "cmaflogger.h"
#include "safe_lib.h"

#define CHECK_STATUS_TO_EXIT(x)  if(x == AFM_STATUS_FAILED)\
                                 {\
                                    qWarning() << "SettingsAndSystemStatusParser.cpp, Parsing Notification failed!!! Exit at Line no = "<<__LINE__;\
                                    return x;\
                                }
static char gPersonalBitTypes[AFM_PERSONAL_BITS_MAX][AFM_MAX_CA_PERSONAL_BIT_TYPE_SIZE] = {
                                                                                            "isCommercial",
                                                                                            "isPartialDisconnect"
                                                                                          };

namespace cmaf_appframeworkmgr{

    SettingsAndSystemStatusParser::SettingsAndSystemStatusParser(){
    }
    SettingsAndSystemStatusParser::~SettingsAndSystemStatusParser()
    {
    }

    /*
    * @brief getQJsonObjectFromJSONQString() : extract QJsonObject from a JSON Qstring for parsing/accessing
    *                                           JSON string.
    * @param qstring - this is QString in JSON format.
    * @param jObj - QJsonObject pointing to JSON string.
    * @return Returns AFM_STATUS_SUCCESS on Success & AFM_STATUS_FAILED on failure.
    */
    static eAFM_Status getQJsonObjectFromJSONQString(const QString &qstring, QJsonObject &jObj )
    {
        QJsonParseError error;
        QByteArray jsonBytes = qstring.toLocal8Bit();
        QJsonDocument jsonDoc = QJsonDocument::fromJson(jsonBytes, &error);
        eAFM_Status status = AFM_STATUS_SUCCESS;

        if(jsonDoc.isNull() || jsonDoc.isEmpty()){
            if(jsonDoc.isNull())
                qWarning() <<"getQJsonObjectFromJSONQString():Failed to create JSON doc jsonDoc.isNull";
            else
                qWarning() << "getQJsonObjectFromJSONQString():Failed to create jsonDoc.isEmpty ";
            status = AFM_STATUS_FAILED;
        }
        else
        {
            if(jsonDoc.isObject())
            {
                jObj = jsonDoc.object();
                if(jObj.isEmpty())
                {
                    qWarning() << "getQJsonObjectFromJSONQString():json_obj.isEmpty";
                    status = AFM_STATUS_FAILED;
                }
            }
            else
            {
                qWarning() << "getQJsonObjectFromJSONQString():jsonDoc.isObject == NULL";
                status = AFM_STATUS_FAILED;
            }
        }
        return status;
    }
    /*
    * @brief update8bitStringFromQString() : update 8bit string from given Qstring
    * @param dest - output 8bit format destination string.
    * @param jObj - input source QString.
    * @param maxStringLength - max possible length of source string.
    */
    static eAFM_Status update8bitStringFromQString(char* dest, QString qString, unsigned int maxStringLength)
    {
        eAFM_Status status = AFM_STATUS_SUCCESS;
        if(qString.isNull() || dest == NULL)
        {
            if(dest)
                qWarning() << "update8bitStringFromQString():qString.isNull";
            else
                qWarning() << "update8bitStringFromQString():dest == NULL";
            status = AFM_STATUS_FAILED;
        }
        else
        {
            strncpy(dest, qString.toUtf8().constData(), maxStringLength);
            dest[maxStringLength-1] = '\0';/*in case source is more than dest, this is to avoid crash/corruption while accesing dest*/
        }
        return status;
    }
    /*
    * @brief update8bitStringFromJSONString() : update 8bit string from given QJsonObject
    * @param dest - output 8bit format destination string.
    * @param tag - it is a name in JSON string's name-value feild.
    * @param jObj - input QJsonObject.
    * @param maxStringLength - max possible length of source string of given tag.
    */
    static eAFM_Status update8bitStringFromJSONString(char* dest, const char* tag, QJsonObject jObj, unsigned int maxStringLength)
    {
        eAFM_Status status = AFM_STATUS_SUCCESS;
        if(jObj.isEmpty() || dest == NULL || tag == NULL)
        {
            if(jObj.isEmpty())
                qWarning() << "update8bitStringFromJSONString():jObj.isEmpty";
            if(dest == NULL)
                qWarning() << "update8bitStringFromJSONString():dest = NULL";
            if(tag == NULL)
                qWarning() << "update8bitStringFromJSONString():tag = NULL";
            else
                qWarning() << "update8bitStringFromJSONString():failed for tag = \""<<tag<<"\"";
            status = AFM_STATUS_FAILED;
        }
        else
        {
            QJsonValue value = jObj.value(tag);
            if(value.isNull() == false &&
                value.type() == QJsonValue::String)
            {
                QString qString = value.toString();
                status = update8bitStringFromQString(dest, qString, maxStringLength);
                if(status != AFM_STATUS_SUCCESS)
                    qWarning() << "update8bitStringFromJSONString():update8bitStringFromQString():failed for name tag = \""<<tag<< "\"";
            }
            else
            {
                if(value.isNull())
                    qWarning() << "update8bitStringFromJSONString():value = NULL for name tag = \""<<tag<< "\"";
                else
                    qWarning() << "update8bitStringFromJSONString():value of name tag = \""<<tag<< "\" is not in string format, value.type() = "<<value.type();
                status = AFM_STATUS_FAILED;
            }
        }
        return status;
    }
    /*
    * @brief updateIntFromJSONString() : update 32bit int from given QJsonObject
    * @param dest - output 32bit format destination integer.
    * @param tag - it is a name in JSON string's name-value feild.
    * @param jObj - input QJsonObject.
    */
    static eAFM_Status updateIntFromJSONString(uint32_t* dest, const char* tag, QJsonObject jObj)
    {
        eAFM_Status status = AFM_STATUS_SUCCESS;
        if(jObj.isEmpty() || dest ==NULL)
        {
            if(jObj.isEmpty())
                qWarning() << "updateIntFromJSONString():jObj.isEmpty";
            if(dest == NULL)
                qWarning() << "updateIntFromJSONString():dest = NULL";
            if(tag == NULL)
                qWarning() << "updateIntFromJSONString():tag = NULL";
            else
                qWarning() << "updateIntFromJSONString():failed for tag = \""<<tag<<"\"";
            status = AFM_STATUS_FAILED;
        }
        else
        {
            QJsonValue value = jObj.value(tag);
            if(value.isNull() == false &&
                value.type() == QJsonValue::Double)
            {
                *dest = value.toInt();
            }
            else
            {
                if(value.isNull())
                    qWarning() << "updateIntFromJSONString():value = NULL for name tag = \""<<tag<< "\"";
                else
                    qWarning() << "updateIntFromJSONString():value of name tag = \""<<tag<< "\" is not in int format, value.type() = "<<value.type();
                status = AFM_STATUS_FAILED;
            }
        }
        return status;
    }
    /*
    * @brief updateBoolFromJSONString() : update Bool from given QJsonObject
    * @param dest - output bool value extracted from json.
    * @param tag - it is a name in JSON string's name-value feild.
    * @param jObj - input QJsonObject.
    */
    static eAFM_Status updateBoolFromJSONString(bool* dest, const char* tag, QJsonObject jObj)
    {
        eAFM_Status status = AFM_STATUS_SUCCESS;
        if(jObj.isEmpty() || dest == NULL || tag == NULL)
        {
            qInfo() << "updateBoolFromJSONString :: jObj.isEmpty() || dest ==NULL ";

            if(jObj.isEmpty())
                qWarning() << "updateBoolFromJSONString():jObj.isEmpty";
            if(dest == NULL)
                qWarning() << "updateBoolFromJSONString():dest = NULL";
            if(tag == NULL)
                qWarning() << "updateBoolFromJSONString():tag = NULL";
            else
                qWarning() << "updateBoolFromJSONString():failed for tag = \""<<tag<<"\"";
            status = AFM_STATUS_FAILED;
        }
        else
        {
            QJsonValue value = jObj.value(tag);
            if(value.isNull() == false &&
                value.type() == QJsonValue::Bool)
            {
                qDebug() << "updateBoolFromJSONString "<<value.toBool();
                *dest = value.toBool();
            }
            else
            {
                if(value.isNull())
                    qWarning() << "updateBoolFromJSONString():value = NULL for name tag = \""<<tag<< "\"";
                else
                    qWarning() << "updateBoolFromJSONString():value of name tag = \""<<tag<< "\" is not in int format, value.type() = "<<value.type();
                status = AFM_STATUS_FAILED;
            }
        }
        return status;
    }

    eAFM_Status SettingsAndSystemStatusParser::parsingPresentationNotification(tAFM_PresentationInfo &presentationData,
                                                                            const QString signal)
    {
        eAFM_Status status = update8bitStringFromQString(presentationData.m_presentationStatus,
                                                         signal,
                                                         AFM_MAX_NOTIFICATION_STATUS_SIZE);
        return status;
    }
    eAFM_Status SettingsAndSystemStatusParser::parsingBroadcastNotification(tAFM_BroadcastDataInfo &broadcastData,
                                                                        const QString type,
                                                                        const QString status)
    {
        eAFM_Status errorStatus;
        errorStatus = update8bitStringFromQString(broadcastData.m_broadcastDataType,
                                                  type,
                                                  AFM_MAX_NOTIFICATION_TYPE_SIZE);
        CHECK_STATUS_TO_EXIT(errorStatus);
        errorStatus = update8bitStringFromQString(broadcastData.m_broadcastDataStatus,
                                                  status,
                                                  AFM_MAX_NOTIFICATION_STATUS_SIZE);
        return errorStatus;
    }
    eAFM_Status SettingsAndSystemStatusParser::parsingTdtNotification(tAFM_TDTInfo &tdtData,
                                                                const QString state)
    {
        eAFM_Status status;
        status = update8bitStringFromQString(tdtData.m_tdtStatus,
                                             state,
                                             AFM_MAX_NOTIFICATION_STATUS_SIZE);
        return status;
    }
    void SettingsAndSystemStatusParser::parsingTotNotification(tAFM_TOTInfo &totData,
                                                                int offset)
    {
        totData.m_tdtOffset = offset;
    }
    eAFM_Status SettingsAndSystemStatusParser::parsingRecordNotification(tAFM_RecordInfo &recordData,
                                                                const QString type,
                                                                const QString reason,
                                                                const QString contentId)
    {
        eAFM_Status status;
        status = update8bitStringFromQString(recordData.m_recordStatus,
                                             type,
                                             AFM_MAX_NOTIFICATION_STATUS_SIZE);
        CHECK_STATUS_TO_EXIT(status);
        status = update8bitStringFromQString(recordData.m_recordStatusReason,
                                             reason,
                                             AFM_MAX_RECORD_STATUS_REASON_SIZE);
        CHECK_STATUS_TO_EXIT(status);
        QJsonObject jObj;
        status = getQJsonObjectFromJSONQString(contentId, jObj);
        CHECK_STATUS_TO_EXIT(status);
        status = update8bitStringFromJSONString(recordData.m_contentId,
                                                AFM_RECORD_JSON_CONTENT_ID,
                                                jObj, AFM_MAX_RECORD_CONTENT_ID_SIZE);
        return status;
    }
    eAFM_Status SettingsAndSystemStatusParser::parsingCAStatusNotification(tAFM_CAStatusInfo &caStatusData,
                                                                    const QString type,
                                                                    const QString status)
    {
        eAFM_Status errorStatus;
        errorStatus = update8bitStringFromQString(caStatusData.m_caStatusType,
                                                  type,
                                                  AFM_MAX_NOTIFICATION_TYPE_SIZE);
        CHECK_STATUS_TO_EXIT(errorStatus);
        QJsonObject jObj;
        errorStatus = getQJsonObjectFromJSONQString(status, jObj);
        CHECK_STATUS_TO_EXIT(errorStatus);
        errorStatus = updateIntFromJSONString((&caStatusData.m_caId),
                                               AFM_CA_JSON_ID,
                                               jObj);
        CHECK_STATUS_TO_EXIT(errorStatus);
        errorStatus = update8bitStringFromJSONString(caStatusData.m_caMsg,
                                                     AFM_CA_JSON_TXT_MESSAGE,
                                                     jObj, AFM_MAX_CA_SYS_STATUS_EVENT_SIZE);
        return errorStatus;
    }
    eAFM_Status SettingsAndSystemStatusParser::parsingConflictStatusNotification(tAFM_ConflictInfo &conflictData,
                                                                            const QString type,
                                                                            const QString conflictInfo)
    {
        eAFM_Status status;
        status = update8bitStringFromQString(conflictData.m_conflictType,
                                             type,
                                             AFM_MAX_NOTIFICATION_TYPE_SIZE);
        CHECK_STATUS_TO_EXIT(status);
        QJsonObject jObj;
        status = getQJsonObjectFromJSONQString(conflictInfo, jObj);
        CHECK_STATUS_TO_EXIT(status);
        status = update8bitStringFromJSONString(conflictData.m_conflictInitiator,
                                                AFM_CONFLICT_JSON_INITIATOR,
                                                jObj, AFM_MAX_CONFLICT_INITIATOR_SIZE);
        CHECK_STATUS_TO_EXIT(status);
        /*Read 2 dimensional array*/
        QJsonValue value = jObj.value(AFM_CONFLICT_JSON_CONFLICT_ITEMS);
        if(value.isNull() == false &&
            value.type() == QJsonValue::Array)
        {
            QJsonArray array = value.toArray();
            for (int i = 0; i < array.size() && i < AFM_MAX_CONFLICT_ITEMS; ++i)
            {
                QString qString = array[i].toString();
                status = update8bitStringFromQString(conflictData.m_conflictItems[i],
                                                     qString.toUtf8().constData(),
                                                     AFM_MAX_CONFLICT_ITEMS_SIZE);
                CHECK_STATUS_TO_EXIT(status);
            }
        }
        else
        {
            if(value.isNull())
                qWarning() << "parsingConflictStatusNotification():value = NULL";
            else
                qWarning() << "parsingConflictStatusNotification():value of name tag = \"conflictItems\" is not in Array format, value.type() = "<<value.type();
            status = AFM_STATUS_FAILED;
        }
        return status;
    }
    eAFM_Status SettingsAndSystemStatusParser::parsingInteractiveStatusNotification(tAFM_InteractiveInfo &interactiveData,
                                                                                const QString type,
                                                                                const QString interactiveInfo)
    {
        eAFM_Status status;
        status = update8bitStringFromQString(interactiveData.m_interactiveStatus,
                                             type,
                                             AFM_MAX_NOTIFICATION_STATUS_SIZE);
        CHECK_STATUS_TO_EXIT(status);
        status = update8bitStringFromQString(interactiveData.m_iAppUrl,
                                             interactiveInfo,
                                             AFM_MAX_IAPP_URL_SIZE);
        return status;
    }
    eAFM_Status SettingsAndSystemStatusParser::parsingMediaGatewayStatusNotification(tAFM_MGWInfo &mgwData,
                                                                                    const QString type,
                                                                                    const QString mgwStatusInfo)
    {
        QJsonObject jObj;
        eAFM_Status status = getQJsonObjectFromJSONQString(mgwStatusInfo, jObj);

        CHECK_STATUS_TO_EXIT(status);

        status = update8bitStringFromQString(mgwData.m_mgwNotificationType,
                                             type,
                                             AFM_MAX_NOTIFICATION_TYPE_SIZE);
        CHECK_STATUS_TO_EXIT(status);
        /* parsing based on type */
        if(strncmp(mgwData.m_mgwNotificationType, AFM_MEDIA_GATEWAY_CLIENT_DRM_STATUS,
                    AFM_MAX_NOTIFICATION_TYPE_SIZE) == 0)
        {
            status = update8bitStringFromJSONString(mgwData.m_mgwNotificationPayload.m_mgwDRMData.m_drmStatus,
                                                    AFM_MEDIA_GATEWAY_JSON_DRM_ACTIVATION_STATUS,
                                                    jObj, AFM_MAX_NOTIFICATION_STATUS_SIZE);
        }
        else if(strncmp(mgwData.m_mgwNotificationType, AFM_MEDIA_GATEWAY_CLIENT_PROXIMITY_STATUS,
                        AFM_MAX_NOTIFICATION_TYPE_SIZE) == 0)
        {
            status = update8bitStringFromJSONString(mgwData.m_mgwNotificationPayload.m_mgwProximityData.m_proximityStatus,
                                                    AFM_MEDIA_GATEWAY_JSON_PROXIMITY_STATUS,
                                                    jObj, AFM_MAX_NOTIFICATION_STATUS_SIZE);
        }
        else if((strncmp(mgwData.m_mgwNotificationType, AFM_MEDIA_GATEWAY_CLIENT_CONNECTEDS, AFM_MAX_NOTIFICATION_TYPE_SIZE) == 0) ||
                 (strncmp(mgwData.m_mgwNotificationType, AFM_MEDIA_GATEWAY_CLIENT_DISCONNECTED, AFM_MAX_NOTIFICATION_TYPE_SIZE) == 0))
        {
            status = update8bitStringFromJSONString(mgwData.m_mgwNotificationPayload.m_mgwDevConnData.m_DevId,
                                                    AFM_MEDIA_GATEWAY_JSON_DEVIE_ID,
                                                    jObj, AFM_MAX_DEV_ID_SIZE);
            CHECK_STATUS_TO_EXIT(status);
            status = update8bitStringFromJSONString(mgwData.m_mgwNotificationPayload.m_mgwDevConnData.m_DevDispName,
                                                    AFM_MEDIA_GATEWAY_JSON_DEVIE_DISPLAY_NAME,
                                                    jObj, AFM_MAX_DEV_DISP_NAME_SIZE);
        }
        else
        {
            status = AFM_STATUS_FAILED;
            qWarning() << "parsingMediaGatewayStatusNotification():Parsing Notification failed!!! , invalid mgwNotificationType!!! exit";
        }
        return status;
    }
    eAFM_Status SettingsAndSystemStatusParser::parsingWifiStatusNotification(tAFM_WifiStatusInfo &wifiStatusData,
                                                                        const QString state)
    {
        QJsonObject jObj;
        eAFM_Status status = getQJsonObjectFromJSONQString(state, jObj);

        CHECK_STATUS_TO_EXIT(status);
        status = update8bitStringFromJSONString(wifiStatusData.m_wifiNotificationType,
                                                AFM_WIFI_JSON_NOTIFICATION_TYPE,
                                                jObj,
                                                AFM_MAX_WIFI_INFO_SIZE);
        CHECK_STATUS_TO_EXIT(status);
        QJsonValue value = jObj.value(AFM_WIFI_JSON_PAYLOAD);
        if(value.isNull())
        {
            qWarning() << "SystemNotificationInterface::parsingWifiStatusNotification: QJsonValue.isNull";
            return AFM_STATUS_FAILED;
        }
        jObj = value.toObject();
        if(jObj.isEmpty()){
            qWarning() << "SystemNotificationInterface::parsingWifiStatusNotification: json_obj.isEmpty";
            return AFM_STATUS_FAILED;
        }
        status = update8bitStringFromJSONString(wifiStatusData.m_wifiConnData.m_wifiAPId,
                                                AFM_WIFI_JSON_WIFI_AP_ID,
                                                jObj,
                                                AFM_MAX_WIFI_AP_ID_SIZE);
        CHECK_STATUS_TO_EXIT(status);
        status = update8bitStringFromJSONString(wifiStatusData.m_wifiConnData.m_wifiSSId,
                                                AFM_WIFI_JSON_WIFI_SSID,
                                                jObj,
                                                AFM_MAX_WIFI_SSID_SIZE);
        CHECK_STATUS_TO_EXIT(status);
        status = update8bitStringFromJSONString(wifiStatusData.m_wifiConnData.m_wifiConnType,
                                                AFM_WIFI_JSON_WIFI_CONNECTION_TYPE,
                                                jObj,
                                                AFM_MAX_WIFI_INFO_SIZE);
        CHECK_STATUS_TO_EXIT(status);
        status = update8bitStringFromJSONString(wifiStatusData.m_wifiConnData.m_wifiPin,
                                                AFM_WIFI_JSON_WIFI_PIN,
                                                jObj,
                                                AFM_MAX_WIFI_INFO_SIZE);
        return status;
    }
    eAFM_Status SettingsAndSystemStatusParser::parsingNetworkStatusNotification(tAFM_NetworkInfo &networkData,
                                                                           const QString state)
    {
        QJsonObject jObj;
        eAFM_Status status = getQJsonObjectFromJSONQString(state, jObj);
        CHECK_STATUS_TO_EXIT(status);
        status = updateIntFromJSONString(&networkData.m_nwInterfaceId,
                                         AFM_NETWORK_JSON_INTERFACE_ID,
                                         jObj);
        CHECK_STATUS_TO_EXIT(status);
        status = update8bitStringFromJSONString(networkData.m_nwStatus,
                                                AFM_NETWORK_JSON_STATE,
                                                jObj,
                                                AFM_MAX_NOTIFICATION_STATUS_SIZE);
        return status;
    }
    eAFM_Status SettingsAndSystemStatusParser::parsingNWMStatusNotification(tAFM_NWMInfo &nwmData, const QString state)
    {
        QJsonObject jObj;
        eAFM_Status status = getQJsonObjectFromJSONQString(state, jObj);

        CHECK_STATUS_TO_EXIT(status);
        status = update8bitStringFromJSONString(nwmData.m_nwStatus,
                                                AFM_NWM_JSON_STATE,
                                                jObj,
                                                AFM_MAX_NOTIFICATION_STATUS_SIZE);
        CHECK_STATUS_TO_EXIT(status);
        status = update8bitStringFromJSONString(nwmData.m_errorCode,
                                                AFM_NWM_JSON_REASON,
                                                jObj,
                                                AFM_MAX_NWM_ERROR_CODE_SIZE);
        CHECK_STATUS_TO_EXIT(status);
        status = update8bitStringFromJSONString(nwmData.m_errorDetail,
                                                AFM_NWM_JSON_ERROR_DETAIL,
                                                jObj,
                                                AFM_MAX_NWM_ERROR_DESC_SIZE);
        return status;
    }
    eAFM_Status SettingsAndSystemStatusParser::parsingDeviceInfoStatusNotification(tAFM_DeviceInfo &deviceInfoData,
                                                                                const QString state,
                                                                                const QString deviceInfo)
    {
        QJsonObject jObj;
        eAFM_Status status = getQJsonObjectFromJSONQString(deviceInfo, jObj);
        CHECK_STATUS_TO_EXIT(status);
        status = update8bitStringFromQString(deviceInfoData.m_devInfoType, state, AFM_MAX_NOTIFICATION_TYPE_SIZE);
        CHECK_STATUS_TO_EXIT(status);
        status = updateIntFromJSONString(&deviceInfoData.m_devInfoStatus,
                                         AFM_DEVICE_INFO_JSON_HDCP_STATUS,
                                         jObj);
        CHECK_STATUS_TO_EXIT(status);
        status = update8bitStringFromJSONString(deviceInfoData.m_devInfoStatusMsg,
                                                AFM_DEVICE_INFO_JSON_TXT_MESSAGE,
                                                jObj,
                                                AFM_MAX_DEV_INFO_SIZE);
        CHECK_STATUS_TO_EXIT(status);
        status = update8bitStringFromJSONString(deviceInfoData.m_contentId,
                                                AFM_DEVICE_INFO_JSON_CONTENT_ID,
                                                jObj,
                                                AFM_MAX_DEV_INFO_SIZE);
        CHECK_STATUS_TO_EXIT(status);
        status = update8bitStringFromJSONString(deviceInfoData.m_contentType,
                                                AFM_DEVICE_INFO_JSON_CONTENT_TYPE,
                                                jObj,
                                                AFM_MAX_DEV_INFO_SIZE);
        return status;
    }
    eAFM_Status SettingsAndSystemStatusParser::parsingPingStatusNotification(tAFM_PingStatusInfo &pingStatusData,
                                                                        const QString state,
                                                                        const QString pingStatusInfo)
    {
        QJsonObject jObj;
        eAFM_Status status = getQJsonObjectFromJSONQString(pingStatusInfo, jObj);
        CHECK_STATUS_TO_EXIT(status);
        status = update8bitStringFromQString(pingStatusData.m_pingState, state, AFM_MAX_NOTIFICATION_TYPE_SIZE);
        CHECK_STATUS_TO_EXIT(status);
        status = updateIntFromJSONString(&pingStatusData.m_pingHandle,
                                         AFM_PING_JSON_PING_HANDLE,
                                         jObj);
        CHECK_STATUS_TO_EXIT(status);
        status = updateIntFromJSONString(&pingStatusData.m_pingRoundTime,
                                         AFM_PING_JSON_ROUND_TRIP_TIME,
                                         jObj);
        CHECK_STATUS_TO_EXIT(status);
        status = updateIntFromJSONString(&pingStatusData.m_pingStatus,
                                         AFM_PING_JSON_PING_STATUS,
                                         jObj);
        CHECK_STATUS_TO_EXIT(status);
        status = updateIntFromJSONString(&pingStatusData.m_pingError,
                                         AFM_PING_JSON_ERROR_CODE,
                                         jObj);
        return status;
    }
    eAFM_Status SettingsAndSystemStatusParser::parsingAutoStandbyNotification(tAFM_AutoStandbyInfo &autoStandbyData,
                                                                          const QString state)
    {
        QJsonObject jObj;
        eAFM_Status status = getQJsonObjectFromJSONQString(state, jObj);
        CHECK_STATUS_TO_EXIT(status);
        status = update8bitStringFromJSONString(autoStandbyData.m_autoStdbyStatus,
                                                AFM_AUTO_STANDBY_JSON_STATE,
                                                jObj,
                                                AFM_MAX_NOTIFICATION_STATUS_SIZE);
        return status;
    }
    static eAFM_Status parsingBluetoothDeviceDetails(tAFM_BTDevDiscoverInfo &btDeviceData, QJsonObject jObj)
    {
        eAFM_Status status;
        status = update8bitStringFromJSONString(btDeviceData.m_btDevId,
                                                AFM_BLUETOOTH_JSON_DEVICE_ID,
                                                jObj, AFM_MAX_BT_DEV_DISCOVER_INFO_SIZE);
        CHECK_STATUS_TO_EXIT(status);
        status = update8bitStringFromJSONString(btDeviceData.m_btDevName,
                                                AFM_BLUETOOTH_JSON_DEVICE_NAME,
                                                jObj, AFM_MAX_BT_DEV_DISCOVER_INFO_SIZE);
        CHECK_STATUS_TO_EXIT(status);
        status = update8bitStringFromJSONString(btDeviceData.m_btDevFriendlyName,
                                                AFM_BLUETOOTH_JSON_FRIENDLY_NAME,
                                                jObj, AFM_MAX_BT_DEV_DISCOVER_INFO_SIZE);
        CHECK_STATUS_TO_EXIT(status);
        status = update8bitStringFromJSONString(btDeviceData.m_btDevIcon,
                                                AFM_BLUETOOTH_JSON_ICON,
                                                jObj, AFM_MAX_BT_DEV_DISCOVER_INFO_SIZE);
        CHECK_STATUS_TO_EXIT(status);
        status = updateIntFromJSONString(&btDeviceData.m_btDevPairedInfo,
                                        AFM_BLUETOOTH_JSON_PAIRED,
                                        jObj);
        CHECK_STATUS_TO_EXIT(status);
        status = updateIntFromJSONString(&btDeviceData.m_btDevConnInfo,
                                         AFM_BLUETOOTH_JSON_CONNECTED,
                                         jObj);
        CHECK_STATUS_TO_EXIT(status);
        status = update8bitStringFromJSONString(btDeviceData.m_btDevAppearanceType,
                                                AFM_BLUETOOTH_JSON_APPEARANCE_TYPE,
                                                jObj, AFM_MAX_BT_DEV_DISCOVER_INFO_SIZE);
        return status;
    }
    static eAFM_Status parsingBluetoothScanningStatus(tAFM_BTScanInfo   &btScanData, QJsonObject jObj)
    {
        eAFM_Status status;
        status = updateIntFromJSONString(&btScanData.m_btScanId,
                                         AFM_BLUETOOTH_JSON_SCAN_ID,
                                         jObj);
        CHECK_STATUS_TO_EXIT(status);
        status = update8bitStringFromJSONString(btScanData.m_btScanStatus,
                                                AFM_BLUETOOTH_JSON_SCAN_STATE,
                                                jObj, AFM_MAX_NOTIFICATION_STATUS_SIZE);
        CHECK_STATUS_TO_EXIT(status);
        status = updateIntFromJSONString(&btScanData.m_btScanDevNos,
                                         AFM_BLUETOOTH_JSON_NUMBER_OF_DEVICES,
                                         jObj);
        return status;
    }
    static eAFM_Status parsingBluetoothPairingStatus(tAFM_BTParingInfo &btParingData, QJsonObject jObj)
    {
        eAFM_Status status;
        status = updateIntFromJSONString(&btParingData.m_btHandle,
                                         AFM_BLUETOOTH_JSON_HANDLE,
                                         jObj);
        CHECK_STATUS_TO_EXIT(status);
        status = update8bitStringFromJSONString(btParingData.m_btPairStatus,
                                                AFM_BLUETOOTH_JSON_PAIR_STATE,
                                                jObj, AFM_MAX_NOTIFICATION_STATUS_SIZE);
        return status;
    }
    eAFM_Status SettingsAndSystemStatusParser::parsingBluetoothStatusNotification(tAFM_BluetoothInfo &bluetoothData,
                                                                                const QString type,
                                                                                const QString bluetoothInfo)
    {
        QJsonObject jObj;
        eAFM_Status status = getQJsonObjectFromJSONQString(bluetoothInfo, jObj);

        CHECK_STATUS_TO_EXIT(status);

        status = update8bitStringFromQString(bluetoothData.m_bluetoothType,
                                             type,
                                             AFM_MAX_NOTIFICATION_TYPE_SIZE);
        CHECK_STATUS_TO_EXIT(status);
        /* parsing based on type */
        if(strncmp(bluetoothData.m_bluetoothType, AFM_BLUETOOTH_SUB_TYPE_PAIRING_STATE, AFM_MAX_NOTIFICATION_TYPE_SIZE) == 0)
        {
            status = parsingBluetoothPairingStatus(bluetoothData.m_btNotificationPayload.m_btParingData, jObj);
        }
        else if(strncmp(bluetoothData.m_bluetoothType, AFM_BLUETOOTH_SUB_TYPE_DEVICE_DETAILS, AFM_MAX_NOTIFICATION_TYPE_SIZE) == 0)
        {
            status = parsingBluetoothDeviceDetails(bluetoothData.m_btNotificationPayload.m_btDeviceData, jObj);
        }
        else if(strncmp(bluetoothData.m_bluetoothType, AFM_BLUETOOTH_SUB_TYPE_SCANNING_STATE, AFM_MAX_NOTIFICATION_TYPE_SIZE) == 0)
        {
            status = parsingBluetoothScanningStatus(bluetoothData.m_btNotificationPayload.m_btScanData, jObj);
        }
        else if( (strncmp(bluetoothData.m_bluetoothType, AFM_BLUETOOTH_SUB_TYPE_CONNECTION_STATE, AFM_MAX_NOTIFICATION_TYPE_SIZE) == 0) ||
                    (strncmp(bluetoothData.m_bluetoothType, AFM_BLUETOOTH_SUB_TYPE_DISCONNECTION_STATE, AFM_MAX_NOTIFICATION_TYPE_SIZE) == 0) ||
                    (strncmp(bluetoothData.m_bluetoothType, AFM_BLUETOOTH_SUB_TYPE_REMOVE_STATE, AFM_MAX_NOTIFICATION_TYPE_SIZE) == 0) )
        {
            status = update8bitStringFromJSONString(bluetoothData.m_btNotificationPayload.m_btConnData.m_btDevId,
                                                    AFM_BLUETOOTH_JSON_CONNECTION_DEVICE_ID,
                                                    jObj, AFM_MAX_BT_DEV_DISCOVER_INFO_SIZE);
            CHECK_STATUS_TO_EXIT(status);
            status = update8bitStringFromJSONString(bluetoothData.m_btNotificationPayload.m_btConnData.m_btStatus,
                                                    AFM_BLUETOOTH_JSON_CONNECTION_STATE,
                                                    jObj, AFM_MAX_NOTIFICATION_STATUS_SIZE);
        }
        return status;
    }
    eAFM_Status SettingsAndSystemStatusParser::parsingSignalQualityStatusNotification(tAFM_SignalQualityInfo &signalQualityData,
                                                                                    const QString state)
    {
        QJsonObject jObj;
        eAFM_Status status = getQJsonObjectFromJSONQString(state, jObj);
        CHECK_STATUS_TO_EXIT(status);
        status = update8bitStringFromJSONString(signalQualityData.m_tunerId,
                                                AFM_SIGNAL_QUALITY_JSON_TUNER_ID,
                                                jObj,
                                                AFM_MAX_TUNER_ID_SIZE);
        CHECK_STATUS_TO_EXIT(status);
        status = updateIntFromJSONString(&signalQualityData.m_ber,
                                         AFM_SIGNAL_QUALITY_JSON_BIT_ERROR_RATE,
                                         jObj);
        CHECK_STATUS_TO_EXIT(status);
        status = updateIntFromJSONString(&signalQualityData.m_signalStrength,
                                         AFM_SIGNAL_QUALITY_JSON_SIGNAL_STRENGTH,
                                         jObj);
        CHECK_STATUS_TO_EXIT(status);
        status = updateIntFromJSONString(&signalQualityData.m_signalQuality,
                                         AFM_SIGNAL_QUALITY_JSON_SIGNAL_QUALITY,
                                         jObj);
        CHECK_STATUS_TO_EXIT(status);
        status = updateIntFromJSONString(&signalQualityData.m_cnr,
                                         AFM_SIGNAL_QUALITY_JSON_CARRIER_NOISE_RATIO,
                                         jObj);
        return status;
    }
    eAFM_Status SettingsAndSystemStatusParser::parsingSignalStatusNotification(tAFM_SignalStatusInfo &m_signalStatusData,
                                                                                const QString qString)
    {
        QJsonObject jObj;
        eAFM_Status status = getQJsonObjectFromJSONQString(qString, jObj);
        CHECK_STATUS_TO_EXIT(status);
        status = update8bitStringFromJSONString(m_signalStatusData.m_tunerId,
                                                AFM_SIGNAL_STATUS_JSON_TUNER_ID,
                                                jObj, AFM_MAX_TUNER_ID_SIZE);
        CHECK_STATUS_TO_EXIT(status);
        status = update8bitStringFromJSONString(m_signalStatusData.m_tunerLockStatus,
                                                AFM_SIGNAL_STATUS_JSON_LOCK_STATUS,
                                                jObj, AFM_MAX_TUNER_LOCK_STATUS_SIZE);
        return status;
    }
    eAFM_Status SettingsAndSystemStatusParser::parsingMGWSysStatusNotification(tAFM_MGWSysStateInfo &mgwSysStateData,
                                                                            const QString signal)
    {
        eAFM_Status status = update8bitStringFromQString(mgwSysStateData.m_mgwSysState,
                                                         signal,
                                                         AFM_MAX_NOTIFICATION_STATUS_SIZE);
        return status;
    }
    eAFM_Status SettingsAndSystemStatusParser::parsingDeviceThermalNotification(tAFM_DevThermalStateInfo &devThermalStateData,
                                                                                const QString qString)
    {
        QJsonObject jObj;
        eAFM_Status status = getQJsonObjectFromJSONQString(qString, jObj);
        CHECK_STATUS_TO_EXIT(status);
        status = update8bitStringFromJSONString(devThermalStateData.m_devType,
                                                AFM_DEVICE_THERMAL_JSON_DEVICE_TYPE,
                                                jObj, AFM_MAX_NOTIFICATION_TYPE_SIZE);
        CHECK_STATUS_TO_EXIT(status);
        status = update8bitStringFromJSONString(devThermalStateData.m_warnType,
                                                AFM_DEVICE_THERMAL_JSON_WARNING_TYPE,
                                                jObj, AFM_MAX_NOTIFICATION_STATUS_SIZE);
        return status;
    }
    eAFM_Status SettingsAndSystemStatusParser::parsingCASystemStatusNotification(tAFM_CASysStatusInfo &caSysStatusData,
                                                                                const QString type,
                                                                                const QString event,
                                                                                const QString state)
    {
        QJsonObject jObj = QJsonObject();
        QJsonValue value = QJsonValue();
        QJsonObject jObjPersonalBitInfo = QJsonObject();

        eAFM_Status status = getQJsonObjectFromJSONQString(state, jObj);
        CHECK_STATUS_TO_EXIT(status);
        errno_t safeCStatus = EOK;
        int difference = -1;
        int personalBitIndex = 0;

        status = update8bitStringFromQString(caSysStatusData.m_caSysStatusType,
                                             type,
                                             AFM_MAX_NOTIFICATION_TYPE_SIZE);
        CHECK_STATUS_TO_EXIT(status);
        status = update8bitStringFromQString(caSysStatusData.m_caSysStatusEvent,
                                             event,
                                             AFM_MAX_CA_SYS_STATUS_EVENT_SIZE);
        CHECK_STATUS_TO_EXIT(status);

        safeCStatus = strncmp_s(caSysStatusData.m_caSysStatusEvent,
                                AFM_MAX_CA_SYS_STATUS_EVENT_SIZE,
                                AFM_CA_CARD_CONFIG_MODIFIED_EVENT_TYPE,
                                strnlen_s(AFM_CA_CARD_CONFIG_MODIFIED_EVENT_TYPE, AFM_MAX_CA_SYS_STATUS_EVENT_SIZE),
                                &difference);
        if ((safeCStatus == EOK) && (difference == 0))
        {
            /* Parse Card Authorization Info */
            value = jObj.value(AFM_CA_SYSTEM_JSON_CARD_AUTHORISATION_STATUS);
            if(value.isNull())
            {
                qWarning() << "SystemNotificationInterface::parsingCASystemStatusNotification: QJsonValue.isNull for "
                           << AFM_CA_SYSTEM_JSON_CARD_AUTHORISATION_STATUS;
                return AFM_STATUS_FAILED;
            }
            status = updateBoolFromJSONString((&caSysStatusData.m_CASysStatusSpecificInfo.m_cardConfigInfo.m_isCardAuthorised),
                                                AFM_CA_SYSTEM_JSON_CARD_AUTHORISATION_STATUS,
                                                jObj);

            /* Parse Card Pairing Info */
            value = jObj.value(AFM_CA_SYSTEM_JSON_CARD_PAIRING_STATUS);
            if(value.isNull())
            {
                qWarning() << "SystemNotificationInterface::parsingCASystemStatusNotification: QJsonValue.isNull for "
                           << AFM_CA_SYSTEM_JSON_CARD_PAIRING_STATUS;
                return AFM_STATUS_FAILED;
            }
            status = updateBoolFromJSONString((&caSysStatusData.m_CASysStatusSpecificInfo.m_cardConfigInfo.m_isCardPaired),
                                                AFM_CA_SYSTEM_JSON_CARD_PAIRING_STATUS,
                                                jObj);
            CHECK_STATUS_TO_EXIT(status);
        }
        else
        {
            safeCStatus = strncmp_s(caSysStatusData.m_caSysStatusEvent,
                                    AFM_MAX_CA_SYS_STATUS_EVENT_SIZE,
                                    AFM_CA_PERSONAL_BIT_MODIFIED_EVENT_TYPE,
                                    strnlen_s(AFM_CA_PERSONAL_BIT_MODIFIED_EVENT_TYPE, AFM_MAX_CA_SYS_STATUS_EVENT_SIZE),
                                    &difference);
            if ((safeCStatus == EOK) && (difference == 0))
            {
                eAFM_Status int_status = AFM_STATUS_FAILED;
                status = AFM_STATUS_FAILED;

                value = jObj.value(AFM_CA_SYSTEM_JSON_PERSONAL_BITS_INFO);
                jObjPersonalBitInfo = value.toObject();
                if (value.isNull())
                {
                    qWarning() << "SystemNotificationInterface::parsingCASystemStatusNotification: could not find personal bits info";
                    return status;
                }
                else
                {
                    if (jObjPersonalBitInfo.isEmpty())
                    {
                        qWarning() << "SystemNotificationInterface::parsingCASystemStatusNotification: Personal Bits Info not found";
                        return status;
                    }
                }
                for ( personalBitIndex = 0 ; personalBitIndex < AFM_PERSONAL_BITS_MAX ; personalBitIndex++)
                {
                    int_status = updateBoolFromJSONString((&caSysStatusData.m_CASysStatusSpecificInfo.m_personalBitsInfo.m_personalBitValue[personalBitIndex]),
                                                        gPersonalBitTypes[personalBitIndex],
                                                        jObjPersonalBitInfo);
                    caSysStatusData.m_CASysStatusSpecificInfo.m_personalBitsInfo.m_isPersonalBitUpdated[personalBitIndex] = false;

                    if (int_status == AFM_STATUS_SUCCESS)
                    {
                        int_status = update8bitStringFromQString(caSysStatusData.m_CASysStatusSpecificInfo.m_personalBitsInfo.m_personalBitString[personalBitIndex],
                                                        QString(gPersonalBitTypes[personalBitIndex]),
                                                        AFM_MAX_CA_PERSONAL_BIT_TYPE_SIZE);
                        if (int_status == AFM_STATUS_SUCCESS)
                        {
                            caSysStatusData.m_CASysStatusSpecificInfo.m_personalBitsInfo.m_isPersonalBitUpdated[personalBitIndex] = true;
                            status = AFM_STATUS_SUCCESS;
                        }
                        else
                        {
                            status = AFM_STATUS_FAILED;
                            break;
                        }
                    }
                }
            }
            else
            {
                safeCStatus = strncmp_s(caSysStatusData.m_caSysStatusEvent,
                                        AFM_MAX_CA_SYS_STATUS_EVENT_SIZE,
                                        AFM_CA_PVR_AUTHORIZATION_MODIFIED_EVENT_TYPE,
                                        strnlen_s(AFM_CA_PVR_AUTHORIZATION_MODIFIED_EVENT_TYPE, AFM_MAX_CA_SYS_STATUS_EVENT_SIZE),
                                        &difference);
                if ((safeCStatus == EOK) && (difference == 0))
                {
                    value = jObj.value(AFM_CA_SYSTEM_JSON_SMART_CARD_INFO);
                    if(value.isNull())
                    {
                        qWarning() << "SystemNotificationInterface::parsingCASystemStatusNotification: QJsonValue.isNull";
                        return AFM_STATUS_FAILED;

                    }
                    jObj = value.toObject();
                    if(jObj.isEmpty()){
                        qWarning() << "SystemNotificationInterface::parsingCASystemStatusNotification: 2 json_obj.isEmpty";
                        return AFM_STATUS_FAILED;
                    }
                    status = update8bitStringFromJSONString(caSysStatusData.m_CASysStatusSpecificInfo.m_cardInfo.m_caSysId,
                                                            AFM_CA_SYSTEM_JSON_CARD_IDENTIFIER,
                                                            jObj, AFM_MAX_CA_SYS_STATUS_MESSAGE_SIZE);
                    CHECK_STATUS_TO_EXIT(status);
                    status = update8bitStringFromJSONString(caSysStatusData.m_CASysStatusSpecificInfo.m_cardInfo.m_caSysCardId,
                                                            AFM_CA_SYSTEM_JSON_CARD_ID,
                                                            jObj, AFM_MAX_CA_SYS_STATUS_MESSAGE_SIZE);
                    CHECK_STATUS_TO_EXIT(status);
                    status = update8bitStringFromJSONString(caSysStatusData.m_CASysStatusSpecificInfo.m_cardInfo.m_caSysCardStatus,
                                                            AFM_CA_SYSTEM_JSON_CARD_STATUS,
                                                            jObj, AFM_MAX_CA_SYS_STATUS_MESSAGE_SIZE);
                }
            }
        }
        return status;
    }
    eAFM_Status SettingsAndSystemStatusParser::parsingSystemStatusNotification(tAFM_SysStateInfo &sysStateData,
                                                                            const QString state)
    {
        QJsonObject jObj;
        eAFM_Status status = getQJsonObjectFromJSONQString(state, jObj);
        CHECK_STATUS_TO_EXIT(status);
        status = update8bitStringFromJSONString(sysStateData.m_devMode,
                                                AFM_SYSTEM_STATUS_JSON_DEVICE_MODE,
                                                jObj, AFM_MAX_NOTIFICATION_STATUS_SIZE);
        return status;
    }
    eAFM_Status SettingsAndSystemStatusParser::parsingDeviceConnectionStatusNotification(tAFM_DeviceConnectionStatus &deviceConnection,
                                                                                        const QString state)
    {
        QJsonObject jObj;
        eAFM_Status status = getQJsonObjectFromJSONQString(state, jObj);

        CHECK_STATUS_TO_EXIT(status);
        QJsonValue value = jObj.value(AFM_DEVICE_CONNECTION_JSON_STATE_OBJECT);
        if(value.isNull())
        {
            qWarning() << "SystemNotificationInterface::parsingDeviceConnectionStatusNotification: QJsonValue.isNull";
            return AFM_STATUS_FAILED;
        }
        jObj = value.toObject();
        if(jObj.isEmpty()){
            qWarning() << "SystemNotificationInterface::parsingDeviceConnectionStatusNotification: json_obj.isEmpty";
            return AFM_STATUS_FAILED;
        }
        status = update8bitStringFromJSONString(deviceConnection.m_deviceConnectionState,
                                                AFM_DEVICE_CONNECTION_JSON_STATE,
                                                jObj, AFM_MAX_NOTIFICATION_STATUS_SIZE);
        CHECK_STATUS_TO_EXIT(status);
        status = update8bitStringFromJSONString(deviceConnection.m_deviceStorageType,
                                                AFM_DEVICE_CONNECTION_JSON_STORAGE_TYPE,
                                                jObj, AFM_MAX_NOTIFICATION_STATUS_SIZE);
        return status;
    }
    eAFM_Status SettingsAndSystemStatusParser::parsingStorageDeviceStatusNotification(tAFM_DiskStatus &diSKStatusData,
                                                                        const QString state)
    {
        QJsonObject jObj;
        eAFM_Status status = getQJsonObjectFromJSONQString(state, jObj);

        CHECK_STATUS_TO_EXIT(status);
        /*Read 2 dimensional array*/
        QJsonValue value = jObj.value(AFM_STORAGE_DEVICE_JSON_DISK_STATUS_ARRAY);
        if(value.isNull() == false &&
            value.type() == QJsonValue::Array)
        {
            QJsonArray array = value.toArray();
            for (int i = 0; i < array.size() && i < AFM_MAX_DISK_STATUS; ++i)
            {
                QString qString = array[i].toString();
                status = update8bitStringFromQString(diSKStatusData.m_storageStatus[i],
                                                     qString.toUtf8().constData(),
                                                     AFM_MAX_NOTIFICATION_TYPE_SIZE);
                CHECK_STATUS_TO_EXIT(status);
            }
        }
        else
        {
            if(value.isNull())
                qWarning() << "parsingStorageDeviceStatusNotification():value = NULL";
            else
                qWarning() << "parsingStorageDeviceStatusNotification():value of name tag = \"storageDeviceStatus\" is not in Array format, value.type() = "<<value.type();
            status = AFM_STATUS_FAILED;
        }
        return status;
    }

    eAFM_Status SettingsAndSystemStatusParser::parsingSettingsChangedNotification(tAFM_STBSettingChangeEventInfo &stbSettingChangeData,
                                                                        const QString state, QStringList settingsList)
    {
        QJsonObject jObj;
        QVariantMap parsedJson;

        eAFM_Status status = getQJsonObjectFromJSONQString(state, jObj);

        if(status == AFM_STATUS_SUCCESS)
        {
            parsedJson = jObj.toVariantMap();
            if(parsedJson.isEmpty() == false)
            {
                if(settingsList.contains(parsedJson.firstKey()) == true)
                {
                    QString qStringVal = parsedJson.first().toString();
                    strncpy(stbSettingChangeData.m_settingsValue,qStringVal.toUtf8(), (AFM_MAX_SYS_SETTING_VALUE_SIZE-1));
                    stbSettingChangeData.m_settingsValue[AFM_MAX_SYS_SETTING_VALUE_SIZE-1] = '\0';

                    QString qStringKey = parsedJson.firstKey();
                    strncpy(stbSettingChangeData.m_settingsName, qStringKey.toUtf8(), (AFM_MAX_SYS_SETTING_NAME_SIZE-1));
                    stbSettingChangeData.m_settingsName[AFM_MAX_SYS_SETTING_NAME_SIZE-1] = '\0';
                }
                else
                {
                    qWarning() << "parsingSettingsChangedNotification searched settings not present in the notified data";
                    status = AFM_STATUS_FAILED;
                }
            }
            else
            {
                qWarning() << "parsingSettingsChangedNotification notified data is empty";
                status = AFM_STATUS_FAILED;
            }
        }
        else
        {
            qWarning() << "parsingSettingsChangedNotification : Failed to get the object from inout json";
            status = AFM_STATUS_FAILED;
        }
        return status;
    }

    eAFM_Status SettingsAndSystemStatusParser::parsingReminderEventNotification(tAFM_ReminderInfo &reminderData,
                                                                        const QString eventDetails)
    {
        QJsonObject jObj;
        eAFM_Status status = getQJsonObjectFromJSONQString(eventDetails, jObj);
        CHECK_STATUS_TO_EXIT(status);

        status = updateIntFromJSONString(&reminderData.m_reminderType,
                                                AFM_REMINDER_EVENT_JSON_TYPE,
                                                jObj);
        CHECK_STATUS_TO_EXIT(status);
        status = update8bitStringFromJSONString(reminderData.m_reminderContentId,
                                                AFM_REMINDER_EVENT_JSON_CONTENT_ID,
                                                jObj, AFM_CONTENT_IDENTIFIER_MAX_LEN);

        qInfo() << "parsingReminderEventNotification m_reminderType = " << reminderData.m_reminderType;
        qInfo() << "parsingReminderEventNotification m_remindContentId = " << reminderData.m_reminderContentId;
        qInfo() << "parsingReminderEventNotification status = " << status;

        return status;
    }
    eAFM_Status SettingsAndSystemStatusParser::parsingProvisionStatusChanged(tAFM_ProvisionStatusInfo &provStatusInfo,
                                                                                        const QString provStatus)
    {
        QJsonObject jObj;
        eAFM_Status status = getQJsonObjectFromJSONQString(provStatus, jObj);
        CHECK_STATUS_TO_EXIT(status);

        status = update8bitStringFromJSONString(provStatusInfo.m_appName,
                                                AFM_PROVISION_JSON_APP_NAME,
                                                jObj, XAPP_NAME_SIZE);
        CHECK_STATUS_TO_EXIT(status);
        status = update8bitStringFromJSONString(provStatusInfo.m_status,
                                                AFM_PROVISION_JSON_STATUS,
                                                jObj, AFM_MAX_PROVISION_STATUS_SIZE);
        CHECK_STATUS_TO_EXIT(status);
        status = update8bitStringFromJSONString(provStatusInfo.m_errorCode,
                                                AFM_PROVISION_JSON_ERROR_CODE,
                                                jObj, AFM_MAX_PROVISION_ERROR_CODE_SIZE);

        qInfo() << "parsingProvisionStatusChanged m_appName = " << provStatusInfo.m_appName;
        qInfo() << "parsingProvisionStatusChanged m_status = " << provStatusInfo.m_status;
        qInfo() << "parsingProvisionStatusChanged m_errorCode = " << provStatusInfo.m_errorCode;
        qInfo() << "parsingProvisionStatusChanged status = " << status;

        return status;
    }

    eAFM_Status SettingsAndSystemStatusParser::parsingCustomerInfoChanged(tAFM_CustomerInfo &customerData,
                                                                            const QString   customerInfo)
    {
        QJsonObject jObj;
        eAFM_Status status = getQJsonObjectFromJSONQString(customerInfo, jObj);
        CHECK_STATUS_TO_EXIT(status);

        status = update8bitStringFromJSONString(customerData.m_regTelNumber,
                                                AFM_CUSTOMER_INFO_JSON_REG_TEL_NUM,
                                                jObj, AFM_MAX_CUSTOMER_INFO_STRING_SIZE);
        CHECK_STATUS_TO_EXIT(status);
        status = update8bitStringFromJSONString(customerData.m_customerId,
                                                AFM_CUSTOMER_INFO_JSON_CUSTOMER_ID,
                                                jObj, AFM_MAX_CUSTOMER_INFO_STRING_SIZE);
        CHECK_STATUS_TO_EXIT(status);
        status = update8bitStringFromJSONString(customerData.m_rtnStatus,
                                                AFM_CUSTOMER_INFO_JSON_RTN_STATUS,
                                                jObj, AFM_MAX_CUSTOMER_INFO_STRING_SIZE);

        qInfo() << "parsingCustomerInfoChanged m_regTelNumber = " << customerData.m_regTelNumber;
        qInfo() << "parsingCustomerInfoChanged m_customerId = " << customerData.m_customerId;
        qInfo() << "parsingCustomerInfoChanged m_rtnStatus = " << customerData.m_rtnStatus;
        qInfo() << "parsingCustomerInfoChanged status = " << status;

        return status;
    }

}


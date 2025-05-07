/*
 * dbusMsgSerialization.h
 *
 *  Created on: Aug 7, 2014
 *      Author: gianelc
 */

#ifndef DBUSMESSAGING_H_
#define DBUSMESSAGING_H_

#include <unistd.h>
#include "sdlm_if.h"
#include "json.h"
#include <QString>

#ifdef __cplusplus
extern "C" {
#endif
/** Message Fields
 *
 */
#define SDLM_MSG_WHAT                         "what"
#define SDLM_MSG_CLIENT_CONTEXT               "clientContext"
#define SDLM_MSG_PARAMS                       "params"
#define SDLM_MSG_PACKAGE_ID                   "packageId"
#define SDLM_MSG_PACKAGE_VERSION              "packageVersion"
#define SDLM_MSG_PACKAGE_URL                  "url"
#define SDLM_MSG_PACKAGE_STORAGE_MODE         "storage-mode"
#define SDLM_MSG_REBOOT_NEEDED                "rebootNeeded"

//additional response fields
#define SDLM_MSG_STATUS                       "status"
#define SDLM_MSG_STATUS_SUCCESS               "success"
#define SDLM_MSG_STATUS_FAILURE               "failure"

#define SDLM_MSG_RESULT                       "result"
#define SDLM_MSG_PAYLOAD                      "payload"
#define SDLM_MSG_ERROR                        "error"
#define SDLM_MSG_ERROR_MSG                    "message"
#define SDLM_MSG_STATE                        "state"
#define SDLM_MSG_COUNT                        "count"
#define SDLM_MSG_PACKAGE_LIST                 "packageList"
#define SDLM_MSG_STORAGE_MODE_HDD             "hdd"
#define SDLM_MSG_SERVICE_LIST                 "serviceList"
#define SDLM_MSG_UI_LIST                      "uiList"
#define SDLM_MSG_STARTED                      "STARTED"
#define SDLM_MSG_STOPPED                      "STOPPED"
#define SDLM_MSG_CANONICALID                  "canonicalId"

/** Message Types
 *
 */
#define SDLM_MSG_WHAT_CHECK_VERSION         "checkVersion"
#define SDLM_MSG_WHAT_INSTALL               "install"
#define SDLM_MSG_WHAT_INSTALLED_RESPONSE    "install"  //Spec discrepancy, should be same as request 'SDLM_MSG_WHAT_INSTALL'
#define SDLM_MSG_WHAT_UNINSTALL             "uninstall"
#define SDLM_MSG_WHAT_GET_PACKAGE_INFO      "getInfo"
#define SDLM_MSG_WHAT_LIST                  "list"
#define SDLM_MSG_WHAT_DESTROY               "destroy"
#define SDLM_MSG_WHAT_ONSTOPPED             "onStopped"
#define SDLM_MSG_CLIENT_CONTEXT_CTX         "com.cisco.vss.SDLM_Service"
#define SDLM_MSG_ERROR_NO_PKG_INSTALLED     "Package not installed"

#define SDLM_MSG_WHAT_FIRMWARE_UPDATE_STATUS              "FirmwareUpdate"
#define SDLM_MSG_WHAT_STB_STATE                           "STBState"
#define SDLM_MSG_LED_PATTERN_DOWNLOAD_IN_PROGRESS         "Downloading"
#define SDLM_MSG_LED_PATTERN_UPDATE_IN_PROGRESS           "Flashing"
#define SDLM_MSG_LED_PATTERN_DOWNLOAD_ERROR               "DownloadFailed"
#define SDLM_MSG_LED_DOWNLOAD_COMPLETED                   "Completed"
#define SDLM_MSG_PERCENT                                  "downloadPercent"
#define SDLM_MSG_WHAT_SW_DOWNLOAD_STATUS                  "softwareDownloadStatus"
#define SDLM_MSG_WHAT_BOOT_SEQUENCE_STATUS                "bootSequenceStatus"
#define SDLM_MSG_NO_SW_DOWNLOAD_REQUESTED                 "noUpdate"
#define SDLM_MSG_SW_DOWNLOAD_COMPLETED_NO_UPDATE          "installComplete"
#define SDLM_MSG_SW_DOWNLOAD_IN_PROGRESS                  "downloadInProgress"
#define SDLM_MSG_SW_DOWNLOAD_COMPLETED_REBOOT_REQUIRED    "installComplete"
#define SDLM_MSG_SW_DOWNLOAD_FAILED                       "downloadError"
#define SDLM_MSG_BOOTSEQUENCE_INIT                        "bootSequenceInit"
#define SDLM_MSG_BOOTSEQUENCE_STARTED                     "bootSequenceStarted"
#define SDLM_MSG_BOOTSEQUENCE_COMPLETE                    "bootSequenceComplete"
#define SDLM_MSG_CRITICAL_PACKAGE_INSTALLED               "criticalPackageInstalled"
#define SDLM_MSG_CRITICAL_PACKAGE                         "critical"
#define SDLM_MSG_NON_CRITICAL_PACKAGE                     "non-critical"

#define SDLM_MSG_SOURCE_TYPE_MHC                          "MHC"
#define SDLM_MSG_SOURCE_TYPE_HTTP                         "HTTP"
#define SDLM_MSG_SOURCE_TYPE_HDD                          "HDD"
#define SDLM_MSG_SOURCE_TYPE_BOOTSTRAP                    "BOOTSTRAP"

/*Define if source is from FLASH */
/* The factory image will have the crx file(s). On the virgin STB bootup, it will be copied from
Flash and signature will be verified. It will be then installed to the target location. Once installation
is complete, the factory image(.crx) will be deleted by checking if the source image is of
SDLM_MSG_SOURCE_TYPE_FLASH.
*/
#define SDLM_MSG_SOURCE_TYPE_FLASH                          "FLASH"

typedef enum
{
    SDLM_CHECK_APP_VERSION_STATUS,
    SDLM_DOWNLOAD_NO_UPDATE_STATUS,
    SDLM_DOWNLOAD_IN_PROGRESS_STATUS,
    SDLM_INSTALL_APP_STATUS,
    SDLM_UNINSTALL_APP_STATUS,
    SDLM_DOWNLOAD_COMPLETED_REBOOT_REQUIRED_STATUS,
    SDLM_DOWNLOAD_COMPLETED_NO_REBOOT_REQUIRED_STATUS,
    SDLM_DOWNLOAD_FAILED_STATUS,
    SDLM_BOOTSEQUENCE_INITIAL_STATUS,
    SDLM_BOOTSEQUENCE_STARTED_STATUS,
    SDLM_BOOTSEQUENCE_COMPLETED_STATUS,
    SDLM_INSTALL_IN_PROGRESS_STATUS,
    SDLM_CRITICAL_PACKAGE_INSTALLED_STATUS,
    SDLM_GET_PACKAGE_INFO_STATUS,
    SDLM_GET_PACKAGE_LIST_STATUS,
    SDLM_PACKAGE_DESTROY_STATUS
} SDLM_Status;


typedef enum
{
    SDLM_CHECK_VER_RESPONSE = 0,
    SDLM_INSTALL_RESPONSE,
    SDLM_UNINSTALL_RESPONSE,
    SDLM_GET_PACKAGE_INFO_RESPONSE,
    SDLM_LIST_RESPONSE,
    //--Leave this as the last message type
    SDLM_UNKOWN_MSG_RESPONSE
}SDLM_Receive_Messages_t;

typedef struct
{
    const char *whatAction;		//--The what action response ack
    const char *status;			//--"success"/"failure" response
    const char *clientContext;	//--client context, not used.
    const char *package_id;		//--The payload of the message sent
    const char *result;			// only if status == "success"
    const char *message;		// only if status == "failure"
    const char *url;			// install only.
    const char *storage_mode;   // get package info only.
    const char *package_version; // get package info only.
    const char *error_code;     // not used
}SDLM_DbusReceiveMsg;


void build_dbus_SendMessage(SDLM_Status msgToSend, char **msg, size_t *msglen);
void build_dbus_LedPatterns_SendMessage(SDLM_Status msgToSend, char **msg, size_t *msglen);
sdlm_stat_t sdlm_dbus_messaging_init(const char *dbus_msg, json_object **jobj);
sdlm_stat_t sdlm_dbus_messaging_what(json_object * jobj, SDLM_Receive_Messages_t *msgWhat);
sdlm_stat_t sdlm_dbus_messaging_process_receive_msg(json_object * jobj, SDLM_DbusReceiveMsg *recMsg);
sdlm_stat_t sdlm_dbus_messaging_process_getinfo_msg(json_object * jobj, SDLM_DbusReceiveMsg *recMsg);

void sdlm_dbus_setPercent(int percent);

//TODO: Sync with Chris on making serialization a lib.
#define MQ_SENDER				"sender_name"
#define MQ_STRING1              "string1"
#define MQ_STRING2              "string2"

typedef struct
{
    const char * sender;
    const char * string1;
    const char * string2;
}DbusMqueue_t;

bool dbusMqueueSerialize(const QString& senderName, const QString& string1, const QString& string2, const char **queSerial, ssize_t *quelen);
bool dbusMqueueUnSerialize(const char *serializedMQue, DbusMqueue_t *pmque);

#ifdef __cplusplus
}
#endif


#endif /* DBUSMESSAGING_H_ */

/*
 * Copyright Synamedia, All rights reserved
 */
#include "SDLM_Service.h"
#include "SWDL_Manager.h"
#include "ServiceClient.h"
#include "dbusMessaging.h"
#include <QDebug>
#include <QJsonDocument>
#include <QJsonValue>
#include <QJsonArray>
#include <QJsonObject>
#include "sdlm_if.h"
#include <pthread.h>
#include <string.h>
#include <stdlib.h>
#include <unistd.h>
#include <semaphore.h>
#include <syslog.h>
#include <math.h>
#include "sdlm_msg.h"
//#ifdef __cplusplus
extern "C"
{
#ifdef IB_TWO_WAY_DOWNLOAD

#include <libxmmcmsg/xmmc_messaging.h>
#endif

#include "safe_lib.h"
}
//#endif

#ifdef __cplusplus
extern "C" {
#endif


typedef struct
{
    char superStateName[50];
} tSuperStateString;

tSuperStateString superstateString[] =
{
        {"STATE_NONE"},
        {"STATE_WAIT_FOR_VSCVT"},
        {"STATE_FIRMWARE_DOWNLOADING"},
        {"STATE_APPS_DOWNLOADING"},
        {"STATE_SDLM_STOPPING"}
};

typedef struct
{
    char subStateName[50];
} tSubstateStateString;

tSubstateStateString substateString[] =
{
        {"SUBSTATE_NONE"},
        {"SUBSTATE_WAITING_CHECK_APP_VER"},
        {"SUBSTATE_WAITING_APP_DOWNLOAD_COMPLETE"},
        {"SUBSTATE_WAITING_APP_SIGN_VERIFY_COMPLETE"},
        {"SUBSTATE_WAITING_APP_INSTALL_COMPLETE"},
        {"SUBSTATE_WAITING_APP_GET_INFO"}
};

// These semaphores are for the receive/send queues to make sure the threads are
// up and running before starting the lower level SDLM Core lib.
sem_t wait_for_rx_thread;
sem_t wait_for_tx_thread;
bool rx_thread_ready_to_receive;
bool tx_thread_ready_to_receive;

#ifdef __cplusplus
}
#endif

using namespace cmaf;
using namespace SDLMServiceEnums;

static unsigned short thread_shutdown_mask = 0;
#define RX_THREAD_MASK          01
#define TX_THREAD_MASK          02
#define PROCESSING_THREAD_MASK  (RX_THREAD_MASK | TX_THREAD_MASK)
//#define ALL_THREADS_MASK        (PROCESSING_THREAD_MASK | CONN_THREAD_MASK)
#define THREAD_ON(a)        (thread_shutdown_mask |= a)
#define THREAD_OFF(a)       (thread_shutdown_mask &= ~a)
#define TEST_THREAD(a)      (thread_shutdown_mask & a ? 1 : 0)

#define KILL_THREAD      "killyourself"      //--special message to processing threads to die off

#define SDLM_TMP_TEST_FILE "/tmp/sdlm_inform_sent"

#define SAFE_FREE(x)        if ( x ) { free (x); }

#define SERVICE_NAME_SDLM_CONTROL "com.cisco.vss.SDLM_Control"
#define OBJECT_PATH_SDLM_CONTROL  "/SDLM_Controller"
#define SDLM_DOWNLOAD_PERCENTAGE_NOT_APPLICABLE (-1)
#ifdef MERGE_CMAF_SERVICES
#define MERGE_SERVICE_NAME "AppFrameworkManager.AppFrameworkManager"
#endif
static const QString DBUS_INTERFACE_NAME = "com.cisco.vss.SDLM_Service";
static const QString PKG_EXTENSION_CRX = ".crx";
static const QString PKG_EXTENSION_ZIP = ".zip";

#ifdef IB_TWO_WAY_DOWNLOAD
static const char *VSCVT_STR = "vsCVT";
#endif

static const QString MSC_DBUS_NAME = "cisco.ib";

static const QString MSC_DBUS_PATH = "/cisco/ib";

static const QString ONSTARTED    = "onStarted";
static const QString ONSTOPPED    = "onStopped";
static const QString PAYLOAD      = "payload";
static const QString ERROR        = "error";
static const QString MESSAGE      = "message";
static const QString STATUS_FIELD = "status";
static const QString WHAT         = "what";
static const QString CANONICAL_ID = "canonicalId";
static const QString VSS_WEB = "application/vss-webapp";
static const QString BLINK_PACKAGE_ID = "browser"; /* refers to Infinite web engine (Blink Browser) */
static const QString PACKAGE_MIMETYPE = "mimeType";

static const QString SDLM_BASE_PATH = "/NDS/cmaf/packages/SDLM_Service/";
static const QString SDLM_FLASH_PATH = "/mnt/flash/cmaf/flash/SDLM_Service/";
static const QString SDLM_INSTALLED_PACKAGES_DB_FILE = "externalPackagesDB.json";
static const QString ENABLE_SWDLMGR = "isSWDLManagerForRestRequestsEnabled";
static const QString WAIT_TIME_START_EXT_CMAF_PACKAGES = "waitTimeToStartExtPackagesSec";
static qint64 waitTimeToStartCMAFExtPackages =0;
static const QString MIN_RETRY_TIME_SWDLMGR = "minRetryTimeForSWDLMgrSec";
static qint64 retryTimeForSWDLMgr = 30;
static const QString SUPPORTED_EXT_PACKAGES = "supportedExternalPackages";
static const QString PACKAGE_VERSION = "packageVersion";
static const QString PACKAGE_NOT_FOUND = "Package not found";
bool isSWDLMgrEnabled = true;
static const QString USB_PERSISTENT = "isUSBPersistent";
static const QString DOWNLOAD_SOURCE = "downloadSource";
static const QString DOWNLOAD_PATH = "downloadPath";
static const QString MIN_BOFT = "minBackOffTimeSec"; /* Minimum Back Off Time config string in seconds*/
static const QString MAX_BOFT = "maxBackOffTimeSec"; /* Maximum Back Off Time config string in seconds*/
static const QString SRT_BM = "stableRequestTimeBenchMarkSec"; /* Stable Request Time Benchmark config string in seconds*/
static const QString SDLM_CONFIG_FILE_PATH = "/NDS/config/sdlm.cfg";
static const QString SDLM_CONFIG_ENABLE_DOWNLOAD_TO_FLASH = "SDLM_ENABLE_DOWNLOAD_TO_FLASH";
static const QString SDLM_CONFIG_PACKAGE_DOWNLOAD_PATH = "SDLM_PACKAGE_DOWNLOAD_PATH";
static qint64 minBofTime = 0;     /* Minimum Back Off Time value */
static qint64 maxBofTime = 0;     /* Maximum Back Off Time value */
static qint64 sctBofTime = 0;       /* Stable Connected Time Benchmark */
static qint64 backOffTime = 0;     /* Back Off Time (BOFT) */
static qint64 lastReqSuccessTime = 0;    /* Last Time http request success */
static qint64 currentReqFailureTime = 0; /* Current Time http request failure */
static qint64 previousReqFailureTime = 0; /* Last Time http request failure */
static qint64 exboftCount = 0;    /* Exponential BOFT count to increase BOFT exponentially */

#define DMP_JID "dmp"
bool sdlm_started;
bool sdlm_svc_alive;
bool sdlm_send_inform;

extern "C"
{
void SDLM_Queue_DbusReceiveMessage(mqd_t mqdes, const char *msg_ptr, size_t msg_len, unsigned int msg_prio)
{
    mq_send(mqdes,msg_ptr,msg_len,msg_prio);
}

void SDLM_Queue_DbusSendMessage(mqd_t mqdes, const char *msg_ptr, size_t msg_len, unsigned int msg_prio)
{
    mq_send(mqdes,msg_ptr,msg_len,msg_prio);
}

sdlm_stat_t sdlm_service_check_internal_event_response(const char * msg, const char * event_type_str)
{
    sdlm_stat_t status = SDLM_OK;
    json_object *evt, *func_object, *params_object, *event_object;

    do
    {
        evt = json_tokener_parse ((const char*) msg);

        qDebug() << "Check for internal event...";

        func_object = json_object_object_get (evt, FUNCTION);

        if(func_object && json_object_get_type(func_object) == json_type_string)
        {
            // SDLM_CoreInternal Core message
            const char *func_str = json_object_get_string (func_object);

            if(0 !=strncmp(func_str, FUNCTION_TYPE_INTERNAL_EVENT, strlen(FUNCTION_TYPE_INTERNAL_EVENT)))
            {
                qDebug() << "internalEvent not found...";
                status = SDLM_FAIL;
                break;
            }

        }
        else
        {
            qDebug() << "\"function\" missing or not of expected type, aborting\n";
            status = SDLM_FAIL;
            break;

        }

        params_object = json_object_object_get(evt, PARAMETERS);
        if(is_error(params_object))
        {
            qCritical() << "\"params_object\" missing or not of expected type, aborting\n";
            status = SDLM_FAIL;
            break;
        }
        else
        {
            event_object = json_object_object_get(params_object, EVENT);
            if (event_object && json_object_get_type(event_object) == json_type_string)
            {
                const char *event_str = json_object_get_string (event_object);

                if (0 != strcmp(event_str, event_type_str))
                {
                    qDebug() << "internal event type not found msg val:" << event_str << "check for val:" << event_type_str;
                    status = SDLM_FAIL;
                }
            }
            else
            {
                qDebug() << "\"code\" missing or not of expected type, aborting\n";
                status = SDLM_FAIL;
            }

        }
    }while(0);

    qDebug() << "Passed: found internal event...";

    if(evt) json_object_put(evt);

    return status;
}

sdlm_stat_t sdlm_service_get_internal_response_value(const char * msg, char ** value)
{
    sdlm_stat_t status = SDLM_OK;

    json_object *evt, *params_object, *value_object;

    *value = NULL;
    do
    {
        evt = json_tokener_parse ((const char*) msg);

        qDebug() << "Check for internal response value response...";

        params_object = json_object_object_get(evt, PARAMETERS);
        if(is_error(params_object))
        {
            qCritical() << "\"params_object\" missing or not of expected type, aborting\n";
            status = SDLM_FAIL;
            break;
        }
        value_object = json_object_object_get(params_object, VALUE);
        if (value_object && json_object_get_type(value_object) == json_type_string)
        {
            *value = strdup(json_object_get_string (value_object));
            if(!value)
            {
                status = SDLM_FAIL;
                break;
            }
        }
        else
        {
            qDebug() << "\"code\" missing or not of expected type, aborting\n";
            status = SDLM_FAIL;
        }
    }while(0);

    if(status == SDLM_FAIL)
    {
        qDebug() << "Error: Impossible to find internal value...";
    }
    else
    {
        qDebug() <<  "Passed: found internal event...";
    }

    if(evt) json_object_put(evt);

    return status;
}

void SDLM_Queue_CallbackMessageInternalRx(const char *msg, size_t len, void *userData)
{
    const char *dbusMsg = NULL;
    ssize_t dbusMsgLen = 0;
    QString senderName = "SDLM_CoreInternal";
    QString string1 = msg;
    QString string2 = "";
    mqd_t *mqsdlm_dbusrx = (mqd_t *)userData;

    Q_UNUSED(len);

    qDebug() << "INFO - " << Q_FUNC_INFO <<": Incoming callback Message";

    if(!sdlm_started)
    {
        do{
            if(sdlm_service_check_internal_event_response(msg,EVENT_TYPE_SDLMCORE_STARTUP_COMPLETION) == SDLM_OK)
            {
                qDebug() << "sdlm core start completed, ready to accept messages in STATE_WAIT_FOR_VSCVT";
                sdlm_started = true;
                sdlm_send_internal_event_async(EVENT_TYPE_SDLM_SVC_CREATE_CLIENT);
                break;
            }
            // Shouldn't get here.
            qDebug() << "sdlm core not started, so not ready to accept messages in STATE_WAIT_FOR_VSCVT";

        }while(0);

    }
    else
    {
        if (*mqsdlm_dbusrx < 0)
        {
            qDebug() << "FAILURE - " << Q_FUNC_INFO <<": Unable to queue 'SDLM_CoreInternal' message, invalid message queue - mqsdlm_dbusrx";
            return;
        }

        if (!dbusMqueueSerialize(senderName,string1,string2,&dbusMsg,&dbusMsgLen))
        {
            qDebug() << "SDLM_Service::receive, unable to serialize message from 'SDLM_CoreInternal'";
            //return;
        }

        SDLM_Queue_DbusReceiveMessage(*mqsdlm_dbusrx,dbusMsg,dbusMsgLen,1);

        SAFE_FREE((void*)dbusMsg);
    }
}

void SDLM_Queue_CallbackMessageTx(const char *msg, size_t len, void *userData)
{

    mqd_t *mqsdlm_dbustx = (mqd_t *)userData;

    qDebug() << "INFO - " << Q_FUNC_INFO <<": Incoming callback Message";

    if (*mqsdlm_dbustx < 0)
    {
        qDebug() << "FAILURE - " << Q_FUNC_INFO <<": Unable to queue message, invalid message queue - mqxmpp";
        return;
    }

    //--Convert child node into a string
    qDebug() << "INFO - " << Q_FUNC_INFO <<": Message Length: " << len;
    qDebug() << "INFO - " << Q_FUNC_INFO <<": \nMESSAGE START--------\n" << msg << "\nMESSAGE END--------\n";

    qDebug() << "INFO - " << Q_FUNC_INFO <<": Pushing message onto tx message queue";

    SDLM_Queue_DbusSendMessage(*mqsdlm_dbustx,msg,len,1);
}

void * SDLM_Process_DbusSendMessage(void *arg)
{
    SDLM_Service *instance = static_cast<SDLM_Service *>(arg);
    ssize_t msgLen = 0;
    mqd_t mqdes;
    char msg[MQ_MAX_MSG_SIZE];
    unsigned int prio = 0;
    json_object *evt = NULL, *type_in = NULL, *func = NULL, *what = NULL;
    int indicator = 0;

    qDebug() << "DEBUG - " << Q_FUNC_INFO;


    mqdes = mq_open (MQ_SDLM_PATH_DBUS_TX, O_RDONLY);

    if (mqdes < 0)
    {
        qDebug() << "FAILURE - " << Q_FUNC_INFO <<": Unable to open SDLM Message Queue to process messages";
        return (void *)0;
    }

    qDebug() << "DEBUG - " << Q_FUNC_INFO << "Starting Callback Message Queue Processing";

    while (TEST_THREAD(TX_THREAD_MASK))
    {
        memset(msg,0,MQ_MAX_MSG_SIZE);

        if(!tx_thread_ready_to_receive)
        {
            tx_thread_ready_to_receive = true;
            sem_post(&wait_for_tx_thread);
        }

        if ((msgLen = mq_receive(mqdes,msg,MQ_MAX_MSG_SIZE,&prio)) > 0)
        {
            qDebug() << Q_FUNC_INFO <<", Message Len: " << msgLen;
            qDebug() << Q_FUNC_INFO <<", Message: " << msg;


            if (strcmp_s(msg,MQ_MAX_MSG_SIZE,KILL_THREAD,&indicator) == EOK && indicator == 0)
            {
                qDebug() << Q_FUNC_INFO <<", We've been told to shutdown...";
                continue;
            }
            evt = type_in = func = NULL;

            qDebug() << "SDLM_Service::SDLM_Process_DbusSendMessage()";
            qDebug() << "Request to send JSON message to DBUS.";
            QString jsonMsg = msg;
            qDebug() << jsonMsg;

            evt = json_tokener_parse ((const char*) msg);

            if (is_error(evt))
            {
                qCritical() << "Error: Couldn't identify send payload.";
                if(evt) json_object_put(evt);
                continue;
            }

            if(!(is_error((type_in = json_object_object_get (evt, "type")))))
            {
                //XMPP message
                const char *type_str = json_object_get_string (type_in);
                if(type_str != NULL)
                {
                    if(!strncmp(type_str,"Send", strlen("Send")))
                    {
#ifdef IB_TWO_WAY_DOWNLOAD
                        qDebug() << "XMPP received for forward to DBUS.";

                        if(instance->sdlm_xmpp_connected != true)
                        {
                            qCritical() << Q_FUNC_INFO
                                 << "Trying to send an XMPP Message thru the XMPPService and sdlm_xmpp_connected = false!"
                                 << "jsonMsg" << msg;
                        }
                        else
                        {
                            qDebug() << Q_FUNC_INFO << "Sending the XMPPService a 'Send' request" << "jsonMsg" << msg;
                            instance->getServiceClient()->send(instance->xmpp_service_id, "type", jsonMsg, "");
                        }
#endif /* IB_TWO_WAY_DOWNLOAD */
                    }
                }
            }

            if(!(is_error((func = json_object_object_get (evt, "function")))))
            {
                //EPG message
                const char *func_str = json_object_get_string (func);
                if(func_str != NULL)
                {
                    if(!strncmp(func_str, "sendEvent", strlen("sendEvent")))
                    {
                        qDebug() << Q_FUNC_INFO << "EPG received for forward to DBUS" << "jsonMsg" << msg;
#ifdef MERGE_CMAF_SERVICES
                        instance->broadcast(MERGE_SERVICE_NAME, "typeBroadcast", jsonMsg, "");
#else
                        instance->getServiceClient()->broadcast("typeBroadcast", jsonMsg, "");
#endif
                    }
                }
            }

            if(!(is_error((what = json_object_object_get (evt, "what")))))
            {
                //CMAF message
                const char *what_str = json_object_get_string (what);
                if(what_str != NULL)
                {
                    if((0 == strncmp(what_str,SDLM_MSG_WHAT_CHECK_VERSION, strlen(SDLM_MSG_WHAT_CHECK_VERSION)))
                            || (0 == strncmp(what_str,SDLM_MSG_WHAT_UNINSTALL, strlen(SDLM_MSG_WHAT_UNINSTALL)))
                            || (0 == strncmp(what_str,SDLM_MSG_WHAT_INSTALL, strlen(SDLM_MSG_WHAT_INSTALL)))
                            || (0 == strncmp(what_str,SDLM_MSG_WHAT_LIST, strlen(SDLM_MSG_WHAT_LIST)))
                            || (0 == strncmp(what_str,SDLM_MSG_WHAT_GET_PACKAGE_INFO, strlen(SDLM_MSG_WHAT_GET_PACKAGE_INFO))))
                    {
                        qDebug() << Q_FUNC_INFO << "CMAF received for forward to DBUS" << "jsonMsg" << msg;
#ifdef MERGE_CMAF_SERVICES
                        instance->send(MERGE_SERVICE_NAME, instance->cmaf_package_mgr_id, "type",
                                        SDLM_CMAF_PKG_MGR_COMMAND, jsonMsg);
#else
                        instance->getServiceClient()->send(instance->cmaf_package_mgr_id, "type",
                                                                    SDLM_CMAF_PKG_MGR_COMMAND, jsonMsg);
#endif
                    }
                    else if((0 == strncmp(what_str,SDLM_MSG_CRITICAL_PACKAGE_INSTALLED, strlen(SDLM_MSG_CRITICAL_PACKAGE_INSTALLED))) )
                    {
                        /*
                        This interaction between sdlm service and App Sequencer will be revisted
                        as part of App Sequencer refactoring.

                        As of now, AppSequencer is notified about packageManager Events only on specific scenarios
                        like package upgrade, restarting on crash and not all packageManager events are
                        broadcasted to Appsequencer.

                        The critical package events like download started, download completed, install, uninstall
                        events needs to be handled properly including multiple critical package scenarios.

                        Hence to handle all critical package related events, this interaction between sdlm service
                        and AppSequencer would be enhanced/refactored in future.

                        */
#ifdef MERGE_CMAF_SERVICES
                        instance->send(MERGE_SERVICE_NAME, instance->cmaf_app_sequencer_id, "type",NULL, jsonMsg);
#else
                        instance->getServiceClient()->send(instance->cmaf_app_sequencer_id, "type",NULL, jsonMsg);
#endif
                    }
                }
            } //if
        }//if

        if(evt) json_object_put(evt);

    }//while

    return (void *)0;
}

void * SDLM_Process_DbusReceiveMessage(void *arg)
{
    SDLM_Service *instance = static_cast<SDLM_Service *>(arg);

    mqd_t mqdes;
    ssize_t msgLen = 0;
    char msg[MQ_MAX_MSG_SIZE];
    unsigned int prio = 0;
    DbusMqueue_t dMsgQueue;
    int indicator = 0;

    qDebug() << "DEBUG - " << Q_FUNC_INFO;

    mqdes = mq_open (MQ_SDLM_PATH_DBUS_RX, O_RDONLY);
    if (mqdes < 0)
    {
        qDebug() << "FAILURE - " << Q_FUNC_INFO <<": Unable to open DBUS Message Queue to process messages";
        return (void *)0;
    }
    qDebug() << "DEBUG - " << Q_FUNC_INFO << "Starting Dbus Message Queue Processing";

    while (TEST_THREAD(RX_THREAD_MASK))
    {
        memset(msg,0,MQ_MAX_MSG_SIZE);

        if(!rx_thread_ready_to_receive)
        {
            rx_thread_ready_to_receive = true;
            sem_post(&wait_for_rx_thread);
        }

        if ((msgLen = mq_receive(mqdes,msg,MQ_MAX_MSG_SIZE,&prio)) > 0)
        {
            qDebug() << Q_FUNC_INFO <<", Message Len: " << msgLen;
            qDebug() << Q_FUNC_INFO <<", Message: " << msg;

            if (strcmp_s(msg,MQ_MAX_MSG_SIZE,KILL_THREAD,&indicator) == EOK && indicator == 0)
            {
                qDebug() << Q_FUNC_INFO <<", We've been told to shutdown...";
                continue;
            }

            //--Take message and unserialize it...
            if (!dbusMqueueUnSerialize((const char *)msg,&dMsgQueue))
            {
                qDebug() << "FAILURE - " << Q_FUNC_INFO <<": Unable to unserialize dbus message";
                continue;
            }

            if(sdlm_service_check_internal_event_response(dMsgQueue.string1, EVENT_TYPE_SDLM_SVC_CREATE_CLIENT) == SDLM_OK)
            {
                 instance->createMHCClient();
                 instance->sdlmServiceGetPlatformVer();
                 continue;
            }

            //--Pass the message along to the processor
            instance->process_dbus_message(dMsgQueue.sender,dMsgQueue.string1,dMsgQueue.string2);

        }

    }

    return (void *)0;
}
} // extern "C" end
#ifdef IB_TWO_WAY_DOWNLOAD

bool SDLM_Service::process_xml_query_msg(XMMC_ReceiveMsg &recMsgStruct)
{
    TiXmlDocument doc;

    bool ret_val = false;
    const char *buf = recMsgStruct.data;
    char* pCmdName = NULL;

    do {
        const TiXmlElement *rootElement = NULL;
        if ((doc.Parse(buf)) || !(rootElement = doc.RootElement()))
        {
            qCritical() << Q_FUNC_INFO << "Unable to parse XML in json receive message";
            break;
        }
        pCmdName = "BootSequenceComplete";
        if (0 == strcmp(rootElement->Value(), pCmdName))
        {
            qDebug() << Q_FUNC_INFO << "Received a BootSequenceComplete message from the XMPPService";
            //BootSequenceComplete message.
            sdlm_notify_boot_sequence_status(SDLM_BOOTSEQUENCE_COMPLETED_STATUS);
            ret_val = true;
        }
        else
        {
            qDebug() << Q_FUNC_INFO << "Received xml message " <<"rootElement:" << rootElement->Value();
            break;
        }

    } while(0);

    return ret_val;
}

bool SDLM_Service::check_for_xmpp_receive_msg(const QString& senderName, const char *msg, size_t len)
{
    bool ret_val = false;
    xmmc_status_t status = XMMC_SUCCESS;

    if(senderName == xmpp_service_id)
    {

        if (msg)
        {
            json_object * jobj = NULL;
            XMMC_Messages_t msgType;
            XMMC_ReceiveMsg recMsgStruct;
            do
            {

                status = xmmc_dbus_messaging_init(msg,&jobj);
                if (status != XMMC_SUCCESS)
                {
                    qDebug() << "Unable to initialize json object from json string, status:" << status;
                    break;
                }

                //--Ok, if here, we are dealing with a json object, lets look for the "type" field
                status = xmmc_dbus_messaging_type(jobj,&msgType);
                if (status != XMMC_SUCCESS)
                {
                    qDebug() << "Unable to determine XMMC Msg type from json object, status:" << status;
                    break;
                }

                if (msgType != XMMC_RECEIVE_MSG)
                {
                    qDebug() << "Not XMMC_RECEIVE_MSG, msgType:"  << msgType;
                    break;
                }

                status = xmmc_dbus_messaging_receiveProcess(jobj,&recMsgStruct);
                if (status != XMMC_SUCCESS)
                {
                    qDebug() << "Unable to process json object containing receive message, status:" << status;
                    break;
                }

                qDebug() << Q_FUNC_INFO << "Received an XMPP message from the XMPPService" << status 
                         << "fromJID" << recMsgStruct.fromJID <<"data" << recMsgStruct.data << "size" << len;
                ret_val = true;

            }while(0);

            if(jobj) json_object_put(jobj);

        }//if(msg)
    }//(senderName == "XMPPService")

    return ret_val;
}

bool SDLM_Service::check_for_xmpp_bsc_receive_msg(const QString& senderName, const char *msg, size_t len)
{
    bool ret_val = false;
    xmmc_status_t status = XMMC_SUCCESS;

    if(senderName == xmpp_service_id)
    {
        if (msg)
        {
            json_object * jobj = NULL;
            XMMC_Messages_t msgType;
            XMMC_ReceiveMsg recMsgStruct;
            do
            {

                status = xmmc_dbus_messaging_init(msg,&jobj);
                if (status != XMMC_SUCCESS)
                {
                    qDebug() << Q_FUNC_INFO << "Unable to initialize json object from json string" << status;
                    break;
                }

                //--Ok, if here, we are dealing with a json object, lets look for the "type" field
                status = xmmc_dbus_messaging_type(jobj,&msgType);
                if (status != XMMC_SUCCESS)
                {
                    qDebug() << Q_FUNC_INFO << "Unable to determine XMMC Msg type from json object" << status;
                    break;
                }

                if (msgType != XMMC_RECEIVE_MSG)
                {
                    qDebug() << Q_FUNC_INFO << "Not XMMC_RECEIVE_MSG" << msg;
                    break;
                }

                status = xmmc_dbus_messaging_receiveProcess(jobj,&recMsgStruct);
                if (status != XMMC_SUCCESS)
                {
                    qDebug() << Q_FUNC_INFO << "Unable to process object containing receive message" << msg;
                    break;
                }
                qDebug() << Q_FUNC_INFO << "Received an XMPP message from the XMPPService" << "fromJID"
                         << recMsgStruct.fromJID <<"data" << recMsgStruct.data << "size" << len;
                ret_val = process_xml_query_msg(recMsgStruct);

            }while(0);

            if(jobj) json_object_put(jobj);

        }//if(msg)
    }//(senderName == "XMPPService")

    return ret_val;
}

bool SDLM_Service::check_for_xmpp_connect_status_msg(const QString& senderName, const char *msg, size_t len, bool *isConnectedInOut)
{
    bool ret_val = false;
    xmmc_status_t status = XMMC_SUCCESS;

    if(senderName == xmpp_service_id)
    {
        if (msg)
        {
            json_object * jobj = NULL;
            XMMC_Messages_t msgType;
            XMMC_ConnectionStatusMsg connStatusStruct;

            do
            {
                status = xmmc_dbus_messaging_init(msg,&jobj);
                if (status != XMMC_SUCCESS)
                {
                    qDebug() << "Unable to initialize json object from json string, status:" << status;
                    break;
                }

                //--Ok, if here, we are dealing with a json object, lets look for the "type" field
                status = xmmc_dbus_messaging_type(jobj,&msgType);
                if (status != XMMC_SUCCESS)
                {
                    qDebug() << "Unable to determine XMMC Msg type from json object, status:" << status;
                    break;
                }

                if (msgType != XMMC_CONNECTION_STATUS_MSG)
                {
                    qDebug() << "Not XMMC_CONNECTION_STATUS_MSG, msgType:"  << msgType;
                    break;
                }

                status = xmmc_dbus_messaging_connectionProcess(jobj,&connStatusStruct);

                if (status != XMMC_SUCCESS)
                {
                    qDebug() << "Unable to process json object containing receive message, status:" << status;
                    break;
                }

                *isConnectedInOut = false;

                if(connStatusStruct.connectionStatus == XMMC_ConnectionStatus_Connected) *isConnectedInOut = true;
                QString connectionStatus = (connStatusStruct.connectionStatus == XMMC_ConnectionStatus_Connected) ? "XMMC_ConnectionStatus_Connected" :\
                        (connStatusStruct.connectionStatus == XMMC_ConnectionStatus_Disconnected) ? "XMMC_ConnectionStatus_Disconnected":\
                                (connStatusStruct.connectionStatus == XMMC_ConnectionStatus_Attempting) ? "XMMC_ConnectionStatus_Attempting":\
                                        "XMMC_ConnectionStatus_Unknown";

                qDebug() << "connectStatus:" << connectionStatus;
                ret_val = true;

            }while(0);

            xmmc_dbus_messaging_fini(jobj);

        }//if(msg)
    }//(senderName == "XMPPService")

    return ret_val;
}
#endif /* IB_TWO_WAY_DOWNLOAD */

bool SDLM_Service::check_for_cmaf_receive_msg(const QString& senderName, const QString& string1, const char *msg, size_t len)
{
    bool ret_val = false;

    Q_UNUSED(msg);
    Q_UNUSED(len);

    if(((senderName == cmaf_incoming_sender_id) || (senderName == cmaf_package_mgr_id))
            && (string1 == cmaf_package_mgr_rx_evt))
    {
        ret_val = true;
    }
    else if ((senderName == QString(CMAF_INCOMING_RESPONSE_ID))
             && (string1 == QString(SDLM_CMAF_PKG_MGR_RX_RES_ID)))
    {
        ret_val = true;
    }
    else if ( senderName == m_packageId )
    {
        /* In case of onStopped message, the sample response is like below,
           SDLM_Process_DbusReceiveMessage , Message:  { sender_name: BlinkLauncher, string1: ,
           string2: {\what\: \onStopped\,\status\: \success\, \clientContext\: \ctx\,\payload\: {\canonicalId\ : \BlinkLauncher/BlinkLauncher"}}}
           Checking with current packageId in processing with received message sender.
         */
        ret_val = true;
        qDebug() << "processing onStopped msg ";
    }
    else
    {
        /* do-nothing */
    }

    return ret_val;
}

bool SDLM_Service::check_for_internal_msg(const QString& senderName, const char *msg, size_t len)
{
    bool ret_val = false;
    Q_UNUSED(msg);
    Q_UNUSED(len);

    if(senderName == "SDLM_CoreInternal")
    {
        ret_val = true;
    }

    return ret_val;
}

void SDLM_Service::process_dbus_message(const QString& senderName, const QString& string1, const QString& string2)
{
    qDebug() << "SDLMService::process_dbus_message()";

    //  Note SDLM won't get here until registration is completed with XMPP Service.
    //  Queued messaging starts only after registration messaging is complete and SDLM is started.

    //--Convert QString string1 to char*
    QByteArray ba1 = string1.toLocal8Bit();
    char * msg1 = ba1.data();
    size_t len1 = ba1.size();
    QByteArray ba2 = string2.toLocal8Bit();
    char * msg2 = ba2.data();
    size_t len2 = ba2.size();
    msg_callbacks_t msgCallback =
    {
        SDLM_Queue_CallbackMessageTx,
        (void*)&mqsdlm_dbustx,
        SDLM_Queue_CallbackMessageInternalRx,
        (void*)&mqsdlm_dbusrx
    };

#ifdef IB_TWO_WAY_DOWNLOAD
    bool newConnectValue;
    char *value = NULL;

    if(check_for_xmpp_connect_status_msg(senderName, msg1, len1, &newConnectValue))
    {
        // Strategy is to not impact the current software/firmware process.
        // The state machine is to role back to STATE_WAIT_FOR_VSCVT.
        // There's a check in SDLM_Process_DbusSendMessage to not allow XMPP
        // message send for XMPP during disconnect.
        // TO CONFIRM: Same version scenario- The EPM is expected to query app or
        // f/w version before retrying if it doesn't receive a 'Download Finish' message
        // due to disconnect during a successful CPE install.
        if(sdlm_xmpp_connected != newConnectValue)
        {
            qDebug() << "SDLMService: XMPP Connection Status has changed.";
            qDebug() << "sdlm_xmpp_connected=" << sdlm_xmpp_connected;
            sdlm_xmpp_connected = newConnectValue;
        }
    }
    if(check_for_xmpp_bsc_receive_msg(senderName, msg1, len1))
    {
        qDebug() << Q_FUNC_INFO << "Received XMPP 'BootSequenceComplete' DBus Message " << "msg:" << msg1;
    }
#endif /* IB_TWO_WAY_DOWNLOAD */


    switch(sdlmSuperstate)
    {
    case STATE_WAIT_FOR_VSCVT:
    {
        sdlmSubstate = SUBSTATE_NONE;

        qDebug() << "Waiting for vsCVT";

        /* First check if this message might be a vsCVT, to avoid the complete parsing */
#ifdef IB_TWO_WAY_DOWNLOAD
        if (strstr(msg1, VSCVT_STR) != NULL)
#endif
        {
            qDebug() << Q_FUNC_INFO << "Received XMPP might be a 'vsCVT' DBus Message " << "msg:" << msg1;

#ifdef IB_TWO_WAY_DOWNLOAD
            if(check_for_xmpp_receive_msg(senderName, msg1, len1))
#endif
            {
                qDebug() << Q_FUNC_INFO << "Received XMPP 'Receive' DBus Message in state STATE_WAIT_FOR_VSCVT " <<
                            "msg:" << msg1;
                qDebug() << "Submitting vsCVT...";

                if(SDLM_OK != sdlm_submit_vsCVT_for_parse(msg1, len1, m_downloadToFlash, (char*)m_pkgDownloadPath.toStdString().c_str()))
                {
                    qDebug() << "Not a valid vscvt message, remaining in STATE_WAIT_FOR_VSCVT";
                    sdlm_msg_snd_dl_stat(NULL, true, SDLM_VSCVT_ERROR, "Failed to Parse the CVT", &msgCallback);
                    sdlm_release_vsCVT();
                    process_next_cvt_from_queue();
                }
                else
                {
                    const char *imgType = NULL;
                    const char *sourceType = NULL;
                    qDebug() << Q_FUNC_INFO << "Received vsCVT message";
                    sdlm_get_imageType(&imgType);
                    sdlm_get_sourceType(&sourceType);

                    if(0 == strcmp(imgType, SDLM_FIRMWARE_DOWNLOAD))
                    {
#ifdef IB_TWO_WAY_DOWNLOAD
                        qDebug() << Q_FUNC_INFO << "Initiating f/w download " << "imgtype:" << imgType
                          <<"autoRebootTimeout:" << WAIT_FW_AUTO_REBOOT_SEC) << "maxAttempts:"
                          <<MAX_TRIES_ATTEMPT_FW_DOWNLOAD;
                        sdlmSuperstate = STATE_FIRMWARE_DOWNLOADING;
                        start_response_msg_wait_timer(WAIT_FW_AUTO_REBOOT_SEC, MAX_TRIES_ATTEMPT_FW_DOWNLOAD, true);
                        sdlm_msg_snd_dl_stat(NULL, true, SDLM_OK, NULL, &msgCallback);
                        sdlm_initiate_download_process();

                        sdlm_notify_firmware_download_status(SDLM_DOWNLOAD_IN_PROGRESS_STATUS);
                        sdlm_notify_led_firmware_download_status(SDLM_DOWNLOAD_IN_PROGRESS_STATUS);
#endif /* IB_TWO_WAY_DOWNLOAD */

                    }
                    else if (0 == strcmp(imgType, SDLM_APP_DOWNLOAD)
                             && 0 != strcmp(sourceType, SDLM_MSG_SOURCE_TYPE_HDD)
                             && 0 != strcmp(sourceType, SDLM_MSG_SOURCE_TYPE_FLASH))
                    {
                        qDebug() << Q_FUNC_INFO << "Initiating package app download " << "imgtype:" << imgType;
                        sdlmSuperstate = STATE_APPS_DOWNLOADING;
                        sldm_service_process_substate(&sdlmSuperstate,&sdlmSubstate, NULL, 0);

                    }
                    else if ((0 == strcmp(imgType, SDLM_APP_DOWNLOAD))
                            && (0 == strcmp(sourceType, SDLM_MSG_SOURCE_TYPE_HDD)
                             || 0 == strcmp(sourceType, SDLM_MSG_SOURCE_TYPE_FLASH)
                             ))
                    {
                        const char *pkgId_str = NULL;
                        const char *pkgUrl_str = NULL;

                        qDebug() << Q_FUNC_INFO << "Initiating package install " << "imgtype:" << imgType;
                        if (SDLM_OK == sdlm_get_packageId(&pkgId_str)
                            && SDLM_OK == sdlm_get_packageURL(&pkgUrl_str))
                        {
                            if (QString(pkgUrl_str).toLower().endsWith(PKG_EXTENSION_CRX))
                            {
                                sdlmSuperstate = STATE_APPS_DOWNLOADING;
                                sdlmSubstate = SUBSTATE_WAITING_APP_SIGN_VERIFY_COMPLETE;
                                triggerPackageSignatureVerification(pkgId_str, pkgUrl_str);
                            }
                            else if (QString(pkgUrl_str).toLower().endsWith(PKG_EXTENSION_ZIP))
                            {
                                sdlmSuperstate = STATE_APPS_DOWNLOADING;
                                sdlmSubstate = SUBSTATE_WAITING_APP_INSTALL_COMPLETE;
                                triggerPackageInstall();
                            }
                        }
                        SAFE_FREE ((void *)pkgId_str);
                        SAFE_FREE ((void *)pkgUrl_str);
                    }
                    else if(0 == strcmp(imgType, SDLM_HDD_FORMAT_REQUEST))
                    {
                        sdlmSuperstate = STATE_HDD_FORMAT_REQUEST;
                        sldm_service_process_hdd_format_state(&sdlmSuperstate,&sdlmSubstate, NULL, 0);
                    } else if(0 == strcmp(imgType, SDLM_BOOTSTRAP_REQUEST)
                            && 0 == strcmp(sourceType, SDLM_MSG_SOURCE_TYPE_BOOTSTRAP))
                    {
                        sdlmSuperstate = STATE_BOOTSTRAP_INFO;
                        sldm_service_process_supported_packages_get_info(&sdlmSuperstate,&sdlmSubstate, NULL, 0);
                    }
                    else
                    {
                        qDebug() << Q_FUNC_INFO << "Undefined download type " << "imgtype:" << imgType;
                        sdlm_release_vsCVT();
                        process_next_cvt_from_queue();
                    }
                    SAFE_FREE((void*)imgType);
                    SAFE_FREE((void*)sourceType);
                }
            }
        }
    }
    break;
    case STATE_APPS_DOWNLOADING:
        if(check_for_cmaf_receive_msg(senderName, string1, msg2, len2))
        {
            sldm_service_process_substate(&sdlmSuperstate,&sdlmSubstate, msg2, len2);
        }
        else if(check_for_internal_msg(senderName, msg1, len1))
        {
            sldm_service_process_substate(&sdlmSuperstate,&sdlmSubstate, msg1, len1);
        }
        else
        {
            qDebug() << "Ignoring message source: " << senderName;
        }
        //else ignore.
        break;
    case STATE_FIRMWARE_DOWNLOADING:  //Do nothing and let it runs it's course.
#ifdef IB_TWO_WAY_DOWNLOAD

        if(sdlm_service_check_internal_event_response(msg1, EVENT_TYPE_CPE_UNABLE_TO_DOWNLOAD_FILE) == SDLM_OK)
        {
            qDebug() << "error reported in firmware download, switching to state STATE_WAIT_FOR_VSCVT";
            stop_response_msg_wait_timer();
            sdlm_notify_firmware_download_status(SDLM_DOWNLOAD_FAILED_STATUS);
            sdlm_notify_led_firmware_download_status(SDLM_DOWNLOAD_FAILED_STATUS);
            sdlmSuperstate = STATE_WAIT_FOR_VSCVT;
        }
        else if(sdlm_service_check_internal_event_response(msg1, EVENT_TYPE_CPE_UNABLE_TO_COMMIT_FILE) == SDLM_OK)
        {
            qDebug() << "error reported committing image file, switching to state STATE_WAIT_FOR_VSCVT";
            stop_response_msg_wait_timer();
            sdlm_notify_firmware_download_status(SDLM_DOWNLOAD_FAILED_STATUS);
            sdlm_notify_led_firmware_download_status(SDLM_DOWNLOAD_FAILED_STATUS);
            sdlmSuperstate = STATE_WAIT_FOR_VSCVT;
        }
        else if(sdlm_service_check_internal_event_response(msg1, EVENT_TYPE_CPE_IMAGE_COMMITED) == SDLM_OK)
        {
            qDebug() << "Image has been committed. Tell SUA to display reboot screen";
            stop_response_msg_wait_timer();
            sdlm_notify_led_firmware_download_status(SDLM_DOWNLOAD_COMPLETED_REBOOT_REQUIRED_STATUS);
            sdlm_notify_firmware_download_status(SDLM_DOWNLOAD_COMPLETED_REBOOT_REQUIRED_STATUS);
        }
        else if (sdlm_service_check_internal_event_response(msg1, EVENT_TYPE_CPE_IMAGE_COMMITED_NO_REBOOT) == SDLM_OK)
        {
            qDebug() << "Image has been committed; no reboot required. Switching to state STATE_WAIT_FOR_VSCVT";
            stop_response_msg_wait_timer();
            sdlm_notify_firmware_download_status(SDLM_DOWNLOAD_COMPLETED_NO_REBOOT_REQUIRED_STATUS);
            sdlm_notify_led_firmware_download_status(SDLM_DOWNLOAD_COMPLETED_NO_REBOOT_REQUIRED_STATUS);
            sdlmSuperstate = STATE_WAIT_FOR_VSCVT;
        }
        else if (sdlm_service_check_internal_event_response(msg1, EVENT_TYPE_CPE_IMAGE_FLASHING) == SDLM_OK)
        {
            qDebug() << "Image is going to be installed";
            sdlm_notify_led_firmware_download_status(SDLM_INSTALL_IN_PROGRESS_STATUS);
        }
        else if (sdlm_service_check_internal_event_response(msg1, EVENT_TYPE_CPE_IMAGE_DOWNLOAD_PERCENT) == SDLM_OK)
        {
            qDebug() << "Image is in progress of download; Tell LEDMgmt to active Led pattern with downloadPercent";
            if(sdlm_service_get_internal_response_value(msg1, &value) == SDLM_OK)
            {
                if(value)
                {   //Set percentage download before sending dbus message
                    sdlm_dbus_setPercent(atoi(value));
                    sdlm_notify_led_firmware_download_status(SDLM_DOWNLOAD_IN_PROGRESS_STATUS);
                    free (value);
                }
            }
        }
        else if (sdlm_service_check_internal_event_response(msg1, EVENT_TYPE_CPE_REBOOT) == SDLM_OK)
        {
            qDebug() << "Box is going to reboot";
            sendIntentionRebootToIcs();
        }
        else {
            qDebug() << "Initiating f/w download in progress...";
        }
#endif /* IB_TWO_WAY_DOWNLOAD */

        break;
    case STATE_HDD_FORMAT_REQUEST:
        if(check_for_cmaf_receive_msg(senderName, string1, msg2, len2))
        {
            sldm_service_process_hdd_format_state(&sdlmSuperstate,&sdlmSubstate, msg2, len2);
        }
        else if(check_for_internal_msg(senderName, msg1, len1))
        {
            sldm_service_process_hdd_format_state(&sdlmSuperstate,&sdlmSubstate, msg1, len1);
        }
        else
        {
            qDebug() << "Ignoring message source: " << senderName;
        }
        break;
    case STATE_BOOTSTRAP_INFO:
        if(check_for_cmaf_receive_msg(senderName, string1, msg2, len2))
        {
            sldm_service_process_supported_packages_get_info(&sdlmSuperstate,&sdlmSubstate, msg2, len2);
        }
        else if(check_for_internal_msg(senderName, msg1, len1))
        {
            sldm_service_process_supported_packages_get_info(&sdlmSuperstate,&sdlmSubstate, msg1, len1);
        }
        else
        {
            qDebug() << "Ignoring message source: " << senderName;
        }
        break;

    default:
        break;
    }
}

void SDLM_Service::sdlm_notify_firmware_download_status(SDLM_Status status)
{
    char *sendMsg = NULL;
    size_t lenSendMsg = 0;

    sdlm_status = status;
    build_dbus_SendMessage(status, &sendMsg, &lenSendMsg);
    qDebug() << Q_FUNC_INFO << "Notifying firmware download event" << "event" << status;
#ifdef MERGE_CMAF_SERVICES
    broadcast(MERGE_SERVICE_NAME, QString("type"), QByteArray(sendMsg));
#else
    getServiceClient()->broadcast(QString("type"), QString(), QString(sendMsg));
#endif
    SAFE_FREE(sendMsg);
}

#ifdef IB_TWO_WAY_DOWNLOAD
void SDLM_Service::sdlm_notify_led_firmware_download_status(SDLM_Status status)
{
    char *sendMsg;
    size_t lenSendMsg;

    sdlm_status = status;
    build_dbus_LedPatterns_SendMessage(status, &sendMsg, &lenSendMsg);
    qDebug() << Q_FUNC_INFO << "Notifying LED firmware download event " << "event:" << status;
    getServiceClient()->broadcast(QString("type"), QString("LEDMgmt"), QString(sendMsg));
}

void SDLM_Service::sdlm_notify_boot_sequence_status(SDLM_Status status)
{
    char *sendMsg;
    size_t lenSendMsg;

    bootSequence_status = status;
    //currently only send bootsequencecomplete message
    if (bootSequence_status == SDLM_BOOTSEQUENCE_COMPLETED_STATUS)
    {
        build_dbus_SendMessage(status, &sendMsg, &lenSendMsg);
        qDebug() << Q_FUNC_INFO << "Notifying firmware download event " << "event:" << status;
        getServiceClient()->broadcast(QString("type"), QString(), QString(sendMsg));
    }
    SAFE_FREE(sendMsg);
}
#endif /* IB_TWO_WAY_DOWNLOAD */


void SDLM_Service::triggerPackageSignatureVerification(const char *pkgId_str, const char *pkgUrl_str)
{
    qDebug()<<"crx package found, start verifying the app authentication";
    start_response_msg_wait_timer(WAIT_APP_SIGN_VERIFICATION_RESPONSE_MS, MAX_TRIES_APP_SIGN_VERIFY, true);
    m_ibAuthorizationInterface->verifyPackageSignature(m_clientHandle, QString::fromUtf8(pkgId_str), QString::fromUtf8(pkgUrl_str));
}

void SDLM_Service::triggerPackageInstall()
{
    char *sendMsg = NULL;
    size_t lenSendMsg;

    sdlm_set_vscvtState(SDLM_SERVICE_INSTALL_STARTS);
    notifySDLMStatus(SDLM_DOWNLOAD_PERCENTAGE_NOT_APPLICABLE);
    build_dbus_SendMessage(SDLM_INSTALL_APP_STATUS, &sendMsg, &lenSendMsg);
    start_response_msg_wait_timer(WAIT_INSTALL_RESPONSE_MS, MAX_TRIES_INSTALL, true);
    SDLM_Queue_DbusSendMessage(mqsdlm_dbustx, sendMsg, lenSendMsg, 1);
}

void SDLM_Service::sldm_service_process_substate(eSDLM_Service_Superstate *pSdlmSuperstate, eSDLM_Service_DownloadSubstates *pSdlmSubstate, char * msg, size_t len)
{
    char *sendMsg = NULL;
    sdlm_stat_t status = SDLM_OK;
    size_t lenSendMsg;
    bool   ver_check;
    const char *pkgId_str = NULL,*pkgUrl_str = NULL, *platform_ver_str = NULL, *pkg_ver_str = NULL;
    const char *pkgAction = NULL;
    const char *pkgHttpUrl = NULL;
    const char *pkgSourceType = NULL;
    int startDownloadStatus = 0;
#ifdef IB_TWO_WAY_DOWNLOAD
    msg_callbacks_t msgCallback =
    {
        SDLM_Queue_CallbackMessageTx,
        (void*)&mqsdlm_dbustx,
        SDLM_Queue_CallbackMessageInternalRx,
        (void*)&mqsdlm_dbusrx
    };
#endif

    Q_UNUSED(len);
    switch(*pSdlmSubstate)
    {
    case SUBSTATE_NONE:
    {
        qDebug()<<Q_FUNC_INFO <<"elapsed time started";
        m_elapsedTimer.start();
        m_diagnosticsData.resetData();
        sdlm_set_vscvtState(SDLM_SERVICE_CHECKVERSION_STARTS);
        notifySDLMStatus(SDLM_DOWNLOAD_PERCENTAGE_NOT_APPLICABLE);
        qDebug() << Q_FUNC_INFO << "Initiating package app download " << "oldState:" << "SUBSTATE_NONE" << " newState:" <<
                      "SUBSTATE_WAITING_CHECK_APP_VER";
        *pSdlmSubstate = SUBSTATE_WAITING_CHECK_APP_VER;
        build_dbus_SendMessage(SDLM_CHECK_APP_VERSION_STATUS, &sendMsg, &lenSendMsg);
        start_response_msg_wait_timer(WAIT_CHECK_VER_RESPONSE_MS, MAX_TRIES_CHECK_VER, true);
        SDLM_Queue_DbusSendMessage(mqsdlm_dbustx, sendMsg, lenSendMsg, 1);
    }
    break;
    case SUBSTATE_WAITING_CHECK_APP_VER:  // msg response will be dbus
    {
        status = sdlm_service_check_ver_response(msg);
        if( status == SDLM_OK)
        {
            sdlm_set_vscvtState(SDLM_SERVICE_CHECKVERSION_SUCCESS);
            notifySDLMStatus(SDLM_DOWNLOAD_PERCENTAGE_NOT_APPLICABLE);
            stop_response_msg_wait_timer();
            *pSdlmSubstate = SUBSTATE_WAITING_APP_DOWNLOAD_COMPLETE;
            qDebug() << Q_FUNC_INFO << "Checking application version " << "oldState:" << "SUBSTATE_WAITING_CHECK_APP_VER"
                     << "newState:" << "SUBSTATE_WAITING_APP_DOWNLOAD_COMPLETE";
            start_response_msg_wait_timer(WAIT_APP_DOWNLOAD_COMPLETE_MS, MAX_TRIES_ATTEMPT_APP_DOWNLOAD, true);
#ifdef IB_TWO_WAY_DOWNLOAD
            sdlm_msg_snd_dl_stat(NULL, true, SDLM_OK, NULL, &msgCallback);
            sdlm_initiate_download_process();
            sdlm_notify_firmware_download_status(SDLM_DOWNLOAD_IN_PROGRESS_STATUS);
#endif
            sdlm_get_packageAction(&pkgAction);
            if (0 == strcmp(pkgAction, SDLM_MSG_WHAT_INSTALL))
            {
                sdlm_get_packageId( &pkgId_str );
                sdlm_get_packageVersion(&pkg_ver_str);
                sdlm_get_sourceType(&pkgSourceType);
                sdlm_get_packageURL(&pkgHttpUrl);
                sdlm_get_local_packageURL( &pkgUrl_str );
                sdlm_get_paitPlatformVersion( &platform_ver_str );

                ver_check = m_PtrParsePlarformVersion->isPlatformVersionSame( platform_ver_str );
                if ( ver_check == true )
                {
                     const char* download_type = NULL;
                     sdlm_set_vscvtState(SDLM_SERVICE_DOWNLOAD_STARTS);
                     notifySDLMStatus(SDLM_DOWNLOAD_PERCENTAGE_NOT_APPLICABLE);
                     if(( 0 == strcmp( pkgSourceType, SDLM_MSG_SOURCE_TYPE_MHC ) ))
                     {
                         QDBusPendingReply<qint32> reply = m_ibmscInterface->startDownload(m_clientHandle,QString::fromUtf8(pkgId_str),QString::fromUtf8(pkgUrl_str));
                         reply.waitForFinished();
                         qDebug()<<"startDownload returned count: "<<reply.count()<<"  value: "<< reply.value();
                         startDownloadStatus = reply.value();
                     }
                     else if ( 0 == strcmp( pkgSourceType, SDLM_MSG_SOURCE_TYPE_HTTP ))
                     {
                        QMetaObject::invokeMethod(m_downloadMgr, "startDownload", Q_ARG(QString, QString::fromUtf8(pkgHttpUrl)),
                            Q_ARG(QString, QString::fromUtf8(pkgUrl_str)), Q_ARG(QString, QString::fromUtf8(pkgId_str)), Q_ARG(QString, QString::fromUtf8(pkg_ver_str)));
                     }

                     if ( startDownloadStatus == 0 )
                     {
                         qDebug() << Q_FUNC_INFO << "isPlatformVersionSame parsed";
                         launchDownloadProgressApp();
                         if( ( sdlm_get_downloadType(&download_type) != SDLM_FAIL ) \
                                && ( 0 == strcmp( download_type, SDLM_MSG_CRITICAL_PACKAGE ) )  \
                                && m_sdlmServiceAdaptor != NULL )
                         {
                             qDebug()<<Q_FUNC_INFO<<"notifying with status started for packageId "<<QString::fromUtf8(pkgId_str);
                             QMetaObject::invokeMethod(m_sdlmServiceAdaptor, "notifyDownloadStatusChanged", Q_ARG(QString, QString::fromUtf8(pkgId_str)), Q_ARG(int, CRITICAL_SERVICE_DOWNLOAD_STARTED));
                         }
                     }
                     else
                     {
                         qDebug()<<"Failed in startDownload startDownloadStatus"<<startDownloadStatus;
                         sdlm_set_vscvtState(SDLM_SERVICE_DOWNLOAD_CONTENT_NOT_FOUND);
                         notifySDLMStatus(SDLM_DOWNLOAD_PERCENTAGE_NOT_APPLICABLE);
                     }

                     SAFE_FREE((void*)download_type);
                }
                else
                {
                    qDebug() << Q_FUNC_INFO << "isPlatformVersionSame FAILED" << " PlatformVersion:" << platform_ver_str;
                }

                SAFE_FREE((void *)pkgId_str);
                SAFE_FREE((void *)pkgUrl_str);
                SAFE_FREE((void *)platform_ver_str);
                SAFE_FREE((void *)pkgHttpUrl);
                SAFE_FREE((void *)pkgSourceType);
                SAFE_FREE((void *)pkg_ver_str);
            }
            SAFE_FREE((void*)pkgAction);
        }//else wait to let timeout.
        else
        {
            if(msg_try_count == max_msg_tries)
            {
                /* In case of transition from Critical to Non critical vscvt message,
                   it will be detected and m_downloadProgressAppId could be destroyed */
                destroyDownloadProgressApp();

                sdlm_get_packageAction(&pkgAction);
                if ((status == SDLM_PACKAGE_ALREADY_INSTALLED) &&
                    (0 == strcmp(pkgAction, SDLM_MSG_WHAT_UNINSTALL)))
                {
                    qDebug() << Q_FUNC_INFO << "Checking application version " << "oldState:" << "SUBSTATE_WAITING_CHECK_APP_VER"
                           << "newState:" << "SUBSTATE_WAITING_APP_UNINSTALL_COMPLETE";

                    *pSdlmSubstate = SUBSTATE_WAITING_APP_UNINSTALL_COMPLETE;
                    sdlm_set_vscvtState(SDLM_SERVICE_UNINSTALL_STARTS);
                    notifySDLMStatus(SDLM_DOWNLOAD_PERCENTAGE_NOT_APPLICABLE);
                    build_dbus_SendMessage(SDLM_UNINSTALL_APP_STATUS, &sendMsg, &lenSendMsg);
                    start_response_msg_wait_timer(WAIT_UNINSTALL_RESPONSE_MS, MAX_TRIES_UNINSTALL, true);
                    SDLM_Queue_DbusSendMessage(mqsdlm_dbustx, sendMsg, lenSendMsg, 1);
                }
                else
                {
                    qDebug() << "check forced state change";
                    if(status == SDLM_PACKAGE_ALREADY_INSTALLED)
                    {
                       sdlm_set_vscvtState(SDLM_SERVICE_CHECKVERSION_PACKAGE_ALREADY_INSTALLED);
                       notifyToSWDLMngr();
                       notifySDLMStatus(SDLM_DOWNLOAD_PERCENTAGE_NOT_APPLICABLE);
                       updateDiagnosisData();
                       stop_response_msg_wait_timer();
                       sdlm_release_vsCVT();
                       qDebug() << "Substate: old=SUBSTATE_WAITING_CHECK_APP_VER, New=SUBSTATE_NONE";
                       qDebug() << "Superstate: old=STATE_APPS_DOWNLOADING, New=STATE_WAIT_FOR_VSCVT";
                       sdlm_notify_firmware_download_status(SDLM_DOWNLOAD_FAILED_STATUS);
                       *pSdlmSuperstate = STATE_WAIT_FOR_VSCVT;
                       *pSdlmSubstate   = SUBSTATE_NONE;
                       process_next_cvt_from_queue();
                    }
                    else
                    {
                       qDebug() << "Substate: SUBSTATE_WAITING_CHECK_APP_VER, ignoring the message";
                    }
                }
                SAFE_FREE((void*)pkgAction);
            } //else wait for timeout.
        }
    }
    break;
    case SUBSTATE_WAITING_APP_DOWNLOAD_COMPLETE:  // internal msg will come from SDLM callback, put on queue but not from dbus
    {
        if(sdlm_service_check_internal_event_response(msg,EVENT_TYPE_PKG_APP_DOWNLOAD_READY) == SDLM_OK)
        {
            stop_response_msg_wait_timer();

            sdlm_get_packageId( &pkgId_str );
            sdlm_get_local_packageURL( &pkgUrl_str );
            qDebug()<<"path of the url: "<<QString::fromUtf8(pkgUrl_str);
            if(QString::fromUtf8(pkgUrl_str).contains(".crx", Qt::CaseSensitive)) { /*crx package always expected to be signed*/
                qDebug() << Q_FUNC_INFO << "Waiting for application download to complete " << "oldState:" <<
                       "SUBSTATE_WAITING_APP_DOWNLOAD_COMPLETE " << "newState:" << 
                       "SUBSTATE_WAITING_APP_SIGNING_VERIFY_COMPLETE";
                *pSdlmSubstate = SUBSTATE_WAITING_APP_SIGN_VERIFY_COMPLETE;
                triggerPackageSignatureVerification(pkgId_str, pkgUrl_str);
            } else {
                qDebug() << Q_FUNC_INFO << "Waiting for application download to complete " << "oldState:" << 
                                   "SUBSTATE_WAITING_APP_DOWNLOAD_COMPLETE " << "newState:" << 
                                   "SUBSTATE_WAITING_APP_INSTALL_COMPLETE";
                *pSdlmSubstate = SUBSTATE_WAITING_APP_INSTALL_COMPLETE;
                triggerPackageInstall();
                destroyDownloadProgressApp();
            }
            SAFE_FREE((void*)pkgId_str);
            SAFE_FREE((void*)pkgUrl_str);
        }//else wait to let timeout
        else if(sdlm_service_check_internal_event_response(msg,EVENT_TYPE_PKG_APP_DOWNLOAD_FAILED) == SDLM_OK)
        {
            qDebug() << "EVENT_TYPE_PKG_APP_DOWNLOAD_FAILED check forced state change";
            sdlm_get_sourceType(&pkgSourceType);

            notifyToSWDLMngr();
            updateDiagnosisData();
            if ( 0 == strcmp( pkgSourceType, SDLM_MSG_SOURCE_TYPE_HTTP ))
            {
                qDebug() << "About to abort download request";
                QMetaObject::invokeMethod(m_downloadMgr, "abortDownload");
            }
            SAFE_FREE((void *)pkgSourceType);
            qDebug() << "About to abort download request done ";

            if(!m_downloadToFlash)
            {
                deleteDownload();
            }

            destroyDownloadProgressApp();
            stop_response_msg_wait_timer();
            sdlm_release_vsCVT();
            qDebug() << "Substate: old=SUBSTATE_WAITING_APP_DOWNLOAD_COMPLETE, New=SUBSTATE_NONE";
            qDebug() << "Superstate: old=STATE_APPS_DOWNLOADING, New=STATE_WAIT_FOR_VSCVT";
            sdlm_notify_firmware_download_status(SDLM_DOWNLOAD_FAILED_STATUS);

            *pSdlmSuperstate = STATE_WAIT_FOR_VSCVT;
            *pSdlmSubstate   = SUBSTATE_NONE;
            process_next_cvt_from_queue();
        }
        else
        {
            qDebug() << "Substate: SUBSTATE_WAITING_APP_DOWNLOAD_COMPLETE, ignoring the message";
        }

    }
    break;
    case SUBSTATE_WAITING_APP_SIGN_VERIFY_COMPLETE:  // internal msg will come from SDLM callback, put on queue but not from dbus
    {
        if(sdlm_service_check_internal_event_response(msg,EVENT_TYPE_PKG_SIGNATURE_VERIFICATION_COMPLETED) == SDLM_OK)
        {
            stop_response_msg_wait_timer();
            qDebug() << Q_FUNC_INFO << "Waiting for application signing verification to complete " <<
                           "oldState:" << "SUBSTATE_WAITING_APP_SIGNING_VERIFY_COMPLETE " << "newState:" <<
                           "SUBSTATE_WAITING_APP_INSTALL_COMPLETE";
            *pSdlmSubstate = SUBSTATE_WAITING_APP_INSTALL_COMPLETE;
            triggerPackageInstall();
            destroyDownloadProgressApp();
        }//else wait to let timeout
        else if(sdlm_service_check_internal_event_response(msg,EVENT_TYPE_PKG_SIGNATURE_VERIFICATION_FAILED) == SDLM_OK)
        {
            qDebug() << "EVENT_TYPE_PKG_SIGNATURE_VERIFICATION_FAILED check forced state change";
            sdlm_set_vscvtState(SDLM_SERVICE_SIGNING_VERIFICATION_FAILED);

            notifyToSWDLMngr();
            updateDiagnosisData();
            deleteDownload();

            destroyDownloadProgressApp();
            stop_response_msg_wait_timer();
            sdlm_release_vsCVT();
            qDebug() << "Substate: old=SUBSTATE_WAITING_APP_SIGN_VERIFY_COMPLETE, New=SUBSTATE_NONE";
            qDebug() << "Superstate: old=STATE_APPS_DOWNLOADING, New=STATE_WAIT_FOR_VSCVT";
            sdlm_notify_firmware_download_status(SDLM_DOWNLOAD_FAILED_STATUS);

            *pSdlmSuperstate = STATE_WAIT_FOR_VSCVT;
            *pSdlmSubstate   = SUBSTATE_NONE;
            process_next_cvt_from_queue();
        }
        else
        {
            qDebug() << "Ignoring the message in SUBSTATE_WAITING_APP_SIGN_VERIFY_COMPLETE";
        }
    }
    break;
    case SUBSTATE_WAITING_APP_INSTALL_COMPLETE: // msg response will be dbus
    {
        const char *downloadType;
        sdlm_stat_t instal_status ;
        instal_status = sdlm_service_check_install_response(msg);
        qDebug() << "Status of sdlm_service_check_install_response:"<<instal_status;

        if(instal_status == SDLM_OK)
        {
            sdlm_set_vscvtState(SDLM_SERVICE_INSTALL_SUCCESS);
            stop_response_msg_wait_timer();
            sdlm_get_downloadType(&downloadType);
            sdlm_get_sourceType(&pkgSourceType);

            sdlm_build_send_app_download_done();
            if ( (0 == strcmp(downloadType, SDLM_MSG_CRITICAL_PACKAGE)) )
            {
                qDebug() << "sending critical package installed message";
                build_dbus_SendMessage(SDLM_CRITICAL_PACKAGE_INSTALLED_STATUS, &sendMsg, &lenSendMsg);
                SDLM_Queue_DbusSendMessage(mqsdlm_dbustx, sendMsg, lenSendMsg, 1);
            }
            if ( 0 == strcmp(pkgSourceType, SDLM_MSG_SOURCE_TYPE_HDD))
            {
                notifySDLMStatus(SDLM_DOWNLOAD_PERCENTAGE_NOT_APPLICABLE);
                notifyToSWDLMngr();
                updateDiagnosisData();
                /* HDD botup install, dont backup the installer */
                deleteDownload();
                removeCVTMessageFromFailedList();
                sdlm_release_vsCVT();
                qDebug() << Q_FUNC_INFO << "Waiting for application install to complete " << "oldState:" <<
                         "SUBSTATE_WAITING_APP_INSTALL_COMPLETE " << "newState:" << "SUBSTATE_NONE";
                sdlm_notify_firmware_download_status(SDLM_DOWNLOAD_COMPLETED_REBOOT_REQUIRED_STATUS);
                *pSdlmSuperstate = STATE_WAIT_FOR_VSCVT;
                *pSdlmSubstate   = SUBSTATE_NONE;
                process_next_cvt_from_queue();
            }
            else
            {
                /* New application install */
                /* getPackageInfo check if storage mode is HDD, if yes backup the installer */
                qDebug() << "sending get info for package just installed";
                *pSdlmSubstate = SUBSTATE_WAITING_APP_GET_INFO;

                qDebug() << "Substate: old=SUBSTATE_WAITING_APP_INSTALL_COMPLETE, New=SUBSTATE_WAITING_APP_GET_INFO";
                qDebug() << "Superstate: old=STATE_APPS_DOWNLOADING, New=STATE_APPS_DOWNLOADING";

                build_dbus_SendMessage(SDLM_GET_PACKAGE_INFO_STATUS, &sendMsg, &lenSendMsg);
                start_response_msg_wait_timer(WAIT_GET_INFO_RESPONSE_MS, MAX_TRIES_GET_INFO, true);
                SDLM_Queue_DbusSendMessage(mqsdlm_dbustx, sendMsg, lenSendMsg, 1);
            }
            if (downloadType)
            {
                free ((void *)downloadType);
                downloadType = NULL;
            }
            if (pkgSourceType)
            {
                free ((void *)pkgSourceType);
                pkgSourceType = NULL;
            }
        } //else wait for timeout
        else if (instal_status== SDLM_INSTALL_FAILED)
        {

            qDebug() << "SDLM_SERVICE_INSTALL_FAILED check forced state change"<<*pSdlmSubstate;
            sdlm_set_vscvtState(SDLM_SERVICE_INSTALL_FAILED);
            notifySDLMStatus(SDLM_DOWNLOAD_PERCENTAGE_NOT_APPLICABLE);
            notifyToSWDLMngr();
            updateDiagnosisData();
            deleteDownload();

            destroyDownloadProgressApp();
            stop_response_msg_wait_timer();
            sdlm_release_vsCVT();
            qDebug() << "Substate: old=SUBSTATE_WAITING_APP_INSTALL_COMPLETE, New=SUBSTATE_NONE";
            qDebug() << "Superstate: old=STATE_APPS_DOWNLOADING, New=STATE_WAIT_FOR_VSCVT";
            sdlm_notify_firmware_download_status(SDLM_DOWNLOAD_FAILED_STATUS);

            *pSdlmSuperstate = STATE_WAIT_FOR_VSCVT;
            *pSdlmSubstate   = SUBSTATE_NONE;
            process_next_cvt_from_queue();

        }
        else
        {
            qDebug() << "Substate: SUBSTATE_WAITING_APP_INSTALL_COMPLETE, ignoring the message";
        }
    }
    break;
    case SUBSTATE_WAITING_APP_GET_INFO:
    {
        const char *pkgUrlStr = NULL;
        char *storage_mode = NULL;

        if (sdlm_service_check_get_package_info_response(msg, &storage_mode) == SDLM_OK)
        {
            qDebug() << "SUBSTATE_WAITING_APP_GET_INFO : storage_mode = " << storage_mode;

            if (0 == strcmp(storage_mode, "hdd"))
            {
                /* this app is installed to hdd, backup the installer */
                if (SDLM_OK == sdlm_get_local_packageURL( &pkgUrlStr )
                    && NULL != pkgUrlStr)
                {
                    m_ibHDDInterface->backupInstaller( m_clientHandle, pkgUrlStr);
                }
            }
            else
            {
                /* this app is installed to flash, no need to back it up */
                deleteDownload();
            }

            sdlm_set_vscvtState(SDLM_SERVICE_INSTALL_SUCCESS);
            notifySDLMStatus(SDLM_DOWNLOAD_PERCENTAGE_NOT_APPLICABLE);
            notifyToSWDLMngr();
            removeCVTMessageFromFailedList();
            stop_response_msg_wait_timer();
            updateDiagnosisData();
            sdlm_release_vsCVT();

            qDebug() << "Substate: old=SUBSTATE_WAITING_APP_GET_INFO, New=SUBSTATE_NONE";
            qDebug() << "Superstate: old=STATE_APPS_DOWNLOADING, New=STATE_WAIT_FOR_VSCVT";

            *pSdlmSuperstate = STATE_WAIT_FOR_VSCVT;
            *pSdlmSubstate   = SUBSTATE_NONE;
            process_next_cvt_from_queue();
        }
        else
        {
            qDebug() << "Substate: SUBSTATE_WAITING_APP_GET_INFO, ignoring the message";
        }

        SAFE_FREE(storage_mode);
        SAFE_FREE((void *)pkgUrlStr);
    }
    break;
    case SUBSTATE_WAITING_APP_UNINSTALL_COMPLETE: // msg response will be dbus
    {
        if(sdlm_service_check_uninstall_response(msg) == SDLM_OK)
        {
            sdlm_set_vscvtState(SDLM_SERVICE_UNINSTALL_SUCCESS);
            notifyToSWDLMngr();
            notifySDLMStatus(SDLM_DOWNLOAD_PERCENTAGE_NOT_APPLICABLE);
            updateDiagnosisData();
            stop_response_msg_wait_timer();
            deleteInstallerFromHdd();
            sdlm_release_vsCVT();
            qDebug() << Q_FUNC_INFO << "Waiting for application uninstall to complete " << "oldState:" << 
                         "SUBSTATE_WAITING_APP_UNINSTALL_COMPLETE " <<"newState:" << "SUBSTATE_NONE";
            sdlm_notify_firmware_download_status(SDLM_DOWNLOAD_COMPLETED_REBOOT_REQUIRED_STATUS);
            *pSdlmSuperstate = STATE_WAIT_FOR_VSCVT;
            *pSdlmSubstate   = SUBSTATE_NONE;
            process_next_cvt_from_queue();
        } //else wait for timeout

        else
        {
            qDebug() << "Substate: SUBSTATE_WAITING_APP_UNINSTALL_COMPLETE, ignoring the message";

        }
    }
    break;
    default:
        break;
    }

    SAFE_FREE (sendMsg);
}

sdlm_stat_t SDLM_Service::sdlm_service_check_ver_response(const char * dbus_msg)
{
    json_object * jobj = NULL;
    sdlm_stat_t status = SDLM_OK;

    if (dbus_msg)
    {
        do
        {
            SDLM_Receive_Messages_t msgWhat;
            SDLM_DbusReceiveMsg recMsgStruct;
            memset_s(&recMsgStruct, sizeof(SDLM_DbusReceiveMsg), 0, sizeof(SDLM_DbusReceiveMsg));
            status = sdlm_dbus_messaging_init(dbus_msg,&jobj);

            if (status != SDLM_OK)
            {
                qDebug() << "Unable to initialize json object from json string, status:" << status;
                break;
            }

            //--Ok, if here, we are dealing with a json object, lets look for the "what" field
            status = sdlm_dbus_messaging_what(jobj,&msgWhat);
            if (status != SDLM_OK)
            {
                qDebug() << "Unable to determine XMMC Msg type from json object, status:" << status;
                break;
            }

            if (msgWhat != SDLM_CHECK_VER_RESPONSE)
            {
                qDebug() << "Not SDLM_CHECK_VER_RESPONSE, msgWhat:"  << msgWhat;
                status = SDLM_FAIL;
                break;
            }

            status = sdlm_dbus_messaging_process_receive_msg(jobj, &recMsgStruct);

            if (status != SDLM_OK)
            {
                qDebug() << "Unable to process json object containing receive message, status:" << status;
                break;
            }

            const char * vsCVT_packageId;
            sdlm_get_packageId(&vsCVT_packageId);

            if (!vsCVT_packageId)
            {
                qDebug() << "Unable to get the packageId for currently processing vsCVT";
                status = SDLM_FAIL;
                break;
            }

            if(0 == strcmp(recMsgStruct.package_id, vsCVT_packageId))
            {
                if(recMsgStruct.result != NULL)
                {

                    if(!strcmp(recMsgStruct.result, "true"))
                    {
                        qDebug() << "package is the same version";
                        // No reason to retry. over-ride counter.
                        msg_try_count = max_msg_tries;

                        sdlm_notify_firmware_download_status(SDLM_DOWNLOAD_COMPLETED_NO_REBOOT_REQUIRED_STATUS);
                        status = SDLM_PACKAGE_ALREADY_INSTALLED;
                    }
                    else
                    {
                        qDebug() << "check version pass: package is different version";
                        sdlm_set_packageUpgrade(true);
                    }
                }
                else if(recMsgStruct.message != NULL)
                {
                    if(!strcmp(recMsgStruct.message, SDLM_MSG_ERROR_NO_PKG_INSTALLED))
                    {
                        qDebug() << "check version pass: package is not installed";
                    }
                    else
                    {
                        status = SDLM_FAIL;
                        qCritical() << "check version invalid: unexpected error message in response";
                    }

                }
                else
                {
                    status = SDLM_FAIL;
                    qCritical() << "check version invalid: unexpected error";

                }

            }
            else
            {
                qDebug() << "check version fail: package ID mismatch in response";
                status = SDLM_FAIL;
            }

            SAFE_FREE((void *)vsCVT_packageId);

        }while(0);

        if(jobj) json_object_put(jobj);
    }

    return status;
}

sdlm_stat_t SDLM_Service::sdlm_service_check_install_response(const char * dbus_msg)
{
    json_object * jobj = NULL;
    sdlm_stat_t status = SDLM_OK;

    if (dbus_msg)
    {
        do
        {
            SDLM_Receive_Messages_t msgWhat;
            SDLM_DbusReceiveMsg recMsgStruct;

            status = sdlm_dbus_messaging_init(dbus_msg,&jobj);

            if (status != SDLM_OK)
            {
                qDebug() << "Unable to initialize json object from json string, status:" << status;
                break;
            }

            //--Ok, if here, we are dealing with a json object, lets look for the "what" field
            status = sdlm_dbus_messaging_what(jobj,&msgWhat);
            if (status != SDLM_OK)
            {
                qDebug() << "Unable to determine XMMC Msg type from json object, status:" << status;
                break;
            }

            if (msgWhat != SDLM_INSTALL_RESPONSE)
            {
                qDebug() << "Not SDLM_INSTALL_RESPONSE, msgWhat:"  << msgWhat;
                status = SDLM_FAIL;
                break;
            }

            status = sdlm_dbus_messaging_process_receive_msg(jobj, &recMsgStruct);

            if (status != SDLM_OK)
            {
                qDebug() << "Unable to process json object containing receive message, status:" << status;
                status = SDLM_INSTALL_FAILED;   /* Any of the mandatory feilds from manifest.json is missing*/
                break;
            }

            const char * vsCVT_packageId;
            sdlm_get_packageId(&vsCVT_packageId);

            if (!vsCVT_packageId)
            {
                qDebug() << "Unable to get the packageId for currently processing vsCVT";
                status = SDLM_FAIL;
                break;
            }

            if(0 == strcmp(recMsgStruct.package_id, vsCVT_packageId))
            {

                if(recMsgStruct.status != NULL)
                {

                    if(0 == strcmp(recMsgStruct.status, SDLM_MSG_STATUS_FAILURE))
                    {
                        qDebug() << "install failed";
                        status = SDLM_INSTALL_FAILED;
                    }

                }

            }
            else
            {
                qDebug() << "install check version fail: package ID mismatch in response";
                qDebug() <<"recMsgStruct.package_id: "<<recMsgStruct.package_id<<" vsCVT_packageId: "<<vsCVT_packageId;
                status = SDLM_INSTALL_FAILED;
            }

            SAFE_FREE((void *)vsCVT_packageId);

        } while(false);
        if(jobj) json_object_put(jobj);
    }

    return status;
}

sdlm_stat_t SDLM_Service::sdlm_service_check_uninstall_response(const char * dbus_msg)
{
    json_object * jobj = NULL;
    sdlm_stat_t status = SDLM_OK;

    if (dbus_msg)
    {
        do
        {
            SDLM_Receive_Messages_t msgWhat;
            SDLM_DbusReceiveMsg recMsgStruct;

            status = sdlm_dbus_messaging_init(dbus_msg,&jobj);

            if (status != SDLM_OK)
            {
                qDebug() << "Unable to initialize json object from json string, status:" << status;
                break;
            }

            //--Ok, if here, we are dealing with a json object, lets look for the "what" field
            status = sdlm_dbus_messaging_what(jobj,&msgWhat);
            if (status != SDLM_OK)
            {
                qDebug() << "Unable to determine 'what' field from json object, status:" << status;
                break;
            }

            if (msgWhat != SDLM_UNINSTALL_RESPONSE)
            {
                qDebug() << "Not SDLM_UNINSTALL_RESPONSE, msgWhat:"  << msgWhat;
                status = SDLM_FAIL;
                break;
            }

            status = sdlm_dbus_messaging_process_receive_msg(jobj, &recMsgStruct);

            if (status != SDLM_OK)
            {
                qDebug() << "Unable to process json object containing receive message, status:" << status;
                break;
            }

            const char * vsCVT_packageId;
            sdlm_get_packageId(&vsCVT_packageId);

            if(0 == strcmp(recMsgStruct.package_id, vsCVT_packageId))
            {
                if(recMsgStruct.status != NULL)
                {
                    if(0 == strcmp(recMsgStruct.status, SDLM_MSG_STATUS_FAILURE))
                    {
                        qDebug() << "uninstall failed";
                        status = SDLM_FAIL;
                    }
                }
            }
            else
            {
                qDebug() << "uninstall fail: package ID mismatch in response";
                status = SDLM_FAIL;
            }

            SAFE_FREE((void *)vsCVT_packageId);

        } while (false);
        if(jobj) json_object_put(jobj);
    }

    return status;
}
/*
SAMPLE destroy Response
=======================
{what: onStopped, status: success, payload: {canonicalId : epgapp/EpgAppProxy}}
*/

/**
  @brief sdlm_service_check_hdd_state_destroy_response,
   It process all incoming response messages while in SUBSTATE_WAITING_APP_DESTROY_COMPLETE
   Returns SDLM_OK if response received is matching with requested packageId
   Returns SDLM_FAIL for all other cases.
*/
sdlm_stat_t SDLM_Service::sdlm_service_check_hdd_state_destroy_response(const char * dbus_msg)
{
    sdlm_stat_t status = SDLM_FAIL;
    QJsonDocument jsonDoc;
    QJsonObject jsonObj;
    QJsonValue jsonVal;
    QJsonObject jsonPayloadObj;
    QString canonicalId;
    do
    {
        if ( !dbus_msg)
        {
            qDebug() << "hdd_state_destroy fail: dbus_msg is empty";
            break;
        }

        jsonDoc = QJsonDocument::fromJson( dbus_msg );
        if ( !jsonDoc.isObject() )
        {
            qDebug() << "hdd_state_destroy fail: fromJson to jsonDoc failed";
            break;
        }

        jsonObj = jsonDoc.object();
        jsonVal = jsonObj[SDLM_MSG_WHAT];
        if ( jsonVal.toString() != SDLM_MSG_WHAT_ONSTOPPED )
        {
            qDebug() << "hdd_state_destroy: wrong what: "<< jsonVal.toString();
            break;
        }

        jsonPayloadObj = jsonObj[SDLM_MSG_PAYLOAD].toObject();
        jsonVal = jsonPayloadObj[SDLM_MSG_CANONICALID];
        canonicalId = m_packageId + "/" + m_packageId;
        if ( jsonVal.toString() != canonicalId )
        {
            qDebug() << "hdd_state_destroy: canonicalId: "<< jsonVal.toString() <<" NOT expected "<<canonicalId;
            break;
        }

        /* set return as SDLM_OK, since the response received is for destroy with expected packageid */
        status = SDLM_OK;

    }while ( 0 );
    qDebug() << "hdd_state_destroy: returns with status: "<< status;
    return status;
}

/*
SAMPLE getInfo Response
=======================
{
    "applicationType": "EXTERNAL ",
    "clientContext": "com.cisco.vss.SDLM_Service ",
    "packageIcon": "",
    "packageId": "google ",
    "packageName": "google ",
    "packageVersion": "1.0 ",
    "payload": {
        "dataSourceList": [],
        "serviceList": [],
        "uiList": [{
            "icon": "",
            "id": "google ",
            "mimeType": "VSS_WEB"
            "intents": [],
            "status": "NOT_EXISTING "
        }]
    },
    "status": "success ",
    "storage-mode": "hdd ",
    "what ": "getInfo "
}
*/

/**
  @brief sdlm_service_check_hdd_state_get_info_response,
   It process all incoming response messages while in SUBSTATE_WAITING_APP_GET_INFO
   [output] destroy_manager -if storage-mode is 'hdd' and status is 'STARTED', output's appropriate
                             manager to call for destroying the package.
   Returns SDLM_OK if response received is matching with requested packageId
   Returns SDLM_FAIL for all other cases.
*/
sdlm_stat_t SDLM_Service::sdlm_service_check_hdd_state_get_info_response(const char * dbus_msg)
{
    sdlm_stat_t status = SDLM_FAIL;
    QJsonDocument jsonDoc;
    QJsonObject jsonObj;
    QJsonValue jsonVal;
    QJsonObject jsonPayloadObj;
    QJsonArray jsonarray;

    do
    {
        if ( !dbus_msg )
        {
            qDebug() << "hdd_state_get_info fail: dbus_msg is empty";
            break;
        }

        jsonDoc = QJsonDocument::fromJson( dbus_msg );
        if ( !jsonDoc.isObject() )
        {
            qDebug() << "hdd_state_get_info fail: fromJson to jsonDoc failed";
            break;
        }

        jsonObj = jsonDoc.object();
        jsonVal = jsonObj[SDLM_MSG_WHAT];
        if ( jsonVal.toString() != SDLM_MSG_WHAT_GET_PACKAGE_INFO )
        {
            qDebug() << "hdd_state_get_info: wrong what: "<< jsonVal.toString();
            break;
        }

        jsonVal = jsonObj[SDLM_MSG_PACKAGE_ID];
        if ( jsonVal.toString() != m_packageId )
        {
            qDebug() << "hdd_state_get_info: failed status: "<< jsonVal.toString();
            break;
        }

        /* set return as SDLM_OK, since the response received is for getInfo with expected packageid */
        status = SDLM_OK;

        jsonVal = jsonObj[SDLM_MSG_STATUS];
        if ( jsonVal.toString() != SDLM_MSG_STATUS_SUCCESS )
        {
            qDebug() << "hdd_state_get_info: failed status: "<< jsonVal.toString();
            break;
        }

        jsonPayloadObj = jsonObj[SDLM_MSG_PAYLOAD].toObject();
        jsonVal = jsonPayloadObj.value(SDLM_MSG_SERVICE_LIST);
        QJsonValue storageModVal = jsonObj[SDLM_MSG_PACKAGE_STORAGE_MODE];
        if( !jsonVal.toArray().isEmpty() ) //service list not empty, so it is a service
        {
            if ( (storageModVal.toString()).trimmed() != SDLM_MSG_STORAGE_MODE_HDD )
            {
                qDebug() << "hdd_state_get_info: not hdd package, storage-mode: "<< storageModVal.toString();
                break;
            }
        }
        jsonarray = jsonVal.toArray();
        QString status;
        QString mimeType;
        destoryPkgStruct pkgStruct;

        foreach (const QJsonValue & v, jsonarray)
        {
            status = v.toObject().value(SDLM_MSG_STATUS).toString();
            mimeType = v.toObject().value("mimeType").toString();
            qDebug() <<" status: " <<status<<" mimetype: "<<mimeType;
            if ( v.toObject().value(SDLM_MSG_STATUS).toString() == SDLM_MSG_STARTED )
            {
                qDebug() <<" hdd_state_get_info: service package in STARTED state, packageId: " << m_packageId <<" will be destroyed ";
                pkgStruct.mimeType = mimeType;
                pkgStruct.pkgType = PACKAGE_DESTROY_SRV_PROXY_MGR;
                m_hddPackages.insert(m_packageId, pkgStruct);
                break;
            }
        }

        jsonVal = jsonPayloadObj.value(SDLM_MSG_UI_LIST);
        jsonarray = jsonVal.toArray();

        foreach (const QJsonValue & v, jsonarray)
        {
            status = v.toObject().value(SDLM_MSG_STATUS).toString();
            mimeType = v.toObject().value(PACKAGE_MIMETYPE).toString();
            qDebug() <<" status: " <<status<<" mimetype: "<<mimeType;

            //Package status 'SDLM_MSG_STOPPED' indicates UI package running in background
            if ( v.toObject().value(SDLM_MSG_STATUS).toString() == SDLM_MSG_STARTED
                    || v.toObject().value(SDLM_MSG_STATUS).toString() == SDLM_MSG_STOPPED )
            {
                qDebug() <<" hdd_state_get_info: userinterface package in STARTED/STOPPED state, packageId: " << m_packageId;
                pkgStruct.mimeType = mimeType;
                pkgStruct.pkgType = PACKAGE_DESTROY_APP_PROXY_MGR;
                if ( (storageModVal.toString()).trimmed() == SDLM_MSG_STORAGE_MODE_HDD ) {
                    m_hddPackages.insert(m_packageId, pkgStruct);
                } else {
                    m_nonHddUIPackages.insert(m_packageId, pkgStruct);
                }
                break;
            }
        }
        qDebug() <<" hdd_state_get_info: processed getInfo response, packageId: " << m_packageId ;

    }while ( 0 );
    return status;
}


/*
SAMPLE LIST Response
=======================
{"clientContext":"ctx","payload":{"count":14,"message":"14 package(s) found","packageList":[
{"packageIcon":"","packageId":"DialServerService","packageName":"DialServerService","packageVersion":"1.0"},
{"packageIcon":"","packageId":"CmafBridgeAgent","packageName":"Cmaf BridgeAgent","packageVersion":"1.0.0"},
{"packageIcon":"","packageId":"DownloadProgressApp","packageName":"DownloadProgressApp","packageVersion":"1.0.0"},
{"packageIcon":"","packageId":"epgapp","packageName":"EPG App","packageVersion":"1.0"},
{"packageIcon":"","packageId":"AppSeqService","packageName":"AppSeqService","packageVersion":"1.0"},
{"packageIcon":"/mnt/flash/cmaf/flash/externalapps/HTMLDemo/HTMLDemo.svg","packageId":"HTMLDemo","packageName":"HTMLDemo","packageVersion":"2.0"},
{"packageIcon":"","packageId":"factoryApp","packageName":"Factory App","packageVersion":"1.0"},
{"packageIcon":"","packageId":"SDLM_Service","packageName":"SDLM_Service","packageVersion":"1.0"},
{"packageIcon":"","packageId":"BlinkLauncher","packageName":"BlinkLauncher","packageVersion":"1.0"},
{"packageIcon":"","packageId":"qmlintenttest","packageName":"provider","packageVersion":"1.0"},
{"packageIcon":"","packageId":"evojvmcontainer","packageName":"evojvmcontainer","packageVersion":"1.0"},
{"packageIcon":"","packageId":"EvoNotificationServicePID","packageName":"EvoNotificationServicePID","packageVersion":"1.0"},
{"packageIcon":"","packageId":"com.cisco.vss.packageManager","packageName":"App","packageVersion":"1.0"},
{"packageIcon":"/NDS/cmaf/packages/YouTube/YouTube.jpg","packageId":"YouTube","packageName":"YouTube","packageVersion":"2.0"}]},
"status":"success","what":"list"}
*/

/**
  @brief sdlm_service_check_hdd_state_list_response,
   It process all incoming response messages while in SUBSTATE_WAITING_APP_LIST
   Returns SDLM_OK if response message received is for cmaf list query.
   Returns SDLM_FAIL for all other cases.
*/
sdlm_stat_t SDLM_Service::sdlm_service_check_hdd_state_list_response(const char * dbus_msg)
{
    sdlm_stat_t status = SDLM_FAIL;
    QJsonDocument jsonDoc ;
    QJsonObject jsonObj ;
    QJsonValue jsonVal;
    QJsonObject jsonPayloadObj ;
    QJsonObject jsonPackageListObj ;
    int count = 0;

    do
    {
        if ( !dbus_msg)
        {
            qDebug() << "list response fail: dbus_msg is empty";
            break;
        }

        if ( !listResponseQueue.empty() )
        {
            qDebug() << "list response fail: listResponseQueue is already non-empty";
            break;
        }

        jsonDoc = QJsonDocument::fromJson( dbus_msg );
        if ( !jsonDoc.isObject() )
        {
            qDebug() << "list response fail: fromJson to jsonDoc failed";
            break;
        }

        jsonObj = jsonDoc.object();
        jsonVal = jsonObj[SDLM_MSG_WHAT];
        if ( jsonVal.toString() != SDLM_MSG_WHAT_LIST )
        {
            qDebug() << "list response fail: wrong what: "<< jsonVal.toString();
            break;
        }
        /* set return as  SDLM_OK, since the response received is for LIST query */
        status = SDLM_OK;
        jsonVal = jsonObj[SDLM_MSG_STATUS];
        if ( jsonVal.toString() != SDLM_MSG_STATUS_SUCCESS )
        {
            qDebug() << "list response fail: failed status: "<< jsonVal.toString();
            break;
        }

        jsonPayloadObj = jsonObj[SDLM_MSG_PAYLOAD].toObject();
        jsonVal = jsonPayloadObj[SDLM_MSG_COUNT];
        count = jsonVal.toInt();

        if ( count <= 0 )
        {
            qDebug() << "list response fail: count is: "<< count;
            break;
        }

        qDebug() << "list response : count is: "<< count;
        jsonVal = jsonPayloadObj.value(SDLM_MSG_PACKAGE_LIST);
        QJsonArray array = jsonVal.toArray();

        foreach (const QJsonValue & v, array)
        {
            qDebug() <<" packageId: " <<v.toObject().value(SDLM_MSG_PACKAGE_ID).toString();
            listResponseQueue.push(v.toObject().value(SDLM_MSG_PACKAGE_ID).toString());
        }
    }while ( 0 );
    qDebug() << "sdlm_service_check_list_response exiting, status: "<< status;

    return status;
}

sdlm_stat_t SDLM_Service::sdlm_service_check_get_package_info_response(const char * dbus_msg, char **storage_mode)
{
    json_object * jobj = NULL;
    sdlm_stat_t status = SDLM_OK;

    if (dbus_msg)
    {
        do
        {
            SDLM_Receive_Messages_t msgWhat;
            SDLM_DbusReceiveMsg recMsgStruct;

            status = sdlm_dbus_messaging_init(dbus_msg,&jobj);

            if (status != SDLM_OK)
            {
                qDebug() << "Unable to initialize json object from json string, status:" << status;
                break;
            }

            //--Ok, if here, we are dealing with a json object, lets look for the "what" field
            status = sdlm_dbus_messaging_what(jobj, &msgWhat);
            if (status != SDLM_OK)
            {
                qDebug() << "Unable to determine 'what' field from json object, status:" << status;
                break;
            }

            if (msgWhat != SDLM_GET_PACKAGE_INFO_RESPONSE)
            {
                qDebug() << "Not SDLM_GET_PACKAGE_INFO_RESPONSE, msgWhat:"  << msgWhat;
                status = SDLM_FAIL;
                break;
            }

            status = sdlm_dbus_messaging_process_getinfo_msg(jobj, &recMsgStruct);

            if (status != SDLM_OK)
            {
                qDebug() << "Unable to process json object containing receive message, status:" << status;
                break;
            }

            const char * vsCVT_packageId;
            sdlm_get_packageId(&vsCVT_packageId);

            if (0 == strcmp(recMsgStruct.package_id, vsCVT_packageId))
            {
                if (recMsgStruct.status != NULL)
                {
                    if (0 == strcmp(recMsgStruct.status, SDLM_MSG_STATUS_FAILURE))
                    {
                        qDebug() << "install failed";
                        status = SDLM_FAIL;
                    }
                }
               *storage_mode = strdup(recMsgStruct.storage_mode);

               /*update the SDLM package version based on CMAF GET INFO response */
               const char * vsCVT_packageVersion;
               sdlm_get_packageVersion(&vsCVT_packageVersion);
               if (0 != strcmp(recMsgStruct.package_version, vsCVT_packageVersion))
               {
                   qDebug() << "updating vscvt package version as per CMAF GET INFO response";
                   sdlm_set_packageVersion(recMsgStruct.package_version);
               }
               SAFE_FREE((void *)vsCVT_packageVersion);
            }
            else
            {
                qDebug() << "get package info: package ID mismatch in response";
                status = SDLM_FAIL;
            }

            SAFE_FREE((void *)vsCVT_packageId);

        } while(0);

        if(jobj)
            json_object_put(jobj);
    }

    return status;
}


SDLM_Service::SDLM_Service() :
#ifdef MERGE_CMAF_SERVICES
                    cmaf::UIService(),
#else
                    cmaf::Service(),
#endif
                    sdlmTidDbusRx(0),sdlmTidDbusTx(0),mqsdlm_dbusrx(-1),mqsdlm_dbustx(-1),threads_created(false),isNetworkActive(false),m_pauseVscvtMsgHandling(false),m_hasVscvtMsgToProcess(false)
{
    m_timer = new QTimer(this);
    m_connectedTimer = new QTimer(this);
    m_retryTimer = new QTimer(this);
    m_retryTimer->setSingleShot(true);
    sdlmSuperstate = STATE_WAIT_FOR_VSCVT;
    sdlmSubstate = SUBSTATE_NONE;
    m_PtrParsePlarformVersion = NULL;
    m_downloadProgressAppState = PACKAGE_STATE_NONE;
    m_swdlMgr = NULL;
    m_isUsb = 0;
    int initialValueThreadStart = 0;
    int allowFork = 0;

    cmaf_package_mgr_id     = CMAF_PKG_MGR_SERVICE_ID;
    cmaf_incoming_sender_id = CMAF_INCOMING_MSG_ID;
    cmaf_package_mgr_rx_evt = SDLM_CMAF_PKG_MGR_RX_EVT_ID;
    cmaf_app_sequencer_id   = CMAF_APP_SEQUENCER_SERVICE_ID;
    m_downloadProgressAppId = DOWNLOAD_PROGRESS_APP_CANONICAL_ID;
    m_packageId             = "";

    qDebug() << "CMAF cmaf_package_mgr_id:" << cmaf_package_mgr_id;

    rx_thread_ready_to_receive = false;
    tx_thread_ready_to_receive = false;

    sem_init(&wait_for_rx_thread, allowFork, initialValueThreadStart);
    sem_init(&wait_for_tx_thread, allowFork, initialValueThreadStart);

    sdlm_svc_alive = true;
}

SDLM_Service::~SDLM_Service()
{
    delete m_timer;
    delete m_connectedTimer;
    sdlm_svc_alive = false;
    if ( m_PtrParsePlarformVersion )
    {
        delete m_PtrParsePlarformVersion;
        m_PtrParsePlarformVersion = NULL ;
    }
    if( m_sdlmServiceAdaptor )
    {
        delete m_sdlmServiceAdaptor;
        m_sdlmServiceAdaptor = NULL;
    }

    QDBusConnection dbus = QDBusConnection::sessionBus();
    dbus.unregisterObject(QString(OBJECT_PATH_SDLM_CONTROL));
    dbus.unregisterService(QString(SERVICE_NAME_SDLM_CONTROL));

    if( m_sdlmControllerAdaptor )
    {
        delete m_sdlmControllerAdaptor;
        m_sdlmControllerAdaptor = NULL;
    }
    if( m_downloadMgr )
    {
        delete m_downloadMgr;
        m_downloadMgr = NULL;
    }
    if(m_swdlMgr) {
        delete m_swdlMgr;
        m_swdlMgr = NULL;
    }

}

void SDLM_Service::onStart() {
    struct mq_attr mqAttr;
    sdlm_stat_t status;
    mqAttr.mq_maxmsg = MQ_MAX_MSG_COUNT;
    mqAttr.mq_msgsize = MQ_MAX_MSG_SIZE;
    mode_t mode =  S_IRUSR | S_IWUSR;
    int oflags = O_WRONLY | O_CREAT | O_EXCL;

#ifdef MERGE_CMAF_SERVICES
    openlog("AppFrameworkManager",(LOG_PID | LOG_NDELAY), LOG_USER);
#else
    openlog("SDLM_Service",(LOG_PID | LOG_NDELAY), LOG_USER);
#endif
    qDebug() << Q_FUNC_INFO << "SDLM Service is starting up";
    qDebug() << "Start up sdlmSuperstate=" << superstateString[sdlmSuperstate].superStateName << "Substate:" << substateString[sdlmSubstate].subStateName;
    readConfiguration();
    readSdlmCfgFile();

    mq_unlink(MQ_SDLM_PATH_DBUS_RX);
    mq_unlink(MQ_SDLM_PATH_DBUS_TX);

    qDebug() << "SDLM_Service::onStart() Create Message Queues";
    mqsdlm_dbusrx = mq_open(MQ_SDLM_PATH_DBUS_RX, oflags, mode, &mqAttr);
    mqsdlm_dbustx = mq_open(MQ_SDLM_PATH_DBUS_TX, oflags, mode, &mqAttr);

    if (mqsdlm_dbusrx < 0 || mqsdlm_dbustx < 0)
    {
        qCritical() << "ERROR: SDLM_Service::onStart() - Unable to create message queues: ";
        return;
    }

    // To Send message to another service
    // getServiceClient()->send("ServiceId_of_Another_Service", "type", "Hello", "Another Service!");
    register_ack = false;
    sdlm_started = false;
    sdlm_send_inform = false;
    regMsg = NULL;
    sdlm_status = SDLM_DOWNLOAD_NO_UPDATE_STATUS;
#ifdef IB_TWO_WAY_DOWNLOAD
    sdlm_xmpp_connected = false;

    bootSequence_status = SDLM_BOOTSEQUENCE_INITIAL_STATUS;

    // timer to stop software-update-app in case of XMPP connection failed
    connect(m_connectedTimer, SIGNAL(timeout()), this, SLOT(connectTimeout()));

    connect(m_timer, SIGNAL(timeout()), this, SLOT(toto()));
    m_timer->start(10000);

    buildSendXMPPRegistration();

    // add getSoftwareDownloadStatus and reboot method to dbus interface
    new SDLM_ServiceAdaptor(this);
    QDBusConnection connection = QDBusConnection::sessionBus();
    connection.connect("", "", DBUS_INTERFACE_NAME, "getSoftwareDownloadStatus", this, SLOT(getSoftwareDownloadStatus()));
    connection.connect("", "", DBUS_INTERFACE_NAME, "getBootSequenceStatus", this, SLOT(getBootSequenceStatus()));
    connection.connect("", "", DBUS_INTERFACE_NAME, "reboot", this, SLOT(reboot()));

#endif /* IB_TWO_WAY_DOWNLOAD */

    qDebug() << "SDLM_Service::m_timer() <--- done";
    connect(m_timer, SIGNAL(timeout()), this, SLOT(toto()));
    m_timer->start(10000);

    // add getSoftwareDownloadStatus
    m_sdlmServiceAdaptor = new SDLM_ServiceAdaptor(this);
    QDBusConnection connection = QDBusConnection::sessionBus();
    connection.connect("", "", DBUS_INTERFACE_NAME, "getDownloadPercentage", this, SLOT(getDownloadPercentage()));
    connection.connect("", "", DBUS_INTERFACE_NAME, "getFailedCVTMessages", this, SLOT(getFailedCVTMessages()));
    connection.connect("", "", DBUS_INTERFACE_NAME, "getSDLMServiceDiagnostics", this, SLOT(getSDLMServiceDiagnostics()));

    /* Creates SDLM_ServicePrxy() and hook to MHC SDLM CLIENT DBUS CONNECTION*/
    m_ibmscInterface = new CiscoIbMSCInterface(MSC_DBUS_NAME, MSC_DBUS_PATH, QDBusConnection::sessionBus(), this);
    connect(m_ibmscInterface, SIGNAL(notifyDownloadStatus(const QString &, int )),this,SLOT(notifyDownloadStatusSlot(const QString &, int )));
    connect(m_ibmscInterface, SIGNAL(notifySACStatus(int, int)),this,SLOT(handleSACStatusSlot(int, int)));
    connect(m_ibmscInterface, SIGNAL(notifyVsCVT(const QString &)),this,SLOT(notifyVsCVTSlot(const QString &)));
    m_ibHDDInterface = new CiscoIbHDDInterface(MSC_DBUS_NAME, MSC_DBUS_PATH, QDBusConnection::sessionBus(), this);
    connect(m_ibHDDInterface, SIGNAL(notifyHDDFormatStarted(const QString &)),this,SLOT(notifyHDDFormatStartedSlot(const QString &)));
    m_ibAuthorizationInterface = new CiscoIbAuthorizationInterface(MSC_DBUS_NAME, MSC_DBUS_PATH, QDBusConnection::sessionBus(), this);
    connect(m_ibAuthorizationInterface, SIGNAL(notifyPackageSignatureVerificationStatus(const QString &, int)),this,SLOT(handlePackageSignatureVerificationStatus(const QString &, int)));
    connect(m_ibmscInterface, SIGNAL(notifyDeploymentMode(int)),this,SLOT(handleDeploymentModeSlot(int)));
    connect(m_ibmscInterface, SIGNAL(notifyAppInstallationComplete(int)),this,SLOT(handleAppInstallationCompleteSlot(int)));
    connect(m_ibmscInterface, SIGNAL(notifyWaitingRoomStatus(bool)),this,SLOT(handleWaitingRoomStatusSlot(bool)));
    m_sdlmControllerAdaptor = new SDLM_ControlAdaptor(this);

    QString dbusServiceName = QString(SERVICE_NAME_SDLM_CONTROL);
    QString dbusObjectPath  = QString(OBJECT_PATH_SDLM_CONTROL);
    QDBusConnection dbus = QDBusConnection::sessionBus(); /*Use session bus*/
    if(true == dbus.registerObject(dbusObjectPath, this)) /*Register the object(this) at dbusObjectPath */
    {
        if(false == dbus.registerService(dbusServiceName)) /*Register the serviceName on the D-Bus server*/
        {
            QDBusConnection::sessionBus().unregisterObject(dbusObjectPath);
        }
    }
    else
    {
        qCritical() << "DBUS Connection Object creation failed";
    }

    if(!sdlm_started)
    {
        status = start_sdlm_core();
        if (status != SDLM_OK)
        {
            qDebug()  << "SDLM_Service: " << Q_FUNC_INFO << " - SDLM_Start Failed, status: " << status << "\n";
        }
        else
        {
            qDebug()  << "SDLM_Service: " << Q_FUNC_INFO << " - SDLM_Start Passed, status: " << status << "\n";
        }

        qDebug() << Q_FUNC_INFO << "sdlm core is about to be started and Inform is not sent yet";
    }


    m_downloadMgr = Downloader::getInstance();
    if (m_downloadMgr)
    {
        m_downloadMgr->setDownloadToFlash(m_downloadToFlash);
        isNetworkActive = m_downloadMgr->getDeviceOnlineStatus();
        connect(m_downloadMgr, SIGNAL(notifyDownloadStatus(QNetworkReply::NetworkError)),this,SLOT(notifyIPDownloadStatusSlot(QNetworkReply::NetworkError)));
        connect(m_downloadMgr, SIGNAL(notifyRuntimeDownloadStatus(QNetworkReply::NetworkError)),this,SLOT(notifyRuntimeDownloadStatusSlot(QNetworkReply::NetworkError)));
        connect(m_downloadMgr, SIGNAL(notifyNetworkConnectionStateChanged(bool)),this,SLOT(slotNetworkStatusChanged(bool)));
        connect(m_downloadMgr, SIGNAL(notifyDownloadPercentage(int)),this,SLOT(handleIPDownloadPercentageNotifySlot(int)));
        connect(m_downloadMgr, SIGNAL(notifySWDLMgrDownloadStatus(QNetworkReply::NetworkError, QByteArray)),this,SLOT(notifySWDlMgrDownloadStatusSlot(QNetworkReply::NetworkError, QByteArray)));
        connect(m_retryTimer, SIGNAL(timeout()), this, SLOT(handleRetryvsCVTTimeout()));
        if(isSWDLMgrEnabled == true) {
            qDebug()<<"SWDL Manager enabled";
            startSWDLMngr();
            updateMWSdlmPkgInfo();
        }
        if(m_isUsb && isNetworkActive){
            qDebug() << "Starting the download for USB ";
            m_downloadMgr->runtimeDownload(m_downloadSource, m_downloadPath);
        }
    }

#ifndef MERGE_CMAF_SERVICES
    // Tell everyone that we've started
    QString jsonData = "{\"what\":   \"onStarted\",\"status\": \"success\", \"clientContext\": \"ctx\",   \"payload\": {\"canonicalId\" : \""
            +   getServiceInfo().getCanonicalId() + "\"}}";

    getServiceClient()->broadcast( QString("type"), QString(),   jsonData);

    qDebug() << "SDLM_Service::onStart() <--- done";
#endif
}

#ifdef IB_TWO_WAY_DOWNLOAD
void SDLM_Service::reboot(void)
{
    qDebug() << Q_FUNC_INFO << "Get reboot command received";
    sdlm_mark_for_image_trial();
    sendIntentionRebootToIcs();
}

QString SDLM_Service::getSoftwareDownloadStatus()
{
    char *sendMsg;
    size_t lenSendMsg;

    qDebug() << Q_FUNC_INFO << "Get software download status command received";
    switch(sdlm_status)
    {
        case SDLM_CHECK_APP_VERSION_STATUS:  // msg response will be dbus
        {
            build_dbus_SendMessage(SDLM_DOWNLOAD_NO_UPDATE_STATUS, &sendMsg, &lenSendMsg);
        }
        break;
        case SDLM_INSTALL_APP_STATUS:  // msg response will be dbus
        {
            build_dbus_SendMessage(SDLM_DOWNLOAD_IN_PROGRESS_STATUS, &sendMsg, &lenSendMsg);
        }
        break;
        default:
        {
            build_dbus_SendMessage(sdlm_status, &sendMsg, &lenSendMsg);
        }
        break;
    }
    return(QString(sendMsg));

}

#endif /* IB_TWO_WAY_DOWNLOAD */


QString SDLM_Service::getDownloadPercentage()
{
    const char *packageIdStr = NULL,*downloadType = NULL;
    QString returnStr= "";

    if ( ( sdlm_get_downloadType(&downloadType) != SDLM_FAIL ) && ( 0 == strcmp( downloadType, SDLM_MSG_CRITICAL_PACKAGE ) ) )
    {
        if( ( sdlm_get_packageId( &packageIdStr ) != SDLM_FAIL ) && ( packageIdStr != NULL ) )
        {
            int iDownloadPercent = m_ibmscInterface->getDownloadPercent(m_clientHandle, QString::fromUtf8(packageIdStr));
            QString jsonData = "{\"packageId\":   \""+ QString::fromUtf8(packageIdStr) +"\",\"downloadPercent\": "+ QString::number(iDownloadPercent) +"}";
            returnStr = jsonData;
        }
    }

    SAFE_FREE((void*)downloadType);
    SAFE_FREE((void*)packageIdStr);

    return returnStr;
}

QStringList SDLM_Service::getFailedCVTMessages()
{
    QStringList failedList;
    qDebug() << Q_FUNC_INFO << m_cvtsMsgProcessFailedList.count();
    foreach(QString failedPackageId, m_cvtsMsgProcessFailedList.keys()){
        failedList.append(getConstructedFailedCVT(failedPackageId));
    }
    qDebug() << Q_FUNC_INFO << failedList;
    return failedList;
}

QString SDLM_Service::getConstructedFailedCVT(QString packageId)
{
    cvtMsgFailureStruct failedStructData = m_cvtsMsgProcessFailedList.value(packageId);
    QString jsonString;
    if(!failedStructData.cvtMsg.isEmpty())
    {
        QJsonObject jsonObj;
        jsonObj.insert("packageId", QJsonValue::fromVariant(packageId));
        jsonObj.insert("numberOfRetryAttempts", QJsonValue::fromVariant(failedStructData.attemptsCount));
        jsonObj.insert("cvtMsg", QJsonValue::fromVariant(failedStructData.cvtMsg));
        jsonObj.insert("subState", QJsonValue::fromVariant(failedStructData.whichSdlmSubstate));
        jsonObj.insert("superState", QJsonValue::fromVariant(failedStructData.whichSdlmSuperstate));
        jsonObj.insert("protocolType", QJsonValue::fromVariant(failedStructData.protocolType));
        jsonObj.insert("downloadStatus", QJsonValue::fromVariant(failedStructData.downloadStatus));
        QJsonDocument jsonDoc(jsonObj);
        jsonString = jsonDoc.toJson(QJsonDocument::Compact);
    }
    return jsonString;
}

void SDLM_Service::processCVTMsg(QString cvtMsg)
{
    qDebug()<<Q_FUNC_INFO<<" cvt message: "<<cvtMsg;
    notifyVsCVTSlot(cvtMsg);
}

void SDLM_Service::notifyNewSWURLMain(QString swdlPkgInfo)
{
    QJsonParseError err;
    err.error = QJsonParseError::NoError;
    QJsonDocument pkgInfo;
    bool rebootNeeded=false;
    QJsonObject jsonObj;
    QString url;
    QByteArray urlByteArray;

    pkgInfo= QJsonDocument::fromJson(swdlPkgInfo.toUtf8(), &err);
    if (err.error != QJsonParseError::NoError)
    {
        qWarning() << "Unable to parse json " << err.errorString();
        return;
    }
    if ( !pkgInfo.isObject() )
    {
        qDebug() << "list response fail: fromJson to jsonDoc failed";
        return;
    }
     if(m_ibmscInterface!=NULL)
    {
        qDebug() << "SWDLInfoUpdate:"<<swdlPkgInfo;
        m_ibmscInterface->SWDLInfoUpdate(m_clientHandle, swdlPkgInfo);
    }

    return;
}

#ifdef IB_TWO_WAY_DOWNLOAD

QString SDLM_Service::getBootSequenceStatus()
{
    char *sendMsg;
    size_t lenSendMsg;

    qDebug() << Q_FUNC_INFO << "Get boot sequence status command received";
    build_dbus_SendMessage(bootSequence_status, &sendMsg, &lenSendMsg);

    return(QString(sendMsg));
}
#endif /* IB_TWO_WAY_DOWNLOAD */


void SDLM_Service::startProcessingThreads(void)
{
    //--if the threads are already created, let's not start them again...
    if (!threads_created)
    {
        qDebug() << "SDLM_Service::startProcessingThreads()";
        THREAD_ON(PROCESSING_THREAD_MASK);

        qDebug() << "SDLM_Service::onStart() Starting SDLM DBUS Process Thread";
        pthread_create(&sdlmTidDbusRx,NULL,SDLM_Process_DbusReceiveMessage,this);

        qDebug() << "SDLM_Service::onStart() Starting SDLM CALLBACK Process Thread";
        pthread_create(&sdlmTidDbusTx,NULL,SDLM_Process_DbusSendMessage,this);
        threads_created = true;

    }
}

void SDLM_Service::stopProcessingThreads(void)
{

    void* pret = NULL;

    qDebug() << "SDLM_Service::stopProcessingThreads()";

    if (threads_created)
    {
        qDebug() << "SDLM_Service::stopProcessingThreads() - Threads have been created, signaling shutdown";
        //      killThreads = true;
        //--Disable thread masks
        THREAD_OFF(PROCESSING_THREAD_MASK);

        //--Send kill message to get threads out of message Q processing
        mq_send(mqsdlm_dbusrx,KILL_THREAD,strlen(KILL_THREAD),99);
        mq_send(mqsdlm_dbustx,KILL_THREAD,strlen(KILL_THREAD),99);

        //--wait for them to expire
        pthread_join(sdlmTidDbusRx, &pret);
        pthread_join(sdlmTidDbusTx, &pret);

        threads_created = false;
        rx_thread_ready_to_receive = false;
        tx_thread_ready_to_receive = false;

        qDebug() << "SDLM_Service::stopProcessingThreads() - Processing Threads (RX and TX) have been stopped";
    }
    else
    {
        qDebug() << "SDLM_Service::stopProcessingThreads() - Threads have not been created, nothing to shutdown";
    }
}

void SDLM_Service::close_messageQ()
{
    if (mqsdlm_dbusrx > 0)
    {
        mq_close(mqsdlm_dbusrx);
        mq_unlink(MQ_SDLM_PATH_DBUS_RX);
    }

    if (mqsdlm_dbustx > 0)
    {
        mq_close(mqsdlm_dbustx);
        mq_unlink(MQ_SDLM_PATH_DBUS_TX);
    }

}

void SDLM_Service::onStop()
{
    if(sdlmSuperstate == STATE_SDLM_STOPPING)
    {
        qDebug() << "SDLM_Service:onStop(): already stopping, ignoring request";
        return;
    }

    if((sdlmSuperstate == STATE_FIRMWARE_DOWNLOADING)
       || (sdlmSuperstate == STATE_FIRMWARE_DOWNLOADING))
    {
        qDebug() << "SDLM_Service::onStop() called, but service is active, ignoring request";
        return;
    }

    if(m_clientHandle != 0)
    {
        qDebug() << "SDLM_Service::onStop() <--- Before calling destroyClient m_clientHandle "<< hex <<m_clientHandle <<"\n";
        m_ibmscInterface->destroyClient(m_clientHandle);
        qDebug() << "SDLM_Service::onStop() <--- After calling destroyClient \n";
        m_clientHandle = 0;
    }

    if(sdlm_started)
    {
        if(SDLM_OK != SDLM_Stop())
        {
            // If sdlm core lib can't be stopped, should also ignore request.
            qDebug() << "sdlm core is busy, ignoring request";
            return;
        }
        sdlm_started = false;
    }

    // Put SDLM in a state to ignore messages.
    sdlmSuperstate = STATE_SDLM_STOPPING;
    sdlmSubstate = SUBSTATE_NONE;

    sdlm_svc_alive = false;

    qDebug() << "SDLM_Service::onStop(), stopping SDLM and messaging threads";
    stopProcessingThreads();

    qDebug() << "SDLM_Service::onStop(), closing message Q's";
    close_messageQ();

    // Delete MSC interfaces
    qDebug() << "SDLM_Service::onStop(), Deleting the MSC interfaces";
    if ( m_ibmscInterface )
    {
        delete m_ibmscInterface;
        m_ibmscInterface = NULL ;
    }

    //Delete HDD interface
    if ( m_ibHDDInterface )
    {
        delete m_ibHDDInterface;
        m_ibHDDInterface = NULL ;
    }

    //Delete Authorization interface
    if ( m_ibAuthorizationInterface )
    {
        delete m_ibAuthorizationInterface;
        m_ibAuthorizationInterface = NULL ;
    }

    // Assure any mem is allocated to vscvt storeage is freed in sdlm core.
    sdlm_release_vsCVT();
    while( !cvtsList.empty() )
    {
        cvtsList.pop();
    }

    while( !listResponseQueue.empty() )
    {
        qDebug() << "SDLM_Service::onStop(), Deleting the list response queue";
        listResponseQueue.pop();
    }
#ifndef MERGE_CMAF_SERVICES
    // Tell everyone that we've stopped
    QString jsonData = "{\"what\":   \"onStopped\",\"status\": \"success\", \"clientContext\": \"ctx\",  \"payload\": {\"canonicalId\" : \""
                     +   getServiceInfo().getCanonicalId() + "\"}}";

    getServiceClient()->broadcast( QString("type"), QString(),   jsonData);

    qDebug() << Q_FUNC_INFO << "SDLM Service Shutting Down";
#endif
}

sdlm_stat_t SDLM_Service::start_sdlm_core(void)
{
    sdlm_stat_t status;

    qDebug() << "SDLM_Service: start_sdlm_core";

    startProcessingThreads();

    // Make sure message processing threads are ready for feedback from SDLM Core lib.
    sem_wait(&wait_for_rx_thread);
    sem_wait(&wait_for_tx_thread);

    sem_destroy(&wait_for_rx_thread);
    sem_destroy(&wait_for_tx_thread);

    status = SDLM_Start(SDLM_Queue_CallbackMessageTx,(void*)&mqsdlm_dbustx,SDLM_Queue_CallbackMessageInternalRx,(void*)&mqsdlm_dbusrx);

    syslog (LOG_DEBUG, "(SDLM_Service), exiting %s", Q_FUNC_INFO);

    return status;
}


void SDLM_Service::receive(const QString& type, const QString& senderName, const QString& string1, const QString& string2)
{
#ifdef MERGE_CMAF_SERVICES
    QString myOwnServiceId = MERGE_SERVICE_NAME;
#else
    QString myOwnServiceId = getServiceInfo().getId();
#endif
    bool msg_processed = false;
#ifdef IB_TWO_WAY_DOWNLOAD
    sdlm_stat_t status;
#endif

    qDebug() << "SDLM_Service::receive" << type << senderName << string1 << string2;

    if(senderName != myOwnServiceId)  // workaround since receiving own broadcast message.
    {
#ifdef IB_TWO_WAY_DOWNLOAD

        if(!register_ack)
        {
            if(register_ack = checkRegisterAck(senderName,string1,string2))
            {
                //Will re-use for s/w app download messages, stay connected. disconnect(m_timer, SIGNAL(timeout()), this, SLOT(toto()));
                m_timer->stop();

                if(sdlm_xmpp_connected)
                {
                    qDebug() << "Got reg Ack and connected";

                    if(!sdlm_started)
                    {
                        status = start_sdlm_core();
                        if (status != SDLM_OK)
                        {
                            qDebug()  << "SDLM_Service: " << Q_FUNC_INFO << " - SDLM_Start Failed, status: " << status << "\n";
                        }
                        else
                        {
                            qDebug()  << "SDLM_Service: " << Q_FUNC_INFO << " - SDLM_Start Passed, status: " << status << "\n";
                        }

                        qDebug() << Q_FUNC_INFO << "sdlm core is about to be started and Inform is not sent yet";
                        if (!sdlm_send_inform)
                            send_Inform();

                    }//if(!sdlm_started)
                } //if(sdlm_xmpp_connected)
            }
        }
        else if(register_ack && (!sdlm_xmpp_connected))
        {
            QByteArray ba1 = string1.toLocal8Bit();
            char * msg1 = ba1.data();
            size_t len1 = ba1.size();

            qDebug() << "Checking connection status, got reg ack so far.";

            if(check_for_xmpp_connect_status_msg(senderName, msg1, len1, &sdlm_xmpp_connected))
            {
                // stop xmpp connected timer
                if(sdlm_xmpp_connected) m_connectedTimer->stop();

                if(sdlm_xmpp_connected && (!sdlm_started))
                {
                    qDebug() << Q_FUNC_INFO << "Registered and connected, starting SDLM_CORE";

                    status = start_sdlm_core();
                    if (status != SDLM_OK)
                    {
                        qDebug()  << "SDLM_Service: " << Q_FUNC_INFO << " - SDLM_Start Failed, status: " << status << "\n";
                    }
                    else
                    {
                        qDebug()  << "SDLM_Service: " << Q_FUNC_INFO << " - SDLM_Start Passed, status: " << status << "\n";
                    }
                    if (!sdlm_send_inform) send_Inform();
                }
            }
        }
#endif /*IB_TWO_WAY_DOWNLOAD*/

        if (sdlm_started && !string2.isEmpty())
        {
            QJsonParseError err;
            err.error = QJsonParseError::NoError;
            QJsonDocument configDoc = QJsonDocument::fromJson(string2.toUtf8(), &err);
            if (err.error != QJsonParseError::NoError)
            {
                qWarning() << "Unable to parse json " << err.errorString();
                return ;
            }
            QVariantMap parsedJson = configDoc.object().toVariantMap();

            if (parsedJson.contains(WHAT))
            {
                QString what = parsedJson.value(WHAT).toString();

                if (what == ONSTARTED || what == ONSTOPPED )
                {
                    QString status = parsedJson.value(STATUS_FIELD).toString();
                    QString canonicalId;
                    QString message;

                    bool bStarted = (what == ONSTARTED);
                    bool bStopped = (what == ONSTOPPED);
                    bool bSuccess = (status == "success");

                    if ( bSuccess )
                    {
                        canonicalId = parsedJson.value(PAYLOAD).toMap()[CANONICAL_ID].toString();
                        if ("EpgAppProxy" == senderName) {
                            if(bStopped) {
                                m_pauseVscvtMsgHandling = true;
                                qDebug() << "EpgApp stopped. App launch scenario. Pausing VSCVT Msg Handling.";
                            } else if (bStarted) {
                                m_pauseVscvtMsgHandling = false;
                                qDebug() << "EpgApp started. App exit scenario. Resuming VSCVT Msg Handling.";
                                if (m_hasVscvtMsgToProcess) {
                                    process_next_cvt_from_queue();
                                }
                            }
                        }
                    }
                    else
                    {
                        canonicalId = parsedJson.value(ERROR).toMap()[CANONICAL_ID].toString();
                        message = parsedJson.value(ERROR).toMap()[MESSAGE].toString();
                    }

                    if ( m_downloadProgressAppId == canonicalId )
                    {
                         msg_processed = true;
                        if( bStarted )
                        {
                            qDebug() <<"downloadProgressAppId: " <<m_downloadProgressAppId<<" started";
                            m_downloadProgressAppState = PACKAGE_STATE_STARTED;
                        }

                        if( bStopped )
                        {
                            /*Not updating the state to PACKAGE_STATE_DESTROYED as this message could be for
                             package being hidden and running in the background.*/
                            qDebug() <<"downloadProgressAppId: " <<m_downloadProgressAppId<<" stopped";
                        }
                    }
                }
            }
        }


        if(sdlm_started && msg_processed == false)
        {
            const char *dbusMsg = NULL;
            ssize_t dbusMsgLen = 0;

            if (mqsdlm_dbusrx < 0)
            {
                qDebug() << "SDLM_Service::receive, unable to write to DBUS message queue as it doesn't exist";
                return;
            }

            if (!dbusMqueueSerialize(senderName,string1,string2,&dbusMsg,&dbusMsgLen))
            {
                qCritical() << "SDLM_Service::receive, unable to serialize Dbus message";
            }
            else
            {
                qDebug() << Q_FUNC_INFO << "Received DBus Message" << "dbusMsg:" << dbusMsg << "dbusMsgLen:" << 
                        dbusMsgLen;
                SDLM_Queue_DbusReceiveMessage(mqsdlm_dbusrx,dbusMsg,dbusMsgLen,1);
            }

            SAFE_FREE((void*)dbusMsg);
        }
        else
        {
            qDebug() << "ignoring message as msg_processed: "<< msg_processed << " sdlm_started: "<<sdlm_started;
        }
    }
}

void SDLM_Service::receive(const QString& type, const QString& senderName, const QByteArray& binaryPayload)
{
    Q_UNUSED(type);
    Q_UNUSED(senderName);
    Q_UNUSED(binaryPayload);
}

void SDLM_Service::createMHCClient()
{
    qDebug() << Q_FUNC_INFO << "calling createClient of MHC SDLM Client";
    m_clientHandle = m_ibmscInterface->createClient("sdlm_service");
}

void SDLM_Service::sdlmServiceGetPlatformVer()
{
    QString ver = m_ibmscInterface->getPlatformVersion(m_clientHandle);
    m_PtrParsePlarformVersion = new PlatformVersionParser(ver);
}
/* This method is invoked after version check response, download request response and on timeouts.
   Below are the possible sequence of receiving vscvt msgs,
   1. C->C->C
   2. C->C->NC
   3. C->C->NC->UN
   4. C->UN
   5. C
   6. NC->NC->NC

   Note:
   C -  Critical vscvt msg
   NC - Non-Critical vscvt msg
   UN - UnInstall vscvt msg

   This functions checks if current vscvt msg is not critical, then destroy
   the m_downloadProgressAppId

*/
void SDLM_Service::destroyDownloadProgressApp()
{
    const char *downloadType = NULL;
    int cvt_queue_size = 0;
    bool isCurrentCvtCritical = false;

    do
    {
        if ( m_downloadProgressAppState != PACKAGE_STATE_STARTED )
        {
            break;
        }

        sdlm_get_downloadType(&downloadType);

        if ( downloadType != NULL )
        {
            if ( (0 == strcmp(downloadType, SDLM_MSG_CRITICAL_PACKAGE)) )
            {
                isCurrentCvtCritical = true;
            }
            free((void *)downloadType);
        }

        cvt_queue_size = cvtsList.size();

        if ( isCurrentCvtCritical == true && cvt_queue_size > 0 )
        {
            /* There could be still more critical vscvt messages
             to be processed */
            qDebug() << "skip destroying " << m_downloadProgressAppId <<" due to more vscvt msg in queue with size "<< cvt_queue_size;
            break;
        }

        m_downloadProgressAppState = PACKAGE_STATE_DESTROYED;
        qDebug() << " destroying " << m_downloadProgressAppId <<" with vscvt msg queue size"<< cvt_queue_size;

        QDBusInterface interface("com.cisco.cmaf.appproxymanager", "/appproxymanager", "com.cisco.cmaf.appproxymanager");
        interface.asyncCall("destroy", m_downloadProgressAppId);

    }while(0);

}

void SDLM_Service::deleteDownload()
{
    const char *sourceType = NULL;
    const char *pkgUrlStr = NULL;

    do
    {
        sdlm_get_sourceType(&sourceType);
        if ( sourceType == NULL )
        {
            qDebug() << "deleteDownload failed to get source type ";
            break;
        }
        sdlm_get_local_packageURL( &pkgUrlStr );
        if ( pkgUrlStr == NULL )
        {
            qDebug() << "deleteDownload failed to get package url ";
            break;
        }

        qDebug() <<Q_FUNC_INFO << "requested for clean file: " << pkgUrlStr;

        if ( (0 == strcmp(sourceType, SDLM_MSG_SOURCE_TYPE_MHC))
             || (0 == strcmp(sourceType, SDLM_MSG_SOURCE_TYPE_HDD))
             || (0 == strcmp(sourceType, SDLM_MSG_SOURCE_TYPE_FLASH)))
        {
            m_ibmscInterface->deleteDownload(m_clientHandle,QString::fromUtf8(sourceType),
                QString::fromUtf8(pkgUrlStr), false);
        }
        else if ((0 == strcmp(sourceType, SDLM_MSG_SOURCE_TYPE_HTTP)))
        {
            QMetaObject::invokeMethod(m_downloadMgr, "removeFile",
                Q_ARG(QString, QString::fromUtf8(pkgUrlStr)));

        }
        else
        {
            qDebug() <<Q_FUNC_INFO << "Ignore unknown sourceType: " << sourceType;
        }

    }while ( 0 );


    SAFE_FREE((void *)sourceType);
    SAFE_FREE((void *)pkgUrlStr);
}

void SDLM_Service::deleteInstallerFromHdd()
{
    const char *pkgUrlStr = NULL;

    do
    {
        sdlm_get_local_packageURL( &pkgUrlStr );
        if ( pkgUrlStr == NULL )
        {
            qDebug() << "deleteDownload failed to get package url ";
            break;
        }

        qDebug() <<Q_FUNC_INFO << "requested deletInstaller for : " << pkgUrlStr;

        m_ibHDDInterface->deleteInstaller(m_clientHandle, QString::fromUtf8(pkgUrlStr));
    } while ( false );

    SAFE_FREE((void *)pkgUrlStr);
}


void SDLM_Service::updateFailedCVTsMessageProcessedList()
{
    const char *packageId;
    int vscvtState;
    sdlm_get_packageId(&packageId);
    if ( packageId && (!cvtsList.empty()) )
    {
        const char *sourceType = NULL;
        sdlm_get_sourceType(&sourceType);
        if ( sourceType )
        {
            qDebug()<<Q_FUNC_INFO<<"packageId: "<<packageId;
            cvtMsgFailureStruct cvtMsgStructData = m_cvtsMsgProcessFailedList.value(packageId);
            qDebug()<<"cvt msg: "<<cvtMsgStructData.cvtMsg;
            if ( cvtMsgStructData.cvtMsg.isEmpty() )
            {
                qDebug()<<"Add new package in download failed list";
                cvtMsgStructData.cvtMsg = cvtsList.front();
            }
            cvtMsgStructData.attemptsCount++;
            cvtMsgStructData.whichSdlmSuperstate = sdlmSuperstate;
            cvtMsgStructData.whichSdlmSubstate = sdlmSubstate;
            cvtMsgStructData.protocolType = QString::fromUtf8(sourceType);

            sdlm_get_vscvtState(&vscvtState);
            qDebug()<<"sdlm_get_vscvtState returns: "<< vscvtState;
            cvtMsgStructData.downloadStatus = convertStateToString(static_cast<SDLM_SERVICE_STATE>(vscvtState));
            qDebug()<<"downloadStatus : "<< cvtMsgStructData.downloadStatus;

            m_cvtsMsgProcessFailedList.insert((QString)packageId, cvtMsgStructData);
            SAFE_FREE((void *)sourceType);
            SAFE_FREE((void *)packageId);
        }
    }
    else
    {
        SAFE_FREE((void *)packageId);
        qDebug()<<"pacakge id null";
    }
}

/*
 * Function name: notifySDLMStatus
 * Description  : Notify SDLM Status(state and error) with/without download progress
 *                percentage via DBus signal
 * percentage   : Download progress percentage
 *                no download progress percentage, pass -1
 *                valid percentage, positive number
 * Return       : void
 * Example strJson:
 * For "SDLM_SERVICE_DOWNLOAD_STARTS" status, downloadPercent is filled,
 * since it has valid percentage
 * {
 *      "downloadPercent":"50",
 *      "status":"SDLM_SERVICE_DOWNLOAD_STARTS"
 * }
 * For other status, downloadPercent is not inserted into json,
 * since percentage is -1
 * {
 *      "status":"SDLM_SERVICE_DOWNLOAD_SUCCESS"
 * }
 */
void SDLM_Service::notifySDLMStatus(int percentage)
{
    qDebug()<<Q_FUNC_INFO;
    vscvt_t *submitted_cvt = NULL;
    submitted_cvt = get_newcvt_store_ptr();
    if ( submitted_cvt )
    {
        QJsonObject statusObj;
        if( percentage >= 0 )
        {
            statusObj.insert("downloadPercent",QString::number(percentage));
        }
        statusObj.insert("status",convertStateToStatusString(static_cast<SDLM_SERVICE_STATE>(submitted_cvt->vscvtState)));
        QJsonDocument statusDoc(statusObj);
        QString strJson(statusDoc.toJson(QJsonDocument::Compact));
        emit notifySdlmProgressState((QString)submitted_cvt->pkgId, strJson);
    }
}
void SDLM_Service::updateDiagnosisData()
{
    qDebug()<<Q_FUNC_INFO;
    vscvt_t *submitted_cvt = NULL;
    submitted_cvt = get_newcvt_store_ptr();
    SDLMDiagnostics diagnosticsData;
    if (submitted_cvt) {
        diagnosticsData.setPackageId((QString)submitted_cvt->pkgId);
        diagnosticsData.setTimeTakenForProcess(m_elapsedTimer.elapsed());
        diagnosticsData.setProcessedDate(QDateTime::currentDateTime().toString());
        if (0 == strcmp(submitted_cvt->pkgAction, SDLM_MSG_WHAT_INSTALL)){
            if(submitted_cvt->isPkgUpgrade){
                diagnosticsData.setCvtActionType(CVTMSG_ACTION_UPGRADE);
            } else {
                diagnosticsData.setCvtActionType(CVTMSG_ACTION_INSTALL);
            }
        }else if (0 == strcmp(submitted_cvt->pkgAction, SDLM_MSG_WHAT_UNINSTALL)){
            diagnosticsData.setCvtActionType(CVTMSG_ACTION_UNINSTALL);
        }
        diagnosticsData.setSdlmSuperstate(sdlmSuperstate);
        diagnosticsData.setSdlmSubstate(sdlmSubstate);
        diagnosticsData.setProtocolType(submitted_cvt->sourceType);
        diagnosticsData.setPackageVersion((QString)submitted_cvt->pkgVer);
        diagnosticsData.setRemarks(convertStateToString(static_cast<SDLM_SERVICE_STATE>(submitted_cvt->vscvtState)));
        diagnosticsData.setCvtMsgProcessStatus(convertSDLMStateToStatusString(static_cast<SDLM_SERVICE_STATE>(submitted_cvt->vscvtState)));

        m_cvtsMsgProcessDiagnostics.insert(diagnosticsData.getPackageId(), diagnosticsData);
        qDebug()<<Q_FUNC_INFO <<" processed cvt msg count: " <<m_cvtsMsgProcessDiagnostics.count();
        qDebug()<<Q_FUNC_INFO << "vscvt state: "<<submitted_cvt->vscvtState;
    }
    else {
        qDebug()<<Q_FUNC_INFO<<" cvt store pointer NULL";
    }
}

void SDLM_Service::removeCVTMessageFromFailedList()
{
    const char *packageId;
    sdlm_get_packageId(&packageId);
    if (packageId)
    {
        qDebug()<<Q_FUNC_INFO<<"packageId: "<<packageId;
        cvtMsgFailureStruct failureCvtsData = m_cvtsMsgProcessFailedList.value(packageId);
        if(!failureCvtsData.cvtMsg.isEmpty())
        {
            qDebug()<<"removed the cvts messages: "<<failureCvtsData.cvtMsg <<" from failed list";
            m_cvtsMsgProcessFailedList.remove(packageId);
        }
        free((void *)packageId);
    }
    else
    {
        qDebug()<<"pacakge id null";
    }
}

void SDLM_Service::slotNetworkStatusChanged(bool isActive)
{
    isNetworkActive = isActive;
    qDebug()<< Q_FUNC_INFO << "device online status: "<<isActive;
    if(isActive)
    {
        if(cvtsList.empty())
        {
            //check for any cvt messages processing failed for protocol HTTP
            QStringList failedCVTMsgList = getCVTMsgFailedListByProtocol(SDLM_MSG_SOURCE_TYPE_HTTP, true);
            if(failedCVTMsgList.isEmpty())
            {
                qDebug() << "No IP related CVT messages failed [or] max attempts processing messages reached";
            } else {
                processCVTFailedMessages(failedCVTMsgList);
            }
        } else {
            qDebug() << "some of cvt messages under processing";
        }
    }
}

void SDLM_Service::handleIPDownloadPercentageNotifySlot(int percentage)
{
    // reset the waiting timer because download in progress
    if(m_timer->isActive())
    {
        qDebug()<<Q_FUNC_INFO<<" Resetting waiting timer due to download in progress";
        start_response_msg_wait_timer(WAIT_APP_DOWNLOAD_COMPLETE_MS, MAX_TRIES_ATTEMPT_APP_DOWNLOAD, true);
        m_swdlMgr->handleIPDownloadPercentage(percentage);
        notifySDLMStatus(percentage);
    }
}

void SDLM_Service::handlePackageSignatureVerificationStatus(const QString &packageId, int status)
{
    const char *pkgSourceType = NULL;
    sdlm_stat_t sdlm_status = SDLM_FAIL;

    qDebug()<<Q_FUNC_INFO<<"packageId: "<<packageId<<" status: "<<status;
    int sig_verfication_status = SDLM_SERVICE_SIGNING_VERIFICATION_FAILED;
    bool signverify_status = false;

    switch (status) {
        case SDLM_API_SIGNATURE_VERIFY_SUCCESS:
            sig_verfication_status = SDLM_SERVICE_SIGNING_VERIFICATION_SUCCESS;
            signverify_status = true;
            break;
        case SDLM_API_PARSE_CRX_FAILED:
            sig_verfication_status = SDLM_SERVICE_SIGNING_VERIFICATION_CRX_PARSING_FAILED;
            break;
        case SDLM_API_SIGNATURE_VERIFY_UNKOWN:
            sig_verfication_status = SDLM_SERVICE_SIGNING_VERIFICATION_UNKNOWN;
            break;
        case SDLM_API_SIGNATURE_VERIFY_FAILED:
            sig_verfication_status = SDLM_SERVICE_SIGNING_VERIFICATION_FAILED;
            break;
        default:
            break;
    }
    if (signverify_status)
    {
        sdlm_send_internal_event_async(EVENT_TYPE_PKG_SIGNATURE_VERIFICATION_COMPLETED);
    }
    else
    {
        sdlm_send_internal_event_async(EVENT_TYPE_PKG_SIGNATURE_VERIFICATION_FAILED);
    }

    /* On SDLM_API_PARSE_CRX_FAILED & SDLM_API_SIGNATURE_VERIFY_UNKOWN  */
    /* vsCVT processing will time-out & delete the download             */
    sdlm_set_vscvtState(sig_verfication_status);
    notifySDLMStatus(SDLM_DOWNLOAD_PERCENTAGE_NOT_APPLICABLE);
    sdlm_status = sdlm_get_sourceType(&pkgSourceType);

    /* If signature verification failed for packages backed up in HDD delete it */
    /* This can only happen if the installer is tampered */
    if ((SDLM_SERVICE_SIGNING_VERIFICATION_SUCCESS != sig_verfication_status)
        && (NULL != pkgSourceType)
        && !strcmp (pkgSourceType, SDLM_MSG_SOURCE_TYPE_HDD))
    {
        deleteInstallerFromHdd();
    }
    SAFE_FREE((void *)pkgSourceType);
}

QStringList SDLM_Service::getCVTMsgFailedListByProtocol(const QString &protocolType, bool checkMaxAttempts)
{
    QStringList cvtMsgs;
    foreach(QString packageIdStr, m_cvtsMsgProcessFailedList.keys()){
        cvtMsgFailureStruct cvtMsgStructData = m_cvtsMsgProcessFailedList.value(packageIdStr);
        if (cvtMsgStructData.protocolType == protocolType)
        {
            if(true == checkMaxAttempts && cvtMsgStructData.attemptsCount < MAX_TRIES_ATTEMPT_APP_DOWNLOAD)
            {
                // push only elements which are less than the Max attempts count
                cvtMsgs.push_back(cvtMsgStructData.cvtMsg);
            } else {
                // push all failed cvt elements
                cvtMsgs.push_back(cvtMsgStructData.cvtMsg);
            }
        }
    }
    return cvtMsgs;
}

QStringList SDLM_Service::getSDLMServiceDiagnostics() {
    qDebug() << Q_FUNC_INFO;
    QStringList diagnosticsData;
    diagnosticsData = m_diagnosticsData.getSDLMDiagnosticsData(m_cvtsMsgProcessDiagnostics);
    return diagnosticsData;
}

void SDLM_Service::processCVTFailedMessages(QStringList &cvtMsgList)
{
    foreach(QString cvtMessage, cvtMsgList) {
        cvtsList.push(cvtMessage.toUtf8().constData());
    }
    if (!cvtsList.empty())
    {
        QString string1 = cvtsList.front();
        QString string2 = "";
        const char *dbusMsg = NULL;
        ssize_t dbusMsgLen = 0;
        QString senderName = "SDLM_CoreInternal";
        if ( !dbusMqueueSerialize( senderName,string1,string2,&dbusMsg,&dbusMsgLen ) )
        {
            qDebug() << "SDLM_Service::receive, unable to serialize message from 'SDLM_CoreInternal'";
            return;
        }
        SDLM_Queue_DbusSendMessage( mqsdlm_dbusrx, dbusMsg, dbusMsgLen, 1 );
        SAFE_FREE ((void*)dbusMsg);
    }
}

void SDLM_Service::launchDownloadProgressApp()
{
    const char *downloadType  = NULL;
    bool isCurrentCvtCritical = false;
    bool isPackageUpgrade     = false;

    do
    {
        sdlm_get_downloadType(&downloadType);

        if ( downloadType != NULL )
        {
            if ( (0 == strcmp(downloadType, SDLM_MSG_CRITICAL_PACKAGE)) )
            {
                isCurrentCvtCritical = true;
            }
            free((void *)downloadType);
        }

        if ( isCurrentCvtCritical == false )
        {
            qDebug() << "skip launching " << m_downloadProgressAppId <<" due to vscvt msg not critical";
            break;
        }

        sdlm_get_packageUpgrade(&isPackageUpgrade);

        if ( isPackageUpgrade == true )
        {
            qDebug() << "skip launching " << m_downloadProgressAppId <<" as package is in upgrade state";
            break;
        }

        if ( m_downloadProgressAppState == PACKAGE_STATE_STARTING )
        {
            qDebug() << "skip launching " << m_downloadProgressAppId <<" as start in progress, AppState: "<< m_downloadProgressAppState;
            break;
        }

        if ( m_downloadProgressAppState == PACKAGE_STATE_STARTED )
        {
            qDebug() << "skip launching " << m_downloadProgressAppId <<" as already started, AppState: "<< m_downloadProgressAppState;
            break;
        }
        /*when m_downloadProgressAppState is PACKAGE_STATE_NONE or PACKAGE_STATE_DESTROYED,
          m_downloadProgressAppId is started */
        qDebug() << " launching " << m_downloadProgressAppId;
        m_downloadProgressAppState = PACKAGE_STATE_STARTING;

        QDBusInterface interface("com.cisco.cmaf.appproxymanager", "/appproxymanager", "com.cisco.cmaf.appproxymanager");
        interface.asyncCall("start", m_downloadProgressAppId);

    }while(0);

}


#ifdef IB_TWO_WAY_DOWNLOAD

void SDLM_Service::buildSendXMPPRegistration(void)
{
    QString serviceId = getServiceInfo().getId();
    QByteArray sba = serviceId.toLocal8Bit();
    char *sId = sba.data();
    const char *arr[] = {"event", "BootSequenceComplete"};
    size_t len = 2;

    if(sId == NULL)
    {
        qDebug() << "sId == NULL..." ;
    }
    else
    {
        qDebug() << "**" << sId << "***" << serviceId << "****";
    }

    if(regMsg == NULL)
    {
        xmmc_dbus_messaging_regCreate(&regMsg,(const char*)sId,arr,len);
    }

    if(!regMsg)
    {
        qDebug() << Q_FUNC_INFO << "Unable to create registration message";
        return ;
    }

    QString sendMsg = regMsg;
    qDebug() << Q_FUNC_INFO << "Sending registration message" << "regMsg";
    getServiceClient()->broadcast("typeBroadcast", sendMsg, "");

}


bool SDLM_Service::checkRegisterAck(const QString& senderName, const QString& string1, const QString& string2)
{

    xmmc_status_t status = XMMC_SUCCESS;
    bool ret_status = false;
    qDebug() << "SDLMService::checkRegisterAck()";

    //--Convert QString string1 to char*
    QByteArray ba = string1.toLocal8Bit();
    char * msg = ba.data();

    if (msg)
    {
        json_object * jobj = NULL;
        XMMC_Messages_t msgType;
        XMMC_RegAckMsg regAckMsg;
        do
        {
            status = xmmc_dbus_messaging_init(msg,&jobj);
            if (status != XMMC_SUCCESS)
            {
                qDebug() << Q_FUNC_INFO << "Unable to initialize json object from json string " <<status << "msg" <<
                          msg);
                break;
            }

            //--Ok, if here, we are dealing with a json object, lets look for the "type" field
            status = xmmc_dbus_messaging_type(jobj,&msgType);
            if (status != XMMC_SUCCESS)
            {
                qDebug() << Q_FUNC_INFO << "Unable to determine XMMC Msg type from json object" <<  status;
                break;
            }

            if (msgType != XMMC_REGISTRATION_ACK_MSG)
            {
                qDebug() << "Not XMMC_REGISTRATION_ACK_MSG";
                break;
            }

            status = xmmc_dbus_messaging_regAckProcess(jobj,&regAckMsg);

            if (status != XMMC_SUCCESS)
            {
                qDebug() << Q_FUNC_INFO << "Unable to parse registration ack message " << status;
                break;
            }

            qDebug() << Q_FUNC_INFO << "SDLM Service received a registration ack message" << regAckMsg.status <<
                     "serviceID" << regAckMsg.service_id << "connectionStatus" << regAckMsg.connection;

            // Side note: Check made for ack message only and not regAckMsg.status
            // since regAckMsg.status can return a '1' if already registered,
            // which really isn't a failure.
            ret_status = true;

            xmpp_service_id = regAckMsg.service_id;
            sdlm_xmpp_connected = (regAckMsg.connection == XMMC_ConnectionStatus_Connected ? true : false);
            delete regMsg;
            regMsg = NULL;
            // wait for xmmp connection, if no connection after 1minute : stop software-update-app
            if (!sdlm_xmpp_connected)
            {
                m_connectedTimer->start(60000);
            }

            QString connectionStatus = (regAckMsg.connection == XMMC_ConnectionStatus_Connected) ? "XMMC_ConnectionStatus_Connected" :\
                    (regAckMsg.connection == XMMC_ConnectionStatus_Disconnected) ? "XMMC_ConnectionStatus_Disconnected":\
                            (regAckMsg.connection == XMMC_ConnectionStatus_Attempting) ? "XMMC_ConnectionStatus_Attempting":\
                                    "XMMC_ConnectionStatus_Unknown";

            qDebug() << "SDLMService::checkRegisterAck, ack found";
            qDebug() << "Connection Status:" << connectionStatus << "stat:" << regAckMsg.connection;


        }while(0);

    }


    return(ret_status);
}
#endif /* IB_TWO_WAY_DOWNLOAD */

void SDLM_Service::toto()
{
    QString count = QString::number(msg_try_count);

    if(sdlm_started == false)
    {
        if (register_ack == true)
        {
            qDebug() << "SDLMService timeout but got register ack";

            //Re-use timer for pkg app messaging          disconnect(m_timer, SIGNAL(timeout()), this, SLOT(toto()));
           // m_timer->stop();

        }
        else
        {
            //Try again
            qDebug() << "SDLMService got register retry";
            //m_timer->start(5000);
            //buildSendXMPPRegistration();
        }
    }
    else  // Timeout being applied to app download/fw download.
    {
        process_msg_response_wait_timeout();

    }

}
void SDLM_Service::handleRetryvsCVTTimeout()
{
    if(sdlmSubstate == SUBSTATE_NONE)
    {
        qDebug()<<Q_FUNC_INFO<<"Re-initiating cvts message processing";
        QStringList cvtMsgFailedList = getCVTMsgFailedListByProtocol(SDLM_MSG_SOURCE_TYPE_MHC, true);
        if (isNetworkActive)
        {
            QStringList cvtMsgFailedIPList = getCVTMsgFailedListByProtocol(SDLM_MSG_SOURCE_TYPE_HTTP, true);
            cvtMsgFailedList.append(cvtMsgFailedIPList);
        } else {
            qDebug() << "Device not in online, so not processing IP related failed cvt messages";
        }
        if (!cvtMsgFailedList.isEmpty())
        {
            processCVTFailedMessages(cvtMsgFailedList);
        } else {
            qDebug() << "No Failed CVT messages or Max attempts retry reached ";
        }
    } else {
        qDebug()<<Q_FUNC_INFO<<"cvt msg under process";
    }
}

void SDLM_Service::handleGetConfigPackageDetails()
{
    qDebug()<<"supported config packages: "<<m_supportedPackages;
    QJsonObject installMsgJson;
    installMsgJson.insert("Source", SDLM_MSG_SOURCE_TYPE_BOOTSTRAP);
    installMsgJson.insert("ObjectContent", SDLM_BOOTSTRAP_REQUEST);
    installMsgJson.insert("Name", "");
    installMsgJson.insert("Version", "");
    installMsgJson.insert("Identifier", "");
    installMsgJson.insert("FileURI", "");
    installMsgJson.insert("PlatformVersion", "@@@@@@@@");
    installMsgJson.insert("PackageAction", "");
    installMsgJson.insert("DownloadAction", "non-critical");

    QJsonDocument doc(installMsgJson);
    QString requestMsg = doc.toJson(QJsonDocument::Compact);
    notifyVsCVTSlot(requestMsg);
}

void SDLM_Service::startSWDLMngr()
{
    m_swdlMgr = new SWDL_Manager(this);
    connect(m_swdlMgr, SIGNAL (processVSCvtMsg(QString)), this, SLOT (processCVTMsg(QString)));
    connect(m_swdlMgr, SIGNAL (notifySWDLUrl(QString)), this, SLOT (notifyNewSWURLMain(QString)));
    connect(m_swdlMgr, SIGNAL (notifyOTAUpdateStatus(SDLMServiceEnums::SDLM_API_OTA_UPDATED_STATUS)), this, SLOT (handleOTAUpdateStatus(SDLMServiceEnums::SDLM_API_OTA_UPDATED_STATUS)));
    connect(m_swdlMgr, SIGNAL (getConfigPackageDetails()), this, SLOT (handleGetConfigPackageDetails()));
    connect(m_swdlMgr, SIGNAL (notifyUpdateDBData(QString, QString)), this, SLOT (handleUpdateDBData(QString, QString)));
    m_swdlMgr->init(m_dbExtPackages, waitTimeToStartCMAFExtPackages, retryTimeForSWDLMgr);
}

#ifdef IB_TWO_WAY_DOWNLOAD

void SDLM_Service::connectTimeout()
{
    // wait for xmmp connection, if no connection after 1minute : stop software-update-app
    qDebug() << "SDLMService::connectTimeout()";

    if(sdlm_xmpp_connected == false)
    {
        qDebug() << Q_FUNC_INFO << "XMMC_ConnectionStatus_Connected still false after 1 minute => stop software-update-app";
        sdlm_notify_firmware_download_status(SDLM_DOWNLOAD_FAILED_STATUS);
    }
}
#endif /* IB_TWO_WAY_DOWNLOAD */
void SDLM_Service::notifyHDDFormatStartedSlot(const QString &cvtMsg)
{
    int retStatus;

    if ( !cvtMsg.isEmpty() )
    {
        qDebug() << "SDLMService::notifyHDDFormatStartedSlot() cvtMsg = " << cvtMsg;

        if ( !cvtsList.empty() )
        {
            while( !cvtsList.empty() )
            {
                qDebug() << "SDLMService::notifyHDDFormatStartedSlot() clearing cvtlist ";
                cvtsList.pop();
            }
            msg_try_count = max_msg_tries;
            process_msg_response_wait_timeout();
        }

        if( !m_cvtsMsgProcessFailedList.isEmpty() )
        {
            retStatus = QMetaObject::invokeMethod(m_retryTimer, "stop");
            qDebug() << "notifyHDDFormatStartedSlot, stop timer retStatus: "<<retStatus;
            m_cvtsMsgProcessFailedList.clear();
        }

        /* process the hdd format vscvt message */
        notifyVsCVTSlot(cvtMsg);
    }

}

/**
 * @brief sldm_service_process_hdd_format_state, handles all incoming messages while in STATE_HDD_FORMAT_REQUEST
 */
void SDLM_Service::sldm_service_process_hdd_format_state(eSDLM_Service_Superstate *pSdlmSuperstate, eSDLM_Service_DownloadSubstates *pSdlmSubstate, char * msg, size_t len)
{
    char *sendMsg = NULL;
    sdlm_stat_t status = SDLM_OK;
    size_t lenSendMsg;

    Q_UNUSED(len);

    switch(*pSdlmSubstate)
    {
        case SUBSTATE_NONE:
        {
            *pSdlmSubstate = SUBSTATE_WAITING_APP_LIST;
            build_dbus_SendMessage(SDLM_GET_PACKAGE_LIST_STATUS, &sendMsg, &lenSendMsg);
            start_response_msg_wait_timer(WAIT_GET_LIST_RESPONSE_MS, MAX_TRIES_GET_LIST, true);
            qDebug() << "SDLMService::hdd_format_state sending list query" << sendMsg;
            SDLM_Queue_DbusSendMessage(mqsdlm_dbustx, sendMsg, lenSendMsg, 1);
        }
        break;

        case SUBSTATE_WAITING_APP_LIST:
        {
            qDebug() << "package list response msg = "<< msg;
            status = sdlm_service_check_hdd_state_list_response(msg);
            if( status == SDLM_OK )
            {
                if ( !listResponseQueue.empty() )
                {
                    m_hddPackages.clear();
                    m_nonHddUIPackages.clear();
                    m_destroyPkgsList.clear();
                    sdlm_service_hdd_state_send_get_info_query(pSdlmSubstate);
                }
                else
                {
                    sldm_service_exit_hdd_format_state(pSdlmSuperstate, pSdlmSubstate);
                }
            }
        }
        break;

        case SUBSTATE_WAITING_APP_GET_INFO:
        {
            eSDLM_PackageDestroyManager destroy_manager = PACKAGE_DESTROY_MANAGER_NONE;
            qDebug() << "package getInfo response msg = "<< msg;
            status = sdlm_service_check_hdd_state_get_info_response(msg);

            if ( status ==  SDLM_OK )
            {
                if ( !listResponseQueue.empty() )
                {
                    sdlm_service_hdd_state_send_get_info_query(pSdlmSubstate);
                }
                else
                {
                    evaluateDestroyPkgsList();
                    if (m_destroyPkgsList.count() == 0)
                    {
                        sldm_service_exit_hdd_format_state(pSdlmSuperstate, pSdlmSubstate);
                    } else {
                        sdlm_service_hdd_state_send_destroy(pSdlmSubstate);
                    }
                }
            }
        }
        break;
        case SUBSTATE_WAITING_APP_DESTROY_COMPLETE:
        {
            qDebug() << "package destroy response msg = "<< msg;
            status = sdlm_service_check_hdd_state_destroy_response(msg);
            if ( status ==  SDLM_OK )
            {
                //any packages left in the m_destroyPkgsList, send destroy query
                if( !m_destroyPkgsList.isEmpty() )
                {
                    sdlm_service_hdd_state_send_destroy(pSdlmSubstate);
                }
                else
                {
                    sldm_service_exit_hdd_format_state(pSdlmSuperstate, pSdlmSubstate);
                }
            }
        }
        break;

        default:
        break;
    }

}

void SDLM_Service::sldm_service_process_supported_packages_get_info(eSDLM_Service_Superstate *pSdlmSuperstate, eSDLM_Service_DownloadSubstates *pSdlmSubstate, char * msg, size_t len)
{
    char *sendMsg = NULL;
    sdlm_stat_t status = SDLM_OK;
    size_t lenSendMsg;

    Q_UNUSED(len);
    qDebug()<<Q_FUNC_INFO;
    switch(*pSdlmSubstate)
    {
        case SUBSTATE_NONE:
        {
            if ( !m_supportedPackages.isEmpty() )
            {
                sdlm_service_supported_pkg_send_get_info_query(pSdlmSubstate);

            } else {
                *pSdlmSuperstate = STATE_WAIT_FOR_VSCVT;
                *pSdlmSubstate = SUBSTATE_NONE;
                process_next_cvt_from_queue();
            }
        }
        break;

        case SUBSTATE_WAITING_APP_GET_INFO:
        {
            qDebug() << "package getInfo response msg = "<< msg;
            QJsonDocument jsonDoc = QJsonDocument::fromJson( msg );
            if ( !jsonDoc.isObject() )
            {
                qDebug() << "sldm_service_process_supported_packages_get_info fail: fromJson to jsonDoc failed";
                break;
            }
            QJsonObject jsonObj = jsonDoc.object();
            QVariantMap parsedJson = jsonObj.toVariantMap();
            if(parsedJson.contains(PACKAGE_VERSION)) {
                qDebug()<<"m_packageId name: "<<m_packageId;
                QString pkgVersion = parsedJson.value(PACKAGE_VERSION).toString();
                qDebug()<<"package version: "<<pkgVersion;
                m_cmafExtPackagesData.insert(m_packageId, pkgVersion);
            } else if(parsedJson.contains(ERROR)) {
                qDebug()<<"error package Info: ";
                m_cmafExtPackagesData.insert(m_packageId, "");
            }

            if ( !m_supportedPackages.isEmpty() )
            {
                sdlm_service_supported_pkg_send_get_info_query(pSdlmSubstate);

            } else {
                QMetaObject::invokeMethod(m_swdlMgr, "checkPackagesDetails", Q_ARG(StringMap, m_cmafExtPackagesData));
                *pSdlmSuperstate = STATE_WAIT_FOR_VSCVT;
                *pSdlmSubstate = SUBSTATE_NONE;
                process_next_cvt_from_queue();
            }
        }
        break;

        default:
        break;
    }
}

/**
 * @brief sldm_service_exit_hdd_format_state, used to move from STATE_HDD_FORMAT_REQUEST to
 * STATE_WAIT_FOR_VSCVT state.
 * Notifies middleware process that all HDD packages are stopped now and it can go ahead with HDD format.
 */
void SDLM_Service::sldm_service_exit_hdd_format_state(eSDLM_Service_Superstate *pSdlmSuperstate, eSDLM_Service_DownloadSubstates *pSdlmSubstate)
{
    qDebug() <<"exit_hdd_format: no more packages to be processed, going to acknowledgeDiskSuspend true";
    stop_response_msg_wait_timer();
    sdlm_release_vsCVT();
    *pSdlmSuperstate = STATE_WAIT_FOR_VSCVT;
    *pSdlmSubstate   = SUBSTATE_NONE;
    m_packageId = "";
    m_hddPackages.clear();
    m_nonHddUIPackages.clear();
    m_destroyPkgsList.clear();

    // all packages are processed, notify middleware now
    if ( m_ibHDDInterface )
    {
        m_ibHDDInterface->acknowledgeDiskSuspend(true);
    }
    process_next_cvt_from_queue();
    qDebug() <<" exit_hdd_format: size of listResponseQueue: " <<listResponseQueue.size();
}

/**
 * @brief sdlm_service_hdd_state_send_get_info_query,
 * It takes the next packageId from listResponseQueue and sends a getInfo query to cmaf.
 * Updates sdlm substate to SUBSTATE_WAITING_APP_GET_INFO
 */
void SDLM_Service::sdlm_service_hdd_state_send_get_info_query(eSDLM_Service_DownloadSubstates *pSdlmSubstate)
{
    char *sendMsg = NULL;
    size_t lenSendMsg;

    stop_response_msg_wait_timer();
    *pSdlmSubstate = SUBSTATE_WAITING_APP_GET_INFO;
    m_packageId = listResponseQueue.front();
    sdlm_set_packageId(m_packageId.toUtf8().constData());
    listResponseQueue.pop();

    build_dbus_SendMessage(SDLM_GET_PACKAGE_INFO_STATUS, &sendMsg, &lenSendMsg);
    start_response_msg_wait_timer(WAIT_GET_INFO_RESPONSE_MS, MAX_TRIES_GET_INFO, true);
    qDebug() << "SDLMService::hdd_format_state sending getInfo query" << sendMsg;
    SDLM_Queue_DbusSendMessage(mqsdlm_dbustx, sendMsg, lenSendMsg, 1);
}


void SDLM_Service::sdlm_service_supported_pkg_send_get_info_query(eSDLM_Service_DownloadSubstates *pSdlmSubstate)
{
    char *sendMsg = NULL;
    size_t lenSendMsg;

    stop_response_msg_wait_timer();
    *pSdlmSubstate = SUBSTATE_WAITING_APP_GET_INFO;
    m_packageId = m_supportedPackages.front();
    sdlm_set_packageId(m_packageId.toUtf8().constData());
    m_supportedPackages.pop_front();

    build_dbus_SendMessage(SDLM_GET_PACKAGE_INFO_STATUS, &sendMsg, &lenSendMsg);
    start_response_msg_wait_timer(WAIT_GET_INFO_RESPONSE_MS, MAX_TRIES_GET_INFO, true);
    qDebug() << "SDLMService::hdd_format_state sending getInfo query" << sendMsg;
    SDLM_Queue_DbusSendMessage(mqsdlm_dbustx, sendMsg, lenSendMsg, 1);
}

/**
 * @brief sdlm_service_hdd_state_send_destroy,
 * sends a destroy request to cmaf to stop a package running from HDD.
 * Updates sdlm substate to SUBSTATE_WAITING_APP_DESTROY_COMPLETE
 */
void SDLM_Service::sdlm_service_hdd_state_send_destroy(eSDLM_Service_DownloadSubstates *pSdlmSubstate)
{
    do {
        char *sendMsg = NULL;
        size_t lenSendMsg;

        if(m_destroyPkgsList.count() > 0) {
            m_packageId = m_destroyPkgsList.first();
            m_destroyPkgsList.pop_front();
        } else {
            sldm_service_exit_hdd_format_state(&sdlmSuperstate, &sdlmSubstate);
            break;
        }

        destoryPkgStruct destroyPkg;
        if(m_hddPackages.contains(m_packageId)) {
            destroyPkg = m_hddPackages.value(m_packageId);
        } else if(m_nonHddUIPackages.contains(m_packageId)) {
            destroyPkg = m_nonHddUIPackages.value(m_packageId);
        } else {
            qDebug()<<"package not found in hddPckages or nonHddUIPackages, exit the hdd format state";
            sldm_service_exit_hdd_format_state(&sdlmSuperstate, &sdlmSubstate);
            break;
        }
        qDebug()<<" destroying package: "<<m_packageId;
        QString canonicalId = m_packageId + "/" + m_packageId;
        eSDLM_PackageDestroyManager destroy_manager = destroyPkg.pkgType;

        stop_response_msg_wait_timer();

        *pSdlmSubstate = SUBSTATE_WAITING_APP_DESTROY_COMPLETE;
        qDebug() << "SDLMService::hdd_format_state sending destroy on canonicalId: " << canonicalId;

        if ( destroy_manager == PACKAGE_DESTROY_APP_PROXY_MGR )
        {
            QDBusInterface interface("com.cisco.cmaf.appproxymanager", "/appproxymanager", "com.cisco.cmaf.appproxymanager");
            interface.asyncCall("destroy", canonicalId);
        }
        else
        {
            QDBusInterface interface("com.cisco.cmaf.serviceproxymanager", "/serviceproxymanager", "com.cisco.cmaf.serviceproxymanager");
            interface.asyncCall("destroy", canonicalId);
        }

        start_response_msg_wait_timer(WAIT_DESTROY_RESPONSE_MS, MAX_TRIES_DESTROY, true);
    } while(0);

}

void SDLM_Service::notifyDownloadStatusSlot(const QString &packageId, int status)
{
    // wait for xmmp connection, if no connection after 1minute : stop software-update-app
    qDebug() << "SDLMService::notifyDownloadStatus()packageId = " << packageId << "and status = "<<status;

    int sdlmStatus = SDLM_SERVICE_DOWNLOAD_FAILED;

    // Mapping SDLM MHC Client download status enumerations to SDLM Service enumerations
    switch (status) {
        case SDLM_API_DOWNLOAD_SUCCESS:
            sdlmStatus = SDLM_SERVICE_DOWNLOAD_SUCCESS;
            break;
        case SDLM_API_DOWNLOAD_IN_PROGRESS:
            sdlmStatus = SDLM_SERVICE_DOWNLOAD_IN_PROGRESS;
            break;
        case SDLM_API_DOWNLOAD_TIMEOUT:
            sdlmStatus = SDLM_SERVICE_DOWNLOAD_TIMEOUT;
            break;
        case SDLM_API_DOWNLOAD_FAILED:
            sdlmStatus = SDLM_SERVICE_DOWNLOAD_FAILED;
            break;
        case SDLM_API_DOWNLOAD_NOT_STARTED:
            sdlmStatus = SDLM_SERVICE_DOWNLOAD_NOT_STARTED;
            break;
        case SDLM_API_DOWNLOAD_STOPPED:
            sdlmStatus = SDLM_SERVICE_DOWNLOAD_STOPPED;
            break;
        case SDLM_API_DOWNLOAD_UNKNOWN:
            sdlmStatus = SDLM_SERVICE_DOWNLOAD_UNKNOWN;
            break;
        default:
            break;
    }
    handleDownloadStatus(packageId, sdlmStatus);
}

void SDLM_Service::handleSACStatusSlot(int status, int swdlBootStrapDelay)
{
    qDebug()<<Q_FUNC_INFO<<" status :  "<<status<<" swdlBootStrapDelay : "<<swdlBootStrapDelay;
    if(m_swdlMgr)
        m_swdlMgr->handleSACStatus(status, swdlBootStrapDelay);

}

void SDLM_Service::handleDeploymentModeSlot(int deploymentMode)
{
    qDebug()<<Q_FUNC_INFO<<" "<<deploymentMode;
    if(m_swdlMgr)
        m_swdlMgr->handleDeploymentMode(deploymentMode);
}

void SDLM_Service::handleAppInstallationCompleteSlot(int appInstallationStatus)
{
    qDebug()<<Q_FUNC_INFO<<" "<<appInstallationStatus;
    if(m_swdlMgr)
        m_swdlMgr->handleAppInstallationComplete(appInstallationStatus);
}

void SDLM_Service::handleWaitingRoomStatusSlot(bool inWaitingRoom)
{
    qDebug()<<Q_FUNC_INFO<<" Received waiting room status as:"<<inWaitingRoom;
    if(m_swdlMgr)
        m_swdlMgr->handleWaitingRoomStatus(inWaitingRoom);
}

void SDLM_Service::handleDownloadStatus(QString packageId, int status)
{
    const char *downloadType = NULL;
    qDebug()<<Q_FUNC_INFO<<status;

    sdlm_set_vscvtState(status);
    notifySDLMStatus(SDLM_DOWNLOAD_PERCENTAGE_NOT_APPLICABLE);
    switch (status) {
        case SDLM_SERVICE_DOWNLOAD_SUCCESS:
            sdlm_send_internal_event_async(EVENT_TYPE_PKG_APP_DOWNLOAD_READY);
            break;
        case SDLM_SERVICE_DOWNLOAD_CONTENT_NOT_FOUND:
        case SDLM_SERVICE_DOWNLOAD_CONNECTION_REFUSED:
        case SDLM_SERVICE_DOWNLOAD_FAILED:
        case SDLM_SERVICE_DOWNLOAD_TIMEOUT:
            sdlm_send_internal_event_async(EVENT_TYPE_PKG_APP_DOWNLOAD_FAILED);
            /*As of now we cannot test TIMEOUT scenario
            because looks like we can't get this error from Qt Network*/
            if (!m_downloadToFlash)
            {
                deleteDownload();
            }
            break;
        default:
            break;
    }

    if ( ( sdlm_get_downloadType(&downloadType) != SDLM_FAIL ) && ( 0 == strcmp( downloadType, SDLM_MSG_CRITICAL_PACKAGE ) ) )
    {
        if( m_sdlmServiceAdaptor )
        {
            m_sdlmServiceAdaptor->notifyDownloadStatusChanged(packageId, status);
        }
    }

    SAFE_FREE((void *)downloadType);
}

void SDLM_Service::notifyIPDownloadStatusSlot(QNetworkReply::NetworkError errorCode)
{
    const char *packageId;
    sdlm_get_packageId(&packageId);
    qDebug() <<Q_FUNC_INFO<< "error: "<<errorCode;
    int status = SDLM_SERVICE_DOWNLOAD_FAILED;

    // Mapping QNetworkReply::NetworkError download status enumerations to SDLM Service enumerations
    switch (errorCode) {
    case QNetworkReply::NoError:
        status = SDLM_SERVICE_DOWNLOAD_SUCCESS;
        break;
    case QNetworkReply::ConnectionRefusedError:
    case QNetworkReply::RemoteHostClosedError:
        status = SDLM_SERVICE_DOWNLOAD_CONNECTION_REFUSED;
        break;
    case QNetworkReply::SslHandshakeFailedError:
    case QNetworkReply::ServiceUnavailableError:
    case QNetworkReply::ProtocolFailure:
    case QNetworkReply::ContentNotFoundError:
        status = SDLM_SERVICE_DOWNLOAD_CONTENT_NOT_FOUND;
        break;
    case QNetworkReply::HostNotFoundError:
    case QNetworkReply::TimeoutError:
        status = SDLM_SERVICE_DOWNLOAD_TIMEOUT;
        break;
    default:
        break;
    }
    if(packageId)
    {
        handleDownloadStatus(packageId, status);
        free((void *)packageId);
    }
}

void SDLM_Service::notifyRuntimeDownloadStatusSlot(QNetworkReply::NetworkError errorCode)
{
    qDebug() <<Q_FUNC_INFO<< "error: "<<errorCode;
    int status = SDLM_SERVICE_DOWNLOAD_FAILED;

    // Mapping QNetworkReply::NetworkError download status enumerations to SDLM Service enumerations
    switch (errorCode) {
    case QNetworkReply::NoError:
        status = SDLM_SERVICE_DOWNLOAD_SUCCESS;
        break;
    case QNetworkReply::ConnectionRefusedError:
    case QNetworkReply::RemoteHostClosedError:
        status = SDLM_SERVICE_DOWNLOAD_CONNECTION_REFUSED;
        break;
    case QNetworkReply::SslHandshakeFailedError:
    case QNetworkReply::ServiceUnavailableError:
    case QNetworkReply::ProtocolFailure:
    case QNetworkReply::ContentNotFoundError:
        status = SDLM_SERVICE_DOWNLOAD_CONTENT_NOT_FOUND;
        break;
    case QNetworkReply::HostNotFoundError:
    case QNetworkReply::TimeoutError:
        status = SDLM_SERVICE_DOWNLOAD_TIMEOUT;
        break;
    default:
        break;
    }
}

void SDLM_Service::notifySWDlMgrDownloadStatusSlot(QNetworkReply::NetworkError errorCode, QByteArray responseData)
{
    Q_UNUSED(responseData);
    if ( QNetworkReply::NoError == errorCode )
    {
        qDebug()<<Q_FUNC_INFO;
        lastReqSuccessTime = QDateTime::currentMSecsSinceEpoch();
        exboftCount = 0;
    }
}

void SDLM_Service::notifyVsCVTSlot(const QString &cvtMsg)
{
    // wait for xmmp connection, if no connection after 1minute : stop software-update-app

    qDebug() << "SDLMService::notifyVsCVT() cvtMsg = " << cvtMsg;

    QString newCvtMsg = cvtMsg;
    if ( !newCvtMsg.isEmpty() && cvtsList.empty() && !m_pauseVscvtMsgHandling)
    {
        m_ibHDDInterface->setHDDPowerState(m_clientHandle, true);
        cvtsList.push(newCvtMsg);
        const char *dbusMsg = NULL;
        ssize_t dbusMsgLen = 0;
        QString senderName = "SDLM_CoreInternal";
        QString string1 = cvtsList.front();
        QString string2 = "";

        if ( !dbusMqueueSerialize( senderName,string1,string2,&dbusMsg,&dbusMsgLen ) )
        {
            qDebug() << "SDLM_Service::receive, unable to serialize message from 'SDLM_CoreInternal'";
            return;
        }
        SDLM_Queue_DbusSendMessage( mqsdlm_dbusrx, dbusMsg, dbusMsgLen, 1 );
        SAFE_FREE ((void*)dbusMsg);
    }
    else if ( !newCvtMsg.isEmpty() )
    {
        qDebug() << "SDLMService::notifyVsCVT() Already processing one cvt so pushing to queue newCvtMsg = "<< newCvtMsg;
        cvtsList.push(newCvtMsg);
    }
}


void SDLM_Service::start_response_msg_wait_timer(int waitTimeMS, int maxMsgTries, bool resetRetry)
{
    bool retStatus;
    if(resetRetry)
    {
        msg_try_count = 0;
        max_msg_tries = maxMsgTries;
    }
    else
    {
        msg_try_count++;
    }
    //m_timer->start(waitTimeMS);
    retStatus = QMetaObject::invokeMethod(m_timer, "start", Q_ARG(int, waitTimeMS));
    qDebug() << "start_response_msg_wait_timer, retStatus: "<<retStatus<<" waitTimeMS: "<<waitTimeMS;
}

void SDLM_Service::stop_response_msg_wait_timer()
{
    bool retStatus;
    retStatus = QMetaObject::invokeMethod(m_timer, "stop");
    qDebug() << "stop_response_msg_wait_timer, retStatus: "<<retStatus;

    //m_timer->stop();
}

void SDLM_Service::process_msg_response_wait_timeout(void)
{
    char *sendMsg;
    size_t lenSendMsg;

    stop_response_msg_wait_timer();

    if(sdlmSuperstate == STATE_APPS_DOWNLOADING)
    {
        if(msg_try_count < max_msg_tries)
        {
            switch(sdlmSubstate)
            {
            case SUBSTATE_WAITING_CHECK_APP_VER:  // msg response will be dbus
            {

                qDebug() << "process_msg_response_wait_timeout: try SDLM_CHECK_APP_VERSION_STATUS again";
                build_dbus_SendMessage(SDLM_CHECK_APP_VERSION_STATUS, &sendMsg, &lenSendMsg);
                start_response_msg_wait_timer(WAIT_CHECK_VER_RESPONSE_MS, MAX_TRIES_CHECK_VER, false); //false, don't reset retry counts.
                SDLM_Queue_DbusSendMessage(mqsdlm_dbustx, sendMsg, lenSendMsg, 1);
                SAFE_FREE (sendMsg);
            }
            break;
            case SUBSTATE_WAITING_APP_DOWNLOAD_COMPLETE:  // internal msg will come from SDLM callback, put on queue but not from dbus
            {
                // This far for AC2: Sprint 1, reset to allow re-run.
                qDebug() << "process_msg_response_wait_timeout: doing sdlm_initiate_app_download_retry";
                start_response_msg_wait_timer(WAIT_APP_DOWNLOAD_COMPLETE_MS, MAX_TRIES_ATTEMPT_APP_DOWNLOAD, false);
                sdlm_initiate_app_download_retry();
            }
            break;
            case SUBSTATE_WAITING_APP_SIGN_VERIFY_COMPLETE:  // internal msg will come from SDLM callback, put on queue but not from dbus
            {
                qDebug() << "process_msg_response_wait_timeout: waiting SUBSTATE_WAITING_APP_SIGN_VERIFY_COMPLETE for more time";
                start_response_msg_wait_timer(WAIT_APP_SIGN_VERIFICATION_RESPONSE_MS, MAX_TRIES_APP_SIGN_VERIFY, false);
            }
            break;
            case SUBSTATE_WAITING_APP_GET_INFO:  // internal msg will come from SDLM callback, put on queue but not from dbus
            {
                qDebug() << "process_msg_response_wait_timeout: waiting SUBSTATE_WAITING_APP_GET_INFO for more time";
                build_dbus_SendMessage(SDLM_GET_PACKAGE_INFO_STATUS, &sendMsg, &lenSendMsg);
                start_response_msg_wait_timer(WAIT_GET_INFO_RESPONSE_MS, MAX_TRIES_GET_INFO, false);
                SDLM_Queue_DbusSendMessage(mqsdlm_dbustx, sendMsg, lenSendMsg, 1);
                SAFE_FREE (sendMsg);
            }
            break;
            case SUBSTATE_WAITING_APP_INSTALL_COMPLETE: // msg response will be dbus
            {
                qDebug() << "process_msg_response_wait_timeout: try SDLM_INSTALL_APP_STATUS again";
                build_dbus_SendMessage(SDLM_INSTALL_APP_STATUS, &sendMsg, &lenSendMsg);
                start_response_msg_wait_timer(WAIT_INSTALL_RESPONSE_MS, MAX_TRIES_INSTALL, false);
                SDLM_Queue_DbusSendMessage(mqsdlm_dbustx, sendMsg, lenSendMsg, 1);
                SAFE_FREE (sendMsg);
            }
            break;
            case SUBSTATE_WAITING_APP_UNINSTALL_COMPLETE: // msg response will be dbus
            {
                qDebug() << "process_msg_response_wait_timeout: try SDLM_UNINSTALL_APP_STATUS again";
                build_dbus_SendMessage(SDLM_UNINSTALL_APP_STATUS, &sendMsg, &lenSendMsg);
                start_response_msg_wait_timer(WAIT_UNINSTALL_RESPONSE_MS, MAX_TRIES_UNINSTALL, false);
                SDLM_Queue_DbusSendMessage(mqsdlm_dbustx, sendMsg, lenSendMsg, 1);
                SAFE_FREE (sendMsg);
            }
            break;
            case SUBSTATE_NONE:
                qDebug() << "Invalid timeout: SUBSTATE_NONE";
                break;
            default:
                qDebug() << "Error : timeout in unknown state";
                break;
            }
        }
        else
        {
            const char *pkgSourceType;
            int isHttpSource = -1;
            // Retries up, start-over and wait for vscvt.
            qDebug() << "exhausted message tries";
            qDebug() << "Substate: old=" << substateString[sdlmSubstate].subStateName <<  ", New=SUBSTATE_NONE";
            qDebug() << "Superstate: old=STATE_APPS_DOWNLOADING, New=STATE_WAIT_FOR_VSCVT";

            sdlm_get_sourceType(&pkgSourceType);

            if (strcmp_s(pkgSourceType, PAIT_SOURCE_TYPE_BUFFER, SDLM_MSG_SOURCE_TYPE_HTTP, &isHttpSource) != EOK)
            {
                qCritical() << "Falied in vscvt source type strcmp_s check";
                isHttpSource = -1;
            }

            /* In case m_downloadProgressAppId is alive in this state, we can destroy it.*/
            destroyDownloadProgressApp();
            if (sdlmSubstate == SUBSTATE_WAITING_APP_DOWNLOAD_COMPLETE)
            {
                /* in case of download takes time more than waiting time-out, stops the download and clean up downloaded data.*/
                const char *pkgId_str;
                sdlm_get_packageId(&pkgId_str);

                if (isHttpSource == 0)
                {
                    qDebug() << "About to abort download request";
                    QMetaObject::invokeMethod(m_downloadMgr, "abortDownload");
                }
                else
                {
                    qDebug() << "Request for stop download "<<QString::fromUtf8(pkgId_str);
                    m_ibmscInterface->stopDownload(m_clientHandle,QString::fromUtf8(pkgId_str));

                }

                qDebug() << "abort download request done ";
                if (!m_downloadToFlash)
                {
                    deleteDownload();
                }
                int sdlmState;
                sdlm_get_vscvtState(&sdlmState);
                if(sdlmState == SDLM_SERVICE_DOWNLOAD_STARTS)
                {
                    sdlm_set_vscvtState(SDLM_SERVICE_DOWNLOAD_TIMEOUT);
                } //else case download status already updated via handleDownloadStatus
                SAFE_FREE((void *)pkgId_str);
            }
            else if (sdlmSubstate == SUBSTATE_WAITING_CHECK_APP_VER)
            {
                sdlm_set_vscvtState(SDLM_SERVICE_CHECKVERSION_FAILED);
            }
            else if (sdlmSubstate == SUBSTATE_WAITING_APP_INSTALL_COMPLETE)
            {
                sdlm_set_vscvtState(SDLM_SERVICE_INSTALL_FAILED);
                deleteDownload();
            }
            else if (sdlmSubstate == SUBSTATE_WAITING_APP_SIGN_VERIFY_COMPLETE)
            {
                sdlm_set_vscvtState(SDLM_SERVICE_SIGNING_VERIFICATION_FAILED);
                deleteDownload();
            }
            else if (sdlmSubstate == SUBSTATE_WAITING_APP_GET_INFO)
            {
                sdlm_set_vscvtState(SDLM_SERVICE_INSTALL_FAILED);
                deleteDownload();
            }
            else if (sdlmSubstate == SUBSTATE_WAITING_APP_UNINSTALL_COMPLETE)
            {
                sdlm_set_vscvtState(SDLM_SERVICE_UNINSTALL_FAILED);
            }
            qDebug()<<"calling notifyToSWDLMngr()";
            notifySDLMStatus(SDLM_DOWNLOAD_PERCENTAGE_NOT_APPLICABLE);
            notifyToSWDLMngr();

            if (isHttpSource == 0)
            {
                /* swdownload microservice triggers retry of failed request, after reporting failure*/
                qDebug() << "Not Adding HTTP vscvt msg to failure processing list";
            }
            else
            {
                qDebug() << "Adding vscvt msg to failure processing list";
                updateFailedCVTsMessageProcessedList();
            }

            SAFE_FREE((void *)pkgSourceType);
            updateDiagnosisData();
            sdlm_release_vsCVT();
            sdlmSuperstate = STATE_WAIT_FOR_VSCVT;
            sdlmSubstate = SUBSTATE_NONE;
            //m_timer->stop();
            process_next_cvt_from_queue();
        }
    }
    else if(sdlmSuperstate == STATE_FIRMWARE_DOWNLOADING)
    {
#ifdef IB_TWO_WAY_DOWNLOAD
        // Retries not allowed due to long wait to fail.
        qDebug() << "exhausted message tries";
        qDebug() << "Substate: old=SUBSTATE_NONE, New=SUBSTATE_NONE";
        qDebug() << "Superstate: old=" <<  superstateString[sdlmSuperstate].superStateName << ", New=STATE_WAIT_FOR_VSCVT";
        sdlm_release_vsCVT();

        sdlm_notify_firmware_download_status(SDLM_DOWNLOAD_FAILED_STATUS);

        sdlmSuperstate = STATE_WAIT_FOR_VSCVT;
        sdlmSubstate = SUBSTATE_NONE;

        m_timer->stop();
        process_next_cvt_from_queue();
#endif /* IB_TWO_WAY_DOWNLOAD */
    }
    else if ( sdlmSuperstate == STATE_HDD_FORMAT_REQUEST )
    {
        if ( msg_try_count < max_msg_tries )
        {
            switch ( sdlmSubstate )
            {
            case SUBSTATE_WAITING_APP_LIST:
            {
                qDebug() << "process_msg_response_wait_timeout: on SUBSTATE_WAITING_APP_LIST";
                start_response_msg_wait_timer(WAIT_GET_LIST_RESPONSE_MS, MAX_TRIES_GET_LIST, false); //false, don't reset retry counts.
            }
            break;

            case SUBSTATE_WAITING_APP_GET_INFO:
            {
                qDebug() << "process_msg_response_wait_timeout: on SUBSTATE_WAITING_APP_GET_INFO";
                start_response_msg_wait_timer(WAIT_GET_INFO_RESPONSE_MS, MAX_TRIES_GET_INFO, false); //false, don't reset retry counts.
            }
            break;

            case SUBSTATE_WAITING_APP_DESTROY_COMPLETE:
            {
                qDebug() << "process_msg_response_wait_timeout: on SUBSTATE_WAITING_APP_DESTROY_COMPLETE";
                start_response_msg_wait_timer(WAIT_DESTROY_RESPONSE_MS, MAX_TRIES_DESTROY, false); //false, don't reset retry counts.
            }
            break;

            default:
            break;
            }
        }
        else
        {
            qDebug() << "exhausted message tries";
            qDebug() << "Substate: old=" << substateString[sdlmSubstate].subStateName ;
            qDebug() << "Superstate: old=STATE_HDD_FORMAT_REQUEST ";

            //any packages left in the listResponseQueue, send getInfo query further
            if ( m_destroyPkgsList.empty() )
            {
                sldm_service_exit_hdd_format_state(&sdlmSuperstate, &sdlmSubstate);
            }
            else
            {
                //process the next destroy package
                sdlm_service_hdd_state_send_destroy(&sdlmSubstate);
            }
        }
    }
    else
    {
        /* In case m_downloadProgressAppId is alive in this state, we can destroy it.*/
        destroyDownloadProgressApp();
    }
}

#ifdef IB_TWO_WAY_DOWNLOAD
bool SDLM_Service::_add_chld_node (TiXmlElement *parent, TiXmlElement **child, const char *ename)
{
    return ((*child = new TiXmlElement(ename)) && parent->LinkEndChild(*child));
}

long SDLM_Service::getSystemUptime()
{
    struct sysinfo s_info;
    int error = sysinfo(&s_info);
    if(error != 0)
    {
        printf("code error = %d\n", error);
    }
    return s_info.uptime;
}


std::string SDLM_Service::getRebootReason() {

    std::string rebootReason;

    IARM_Result_t res;
    IARM_Bus_CISCORESETMgr_RebootInfo_Param_t param;

    res = IARM_Bus_Call(IARM_BUS_CISCORESETMGR_NAME, IARM_BUS_CISCORESETMGR_API_LastRebootInfo, &param, sizeof(param));

    if(res == IARM_RESULT_SUCCESS)
    {
        qDebug() <<" IARM_BUS_CISCORESETMGR_API_LastRebootInfo Successful. Retrieving reboot reason.";
        rebootReason.assign(param.rebootReason);
    }
    else
    {
        qDebug() << Q_FUNC_INFO << "IARM_BUS_CISCORESETMGR_API_LastRebootInfo Failed";
        rebootReason.assign(UNKNOWN_REASON);
    }

    return rebootReason;
}

bool SDLM_Service::buildParamValueArrayElements(TiXmlElement* ValueElement)
{
    /*
     * This logic should be changed in such a way that the parameters are read from the config file and
     * the same parameter should be sent to TR69Host-if process to get the actual value. To start with we are
     * having two parameters that are hardcoded and the values are got from system parameters rather than the
     * actual planned approach
     */
    bool retVal = true;
    std::string rebootReason;
    long uptime = 0;
    rebootReason.assign(getRebootReason());
    uptime = getSystemUptime();
    TiXmlElement * AVPElement = NULL;
    AVPElement = new TiXmlElement("ParamValue");
    if(AVPElement != NULL) {
        ValueElement->LinkEndChild(AVPElement);
        AVPElement->SetAttribute("param", "Device.X_CISCO-COM_Diagnostics.LastRebootReason");
        AVPElement->SetAttribute("value", rebootReason.c_str());
        AVPElement = new TiXmlElement("ParamValue");
        if(AVPElement != NULL) {
            ValueElement->LinkEndChild(AVPElement);
            AVPElement->SetAttribute("param", "Device.DeviceInfo.Uptime");
            AVPElement->SetAttribute("value", uptime);
        }
    }
    else {
        retVal = false;
    }
    return retVal;
}


bool SDLM_Service::buildInformMessage( std::string &xml)
{
    bool retVal = true;
    TiXmlDocument doc;
    TiXmlElement  *rootElement = NULL;
    TiXmlElement * ValueElement = NULL;

    if( access( SDLM_TMP_TEST_FILE, F_OK ) != -1 )
    {
        // If file is present create message only with root element without reboot reason as it is service restart
        if (!(rootElement = new TiXmlElement("Inform")) || !doc.LinkEndChild(rootElement))
        {
            qCritical()<< "Error creating xml";
            retVal = false;
        }
    }
    else
    {
        // We have to create a message with reboot reason as it is box reboot
        if (!(rootElement = new TiXmlElement("Inform")) || !doc.LinkEndChild(rootElement) ||
            !_add_chld_node (rootElement, &ValueElement, "ParamValueArray") || !buildParamValueArrayElements(ValueElement))
        {
            qCritical()<< "Error creating xml";
            retVal = false;
        }
    }
    if ( retVal == true )
    {
        rootElement->SetAttribute("xmlns", "http://protocols.cisco.com/spvtg/dmp/CPEEvents");
        TiXmlPrinter printer;
        doc.Accept( &printer );
        xml = printer.CStr();
    }
    doc.Clear();
    return retVal;
}
void SDLM_Service::send_Inform()
{
    char *p_json_bytes = NULL;
    sdlm_send_inform = true;

    while (!sdlm_started && sdlm_svc_alive)
    {
        usleep(100000);
    }

    std::string informXML;
    /* Send Inform message to DMP to indicate device was booted */
    bool status = buildInformMessage(informXML);
    if ( status == true )
    {
        xmmc_status_t xmmc_status = xmmc_dbus_messaging_send2(&p_json_bytes, DMP_JID, false, NULL, NULL, informXML.c_str());

        if (xmmc_status == XMMC_SUCCESS)
        {
            getServiceClient()->send(xmpp_service_id, "type", p_json_bytes, "");
            qDebug() << Q_FUNC_INFO << "Inform message has been sent.";
            //Created file in /tmp/ to check on further restarts it will not send reboot reason
            FILE *fp = fopen(SDLM_TMP_TEST_FILE, "w");
            fclose(fp);
            sdlm_notify_boot_sequence_status(SDLM_BOOTSEQUENCE_STARTED_STATUS);
        }
        else
        {
            qDebug() << Q_FUNC_INFO << "Unable to send Inform message to XMPP":
            sdlm_send_inform = false;
        }
    }
    else
    {
        qDebug() << Q_FUNC_INFO << "Unable to build inform Message";
        sdlm_send_inform = false;
    }

    SAFE_FREE(p_json_bytes);
}

void SDLM_Service::sendIntentionRebootToIcs()
{
    QString jsonData = "{\"what\":\"IntentionalReboot\",\"payload\":{\"canonicalId\":\""+ getServiceInfo().getCanonicalId()+"\",\"rebootReason\":\"Software Upgrade\"}}";
    getServiceClient()->send("com.cisco.vss.IARMControlService", QString("type"), QString("ResetMgmt"), jsonData);
}
#endif /* IB_TWO_WAY_DOWNLOAD */

void SDLM_Service::process_next_cvt_from_queue()
{
    if (m_pauseVscvtMsgHandling) {
        if (!cvtsList.empty()) {
        QString string1 = cvtsList.front();
        m_hasVscvtMsgToProcess = true;
        qDebug() << "[SDLM_Service::process_next_cvt_from_queue], processing CVT postponed. Msg : " << string1;
    } else {
        qDebug() << "[SDLM_Service::process_next_cvt_from_queue], Nothing to postpone.";
    }

    return;
    }

    if( !cvtsList.empty() && !m_hasVscvtMsgToProcess )
    {
        QString string1 = cvtsList.front();
        qDebug() << "[SDLM_Service::process_next_cvt_from_queue], Removing CVT msg: " << string1;
        cvtsList.pop();
    }
    m_hasVscvtMsgToProcess = false;
    if( !cvtsList.empty() )
    {
        const char *dbusMsg = NULL;
        ssize_t dbusMsgLen = 0;
        QString senderName = "SDLM_CoreInternal";
        QString string1 = cvtsList.front();
        QString string2 = "";

        qDebug() << "[SDLM_Service::process_next_cvt_from_queue], processing CVT :-" <<string1;
        if ( !dbusMqueueSerialize( senderName,string1,string2,&dbusMsg,&dbusMsgLen ) )
        {
            qDebug() << "[SDLM_Service::process_next_cvt_from_queue], unable to serialize message from 'SDLM_CoreInternal'";
            return;
        }
        SDLM_Queue_DbusSendMessage( mqsdlm_dbusrx, dbusMsg, dbusMsgLen, 1 );
        SAFE_FREE ((void*)dbusMsg);
    }
    else
    {
        qDebug() << "[SDLM_Service::process_next_cvt_from_queue] CVT List is Empty";
        m_diagnosticsData.displaySDLMDiagnostics(m_cvtsMsgProcessDiagnostics);
        if(m_cvtsMsgProcessFailedList.empty())
        {
            qDebug() << "package download failed list empty";
            m_ibHDDInterface->setHDDPowerState(m_clientHandle, false);
        }
        else
        {
            //check the max number of attempts tried for cvt message processed
            if( !m_cvtsMsgProcessFailedList.isEmpty() )
            {
                bool isMaxAttempts = true;
                foreach(cvtMsgFailureStruct cvtMsgStructData, m_cvtsMsgProcessFailedList.values()){
                    qDebug()<<"Number of Attempts cvts msg processed: "<<cvtMsgStructData.attemptsCount;
                    qDebug()<<"package cvt msg: "<<cvtMsgStructData.cvtMsg;
                    if(cvtMsgStructData.attemptsCount < MAX_TRIES_ATTEMPT_APP_DOWNLOAD)
                    {
                        isMaxAttempts = false;
                        break;
                    }
                }
                if(isMaxAttempts)
                {
                    qDebug() << "Max Attempts tried to process the cvts message";
                    m_ibHDDInterface->setHDDPowerState(m_clientHandle, false);
                }
                else
                {
                    int retStatus = QMetaObject::invokeMethod(m_retryTimer, "start", Q_ARG(int, 60000));
                    qDebug() << "start retry timer, retStatus: "<<retStatus<<" waitTimeMS: 60000";
                }
            }
        }
    }
}

void SDLM_Service::evaluateDestroyPkgsList()
{
    m_destroyPkgsList.append(getCatogorizedDestroyPkgs(PACKAGE_DESTROY_APP_PROXY_MGR));
    m_destroyPkgsList.append(getPackagesStartsByHDDService(BLINK_PACKAGE_ID));
    m_destroyPkgsList.append(getCatogorizedDestroyPkgs(PACKAGE_DESTROY_SRV_PROXY_MGR));

    qDebug()<<"destroy list of packages: "<<m_destroyPkgsList;
}

QStringList SDLM_Service::getCatogorizedDestroyPkgs(eSDLM_PackageDestroyManager pkgType)
{
    QStringList packageList;

    foreach(QString key, m_hddPackages.keys()) {
        if(pkgType == m_hddPackages.value(key).pkgType) {
            packageList.append(key);
        }
    }
    return packageList;
}

QStringList SDLM_Service::getPackagesStartsByHDDService(QString serviceName)
{
    QStringList packageList;

    if( m_hddPackages.contains(serviceName) )
    {
        qDebug()<<Q_FUNC_INFO;
        foreach(QString key, m_nonHddUIPackages.keys()) {
            if(m_nonHddUIPackages.value(key).mimeType == VSS_WEB) {
                packageList.append(key);
            }
        }
    }
    return packageList;
}

void SDLM_Service::handleOTAUpdateStatus(
        SDLMServiceEnums::SDLM_API_OTA_UPDATED_STATUS otaUpdateStatus) {
    qDebug()<<Q_FUNC_INFO<<" "<<otaUpdateStatus;
    m_ibmscInterface->OTAUpdateStatus(m_clientHandle, (int)otaUpdateStatus);
}

void SDLM_Service::handleUpdateDBData(QString pkgName, QString pkgVersion) {
    updateDBData(pkgName, pkgVersion);
    updateMWSdlmPkgInfo();
}

void SDLM_Service::notifyToSWDLMngr() {
    qDebug()<<Q_FUNC_INFO;
    if(m_swdlMgr && m_downloadMgr) {
        vscvt_t *submitted_cvt = get_newcvt_store_ptr();
        if(submitted_cvt) {
            PackageStatus packageStatus(submitted_cvt->pkgId, submitted_cvt->pkgVer);
            packageStatus.m_status = static_cast<SDLM_SERVICE_STATE>(submitted_cvt->vscvtState);
            packageStatus.m_downloadStartTimeUTC = m_downloadMgr->getDownloadStartTime();
            packageStatus.m_downloadEndTimeUTC = m_downloadMgr->getDownloadEndTime();
            packageStatus.m_totalBytesDownloaded = m_downloadMgr->getTotalBytesDownloaded();
            packageStatus.m_downloadBitRate = m_downloadMgr->getDownloadByteRate();
            QMetaObject::invokeMethod(m_swdlMgr, "handlePackageInstallationStatus",
                            Q_ARG(PackageStatus, packageStatus));
        }
    }
}

/* GetBackOffTime - To avoid frequent aggressive requests on failures.

For e.g if the value is 5(minBofTime) initially then BOFT will be 5, next BOFT will be 10, then 20 and so on,
and once it reaches to maxBofTime next request onwards has to give always maxBofTime time until success request,
If any request success it has to repeat the same process from minBofTime time.

minBofTime - Minimum back of time value to start with.

maxBofTime - Maximum value which BOFT can grow to, this to avoid who huge delays in getting
back to connected mode during frequent TLC switches.

sctBofTime - Stable Connected Time Benchmark in connected mode for a stable connection. If a connected time
duration falls less than this benchmark then we consider it as a candidate to increase the BOFT exponentially.

exboftCount - Exponential BOFT count to increase BOFT exponentially, this will be reset on detecting stable network.

backOffTime - This is the additional time (apart from Hold Down and Random Time) box has to spend in during a Transient Failure.
This value doubles during every unstable failure and get reset on success request  */
qint64 SDLM_Service::getBackOffTime()
{
    currentReqFailureTime = QDateTime::currentMSecsSinceEpoch();
    if(lastReqSuccessTime == 0) { //this will happen not even one request success
        lastReqSuccessTime = currentReqFailureTime;
        previousReqFailureTime = currentReqFailureTime;
    }

    if(currentReqFailureTime != 0)
    {
        qint64 duration = (currentReqFailureTime - lastReqSuccessTime) / 1000;

        if (duration > sctBofTime && lastReqSuccessTime > previousReqFailureTime)
        {
            exboftCount = 1;
            backOffTime = minBofTime;
        }
        else if (backOffTime < maxBofTime)
        {
            backOffTime = minBofTime * pow(2,exboftCount);
            if(backOffTime > maxBofTime)
            {
                backOffTime = maxBofTime;
            }
            exboftCount++;
        }
        previousReqFailureTime = currentReqFailureTime;
    }
    return backOffTime;
}

bool SDLM_Service::readConfiguration() {
    qDebug()<<Q_FUNC_INFO;
    QString configPath = SDLM_BASE_PATH + "config.json";
    QFile config(configPath);
    bool status = true;
    if (config.exists() && config.open(QIODevice::ReadOnly)) {
        QString configString = config.readAll();
        config.close();
        QJsonParseError err;
        err.error = QJsonParseError::NoError;
        QJsonDocument configDoc = QJsonDocument::fromJson(configString.toUtf8(), &err);
        if (err.error != QJsonParseError::NoError) {
            qWarning() << "Error parsing json: " << err.errorString();
            return false;
        }
        QVariantMap parsedJson = configDoc.object().toVariantMap();
        if (parsedJson.contains(MIN_BOFT)) {
            minBofTime = parsedJson.value(MIN_BOFT).toInt();
        }
        if (parsedJson.contains(MAX_BOFT)) {
            maxBofTime = parsedJson.value(MAX_BOFT).toInt();
        }
        if (parsedJson.contains(SRT_BM)) {
            sctBofTime = parsedJson.value(SRT_BM).toInt();
        }
        if (parsedJson.contains(ENABLE_SWDLMGR)) {
            isSWDLMgrEnabled = parsedJson.value(ENABLE_SWDLMGR).toBool();
        }
        if (parsedJson.contains(WAIT_TIME_START_EXT_CMAF_PACKAGES)) {
            waitTimeToStartCMAFExtPackages = parsedJson.value(WAIT_TIME_START_EXT_CMAF_PACKAGES).toInt();
        }
        if (parsedJson.contains(MIN_RETRY_TIME_SWDLMGR)) {
            retryTimeForSWDLMgr = parsedJson.value(MIN_RETRY_TIME_SWDLMGR).toInt();
        }
        if (parsedJson.contains(SUPPORTED_EXT_PACKAGES)) {
            QList<QVariant> packageList = parsedJson.value(SUPPORTED_EXT_PACKAGES).toList();
            foreach(QVariant package, packageList) {
                qDebug()<<"supported package: "<<package;
                m_dbExtPackages.insert(package.toString(), "");
                m_supportedPackages.append(package.toString());
                m_supportedExtPackages.append(package.toString());
            }
            readDBData();
        }
    } else {
        qDebug()<<configPath <<" file doesn't exists";
    }

    configPath = SDLM_BASE_PATH + "config_runtime_download.json";
    QFile config1(configPath);
    if (config1.exists() && config1.open(QIODevice::ReadOnly)) {
        QString configString = config1.readAll();
        qDebug() << " configString : " << configString;
        qDebug() << " configString.toUtf8() : " << configString.toUtf8();
        config1.close();
        QJsonParseError err;
        QJsonDocument configDoc = QJsonDocument::fromJson(configString.toUtf8(), &err);
        qDebug() << " configDoc : " << configDoc;
        qDebug() << " configDoc.isArray() : " << configDoc.isArray();
        if (err.error != QJsonParseError::NoError) {
            qWarning() << "Error parsing json: " << err.errorString();
            return false;
        }
        QVariantMap parsedJson = configDoc.object().toVariantMap();
        if(parsedJson.contains(USB_PERSISTENT)) {
            m_isUsb = parsedJson.value(USB_PERSISTENT).toBool();
            qDebug() << "Value of m_isUSB " << m_isUsb;
            if(m_isUsb) {
                if(parsedJson.contains(DOWNLOAD_SOURCE)) {
                    m_downloadSource = parsedJson.value(DOWNLOAD_SOURCE).toString();
                }
                if(parsedJson.contains(DOWNLOAD_PATH)) {
                    m_downloadPath = parsedJson.value(DOWNLOAD_PATH).toString();
                }
            }
        } else {
            qDebug() <<" file doesn't have required attribute ";
        }
    } else {
        qDebug()<<configPath <<" file doesn't exists";
    }

    return status;
}


/*
 * Example structure
{
    "browser": {
        "packageVersion": "1.0"
    },
    "cobald": {
        "packageVersion": "1.0"
    },
}
 */
bool SDLM_Service::readDBData() {
    qDebug()<<Q_FUNC_INFO;
    bool status = true;
    QDir destDir(SDLM_FLASH_PATH);
    QString dbFilePath = SDLM_FLASH_PATH + SDLM_INSTALLED_PACKAGES_DB_FILE;
    do {
        QFile dbFile(dbFilePath);
        if(!dbFile.exists())
        {
            qWarning()<<"File not exists: "<<dbFilePath;
            status = false;
            break;
        }
        if(!dbFile.open(QIODevice::ReadOnly)) {
            qWarning()<<"Couldn't open file: "<<dbFilePath;
            status = false;
            break;
        }
        QString dbString = dbFile.readAll();
        dbFile.close();
        QJsonParseError err;
        err.error = QJsonParseError::NoError;
        QJsonDocument dbDoc = QJsonDocument::fromJson(dbString.toUtf8(), &err);
        if (err.error != QJsonParseError::NoError) {
            qWarning() << "Error parsing json: " << err.errorString();
            status = false;
            break;
        }
        QJsonObject parsedJson = dbDoc.object();
        foreach(QString package, m_supportedPackages) {
            if( parsedJson.contains(package) ) {
                QVariantMap pkgDetails = parsedJson.value(package).toObject().toVariantMap();
                qDebug()<<"pkg version: "<<pkgDetails.value(PACKAGE_VERSION).toString();
                m_dbExtPackages.insert(package, pkgDetails.value(PACKAGE_VERSION).toString());
            }
        }
    }while(0);
    return status;
}


/*
 * Example structure
{
    "browser": {
        "packageVersion": "1.0"
    },
    "cobald": {
        "packageVersion": "1.0"
    },
}
 */
bool SDLM_Service::updateDBData(QString packageId, QString pkgVersion) {
    qDebug()<<Q_FUNC_INFO;
    bool status = true;
    do {
        QString dbFilePath = SDLM_FLASH_PATH + SDLM_INSTALLED_PACKAGES_DB_FILE;
        QFile dbFile(dbFilePath);
        QDir destDir(SDLM_FLASH_PATH);
        if(!destDir.exists()){
            if(!destDir.mkdir(SDLM_FLASH_PATH)){
                qDebug() << "failed to create dir : " << SDLM_FLASH_PATH;
                status = false;
                break;
            }
        }
        QString dbString;
        QJsonDocument dbDoc;
        if(dbFile.exists() && dbFile.open(QIODevice::ReadOnly)) {
            dbString = dbFile.readAll();
            dbFile.close();
        } else {
            qWarning()<<"Couldn't open file: "<<dbFilePath;
        }

        if(!dbString.isEmpty()) {
            QJsonParseError err;
            err.error = QJsonParseError::NoError;
            dbDoc = QJsonDocument::fromJson(dbString.toUtf8(), &err);
            if (err.error != QJsonParseError::NoError) {
                qWarning() << "Error parsing json: " << err.errorString();
                status = false;
                break;
            }
        }

        QJsonObject rootObj = dbDoc.object();
        QJsonObject pkgDetails;
        pkgDetails.insert(PACKAGE_VERSION, pkgVersion);
        rootObj.insert(packageId, pkgDetails);

        dbDoc.setObject(rootObj);

        if(!dbFile.open(QIODevice::WriteOnly)) {
            qWarning()<<"Couldn't open file: "<<dbFilePath;
            status = false;
            break;
        }
        dbFile.write(dbDoc.toJson());
        dbFile.close();

    } while(0);
    return status;
}

/*TODO Implementation of DBus APIs to QML*/
int SDLM_Service::reInstallPackage(const QString &pkgName)
{
    int pStatus = 0;
    qDebug()<<Q_FUNC_INFO<<" Package Name: "<< pkgName;
    if(m_swdlMgr)
    {
        pStatus = m_swdlMgr->reInstallPackage(pkgName);
        if(pStatus != 1 )
        {
            qDebug()<<"Failed to reInstallPackage the Bundleapp package"<< pkgName;
        }
     }
    return pStatus;
}

int SDLM_Service::isDownloadUpdateInProgress(const QString &pkgName)
{
    int isUpdateInProgress = 0;
    vscvt_t *submitted_cvt = NULL;

    if (m_swdlMgr)
    {
        isUpdateInProgress = m_swdlMgr->isSWDLUpdateInProgress();

        if (isUpdateInProgress)
        {
             submitted_cvt = get_newcvt_store_ptr();
             if (submitted_cvt && (QString)submitted_cvt->pkgId == pkgName)
             {
                 qDebug()<<Q_FUNC_INFO<<" package: "<<pkgName<<" currenlty in upgrade ";
             }
             else
             {
                  qDebug()<<Q_FUNC_INFO<<" package: "<<pkgName<<" did not match with vscvt ";
                  isUpdateInProgress = 0;
             }
        }
    }
    qDebug()<<Q_FUNC_INFO<<" returns isUpdateInProgress: "<<isUpdateInProgress;

    return isUpdateInProgress;
}

int SDLM_Service::isSDLMServiceReady(void)
{
    int ready = 0;

    if (m_swdlMgr && m_swdlMgr->isSWDLReady()) {
        ready = 1;
    }
    qDebug()<<"isSDLMServiceReady: "<<ready;

    return ready;
}

void SDLM_Service::readSdlmCfgFile(void)
{
    QFile pFile(SDLM_CONFIG_FILE_PATH);
    bool status = false;

    if(pFile.open(QIODevice::ReadOnly))
    {
        QTextStream stream(&pFile);
        QString line;
        QString word;

        while (!stream.atEnd())
        {
            line = stream.readLine();
            if ( !( line.contains(SDLM_CONFIG_ENABLE_DOWNLOAD_TO_FLASH) || line.contains(SDLM_CONFIG_PACKAGE_DOWNLOAD_PATH) ) ) {
                continue;
            }

            QStringList parts = line.split("=");
            if (!parts[0].isEmpty() && !parts[1].isEmpty()) {
                if (parts[0].contains(SDLM_CONFIG_ENABLE_DOWNLOAD_TO_FLASH)) {
                    qDebug() << "Download to Flash Enabled:" << parts[1].trimmed();
                    if(parts[1].trimmed() == "true") {
                        m_downloadToFlash = true;
                    }
                }

                if (parts[0].contains(SDLM_CONFIG_PACKAGE_DOWNLOAD_PATH)) {
                    qDebug() << "SDLM Package Download path:" << parts[1].trimmed();
                    m_pkgDownloadPath = parts[1].trimmed();
                    m_pkgDownloadPath.remove(0,1);
                    m_pkgDownloadPath.remove(m_pkgDownloadPath.size()-1, 1);
                }
            }
        }
        pFile.flush();
        pFile.close();
    }
    else
    {
         qCritical() << "Error reading sdlm.cfg file ";
    }
}

void SDLM_Service::updateMWSdlmPkgInfo() {
    QString packageInfo;
    qDebug()<<Q_FUNC_INFO;

    if((m_swdlMgr) && (m_ibmscInterface)){
        packageInfo = m_swdlMgr->getSDLMPackageInfo(m_supportedExtPackages);
        qDebug()<<"Supported package from the sdlm Db are :"<<packageInfo;
        m_ibmscInterface->setSDLMPackageInfo(m_clientHandle,packageInfo);
    }
}

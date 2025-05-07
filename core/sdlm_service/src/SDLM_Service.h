/*
 * Copyright Synamedia, All rights reserved
 */
#ifndef SDLM_SERVICE_H
#define SDLM_SERVICE_H

#ifdef MERGE_CMAF_SERVICES
#include "UIService.h"
#else
#include "Service.h"
#endif
#include <QTimer>
#include <QElapsedTimer>
#include <mqueue.h>
#include <pthread.h>
#include "sdlm_if.h"
#include <QDBusConnection>
#include "dbusMessaging.h"
#include "msc_interface.h"
#include <queue>
#include "platformVersionParser.h"
#include "sdlm_service_adaptor.h"
#include "sdlm_control_adaptor.h"
#include "SDLMServiceEnumurations.h"
#include "SWDL_Manager.h"


#ifdef IB_TWO_WAY_DOWNLOAD
#include <libxmmcmsg/xmmc_messaging.h>
#include "tinyxml.h"
#include "tinystr.h"
#endif

#include <fstream>
#include <linux/unistd.h>       /* for _syscallX macros/related stuff */
#include <linux/kernel.h>       /* for struct sysinfo */
#include <sys/sysinfo.h>
#include <QMetaType>

#ifdef IB_TWO_WAY_DOWNLOAD
#include "libIARM.h"
#include "libIBus.h"
#include "ciscoResetMgr.h"
#endif
#include "downloader.h"
#include "SDLMDiagnostics.h"

#define UNKNOWN_REASON "Unknown Reason"

#define CMAF_PKG_MGR_SERVICE_ID         "packageManager"      // Unicast
#define CMAF_INCOMING_MSG_ID            "com.cisco.vss.cmaf"  // Broadcast
#define CMAF_INCOMING_RESPONSE_ID       "cmaf"                // Response id (senderName) from CMAF for getInfo
#define SDLM_CMAF_PKG_MGR_COMMAND       "cmd.packageManager"
#define SDLM_CMAF_PKG_MGR_RX_EVT_ID     "evt.packageManager"
#define SDLM_CMAF_PKG_MGR_RX_RES_ID     "res.packageManager"

#define CMAF_APP_SEQUENCER_SERVICE_ID   "com.cisco.vss.AppSeqService" // Unicast

#define DOWNLOAD_PROGRESS_APP_CANONICAL_ID  "DownloadProgressApp/DownloadProgressApp"

#define MQ_SDLM_PATH_DBUS_RX    "/sdlm_queue_dbusrx"
#define MQ_SDLM_PATH_DBUS_TX    "/sdlm_queue_dbustx"
#define MQ_MAX_MSG_SIZE         4096
#define MQ_MAX_MSG_COUNT        10

#define WAIT_CHECK_VER_RESPONSE_MS    12000
#define MAX_TRIES_CHECK_VER 0 /* set to 0 so that no retry happens and waits for above duration only once */

#define WAIT_GET_INFO_RESPONSE_MS     40000
#define MAX_TRIES_GET_INFO 0 /* set to 0 so that no retry happens and waits for above duration only once */

#define WAIT_GET_LIST_RESPONSE_MS     12000
#define MAX_TRIES_GET_LIST 0 /* set to 0 so that no retry happens and waits for above duration only once */

#define WAIT_DESTROY_RESPONSE_MS      30000
#define MAX_TRIES_DESTROY 0 /* set to 0 so that no retry happens and waits for above duration only once */

/* currently downloading browser and it's size is ~70MB
 * considering speed is 1Mbps so waiting time ~8min for download browser
 * todo - this will be fixed while handling low bandwidth use case later
 * */
#define WAIT_APP_DOWNLOAD_COMPLETE_MS  10000
#define MAX_TRIES_ATTEMPT_APP_DOWNLOAD 48

#define WAIT_APP_SIGN_VERIFICATION_RESPONSE_MS 120000
#define MAX_TRIES_APP_SIGN_VERIFY 0 /* set to 0 so that no retry happens and waits for above duration only once */

#define WAIT_INSTALL_RESPONSE_MS 120000
#define MAX_TRIES_INSTALL 0 /* set to 0 so that no retry happens and waits for above duration only once */

#define WAIT_FW_AUTO_REBOOT_SEC            (60000*6) // 6 Minutes (Added 1 for network time sync wait)
#define MAX_TRIES_ATTEMPT_FW_DOWNLOAD    1           // Value of 1 should be used only due to long wait.

#define WAIT_UNINSTALL_RESPONSE_MS  40000
#define MAX_TRIES_UNINSTALL         0 /* set to 0 so that no retry happens and waits for above duration only once */
#define CRITICAL_SERVICE_DOWNLOAD_STARTED   7

#define SECONDS_TO_MILLISECS(seconds) (seconds * 1000)

struct cvtMsgFailureStruct;
struct destoryPkgStruct;

using namespace SDLMServiceEnums;
class SWDL_Manager;

class SDLM_Service :
#ifdef MERGE_CMAF_SERVICES
                    public cmaf::UIService
#else
                    public cmaf::Service
#endif
{
    Q_OBJECT

public:

    typedef enum
    {
        PACKAGE_STATE_NONE,     /* Initial State */
        PACKAGE_STATE_STARTING, /* when package is requested to start */
        PACKAGE_STATE_STARTED,  /* when ONSTARTED response received */
        PACKAGE_STATE_DESTROYED /* when requested to destroy the package */
    } eSDLM_PackageStates;

    /*SDLM_API_DOWNLOAD_TAG */
    typedef enum SDLM_API_DOWNLOAD_TAG {
        SDLM_API_DOWNLOAD_SUCCESS,
        /*!< 0. Download successful */
        SDLM_API_DOWNLOAD_IN_PROGRESS,
        /*!< 1. Download in progress */
        SDLM_API_DOWNLOAD_TIMEOUT,
        /*!< 2. Download timed out. */
        SDLM_API_DOWNLOAD_FAILED,
        /*!< 3. Download failed */
        SDLM_API_DOWNLOAD_NOT_STARTED,
        /*!< 4. Download not requested */
        SDLM_API_DOWNLOAD_STOPPED,
        /*!< 5. Stopped download  */
        SDLM_API_DOWNLOAD_UNKNOWN,
        /*!< 6. Download state Unknown */

        /* enum values upto this should be same as MHC_SDLM_cliet(apisdlm.h) values */
        SDLM_API_DOWNLOAD_LASTVALUE /*!< It's only to validate the user input. */
    } SDLM_API_DOWNLOAD_STATUS;

    typedef enum SDLM_API_SIGNATURE_VERIFY_TAG
    {
        SDLM_API_SIGNATURE_VERIFY_UNKOWN = -1,
        SDLM_API_SIGNATURE_VERIFY_SUCCESS,
        /*!< 0. Package Signature validation successful */
        SDLM_API_SIGNATURE_VERIFY_IN_PROGRESS,
        /*!< Package Signature validation in progress */
        SDLM_API_SIGNATURE_VERIFY_FAILED,
        /*!< Package Signature validation failed */
        SDLM_API_PARSE_CRX_FAILED,
        /*!< CRX Package parsing failed */
        SDLM_API_SIGNATURE_VERIFY_LASTVALUE  /*!< It's only to validate the user input. */
    } SDLM_API_SIGNATURE_VERIFY_STATUS;

    SDLM_Service();
    virtual ~SDLM_Service();

    static qint64 getBackOffTime();
    virtual void onStart();
    virtual void onStop();
    virtual void receive(const QString& type, const QString& senderName, const QString& string1 = QString(), const QString& string2 = QString());
    virtual void receive(const QString& type, const QString& senderName, const QByteArray& binaryPayload);
    void process_dbus_message(const QString& senderName, const QString& string1, const QString& string2);
    void createMHCClient(void);
    /*This API return the Platform Version From the core API through dbus call */
    void sdlmServiceGetPlatformVer();
    /* Read the SDLM Service configuration */
    bool readConfiguration();
    /* Read the SDLM Service DB Data for external packages*/
    bool readDBData();
    /* Update the SDLM Service DB configuration for external packages*/
    bool updateDBData(QString packageId, QString pkgVersion);
    /* Update the MW SDLM Packages info*/
    void updateMWSdlmPkgInfo();

public:
#ifdef IB_TWO_WAY_DOWNLOAD
    QString xmpp_service_id;
    SDLM_Status bootSequence_status;
    bool sdlm_xmpp_connected;
#endif
    QString cmaf_package_mgr_id;
    QString cmaf_incoming_sender_id;
    QString cmaf_package_mgr_rx_evt;
    QString cmaf_app_sequencer_id;
    SDLM_Status sdlm_status;
    bool m_isUsb;
    QString m_downloadSource, m_downloadPath;

    eSDLM_Service_Superstate sdlmSuperstate;
    eSDLM_Service_DownloadSubstates sdlmSubstate;

    PlatformVersionParser *m_PtrParsePlarformVersion;
signals:
    void notifyDownloadStatusChanged(const QString &packageId, int status);
    void notifySdlmProgressState(const QString &packageId, const QString &state);
private slots:
    void toto();
    void handleRetryvsCVTTimeout();
    void handleGetConfigPackageDetails();
    void startSWDLMngr();
    QString getDownloadPercentage();
    /**
     * @brief getFailedCVTMessages, returns the list of failed cvt Messages in json string format
     */
    QStringList getFailedCVTMessages();
    QStringList getSDLMServiceDiagnostics();
    void processCVTMsg(QString cvtMsg);
    void notifyNewSWURLMain(QString cvtMsg);
    void handleOTAUpdateStatus(SDLMServiceEnums::SDLM_API_OTA_UPDATED_STATUS);
    void handleUpdateDBData(QString pkgName, QString pkgVersion);
    int reInstallPackage(const QString &pkgName);
    int isDownloadUpdateInProgress(const QString &pkgName);
    int isSDLMServiceReady(void);
#ifdef IB_TWO_WAY_DOWNLOAD
    void toto();
    void connectTimeout();
    QString getSoftwareDownloadStatus();
    QString getBootSequenceStatus();
    void reboot();
#endif
    void close_messageQ();
    void notifyDownloadStatusSlot(const QString &packageId, int status);
    void handleSACStatusSlot(int status, int swdlBootStrapDelay);
    void notifyIPDownloadStatusSlot(QNetworkReply::NetworkError errorCode);
    void notifyRuntimeDownloadStatusSlot(QNetworkReply::NetworkError errorCode);
    void notifySWDlMgrDownloadStatusSlot(QNetworkReply::NetworkError errorCode, QByteArray responseData);
    void notifyVsCVTSlot(const QString &cvtMsg);
    void handleDeploymentModeSlot(int deploymentMode);
    void handleAppInstallationCompleteSlot(int appInstallationStatus);
    void handleWaitingRoomStatusSlot(bool inWaitingRoom);

    /**
     * @brief notifyHDDFormatStartedSlot, slot is invoked when middleware tries to format the hard disk,
     * and it asynchornously destroys all cmaf packages running from HDD and then notifies middleware.
     * @param cvtMsg with imgType as SDLM_HDD_FORMAT_REQUEST
     */
    void notifyHDDFormatStartedSlot(const QString &cvtMsg);
    /**
     * @brief slotNetworkStatusChanged, slot is invoked when system online status changed,
     * and is used to process the failed IP related cvt messages
     * @param isActive
     */
    void slotNetworkStatusChanged(bool isActive);
    /**
     * @brief handleIPDownloadPercentageNotifySlot, slot is invoked when IP download in progress,
     * and it is used to reset the SDLM download waiting timer
     * @param percentage
     */
    void handleIPDownloadPercentageNotifySlot(int percentage);
    void handlePackageSignatureVerificationStatus(const QString &packageId, int status);

private:   ///functions
    // Start-up
#ifdef IB_TWO_WAY_DOWNLOAD
    void buildSendXMPPRegistration(void);
    bool checkRegisterAck(const QString& senderName, const QString& string1, const QString& string2);
    bool check_for_xmpp_connect_status_msg(const QString& senderName, const char *msg, size_t len, bool *isConnectedInOut);
    bool check_for_xmpp_receive_msg(const QString& senderName, const char *msg, size_t len);
    bool check_for_xmpp_bsc_receive_msg(const QString& senderName, const char *msg, size_t len);

#endif
    void startProcessingThreads(void);
    void stopProcessingThreads(void);
    void handleDownloadStatus(QString packageId, int status);
    /**
     * @brief getFailedCVTMessages, returns given package failed cvt message stats in json string format
     * @param packageId
     */
    QString getConstructedFailedCVT(QString packageId);

    // Full run-time.
    bool check_for_cmaf_receive_msg(const QString& senderName, const QString& string1, const char *msg, size_t len);
    bool check_for_internal_msg(const QString& senderName, const char *msg, size_t len);
    void sldm_service_process_substate(eSDLM_Service_Superstate *pSdlmSuperstate,
            eSDLM_Service_DownloadSubstates *pSdlmSubstate,
            char * msg,
            size_t len);
    /**
     * @brief sldm_service_process_hdd_format_state, handles all incoming messages while in STATE_HDD_FORMAT_REQUEST
     */
    void sldm_service_process_hdd_format_state(eSDLM_Service_Superstate *pSdlmSuperstate,
            eSDLM_Service_DownloadSubstates *pSdlmSubstate,
            char * msg,
            size_t len);
    /**
     * @brief sldm_service_process_supported_packages_get_info, handles all incoming messages while in STATE_SUPPORTED_PKGS_GET_INFO
     */
    void sldm_service_process_supported_packages_get_info(eSDLM_Service_Superstate *pSdlmSuperstate,
            eSDLM_Service_DownloadSubstates *pSdlmSubstate,
            char * msg,
            size_t len);
    /**
     * @brief sldm_service_exit_hdd_format_state, used to move from STATE_HDD_FORMAT_REQUEST to
     * STATE_WAIT_FOR_VSCVT state.
     * Notifies middleware process that all HDD packages are stopped now and it can go ahead with HDD format.
     */
    void sldm_service_exit_hdd_format_state(eSDLM_Service_Superstate *pSdlmSuperstate,
            eSDLM_Service_DownloadSubstates *pSdlmSubstate);
    /**
     * @brief sdlm_service_hdd_state_send_get_info_query,
     * It takes the next packageId from listResponseQueue and sends a getInfo query to cmaf.
     * Updates sdlm substate to SUBSTATE_WAITING_APP_GET_INFO
     */
    void sdlm_service_hdd_state_send_get_info_query(eSDLM_Service_DownloadSubstates *pSdlmSubstate);
    /**
     * @brief sdlm_service_supported_pkg_send_get_info_query,
     * It takes the next packageId from listResponseQueue and sends a getInfo query to cmaf.
     * Updates sdlm substate to SUBSTATE_WAITING_APP_GET_INFO
     */
    void sdlm_service_supported_pkg_send_get_info_query(eSDLM_Service_DownloadSubstates *pSdlmSubstate);
    /**
     * @brief sdlm_service_hdd_state_send_destroy,
     * sends a destroy request to cmaf to stop a package running from HDD.
     * Updates sdlm substate to SUBSTATE_WAITING_APP_DESTROY_COMPLETE
     */
    void sdlm_service_hdd_state_send_destroy(eSDLM_Service_DownloadSubstates *pSdlmSubstate);

    void start_response_msg_wait_timer(int waitTimeMS, int maxMsgTries, bool resetRetry);
    void stop_response_msg_wait_timer(void);
    sdlm_stat_t start_sdlm_core(void);
    sdlm_stat_t sdlm_service_check_ver_response(const char * dbus_msg);
    sdlm_stat_t sdlm_service_check_install_response(const char * dbus_msg);
    sdlm_stat_t sdlm_service_check_uninstall_response(const char * dbus_msg);
    /**
      @brief sdlm_service_check_hdd_state_list_response,
       It process all incoming response messages while in SUBSTATE_WAITING_APP_LIST
       Returns SDLM_OK if response message received is for cmaf list query.
       Returns SDLM_FAIL for all other cases.
    */
    sdlm_stat_t sdlm_service_check_hdd_state_list_response(const char * dbus_msg);
    /**
      @brief sdlm_service_check_hdd_state_get_info_response,
       It process all incoming response messages while in SUBSTATE_WAITING_APP_GET_INFO
       [output] destroy_manager -if storage-mode is 'hdd' and status is 'STARTED', output's appropriate
                                 manager to call for destroying the package.
       Returns SDLM_OK if response received is matching with requested packageId
       Returns SDLM_FAIL for all other cases.
    */
    sdlm_stat_t sdlm_service_check_hdd_state_get_info_response(const char * dbus_msg);
    /**
      @brief sdlm_service_check_hdd_state_destroy_response,
       It process all incoming response messages while in SUBSTATE_WAITING_APP_DESTROY_COMPLETE
       Returns SDLM_OK if response received is matching with requested packageId
       Returns SDLM_FAIL for all other cases.
    */
    sdlm_stat_t sdlm_service_check_hdd_state_destroy_response(const char * dbus_msg);
    sdlm_stat_t sdlm_service_check_get_package_info_response(const char * dbus_msg, char **storage_mode);
    void process_msg_response_wait_timeout(void);
    void sdlm_notify_firmware_download_status(SDLM_Status status);
    void process_next_cvt_from_queue(void);
    /* In IVP-DTH, the K-UI and its associated services are treated as CRITICAL Package.
       In Middleware process, vsCVT messages are ordered with all critical vsCVT first and then
       non-critical vsCVT.
       Whenever a critical package is downloaded, DownloadProgressApp is started.
       After all critical packages are downloaded, DownloadProgressApp is destroyed.

       In case of multiple critical vsCVT message processing, DownloadProgressApp is started only
       once and destroyed after processing the last critical vsCVT message.

       In case of upgrade of critical package, DownloadProgressApp is not started as download
       happens in the background and previous version of package would be active.
     */
    void launchDownloadProgressApp();
    void destroyDownloadProgressApp();
    void deleteDownload();
    void deleteInstallerFromHdd();

    /**
     * In case of vcvts messages failed to process in any time will be maintain in
     * one list and try to attempt process again
     */
    void updateFailedCVTsMessageProcessedList();
    void updateDiagnosisData();
    void removeCVTMessageFromFailedList();
    void notifySDLMStatus(int percentage);
    /**
     * @brief getCVTMsgFailedListByProtocol, returns list of failed cvt messages based on protocol
     * @param protocolType, either in MHC or HTTP
     * @param checkMaxAttempts, if true - returns failed cvt messages which are less than MAX retry attemps
     * otherwise returns all failed cvt messages
     */
    QStringList getCVTMsgFailedListByProtocol(const QString &protocolType, bool checkMaxAttempts=false);
    /**
     * @brief processCVTFailedMessages, process the failed cvt messages
     * @param cvtMsgList
     */
    void processCVTFailedMessages(QStringList &cvtMsgList);

    /**
     * @brief triggerPackageSignatureVerification, Trigger package signature verification process with MHC_SDLM_CLIENT
     * @param pkgId_str    : package Id
     * @param pkgUrl_str   : package URL
     */
    void triggerPackageSignatureVerification(const char *pkgId_str, const char *pkgUrl_str);

    /**
     * @brief triggerPackageInstall, Trigger package install with cmaf package managers
     */
    void triggerPackageInstall();

#ifdef IB_TWO_WAY_DOWNLOAD
    void sdlm_notify_led_firmware_download_status(SDLM_Status status);
    void sdlm_notify_boot_sequence_status(SDLM_Status status);
    bool process_xml_query_msg(XMMC_ReceiveMsg &recMsgStruct);
    void send_Inform(void);
    bool buildInformMessage( std::string &xml);
    bool buildParamValueArrayElements(TiXmlElement* ValueElement);
    std::string getRebootReason();
    long getSystemUptime();
    bool _add_chld_node (TiXmlElement *parent, TiXmlElement **child, const char *ename);
    void sendIntentionRebootToIcs();
#endif
private:   ///data
    CiscoIbMSCInterface * m_ibmscInterface;
    CiscoIbHDDInterface * m_ibHDDInterface;
    SDLM_ServiceAdaptor *m_sdlmServiceAdaptor;
    SDLM_ControlAdaptor *m_sdlmControllerAdaptor;
    CiscoIbAuthorizationInterface * m_ibAuthorizationInterface;
    QTimer *m_timer;
    QTimer *m_connectedTimer;
    int msg_try_count;
    int max_msg_tries;
    bool register_ack;
    pthread_t sdlmTidDbusRx;
    pthread_t sdlmTidDbusTx;
    mqd_t mqsdlm_dbusrx;
    mqd_t mqsdlm_dbustx;
    const char *regMsg;
    bool threads_created;
    int m_clientHandle;
    eSDLM_PackageStates m_downloadProgressAppState;
    QString m_downloadProgressAppId;
    //This Queue is used to serialise cvts. We process the cvts one by one and
    //if in between any cvt comes to SDLM service we save it in a queue
    std::queue < QString > cvtsList;

    /* Used in HDD format scenario. It stores cmaf packageId's present in cmaf list response.*/
    std::queue < QString > listResponseQueue;
    QMap <QString, destoryPkgStruct> m_hddPackages; // holds all running hdd packages
    QMap <QString, destoryPkgStruct> m_nonHddUIPackages; // holds running UI packages which are not installed in hdd.
    QStringList m_destroyPkgsList; //holds the all UI's and then services packages going to be destroy
    QString m_packageId; /* used to hold the current packageId which is in processing.*/

    Downloader *m_downloadMgr;
    SWDL_Manager *m_swdlMgr;
    QMap <QString, cvtMsgFailureStruct> m_cvtsMsgProcessFailedList;
    QMultiMap <QString, SDLMDiagnostics> m_cvtsMsgProcessDiagnostics;
    SDLMDiagnostics m_diagnosticsData;
    QTimer *m_retryTimer;
    bool isNetworkActive; //holds the device online status
    QElapsedTimer m_elapsedTimer; //holds the information of elapsed time between two events

    StringMap m_cmafExtPackagesData; //holds get package details
    QMap <QString, QString> m_dbExtPackages; //holds config supported packages list along with version
    QStringList m_supportedPackages; //holds cmaf supported packages list till swdl bootstrap request
    QStringList m_supportedExtPackages; // holds the supported packages has in config
    bool m_pauseVscvtMsgHandling; // holds epg app state. If app is launched, don't process the vscvt msgs.
    bool m_hasVscvtMsgToProcess;
    bool m_downloadToFlash; // holds whether direct flash installaton is enabled. Populated using sdlm.cfg.
    QString m_pkgDownloadPath; // holds the location of the package file to be installed, in factory and IP download scenario.
    /**
     * @brief evaluateDestroyPkgsList, it sets all destroy packages in proper order,
     * initially list contains the all UI packages running from hdd, all UI packages depending on services running from hdd
     * and then all service packages running from hdd
     * @return QStringList
     */
    void evaluateDestroyPkgsList();

    /**
     * @brief getCatogorizedDestroyPkgs, returns the list of hdd packages based on category(package destroy manager)
     * @return QStringList
     */
    QStringList getCatogorizedDestroyPkgs(eSDLM_PackageDestroyManager pkgType);

    /**
     * @brief getPackagesStartsByHDDBlinkService, returns the list of UI packages which are started by service running from hdd
     * @return QStringList
     */
    QStringList getPackagesStartsByHDDService(QString serviceName);

    /**
     * @brief notifyToSWDLMngr, notifies the installation status to SWDL Manager thread
     */
    void notifyToSWDLMngr();

    /**
     * @brief readSdlmCfgFile, function to read the sdlm.cfg configuration file.
     */
     void readSdlmCfgFile(void);
};

/*
 * This structure contains the destroy package information
 * which can holds the destroy package manager type and mimeType of the package
 */
struct destoryPkgStruct
{
    eSDLM_PackageDestroyManager pkgType;
    QString mimeType;

    destoryPkgStruct()
    {
        pkgType = PACKAGE_DESTROY_MANAGER_NONE;
        mimeType = "";
    }
    ~destoryPkgStruct()
    {
    }
};

/*
 * This structure is used to maintain CVT message process failed information,
 * And this information used for attempt to process CVT message again and again till the max attempts reached
 */
struct cvtMsgFailureStruct
{
    QString cvtMsg; // process failed CVT message
    QString protocolType; // cvt message protocol type
    qint16 attemptsCount; // Number of attempts cvtsMsg processed
    eSDLM_Service_Superstate whichSdlmSuperstate; // in which sdlm super state CVT message process failed
    eSDLM_Service_DownloadSubstates whichSdlmSubstate; // in which sdlm sub-state CVT message process failed
    QString downloadStatus; // holds the package download status

    cvtMsgFailureStruct()
    {
        cvtMsg = "";
        protocolType = "";
        attemptsCount = 0;
        whichSdlmSuperstate = STATE_NONE;
        whichSdlmSubstate = SUBSTATE_NONE;
        downloadStatus = "";
    }
    ~cvtMsgFailureStruct()
    {

    }
};
#endif // SDLM_SERVICE_H


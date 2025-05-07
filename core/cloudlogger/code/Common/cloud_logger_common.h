
#ifndef _CLOUD_LOGGER_COMMON
#define _CLOUD_LOGGER_COMMON





/*! @file cloud_logger_client.h
*  @brief  API header file for cloud logger.
*
*  It provides all the exposed data structures and interfaces from cloud logger client.
*/

/*check if the compiler is of C++*/
#ifdef __cplusplus
extern "C" {
#endif

/**
 * @brief COMMAND_FIFO_PATH, FIFO name for sending command to log controller.
 */
#define COMMAND_FIFO_PATH                   ("/fifo/command")

/**
 * @brief RESPONSE_FIFO_PATH, FIFO name for sending response back to MW.
 */
#define RESPONSE_FIFO_PATH                  ("/fifo/response")

#define TRIGGER_REASON_CRASH                ("CRASH")
#define TRIGGER_REASON_HANG                 ("HANG")
#define TRIGGER_REASON_EMM                  ("EMM")
#define TRIGGER_REASON_ERROR_DETECTION      ("SCENARIO")
#define TRIGGER_REASON_PERIODIC             ("PERIODIC")
#define EPGAPP_PROCESS                      ("epgapp")
#define MW_PROCESS                          ("MW")
#define DCTAP_PROCESS                       ("dCTAP")
#define ACTION_VALUE_UPLOAD_CRASH_LOG       ("UPLOAD_CRASH_LOG")
#define ACTION_VALUE_UPLOAD_LOG             ("UPLOAD_LOG")
#define ACTION_VALUE_BACKUP_LOG             ("BACKUP_LOG")
#define ACTION_VALUE_CSDS_CLOUDLOGGING      ("CSDS_CLOUDLOGGING")
#define ACTION_VALUE_CSDS_SESSIONGUARD      ("CSDS_SESSIONGUARD")
#define ACTION_VALUE_EMM_SENDLOG            ("EMM_SENDLOG")
#define ACTION_VALUE_EMM_LOG_CTRL           ("EMM_LOG_CONTROL")
#define ACTION_VALUE_DEVICE_ID              ("DEVICE_ID")
#define ACTION_VALUE_NWM_STATUS             ("NWM_STATUS")
#define ACTION_VALUE_NWM_CONNECTED          (1)

#define KEY_CL_ACTION                       ("ACTION")
#define KEY_CL_PROCESS                      ("PROCESS")
#define KEY_CL_REASON                       ("REASON")
#define KEY_CL_DATA                         ("DATA")
#define KEY_CL_LOG_FOLDER                   ("LOG_FOLDER")
#define KEY_VALUE_PAIR_DELIMITTER           (';')
#define KEY_VALUE_DELIMITTER                ('=')
#define INVALID_FIFO_FD                     (-1)
#define BACKUP_RESPONSE                     ("COMPLETE")
#define PROC_MEMINFO_PATH                   ("/proc/meminfo")
#define PROC_BOX_UPTIME_PATH                ("/proc/uptime")
#define SECONDS_IN_A_DAY                    (24 * 60 * 60)
#define SECONDS_IN_AN_HOUR                  (60 * 60)
#define SECONDS_IN_A_MIN                    (60)
/* Payload size of send log that needs to be signalled in EMM */
#define EMM_SENDLOG_PAYLOAD_SIZE            (5)
/* Minimum Payload size (sub_action_type, time_to_live, logging_enabled)
   of Log Control that needs to be signalled in EMM */
#define EMM_LOG_CTRL_PAYLOD_MIN_SIZE            (6)
/* Maximum Payload size as per CLOUD_LOGGING_EMM_LOG_CONTROL_PARAMS struct fields plus sub_action_type
   of Log Control that needs to be signalled in EMM */
#define EMM_LOG_CTRL_PAYLOD_MAX_SIZE            (23)

/* Payload size of Log Level Control that needs to be signalled in EMM */
#define EMM_LOG_LEVEL_CTRL_PAYLOD_SIZE      (5)
/* Maximum Size of message Used to send SEND LOG EMM message to FIFO */
#define EMM_SENDLOG_MSG_MAX_SIZE            (100)
/* Maximum Size of message Used to send LOG CONTROL EMM message to FIFO */
#define EMM_LOG_CTRL_MSG_MAX_SIZE           (500)
/* Maximum Size of message Used to send NWM status to FIFO */
#define NWM_STATUS_MSG_MAX_SIZE             (64)
/* maximum size of message written into flash related to last emm details */
#define LAST_EMM_DIAG_DETAILS_MAX_SIZE      (128)

/* Cloudlogger mandatory configs */
#define KEY_CL_LOG_ROOT                                     ("LogRoot")
#define KEY_CL_FLASH_ROOT                                   ("FlashRoot")
#define KEY_CL_JOURNAL_SERVICES                             ("JournalServices")
#define KEY_CL_LOG_ROTATION_INTERVAL                        ("LogRotationIntervalSec")
#define KEY_CL_LOG_ROTATION_WAIT_TIME                       ("LogRotationWaitMs")
#define KEY_CL_MAX_LOG_SZ_IN_RAM                            ("MaxLogSzInRAM")
#define KEY_CL_MAX_LOG_SZ_IN_FLASH                          ("MaxLogSzInFlash")
#define KEY_CL_LOG_PUSH_TO_S3_ENABLED                       ("LogPushToS3Enabled")
#define KEY_CL_THRESCHOLD_TO_COMPRESS_LOG                   ("ThresholdToCompressLog")
#define KEY_CL_THRESCHOLD_TO_CLEANUP_LOG                    ("ThresholdToCleanupLogs")
#define KEY_CL_LOG_PUSH_TO_S3_RANDOMIZATION_VALUE           ("LogPushToS3RandomizationValue")
#define KEY_CL_PENDING_LOG_PUSH_TO_S3_RANDOMIZATION_VALUE   ("PendingLogPushToS3RandomizationValue")
#define KEY_CL_LOG_PUSH_TO_S3_RETRY_INTERVAL                ("LogPushToS3RetryInterval")
#define KEY_CL_CSDS_PROJ_OVERRIDE                           ("CsdsProjOverride")


/* Keys used in JSON formatting of the EMM payload */
#define KEY_CL_EMM_SECS_TO_SEND_LOG           ("SecondsToSendLog")
#define KEY_CL_EMM_TIME_TO_LIVE               ("TimeToLive")
#define KEY_CL_EMM_EXPIRY                     ("Expiry")
#define KEY_CL_EMM_LOGGING_ENABLED            ("LoggingEnabled")
#define KEY_CL_EMM_PERIODIC_LOG_PUSH_ENABLED  ("PeriodicLogPushEnabled")
#define KEY_CL_EMM_PERIODIC_LOG_PUSH_INTERVAL ("PeriodicLogPushInterval")
#define KEY_CL_EMM_PERSISTENCE_ENABLED        ("PersistenceEnabled")
#define KEY_CL_EMM_CRASH_REPORT_ENABLED       ("CrashReportEnabled")
#define KEY_CL_EMM_HANG_REPORT_ENABLED        ("HangReportEnabled")
#define KEY_CL_EMM_SCENARIO_REPORT_ENABLED    ("ScenarioReportEnabled")
#define KEY_CL_EMM_SCENARIO_FLAGS             ("ScenarioFlags")
#define KEY_CL_EMM_AUTO_FAIL_DETECT_INTERVAL  ("AutoFailureDetectionInterval")
#define KEY_CL_EMM_TIME_STAMP                 ("EMMTimeStamp")
#define KEY_CL_EMM_IS_VALID                   ("EMMIsValid")

/* CSDS */
#define KEY_CL_CSDS_AWS_REGION                              ("AwsRegion")
#define KEY_CL_CSDS_AWS_S3_BUCKET                           ("AwsS3Bucket")
#define KEY_CL_CSDS_AWS_COGNITO_IDENTITY_POOL_ID            ("AwsCognitoIdentityPoolId")
#define KEY_CL_CSDS_AWS_COGNITO_IDENTITY_PROVIDER_ID        ("AwsCognitoIdentityProviderId")
#define KEY_CL_CSDS_LOG_PUSH_TO_S3_ENABLED                  (KEY_CL_LOG_PUSH_TO_S3_ENABLED)
#define KEY_CL_CSDS_LOG_PUSH_TO_S3_RETRY_INTERVAL           (KEY_CL_LOG_PUSH_TO_S3_RETRY_INTERVAL)
#define KEY_CL_CSDS_LOG_PUSH_TO_S3_RANDOMIZATION_VALUE      (KEY_CL_LOG_PUSH_TO_S3_RANDOMIZATION_VALUE)
#define KEY_CL_CSDS_LOG_CONTROL_CONFIG                      ("LogControlConfig")
#define KEY_CL_CSDS_LOG_DEVICE_ID                           ("DeviceId")
#define KEY_CL_CSDS_ENDPOINTS                               ("endpoints")
#define KEY_CL_CSDS_ENDPOINTS_ARRAY                         ("5")
#define KEY_CL_CSDS_LOGGING_ENABLED                         (KEY_CL_EMM_LOGGING_ENABLED)
#define KEY_CL_CSDS_PERIODIC_LOG_PUSH_ENABLED               (KEY_CL_EMM_PERIODIC_LOG_PUSH_ENABLED)
#define KEY_CL_CSDS_PERIODIC_LOG_PUSH_INTERVAL              (KEY_CL_EMM_PERIODIC_LOG_PUSH_INTERVAL)
#define KEY_CL_CSDS_PERSISTENCE_ENABLED                     (KEY_CL_EMM_PERSISTENCE_ENABLED)
#define KEY_CL_CSDS_CRASH_REPORT_ENABLED                    (KEY_CL_EMM_CRASH_REPORT_ENABLED)
#define KEY_CL_CSDS_HANG_REPORT_ENABLED                     (KEY_CL_EMM_HANG_REPORT_ENABLED)
#define KEY_CL_CSDS_SCENARIO_REPORT_ENABLED                 (KEY_CL_EMM_SCENARIO_REPORT_ENABLED)
#define KEY_CL_CSDS_SCENARIO_FLAGS                          (KEY_CL_EMM_SCENARIO_FLAGS)
#define KEY_CL_CSDS_AUTO_FAIL_DETECT_INTERVAL               (KEY_CL_EMM_AUTO_FAIL_DETECT_INTERVAL)
#define KEY_CL_CSDS_LOG_ROTATION_WAIT_TIME                  (KEY_CL_LOG_ROTATION_WAIT_TIME)


#define KEY_CL_CSDS_LOG_CONTROL_DATA_SZ                                 (8)
#define KEY_CL_CSDS_LOG_CONTROL_PERSISTENCE_ENABLED_IDX                 (0)
#define KEY_CL_CSDS_LOG_CONTROL_CRASH_REPORTING_ENABLED_IDX             (1)
#define KEY_CL_CSDS_LOG_CONTROL_HANG_REPORTING_ENABLED_IDX              (2)
#define KEY_CL_CSDS_LOG_CONTROL_SCENARIO_FAILURE_REPORTING_ENABLED_IDX  (3)
#define KEY_CL_CSDS_LOG_CONTROL_SCENARIO_FLAGS_IDX                      (4)
#define KEY_CL_CSDS_LOG_CONTROL_AUTO_FAILURE_DETECTION_INTERVAL_IDX     (5)

#ifdef __cplusplus /*check if the compiler is of C++*/
}
#endif

#endif /* CLOUD_LOGGER_COMMON */


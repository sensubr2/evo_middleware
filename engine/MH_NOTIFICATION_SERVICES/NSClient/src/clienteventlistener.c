/*****************************************************************************
/*****************************************************************************
*  Copyright (c) 2001  : NDS Ltd
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  NDS Notification Service
*  Task/Module Name    :
*  File Name           :  clienteventlister.c
*  Author              :
*  Originated          :
*
*  Description         :
*
*                      :
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.0  $$Author:     $$Date:   Sept 17 2018   $
*
******************************************************************************/

/*****************************************************************************
 Includes
 ****************************************************************************/
#include <dirent.h>
#include <semaphore.h>
#include <stdint.h>
#include <unistd.h>
#include <signal.h>
#include <sys/stat.h>

/* General includes */
#include "type.h"
#include "systemconfig_common.h"
#include "systemconfig.h"
#include "system_common.h"
#include "systemitc_api.h"
#include "systemutil_thread.h"
#include "ipcutil_msg.h"
#include "ipcutil.h"
#include "diag_log.h"
#include "apiipc.h"
#include "apidev.h"
#include "process.h"
#include "tms_msg_target_ids.h"
#include "ns.h"
#include "clienteventlistener.h"

/*****************************************************************************
 Defines
 ****************************************************************************/
#define NSCLIENT_DBG_DECLARE(x)   DIAG_DECLARE_FUNCTION(x)                               /**<  Macro for diagnostics declaration */

/**Enable following macro
 * ENABLE_NS_LOGS_WITHOUT_DIAG to enable debugs in NS with printf
 */

#ifdef ENABLE_NS_LOGS_WITHOUT_DIAG
#undef DIAG_LOG_FN_ENTRY
#undef DIAG_LOG_FN_EXIT
#undef DIAG_LOG_INFO
#undef DIAG_LOG_MIL
#undef DIAG_LOG_WARN
#undef DIAG_LOG_ERROR
#undef DIAG_LOG_FATAL
#undef DIAG_LOG_PARAMS
#define DIAG_LOG_FN_ENTRY(DIAG_ID)  printf("[ENTRY]F:%s L:%ld\n", __FUNCTION__, __LINE__)
#define DIAG_LOG_FN_EXIT(DIAG_ID, STATUS)   printf("[EXIT]F:%s L:%ld exited with status = 0x%X\n", __FUNCTION__, __LINE__, STATUS)
#define DIAG_LOG_INFO(DIAG_ID, MSG) printf("[INFO]F:%s L:%ld- ", __FUNCTION__, __LINE__); printf MSG; printf("\n")
#define DIAG_LOG_MIL(DIAG_ID, MSG) printf("[MIL]F:%s L:%ld- ", __FUNCTION__, __LINE__); printf MSG; printf("\n")
#define DIAG_LOG_WARN(DIAG_ID, MSG) printf("[WARN]F:%s L:%ld- ", __FUNCTION__, __LINE__); printf MSG; printf("\n")
#define DIAG_LOG_ERROR(DIAG_ID, MSG) printf("[ERROR]F:%s L:%ld- ", __FUNCTION__, __LINE__); printf MSG; printf("\n")
#define DIAG_LOG_FATAL(DIAG_ID, MSG) printf("[FATAL]F:%s L:%ld- ", __FUNCTION__, __LINE__); printf MSG; printf("\n")
#define DIAG_LOG_PARAMS(DIAG_ID, MSG) printf("[PARAMS]F:%s L:%ld- ", __FUNCTION__, __LINE__); printf MSG; printf("\n")
#endif

#define NS_DBG_DECLARE(x)   DIAG_DECLARE_FUNCTION(x)                               /**<  Macro for diagnostics declaration */
#define NS_DBG_PARAM(x)     do {DIAG_LOG_PARAMS(f_ns_logging_id,x);} while (0)   /**<  Macro for Param logging */
#define NS_DBG_INFO(x)      do {DIAG_LOG_INFO(f_ns_logging_id,x);} while (0)     /**<  Macro for Info logging */
#define NS_DBG_WARN(x)      do {DIAG_LOG_WARN(f_ns_logging_id,x);} while (0)     /**<  Macro for warning logging */
#define NS_DBG_ERROR(x)     do {DIAG_LOG_ERROR(f_ns_logging_id,x);} while (0)    /**<  Macro for error logging */
#define NS_DBG_FATAL(x)     do {DIAG_LOG_FATAL(f_ns_logging_id,x);} while (0)    /**<  Macro for fatal error logging */
#define NS_DBG_FN_ENTRY(x)  DIAG_DECLARE_FUNCTION(x); DIAG_LOG_FN_ENTRY(f_ns_logging_id) /**< Macro for function entry logging */
#define NS_DBG_RETURN(x)    do {DIAG_LOG_RETURN(f_ns_logging_id,x);} while (0)   /**<  Macro for return value logging */
#define NS_DBG_FN_EXIT(x)   do {DIAG_LOG_FN_EXIT(f_ns_logging_id,x);} while (0)  /**< Macro for function exit logging */
#define NS_DBG_RESULTS(x)   do {DIAG_LOG_INFO(f_ns_logging_id,x);} while (0)     /**<  Macro for Info logging */

/*****************************************************************************
 Global Variables
 ****************************************************************************/
void NSEventsListener_CB(void *, uint32_t,  uint32_t);

/*****************************************************************************
 Static Variables
 ****************************************************************************/
static NS_MSG_EVENT_LISTENER_H signal_lock_hndl = {0};
static NS_MSG_EVENT_LISTENER_H signal_lost_hndl = {0};
static NS_MSG_EVENT_LISTENER_H service_status_hndl = {0};
static NS_MSG_EVENT_LISTENER_H service_logo_status_hndl = {0};
static NS_MSG_EVENT_LISTENER_H tot_update_hndl = {0};
static NS_MSG_EVENT_LISTENER_H tdt_update_hndl = {0};
static NS_MSG_EVENT_LISTENER_H record_status_hndl = {0};
static NS_MSG_EVENT_LISTENER_H ca_status_hndl = {0};
static NS_MSG_EVENT_LISTENER_H ca_display_msg_hndl = {0};
static NS_MSG_EVENT_LISTENER_H generic_msg_hndl = {0};
static NS_MSG_EVENT_LISTENER_H hdcp_status_hndl = {0};
static NS_MSG_EVENT_LISTENER_H ping_status_hndl = {0};
static NS_MSG_EVENT_LISTENER_H conflict_imminent_tuner_hndl = {0};
static NS_MSG_EVENT_LISTENER_H conflict_imminent_disk_hndl = {0};

static NS_MSG_EVENT_LISTENER_H interactive_status_hndl = {0};
static NS_MSG_EVENT_LISTENER_H mgw_connect_hndl = {0};
static NS_MSG_EVENT_LISTENER_H mgw_client_drm_status_hndl = {0};
static NS_MSG_EVENT_LISTENER_H mgw_client_proximity_status_hndl = {0};
static NS_MSG_EVENT_LISTENER_H mgw_disconnect_hndl = {0};
static NS_MSG_EVENT_LISTENER_H wifi_status_hndl = {0};
static NS_MSG_EVENT_LISTENER_H stream_state_hndl = {0};
#if defined(ALIGN_WITH_OVP) || defined (FEATURE_HMC_NWMGR_SUPPORTED)
static NS_MSG_EVENT_LISTENER_H network_status_hndl = {0};
#endif
#ifdef ALIGN_WITH_OVP
static NS_MSG_EVENT_LISTENER_H nwm_state_update_hndl = {0};
#endif

static NS_MSG_EVENT_LISTENER_H auto_standby_hndl = {0};
#ifdef FEATURE_AUTO_STANDBY_REBOOT
static NS_MSG_EVENT_LISTENER_H f_ce_schedule_reboot_hndl = {0};
#endif
static NS_MSG_EVENT_LISTENER_H bluetooth_pairing_status_hndl = {0};
static NS_MSG_EVENT_LISTENER_H bluetooth_device_discovery_update_hndl = {0};
static NS_MSG_EVENT_LISTENER_H bluetooth_scanning_status_hndl = {0};
static NS_MSG_EVENT_LISTENER_H bluetooth_connect_status_hndl={0};
static NS_MSG_EVENT_LISTENER_H bluetooth_auto_connect_request_hndl={0};
static NS_MSG_EVENT_LISTENER_H bluetooth_disconnect_status_hndl={0};
static NS_MSG_EVENT_LISTENER_H bluetooth_remove_status_hndl={0};
static NS_MSG_EVENT_LISTENER_H signal_quality_status_hndl = {0};
static NS_MSG_EVENT_LISTENER_H rcu_ota_status_hndl = {0};
static NS_MSG_EVENT_LISTENER_H download_snooze_status_hndl = {0};

static NS_MSG_EVENT_LISTENER_H signal_status_hndl = {0};
static NS_MSG_EVENT_LISTENER_H mgw_sys_state_hndl = {0};
static NS_MSG_EVENT_LISTENER_H ibsi_db_status_hndl = {0};
#ifdef ENABLE_THERMAL_SHUTDOWN
static NS_MSG_EVENT_LISTENER_H mgw_thermal_state_hndl = {0};
#endif
static NS_MSG_EVENT_LISTENER_H ca_system_xtv_status_hndl = {0};
#ifdef FEATURE_XTV_TWO_STEP_INIT
static NS_MSG_EVENT_LISTENER_H system_state_hndl = {0};
#endif
static NS_MSG_EVENT_LISTENER_H reminder_hndl = {0};
#if defined(FEATURE_PLUGGABLE_DEVICE) && defined(FEATURE_USB_XTVLITE)
static NS_MSG_EVENT_LISTENER_H storage_disk_status_hndl = {0};
static NS_MSG_EVENT_LISTENER_H disk_conn_status_hndl = {0};
#endif
static NS_MSG_EVENT_LISTENER_H se_status_hndl = {0};

uint8_t f_ns_logging_id;

static NS_MSG_EVENT_LISTENER_H settings_changed_hndl = {0};
static NS_MSG_EVENT_LISTENER_H settings_initialized_hndl = {0};
#ifdef FEATURE_BMAIL
static NS_MSG_EVENT_LISTENER_H bmail_status_hndl = {0};
#endif

#ifdef FEATURE_DCSS_REPROGRAMMING
static NS_MSG_EVENT_LISTENER_H dcss_reprogram_status_hndl = {0};
#endif /*FEATURE_DCSS_REPROGRAMMING*/

#ifdef FEATURE_NETWORK_SCAN
static NS_MSG_EVENT_LISTENER_H network_scan_state_hndl = {0};
#endif /*FEATURE_NETWORK_SCAN*/

#ifdef ENABLE_GENERIC_QR_CODE_ENCODE
static NS_MSG_EVENT_LISTENER_H qr_code_response_hndl = {0};
#endif /* ENABLE_GENERIC_QR_CODE_ENCODE */

#if (defined (FEATURE_CMAF_2_0) && defined (ENABLED_WATER_MARKING_SUPPORT) && defined (CIVOL_WATER_MARKING_USED))
static NS_MSG_EVENT_LISTENER_H f_watermark_event_response_hndl = {0};
#endif

static NS_MSG_EVENT_LISTENER_H ca_system_notification_ca_card_config_hndl = {0};

static NS_MSG_EVENT_LISTENER_H f_new_program_status_hndl = {0};
static NS_MSG_EVENT_LISTENER_H f_provision_status_hndl = {0};

static NS_MSG_EVENT_LISTENER_H f_rtn_status_hndl = {0};

static NS_MSG_EVENT_LISTENER_H f_battery_status_hndl = {0};

static NS_MSG_EVENT_LISTENER_H f_ca_system_personal_bit_hndl = {0};

static NS_MSG_EVENT_LISTENER_H f_tune_to_brodcaster_network = {0};

static NS_MSG_EVENT_LISTENER_H f_vws_event_changed_hndl = {0};

static NS_MSG_EVENT_LISTENER_H f_commercial_icon_info_changed_hndl = {0};

static NS_MSG_EVENT_LISTENER_H f_transient_signal_status_hndl = {0};

/*******************************************************************************
 *  Function Name : RegisterForNSNotifications
 *  Description   : This function registers event listeners from NSCLIENT
 *                  process for MW events. Please note that this is just
 *                  a prototype function registering few event listeners,
 *                  in future this shall be extended for various events.
 *
 *  Parameters    : void
 *  Changes       :
 *  Returns       : void
 ******************************************************************************/
void RegisterForNSNotifications(void)
{
    NS_STATUS status = NS_STATUS_FAILURE;
    NS_DBG_FN_ENTRY("RegisterForNSNotifications");

    status = APINSRegsiterEventListener(TMS_MSG_TARGET_ID_PRESENTATION_STATUS,
                                        NSEventsListener_CB,
                                        0x00,
                                        &stream_state_hndl);
    if(NS_STATUS_OK == status)
    {
        NS_DBG_INFO(("TMS_MSG_TARGET_ID_PRESENTATION_STATUS event listener registered, lost_hndl = 0x%X",
                           stream_state_hndl));
    }
    else
    {
        NS_DBG_ERROR(("APINSRegsiterEventListener failed for TMS_MSG_TARGET_ID_PRESENTATION_STATUS, status = 0x%X",
                            status));
    }

    status = APINSRegsiterEventListener(TMS_MSG_TARGET_ID_PRESENTATION_STATUS_SIGNAL_LOST,
                                        NSEventsListener_CB,
                                        0x00,
                                        &signal_lost_hndl);
    if(NS_STATUS_OK == status)
    {
        NS_DBG_INFO(("SIGNAL_LOST event listener registered, lost_hndl = 0x%X",
                           signal_lost_hndl));
    }
    else
    {
        NS_DBG_ERROR(("APINSRegsiterEventListener failed for SIGNAL_LOST, status = 0x%X",
                            status));
    }

    status = APINSRegsiterEventListener(TMS_MSG_TARGET_ID_PRESENTATION_STATUS_SIGNAL_LOCK,
                                        NSEventsListener_CB,
                                        0x00,
                                        &signal_lock_hndl);
    if(NS_STATUS_OK == status)
    {
        NS_DBG_INFO(("SIGNAL_LOCK event listener registered, lock_hndl = 0x%X",
                           signal_lock_hndl));
    }
    else
    {
        NS_DBG_ERROR(("APINSRegsiterEventListener failed for SIGNAL_LOCK, status = 0x%X",
                            status));
    }

    status = APINSRegsiterEventListener(TMS_MSG_TARGET_ID_SCHEDULE_UPDATE_SERVICE_LIST,
                                        NSEventsListener_CB,
                                        0x00,
                                        &service_status_hndl);
    if(NS_STATUS_OK == status)
    {
        NS_DBG_INFO(("SERVICE_STATUS event listener registered, lock_hndl = 0x%X",
                           service_status_hndl));
    }
    else
    {
        NS_DBG_ERROR(("APINSRegsiterEventListener failed for SERVICE_STATUS, status = 0x%X",
                            status));
    }

    status = APINSRegsiterEventListener(TMS_MSG_TARGET_ID_SCHEDULE_UPDATE_SERVICE_LOGO,
                                    NSEventsListener_CB,
                                    0x00,
                                    &service_logo_status_hndl);
    if(NS_STATUS_OK == status)
    {
        NS_DBG_INFO(("SERVICE_LOGO_STATUS event listener registered, lock_hndl = 0x%X",
                           service_logo_status_hndl));
    }
    else
    {
        NS_DBG_ERROR(("APINSRegsiterEventListener failed for SERVICE_LOGO_STATUS, status = 0x%X",
                            status));
    }

    status = APINSRegsiterEventListener(TMS_MSG_TARGET_ID_TOT_UPDATE,
                                        NSEventsListener_CB,
                                        0x00,
                                        &tot_update_hndl);
    if(NS_STATUS_OK == status)
    {
        NS_DBG_INFO(("TOT_UPDATE event listener registered, tot_update_hndl = 0x%X",
                           tot_update_hndl));
    }
    else
    {
        NS_DBG_ERROR(("APINSRegsiterEventListener failed for TOT_UPDATE, status = 0x%X",
                            status));
    }

    status = APINSRegsiterEventListener(TMS_MSG_TARGET_ID_TDT_UPDATE,
                                        NSEventsListener_CB,
                                        0x00,
                                        &tdt_update_hndl);
    if(NS_STATUS_OK == status)
    {
        NS_DBG_INFO(("TDT_UPDATE event listener registered, tdt_update_hndl = 0x%X",
                           tdt_update_hndl));
    }
    else
    {
        NS_DBG_ERROR(("APINSRegsiterEventListener failed for TDT_UPDATE, status = 0x%X",
                            status));
    }

    status = APINSRegsiterEventListener(TMS_MSG_TARGET_ID_RECORD_STOPPED,
                                        NSEventsListener_CB,
                                        0x00,
                                        &record_status_hndl);
    if(NS_STATUS_OK == status)
    {
        NS_DBG_INFO(("RECORD_STATUS event listener registered, lock_hndl = 0x%X",
                           record_status_hndl));
    }
    else
    {
        NS_DBG_ERROR(("APINSRegsiterEventListener failed for RECORD_STATUS, status = 0x%X",
                            status));
    }

    status = APINSRegsiterEventListener(TMS_MSG_TARGET_ID_CA_STATUS_OSD_MESSAGE,
                                        NSEventsListener_CB,
                                        0x00,
                                        &ca_status_hndl);
    if(NS_STATUS_OK == status)
    {
        NS_DBG_INFO(("CA_STATUS event listener registered, ca_status_hndl = 0x%X",
                           ca_status_hndl));
    }
    else
    {
        NS_DBG_ERROR(("APINSRegsiterEventListener failed for CA_STATUS, status = 0x%X",
                            status));
    }

    status = APINSRegsiterEventListener(TMS_MSG_TARGET_ID_CA_STATUS_DISPLAY_MESSAGE,
                                        NSEventsListener_CB,
                                        0x00,
                                        &ca_display_msg_hndl);
    if(NS_STATUS_OK == status)
    {
        NS_DBG_INFO(("CA_STATUS event listener registered, ca_display_msg_hndl = 0x%X",
                           ca_display_msg_hndl));
    }
    else
    {
        NS_DBG_ERROR(("APINSRegsiterEventListener failed for CA_STATUS, status = 0x%X",
                            status));
    }

    status = APINSRegsiterEventListener(TMS_MSG_TARGET_ID_DEVICE_HDCP_STATUS,
                                        NSEventsListener_CB,
                                        0x00,
                                        &hdcp_status_hndl);
    if(NS_STATUS_OK == status)
    {
        NS_DBG_INFO(("CA_HDCP_STATUS event listener registered, hdcp_status_hndl = 0x%X",
                           hdcp_status_hndl));
    }
    else
    {
        NS_DBG_ERROR(("APINSRegsiterEventListener failed for HDCP_STATUS, status = 0x%X",
                           status));
    }

    status = APINSRegsiterEventListener(TMS_MSG_TARGET_ID_GENERIC_MSG,
                                        NSEventsListener_CB,
                                        0x00,
                                        &generic_msg_hndl);
    if(NS_STATUS_OK == status)
    {
        NS_DBG_INFO(("Generic event listener registered, generic_msg_hndl = 0x%X",
                           generic_msg_hndl));
    }
    else
    {
        NS_DBG_ERROR(("APINSRegsiterEventListener failed for GENERIC_MSG, status = 0x%X",
                            status));
    }

    status = APINSRegsiterEventListener(TMS_MSG_TARGET_ID_DEVICE_PING_STATUS,
                                        NSEventsListener_CB,
                                        0x00,
                                        &ping_status_hndl);
    if(NS_STATUS_OK == status)
    {
        NS_DBG_INFO(("PING_STATUS event listener registered, hdcp_status_hndl = 0x%X",
                           ping_status_hndl));
    }
    else
    {
        NS_DBG_ERROR(("APINSRegsiterEventListener failed for PING_STATUS, status = 0x%X",
                           status));
    }

    status = APINSRegsiterEventListener(TMS_MSG_TARGET_ID_CONFLICT_IMMINENT_TUNER,
                                        NSEventsListener_CB,
                                        0x00,
                                        &conflict_imminent_tuner_hndl);
    if(NS_STATUS_OK == status)
    {
        NS_DBG_INFO(("CONFLICT_IMMINENT_TUNER event listener registered, conflict_imminent_tuner_hndl = 0x%X",
                           conflict_imminent_tuner_hndl));
    }
    else
    {
        NS_DBG_ERROR(("APINSRegsiterEventListener failed for CONFLICT_IMMINENT_TUNER, status = 0x%X",
                            status));
    }


    status = APINSRegsiterEventListener(TMS_MSG_TARGET_ID_CONFLICT_IMMINENT_DISK,
                                        NSEventsListener_CB,
                                        0x00,
                                        &conflict_imminent_disk_hndl);
    if(NS_STATUS_OK == status)
    {
        NS_DBG_INFO(("CONFLICT_IMMINENT_DISK event listener registered, conflict_imminent_disk_hndl = 0x%X",
                           conflict_imminent_disk_hndl));
    }
    else
    {
        NS_DBG_ERROR(("APINSRegsiterEventListener failed for CONFLICT_IMMINENT_DISK, status = 0x%X",
                            status));
    }

    status = APINSRegsiterEventListener(TMS_MSG_TARGET_ID_INTERACTIVE_APP_AVAILABLE,
                                       NSEventsListener_CB,
                                       0x00,
                                       &interactive_status_hndl);
    if(NS_STATUS_OK == status) {
        NS_DBG_INFO(("INTERACTIVE_APP_AVAILABLE event listener registered, interactive_status_hndl = 0x%X",
                           interactive_status_hndl));
    }
    else
    {
        NS_DBG_ERROR(("APINSRegsiterEventListener failed INTERACTIVE_APP_AVAILABLE, status = 0x%X",
                                status));
    }

    status = APINSRegsiterEventListener(TMS_MSG_TARGET_ID_MGW_CLIENT_DRM_STATUS,
                                        NSEventsListener_CB,
                                        0x00,
                                        &mgw_client_drm_status_hndl);
    if(NS_STATUS_OK == status)
    {
        NS_DBG_INFO(("MGW_CLIENT_DRM_STATUS event listener registered, lock_hndl = 0x%X",
                           mgw_client_drm_status_hndl));
    }
    else
    {
        NS_DBG_ERROR(("APINSRegsiterEventListener failed for MGW_CLIENT_DRM_STATUS, status = 0x%X",
                            status));
    }

    status = APINSRegsiterEventListener(TMS_MSG_TARGET_ID_MGW_CLIENT_PROXIMITY_STATUS,
                                        NSEventsListener_CB,
                                        0x00,
                                        &mgw_client_proximity_status_hndl);
    if(NS_STATUS_OK == status)
    {
        NS_DBG_INFO(("MGW_CLIENT_PROXIMITY_STATUS event listener registered, lock_hndl = 0x%X",
                           mgw_client_proximity_status_hndl));
    }
    else
    {
        NS_DBG_ERROR(("APINSRegsiterEventListener failed for MGW_CLIENT_PROXIMITY_STATUS, status = 0x%X",
                            status));
    }

    status = APINSRegsiterEventListener(TMS_MSG_TARGET_ID_MGW_STATUS_CONNECTED,
                                        NSEventsListener_CB,
                                        0x00,
                                        &mgw_connect_hndl);
    if(NS_STATUS_OK == status)
    {
        NS_DBG_INFO(("MGW_CONNECTED event listener registered, lock_hndl = 0x%X",
                           mgw_connect_hndl));
    }
    else
    {
        NS_DBG_ERROR(("APINSRegsiterEventListener failed for MGW_CONNECTED, status = 0x%X",
                            status));
    }

    status = APINSRegsiterEventListener(TMS_MSG_TARGET_ID_MGW_STATUS_DISCONNECTED,
                                        NSEventsListener_CB,
                                        0x00,
                                        &mgw_disconnect_hndl);
    if(NS_STATUS_OK == status)
    {
        NS_DBG_INFO(("MGW_DISCONNECTED event listener registered, lock_hndl = 0x%X",
                           mgw_disconnect_hndl));
    }
    else
    {
        NS_DBG_ERROR(("APINSRegsiterEventListener failed for MGW_DISCONNECTED, status = 0x%X",
                            status));
    }

    status = APINSRegsiterEventListener(TMS_MSG_TARGET_ID_WIFI_STATUS,
                                        NSEventsListener_CB,
                                        0x00,
                                        &wifi_status_hndl);
    if(NS_STATUS_OK == status)
    {
        NS_DBG_INFO(("WIFI_STATUS event listener registered, wifi_status_hndl = 0x%X",
                           wifi_status_hndl));
    }
    else
    {
        NS_DBG_ERROR(("APINSRegsiterEventListener failed for WIFI_STATUS, status = 0x%X",
                            status));
    }
#if defined(ALIGN_WITH_OVP) || defined (FEATURE_HMC_NWMGR_SUPPORTED)
    status = APINSRegsiterEventListener(TMS_MSG_TARGET_ID_NETWORK_STATUS,
                                        NSEventsListener_CB,
                                        0x00,
                                        &network_status_hndl);
    if(NS_STATUS_OK == status)
    {
        NS_DBG_INFO(("NETWORK_STATUS event listener registered, network_status_hndl = 0x%X",
                           network_status_hndl));
    }
    else
    {
        NS_DBG_ERROR(("APINSRegsiterEventListener failed for NETWORK_STATUS, status = 0x%X",
                            status));
    }
#endif
#ifdef ALIGN_WITH_OVP
    status = APINSRegsiterEventListener(TMS_MSG_TARGET_ID_NWM_STATE_UPDATE,
                                        NSEventsListener_CB,
                                        0x00,
                                        &nwm_state_update_hndl);
    if(NS_STATUS_OK == status)
    {
        NS_DBG_INFO(("NETWORK_STATUS event listener registered, nwm_state_update_hndl = 0x%X",
                           nwm_state_update_hndl));
    }
    else
    {
        NS_DBG_ERROR(("APINSRegsiterEventListener failed for NWM_STATE_UPDATE, status = 0x%X",
                            status));
    }
#endif
    status = APINSRegsiterEventListener(TMS_MSG_TARGET_ID_AUTO_STANDBY_EVENTS,
                                        NSEventsListener_CB,
                                        0x00,
                                        &auto_standby_hndl);
    if(NS_STATUS_OK == status)
    {
        NS_DBG_INFO(("AUTO_STANDBY_EVENTS event listener registered, auto_standby_hndl = 0x%X",
                           auto_standby_hndl));
    }
    else
    {
        NS_DBG_ERROR(("APINSRegsiterEventListener failed for AUTO_STANDBY_EVENTS, status = 0x%X",
                            status));
    }

#ifdef FEATURE_AUTO_STANDBY_REBOOT
    status = APINSRegsiterEventListener(TMS_MSG_TARGET_ID_CE_SCHEDULE_REBOOT_CONFIRMATION,
                                        NSEventsListener_CB,
                                        0x00,
                                        &f_ce_schedule_reboot_hndl);
    if(NS_STATUS_OK == status)
    {
        NS_DBG_INFO(("CE_SCHEDULE_REBOOT_CONFIRMATION event listener registered, f_ce_schedule_reboot_hndl = 0x%X",
                           f_ce_schedule_reboot_hndl));
    }
    else
    {
        NS_DBG_ERROR(("APINSRegsiterEventListener failed for CE_SCHEDULE_REBOOT_CONFIRMATION, status = 0x%X",
                            status));
    }
#endif

    status = APINSRegsiterEventListener(TMS_MSG_TARGET_ID_DOWNLOAD_SNOOZE_STATUS,
                                        NSEventsListener_CB,
                                        0x00,
                                        &download_snooze_status_hndl);
    if(NS_STATUS_OK == status)
    {
        NS_DBG_INFO(("DOWNLOAD_SNOOZE_STATUS event listener registered, download_snooze_status_hndl = 0x%X",
                           download_snooze_status_hndl));
    }
    else
    {
        NS_DBG_ERROR(("APINSRegsiterEventListener failed for DOWNLOAD_SNOOZE_STATUS, status = 0x%X",
                            status));
    }

    status = APINSRegsiterEventListener(TMS_MSG_TARGET_ID_BLUETOOTH_PAIRING_STATUS_EVENTS,
                                        NSEventsListener_CB,
                                        0x00,
                                        &bluetooth_pairing_status_hndl);
    if(NS_STATUS_OK == status)
    {
        NS_DBG_INFO(("BLUETOOTH_PAIRING_STATUS_EVENTS event listener registered, bluetooth_pairing_status_hndl = 0x%X",
                           bluetooth_pairing_status_hndl));
    }
    else
    {
        NS_DBG_ERROR(("APINSRegsiterEventListener failed for BLUETOOTH_PAIRING_STATUS_EVENTS, status = 0x%X",
                            status));
    }

    status = APINSRegsiterEventListener(TMS_MSG_TARGET_ID_BLUETOOTH_CONNECTION_STATUS_EVENTS,
                                        NSEventsListener_CB,
                                        0x00,
                                        &bluetooth_connect_status_hndl);
    if(NS_STATUS_OK == status)
    {
        NS_DBG_INFO(("BLUETOOTH_CONNECTION_STATUS_EVENTS event listener registered, bluetooth_connect_status_hndl = 0x%X",
                           bluetooth_connect_status_hndl));
    }
    else
    {
        NS_DBG_ERROR(("APINSRegsiterEventListener failed for BLUETOOTH_CONNECTION_STATUS_EVENTS, status = 0x%X",
                            status));
    }

    status = APINSRegsiterEventListener(TMS_MSG_TARGET_ID_BLUETOOTH_AUTO_CONNECT_REQUEST_EVENTS,
                                        NSEventsListener_CB,
                                        0x00,
                                        &bluetooth_auto_connect_request_hndl);
    if(NS_STATUS_OK == status)
    {
        NS_DBG_INFO(("BLUETOOTH_AUTO_CONNECT_REQUEST_EVENTS event listener registered, bluetooth_auto_connect_request_hndl = 0x%X",
                           bluetooth_auto_connect_request_hndl));
    }
    else
    {
        NS_DBG_ERROR(("APINSRegsiterEventListener failed for BLUETOOTH_AUTO_CONNECT_REQUEST_EVENTS, status = 0x%X",
                            status));
    }

    status = APINSRegsiterEventListener(TMS_MSG_TARGET_ID_BLUETOOTH_DISCONNECTION_STATUS_EVENTS,
                                        NSEventsListener_CB,
                                        0x00,
                                        &bluetooth_disconnect_status_hndl);
    if(NS_STATUS_OK == status)
    {
        NS_DBG_INFO(("BLUETOOTH_DISCONNECTION_STATUS_EVENTS event listener registered, bluetooth_disconnect_status_hndl = 0x%X",
                           bluetooth_disconnect_status_hndl));
    }
    else
    {
        NS_DBG_ERROR(("APINSRegsiterEventListener failed for BLUETOOTH_DISCONNECTION_STATUS_EVENTS, status = 0x%X",
                            status));
    }

    status = APINSRegsiterEventListener(TMS_MSG_TARGET_ID_BLUETOOTH_REMOVE_STATUS_EVENTS,
                                        NSEventsListener_CB,
                                        0x00,
                                        &bluetooth_remove_status_hndl);
    if(NS_STATUS_OK == status)
    {
        NS_DBG_INFO(("BLUETOOTH_REMOVE_STATUS_EVENTS event listener registered, bluetooth_remove_status_hndl = 0x%X",
                           bluetooth_remove_status_hndl));
    }
    else
    {
        NS_DBG_ERROR(("APINSRegsiterEventListener failed for BLUETOOTH_REMOVE_STATUS_EVENTS, status = 0x%X",
                            status));
    }


    status = APINSRegsiterEventListener(TMS_MSG_TARGET_ID_BLUETOOTH_DEVICE_DISCOVERY_UPDATE_EVENTS,
                                        NSEventsListener_CB,
                                        0x00,
                                        &bluetooth_device_discovery_update_hndl);
    if(NS_STATUS_OK == status)
    {
        NS_DBG_INFO(("BLUETOOTH_DEVICE_DISCOVERY_UPDATE event listener registered, bluetooth_device_discovery_update_hndl = 0x%X",
                           bluetooth_device_discovery_update_hndl));
    }
    else
    {
        NS_DBG_ERROR(("APINSRegsiterEventListener failed for BLUETOOTH_DEVICE_DISCOVERY_UPDATE, status = 0x%X",
                            status));
    }

    status = APINSRegsiterEventListener(TMS_MSG_TARGET_ID_BLUETOOTH_SCANNING_STATUS_EVENTS,
                                        NSEventsListener_CB,
                                        0x00,
                                        &bluetooth_scanning_status_hndl);
    if(NS_STATUS_OK == status)
    {
        NS_DBG_INFO(("BLUETOOTH_SCANNING_STATUS_EVENTS event listener registered, bluetooth_scanning_status_hndl = 0x%X",
                           bluetooth_scanning_status_hndl));
    }
    else
    {
        NS_DBG_ERROR(("APINSRegsiterEventListener failed for BLUETOOTH_SCANNING_STATUS_EVENTS, status = 0x%X",
                            status));
    }

    status = APINSRegsiterEventListener(TMS_MSG_TARGET_ID_RCU_OTA_STATUS_EVENTS,
                                        NSEventsListener_CB,
                                        0x00,
                                        &rcu_ota_status_hndl);
    if(NS_STATUS_OK == status)
    {
        NS_DBG_INFO(("RCU_OTA_STATUS_EVENTS event listener registered, rcu_ota_status_hndl = 0x%X",
                           rcu_ota_status_hndl));
    }
    else
    {
        NS_DBG_ERROR(("APINSRegsiterEventListener failed for RCU_OTA_STATUS_EVENTS, status = 0x%X",
                            status));
    }

    status = APINSRegsiterEventListener(TMS_MSG_TARGET_ID_SIGNAL_QUALITY_STATUS,
                                        NSEventsListener_CB,
                                        0x00,
                                        &signal_quality_status_hndl);
    if(NS_STATUS_OK == status)
    {
        NS_DBG_INFO(("SIGNAL_QUALITY_STATUS_EVENTS event listener registered, signal_quality_status_hndl = 0x%X",
                           signal_quality_status_hndl));
    }
    else
    {
        NS_DBG_ERROR(("APINSRegsiterEventListener failed for SIGNAL_QUALITY_STATUS_EVENTS, status = 0x%X",
                            status));
    }

    status = APINSRegsiterEventListener(TMS_MSG_TARGET_ID_SIGNAL_STATUS,
                                        NSEventsListener_CB,
                                        0x00,
                                        &signal_status_hndl);
    if(NS_STATUS_OK == status)
    {
        NS_DBG_INFO(("SIGNAL_STATUS_EVENTS event listener registered, signal_status_hndl = 0x%X",
                           signal_status_hndl));
    }
    else
    {
        NS_DBG_ERROR(("APINSRegsiterEventListener failed for SIGNAL_STATUS_EVENTS, status = 0x%X",
                            status));
    }

    status = APINSRegsiterEventListener(TMS_MSG_TARGET_ID_MGW_STATUS_NVRAM_RESET,
                                        NSEventsListener_CB,
                                        0x00,
                                        &mgw_sys_state_hndl);
    if(NS_STATUS_OK == status)
    {
        NS_DBG_INFO(("MGW_STATUS_NVRAM_RESET event listener registered, mgw_sys_state_hndl = 0x%X",
                           mgw_sys_state_hndl));
    }
    else
    {
        NS_DBG_ERROR(("APINSRegsiterEventListener failed for MGW_STATUS_NVRAM_RESET EVENTS, status = 0x%X",
                            status));
    }

    status = APINSRegsiterEventListener(TMS_MSG_TARGET_ID_MGW_STATUS_HDD_FORMAT,
                                        NSEventsListener_CB,
                                        0x00,
                                        &mgw_sys_state_hndl);
    if(NS_STATUS_OK == status)
    {
        NS_DBG_INFO(("MGW_STATUS_HDD_FORMAT event listener registered, mgw_sys_state_hndl = 0x%X",
                           mgw_sys_state_hndl));
    }
    else
    {
        NS_DBG_ERROR(("APINSRegsiterEventListener failed for MGW_STATUS_HDD_FORMAT EVENT, status = 0x%X",
                            status));
    }

    status = APINSRegsiterEventListener(TMS_MSG_TARGET_ID_IBSI_DB_SCHEDULE_COMPLETED,
                                        NSEventsListener_CB,
                                        0x00,
                                        &ibsi_db_status_hndl);
    if(NS_STATUS_OK == status)
    {
        NS_DBG_INFO(("IBSI_STATUS event listener registered, ibsi_db_status_hndl = 0x%X",
                           ibsi_db_status_hndl));
    }
    else
    {
        NS_DBG_ERROR(("APINSRegsiterEventListener failed for event_STATUS, status = 0x%X",
                            status));
    }

    status = APINSRegsiterEventListener(TMS_MSG_TARGET_ID_IBSI_DB_SCHEDULE_FAILED,
                                        NSEventsListener_CB,
                                        0x00,
                                        &ibsi_db_status_hndl);
    if(NS_STATUS_OK == status)
    {
        NS_DBG_INFO(("IBSI_STATUS event listener registered, ibsi_db_status_hndl = 0x%X",
                           ibsi_db_status_hndl));
    }
    else
    {
        NS_DBG_ERROR(("APINSRegsiterEventListener failed for event_STATUS, status = 0x%X",
                                status));
    }

#ifdef ENABLE_THERMAL_SHUTDOWN
    status = APINSRegsiterEventListener(TMS_MSG_TARGET_ID_THERMAL_STATE,
                                        NSEventsListener_CB,
                                        0x00,
                                        &mgw_thermal_state_hndl);
    if(NS_STATUS_OK == status)
    {
        NS_DBG_INFO(("\n\n TMS_MSG_TARGET_ID_THERMAL_STATE event listener registered, mgw_sys_state_hndl = 0x%X",
                           mgw_thermal_state_hndl));
    }
    else
    {
        NS_DBG_ERROR(("APINSRegsiterEventListener failed for TMS_MSG_TARGET_ID_THERMAL_STATE status = 0x%X",
                            status));
    }
#endif /*ENABLE_THERMAL_SHUTDOWN*/

    status = APINSRegsiterEventListener(TMS_MSG_TARGET_ID_CA_SYSTEM_XTV_SUBSCRIPTION_BIT_MODIFIED,
                                        NSEventsListener_CB,
                                        0x00,
                                        &ca_system_xtv_status_hndl);
    if(NS_STATUS_OK == status)
    {
        NS_DBG_INFO(("CA_SYSTEM_STATUS event listener registered, signal_status_hndl = 0x%X",
                           ca_system_xtv_status_hndl));
    }
    else
    {
        NS_DBG_ERROR(("APINSRegsiterEventListener failed for CA_SYSTEM_STATUS, status = 0x%X",
                            status));
    }

    status = APINSRegsiterEventListener(TMS_MSG_TARGET_ID_CA_SYSTEM_NOTIFICATION_PERSONAL_BIT_MODIFIED,
                                        NSEventsListener_CB,
                                        0x00,
                                        &f_ca_system_personal_bit_hndl);
    if(NS_STATUS_OK == status)
    {
         NS_DBG_INFO(("CA_SYSTEM_STATUS event listener registered, signal_status_hndl = 0x%X",
        f_ca_system_personal_bit_hndl));
    }
    else
    {
         NS_DBG_ERROR(("APINSRegsiterEventListener failed for CA_SYSTEM_STATUS, status = 0x%X",
         status));
    }
#ifdef FEATURE_XTV_TWO_STEP_INIT
    status = APINSRegsiterEventListener(TMS_MSG_TARGET_ID_SYSTEM_STATE,
                                        NSEventsListener_CB,
                                        0x00,
                                        &system_state_hndl);
    if(NS_STATUS_OK == status)
    {
        NS_DBG_INFO(("\n\n TMS_MSG_TARGET_ID_SYSTEM_STATE event listener registered, system_state_hndl = 0x%X",
                           system_state_hndl));
    }
    else
    {
        NS_DBG_ERROR(("APINSRegsiterEventListener failed for TMS_MSG_TARGET_ID_SYSTEM_STATE status = 0x%X",
                            status));
    }
#endif /* FEATURE_XTV_TWO_STEP_INIT */

    status = APINSRegsiterEventListener(TMS_MSG_TARGET_ID_REMINDER,
                                        NSEventsListener_CB,
                                        0x00,
                                        &reminder_hndl);
    if(NS_STATUS_OK == status)
    {
        NS_DBG_INFO(("TMS_MSG_TARGET_ID_REMINDER event listener registered, reminder_hndl = 0x%X",
                           reminder_hndl));
    }
    else
    {
        NS_DBG_ERROR(("APINSRegsiterEventListener failed for TMS_MSG_TARGET_ID_REMINDER, status = 0x%X",
                            status));
    }

#if defined(FEATURE_PLUGGABLE_DEVICE) && defined(FEATURE_USB_XTVLITE)
    status = APINSRegsiterEventListener(TMS_MSG_TARGET_ID_DEVICE_CONNECTION_STATUS,
                                        NSEventsListener_CB,
                                        0x00,
                                        &disk_conn_status_hndl);
    if(NS_STATUS_OK == status)
    {
        NS_DBG_INFO(("TMS_MSG_TARGET_ID_DEVICE_CONNECTION_STATUS event listener registered, reminder_hndl = 0x%X",
                           disk_conn_status_hndl));
    }
    else
    {
        NS_DBG_ERROR(("APINSRegsiterEventListener failed for TMS_MSG_TARGET_ID_DEVICE_CONNECTION_STATUS, status = 0x%X",
                            status));
    }

    status = APINSRegsiterEventListener(TMS_MSG_TARGET_ID_DISK_STATUS,
                                        NSEventsListener_CB,
                                        0x00,
                                        &storage_disk_status_hndl);
    if(NS_STATUS_OK == status)
    {
        NS_DBG_INFO(("TMS_MSG_TARGET_ID_DISK_STATUS event listener registered, reminder_hndl = 0x%X",
                           storage_disk_status_hndl));
    }
    else
    {
        NS_DBG_ERROR(("APINSRegsiterEventListener failed for TMS_MSG_TARGET_ID_DISK_STATUS, status = 0x%X",
                            status));
    }
#endif
    status = APINSRegsiterEventListener(TMS_MSG_TARGET_ID_SE_STATUS,
                                        NSEventsListener_CB,
                                        0x00,
                                        &se_status_hndl);
    if(NS_STATUS_OK == status)
    {
        NS_DBG_INFO(("SE_STATUS event listener registered, se_status_hndl = 0x%X",
                           se_status_hndl));
    }
    else
    {
        NS_DBG_ERROR(("APINSRegsiterEventListener failed for SE_STATUS, status = 0x%X",
                            status));
    }

    status = APINSRegsiterEventListener(TMS_MSG_TARGET_ID_SETTINGS_CHANGED_EVENT,
                                        NSEventsListener_CB,
                                        0x00,
                                        &settings_changed_hndl);

    if(NS_STATUS_OK == status)
     {
         NS_DBG_INFO(("TMS_MSG_TARGET_ID_SETTINGS_CHANGED_EVENT event listener registered, settings_changed_hndl = 0x%X",
                            settings_changed_hndl));
     }
     else
     {
         NS_DBG_ERROR(("APINSRegsiterEventListener failed for TMS_MSG_TARGET_ID_SETTINGS_CHANGED_EVENT, status = 0x%X",
                             status));
     }

    status = APINSRegsiterEventListener(TMS_MSG_TARGET_ID_SETTINGS_INITIALIZED_NOTIFY_EVENT,
                                        NSEventsListener_CB,
                                        0x00,
                                        &settings_initialized_hndl);

    if(NS_STATUS_OK == status)
     {
         NS_DBG_INFO(("TMS_MSG_TARGET_ID_SETTINGS_INITIALIZED_NOTIFY_EVENT event listener registered, settings_initialized_hndl = 0x%X",
                            settings_initialized_hndl));
     }
     else
     {
         NS_DBG_ERROR(("APINSRegsiterEventListener failed for TMS_MSG_TARGET_ID_SETTINGS_INITIALIZED_NOTIFY_EVENT, status = 0x%X",
                             status));
     }

#ifdef FEATURE_BMAIL
         status = APINSRegsiterEventListener(TMS_MSG_TARGET_ID_BMAIL_STATUS,
                                             NSEventsListener_CB,
                                             0x00,
                                             &bmail_status_hndl);
         if(NS_STATUS_OK == status)
         {
             NS_DBG_INFO(("TMS_MSG_TARGET_ID_BMAIL_STATUS event listener registered, bmail_status_hndl = 0x%X",
                                bmail_status_hndl));
         }
         else
         {
             NS_DBG_ERROR(("APINSRegsiterEventListener failed for TMS_MSG_TARGET_ID_BMAIL_STATUS, status = 0x%X",
                                 status));
         }
#endif

#ifdef FEATURE_DCSS_REPROGRAMMING
         status = APINSRegsiterEventListener(TMS_MSG_TARGET_ID_DCSS_REPROGRAM_STATUS,
                                             NSEventsListener_CB,
                                             0x00,
                                             &dcss_reprogram_status_hndl);
         if(NS_STATUS_OK == status)
         {
             NS_DBG_INFO(("TMS_MSG_TARGET_ID_DCSS_REPROGRAM_STATUS event listener registered, dcss_reprogram_status_hndl = 0x%X",
                                dcss_reprogram_status_hndl));
         }
         else
         {
             NS_DBG_ERROR(("APINSRegsiterEventListener failed for TMS_MSG_TARGET_ID_DCSS_REPROGRAM_STATUS, status = 0x%X",
                                 status));
         }
#endif /*FEATURE_DCSS_REPROGRAMMING*/

#ifdef FEATURE_NETWORK_SCAN
        status = APINSRegsiterEventListener(TMS_MSG_TARGET_ID_NETWORK_SCAN_STATE,
                                             NSEventsListener_CB,
                                             0x00,
                                             &network_scan_state_hndl);
         if(NS_STATUS_OK == status)
         {
             NS_DBG_INFO(("TMS_MSG_TARGET_ID_NETWORK_SCAN_STATE event listener registered, network_scan_state_hndl = 0x%X",
                                network_scan_state_hndl));
         }
         else
         {
             NS_DBG_ERROR(("APINSRegsiterEventListener failed for TMS_MSG_TARGET_ID_NETWORK_SCAN_STATE, status = 0x%X",
                                 status));
         }
#endif /*FEATURE_NETWORK_SCAN*/

        status = APINSRegsiterEventListener(TMS_MSG_TARGET_ID_CA_SYSTEM_NOTIFICATION_CA_CARD_CONFIG_EX,
                                            NSEventsListener_CB,
                                            0x00,
                                            &ca_system_notification_ca_card_config_hndl);
        if(NS_STATUS_OK == status)
        {
            NS_DBG_INFO(("TMS_MSG_TARGET_ID_CA_SYSTEM_NOTIFICATION_CA_CARD_CONFIG_EX event listener registered, signal_status_hndl = 0x%X",
                               ca_system_notification_ca_card_config_hndl));
        }
        else
        {
            NS_DBG_ERROR(("APINSRegsiterEventListener failed for TMS_MSG_TARGET_ID_CA_SYSTEM_NOTIFICATION_CA_CARD_CONFIG_EX, status = 0x%X",
                                status));
        }

        status = APINSRegsiterEventListener(TMS_MSG_TARGET_ID_PRESENTATION_STATUS_NEW_PROGRAM,
                                            NSEventsListener_CB,
                                            0x00,
                                            &f_new_program_status_hndl);
        if(NS_STATUS_OK == status)
        {
            NS_DBG_INFO(("TMS_MSG_TARGET_ID_PRESENTATION_STATUS_NEW_PROGRAM event listener registered, f_new_program_status_hndl = 0x%X",
                               f_new_program_status_hndl));
        }
        else
        {
            NS_DBG_ERROR(("APINSRegsiterEventListener failed for TMS_MSG_TARGET_ID_PRESENTATION_STATUS_NEW_PROGRAM, status = 0x%X",
                                status));
        }

    status = APINSRegsiterEventListener(TMS_MSG_TARGET_ID_PROVISION_STATUS,
                                        NSEventsListener_CB,
                                        0x00,
                                        &f_provision_status_hndl);
    if(NS_STATUS_OK == status)
    {
        NS_DBG_INFO(("TMS_MSG_TARGET_ID_PROVISION_STATUS event listener registered, f_provision_status_hndl = 0x%X",
                           f_provision_status_hndl));
    }
    else
    {
        NS_DBG_ERROR(("APINSRegsiterEventListener failed for TMS_MSG_TARGET_ID_PROVISION_STATUS, status = 0x%X",
                            status));
    }

    status = APINSRegsiterEventListener(TMS_MSG_TARGET_ID_CUSTOMER_INFO_CHANGED,
                                        NSEventsListener_CB,
                                        0x00,
                                        &f_rtn_status_hndl);
    if(NS_STATUS_OK == status)
    {
        NS_DBG_INFO(("TMS_MSG_TARGET_ID_CUSTOMER_INFO_CHANGED event listener registered, f_rtn_status_hndl = 0x%X",
                           f_rtn_status_hndl));
    }
    else
    {
        NS_DBG_ERROR(("APINSRegsiterEventListener failed for TMS_MSG_TARGET_ID_CUSTOMER_INFO_CHANGED, status = 0x%X",
                            status));
    }

    status = APINSRegsiterEventListener(TMS_MSG_TARGET_ID_BATTERY_STATUS,
                                        NSEventsListener_CB,
                                        0x00,
                                        &f_battery_status_hndl);
    if(NS_STATUS_OK == status)
    {
        NS_DBG_INFO(("TMS_MSG_TARGET_ID_BATTERY_STATUS event listener registered, f_battery_status_hndl = 0x%X",
                           f_battery_status_hndl));
    }
    else
    {
        NS_DBG_ERROR(("APINSRegsiterEventListener failed for TMS_MSG_TARGET_ID_BATTERY_STATUS, status = 0x%X",
                            status));
    }

    status = APINSRegsiterEventListener(TMS_MSG_TARGET_ID_TUNE_TO_BRODCASTER_NETWORK,
                                        NSEventsListener_CB,
                                        0x00,
                                        &f_tune_to_brodcaster_network);
    if(NS_STATUS_OK == status)
    {
        NS_DBG_INFO(("TMS_MSG_TARGET_ID_TUNE_TO_BRODCASTER_NETWORK event listener registered, f_tune_to_brodcaster_network = 0x%X",
                           f_tune_to_brodcaster_network));
    }
    else
    {
        NS_DBG_ERROR(("APINSRegsiterEventListener failed for TMS_MSG_TARGET_ID_TUNE_TO_BRODCASTER_NETWORK, status = 0x%X",
                            status));
    }

#ifdef ENABLE_GENERIC_QR_CODE_ENCODE

    status = APINSRegsiterEventListener(TMS_MSG_TARGET_ID_QR_CODE_RESPONSE_STATUS,
                                         NSEventsListener_CB,
                                         0x00,
                                         &qr_code_response_hndl);
     if(NS_STATUS_OK == status)
     {
         NS_DBG_INFO(("TMS_MSG_TARGET_ID_QR_CODE_RESPONSE_STATUS event listener registered, qr_code_response_hndl = 0x%X",
                            qr_code_response_hndl));
     }
     else
     {
         NS_DBG_ERROR(("APINSRegsiterEventListener failed for TMS_MSG_TARGET_ID_QR_CODE_RESPONSE_STATUS, status = 0x%X",
                             status));
     }

#endif /* ENABLE_GENERIC_QR_CODE_ENCODE */

#if (defined (FEATURE_CMAF_2_0) && defined (ENABLED_WATER_MARKING_SUPPORT) && defined (CIVOL_WATER_MARKING_USED))
    status = APINSRegsiterEventListener(TMS_MSG_TARGET_ID_WATERMARK_EVENTS,
                                        NSEventsListener_CB,
                                        0x00,
                                        &f_watermark_event_response_hndl);
     if (NS_STATUS_OK == status)
     {
         NS_DBG_INFO(("TMS_MSG_TARGET_ID_WATERMARK_EVENTS event listener registered, f_watermark_event_response_hndl = 0x%X",
            f_watermark_event_response_hndl));
     }
     else
     {
         NS_DBG_ERROR(("APINSRegsiterEventListener failed for TMS_MSG_TARGET_ID_WATERMARK_EVENTS, status = 0x%X", status));
     }
#endif

    status = APINSRegsiterEventListener(TMS_MSG_TARGET_ID_VWS_EVENT_CHANGED,
                                        NSEventsListener_CB,
                                        0x00,
                                        &f_vws_event_changed_hndl);
    if(NS_STATUS_OK == status)
    {
        NS_DBG_INFO(("TMS_MSG_TARGET_ID_VWS_EVENT_CHANGED event listener registered, f_vws_event_changed_hndl = 0x%X",
                           f_vws_event_changed_hndl));
    }
    else
    {
        NS_DBG_ERROR(("APINSRegsiterEventListener failed for TMS_MSG_TARGET_ID_VWS_EVENT_CHANGED, status = 0x%X",
                            status));
    }

    status = APINSRegsiterEventListener(TMS_MSG_TARGET_ID_COMMERCIAL_ICON_INFO_CHANGED,
                                        NSEventsListener_CB,
                                        0x00,
                                        &f_commercial_icon_info_changed_hndl);
    if(NS_STATUS_OK == status)
    {
        NS_DBG_INFO(("TMS_MSG_TARGET_ID_COMMERCIAL_ICON_INFO_CHANGED event listener registered, f_commercial_icon_info_changed_hndl = 0x%X",
                           f_commercial_icon_info_changed_hndl));
    }
    else
    {
        NS_DBG_ERROR(("APINSRegsiterEventListener failed for TMS_MSG_TARGET_ID_COMMERCIAL_ICON_INFO_CHANGED, status = 0x%X",
                            status));
    }

     status = APINSRegsiterEventListener(TMS_MSG_TARGET_ID_PRESENTATION_STATUS_TRANSIENT_SIGNAL_LOST,
                                        NSEventsListener_CB,
                                        0x00,
                                        &f_transient_signal_status_hndl);
    if(NS_STATUS_OK == status)
    {
        NS_DBG_INFO(("TMS_MSG_TARGET_ID_TRANSIENT_SIGNAL_STATUS event listener registered, f_transient_signal_status_hndl = 0x%X",
                           f_transient_signal_status_hndl));
    }
    else
    {
        NS_DBG_ERROR(("APINSRegsiterEventListener failed for TMS_MSG_TARGET_ID_TRANSIENT_SIGNAL_STATUS, status = 0x%X",
                            status));
    }

    NS_DBG_FN_EXIT(0);
    return;
}

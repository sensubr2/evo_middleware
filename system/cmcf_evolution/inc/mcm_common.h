/*
    Copyright (c) NDS Limited 2005

    P R O P R I E T A R Y  & C O N F I D E N T I A L

    The copyright of this code and related documentation together with
    any other associated intellectual property rights are vested in
    NDS Limited and may not be used except in accordance with the terms
    of the licence that you have entered into with NDS Limited.
    Use of this material without an express licence from NDS Limited
    shall be an infringement of copyright and any other intellectual
    property rights that may be incorporated with this material.
*/


#ifndef MCM_COMMON_H_
#define MCM_COMMON_H_

#include <stdint.h>
#include "system_common.h"

#ifdef __cplusplus
extern "C" {
#endif

#define MCM_COMMON_ID   (1)

/** @cond PUBLIC_API */

/**
 * @addtogroup MCM_MEDIACONN
 * @{
 */
#define MCM_MEDIACONN_STATUS_OK                         (SYSTEM_MAKE_COMPONENT_STATUS(MCM_COMP_ID, MCM_COMMON_ID, SEVERITY_NONE,   0)) /*!< @brief Success status for MCM_MEDIACONN API */
#define MCM_MEDIACONN_STATUS_ERROR                      (SYSTEM_MAKE_COMPONENT_STATUS(MCM_COMP_ID, MCM_COMMON_ID, SEVERITY_SEVERE, 1)) /*!< @brief Failure status for MCM_MEDIACONN API */
#define MCM_MEDIACONN_STATUS_NOT_SUPPORTED              (SYSTEM_MAKE_COMPONENT_STATUS(MCM_COMP_ID, MCM_COMMON_ID, SEVERITY_SEVERE, 2)) /*!< @brief Not Supported status for MCM_MEDIACONN API*/

typedef     uint32_t    MCM_MEDIACONN_HANDLE;           /*!< @brief Media Connection handle. @sa MCM_MEDIACONN_HANDLE_INVALID */
typedef     uint32_t    MCM_MEDIACONN_STATE;            /*!< @brief Media Connection state. @sa MCM_MEDIACONN_STATE_PREPARED and related defines */
typedef     uint32_t    MCM_MEDIACONN_SESSION;          /*!< @brief MCM session handle. @sa #MCM_MEDIACONN_OpenSession */
typedef     uint32_t    MCM_MEDIACONN_TYPE;             /*!< @brief MCM Media Connection type. Live, Record, etc. */
typedef     uint32_t    MCM_MEDIACONN_ACTIVITY_TYPE;    /*!< @brief MCM Media Connection current activity. Prepare, Free etc. */

typedef     uint32_t    MCM_MEDIACONN_OPEN_STATE;       /*!< @brief Stores how complete the create operation is */
typedef     uint32_t    MCM_MEDIACONN_PREPARE_STATE;    /*!< @brief Stores how complete the prepare operation is */
typedef     uint32_t    MCM_MEDIACONN_RUN_STATE;        /*!< @brief Stores how complete the run operation is */

#define MCM_MEDIACONN_STATE_MASK                        ((uint32_t)0x000000ff)          /*!< @brief Mask for the super-state of the media connection. */
#define MCM_MEDIACONN_STATE_SUBSTATE_MASK               ((uint32_t)0x0000ff00)          /*!< @brief Mask for the sub-state of the media connection. */
#define MCM_MEDIACONN_STATE_IS_ACTIVE                   ((uint32_t)0x10000000)          /*!< @brief Indicator that activities are performed in this state. */

#define MCM_MEDIACONN_STATE_BASE                        ((uint32_t)0x00000001)          /*!< @brief Basic media connection super-state. */
#define MCM_MEDIACONN_STATE_PREPARE                     ((uint32_t)0x00000002)          /*!< @brief Prepare super-state. */
#define MCM_MEDIACONN_STATE_RUN                         ((uint32_t)0x00000003)          /*!< @brief Run super-state. */
#define MCM_MEDIACONN_STATE_STOP                        ((uint32_t)0x00000004)          /*!< @brief Stop super-state. */
#define MCM_MEDIACONN_STATE_FREE                        ((uint32_t)0x00000005)          /*!< @brief Free super-state. */

/* Basic sub-states. */
#define MCM_MEDIACONN_STATE_INITIAL                     (MCM_MEDIACONN_STATE_BASE + \
                                                         (uint32_t)0x00000100)          /*!< @brief Media Connection initial state */
#define MCM_MEDIACONN_STATE_OPENED                      (MCM_MEDIACONN_STATE_BASE + \
                                                         (uint32_t)0x00000200)          /*!< @brief Media Connection devices are now open */
#define MCM_MEDIACONN_STATE_CLOSED                      (MCM_MEDIACONN_STATE_BASE + \
                                                         (uint32_t)0x00000300)          /*!< @brief Media Connection has been closed  */
#define MCM_MEDIACONN_STATE_PENDING                     (MCM_MEDIACONN_STATE_BASE + \
                                                         (uint32_t)0x00000400)          /*!< @brief Media Connection is pending - some required devices are in use */
#define MCM_MEDIACONN_STATE_FAILED                      (MCM_MEDIACONN_STATE_BASE + \
                                                         (uint32_t)0x00000600)          /*!< @brief Media Connection is failed - prepare stage went wrong */
/* Prepare sub-states. */
#define MCM_MEDIACONN_STATE_PREPARING                   (MCM_MEDIACONN_STATE_PREPARE + \
                                                         MCM_MEDIACONN_STATE_IS_ACTIVE + \
                                                         (uint32_t)0x00000100)          /*!< @brief Media Connection is preparing */
#define MCM_MEDIACONN_STATE_PREPARING_PEND              (MCM_MEDIACONN_STATE_PREPARE + \
                                                         MCM_MEDIACONN_STATE_IS_ACTIVE + \
                                                         (uint32_t)0x00000200)          /*!< @brief Media Connection is preparing a previously pended activity */
#define MCM_MEDIACONN_STATE_PREPARING_AUTORESTART       (MCM_MEDIACONN_STATE_PREPARE + \
                                                         MCM_MEDIACONN_STATE_IS_ACTIVE + \
                                                         (uint32_t)0x00000300)          /*!< @brief Media Connection is preparing a previously suspended media connection */
#define MCM_MEDIACONN_STATE_PENDING_AUTORESTART         (MCM_MEDIACONN_STATE_BASE + \
                                                         (uint32_t)0x00000500)          /*!< @brief Media Connection is pending during an autorestart */
#define MCM_MEDIACONN_STATE_PREPARING_PEND_AUTORESTART  (MCM_MEDIACONN_STATE_PREPARE + \
                                                         MCM_MEDIACONN_STATE_IS_ACTIVE + \
                                                         (uint32_t)0x00000400)          /*!< @brief Media Connection is preparing a previously pended autorestart activity */
#define MCM_MEDIACONN_STATE_PREPARING_AUTORESTART_STOPPED       (MCM_MEDIACONN_STATE_PREPARE + \
                                                         MCM_MEDIACONN_STATE_IS_ACTIVE + \
                                                         (uint32_t)0x00000500)          /*!< @brief Media Connection is stopping after recovery (preparing->stopped) */
#define MCM_MEDIACONN_STATE_PENDING_RETRY               (MCM_MEDIACONN_STATE_PREPARE + \
                                                         (uint32_t)0x00000700)          /*!< @brief Media Connection is pending and waiting retry timeout */

#define MCM_MEDIACONN_STATE_PREPARED                    (MCM_MEDIACONN_STATE_PREPARE + \
                                                         (uint32_t)0x00000600)          /*!< @brief Media Connection has been prepared: all devices have been assigned and initialised */
/* Run sub-states. */
#define MCM_MEDIACONN_STATE_STARTING                    (MCM_MEDIACONN_STATE_RUN + \
                                                         MCM_MEDIACONN_STATE_IS_ACTIVE + \
                                                         (uint32_t)0x00000100)          /*!< @brief Media Connection is now in process of starting to run */
#define MCM_MEDIACONN_STATE_RUNNING                     (MCM_MEDIACONN_STATE_RUN + \
                                                         (uint32_t)0x00000200)          /*!< @brief Media Connection is now running: all devices are running */
/* Stop sub-states. */
#define MCM_MEDIACONN_STATE_STOPPING                    (MCM_MEDIACONN_STATE_STOP + \
                                                         MCM_MEDIACONN_STATE_IS_ACTIVE + \
                                                         (uint32_t)0x00000100)          /*!< @brief Media Connection is stopping */
#define MCM_MEDIACONN_STATE_SUSPENDING                  (MCM_MEDIACONN_STATE_STOP + \
                                                         MCM_MEDIACONN_STATE_IS_ACTIVE + \
                                                         (uint32_t)0x00000200)          /*!< @brief Media Connection streaming to destination is suspending */
#define MCM_MEDIACONN_STATE_SUSPENDING_AUTORESTART      (MCM_MEDIACONN_STATE_STOP + \
                                                         MCM_MEDIACONN_STATE_IS_ACTIVE + \
                                                         (uint32_t)0x00000300)          /*!< @brief Media Connection streaming to destination is suspending */
#define MCM_MEDIACONN_STATE_STOPPED                     (MCM_MEDIACONN_STATE_STOP + \
                                                         (uint32_t)0x00000100)          /*!< @brief Media Connection has been stopped - functionally identical to prepared state */
#define MCM_MEDIACONN_STATE_SUSPENDED                   (MCM_MEDIACONN_STATE_STOP + \
                                                         (uint32_t)0x00000200)          /*!< @brief Media Connection streaming to destination is suspended (loss of signal) */
#define MCM_MEDIACONN_STATE_SUSPENDED_AUTORESTART       (MCM_MEDIACONN_STATE_STOP + \
                                                         (uint32_t)0x00000300)          /*!< @brief Media Connection streaming to destination is suspended (loss of signal) */
/* Free sub-states. */
#define MCM_MEDIACONN_STATE_FREEING                     (MCM_MEDIACONN_STATE_FREE + \
                                                         MCM_MEDIACONN_STATE_IS_ACTIVE + \
                                                         (uint32_t)0x00000100)          /*!< @brief Media Connection is freeing all devices */
#define MCM_MEDIACONN_STATE_FREEING_TO_PENDING           (MCM_MEDIACONN_STATE_FREE + \
                                                         MCM_MEDIACONN_STATE_IS_ACTIVE + \
                                                         (uint32_t)0x00000200)          /*!< @brief Media Connection is freeing because tuner lock has been lost */
#define MCM_MEDIACONN_STATE_FREEING_AUTORESTART         (MCM_MEDIACONN_STATE_FREE + \
                                                         MCM_MEDIACONN_STATE_IS_ACTIVE + \
                                                         (uint32_t)0x00000300)          /*!< @brief Media Connection is freeing all devices */
#define MCM_MEDIACONN_STATE_FREEING_AUTORESTART_STOPPED         (MCM_MEDIACONN_STATE_FREE + \
                                                         MCM_MEDIACONN_STATE_IS_ACTIVE + \
                                                         (uint32_t)0x00000400)          /*!< @brief Media Connection is stopping after recovery (freeing->preparing->stopped)*/
#define MCM_MEDIACONN_STATE_FREED                       (MCM_MEDIACONN_STATE_FREE + \
                                                         (uint32_t)0x00000500)          /*!< @brief Media Connection has been freed - functionally identical to opened */
#define MCM_MEDIACONN_STATE_FREEING_AUTORESTART_FAILED   (MCM_MEDIACONN_STATE_FREE + \
                                                          MCM_MEDIACONN_STATE_IS_ACTIVE + \
                                                          (uint32_t)0x00000600)          /*!< @brief Media Connection is freeing all devices and waiting retry timeout (freeing->wait retry timeout ->preparing->running)*/

#define MCM_MEDIACONN_TYPE_BASE                         ((uint32_t)0x00000000)
#define MCM_MEDIACONN_TYPE_TRANSCODE_TO_HTTP            ((uint32_t)0x00000001)      /*!< @brief Transcode to Http */
#define MCM_MEDIACONN_TYPE_TRANSCODE_TO_DISK            ((uint32_t)0x00000002)      /*!< @brief Transcode to Disk */
#define MCM_MEDIACONN_TYPE_TRANSFER_TO_HTTP             ((uint32_t)0x00000004)      /*!< @brief Transcode to disk */
#define MCM_MEDIACONN_TYPE_TUNER                        ((uint32_t)0x01000000)          /*!< @brief Flag indicating a Media Connection type that involves the use of a tuner device. */
#define MCM_MEDIACONN_TYPE_SCI                          ((uint32_t)0x02000000)          /*!< @brief Flag indicating a Media Connection type that requires SCI objects. */
#define MCM_MEDIACONN_TYPE_CASI                         ((uint32_t)0x04000000)          /*!< @brief Flag indicating a Media Connection type that requires CASI objects. */
#define MCM_MEDIACONN_TYPE_PSI                          ((uint32_t)0x08000000)          /*!< @brief Flag indicating a Media Connection type that requires PSI objects. */
#define MCM_MEDIACONN_TYPE_SCAN                         (MCM_MEDIACONN_TYPE_TUNER + (uint32_t)0x00000001)           /*!< @brief SI Data Capture */
#define MCM_MEDIACONN_TYPE_LIVEVIEWING                  (MCM_MEDIACONN_TYPE_TUNER + MCM_MEDIACONN_TYPE_SCI +  MCM_MEDIACONN_TYPE_CASI + (uint32_t)0x00000002)           /*!< @brief Live: frontend to display */
#define MCM_MEDIACONN_TYPE_RECORDING                    (MCM_MEDIACONN_TYPE_TUNER + MCM_MEDIACONN_TYPE_SCI +  MCM_MEDIACONN_TYPE_CASI + (uint32_t)0x00000003)           /*!< @brief Record: frontend to disk */
#define MCM_MEDIACONN_TYPE_PLAYBACK                     (MCM_MEDIACONN_TYPE_SCI + MCM_MEDIACONN_TYPE_CASI + (uint32_t)0x00000004)           /*!< @brief Playback: disk to display */
#define MCM_MEDIACONN_TYPE_IP_VODPLAYBACK               (MCM_MEDIACONN_TYPE_SCI + MCM_MEDIACONN_TYPE_CASI + (uint32_t)0x00000005)           /*!< @brief IP VOD playback: IP (demux chunk input device) to display */
#define MCM_MEDIACONN_TYPE_CAPTURE                      (MCM_MEDIACONN_TYPE_TUNER + MCM_MEDIACONN_TYPE_SCI + (uint32_t)0x00000006)           /*!< @brief Data Capture */
#define MCM_MEDIACONN_TYPE_LIVE_TO_HTTP                 (MCM_MEDIACONN_TYPE_TUNER + MCM_MEDIACONN_TYPE_SCI + MCM_MEDIACONN_TYPE_PSI + MCM_MEDIACONN_TYPE_CASI + (uint32_t)0x00000007)           /*!< @brief Live to HTTP */
#define MCM_MEDIACONN_TYPE_STREAM_FROM_HTTP             (MCM_MEDIACONN_TYPE_SCI + MCM_MEDIACONN_TYPE_PSI + MCM_MEDIACONN_TYPE_CASI + (uint32_t)0x00000008)           /*!< @brief Playback from HTTP stream */
#define MCM_MEDIACONN_TYPE_PLAY_TO_HTTP                 (MCM_MEDIACONN_TYPE_SCI + MCM_MEDIACONN_TYPE_PSI + MCM_MEDIACONN_TYPE_CASI + (uint32_t)0x00000009)           /*!< @brief Playback to HTTP stream */
#define MCM_MEDIACONN_TYPE_BDL_RECORDING                (MCM_MEDIACONN_TYPE_TUNER + MCM_MEDIACONN_TYPE_SCI + (uint32_t)0x0000000a)  /*!< @brief BDL Record: frontend to disk */
#define MCM_MEDIACONN_TYPE_SUBSTITUTION                 (MCM_MEDIACONN_TYPE_TUNER + MCM_MEDIACONN_TYPE_SCI +  MCM_MEDIACONN_TYPE_CASI + (uint32_t)0x0000000c)  /*!< @brief Substitution: disk to display  */
#define MCM_MEDIACONN_TYPE_PLAY_FROM_HORIZONTAL_FILE    (MCM_MEDIACONN_TYPE_SCI +                           (uint32_t)0x0000000b)  /*!< @brief Playback: eg from Gateway Home Network */
#define MCM_MEDIACONN_TYPE_OTT_ABR_LIVE                 (MCM_MEDIACONN_TYPE_SCI + MCM_MEDIACONN_TYPE_PSI + MCM_MEDIACONN_TYPE_CASI + (uint32_t)0x0000000d)           /*!< @brief OTT ABR LIVE: Live over the top  */
#define MCM_MEDIACONN_TYPE_MP2TS_IP_CAPTURE             ((uint32_t)0x0000000e)          /*!< @brief MPEG2 Transport Stream IP Capture */
#define MCM_MEDIACONN_TYPE_PLAY_NFF_TO_HTTP             ((uint32_t)0x0000000f)      /*!< @brief Shared planner server side playback */
#define MCM_MEDIACONN_TYPE_PLAY_NFF_FROM_HTTP           (MCM_MEDIACONN_TYPE_SCI + MCM_MEDIACONN_TYPE_CASI + (uint32_t)0x00000010)  /*!< @brief Shared planner client side playback */
#define MCM_MEDIACONN_TYPE_OTT_ABR_VOD                  (MCM_MEDIACONN_TYPE_SCI + MCM_MEDIACONN_TYPE_PSI + MCM_MEDIACONN_TYPE_CASI + (uint32_t)0x00000011)           /*!< @brief OTT ABR VOD: VOD over the top  */

#define MCM_MEDIACONN_TYPE_IPTV_LIVE                    (MCM_MEDIACONN_TYPE_SCI + MCM_MEDIACONN_TYPE_CASI + (uint32_t)0x00000012)           /*!< @brief IPTV Live  */
#define MCM_MEDIACONN_TYPE_IPTV_LIVE_TO_HTTP            (MCM_MEDIACONN_TYPE_SCI + MCM_MEDIACONN_TYPE_PSI + MCM_MEDIACONN_TYPE_CASI + (uint32_t)0x00000013)           /*!< @brief IPTV Live to HTTP*/
#define MCM_MEDIACONN_TYPE_SEGMENTED_DOWNLOAD           (MCM_MEDIACONN_TYPE_SCI +                           (uint32_t)0x00000014)
#ifdef DRM_MS_PLAYREADY
#define MCM_MEDIACONN_TYPE_MS_SMOOTH_STREAMING_VOD      (MCM_MEDIACONN_TYPE_SCI + MCM_MEDIACONN_TYPE_CASI + (uint32_t)0x00000016)      /*!< @brief Smooth Streaming VOD Playback */
#define MCM_MEDIACONN_TYPE_MS_SMOOTH_STREAMING_LIVE     (MCM_MEDIACONN_TYPE_SCI + MCM_MEDIACONN_TYPE_CASI + (uint32_t)0x00000017)      /*!< @brief Smooth Streaming Live */
#else
#define MCM_MEDIACONN_TYPE_MS_SMOOTH_STREAMING_VOD      (MCM_MEDIACONN_TYPE_SCI + (uint32_t)0x00000016)      /*!< @brief Smooth Streaming VOD Playback */
#define MCM_MEDIACONN_TYPE_MS_SMOOTH_STREAMING_LIVE     (MCM_MEDIACONN_TYPE_SCI + (uint32_t)0x00000017)      /*!< @brief Smooth Streaming Live */
#endif
#define MCM_MEDIACONN_TYPE_TRANSCODE_TO_HTTP    (MCM_MEDIACONN_TYPE_SCI + MCM_MEDIACONN_TYPE_PSI + MCM_MEDIACONN_TYPE_CASI + (uint32_t)0x00000018)      /*!< @brief Transcode to Http */
#define MCM_MEDIACONN_TYPE_IPTV_RECORDING       (MCM_MEDIACONN_TYPE_SCI + MCM_MEDIACONN_TYPE_CASI + (uint32_t)0x00000019)           /*!< @brief IPTV Recording*/
#define MCM_MEDIACONN_TYPE_MS_SMOOTH_STREAM_TO_HTTP     ((uint32_t)0x0000001a)      /*!< @brief Smooth streaming playback*/


#define MCM_MEDIACONN_ACTIVITY_TYPE_BASE                ((uint32_t)0x00000000)
#define MCM_MEDIACONN_ACTIVITY_TYPE_PREPARE             (MCM_MEDIACONN_ACTIVITY_TYPE_BASE + (uint32_t)0x00000001U) /*!< @brief Prepare activity */
#define MCM_MEDIACONN_ACTIVITY_TYPE_RUN                 (MCM_MEDIACONN_ACTIVITY_TYPE_BASE + (uint32_t)0x00000002U) /*!< @brief Run activity */
#define MCM_MEDIACONN_ACTIVITY_TYPE_STOP                (MCM_MEDIACONN_ACTIVITY_TYPE_BASE + (uint32_t)0x00000003U) /*!< @brief Stop activity */
#define MCM_MEDIACONN_ACTIVITY_TYPE_FREE                (MCM_MEDIACONN_ACTIVITY_TYPE_BASE + (uint32_t)0x00000004U) /*!< @brief Free activity */


#define MCM_MEDIACONN_HANDLE_INVALID                    ((uint32_t)0x00000000)                                     /*!< @brief Invalid Media Connection handle */
#define MCM_MEDIACONN_HANDLE_ALL                        ((uint32_t)0xFFFFFFFF)                                     /*!< @brief Used when requesting notifications for all Media Connections */

#define MCM_MEDIACONN_SESSION_INVALID                   ((uint32_t)0x00000000)                                     /*!< @brief Invalid Media Connection session handle */

/* @} */


/* @endcond */


#ifdef __cplusplus
}
#endif
#endif


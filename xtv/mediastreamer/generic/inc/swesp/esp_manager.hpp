/*
  Copyright (C) 2020  : Synamedia Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in Synamedia Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  \Purpose: Elementary Stream Process Manager
  ===========================================================================

\*****************************************************************************/

#ifndef ESP_MANAGER_H
#define ESP_MANAGER_H

/*****************************************************************************  \
        \Include files
\*****************************************************************************/
#include "ms_utils.hpp"
#include "shared_refcounted_object.hpp"
#include "item.hpp"
#include "audio_esp.hpp"
#include "video_esp.hpp"

#include "demuxed_pes_src_if.hpp"

#ifdef __cplusplus
extern "C" {
#endif
#include "xdebug.h" /* Needed for XDEBUG_CONFIG_COMPILE_LEVEL, can cause segmentation fault without it because size of class can change depending on header include */
#include "cdi_server.h"
#ifdef __cplusplus
}
#endif


/*****************************************************************************\
  \Definitions
\*****************************************************************************/

#ifdef __cplusplus

namespace MSCPP
{

    /* CB prototype to be used for get the elementary filter fd client call */
    typedef void (*GET_ELEMENTARY_FILTER_FD_CB)(void *p_user_data,
                                               MS_STATUS  result);

    typedef struct _GET_ELEMENTARYFILTER_FD_CALLER_INFO
    {
        GET_ELEMENTARY_FILTER_FD_CB callback;
        void                       *p_user_data;
    } GET_ELEMENTARYFILTER_FD_CALLER_INFO;

    /**
     * @brief callback function for operation ResetSplicePoints and ForceReset
     *
     * @param p_user_data pointer to user data
     * @param ms_status the status of the command
     */
    typedef void (*ESP_OPERATION_DONE_CALLBACK)(
                                _in_ void      *p_user_data,
                                _in_ MS_STATUS  ms_status);

    class ESP_MANAGER : public SHARED_REFCOUNTED_OBJECT
    {
        public:
            static MS_STATUS Init(void);
            static MS_STATUS DeclareMemory(int num_instances);

            ESP_MANAGER(_in_ ITEM *p_item,
                        _in_ AUDIO_ESP *p_audio_esp,
                        _in_ VIDEO_ESP *p_video_esp);

            virtual ~ESP_MANAGER();

            MS_STATUS Prepare(_in_ ITEM *p_item);

            MS_STATUS Run(_in_ ITEM *p_item);

            MS_STATUS Stop(_in_ ITEM *p_item);

            void Free(void);

            MS_STATUS SetOutPoint(_in_ MS_SPLICE_DATA *p_splice_data);

            MS_STATUS SetInPoint(_in_ MS_SPLICE_DATA *p_splice_data);

            MS_STATUS SwitchSource(_in_ ITEM *p_item,
                            _in_ DEMUXED_PES_SRC_IF *p_demuxed_pes_src,
                            _in_ ESP_OPERATION_DONE_CALLBACK  callback);

            void ResetSplicePoints(_in_ ESP_OPERATION_DONE_CALLBACK  callback,
                                   _in_ void                        *p_user_data);

            void ForceReset(_in_ ESP_OPERATION_DONE_CALLBACK  callback,
                            _in_ void                        *p_user_data);

            void NotifyDisplayedXconChanged(XCONNECTION xcon);

        protected:

            /* ESP_MANAGER transition management states */
            typedef enum _ESP_MGR_TRANS_STATE
            {
                E_ESP_MGR_TRANS_ST_INVALID,
                E_ESP_MGR_TRANS_ST_IDLE,                                 /*!< @brief No transition in progress. Data written to DECODER from Selected Source by SWESPs */
                E_ESP_MGR_TRANS_ST_WAIT_DISPLAY_SWITCH_TO_SET_OUT_POINT, /*!< @brief OutPoint available but waiting for current injected XCON to be DISPLAYED XCON also */
                E_ESP_MGR_TRANS_ST_WAIT_OUT_POINT,                       /*!< @brief Wait for ProcessUntil satisfied */
                E_ESP_MGR_TRANS_ST_OUT_POINT_REACHED_WAIT_SWITCH,        /*!< @brief ProcessUntil satisfied waiting for Injection SWITCH */
                E_ESP_MGR_TRANS_ST_WAIT_IN_POINT,                        /*!< @brief Waiting for ProcessFrom satisfied */
                E_ESP_MGR_TRANS_ST_WAIT_IN_POINT_OUT_POINT_PENDING,      /*!< @brief Waiting for ProcessFrom satisfied and we have OutPoint pending */
                E_ESP_MGR_TRANS_ST_WAIT_RESET_DONE,                      /*!< @brief Wait for reset/unregister ProcessUntil/ProcessFrom to be complete */
                E_ESP_MGR_TRANS_ST_WAIT_JIT_ALARM_EXPIRE,                /*!< @brief Wait for Just In Time(JIT) alarm to expire to register the processuntil for SUB */
                E_ESP_MGR_TRANS_ST_LAST
            } ESP_MGR_TRANS_STATE;

            /**
             * @brief ESP_MANAGER Transition FSM events
             */
            typedef enum _ESP_MGR_TRANS_EVENT_TYPE
            {
                E_ESP_MGR_TRANS_EV_INVALID = 0,
                E_ESP_MGR_TRANS_EV_SET_OUT_POINT,         /*!< @brief Waiting for ProcessUntil to get satisfied                 */
                E_ESP_MGR_TRANS_EV_OUT_POINT_REACHED,     /*!< @brief ProcessUntil satisfied                                    */
                E_ESP_MGR_TRANS_EV_SWITCH_SOURCE,         /*!< @brief switch chain                                              */
                E_ESP_MGR_TRANS_EV_SET_IN_POINT,          /*!< @brief Waiting for ProcessFrom to get satisfied                  */
                E_ESP_MGR_TRANS_EV_IN_POINT_REACHED,      /*!< @brief ProcessFrom satisfied                                     */
                E_ESP_MGR_TRANS_EV_RESET,                 /*!< @brief unregister all ES processor events                        */
                E_ESP_MGR_TRANS_EV_FORCED_RESET,          /*!< @brief unregister all ES processor events disregarding the state */
                E_ESP_MGR_TRANS_EV_ESP_RESET_DONE,        /*!< @brief Reset done for all SWESPs                                 */
                E_ESP_MGR_TRANS_EV_DISPLAY_SWITCHED,      /*!< @brief displayed xcon has changed                                */
                E_ESP_MGR_TRANS_EV_JIT_ALARM_EXPIRED,     /*!< @brief Just In Time(JIT) alarm expired                           */
                E_ESP_MGR_TRANS_EV_OUT_OR_IN_PTS_TIMEOUT, /*!< @brief Timeout for OUT_POINT_PTS or IN_POINT_PTS                 */
                E_ESP_MGR_TRANS_EV_SWITCH_SOURCE_DONE,    /*!< @brief Switch source done for all SWESPS                         */
                E_ESP_MGR_TRANS_EV_LAST
            } ESP_MGR_TRANS_EVENT_TYPE;

            typedef struct _ESP_MGR_SWITCH_SOURCE_EVENT_DATA
            {
                ITEM               *p_item;
                DEMUXED_PES_SRC_IF *p_demuxed_pes_src;
            } ESP_MGR_SWITCH_SOURCE_EVENT_DATA;

            typedef struct _ESP_MGR_TRANS_EVENT
            {
                ESP_MGR_TRANS_EVENT_TYPE type;
                MS_STATUS                ms_status;
                union
                {
                    MS_SPLICE_DATA                   *p_splice_data;
                    ESP_MGR_SWITCH_SOURCE_EVENT_DATA *p_switch_source_data;
                } u;
            } ESP_MGR_TRANS_EVENT;

            /**
             * @brief ESP notification from CDI data
             */
            typedef struct _CLOCKSYNC_ALARM_DATA
            {
                XULONG alarm_handle;
                XI64   pts;
            } CLOCKSYNC_ALARM_DATA;

        private:

            ESP_MGR_TRANS_STATE m_transition_fsm_state;

            ITEM        *m_p_main_item;    /* MAIN ITEM associated with user display job */
            ITEM        *m_p_running_item; /* ITEM currently injecting data to DECODERs */
            XCONNECTION  m_displayed_xcon; /* Currently displayed XCON */

            AUDIO_ESP   *m_p_audio_esp;
            VIDEO_ESP   *m_p_video_esp;

            char        *m_p_video_buffer;
            char        *m_p_audio_buffer;

            /* handle to pts alarm - for cancellation */
            XULONG                     m_pts_alarm_handle;
            XBOOL                      m_is_pts_alarm_set;

            /* a timer for PTS timeout. If the esp waits for a pts, and due to some error case
             * the PTS did not arrive for a certain period of configured time, the timer will
             * notify to the upper layer which will trigger Reset from MS_SPLICE client (PLE) */
            TIMER                      m_pts_timeout_timer;

            /* splice data corresponding to current active outpoint/inpoint */
            MS_SPLICE_DATA      m_current_splice_data;

            /* next out point may arrive while the previous in-point
               is not satisfied yet. Need to save the out point as pending */
            MS_SPLICE_DATA      m_pending_out_point;

            /* callback data */
            ESP_OPERATION_DONE_CALLBACK m_reset_callback;
            void                       *m_reset_p_user_data;

            /* callback data */
            ESP_OPERATION_DONE_CALLBACK m_switch_source_callback;
            void                       *m_switch_source_p_user_data;

            /* Tracks the notification that we are currently waiting for from SWESPs */
            SWESP_NOTIFY_TYPE   m_esp_pending_notif_type;
            XBOOL               m_videsp_pending_notif_recvd;
            XBOOL               m_audesp_pending_notif_recvd;

            GET_ELEMENTARYFILTER_FD_CALLER_INFO m_get_elementary_filter_fd_caller_info;


            void EspTransitionFsm(_in_ ESP_MGR_TRANS_EVENT *p_event);

            void EspTransitionFsmSetState(ESP_MGR_TRANS_STATE new_state);

            void EspTransitionFsmHandleSetOutPointEvent(
                                            _in_ MS_SPLICE_DATA *p_splice_data);

            void EspTransitionFsmHandleOutPointReachedEvent();

            void EspTransitionFsmFsmHandleSwitchSourceEvent(
                            _in_ ESP_MGR_SWITCH_SOURCE_EVENT_DATA *p_switch_data);

            void EspTransitionFsmHandleSetInPointEvent(
                                            _in_ MS_SPLICE_DATA *p_splice_data);

            void EspTransitionFsmHandleInPointReachedEvent();

            void EspTransitionFsmHandleResetEvent();

            void EspTransitionFsmHandleForcedResetEvent();

            void EspTransitionFsmHandleResetDoneEvent();

            void EspTransitionFsmHandleDisplaySwitchedEvent();

            void EspTransitionFsmHandleJitAlarmExpiredEvent();

            void EspTransitionFsmHandleOutOrInPtsTimeoutEvent();

            void EspTransitionFsmHandleSwitchSourceDoneEvent();

            void PerformSelectSource(_in_ ITEM *p_new_item,
                                     _in_ DEMUXED_PES_SRC_IF *p_demuxed_pes_src);

            void RegisterProcessUntil(_in_ MS_SPLICE_DATA *p_splice_data);

            void RegisterProcessFrom(_in_ MS_SPLICE_DATA *p_splice_data);

            void PerformEspReset();

            void NotifyResetComplete(MS_STATUS result);

            void NotifySwitchSourceComplete(MS_STATUS result);

            void SetOutPtsOrInPtsTimeoutTimer();
            void CancelOutPtsOrInPtsTimeoutTimer();

            SWESP_SOURCE_TYPE DetermineSwespSrcTypeByItem(_in_ ITEM *p_item);

            XBOOL SplicePointIsEqual(_in_ const MS_SPLICE_DATA *p_splice_a,
                                     _in_ const MS_SPLICE_DATA *p_splice_b);

            void RegisterClockSyncAlarm(_in_ const XI64 *p_pts);

            void CancelClockSyncEvent();

            void CheckIfPendingNotifRecvdFromAllESPs();

            void RegisterJitAlarm(void);

            void DoDecoderResetForErrorRecovery(void);

            /* listener / callback functions */
            static void VideoSwEspNotifyCb(SWESP_NOTIFY_INFO *p_nfy_info);

            static void AudioSwEspNotifyCb(SWESP_NOTIFY_INFO *p_nfy_info);

            static void ClockSyncAlarmCallback(EVENTMGR_NFY_DATA nfy_data);

            void SetupPendingNotificationType(SWESP_NOTIFY_TYPE ntfy_type);

            static void wt_ctxt_ClockSyncAlarmCallback(
                _in_ uint32_t   alarm_handle,
                _in_ ClockValue pts,
                _in_ void*      p_user_data);

            static void CDIServerDoneCallback(_in_ CDISERVER_NFY_DATA *p_data);

            static void OutOrInPtsTimeoutTimerCallback(TIMER_EVENT event, void *p_timer_owner);

            /* ESP_MANAGER Config file values */
            /* EspAudioPTSDiffForProcUntil specifies the offset in PTS units to be subtraced
             * from PrcessUntil PTS for AUDIO. This means that AUDIO will be cut a little
             * early from the MAIN outpoint. This is done for few reasons mentioned below,
             * 1) AUDIO only broadcasts approximately 50ms before display so it is too close
             *    to the switching which usually takes 60 to 70ms.
             * 2) The outpoint PTS received from headend will be accurate to VIDEO frame
             *    boundary but might not be for AUDIO. For example, an AUDIO PES packet of
             *    48ms could be having a PTS value 10ms less than outpoint PTS which will
             *    result in AUDIO overlap with first AUDIO frame of SUB. This overlap
             *    could be magnified if the AUDIO PES packet duration is say 120ms.
             *    So we prefer to cut a little of AUDIO to avoid overlap.
             */
            static XLONG  EspAudioPTSDiffForProcUntil;
            static XULONG EspPTSIntervalForJITNotification;
            static XULONG OutInPtsTimeoutInMilli;

            /* printing functions are not compiled in non_debug version */
#if (XDEBUG_CONFIG_COMPILE_LEVEL > XDEBUG_LEVEL_NONE)
            static const char* TransitionEventToString(_in_ ESP_MGR_TRANS_EVENT_TYPE fsm_event_type);
            static const char* TransitionStateToString(_in_ ESP_MGR_TRANS_STATE fsm_state);
#endif
    };
};

#endif  /* __cplusplus */
#endif  /* ESP_MANAGER_H */

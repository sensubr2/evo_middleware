/* subtask.c */
/****************************************************************************
*  Copyright (c) 1995  : DMV - DigiMedia Vision
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in DigiMedia Vision Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
*****************************************************************************
*
*  Project Name        :
*  Task/Module Name    :  %qEnter Task/Module name:$
*  File Name           :  %-r%%-e%
*  Author              :  %qEnter Author / company:$
*  Originated          :  %date%ml2%dc2%ml6%dc3%mr3%date%ml5%dc3%mr2 %time
*
*  Description         :  subtask.c The main subtitles task loop. Events are
*                      :  passed down from the subtitles filter task and from
*                      :  this task theu are despatched.
*
*
* Changes:-
*
* |DATE    |Modified By      |Mods and Reference
* ---------------------------------------------------------------
* |19/03/96|K Weatherhead SSL|OBS7530 new STSetTimers return code -
* |        |                 |Took a modified version from A Hayes.
* |02/04/96|K Weatherhead SSL|OBS7538 correct items which create warnings.
*
*****************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.17  $$Author:   umeshns  $$Date:   Oct 19 2005 15:47:04  $
*
****************************************************************************/

/* #define MTH_RUNNING */ /* this line needed when running with MTH or test_plan */

/* ANSI includes */
#include <string.h>

/* General includes */
#include "type.h"
#include "ucos.h"

/* HDI includes */
#include "hditype.h"
#include "hdievent.h"

/* API includes */
#include "apitype.h"
#include "apievent.h"
#include "apixdbg.h"
#include "apigui.h"
#include "apicc.h"

#include "diag_log.h"
#include "system_common.h"
#include "systemutil_common.h"
#include "systemutil_thread.h"
/* Intermodule includes */
#include "subevent.h"
#include "coretask.h"
#include "dfiltbuf.h"
#include "pes.h"
#include "coredbg.h"
#include "cc.h"

/* Intramodule includes */
#include "stcnst.h"
#include "sttype.h"
#include "stadtpg.h"
#include "stadtcl.h"
#include "stadtrg.h"
#include "stadtob.h"
#include "subtitle.h"
#include "stadtdp.h"
#include "ststore.h"
#include "stdraw.h"
#include "sttimers.h"
#include "sdfbuff.h"
#include "stcbwrp.h"
#include "ccevent.h"
#ifdef ENABLE_SCTE_SUBTITLES
#include "sttype.h"
#include "sctesub_int.h"
#endif

#ifdef TRACE_OUTPUT
   /* MTH output file handle */
   extern FILE * test_results_file_handle;
#endif

#ifdef MTH_RUNNING
extern void free_area_tag(AREA_TAG tag);
#endif

extern USHORT current_filter_qualifier;

extern BOOLEAN g_subtitle_atomic_rendering_enabled;
extern USHORT g_subtitle_atomic_rendering_timeout;

#define WAITING_CURR_PG_COMP_SEGMENT (1)
#define WAITING_CURR_PG_DATA_SEGMENT (2)
#define WAITING_PAGE_DRAW            (3)
/* Teletext Subtitle */
#define WAITING_CURR_TTXT_PG         (4)
#define WAITING_CURR_TTXT_PG_DRAW    (5)
#define NONE                         (0)

OS_EVENT *SUB_EV_QUEUE;

BOOLEAN first_page_acquired = FALSE;

/* Moved outside the task */
#ifdef _IN_SUBSIM
   static BOOLEAN subtitles_initialised = FALSE;
#endif
static USHORT store_status = WAITING_CURR_PG_COMP_SEGMENT;

/* Teletext Subtitle */
static USHORT ttxt_store_status = WAITING_CURR_TTXT_PG;

static SYSTEMUTIL_THR_Mutex_t g_subtitle_mutex = SYSTEMUTIL_THR_MUTEX_INITIALIZER;

#ifdef ENABLE_EVENT_PROFILING

static EVENT_INFO_NODE sub_events[SUB_MAX_EVENT+1];
EVENT_PROFILING sub_event_profile = {
                                        "SubtitleTask",
                                        SUB_MAX_EVENT,
                                        0,
                                        sub_events
                                     };
#endif /* ENABLE_EVENT_PROFILING */

/****************************************************************************
 *
 * Function Name: SubtitleTask
 *
 * Description: obtains messages using OSQPend and despatches them to the
 *              relevant service routine.
 *
 * Parameters: data - but this is unused.
 *
 * Changes: obtains messages using OSQPend
 *
 * Returns: None.
 *
 ***************************************************************************/

void SubtitleTask(void *data)
{
    OSMsg             *subtitle_msg;
    UBYTE             err;
    ULONG             task_event;
    SYSTEM_STATUS      sys_status;
    USHORT             subtitle_time_out;

#ifdef _IN_SUBSIM
    static SUB_PL_SEGMENT_READY  *payload, next_page_segment_params;
    static SUB_PL_TTXT_PAGE_READY *ttxt_payload;
    static SUB_PL_REM_GO_AND_SET_CALLBACK *set_subcb_payload;
#else
    SUB_PL_SEGMENT_READY  *payload, next_page_segment_params = {0};
    SUB_PL_TTXT_PAGE_READY *ttxt_payload;
    SUB_PL_REM_GO_AND_SET_CALLBACK *set_subcb_payload;
#endif
    STATUS            status, draw_pg_status;
#ifdef _IN_SUBSIM
    BOOLEAN subtitles_running = TRUE;
#endif
#if defined(ENABLE_NWFILE_PLAYBACK) || defined(DVB_SUBTITLE_PAUSE_SUPPORT) /* CQ960162 */
    SUB_PL_CHECK_PTS_EXPIRATION *check_pts_expiration_payload = NULL;
    ULONG pts_pcr_diff = 0;
    LONG pts_timer_left = 0;
    BOOLEAN is_sub_paused = FALSE;
    ULONG prev_pts_timer = 0;
    ULONG prev_page_timer = 0;
#endif /* ENABLE_NWFILE_PLAYBACK / DVB_SUBTITLE_PAUSE_SUPPORT */
	UBYTE dds_seg_valid_status = FALSE;

#ifdef CLOSED_CAPTIONS_USED
    BOOLEAN  bClosedCaptionsInitialised = FALSE;

    if (OK == CCTask_Initialise())
    {
        bClosedCaptionsInitialised = TRUE;
        SUB_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "SubtitleTask","Closed Caption Initialized"));
    }
    else
    {
        SUB_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "SubtitleTask","Closed Caption Initialization Failed"));
    }
#endif /* CLOSED_CAPTIONS_USED */

    SetNativeRenderSupport();

    /* once only initialisation on startup */
#ifdef _IN_SUBSIM
   if(subtitles_initialised == FALSE)
   {
        StInit();
        subtitles_initialised = TRUE;
   }
#else
    StInit();
#endif

    g_subtitle_atomic_rendering_enabled = CLIENT_GetSubtitleAtomicRenderingConfig(&subtitle_time_out);
    if(g_subtitle_atomic_rendering_enabled)
    {
        g_subtitle_atomic_rendering_timeout = subtitle_time_out;
        DVB_SUB_DBG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "SubtitleTask", 
                "g_subtitle_atomic_rendering_enabled and g_subtitle_atomic_rendering_timeout: %d", 
                g_subtitle_atomic_rendering_timeout));
    }

sys_status = SYSTEMUTIL_THR_MutexInit(&g_subtitle_mutex, NULL, NULL);

#ifndef MTH_RUNNING /* this needed when running with MTH */
    OSSemPend(task_sync_sem, 0,  &err);

    OSSemPost(task_sync_sem);
#endif

#if defined(ENABLE_NWFILE_PLAYBACK) || defined(DVB_SUBTITLE_PAUSE_SUPPORT) 
    /* CQ960162 : Just to avoid PC Lint warnings */
    DVB_SUB_DBG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "SubtitleTask", 
                "is_sub_paused: %d - prev_pts_timer:%ld - prev_page_timer:%ld", 
                is_sub_paused, prev_pts_timer, prev_page_timer));
#endif /* ENABLE_NWFILE_PLAYBACK / DVB_SUBTITLE_PAUSE_SUPPORT */

#ifdef _IN_SUBSIM
    while (subtitles_running)
#else
    while (1)
#endif
    {
#ifdef _IN_SUBSIM
        subtitles_running = FALSE;  /* Test purposes - make it run thru the loop only once */
#endif

        subtitle_msg = OSQPend(SUB_EV_QUEUE, 0, &err);

        if (err != OS_NO_ERR) /* a timeout causes a pseudo message to be generated */
        {
            subtitle_msg = NULL;  /* ensure msg is NULL to prevent accidental freeing */
        }
        else
        {

            task_event = subtitle_msg->msg_ev;
            payload = subtitle_msg->msg_pl;
            ttxt_payload = subtitle_msg->msg_pl;
            set_subcb_payload = (SUB_PL_REM_GO_AND_SET_CALLBACK *)subtitle_msg->msg_pl;

#ifdef MTH_RUNNING /* this needed when running with MTH or testplan */
            CheckTimers(task_event); /* stubs.c routine to check that the timer in
                                                                    * question (if this is a timeout event) is
                                                                    * actually active and is due to expire first
                                                                    */
#endif


#ifdef TRACE_OUTPUT
            fprintf(test_results_file_handle,"Event %i\n",task_event);
#endif

#ifdef CLOSED_CAPTIONS_USED
            if((task_event >= CC_EV_CODING_DATA_READY) &&
               (task_event <= CC_EV_AUTO_DELETE_TIMER_EXPIRED))
            {
                ProcessCCTaskMessages(subtitle_msg, bClosedCaptionsInitialised);
            }
            else
#endif /* CLOSED_CAPTIONS_USED */
            {
                /* Used for event profiling */
                EVENT_TRACE_SET_IN_TIME(sub_event_profile, task_event);

                /* DVB subtitle pause support Algorithm.
                              1. Upon live/playback PTS buffer and SDF buffers are filled
                              with subtitle data.
                              2. Earlier, on pressing PAUSE, the buffers were getting cleared.
                              3. Now, the PTS and SDF buffers are not cleared.
                              4. On PAUSE, a STOP event is posted to subtitle task.
                              5. Now the remaining time left in PTS timer and PAGE timer is stored
                              and both the timers are cleared.
                              6. On PLAY, a START event is posted.
                              7. Now the the remaining times of PTS and PAGE timeouts are set to
                              PTS and PAGE timers respectively.
                              8. Essentially the whole operation involes saving the timer and
                              buffer states on PAUSE and restoring those states on PLAY */

                switch (task_event)     /* task event interpreter */
                {
              
#if defined(ENABLE_NWFILE_PLAYBACK) || defined(DVB_SUBTITLE_PAUSE_SUPPORT) /* CQ960162 */
                case SUB_EV_START_SUBTITLES:
                    DVB_SUB_DBG((CORE_SEVERITY_MILESTONE, INS_FILE_LINE, "SubtitleTask", "SUB_EV_START_SUBTITLES: IsPaused: %d, IsPTSActive: %d IsPageActive: %d", is_sub_paused, IsPTSTimerActive(), IsPageTimerActive()));
                    is_sub_paused = FALSE;

                    if (TRUE == IsPageTimerActive())
                    {
                        DVB_SUB_DBG((CORE_SEVERITY_MILESTONE, INS_FILE_LINE, "SubtitleTask", "SUB_EV_START_SUBTITLES: Page timer left: %d", prev_page_timer));
                        /* Restore the left over page timer delay*/
                        STSetPageTimerValue(prev_page_timer);
                    }
                    if (TRUE == IsPTSTimerActive())
                    {
                        DVB_SUB_DBG((CORE_SEVERITY_MILESTONE, INS_FILE_LINE, "SubtitleTask", "SUB_EV_START_SUBTITLES: PTS timer left: %d", prev_pts_timer));
                        /* Restore the left over PTS timer delay */
                        STSetPTSTimerValue(prev_pts_timer);
                    }
                break;

                case SUB_EV_STOP_SUBTITLES:
                    DVB_SUB_DBG((CORE_SEVERITY_MILESTONE, INS_FILE_LINE, "SubtitleTask", "SUB_EV_STOP_SUBTITLES: IsPaused: %d, IsPTSActive: %d IsPageActive: %d", is_sub_paused, IsPTSTimerActive(), IsPageTimerActive()));
                    /* Subtitle pause has happened so, get timer details and set state as paused */
                    is_sub_paused = TRUE;

                    if (TRUE == IsPTSTimerActive())
                    {
                        /* Get the left over PTS timer to set back when 'play'ed again */
                        prev_pts_timer = STGetPTSTimeLeft();
                        STClearPTSTimer();
                        STSetPTSTimerState(TRUE);
                        DVB_SUB_DBG((CORE_SEVERITY_MILESTONE, INS_FILE_LINE, "SubtitleTask", "SUB_EV_STOP_SUBTITLES: PTS timer left: %d", prev_pts_timer));
                    }
                    if (TRUE == IsPageTimerActive())
                    {
                        /* Get the left over page timer to set back when 'play'ed again */
                        prev_page_timer = STGetPageTimeLeft();
                        STClearPageTimeoutTimer();
                        STSetPageTimerState(TRUE);
                        DVB_SUB_DBG((CORE_SEVERITY_MILESTONE, INS_FILE_LINE, "SubtitleTask", "SUB_EV_STOP_SUBTITLES: Page timer left: %d", prev_page_timer));
                    }
                break;
#endif /* ENABLE_NWFILE_PLAYBACK / DVB_SUBTITLE_PAUSE_SUPPORT */
                /* ********************** */
                /* * SUB_EV_PTS_EXPIRED * */
                /* ********************** */

                case SUB_EV_PTS_EXPIRED:

#if defined(ENABLE_NWFILE_PLAYBACK) || defined(DVB_SUBTITLE_PAUSE_SUPPORT) /* CQ960162 */
                    DVB_SUB_DBG((CORE_SEVERITY_MILESTONE, INS_FILE_LINE, "SubtitleTask", "SUB_EV_PTS_EXPIRED: IsPaused: %d, IsPTSActive: %d IsPageActive: %d", is_sub_paused, IsPTSTimerActive(), IsPageTimerActive()));
                    /* If paused previously ignore this event */
                    if (TRUE == is_sub_paused)
                    {
                        DVB_SUB_DBG((CORE_SEVERITY_MILESTONE, INS_FILE_LINE, "SubtitleTask", "SUB_EV_PTS_EXPIRED: Previous state is PAUSED."));
                        prev_pts_timer = 0;
                        STClearPTSTimer();
                        STSetPTSTimerState(TRUE);
                    }
                    else
#endif /* ENABLE_NWFILE_PLAYBACK / DVB_SUBTITLE_PAUSE_SUPPORT */
                    {
                        /* PTS_timer_active = FALSE; *//* timer now clear */
                        STSetPTSTimerInactive();
                        /* CSCvp50844:[bein LIVE] : Subtile Dropping issue in HD service*/
                        /* DDS flag is getting reset for valid subtitle segments causes dropping of HD subtitles */
                        /*restore the dds flag and drawing status if the current page segment is dummy page segment*/
                        draw_pg_status = status = DrawPage();
                        dds_seg_valid_status = Get_dds_segment_validity();
                        ResetDDSBuffer(TRUE);

                        DVB_SUB_DBG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, "SubtitleTask", "DrawPage()- status: %d", status));

                        /* If there is any problem drawing a logo, make sure we don't */
                        /* prevent the acquisition of a non-corrupt copy */
                        if( (status != EST_NO_PG_TO_DRAW) && (status != OK) )
                        {
                            first_page_acquired = FALSE;
                        }

                        if(store_status == WAITING_PAGE_DRAW) /* Page segment available in SDF - store it  */
                        {
                            status = StoreSegment(&next_page_segment_params);

                            if((status == PTS_ALREADY_EXPIRED)
                               ||(status == EST_NOT_NEW_PAGE) /*CQ:01457451 : if not a new page, then wait for next page segment without storing data segments.*/
                               ||(status == EST_PG_NOT_CREATED))
                            {
                                store_status = WAITING_CURR_PG_COMP_SEGMENT;
                                /*No need to restore the dds flag and drawing status since stored page segment is valid*/
                                draw_pg_status = OK;
                                dds_seg_valid_status = FALSE;
                            }
                            else
                            {
                                store_status = WAITING_CURR_PG_DATA_SEGMENT;
                                /* Since the stored page segment valid page segment check if there is valid dds segment available */
                                if((draw_pg_status == ERROR) && (dds_seg_valid_status == TRUE))
                                {
                                    draw_pg_status = OK;
                                    dds_seg_valid_status = FALSE;
                                    Set_dds_segment_validity();
                                }
                            }
                        }
                        else
                        {
                            /*No need to restore the dds flag and drawing status since stored page segment is valid*/
                            draw_pg_status = OK;
                            dds_seg_valid_status = FALSE;
                            store_status = WAITING_CURR_PG_COMP_SEGMENT;  /* No page seg currently in SDF - wait for next page segment */
                        }

                    }
                break;

                case SUB_EV_CHECK_PTS_EXPIRATION:
#if defined(ENABLE_NWFILE_PLAYBACK) || defined(DVB_SUBTITLE_PAUSE_SUPPORT) /* CQ960162 */
                    check_pts_expiration_payload = (SUB_PL_CHECK_PTS_EXPIRATION *)subtitle_msg->msg_pl;
                    if((TRUE == IsPTSTimerActive()) && /* ST timer is active */
                        (NULL != check_pts_expiration_payload) &&
                        (OK == STCalculateDisplayDelay(check_pts_expiration_payload->pts_value,&pts_pcr_diff)))
                    {
                        /* Get the left over PTS timer to set back when 'play'ed again */
                        pts_timer_left = STGetPTSTimeLeft();

                        /*
                         * If pts timer left is more than ptc_pcr_diff, 
                         * new PES packet has to be displayed before timer expires.
                         * Timer might have been started with high value (high value).
                         * Clear & treat as timer expiry shall show allow to display the incoming pes packet at right time.
                         */
                        if(pts_timer_left > pts_pcr_diff)
                        {
                            DVB_SUB_DBG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, "SubtitleTask", "SUB_EV_CHECK_PTS_EXPIRATION pts_timer_left = %d, pts_pcr_diff = %d", pts_timer_left, pts_pcr_diff));
                            STClearPTSTimer();
                            /* Treat timer has expired shall display the current subtitle packet and start processing subsequent packets */
                            OSQEasyPost(NULL, 0, SUB_EV_QUEUE, SUB_TASK, SUB_TASK, SUB_EV_PTS_EXPIRED);
                        }
                    }
#endif /* ENABLE_NWFILE_PLAYBACK / DVB_SUBTITLE_PAUSE_SUPPORT */
                break;
                /* ************************* */
                /* * SUB_EV_PAGE_TIMED_OUT * */
                /* ************************* */

                case SUB_EV_PAGE_TIMED_OUT:

                    /*                page_timer_active = FALSE;    *//* timer clear */

#if defined(ENABLE_NWFILE_PLAYBACK) || defined(DVB_SUBTITLE_PAUSE_SUPPORT) /* CQ960162 */
                    DVB_SUB_DBG((CORE_SEVERITY_MILESTONE, INS_FILE_LINE, "SubtitleTask", "SUB_EV_PAGE_TIMED_OUT: IsPaused: %d, IsPTSActive: %d IsPageActive: %d", is_sub_paused, IsPTSTimerActive(), IsPageTimerActive()));
                    if (TRUE == is_sub_paused)
                    {
                        DVB_SUB_DBG((CORE_SEVERITY_MILESTONE, INS_FILE_LINE, "SubtitleTask", "SUB_EV_PAGE_TIMED_OUT, Subtitle was PAUSED"));
                        prev_page_timer = 0;
                        STClearPageTimeoutTimer();
                        STSetPageTimerState(TRUE);
                    }
                    else
#endif /* ENABLE_NWFILE_PLAYBACK / DVB_SUBTITLE_PAUSE_SUPPORT */
                    {
                        STSetPageTimerInactive();
                        first_page_acquired = FALSE;
                        status = ErasePage(TRUE);
                        store_status = WAITING_CURR_PG_COMP_SEGMENT;


                        /* dont reset buffers because we are in a time where the page has been removed
                                            * but the emergency timer has not been stopped and there is no subtitle to be
                                            * displayed. if we reset the buffer we may loose upto 6 seconds of subtitles */

                        /*                dummy_corrupt_payload.filter_qualifier = current_filter_qualifier;*/
                        /*                dummy_corrupt_payload.pes_data_filter_id = SUBTITLE_DATA_FILTER_ID;*/

                        /* Reset the subtitle filter data buffer */
                        /*                OSQEasyPost(&dummy_corrupt_payload, sizeof(HDI_PL_SUBTITLE_PACKET_CORRUPT), SDF_EV_QUEUE, SUB_TASK, SDF_TASK, HDI_EV_SUBTITLE_PACKET_CORRUPT);*/
                    }
                break;

                /* ************************* */
                /* * SUB_EV_TTXT_PAGE_TIMED_OUT * */
                /* ************************* */
                case SUB_EV_TTXT_PAGE_TIMED_OUT:
                    /* page_timer_active = FALSE;    *//* timer clear */
                    STSetPageTimerInactive();
                    TTXT_SUB_DBG((CORE_SEVERITY_MILESTONE, INS_FILE_LINE, "SubtitleTask", "SUB_EV_TTXT_PAGE_TIMED_OUT"));
                    status = EraseTtxtPage();
                    ttxt_store_status = WAITING_CURR_TTXT_PG;
                break;

                /* ************************* */
                /* * SUB_EV_SERVICE_CHANGE * */
                /* ************************* */

                case SUB_EV_SERVICE_CHANGE:

                    DVB_SUB_DBG((CORE_SEVERITY_MILESTONE, INS_FILE_LINE, "SubtitleTask", "SUB_EV_SERVICE_CHANGE"));

                    first_page_acquired = FALSE;
                    ResetDDSParameters();

#if defined(ENABLE_NWFILE_PLAYBACK) || defined(DVB_SUBTITLE_PAUSE_SUPPORT) /* CQ960162 */
                    is_sub_paused = FALSE;
#endif /* ENABLE_NWFILE_PLAYBACK / DVB_SUBTITLE_PAUSE_SUPPORT */
                    status = ErasePage(TRUE);
                    /* Reset timers */
                    STClearTimers();
                    if (subtitle_msg->mailbox)
                    {
                        OSSyncResponse(NULL,
                                        0,
                                        subtitle_msg->mailbox,
                                        SUB_TASK,
                                        SDF_TASK,
                                        SUB_EV_SYNC_RETURN,
                                        subtitle_msg->mb_count);
                    }

                    store_status = WAITING_CURR_PG_COMP_SEGMENT;
                break;

                /* ******************************* */
                /* * SUB_EV_TTXT_SERVICE_CHANGE * */
                /* ******************************* */
                case SUB_EV_TTXT_SERVICE_CHANGE:
                    TTXT_SUB_DBG((CORE_SEVERITY_MILESTONE, INS_FILE_LINE,"SubtitleTask", "SUB_EV_TTXT_SERVICE_CHANGE"));
                    status = EraseTtxtPage();
                    /* Reset timers */
                    STClearTimers();
                    if (subtitle_msg->mailbox)
                    {
                        TTXT_SUB_DBG((CORE_SEVERITY_MILESTONE, INS_FILE_LINE,"SubtitleTask", "SUB_EV_TTXT_SERVICE_CHANGE"));
                        OSSyncResponse(NULL,
                                        0,
                                        subtitle_msg->mailbox,
                                        SUB_TASK,
                                        SDF_TASK,
                                        SUB_EV_SYNC_RETURN,
                                        subtitle_msg->mb_count);
                    }

                    ttxt_store_status = WAITING_CURR_TTXT_PG;
                break;

                /* ************************ */
                /* * SUB_EV_SEGMENT_READY * */
                /* ************************ */

                case SUB_EV_SEGMENT_READY:

                    DVB_SUB_DBG((CORE_SEVERITY_MILESTONE, INS_FILE_LINE, "SubtitleTask", "SUB_EV_SEGMENT_READY- seg_type: 0x%x, store_status: %d",
                    payload->segment_type, store_status));

                    if(payload->segment_type == PAGE_SEGMENT_TYPE)
                    {
                        /* Only store page segment if there is no page segment already present */
                        if(store_status == WAITING_CURR_PG_COMP_SEGMENT)
                        {
                            status = StoreSegment(payload);

                            if((status != PTS_ALREADY_EXPIRED) &&
                               (status != EST_NOT_NEW_PAGE) &&
                               (status != EST_PG_NOT_CREATED))
                            {
                                store_status = WAITING_CURR_PG_DATA_SEGMENT;
                                first_page_acquired = TRUE;
                            }
                        }
                        else if(store_status == WAITING_CURR_PG_DATA_SEGMENT)
                        {
                            /* Store data on next page to send after curr. page has
                                                   * been drawn.  As this segment is not transferred out of
                                                   * the data filter buffer, no other page segments should be
                                                   * received. */

                            next_page_segment_params.segment_type   = payload->segment_type;
                            next_page_segment_params.segment_length = payload->segment_length;
                            memcpy( next_page_segment_params.PTS_value, payload->PTS_value, PTS_SIZE );
                            store_status = WAITING_PAGE_DRAW;
                        } /* Otherwise ignore the page segment. */
                    }
                    else /* Any other segment type apart from page & DDS */
                    {
                        if( store_status == WAITING_CURR_PG_DATA_SEGMENT)
                        {
                            status = StoreSegment(payload);
                        }
                        else
                        {
                            if(payload->segment_type == DISPLAY_SEGMENT_TYPE)
                            {
                                status = StoreSegment(payload);
                            }
                            else
                            {
                                /* must be from a page without a pg comp seg
                                                          * Do not store - saves subtitle buffer space -
                                                          * but send ACK to let SDF process next seg */
                                ResetDDSBuffer(FALSE);
                                TransferredSubtlDataOut(payload->read_index, payload->segment_length + PACKET_HEADER_LENGTH);
                            }
                        }
                    }
                break;

                /* *************************** */
                /* * SUB_EV_TTXT_PTS_EXPIRED * */
                /* *************************** */
                case SUB_EV_TTXT_PTS_EXPIRED:
                    TTXT_SUB_DBG((CORE_SEVERITY_MILESTONE, INS_FILE_LINE,"SubtitleTask", "SUB_EV_TTXT_PTS_EXPIRED %d", ttxt_store_status));
                    if(ttxt_store_status == WAITING_CURR_TTXT_PG_DRAW)
                    {
                        STSetPTSTimerInactive();
                        status = DrawTtxtPage();

                        ttxt_store_status = WAITING_CURR_TTXT_PG;
                    }

                break;

                /* ****************************** */
                /* * SUB_EV_TTXT_PAGE_READY * */
                /* ****************************** */
                case SUB_EV_TTXT_PAGE_READY:
                    TTXT_SUB_DBG((CORE_SEVERITY_MILESTONE, INS_FILE_LINE,"SubtitleTask", "SUB_EV_TTXT_PAGE_READY %d", ttxt_store_status ));
                    if(ttxt_store_status == WAITING_CURR_TTXT_PG)
                    {
                        status = StoreTtxtPacket (ttxt_payload);
                        if (status == OK)
                        {
                            ttxt_store_status = WAITING_CURR_TTXT_PG_DRAW;
                        }
                        else
                        {
                            USHORT pg_size;
                            TTXT_SUB_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE,"SubtitleTask", "Error in Storing packet"));
                            PGGetTtxtPageSize((USHORT *) &pg_size);
                            TransferredTtxtDataOut (pg_size);
                        }
                    }
                break;


#ifdef MTH_RUNNING /* this needed when running with MTH or testplan */
                /* ************************ */
                /* * EV_SUBTITLES_ABORTED * */
                /* ************************ */
                case EV_SUBTITLES_ABORTED:
                    status = OK;
                break;
#endif

                /* ********************** */
                /* * EV_OSDAREA_DELETED * */
                /* ********************** */

                case EV_OSDAREA_DELETED:

                    payload = NULL;
                    OSSyncResponse(payload,       /* null payload               */
                                    0,             /* size of the payload is zero*/
                                    subtitle_msg->mailbox,  /* ?                 */
                                    SUB_TASK,      /* subtitle task              */
                                    0,             /* ?                          */
                                    EV_OSDAREA_ACK,/* acknowledge the preempting */
                                    subtitle_msg->mb_count);/* ?                 */
                    /* find a matching area_tag in the obsolete or displayed region list   */
                    /* and set it to NULL_AREA_TAG            */
                    PGOSDAreaDeleted(*(AREA_TAG *)(subtitle_msg->msg_pl));

                    /* If this is a logo, make sure we re-acquire it so */
                    /* we can re-draw when the area becomes available.  */
                    first_page_acquired = FALSE;

#ifdef MTH_RUNNING /* this needed when running with MTH or testplan */
                    /* clear the area from the stubs.c
                                    * database of area tags.
                                    */
                    free_area_tag(*(AREA_TAG *)(subtitle_msg->msg_pl));
#endif

                break;

                case SUB_EV_REM_GO_AND_SET_CALLBACK:
                    if(set_subcb_payload->remove_graphic_object)
                    {
#ifdef ENABLE_SCTE_SUBTITLES
                        /* EraseGraphicObjects() will remove all the graphic objects 
                         * without informing the clients. So, it is better the client
                         * itself clears the related GO so that all the state variables
                         * will reflect this. */
                         SCTE_GFX_RemoveMessage(); 
#endif
#ifdef CLOSED_CAPTIONS_USED
                         CCDestroyAllWindows();
#endif /* CLOSED_CAPTIONS_USED */
                         status = EraseGraphicObjects();
                    }
                    /* CQ1277984 : CC data  is not displaying properly (2nd line is missing-Intermittent).*/
                    if(set_subcb_payload->set_subtitle_callback)
                    {
                        SetSubtitleActionCallback();
                    }
                break;

#ifdef ENABLE_SCTE_SUBTITLES
                case SUB_EV_SCTE_SERVICE_CHANGE:
                {
                    SCTE_SUB_ServiceChange( payload );
                }
                    break;

                case SUB_EV_SCTE_SECTION_ACQUIRED:
                {
                    SCTE_SEC_SecArrived(payload);
                }
                    break;

                case SUB_EV_SCTE_PAGE_COMPLETE:
                {
                    SCTE_MSG_ParseMessage( );
                }
                    break;

                case SUB_EV_SCTE_PTS_EXPIRED:
                {
                    SCTE_GFX_DisplayMessage();
                }
                    break;

                case SUB_EV_SCTE_DISPLAY_DURATION_EXPIRED:
                {
                    SCTE_GFX_RemoveMessage();
                }
                    break;
#endif                
                default:
                break;
                }
            }
        }
        /* free the buffer obtained with OSSemPend */
        if(subtitle_msg) /* don't free a NULL buffer */
        {
            OSFreeMsgBuffer(subtitle_msg);
            /* Used for event profiling */
            EVENT_TRACE_SET_OUT_TIME(sub_event_profile);
        }
    } /* end while */
}

/****************************************************************************
 *
 * Function Name: Subtitle_Lock
 *
 * Description: This mutex lock is introduced to handle application set
 *              Exclusive area where multiple tasks has to access the same 
 *              global variables
 *
 * Parameters: None.
 *
 * Returns: None.
 *
 ***************************************************************************/
void Subtitle_Lock(void)
{
    SYSTEM_STATUS sysutil_status = SYSTEMUTIL_STATUS_FAILED;

    if ((OSGetTaskID() == g_subtitle_mutex.task_id)
        && (g_subtitle_mutex.locked_count!=0))
    {
        g_subtitle_mutex.locked_count = g_subtitle_mutex.locked_count + 1 ;
        sysutil_status = SYSTEMUTIL_STATUS_OK;
    }
    else
    {
        sysutil_status = SYSTEMUTIL_THR_MutexLock(&g_subtitle_mutex);
        g_subtitle_mutex.locked_count = 1;
        g_subtitle_mutex.task_id = OSGetTaskID();
    }

}

/****************************************************************************
 *
 * Function Name: Subtitle_Unlock
 *
 * Description: This mutex unlock is introduced to handle application set
 *              Exclusive area where multiple tasks has to access the same 
 *              global variables
 *
 * Parameters: None.
 *
 * Returns: None.
 *
 ***************************************************************************/
void Subtitle_Unlock()
{
    SYSTEM_STATUS sysutil_status = SYSTEMUTIL_STATUS_FAILED;
    bool is_already_unlocked = false;

    if (OSGetTaskID() == g_subtitle_mutex.task_id)
    {
        /* This is error handling case if Subtitle_Unlock, is called
           multiple times for single mutex lock */
        if (g_subtitle_mutex.locked_count > 0)
        {
            g_subtitle_mutex.locked_count = g_subtitle_mutex.locked_count - 1;
            sysutil_status = SYSTEMUTIL_STATUS_OK;
        }
        else
        {
            /* Mutex is already unlocked */
            is_already_unlocked = true;
        }
    }

    if ((0 == g_subtitle_mutex.locked_count) && (!(is_already_unlocked)))
    {
        
        g_subtitle_mutex.task_id = 0;
        sysutil_status = SYSTEMUTIL_THR_MutexUnlock(&g_subtitle_mutex);
    }
}

/****************************************************************************
 *
 * Function Name: ResetStoreStatus
 *
 * Description: Reset the store status maintained in the subtitle task
 *
 * Parameters: None.
 *
 * Returns: None.
 *
 ***************************************************************************/
void ResetStoreStatus (void)
{
    first_page_acquired = FALSE;
    store_status = WAITING_CURR_PG_COMP_SEGMENT;
}


/****************************************************************************
 *
 * Function Name: ResetTtxtStoreStatus ()
 *
 * Description: Reset the store status maintained in the subtitle task
 *
 * Parameters: None.
 *
 * Returns: None.
 *
 ***************************************************************************/
void ResetTtxtStoreStatus (void)
{
    ttxt_store_status = WAITING_CURR_TTXT_PG;
}


/*****************************************************************************
*  Copyright (c) 1995  : DMV - DigiMedia Vision
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in DigiMedia Vision Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :
*  Task/Module Name    :  Subtitle Data Filter Buffer
*  File Name           :  sdfbctl.c
*  Author              :  Andy Hayes
*  Originated          :  17/02/96 19:23:10
*
*  Description         :  Contains the task for the subtitle data filter buffer.
*                      :  Forms the interface between the DCHIP and the subtitle module.
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.29  $$Author:   muralitharans  $$Date:   May 19 2005 15:52:54  $
*
******************************************************************************/

/* ANSI includes */
#include <string.h>

/* General includes */
#include "type.h"
#include "ucos.h"
#ifdef USE_OSAL_INTERFACE_API
#include "osal.h"
#endif

/* HDI includes */
#include "hditype.h"
#include "hdievent.h"
#include "hdidemux.h"

/* API includes */
#include "apitype.h"
#include "apievent.h"
#include "apigui.h"
#include "apixdbg.h"
#ifdef CLOSED_CAPTIONS_USED
#include "apicc.h"
#endif

/* Intermodule includes */
#include "dfiltbuf.h"
#include "coretask.h"
#include "subevent.h"
#include "corehdi.h"
#include "pes.h"
#include "coredbg.h"
#ifdef ENABLE_STB_TTXT_SUPPORT
#include "ttxt_if.h"
#endif /* ENABLE_STB_TTXT_SUPPORT */
#ifdef ENABLE_TTML_SUBTITLES
#include "ttml_sub_if.h"
#endif
#ifdef CLOSED_CAPTIONS_USED
#include "cc.h"
#include "ccevent.h"
#endif /* CLOSED_CAPTIONS_USED */

/* Intramodule includes */
#include "sdfbuff.h"
#include "subtitle.h"
#include "sttype.h"
#include "stcnst.h"
#include "stadtpg.h"
#include "sttimers.h"
#include "stdraw.h"
#include "stadtdp.h"

#define SUBTITLE_PTS_DELAY (ULONG)90000  /* 0.7 second */

#define TTXT_SUB_PACKET_HEADER_LENGTH    7

/* Extern Variables */
extern OS_EVENT *SUB_EV_QUEUE;

#ifdef USE_OSAL_INTERFACE_API
extern OSAL_MUTEX g_sdf_buffer_mutex;
#else
extern OS_EVENT *g_sdf_buffer_mutex;
#endif

OS_EVENT *SDF_EV_QUEUE;

/* PTS FIFO buffer */
USHORT current_filter_qualifier = 0;
static UBYTE pts_buff[MAX_ITEMS_IN_PTS_BUFFER][5];
PTS_FIFO_BUFFER PTS_fifo_buffer = { 0, 0, 0, pts_buff };


/* Data filter buffer */
static BOOLEAN current_segment_complete = FALSE;

UBYTE sdf_buffer_data[SDF_BUFFER_SIZE];

SUB_FILTER_BUFFER_CLASS sub_filter_buffer_class =
{
    DfiltbufResetBuffer,
    SubfiltbufPacketStatus,
    DfiltbufPacketLength,
    DfiltbufSkipPacketHeader,
    DfiltbufSkipPacketPayload,
    DfiltbufReadByte,
    DfiltbufReqTransferPacketOut,
    DfiltbufReqTransferIn,
    DfiltbufTransferredDataOut,
    DfiltbufTransferredDataIn,
    SubFiltBufGetHeaderInfo
};


SUB_FILTER_BUFFER sdf_buffer =
{
   &sub_filter_buffer_class,   /* Class pointer */
   SDF_BUFFER_SIZE,            /* Buffer size   */
   SDF_BUFFER_SIZE,            /* Space         */
   0,                          /* Read index    */
   0,                          /* Write index   */
   0,                          /* Next packet start index */
   0,
   /* rearranged the member as word aligned */
   &sdf_buffer_data[0],        /* Array to hold buffer data */
   FALSE,                      /* Overflow flag */
   FALSE
};

SDF_BUFF_MUTEX f_sdf_sync;

static SUBTITLE_SEGMENT_INFO curr_segment_params;

static USHORT current_pid = 0x400;
static USHORT current_composition_pg_id = 1;
static USHORT current_ancillary_pg_id = 0;

/* Teletext Subtitle */
static USHORT current_magazine_no;
static USHORT current_page_no;
static BOOLEAN current_ttxt_pg_complete = FALSE;
extern UBYTE Hamming8_4[];

static void ResetBuffersAndFilter(PTS_FIFO_BUFFER *PTS_buffer, SUB_FILTER_BUFFER *data_filter_buffer, USHORT pid, USHORT comp_pg_id, USHORT anc_pg_id);
static STATUS CheckForNewSubtitleSegment(SUBTITLE_SEGMENT_INFO *ptr_curr_segment_params);
static STATUS CheckForMoreSubtitleSegments(SUBTITLE_SEGMENT_INFO *ptr_curr_segment_params);
static void CreateDummyPTS(PTS_VALUE input_PTS, ULONG delay);
static void ResetPTSBuffer(PTS_FIFO_BUFFER *PTS_buffer);
static STATUS PutPTSInBuffer(PTS_VALUE input_PTS);
static STATUS GetPTSFromBuffer(PTS_VALUE output_PTS);
static STATUS CheckForPageSegment(PES_PL_SUBTITLE_PES_PACKET_COMPLETE *packet_payload);
static void GetSubHeaderInfo(DATA_FILTER_BUFFER *self, UBYTE **pos, ULONG *length, SUBTITLE_SEGMENT_INFO *segment_info);

/* Teletext Subtitle */
static void ResetTtxtBuffersAndFilter (    PTS_FIFO_BUFFER *PTS_buffer, SUB_FILTER_BUFFER *data_filter_buffer,
                                        USHORT pid,USHORT maga_no, USHORT pg_no);
static STATUS CheckForTtxtSubPageComplete (void);
static STATUS CheckForTtxtSubPage (PES_PL_SUBTITLE_PES_PACKET_COMPLETE *packet_payload);
static STATUS CheckForMoreTtxtPackets(void);

#ifdef ENABLE_EVENT_PROFILING

static EVENT_INFO_NODE sdf_events[SDF_MAX_EVENT+1];
EVENT_PROFILING sdf_event_profile = {
                                        "SDFTask",
                                        SDF_MAX_EVENT,
                                        0,
                                        sdf_events
                                     };
#endif /* ENABLE_EVENT_PROFILING */

/*******************************************************************************
 *
 *  Function Name : SubDataFilterTask
 *  Description   :
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
void SubDataFilterTask (void *data)
{
    OSMsg *sdf_msg;
    UBYTE err;
    ULONG task_event;
    void *payload;
    SDF_PL_SERVICE_CHANGE *service_change_payload;
    SDF_PL_TTXT_SERVICE_CHANGE *service_ttxt_change_payload;
    SDF_PL_TTML_SERVICE_CHANGE *service_ttml_change_payload;
    PES_PL_SUBTITLE_PACKET_CORRUPT *data_corrupt_payload;
    USHORT segment_status;
    ULONG ret_ev;
    BOOLEAN init_success = TRUE;
#ifdef _IN_SUBSIM
    BOOLEAN sub_data_filter_task_running = TRUE;
#endif
#ifdef ENABLE_TTML_SUBTITLES
    BOOLEAN ttml_player_running = FALSE;
#endif

    OSSemPend (task_sync_sem, 0,  &err);

    f_sdf_sync.locked = 0;
    f_sdf_sync.mutex = g_sdf_buffer_mutex;

#ifndef _IN_SUBSIM
    SDF_Lock();
    sdf_buffer.class->ResetBuffer((DATA_FILTER_BUFFER *)&sdf_buffer);
    SDF_UnLock();
#endif

    OSSemPost(task_sync_sem);

    /* We cannot check the number of PES filters because it deppends on
    the demux being used in each particular xconnection */
    if ((PesAllocateSubtitleFilter(SUBTITLE_DATA_FILTER_ID)) != OK)
    {
         init_success = FALSE;
    }

    if (init_success == TRUE)
    {
#ifdef _IN_SUBSIM
        while (sub_data_filter_task_running == TRUE)
#else
        for(;;)
#endif
        {
#ifdef _IN_SUBSIM
            sub_data_filter_task_running = FALSE;
#endif
            sdf_msg = OSQPend (SDF_EV_QUEUE, 0, &err);

            if (err == OS_TIMEOUT) /* a timeout causes a pseudo message to be generated */
            {
                sdf_msg = NULL;  /* ensure msg is NULL to prevent accidental freeing */
            }
            else
            {
                task_event = sdf_msg->msg_ev;
                payload = sdf_msg->msg_pl;

                /* Used for event profiling */
                EVENT_TRACE_SET_IN_TIME(sdf_event_profile, task_event);

#ifdef CLOSED_CAPTIONS_USED
                /* Send the message to CC for checking processing */
                if((task_event >= SDF_EV_CC_RESET) && (task_event <= SUBTITLE_EV_CCS_DECODER_SERVICE_TIMER_EXPIRED))
                {
                    ProcessCCMessage(sdf_msg);
                }
                else
#endif /* CLOSED_CAPTIONS_USED */
                {
                    switch (task_event)     /* task event interpreter */    /* lint !e644 */
                    {
#ifdef ENABLE_TTML_SUBTITLES
                    case SDF_EV_START_TTML_SUBTITLES:
                        TTML_SUB_DBG((CORE_SEVERITY_MILESTONE, INS_FILE_LINE, "SubDataFilterTask", "SDF_EV_START_TTML_SUBTITLES: ttml_player_running = %d. now inform cappress to present subtitles", ttml_player_running));
                        if(TRUE == ttml_player_running)
                        {
                            TtmlPauseSubtitles(FALSE);
                        }
                        break;

                    case SDF_EV_STOP_TTML_SUBTITLES:
                        TTML_SUB_DBG((CORE_SEVERITY_MILESTONE, INS_FILE_LINE, "SubDataFilterTask", "SDF_EV_STOP_TTML_SUBTITLES: ttml_player_running = %d. now inform cappress NOT to present subtitles", ttml_player_running));

                        if(TRUE == ttml_player_running)
                        {
                            TtmlPauseSubtitles(TRUE);
                        }
                        break;


                    case SDF_EV_UNDERFLOW_TTML_SUBTITLES:
                        TTML_SUB_DBG((CORE_SEVERITY_MILESTONE, INS_FILE_LINE, "SubDataFilterTask", "SDF_EV_UNDERFLOW_TTML_SUBTITLES: ttml_player_running = %d. now inform cappress NOT to present subtitles", ttml_player_running));
                        if(TRUE == ttml_player_running)
                        {
                            TtmlUpdatePlaybackBufferedStatus(TRUE);
                        }
                        break;

                    case SDF_EV_UNDERFLOW_RECOVERED_TTML_SUBTITLES:
                        TTML_SUB_DBG((CORE_SEVERITY_MILESTONE, INS_FILE_LINE, "SubDataFilterTask", "SDF_EV_UNDERFLOW_RECOVERED_TTML_SUBTITLES: ttml_player_running = %d. now inform cappress to present subtitles", ttml_player_running));
                        if(TRUE == ttml_player_running)
                        {
                            TtmlUpdatePlaybackBufferedStatus(FALSE);
                        }
                        break;

                    case SDF_EV_CLEAR_TTML_DEVICE:
                        TTML_SUB_DBG((CORE_SEVERITY_MILESTONE, INS_FILE_LINE, "SubDataFilterTask", "SDF_EV_CLEAR_TTML_DEVICE: ttml_player_running = %d. restart cappres palyer", ttml_player_running));
                        if(TRUE == ttml_player_running)
                        {
                            TtmlClearBuffer();
                        }
                        break;

                    case SDF_EV_TTML_DISABLE_SUBTITLES:
                    {
                        service_ttml_change_payload = (SDF_PL_TTML_SERVICE_CHANGE *)payload;          /* lint !e644 */
                        TTML_SUB_DBG((CORE_SEVERITY_MILESTONE, INS_FILE_LINE, "SubDataFilterTask", "SDF_EV_DISABLE_SUBTITLES"));

                        if(TRUE == ttml_player_running)
                        {
                            /* Stop TTML Player */
                            TtmlPlayerStop( );
                            ttml_player_running = FALSE;

                            (void) PesDisableTTMLSubtitleFifo(SUBTITLE_DATA_FILTER_ID,
                                                         service_ttml_change_payload->xconnection);

                            current_segment_complete = FALSE;
                        }
                    }
                    break;

                    case SDF_EV_TTML_SERVICE_CHANGE:
                    {
                        /* Reconfigure data filter to cause reset */
                        service_ttml_change_payload = (SDF_PL_TTML_SERVICE_CHANGE *)payload;          /* lint !e644 */
                        current_pid = service_ttml_change_payload->pid;

                        TTML_SUB_DBG((CORE_SEVERITY_MILESTONE, INS_FILE_LINE, "SubDataFilterTask", "SDF_EV_TTML_SERVICE_CHANGE: ttml_player_running = %d", ttml_player_running));

                        if(FALSE == ttml_player_running)
                        {
                            /* Increment filter qualifier, it should never be ZERO */
                            current_filter_qualifier += 1;
                            if (current_filter_qualifier == 0)
                            {
                                current_filter_qualifier = 1;
                            }

                            TTML_SUB_DBG((CORE_SEVERITY_MILESTONE, INS_FILE_LINE, "SubDataFilterTask", "SDF_EV_SERVICE_CHANGE"));
                            TTML_SUB_DBG((CORE_SEVERITY_MILESTONE, INS_FILE_LINE, "SubDataFilterTask", "PesConfigureSubtitleFilter().. req_pid: 0x%x,",
                                        service_ttml_change_payload->pid));

                            (void) PesConfigureTTMLSubtitleFifo(SUBTITLE_DATA_FILTER_ID,
                                                          current_filter_qualifier,
                                                          current_pid,
                                                          service_ttml_change_payload->xconnection);

                            (void)SetCurrentSubtitleLanguage(&service_ttml_change_payload->lang,(ULONG)TTML_SUBTITLE);

                            TtmlPlayerStart ();
                            ttml_player_running = TRUE;

                            current_segment_complete = FALSE;
                        }
                        else
                        {
                            /* <NOTE>:: Currently there is no such scenarios where without disable
                                        TTML player invoking "SDF_EV_TTML_SERVICE_CHANGE" event
                                        once again. So now we are keeping if...else to follow
                                        Misra C coding.....Later if such scenarios raise then we have
                                        to add appropriate code snippets to avoid such scenarios.
                             */
                             TTML_SUB_DBG((CORE_SEVERITY_MILESTONE, INS_FILE_LINE, "SubDataFilterTask", "ERROR::TTML Player is already in running mode..."));
                        }
                    }
                    break;

                    case SDF_EV_SET_TTML_SUBTITLE_PID:
                    {
                        service_ttml_change_payload = (SDF_PL_TTML_SERVICE_CHANGE *)payload;
                        current_pid = service_ttml_change_payload->pid;
                        TTML_SUB_DBG((CORE_SEVERITY_MILESTONE, INS_FILE_LINE, "SubDataFilterTask", "SDF_EV_SET_TTML_SUBTITLE_PID"));

                        if(FALSE == ttml_player_running ||
                                        (XCIsNWFilePlaybackXConnection(service_ttml_change_payload->xconnection)
                                                && IsNWFilePbkPMTUpdated(service_ttml_change_payload->xconnection)))
                        {
                            (void) SetTTMLSubtitleConsumerPid (service_ttml_change_payload->xconnection,current_pid);
                        }
                        else
                        {
                            /* <NOTE>:: Currently there is no such scenarios where without disable
                                        setting new pid for TTML. So now we are keeping if...else
                                        to follow Misra C coding.....Later if such scenarios raise
                                        then we have to add appropriate code snippets to avoid such
                                        scenarios.
                             */
                             TTML_SUB_DBG((CORE_SEVERITY_MILESTONE, INS_FILE_LINE, "SubDataFilterTask", "ERROR::TTML Player is running, first disable TTML player and then set new pid..."));
                        }
                    }
                    break;
#endif /* ENABLE_TTML_SUBTITLES */
#if defined(ENABLE_NWFILE_PLAYBACK) || defined(DVB_SUBTITLE_PAUSE_SUPPORT) /* CQ960162 */
                    case SDF_EV_START_SUBTITLES:
                        DVB_SUB_DBG((CORE_SEVERITY_MILESTONE, INS_FILE_LINE, "SubDataFilterTask", "SDF_EV_START_SUBTITLES"));

                        (void) OSQEasyPostSync(NULL,
                                               0,
                                               SUB_EV_QUEUE ,
                                               SDF_TASK,
                                               SUB_TASK,
                                               SUB_EV_START_SUBTITLES,
                                               &ret_ev,
                                               NULL,
                                               0
                                              );
                        break;

                    case SDF_EV_STOP_SUBTITLES:
                        DVB_SUB_DBG((CORE_SEVERITY_MILESTONE, INS_FILE_LINE, "SubDataFilterTask", "SDF_EV_STOP_SUBTITLES"));
                        SetCurrentSubtitleType(STANDARD_NONE);
                        (void) OSQEasyPostSync(NULL,
                                               0,
                                               SUB_EV_QUEUE ,
                                               SDF_TASK,
                                               SUB_TASK,
                                               SUB_EV_STOP_SUBTITLES,
                                               &ret_ev,
                                               NULL,
                                               0
                                              );

                        break;
#endif /* ENABLE_NWFILE_PLAYBACK / DVB_SUBTITLE_PAUSE_SUPPORT */
                    /* Disable subtitle message from Service Monitor - reset subtitles and buffer and disable DCHIP. */

                    /* **************************** */
                    /* * SDF_EV_DISABLE_SUBTITLES * */
                    /* **************************** */
                    case SDF_EV_DISABLE_SUBTITLES:
                    {
                        DVB_SUB_DBG((CORE_SEVERITY_MILESTONE, INS_FILE_LINE, "SubDataFilterTask", "SDF_EV_DISABLE_SUBTITLES"));
                        SetCurrentSubtitleType(STANDARD_NONE);
                        ResetPTSBuffer(&PTS_fifo_buffer);

                        (void) PesDisableSubtitleFilter(SUBTITLE_DATA_FILTER_ID);

                        /* Wait for subtitles to reset before resetting subtitle data filter buffer and proceeding */
                        (void) OSQEasyPostSync(NULL,
                                               0,
                                               SUB_EV_QUEUE ,
                                               SDF_TASK,
                                               SUB_TASK,
                                               SUB_EV_SERVICE_CHANGE,
                                               &ret_ev,
                                               NULL,
                                               0
                                              );

                        current_segment_complete = FALSE;
                        SDF_Lock();
                        sdf_buffer.class->ResetBuffer((DATA_FILTER_BUFFER *)&sdf_buffer);
                        SDF_UnLock();
                    }
                    break;


                    /* **************************** */
                    /* * SDF_EV_DISABLE_TTXT_SUBTITLES * */
                    /* **************************** */
                    case SDF_EV_DISABLE_TTXT_SUBTITLES:
                    {
                        TTXT_SUB_DBG((CORE_SEVERITY_MILESTONE, INS_FILE_LINE,"SubDataFilterTask", "SDF_EV_DISABLE_TTXT_SUBTITLES"));

                        ResetPTSBuffer (&PTS_fifo_buffer);
                        (void) PesDisableSubtitleFilter (SUBTITLE_DATA_FILTER_ID);

                        (void) OSQEasyPostSync(NULL,
                                                                0,
                                                                SUB_EV_QUEUE ,
                                                                SDF_TASK,
                                                                SUB_TASK,
                                                                SUB_EV_TTXT_SERVICE_CHANGE,
                                                                &ret_ev,
                                                                NULL,
                                                                0
                                                                );

                        current_ttxt_pg_complete = FALSE;
                        SDF_Lock();
                        sdf_buffer.class->ResetBuffer((DATA_FILTER_BUFFER *)&sdf_buffer);
                        SDF_UnLock();
                    }
                    break;

                    /* ************************* */
                    /* * SDF_EV_SERVICE_CHANGE * */
                    /* ************************* */

                    /* New PID message from service monitor  - Reset the buffer, reload DCHIP with PID  */
                    /* Should have received DISABLE_SUBTITLES message first */
                    case SDF_EV_SERVICE_CHANGE:
                    {
                        /* Reconfigure data filter to cause reset */
                        service_change_payload = (SDF_PL_SERVICE_CHANGE *)payload;          /* lint !e644 */
                        current_pid = service_change_payload->pid;
                        current_composition_pg_id = service_change_payload->composition_pg_id;
                        current_ancillary_pg_id = service_change_payload->ancillary_pg_id;
                        (void)SetCurrentSubtitleLanguage(&service_change_payload->lang,(ULONG)DVB_TEXT_SUBTITLE);
                        SetCurrentSubtitleType(STANDARD_DVB_SUBTITLE);

                        current_segment_complete = FALSE;

                        /* Increment filter qualifier, it should never be ZERO */
                        current_filter_qualifier += 1;
                        if (current_filter_qualifier == 0)
                        {
                            current_filter_qualifier = 1;
                        }

                        DVB_SUB_DBG((CORE_SEVERITY_MILESTONE, INS_FILE_LINE, "SubDataFilterTask", "SDF_EV_SERVICE_CHANGE"));
                        DVB_SUB_DBG((CORE_SEVERITY_MILESTONE, INS_FILE_LINE, "SubDataFilterTask", "PesConfigureSubtitleFilter().. req_pid: 0x%x, req_comp_pg_id: %d, req_anci_pg_id: %d",
                                    service_change_payload->pid,
                                    service_change_payload->composition_pg_id,
                                    service_change_payload->ancillary_pg_id));

#if defined(ENABLE_NWFILE_PLAYBACK) || defined(DVB_SUBTITLE_PAUSE_SUPPORT) /* CQ960162 */
                        (void) PesDisableSubtitleFilter(SUBTITLE_DATA_FILTER_ID);
                        ResetPTSBuffer(&PTS_fifo_buffer);
                        /* Wait for subtitles to reset before resetting subtitle data filter buffer and proceeding */
                        (void) OSQEasyPostSync(NULL,
                                               0,
                                               SUB_EV_QUEUE ,
                                               SDF_TASK,
                                               SUB_TASK,
                                               SUB_EV_SERVICE_CHANGE,
                                               &ret_ev,
                                               NULL,
                                               0 );
                        SDF_Lock();
                        sdf_buffer.class->ResetBuffer((DATA_FILTER_BUFFER *)&sdf_buffer);
                        SDF_UnLock();
#endif /* ENABLE_NWFILE_PLAYBACK / DVB_SUBTITLE_PAUSE_SUPPORT */

                        (void) PesConfigureSubtitleFilter(SUBTITLE_DATA_FILTER_ID,
                                                          current_filter_qualifier,
                                                          current_pid,
                                                          current_composition_pg_id,
                                                          current_ancillary_pg_id
                                                         );
                    }
                    break;

                    /* *******************************  */
                    /* * SDF_EV_TTXT_SERVICE_CHANGE * */
                    /* ******************************* */
                    case SDF_EV_TTXT_SERVICE_CHANGE:
                    {
                        /* Reconfigure data filter to cause reset */
                        service_ttxt_change_payload = (SDF_PL_TTXT_SERVICE_CHANGE *)payload;

                        current_pid = service_ttxt_change_payload->pid;
                        current_magazine_no = service_ttxt_change_payload->magazine_no;
                        current_page_no = service_ttxt_change_payload->page_no;
                        (void)SetCurrentSubtitleLanguage(&service_ttxt_change_payload->lang,(ULONG)TELETEXT_SUBTITLE);
                        current_ttxt_pg_complete = FALSE;
                        current_filter_qualifier += 1;
                        TTXT_SUB_DBG((CORE_SEVERITY_MILESTONE, INS_FILE_LINE, "SubDataFilterTask",
                            "Received SDF_EV_TTXT_SERVICE_CHANGE Required: Pid:%d Mag_no:%d pg_no:0x%x Lang:%c%c%c",
                                current_pid,
                                current_magazine_no,
                                current_page_no,
                                service_ttxt_change_payload->lang.lang[0],
                                service_ttxt_change_payload->lang.lang[1],
                                service_ttxt_change_payload->lang.lang[2]));
                        /* Increment filter qualifier, it should never be ZERO */
                        current_filter_qualifier += 1;
                        if (current_filter_qualifier == 0)
                        {
                            current_filter_qualifier = 1;
                        }
                        (void) PesConfigureTtxtSubtitleFilter (SUBTITLE_DATA_FILTER_ID,
                                                               current_filter_qualifier,
                                                               current_pid,
                                                               current_magazine_no,
                                                               current_page_no);
                    }
                    break;

#ifdef ENABLE_STB_TTXT_SUPPORT
                    /* *******************************    */
                    /* * SDF_EV_TTXT_MAGAZINE_SERVICE_CHANGE * */
                    /* ******************************* */
                    case SDF_EV_TTXT_MAGAZINE_SERVICE_CHANGE:
                    {
                        SDF_PL_TTXT_MAGAZINE_SERVICE_CHANGE *service_ttxt_magazine_change_payload;

                        /* Reconfigure data filter to cause reset */
                        service_ttxt_magazine_change_payload = (SDF_PL_TTXT_MAGAZINE_SERVICE_CHANGE *)payload;

                        current_pid = service_ttxt_magazine_change_payload->pid;
                        TTXT_SUB_DBG((CORE_SEVERITY_MILESTONE, INS_FILE_LINE,"SubDataFilterTask", "SDF_EV_TTXT_MAGAZINE_SERVICE_CHANGE: Required: Pid: %d, osd_tag: 0x%X\n",
                                        service_ttxt_magazine_change_payload->pid,
                                        service_ttxt_magazine_change_payload->osd_tag ));
                        /* Increment filter qualifier, it should never be ZERO */
                        current_filter_qualifier += 1;
                        if (current_filter_qualifier == 0)
                        {
                            current_filter_qualifier = 1;
                        }

                        TeletextMagazineStart( service_ttxt_magazine_change_payload->osd_tag);
                        (void) PesConfigureTtxtMagazineFilter(   SUBTITLE_DATA_FILTER_ID,
                                                                                current_filter_qualifier,
                                                                                current_pid);
                    }
                    break;

                    /***************************************/
                    /*      SDF_EV_DISABLE_TTXT_MAGAZINE       */
                    /***************************************/
                    case SDF_EV_DISABLE_TTXT_MAGAZINE:
                    {
                        TTXT_SUB_DBG((CORE_SEVERITY_MILESTONE, INS_FILE_LINE,"SubDataFilterTask", "SDF_EV_DISABLE_TTXT_MAGAZINE"));

                        (void) PesDisableSubtitleFilter (SUBTITLE_DATA_FILTER_ID);
                        TeletextMagazineStop( );

                        /* inform the Application so that the Teletext Mode can be turned Off */
                        (void) OSQEasyPost(NULL,0,APP_EV_QUEUE,SDF_TASK,APP_TASK,EV_TTXT_MAGAZINE_STOPPED);

                    }
                    break;
#endif /*ENABLE_STB_TTXT_SUPPORT*/

                    /* ********************************** */
                    /* * PES_EV_SUBTITLE_PACKET_CORRUPT * */
                    /* ********************************** */

                    /* Data corrupt message from filter  - Reset the buffer, reload Demux  */
                    case PES_EV_SUBTITLE_PACKET_CORRUPT:
                    {

                        DVB_SUB_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE, "SubDataFilterTask", "PES_EV_SUBTITLE_PACKET_CORRUPT"));

                        data_corrupt_payload = (PES_PL_SUBTITLE_PACKET_CORRUPT *)payload;

                        if ((data_corrupt_payload->filter_qualifier == current_filter_qualifier) &&
                            (data_corrupt_payload->pes_data_filter_id == SUBTITLE_DATA_FILTER_ID))
                        {

                            DVB_SUB_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE, "SubDataFilterTask", "...Reset_buff- pid: 0x%x, comp_pg_id: %d, anci_pg_id: %d",
                                        current_pid,
                                        current_composition_pg_id,
                                        current_ancillary_pg_id));

                            SDF_Lock();
                            ResetBuffersAndFilter(&PTS_fifo_buffer,
                                                    &sdf_buffer,
                                                    current_pid,
                                                    current_composition_pg_id,
                                                    current_ancillary_pg_id
                                                    );  /* lint !e644 */
                            SDF_UnLock();
                        }
                    }
                    break;

                    /* *************************************** */
                    /* * PES_EV_TTXT_SUBTITLE_PACKET_CORRUPT * */
                    /* **************************************** */
                    /* Data corrupt message from filter  - Reset the buffer, reload Demux  */
                    case PES_EV_TTXT_SUBTITLE_PACKET_CORRUPT:
                    {
                        TTXT_SUB_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE,"SubDataFilterTask", "PES_EV_TTXT_SUBTITLE_PACKET_CORRUPT"));

                        data_corrupt_payload = (PES_PL_SUBTITLE_PACKET_CORRUPT *)payload;
                        if ((data_corrupt_payload->filter_qualifier == current_filter_qualifier) &&
                            (data_corrupt_payload->pes_data_filter_id == SUBTITLE_DATA_FILTER_ID))
                        {
                            SDF_Lock();
                            ResetTtxtBuffersAndFilter (&PTS_fifo_buffer,
                                                                        &sdf_buffer,
                                                                        current_pid,
                                                                        current_magazine_no,
                                                                        current_page_no	);  /* lint !e644 */
                            SDF_UnLock();
                        }
                    }
                    break;

                    /* ******************************* */
                    /* * SDF_EV_DATA_TRANSFERRED_OUT * */
                    /* ******************************* */

                    /* Data transferred out of the buffer - from the SUBTITLE module  */
                    /* Reset the data filter if corruption is detected */
                    case SDF_EV_DATA_TRANSFERRED_OUT:
                    {

                        SDF_DBG((CORE_SEVERITY_MILESTONE, INS_FILE_LINE, "SubDataFilterTask", "SDF_EV_DATA_TRANSFERRED_OUT"));

                        current_segment_complete = FALSE;
                        /*if wait_for_pes_packet_complete == FALSE*/
                        if(CheckForMoreSubtitleSegments(&curr_segment_params) == PS_PACKET_CORRUPT)
                        {

                            DVB_SUB_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE, "SubDataFilterTask", "...Reset_buff- pid: 0x%x, comp_pg_id: %d, anci_pg_id: %d",
                                        current_pid,
                                        current_composition_pg_id,
                                        current_ancillary_pg_id));

                            SDF_Lock();
                            ResetBuffersAndFilter(&PTS_fifo_buffer,
                                                    &sdf_buffer,
                                                    current_pid,
                                                    current_composition_pg_id,
                                                    current_ancillary_pg_id
                                                    );
                            SDF_UnLock();
                        }
                    }
                    break;

                    /* ************************************* */
                    /* * SDF_EV_TTXT_DATA_TRANSFERRED_OUT * */
                    /* ************************************** */
                    /* Data transferred out of the buffer - from the SUBTITLE module  */
                    /* Reset the data filter if corruption is detected */
                    case SDF_EV_TTXT_DATA_TRANSFERRED_OUT:
                    {
                        SDF_DBG((CORE_SEVERITY_MILESTONE, INS_FILE_LINE,"SubDataFilterTask", "SDF_EV_TTXT_DATA_TRANSFERRED_OUT"));

                        current_ttxt_pg_complete = FALSE;

                        if(CheckForMoreTtxtPackets() == PS_PACKET_INCOMPLETE)
                        {
                            TTXT_SUB_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE,"SubDataFilterTask", "SDF_EV_TTXT_DATA_TRANSFERRED_OUT"));
                        }
                    }
                    break;

                    /* *********************************** */
                    /* * SUB_EV_SUBTITLE_PACKET_COMPLETE * */
                    /* *********************************** */
                    case SUB_EV_SUBTITLE_PACKET_COMPLETE:
                    {

                        SDF_DBG((CORE_SEVERITY_MILESTONE, INS_FILE_LINE, "SubDataFilterTask", "SUB_EV_SUBTITLE_PACKET_COMPLETE- curr_seg_comp: %d",
                                    current_segment_complete));

                        if(current_segment_complete == FALSE) /* Ensure that do not check when segment has */
                        {                                        /* already been found to be complete.       */
                                                                /* Effectively means that after an event from */
                                                                /* from the Demux has been received, it ignores  */
                                                                /* any other interrupts from the Demux until the */
                                                                /* subtitle task transfers data out.          */
                            segment_status = CheckForNewSubtitleSegment(&curr_segment_params);

                            if(segment_status == PS_PACKET_COMPLETE)
                            {
                                current_segment_complete = TRUE;
                            }
                            if(segment_status == PS_PACKET_CORRUPT)
                            {

                                DVB_SUB_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE, "SubDataFilterTask", "...Reset_buff- pid: 0x%x, comp_pg_id: %d, anci_pg_id: %d",
                                        current_pid,
                                        current_composition_pg_id,
                                        current_ancillary_pg_id));

                                SDF_Lock();
                                ResetBuffersAndFilter(&PTS_fifo_buffer,
                                                      &sdf_buffer,
                                                      current_pid,
                                                      current_composition_pg_id,
                                                      current_ancillary_pg_id
                                                     );
                                SDF_UnLock();
                            }
                        }
                    }
                    break;

                    /* ***************************************** */
                    /* * SUB_EV_TTXT_SUBTITLE_PACKET_COMPLETE * */
                    /* ***************************************** */
                    case SUB_EV_TTXT_SUBTITLE_PACKET_COMPLETE:
                    {
                        SDF_DBG((CORE_SEVERITY_MILESTONE, INS_FILE_LINE,"SubDataFilterTask", "SUB_EV_TTXT_SUBTITLE_PACKET_COMPLETE %d", current_ttxt_pg_complete ));
                        if (current_ttxt_pg_complete == FALSE)
                        {
                            /* Ensure that do not check when segment has */
                            /* already been found to be complete.       */
                            /* Effectively means that after an event from */
                            /* from the Demux has been received, it ignores  */
                            /* any other interrupts from the Demux until the */
                            /* subtitle task transfers data out.          */
                            segment_status = CheckForTtxtSubPageComplete ();
                            if (segment_status == NO_PTS_IN_BUFFER)
                            {
                                SDF_Lock();
                                ResetTtxtBuffersAndFilter (&PTS_fifo_buffer,
                                                           &sdf_buffer,
                                                           current_pid,
                                                           current_magazine_no,
                                                           current_page_no);
                                SDF_UnLock();
                            }
                        }
                    }
                    break;

                    /* ********************************************* */
                    /* * PES_EV_TTXT_SUBTITLE_PES_PACKET_COMPLETE *  */
                    /* ********************************************* */
                    case PES_EV_TTXT_SUBTITLE_PES_PACKET_COMPLETE:
                    {
                        PES_PL_SUBTITLE_PES_PACKET_COMPLETE *packet_payload = (PES_PL_SUBTITLE_PES_PACKET_COMPLETE *)payload;

                        if ((packet_payload->filter_qualifier ==  current_filter_qualifier) &&
                            (packet_payload->pes_data_filter_id ==  SUBTITLE_DATA_FILTER_ID))
                        {
                            SDF_DBG((CORE_SEVERITY_MILESTONE, INS_FILE_LINE,"SubDataFilterTask", "PES_EV_TTXT_SUBTITLE_PES_PACKET_COMPLETE"));
                            /* PTS buffer overflow, so reset the buffer */
                            if (CheckForTtxtSubPage (packet_payload) != OK)
                            {
                                SDF_Lock();
                                ResetTtxtBuffersAndFilter (&PTS_fifo_buffer,
                                                           &sdf_buffer,
                                                           current_pid,
                                                           current_magazine_no,
                                                           current_page_no);
                                SDF_UnLock();
                            }
                        }
                    }
                    break;

                    /* *************************************** */
                    /* * PES_EV_SUBTITLE_PES_PACKET_COMPLETE * */
                    /* *************************************** */
                    case PES_EV_SUBTITLE_PES_PACKET_COMPLETE:
                    {
                        PES_PL_SUBTITLE_PES_PACKET_COMPLETE *packet_payload = (PES_PL_SUBTITLE_PES_PACKET_COMPLETE *)payload;

                        SDF_DBG((CORE_SEVERITY_MILESTONE, INS_FILE_LINE, "SubDataFilterTask", "PES_EV_SUBTITLE_PES_PACKET_COMPLETE"));

                        if ((packet_payload->filter_qualifier ==  current_filter_qualifier) &&
                            (packet_payload->pes_data_filter_id ==  SUBTITLE_DATA_FILTER_ID))
                        {
                            /* PTS buffer overflow, so reset the buffer */
                            if(CheckForPageSegment(packet_payload) != OK)
                            {

                                DVB_SUB_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE, "SubDataFilterTask", "...Reset_buff- pid: 0x%x, comp_pg_id: %d, anci_pg_id: %d",
                                        current_pid,
                                        current_composition_pg_id,
                                        current_ancillary_pg_id));
                                SDF_Lock();
                                ResetBuffersAndFilter(&PTS_fifo_buffer,
                                                      &sdf_buffer,
                                                      current_pid,
                                                      current_composition_pg_id,
                                                      current_ancillary_pg_id);
                                SDF_UnLock();
                            }
                        }

                    }
                    break;

                    default:
                        break;

                    }    /* End of switch */
                    if(sdf_msg) /* don't free a NULL buffer */
                    {
                        OSFreeMsgBuffer(sdf_msg);

                        /* Used for event profiling */
                        EVENT_TRACE_SET_OUT_TIME(sdf_event_profile);
                    }
                }
            }
        }    /* End of while(1)*/
    }    /* End of if ... */
    else
    {
#ifndef _IN_SUBSIM
        /* Problem initialising PES filter. */
        /* But we do free events off the stack so as not to hold up other tasks*/
        for(;;)
        {
            sdf_msg = OSQPend (SDF_EV_QUEUE, 0, &err);
            if(sdf_msg) /* don't free a NULL buffer */
            {
                OSFreeMsgBuffer(sdf_msg);
            }
        }
#endif
    }
}


/*******************************************************************************
 *
 *  Function Name : CheckForTtxtSubPageComplete
 *  Description   : Checks if there is there all packets for one teletext page is in the buffer.
                     If there is, informs the SUBTITLE task that a page is available for transfer.
                     If it is detected that the data is corrupted, the DCHIP is reset and reloaded
 *
 *  Parameters    : Pointer to the data buffer object
 *   Returns       : OK if the buffer contents are not corrupt
                         PS_PACKET_CORRUPT otherwise
 *
 ******************************************************************************/
static STATUS CheckForTtxtSubPageComplete (void)
{
    static UBYTE page_no = 0xFF;
    SUB_PL_TTXT_PAGE_READY  ttxt_message_pld;
    PTS_VALUE page_PTS = { 0, 0, 0, 0, 0 };
    STATUS PTS_status = NO_PTS_IN_BUFFER;
    STATUS page_status;
    UBYTE header_buffer[TTXT_SUB_PACKET_HEADER_LENGTH];
    UBYTE *ptr_data = NULL;
    ULONG bytes_in_buffer;
    UBYTE PacktAddr1;
    UBYTE PacktAddr2;
    UBYTE page_no_units;
    UBYTE page_no_tens;
    UBYTE mag_no;
    UBYTE packet_no;
    UBYTE packet_count = 0;
    ULONG read_index, bytes_to_end_of_buffer = 0;

    SDF_Lock();
    page_status  = SubfiltbufTtxtPacketStatus((DATA_FILTER_BUFFER *) &sdf_buffer) ;
    if (page_status == PS_PACKET_COMPLETE)
    {
        ptr_data = sdf_buffer.data + sdf_buffer.read_index;
        bytes_in_buffer = (sdf_buffer.buffer_size) - (sdf_buffer.space);

        while (bytes_in_buffer > 0)
        {
            read_index = (ptr_data - sdf_buffer.data);
            bytes_to_end_of_buffer = sdf_buffer.buffer_size - read_index;

            if (bytes_to_end_of_buffer > TTXT_SUB_PACKET_HEADER_LENGTH)
            {
                memcpy (header_buffer,
                                ptr_data,
                                TTXT_SUB_PACKET_HEADER_LENGTH);
            }
            else
            {
                memcpy (header_buffer, ptr_data, bytes_to_end_of_buffer );
                memcpy (header_buffer + bytes_to_end_of_buffer,
                                sdf_buffer.data,
                                (TTXT_SUB_PACKET_HEADER_LENGTH - bytes_to_end_of_buffer));
            }

            /* Get magazine_no & packet_no */
            PacktAddr1 = Hamming8_4[header_buffer[2]];
            PacktAddr2 = Hamming8_4[header_buffer[3]];
            packet_no = (UBYTE)((PacktAddr1 >> 3) |(PacktAddr2 << 1));
            mag_no =    (PacktAddr1 & TTXT_SUB_MAGAZINE_MASK);

            if (mag_no == current_magazine_no)
            {
                if (packet_no == 0)
                {
                    /* get page_no */
                    page_no_units = Hamming8_4[header_buffer[4]];
                    page_no_tens = Hamming8_4[header_buffer[5]];
                    page_no = (UBYTE)(page_no_units |(page_no_tens << 4));

                    if (page_no == current_page_no)
                    {
                        packet_count++;
                    }
                    else if (packet_count > 0)
                    {
                        /* parallel Xmission ends */
                        /* page complete */
                        packet_count++;
                        ttxt_message_pld.packet_count = packet_count;
                        PTS_status = GetPTSFromBuffer (page_PTS);
                        if (PTS_status != NO_PTS_IN_BUFFER)
                        {
                            current_ttxt_pg_complete = TRUE;
                            memcpy (ttxt_message_pld.PTS_value, page_PTS, PTS_SIZE );
                            OSQEasyPost (&ttxt_message_pld,
                                                    sizeof (SUB_PL_TTXT_PAGE_READY),
                                                    SUB_EV_QUEUE,
                                                    SDF_TASK,
                                                    SUB_TASK,
                                                    SUB_EV_TTXT_PAGE_READY);
                        }
                        else
                        {
                            /* no pts so wait until pts arrives */
                            current_ttxt_pg_complete = FALSE;
                            page_status = PTS_status;
                        }

                        break;
                    }
                }

                if ((packet_no >= 1) &&
                    (packet_no <= TXT_PACKET_25) &&
                    (page_no == current_page_no))
                {
                    packet_count++;
                }
            }
            else
            {
                if (packet_count > 0)
                {
                    /* serial Xmission ends */
                    /* page complete */
                    packet_count++;
                    ttxt_message_pld.packet_count = packet_count;
                    PTS_status = GetPTSFromBuffer (page_PTS);
                    if (PTS_status != NO_PTS_IN_BUFFER)
                    {
                        current_ttxt_pg_complete = TRUE;
                        memcpy (ttxt_message_pld.PTS_value, page_PTS, PTS_SIZE );
                        OSQEasyPost (&ttxt_message_pld,
                                                sizeof (SUB_PL_TTXT_PAGE_READY),
                                                SUB_EV_QUEUE,
                                                SDF_TASK,
                                                SUB_TASK,
                                                SUB_EV_TTXT_PAGE_READY);
                    }
                    else
                    {
                        /* no pts so wait until pts arrives */
                        current_ttxt_pg_complete = FALSE;
                        page_status = PTS_status;
                    }

                    break;
                }
            }

            bytes_in_buffer -= TTXT_SUB_DATA_UNIT_LENGTH;

            if (bytes_to_end_of_buffer > TTXT_SUB_DATA_UNIT_LENGTH)
            {
                ptr_data += TTXT_SUB_DATA_UNIT_LENGTH;
            }
            else
            {
                ptr_data = sdf_buffer.data + (TTXT_SUB_DATA_UNIT_LENGTH - bytes_to_end_of_buffer);
            }
        }
    }

    SDF_UnLock();

    return (page_status);
}


/*******************************************************************************
 *
 *  Function Name : CheckForTtxtSubPage
 *  Description   : Reads through the PES packet to see if there is a teletext page.
                    If it finds a teletext page  it puts the PTS in the PTS buffer.
                    It will search until the end for multiple page segments in the PES
                    (really an error case)
 *
 *  Parameters    : packet_payload
 *  Changes       : None
 *  Returns       : OK - ERROR

 *
 ******************************************************************************/
static STATUS CheckForTtxtSubPage (PES_PL_SUBTITLE_PES_PACKET_COMPLETE *packet_payload)
{
    STATUS status = NOT_OK;
    STATUS pts_status = OK;
    PTS_VALUE page_PTS = { 0, 0, 0, 0, 0 };
    ULONG length = packet_payload->number_bytes_transferred;
    UBYTE header_buffer[TTXT_SUB_PACKET_HEADER_LENGTH] = { 0 };
    UBYTE PacktAddr1;
    UBYTE PacktAddr2;
    UBYTE mag_no;
    UBYTE packet_no;
    UBYTE *ptr_data = NULL;
    UBYTE page_no_units;
    UBYTE page_no_tens;
    UBYTE page_no;
    ULONG bytes_to_end_of_buffer = 0;
    ULONG read_index;

    ptr_data = packet_payload->transfer_start_p;

    SDF_Lock();

    while (length >= TTXT_SUB_DATA_UNIT_LENGTH)
    {
        read_index = ptr_data - sdf_buffer.data;
        bytes_to_end_of_buffer = sdf_buffer.buffer_size - read_index;

        if (bytes_to_end_of_buffer > TTXT_SUB_PACKET_HEADER_LENGTH)
        {
            memcpy (header_buffer,
                            ptr_data,
                            TTXT_SUB_PACKET_HEADER_LENGTH);
        }
        else
        {
            memcpy (header_buffer, ptr_data, bytes_to_end_of_buffer);
            memcpy( header_buffer + bytes_to_end_of_buffer,
                            sdf_buffer.data,
                            (TTXT_SUB_PACKET_HEADER_LENGTH - bytes_to_end_of_buffer));
        }

        PacktAddr1 = Hamming8_4[header_buffer[2]];
        PacktAddr2 = Hamming8_4[header_buffer[3]];
        packet_no = ((PacktAddr1 >> 3) |(PacktAddr2 << 1));
        mag_no = (PacktAddr1 & TTXT_SUB_MAGAZINE_MASK);

        if (packet_no == 0)
        {
            if (mag_no == current_magazine_no)
            {
                /* get page_no */
                page_no_units =    Hamming8_4[header_buffer[4]];
                page_no_tens =    Hamming8_4[header_buffer[5]];
                page_no =        (page_no_units |(page_no_tens << 4));

                if (page_no == current_page_no)
                {
                    if (packet_payload->pts_present != FALSE)
                    {
                        /* fudge in test system */
                        if(    (packet_payload->packet_PTS.pts_value[4] == 0) &&
                            (packet_payload->packet_PTS.pts_value[3] == 0) &&
                            (packet_payload->packet_PTS.pts_value[2] == 0) &&
                            (packet_payload->packet_PTS.pts_value[1] == 0) &&
                            (packet_payload->packet_PTS.pts_value[0] == 0) )
                        {
                            CreateDummyPTS(page_PTS, 0);
                            pts_status = PutPTSInBuffer (page_PTS);
                        }
                        else
                        {
                            /* proper Teletext subtitles */
                            pts_status = PutPTSInBuffer (packet_payload->packet_PTS.pts_value);
                        }
                    }
                    else
                    {
                        /* Test systems should signal with not PTS sent
                        * so make one up now as  should be here  if no
                        * PTS in buffer  then there is a problem
                        */
                        CreateDummyPTS(page_PTS, 0);
                        pts_status = PutPTSInBuffer (page_PTS);
                    }
                }
            }
        }

        if (bytes_to_end_of_buffer > TTXT_SUB_DATA_UNIT_LENGTH)
        {
            ptr_data += TTXT_SUB_DATA_UNIT_LENGTH;
        }
        else
        {
            ptr_data = sdf_buffer.data + (TTXT_SUB_DATA_UNIT_LENGTH - bytes_to_end_of_buffer);
        }

        length -= TTXT_SUB_DATA_UNIT_LENGTH;
        status = pts_status;
    }

    SDF_UnLock();

    if (status == OK)
    {
        OSQEasyPost( NULL,
                                0,
                                SDF_EV_QUEUE,
                                SDF_TASK,
                                SDF_TASK,
                                SUB_EV_TTXT_SUBTITLE_PACKET_COMPLETE);
    }

    return (status);
}


/*******************************************************************************
 *
 *  Function Name : ResetBuffersAndFilter
 *  Description   : Called when an error is detected. Resets the PTS buffer, the Subtitle
                    Data Filter Buffer, and resets and reconfigures the subtitle
                    data filter.
 *  Parameters    :
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/

static void ResetTtxtBuffersAndFilter ( PTS_FIFO_BUFFER *PTS_buffer,
                                                                        SUB_FILTER_BUFFER *data_filter_buffer,
                                                                        USHORT pid,
                                                                        USHORT maga_no,
                                                                        USHORT pg_no)
{
    (void) PesDisableSubtitleFilter (SUBTITLE_DATA_FILTER_ID);
    ResetPTSBuffer (PTS_buffer);
    ResetTtxtStoreStatus ();
    data_filter_buffer->class->ResetBuffer((DATA_FILTER_BUFFER *)data_filter_buffer);
    TTXT_SUB_DBG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,"ResetTtxtBuffersAndFilter", "pid: 0x%x mag_no: %d pg_no: 0x%x",
                                                                    pid,
                                                                    maga_no,
                                                                    pg_no));
    /* Reset timers */
    STClearPTSTimer();

    /* Increment filter qualifier, it should never be ZERO */
    current_filter_qualifier += 1;
    if (current_filter_qualifier == 0)
    {
        current_filter_qualifier = 1;
    }

    current_ttxt_pg_complete = FALSE;

    (void) PesConfigureTtxtSubtitleFilter ( SUBTITLE_DATA_FILTER_ID,
                                                                    current_filter_qualifier,
                                                                    pid,
                                                                    maga_no,
                                                                    pg_no);
}


/*******************************************************************************
 *
 *  Function Name : ResetBuffersAndFilter
 *  Description   : Called when an error is detected. Resets the PTS buffer, the Subtitle
                    Data Filter Buffer, and resets and reconfigures the subtitle
                    data filter.
 *  Parameters    :
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/

static void ResetBuffersAndFilter(PTS_FIFO_BUFFER *PTS_buffer, SUB_FILTER_BUFFER *data_filter_buffer, USHORT pid, USHORT comp_pg_id, USHORT anc_pg_id)
{
    (void) PesDisableSubtitleFilter(SUBTITLE_DATA_FILTER_ID);

    ResetPTSBuffer(PTS_buffer);
    data_filter_buffer->class->ResetBuffer((DATA_FILTER_BUFFER *)data_filter_buffer);
    current_segment_complete = FALSE;
    DVB_SUB_DBG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, "ResetBuffersAndFilter", "pid: 0x%x comp_pg_id: %d anc_pg_id: 0x%x",
		                                                                                pid,
		                                                                                comp_pg_id,
		                                                                                anc_pg_id));
    /* Reset timers */
    STClearPTSTimer();
    ResetStoreStatus();

    /* Increment filter qualifier, it should never be ZERO */
    current_filter_qualifier += 1;
    if (current_filter_qualifier == 0)
    {
        current_filter_qualifier = 1;
    }

    ResetDDSParameters();

    (void) PesConfigureSubtitleFilter(SUBTITLE_DATA_FILTER_ID,
                                      current_filter_qualifier,
                                      pid,
                                      comp_pg_id,
                                      anc_pg_id
                                     );
}

/*******************************************************************************
 *
 *  Function Name : CheckForNewSubtitleSegment
 *  Description   : Checks if there is an entire segment in the buffer.
                     If there is, informs the SUBTITLE task that a segment is available for transfer.
                     If it is detected that the data is corrupted, the DCHIP is reset and reloaded
 *
 *  Parameters    : Pointer to the data buffer object
 *  Changes       : buffer read position, segment parameters
 *  Returns       : OK if the buffer contents are not corrupt
                     PS_PACKET_CORRUPT otherwise
 *
 ******************************************************************************/

static STATUS CheckForNewSubtitleSegment(SUBTITLE_SEGMENT_INFO *ptr_curr_segment_params)
{
    SUB_PL_SEGMENT_READY sdf_message_pld;
    PTS_VALUE page_PTS = { 0, 0, 0, 0, 0 };
    STATUS segment_status;
    STATUS PTS_status;


    SDF_Lock();

    segment_status = (sdf_buffer.class->PacketStatus ((DATA_FILTER_BUFFER *) &sdf_buffer) );

    SDF_DBG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, "CheckForNewSubtitleSegment", "seg_status: 0x%x", segment_status));

    if(segment_status == PS_PACKET_COMPLETE) /* Post a message to the subtitle task if a new segment is available */
    {
        current_segment_complete = TRUE;

        sdf_buffer.class->GetHeaderInfo ((DATA_FILTER_BUFFER *) &sdf_buffer, ptr_curr_segment_params);

        SDF_DBG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, "CheckForNewSubtitleSegment", "seg_type: 0x%x", ptr_curr_segment_params->segment_type));

        if(ptr_curr_segment_params->segment_type == PAGE_SEGMENT_TYPE)
        {
            PTS_status = GetPTSFromBuffer(page_PTS);

            SDF_DBG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, "CheckForNewSubtitleSegment", "GET_PTS: 0x%02x%02x%02x%02x%02x, PTS_st: %d",
                                    page_PTS[4],
                                    page_PTS[3],
                                    page_PTS[2],
                                    page_PTS[1],
                                    page_PTS[0],
                                    PTS_status));

            if(PTS_status != NO_PTS_IN_BUFFER)
            {
                sdf_message_pld.segment_type = ptr_curr_segment_params->segment_type;
                sdf_message_pld.segment_length = ptr_curr_segment_params->segment_length;
                sdf_message_pld.read_index = sdf_buffer.read_index;
                memcpy( sdf_message_pld.PTS_value, page_PTS, PTS_SIZE );
                OSQEasyPost(&sdf_message_pld, sizeof(SUB_PL_SEGMENT_READY), SUB_EV_QUEUE , SDF_TASK, SUB_TASK, SUB_EV_SEGMENT_READY);
            }
            else
            {
/* no pts so wait until pts arrives */
                current_segment_complete = FALSE;
                segment_status = PS_PACKET_INCOMPLETE;
            }
        }
        else
        {
            sdf_message_pld.segment_type = ptr_curr_segment_params->segment_type;
            sdf_message_pld.segment_length = ptr_curr_segment_params->segment_length;
            sdf_message_pld.read_index = sdf_buffer.read_index;
            memcpy( sdf_message_pld.PTS_value, page_PTS, PTS_SIZE );

            OSQEasyPost(&sdf_message_pld, sizeof(SUB_PL_SEGMENT_READY), SUB_EV_QUEUE , SDF_TASK, SUB_TASK, SUB_EV_SEGMENT_READY);
        }
    }    /* End of PACKET_COMPLETE processing */

    SDF_DBG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, "CheckForNewSubtitleSegment", "seg_status: 0x%x", segment_status));

    SDF_UnLock();

    return(segment_status);
}


/*******************************************************************************
 *
 *  Function Name : CheckForMoreSubtitleSegments
 *  Description   : Checks if there is an entire segment in the buffer.
                     If there is, informs the SUBTITLE task that a segment is available for transfer.
                     If it is detected that the data is corrupted, the DCHIP is reset and reloaded
 *
 *  Parameters    : Pointer to the data buffer object
 *  Changes       : buffer read position, segment parameters
 *  Returns       : OK if the buffer contents are not corrupt
                     PS_PACKET_CORRUPT otherwise
 *
 ******************************************************************************/
static STATUS CheckForMoreSubtitleSegments(SUBTITLE_SEGMENT_INFO *ptr_curr_segment_params)
{
    SUB_PL_SEGMENT_READY sdf_message_pld;
    PTS_VALUE page_PTS = { 0, 0, 0, 0, 0 };
    STATUS segment_status;

    SDF_Lock();

    segment_status = (sdf_buffer.class->PacketStatus ((DATA_FILTER_BUFFER *) &sdf_buffer) );

    SDF_DBG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, "CheckForMoreSubtitleSegments", "seg_status: %d", segment_status));

    if(segment_status == PS_PACKET_COMPLETE) /* Post a message to the subtitle task if a new segment is available */
    {
        current_segment_complete = TRUE;

        sdf_buffer.class->GetHeaderInfo ((DATA_FILTER_BUFFER *) &sdf_buffer, ptr_curr_segment_params);

        SDF_DBG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, "CheckForMoreSubtitleSegments", "seg_type: 0x%x", ptr_curr_segment_params->segment_type));

        if(ptr_curr_segment_params->segment_type == PAGE_SEGMENT_TYPE)
        {
            OSQEasyPost(NULL, 0, SDF_EV_QUEUE, SDF_TASK, SDF_TASK, SUB_EV_SUBTITLE_PACKET_COMPLETE);
            current_segment_complete = FALSE;
            SDF_UnLock();
            return(PS_PACKET_INCOMPLETE);
        }

        sdf_message_pld.segment_type = ptr_curr_segment_params->segment_type;
        sdf_message_pld.segment_length = ptr_curr_segment_params->segment_length;
        sdf_message_pld.read_index = sdf_buffer.read_index;

        memcpy( sdf_message_pld.PTS_value, page_PTS, PTS_SIZE );

        SDF_DBG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, "CheckForMoreSubtitleSegments", "segment_type[0x%x]",\
                                                        ptr_curr_segment_params->segment_type));

        OSQEasyPost(&sdf_message_pld, sizeof(SUB_PL_SEGMENT_READY), SUB_EV_QUEUE , SDF_TASK, SUB_TASK, SUB_EV_SEGMENT_READY);

    }    /* End of PACKET_COMPLETE processing */

    SDF_UnLock();

    return(segment_status);
}

/*******************************************************************************
 *
 *  Function Name : CheckForMoreTtxtPackets
 *  Description   : Checks if there is an entire segment in the buffer.
                     If there is, informs the SUBTITLE task that a segment is available for transfer.
                     If it is detected that the data is corrupted, the DCHIP is reset and reloaded
 *
 *   Changes       : buffer read position, segment parameters
 *  Returns       : OK if the buffer contents are not corrupt
                     PS_PACKET_CORRUPT otherwise
 *
 ******************************************************************************/
static STATUS CheckForMoreTtxtPackets(void)
{
    STATUS ttxt_Packet_status;

    SDF_Lock();
    ttxt_Packet_status = SubfiltbufTtxtPacketStatus((DATA_FILTER_BUFFER *) &sdf_buffer) ;
    SDF_UnLock();

    SDF_DBG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,"CheckForMoreTtxtPackets", "ttxt_Packet_status : %d ", ttxt_Packet_status));
    if(ttxt_Packet_status == PS_PACKET_COMPLETE) /* Post a message to the subtitle task if a page is available */
    {
        OSQEasyPost(NULL,
                                0,
                                SDF_EV_QUEUE,
                                SDF_TASK,
                                SDF_TASK,
                                SUB_EV_TTXT_SUBTITLE_PACKET_COMPLETE);
    }

    return(ttxt_Packet_status);
}



/***************************************************************************
 Function Name : RequestSubtlTransferOut
 Description   : Used by the SUBTITLE module to request the transfer of a
                  single whole subtitle segment out of the buffer.
 Parameters    :
 Changes       : read pointer of data filter buffer - moves past header
                  (doing it here allows the segment to be checked for completeness
                  when it has already been found complete, without generating a
                 CORRUPT signal).

 Returns       : Number of bytes in the segment to be transferred
                  Two pointers to blocks of memory and two lengths.

 ***************************************************************************/

USHORT RequestSubtlTransferOut(PACKET_TRANSFER_PARAMS *source)
{
    STATUS segment_status;
    /* As per the standard subtitle segment length is 16bit, so length <= 64K */
    USHORT segment_length;

    SDF_Lock();

    segment_status = sdf_buffer.class->PacketStatus((DATA_FILTER_BUFFER *) &sdf_buffer);
    /* This has already been checked above - but we must ensure that the buffer has not been */
    /* reset in the meantime. */

    if(segment_status == PS_PACKET_COMPLETE)
    {
        segment_status = sdf_buffer.class->SkipPacketHeader((DATA_FILTER_BUFFER *)&sdf_buffer);
        segment_length = sdf_buffer.class->RequestTransferOut( (DATA_FILTER_BUFFER *) &sdf_buffer, source);
       DVB_SUB_DBG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, "RequestSubtlTransferOut", "length[%d]", segment_length));
    }
    else
    {
        segment_length = 0;
        source->main_transfer_size = 0; /* meaning that the data is corrupt */
       DVB_SUB_DBG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, "RequestSubtlTransferOut", "length[%d]", segment_length));
    }
    SDF_UnLock();

    return(segment_length);
}

/***************************************************************************
 Function Name : RequestTtxtTransferOut
 Description   : Used by the SUBTITLE module to request the transfer of a
                         whole teletext page out of the buffer.
 Parameters    :
 Changes       : read pointer of data filter buffer - moves past teletext page + packet 0 of next
                      teletext page. (doing it here allows the segment to be checked for completeness
                  when it has already been found complete, without generating a
                 CORRUPT signal).

 Returns       : Number of bytes in the teletext page to be transferred

 ***************************************************************************/

USHORT RequestTtxtTransferOut(PACKET_TRANSFER_PARAMS *source)
{
    STATUS ttxt_pkt_status;
    /* never seen ttxt_byte_transfer > 64K */
    USHORT ttxt_byte_transfer;

    SDF_Lock();

    ttxt_pkt_status = SubfiltbufTtxtPacketStatus((DATA_FILTER_BUFFER *) &sdf_buffer) ;
    /* This has already been checked above - but we must ensure that the buffer has not been */
    /* reset in the meantime. */
    if(ttxt_pkt_status == PS_PACKET_COMPLETE)
    {
        ttxt_pkt_status = DfiltbufSetTtxtNextPacketStart((DATA_FILTER_BUFFER *)&sdf_buffer);
        ttxt_byte_transfer = sdf_buffer.class->RequestTransferOut( (DATA_FILTER_BUFFER *) &sdf_buffer, source);
    }
    else
    {
        ttxt_byte_transfer  = 0;
        source->main_transfer_size = 0; /* meaning that the data is corrupt */
    }

    SDF_UnLock();

    return(ttxt_byte_transfer);
}

/***************************************************************************
 Function Name : NotifyTransferredOutToSDF
 Description   : Generates an event to cause the control task to check if there is
                 another whole segment is in the buffer, ready to be transferred out
 Parameters    : None.
               
 Changes       : None.
 Returns       : None.
 ***************************************************************************/
void NotifyTransferredOutToSDF(void)
{
    /* Generate event EV_SDF_DATA_TRANSFERRED */
    OSQEasyPost(NULL, 0, SDF_EV_QUEUE, SUB_TASK, SDF_TASK, SDF_EV_DATA_TRANSFERRED_OUT);

}

/***************************************************************************
 Function Name : SubtlObjectTransferredOut
 Description   : Used by the SUBTITLE module to inform the  data filter that
                 the segment has been transferred out of the buffer.
                 Allows the read pointer to be incremented.                 
                 This function will be called only for object segment case.
 Parameters    : bytes_transferred Bytes transferred into buffer
                 read_index from which source this transfer request came.
 Changes       :
 Returns       : None.
 ***************************************************************************/
void SubtlObjectTransferredOut(ULONG read_index, USHORT bytes_transferred)
{
    SDF_Lock();
    if ((read_index == SUBTITLE_READ_INDEX_IDENTIFIER) ||(read_index == sdf_buffer.read_index))
	{
    	sdf_buffer.class->TransferredDataOut ( (DATA_FILTER_BUFFER *)&sdf_buffer, bytes_transferred);
    }
    else
    {
        SDF_DBG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,"SubtlObjectTransferredOut", "FAILED read_index:%d SDFRI:%d",
            read_index, sdf_buffer.read_index));
    }
    SDF_UnLock();

    SDF_DBG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,"SubtlObjectTransferredOut", "bytes_transferred %d",bytes_transferred));

}


/***************************************************************************
 Function Name : TransferredSubtlDataOut
 Description   : Used by the SUBTITLE module to inform the  data filter that
                 the segment has been transferred out of the buffer.
                 Allows the read pointer to be incremented.
                 Generates an event to cause the control task to check if there is
                 another whole segment is in the buffer, ready to be transferred out
 Parameters    : Bytes transferred into buffer
                 read_index from which source this transfer request came.
 Changes       :
 Returns       :
 ***************************************************************************/

void TransferredSubtlDataOut(ULONG read_index, USHORT bytes_transferred)
{
    SDF_Lock();
    /* TransferredDataOut should happen only for known sources */
    if ((read_index == SUBTITLE_READ_INDEX_IDENTIFIER) ||(read_index == sdf_buffer.read_index))
    {
        sdf_buffer.class->TransferredDataOut ( (DATA_FILTER_BUFFER *)&sdf_buffer, bytes_transferred);
    }
    else
    {
        SDF_DBG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,"TransferredSubtlDataOut", "FAILED read_index:%d SDFRI:%d",
            read_index, sdf_buffer.read_index));
    }
    SDF_UnLock();

    SDF_DBG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,"TransferredSubtlDataOut", "bytes_transferred %d",bytes_transferred));
    /* Generate event EV_SDF_DATA_TRANSFERRED */
    OSQEasyPost(NULL, 0, SDF_EV_QUEUE, SUB_TASK, SDF_TASK, SDF_EV_DATA_TRANSFERRED_OUT);
}

/***************************************************************************
 Function Name : TransferredTtxtlDataOut
 Description   : Used by the SUBTITLE module to inform the  data filter that
                 the segment has been transferred out of the buffer.
                 Allows the read pointer to be incremented.
                 Generates an event to cause the control task to check if there is
                 another whole teletext page is in the buffer, ready to be transferred out
 Parameters    : Bytes transferred into buffer
 Changes       :
 Returns       :
 ***************************************************************************/

void TransferredTtxtDataOut(USHORT bytes_transferred)
{
    SDF_Lock();
    sdf_buffer.class->TransferredDataOut ( (DATA_FILTER_BUFFER *)&sdf_buffer, bytes_transferred);
    SDF_UnLock();

    SDF_DBG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,"TransferredTtxtDataOut", "bytes_transferred %d",bytes_transferred));
    /* Generate event SDF_EV_TTXT_DATA_TRANSFERRED_OUT */
    OSQEasyPost(NULL,
                            0,
                            SDF_EV_QUEUE,
                            SUB_TASK,
                            SDF_TASK,
                            SDF_EV_TTXT_DATA_TRANSFERRED_OUT);
}

/***************************************************************************
 Function Name : SdfRequestSubtitleTransfer
 Description   : Used by the PES filter ISR to request memory space from the data filter
                 for the transfer of data from the DCHIP buffer.
 Parameters    :
 Changes       :
 Returns       : 2 pointers to chunks of memory and 2 lengths.
                 OK if there is space in the buffer for the transfer
                 Various alternative error codes..
 ***************************************************************************/

HDI_STATUS SdfRequestSubtitleTransfer(UBYTE pes_data_filter_id,
                                       USHORT filter_qualifier,
                                       USHORT length,
                                       PACKET_TRANSFER_PARAMS *destination)
{
    HDI_STATUS hdi_status;

    if ((filter_qualifier == current_filter_qualifier) &&
        (pes_data_filter_id == SUBTITLE_DATA_FILTER_ID))
    {
        SDF_Lock();
        hdi_status = sdf_buffer.class->RequestTransferIn((DATA_FILTER_BUFFER *)&sdf_buffer,length,destination);
        SDF_UnLock();
    }
    else
    {
        hdi_status = FILTER_ID_MISMATCH;
    }

    return hdi_status;
}

/***************************************************************************
 Function Name : SdfGetFreeSpace
 Description   :   Used to know the availability of space in SDF Buffer to determine if the
                        new arriving data (coming from the PES buffer) can be accomodated or not.

 Parameters :    void
 Changes :
 Returns :         Free space available in the SDF buffer.
 ***************************************************************************/

ULONG SdfGetFreeSpace(void)
{
    ULONG space;

    SDF_Lock();
    space = sdf_buffer.space;
    SDF_UnLock();

    return (space);
}

/***************************************************************************
 Function Name : SdfSubtitleTransferred
 Description   : Used by the PES filter ISR to inform the data filter that
                 new data has been transferred into the buffer.
                 Allows the write pointer to be incremented.
                 Generates an event to cause the control task to check if a new whole segment
                 has arrived in the buffer
 Parameters :    Bytes transferred into buffer
 Changes :
 Returns :
 ***************************************************************************/

HDI_STATUS SdfSubtitleTransferred(UBYTE pes_data_filter_id,
                                                    USHORT filter_qualifier)
{
    HDI_STATUS hdi_status;

    SDF_Lock();

    if ((filter_qualifier == current_filter_qualifier) &&
        (pes_data_filter_id == SUBTITLE_DATA_FILTER_ID))
    {
        hdi_status = sdf_buffer.class->TransferredDataIn((DATA_FILTER_BUFFER *) &sdf_buffer);
    }
    else
    {
        hdi_status = FILTER_ID_MISMATCH;
    }

    SDF_UnLock();

    return hdi_status;
}
/*******************************************************************************
 *
 *  Function Name : CreateDummyPTS
 *  Description   :    Creates a PTS which is the PCR plus a fixed delay.
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/

static void CreateDummyPTS(PTS_VALUE input_PTS, ULONG delay)
{
    ULONG new_PTS = 0;
    PCR PCR_data_structure;
    UBYTE *PCR_value = PCR_data_structure.pcr_value;

    /* Note - 1 PTS tick = 11us */

    (void) PesGetPcr(&PCR_data_structure);

    /* Convert the  PTS to a long for processing - LSByte only represents 48ms */
#ifdef ENABLE_LP64_SUPPORT
    new_PTS = (int32_t)((PCR_value[4] << 24) | (PCR_value[3] << 16) | (PCR_value[2] << 8)    | (PCR_value[1]));
#else
    new_PTS = (PCR_value[4] << 24) | (PCR_value[3] << 16) | (PCR_value[2] << 8)    | (PCR_value[1]);
#endif
#ifndef _IN_SUBSIM
    new_PTS += (delay >> 8);    /* Add delay onto PCR - ignore 8 LSBs as below res of long */
#endif

    /* Put the LONG back into the input PTS buffer */

#ifdef _IN_SUBSIM
    input_PTS[4] = (UBYTE)( (new_PTS >> 24) & 0x00000001);
#else
    input_PTS[4] = (UBYTE)( (new_PTS >> 24) & 0x000000FF);
#endif
    input_PTS[3] = (UBYTE)( (new_PTS >> 16) & 0x000000FF);
    input_PTS[2] = (UBYTE)( (new_PTS >> 8) & 0x000000FF);
    input_PTS[1] = (UBYTE)( (new_PTS) & 0x000000FF);
    input_PTS[0] = 0;

}

/*******************************************************************************
 *
 *  Function Name : ResetPTSBuffer
 *  Description   :    Resets all the parameters of the PTS buffer
 *
 *  Parameters    :
 *  Changes       :    items_in_buffer, write_ptr, read_ptr
 *  Returns       :
 *
 ******************************************************************************/

static void ResetPTSBuffer(PTS_FIFO_BUFFER *pts_buffer)
{
    pts_buffer->write_ptr = 0;
    pts_buffer->read_ptr = 0;
    pts_buffer->items_in_buffer = 0;
}


/*******************************************************************************
 *
 *  Function Name : PutPTSInBuffer
 *  Description   :    Pushes a PTS value into the PTS FIFO buffer
 *
 *  Parameters    :     PTS value (array of 5 UBYTEs)
 *  Changes       :     Increments buffer write pointer
                     Increments number of items in buffer

 *  Returns       :     PTS_BUFFER_OVERFLOW if too many items in buffer
                     OK
 *
 ******************************************************************************/
static STATUS PutPTSInBuffer(PTS_VALUE input_PTS)
{
    STATUS status;
    UBYTE prev_buf_pos;

    if(PTS_fifo_buffer.items_in_buffer == MAX_ITEMS_IN_PTS_BUFFER)
    {

        SUB_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "PutPTSInBuffer", "PTS_BUFFER_OVERFLOW"));

        status = PTS_BUFFER_OVERFLOW;
    }
    else
    {
        status = OK;
        if(PTS_fifo_buffer.write_ptr == 0)
        {
            prev_buf_pos = MAX_ITEMS_IN_PTS_BUFFER - 1;
        }
        else
        {
            prev_buf_pos = (UBYTE)(PTS_fifo_buffer.write_ptr - 1);
        }

	/*
	** TODO: Needs further investigation.
	**
	** Following code is comment to fix the problem of page miss in case of EBU subtitle.
	** LSB of PTS is ignored in the case of PTS calculation and this condition evaluates to false
	** which results in NO PTS in buffer error, because of which the PES filter is disabled and
	** reconfigured by subtitle module. This result finaly in page miss.
	*/
#if 0
        /* If the current PTS is not the same as the previous one, put it in the buffer. */
        if( (memcmp((UBYTE *)input_PTS, (UBYTE *)PTS_fifo_buffer.data[prev_buf_pos], 5)) != 0)
#endif
        {
            PTS_fifo_buffer.items_in_buffer++;
            memcpy( &((PTS_fifo_buffer.data[PTS_fifo_buffer.write_ptr])[0]), &(input_PTS[0]), 5);
            PTS_fifo_buffer.write_ptr++;
            if(PTS_fifo_buffer.write_ptr == MAX_ITEMS_IN_PTS_BUFFER)
            {
                PTS_fifo_buffer.write_ptr = 0;
            }
        }
    }

    DVB_SUB_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "PutPTSInBuffer", "PTS: SubPages: %d Status: %d", PTS_fifo_buffer.items_in_buffer, status));
    return(status);
}

/*******************************************************************************
 *
 *  Function Name : GetPTSFromBuffer
 *  Description   :    Gets a PTS from the FIFO buffer
 *
 *  Parameters    :    An empty array of UBYTEs
 *  Changes       :    Fills array with next PTS
                    Increments buffer read pointer
                    Decrements number of items in buffer
 *  Returns       :    NO_PTS_IN_BUFFER
                    OK
 *
 ******************************************************************************/
static STATUS GetPTSFromBuffer(PTS_VALUE output_PTS)
{
    STATUS status;

    if(PTS_fifo_buffer.items_in_buffer == 0)
    {
        status = NO_PTS_IN_BUFFER;
    }
    else
    {
        PTS_fifo_buffer.items_in_buffer--;
        memcpy(&(output_PTS[0]), &((PTS_fifo_buffer.data[PTS_fifo_buffer.read_ptr])[0]), 5);

        PTS_fifo_buffer.read_ptr++;

        if(PTS_fifo_buffer.read_ptr == MAX_ITEMS_IN_PTS_BUFFER)
        {
            PTS_fifo_buffer.read_ptr = 0;
        }

        status = OK;
    }
    DVB_SUB_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "GetPTSInBuffer", "PTS: SubPages: %d Status: %d", PTS_fifo_buffer.items_in_buffer, status));
    return(status);
}

/*******************************************************************************
 *
 *  Function Name : GetNextSubtitleSegmentType
 *  Description   : Reads the segment type of the next segment in the subtitle
                    data filter buffer as long as it is complete.
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       : OK
                    ERROR if segment_type pointer id NULL
                    PS_PACKET_INCOMPLETE
 *
 ******************************************************************************/
STATUS GetNextSubtitleSegmentType(UBYTE *segment_type)
{
   STATUS status = ERROR;
   SUBTITLE_SEGMENT_INFO next_segment_header;

   SDF_Lock();
   if(segment_type != NULL)
   {
       status = (sdf_buffer.class->PacketStatus ((DATA_FILTER_BUFFER *) &sdf_buffer));

       if(status == PS_PACKET_COMPLETE)
       {
           status = OK;
           sdf_buffer.class->GetHeaderInfo((DATA_FILTER_BUFFER *) &sdf_buffer, &next_segment_header);
           segment_type[0] = next_segment_header.segment_type;
       }
       else if(status == PS_PACKET_CORRUPT)
       {
            ResetBuffersAndFilter(&PTS_fifo_buffer,
                                  &sdf_buffer,
                                  current_pid,
                                  current_composition_pg_id,
                                  current_ancillary_pg_id
                                 );

       }
   }
   SDF_UnLock();

   return (status);
}

/*******************************************************************************
 *
 *  Function Name : CheckForPageSegment
 *  Description   : Reads through the PES packet to see if there is a page segment
                    If it finds a page segemnt it puts the PTS in the PTS buffer.
                    It will search until the end for multiple page segments in the PES
                    (really an error case)
 *
 *  Parameters    : packet_payload
 *  Changes       : None
 *  Returns       : OK - ERROR

 *
 ******************************************************************************/
static STATUS CheckForPageSegment(PES_PL_SUBTITLE_PES_PACKET_COMPLETE *packet_payload)
{
    UBYTE*  pos = packet_payload->transfer_start_p;
    ULONG   length = packet_payload->number_bytes_transferred;
    SUBTITLE_SEGMENT_INFO segment_info;
    STATUS status = OK;
    PTS_VALUE page_PTS = { 0, 0, 0, 0, 0 };

    while( length > 0)
    {
        SDF_Lock();
        GetSubHeaderInfo((DATA_FILTER_BUFFER *) &sdf_buffer, &pos, &length, &segment_info);
        SDF_UnLock();

        SDF_DBG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, "CheckForPageSegment", "seg_type: 0x%x", segment_info.segment_type));

        if(segment_info.segment_type == PAGE_SEGMENT_TYPE)
        {
            if (packet_payload->pts_present != FALSE)
            {
                /* fudge in test system */
                if( (packet_payload->packet_PTS.pts_value[4] == 0) && (packet_payload->packet_PTS.pts_value[3] == 0) &&
                    (packet_payload->packet_PTS.pts_value[2] == 0) && (packet_payload->packet_PTS.pts_value[1] == 0) &&
                    (packet_payload->packet_PTS.pts_value[0] == 0) )
                {

                  DVB_SUB_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE, "CheckForPageSegment", "PTS present with ZERO value"));

                    CreateDummyPTS(page_PTS, SUBTITLE_PTS_DELAY);
                    status = PutPTSInBuffer(page_PTS);
                }
                else
                {
                    /* proper subtitles */
                    status = PutPTSInBuffer(packet_payload->packet_PTS.pts_value);
                    SDF_DBG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, "CheckForPageSegment", "PTS present proper- PUT_PTS: 0x%02x%02x%02x%02x%02x",
                                    packet_payload->packet_PTS.pts_value[4],
                                    packet_payload->packet_PTS.pts_value[3],
                                    packet_payload->packet_PTS.pts_value[2],
                                    packet_payload->packet_PTS.pts_value[1],
                                    packet_payload->packet_PTS.pts_value[0]));

                }
            }
            else
            {

                DVB_SUB_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE, "CheckForPageSegment", "PTS NOT present, create DUMMY PTS"));

                /* Test systems should signal with not PTS sent
                so make one up now as  should be here  if no PTS in buffer
                then there is a problem */
                CreateDummyPTS(page_PTS, SUBTITLE_PTS_DELAY);
                status = PutPTSInBuffer(page_PTS);
            }
            length = 0;
            break;
        }
    } /* end while */

    SDF_DBG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, "CheckForPageSegment", "status: %d", status));

/* Post event back for normal processing */

    /* Send event only if the status is OK */
    if (status == OK)
    {
        OSQEasyPost(NULL, 0, SDF_EV_QUEUE, SDF_TASK, SDF_TASK, SUB_EV_SUBTITLE_PACKET_COMPLETE);
    }

    return(status);
}

/*******************************************************************************
 * Function Name : GetSubHeaderInfo
 * Description   : Extracts information from the datafield header of a
 *                 subtitle segment without changing DATA_FILTER_BUFFER
 * Parameters    :
 * Changes       : pos, Length
 * Returns       : structure containing:
 *                    segment type
 *                    segment length
 *                    page id
 *
 ******************************************************************************/
static void GetSubHeaderInfo(DATA_FILTER_BUFFER *self, UBYTE **pos, ULONG *length, SUBTITLE_SEGMENT_INFO *segment_info)
{
    ULONG read_index;
    ULONG read_length;
    UBYTE header_buffer[PACKET_HEADER_LENGTH];
    ULONG bytes_to_end_of_buff;

    read_index = (*pos - self->data);

    bytes_to_end_of_buff = (self->buffer_size - read_index);

    if( bytes_to_end_of_buff > PACKET_HEADER_LENGTH ) /* Can copy in 1 chunk */
    {
        memcpy(header_buffer, self->data + read_index, (size_t)PACKET_HEADER_LENGTH);

    }
    else      /* header overlaps end of buffer */
    {
        memcpy(header_buffer, self->data + read_index, (size_t)bytes_to_end_of_buff);
        memcpy(header_buffer + bytes_to_end_of_buff, self->data, (size_t)(PACKET_HEADER_LENGTH - bytes_to_end_of_buff));

    }

    segment_info->segment_type = header_buffer[1];    /* Segment type */

    segment_info->page_id = (USHORT)(header_buffer[2] << 8);    /* Page id */
    segment_info->page_id |= (USHORT)header_buffer[3];

    segment_info->segment_length = (USHORT)(header_buffer[4] << 8); /* Segment_length */
    segment_info->segment_length |= header_buffer[5];

/* modify pos & length */
    read_length = (segment_info->segment_length + 6);

    *length -=  read_length;

    if( bytes_to_end_of_buff > read_length)
    {
        *pos = (*pos + read_length);
    }
    else
    {

        *pos  = (self->data + (read_length - bytes_to_end_of_buff));
    }

}


/*******************************************************************************
 *
 *  Function Name : SDF_Lock
 *  Description   : sdf_buffer is accessed by 3 task (PES, SDF & Subtitle)
 *                  without having any protection So introduced a lock to
 *                  synchronize it and hence to avoid random subtitle loss.
 *  Parameters    : none
 *  Changes       : none
 *  Returns       : nothing
 *
 ******************************************************************************/
void SDF_Lock(void)
#ifdef USE_OSAL_INTERFACE_API
{
    OSAL_STATUS status;
    status = OSAL_LOCK_MUTEX(f_sdf_sync.mutex);
    if (status != OSAL_STATUS_OK )
    {
        SDF_DBG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, "SDF_Lock", "status: %d", status));
    }
}
#else
{
    UBYTE err;
    UBYTE task_id;

    task_id = OSGetTaskID();
    if(f_sdf_sync.locked)
    {
        if(task_id == f_sdf_sync.task_id)
        {
            f_sdf_sync.locked++;
            return;
        }
    }

    /* Infinite Pend */
    OSSemPend (f_sdf_sync.mutex, 0, &err);

    f_sdf_sync.locked++;
    f_sdf_sync.task_id = task_id;
}
#endif

/*******************************************************************************
 *
 *  Function Name : SDF_UnLock
 *  Description   : sdf_buffer is accessed by 3 task (PES, SDF & Subtitle)
 *                  without having any protection So introduced a lock to
 *                  synchronize it and hence to avoid random subtitle loss.
 *  Parameters    : none
 *  Changes       : none
 *  Returns       : nothing
 *
 ******************************************************************************/
void SDF_UnLock(void)
#ifdef USE_OSAL_INTERFACE_API
{
    OSAL_STATUS status;
    status = OSAL_UNLOCK_MUTEX(f_sdf_sync.mutex);
    if (status != OSAL_STATUS_OK )
    {
        SDF_DBG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, "SDF_UnLock", "status: %d", status));
    }
}
#else
{
    UBYTE task_id;
    STATUS status;

    task_id = OSGetTaskID();
    if((f_sdf_sync.locked) && (f_sdf_sync.task_id == task_id))
    {
        f_sdf_sync.locked--;
        if(f_sdf_sync.locked == 0)
        {
            status = OSSemPost (f_sdf_sync.mutex);
        }
    }
}
#endif

/* enable this macro when wants to analyze subtitle pages & segments available @ sdf buffer */
#ifdef SDF_BUFFER_DUMP_ANALYSIS

#define SUBT_LOSS_DUMP_PRINT
UBYTE sdf_buffer_dump[63*1024];
static ULONG f_sdf_read_pos, f_sdf_write_pos;

int DisplaySDFBufferParam()
{
    static BOOLEAN static_param_printed = FALSE;

    if(!static_param_printed)
    {
        SUBT_LOSS_DUMP_PRINT(("sdf_buffer_data  0x%X\n", sdf_buffer_data));
        SUBT_LOSS_DUMP_PRINT(("sdf_buffer_base  0x%X\n", sdf_buffer.data));
        SUBT_LOSS_DUMP_PRINT(("sdf_buffer_size  0x%X\n", sdf_buffer.buffer_size));
        static_param_printed = TRUE;
    }

    SUBT_LOSS_DUMP_PRINT(("sdf_read_index   %u\n", sdf_buffer.read_index));
    SUBT_LOSS_DUMP_PRINT(("sdf_write_index  %u\n", sdf_buffer.write_index));
    SUBT_LOSS_DUMP_PRINT(("sdf_free_space   %u\n", sdf_buffer.space));
    SUBT_LOSS_DUMP_PRINT(("start_index_np   %u\n", sdf_buffer.next_packet_start_index));
    SUBT_LOSS_DUMP_PRINT(("sdf_over_flow    %d\n", sdf_buffer.overflow));

}

int CopySDFBuffer()
{
    memcpy(sdf_buffer_dump, sdf_buffer_data, sizeof(sdf_buffer_data));
    f_sdf_read_pos = sdf_buffer.read_index;
    f_sdf_write_pos = sdf_buffer.write_index;
    SUBT_LOSS_DUMP_PRINT(("sdf_buffer_copied read_pos %u write_pos %u\n", f_sdf_read_pos, f_sdf_write_pos));
}


void DisplaySegmentInSDFBuffer(void)
{
    UBYTE value = 0;
    ULONG byte_processed = 0, length_processed = 0;
    ULONG buffer_size = sizeof(sdf_buffer_dump);
    SUBTITLE_SEGMENT_INFO segment_info = {0};
    ULONG useful_bytes_processed = 0;
    ULONG useless_bytes_processed = 0;
    BOOLEAN wrap_around = FALSE;
    ULONG bytes_to_process = 0;
    ULONG read_pos = 0, write_pos = 0;

    read_pos = f_sdf_read_pos;
    write_pos = f_sdf_write_pos;

    wrap_around = (write_pos < read_pos)? TRUE: FALSE;

    if(wrap_around == TRUE)
    {
        bytes_to_process = (buffer_size - read_pos) + write_pos;
        SUBT_LOSS_DUMP_PRINT(("Buffer Wrap Around\n"));
    }
    else
    {
        bytes_to_process = write_pos - read_pos;
        SUBT_LOSS_DUMP_PRINT(("No Buffer Wrap Around\n"));
    }

    while(byte_processed < bytes_to_process)
    {
        value = sdf_buffer_dump[read_pos];
        if(value == 0x0F)
        {

            segment_info.segment_type = sdf_buffer_dump[read_pos + 1];/* Segment type */

            segment_info.page_id = (USHORT)sdf_buffer_dump[read_pos + 2] << 8;/* Page id */
            segment_info.page_id |= (USHORT)sdf_buffer_dump[read_pos + 3];

            segment_info.segment_length = sdf_buffer_dump[read_pos + 4] << 8;/* Segment_length */
            segment_info.segment_length |= sdf_buffer_dump[read_pos + 5];

            switch(segment_info.segment_type)
            {
                case PAGE_SEGMENT_TYPE:
                case REGION_SEGMENT_TYPE:
                case CLUT_SEGMENT_TYPE:
                case OBJECT_SEGMENT_TYPE:
                case 0x80 /*EOD_SEGMENT_TYPE*/:

                    SUBT_LOSS_DUMP_PRINT(("buffer_pos %05u segment_type %u page_id %u segment_length %u\n"
                                                , read_pos
                                                , segment_info.segment_type
                                                , segment_info.page_id
                                                , segment_info.segment_length));

                    length_processed = PACKET_HEADER_LENGTH + segment_info.segment_length;

                    if((read_pos + length_processed >= buffer_size))
                    {
                        read_pos = (read_pos + length_processed) - buffer_size;
                    }
                    else
                    {
                        read_pos += length_processed;
                    }


                    byte_processed += length_processed;
                    useful_bytes_processed += length_processed;
                    break;


                default:
                    SUBT_LOSS_DUMP_PRINT(("buffer_pos %05u Unknown Segment Type %u Found\n"
                                                , byte_processed
                                                , segment_info.segment_type));
                    ++useless_bytes_processed;
                    ++byte_processed;
                    ++read_pos;

                    if(read_pos >= buffer_size)
                    {
                        read_pos = 0;
                    }
                    break;
            }
        }
        else
        {
            ++useless_bytes_processed;
            ++byte_processed;
            if(read_pos >= buffer_size)
            {
                read_pos = 0;
            }

        }
    }

    SUBT_LOSS_DUMP_PRINT(("bytes_to_process[%u] byte_processed[%u]\n"
                                    , bytes_to_process
                                    , byte_processed));

    SUBT_LOSS_DUMP_PRINT(("useful_bytes_processed[%u] useless_bytes_processed[%u]\n\n"
                                    , useful_bytes_processed
                                    , useless_bytes_processed));
}

int DumpAndParseSDFBuffer()
{
    CopySDFBuffer();
    DisplaySDFBufferParam();
    DisplaySegmentInSDFBuffer();
}

#endif /* SDF_BUFFER_DUMP_ANALYSIS */

#ifdef ENABLE_SCTE_SUBTITLES
UBYTE* f_scte_disp_buff_read_ptr = &sdf_buffer_data[0];

/*******************************************************************************
 *
 *  Function Name : SCTE_DISP_GetBuffer
 *  Description   : This shall be the buffer used to uncompress the SCTE-27
 *                  compressed bitmap data incoming in the stream.
 *  Parameters    : size
 *  Changes       : None
 *  Returns       : UBYTE*
 *
 ******************************************************************************/
UBYTE* SCTE_DISP_GetBuffer ( ULONG size )
{
    UBYTE *ret_value = NULL;
    
    /* Currently the size is not required since we are decompressing 
     * only one item at a time. But for safety side, just check against the 
     * maximum available size. */

    if ( size < SDF_BUFFER_SIZE )
    {
        ret_value = &sdf_buffer_data[0];
    }

    return ( ret_value );
}
#endif


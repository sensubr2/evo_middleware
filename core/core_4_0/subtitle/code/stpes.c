/*****************************************************************************
*  Copyright (c) 2003  : NDS Limited
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Limited without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :
*  Task/Module Name    :  PES process task
*  File Name           :  stpes.c
*  Author              :  Anxo Cerqueiro
*  Originated          :  05/05/03 19:23:10
*
*  Description         :  Implementation of a layer to addapt the HDI3 subtitles
*                         interface to the HDI4 generic PES interface. To be
*                         able to keep the source code as similar as posible with
*                         Core3.1 and due to the short time available to do this
*                         integration, we are using intermediate buffers to
*                         receive a complete PES packet and then we pass onto
*                         the SDF task only the segments matching the page_id,
*                         service_type, etc.
*                         We are supposing that only one xconnection will require
*                         subtitles to be decoded at the same time. This assuption
*                         has been done in several modules of the Core and it will
*                         need to be reviewed to make the Core work with more than
*                         one decoder.
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.8  $$Author:   muralidharas  $$Date:   May 03 2005 18:03:00  $
*
******************************************************************************/

/* ANSI includes */
#include <string.h>

/* General includes */
#include "type.h"
#include "xtvtypes.h"
#include "ucos.h"

/* HDI includes */
#include "hditype.h"
#include "hdievent.h"
#include "hdidemux.h"

/* API includes */
#include "apitype.h"
#include "apixdbg.h"

/* Intermodule includes */
#include "dfiltbuf.h"
#include "coretask.h"
#include "subevent.h"
#include "corehdi.h"
#include "enqutils.h"
#include "pes.h"
#include "coredbg.h"
#include "low_spd.h"
#ifdef ENABLE_STB_TTXT_SUPPORT
#include "ttxt_if.h"
#endif /*ENABLE_STB_TTXT_SUPPORT*/

#ifdef ENABLE_SCTE_SUBTITLES
#include "sttype.h"
#include "sctesub_int.h"
#endif

#ifdef ENABLE_SUBT_SUPPORT
/* Intramodule includes */
#include "sdfbuff.h"
#include "subtitle.h"
#endif /* ENABLE_SUBT_SUPPORT */

#ifdef ENABLE_TTML_SUBTITLES
#include "ttml_sub_if.h"
#endif

/* PES task queue */
OS_EVENT *PES_EV_QUEUE;

/* Subtitle PES processing labels */
#define LENGTH_TO_PTS_DTS_FLAG          5
#define LENGTH_TO_PTS_DTS               9
#define PES_PACKET_START_CODE_PREFIX    0x000001
#define PES_SUB_STREAM_ID               0xbd
#define PES_PADDING_STREAM_ID           0xbe
#define PES_NOT_SCRAMBLED               0
#define PES_SEGMENTS_ALIGNED            1
#define SUB_DATA_IDENTIFIER             0x20
#define SUBTITLE_STREAM_ID              0x00
#define PES_FLAGS_SIZE                  3       /* includes PES_header_data_length */
#define PES_DATA_FIELD_HEADER_SIZE      2       /* data_identifier and subtitle_stream_id*/
#define SEGMENT_SYNC_BYTE               0x0F
#define SUB_END_OF_PES_DATA             0xFF
#define SEGMENT_HEADER_SIZE             6

/* Error codes */
#define PES_HEADER_ERROR                (2)
#define SUB_HEADER_ERROR                (3)
#define SUB_DATA_ERROR                  (4)
#define SUB_LINEAR_BUFFER_FULL_ERROR    (5)

/* Txt_Sub Error values */
#define TTXT_SUB_HEADER_ERROR           (6)
#define TTXT_SUB_DATA_ERROR             (7)

#ifdef ENABLE_SUBT_SUPPORT
/* Buffer to receive packets from drivers and for filtering */
#define PES_RX_BUFFER_SIZE              (49150)   /* was 65534 - see CQ29827 */
#define PES_PROC_BUFFER_SIZE            (PES_RX_BUFFER_SIZE)

static UBYTE pes_buffer[PES_RX_BUFFER_SIZE]; /* Circular buffer */
static UBYTE pes_processing_buffer[PES_PROC_BUFFER_SIZE]; /* Linear buffer: processing */
static UBYTE *pes_buffer_write_ptr;
static USHORT buffer_free_space = PES_RX_BUFFER_SIZE; /* need this to implement NO_SPACE return */

/* Values given by the SDF task when enabling subtitles */
static USHORT subtitles_filter_id;
static USHORT subtitles_filter_qualifier;
static USHORT subtitles_composition_pg_id = 1;
static USHORT subtitles_ancillary_pg_id = 0;

/* Demux provided by Service Monitor when xconn created to acquire subtitles */
#define INVALID_DEMUX 0xFF
static DEVICE_NO demux_no = INVALID_DEMUX;

/* Added for proper disabling of filters */
#define PES_FILTER_CONFIGURED     1
#define PES_FILTER_DISABLED       2
static UBYTE pes_filter_state = PES_FILTER_DISABLED;

/* Txt_Sub Parsing values */
#define TTXT_SUB_EBU_DATA_IDENTIFIER_10            0x10    /* 0x10 to 0x1F */
#define TTXT_SUB_EBU_DATA_IDENTIFIER_1F            0x1F
#define TTXT_SUB_EBU_TELETEXT_SUBTITLE_DATA        0x03
#define TTXT_SUB_EBU_TELETEXT_NON_SUBTITLE_DATA    0x02
#define PES_DATA_IDENTIFIER_SIZE                   1

/* Txt_Sub Transmission modes */
#define SERIAL        1
#define PARALLEL      0

static USHORT ttxt_filter_qualifier;

static BOOLEAN page_start = FALSE;
static USHORT current_page_no;
static  UBYTE trans_mode;

USHORT ttxt_magazine_no;
USHORT ttxt_page_no;

#ifdef ENABLE_STB_TTXT_SUPPORT
static USHORT ttxt_magazine_filter_qualifier;
#endif /*ENABLE_STB_TTXT_SUPPORT*/

static USHORT ttml_subtitles_filter_qualifier;

#ifdef ENABLE_SCTE_SUBTITLES
static UBYTE *f_scte_buff_write_ptr = NULL;
static UBYTE *f_scte_buff_read_ptr = NULL;
static UBYTE *f_scte_buff_wrap_around_ptr = NULL;

#define CHECK_AND_UPDATE_READ_PTR_FOR_WRAPPING(a)  \
{   \
    if ( f_scte_buff_wrap_around_ptr == f_scte_buff_read_ptr )  \
    {   \
        SCTE_SUB_LEVEL1_DBG(( CORE_SEVERITY_NONE, INS_FILE_LINE, a, "Read Ptr Wrapped around" )); \
        f_scte_buff_read_ptr = &(pes_processing_buffer[0]); \
        f_scte_buff_wrap_around_ptr = NULL; \
    }   \
}
#endif /* ENABLE_SCTE_SUBTITLES */
#endif /* ENABLE_SUBT_SUPPORT */


UBYTE Hamming8_4[256] =
        { 0x01,0xFF,0xFF,0x08,0xFF,0x0C,0x04,0xFF,
          0xFF,0x08,0x08,0x08,0x06,0xFF,0xFF,0x08,
          0xFF,0x0A,0x02,0xFF,0x06,0xFF,0xFF,0x0F,
          0x06,0xFF,0xFF,0x08,0x06,0x06,0x06,0xFF,
          0xFF,0x0A,0x04,0xFF,0x04,0xFF,0x04,0x04,
          0x00,0xFF,0xFF,0x08,0xFF,0x0D,0x04,0xFF,
          0x0A,0x0A,0xFF,0x0A,0xFF,0x0A,0x04,0xFF,
          0xFF,0x0A,0x03,0xFF,0x06,0xFF,0xFF,0x0E,
          0x01,0x01,0x01,0xFF,0x01,0xFF,0xFF,0x0F,
          0x01,0xFF,0xFF,0x08,0xFF,0x0D,0x05,0xFF,
          0x01,0xFF,0xFF,0x0F,0xFF,0x0F,0x0F,0x0F,
          0xFF,0x0B,0x03,0xFF,0x06,0xFF,0xFF,0x0F,
          0x01,0xFF,0xFF,0x09,0xFF,0x0D,0x04,0xFF,
          0xFF,0x0D,0x03,0xFF,0x0D,0x0D,0xFF,0x0D,
          0xFF,0x0A,0x03,0xFF,0x07,0xFF,0xFF,0x0F,
          0x03,0xFF,0x03,0x03,0xFF,0x0D,0x03,0xFF,
          0xFF,0x0C,0x02,0xFF,0x0C,0x0C,0xFF,0x0C,
          0x00,0xFF,0xFF,0x08,0xFF,0x0C,0x05,0xFF,
          0x02,0xFF,0x02,0x02,0xFF,0x0C,0x02,0xFF,
          0xFF,0x0B,0x02,0xFF,0x06,0xFF,0xFF,0x0E,
          0x00,0xFF,0xFF,0x09,0xFF,0x0C,0x04,0xFF,
          0x00,0x00,0x00,0xFF,0x00,0xFF,0xFF,0x0E,
          0xFF,0x0A,0x02,0xFF,0x07,0xFF,0xFF,0x0E,
          0x00,0xFF,0xFF,0x0E,0xFF,0x0E,0x0E,0x0E,
          0x01,0xFF,0xFF,0x09,0xFF,0x0C,0x05,0xFF,
          0xFF,0x0B,0x05,0xFF,0x05,0xFF,0x05,0x05,
          0xFF,0x0B,0x02,0xFF,0x07,0xFF,0xFF,0x0F,
          0x0B,0x0B,0xFF,0x0B,0xFF,0x0B,0x05,0xFF,
          0xFF,0x09,0x09,0x09,0x07,0xFF,0xFF,0x09,
          0x00,0xFF,0xFF,0x09,0xFF,0x0D,0x05,0xFF,
          0x07,0xFF,0xFF,0x09,0x07,0x07,0x07,0xFF,
          0xFF,0x0B,0x03,0xFF,0x07,0xFF,0xFF,0x0E
          };

USHORT RetrieveShort(unsigned char **data);
ULONG RetrieveThreeBytes(unsigned char **data);
void RetrievePTS(UBYTE *pts_in_ptr, UBYTE *pts_out_ptr);

#ifdef ENABLE_SUBT_SUPPORT
static UBYTE ReverseByte (UBYTE x);
static void ProcessSubtitlePacket(UBYTE pes_data_filter_id, USHORT filter_qualifier,
                                  UBYTE* data, ULONG data_len);

static STATUS FilterSubtitleSegments(UBYTE pes_data_filter_id, USHORT filter_qualifier,
                                     UBYTE *data, ULONG data_len,
                                     BOOLEAN *pts, PTS *seg_pts,
                                     UBYTE **transfer_start_p, ULONG *bytes_transferred,
                                     ULONG *pes_bytes_processed);
static BOOLEAN WantSegment(UBYTE segment_type, USHORT page_id);
static STATUS PostDataToSubtitles(UBYTE pes_data_filter_id, USHORT filter_qualifier,
                                  UBYTE *data, USHORT data_len, UBYTE **transfer_segment_p);

/* Teletext Subtitle */
static void ProcessTtxtSubtitlePacket (UBYTE pes_data_filter_id,
                                                                        USHORT filter_qualifier,
                                                                        UBYTE* data,
                                                                        ULONG data_len);
static STATUS FilterTtxtSubtitleData (UBYTE pes_data_filter_id,
                                                                    USHORT filter_qualifier,
                                                                    UBYTE *data,
                                                                    ULONG data_len,
                                                                    BOOLEAN *pts,
                                                                    PTS *seg_pts,
                                                                    UBYTE **transfer_start_p,
                                                                    ULONG *bytes_transferred,
                                                                    ULONG *pes_bytes_processed);

#endif /* ENABLE_SUBT_SUPPORT */

#ifdef ENABLE_STB_TTXT_SUPPORT
static void ProcessTeletextMagazinePacket(UBYTE*  data,ULONG data_len);
#endif /*ENABLE_STB_TTXT_SUPPORT*/

#ifdef ENABLE_TTML_SUBTITLES
static void ProcessTtmlSubtitlePacket(UBYTE*  data,ULONG data_len);
#endif /* ENABLE_TTML_SUBTITLES */

#ifdef ENABLE_EVENT_PROFILING

static EVENT_INFO_NODE pes_events[PES_MAX_EVENT+1];
EVENT_PROFILING pes_event_profile = {
                                        "CorePESTask",
                                        PES_MAX_EVENT,
                                        0,
                                        pes_events
                                     };
#endif /* ENABLE_EVENT_PROFILING */

/*******************************************************************************
 *
 *  Function Name : PesProcessTask
 *  Description   : Processes incoming events
 *
 *  Parameters    : void *data
 *  Changes       : init pes_buffer_write_ptr.
 *  Returns       : void
 *
 ******************************************************************************/
void PesProcessTask (void *data)
{
    ULONG task_event = 0;
    OSMsg *pes_msg;
    UBYTE err;
    void *payload = NULL;
    HDI_PL_PES_PACKET_CORRUPT_XT * corr_payload;
#ifdef ENABLE_SUBT_SUPPORT
    PES_PL_SUBTITLE_PACKET_CORRUPT sub_corr_payload;
#endif /* ENABLE_SUBT_SUPPORT */

    PES_PL_LOW_SPEED_DATA_PACKET_COMPLETE lsd_com_payload;
    PES_PL_LOW_SPEED_DATA_PACKET_CORRUPT lsd_corr_payload;

    /* Wait for the task syncronisation semaphore */
    OSSemPend(task_sync_sem, 0,  &err);

    /* Now return the semaphore back to the system */
    OSSemPost(task_sync_sem);

#ifdef ENABLE_SUBT_SUPPORT
    pes_buffer_write_ptr = pes_buffer;
#endif /* ENABLE_SUBT_SUPPORT */

    while(1)
    {
        pes_msg = OSQPend (PES_EV_QUEUE, 0, &err);

        if (err == OS_TIMEOUT) /* a timeout causes a pseudo message to be generated */
        {
            pes_msg = NULL;  /* ensure msg is NULL to prevent accidental freeing */
            continue;
        }
        else
        {
            task_event = pes_msg->msg_ev;
            payload = pes_msg->msg_pl;
        }


        /* Used for event profiling */
        EVENT_TRACE_SET_IN_TIME(pes_event_profile, task_event);


        switch (task_event)
        {
            /* ********************************** */
            /* * HDI_EV_PES_PACKET_COMPLETE_XT  * */
            /* ********************************** */
            case HDI_EV_PES_PACKET_COMPLETE_XT :
            {
                HDI_PL_PES_PACKET_COMPLETE_XT *packet_payload = (HDI_PL_PES_PACKET_COMPLETE_XT *)payload;

#ifdef ENABLE_SUBT_SUPPORT
                if (packet_payload->pes_data_filter_id == subtitles_filter_id)
                {
                    if (packet_payload->filter_qualifier == subtitles_filter_qualifier)
                    {

                        PES_DBG((CORE_SEVERITY_MILESTONE, INS_FILE_LINE, "PesProcessTask", "HDI_EV_PES_PACKET_COMPLETE_XT (DVB_SUB): pes_filt_id 0x%x, filt_qua %d, start_p 0x%x, num_bytes_trans %d",
                            packet_payload->pes_data_filter_id,
                            packet_payload->filter_qualifier,
                            packet_payload->transfer_start_p,
                            packet_payload->number_bytes_transferred));

                        /* Process DVB_Subtitle packets */
                        ProcessSubtitlePacket( packet_payload->pes_data_filter_id,
                            packet_payload->filter_qualifier,
                            packet_payload->transfer_start_p,
                            packet_payload->number_bytes_transferred);
                    }
                    else if (packet_payload->filter_qualifier == ttxt_filter_qualifier)
                    {
                        PES_DBG((CORE_SEVERITY_MILESTONE, INS_FILE_LINE, "PesProcessTask", "HDI_EV_PES_PACKET_COMPLETE_XT (TXT_SUB): pes_filt_id 0x%x, filt_qua %d, start_p 0x%x, num_bytes_trans %d",
                            packet_payload->pes_data_filter_id,
                            packet_payload->filter_qualifier,
                            packet_payload->transfer_start_p,
                            packet_payload->number_bytes_transferred));
                        /* Process Teletext_Subtitle packets */
                        ProcessTtxtSubtitlePacket (    packet_payload->pes_data_filter_id,
                            packet_payload->filter_qualifier,
                            packet_payload->transfer_start_p,
                            packet_payload->number_bytes_transferred);
                    }
#ifdef ENABLE_STB_TTXT_SUPPORT
                    else if (packet_payload->filter_qualifier == ttxt_magazine_filter_qualifier)
                    {
                        ProcessTeletextMagazinePacket(packet_payload->transfer_start_p,packet_payload->number_bytes_transferred);
                    }
#endif /*ENABLE_STB_TTXT_SUPPORT*/
#ifdef ENABLE_TTML_SUBTITLES
                    else if (packet_payload->filter_qualifier == ttml_subtitles_filter_qualifier)
                    {
                        ProcessTtmlSubtitlePacket(packet_payload->transfer_start_p,packet_payload->number_bytes_transferred);
                    }
#endif /* ENABLE_TTML_SUBTITLES */
                }
#endif /* ENABLE_SUBT_SUPPORT */
                if (packet_payload->pes_data_filter_id == LOWSPEED_DATA_FILTER_ID)
                {
                    lsd_com_payload.filter_qualifier = packet_payload->filter_qualifier;
                    lsd_com_payload.pes_data_filter_id = packet_payload->pes_data_filter_id;
                    /* LSD PES complete - re-route to LSD task */
                    OSQPostPayload(LSD_EV_QUEUE, PES_EV_LOW_SPEED_DATA_PACKET_COMPLETE,
                    &lsd_com_payload, sizeof(PES_PL_LOW_SPEED_DATA_PACKET_COMPLETE));
                }
            }
            break;

            /* ********************************** */
            /* * HDI_EV_PES_PACKET_CORRUPT_XT   * */
            /* ********************************** */

            /* Data corrupt message from drivers - send straight to the SDF/LSD task */
            case HDI_EV_PES_PACKET_CORRUPT_XT:
            {
                corr_payload = (HDI_PL_PES_PACKET_CORRUPT_XT *) payload;

#ifdef ENABLE_SUBT_SUPPORT
                if ((corr_payload->pes_data_filter_id == subtitles_filter_id) &&
                   (corr_payload->filter_qualifier == subtitles_filter_qualifier))
                {
                    sub_corr_payload.pes_data_filter_id = corr_payload->pes_data_filter_id;
                    sub_corr_payload.filter_qualifier = corr_payload->filter_qualifier;

                    DVB_SUB_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE, "PesProcessTask", "HDI_EV_PES_PACKET_CORRUPT_XT (DVB_SUB)"));

                    OSQPostPayload(SDF_EV_QUEUE, PES_EV_SUBTITLE_PACKET_CORRUPT,
                        &sub_corr_payload, sizeof(PES_PL_SUBTITLE_PACKET_CORRUPT));
                }

                /* If Teletext_Subtitle PES data corrupted */
                if (    (corr_payload->pes_data_filter_id == subtitles_filter_id) &&
                    (corr_payload->filter_qualifier == ttxt_filter_qualifier))
                {
                    current_page_no = ttxt_page_no + 1;
                    page_start = FALSE;
                    sub_corr_payload.pes_data_filter_id = corr_payload->pes_data_filter_id;
                    sub_corr_payload.filter_qualifier = corr_payload->filter_qualifier;
                    TTXT_SUB_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE,"PesProcessTask", "PES: HDI_EV_PES_PACKET_CORRUPT_XT (ttxt_filter_qualifier)"));
                    OSQPostPayload (SDF_EV_QUEUE,
                                                    PES_EV_TTXT_SUBTITLE_PACKET_CORRUPT,
                                                    &sub_corr_payload,
                                                    sizeof (PES_PL_SUBTITLE_PACKET_CORRUPT));
                }
#endif /*ENABLE_SUBT_SUPPORT*/
                /* If Low_Speed PES data corrupted */
                if (corr_payload->pes_data_filter_id == LOWSPEED_DATA_FILTER_ID)
                {
                    lsd_corr_payload.pes_data_filter_id = corr_payload->pes_data_filter_id;
                    lsd_corr_payload.filter_qualifier = corr_payload->filter_qualifier;

                    OSQPostPayload(LSD_EV_QUEUE, PES_EV_LOW_SPEED_DATA_PACKET_CORRUPT,
                        &lsd_corr_payload, sizeof(PES_PL_LOW_SPEED_DATA_PACKET_CORRUPT));
                }
            }
            break;

            default:
            break;

        }    /* End of switch */

        if(pes_msg) /* don't free a NULL buffer */
        {
            OSFreeMsgBuffer(pes_msg);


            /* Used for event profiling */
            EVENT_TRACE_SET_OUT_TIME(pes_event_profile);


        }

    } /* end of while(1)*/
}


/*******************************************************************************
 *
 *  Function Name : CORERequestPesTransferXt
 *  Description   : Called by the drivers to request memory in the circular
 *                  buffer.
 *
 *  Parameters    : DEVICE_NO device_no,
 *                  UBYTE pes_data_filter_id,
 *                  USHORT filter_qualifier,
 *                  USHORT length,
 *                  PACKET_TRANSFER_PARAMS *destination
 *  Changes       : bytes_to_end_of_buffer, buffer_free_space
 *  Returns       : OK, NO_SPACE, FILTER_ID_MISMATCH
 *
 ******************************************************************************/
HDI_STATUS CORERequestPesTransferXt(DEVICE_NO device_no, UBYTE pes_data_filter_id,
                                    USHORT filter_qualifier, USHORT length,
                                    PACKET_TRANSFER_PARAMS *destination)
{
    HDI_STATUS ret_status = OK;
#ifdef ENABLE_SUBT_SUPPORT
    USHORT bytes_to_end_of_buffer;
#endif /* ENABLE_SUBT_SUPPORT */

    if (pes_data_filter_id == LOWSPEED_DATA_FILTER_ID)
    {
        /*re-route this call to LSD code */
        ret_status = RequestPesTransferLSD(device_no, pes_data_filter_id, filter_qualifier, length, destination);
    }
#ifdef ENABLE_SUBT_SUPPORT
    else if (pes_data_filter_id == subtitles_filter_id)
    {
        if ((filter_qualifier == subtitles_filter_qualifier)
            ||(filter_qualifier == ttxt_filter_qualifier)
#ifdef ENABLE_STB_TTXT_SUPPORT
            ||(filter_qualifier == ttxt_magazine_filter_qualifier)
#endif /*ENABLE_STB_TTXT_SUPPORT*/
#ifdef ENABLE_TTML_SUBTITLES
            ||(filter_qualifier == ttml_subtitles_filter_qualifier)
#endif /* ENABLE_TTML_SUBTITLES */
            )
        {
            bytes_to_end_of_buffer = PES_RX_BUFFER_SIZE - (pes_buffer_write_ptr - pes_buffer);
            destination->write_p = pes_buffer_write_ptr;

            PES_DBG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, "CORERequestPesTransferXt", "pes_data_filt_id %d, len %d, free_space %d",
                pes_data_filter_id, length, buffer_free_space));

            if (length > buffer_free_space)
            {
                ret_status = NO_SPACE;

                /* For TTML/SMPTE, do not free the buffer. */
                if(filter_qualifier != ttml_subtitles_filter_qualifier)
                {
                    /* If we reach this point then we should free up all the chunks belonging to the  */
                    /* last incomplete subtitle packet as we will never now receive a packet complete */
                    /* event. However, we only find out where a packet boundary lies when we receive  */
                    /* an event. So, we could free all chunks back to the last known boundary, but    */
                    /* that is functionally equivalent to freeing all the space. Or we could wait for */
                    /* the next event and free from the end of that. But there is no way of knowing   */
                    /* how many, if any, events are still pending. If we don't do something we will   */
                    /* lock out any further transfers. Conclusion - free the buffer!! INM CQ29827     */

                    buffer_free_space = PES_RX_BUFFER_SIZE;
                }
            }
            else
            {
                if (length > bytes_to_end_of_buffer)  /* Payload wraps around start of buffer */
                {
                    destination->main_transfer_size = bytes_to_end_of_buffer;
                    destination->buffer_start_p = pes_buffer;
                    destination->additional_transfer_size = length - bytes_to_end_of_buffer;
                    pes_buffer_write_ptr = pes_buffer;
                    pes_buffer_write_ptr += (length - bytes_to_end_of_buffer);
                }
                else
                {
                    destination->main_transfer_size = length;
                    destination->buffer_start_p = NULL;
                    destination->additional_transfer_size = 0;
                    pes_buffer_write_ptr += length;
                }
                buffer_free_space -= length;
            }
        }
        else
        {

            SUB_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE, "CORERequestPesTransferXt", "FILTER_ID_MISMATCH"));

            ret_status = FILTER_ID_MISMATCH;
        }
    }
#endif /* ENABLE_SUBT_SUPPORT */
    else
    {

        SUB_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE, "CORERequestPesTransferXt", "FILTER_ID_MISMATCH"));

        ret_status = FILTER_ID_MISMATCH;
    }

    return ret_status;
}


/*******************************************************************************
 *
 *  Function Name : COREPesTransferredXt
 *  Description   : Called by the drivers to tell the Core that the previously
 *                  requested transmission has finished. Because in the current
 *                  implementation we don't process any data until we receive
 *                  the whole PES packet, we don't need to do any processing here.
 *
 *  Parameters    : DEVICE_NO device_no,
 *                  UBYTE pes_data_filter_id,
 *                  USHORT filter_qualifier
 *  Changes       : None
 *  Returns       : OK, FILTER_ID_MISMATCH
 *
 ******************************************************************************/
HDI_STATUS COREPesTransferredXt(DEVICE_NO device_no, UBYTE pes_data_filter_id,
                                USHORT filter_qualifier)
{
    HDI_STATUS ret_status = OK;

    if (pes_data_filter_id == LOWSPEED_DATA_FILTER_ID)
    {
        /* re-route this call to LSD code */
        ret_status = RequestPesTransferredLSD(device_no, pes_data_filter_id, filter_qualifier);
    }
#ifdef ENABLE_SUBT_SUPPORT
    else if (pes_data_filter_id == subtitles_filter_id)
    {
        if ((filter_qualifier != subtitles_filter_qualifier)
            && (filter_qualifier != ttxt_filter_qualifier)
#ifdef ENABLE_STB_TTXT_SUPPORT
            && (filter_qualifier != ttxt_magazine_filter_qualifier)
#endif /*ENABLE_STB_TTXT_SUPPORT*/
#ifdef ENABLE_TTML_SUBTITLES
            && (filter_qualifier != ttml_subtitles_filter_qualifier)
#endif /* ENABLE_TTML_SUBTITLES */
            )
        {
            ret_status = FILTER_ID_MISMATCH;
        }
    }
#endif /* ENABLE_SUBT_SUPPORT */
    else
    {
        ret_status = FILTER_ID_MISMATCH;
    }

    PES_DBG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, "COREPesTransferredXt", "ret_status: %d, pes_data_filt_id: %d",
                ret_status, pes_data_filter_id));

    return ret_status;
}

/*******************************************************************************
 *
 *  Function Name : RetrieveShort
 *  Description   :
 *
 *  Parameters    : unsigned char **data
 *  Changes       : None.
 *  Returns       : USHORT
 *
 ******************************************************************************/
USHORT RetrieveShort(unsigned char **data)
{
    USHORT temp;

    temp = (*(*data)++ * 256);
    temp += (*(*data)++ );
    return(temp);
}


/*******************************************************************************
 *
 *  Function Name : RetrieveThreeBytes
 *  Description   :
 *
 *  Parameters    : unsigned char **data
 *  Changes       : None
 *  Returns       : ULONG
 *
 ******************************************************************************/
ULONG RetrieveThreeBytes(unsigned char **data)
{
    ULONG temp;

    temp = (*(*data)++ * 65536);
    temp += (*(*data)++  * 256);
    temp += (*(*data)++ );
    return(temp);
}


/*******************************************************************************
 *
 *  Function Name : RetrievePTS
 *  Description   :
 *
 *  Parameters    : UBYTE *pts_in_ptr,
 *                  UBYTE *pts_out_ptr. OUT
 *  Changes       : None
 *  Returns       : None
 *
 ******************************************************************************/
void RetrievePTS( UBYTE *pts_in_ptr, UBYTE *pts_out_ptr)
{
    pts_out_ptr[0] = (pts_in_ptr[3] << 7) | (pts_in_ptr[4] >> 1);
    pts_out_ptr[1] = ((pts_in_ptr[2] << 6) & 0x80) | (pts_in_ptr[3] >> 1);
    pts_out_ptr[2] = (pts_in_ptr[1] << 6) | (pts_in_ptr[2] >> 2);
    pts_out_ptr[3] = ((pts_in_ptr[0] << 5) & 0xC0) | (pts_in_ptr[1] >> 2);
    pts_out_ptr[4] = (pts_in_ptr[0] >> 3) & 0x01;

}

/*******************************************************************************
 *
 *  Function Name : PesAllocateSubtitleFilter
 *  Description   :    LSD. To be done
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
STATUS PesAllocateSubtitleFilter (UBYTE pes_data_filter_id)
{
#ifdef ENABLE_SUBT_SUPPORT
    subtitles_filter_id = pes_data_filter_id;
#endif /* ENABLE_SUBT_SUPPORT */
    return OK;
}

/*******************************************************************************
 *
 *  Function Name : PesConfigureSubtitleFilter
 *  Description   : Store locally the filter parameters and call the HDI4
 *                  function pasing the demux_no. Called from the SDF task.
 *
 *  Parameters    : UBYTE  pes_data_filter_id,
 *                  USHORT filter_qualifier,
 *                  USHORT pid,
 *                  USHORT composition_pg_id,
 *                  USHORT ancillary_pg_id
 *  Changes       : subtitles_composition_pg_id,
 *                  subtitles_ancillary_pg_id,
 *                  subtitles_filter_qualifier
 *  Returns       : status returned by HDIConfigurePesFilterXt
 *
 ******************************************************************************/
STATUS PesConfigureSubtitleFilter (UBYTE  pes_data_filter_id,
                                   USHORT filter_qualifier,
                                   USHORT pid,
                                   USHORT composition_pg_id,
                                   USHORT ancillary_pg_id)
{
    STATUS status = NOT_OK;
#ifdef ENABLE_SUBT_SUPPORT
    /* Store composition_pg_id and ancillary_pg_id to do the filtering later */
    subtitles_composition_pg_id = composition_pg_id;
    subtitles_ancillary_pg_id = ancillary_pg_id;
    subtitles_filter_qualifier = filter_qualifier;

    if (demux_no != INVALID_DEMUX)
    {
        pes_filter_state = PES_FILTER_CONFIGURED;
        status = HDIConfigurePesFilterXt(demux_no, pes_data_filter_id, filter_qualifier, pid);

        DVB_SUB_DBG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, "PesConfigureSubtitleFilter", "pes_data_filt_id: %d, filter_qualifier: %d, pid: %d, status: %d",
                                     pes_data_filter_id, filter_qualifier, pid, status));
    }
#endif /* ENABLE_SUBT_SUPPORT */
    return status;
}

/*******************************************************************************
 *
 *  Function Name : PesDisablePseudoSubtitleFilter
 *  Description   : Called from the SDF task. It maps the call into the HDI4
 *                  function adding demux_no.
 *
 *  Parameters    : UBYTE pes_data_filter_id
 *  Changes       : None.
 *  Returns       : status returned by HDIDisablePseudoPesFilterXt
 *
 ******************************************************************************/
STATUS PesDisableTTMLSubtitleFifo (UBYTE pes_data_filter_id,XCONNECTION xconnection)
{
    STATUS status = NOT_OK;

#ifdef ENABLE_SUBT_SUPPORT
    /* Modified for proper disabling of filters */
    if ((demux_no != INVALID_DEMUX) && (pes_filter_state != PES_FILTER_DISABLED))
    {
        /* This is not the most elegant place for this fix, but it is the most practical */
        /* Make sure that circular buffer gets reset whenever the filter is reset.       */
        buffer_free_space = PES_RX_BUFFER_SIZE;
        pes_filter_state = PES_FILTER_DISABLED;
        //subtitles_filter_qualifier = 0;
        ttml_subtitles_filter_qualifier = 0;

        status = HDISHIMDisablePesFilterParams(demux_no, pes_data_filter_id,xconnection);

        SUB_DBG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, "PesDisablePseudoSubtitleFilter", "pes_data_filter_id: %d", pes_data_filter_id));

    }
#endif /* ENABLE_SUBT_SUPPORT */

    return status;
}

/*******************************************************************************
 *
 *  Function Name : PesConfigurePseudoSubtitleFilter
 *  Description   : Store locally the filter parameters and call the HDI4
 *                  function pasing the demux_no. Called from the SDF task.
 *
 *  Parameters    : UBYTE  pes_data_filter_id,
 *                  USHORT filter_qualifier,
 *                  USHORT pid,
 *                  XCONNECTION xconnection
 *  Changes       : subtitles_filter_qualifier
 *  Returns       : status returned by HDIConfigurePseudoPesFilterXt
 *
 ******************************************************************************/
STATUS PesConfigureTTMLSubtitleFifo (UBYTE  pes_data_filter_id,
                                   USHORT filter_qualifier,
                                   USHORT pid,
                                   XCONNECTION xconnection)
{
    STATUS status = NOT_OK;
#ifdef ENABLE_SUBT_SUPPORT
    //subtitles_filter_qualifier = filter_qualifier;
    ttml_subtitles_filter_qualifier = filter_qualifier;

    if (demux_no != INVALID_DEMUX)
    {
        pes_filter_state = PES_FILTER_CONFIGURED;
        status = HDISHIMEnablePesFilterParams(demux_no, pes_data_filter_id, filter_qualifier, pid,xconnection);

        DVB_SUB_DBG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, "PesConfigurePseudoSubtitleFilter", "pes_data_filt_id: %d, filter_qualifier: %d, pid: %d, status: %d",
                                     pes_data_filter_id, filter_qualifier, pid, status));
    }
#endif /* ENABLE_SUBT_SUPPORT */
    return status;
}



/*******************************************************************************
 *
 *  Function Name:    PesConfigureTtxtSubtitleFilter ()
 *  Description:    Store locally the filter parameters and call the HDI4
 *                          function pasing the demux_no. Called from the SDF task.
 *
 *  Parameters:    UBYTE  pes_data_filter_id,
 *                          USHORT filter_qualifier,
 *                          USHORT pid,
 *                          USHORT magazine_no,
 *                          USHORT page_no
 *  Changes:        ttxt_magazine_no,
 *                          ttxt_page_no,
 *                          ttxt_filter_qualifier
 *  Returns:        status returned by HDIConfigurePesFilterXt
 *
 ******************************************************************************/
STATUS PesConfigureTtxtSubtitleFilter (UBYTE  pes_data_filter_id,
                                                                            USHORT filter_qualifier,
                                                                            USHORT pid,
                                                                            USHORT magazine_no,
                                                                            USHORT page_no)
{
    STATUS status = NOT_OK;
#ifdef ENABLE_SUBT_SUPPORT
    /* Store ttxt_magazine_no and ttxt_magazine_no to do the filtering later */
    ttxt_magazine_no = magazine_no;
    ttxt_page_no = page_no;
    ttxt_filter_qualifier = filter_qualifier;

    if (demux_no != INVALID_DEMUX)
    {
        TTXT_SUB_DBG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,"PesConfigureTtxtSubtitleFilter", "pdf_id %d fq %d pid %d",
                                            pes_data_filter_id,
                                            filter_qualifier,
                                            pid));
        pes_filter_state = PES_FILTER_CONFIGURED;
        status = HDIConfigurePesFilterXt (    demux_no,
                                                            pes_data_filter_id,
                                                            filter_qualifier,
                                                            pid);
        TTXT_SUB_DBG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,"PesConfigureTtxtSubtitleFilter", "TXT: HDIConfigurePesFilterXt pdf_id %d fq %d pid %d Status=%d",
                                      pes_data_filter_id, filter_qualifier, pid, status));
    }
#endif /* ENABLE_SUBT_SUPPORT */

    return (status);
}


/*******************************************************************************
 *
 *  Function Name : PesDisableSubtitleFilter
 *  Description   : Called from the SDF task. It maps the call into the HDI4
 *                  function adding demux_no.
 *
 *  Parameters    : UBYTE pes_data_filter_id
 *  Changes       : None.
 *  Returns       : status returned by HDIDisablePesFilterXt
 *
 ******************************************************************************/
STATUS PesDisableSubtitleFilter (UBYTE pes_data_filter_id)
{
    STATUS status = NOT_OK;
#ifdef ENABLE_SUBT_SUPPORT
    /* Modified for proper disabling of filters */
    if ((demux_no != INVALID_DEMUX) && (pes_filter_state != PES_FILTER_DISABLED))
    {
        /* This is not the most elegant place for this fix, but it is the most practical */
        /* Make sure that circular buffer gets reset whenever the filter is reset.       */
        buffer_free_space = PES_RX_BUFFER_SIZE;
        pes_filter_state = PES_FILTER_DISABLED;
        subtitles_filter_qualifier = 0;
        ttxt_filter_qualifier = 0;
#ifdef ENABLE_STB_TTXT_SUPPORT
        ttxt_magazine_filter_qualifier = 0;
#endif /*ENABLE_STB_TTXT_SUPPORT*/

        status = HDIDisablePesFilterXt(demux_no, pes_data_filter_id);

        /* BEGIN_IRIS_LIVE_FIX_DYNAMIC_SUBT_WA */
        /* PURPOSE: UpdateCaSystem after SetDemuxPid for subtitle (like AV) */
#if defined(DAI_WA_FOR_DYNAMIC_SUBTITLE_CHANGE) || defined(IRIS_LIVE_FIX_DYNAMIC_SUBT_WA)
        if (status == OK)
        {
            HDISHIM_DEMUX_UpdateSubtitleCAEnableStatus(FALSE);
        }
#endif
        /* END_IRIS_LIVE_FIX_DYNAMIC_SUBT_WA */

        SUB_DBG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, "PesDisableSubtitleFilter", "pes_data_filter_id: %d", pes_data_filter_id));

    }
#endif /* ENABLE_SUBT_SUPPORT */

    return status;
}


/*******************************************************************************
 *
 *  Function Name : PesDeallocateSubtitleFilter
 *  Description   : Called from the SDF task. It maps the call into the HDI4
 *                  function adding demux_no.
 *
 *  Parameters    : UBYTE pes_data_filter_id
 *  Changes       : None.
 *  Returns       : status returned by HDIDeallocatePesFilterXt
 *
 ******************************************************************************/
STATUS PesDeallocateSubtitleFilter (UBYTE pes_data_filter_id)
{
    STATUS status = NOT_OK;
#ifdef ENABLE_SUBT_SUPPORT
    if (demux_no != INVALID_DEMUX)
    {
        status = HDIDeallocatePesFilterXt(demux_no, pes_data_filter_id);

        SUB_DBG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, "PesDeallocateSubtitleFilter", "pes_data_filter_id: %d", pes_data_filter_id));

    }
#endif /* ENABLE_SUBT_SUPPORT */

    return status;
}


/*******************************************************************************
 *
 *  Function Name : PesGetPcr
 *  Description   : Called from the SDF task. It maps the call into the HDI4
 *                  function adding demux_no.
 *
 *  Parameters    : PCR *pcr_p. OUT
 *  Changes       : None.
 *  Returns       : status returned by HDIGetPcrXt
 *
 ******************************************************************************/
STATUS PesGetPcr (PCR *pcr_p)
{
    STATUS status = NOT_OK;
#ifdef ENABLE_SUBT_SUPPORT
    if (demux_no != INVALID_DEMUX)
    {
        status = HDIGetPcrXt(demux_no,pcr_p);
    }
#endif /* ENABLE_SUBT_SUPPORT */
    return status;
}


/*******************************************************************************
 *
 *  Function Name : SubtFilterInit
 *  Description   : Called from the Service Monitor when an xconnection for
 *                  live-viewing or playback is created. It stores the demux_no
 *                  and allocates the filter for subtitles.
 *
 *  Parameters    : DEVICE_NO device_no,
 *                  UBYTE data_filters. Number of data filters in the demux.
 *  Changes       : demux_no
 *  Returns       : None
 *
 ******************************************************************************/
void SubtFilterInit (DEVICE_NO device_no, UBYTE data_filters)
{
#ifdef ENABLE_SUBT_SUPPORT
    if (data_filters > subtitles_filter_id)
    {
        demux_no = device_no;
        HDIAllocatePesFilterXt(demux_no, subtitles_filter_id);

        SUB_DBG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, "SubtFilterInit", "subtitles_filter_id: %d", subtitles_filter_id));

    }
#endif /* ENABLE_SUBT_SUPPORT */
}


/*******************************************************************************
 *
 *  Function Name : SubtFilterEnd
 *  Description   : Called from the Service Monitor when an xconnection for
 *                  live-viewing or playback is destroyed. It clears the demux_no
 *                  and deallocates the filter for subtitles.
 *
 *  Parameters    : void
 *  Changes       : demux_no
 *  Returns       : None
 *
 ******************************************************************************/
void SubtFilterEnd (void)
{
#ifdef ENABLE_SUBT_SUPPORT

    if (demux_no != INVALID_DEMUX)
    {
        /* Modified for proper disabling of filters */
        if (pes_filter_state != PES_FILTER_DISABLED)
        {
            (void)PesDisableSubtitleFilter (subtitles_filter_id);
        }
        HDIDeallocatePesFilterXt(demux_no, subtitles_filter_id);

        SUB_DBG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, "SubtFilterEnd", "subtitles_filter_id: %d", subtitles_filter_id));

        demux_no = INVALID_DEMUX;
    }
#endif /* ENABLE_SUBT_SUPPORT */
}

#ifdef ENABLE_SUBT_SUPPORT
/*******************************************************************************
 *
 *  Function Name : ReverseByte
 *  Description   : Function to reverse the byte value
 *
 *  Parameters    : UBYTE
 *  Changes       : .
 *  Returns       : Returns reversed UBYTE
 *
 ******************************************************************************/
static UBYTE ReverseByte (UBYTE x)
{
    UBYTE h = 0;
    USHORT i = 0;

    for(h = i = 0; i < 8; i++)
    {
        h = (h << 1) + (x & 1);
        x >>= 1;
    }

    return (h);
}

/*******************************************************************************
 *
 *  Function Name : GetDataHamming24_18
 *  Description   : Gets the value of string encoded using Hamming 24X18 table.
 *
 *  Parameters    : UBYTE *data
 *  Changes       : .
 *  Returns       : ULONG decoded value.
 *
 ******************************************************************************/
ULONG GetDataHamming24_18( const UBYTE* p )
{
  UBYTE a, b, c;
  ULONG val;

  a = ReverseByte (p[0]);
  b = ReverseByte (p[1]);
  c = ReverseByte (p[2]);

  val = ((a >> 2) &  1)   |
        ((a >> 3) & 14)   |
        ((b & 127) << 4)  |
        ((c & 127) << 11) ;

  return val;
}

/*******************************************************************************
 *
 *  Function Name:    ProcessTtxtSubtitlePacket ()
 *  Description:    Process a PES packet for Teletext_Subtitle and notifies the arrival
 *                to the the SDF task. If some error is detected when processing the
 *                PES packet, a corruption event is sent to the SDF task.
 *                To do the processing easier for now, if the PES packet
 *                is not in a contiguous area in the circular buffer,
 *                we move the data into a linear buffer.
 *
 *                CQ46425 - On DBS Harmonic system, it is common for several
 *                padding packets to be sent up with a Teletext_Subtitle packet.
 *                We must therefore continue parsing the data until all packets have
 *                been processed. This should not affect other systems.
 *
 *  Parameters:    UBYTE pes_data_filter_id,
 *                          USHORT filter_qualifier,
 *                          UBYTE* data,
 *                          ULONG data_len
 *  Changes:        pes_processing_buffer, buffer_free_space
 *  Returns:        void
 *
 ******************************************************************************/
static void ProcessTtxtSubtitlePacket (UBYTE pes_data_filter_id,
                                                                        USHORT filter_qualifier,
                                                                        UBYTE* data,
                                                                        ULONG data_len)

{
    PES_PL_SUBTITLE_PES_PACKET_COMPLETE ppayload;
    PES_PL_SUBTITLE_PACKET_CORRUPT cpayload;
    BOOLEAN pts = FALSE;
    PTS seg_pts={{0}};
    ULONG bytes_transferred = 0;
    UBYTE *transfer_start_p=NULL;
    STATUS fss_stat = OK;
    ULONG temp_bytes_processed;
    ULONG total_bytes_processed = 0;
    ULONG remaining_data_len;
    USHORT i = 1;

    (void)memset((void*)&seg_pts, 0, sizeof(PTS));

    /* Move to the linear buffer if it wrapped around to make processing easier */
    /* Must make sure that linear buffer is big enough for incoming data. */
    /* Currently done by #defining PES_PROC_BUFFER_SIZE = PES_RX_BUFFER_SIZE */
    if (data + data_len > pes_buffer + PES_RX_BUFFER_SIZE)
    {
        if (data_len < PES_PROC_BUFFER_SIZE)
        {
            ULONG remaining_lenth = pes_buffer + PES_RX_BUFFER_SIZE - data;

            memcpy (pes_processing_buffer, data, remaining_lenth);
            memcpy (pes_processing_buffer + remaining_lenth,
                            pes_buffer,
                            data_len - remaining_lenth);
            data = pes_processing_buffer;
        }
        else
        {
            fss_stat = SUB_LINEAR_BUFFER_FULL_ERROR;
            TTXT_SUB_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE,"ProcessTtxtSubtitlePacket", "Packet bigger than linear buffer"));
        }
    }

    remaining_data_len = data_len;

    i = i; /* For Solving the PCLint Warning */

    while ((total_bytes_processed < data_len) && (fss_stat == OK))
    {
        temp_bytes_processed = 0;
        bytes_transferred = 0;

        fss_stat = FilterTtxtSubtitleData ( pes_data_filter_id,
                                                                filter_qualifier,
                                                                data,
                                                                remaining_data_len,
                                                                &pts,
                                                                &seg_pts,
                                                                &transfer_start_p,
                                                                &bytes_transferred,
                                                                &temp_bytes_processed);
        if (fss_stat == OK)
        {
            if (bytes_transferred > 0)
            {
                if (pts == TRUE)
                {
                    ppayload.pts_present = TRUE;
                    ppayload.packet_PTS.pts_value[0] = seg_pts.pts_value[0];
                    ppayload.packet_PTS.pts_value[1] = seg_pts.pts_value[1];
                    ppayload.packet_PTS.pts_value[2] = seg_pts.pts_value[2];
                    ppayload.packet_PTS.pts_value[3] = seg_pts.pts_value[3];
                    ppayload.packet_PTS.pts_value[4] = seg_pts.pts_value[4];
                }
                else
                {
                    ppayload.pts_present = FALSE;
                }

                ppayload.pes_data_filter_id = pes_data_filter_id;
                ppayload.filter_qualifier = filter_qualifier;
                ppayload.transfer_start_p = transfer_start_p;
                ppayload.number_bytes_transferred = bytes_transferred;

                /* send eqivalent of HDI_EV_PES_PACKET_COMPLETE_XT to SDF task  */
                OSQEasyPost (&ppayload,
                                        sizeof (PES_PL_SUBTITLE_PES_PACKET_COMPLETE),
                                        SDF_EV_QUEUE,
                                        PES_TASK,
                                        SDF_TASK,
                                        PES_EV_TTXT_SUBTITLE_PES_PACKET_COMPLETE);
            }

            data += temp_bytes_processed;
            remaining_data_len -= temp_bytes_processed;
            total_bytes_processed += temp_bytes_processed;
            i++;
        }
    }

    if (fss_stat != OK)  /* We found some unexpected error, notify SDF task */
    {
        cpayload.pes_data_filter_id = pes_data_filter_id;
        cpayload.filter_qualifier = filter_qualifier;
        current_page_no = ttxt_page_no + 1;
        page_start = FALSE;

        TTXT_SUB_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE,"ProcessTtxtSubtitlePacket", "Returned error status %d", fss_stat));
        /* send eqivalent of HDI_EV_PES_PACKET_CORRUPT_XT to SDF task  */
        OSQEasyPost (&cpayload,
                                sizeof (PES_PL_SUBTITLE_PACKET_CORRUPT),
                                SDF_EV_QUEUE,
                                PES_TASK,
                                SDF_TASK,
                                PES_EV_TTXT_SUBTITLE_PACKET_CORRUPT);
    }

    /* buffer_free_space may have been reset before event was handled so make sure */
    /* that size cannot be increased beyond PES_RX_BUFFER_SIZE */
    if (buffer_free_space + data_len > PES_RX_BUFFER_SIZE)
    {
        buffer_free_space = PES_RX_BUFFER_SIZE;
    }
    else
    {
        buffer_free_space += data_len;
    }

}


/*******************************************************************************
 *
 *  Function Name:    FilterTtxtSubtitleData ()
 *  Description:    Check if the Teletext Subtitles PES packet complies with ETSI 300706,
 *                          retrieve PTS if it's available, pass packets matching
 *                          magazine_no and page_no onto the SDF task,
 *                          and returns the start pointer and the number of bytes
 *                          that have been passed onto the SDF task.
 *
 *                          CQ46425 - Must now handle the presence of padding packets
 *                          with stream_id = 0xbe. Also, need to return the number of
 *                          bytes parsed during this call so that ProcessTtxtSubtitlePacket
 *                          can tell if entire data_len has been processed.
 *
 *  Parameters:    UBYTE pes_data_filter_id,
 *                          USHORT filter_qualifier,
 *                          UBYTE *data,
 *                          ULONG data_len,
 *                          BOOLEAN *pts. OUT. telling if PTS has been copied into seg_pts.
 *                          PTS *seg_pts. OUT. pointer to PTS structure.
 *                          UBYTE **transfer_start_p. OUT. Start pointer in SDF buffer.
 *                          ULONG *bytes_transferred. OUT. Bytes transferred to SDF task.
 *                          ULONG *pes_bytes_processed. OUT. Bytes processed during this pass.
 *  Changes:        None.
 *  Returns:        OK, NOT_OK, PES_HEADER_ERROR, TTXT_SUB_HEADER_ERROR,
 *                TTXT_SUB_DATA_ERROR
 *
 ******************************************************************************/
static STATUS FilterTtxtSubtitleData (UBYTE pes_data_filter_id,
                                                                USHORT filter_qualifier,
                                                                UBYTE *data,
                                                                ULONG data_len,
                                                                BOOLEAN *pts,
                                                                PTS *seg_pts,
                                                                UBYTE **transfer_start_p,
                                                                ULONG *bytes_transferred,
                                                                ULONG *pes_bytes_processed)
{
    STATUS status = NOT_OK;
    STATUS status_sdf = OK;
    USHORT bits_processed = 0;
    UBYTE *transfer_segment_p=NULL;
    SHORT remaining_length = 0;
    UBYTE *start_data = 0;

    /* PES header */
    ULONG packet_start_code_prefix = 0;
    UBYTE stream_id = 0;
    USHORT PES_packet_length = 0;
    UBYTE type_10 = 0;
    UBYTE PES_scrambling_control = 0;
    UBYTE data_alignment_indicator = 0;
    UBYTE PTS_DTS_Flags = 0;
    UBYTE PES_header_data_length = 0;

    /* PES_data_field, Teletext_Subtitle */
    UBYTE data_identifier = 0;
    UBYTE data_unit_id = 0;
    UBYTE data_unit_length = 0;
    UBYTE line_offset = 0;
    UBYTE framing_code = 0;
    UBYTE magazine_no = 0;
    UBYTE packet_no = 0;
    UBYTE page_no = 0;
    UBYTE data_byte13 = 0;
    UBYTE tramission_type = 0;
    UBYTE PacktAddr1 = 0;
    UBYTE PacktAddr2 = 0;
    UBYTE page_no_units = 0;
    UBYTE page_no_tens = 0;
    UBYTE controlbits = 0;
    BOOLEAN post_packet = FALSE;
    UBYTE dummy_packet[TTXT_SUB_DATA_UNIT_LENGTH] = {0, 0, 40, 40, 23, 23, 0};
    ULONG cur_ticks = 0;
    ULONG diff_ticks = 0;
    static ULONG data_packet_ticks = 0;

    /* For Solving the PCLint Warnings */
    controlbits = controlbits;
    framing_code = framing_code;
    line_offset = line_offset;

    start_data = data;

    if (data_len > (LENGTH_TO_PTS_DTS + LENGTH_TO_PTS_DTS_FLAG))
    {
        /* process PES header */
        packet_start_code_prefix = RetrieveThreeBytes(&data);
        stream_id = *data++;
        PES_packet_length = RetrieveShort(&data);

        /* Handle Teletextsubtitle packets here - padding packets below */
        if (    (packet_start_code_prefix == PES_PACKET_START_CODE_PREFIX) &&
            (stream_id == PES_SUB_STREAM_ID) )
        {
            type_10 = RetrieveByteBitsFromSection(data, &bits_processed, 2);
            PES_scrambling_control = RetrieveByteBitsFromSection(data, &bits_processed, 2);
            bits_processed += 1; /* jump PES_priority */
            data_alignment_indicator = RetrieveByteBitsFromSection(data, &bits_processed, 1);
            bits_processed += 2; /* jump copyright and original_or_copy */
            data++;

            bits_processed = 0;
            PTS_DTS_Flags = RetrieveByteBitsFromSection(data, &bits_processed, 2);
            bits_processed += 6; /* jump ESCR_flag:1, ES_rate_flag:1, DSM_trick_mode_flag:1,
            additional_copy_info_flag:1, PES_CRC_flag:1, PES_extension_flag:1 */
            data++;

            PES_header_data_length = *data++;
            bits_processed += 8;

            /* Check rest of header info */
            if ((type_10 == 2) &&
                (PES_scrambling_control == PES_NOT_SCRAMBLED))
            {
                /* Get PTS and jump the PES header to carry on with PES_packet_data_bytes */
                *pts = FALSE;
                if ((PES_header_data_length  > 0 ) && (data_len > PES_header_data_length))
                {
                    if ((PTS_DTS_Flags == 2) || (PTS_DTS_Flags == 3))
                    {
                        RetrievePTS (data, seg_pts->pts_value);
                        *pts = TRUE;
                    }

                    data += PES_header_data_length;
                    bits_processed += PES_header_data_length;
                }

                data_identifier = *data++;
                bits_processed += 8;

                if (    (data_identifier >= TTXT_SUB_EBU_DATA_IDENTIFIER_10) &&
                    (data_identifier <= TTXT_SUB_EBU_DATA_IDENTIFIER_1F) )
                {

                    remaining_length = (PES_packet_length -
                                                    PES_header_data_length -
                                                    PES_FLAGS_SIZE -
                                                    PES_DATA_IDENTIFIER_SIZE);

                    while (remaining_length > 0)
                    {
                        data_unit_id = *data++;
                        data_unit_length = *data++;
                        remaining_length -= 2;    /* reducing remaining_length by data_unit_id & data_unit_length */

                        /* ULive00470681: Data Unit ID has to be either of teletext subtitle
                         * data type or non teletext subtitle data (teletext magazine) type.
                         * This will allow to filter teletext subtitle page effectively (like
                         * reducing of time to intimate page completion) */
                        if ((data_unit_id == TTXT_SUB_EBU_TELETEXT_SUBTITLE_DATA)
                            ||(data_unit_id == TTXT_SUB_EBU_TELETEXT_NON_SUBTITLE_DATA))
                        {
                            line_offset = (*(data + 0) & 0x1F);    /* line_offset: 5 bits, mask with 0x1F to get line_offset */

                            framing_code = (*(data + 1));

                            /* Get magazine_no & packet_no */
                            PacktAddr1 = Hamming8_4[*(data + 2)];
                            PacktAddr2 = Hamming8_4[*(data + 3)];
                            packet_no = ((PacktAddr1 >> 3) |(PacktAddr2 << 1));
                            magazine_no = (PacktAddr1 & TTXT_SUB_MAGAZINE_MASK);

                            /* check for required mag_no, packet_no and page_no */
                            if (magazine_no == ttxt_magazine_no)
                            {
                                if (packet_no == 0)
                                {
                                    /* Get page_no */
                                    page_no_units = Hamming8_4[*(data + 4)];
                                    page_no_tens = Hamming8_4[*(data + 5)];
                                    page_no = (page_no_units |(page_no_tens << 4));

                                    current_page_no = page_no;

                                    if ((page_no == ttxt_page_no) &&
                                        (data_unit_id == TTXT_SUB_EBU_TELETEXT_SUBTITLE_DATA))
                                    {
                                        /* We have recieved the next page. Post a dummy packet so that the
                                        * upper layers knows the page ends */
                                        if (page_start == TRUE)
                                        {
                                            PES_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"FilterTtxtSubtitleData", "Posting dummy_packet for page end info to upper layer"));
                                            /* posting dummy_packet to SDF buffer */
                                            status_sdf = PostDataToSubtitles (    pes_data_filter_id,
                                                                                                    filter_qualifier,
                                                                                                    dummy_packet,
                                                                                                    TTXT_SUB_DATA_UNIT_LENGTH,
                                                                                                    &transfer_segment_p);
                                            if (status_sdf == OK)
                                            {
                                                if (*bytes_transferred == 0)
                                                {
                                                    *transfer_start_p = transfer_segment_p;    /* Incase of first packet */
                                                }
                                                *bytes_transferred += TTXT_SUB_DATA_UNIT_LENGTH;
                                            }
                                        }


                                        page_start = TRUE;
                                        post_packet = TRUE;

                                        /* Get type of Transmission mode
                                        * 0th packet, 2nd bit(C11 Control Bit) of 13th
                                        * byte tells about type of Transmission
                                        */
                                        data_byte13 = Hamming8_4[*(data + 11)];
                                        /* 1st bit of the 13th data byte after hamming
                                         * decoding indicates type of transmission
                                         */
                                        tramission_type = ((data_byte13) & 0x01);
                                        if (tramission_type == 1)
                                        {
                                            trans_mode = SERIAL;
                                        }
                                        else if (tramission_type == 0)
                                        {
                                            trans_mode = PARALLEL;
                                        }

                                        /* Get Controls bits C12, C13 and C14 of byte 13(bit 4, 6, 8 resply).
                                        * At level 1 and 1.5 the national option sub-set in use on the page is
                                        * defined by the C12, C13 and C14 controls bits of page header
                                        */
                                        controlbits = ((data_byte13>>1) & 0x07);
                                        PES_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"FilterTtxtSubtitleData", "Start...: Mag: %d, Page: 0x%x, packet %d trans_type: %d",
                                                                                                    magazine_no,
                                                                                                    page_no,
                                                                                                    packet_no,
                                                                                                    tramission_type));
                                    }
                                    else        /* Incase of different page_no */
                                    {
                                        /* mag_no same & packet = 0, but different page_no
                                        * page ends incase of Parallel Transmission
                                        */
                                        if (page_start == TRUE)
                                        {
                                            page_start = FALSE;
                                            post_packet = TRUE;
                                            PES_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"FilterTtxtSubtitleData", "endp...: mag_no: %d Page_no: 0x%x packet_no: %d",
                                                                                                    magazine_no,
                                                                                                    page_no,
                                                                                                    packet_no));
                                        }
                                    }
                                }

                                /* cont.. incase of serial & parallel */
                                if ((packet_no >= 1) &&
                                    (packet_no <= TXT_PACKET_26) &&
                                    (data_unit_id == TTXT_SUB_EBU_TELETEXT_SUBTITLE_DATA) &&
                                    (current_page_no == ttxt_page_no) &&
                                    (page_start == TRUE))
                                {
                                    /* posting the data_field() (44 bytes are posted) to SDF buffer */
                                    post_packet = TRUE;
                                    PES_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"FilterTtxtSubtitleData", "Cont..: mag_no: %d curr_page_no: 0x%x pack_no: %d",
                                                                                                    magazine_no,
                                                                                                    current_page_no,
                                                                                                    packet_no));
                                }

                                /* To extract other packets of required mag and page cont... here */

                            }
                            else        /* Incase of different magazine_no */
                            {
                                if (page_start == TRUE)
                                {
                                    if (packet_no == 0)
                                    {
                                        /* Get page_no */
                                        page_no_units = Hamming8_4[*(data + 4)];
                                        page_no_tens = Hamming8_4[*(data + 5)];
                                        page_no = (page_no_units |(page_no_tens << 4));

                                        if (trans_mode == SERIAL)
                                        {
                                            page_start = FALSE;
                                            post_packet = TRUE;
                                            /* mag_no different, packet = 0 and different page_no
                                            * page ends incase of Serial Transmission
                                            */
                                            PES_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"FilterTtxtSubtitleData", "ends...: magazine_no: %d Page_no: 0x%x packet_no: %d",
                                                                                                    magazine_no,
                                                                                                    page_no,
                                                                                                    packet_no));
                                        }
                                    }
                                }
                            }
                        }

                        if (post_packet)
                        {
                            data_packet_ticks = OSTimeGet ();
                            /* posting the data_field() (44 bytes are posted) to SDF buffer */
                            status_sdf = PostDataToSubtitles (    pes_data_filter_id,
                                                                                    filter_qualifier,
                                                                                    data,
                                                                                    data_unit_length,
                                                                                    &transfer_segment_p);
                            if (status_sdf == OK)
                            {
                                if (*bytes_transferred == 0)
                                {
                                    *transfer_start_p = transfer_segment_p;    /* Incase of first packet */
                                }

                                *bytes_transferred += data_unit_length;
                            }
                            else
                            {
                                status = TTXT_SUB_DATA_ERROR;
                                break;
                            }
                            post_packet = FALSE;
                            PES_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"FilterTtxtSubtitleData", "packet post: bytes_trans: %d status_sdf: %d",
                                                                                    *bytes_transferred,
                                                                                    status_sdf));
                        }

                        data += data_unit_length;

                        if (remaining_length >= data_unit_length)
                        {
                            remaining_length -= data_unit_length;
                        }
                        else
                        {
                            remaining_length = 0;
                        }
                    }

                    if (page_start == TRUE)
                    {
                        cur_ticks = OSTimeGet ();

                        if (cur_ticks < data_packet_ticks)
                        {
                            diff_ticks = (0xFFFFFFFF - data_packet_ticks) + cur_ticks;
                        }
                        else
                        {
                            diff_ticks = cur_ticks - data_packet_ticks;
                        }

                        /* ULive00470681: As per the standard the next page end should be transmitted within
                         * 100ms. Send page end if we still haven't received page end. Taking into consideration
                         * of delay in posting packets by driver, the check is done for 150 ms ie 15 ticks      */
                        if (diff_ticks > 15)
                        {
                            page_start = FALSE;
                            data_packet_ticks = 0;

                            /* posting dummy_packet to SDF buffer */
                            status_sdf = PostDataToSubtitles (  pes_data_filter_id,
                                                                                    filter_qualifier,
                                                                                    dummy_packet,
                                                                                    TTXT_SUB_DATA_UNIT_LENGTH,
                                                                                    &transfer_segment_p);
                            if (status_sdf == OK)
                            {
                                if (*bytes_transferred == 0)
                                {
                                    *transfer_start_p = transfer_segment_p;    /* Incase of first packet */
                                }

                                *bytes_transferred += TTXT_SUB_DATA_UNIT_LENGTH;
                            }
                        }

                    }

                    if (status_sdf == OK)
                    {
                        status = OK;
                    }
                }
                else
                {
                    data += PES_packet_length;
                    status = OK;
                }
            }
            else
            {
                TTXT_SUB_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE,"FilterTtxtSubtitleData", "PES: type_10: 0x%x PES_scrambling_control: 0x%x data_alignment_indicator: 0x%x",
                                                                type_10,
                                                                PES_scrambling_control,
                                                                data_alignment_indicator));
                status = PES_HEADER_ERROR;
            }
        }
        else if (    (packet_start_code_prefix == PES_PACKET_START_CODE_PREFIX) &&
                    (stream_id == PES_PADDING_STREAM_ID) )
        {
            /* handle padding stream packet */
            PES_DBG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,"FilterTtxtSubtitleData", "Finds padding packet"));
            /* Move buffer pointer to end of padding bytes */
            data += PES_packet_length;
            status = OK;
        }
        else
        {
            PES_DBG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,"FilterTtxtSubtitleData", "PES SC 0x%06x, STR ID 0x%x", packet_start_code_prefix, stream_id));
            data = start_data + data_len;
            status = OK;
        }
    }

    *pes_bytes_processed += data - start_data;

    return (status);
}

/*******************************************************************************
 *
 *  Function Name : ProcessSubtitlePacket
 *  Description   : Process a PES packet and notifies the arrival to the the
 *                  SDF task. If some error is detected when processing the
 *                  PES packet, a corruption event is sent to the SDF task.
 *                  To do the processing easier for now, if the PES packet
 *                  is not in a contiguous area in the circular buffer,
 *                  we move the data into a linear buffer.
 *
 *                  CQ46425 - On DBS Harmonic system, it is common for several
 *                  padding packets to be sent up with a subtitle packet. We must
 *                  therefore continue parsing the data until all packets have
 *                  been processed. This should not affect other systems.
 *
 *  Parameters    : UBYTE pes_data_filter_id,
 *                  USHORT filter_qualifier,
 *                  UBYTE* data,
 *                  ULONG data_len
 *  Changes       : pes_processing_buffer, buffer_free_space
 *  Returns       : void
 *
 ******************************************************************************/
static void ProcessSubtitlePacket(UBYTE pes_data_filter_id, USHORT filter_qualifier,
                                  UBYTE* data, ULONG data_len)

{
    PES_PL_SUBTITLE_PES_PACKET_COMPLETE ppayload;
    PES_PL_SUBTITLE_PACKET_CORRUPT cpayload;
    BOOLEAN pts = FALSE;
    PTS seg_pts={{0}};
    ULONG bytes_transferred = 0;
    UBYTE *transfer_start_p=NULL;
    STATUS fss_stat = OK;
    ULONG temp_bytes_processed;
    ULONG total_bytes_processed = 0;
    ULONG remaining_data_len;
#ifdef CORE_PES_DBG
    USHORT i = 1;
#endif /* CORE_PES_DBG */

    /* Move to the linear buffer if it wrapped around to make processing easier */
    /* Must make sure that linear buffer is big enough for incoming data.       */
    /* Currently done by #defining PES_PROC_BUFFER_SIZE = PES_RX_BUFFER_SIZE    */
    if (data + data_len > pes_buffer + PES_RX_BUFFER_SIZE)
    {
        if (data_len < PES_PROC_BUFFER_SIZE)
        {
            ULONG remaining_lenth = pes_buffer + PES_RX_BUFFER_SIZE - data;

            memcpy(pes_processing_buffer, data, remaining_lenth);
            memcpy(pes_processing_buffer + remaining_lenth, pes_buffer, data_len - remaining_lenth);
            data = pes_processing_buffer;
        }
        else
        {
            fss_stat = SUB_LINEAR_BUFFER_FULL_ERROR;

            DVB_SUB_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE, "ProcessSubtitlePacket", "SUB_LINEAR_BUFFER_FULL_ERROR - Packet bigger than linear buffer"));
        }
    }

    remaining_data_len = data_len;
    while ((total_bytes_processed < data_len) && (fss_stat == OK))
    {
        temp_bytes_processed = 0;
        /*ULive02316417: Resetting bytes_transferred at the beginning of the loop. Otherwise in the second iteration of this loop
                         if there are no valid subtitle segments, the same PTS value would be posted twice*/
        bytes_transferred = 0;

        PES_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "ProcessSubtitlePacket", "Starting pass #%d, remaining_data_len = %d", i, remaining_data_len));

        fss_stat = FilterSubtitleSegments(pes_data_filter_id, filter_qualifier,
                    data, remaining_data_len, &pts, &seg_pts, &transfer_start_p,
                    &bytes_transferred, &temp_bytes_processed);

        if (fss_stat == OK)
        {
            if (bytes_transferred > 0)
            {
                if (pts == TRUE)
                {
                    ppayload.pts_present = TRUE;
                    ppayload.packet_PTS.pts_value[0] = seg_pts.pts_value[0];
                    ppayload.packet_PTS.pts_value[1] = seg_pts.pts_value[1];
                    ppayload.packet_PTS.pts_value[2] = seg_pts.pts_value[2];
                    ppayload.packet_PTS.pts_value[3] = seg_pts.pts_value[3];
                    ppayload.packet_PTS.pts_value[4] = seg_pts.pts_value[4];
                }
                else
                {
                    ppayload.pts_present = FALSE;
                }
                ppayload.pes_data_filter_id = pes_data_filter_id;
                ppayload.filter_qualifier = filter_qualifier;
                ppayload.transfer_start_p = transfer_start_p;
                ppayload.number_bytes_transferred = bytes_transferred;

                /* send eqivalent of HDI_EV_PES_PACKET_COMPLETE_XT to SDF task  */
                OSQEasyPost(&ppayload, sizeof(PES_PL_SUBTITLE_PES_PACKET_COMPLETE),
                    SDF_EV_QUEUE, PES_TASK, SDF_TASK, PES_EV_SUBTITLE_PES_PACKET_COMPLETE);
            }
            data += temp_bytes_processed;
            remaining_data_len -= temp_bytes_processed;
            total_bytes_processed += temp_bytes_processed;
#ifdef CORE_PES_DBG
            i++;
#endif /* CORE_PES_DBG */
        }
    }

    if (fss_stat != OK)  /* We found some unexpected error, notify SDF task */
    {
        cpayload.pes_data_filter_id = pes_data_filter_id;
        cpayload.filter_qualifier = filter_qualifier;

        DVB_SUB_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE, "ProcessSubtitlePacket", "error- fss_stat %d", fss_stat));

        /* send eqivalent of HDI_EV_PES_PACKET_CORRUPT_XT to SDF task  */
        OSQEasyPost(&cpayload, sizeof(PES_PL_SUBTITLE_PACKET_CORRUPT),
                SDF_EV_QUEUE, PES_TASK, SDF_TASK, PES_EV_SUBTITLE_PACKET_CORRUPT);
    }

    /* buffer_free_space may have been reset before event was handled so make sure */
    /* that size cannot be increased beyond PES_RX_BUFFER_SIZE                     */
    if (buffer_free_space + data_len > PES_RX_BUFFER_SIZE)
    {
        buffer_free_space = PES_RX_BUFFER_SIZE;
    }
    else
    {
        buffer_free_space += data_len;
    }
}

/*******************************************************************************
 *
 *  Function Name : NotifyNewPts
 *  Description   : Function to post event to subtitle task to check pts timer expiry
 *
 *  Parameters    : UBYTE
 *  Changes       : .
 *  Returns       : Returns reversed UBYTE
 *
 ******************************************************************************/
static void NotifyNewPts(UBYTE *pts_ptr)
{
    SUB_PL_CHECK_PTS_EXPIRATION check_pts_expiration_payload;

    memcpy(check_pts_expiration_payload.pts_value, pts_ptr, sizeof(check_pts_expiration_payload.pts_value));

    OSQEasyPost(&check_pts_expiration_payload, sizeof(SUB_PL_CHECK_PTS_EXPIRATION),
                    SUB_EV_QUEUE, PES_TASK, SUB_TASK, SUB_EV_CHECK_PTS_EXPIRATION);
}

/*******************************************************************************
 *
 *  Function Name : FilterSubtitleSegments
 *  Description   : Check if the subtitles PES packet complies with ETS300743,
 *                  retrieve PTS if it's available, pass segments matching
 *                  composition_pg_id and ancillary_pg_id onto the SDF task,
 *                  and returns the start pointer and the number of bytes
 *                  that have been passed onto the SDF task.
 *
 *                  CQ46425 - Must now handle the presence of padding packets
 *                  with stream_id = 0xbe. Also, need to return the number of
 *                  bytes parsed during this call so that ProcessSubtitlePacket
 *                  can tell if entire data_len has been processed.
 *
 *  Parameters    : UBYTE pes_data_filter_id,
 *                  USHORT filter_qualifier,
 *                  UBYTE *data,
 *                  ULONG data_len,
 *                  BOOLEAN *pts. OUT. telling if PTS has been copied into seg_pts.
 *                  PTS *seg_pts. OUT. pointer to PTS structure.
 *                  UBYTE **transfer_start_p. OUT. Start pointer in SDF buffer.
 *                  ULONG *bytes_transferred. OUT. Bytes transferred to SDF task.
 *                  ULONG *pes_bytes_processed. OUT. Bytes processed during this pass.
 *  Changes       : None.
 *  Returns       : OK, NOT_OK, PES_HEADER_ERROR, SUB_HEADER_ERROR, SUB_DATA_ERROR
 *
 ******************************************************************************/
static STATUS FilterSubtitleSegments(UBYTE pes_data_filter_id, USHORT filter_qualifier,
                                     UBYTE *data, ULONG data_len,
                                     BOOLEAN *pts, PTS *seg_pts,
                                     UBYTE **transfer_start_p, ULONG *bytes_transferred,
                                     ULONG *pes_bytes_processed)
{
    STATUS status = NOT_OK;
    STATUS status_sdf = OK;
    USHORT bits_processed = 0;
    UBYTE *transfer_segment_p=NULL;
    USHORT remaining_length;
#ifdef CORE_PES_DBG
    USHORT i = 0;
#endif /* CORE_PES_DBG */
    UBYTE *start_data;

    /* PES header */
    ULONG packet_start_code_prefix;
    UBYTE stream_id;
    USHORT PES_packet_length;
    UBYTE type_10;
    UBYTE PES_scrambling_control;
    UBYTE data_alignment_indicator;
    UBYTE PTS_DTS_Flags;
    UBYTE PES_header_data_length;

    /* PES_data_field */
    UBYTE data_identifier;
    UBYTE subtitle_stream_id;
    UBYTE nextbits;

    /* Subtitling_segment */
    UBYTE segment_type;
    USHORT page_id;
    USHORT segment_length;
    ULONG free_space = 0;

    start_data = data;  /* Capture the data address before processing starts */

    if(data_len > (LENGTH_TO_PTS_DTS + LENGTH_TO_PTS_DTS_FLAG))
    {
        /* process PES header */
        packet_start_code_prefix = RetrieveThreeBytes(&data);
        stream_id = *data++;
        PES_packet_length = RetrieveShort(&data);
        free_space = SdfGetFreeSpace();

        PES_DBG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, "FilterSubtitleSegments", "pkt_start_code_prefx: 0x%x, strm_id: 0x%x",
                        packet_start_code_prefix, stream_id));

        /* Handle subtitle packets here - padding packets below */
        /* If there is not enough space in the SDF buffer, then the old data is entirely discarded replacing the new one,
                    (happens in case of DBS PDL VOD asset), thus causing large chunks of subtitle missing.
                    Now, if the buffer does not have enough space, the
                    new data is discarded instead; to have small data loss rather than the large missing chunks. */
        if((packet_start_code_prefix == PES_PACKET_START_CODE_PREFIX) &&
            (stream_id == PES_SUB_STREAM_ID) &&
            (free_space > PES_packet_length))
        {
            type_10 = RetrieveByteBitsFromSection(data, &bits_processed, 2);
            PES_scrambling_control = RetrieveByteBitsFromSection(data, &bits_processed, 2);
            bits_processed += 1; /* jump PES_priority */
            data_alignment_indicator = RetrieveByteBitsFromSection(data, &bits_processed, 1);
            bits_processed += 2; /* jump copyright and original_or_copy */
            PTS_DTS_Flags = RetrieveByteBitsFromSection(data, &bits_processed, 2);
            data++;
            data++;
            PES_header_data_length = *data++;

            PES_DBG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, "FilterSubtitleSegments", "type_10: %d, PES_scr_ctrl: %d, data_alig_indi: %d",
                        type_10, PES_scrambling_control, data_alignment_indicator));

            /* Check rest of header info */
            if((type_10 == 2) &&
                (PES_scrambling_control == PES_NOT_SCRAMBLED) &&
                (data_alignment_indicator == PES_SEGMENTS_ALIGNED))
            {
                /* Get PTS and jump the PES header to carry on with PES_packet_data_bytes */
                *pts = FALSE;
                if((PES_header_data_length  > 0 ) && (data_len > PES_header_data_length))
                {
                    if((PTS_DTS_Flags == 2) || (PTS_DTS_Flags == 3))
                    {
                        RetrievePTS(data, seg_pts->pts_value);
                        *pts = TRUE;
                        NotifyNewPts(seg_pts->pts_value);
                    }

                    data += PES_header_data_length;
                }

                data_identifier = *data++;
                subtitle_stream_id = *data++;

                PES_DBG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, "FilterSubtitleSegments", "data_identifier: 0x%x, sub_strm_id: 0x%x",
                            data_identifier, subtitle_stream_id));

                if((data_identifier == SUB_DATA_IDENTIFIER) && (subtitle_stream_id == SUBTITLE_STREAM_ID))
                {
                    nextbits = *data++;

                    remaining_length = PES_packet_length - PES_header_data_length -
                        PES_FLAGS_SIZE - PES_DATA_FIELD_HEADER_SIZE;

                    while ((nextbits == SEGMENT_SYNC_BYTE) && (remaining_length > 0))
                    {
                        /* process segment header */
                        segment_type = *data++;
                        page_id = RetrieveShort(&data);
                        segment_length = RetrieveShort(&data);

                        PES_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "FilterSubtitleSegments", "segment_type: 0x%x, page_id: %d",
                                    segment_type, page_id));

                        /* pass segment onto the SDF task if it matches segment_type and page_id */
                        if(WantSegment(segment_type, page_id) != FALSE)
                        {
                            status_sdf |= PostDataToSubtitles(pes_data_filter_id, filter_qualifier,
                                data - SEGMENT_HEADER_SIZE, segment_length + SEGMENT_HEADER_SIZE,
                                &transfer_segment_p);

                            if(*bytes_transferred == 0) /* first segment */
                            {
                                *transfer_start_p = transfer_segment_p;
                            }

                            *bytes_transferred += (segment_length + SEGMENT_HEADER_SIZE);
                        }
#ifdef CORE_PES_DBG
                        i++;
#endif /* CORE_PES_DBG */
                        PES_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "FilterSubtitleSegments", "Seg posting loop #%d, seg_type: %d, page_id: %d, seg_len: %d, bytes_transferred: %d",
                                    i, segment_type, page_id, segment_length, *bytes_transferred));

                        data += segment_length;
                        nextbits = *data++;

                        remaining_length -= (segment_length + SEGMENT_HEADER_SIZE);
                    }

                    if ((nextbits == SUB_END_OF_PES_DATA) && (status_sdf == OK))
                    {
                        status = OK;
                    }
                    else
                    {
                        DVB_SUB_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE, "FilterSubtitleSegments", "error- SUB_DATA_ERROR"));
                        status = SUB_DATA_ERROR;
                    }
                }
                else
                {

                    DVB_SUB_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE, "FilterSubtitleSegments", "error- SUB_HEADER_ERROR"));

                    status = SUB_HEADER_ERROR;
                }
            }
            else
            {
                DVB_SUB_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE, "FilterSubtitleSegments", "error- PES_HEADER_ERROR"));

                status = PES_HEADER_ERROR;
            }
        }
        else if( ( (packet_start_code_prefix == PES_PACKET_START_CODE_PREFIX) &&
                   (stream_id == PES_PADDING_STREAM_ID) ) ||
                 (free_space < PES_packet_length) )
        {

            PES_DBG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, "FilterSubtitleSegments", "padding stream packet handled..."));

            /* handle padding stream packet */
            data += PES_packet_length; /* Move buffer pointer to end of padding bytes */
            status = OK;
        }
    }

    *pes_bytes_processed += data - start_data;

    PES_DBG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, "FilterSubtitleSegments", "start_data: 0x%x, data end: 0x%x, pes_bytes_processed: %d, status: %d",
                start_data, data, *pes_bytes_processed, status));

    return status;
}


/*******************************************************************************
 *
 *  Function Name : PostDataToSubtitles
 *  Description   : Request a pointer to the SDF task and copy the data
 *                  inside the SDF circular buffer.
 *
 *  Parameters    : UBYTE pes_data_filter_id,
 *                  USHORT filter_qualifier,
 *                  UBYTE *data,
 *                  USHORT data_len,
 *                  UBYTE **transfer_segment_p. OUT. Pointer to the address in
 *                    the SDF circular buffer where the information has been
 *                    copied.
 *  Changes       : None
 *  Returns       : status returned by the SDF functions.
 *
 ******************************************************************************/
static STATUS PostDataToSubtitles(UBYTE pes_data_filter_id, USHORT filter_qualifier,
                                  UBYTE *data, USHORT data_len, UBYTE **transfer_segment_p)
{
    HDI_STATUS status;
    PACKET_TRANSFER_PARAMS sdf_buffer;

    if(data_len > 0)
    {
        status = SdfRequestSubtitleTransfer (pes_data_filter_id, filter_qualifier,
                    data_len, &sdf_buffer);
        if (status == OK)
        {
            *transfer_segment_p = sdf_buffer.write_p;

            /* at this point processed PES gets transferred to SDF buffer */
            memcpy (sdf_buffer.write_p, data, sdf_buffer.main_transfer_size);
            if (sdf_buffer.additional_transfer_size != 0)
            {
                data += sdf_buffer.main_transfer_size;
                memcpy (sdf_buffer.buffer_start_p, data, sdf_buffer.additional_transfer_size);
            }

            status = SdfSubtitleTransferred (pes_data_filter_id, filter_qualifier);
        }

    }
    else
    {
        status = OK;
    }

    return status;
}


/*******************************************************************************
 *
 *  Function Name : WantSegment
 *  Description   : Filtering based on segment_type and page_id.
 *
 *  Parameters    : UBYTE segment_type,
 *                  USHORT page_id
 *  Changes       : None.
 *  Returns       : TRUE, FALSE
 *
 ******************************************************************************/
static BOOLEAN WantSegment(UBYTE segment_type, USHORT page_id)
{
    BOOLEAN status = FALSE;

    switch(segment_type)
    {
#ifdef ENABLE_HD_SUBTITLE
        case DISPLAY_SEGMENT_TYPE:
#endif /* ENABLE_HD_SUBTITLE */
        case PAGE_SEGMENT_TYPE:
        case REGION_SEGMENT_TYPE:
        case CLUT_SEGMENT_TYPE:
        case OBJECT_SEGMENT_TYPE:
            if ((page_id == subtitles_composition_pg_id) ||
                (page_id == subtitles_ancillary_pg_id))
            {
                status = TRUE;
            }
        break;
        default:
        break;
    }
    return(status);
}

#ifdef ENABLE_TTML_SUBTITLES
/******************************************************************************
 *
 *  Function Name:    ProcessTtmlSubtitlePacket ()
 *  Description:    If the PES packet is not in a contiguous area in the circular buffer,
 *                we move the data into a linear buffer. Sends the PES data to the Teletext decoder.
 *
 *  Parameters:    UBYTE*  data - The start pointer of the PES data from demux.
 *                      ULONG data_len - The length of the PES data.
 *  Returns:        None
 *
******************************************************************************/
static void ProcessTtmlSubtitlePacket(UBYTE*  data,ULONG data_len)
{
    /* Move to the linear buffer if it wrapped around to make processing easier */
    /* Must make sure that linear buffer is big enough for incoming data. */
    /* Currently done by #defining PES_PROC_BUFFER_SIZE = PES_RX_BUFFER_SIZE */
    if (data + data_len > pes_buffer + PES_RX_BUFFER_SIZE)
    {
        if (data_len < PES_PROC_BUFFER_SIZE)
        {
            ULONG remaining_lenth = pes_buffer + PES_RX_BUFFER_SIZE - data;

            memcpy (pes_processing_buffer, data, remaining_lenth);
            memcpy (pes_processing_buffer + remaining_lenth,
                            pes_buffer,
                            data_len - remaining_lenth);
            data = pes_processing_buffer;
        }
        else
        {
            TTML_SUB_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE,"ProcessTtmlSubtitlePacket", "Packet bigger than linear buffer"));
            return;
        }
    }

    TtmlCallbackFromPESTask(data,data_len);

    /* buffer_free_space may have been reset before event was handled so make sure */
    /* that size cannot be increased beyond PES_RX_BUFFER_SIZE */
    if (buffer_free_space + data_len > PES_RX_BUFFER_SIZE)
    {
        buffer_free_space = PES_RX_BUFFER_SIZE;
    }
    else
    {
        buffer_free_space += (USHORT)data_len;
    }
}
#endif /* ENABLE_TTML_SUBTITLES */

#ifdef ENABLE_STB_TTXT_SUPPORT
/*******************************************************************************
 *
 *  Function Name:    PesConfigureTtxtMagazineFilter ()
 *  Description:    Store locally the filter parameters and call the HDI4
 *                          function pasing the demux_no. Called from the SDF task.
 *
 *  Parameters:    UBYTE  pes_data_filter_id,
 *                          USHORT filter_qualifier,
 *                          USHORT pid,
 *  Returns:        status returned by HDIConfigurePesFilterXt
 *
 ******************************************************************************/
STATUS PesConfigureTtxtMagazineFilter (UBYTE  pes_data_filter_id,
                                                                            USHORT filter_qualifier,
                                                                            USHORT pid)
{
    STATUS status = NOT_OK;

    ttxt_magazine_filter_qualifier = filter_qualifier;

    if (demux_no != INVALID_DEMUX)
    {
        PES_DBG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,"PesConfigureTtxtMagazineFilter", "pdf_id %d fq %d pid %d",
                                            pes_data_filter_id,
                                            filter_qualifier,
                                            pid));
        pes_filter_state = PES_FILTER_CONFIGURED;
        status = HDIConfigurePesFilterXt (    demux_no,
                                                            pes_data_filter_id,
                                                            filter_qualifier,
                                                            pid);
        PES_DBG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,"PesConfigureTtxtMagazineFilter", "TXT: HDIConfigurePesFilterXt pdf_id %d fq %d pid %d Status=%d",
            pes_data_filter_id, filter_qualifier, pid, status));
    }

    return (status);
}

/******************************************************************************
 *
 *  Function Name:    ProcessTeletextMagazinePacket ()
 *  Description:    If the PES packet is not in a contiguous area in the circular buffer,
 *                we move the data into a linear buffer. Sends the PES data to the Teletext decoder.
 *
 *  Parameters:    UBYTE*  data - The start pointer of the PES data from demux.
 *                      ULONG data_len - The length of the PES data.
 *  Returns:        None
 *
******************************************************************************/
static void ProcessTeletextMagazinePacket(UBYTE*  data,ULONG data_len)
{
    /* Move to the linear buffer if it wrapped around to make processing easier */
    /* Must make sure that linear buffer is big enough for incoming data. */
    /* Currently done by #defining PES_PROC_BUFFER_SIZE = PES_RX_BUFFER_SIZE */
    if (data + data_len > pes_buffer + PES_RX_BUFFER_SIZE)
    {
        if (data_len < PES_PROC_BUFFER_SIZE)
        {
            ULONG remaining_lenth = pes_buffer + PES_RX_BUFFER_SIZE - data;

            memcpy (pes_processing_buffer, data, remaining_lenth);
            memcpy (pes_processing_buffer + remaining_lenth,
                            pes_buffer,
                            data_len - remaining_lenth);
            data = pes_processing_buffer;
        }
        else
        {
            TTXT_SUB_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE,"ProcessTeletextMagazinePacket", "Packet bigger than linear buffer"));
            return;
        }
    }
    CallbackFromPESTask(data,data_len);

    /* buffer_free_space may have been reset before event was handled so make sure */
    /* that size cannot be increased beyond PES_RX_BUFFER_SIZE */
    if (buffer_free_space + data_len > PES_RX_BUFFER_SIZE)
    {
        buffer_free_space = PES_RX_BUFFER_SIZE;
    }
    else
    {
        buffer_free_space += (USHORT)data_len;
    }
}
#endif  /*ENABLE_STB_TTXT_SUPPORT*/

#ifdef ENABLE_SCTE_SUBTITLES
/*******************************************************************************
 *
 *  Function Name : SCTE_BUFF_Reset_Init
 *  Description   : function to initialise all buffer related variables
 *
 *  Parameters    : None.
 *  Changes       : f_scte_buff_write_ptr
 *                  f_scte_buff_size_buffer_end
 *                  f_scte_buff_size_buffer_start
 *                  scte_free_node_list
 *  Returns       : None
 *
 ******************************************************************************/
void SCTE_BUFF_Reset_Init( void )
{
    f_scte_buff_write_ptr = pes_processing_buffer;
    f_scte_buff_read_ptr = pes_processing_buffer;

    SCTE_SUB_LEVEL1_DBG (( CORE_SEVERITY_NONE, INS_FILE_LINE, "SCTE_BUFF_Reset_Init",
                           "f_scte_buff_write_ptr:0x%x", pes_processing_buffer ));
}

/*******************************************************************************
 *
 *  Function Name : SCTE_BUFF_GetWritePointer
 *  Description   : This function has to return a pointer which can be used to
 *                  copy the incoming data.
 *
 *  Parameters    : required size of the buffer.
 *  Changes       : None
 *  Returns       : Pointer to the memory.
 *
 ******************************************************************************/
UBYTE* SCTE_BUFF_GetWritePointer( ULONG reqd_size )
{
    UBYTE* ret_ptr = NULL;
    UBYTE case_debug = 0;

    /* The whole concept of this function is to give a pointer to the caller such
     * he can have a continuous chunk of memory of the requested size. It can be
     * at the start or at the end of the buffer we have, it doesnt matter to the
     * caller. So, we shall have 4 cases correspondingly as listed below.
     *
     * Case 1: We have enough space to fit the entire message at the bottom
     *         of the buffer.
     * Case 2: Write pointer is near the end of buffer, so can't find the
     *         message, try at the top.
     * Case 3: We have some memory at the bottom & some at the top, so try
     *         & use both.
     * Case 4: No memory available at all.
     *
     * NOTE: Updating the end & start size is the responsibility of the caller
     *
     */

    if ( f_scte_buff_write_ptr >= f_scte_buff_read_ptr )
    {
        if ( ((ULONG)( &(pes_processing_buffer[PES_PROC_BUFFER_SIZE]) - \
               f_scte_buff_write_ptr )) >= reqd_size )
        {   /* We have enough memory at the end of the buffer */
            ret_ptr = f_scte_buff_write_ptr;
            case_debug = 1;
        }
        else if ( ((ULONG)( f_scte_buff_read_ptr - &(pes_processing_buffer[0]))) > reqd_size )
        {   /* We have memory at the start of the buffer */

            SCTE_SUB_LEVEL1_DBG(( CORE_SEVERITY_NONE, INS_FILE_LINE,
                                  "SCTE_BUFF_GetWritePointer", "Wrapping" ));

            /* Here is where wraparound has happened.
             * Store it so that when f_scte_buff_read_ptr reaches,
             * we can jump to start of buffer. */
            f_scte_buff_wrap_around_ptr = f_scte_buff_write_ptr;
            f_scte_buff_write_ptr = &pes_processing_buffer[0];
            ret_ptr = f_scte_buff_write_ptr;

            /* What if read pointer has already reached this position & waiting
             * for the next message? So better check once. */
            CHECK_AND_UPDATE_READ_PTR_FOR_WRAPPING("SCTE_BUFF_GetWritePointer");

            case_debug = 2;
        }
        else if ( ((ULONG)( ( f_scte_buff_read_ptr - &(pes_processing_buffer[0]) ) +
                    ( &(pes_processing_buffer[PES_PROC_BUFFER_SIZE]) - \
                      f_scte_buff_write_ptr ) ) ) > reqd_size )
        {   /* We have some memory at the start of the buffer & some in the end*/

            SCTE_SUB_LEVEL1_DBG(( CORE_SEVERITY_NONE, INS_FILE_LINE,
                                  "SCTE_BUFF_GetWritePointer",
                                  "SUSPICIOUS!!Input Rate is high."));
             case_debug = 3;
        }
        else
        {   /* No memory in the system */

            SCTE_SUB_LEVEL1_DBG(( CORE_SEVERITY_NONE, INS_FILE_LINE,
                                  "SCTE_BUFF_GetWritePointer",
                                  "FATAL!!Out of memory in Subtitle Buffer."));
            case_debug = 4;
        }
    }
    else if ( ((ULONG)( f_scte_buff_read_ptr - f_scte_buff_write_ptr )) > reqd_size )
    {
        ret_ptr = f_scte_buff_write_ptr;
        case_debug = 5;
    }

    SCTE_SUB_LEVEL1_DBG(( CORE_SEVERITY_NONE, INS_FILE_LINE, "SCTE_BUFF_GetWritePointer",
                          "Ptr:0x%x; size:%d; case:%d",
                          ret_ptr, reqd_size, case_debug ));

    case_debug = case_debug; /* For PC Lint warning purpose */

    return ( ret_ptr );
}

/*******************************************************************************
 *
 *  Function Name : SCTE_BUFF_UpdateWritePtr
 *  Description   : This function is called after SCTE_BUFF_GetWritePointer
 *                  is called, only if SCTE_BUFF_GetWritePointer returns a valid
 *                  pointer.
 *  Parameters    : allocated_size
 *  Changes       : f_scte_buff_write_ptr
 *  Returns       : None
 *
 ******************************************************************************/
void SCTE_BUFF_UpdateWritePtr( ULONG allocated_size )
{
    f_scte_buff_write_ptr += allocated_size;
}

/*******************************************************************************
 *
 *  Function Name : SCTE_BUFF_UpdateReadPtr
 *  Description   : Update the Read ptr after reading the message.
 *
 *  Parameters    : size
 *  Changes       : f_scte_buff_read_ptr
 *  Returns       : None
 *
 ******************************************************************************/
void SCTE_BUFF_UpdateReadPtr( ULONG size )
{
    f_scte_buff_read_ptr += size;

    CHECK_AND_UPDATE_READ_PTR_FOR_WRAPPING("SCTE_BUFF_UpdateReadPtr");

}

/*******************************************************************************
*
*  Function Name :  SCTE_MSG_GetReadPtr
*  Description   :  To Get the read ptr of the buffer
*  Parameters    :  None
*  Changes       :  None
*  Returns       :  UBYTE*
*
******************************************************************************/
UBYTE* SCTE_MSG_GetReadPtr( void )
{
    UBYTE* ret_ptr = NULL;

    ret_ptr = f_scte_buff_read_ptr;

    return ( ret_ptr );
}

/*******************************************************************************
*
*  Function Name :  SCTE_BUFF_IsDataAvailable
*  Description   :  To find whether there is any message in the buffer unread.
*  Parameters    :  None
*  Changes       :  None
*  Returns       :  TRUE  - If any unread message available in the buffer.
*                   FALSE - Otherwise
*
******************************************************************************/
BOOLEAN SCTE_BUFF_IsDataAvailable( void )
{
    BOOLEAN ret_value = FALSE;

    if ( f_scte_buff_read_ptr != f_scte_buff_write_ptr )
    {
        ret_value = TRUE;
    }

    return( ret_value );
}

/*******************************************************************************
*
*  Function Name :  SCTE_BUFF_PurgeAll
*  Description   :  This function shall be called to flush the entire data in
*                   the buffer & set the required msg as the next message.
*  Parameters    :  curr_msg_ptr
*                   curr_msg_size
*  Changes       :  f_scte_buff_read_ptr
*                   f_scte_buff_write_ptr
*  Returns       :  None
*
******************************************************************************/

void SCTE_BUFF_PurgeAll( UBYTE* curr_msg_ptr, ULONG curr_msg_size )
{
    f_scte_buff_read_ptr = curr_msg_ptr;
    f_scte_buff_write_ptr = curr_msg_ptr + curr_msg_size;

    /* Now that we have purged all the previously collected data, there is
     * no need for this variable. So, make it NULL blindly. */
    f_scte_buff_wrap_around_ptr = NULL;
}


/*******************************************************************************
*
*  Function Name :  dump_scte_size_pointer_stats
*  Description   :
*  Parameters    :
*  Changes       :
*  Returns       :
*
******************************************************************************/
void dump_scte_size_pointer_stats( int line_no, char* file_name )
{
#ifdef CORE_SCTE_SUB_LEVEL1_DBG
    printf("Called from:%s line:%d\n", file_name, line_no );

    printf("Write Ptr:0x%x\n", f_scte_buff_write_ptr );
    printf("Read Ptr:0x%x\n", f_scte_buff_read_ptr );
    printf("Wraparound Ptr:0x%x\n", f_scte_buff_wrap_around_ptr );
#endif
}
#endif

#endif /*ENABLE_SUBT_SUPPORT*/



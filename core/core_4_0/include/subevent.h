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
*  Task/Module Name    :  Subtitle event list
*  File Name           :  subevent.h
*  Author              :  Andy Hayes
*  Originated          :  07/03/96 13:21:02
*
*  Description         :
*                      :
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.7  $$Author:   dharmendrap  $$Date:   Jul 03 2007 15:49:44  $
*
******************************************************************************/


#ifndef SUBEVENT_INCLUDED
#define SUBEVENT_INCLUDED

/* Included here to be able to share subtitles with Core3.0 */
#include "type.h"
#include "hditype.h"
#include "xtvtypes.h"
#include "hdidemux.h"

/* Teletext Subtitle */
#define SDF_EV_TTXT_SERVICE_CHANGE                  (SUB_EV_OFFSET + 0x10)
#define SDF_EV_DISABLE_TTXT_SUBTITLES               (SUB_EV_OFFSET + 0x11)
#define SDF_EV_TTXT_DATA_TRANSFERRED_OUT            (SUB_EV_OFFSET + 0x12)
#define PES_EV_TTXT_SUBTITLE_PACKET_CORRUPT         (SUB_EV_OFFSET + 0x13)
#define PES_EV_TTXT_SUBTITLE_PES_PACKET_COMPLETE    (SUB_EV_OFFSET + 0x14)
#define SUB_EV_TTXT_SUBTITLE_PACKET_COMPLETE        (SUB_EV_OFFSET + 0x15)
#define SUB_EV_TTXT_PAGE_READY                      (SUB_EV_OFFSET + 0x16)
#define SUB_EV_TTXT_PTS_EXPIRED                     (SUB_EV_OFFSET + 0x17)
#define SUB_EV_TTXT_SERVICE_CHANGE                  (SUB_EV_OFFSET + 0x18)
#define SUB_EV_TTXT_PAGE_TIMED_OUT                  (SUB_EV_OFFSET + 0x19)

#ifdef ENABLE_STB_TTXT_SUPPORT
#define SDF_EV_TTXT_MAGAZINE_SERVICE_CHANGE         (SUB_EV_OFFSET + 0x20)
#define SDF_EV_DISABLE_TTXT_MAGAZINE                (SUB_EV_OFFSET + 0x21)
#endif /*ENABLE_STB_TTXT_SUPPORT*/

#define SUB_EV_OFFSET                               ((ULONG)0x60000000)

/* ***************************** */
/*  Subtitle data filter events  */
/* ***************************** */

#define SDF_EV_DISABLE_SUBTITLES                    (SUB_EV_OFFSET)

#define SDF_EV_SERVICE_CHANGE                       (SUB_EV_OFFSET + 0x01)

typedef struct
{
    USHORT pid;
    USHORT composition_pg_id;
    USHORT ancillary_pg_id;
    ISO639 lang;
}SDF_PL_SERVICE_CHANGE;


#define SDF_EV_DATA_TRANSFERRED_OUT                 (SUB_EV_OFFSET + 0x02)

/* ***************** */
/*  Subtitle events  */
/* ***************** */

#define SUB_EV_SERVICE_CHANGE                       (SUB_EV_OFFSET + 0x03)

#define SUB_EV_SEGMENT_READY                        (SUB_EV_OFFSET + 0x04)

#define PTS_SIZE (5)

typedef struct
{
    UBYTE segment_type;
    USHORT segment_length;
    /* CQ765257, Added to send current buffer level to subtitle task */
    ULONG read_index;
    UBYTE PTS_value[PTS_SIZE];
}SUB_PL_SEGMENT_READY;

#define SUB_EV_PTS_EXPIRED                          (SUB_EV_OFFSET + 0x05)

#define SUB_EV_PAGE_TIMED_OUT                       (SUB_EV_OFFSET + 0x06)

/* Below added to prevent compilation error - probably should be defined elsewhere */

#define EV_SUBTITLES_ABORTED                        (SUB_EV_OFFSET + 0x07)

#define SUB_EV_SYNC_RETURN                          (SUB_EV_OFFSET + 0x08)

#define SUB_EV_SUBTITLE_PACKET_COMPLETE             (SUB_EV_OFFSET + 0x09)


/* Events to emulate HDI3 interface */

#define PES_EV_SUBTITLE_PES_PACKET_COMPLETE         (SUB_EV_OFFSET + 0x0B)
typedef struct
{
    UBYTE   pes_data_filter_id;
    USHORT  filter_qualifier;
    UBYTE*  transfer_start_p;
    ULONG   number_bytes_transferred;
    BOOLEAN pts_present;
    PTS     packet_PTS;
} PES_PL_SUBTITLE_PES_PACKET_COMPLETE;

#define PES_EV_SUBTITLE_PACKET_CORRUPT              (SUB_EV_OFFSET + 0x0C)
typedef struct
{
    UBYTE   pes_data_filter_id;
    USHORT  filter_qualifier;
} PES_PL_SUBTITLE_PACKET_CORRUPT;

#define PES_EV_LOW_SPEED_DATA_PACKET_COMPLETE       (SUB_EV_OFFSET + 0x0D)
typedef struct
{
    UBYTE   pes_data_filter_id;
    USHORT  filter_qualifier;
} PES_PL_LOW_SPEED_DATA_PACKET_COMPLETE;

#define PES_EV_LOW_SPEED_DATA_PACKET_CORRUPT        (SUB_EV_OFFSET + 0x0E)
typedef struct
{
    UBYTE   pes_data_filter_id;
    USHORT  filter_qualifier;
} PES_PL_LOW_SPEED_DATA_PACKET_CORRUPT;

#define SUB_EV_REM_GO_AND_SET_CALLBACK               (SUB_EV_OFFSET + 0x0F)
typedef struct
{
    BOOLEAN   remove_graphic_object;
    BOOLEAN   set_subtitle_callback;
} SUB_PL_REM_GO_AND_SET_CALLBACK;


/* Teletext Subtitle */
typedef struct
{
    USHORT pid;
    USHORT magazine_no;
    USHORT page_no;
    ISO639 lang;
}SDF_PL_TTXT_SERVICE_CHANGE;

typedef struct _SDF_PL_TTML_SERVICE_CHANGE_
{
    XCONNECTION xconnection;
    ULONG pid;
    ISO639 lang;
} SDF_PL_TTML_SERVICE_CHANGE;

#ifdef ENABLE_STB_TTXT_SUPPORT
/* Teletext Magazine */
typedef struct
{
    USHORT pid;
    TAG osd_tag;
}SDF_PL_TTXT_MAGAZINE_SERVICE_CHANGE;
#endif /*ENABLE_STB_TTXT_SUPPORT*/

typedef struct
{
    USHORT  packet_count ;
    UBYTE PTS_value[PTS_SIZE];
}SUB_PL_TTXT_PAGE_READY;


#define SDF_EV_STOP_SUBTITLES                        (SUB_EV_OFFSET + 0x22)
#define SDF_EV_START_SUBTITLES                       (SUB_EV_OFFSET + 0x23)
#define SUB_EV_STOP_SUBTITLES                        (SUB_EV_OFFSET + 0x24)
#define SUB_EV_START_SUBTITLES                       (SUB_EV_OFFSET + 0x25)

typedef struct _SDF_PL_SCTE_SERVICE_CHANGE_
{
    USHORT pid;
    XCONNECTION xconnection;
    ULONG reserved;
    BOOLEAN     enable;     /* TRUE - TO enable; FALSE - To disable */
} SUB_PL_SCTE_SERVICE_CHANGE;
#define SUB_EV_SCTE_SERVICE_CHANGE                  ( SUB_EV_OFFSET + 0x26 ) 

typedef struct _SUB_PL_SCTE_PAGE_COMPLETE_
{
    ULONG reserved;
} SUB_PL_SCTE_PAGE_COMPLETE;
#define SUB_EV_SCTE_PAGE_COMPLETE                   ( SUB_EV_OFFSET + 0x27 )

#define SUB_EV_SCTE_SECTION_ACQUIRED                ( SUB_EV_OFFSET + 0x28 )

#define SUB_EV_SCTE_PTS_EXPIRED                     ( SUB_EV_OFFSET + 0x29 )

#define SUB_EV_SCTE_DISPLAY_DURATION_EXPIRED        ( SUB_EV_OFFSET + 0x2A )

typedef struct _SCTE_PL_DUMMY_DATA_
{
    ULONG reserved;
} SCTE_PL_DUMMY_DATA;


#define SUB_EV_CHECK_PTS_EXPIRATION                  (SUB_EV_OFFSET + 0x2B)

#define SDF_EV_TTML_SERVICE_CHANGE                   (SUB_EV_OFFSET + 0x2C)
#define SDF_EV_TTML_DISABLE_SUBTITLES                (SUB_EV_OFFSET + 0x2D)
#define SDF_EV_START_TTML_SUBTITLES                  (SUB_EV_OFFSET + 0x2E)
#define SDF_EV_STOP_TTML_SUBTITLES                   (SUB_EV_OFFSET + 0x2F)
#define SDF_EV_CLEAR_TTML_DEVICE                     (SUB_EV_OFFSET + 0x30)
#define SDF_EV_SET_TTML_SUBTITLE_PID                 (SUB_EV_OFFSET + 0x31)
#define SDF_EV_UNDERFLOW_TTML_SUBTITLES              (SUB_EV_OFFSET + 0x32)
#define SDF_EV_UNDERFLOW_RECOVERED_TTML_SUBTITLES    (SUB_EV_OFFSET + 0x33)

typedef struct _SUB_PL_CHECK_PTS_EXPIRATION_
{
    UBYTE   pts_value[5];
} SUB_PL_CHECK_PTS_EXPIRATION;

/*Funtion Prototypes*/
void SuspendSubtitles(void);
void ResumeSubtitles(void);
void StartSubtitles(void);/* CQ960162 */
void StopSubtitles(void);/* CQ960162 */
void NotifyPlaybackBufferedStatus(BOOLEAN buffered_status);

#endif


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
*  File Name           :  sdfbuff.h
*  Author              :  Andy Hayes
*  Originated          :  17/02/96 19:49:46
*
*  Description         :  Definitions for the Subtitle Data Filter Buffer object,
*                      :  which forms the interface between the DCHIP and the subtitle module.
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.5  $$Author:   muralidharas  $$Date:   Mar 03 2005 18:33:16  $
*
******************************************************************************/

#ifndef SUB_DFILT_BUF_INCLUDED
#define SUB_DFILT_BUF_INCLUDED
#ifdef USE_OSAL_INTERFACE_API
#include "osal.h"
#endif

/* The s/w behaviour was validated untill 127K only. So restricted the
 * size to 128K. >128K also should work fine. but no guarantee.
 */
#ifdef SUBTITLE_BUFFER_SIZE/* The SDF buffer size can be defined by the client,
if they have burst of data pumping in and so need larger buffer size */

#if SUBTITLE_BUFFER_SIZE >= 0x20000
#error "SUBTITLE_BUFFER_SIZE cannot be greater than or equal to 0x20000"
#endif /* SUBTITLE_BUFFER_SIZE >= 0xFFFF */

#define SDF_BUFFER_SIZE (SUBTITLE_BUFFER_SIZE)
#else /* ! SUBTITLE_BUFFER_SIZE */

#define SDF_BUFFER_SIZE (48*1024)  /* Was 24 kbytes -
Playback from disk is overrunning the buffer so doubling it.
If there is any memory issue I think we can steal 24K from "linear" buffer
pes_processing_buffer[PES_PROC_BUFFER_SIZE] in stpes.c */

#endif /* SUBTITLE_BUFFER_SIZE */

/* Definitions of object types - SHOULD BE IN SUBTITLE HEADER **************** */



#define DATAFIELD_SYNC_BYTE             (0x0f)

/* Teletext Subtitle */
#define TTXT_SUB_DATA_UNIT_LENGTH       (0x2C)    /* Fixed incase of EBU Teletext data */
#define TTXT_SUB_MAGAZINE_MASK          (0x07)
#define TTXT_PACKET_LENGTH              (44)

/* Last displayable packet number */
#define TXT_SUB_DISPLAY_PKTS            (24)

/*
 * Percentage of OSD height to be used for display
 * Last few lines are ignored for display
*/
#define TXT_SUB_PERCENTAGE_HEIGHT_USED    (0.99) /* 99% for total height */
#define TXT_SUB_GET_HEIGHT(screen_height) (USHORT)(screen_height * TXT_SUB_PERCENTAGE_HEIGHT_USED) /* This will be 570 for SD Resolution */

/* Percentage of OSD height to be display the last packet of subtitle */
#define TXT_SUB_PERCENTAGE_LAST_PKT_START         (0.941) /* 94.1% for total height */
#define TXT_SUB_GET_LAST_PKT_START(screen_height) (USHORT)(screen_height * TXT_SUB_PERCENTAGE_LAST_PKT_START) /* This will be 542 for SD Resolution */

/* Telext subtile offset */
#define TXT_SUB_PERCENTAGE_DISPLAY_OFFSET         (0.035)
#define TXT_SUB_GET_DISPLAY_OFFSET(screen_height) (USHORT)(screen_height * TXT_SUB_PERCENTAGE_DISPLAY_OFFSET)  /* This will be 20 for SD Resolution */

#define TXT_SUB_PAL_LAST_DISPLAY_LINE   (570)
#define TXT_SUB_LAST_PKT_START          (542)
#define TXT_SUB_OFFSET                  (20)

typedef struct
{
    UBYTE segment_type;
    USHORT page_id;
    USHORT segment_length;
}SUBTITLE_SEGMENT_INFO;

#ifdef USE_OSAL_INTERFACE_API
typedef struct _sdf_buff_mutex
{
    UBYTE locked;
    UBYTE task_id;
    OSAL_MUTEX mutex;
}SDF_BUFF_MUTEX;
#else
typedef struct _sdf_buff_mutex
{
    UBYTE locked;
    UBYTE task_id;
    OS_EVENT *mutex;
}SDF_BUFF_MUTEX;
#endif

typedef struct subtitle_data_filter_buffer
{
    struct sub_filter_buffer_class *class;
   /*
    * CQ765257, changed from USHORT to ULONG to increase SDF buffer size > 64K,
    * to avoid subtitle loss during VOD playback, where the data is pumped at
    * high rate.
    */
    ULONG buffer_size;
    ULONG space;
    ULONG read_index;
    ULONG write_index;
    ULONG next_packet_start_index;
    ULONG bytes_pending;
    UBYTE *data;
    BOOLEAN overflow;
    BOOLEAN data_transfer_complete_pending;
}SUB_FILTER_BUFFER;

typedef struct sub_filter_buffer_class
{
    void (*ResetBuffer) (DATA_FILTER_BUFFER *self);
    STATUS (*PacketStatus) (DATA_FILTER_BUFFER *self);
    USHORT (*PacketLength) (DATA_FILTER_BUFFER *self);
    STATUS (*SkipPacketHeader) (DATA_FILTER_BUFFER *self);
    void (*SkipPacketPayload) (DATA_FILTER_BUFFER *self);
    UBYTE (*ReadByte) (DATA_FILTER_BUFFER *self);
    USHORT (*RequestTransferOut) (DATA_FILTER_BUFFER *self, PACKET_TRANSFER_PARAMS *packet_blocks);
    HDI_STATUS (*RequestTransferIn)  (DATA_FILTER_BUFFER *self, USHORT length, PACKET_TRANSFER_PARAMS *packet_blocks);
    void (*TransferredDataOut) (DATA_FILTER_BUFFER *self, USHORT bytes_transferred);
    HDI_STATUS (*TransferredDataIn)  (DATA_FILTER_BUFFER *self);
    void (*GetHeaderInfo) (DATA_FILTER_BUFFER *self, SUBTITLE_SEGMENT_INFO *segment_info);
}SUB_FILTER_BUFFER_CLASS;

STATUS SubfiltbufPacketStatus(DATA_FILTER_BUFFER *self);
void SubFiltBufGetHeaderInfo(DATA_FILTER_BUFFER *self, SUBTITLE_SEGMENT_INFO *packet_info);
USHORT RequestSubtlTransferOut(PACKET_TRANSFER_PARAMS *source);
void NotifyTransferredOutToSDF(void);
void SubtlObjectTransferredOut(ULONG read_index, USHORT bytes_transferred);
void TransferredSubtlDataOut(ULONG read_index, USHORT bytes_transferred);
extern STATUS GetNextSubtitleSegmentType(UBYTE *segment_type);
ULONG SdfGetFreeSpace(void);

/* Teletext Subtitle */
STATUS SubfiltbufTtxtPacketStatus(DATA_FILTER_BUFFER *self);
void TransferredTtxtDataOut(USHORT bytes_transferred);
USHORT RequestTtxtTransferOut(PACKET_TRANSFER_PARAMS *source);
void SubfiltbufTtxtPageCordinate(DATA_FILTER_BUFFER *self);
void SDF_Lock(void);
void SDF_UnLock(void);

#endif

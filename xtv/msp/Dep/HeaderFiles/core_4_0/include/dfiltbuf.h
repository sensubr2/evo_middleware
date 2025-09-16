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
*  Task/Module Name    :  DATA FILTER BUFFER
*  File Name           :  dfiltbuf.h
*  Author              :  J L Cunningham
*  Originated          :  13/02/96 13:29:11
*
*  Description         :
*                      :
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.3  $$Author:   muralidharas  $$Date:   Mar 14 2005 13:28:12  $
*
******************************************************************************/

#ifndef DFILT_BUF_INCLUDED
#define DFILT_BUF_INCLUDED

#define PACKET_HEADER_LENGTH 6

#define PS_PACKET_COMPLETE   0x01
#define PS_PACKET_INCOMPLETE 0x02
#define PS_PACKET_CORRUPT    0x03

#define LOWSPEED_DATA_FILTER_ID		(0)
#define SUBTITLE_DATA_FILTER_ID		(1)

/* Teletext Subtitle */
#define TTXT_PACKET_LENGTH              (44)
#define TTXT_SUB_PACKET_HEADER_LENGTH   7

/* data filter buffer class */

typedef struct data_filter_buffer
{
    struct data_filter_buffer_class *class;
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
    /* arranged the member as word aligned */
    ULONG bytes_pending;
    UBYTE *data;
    BOOLEAN overflow;
    BOOLEAN data_transfer_complete_pending;
} DATA_FILTER_BUFFER;

/* data filter buffer class methods */

typedef struct data_filter_buffer_class
{
    void (*ResetBuffer)(DATA_FILTER_BUFFER *self);
    STATUS (*PacketStatus)(DATA_FILTER_BUFFER *self);
    USHORT (*PacketLength)(DATA_FILTER_BUFFER *self);
    STATUS (*SkipPacketHeader)(DATA_FILTER_BUFFER *self);
    void (*SkipPacketPayload)(DATA_FILTER_BUFFER *self);
    UBYTE (*ReadByte)(DATA_FILTER_BUFFER *self);
    USHORT (*RequestTransferOut)(DATA_FILTER_BUFFER *self, PACKET_TRANSFER_PARAMS *packet_blocks);
    HDI_STATUS (*RequestTransferIn)(DATA_FILTER_BUFFER *self, USHORT length, PACKET_TRANSFER_PARAMS *packet_blocks);
    void (*TransferredDataOut)(DATA_FILTER_BUFFER *self, USHORT bytes_transferred);
    HDI_STATUS (*TransferredDataIn)(DATA_FILTER_BUFFER *self);
    void (*SkipGivenBytes)(DATA_FILTER_BUFFER *self, USHORT num_of_bytes);
} DATA_FILTER_BUFFER_CLASS;

/* Generic methods */

extern void DfiltbufResetBuffer(DATA_FILTER_BUFFER *self);
extern STATUS DfiltbufPacketStatus(DATA_FILTER_BUFFER *self);
extern USHORT DfiltbufPacketLength(DATA_FILTER_BUFFER *self);
extern STATUS DfiltbufSkipPacketHeader(DATA_FILTER_BUFFER *self);
extern void DfiltbufSkipPacketPayload(DATA_FILTER_BUFFER *self);
extern UBYTE DfiltbufReadByte(DATA_FILTER_BUFFER *self);
extern USHORT DfiltbufReqTransferPacketOut(DATA_FILTER_BUFFER *self, PACKET_TRANSFER_PARAMS *packet_blocks);
extern HDI_STATUS DfiltbufReqTransferIn(DATA_FILTER_BUFFER *self, USHORT length, PACKET_TRANSFER_PARAMS *packet_blocks);
extern void DfiltbufTransferredDataOut(DATA_FILTER_BUFFER *self, USHORT bytes_transferred);
extern HDI_STATUS DfiltbufTransferredDataIn(DATA_FILTER_BUFFER *self);
extern void DfiltbufSkipGivenBytes(DATA_FILTER_BUFFER *self, USHORT bytes_to_skip);
/*Teletext Subtitle */
extern STATUS DfiltbufSetTtxtNextPacketStart(DATA_FILTER_BUFFER *self);
extern USHORT DfiltbufTtxtPageLength(DATA_FILTER_BUFFER *self);

#endif



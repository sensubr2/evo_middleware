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
*  File Name           :  sdfbuff.c
*  Author              :  Andy Hayes
*  Originated          :  17/02/96 19:43:28
*
*  Description         :  This module contains methods added to the generic Data Filter Buffer
*                      :  class for the Subtitle Data Filter Buffer
*
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.3  $$Author:   PARSONSI  $$Date:   28 Nov 2001 13:27:46  $
*
******************************************************************************/

/* ANSI includes */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* General includes */
#include "type.h"
#include "ucos.h"
#ifdef USE_OSAL_INTERFACE_API
#include "osal.h"
#endif

/* HDI includes */
#include "hditype.h"

/* API includes */
#include "apitype.h"
#include "apixdbg.h"
#include "apigui.h"

/* Intermodule includes */
#include "dfiltbuf.h"
#include "gfx_core.h"
#include "coredbg.h"

/* Intramodule includes */
#include "sttype.h"
#include "stcnst.h"
#include "sdfbuff.h"
#include "stadtpg.h"
#include "stdraw.h"
#include "subtitle.h"

/* Teletext Subtitle */
extern UBYTE Hamming8_4[];

/***************************************************************************
 Function Name : SubfiltbufPacketStatus
 Description   : Checks whether there is a whole, uncorrupt packet in the buffer
 Parameters    :
 Changes       :
 Returns       : PS_PACKET_COMPLETE
                 PS_PACKET_INCOMPLETE
                 PS_PACKET_CORRUPT
 ***************************************************************************/
STATUS SubfiltbufPacketStatus(DATA_FILTER_BUFFER *self)
{
  USHORT segment_length;
  ULONG bytes_in_buffer;

  bytes_in_buffer = self->buffer_size - self->space;

  SDF_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"SubfiltbufPacketStatus", "bytes_in_buffer:%d", bytes_in_buffer));

  if(bytes_in_buffer > PACKET_HEADER_LENGTH)
  {
    segment_length = self->class->PacketLength(self);

    if((self->data[self->read_index] != DATAFIELD_SYNC_BYTE)
        || (segment_length > self->buffer_size)
        || (self->overflow != FALSE))
    {
        SDF_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"SubfiltbufPacketStatus", "self->data[self->read_index]:%d read_index:%d", 
            self->data[self->read_index], self->read_index));
        SDF_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"SubfiltbufPacketStatus", "CORRUPTION **********************"));

      return(PS_PACKET_CORRUPT);
    }

    if( bytes_in_buffer >= (segment_length + PACKET_HEADER_LENGTH) )
        return(PS_PACKET_COMPLETE);
  }

  return(PS_PACKET_INCOMPLETE);
}


/**************************************************************************
 Function Name:    SubfiltbufTtxtPacketStatus ()
 Description:        Checks whether there is a whole, uncorrupt packet in the buffer
 Parameters:        DATA_FILTER_BUFFER *self
 Changes:
 Returns:            PS_PACKET_COMPLETE, PS_PACKET_INCOMPLETE

 ***************************************************************************/
STATUS SubfiltbufTtxtPacketStatus(DATA_FILTER_BUFFER *self)
{
    ULONG bytes_in_buffer;

    bytes_in_buffer = self->buffer_size - self->space;

    if(bytes_in_buffer >= TTXT_PACKET_LENGTH )
    {
        return (PS_PACKET_COMPLETE);
    }

    return (PS_PACKET_INCOMPLETE);
}


/***************************************************************************
 Function Name : SubfiltbufGetHeaderInfo
 Description   : Extracts information from the datafield header of a
                 subtitle segment
 Parameters    :
 Changes       :
 Returns       : structure containing:
                    segment type
                    segment length
                    page id
 ***************************************************************************/

void SubFiltBufGetHeaderInfo(DATA_FILTER_BUFFER *self, SUBTITLE_SEGMENT_INFO *segment_info)
{
    UBYTE header_buffer[PACKET_HEADER_LENGTH];
    ULONG bytes_to_end_of_buff;

    bytes_to_end_of_buff = self->buffer_size - self->read_index;

    if( bytes_to_end_of_buff > PACKET_HEADER_LENGTH ) /* Can copy in 1 chunk */
    {
        memcpy(header_buffer, self->data + self->read_index, (size_t)PACKET_HEADER_LENGTH);
    }
    else      /* header overlaps end of buffer */
    {
        memcpy(header_buffer, self->data + self->read_index, (size_t)bytes_to_end_of_buff);
        memcpy(header_buffer + bytes_to_end_of_buff, self->data, (size_t)(PACKET_HEADER_LENGTH - bytes_to_end_of_buff));
    }

    segment_info->segment_type = header_buffer[1];    /* Segment type */

    segment_info->page_id = (USHORT)header_buffer[2] << 8;    /* Page id */
    segment_info->page_id |= (USHORT)header_buffer[3];

    segment_info->segment_length = header_buffer[4] << 8; /* Segment_length */
    segment_info->segment_length |= header_buffer[5];
}


/*******************************************************************************
 *
 *  Function Name : DfiltbufTtxtPageLength
 *  Description   : Calculate the Area to draw the Teletext Subtitle,according to the
 *                  Packets are coming in stream with displayable data.
 *  Parameters    :
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
void SubfiltbufTtxtPageCordinate(DATA_FILTER_BUFFER *self)
{
    UBYTE *ptr_data = NULL;
    /* ttxt_pg_size cannot be more than 64K */
    USHORT ttxt_pg_size = 0;
    UBYTE header_buffer[TTXT_SUB_PACKET_HEADER_LENGTH];
    UBYTE PacktAddr1 = 0;
    UBYTE PacktAddr2 = 0;
    UBYTE packet_no = 0;
    UBYTE packet_count = 0;
    UBYTE higher_packet_no = 0;
    UBYTE lower_packet_no = 0;
    USHORT page_y_start = 0;
    USHORT page_height = 0;
    ULONG bytes_to_end_of_buffer = 0;
    ULONG read_index = 0;

    ptr_data = self->data + self->read_index;
    PGGetTtxtPageSize(&ttxt_pg_size);

    while (ttxt_pg_size > 0)
    {
        read_index = (ULONG)(ptr_data - self->data);
        bytes_to_end_of_buffer = self->buffer_size - read_index;

        /* CQ606921-If read_index is near to end of the SDF circular buffer and wrap 
         * around case is not handled then data beyond the end of circular buffer will
         * be read and parsed. Finally wrong page co-ordinates will be set. Wrap around
         * case is handled to read actual SDF data and set page co-ordinates properly.
         */
        if( bytes_to_end_of_buffer > TTXT_SUB_PACKET_HEADER_LENGTH )
        {
            /* Copying of packet header in normal case */
            memcpy(header_buffer, ptr_data, (size_t)TTXT_SUB_PACKET_HEADER_LENGTH);
        }
        else      /* header overlaps end of buffer */
        {
            /* Copying of packet header in wrap around case */
            memcpy(header_buffer, ptr_data, (size_t)bytes_to_end_of_buffer);
            memcpy(header_buffer + bytes_to_end_of_buffer, self->data, (size_t)(TTXT_SUB_PACKET_HEADER_LENGTH - bytes_to_end_of_buffer));
        }

        /* Get magazine_no & packet_no */
        PacktAddr1 =    Hamming8_4[header_buffer[2]];
        PacktAddr2 =    Hamming8_4[header_buffer[3]];
        packet_no =    ((PacktAddr1 >> 3) |(PacktAddr2 << 1));

        if (packet_no != TXT_PACKET_26)
        {
            if( (packet_no != 0) &&
                (lower_packet_no == 0) )
            {
                lower_packet_no = packet_no;
                higher_packet_no = packet_no;
                packet_count++;
            }
            else if( (packet_no != 0) &&
                     (packet_no > higher_packet_no) )
            {
                higher_packet_no = packet_no;
                packet_count++;
            }
        }

        ttxt_pg_size -= TTXT_PACKET_LENGTH;

        /* CQ606921-If read_index is near to end of the SDF circular buffer and wrap 
         * around case is not handled then data beyond the end of circular buffer will
         * be read and parsed. Finally wrong page co-ordinates will be set. Wrap around
         * case is handled to read actual SDF data and set page co-ordinates properly.
         */
        if (bytes_to_end_of_buffer > TTXT_PACKET_LENGTH)
        {
            /* Incrementing of buffer address to point next teletext
               packet in normal case */
            ptr_data += TTXT_PACKET_LENGTH;
        }
        else
        {
            /* Incrementing of buffer address to point next teletext
               packet in wrap around case */
            ptr_data = self->data + (TTXT_PACKET_LENGTH - bytes_to_end_of_buffer);
        }
    }

    if(lower_packet_no != 0)
    {
        USHORT current_width;
        USHORT current_height;
        /* CQ:1280867 */
        GetSubtitleScreenDimension(&current_width, &current_height);

        page_y_start = (TXT_SUB_GET_LAST_PKT_START(current_height) -
                        ( (TXT_SUB_DISPLAY_PKTS - lower_packet_no) *
                          (GetCurrentSubtitleFontHeight()/2) +
                          TXT_SUB_GET_DISPLAY_OFFSET(current_height)));
        page_height = TXT_SUB_GET_HEIGHT(current_height) - page_y_start;
    }

    TTXT_SUB_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"SubfiltbufTtxtPageCordinate",
        "Page Y: %lu, Height: %lu, Packet Count: %lu", page_y_start, page_height, packet_count));

    PGSetTtxtPageCordinate(page_y_start,page_height,packet_count);
}



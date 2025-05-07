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
*  File Name           :  dfiltbuf.c
*  Author              :  J L Cunningham
*  Originated          :  13/02/96 11:31:42
*
*  Description         :
*                      :
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.7  $$Author:   muralidharas  $$Date:   Mar 14 2005 13:28:38  $
*
******************************************************************************/
/* ANSI includes */
#include <stdio.h>
#include <string.h>

/* General includes */

/* HDI includes */
#include "type.h"
#include "hditype.h"

/* API includes */
#include "apitype.h"
#include "apixdbg.h"

/* Intermodule includes */
#include "dfiltbuf.h"
#include "coredbg.h"

/* Teletext Subtitle */
extern UBYTE Hamming8_4[];

/* Extern fuctions */
extern STATUS SubfiltbufTtxtPacketStatus(DATA_FILTER_BUFFER *self);

static void ErrorDfiltbufResetBuffer(DATA_FILTER_BUFFER *self);
/*******************************************************************************
 *
 *  Function Name : DfiltbufResetBuffer
 *  Description   :
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/

void DfiltbufResetBuffer(DATA_FILTER_BUFFER *self)
{
    self->space = self->buffer_size;
    self->read_index = 0;
    self->write_index = 0;
    self->next_packet_start_index = 0;
    self->overflow = FALSE;
    self->data_transfer_complete_pending = FALSE;
    self->bytes_pending = 0;
}

/*******************************************************************************
 *
 *  Function Name : DfiltbufPacketStatus
 *  Description   :
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       : PS_PACKET_COMPLETE, PS_PACKET_INCOMPLETE, PS_PACKET_CORRUPT
 *
 ******************************************************************************/

STATUS DfiltbufPacketStatus(DATA_FILTER_BUFFER *self)
{
    if ((self->buffer_size - self->space) > PACKET_HEADER_LENGTH)
    {
        if ((self->buffer_size - self->space) > DfiltbufPacketLength(self)) /* Entire packet must be in buffer */
        {
            SUB_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "DfiltbufPacketStatus", "status: PS_PACKET_COMPLETE"));
            return(PS_PACKET_COMPLETE);

            /* Corruption check - for data field, the first byte should be 0x0f */
            /* The segment type can be checked. */
        }
        else
        {
            SUB_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "DfiltbufPacketStatus", "status: PS_PACKET_INCOMPLETE"));
            return(PS_PACKET_INCOMPLETE);
        }
    }
    else
    {
        SUB_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "DfiltbufPacketStatus", "status: PS_PACKET_INCOMPLETE"));
        return(PS_PACKET_INCOMPLETE);
    }
}

/*******************************************************************************
 *
 *  Function Name : DfiltbufSkipPacketHeader
 *  Description   : Moves the read_index from the start of the header to the
 *                  start of the payload, and sets up the next_packet_start_index
 *  Parameters    :
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/

STATUS DfiltbufSkipPacketHeader(DATA_FILTER_BUFFER *self)
{
    STATUS packet_status;
    USHORT packet_length;

    packet_status = (*self->class->PacketStatus)(self);

    if (packet_status == PS_PACKET_COMPLETE)
    {
        packet_length = (*self->class->PacketLength)(self);

        self->read_index += PACKET_HEADER_LENGTH;
        self->read_index %= self->buffer_size;
        self->space += PACKET_HEADER_LENGTH;

        self->next_packet_start_index = self->read_index + packet_length;
        self->next_packet_start_index %= self->buffer_size;

        /* range check */
        if (self->space > self->buffer_size)
        {
            SUB_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "DfiltbufSkipPacketHeader", "bytes_in_buffer:%d",
                (self->space - self->buffer_size)));
            /* If we fail reset and exit with error */
            ErrorDfiltbufResetBuffer (self);

            packet_status = ERROR;
        }
        else
        {
            SUB_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "DfiltbufSkipPacketHeader", "status: OK"));
            packet_status = OK;
        }
    }

    return(packet_status);
}

/*******************************************************************************
 *
 *  Function Name : SfiltbufSkipPacketPayload
 *  Description   :
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/

void DfiltbufSkipPacketPayload(DATA_FILTER_BUFFER *self)
{
    ULONG bytes_to_skip;

    if (self->next_packet_start_index > self->read_index) /* Do not have to wrap around end of the buffer */
    {
        bytes_to_skip = self->next_packet_start_index - self->read_index;
    }
    else
    {
        bytes_to_skip = (self->buffer_size - self->read_index) + self->next_packet_start_index;
    }
    self->read_index = self->next_packet_start_index;
    self->space += bytes_to_skip;

    /* range check */
    if (self->space > self->buffer_size)
    {
        SUB_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "DfiltbufSkipPacketPayload", "status: RANGE CHECK FAILED"));
        /* If we fail reset and exit */
        ErrorDfiltbufResetBuffer (self);
    }
}

/*******************************************************************************
 *
 *  Function Name : DfiltbufReadByte
 *  Description   :
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
UBYTE DfiltbufReadByte(DATA_FILTER_BUFFER *self)
{
    UBYTE data_byte;

    data_byte = self->data[self->read_index++];
    self->read_index %= self->buffer_size;
    self->space++;

    /* range check */
    if (self->space > self->buffer_size)
    {
        /* If we fail reset and exit */
        ErrorDfiltbufResetBuffer (self);
    }

    return(data_byte);
}

/*******************************************************************************
 *
 *  Function Name : DfiltbufReqTransferPacketOut
 *  Description   : Transfers all data between current read pointer and the
 *                  start of the next packet
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/

USHORT DfiltbufReqTransferPacketOut(DATA_FILTER_BUFFER *self, PACKET_TRANSFER_PARAMS *packet_blocks)
{
    packet_blocks->write_p = self->data + self->read_index;

    if (self->read_index <= self->next_packet_start_index) /* The packet does not wrap round the end of the buffer */
    {
        /*
         * As per the standard subtitle segment length is 16bit, so length <= 64K.
         * So at any point of time, self->next_packet_start_index - self->read_index
         * (the delta bw current segment & immediate next segment) cannot exceed 64K.
         */
        packet_blocks->main_transfer_size = ((USHORT)(self->next_packet_start_index - self->read_index));
        packet_blocks->buffer_start_p = NULL;
        packet_blocks->additional_transfer_size = 0;
    }
    else      /* Packet does wrap around, and must be sent in 2 chunks */
    {
        packet_blocks->main_transfer_size = ((USHORT)(self->buffer_size - self->read_index));

        /*
         * Therotically when we do buffer_size - read_index, the result may > 64K.
         * But control will come here only for wrap around case. Not at the initial
         * initial time. So at any point of time,
         * self->next_packet_start_index - self->read_index
         * (the delta bw current segment & immediate next segment) cannot exceed 64K.
         */
        if (self->next_packet_start_index)
        {
          packet_blocks->buffer_start_p = self->data;
          packet_blocks->additional_transfer_size = (USHORT)self->next_packet_start_index;
        }
        else
        {
          packet_blocks->buffer_start_p = NULL;
          packet_blocks->additional_transfer_size = 0;
        }
    }
    /* As per the standard subtitle segment length is 16bit, so length <= 64K */
    return (packet_blocks->main_transfer_size + packet_blocks->additional_transfer_size);
}

/*******************************************************************************
 *
 *  Function Name : DfiltbufReqTransferIn
 *  Description   :
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/

HDI_STATUS DfiltbufReqTransferIn(DATA_FILTER_BUFFER *self, USHORT length, PACKET_TRANSFER_PARAMS *packet_blocks)
{
    ULONG bytes_to_end_of_buffer;

    /* As per the standard subtitle segment length is 16bit, so length <= 64K */
    if (self->data_transfer_complete_pending == TRUE)
    {
        SUB_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "DfiltbufReqTransferIn", "status: INCOMPLETE_TRANSFER"));
        return(INCOMPLETE_TRANSFER);
    }

    if (length > self->space)
    {
        self->overflow = TRUE;
        SUB_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "DfiltbufReqTransferIn", "status: NO_SPACE"));
        return(NO_SPACE);
    }
    else
    {

        bytes_to_end_of_buffer = self->buffer_size - self->write_index;

        packet_blocks->write_p = self->data + self->write_index;

        if (length > bytes_to_end_of_buffer)  /* Payload wraps around start of buffer */
        {
            /*
             * Therotically when we do buffer_size - write_index, the result may > 64K.
             * But control will come here only for wrap around case. Not at the initial
             * initial time. So at any point of time,
             * (the delta bw length & bytes_to_end_of_buffer) cannot exceed 64K.
             */

            packet_blocks->main_transfer_size = (USHORT)bytes_to_end_of_buffer;
            packet_blocks->buffer_start_p = self->data;
            packet_blocks->additional_transfer_size = length - ((USHORT)bytes_to_end_of_buffer);
        }
        else
        {
            packet_blocks->main_transfer_size = length;
            packet_blocks->buffer_start_p = NULL;
            packet_blocks->additional_transfer_size = 0;
        }

        self->data_transfer_complete_pending = TRUE;
        self->bytes_pending = length;

        return(OK);
    }
}

/*******************************************************************************
 *
 *  Function Name : DfiltbufTransferredDataOut
 *  Description   :
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/

void DfiltbufTransferredDataOut(DATA_FILTER_BUFFER *self, USHORT bytes_transferred)
{

    /* As per the standard subtitle segment length is 16bit, so bytes_transferred <= 64K */

     self->read_index = self->read_index + bytes_transferred;
     self->read_index %= self->buffer_size;
     self->space += bytes_transferred;

    /* range check */
    if (self->space > self->buffer_size)
    {
        SUB_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "DfiltbufTransferredDataOut", "status: RANGE CHECK FAILED"));
        /* If we fail reset and exit with error */
        ErrorDfiltbufResetBuffer (self);
    }
}

/*******************************************************************************
 *
 *  Function Name : DfiltbufTransferredDataIn
 *  Description   :
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/

HDI_STATUS DfiltbufTransferredDataIn (DATA_FILTER_BUFFER *self)
{
    HDI_STATUS status;
    ULONG bytes_transferred;

    if (self->data_transfer_complete_pending == FALSE)
    {
        SUB_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "DfiltbufTransferredDataIn", "status: INCOMPLETE_TRANSFER"));
        return(INCOMPLETE_TRANSFER);
    }

    bytes_transferred = self->bytes_pending;
    self->write_index = self->write_index + bytes_transferred;
    self->write_index %= self->buffer_size;

    self->space -= bytes_transferred;
    self->data_transfer_complete_pending = FALSE;
    self->bytes_pending = 0;

    /* range check remember we are unsigned so below 0 we go very hi.*/
    if (self->space > self->buffer_size)
    {
        SUB_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "DfiltbufTransferredDataIn", "status: ERROR"));
        /* If we fail reset and exit with error */
        ErrorDfiltbufResetBuffer (self);

        status = ERROR;
    }
    else
    {
        status = OK;
    }

    return (status);
}

/*******************************************************************************
 *
 *  Function Name : DfiltbufPacketLength
 *  Description   :
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/

USHORT DfiltbufPacketLength(DATA_FILTER_BUFFER *self)
{
    UBYTE length_bytes[2];
    ULONG byte_pos;

    /* Packet length in 5th and 6th bytes of header */

    if ((self->buffer_size - self->read_index) < PACKET_HEADER_LENGTH) /* header overlaps end of buffer */
    {
        byte_pos = self->read_index + 4;
        byte_pos %= self->buffer_size;

        length_bytes[0] = self->data[byte_pos];

        byte_pos = self->read_index + 5;
        byte_pos %= self->buffer_size;

        length_bytes[1] = self->data[byte_pos];
    }
    else
    {
        length_bytes[0] = self->data[self->read_index + 4];
        length_bytes[1] = self->data[self->read_index + 5];
    }
    /* As per the standard subtitle segment length is 16bit, so length <= 64K */
    return ((length_bytes[0] << 8) + length_bytes[1]);
}

/*******************************************************************************
 *
 *  Function Name : DfiltbufTtxtPageLength
 *  Description   : It calculate the number of bytes in  this current teletext page
 *                       for parsing we are using pkt o to pkt 0,hence number of bytes in sdf
                          buffer is page size + pkt o of next page.
 *  Parameters    :
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
USHORT DfiltbufTtxtPageLength(DATA_FILTER_BUFFER *self)
{
    STATUS page_status;
    UBYTE *ptr_data = NULL;
    ULONG bytes_in_buffer;
    /* ttxt_pg_size cannot be more than 64K */
    USHORT  ttxt_pg_size;
    UBYTE header_buffer[TTXT_SUB_PACKET_HEADER_LENGTH];
    UBYTE PacktAddr1;
    UBYTE PacktAddr2;
    UBYTE packet_no;
    BOOLEAN packet_zero_1_recevied = FALSE ;
    BOOLEAN packet_zero_2_recevied = FALSE ;
    UBYTE packet_count = 0;
    ULONG read_index = 0;
    ULONG bytes_to_end_of_buffer = 0;

    page_status  = SubfiltbufTtxtPacketStatus(self);

    if (page_status == PS_PACKET_COMPLETE)
    {
        ptr_data = self->data + self->read_index;
        bytes_in_buffer = self->buffer_size - self->space;
        while (bytes_in_buffer > 0)
        {
            read_index = (ULONG)(ptr_data - self->data);
            bytes_to_end_of_buffer = self->buffer_size - read_index;

            if (bytes_to_end_of_buffer > TTXT_SUB_PACKET_HEADER_LENGTH)
            {
                /* Copying of packet header in normal case */
				memcpy (header_buffer,
                            ptr_data,
                            TTXT_SUB_PACKET_HEADER_LENGTH);
            }
            else
            {
                /* Copying of packet header in wrap around case */
                memcpy (header_buffer, ptr_data, bytes_to_end_of_buffer );
                memcpy (header_buffer + bytes_to_end_of_buffer, self->data,
                                (TTXT_SUB_PACKET_HEADER_LENGTH - bytes_to_end_of_buffer));
            }

            /* Get magazine_no & packet_no */
            PacktAddr1 =    Hamming8_4[header_buffer[2]];
            PacktAddr2 =    Hamming8_4[header_buffer[3]];
            packet_no =    ((PacktAddr1 >> 3) |(PacktAddr2 << 1));

            if((packet_no == 0)&&(packet_zero_1_recevied == FALSE))
            {
                packet_count++;
                packet_zero_1_recevied = TRUE;
            }
            else if(packet_no != 0)
            {
                packet_count++;
            }
            else if((packet_no == 0)&&(packet_zero_1_recevied== TRUE))
            {
                packet_zero_2_recevied = TRUE ;
            }

            if(packet_zero_2_recevied == TRUE)
            {
                break;
            }

            bytes_in_buffer -= TTXT_PACKET_LENGTH;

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
    }

    ttxt_pg_size = packet_count * TTXT_PACKET_LENGTH ;

    return (ttxt_pg_size);
}


/*******************************************************************************
 *
 *  Function Name : DfiltbufSkipGivenBytes
 *  Description   : To skip over a given number of bytes. Usual case is stuffing bytes
 *
 *  Parameters    : buffer to operate on, number of bytes to skip.
 *  Changes       : buffer's free space (space) and read position (read_index).
 *  Returns       : Nothing
 *
 ******************************************************************************/
void DfiltbufSkipGivenBytes(DATA_FILTER_BUFFER *self, USHORT bytes_to_skip)
{
    /* No need of USHORT to ULONG conversion for bytes_to_skip */
    if ((self->read_index + bytes_to_skip) > self->buffer_size)/*wrap around*/
    {
        self->read_index = (self->read_index + bytes_to_skip) - self->buffer_size;
    }
    else/* No wrap around end of the buffer */
    {
        self->read_index += bytes_to_skip;
    }
    self->space += bytes_to_skip;

    /* range check */
    if (self->space > self->buffer_size)
    {
        SUB_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "DfiltbufSkipGivenBytes", "status: RANGE CHECK FAILED"));
        /* If we fail reset and exit */
        ErrorDfiltbufResetBuffer (self);
    }
}


/*******************************************************************************
 *
 *  Function Name : DfiltbufSetTtxtNextPacketStart
 *  Description   : It update the pointer  next_packet_start_index,
                          because for parsing we use pkt 0 to pkt 0,hence next page start
                          will be -->page length + Pkt 0 of next page
 *  Parameters    :
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
STATUS DfiltbufSetTtxtNextPacketStart(DATA_FILTER_BUFFER *self)
{
    STATUS packet_status;
    /* ttxt_pg_length cannot be more than 64K */
    USHORT ttxt_pg_length;

    packet_status  = SubfiltbufTtxtPacketStatus(self);
    if (packet_status == PS_PACKET_COMPLETE)
    {
        ttxt_pg_length  = DfiltbufTtxtPageLength(self);


       self->next_packet_start_index = self->read_index + ttxt_pg_length + TTXT_PACKET_LENGTH; /*Page length + Pkt 0 */
       self->next_packet_start_index %= self->buffer_size;

        /* range check */
        if (self->space > self->buffer_size)
        {
            SUB_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "DfiltbufSetTtxtNextPacketStart", "status: ERROR"));
            /* If we fail reset and exit with error */
            ErrorDfiltbufResetBuffer (self);

            packet_status = ERROR;
        }
        else
        {
            packet_status = OK;
        }
    }

    return(packet_status);
}



/*******************************************************************************
 *
 *  Function Name : ErrorDfiltbufResetBuffer
 *  Description   : Shell function to allow for debug of error condition.
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/

static void ErrorDfiltbufResetBuffer(DATA_FILTER_BUFFER *self)
{
    SUB_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "ErrorDfiltbufResetBuffer", "status: BUFFER RESET"));
    DfiltbufResetBuffer (self);
}


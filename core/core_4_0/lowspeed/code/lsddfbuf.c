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
*  Task/Module Name    :  LSD DATA FILTER BUFFER
*  File Name           :  lsddfbuf.c
*  Author              :  J L Cunningham
*  Originated          :  13/02/96 14:09:58
*
*  Description         :
*                      :
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.12  $$Author:   dharmendrap  $$Date:   Jul 03 2007 15:50:58  $
*
******************************************************************************/

#include "type.h"
#include "xtvtypes.h"
#include "apitype.h"
#include "hditype.h"
#include "dfiltbuf.h"
#include "low_spd.h"
#include "hdidemux.h"

#define LSD_PAYLOAD_BUFFER_SIZE 4608

static UBYTE payload_buffer[LSD_PAYLOAD_BUFFER_SIZE];

static STATUS LsdDfiltbufPacketStatus(DATA_FILTER_BUFFER *self);


/* lsd data filter buffer methods */

DATA_FILTER_BUFFER_CLASS lsd_payload_buffer_class =
{
    DfiltbufResetBuffer,
    LsdDfiltbufPacketStatus,
    DfiltbufPacketLength,
    DfiltbufSkipPacketHeader,
    DfiltbufSkipPacketPayload,
    DfiltbufReadByte,
    DfiltbufReqTransferPacketOut,
    DfiltbufReqTransferIn,
    DfiltbufTransferredDataOut,
    DfiltbufTransferredDataIn,
    DfiltbufSkipGivenBytes
};

/* lsd data filter buffer object */

DATA_FILTER_BUFFER lsd_payload_buffer =
{
    &lsd_payload_buffer_class,
    LSD_PAYLOAD_BUFFER_SIZE,
    LSD_PAYLOAD_BUFFER_SIZE,
    0,
    0,
    0,
    0,
    payload_buffer,
    FALSE,
    FALSE
};

extern DEVICE_NO lsd_subt_demux_no;

/*******************************************************************************
 *
 *  Function Name : LsdDfiltbufPacketStatus
 *  Description   :
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       : PS_PACKET_COMPLETE, PS_PACKET_INCOMPLETE, PS_PACKET_CORRUPT
 *
 ******************************************************************************/

static STATUS LsdDfiltbufPacketStatus(DATA_FILTER_BUFFER *self)
{
    ULONG bytes_in_buffer;
    ULONG packet_length;

    bytes_in_buffer = (self->buffer_size - self->space);
    if (bytes_in_buffer > PACKET_HEADER_LENGTH)
    {
        if ((self->data[self->read_index] != 0x00) ||
	    (self->data[(self->read_index + 1)%self->buffer_size] != 0x00) ||
	    (self->data[(self->read_index + 2)%self->buffer_size] != 0x01) ||
	    (self->data[(self->read_index + 3)%self->buffer_size] != 0xBF) ||
	    (self->data[(self->read_index + 4)%self->buffer_size] != 0x00))
        {
            return (PS_PACKET_CORRUPT);
        }
        else
        {
	    packet_length = self->data[(self->read_index + 5)%self->buffer_size] + PACKET_HEADER_LENGTH;
            if (bytes_in_buffer >= packet_length) /* Entire packet must be in buffer */
            {
                return(PS_PACKET_COMPLETE);
            }
            else
            {
                return(PS_PACKET_INCOMPLETE);
            }
        }
    }
    return(PS_PACKET_INCOMPLETE);
}


/*******************************************************************************
 *
 *  Function Name : RequestPesTransferLSD
 *  Description   : called from the  CORE... function in the subtitle code
 *                CORE... function was called from the HDI
 *                HDI calles same CORE...  function for both Subtitle and LSD PES
 *                current  function to initiate transfer of segment of data to the appropriate
 *                buffer
 *  Parameters    : device_no, pes_data_filter_id, filter_qualifier, length, buffer_params_p
 *  Changes       :
 *  Returns       : HDI_STATUS
 *
 ******************************************************************************/

HDI_STATUS RequestPesTransferLSD (DEVICE_NO device_no, UBYTE  pes_data_filter_id,
                                            USHORT filter_qualifier,
                                            USHORT length,
                                            PACKET_TRANSFER_PARAMS *buffer_params_p)
{
    HDI_STATUS ret_stat;

    if (buffer_params_p == NULL)
    {
        return (PARAMETER_ERROR);
    }

    if ((pes_data_filter_id == LOWSPEED_DATA_FILTER_ID) &&
        (filter_qualifier == lsd_filter_qualifier) &&
        (device_no == lsd_subt_demux_no))
    {
        if (length <= 512)
        {
            ret_stat = (*lsd_payload_buffer.class->RequestTransferIn)(&lsd_payload_buffer, length, buffer_params_p);
            if (ret_stat == NO_SPACE)
            {
                (*lsd_payload_buffer.class->ResetBuffer)(&lsd_payload_buffer);
            }
        }
        else
        {
            ret_stat = PARAMETER_ERROR;
        }
    }
    else
    {
        ret_stat = FILTER_ID_MISMATCH;
    }

    return (ret_stat);
}


/*******************************************************************************
 *
 *  Function Name : RequestPesTransferredLSD
 *  Description   : called from the  CORE... function in the subtitle code
 *                CORE... function was called from the HDI
 *                HDI calles same CORE...  function for both Subtitle and LSD PES
 *                current  function is called when PES has been copied to the buffer by
 *                driver for the specific demux
 *
 *  Parameters    :device_no, pes_data_filter_id, filter_qualifier
 *  Changes       :
 *  Returns       : HDI_STATUS
 *
 ******************************************************************************/

HDI_STATUS RequestPesTransferredLSD (DEVICE_NO device_no, UBYTE  pes_data_filter_id,
                                        USHORT filter_qualifier)
{
    HDI_STATUS ret_stat;

    if ((pes_data_filter_id == LOWSPEED_DATA_FILTER_ID) &&
        (filter_qualifier == lsd_filter_qualifier) &&
        (device_no == lsd_subt_demux_no))
    {
        ret_stat = (*lsd_payload_buffer.class->TransferredDataIn)(&lsd_payload_buffer);
    }
    else
    {
        ret_stat = FILTER_ID_MISMATCH;
    }

    return (ret_stat);
}


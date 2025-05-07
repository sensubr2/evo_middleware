/*****************************************************************************
*  Copyright (c) 2012  : NDS Limited
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Limited without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name      :
*  Task/Module Name  : ATSC
*  File Name         : tvct_nq.h
*  Author            : Abhijit Pal
*  Originated        :
*
*  Description       : This containes the decalarations for interfaces which is required
*                      to enquire data from TVCT.
*
******************************************************************************
*  Last Modification  (Ref. ClearCase for Modification History)
*  -------------------------------------------------------
*
******************************************************************************/

#define TVCT_CHANNEL_MAX_SHORT_NAME_LEN (16)
#define TVCT_MIN_CHANNEL_INFO_LEN       (32*8)  /*In bits*/

/*TVCT header*/
typedef struct
{
    USHORT rem_section_length;
    USHORT ts_id;
    UBYTE  num_of_tvct_channels;
}TVCT_SECTION_HEADER;

typedef struct
{
    UBYTE  *channel_name;
    USHORT major_channel_number;
    USHORT minor_channel_number;
    ULONG  carrier_frequency;
    USHORT transport_stream_id;
    USHORT program_number;
    USHORT channel_flags;
    UBYTE  service_type;
    UBYTE  modulation_mode;
    USHORT source_id;
}TVCT_CHANNEL_INFO;

STATUS GetTVCTActualTransportRef(XCONNECTION xconnection, TRANSPORT_REF *transport_ref);

void ProcessTVCTServices(UBYTE* section,USHORT ts_id , UBYTE **curr_wr_ptr, UBYTE *end_of_buffer , USHORT *no_of_services );


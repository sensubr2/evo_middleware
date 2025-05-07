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
*  File Name         : tvct_nq.c
*  Author            : Abhijit Pal
*  Originated        :
*
*  Description       : This containes the implementation for interfaces which required
*                      to enquire data from TVCT.
*
******************************************************************************
*  Last Modification  (Ref. ClearCase for Modification History)
*  -------------------------------------------------------
*
******************************************************************************/
#include <string.h>
#include "type.h"
#include "apitype.h"
#include "apievent.h"
#include "ucos.h"
#include "coretask.h"
#include "database.h"
#include "xtvtypes.h"
#include "apisienq.h"
#include "device.h"
#include "apisvm.h"
#include "tv_core.h"
#include "sienq.h"
#include "si_nq.h"
#include "ca_core.h"
#include "tvct_nq.h"
#include "enqutils.h"
#include "dvb.h"
/*For Debug*/
#include "coredbg.h"
#include "apixdbg.h"

#define PROTOCOL_VERSION_OFFSET             (8)
#define TVCT_SHORT_CHANNEL_NAME_MAX_LEN     (7)
#define TVCT_CHANNEL_NAME_BITS              (TVCT_SHORT_CHANNEL_NAME_MAX_LEN * BITS_IN_SHORT) /* 7*16 */
#define TVCT_DUMMY_NETWORK_ID               (0xFFFF)
#define NULL_CONSUMER_XCONNECTION           STARTUP_XCONNECTION

/*******MACROS for conversion of service names from UTF-16 to UTF-8***************/
/*Macro to read UTF16 code(In Big Endian)*/
#define READ_UTF16BE(in_name,c)                                       \
{                                                                     \
  c = ((*in_name++)<<8);                                              \
  c += (*in_name++);                                                  \
  if(c>=0xD800 && c<0xE000)                                           \
  {                                                                   \
    USHORT c2 = ((*in_name++)<<8);                                    \
    c2 += (*in_name++);                                               \
    c = (c2&0x03FF) + ((c&0x003F)<<10) + (((c&0x03C0)+0x0040)<<10);   \
  }                                                                   \
}

/*Macro to write UTF8 bytecode to the output buffer*/
#define WRITE_UTF8(out_name,c,rem_buf_len)                 \
{                                                          \
  if(( c<0x00080 )&&(rem_buf_len >= 1))                    \
  {                                                        \
    *out_name++ = (UBYTE)(c&0xFF);                         \
    rem_buf_len--;                                         \
  }                                                        \
  else if(( c<0x00800 )&&(rem_buf_len >= 2))               \
  {                                                        \
    *out_name++ = 0xC0 + (UBYTE)((c>>6)&0x1F);             \
    *out_name++ = 0x80 + (UBYTE)(c & 0x3F);                \
    rem_buf_len -= 2;                                      \
  }                                                        \
  else if(( c<0x10000 )&&(rem_buf_len >= 3))               \
  {                                                        \
    *out_name++ = 0xE0 + (UBYTE)((c>>12)&0x0F);            \
    *out_name++ = 0x80 + (UBYTE)((c>>6) & 0x3F);           \
    *out_name++ = 0x80 + (UBYTE)(c & 0x3F);                \
    rem_buf_len -= 3;                                      \
  }                                                        \
  else if(rem_buf_len >= 4)                                \
  {                                                        \
    *out_name++ = 0xF0 + (UBYTE)((c>>18) & 0x07);          \
    *out_name++ = 0x80 + (UBYTE)((c>>12) & 0x3F);          \
    *out_name++ = 0x80 + (UBYTE)((c>>6) & 0x3F);           \
    *out_name++ = 0x80 + (UBYTE)(c & 0x3F);                \
    rem_buf_len -= 4;                                      \
  }                                                        \
}
/*******************************************************************************/

/*******************************************************************************
 *  Function Name : ExtractTVCTHeader
 *  Description   : Extracts the TVCT header from the TVCT section
 *
 *  Parameters    : [in]section => TVCT section
 *                  [in-out]bits_processed => Number of bits of TVCT section already
 *                          processed. This is updated again after reading the TVCT
 *                          header.
 *                  [out]tvct_header => TVCT header read from section
 *  Changes       :
 *  Returns       : OK => TVCT Header read successfully else NOT_OK
 ******************************************************************************/
static STATUS ExtractTVCTHeader(UBYTE *section,USHORT *bits_processed,TVCT_SECTION_HEADER *tvct_header)
{
    UBYTE priv_indicator = 0;
    UBYTE protocol_version = 0;
    STATUS status = NOT_OK;

    /*Skip table_id,section syntax indicator*/
    (*bits_processed) += (BITS_TABLE_ID + BITS_SECTION_SYNTAX_IND);
    priv_indicator = RetrieveByteBitsFromSection(section,bits_processed,1);
    /*Read the protocol version from the section to validate the section*/
    protocol_version = section[PROTOCOL_VERSION_OFFSET];
    /*priv_indicator should be '1' and protocol version currently should be '0'*/
    if((priv_indicator)&&(protocol_version == 0))
    {
        /*Skip reserved*/
        (*bits_processed) += BITS_RESERVED_2;
        tvct_header->rem_section_length = RetrieveThreeNibblesFromSection(section,bits_processed);
        if((tvct_header->rem_section_length <= MAX_TVCT_SECTION_LENGTH)&&
           (tvct_header->rem_section_length > LEN_CRC))
        {
            /*Decrease the length of CRC from the total section length*/
            tvct_header->rem_section_length = ((tvct_header->rem_section_length - LEN_CRC + LEN_SEC_START) * BITS_IN_BYTE);
            tvct_header->ts_id = RetrieveShortFromSection(section,bits_processed);
            /*Skip next 4 bytes*/
            (*bits_processed) += (BITS_RESERVED_2 + BITS_VERSION_NUMBER + BITS_CURRENT_NEXT +
                                  BITS_SECTION_NUMBER + BITS_LAST_SECTION_NUM + BITS_PROTOCOL_VERSION);
            tvct_header->num_of_tvct_channels = RetrieveByteFromSection(section,bits_processed);
            status = OK;
        }
        else
        {
            TVCT_DBG((CORE_SEVERITY_CRITICAL,INS_FILE_LINE,"ExtractTVCTHeader","TVCT section length invalid"));
        }
    }
    else
    {
        TVCT_DBG((CORE_SEVERITY_CRITICAL,INS_FILE_LINE,"ExtractTVCTHeader",
                                    "TVCT protocol version inavlid. Version: %d",protocol_version));
    }

    TVCT_DBG((CORE_SEVERITY_EXIT,INS_FILE_LINE,"ExtractTVCTHeader","Return status: %d",status));

    return status;
}

/*******************************************************************************
 *  Function Name : ExtractTVCTServiceName
 *  Description   : Fetches the service name from TVCT section. Converts from UTF16 to
 *                  UTF8
 *
 *  Parameters    : [in]serv_name_in_utf16 => Service name in UTF16 present in TVCT section.
 *                  [out]serv_name_out_utf8 => Service name in UTF8.
 *  Changes       :
 *  Returns       : None
 ******************************************************************************/
static void ExtractTVCTServiceName(UBYTE* serv_name_in_utf16,UBYTE *serv_name_out_utf8)
{
    UBYTE in_name_idx = 0;
    UBYTE rem_out_buf_len = BYTES_DVB_CHANNEL_NAME_LEN;
    ULONG utf_code = 0;

    /*Add the UTF-8 DVB prefix as application currently understands this signalling for UTF-8
      encoded strings*/
    *serv_name_out_utf8++ = DVB_UTF8_PRE;
    rem_out_buf_len--;

    for(;in_name_idx < TVCT_SHORT_CHANNEL_NAME_MAX_LEN;in_name_idx++)
    {
        READ_UTF16BE(serv_name_in_utf16,utf_code);
        if(utf_code != 0)
        {
            WRITE_UTF8(serv_name_out_utf8,utf_code,rem_out_buf_len);
        }
        else
        {
            break;
        }
    }
}

/*******************************************************************************
 *  Function Name : ExtractTVCTChannelInfo
 *  Description   : Fetches the channel info from TVCT section. Info fields are filled
 *                  'TVCT_CHANNEL_INFO' structure.
 *
 *  Parameters    : [in]section => TVCT section
 *                  [in-out]bits_processed => Number of bits of TVCT section already
 *                          processed. This is updated again after reading the TVCT
 *                          channel info.
 *                  [out]tvct_channel_info => TVCT channel info read from section
 *  Changes       :
 *  Returns       : The descriptor length for the TVCT channel is returned
 ******************************************************************************/
static USHORT ExtractTVCTChannelInfo(UBYTE *section,USHORT *bits_processed,TVCT_CHANNEL_INFO *tvct_channel_info)
{
    USHORT chan_info_desc_length = 0;

    /*Extract service name*/
    tvct_channel_info->channel_name = &section[bits_processed[0] >> BITS_TO_BYTES];
    (*bits_processed) += TVCT_CHANNEL_NAME_BITS;
    /*Skip reserved*/
    (*bits_processed) += BITS_RESERVED_4;
    tvct_channel_info->major_channel_number = RetrieveShortBitsFromSection(section,bits_processed,10);
    tvct_channel_info->minor_channel_number = RetrieveShortBitsFromSection(section,bits_processed,10);
    tvct_channel_info->modulation_mode = RetrieveByteFromSection(section,bits_processed);
    tvct_channel_info->carrier_frequency = RetrieveLongFromSection(section,bits_processed);
    tvct_channel_info->transport_stream_id = RetrieveShortFromSection(section,bits_processed);
    tvct_channel_info->program_number = RetrieveShortFromSection(section,bits_processed);
    /*ETM_Location*/
    tvct_channel_info->channel_flags = RetrieveByteBitsFromSection(section,bits_processed,2);
    /*access controlled*/
    tvct_channel_info->channel_flags |= (RetrieveByteBitsFromSection(section,bits_processed,1) << 2);
    /*hidden*/
    tvct_channel_info->channel_flags |= (RetrieveByteBitsFromSection(section,bits_processed,1) << 3);
    (*bits_processed) += BITS_RESERVED_2;
    /*hide_guide*/
    tvct_channel_info->channel_flags |= (RetrieveByteBitsFromSection(section,bits_processed,1) << 4);
    (*bits_processed) += BITS_RESERVED_3;
    tvct_channel_info->service_type = RetrieveByteBitsFromSection(section,bits_processed,6);
    tvct_channel_info->source_id = RetrieveShortFromSection(section,bits_processed);
    (*bits_processed) += BITS_RESERVED_6;
    /*descriptor_length*/
    chan_info_desc_length = (RetrieveShortBitsFromSection(section,bits_processed,10) << BYTES_TO_BITS);

    return chan_info_desc_length;
}

/*******************************************************************************
 *  Function Name : FindMoreChannels
 *  Description   : Returns if more channels are found in TVCT or not
 *
 *  Parameters    : [in]tvct_chan_idx => Current TVCT channel index parsed
 *                  [in]tvct_header => TVCT channel info read from section
 *  Changes       :
 *  Returns       : OK if more channels are present in TVCT else NOT_OK
 ******************************************************************************/
static STATUS FindMoreChannels(UBYTE tvct_chan_idx,TVCT_SECTION_HEADER *tvct_header)
{
    STATUS status = NOT_OK;

    if((tvct_chan_idx < tvct_header->num_of_tvct_channels)&&
       (tvct_header->rem_section_length >= TVCT_MIN_CHANNEL_INFO_LEN))
    {
        status = OK;
    }

    TVCT_DBG((CORE_SEVERITY_EXIT,INS_FILE_LINE,"FindMoreChannels","Return status: %d",status));

    return status;
}

/*******************************************************************************
 *  Function Name : IsActualTsChannelInfo
 *  Description   : Checks if the channel found belongs to the same TS tuned
 *
 *  Parameters    : [in]ts_id => TS id of the TS tuned to
 *                  [out]tvct_channel_info => TVCT channel info read from section
 *  Changes       :
 *  Returns       : OK If the channel belongs to this TS else NOT_OK is returned
 ******************************************************************************/
static STATUS IsActualTsChannelInfo(USHORT ts_id,TVCT_CHANNEL_INFO *tvct_chan_info)
{
    STATUS status = NOT_OK;

    if(tvct_chan_info->transport_stream_id == ts_id)
    {
        status = OK;
    }
    return status;
}



/*******************************************************************************
 *  Function Name : ProcessTVCTServices
 *  Description   : Finds the services from TVCT and notifies to APP
 *
 *  Parameters    : [in]section => TVCT section
 *                : [in]ts_id => TS Id of the TS tuned to
 *  Changes       : None
 *  Returns       : None
 *
 ******************************************************************************/
void ProcessTVCTServices(UBYTE* section,USHORT ts_id , UBYTE **curr_wr_ptr, UBYTE *end_of_buffer , USHORT *no_of_services )
{
    USHORT bits_processed = 0;
    TVCT_SECTION_HEADER tvct_header;
    TVCT_CHANNEL_INFO tvct_chan_info;
#ifdef CHANNEL_FOUND_EVENT_ROLLBACK
    CHANNEL_INFO channel_info;
#else
    CHANNEL_INFO_EX channel_info;
#endif
    USHORT channel_desc_length;
    UBYTE tvct_chan_idx = 0;
    STATUS status;

    status = ExtractTVCTHeader(section,&bits_processed,&tvct_header);
    if((status == OK)&&(tvct_header.num_of_tvct_channels))
    {
        TVCT_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,
                                  "ProcessTVCTServices","Number of TVCT services: %d",
                                  tvct_header.num_of_tvct_channels));

        channel_info.ch_info.dvb_info_ex.service_ref.original_network_id = TVCT_DUMMY_NETWORK_ID;
        channel_info.ch_info.dvb_info_ex.service_ref.transport_stream_id = ts_id;
        channel_info.type_tag = NETWORK_DVB_EX;

        for(;(FindMoreChannels(tvct_chan_idx,&tvct_header) == OK) && ((*curr_wr_ptr + sizeof(channel_info)) < end_of_buffer);tvct_chan_idx++)
        {
            memset(&tvct_chan_info,0x0,sizeof(tvct_chan_info));

            channel_desc_length = ExtractTVCTChannelInfo(section,&bits_processed,&tvct_chan_info);

            /*Currently ignoring the descriptors found in TVCT*/
            bits_processed += channel_desc_length;
            /*Update the remaining section length*/
            tvct_header.rem_section_length -= (TVCT_MIN_CHANNEL_INFO_LEN + channel_desc_length);

            /*Verify that the channel found really belongs to this TS*/
            status = IsActualTsChannelInfo(ts_id,&tvct_chan_info);
            if(status == OK)
            {
                /*Channel is verified to be of this TS. Post new channel found event to APP*/

                /*Fill channel info details*/
                channel_info.ch_info.dvb_info_ex.service_ref.service_id = tvct_chan_info.program_number;
                channel_info.ch_info.dvb_info_ex.pseudo_channel_no = INVALID_PSEUDO_CHANNEL_NUMBER;
                channel_info.ch_info.dvb_info_ex.service_type = tvct_chan_info.service_type;

                memset(channel_info.ch_info.dvb_info_ex.short_name,0x0,BYTES_DVB_CHANNEL_NAME_LEN);

                ExtractTVCTServiceName(tvct_chan_info.channel_name,channel_info.ch_info.dvb_info_ex.short_name);

                memcpy(*curr_wr_ptr, &channel_info, sizeof(channel_info));
                *curr_wr_ptr += sizeof(channel_info);
                (*no_of_services)++;

                TVCT_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,"ProcessTVCTServices",
                                  "Service id:= %d,type:= %d,name:=%s",
                                  channel_info.ch_info.dvb_info_ex.service_ref.service_id,
                                  channel_info.ch_info.dvb_info_ex.service_type,
                                  channel_info.ch_info.dvb_info_ex.short_name));
            }
        }
    }

    TVCT_DBG((CORE_SEVERITY_EXIT,INS_FILE_LINE,"ProcessTVCTServices","Exit status: %d",status));
}


/*******************************************************************************
 *  Function Name : GetTVCTActualTransportRef
 *  Description   : Gets the transport ref based on TVCT.
 *
 *  Parameters    : [in]xconnection => Xconnection used to tune to this TS
 *                  [out]transport_ref => This holds the TS ref of the tuned TS.
 *  Changes       : None
 *  Returns       : OK/NOT_OK
 ******************************************************************************/
STATUS GetTVCTActualTransportRef(XCONNECTION xconnection, TRANSPORT_REF *transport_ref)
{
  DB_ACCESS_CONTROL access;
  UBYTE *section;
  STATUS status = NOT_OK;
  USHORT bits_processed=0;
  TVCT_SECTION_HEADER tvct_header;

  status = InitTableAccess(&access,&section,TVCT,UNUSED_EXTENSION,xconnection);

  if(status == OK)
  {
    do
    {
      status = ExtractTVCTHeader(section, &bits_processed,&tvct_header);

      if(status == OK)
      {
        transport_ref->transport_stream_id = tvct_header.ts_id;
        transport_ref->original_network_id = TVCT_DUMMY_NETWORK_ID;
        transport_ref->valid = TRUE;
        break;
      }
      status = LocateNextSection(&access, &section);
    }while(status == OK);

    CloseTable(&access);
  }
  return(status);
}


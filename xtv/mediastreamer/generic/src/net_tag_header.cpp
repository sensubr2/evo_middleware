/*****************************************************************************	\
  Copyright (C) 2011  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  \Purpose: NET_TAG_HEADER is header sent over the net which describes the following data chunk. 
            the object corresponds with the DEST_CONTENT_HEADER with additional flags. 
            @note: the data within the NET_TAG_HEADER is always in NET Format.  
    
\*****************************************************************************/

#include <arpa/inet.h>
#include "net_tag_header.hpp"

    
extern "C" 
{
#include <arpa/inet.h>
#include "ms_xdebug.h"
#include "destination.hpp"  
};

using namespace MSCPP;

/* XDEBUG file id - for filtering of debug output for this source file */
XDEBUG_DEFINE_FILE_INFO(E_XDEBUG_MS_NET_TAG_HEADER_FILE_ID, "NET_TAG_HEADER");



/*===========================================================================*/

/*@note initialization list for all members was expected.
        however, since the initialization should be in definished order which changes according
        to the endianess, I have initialized only the sync byte in the initialization list. 
*/
NET_TAG_HEADER::TS_HEADER::TS_HEADER():m_sync_byte(0x47)
{
    m_PID_A			   = 0x8; 
    m_transport_priority	   = 1;
    m_payload_start_indicator      = 0; 
    m_transport_error_indicator    = 0; 
    m_PID_B			   = 0x2; 
    m_continuity_counter	   = 1; 
    m_adaption_field_control       = 0; 
    m_transport_scrambling_control = 0; 
}


/*===========================================================================*/

/*@note: since TS_HEADER has a default constructor , no need for explicit initialization 
         As the fields depend on endianess , I'm not using initialization list. */
NET_TAG_HEADER::NET_TAG_HEADER()
{
    m_is_key_frame = 0; 
    m_is_end_of_key_frame	= 0; 
    m_is_begin_of_key_frame	= 0; 
    m_is_end_of_reverse_block	= 0; 
    m_is_begin_of_reverse_block	= 1; 
    m_is_discontinuity		= 0;
    m_is_end_of_file		= 0;
    m_is_begin_of_file		= 0; 
    m_is_dvb_i_frame            = 0; 
    m_padding_bits              = 0;
    m_i_frame_id		= 0; 
    m_data_length 		= (htonl(0x1200)); 
    m_first_packet_number[0]    = 0;
    m_first_packet_number[1]    = htonl(0x34); 
    m_first_packet_timestamp[0] = 0 ; 
    m_first_packet_timestamp[1] = htonl(0x2333);
    m_last_packet_timestamp[0]  = 0;
    m_last_packet_timestamp[1]  = htonl(0x3456) ; 
    m_sync_num  		= htonl(0x11);
    m_chunk_num 		= htonl(0x22);
    
    m_contains_license_info = 0;
    m_license_info_length = 0;
    
    m_garbage_after = 0u;
    m_garbage_before = 0u;
    
    memset(m_pad1_reservered,0,sizeof(m_pad1_reservered));
    memset(m_pad2_reservered,0,sizeof(m_pad2_reservered));
    
}

/*===========================================================================*/

/*@note: since TS_HEADER has a default constructor , no need for explicit initialization*/
NET_TAG_HEADER::NET_TAG_HEADER(const DEST_CONTENT_HEADER* i_destContentHeader)
{
    m_is_end_of_key_frame       = i_destContentHeader->is_end_of_key_frame ; 
    m_is_begin_of_key_frame     = i_destContentHeader->is_begin_of_key_frame; 
    m_is_end_of_reverse_block   = i_destContentHeader->is_end_of_key_frame; 
    m_is_begin_of_reverse_block = i_destContentHeader->is_begin_of_reverse_block;
    m_is_discontinuity	    	= i_destContentHeader->is_discontinuity ; 
    m_is_end_of_file	    	= i_destContentHeader->is_end_of_file ;
    m_is_begin_of_file	    	= i_destContentHeader->is_begin_of_file;
    m_is_key_frame              = 0;
    m_padding_bits              = 0;
    m_is_dvb_i_frame            = 0;
	    
    m_first_packet_number [0] = htonl(MSUTILS::XI64Hi(&(i_destContentHeader->first_packet_number))) ; 
    m_first_packet_number [1] = htonl(MSUTILS::XI64Low(&(i_destContentHeader->first_packet_number))); 
    
    m_first_packet_timestamp[0] = htonl(MSUTILS::XI64Hi(&(i_destContentHeader->first_packet_time_stamp)));
    m_first_packet_timestamp[1] = htonl(MSUTILS::XI64Low(&(i_destContentHeader->first_packet_time_stamp)));
    m_last_packet_timestamp[0]  = htonl(MSUTILS::XI64Hi(&(i_destContentHeader->last_packet_time_stamp)));
    m_last_packet_timestamp[1]  = htonl(MSUTILS::XI64Low(&(i_destContentHeader->last_packet_time_stamp)));
	m_i_frame_id		= htonl(i_destContentHeader->i_frame_id);
    m_data_length 		= htonl(i_destContentHeader->packet_bytes_data) ;
	m_sync_num			= htonl(i_destContentHeader->sync_number);
	m_chunk_num			= htonl(i_destContentHeader->chunk_number);	  
    m_garbage_before            = htonl(i_destContentHeader->garbage_bytes_before);
    m_garbage_after             = htonl(i_destContentHeader->garbage_bytes_after);
  
            
    if (i_destContentHeader->drm_info.sub_license_info.is_valid == XTRUE)
    {
	m_contains_license_info = 1;
	m_license_info_length = htonl(i_destContentHeader->drm_info.sub_license_info.length);
	/* TODO: erez - add max length check */
	/* TODO: erez - do we care of endianes of raw data? */
	memcpy(m_license_info, i_destContentHeader->drm_info.sub_license_info.info, i_destContentHeader->drm_info.sub_license_info.length);
    }
    else
    {
	m_contains_license_info = 0;
	m_license_info_length = 0x0;
    }
}



/*===========================================================================*/

void NET_TAG_HEADER::ToNetTagHeader(const DEST_CONTENT_HEADER  *i_destContentHeader) 
{
    m_is_end_of_key_frame       = i_destContentHeader->is_end_of_key_frame ; 
    m_is_begin_of_key_frame     = i_destContentHeader->is_begin_of_key_frame; 
    m_is_end_of_reverse_block   = i_destContentHeader->is_end_of_key_frame; 
    m_is_begin_of_reverse_block = i_destContentHeader->is_begin_of_reverse_block;
    m_is_discontinuity	    = i_destContentHeader->is_discontinuity ; 
    m_is_end_of_file	    = i_destContentHeader->is_end_of_file ;
    m_is_begin_of_file	    = i_destContentHeader->is_begin_of_file;
   
    m_first_packet_number [0] = htonl(MSUTILS::XI64Hi(&(i_destContentHeader->first_packet_number))) ; 
    m_first_packet_number [1] = htonl(MSUTILS::XI64Low(&(i_destContentHeader->first_packet_number))); 
    
    m_first_packet_timestamp[0] = htonl(MSUTILS::XI64Hi(&(i_destContentHeader->first_packet_time_stamp)));
    m_first_packet_timestamp[1] = htonl(MSUTILS::XI64Low(&(i_destContentHeader->first_packet_time_stamp)));
    m_last_packet_timestamp[0]  = htonl(MSUTILS::XI64Hi(&(i_destContentHeader->last_packet_time_stamp)));
    m_last_packet_timestamp[1]  = htonl(MSUTILS::XI64Low(&(i_destContentHeader->last_packet_time_stamp)));
	m_i_frame_id			= htonl(i_destContentHeader->i_frame_id);
    m_data_length 		    = htonl(i_destContentHeader->packet_bytes_data) ;
	m_sync_num				= htonl(i_destContentHeader->sync_number);
	m_chunk_num				= htonl(i_destContentHeader->chunk_number);
    m_garbage_before            = htonl(i_destContentHeader->garbage_bytes_before);
    m_garbage_after             = htonl(i_destContentHeader->garbage_bytes_after);
    if (i_destContentHeader->drm_info.sub_license_info.is_valid == XTRUE)
    {
	m_contains_license_info = 1;
	m_license_info_length = htonl(i_destContentHeader->drm_info.sub_license_info.length);
	/* TODO: erez - add max length check */
	/* TODO: erez - do we care of endianes of raw data? */
	memcpy(m_license_info, i_destContentHeader->drm_info.sub_license_info.info, i_destContentHeader->drm_info.sub_license_info.length);
    }
    else
    {
	m_contains_license_info = 0;
	m_license_info_length = 0x0;
    }

}

/*===========================================================================*/
void NET_TAG_HEADER::ToDestContentHeader(DEST_CONTENT_HEADER *i_destContentHeader) const
{
    XDEBUG_DEFINE_FUNC_INFO("ToDestContentHeader");
    
    memset(i_destContentHeader , 0 , sizeof(i_destContentHeader));

    XDEBUG_TRACE1_1("Convert from Tag Header to DCH, data length is %d ",GetDataLength()); 
    
    i_destContentHeader->is_end_of_key_frame       = (XBOOL)(m_is_end_of_key_frame) ;
    i_destContentHeader->is_begin_of_key_frame     = (XBOOL)m_is_begin_of_key_frame ;
    i_destContentHeader->is_end_of_key_frame       = (XBOOL)m_is_end_of_reverse_block    ; 
    i_destContentHeader->is_begin_of_reverse_block = (XBOOL)m_is_begin_of_reverse_block  ;
    i_destContentHeader->is_discontinuity          = (XBOOL)m_is_discontinuity; 
    i_destContentHeader->is_end_of_file 	       = (XBOOL)m_is_end_of_file ;
    i_destContentHeader->is_begin_of_file 	       = (XBOOL)m_is_begin_of_file;
    
    
    XI64SetLong(
	&(i_destContentHeader->first_packet_number),
	ntohl(m_first_packet_number [0]),
	ntohl(m_first_packet_number [1]));
    
    XI64SetLong(
	&(i_destContentHeader->first_packet_time_stamp),
	ntohl(m_first_packet_timestamp [0]),
	ntohl(m_first_packet_timestamp[1]));
    
    
    XI64SetLong(
	&(i_destContentHeader->last_packet_time_stamp),
	ntohl(m_last_packet_timestamp[0]), 
	ntohl(m_last_packet_timestamp[1]));
	
    i_destContentHeader->i_frame_id = ntohl(m_i_frame_id);
    i_destContentHeader->packet_bytes_data = ntohl(m_data_length) ; 
    i_destContentHeader->garbage_bytes_before =    ntohl(m_garbage_before);
    i_destContentHeader->garbage_bytes_after =     ntohl(m_garbage_after);
    i_destContentHeader->sync_number = ntohl(m_sync_num) ;
	i_destContentHeader->chunk_number =ntohl (m_chunk_num);

    if (m_contains_license_info == 1)
    {
	i_destContentHeader->drm_info.sub_license_info.is_valid = XTRUE;
	i_destContentHeader->drm_info.sub_license_info.length = ntohl(m_license_info_length);
	/* TODO: erez - add max length check */
	/* TODO: erez - do we care of endianes of raw data? */
	memcpy(
	    i_destContentHeader->drm_info.sub_license_info.info, 
	    m_license_info, 
	    i_destContentHeader->drm_info.sub_license_info.length);
    }
    else
    {
	i_destContentHeader->drm_info.sub_license_info.is_valid = XFALSE;
	i_destContentHeader->drm_info.sub_license_info.length = 0x0;
    }

}


/*===========================================================================*/
void NET_TAG_HEADER::SetSyncNum(const int i_sync_num)
{
    m_sync_num = htonl(i_sync_num); 
}
/*===========================================================================*/

inline int NET_TAG_HEADER::GetDataLength()const
{
    return ntohl(m_data_length); 
}
/*===========================================================================*/

#ifdef USE_TAG_HEADER_DEBUG_PRINT

/*===========================================================================*/

/*===========================================================================*/

void NET_TAG_HEADER::PrintTagHeader()const
{
    XDEBUG_DEFINE_FUNC_INFO("PrintTagHeader");
    int 	PID = m_ts_header.RetrievePid(m_ts_header.m_PID_A,m_ts_header.m_PID_B);
    XDEBUG_TRACE1_0("------------------TS HEADER --------------- ");
    XDEBUG_TRACE1_1("sync byte                   : %#d",m_ts_header.m_sync_byte); 
    XDEBUG_TRACE1_1("transport_error_indicator   : %d",(int)m_ts_header.m_transport_error_indicator); 
    XDEBUG_TRACE1_1("payload_start_indicator     : %d",(int)m_ts_header.m_payload_start_indicator); 
    XDEBUG_TRACE1_1("m_transport_priority        : %d",(int)m_ts_header.m_transport_priority); 
    XDEBUG_TRACE1_1("PID                         : %#d",PID); 
    XDEBUG_TRACE1_1("continuity_counter          : %d",(int)m_ts_header.m_continuity_counter); 
    XDEBUG_TRACE1_1("transport_scrambling_control: %d",(int)m_ts_header.m_transport_scrambling_control); 
    XDEBUG_TRACE1_1("transport_error_indicator   : %d",(int)m_ts_header.m_adaption_field_control); 
    XDEBUG_TRACE1_0("-------------------------------------------"); 
    
    XDEBUG_TRACE1_0("------------------TAG HEADER --------------"); 
    XDEBUG_TRACE1_1("is_key_frame                : %d ",(int)m_is_key_frame); 
    XDEBUG_TRACE1_1("is_end_of_key_frame         : %d ",(int)m_is_end_of_key_frame); 
    XDEBUG_TRACE1_1("is_begin_of_key_frame       : %d ",(int)m_is_begin_of_key_frame); 
    XDEBUG_TRACE1_1("is_end_of_reverse_block     : %d ",(int)m_is_end_of_reverse_block); 
    XDEBUG_TRACE1_1("is_begin_of_reverse_block   : %d ",(int)m_is_begin_of_reverse_block); 
    XDEBUG_TRACE1_1("is_discontinuity            : %d ",(int)m_is_discontinuity); 
    XDEBUG_TRACE1_1("is_end_of_file              : %d ",(int)m_is_end_of_file); 
    XDEBUG_TRACE1_1("is_begin_of_file            : %d ",(int)m_is_begin_of_file); 
    XDEBUG_TRACE1_1("m_i_frame_id                : %d ", ntohl(m_i_frame_id)); 
    XDEBUG_TRACE1_1("m_garbage_before            : %d ", ntohl(m_garbage_before));    
    XDEBUG_TRACE1_1("m_data_length               : %d ", ntohl(m_data_length)); 
    XDEBUG_TRACE1_1("m_garbage_after             : %d ", ntohl(m_garbage_after)); 
    XDEBUG_TRACE1_2("m_first_packet_number       :(%d,%d) ", m_first_packet_number[0], ntohl(m_first_packet_number[1])); 
    XDEBUG_TRACE1_2("m_first_packet_timestamp    :(%d,%d) ", m_first_packet_timestamp[0], ntohl(m_first_packet_timestamp[1]));
    XDEBUG_TRACE1_2("m_last_packet_timestamp     :(%d,%d) ", m_last_packet_timestamp[0], ntohl(m_last_packet_timestamp[1])); 
 
    XDEBUG_TRACE1_1("command_sync_num            : %d ",ntohl(m_sync_num)); 
    XDEBUG_TRACE1_1("chunk_header_num            : %d ", ntohl(m_chunk_num)); 
    XDEBUG_TRACE1_1("is_dvb_i_frame              : %d ",(int)m_is_dvb_i_frame); 
    XDEBUG_TRACE1_1("contains_license_info       : %d ",(int)m_contains_license_info); 
    XDEBUG_TRACE1_1("license_info_length         : %d ", ntohl(m_license_info_length)); 
    XDEBUG_TRACE1_0("-------------------------------------------"); 
    if (PID < 0)
    {
	XDEBUG_WARN1_0("print to avoid warning");
    }
}

inline int NET_TAG_HEADER::TS_HEADER::RetrievePid(const unsigned char &high_pid, 
						  const unsigned char &low_pid)const 
{
    return  (((high_pid << 8) & 0xFF00)) | (low_pid )  ;  
}


#endif /* USE_TAG_HEADER_DEBUG_PRINT */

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

#ifndef _NET_TAG_HEADER_HPP_
#define _NET_TAG_HEADER_HPP_

/*****************************************************************************	\
  	\Include files
\*****************************************************************************/

#ifdef __cplusplus
extern "C" 
{
#endif
#include "ms_xdebug.h"
   /* includes of c header files */ 
#include <netinet/in.h>
#include <stdint.h>
#include <string.h> 		/* for memset */
#include <stdio.h>
/*@note: we dont' forward declare the dest content header as it is included by the user of this object. */
#include "ms_utils.hpp"

#ifdef __cplusplus
}
#endif

/* printing functions are not compiled in non_debug version */
#if (XDEBUG_CONFIG_COMPILE_LEVEL > XDEBUG_LEVEL_NONE) 
#define USE_TAG_HEADER_DEBUG_PRINT
#endif /* (XDEBUG_CONFIG_COMPILE_LEVEL > XDEBUG_LEVEL_NONE) */ 

/* includes of cpp header files */

/*****************************************************************************	\
  \Definitions
\*****************************************************************************/
/****************************************************************************	\
  \Class
\*****************************************************************************/
#ifdef __cplusplus
namespace MSCPP
{
    
    class NET_TAG_HEADER  {
    public:
 	/*************        DEFINTIONS         *************/
	

	
	/** 
	 * @brief Ctor , will build internal TS_HEADER. open question , @tbd where the PID is defined. ?  
	 *
	 * @temporal synchronous , immediate 
	 */
	NET_TAG_HEADER();
	
	/** 
	 * @brief  Ctor which  receives DestContentHeader and copied to our header in network format
	 * 
	 * @param i_destContentHeader destination header
	 * 
	 * @temporal synchronous , immediate
	 */
	NET_TAG_HEADER(const DEST_CONTENT_HEADER* i_destContentHeader); 
	/** 
	 * @brief Dtor of the object. 
	 * 
	 * @temporal synchronous , immediate
	 * @note: virtual destructor is not allowed as it will 
	 *        be send as part of the data and change the structure size. 
	 */
	~NET_TAG_HEADER() {}	
	
	/** 
	 * @brief build tag header from a given DEST_CONTENT_HEADER.
	 * 
	 * @param i_destContentHeader destination header
	 * 
	 * @temporal synchronous, immediate 
	 */
	void ToNetTagHeader(const DEST_CONTENT_HEADER *i_destContentHeader) ; 
	
	/** 
	 * @brief builds DEST_CONTENT_HEADER from tag header. 
	 *        @note: the members will be kept in network format 
	 * 
	 * @param o_destContentHeader output paramter of DEST_CONTENT_HEADER
	 * 
	 * @temporal synchronous , immediate
	 */

	void ToDestContentHeader (DEST_CONTENT_HEADER* o_destContentHeader)const ; 
	
	/*Increment internal sync number to be used on the next chunk. */
	/** 
	 * @brief sync number is sent on each TAG_HEADER but can increase due to some 
	 *        command sent between two chunks of data. 
	 * @param i_sync_num the new sync number
	 * 
	 * @temporal synchronous, immediate 
	 * @note     should we have setSyncNum instead of Inc sync num ? (e.g. the server 
	 *           sends three commands with no data between the commnds...
	 */
	void SetSyncNum(const int i_sync_num); 

	
	/** 
	 * @brief retrieves the data length field
	 * 
	 * @temporal synchronous, immediate 
	 */
	int GetDataLength()const ; 
	
	static const int LICENSE_INFO_MAX_SIZE = 64;
	
#ifdef  USE_TAG_HEADER_DEBUG_PRINT
	void PrintTagHeader()const ;
#endif
 
   private: 
	/* explicit nontcopyable in order to avoid virtual. see MSCQ1098052 */
	NET_TAG_HEADER (const NET_TAG_HEADER &);
	NET_TAG_HEADER & operator = (const NET_TAG_HEADER &);
	/*************        DEFINTIONS         *************/
	
	/* define TS_HEADER. TS_HEADER should always be const 
	   except for its continuity counter */
	class TS_HEADER  
	{
	public:
	    
            /** 
	     * @brief Ctor of TS header class
	     * 
	     * @temporal synchronous/asynchronous 
	     */

	    TS_HEADER() ; 

#ifdef USE_TAG_HEADER_DEBUG_PRINT

	    friend class NET_TAG_HEADER; 
	    /** 
	     * @brief Utility function to print TS header. retrieve the pids 
	     * 
	     * @param high_pid high part of the PID (5 bits) 
	     * @param low_pid  low part of the PID (8 bits) 
	     * 
	     * @return pid in int format
	     * 
	     * @temporal synchronous, immediate/long 
	     */
	    int RetrievePid(const unsigned char &high_pid, 
			    const unsigned char &low_pid)const ; 

#endif

	private:
	    /* explicit nontcopyable in order to avoid virtual. see MSCQ1098052 */
	    TS_HEADER (const TS_HEADER &);
	    TS_HEADER & operator = (const TS_HEADER &);

	    /* 0x47 always.*/
	    uint8_t m_sync_byte ;
	    
#if defined(MS_LITTLE_ENDIAN)
	    unsigned char 		m_PID_A:5;
	    unsigned char 		m_transport_priority:1;
	    unsigned char 		m_payload_start_indicator:1;
	    unsigned char 		m_transport_error_indicator:1;
#elif defined(MS_BIG_ENDIAN)
	    unsigned char 		m_transport_error_indicator:1;
	    unsigned char 		m_payload_start_indicator:1;
	    unsigned char 		m_transport_priority:1;
	    unsigned char 		m_PID_A:5;
#endif
	    unsigned char 		m_PID_B ;
#if defined(MS_LITTLE_ENDIAN)
	    mutable unsigned char 	m_continuity_counter:4;
	    unsigned char 		m_adaption_field_control:2;
	    unsigned char 		m_transport_scrambling_control:2;
#elif defined (MS_BIG_ENDIAN)
	    unsigned char 		m_transport_scrambling_control:2;
	    unsigned char 		m_adaption_field_control:2;
	    mutable unsigned char 	m_continuity_counter:4;  
#endif
	} ; /* end of TS_HEADER*/

	/************          MEMBERS           *************/

	/* transport stream header is always the same except for the continuity counter
	  m_ts_header is aligned to 4 bytes. no additional padding is required. */
	const TS_HEADER 	m_ts_header;
	
	/* data memebers of TAG_HEADER */
	/* @note: bit section is aligned to 2 bytes. */
#if defined(MS_LITTLE_ENDIAN)
	unsigned char 	m_contains_license_info:1; /* is the net_tag_header contains a DRM license info (WP1823) */
	unsigned char 	m_is_key_frame:1;	
	unsigned char 	m_is_end_of_key_frame:1;
	unsigned char 	m_is_begin_of_key_frame:1;
	unsigned char 	m_is_end_of_reverse_block:1;
	unsigned char 	m_is_begin_of_reverse_block:1;
	unsigned char 	m_is_discontinuity:1;
	unsigned char 	m_is_end_of_file:1;
	unsigned char 	m_is_begin_of_file:1;
	unsigned char 	m_is_dvb_i_frame:1;
	unsigned char   m_padding_bits:6 ;   /* pad to 16 bits. */
	/* @note: pad 1  section together with the bit structure aligns to 4 bytes.*/
	unsigned char   m_pad1_reservered[2]; /* pad to 32 bits. */
#elif defined (MS_BIG_ENDIAN)
	/* @note: pad 1  section together with the bit structure aligns to 4 bytes.*/
	unsigned char   m_pad1_reservered[2]; /* pad to 32 bits. */
	unsigned char   m_padding_bits:6 ;  /* pad to 16 bits. */
	unsigned char 	m_is_dvb_i_frame:1;
	unsigned char 	m_is_begin_of_file:1;
	unsigned char 	m_is_end_of_file:1;
	unsigned char 	m_is_discontinuity:1;
	unsigned char 	m_is_begin_of_reverse_block:1;
	unsigned char 	m_is_end_of_reverse_block:1;
	unsigned char 	m_is_begin_of_key_frame:1;
	unsigned char 	m_is_end_of_key_frame:1;
	unsigned char 	m_is_key_frame:1;	/* is the speed to be treated as key frame mode */
	unsigned char 	m_contains_license_info:1; /* is the net_tag_header contains a DRM license info (WP1823) */
#endif

	/* @note: data part size is 40 bytes length */
	uint32_t    	m_first_packet_number[2];	
	uint32_t    	m_first_packet_timestamp[2];
	uint32_t    	m_last_packet_timestamp[2];
	uint32_t    	m_i_frame_id;
	uint32_t        m_garbage_before;
	uint32_t    	m_data_length;
	uint32_t        m_garbage_after;
	uint32_t        m_sync_num;
	uint32_t        m_chunk_num;
	uint32_t        m_license_info_length;
	uint8_t         m_license_info[LICENSE_INFO_MAX_SIZE]; /* LICENSE_INFO_MAX_SIZE == 64 */
	/*@note  ts header is 4 bytes, the bit strucutre is 4, all the rest are 116 bytes
	  need to have 188 bytes , so pad rest 64 bytes*/
	unsigned char   m_pad2_reservered[64]; 
	
    };  /*class NET_TAG_HEADER*/

};
#endif /*__cplusplus*/
#endif 				/*_NET_TAG_HEADER_HPP*/

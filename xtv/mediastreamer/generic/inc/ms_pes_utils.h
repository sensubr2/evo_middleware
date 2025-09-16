
/* 
   Copyright (c) NDS Limited 2005 
   P R O P R I E T A R Y  & C O N F I D E N T I A L 
   The copyright of this code and related documentation together with 
   any other associated intellectual property rights are vested in 
   NDS Limited and may not be used except in accordance with the terms 
   of the licence that you have entered into with NDS Limited. 
   Use of this material without an express licence from NDS Limited 
   shall be an infringement of copyright and any other intellectual 
   property rights that may be incorporated with this material. 
*/

/** @addtogroup ms_pes_utils ms_pes_utils
 * @{
 */
/**
 * 
 * @file   ms_pes_utils.h
 * @author Amiel Fisher
 * @date   Wed Sep 26 22:20:24 2012
 * 
 * @brief  
 * 
 * 
 * <b>Module's FSM:</b> 
 * 
 *  \htmlonly <a href="../../low_level_design/ms_pes_utils.mdl"> Link to FSM diagram </a> \endhtmlonly
 */


/*****************************************************************************/
/* @}                                                                        */
/* End of Public Functions                                                   */
/*****************************************************************************/


/** @} end addtogroup ms_pes_utils
 */

/*****************************************************************************\
 \Include files								    
 \*****************************************************************************/

/* system include files */

/* project include files */
#include "ms_types.h"
#include "ms_port.h"
#include "ms_utils.hpp"

/***************************************************************************** \
\Definitions								    
\*****************************************************************************/

/**
 * @brief Number of bytes from the raw frame that is allowed to go into a single PES packet.
 */
#define MAX_BYTES_IN_PES_PACKET (65536 - 512) /* this is an arbitrary decision expected to cover all possible additions. 512 seems like a lucky number. */

#define MAX_BYTES_IN_SUBTITLE_PES_PACKET (16 * 1024) /* Subtitle PES size is set to max 16K to avoid PES transfer issues */

#define MIN_PES_PACKET (0x1000) /* arbitrarily set minimum PES packet we want to set to 4KB */

#define UNACCOUNTED_FOR_PES_BYTES    (6) /* bytes before and including pes length */


/**
 * @brief Template types for PES headers
 */
typedef enum _PES_PREFIX_TYPE
{
    E_PES_PREFIX_TYPE_INVALID = 0,
    E_PES_PREFIX_TYPE_BASIC_NO_PTS,
    E_PES_PREFIX_TYPE_BASIC_WITH_PTS,
    E_PES_PREFIX_TYPE_VC1_SPMP_SEQUENCE_WITH_PTS,
    E_PES_PREFIX_TYPE_VC1_SPMP_PICTURE_WITH_PTS,
    E_PES_PREFIX_TYPE_VC1_SPMP_PICTURE_NO_PTS,
    E_PES_PREFIX_TYPE_LAST
} PES_PREFIX_TYPE;

/**
 * @brief Representation of a PES Header
 */
typedef struct _PES_PREFIX
{
    PES_PREFIX_TYPE    type;
    int                size;
    unsigned char      * const buffer;
}PES_PREFIX;

/* a struct to be used by a client of this module to describe the content of a PES packet */
typedef struct _PES_CONTENT_DESCRIPTION
{
    MS_COMPONENT_TYPE  	 stream_type; /* A/V/S */
    XULONG  		 data_length;
    XBOOL  		 is_VC1; /* indivcate weather the content is in VC1 codec */
    XBOOL  		 should_add_vc1_sequence_header; /* may used if the content is in VC1 codec */
    XULONG 		 extra_data_length;              /* some extra data to be added to the pes header in some cases*/
    char   		*p_extra_data ;
    XULONG               video_height;
    XULONG               video_width;
    XBOOL              is_secure;
}PES_CONTENT_DESCRIPTION;


/*****************************************************************************/
/** @name Public Functions                                                   */
/* @{                                                                        */
/*****************************************************************************/

/** 
 * @brief Receive a frame and a position in that frame, prepare a formatted PES prefix to match this packet,
 * and optionally (according to the do_calc_length parameter) decide how much of that frame will be packed 
 * inside the next single PES packet.
 * If do_calc_length is TRUE, this function will determine how much of the frame will be copied into the 
 * PES packet, return this size in p_num_bytes_in_packet and set the length in the PES header.
 * If do_calc_length is FALSE, the function will only format the rest of the PES header and leave the length
 * unformatted. 
 *
 * @note the reason for chopping the frame is that PES header length field has 16 bits.
 *       Hence, the size of each PES packet is limitted to less than 64K.
 * 
 * @param[in]  p_request           Request which is currently being processed
 *
 * @param[in]  p_frame             The frame received from AVCU which is to be wrapped (entirely or partialy) 
 *                                 in the next single PES packet.
 *
 * @param[in]  position_in_frame   Position in bytes to the beginning of the part of the frame 
 *                                 that should be wrapped in the next single packet. 
 *                                 This field shall only be non-zero if the frame is bigger than the maximal 
 *                                 PES pacekt size and part of it was already wrapped in previous PES packets.                                  
 *
 * @param[in] do_calc_length       if TRUE, the pes header's length will be updated and p_num_bytes_in_packet will
 *                                 be calculated. Else, the pes header's length will not be formatted and 
 *                                 p_num_bytes_in_packet will not return a valid value.
 *
 * @param[in]  is_first_frame      Indicates whether this is the first frame processed for the current stream 
 *                                 in this response. 
 * 
 * @param[in]  max_bytes           Maximum number of bytes allowed to be written in current PES packet. 
 *                                 Derived from bytes left in buffer. Relevant only of do_calc_length is TRUE.
 *
 * @param[out] p_num_bytes_in_packet If do_calc_length, returns the number of raw bytes from the frame which 
 *                                 is to be placed in this PES packet. If do_calc_length is XFALSE, this pointer
 *                                 may be NULL.
 *
 * @return Pointer to a PES PREFIX
 * 
 * @temporal synchronous, immediate
 */



/** 
 * @brief Prepare a formatted PES prefix to match this packet.
 *  if p_num_bytes_in_packet is noy null, decide how much of the given data will be packed inside the next single PES packet
 *  return this size in p_num_bytes_in_packet and set the length in the PES header.
 *
 * @note the reason for chopping the frame is that PES header length field has 16 bits.
 *       Hence, the size of each PES packet is limitted to less than 64K.
 * 
 * @param p_content_description contains description of the data ot build PES header for
 * @param pts the PTS to be included in the PES header. if the MSB of the given PTS is 1 than the PTS is invalid. this signal the function to not add PTS to the pes header
 * @param is_start_of_frame indicate if this is start of franme or not. important for VC1 case
 * @param is_first_frame      Indicates whether this is the first frame processed for the current stream 
 *                                 in this response. 
 * 
 * @param  max_bytes           if p_num_bytes_in_packet is not null, use this value for Maximum number of bytes allowed to be written in current PES packet. 
 *                             can be derived from bytes left in buffer.
 *
 * @param[out] p_num_bytes_in_packet if not null Returns the number of raw bytes from the frame which 
 *                                 is to be placed in this PES packet.
 * 
 * @return 
 * 
 * @temporal synchronous/asynchronous, immediate/long 
 * @sa 
 */
PUBFUNC PES_PREFIX* PES_UTILS_GetHeader(PES_CONTENT_DESCRIPTION   *p_content_description,
					int64_t                    pts,
					XBOOL                      is_pts_needed,
					XBOOL                      is_start_of_frame,					 
					XBOOL                      is_first_frame,
					int                        max_bytes,
					int                        *p_num_bytes_in_packet);

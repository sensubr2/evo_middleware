/*****************************************************************************\
  Copyright (C) 2004  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  \Purpose:

  ===========================================================================
  VSS file:    $Workfile: $    $Revision: $
  VSS last change:    $Author: $    $Date: $    $Modtime: $

\*****************************************************************************/

#include "destination.hpp"

using namespace MSCPP;

DEST_CONTENT_HEADER::DEST_CONTENT_HEADER()
    :
    garbage_bytes_before(0),
    is_begin_of_file(XFALSE),
    is_discontinuity(XFALSE),
    ssrc(0),
    first_packet_number(ms_zero64),
    first_packet_time_stamp(ms_zero64),
    offset_into_first_packet(0),
    packet_bytes_data(0),
    last_packet_time_stamp(ms_zero64),
    is_begin_of_reverse_block(XFALSE),
    is_end_of_reverse_block(XFALSE),
    is_begin_of_key_frame(XFALSE),
    is_end_of_key_frame(XFALSE),
    is_dvb_i_frame(XFALSE),
    i_frame_id(0),
    garbage_bytes_after(0),
    is_end_of_file(XFALSE),
    p_packet(NULL),
    no_of_packet(0),
    p_src(NULL),
    num_bytes(0),
    p_src_aux(NULL),
    num_bytes_aux(0),
    sync_number(INITIAL_COMMAND_SYNC_NUMBER),
    chunk_number(0),
    do_not_write_last_lcm(XFALSE),
    is_virtual_boundary_reached(XFALSE),
    encoded_PTS(ms_invalid_pts),
    decoded_PTS(ms_zero64),
    is_pts_same(XFALSE),
    is_end_of_chunk(XFALSE),
    is_transcode_discontinuity(XFALSE),
    is_secure(XFALSE)
{
    space_required_info.is_additional_space_required = XFALSE;
    space_required_info.total_num_bytes_required = 0;

    pes_data_info.is_pes_header_needed = XFALSE;
    pes_data_info.is_pts_needed_in_pes_header = XFALSE;
    pes_data_info.is_VC1 = XFALSE;
    pes_data_info.should_add_vc1_sequence_header = XFALSE;
    pes_data_info.extra_data_length = 0;
    pes_data_info.p_extra_data = NULL;
    pes_data_info.video_height = 0;
    pes_data_info.video_width = 0;
    pes_data_info.is_start_of_frame = XFALSE;
    pes_data_info.is_first_frame = XFALSE;

    in_band_command.type = DEST_IN_BAND_CMD_TYPE_INVALID;
    in_band_command.time_bitmask = DEST_IN_BAND_CMD_ACTION_TIME_INVALID;

    drm_info.sub_license_info.is_valid = XFALSE;

    drm_info.raw_license_info.is_valid = XFALSE;
  
	drm_info.iv_info.is_valid = XFALSE;
	
}


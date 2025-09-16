 /*****************************************************************************\
  Copyright (C) 2003  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  \Implementation details:

  ===========================================================================
  VSS file:    $Workfile: $    $Revision: $
  VSS last change:    $Author: $    $Date: $    $Modtime: $

\*****************************************************************************/

/* #undef XDEBUG_CONFIG_COMPILE_LEVEL */
/* #define XDEBUG_CONFIG_COMPILE_LEVEL 7 */

#define PRINT_I_FRAME_PARAMS 1 /*
				 if set to 1 - for each I-frame being read
				 the positioner will print its location
				 and size in trace level 1.
				 Normally this is printed at trace level 3
			       */

/*
   See display_chunk.c for info about this workaround.

   In order to inject EOS packet, the positioner will read one more
   packet for each I-frame and the dislay chunk will overwite this
   packet with the contents of EOS packet

   When Broadcom implements inject discontinuity, we can remove this
   workaround

  To enable this feature either uncomment the define below or enable it
  from src.mk
*/
/* #define MS_INJECTS_MPEG4_EOS_PACKET */


/*****************************************************************************\
  \Include files
\*****************************************************************************/

/* system include files */
#include <string.h> /* for memset */
#include <stddef.h> /* for offsetof */

extern "C" {
/* project include files */
#include "ms_xdebug.h"
#include "ms_types.h"
#include "graphs.h"
#include "mdi_server.h"
#include "config_mgr.h"
} // extern "C"

#include "item.hpp"
#include "filter.hpp"
#include "srcpull.hpp"
#include "destpull.hpp"
#include "positioner.hpp"
#include "ms_common.hpp"

using namespace MSCPP;

/*****************************************************************************\
  \Definitions
\*****************************************************************************/

/* XDEBUG file id - for filtering of debug output for this source file */
XDEBUG_DEFINE_FILE_INFO(E_XDEBUG_MS_POSITIONER_FILE_ID, "POSITIONER");

/*
  defines the number of I-frames to skip before starting trick modes.
  Currently it is set to 1, since we currently see a frame on the screen
  and want to skip the next one (Otherwise the first I-frame may be the
  same frame or very close the last frame the user saw)
*/
#define FIRST_SKIP 1

/* converts the give size in packets, to size in mega bits */
#define CONVERT_PACKET_TO_MBITS(num_packets) \
      ((num_packets*m_p_item->GetPacketSize()*8)/(1024*1024))

/* returns true if in IFRAME TM  (forward or reverse) */
#define IS_I_FRAME_TM(pb_mode) \
      (((pb_mode) == E_PB_MODE_I_FRAMES_FORWARD) || \
       ((pb_mode) == E_PB_MODE_I_FRAMES_REVERSE))

/*****************************************************************************\
  \Constants
\*****************************************************************************/

/* XI64 constant which the positioner uses are defined by MS Utils */
extern XI64 ms_zero64;
extern XI64 ms_minus_one64;
extern unsigned long ms_max_ulong;

/*****************************************************************************\
  \Globals loaded from config manager
\*****************************************************************************/

XULONG POSITIONER_FILTER::NumMDIEntriesToRequest;
XLONG POSITIONER_FILTER::MaxEstimationOfIFrame;
XULONG POSITIONER_FILTER::MaxDiffBetweenFileSizeAndMdiInfo ;
XLONG POSITIONER_FILTER::Mpeg2GopSizeInMilli;
XLONG POSITIONER_FILTER::GlockSizeInMillis;
XLONG POSITIONER_FILTER::StreamBitRateRefreshTimeout;
XLONG POSITIONER_FILTER::SmoothRewindMaxGopsInjection;

/*****************************************************************************\
  \Public Methods
\*****************************************************************************/

/*===========================================================================*/
MS_STATUS POSITIONER_FILTER::Init(void)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("POSITIONER_Init");

    MS_STATUS status = MS_STATUS_OK;

    XDEBUG_TRACE3_0("");

    /* load globals from the configuration manager and return the result */
    status = LoadConfiguration();
    MS_XERR_AB(status == MS_STATUS_OK);

    /* register job handlers */
    ITEM::RegisterFilterJobHandler(MS_JOB_ID_DETERMINE_STREAM_BITRATE,
				  E_MS_FILTER_TYPE_POSITIONER,
				  HandleDetermineStreamBitrateJob);

XDEBUG_EXIT_POINT:
    return status;
}

/*===========================================================================*/
void POSITIONER_FILTER::Term(void)
{
}

/*===========================================================================*/
MS_STATUS POSITIONER_FILTER::DeclareMemory(int num_instances)
{
    /* This filter has no additional allocations */
    return MS_STATUS_OK;
}

/*---------------------------------------------------------------------------*/
MS_STATUS POSITIONER_FILTER::LoadConfiguration()
/*!<
  \Description: Load global params from the configuration manager and perform
  sanity checks.
  \Parameters: none
  \Returns: MS_STATUS_OK, MS_STATUS_ERROR
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("LoadConfiguration");

    MS_STATUS ms_status;
    XLONG signed_num_entries;
    XLONG mpeg2_i_frame_chunk_in_gop_percent;
    XLONG signed_max_diff_between_file_size_and_mdi_info;

    /* Load NumMDIEntriesToRequest */
    ms_status = CONFIG_MGR_GetValueSignedInt32("NumMDIEntriesToRequest",
					       &signed_num_entries);
    MS_XERR_AB(ms_status == MS_STATUS_OK);

    /* make sure it can be cast to unsigned */
    MS_ASSERT(signed_num_entries >= 0);

    /* cast it to unsigned */
    NumMDIEntriesToRequest = (XULONG)signed_num_entries;

    /*
       value must be larger than 1 and must not be larger than
       the array containing the entires
    */
    MS_ASSERT((NumMDIEntriesToRequest > 0) &&
	      (NumMDIEntriesToRequest <= MAX_ENTRIES_ARRAY_LENGTH));

    /* Load MaxEstimationOfIFrame */
    ms_status = CONFIG_MGR_GetValueSignedInt32("MaxEstimationOfIFrame",
					       &MaxEstimationOfIFrame);
    MS_XERR_AB(ms_status == MS_STATUS_OK);
    /* Max estimation of I-frame length in packet - should not be too large */
    MS_ASSERT((MaxEstimationOfIFrame > 0) &&
	      (MaxEstimationOfIFrame <= (4096*2)));

    /* Load Mpeg2GopSizeInMilli */
    /* Note: we don't need here the gops size for mpeg4, as we should not need
       the GOP size in indexed IFrame TMs. We need it only for smooth rewind and
       non-indexed IFrames */
    ms_status = CONFIG_MGR_GetValueSignedInt32("Mpeg2GopSizeInMilli",
					       &Mpeg2GopSizeInMilli);
    MS_XERR_AB(ms_status == MS_STATUS_OK);
    MS_ASSERT(Mpeg2GopSizeInMilli > 0);

    /* Load Mpeg2IFrameChunkInGopPercent to a local variable */
    ms_status = CONFIG_MGR_GetValueSignedInt32("Mpeg2IFrameChunkInGopPercent",
					       &mpeg2_i_frame_chunk_in_gop_percent);
    MS_XERR_AB(ms_status == MS_STATUS_OK);

    /* Load MaxDiffBetweenFileSizeAndMdiInfo to a local variable */
    ms_status = CONFIG_MGR_GetValueSignedInt32("MaxDiffBetweenFileSizeAndMdiInfo",
					       &signed_max_diff_between_file_size_and_mdi_info);
    MS_XERR_AB(ms_status == MS_STATUS_OK);
    MS_ASSERT(signed_max_diff_between_file_size_and_mdi_info > 0);

    /* cast it to unsigned */
   MaxDiffBetweenFileSizeAndMdiInfo = (XULONG)signed_max_diff_between_file_size_and_mdi_info;

    /* Load StreamBitRateRefreshTimeout */
    ms_status = CONFIG_MGR_GetValueSignedInt32("StreamBitRateRefreshTimeout",
					       &StreamBitRateRefreshTimeout );
    MS_XERR_AB(ms_status == MS_STATUS_OK);
    MS_ASSERT( StreamBitRateRefreshTimeout > 0);



#if defined(MS_INJECTS_MPEG4_EOS_PACKET)
    /*
      without Broadcoms inject discontinuity we would have to feed
      much more data during MPEG2 I frame trick modes
    */
    mpeg2_i_frame_chunk_in_gop_percent = 300;
#endif

    /*
       calculate GlockSizeInMillis
       Glock is a block of data that necessarily contain at least 1 IFrame.
       In non-indexed IFrame TMs (mpeg2) this is what is injected to demux
       instead of an exact IFrame.
       It is calculated according to the estimated GOP size (may be different
       according to the project), mutiplied by the percentage of GOP
       that we want to read for each MPEG2 I-frame chunk.
       typical: if GOP is 0.5 seconds long and precentage is set to 150% then
       Glock will be 750 millisecond.
    */
    GlockSizeInMillis =
	((Mpeg2GopSizeInMilli * mpeg2_i_frame_chunk_in_gop_percent) / 100);

    /* Load the maximum gops to inject between 2 reverse_discontinuity */
    ms_status = CONFIG_MGR_GetValueSignedInt32("SmoothRewindMaxGopsInjection",
					       &SmoothRewindMaxGopsInjection);
    MS_XERR_AB(ms_status == MS_STATUS_OK);
    /* net injection in smooth rewind has to be 1 GOP. Since no indexing - 2 GOPS are
       required to be injected. Note: if overlap is needed by drivers, has to be
       even larger [e.g. - for 1 GOP overlap, minimum of 4 GOPS] */
    MS_ASSERT(SmoothRewindMaxGopsInjection > 2);

XDEBUG_EXIT_POINT:
    return ms_status;
}



/*===========================================================================*/
POSITIONER_FILTER::POSITIONER_FILTER(_in_ ITEM                     *p_item) :
    MS_FILTER(p_item)
{
    XDEBUG_DEFINE_FUNC_INFO("POSITIONER_Construct");

    XDEBUG_TRACE3_0("");

    /* construct super classes */
    m_type = E_MS_FILTER_TYPE_POSITIONER;

    /* Set current strategy to invalid */
    m_config_params.mode = E_PB_MODE_INVALID;

    /* Reading fsm starts in IDLE state */
    m_reading_fsm_state = E_POS_READING_ST_IDLE;

    /* Set the positioning info fsm to idle */
    m_trick_fsm_state 	  = E_POS_TRICK_ST_IDLE;
    m_bitrate_monitor_state = E_BITRATE_MONITOR_IDLE;
    /* store pointer to item */
    m_p_item = p_item;

    /* the mdi entries are not valid until the array is filled by MDI */
    m_trick_info.num_entries = 0;
    m_trick_info.num_entries_in_other_direction = 0;
    m_trick_info.next_pos_trick_status = E_TRICK_STATUS_NOT_READY;
    m_trick_info.is_i_frame_indexing = XTRUE;
    m_upper_boundary.is_set = XFALSE ;
    m_lower_boundary.is_set = XFALSE ;

    m_has_skipped = XFALSE;
    m_pending_read_info.p_dest = NULL;
    m_pending_read_info.num_bytes = 0;
    m_pending_read_info.max_bytes = 0;
    m_pending_read_info.max_bytes_aux = 0;
    m_pending_read_info.p_dest_aux = NULL;


    m_trick_info.is_last_skip = XFALSE;
    m_trick_info.is_entry_by_time = XFALSE;
    m_trick_info.is_valid = XFALSE;
    m_trick_info.made_last_skip = XFALSE;
    m_trick_info.are_next_entries = XFALSE;
    m_trick_info.next_pos_length = 0;
    m_trick_info.num_skips = FIRST_SKIP;

    m_mdi_reached_eof = XFALSE;
    m_offset_into_first_packet = 0;
    m_dest_required_alignment = 0;
    m_stream_bitrate_query_timeout = StreamBitRateRefreshTimeout;

    m_bytes_till_trick_skip = 0;
    m_mdi_time_based_i_frames_bof = XFALSE;
    m_p_attached_dest = (MS_DEST_PULL*)XNULL;
    m_p_attached_src = (MS_SRC_PULL*)XNULL;
    m_mdi_time_based_i_frames_eof = XFALSE;
    m_mdi_reached_bof = XFALSE;

    m_bitrate_monitor_timer.Construct(
	BitrateMonitorTimerTickEvent,
	this);
}

/*===========================================================================*/
POSITIONER_FILTER::~POSITIONER_FILTER()
{
    XDEBUG_DEFINE_FUNC_INFO("POSITIONER_Destruct");

    XDEBUG_TRACE3_0("");

    /* Set state machines to invalid states  */
    m_reading_fsm_state = E_POS_READING_ST_INVALID;
    m_trick_fsm_state = E_POS_TRICK_ST_INVALID;

    return;
}


/*===========================================================================*/
MS_STATUS POSITIONER_FILTER::Configure(
    _in_ POSITIONER_CONFIG_PARAMS *p_config_params)
{
    XDEBUG_DEFINE_FUNC_INFO("POSITIONER_Configure");

    POSITIONER_READING_FSM_EVENT event;

    MS_MIL_DBG_5("p_config_params->mode=%d, "
		 "p_config_params->start_packet_num64="
		 "(%ld,%lu), p_config_params->start_time64=(%ld,%lu)",
		 p_config_params->mode,
		 MSUTILS::XI64Hi(&p_config_params->start_packet_num64),
		 MSUTILS::XI64Low(&p_config_params->start_packet_num64),
		 MSUTILS::XI64Hi(&p_config_params->start_time64),
		 MSUTILS::XI64Low(&p_config_params->start_time64));

    /* fire the event to the FSM */
    event.type = E_POS_READING_EV_CONFIGURE;
    event.data.configure_request.p_params = p_config_params;
    ReadingFsm(&event);

    return event.data.configure_request.result;
}

/*===========================================================================*/
MS_STATUS POSITIONER_FILTER::UnConfigure()
{
    XDEBUG_DEFINE_FUNC_INFO("POSITIONER_UnConfigure");

    POSITIONER_READING_FSM_EVENT event;

    XDEBUG_TRACE2_0("IN ");

    /* fire the event to the FSM */
    event.type = E_POS_READING_EV_UNCONFIGURE;
    ReadingFsm(&event);

    return event.ms_status;
}

/*===========================================================================*/
void POSITIONER_FILTER::QueryMaxSpeed(
    _in_  XBOOL 		 is_smooth,
    _in_  XBOOL 		 is_forward,
    _out_ int32_t 		*p_max_speed)
{
    XDEBUG_DEFINE_FUNC_INFO("POSITIONER_QueryMaxSpeed");

    DEST_QUERY speed_query;

    XDEBUG_TRACE3_0("");

    /* send a query to the chain */
    speed_query.tag = E_DEST_QUERY_TAG_MAX_SPEED;
    speed_query.data.max_speed_data.smooth = is_smooth;
    speed_query.data.max_speed_data.direction = is_forward;

    m_p_attached_dest->QueryProp(this,
		       &speed_query);

    /* update the output parmameter */
    *p_max_speed = (int32_t)speed_query.data.max_speed_data.max_speed;

    return;
}

void POSITIONER_FILTER::UnsetBoundries()
{
    XDEBUG_DEFINE_FUNC_INFO("POSITIONER_UnsetBoundries");

    XDEBUG_TRACE1_0("IN ");

    m_upper_boundary.is_set = XFALSE ;
    m_lower_boundary.is_set = XFALSE ;
}

/*===========================================================================*/
void POSITIONER_FILTER::BoundaryTimeToPacketCB(
    _in_ void *                 user_data,
    _in_ const MDI_SERVER_INFO  *p_info)
{
    XDEBUG_DEFINE_FUNC_INFO("POSITIONER_BoundaryTimeToPacketCB");

    POSITIONER_FILTER *p_positioner = (POSITIONER_FILTER*)user_data;

    if((p_positioner->m_upper_boundary.is_set == XTRUE)\
        &&(XI64Equal(&p_info->u.convert_data.new_time, &p_positioner->m_upper_boundary.time_pos)))
    {
        p_positioner->m_upper_boundary.packet_pos = p_info->u.convert_data.new_packet_num;

        XDEBUG_TRACE1_4 (
            "TimeToPkt for Time[%lu,%ld] Pkt[%lu,%ld] for upper boundary",
            MSUTILS::XI64Hi(&p_positioner->m_upper_boundary.time_pos),
            MSUTILS::XI64Low(&p_positioner->m_upper_boundary.time_pos),
            MSUTILS::XI64Hi(&p_positioner->m_upper_boundary.packet_pos),
            MSUTILS::XI64Low(&p_positioner->m_upper_boundary.packet_pos));


    }

    if((p_positioner->m_lower_boundary.is_set == XTRUE)\
        &&(XI64Equal(&p_info->u.convert_data.new_time, &p_positioner->m_lower_boundary.time_pos)))
    {
        p_positioner->m_lower_boundary.packet_pos = p_info->u.convert_data.new_packet_num;

        XDEBUG_TRACE1_4 (
            "TimeToPkt for Time[%lu,%ld] Pkt[%lu,%ld] for lower boundary",
            MSUTILS::XI64Hi(&p_positioner->m_lower_boundary.time_pos),
            MSUTILS::XI64Low(&p_positioner->m_lower_boundary.time_pos),
            MSUTILS::XI64Hi(&p_positioner->m_lower_boundary.packet_pos),
            MSUTILS::XI64Low(&p_positioner->m_lower_boundary.packet_pos));
    }

}


/*===========================================================================*/

void POSITIONER_FILTER::GetLowerVirtualBoundary(XI64 *p_time_pos,
                        XI64 *p_packet_pos)
{
    XDEBUG_DEFINE_FUNC_INFO("POSITIONER_GetLowerVirtualBoundary");

    XDEBUG_TRACE1_0("IN ");
    if(m_lower_boundary.is_set == XTRUE)
    {
        *p_time_pos = m_lower_boundary.time_pos;
        *p_packet_pos = m_lower_boundary.packet_pos;
    }
}

void POSITIONER_FILTER::GetUpperVirtualBoundary(XI64 *p_time_pos,
                        XI64 *p_packet_pos)
{
    XDEBUG_DEFINE_FUNC_INFO("POSITIONER_GetUpperVirtualBoundary");

    XDEBUG_TRACE1_0("IN ");
    if(m_upper_boundary.is_set == XTRUE)
    {
        *p_time_pos = m_upper_boundary.time_pos;
        *p_packet_pos = m_upper_boundary.packet_pos;
    }
}

XBOOL POSITIONER_FILTER::SetUpperVirtualBoundary(XI64 time_pos,
                        XI64 packet_pos)
{
    XDEBUG_DEFINE_FUNC_INFO("POSITIONER_SetUpperVirtualBoundary");

    ITEM_VARIABLE          item_var;
    META_STATUS            ms_status = MS_STATUS_OK;

    m_p_item->GetVariable(E_ITEM_VAR_TYPE_MD_CONTEXT, &item_var);

    m_upper_boundary.is_set = XTRUE;
    m_upper_boundary.time_pos = time_pos;

    /* If bounday is not specified by packet number but as time position */
    if(XI64Equal0(&packet_pos))
    {
         /* Request MDI to fetch the corresponding packet number */
         MDI_SERVER_MetaMstConvertTime(
                                BoundaryTimeToPacketCB,
                                this,
                                item_var.u.metadata_context.context,
                                META_ORIGIN_RECORD_BEGIN,
                                time_pos);
    }
    else
    {
        m_upper_boundary.packet_pos = packet_pos;
    }

XDEBUG_EXIT_POINT:
    if (ms_status == MS_STATUS_ERROR)
    {
        return XFALSE;
    }
    return XTRUE;
}

XBOOL POSITIONER_FILTER::SetLowerVirtualBoundary(XI64 time_pos,
                        XI64 packet_pos)
{
    XDEBUG_DEFINE_FUNC_INFO("POSITIONER_SetLowerVirtualBoundary");

    ITEM_VARIABLE          item_var;
    META_STATUS            ms_status = MS_STATUS_OK;
    m_p_item->GetVariable(E_ITEM_VAR_TYPE_MD_CONTEXT, &item_var);
    m_lower_boundary.is_set = XTRUE;
    m_lower_boundary.time_pos = time_pos;

    /* If bounday is not specified by packet number but as time position */
    if(XI64Equal0(&packet_pos))
    {
         /* Request MDI to fetch the corresponding packet number */
         MDI_SERVER_MetaMstConvertTime(
                                BoundaryTimeToPacketCB,
                                this,
                                item_var.u.metadata_context.context,
                                META_ORIGIN_RECORD_BEGIN,
                                time_pos);
    }
    else
    {
        m_lower_boundary.packet_pos = packet_pos;
    }

XDEBUG_EXIT_POINT:
    if (ms_status == MS_STATUS_ERROR)
    {
        return XFALSE;
    }
    return XTRUE;
}


/*****************************************************************************\
  \Private Methods
\*****************************************************************************/


/**
 * @brief   Reset skips will be called at initialization of trick
 *          mode and will simply reset the trick mode parameters
 * @param p_params  pointer to the trick mode configuration parameter
 *
 * @temporal synchronous , immediate
 */
void POSITIONER_FILTER::ResetTrickInfo()
{
    XDEBUG_DEFINE_FUNC_INFO("ResetTrickInfo");
    ITEM_VARIABLE item_var;
    ITEM_VARIABLE item_var_encoding;
    XBOOL is_indexed_iframe;

    memset(m_trick_info.entries_array ,
	   0,
	   MAX_ENTRIES_ARRAY_LENGTH * sizeof(META_ENTRY));
    m_trick_info.num_entries = 0 ;
    /*
       Reset the num of skip to 1 -
       new stategy will begin from the current time,
       plus one skip, so that we won't display the already-displyed frame
       unnecessarilly in trick modes.
    */
    m_trick_info.num_skips      = FIRST_SKIP;
    m_trick_info.is_last_skip   = XFALSE ;
    m_trick_info.made_last_skip = XFALSE;
    XI64SetLong(&m_trick_info.last_skip_time64, 0, 0);

    /*
       Note that it is not the cleanest solution, to invalidate
       the array from here. (this flag should be set/unset from the
       trick info FSM only.
       The reason that it's ok to go with this quick solution, is that
       this code is planned to be changed soon.
       We plan to request 1-2 entries from the offset of the I-frame
       we want to dislay. (instead of getting 200 entries from the last
       packet we set on MDI). Once we make the change, each time we
       get these 1-2 entries, we will remember for which skip we
       retrieved the info and therefore the is_valid flag will not
       be used anymore
    */

    /* invalidate previous entries information */
    m_trick_info.is_valid = XFALSE;

    /* invalidate the block_entry (used for smooth rewind) */
    m_trick_info.block_entry.is_valid = XFALSE;
    m_trick_info.block_entry.skip_num = 0;

    /* querying of whether I-frame indexing info is available or not from MDI */
    m_p_item->GetVariableMDSupportedFeaturesAccordingToDecoderCaps(&item_var);
    XDEBUG_TRACE1_2("got item var of feature version = %d, features_bitmask = %d",
		    item_var.u.metadata_features.features_version,
		    item_var.u.metadata_features.features_bitmask);
    (item_var.u.metadata_features.features_bitmask & ((XULONG) MS_META_FEATURE_IFRAME_INDEXING))?is_indexed_iframe=XTRUE: is_indexed_iframe=XFALSE;

/* @todo due to enviroment issue, in our tests in mor decide accurding to encoding type */
#if defined (MS_TEST_HOOKS_ENABLED) && defined (LEGACY_MDI)
    m_p_item->GetVariable(
	E_ITEM_VAR_TYPE_VIDEO_ENCODING_TYPE,
	&item_var);

    (item_var.u.video_encoding.type == E_ITEM_VIDEO_ENCODING_TYPE_MPEG4)?is_indexed_iframe=XTRUE : is_indexed_iframe=XFALSE;
    (item_var.u.video_encoding.type == E_ITEM_VIDEO_ENCODING_TYPE_HEVC)?is_indexed_iframe=XTRUE : is_indexed_iframe=XFALSE;
#endif

    if(is_indexed_iframe == XTRUE)
    {
	m_trick_info.is_i_frame_indexing = XTRUE;
	XDEBUG_TRACE1_0("Perform TM using indexing I frames");
    }
    else
    {
	m_p_item->GetVariable(E_ITEM_VAR_TYPE_VIDEO_ENCODING_TYPE,
			      &item_var_encoding);

 	if((item_var_encoding.u.video_encoding.type == E_ITEM_VIDEO_ENCODING_TYPE_MPEG4)||(item_var_encoding.u.video_encoding.type == E_ITEM_VIDEO_ENCODING_TYPE_HEVC))
	{
	    /* can happen when playing MPEG4 recording that done by other systems
	       which doesn't have Iframe indexing (e.g. MHA)*/
	    XDEBUG_TRACE1_0("MDI retrurn NO Iframe indexing on MPEG4!!");
	}

	m_trick_info.is_i_frame_indexing = XFALSE;
	XDEBUG_TRACE1_0("Perform TM using non-indexing I frames");
    }
}
/**
 * @brief determines whether last I-Frame has already been displayed.
 *        WasLastIFrameReached is a helper function
 *        which determines by quiring the 'is_last_skip'
 *        member whether the last I-Frame has already been displayed.
 *
 *
 * @return XTRUE if there is no need to prepare another I-Frame
 *         to display  , XFALSE otherwise.
 */
XBOOL POSITIONER_FILTER::WasLastIFrameReached()
{
    XDEBUG_DEFINE_FUNC_INFO("WasLastIFrameReached");

    if(IsLastSkip(&m_trick_info) == XTRUE)
    {
	XDEBUG_TRACE2_0("last I-frame reached.");
	/* no reason to try and retrieve more information.
	 * simply return TRUE and continue the EOF/BOF flow */
	return XTRUE ;
    }
    /* last I-Frame was not displayed , return XFALSE */
    XDEBUG_TRACE2_0("last I-frame was not reached.");
    return XFALSE ;
}


/**
 * @brief sets is_last_skip to true , forward the request to indexed/not_indexed corresponding method.
 *        SetSkipToLastIFrame differentiate between indexed I-Frame
 *        and a time based one , and forwards the request to the
 *        appropriate helper function
 *
 * @return XTRUE if neeed to raise EOF, because i-frame
 *         was not found, XFALSE otherwise.
 *
 * @temporal synchronous, immediate
 */
XBOOL POSITIONER_FILTER::SetSkipToLastIFrame()
{
    m_trick_info.is_last_skip = XTRUE;
    /* indexed I-Frame */
    if(m_trick_info.is_i_frame_indexing == XTRUE)
    {
	return SetSkipToLastIndexedIFrame();
    }
    else  /* time based I-Frame  */
    {
	SetSkipToLastTimeBasedIFrame(); /* always succeeds */
	return XTRUE;
    }
}

/**
 * @brief correct indexed I-Frame array to hold to the last available I-Frame
 *        SetSkipToLastIndexedIFrame hanldes a case in which
 *        we've arrived to EOF/BOF , makes sure we've presented the last I-Frame.
 *        in case of EOF , simple present the I-Frame incidated by the last index
 *        in the indexes array. in case of BOF , simple present the I-Frame
 *        pointed by the first index in the array. ( is this true ? or should we simply
 *        present from start index 0 ?
 *
 * @return XTRUE if we did found the last i-frame,
 *         XFALSE otherwise.
 *
 * @sa     SetSkipToLastTimeBasedIFrame
 *
 * @temporal synchronous/asynchronous, immediate/long
 */
XBOOL  POSITIONER_FILTER::SetSkipToLastIndexedIFrame()
{
    XDEBUG_DEFINE_FUNC_INFO("SetSkipToLastIndexedIFrame");

    XI64 	new_start_time64 = ms_zero64;
    MS_STATUS 	ms_status = MS_STATUS_OK;

    /* don't think we'll ever have num_filled_entries equals to zero */
    /* a case we've reached EOF */
    if( m_trick_info.num_entries == 0 )
    {
	if(m_trick_info.num_entries_in_other_direction == 0 )
	{
	    XDEBUG_ERR1_0("strange, no entires in both direction.."
			  " This might indicate a problem in MDI files.");
	    XERR_RAISE(ms_status, MS_STATUS_ERROR);
	}
	else /* num_entries  = 0 , num_entries_in_other_direction !=0 */
	{
	    new_start_time64 =
		m_trick_info.entry_in_other_direction.time;

	    XDEBUG_TRACE1_2("picked up last I-Frame time from other direction, [%lu,%ld]",
			    MSUTILS::XI64Hi(&new_start_time64),
			    MSUTILS::XI64Low(&new_start_time64));

	    /* The reason for this fix is due to MDI behavior :
	       if we request an array starting from time x , then ,
	       the return will not include time x but all its successors ,
	       thus , we'll request x-1 which will result return of x also */
	    if (IsInForwardTrickMode())
	    {
		XI64Sub(&new_start_time64 ,
			&new_start_time64 ,
			&ms_one64);
	    }
	}
    }
    else /* we have entries, but we are at EOF. pick last entry. */
    {
	XDEBUG_TRACE1_2("picked up last I-Frame time from last entry [%lu,%ld]",
			MSUTILS::XI64Hi(&new_start_time64),
			MSUTILS::XI64Low(&new_start_time64));
	new_start_time64 =
	    m_trick_info.entries_array[m_trick_info.num_entries -1].time ;
	/* Billy TBD, if Forward, shouldn't we take time-1, as above?*/
    }

    /* set the last skip time to be returned in all calculations.*/
    SetLastSkipTime(&new_start_time64);
    XDEBUG_TRACE1_2("picked last skip time [%lu,%ld]",
		    MSUTILS::XI64Hi(&new_start_time64),
		    MSUTILS::XI64Low(&new_start_time64));

XDEBUG_EXIT_POINT:
    if (ms_status == MS_STATUS_ERROR)
    {
	/* didn't find i-frame */
	return XFALSE;
    }
    /* succeeded in skipping to last frame */
    return XTRUE;
}


/**
 * @brief correct time based entries to hold the last available frame to present.
 *        SetSkipToLastTimeBasedIFrame will determine whether we've presented the last
 *        I-Frame in the stream. we'll extract the EOF/BOF
 *        boundires out from MDI response and set our 'start time' accordingliy ,
 *        which will allow last frame to be presented.
 *        in case of EOF , then the last frame will be retrieved from the last
 *        (GlockSizeInMillis+ offset_from_eof64 ) , where offset_from_eof64 is
 *        the gap that might exists due to mismatch between MDI and DiskSrc. (it could
 *        be that the MDI has (offset_from_eof64) which is filled with ECMs and not
 *        real content.
 *        in case of BOF , we'll take the I-Frame from the BOF point till
 *        BOF + GlockSizeInMillis.
 *
 * @return void
 * @sa  SetSkipToLastIndexedIFrame
 * @temporal synchronous , immediate
 */
void POSITIONER_FILTER::SetSkipToLastTimeBasedIFrame()
{
    XDEBUG_DEFINE_FUNC_INFO("SetSkipToLastTimeBasedIFrame");

    XI64 	new_start_time64  = ms_zero64;
    XI64 	file_limit_time64 ;
    XI64 	offset_from_eof64 ;
    XI64 	glock64;


    MS_ASSERT(m_trick_info.next_pos_trick_status ==
	      E_TRICK_STATUS_EDGE_OF_FILE);

    XI64SetLong(&glock64, 0, GlockSizeInMillis );


    /* we're in eof case */
    if (m_mdi_time_based_i_frames_eof)
    {
	/* zero the eof indicator */
	m_mdi_time_based_i_frames_eof = XFALSE;

	/* take the last entry from the MDI response */
 	file_limit_time64 = m_trick_info.entries_by_time_conevrsion_data.new_time_array[
 	    m_trick_info.entries_by_time_conevrsion_data.num_filled_entries -1] ;

	XDEBUG_TRACE2_1("reached edge, %d entries retrieved. " ,
			m_trick_info.entries_by_time_conevrsion_data.num_filled_entries);

	XDEBUG_TRACE2_2("file_limit_time64 is  (%ld , %lu) ",
			MSUTILS::XI64Hi(&file_limit_time64),
			MSUTILS::XI64Low(&file_limit_time64));

	/*
	 * there could be a gap in the way the MDI sees the file and DiskSrc.
	 * the MDI might think that the file is bigger that it's on the DiskSrc.
	 * we estimate the gap to 250 milli , could be change via MS.CFG.
	 * note that this calculation is relevant only for eof. in bof , it's
	 * garantueed that DiskSrc sees more (or equels) to the information
	 * seen by MDI
	 * @hack This should be removed if we implement a stronger mechanism
	 * where the disk source is able to give feedback to the positioner
	 * and last playable position and then the positioner can choose the
	 * appropriate glock
	 */
	XI64SetLong(&offset_from_eof64 , 0 , MaxDiffBetweenFileSizeAndMdiInfo) ;

	/* calculate the new start time ,
	   new_start_time = file_limit - glock64 - offset_from_eof64 */
	XI64Sub(&new_start_time64, &file_limit_time64 , &glock64);
	XI64Sub(&new_start_time64 ,&new_start_time64, &offset_from_eof64);

	XDEBUG_TRACE2_4("new start time  = (%ld , %lu) "
			"old start time  = (%ld , %lu) ",
			MSUTILS::XI64Hi(&new_start_time64),
			MSUTILS::XI64Low(&new_start_time64),
			MSUTILS::XI64Hi(&m_config_params.start_time64),
			MSUTILS::XI64Low(&m_config_params.start_time64));
    }
    else if(m_mdi_time_based_i_frames_bof) /* reached bof */
    {
	/*
	 * Handle a case of BOF , m_mdi_time_based_i_frames_bof could be still false
	 * as we reached negative start time value
	 */
	m_mdi_time_based_i_frames_bof = XFALSE;

	/* case in which MDI returned  entry.*/
	XDEBUG_TRACE2_1("reached begin, %d entries retrieved. " ,
			m_trick_info.entries_by_time_conevrsion_data.num_filled_entries);

	/*
	 * we we'll choose the 0 entry as it's obvious that if we've reached the bof , then
	 * we've recieved only one entry in index 0 .
	 */
	new_start_time64 =
	    m_trick_info.entries_by_time_conevrsion_data.new_time_array[0];

	XDEBUG_TRACE2_4("new start time  = (%ld , %lu)  , "
			"old start time  = (%ld , %lu) ",
			MSUTILS::XI64Hi(&new_start_time64),
			MSUTILS::XI64Low(&new_start_time64),
			MSUTILS::XI64Hi(&m_config_params.start_time64),
			MSUTILS::XI64Low(&m_config_params.start_time64));
	/* in case of BOF , new_start_time will be the exact begining of the file*/
	XDEBUG_TRACE1_0("doing last skip , ( change start point ). ");
    }
    else
    {
	/* comment to suppress MISRA.IF.NO_ELSE; assert is out in release */
	MS_ASSERT_ZERO("reached SetSkipToLastTimeBasedIFrame but no bof/eof flag is on");
    }
    SetLastSkipTime(&new_start_time64) ;

    return;
}

/*---------------------------------------------------------------------------*/
/**
 * @brief advances num_skip in case last skip was not already made.
 *
 * @param p_param  - pointer ot the positioner trick info structure.
 *
 * @temporal synchronous, immediate
 */
void POSITIONER_FILTER::AdvanceToNextSkip(POSITIONER_TRICK_INFO *p_param)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("AdvanceToNextSkip");

    /* in any case - we have made another skip.
       if this was the last one - mark as done. */
    p_param->num_skips++;

    XDEBUG_TRACE2_0("Requested to Advance Skips");

    if(IsLastSkip(p_param) == XTRUE)
    {
	XDEBUG_TRACE1_0("Requested to Advance Skips , mark made_last_skip ");
	p_param->made_last_skip = XTRUE;
    }
}
/*---------------------------------------------------------------------------*/

/**
 * @brief checks whether is_last_skip is turned on.
 *
 * @param p_param - pointer to the trick info structure.
 *
 * @return XTRUE in case is_last_skip is lit , XFALSE otherwise
 *
 * @temporal synchronous, immediate
 */
XBOOL POSITIONER_FILTER::IsLastSkip(const POSITIONER_TRICK_INFO *const p_param)
{
    return p_param->is_last_skip ;
}

/**
 * @brief sets the last_skip_time64 member.
 *
 * @param p_new_time  new time to set the last_skip_time with.
 *
 * @temporal synchronous , immediate
 */
void  POSITIONER_FILTER::SetLastSkipTime(const XI64 *const p_new_time)
{
    XDEBUG_DEFINE_FUNC_INFO("SetLastSkipTime");

    XI64Set(&m_trick_info.last_skip_time64, p_new_time);

    XDEBUG_TRACE1_2("last I-Frame time [%lu,%ld]",
		    MSUTILS::XI64Hi(p_new_time),
		    MSUTILS::XI64Low(p_new_time));
}

/**
 * @brief quiries the made_last_skip member.
 *
 * @param p_param pointer to the positioner trick info structure.
 *
 * @return XTRUE in case the made_last_skip is lit , XFALSE otherwise/
 *
 * @temporal synchronous, immediate
 */
XBOOL POSITIONER_FILTER::WasLastSkipMade(const POSITIONER_TRICK_INFO * const p_param)
{
    return p_param->made_last_skip ;
}

/*****************************************************************************\
  \Filter interface implementation
\*****************************************************************************/

/*---------------------------------------------------------------------------*/
void POSITIONER_FILTER::AttachFilter(_in_ ITEM    *p_item,
			  _in_ ATTACH_FILTER_TYPE  type,
			  _in_ void        *p_other)
{
    XDEBUG_DEFINE_FUNC_INFO("FilterAttach");

    MS_FILTER *p_other_filter;
    MS_SRC_PULL *p_other_src_pull;
    MS_DEST_PULL *p_other_dest_pull;

    switch (type)
    {
        case E_ATTACH_SOURCE_FILTER:
            p_other_filter = (MS_FILTER*)p_other;
            p_other_filter->AttachFilter(
		p_item,
		E_ATTACH_DEST_PULL,
		(MS_DEST_PULL*)this);
            break;
        case E_ATTACH_DEST_FILTER:
            p_other_filter = (MS_FILTER*)p_other;
            p_other_filter->AttachFilter(
		p_item,
		E_ATTACH_SOURCE_PULL,
		(MS_SRC_PULL*)this);
            break;
        case E_ATTACH_SOURCE_PULL:
            p_other_src_pull = (MS_SRC_PULL*)p_other;
            p_other_src_pull->AttachDest(
		p_item,
		this);
            break;
        case E_ATTACH_DEST_PULL:
            p_other_dest_pull = (MS_DEST_PULL*)p_other;
            p_other_dest_pull->AttachSource(
		p_item,
		this);
            break;
	case E_ATTACH_SOURCE_PUSH:
	case E_ATTACH_DEST_PUSH:
	case E_ATTACH_COPIER:
	    MS_ASSERT_ZERO("invalid attach filter type");
            break;
    }
    return;
}


/*---------------------------------------------------------------------------*/
void POSITIONER_FILTER::DetachFilter(_in_ ITEM    *p_item,
			  _in_ ATTACH_FILTER_TYPE  type)
{
    XDEBUG_DEFINE_FUNC_INFO("FilterDetach");

    switch (type)
    {
        case E_ATTACH_SOURCE_FILTER:
            DetachSource(p_item);
            break;
        case E_ATTACH_DEST_FILTER:
            DetachDest(p_item);
            break;
	case E_ATTACH_SOURCE_PULL:
	case E_ATTACH_DEST_PULL:
	case E_ATTACH_SOURCE_PUSH:
	case E_ATTACH_DEST_PUSH:
	case E_ATTACH_COPIER:
	    MS_ASSERT_ZERO("invalid detach filter type");
            break;
    }
    return;
}

/*---------------------------------------------------------------------------*/
MS_FILTER *POSITIONER_FILTER::GetSource(_in_ ITEM       *p_item)
{
    return m_p_attached_src->SrcPullCast2Filter();
}

/*---------------------------------------------------------------------------*/
MS_FILTER *POSITIONER_FILTER::GetDest(_in_ ITEM       *p_item)
{
    return m_p_attached_dest->DestPullCast2Filter();
}

/*---------------------------------------------------------------------------*/
void POSITIONER_FILTER::Command(_in_ CMD       *p_cmd)
{
    XDEBUG_DEFINE_FUNC_INFO("FilterCommand");

    MS_ASSERT((p_cmd->type >= E_CMD_TYPE_INVALID) &&
	      (p_cmd->type <= E_CMD_TYPE_LAST));

    switch (p_cmd->type)
    {
	case E_CMD_TYPE_SOURCE:
	    Command(NULL, &p_cmd->data.src_cmd);
	    break;
	case E_CMD_TYPE_DEST:
	    Command(NULL, &p_cmd->data.dest_cmd);
	    break;
	case E_CMD_TYPE_INVALID:
	case E_CMD_TYPE_LAST:
	    MS_ASSERT_ZERO("invalid command type");
	    break;
    }

    return;
}

/*****************************************************************************\
  \SrcPull interface implementation
\*****************************************************************************/

/*---------------------------------------------------------------------------*/
void POSITIONER_FILTER::AttachDest(_in_ ITEM     *p_item,
			       _in_ MS_DEST_PULL *p_attached_dest)
{
    m_p_attached_dest = p_attached_dest;

    return;
}

/*---------------------------------------------------------------------------*/
void POSITIONER_FILTER::DetachDest(_in_ ITEM   *p_item)
{
    m_p_attached_dest = 0;

    return;
}

/*---------------------------------------------------------------------------*/
void POSITIONER_FILTER::Command(_in_ MS_DEST_PULL  *p_caller,
			    _in_ const SRC_CMD       *p_command)
{
    XDEBUG_DEFINE_FUNC_INFO("SrcPullCommand");

    MS_ASSERT((p_command->tag >= E_SRC_CMD_UNDEF_TAG) &&
	      (p_command->tag <= E_SRC_CMD_LAST_TAG));

    switch (p_command->tag)
    {
        case E_SRC_CMD_SET_POSITION_TAG:
            /* should not reach this filter. */
            MS_ASSERT_ZERO("Set position not expected");
            break;

	case E_SRC_CMD_FILE_READY:
	    MS_ASSERT_ZERO("File ready command not expected");
	    break;

	case E_SRC_CMD_REMUX_RESET:
	    /* should not reach this filter. */
	    MS_ASSERT_ZERO("Remux reset command not expected");
	    break;

	case E_SRC_CMD_HIT_ME:
	    MS_ASSERT_ZERO("Hit me command not expected");
	    break;

	case E_SRC_CMD_READ_REQUERIMENT_INFO_TAG:
	    MS_ASSERT_ZERO("read requeriment command not expected");
	    break;

	case E_SRC_CMD_FRAME_DECODED:
	    MS_ASSERT_ZERO("frame decoded command not expected");
	    break;

        case E_SRC_CMD_FRAME_PROCESSED_TAG:
	    /* Make sure this command was received in i-frames only mode */
	    MS_ASSERT(
		(m_config_params.mode == E_PB_MODE_I_FRAMES_FORWARD) ||
		(m_config_params.mode == E_PB_MODE_I_FRAMES_REVERSE));

	    XDEBUG_TRACE1_2("command i_frame_id=%d, last_i_frame_id=%d",
			    p_command->data.frame_processed_data.i_frame_id,
			    m_trick_info.last_i_frame_id);
	    if (p_command->data.frame_processed_data.i_frame_id ==
		m_trick_info.last_i_frame_id)
	    {
		/* Billy TODO: try to nullify bytes_till_trick_skip, doesn't work yet */
		XDEBUG_TRACE1_1("FRAME_PROCESSED, bytes_till_trick_skip(%d)",
				m_bytes_till_trick_skip);
		/* m_bytes_till_trick_skip = 0; */
	    }
	    break;

	case E_SRC_CMD_DEST_FINISHED_CONSUMING_DATA_TAG:
	    MS_ASSERT_ZERO("Destination finished consuming data command not expected");
	    break;
	case E_SRC_CMD_CONFIG_INBAND_POSITION:
	    HandlePersistentConnectionConfigPositionCommand(&(p_command->data.position.start_time),
							  &(p_command->data.position.start_packet));
	    /* not pass it to src */
	    break;
	case E_SRC_CMD_UNDEF_TAG:
	case E_SRC_CMD_LAST_TAG:
	    XDEBUG_ERR1_1("Invalid command in Positioner %d", p_command->tag);
            MS_ASSERT_ZERO("Invalid command in Positioner");
            break;
        default:
            if (NULL != m_p_attached_src)
            {
                XDEBUG_TRACE1_1("passing command (%d) to src" , p_command->tag);
                m_p_attached_src->Command(this, p_command);
            }
            break;
    }

    return;
}

/*---------------------------------------------------------------------------*/
void POSITIONER_FILTER::QueryProp(_in_ MS_DEST_PULL      *p_caller,
			      _in_out_ SRC_PULL_QUERY    *p_query)
{
    XDEBUG_DEFINE_FUNC_INFO("SrcPullQueryProp");

    MS_ASSERT((p_query->tag > E_SRC_PULL_QUERY_TAG_INVALID) &&
	      (p_query->tag < E_SRC_PULL_QUERY_TAG_LAST));

    switch (p_query->tag)
    {
        case E_SRC_PULL_QUERY_TAG_QUANTUM_SIZE:
            /* pass query upstream */
            m_p_attached_src->QueryProp(this, p_query);
            break;
	case E_SRC_PULL_QUERY_TAG_ALIGNMENT:
	    /* pass query upstream */
	    m_p_attached_src->QueryProp(this, p_query);
	    break;

	case E_SRC_PULL_QUERY_TAG_INVALID:
	case E_SRC_PULL_QUERY_TAG_LAST:
            MS_ASSERT_ZERO("Illegal Query in Positioner");
            break;
    }

    return;
}


/*---------------------------------------------------------------------------*/
void POSITIONER_FILTER::Read(_in_ MS_DEST_PULL  *p_caller,
			 _in_ const SRC_PULL_READ_INFO *p_info)
{
    POSITIONER_READING_FSM_EVENT event;

    /* wrap the read request and fire it the reading fsm */
    event.type = E_POS_READING_EV_READ;
    event.data.p_read_info = p_info;
    ReadingFsm(&event);
}


/*---------------------------------------------------------------------------*/
void POSITIONER_FILTER::CancelRead(_in_ MS_DEST_PULL *p_caller)
{
    /* wrap the cancel request and fire it to fsm */
    POSITIONER_READING_FSM_EVENT event;
    event.type = E_POS_READING_EV_CANCEL_READ;
    ReadingFsm(&event);
}

/*---------------------------------------------------------------------------*/
MS_FILTER *POSITIONER_FILTER::SrcPullCast2Filter()
{
    return this;
}

/*****************************************************************************\
  \DestPull interface implementation
\*****************************************************************************/

/*---------------------------------------------------------------------------*/
void POSITIONER_FILTER::AttachSource(_in_ ITEM     *p_item,
			       _in_ MS_SRC_PULL *p_attached_src)
{
    m_p_attached_src = p_attached_src;

    return;
}

/*---------------------------------------------------------------------------*/
void POSITIONER_FILTER::DetachSource(_in_ ITEM     *p_item)
{
    m_p_attached_src = 0;

    return;
}

/*---------------------------------------------------------------------------*/
void POSITIONER_FILTER::Command(_in_ MS_SRC_PULL  *p_caller,
			     _in_ const DEST_CMD     *p_command)
{
    XDEBUG_DEFINE_FUNC_INFO("DestPullCommand");

    MS_ASSERT((p_command->tag > E_DEST_CMD_UNDEF_TAG) &&
	      (p_command->tag < E_DEST_CMD_LAST_TAG));

    switch (p_command->tag)
    {
        case E_DEST_CMD_SET_SPEED_TAG:
	case E_DEST_CMD_STREAMING_MODE:
            /*
	      Speed does not effect this filter - the positioner is only
	      concerned in the current positioning strategy (configure params)
	     */
            m_p_attached_dest->Command(this, p_command);
	    break;
        case E_DEST_CMD_NEW_PACKET_OFFSET_TAG:
            /*
              positioner sends this command but is not supposed to receive it.
	    */
            MS_ASSERT_ZERO("Command not expected");
	    break;
        case E_DEST_CMD_SEND_PMT_DATA:
	case E_DEST_CMD_SEEK_WRITE_TAG:
	case E_DEST_CMD_UPDATE_FILE_TAG:
	case E_DEST_CMD_UPDATE_BUFFER_INFO:
	case E_DEST_CMD_ERROR_NOTIFICATION:
	case E_DEST_CMD_SRC_REACHED_EDGE_OF_FILE:
	case E_DEST_CMD_STEP_IFRAME:
            /*
	      command not supposed to arrive to this filter.
	    */
            MS_ASSERT_ZERO("Command not expected");
	    break;
	case E_DEST_CMD_UNDEF_TAG:
	case E_DEST_CMD_LAST_TAG:
            MS_ASSERT_ZERO("Illegal Command in Positioner");
	    break;
    }
    return;
}

/*---------------------------------------------------------------------------*/
void POSITIONER_FILTER::QueryProp(_in_ MS_SRC_PULL       *p_caller,
				 _in_out_   DEST_QUERY  *p_query)
{
    XDEBUG_DEFINE_FUNC_INFO("DestPullQueryProp");

    MS_ASSERT((p_query->tag > E_DEST_QUERY_TAG_INVALID) &&
	      (p_query->tag < E_DEST_QUERY_TYPE_LAST));

    switch (p_query->tag)
    {
        case E_DEST_QUERY_TAG_MAX_SPEED:
            MS_ASSERT_ZERO("query not expected");
            break;
        case E_DEST_QUERY_TAG_READ_REQUIREMENTS:
            MS_ASSERT_ZERO("query not expected");
            break;
        case E_DEST_QUERY_TAG_LAST_FILTER_POS:
            MS_ASSERT_ZERO("query not expected");
            break;
        case E_DEST_QUERY_TAG_FILE_SIZE:
            MS_ASSERT_ZERO("query not expected");
			break;
	   case E_DEST_QUERY_TAG_INTERMEDIATE_BUFFER_PARAMS:
		    MS_ASSERT_ZERO("query not expected");
            break;
	case E_DEST_QUERY_TAG_INVALID:
	case E_DEST_QUERY_TYPE_LAST:
            MS_ASSERT_ZERO("Illegal Query in Positioner");
            break;
    }

    return;
}



/*---------------------------------------------------------------------------*/
void POSITIONER_FILTER::ReadDone(
    _in_ MS_SRC_PULL              	*p_caller,
    _in_ MS_STATUS                 	 ms_status,
    _in_ const DEST_PULL_READ_DONE_INFO *p_info)
{
    POSITIONER_READING_FSM_EVENT event;

    /* Wrap the read done response and fire it to the fsm  */
    event.type = E_POS_READING_EV_READ_DONE;
    event.ms_status = ms_status;
    event.data.p_read_done_info = p_info;
    ReadingFsm(&event);
}

/*---------------------------------------------------------------------------*/
MS_FILTER *POSITIONER_FILTER::DestPullCast2Filter()
{
    return this;
}

/*===========================================================================*/
/* Reading FSM */
/*===========================================================================*/

/*---------------------------------------------------------------------------*/
void POSITIONER_FILTER::ReadingFsm(
    POSITIONER_READING_FSM_EVENT  *p_event)
/*!<
  \Description: The fsm is reponsible of handling all events involved
  in the reading process
  \Parameters:
  \- p_event : Pointer to the event that occured.
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("ReadingFsm");

    /* sanity check */
    MS_ASSERT((m_reading_fsm_state > E_POS_READING_ST_INVALID) &&
	      (m_reading_fsm_state < E_POS_READING_ST_LAST));
    MS_ASSERT((p_event->type > E_POS_READING_EV_INVALID) &&
	      (p_event->type < E_POS_READING_EV_LAST));

    XDEBUG_TRACE2_3("IN this= %#x received event %s at state %s", this,
                    PositionerReadingFsmEventToString(p_event->type),
		    PositionerReadingFsmStateToString(m_reading_fsm_state));

    /* dispatch to the correct handler */
    switch (p_event->type)
    {
	case E_POS_READING_EV_CONFIGURE:
	    HandleConfigureEvent(&p_event->data.configure_request);
	    break;
	case E_POS_READING_EV_UNCONFIGURE:
	    HandleUnConfigureEvent(&p_event->ms_status);
	    break;
        case E_POS_READING_EV_READ:
            HandleReadEvent(p_event->data.p_read_info);
            break;
        case E_POS_READING_EV_DONE_RETRIEVING_INFO:
            HandleDoneRetrievingInfoEvent();
            break;
        case E_POS_READING_EV_READ_DONE:
            HandleReadDoneEvent(p_event->ms_status,
				p_event->data.p_read_done_info);
            break;
	case E_POS_READING_EV_TIME_STAMP_READY:
	    HandleTimeStampReadyEvent(
		p_event->data.time_stamp_info.p_time_stamp64,
		p_event->data.time_stamp_info.p_packet_num64);
	    break;
        case E_POS_READING_EV_CANCEL_READ:
            HandleCancelReadEvent();
            break;
	case E_POS_READING_EV_INVALID:
	case E_POS_READING_EV_LAST:
            MS_ASSERT_ZERO("Invalid event");
            break;
    }
}


/*---------------------------------------------------------------------------*/
void POSITIONER_FILTER::ReadingFsmSetState(
    POSITIONER_READING_FSM_STATE new_state)
/*!<
  \Description: Changes state in the reading fsm.
  \Parameters:
  \- new_state : the state to switch to.
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("ReadingFsmSetState");

    XDEBUG_TRACE2_2("Changing state in reading FSM from %s to %s",
                    PositionerReadingFsmStateToString(m_reading_fsm_state),
                    PositionerReadingFsmStateToString(new_state));

    m_reading_fsm_state = new_state;
}


/*---------------------------------------------------------------------------*/
void POSITIONER_FILTER::HandleConfigureEvent(
    POSITIONER_READING_FSM_CONFIGURE_DATA *p_configure_request)
/*!<
  \Description: Handles a request to configure the positioner.
  This is only allowed in idle.

  \Parameters:
  \- p_config_params : Pointer to the new strategy.
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("HandleConfigureEvent");

    MS_STATUS ms_status = MS_STATUS_OK;
    XDEBUG_TRACE3_1("IN this= %#x\n", this);

    /* make sure the configure params are feasible */
    if (!ValidateConfigureParams(p_configure_request->p_params))
    {
	XERR_RAISE(ms_status, MS_STATUS_SET_SPEED_POSITION_ERROR);
    }

    /* if in error state - try to go back to normal */
    if (m_reading_fsm_state == E_POS_READING_ST_ERROR)
    {
	XDEBUG_TRACE1_0("Trying to get out of error state");
	ReadingFsmSetState(E_POS_READING_ST_IDLE);
    }

    /* process the configure request */
    switch (m_reading_fsm_state)
    {
        case E_POS_READING_ST_IDLE:
	    /* prepare for the new processing */
	    PrepareForNewConfiguration(p_configure_request->p_params);
	    break;

	case E_POS_READING_ST_WAIT_TRICK_INFO:
	case E_POS_READING_ST_WAIT_TIMESTAMP:
	case E_POS_READING_ST_WAIT_READ_DONE:
	    /* configure only supported when in idle state */
	    MS_ASSERT_ZERO("Configure is only allowed in idle state");
	    XERR_RAISE(ms_status, MS_STATUS_SET_SPEED_POSITION_ERROR);
	    break;

	case E_POS_READING_ST_ERROR: /* we change from error state
					       in beginning of function */
	case E_POS_READING_ST_INVALID:
	case E_POS_READING_ST_LAST:
	    MS_ASSERT_ZERO("Invalid state");
	    XERR_RAISE(ms_status, MS_STATUS_ERROR);
            break;
    }

XDEBUG_EXIT_POINT:
    p_configure_request->result = ms_status;
}


/*---------------------------------------------------------------------------*/
void POSITIONER_FILTER::HandleUnConfigureEvent(
    MS_STATUS         			  *p_ms_status)
/*!<
  \Description: Handles a request to un-configure the positioner.
  This is only allowed in idle (we expect that CancelRead was called before the
  UnConfigure).

  \Parameters:
  \- p_ms_status : Pointer to return status.
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("HandleUnConfigureEvent");

    MS_STATUS                  ms_status = MS_STATUS_OK;
    POSITIONER_TRICK_FSM_EVENT trick_event;

    XDEBUG_TRACE3_1("IN this= %#x\n", this);

    /* process the configure request */
    switch (m_reading_fsm_state)
    {
        case E_POS_READING_ST_IDLE:
	    /* send unconfigure event to trick FSM
	       to make sure that any old trick request will be discareded. */
	    trick_event.type = E_POS_TRICK_EV_ABORT_ENTRIES_REQ;
	    TrickFsm(&trick_event);
	    break;

	case E_POS_READING_ST_WAIT_TRICK_INFO:
	case E_POS_READING_ST_WAIT_TIMESTAMP:
	case E_POS_READING_ST_WAIT_READ_DONE:
	case E_POS_READING_ST_ERROR:
	    /* unconfigure only supported when in idle state
	       we assume CancelRead was called before unconfigure. */
	    MS_ASSERT_ZERO("UnConfigure is only allowed in idle state! "
		           "Check that CancelRead was called before!");
	    XERR_RAISE(ms_status, MS_STATUS_SET_SPEED_POSITION_ERROR);
	    break;

	case E_POS_READING_ST_INVALID:
	case E_POS_READING_ST_LAST:
	    MS_ASSERT_ZERO("Invalid state");
	    XERR_RAISE(ms_status, MS_STATUS_ERROR);
            break;
    }

XDEBUG_EXIT_POINT:
    *p_ms_status = ms_status;
}

/*---------------------------------------------------------------------------*/
void POSITIONER_FILTER::HandleReadEvent(
    const SRC_PULL_READ_INFO  *p_read_info)
/*!<
  \Description: Handles read request which is only allowed in idle state.
  If running in non-continuous mode and position change is required, the filter
  will try to skip to the new position. If when skipping we reached EOF, the
  filter will notify EOF. If the next position params are not available the
  filter will wait for paramter to arrive (from the positioning info fsm).
  If skip is possible the filter will skip and continue to process the read
  request

  \Parameters:
  \- p_read_info : Pointer to the read request.
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("HandleReadEvent");

    MS_STATUS ms_status = MS_STATUS_OK;
    XBOOL process_request = XTRUE; /* default is not to delay the read */
    XBOOL request_trick_info = XFALSE;
    DEST_PULL_READ_DONE_INFO read_done_info;
    POSITIONER_TRICK_FSM_EVENT trick_event;

    XDEBUG_TRACE3_3("p_read_info->num_bytes=%d, p_read_info->max_bytes=%d, "
		    "p_read_info->max_bytes_aux=%d",
		    p_read_info->num_bytes,
		    p_read_info->max_bytes,
		    p_read_info->max_bytes_aux);

    /*
      no sense to read 0 bytes. If destination reqesuted
      zero bytes, then the fix should probably be there
    */
    MS_ASSERT(p_read_info->num_bytes > 0);

    /* Store the read request  */
    m_pending_read_info = *p_read_info;

    switch (m_reading_fsm_state)
    {
	case E_POS_READING_ST_ERROR:
	    XERR_RAISE(ms_status, MS_STATUS_TRICK_MODE_ERROR);
	    break;

	case E_POS_READING_ST_IDLE:
	    if (IsInTrickMode() && IsTrickSkipRequired())
	    {
		/* check the next trick pos status */
		switch (m_trick_info.next_pos_trick_status)
		{
		    case E_TRICK_STATUS_OK:
			/* perform the skip */
			PrepareTrickPosition(
			    &m_trick_info.next_pos_packet_num64,
			    m_trick_info.next_pos_length,
			    &m_trick_info.next_pos_time64);

			/*
			  since we skipped, we need to request trick
			  info for the next chunk
			*/
 			request_trick_info = XTRUE;
			break;

		    case E_TRICK_STATUS_NOT_READY:
			/*
			  next position info is missing - we must wait for the info
			  to arrive. The positioning fsm will fire an event
			  when the info is ready.
			*/
			ReadingFsmSetState(E_POS_READING_ST_WAIT_TRICK_INFO);
			process_request = XFALSE;
			break;

		    case E_TRICK_STATUS_EDGE_OF_FILE:
			/* return to idle and report the edge of file */
			SendReadDoneEdgeOfFile();
			process_request = XFALSE;
			break;

		    case E_TRICK_STATUS_ERROR:
			/*
			   raise error - will swith to error state and will send
			   read error
			*/
			XERR_RAISE(ms_status, MS_STATUS_TRICK_MODE_ERROR);
			break;

		    case E_TRICK_STATUS_INVALID:
		    case E_TRICK_STATUS_LAST:
			MS_ASSERT_ZERO("unknown skip result");
			XERR_RAISE(ms_status, MS_STATUS_ERROR);
			break;
		}
            }
            break;

	case E_POS_READING_ST_WAIT_TRICK_INFO:
	case E_POS_READING_ST_WAIT_TIMESTAMP:
	case E_POS_READING_ST_WAIT_READ_DONE:
            MS_ASSERT_ZERO("Read at unexpected state - return error");
            XERR_RAISE(ms_status, MS_STATUS_ERROR);
	    break;

	case E_POS_READING_ST_INVALID:
	case E_POS_READING_ST_LAST:
            MS_ASSERT_ZERO("unknown state");
            XERR_RAISE(ms_status, MS_STATUS_ERROR);
            break;
    }

    if (process_request)
    {
	if (IsInTrickMode())
	{
	    /* change state to waiting read done */
	    ReadingFsmSetState(E_POS_READING_ST_WAIT_READ_DONE);
	    ProcessTrickModeRequest();
	}
	else
	{
	    /* change state */
	    ReadingFsmSetState(E_POS_READING_ST_WAIT_TIMESTAMP);

	    /* continue the read process */
	    RequestTimingInfo();
	}
    }
    if (request_trick_info)
    {
	/*
	   fire the trick pos needed event to the positioning info fsm
	   so it will prepate the info for the next skip
	*/
	trick_event.type = E_POS_TRICK_EV_POS_REQUIRED;
	TrickFsm(&trick_event);
    }

XDEBUG_EXIT_POINT:
    if (ms_status != MS_STATUS_OK)
    {
	XDEBUG_ERR1_0("Entering error state");
	ReadingFsmSetState(E_POS_READING_ST_ERROR);

	/* return read error */
	memset(&read_done_info, 0, sizeof(read_done_info));
	m_p_attached_dest->ReadDone(this,
			  ms_status,
			  &read_done_info);
    }
}
/**
 * @brief continue trick mode process.
 *
 * @temporal synchronous, immediate
 */
void POSITIONER_FILTER::ProcessTrickModeRequest()
{
    XDEBUG_DEFINE_FUNC_INFO("ProcessTrickModeRequest");

    XULONG        added_packets;
    XI64          end_of_chunk_packet_num64;

    /* Truncate to bytes left till end of chunk */
    if (m_pending_read_info.num_bytes >
	m_bytes_till_trick_skip)
    {
	m_pending_read_info.num_bytes =
	    m_bytes_till_trick_skip;
    }

    added_packets =
	(m_pending_read_info.num_bytes +
	 m_offset_into_first_packet)
	/ m_p_item->GetPacketSize();

    XDEBUG_TRACE3_1("Added packets %d " , added_packets);
    XI64SetLong(&end_of_chunk_packet_num64, 0, added_packets);

    XI64Add(&m_end_of_chunk_packet_num64,
	    &m_current_packet_num64,
	    &end_of_chunk_packet_num64);

    m_end_of_chunk_time64 = m_current_time64;
    XDEBUG_TRACE3_2("got end chunk packet(%ld,%lu)",
		    MSUTILS::XI64Hi(&m_end_of_chunk_packet_num64),
		    MSUTILS::XI64Low(&m_end_of_chunk_packet_num64));

    /* issue the read */
    m_p_attached_src->Read(this, &m_pending_read_info);
}

/*---------------------------------------------------------------------------*/
void POSITIONER_FILTER::HandleDoneRetrievingInfoEvent()
/*!<
  \Description: Handles the event next position info arrived from the
  positioning fsm.
  If the filter was waiting for this info in order to skip to the next position,
  the filter will now skip and continue to process the delayed read request.
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("HandleDoneRetrievingInfoEvent");

    MS_STATUS ms_status = MS_STATUS_OK;
    DEST_PULL_READ_DONE_INFO read_done_info;
    POSITIONER_TRICK_FSM_EVENT trick_event;

    XDEBUG_TRACE3_1("IN this= %#x\n", this);

    switch (m_reading_fsm_state)
    {
        case E_POS_READING_ST_WAIT_TRICK_INFO:
	    /* sanity check */
	    MS_ASSERT(IsInTrickMode());
	    MS_ASSERT(IsTrickSkipRequired());

	    switch (m_trick_info.next_pos_trick_status)
	    {
		case E_TRICK_STATUS_OK:
		    /* we should now process the read that was
		       delayed because of missing i-frame info */
		    PrepareTrickPosition(&m_trick_info.next_pos_packet_num64,
					 m_trick_info.next_pos_length,
					 &m_trick_info.next_pos_time64);

		    /* change state to waiting read done */
		    ReadingFsmSetState(E_POS_READING_ST_WAIT_READ_DONE);
		    ProcessTrickModeRequest();
		    /*
		       fire the trick pos needed event to the positioning info fsm
		       so it will prepate the info for the next skip
		    */
		    trick_event.type = E_POS_TRICK_EV_POS_REQUIRED;
		    TrickFsm(&trick_event);
		    break;

		case E_TRICK_STATUS_NOT_READY:
		    /* not expected */
		    MS_ASSERT_ZERO(
			"Missing metadata although new trick info event arrived");
		    XERR_RAISE(ms_status, MS_STATUS_TRICK_MODE_ERROR);
		    break;

		case E_TRICK_STATUS_EDGE_OF_FILE:
		    /* return to idle and report the edge of file */
		    SendReadDoneEdgeOfFile();
		    break;

		case E_TRICK_STATUS_ERROR:
		    /*
		       trick fsm encoutered error - go to error state
		       and send read error
		    */
		    XERR_RAISE(ms_status, MS_STATUS_TRICK_MODE_ERROR);
		    break;

		case E_TRICK_STATUS_INVALID:
		case E_TRICK_STATUS_LAST:
		    MS_ASSERT_ZERO("Unknown skip result");
		    XERR_RAISE(ms_status, MS_STATUS_ERROR);
		    break;
	    }
            break;

	case E_POS_READING_ST_IDLE:
	case E_POS_READING_ST_WAIT_TIMESTAMP:
	case E_POS_READING_ST_WAIT_READ_DONE:
	case E_POS_READING_ST_ERROR:
            /* Ignore in all other states */
	    break;

	case E_POS_READING_ST_INVALID:
	case E_POS_READING_ST_LAST:
            /* raise assert but ignore */
	    MS_ASSERT_ZERO("Unknown state");
            break;
    }

XDEBUG_EXIT_POINT:
   if (ms_status != MS_STATUS_OK)
    {
	ReadingFsmSetState(E_POS_READING_ST_ERROR);

	/* return read error */
	memset(&read_done_info, 0, sizeof(read_done_info));
	m_p_attached_dest->ReadDone(this,
			  ms_status,
			  &read_done_info);
    }
}


/*---------------------------------------------------------------------------*/
void POSITIONER_FILTER::HandleTimeStampReadyEvent(
    const XI64 *p_time_stamp,
    const XI64 *p_packet_num)
/*!<
  \Description: Handles the TimeStampReady event. If the reading FSM was
  waiting for a time stamp, then this handler will finish the processing of the
  ReadDone response. Otherwise this handler has no effect, but raises an
  assert since this is not expected.
  \Parameters:
  \- p_time_stamp: Pointer to new time stamp
  \- p_packet_num: packet number of the new time stamp (could be different from
  the packet number we asked to convert because after-EOF/before BOF reasons)
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("HandleTimeStampReadyEvent");

    XDEBUG_TRACE3_1("IN this= %#x\n", this);

    switch (m_reading_fsm_state)
    {
        case E_POS_READING_ST_WAIT_TIMESTAMP:
	    /* update the packet number and time */
	    m_end_of_chunk_time64 = *p_time_stamp;
	    m_end_of_chunk_packet_num64 = *p_packet_num;

	    XDEBUG_TRACE3_2("got end chunk time(%ld,%lu)",
			    MSUTILS::XI64Hi(p_time_stamp),
			    MSUTILS::XI64Low(p_time_stamp));
	    /*
	      the request may have been truncated.
	       Check if we are now at EOF
	    */
	    if (m_mdi_reached_eof || m_mdi_reached_bof)
	    {
		/* truncate read request to last packet known to MDI */
		TruncateRequestToMdiEdgeOfFile();

		/* if we still have something to read, issue the request */
		if (m_pending_read_info.num_bytes > 0)
		{
		    /* change state to waiting read done */
		    ReadingFsmSetState(E_POS_READING_ST_WAIT_READ_DONE);

		    /* issue the read */
		    m_p_attached_src->Read(this, &m_pending_read_info);
		}
		else
		{
		    /* return to idle and report the edge of file */
		    SendReadDoneEdgeOfFile();
		}
	    }
	    else
	    {
		/* change state to waiting read done */
		ReadingFsmSetState(E_POS_READING_ST_WAIT_READ_DONE);

		/* issue the read */
		m_p_attached_src->Read(this, &m_pending_read_info);
	    }
	    break;

	case E_POS_READING_ST_IDLE:
	case E_POS_READING_ST_WAIT_TRICK_INFO:
	case E_POS_READING_ST_WAIT_READ_DONE:
	case E_POS_READING_ST_ERROR:
	    /*
	       only expected at WAIT_TIMESTAMP - but ignore is the
	       best we can do
	    */
	    MS_ASSERT_ZERO(
		"Time stamp info not expected at this state - ignoring");
	    break;

	case E_POS_READING_ST_INVALID:
	case E_POS_READING_ST_LAST:
	    MS_ASSERT_ZERO("Invalid state");
            break;
    }
}


/*---------------------------------------------------------------------------*/
void POSITIONER_FILTER::HandleReadDoneEvent(
    MS_STATUS         			 ms_status,
    const DEST_PULL_READ_DONE_INFO 	*p_read_done_info)
/*!<
  \Description:
  process the RaedDone info, update it and pass it downstream.

  \Parameters:
  \- ms_status : Status of ReadDone (so far).
  \- p_read_done_info: the ReadDone info
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("HandleReadDoneEvent");

    DEST_PULL_READ_DONE_INFO read_done_info;

    XDEBUG_TRACE3_2("IN this= %#x, ms_status = %s", this, MS_COMMON::StatusToString(ms_status));

    switch (m_reading_fsm_state)
    {
        case E_POS_READING_ST_WAIT_READ_DONE:
	    /* process the request */
	    ProcessReadDone(ms_status, p_read_done_info);
	    break;

	case E_POS_READING_ST_IDLE:
	case E_POS_READING_ST_WAIT_TRICK_INFO:
	case E_POS_READING_ST_WAIT_TIMESTAMP:
	case E_POS_READING_ST_ERROR:
	    /*
	       we entered an ustable state - enter error state
	       end let destination handle the situation
	    */
	    ReadingFsmSetState(E_POS_READING_ST_ERROR);
	    memset(&read_done_info, 0, sizeof(read_done_info));
	    m_p_attached_dest->ReadDone(this,
                    MS_STATUS_ERROR,
                    &read_done_info);
	    break;

	case E_POS_READING_ST_INVALID:
	case E_POS_READING_ST_LAST:
            MS_ASSERT_ZERO("Invalid  state");
            break;
    }
}


/*---------------------------------------------------------------------------*/
void POSITIONER_FILTER::HandleCancelReadEvent()
/*!<
  \Description: If the positioner delayed the Read request, send a ReadDone
  with zero bytes copied. Otherwise the Read cannot be cancelled and we must
  wait for the ReadDone response from the source. Therefore the cancel request
  can be ignored.
  \Parameters:
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("HandleCancelReadEvent");

    DEST_PULL_READ_DONE_INFO read_done_info;

    memset(&read_done_info, 0, sizeof(read_done_info));

    XDEBUG_TRACE3_1("IN this= %#x\n", this);

    switch (m_reading_fsm_state)
    {
        case E_POS_READING_ST_WAIT_TRICK_INFO:
            /* return to idle */
            ReadingFsmSetState(E_POS_READING_ST_IDLE);

	    /* create a read done response and pass it */
	    read_done_info.header.is_begin_of_file = XFALSE;
	    read_done_info.header.garbage_bytes_before = 0;
	    read_done_info.header.first_packet_number =
		m_current_packet_num64;
	    read_done_info.header.first_packet_time_stamp =
		m_current_time64;
	    read_done_info.header.offset_into_first_packet =
		m_offset_into_first_packet;
	    read_done_info.header.packet_bytes_data = 0; /* no data was read */
	    read_done_info.header.last_packet_time_stamp =
		m_current_time64;
	    read_done_info.header.is_end_of_key_frame = XFALSE;
	    read_done_info.header.is_begin_of_key_frame = XFALSE;
	    read_done_info.header.is_dvb_i_frame = XFALSE;
	    read_done_info.header.i_frame_id = 0;
	    read_done_info.header.garbage_bytes_after = 0;
	    read_done_info.header.is_end_of_file = XFALSE;
	    read_done_info.header.is_discontinuity = XFALSE;
	    read_done_info.header.is_begin_of_reverse_block = XFALSE;
	    read_done_info.header.is_end_of_reverse_block = XFALSE;
	    m_p_attached_dest->ReadDone(this,
			      MS_STATUS_OK,
			      &read_done_info);
            break;

        case E_POS_READING_ST_WAIT_TIMESTAMP:
        case E_POS_READING_ST_WAIT_READ_DONE:
	    /* nothing can be done - ignore and let Read finish */
            break;

	case E_POS_READING_ST_IDLE:
	case E_POS_READING_ST_ERROR:
	    /* assert but ignore */
	    MS_ASSERT_ZERO("CancelRead at unexpected state");
	    break;

	case E_POS_READING_ST_INVALID:
	case E_POS_READING_ST_LAST:
	     /* print error and ignore */
            MS_ASSERT_ZERO("Invalid state");
            break;
    }
}

/*---------------------------------------------------------------------------*/
void POSITIONER_FILTER::BitrateFsmSetState(
    BITRATE_MONITOR_TIMER_FSM_STATE  new_state)
/*!<
  \Description: Changes state in the Bitrate fsm.
  \Parameters:
  \- new_state : the state to switch to.
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("BitrateFsmSetState");

    XDEBUG_TRACE1_2("Changing timer bitrate state FSM from %s to %s",
                    BitRateTimerFsmStateToString(m_bitrate_monitor_state),
                    BitRateTimerFsmStateToString(new_state));

    m_bitrate_monitor_state = new_state;
}

/*---------------------------------------------------------------------------*/
void POSITIONER_FILTER::TrickFsm(
    POSITIONER_TRICK_FSM_EVENT *p_event)
/*!<
  \Description: Positioning info fsm is repo reponsible of retrieving
  the next position paramters. This fsm is also responsible of notifying the
  the destinations about new packet offsets. The net packet offset is sent
  from this fsm since the destination filters need to know this info as
  soon as possible.

  Positioning info is only required in trick modes.

  \Parameters:
  \- p_event : Pointer to the event that occured.
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("TrickFsm");

    /* sanity check */
    MS_ASSERT(
	(m_trick_fsm_state > E_POS_TRICK_ST_INVALID) &&
	(m_trick_fsm_state < E_POS_TRICK_ST_LAST));
    MS_ASSERT((p_event->type > E_POS_TRICK_EV_INVALID) &&
	      (p_event->type < E_POS_TRICK_EV_LAST));

    XDEBUG_TRACE2_3("IN this= %#x received event %s at state %s", this,
                    PositionerTrickFsmEventToString(p_event->type),
		    PositionerTrickFsmStateToString(m_trick_fsm_state));

    /* dispatch the event to the handler */
    switch (p_event->type)
    {
        case E_POS_TRICK_EV_POS_REQUIRED:
            HandleTrickPosRequiredEvent();
            break;

        case E_POS_TRICK_EV_REQ_ENTRIES_DONE:
            HandleRequestEntriesCompleteEvent(
		p_event->data.entries_complete_result);
            break;

	case E_POS_TRICK_EV_ABORT_ENTRIES_REQ:
	    HandleAbortEntriesRequestEvent();
	    break;

	case E_POS_TRICK_EV_INVALID:
	case E_POS_TRICK_EV_LAST:
            MS_ASSERT_ZERO("Invalid event");
            break;
    }
}


/*---------------------------------------------------------------------------*/
void POSITIONER_FILTER::TrickFsmSetState(
    POSITIONER_TRICK_FSM_STATE new_state)
/*!<
  \Description: Changes state in the I frames fsm.
  \Parameters:
  \- new_state : the state to switch to.
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("TrickFsmSetState");

    XDEBUG_TRACE1_2("Changing state in Trick Info FSM from %s to %s",
                    PositionerTrickFsmStateToString(m_trick_fsm_state),
                    PositionerTrickFsmStateToString(new_state));

    m_trick_fsm_state = new_state;
}

/*---------------------------------------------------------------------------*/
void POSITIONER_FILTER::HandleTrickPosRequiredEvent()
/*!<
  \Description: If next position is unknown request more entries.
  \Parameters:
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("HandleTrickPosRequiredEvent");

    MS_STATUS ms_status = MS_STATUS_OK;
    POSITIONER_READING_FSM_EVENT reading_event;

    XDEBUG_TRACE3_1("IN this= %#x\n", this);

    MS_ASSERT(IsInTrickMode());

    switch (m_trick_fsm_state)
    {
        case E_POS_TRICK_ST_IDLE:
	    /* Try to get the info for the next trick chunk */
	    ms_status = GetNextTrickPosParams(
		&m_trick_info.next_pos_trick_status,
		&m_trick_info.next_pos_packet_num64,
		&m_trick_info.next_pos_length,
		&m_trick_info.next_pos_time64);
	    XERR_GO(ms_status == MS_STATUS_OK);


	    /* If the info already exists - just fire new packet offset */
	    switch (m_trick_info.next_pos_trick_status)
	    {
		case E_TRICK_STATUS_OK:
		    SendNewPacketOffsetCommand(
			m_trick_info.next_pos_packet_num64,
			m_trick_info.next_pos_length,
			m_trick_info.next_pos_time64);

		    reading_event.type = E_POS_READING_EV_DONE_RETRIEVING_INFO;
		    ReadingFsm(&reading_event);
		    break;

		case E_TRICK_STATUS_NOT_READY:
		case E_TRICK_STATUS_ERROR:

		    /* change state */
		    TrickFsmSetState(E_POS_TRICK_ST_WAITING_ENTRIES);

		    /* request entries */
		    RequestTrickInfo();
		    break;

		case E_TRICK_STATUS_EDGE_OF_FILE:
		    /*
		     * Reaching here could be done only from configuration changes.
		     * set state to waiting for entries and update the array.
		    */
		    TrickFsmSetState(E_POS_TRICK_ST_WAITING_ENTRIES);
 		    RequestTrickInfo();
		    break;

		case E_TRICK_STATUS_INVALID:
		case E_TRICK_STATUS_LAST:
		    MS_ASSERT_ZERO("Uknown trick result - ignoring");
		    break;
	    }
	    break;

	case E_POS_TRICK_ST_WAITING_ENTRIES:
	case E_POS_TRICK_ST_UPDATE_REQUIRED:
	case E_POS_TRICK_ST_ABORTING:
	    /*
	       new position is required so the current is request is useless.
	       change state to update required state
	    */
	    TrickFsmSetState(E_POS_TRICK_ST_UPDATE_REQUIRED);
	    break;

	case E_POS_TRICK_ST_ERROR:
	    /* change state */
	    TrickFsmSetState(E_POS_TRICK_ST_WAITING_ENTRIES);

	    /* request entries */
	    RequestTrickInfo();
	    break;

	case E_POS_TRICK_ST_INVALID:
	case E_POS_TRICK_ST_LAST:
            MS_ASSERT_ZERO("Invalid state");
            break;
    }

XDEBUG_EXIT_POINT:
    if (ms_status != MS_STATUS_OK)
    {
	TrickFsmSetState(E_POS_TRICK_ST_ERROR);
    }
}

/*---------------------------------------------------------------------------*/
void POSITIONER_FILTER::HandleRequestEntriesCompleteEvent(
    MS_META_STATUS    ms_meta_status)
/*!<
  \Description: If we were waiting for request to entries to complete this
  will trigger a E_POS_READING_EV_TRICK_INFO_READY event.

  If update is required, we will just request for entries again.

  \Parameters:
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("HandleRequestEntriesCompleteEvent");

    MS_STATUS                      ms_status = MS_STATUS_OK;
    POSITIONER_READING_FSM_EVENT   reading_event;
    ITEM_VARIABLE                  item_var;
    XBOOL                          reached_eof = XFALSE;

    XDEBUG_TRACE3_1("IN this= %#x\n", this);


    switch (m_trick_fsm_state)
    {
	case E_POS_TRICK_ST_WAITING_ENTRIES:

	    /*
	       we can mark the info as valid, since it now contains
	       info from metadata
	    */
	    m_trick_info.is_valid = XTRUE;

	    /*
	       if MDI did not found I-frame indexing info, we can
	       dynamically try to switch to time-based I-frame trick modes.

	       TODO: Dynamic switching to time-based trick modes is not
	       supposed to happen (we are not supposed to enter the
	       following if). This is because MDI do not yet tell if
	       they have i-frame indexing info or not.

	       Currently we assume that in MPEG2 we do not have i-frame
	       indexing and we use time-based trick modes without even trying
	       to get i-frame indexing info.

	       In any case, (even if MDI gave us this info), we still
	       do not have implementation to go back from time-based
	       trick modes to i-frame indexing trick modes.
	     */
	    if (m_trick_info.is_i_frame_indexing &&
		(ms_meta_status == MS_META_FAIL_INDEX_ENTRY_NOT_FOUND))
	    {
		/*
		   make sure we are at MPEG2 - in MPEG4 we must have indexing
		   otherwise MPEG4 trick modes would look bad (drivers do not
		   support this and bit rate is too high
		*/
		m_p_item->GetVariable(
		    E_ITEM_VAR_TYPE_VIDEO_ENCODING_TYPE,
		    &item_var);
		MS_ASSERT(item_var.u.video_encoding.type ==
			  E_ITEM_VIDEO_ENCODING_TYPE_MPEG2);

		/* mark that we will no longer try to get entries from MDI. */
		m_trick_info.is_i_frame_indexing = XFALSE;
		RequestTrickInfo();
	    }
	    else if ((m_trick_info.is_i_frame_indexing &&
		 (ms_meta_status != MS_META_SUCCESS)) ||
		((!m_trick_info.is_i_frame_indexing) &&
		 (ms_meta_status != MS_META_SUCCESS) &&
		 (ms_meta_status != MS_META_WARN_BEFORE_BEGIN) &&
		 (ms_meta_status != MS_META_WARN_AFTER_END)))
	    {
		/* failed to get info from metadata -
		   raise an error to the main state machine */
		XDEBUG_ERR1_1("RequestEntries failed - ms_meta_status = %s",
			      MsMetaStatusToString(ms_meta_status));
		XERR_RAISE(ms_status,
			   MS_COMMON::ConvertMdiStatus(ms_meta_status));
	    }

	    /* no errors - go process new data */
	    else
	    {
		/*
		   get the next chunk params in order to check that the chunk
		   params indeed are available and to notify of a new packet offset
		*/
		ms_status = GetNextTrickPosParams(
		    &m_trick_info.next_pos_trick_status,
		    &m_trick_info.next_pos_packet_num64,
		    &m_trick_info.next_pos_length,
		    &m_trick_info.next_pos_time64);

		XERR_GO(ms_status == MS_STATUS_OK);

		/* if info found or we reached EOF in MDI - return to idle */
		switch (m_trick_info.next_pos_trick_status)
		{
		    case E_TRICK_STATUS_OK:
			/* send new packet offset */
			SendNewPacketOffsetCommand(
			    m_trick_info.next_pos_packet_num64,
			    m_trick_info.next_pos_length,
			    m_trick_info.next_pos_time64);

			/* change to idle state */
			TrickFsmSetState(E_POS_TRICK_ST_IDLE);

			/* notifying reading fsm about the new info */
			reading_event.type = E_POS_READING_EV_DONE_RETRIEVING_INFO;
			ReadingFsm(&reading_event);
			break;

		    case E_TRICK_STATUS_EDGE_OF_FILE:
			if(! IS_I_FRAME_TM(m_config_params.mode))
			{
			    /* in smooth rewind there in no extra skip to be made at edge,
			       so this is the last skip. */
			    XDEBUG_TRACE1_0("smooth_rewind: reached_eof. "
					    "set is_last_skip=XTRUE");
			    m_trick_info.is_last_skip = XTRUE;
			    m_trick_info.made_last_skip = XTRUE;
			    reached_eof = XTRUE; /* set flag. (this way bof flow in
						    smooth rewing would be like in i frames) */
			}
			else /* I Frame TM */
			{
			    /*
			     * we'll quiry whether the last I-Frame was displayed , if not ,
			     * we'll set the entires to point to the last
			     * I-Frame (whether EOF/BOF ) and continue the flow by
			     * asking MDI to retireve the 'new' information about the position
			     * in the file we're in .
			     */

			    if (WasLastIFrameReached() == XTRUE)
			    {
				/* set flag */
				reached_eof = XTRUE;
			    }
			    else /* have not reached last I frame yet */
			    {
				/*
				 * set the entires to point to the last possible I-Frame
				 * to display. If did not succeed to skip to last I-frame
				 * conclude that we reached eof.
				 */
				reached_eof = XBOOLIFY(!SetSkipToLastIFrame());

				/* if operation succeeded, update entries */
				if (reached_eof == XFALSE)
				{
				    /*
				     * after pointing to the correct I-Frame , go over and
				     * try to reteive MDI information about our position.
				     */
				    RequestTrickInfo();
				}
			    }
			} /* end of if I Frame TM */

			if (reached_eof == XTRUE)
			{
			    XDEBUG_TRACE1_0("continue edge of file flow ");

			    /* change to idle state */
			    TrickFsmSetState(E_POS_TRICK_ST_IDLE);

			    /* notifying reading fsm about the new info */
			    reading_event.type = E_POS_READING_EV_DONE_RETRIEVING_INFO;
			    ReadingFsm(&reading_event);
			}
			break;

		    case E_TRICK_STATUS_NOT_READY:
			MS_ASSERT_ZERO(
			    "I-frames not found after filling the buffer This usually "
			    "means that the buffering and the current position reported "
			    "to MDI, are very far from each other");
			/* Error:
			   this will cause trick modes not to continue but next
			   change speed/position (configure) should get us out of
			   this situation. */
			XERR_RAISE(ms_status, MS_STATUS_ERROR);
			break;

		    case E_TRICK_STATUS_ERROR:
		    case E_TRICK_STATUS_INVALID:
		    case E_TRICK_STATUS_LAST:
			MS_ASSERT_ZERO("Invalid status");
			XERR_RAISE(ms_status, MS_STATUS_ERROR);
			break;
		}
	    }
	    break;

	case E_POS_TRICK_ST_UPDATE_REQUIRED:
	    /* update was requested */
	    TrickFsmSetState(E_POS_TRICK_ST_WAITING_ENTRIES);

	    /* update entries array again */
	    RequestTrickInfo();
	    break;

	case E_POS_TRICK_ST_ABORTING:
	    /* If we were at aborting state, need to discard the completed
	       entries, move to idle state */
	    TrickFsmSetState(E_POS_TRICK_ST_IDLE);
	    break;

	case E_POS_TRICK_ST_IDLE:
	    /* when passing from IFrame TM to smooth, it may happen that we
	       get a RequestEntriesCompleteEvent callback, when we are already
	       in smooth. @todo - define it properly in trickmode fsm */
	    XDEBUG_WARN2_0("HandleRequestEntriesCompleteEvent at Idle state. "
			   "May happen in transition from iframe tm to smooth");
	    break;
	case E_POS_TRICK_ST_ERROR:
	    MS_ASSERT_ZERO("Unexpected event - ignoring");
	    break;

	case E_POS_TRICK_ST_INVALID:
	case E_POS_TRICK_ST_LAST:
	    MS_ASSERT_ZERO("Invalid state");
	    XERR_RAISE(ms_status, MS_STATUS_ERROR);
	    break;
    }

XDEBUG_EXIT_POINT:
    if (ms_status != MS_STATUS_OK)
    {
	/* set next trick info status to error */
	m_trick_info.next_pos_trick_status = E_TRICK_STATUS_ERROR;

	/* switch to error state */
	TrickFsmSetState(E_POS_TRICK_ST_ERROR);

	/* notify reading fsm */
	reading_event.type = E_POS_READING_EV_DONE_RETRIEVING_INFO;
	ReadingFsm(&reading_event);
    }
}

/*---------------------------------------------------------------------------*/
void POSITIONER_FILTER::HandleAbortEntriesRequestEvent()
/*!<
  \Description: Abort any request for entries. This is result of POSITIONER_UnConfigure
  and all replies from MDI regarding entries should be discarded after this event.

  \Parameters:
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("HandleAbortEntriesRequestEvent");

    XDEBUG_TRACE3_1("IN this= %#x\n", this);

    switch (m_trick_fsm_state)
    {
	case E_POS_TRICK_ST_WAITING_ENTRIES:
	case E_POS_TRICK_ST_UPDATE_REQUIRED:
	    /* move to aborting state, in order to ignore the async reply
	       from MDI_SERVER when it arrives */
	    TrickFsmSetState(E_POS_TRICK_ST_ABORTING);
	    break;

	case E_POS_TRICK_ST_ABORTING:
	case E_POS_TRICK_ST_IDLE:
	    /* no need to do anything. Not waiting for async reply from MDI */
	    break;

	case E_POS_TRICK_ST_ERROR:
	    MS_ASSERT_ZERO("Unexpected event - ignoring");
	    break;

	case E_POS_TRICK_ST_INVALID:
	case E_POS_TRICK_ST_LAST:
	    MS_ASSERT_ZERO("Invalid state");
	    break;
    }

    return;
}

/*---------------------------------------------------------------------------*/
XBOOL POSITIONER_FILTER::ValidateConfigureParams(
    POSITIONER_CONFIG_PARAMS *p_params)

/*!<
  \Description: Returns XTRUE if the configure parameters are feasible.
  \Parameters:
  \- p_params : pointer to the positioning parameters
  \Returns: Returns XTRUE if the configure parameters are feasible.
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("ValidateConfigureParams");
    ITEM_VARIABLE item_var;
    ITEM_VARIABLE item_var_enc; /* for video encoding type */

    int gop_size_in_milli = 0;
    unsigned int min_smooth_rewind_injection_time = 0;

    if (XI64Negative(&p_params->start_packet_num64) ||
	XI64Negative(&p_params->start_time64))
    {
	return XFALSE;
    }

    switch (p_params->mode)
    {
	case E_PB_MODE_DSFF:
	    if (p_params->params.dsff_config_params.time_between_skips <=
		p_params->params.dsff_config_params.time_length_of_chunk)
	    {
		return XFALSE;
	    }
	    break;
	case E_PB_MODE_REVERSE_BLOCKS:
            m_p_item->GetVariable(
		E_ITEM_VAR_TYPE_STREAM_BITRATE,
		&item_var);
            m_p_item->GetVariable(
		E_ITEM_VAR_TYPE_VIDEO_ENCODING_TYPE,
		&item_var_enc);
	    /* smooth rewind is supported only on Mpeg2 */
	    MS_ASSERT(item_var_enc.u.video_encoding.type == E_ITEM_VIDEO_ENCODING_TYPE_MPEG2);
	    gop_size_in_milli = Mpeg2GopSizeInMilli;

	    /* minimum injection in smooth rewind:
	       1. overlap time requested by drivers (in millis)
	       2. "Net Injection" - according to CDI, should be at least 1 GOP.
	       Since no GOP indexing available, we should inject 2 GOPs size.
	    */
	    min_smooth_rewind_injection_time = (2 * gop_size_in_milli) +
		p_params->params.reverse_blocks_config_params.overlap_in_milli;


            /* we have to make sure that for the given bitrate,  minimum time
	       that has to be injected in smooth rewind, can fit into the
	       maximum injection size */
	    if ((min_smooth_rewind_injection_time *
		  ((8 * item_var.u.stream_bitrate.bitrate) / 1000)) /* -> Bites/sec */
		>  p_params->params.reverse_blocks_config_params.max_injection)
	    {
		XDEBUG_ERR1_4(
		    "Smooth Rewind is impossible for given values: "
		    "stream: bitrate = %ld (kbit_per_sec), gop size = %ldms, "
		    "drivers' overlap = %dms. "
		    "max reverse injection should be bigger than %d",
		    item_var.u.stream_bitrate.bitrate,
		    gop_size_in_milli,
		    p_params->params.reverse_blocks_config_params.overlap_in_milli,
		    p_params->params.reverse_blocks_config_params.max_injection);

		MS_ASSERT_ZERO("Smooth Rewind impossible for given values");
		return XFALSE;
	    }
	    break;
	case E_PB_MODE_I_FRAMES_FORWARD:
	case E_PB_MODE_I_FRAMES_REVERSE:
	case E_PB_MODE_SMOOTH:
	    /* no special thing to check */
	    break;
	case E_PB_MODE_INVALID:
	case E_PB_MODE_LAST:
	    MS_ASSERT_ZERO(
		"Unknown type of playback mode in config params");
	    break;

    }
    return XTRUE;
}

/*---------------------------------------------------------------------------*/
XBOOL POSITIONER_FILTER::IsInTrickMode()
/*!<
  \Description: Returns XTRUE if the positioner is currently running in trick
  mode and XFALSE otherwise.
  \Parameters:
  \Returns: XTRUE if the positioner is current running is smooth
    playback and XFALSE otherwise.
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("IsInTrickMode");

    XDEBUG_TRACE3_0("");

    if (IsInForwardTrickMode() || IsInReverseTrickMode())
    {
	return XTRUE;
    }
    return XFALSE;
}

/*---------------------------------------------------------------------------*/
XBOOL POSITIONER_FILTER::IsInForwardTrickMode()
/*!<
  \Description: Returns XTRUE if the positioner is currently running in
  forward trick mode and XFALSE otherwise.
  \Parameters:
  \Returns: XTRUE if the positioner is current running is smooth
    playback and XFALSE otherwise.
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("IsInForwardTrickMode");

    XDEBUG_TRACE3_0("");

    if ((m_config_params.mode == E_PB_MODE_I_FRAMES_FORWARD) ||
	(m_config_params.mode == E_PB_MODE_DSFF))
    {
	return XTRUE;
    }
    return XFALSE;
}


/*---------------------------------------------------------------------------*/
XBOOL POSITIONER_FILTER::IsInReverseTrickMode()
/*!<
  \Description: Returns XTRUE if the positioner is currently running in
  reverse trick mode and XFALSE otherwise.
  \Parameters:
  \Returns: XTRUE if the positioner is current running is smooth
    playback and XFALSE otherwise.
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("IsInReverseTrickMode");

    XDEBUG_TRACE3_0("");

    if ((m_config_params.mode == E_PB_MODE_I_FRAMES_REVERSE) ||
	(m_config_params.mode == E_PB_MODE_REVERSE_BLOCKS))
    {
	return XTRUE;
    }
    return XFALSE;
}


/*---------------------------------------------------------------------------*/
XBOOL POSITIONER_FILTER::IsTrickSkipRequired()
/*!<
  \Description: Checks if the positioner filter is now processing a new chunk.
  This happens if the positioner is starting a new non-continuous strategy or
  if last chunk has been fully processed.
  \Parameters:
  \Returns: XTRUE if the positioner filter is processing a new chunk;
  Otherwise false.
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("IsTrickSkipRequired");

    XDEBUG_TRACE3_0("");

    if (m_bytes_till_trick_skip == 0)
    {
        return XTRUE;
    }
    return XFALSE;
}

/*---------------------------------------------------------------------------*/
void POSITIONER_FILTER::PrepareTrickPosition(
    _in_ XI64              *p_start_packet_number,
    _in_ int               number_of_packets,
    _in_ XI64              *p_start_packet_time)
/*!<
  \Description:
  Handles the case in which we are jumping to a new position (i.e. - new
  Glock, new Iframe, new smooth rewind block).
  Updates the params of the new chunk and asks the source to
  set the position to the beginning of the chunk.
  \Parameters:
  \- p_start_packet_number : the packet number of the first packet in the chunk.
  \- number_of_packets : the length of the chunk in packets.
  \- p_start_packet_time : the time of the first packet in the new chunk.
  \Returns: void
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("PrepareTrickPosition");

    SRC_CMD set_pos_cmd;

    /* Update current chunk params */
    m_current_packet_num64 = *p_start_packet_number;
    m_current_time64 = *p_start_packet_time;
    m_offset_into_first_packet = 0;
    m_bytes_till_trick_skip =
	number_of_packets*m_p_item->GetPacketSize();
    MS_ASSERT(number_of_packets > 0);

    XDEBUG_TRACE3_2("Skipping to new position at (%ld, %lu)",
		    MSUTILS::XI64Hi(p_start_packet_number),
		    MSUTILS::XI64Low(p_start_packet_number));

    /* skip to start of chunk */
    set_pos_cmd.tag = E_SRC_CMD_SET_POSITION_TAG;
    set_pos_cmd.data.set_position_data.position = *p_start_packet_number;

    m_p_attached_src->Command(this, &set_pos_cmd);

    /* increament the number of trick skips */
    AdvanceToNextSkip(&m_trick_info);

    /* mark that we have skipped. */
    m_has_skipped = XTRUE;
    return;
}


/*---------------------------------------------------------------------------*/
MS_STATUS POSITIONER_FILTER::GetNextTrickPosParams(
    _out_ TRICK_STATUS      *p_result,
    _out_ XI64              *p_start_packet_number,
    _out_ int               *p_number_of_packets,
    _out_ XI64              *p_start_packet_time)
/*!<
  \Description: Gets the start packet number and the length of the next chunk to
  process. The next chunk is determined by the current playback mode.
  If the mdi information, required to resolve the next chunk params,
  is missing, p_paramters_found is filled with false.

  \Parameters:
  \- p_result : will specify whether the info was found, missing or
                we reached edge of file
  \- p_start_packet_number : will store the packet number of the first packet
  in the next chunk
  \- p_number_of_packets : will store the number of packet in the next chunk.
  \- p_start_packet_time : will store the time of the first packet in the chunk.
  \Returns: MS_STATUS_OK, MS_STATUS_ERROR
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("GetNextTrickPosParams");

    MS_STATUS ms_status = MS_STATUS_OK;

    XDEBUG_TRACE3_0("");

    /* Get the next chunk params according to the current mode */
    switch (m_config_params.mode)
    {
	case E_PB_MODE_SMOOTH:
	    MS_ASSERT_ZERO("No chunks in smooth");
	    XERR_RAISE(ms_status, MS_STATUS_ERROR);
	    break;
	case E_PB_MODE_I_FRAMES_FORWARD:
	case E_PB_MODE_I_FRAMES_REVERSE:
	    GetNextDisplayedIFrameParams(
		p_result,
		p_start_packet_number,
		p_number_of_packets,
		p_start_packet_time);
	    break;
	case E_PB_MODE_REVERSE_BLOCKS:
	    GetNextSmoothRewindBlockParams(
		p_result,
		p_start_packet_number,
		p_number_of_packets,
		p_start_packet_time);
	    break;
	case E_PB_MODE_DSFF:
	    GetNextDSFFChunkParams(
		p_result,
		p_start_packet_number,
		p_number_of_packets,
		p_start_packet_time);
	    break;
	default:
	    MS_ASSERT_ZERO("Unknown mode");
	    break;
    }

XDEBUG_EXIT_POINT:
    return ms_status;
}



/*---------------------------------------------------------------------------*/
void POSITIONER_FILTER::GetNextDisplayedIFrameParams(
    _out_ TRICK_STATUS      *p_result,
    _out_ XI64              *p_start_packet_number,
    _out_ int               *p_number_of_packets,
    _out_ XI64              *p_start_packet_time)
/*!<
  \Description: Gets the start packet number and the length of the next I-frame
  that shoule be displayed. This method should only be called during i-frames
  only playback mode. The next i-frame that should be displayed is determined
  by the playback direction and the legnth of the skip.
  If the information about the next i-frame that should be displayed is
  missing, p_paramters_found is filled with false.
  \Parameters:
  \- p_result : will specify whether the info was found, missing or
                we reached edge of file
  \- p_start_packet_number : will store the packet number of the first packet
  in the next displayed i-frame
  \- p_number_of_packets : will store the number of packets in the next
  displayed I-frame
  \- p_start_packet_time : will store the time of the first packet in the chunk
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("GetNextDisplayedIFrameParams");

    META_ENTRY *p_meta_entry;
    XI64 time64;

    XDEBUG_TRACE3_1("IN this= %#x\n", this);

    /* Make sure that this method was called in i-frames only mode */
    MS_ASSERT(
	(m_config_params.mode == E_PB_MODE_I_FRAMES_FORWARD) ||
	(m_config_params.mode == E_PB_MODE_I_FRAMES_REVERSE));

    /* if equals to true , it means that we don't need to
       continue as we've nothing to receive from MD. we should
       clean all and exit somehow...   */
    if(CalculateNextSkipTime(&time64) == XFALSE)
    {
	XDEBUG_TRACE2_0("request to getNextDisplayedIFrameParams , turn on edge of file");
	*p_result = E_TRICK_STATUS_EDGE_OF_FILE;
    }
    else
    {
	/* get the entry of the i-frame closest to the required time */
	p_meta_entry = GetIFrameByTime(&time64);
	if (p_meta_entry == NULL)
	{
	    /* info not found - find the reason and return it */
	    *p_result = E_TRICK_STATUS_NOT_READY;

	    /* check for EOF.
	       If there is a valid entries array but i-frame not found,
	       this means that i-frames info is not updated - info is missing.
	       (In DVB i-frames we did not find an entry if our only entry
	       didn't match)
	    */

	    if ((m_trick_info.is_i_frame_indexing) &&
		m_trick_info.is_valid &&
		(NumMDIEntriesToRequest > m_trick_info.num_entries))
	    {
		/*
		   if we are in forward trick modes and have reached the last
		   entries forward direction
		   or
		   if we are in reverse trick modes and have reached the
		   last entries in backward direction
		   then we reached edge of file
		*/
		if ((IsInForwardTrickMode() &&
		     m_trick_info.are_next_entries)
		    ||
		    (IsInReverseTrickMode() &&
		     !m_trick_info.are_next_entries))
		{
		    XDEBUG_TRACE1_1(
			"Cannot find next entry - reached edge of file, "
			"num_entries=%d",
			m_trick_info.num_entries);

		    *p_result = E_TRICK_STATUS_EDGE_OF_FILE;
		}
	    }
	    /* detect EOF when no-i-frame-indexing */
	    else if ((m_trick_info.is_i_frame_indexing == XFALSE) &&
		     (m_mdi_time_based_i_frames_eof || m_mdi_time_based_i_frames_bof))
	    {
		XDEBUG_TRACE1_0("no i-frame indexing - reached edge of file");

		*p_result = E_TRICK_STATUS_EDGE_OF_FILE;
	    }
	    else
	    {
		/* just to suppress MISRA.IF.NO_ELSE warning */
	    }

	    XDEBUG_TRACE3_1("i-frame info status: %s",
			    (*p_result == E_TRICK_STATUS_EDGE_OF_FILE) ?
			    "edge" : "i-frame info missing");
	}
	else /* we did find an entry */
	{
	    /* set the result to ok since we found the i-frame */
	    *p_result = E_TRICK_STATUS_OK;

	    /* get the i-frame's parameters */
	    GetIFrameParams(p_meta_entry,
			    p_start_packet_number,
			    p_number_of_packets,
			    p_start_packet_time);

#if defined(MS_INJECTS_MPEG4_EOS_PACKET)
	    /*
	       workaround for MPEG4 on Broadcom - read one more packet
	       which will be the EOS packet
	    */
	    *p_number_of_packets = (*p_number_of_packets) + 1;
#endif

#if PRINT_I_FRAME_PARAMS
	    XDEBUG_TRACE1_6("next displayed I-frame params are: time (%lu, %ld) "
			" packet number (%ld, %lu), num_packets %d (%d Mbits)",
			    MSUTILS::XI64Hi(p_start_packet_time),
			    MSUTILS::XI64Low(p_start_packet_time),
			    MSUTILS::XI64Hi(p_start_packet_number),
			    MSUTILS::XI64Low(p_start_packet_number),
			    *p_number_of_packets,
			    CONVERT_PACKET_TO_MBITS(*p_number_of_packets));
#else
	    XDEBUG_TRACE3_6("next displayed I-frame params are: time (%lu, %ld) "
			    " packet number (%ld, %lu), num_packets %d (%d Mbits)",
			    MSUTILS::XI64Hi(p_start_packet_time),
			    MSUTILS::XI64Low(p_start_packet_time),
			    MSUTILS::XI64Hi(p_start_packet_number),
			    MSUTILS::XI64Low(p_start_packet_number),
			    *p_number_of_packets,
			    CONVERT_PACKET_TO_MBITS(*p_number_of_packets));
#endif


	}
    }
    return;
}

/*---------------------------------------------------------------------------*/
XBOOL POSITIONER_FILTER::IsNextSkipValid()
/*!<
  \Description: returns whether next skip is still valid
  \Parameters:
  \- p_next_skip_time : will store the time of the next skip
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("IsNextSkipValid");

    /* next skip is not valid only if we are at the last skip
       and we already did it */
    if((IsLastSkip(&m_trick_info) == XTRUE) &&
       (WasLastSkipMade(&m_trick_info) == XTRUE))
    {
	XDEBUG_TRACE1_0("no next skip");
	return XFALSE;
    }

    XDEBUG_TRACE1_0("next skip exists");
    return XTRUE;
}


/*---------------------------------------------------------------------------*/
XBOOL POSITIONER_FILTER::CalculateNextSkipTime(
    _out_ XI64               *p_next_skip_time)
/*!<
  \Description: calculate the time for the next i-frame to display
  \Parameters:
  \- p_next_skip_time : will store the time of the next skip
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("CalculateNextSkipTime");
    XI64 temp64;
    XBOOL shouldCalcNextSkip = XTRUE ;

    if(IsLastSkip(&m_trick_info) == XTRUE)
    {
	if(WasLastSkipMade(&m_trick_info) == XTRUE)
	{
	    XDEBUG_TRACE1_0("Calculate next skip time , return XFLASE ");
	    shouldCalcNextSkip  = XFALSE;
	}
	else
	{
	    XDEBUG_TRACE1_0("Calculate next skip time , return XTRUE");
	    XI64Set(p_next_skip_time , &m_trick_info.last_skip_time64);
	}
    }
    else
    {
	/*  time64 = first_i_frame_time +
	   (time_between_skips * num_skips) * direction */
	XI64SetLong(p_next_skip_time, 0, m_trick_info.num_skips);
	XI64SetLong(
	    &temp64,
	    0,
	    m_config_params.params.i_frames_config_params.time_between_skips);

	XI64Mul(p_next_skip_time, p_next_skip_time, &temp64);

	if (m_config_params.mode == E_PB_MODE_I_FRAMES_REVERSE)
	{
	    XI64Mul(p_next_skip_time, p_next_skip_time, &ms_minus_one64);
	}
	XI64Add(p_next_skip_time, p_next_skip_time, &m_config_params.start_time64);
    }
    return shouldCalcNextSkip ;
}

/*---------------------------------------------------------------------------*/
void POSITIONER_FILTER::CalculateNextEndOfBlockTime(
    _out_ XI64               *p_block_end_time)
/*!<
  \Description: calculate the end time of the next smooth rewind block to inject.
  end time is:
  if it's the the first block -> block end time is the user's start time.
  else -> block end time is the last block start time + overlap
  \Parameters:
  \- p_block_end_time : will store the time of the next skip
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("CalculateNextEndOfBlockTime");
    XI64 overlap_in_milli64 = ms_zero64;

    XI64                 block_size_in_milli64 = ms_zero64;
    XULONG               block_non_overlaped_part = 0;
    ITEM_VARIABLE item_var_enc; /* for video encoding type */

    XI64SetLong(
	&overlap_in_milli64,
	0,
	m_config_params.params.reverse_blocks_config_params.overlap_in_milli);

    /* next smooth rewind trick info is based on previous block
       beginning, or on initial position */
    MS_ASSERT((m_trick_info.block_entry.is_valid == XTRUE) ||
		  (m_trick_info.num_skips == FIRST_SKIP));

    if((m_trick_info.num_skips == FIRST_SKIP) &&
       (m_trick_info.block_entry.is_valid == XFALSE))
    {
	XDEBUG_TRACE1_0("first smooth rewind Trick Info.");
	/* end of block time is the initial position */
	*p_block_end_time = m_config_params.start_time64;
    }
    else
    {
	XDEBUG_TRACE1_1("%d smooth rewind Trick Info.",
			m_trick_info.num_skips);

       /* block_size_in_milli=end_time-start_time */
	XI64Sub(&block_size_in_milli64,
		&m_trick_info.block_entry.end_time,
		&m_trick_info.block_entry.start_time);

        /* sanity check - block_size_in_mili is not more than one long */
	MS_ASSERT(MSUTILS::XI64Hi(&block_size_in_milli64) == 0);

	if (MSUTILS::XI64Low(&block_size_in_milli64) >
	    m_config_params.params.reverse_blocks_config_params.overlap_in_milli)
	{
	    block_non_overlaped_part = MSUTILS::XI64Low(&block_size_in_milli64) -
		m_config_params.params.reverse_blocks_config_params.overlap_in_milli;
	}
	else
	{
	    block_non_overlaped_part = 0;
	}

	m_p_item->GetVariable(
	    E_ITEM_VAR_TYPE_VIDEO_ENCODING_TYPE,
	    &item_var_enc);
	/* smooth rewind is supported only on Mpeg2 */
	MS_ASSERT(item_var_enc.u.video_encoding.type == E_ITEM_VIDEO_ENCODING_TYPE_MPEG2);

	/* if start time is not "0" and the non overlap area in the
	   slock is not less than one GOP in millis, then add the overlap to the end time */
	if(!XI64Equal0(&m_trick_info.block_entry.start_time) &&
	   ((XLONG)block_non_overlaped_part >= Mpeg2GopSizeInMilli))
	{
	    /* end of block time is the last blocks' start time + overlap */
	    XI64Add(p_block_end_time,
		    &m_trick_info.block_entry.start_time,
		    &overlap_in_milli64);
	}
	else
	{
	    /* if previous block start time is 0, do no add overlap,
	       it's over. */
	    XDEBUG_TRACE1_0("-MS_SMOOTH_REWIND- overlap wasn't taken in account !!!!");
	    XI64Set(p_block_end_time,
		    &m_trick_info.block_entry.start_time);
	}
    }
    return;
}

/*---------------------------------------------------------------------------*/
void POSITIONER_FILTER::GetIFrameParams(
    _in_  META_ENTRY        *p_meta_entry,
    _out_ XI64              *p_start_packet_number,
    _out_ int               *p_number_of_packets,
    _out_ XI64              *p_start_packet_time)
/*!<
  \Description: Get the I-frame start packet number and time, and the
  length of the I-frame for the given metadata entry.
  NOTE: the I-frame may go back a few packets and may continue a few packets
  after the end of the i-frame in order to meet the read requirements of the
  destination (this will allow the destination to use DMA)
  \Parameters:
  \- p_meta_entry : The entry the describes the I-frame.
  \- p_start_packet_number : will store the packet number of the previous GOP
  \- p_number_of_packets: will store the number of packets in the previous GOP
  \- p_start_packet_time : will store the time of the first packet in the chunk
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("GetIFrameParams");

    XI64 temp64;
#if 0
    int lcm;
    DEST_QUERY dest_query;
#endif

    XDEBUG_TRACE3_7("META_ENTRY: packetNum = (%ld, %lu), time = (%ld, %lu), "
		    "frameLength = %lu(packets), type = %d, reserved = %d",
		    MSUTILS::XI64Hi(&p_meta_entry->packetNum),
		    MSUTILS::XI64Low(&p_meta_entry->packetNum),
		    MSUTILS::XI64Hi(&p_meta_entry->time),
		    MSUTILS::XI64Low(&p_meta_entry->time),
		    p_meta_entry->frameLength,
		    p_meta_entry->type,
		    p_meta_entry->reserved);

    /* get the packet time */
    *p_start_packet_time = p_meta_entry->time;

    /* get the start packet number */
    *p_start_packet_number = p_meta_entry->packetNum;

    /* move back the start packet number to prevent alignment problems */

    /*
       We depend on the fact that chunk input alignment DIVIDES sector. (16|512)

       The purpose of this going back with i-frame start, is so that
       the i-frame start will be in a place "pushable" to display chunk.

       1) the start address we have is 16 aligned.
       2) however, the disksrc will not read from the file location we requested
          here, but will go back to sector start (seeks are possible every 512B).
	  So we after disk read will not push from this start address,
	  but from the address +  the garbage disk adds.
       3) we want to be sure the address after garbage is also "pushable",
          so we have to make sure that the garbage disk adds divides by 16.
       4) we moved backwards here to a location in file FROM FILE START
          which is both packet start and divides in 16.
       5) disk will go back a little bit more, to a place FROM FILE START
          which is (512*X).
	  But it will also be dividable by 16, as 16 divides 512.

       ####   NOTE   ####

       This code is useless.
       we took care of the garbage before, for display_chunk only (as
       in display input data must be continuous so cannot skip garbage.)
       However, we may have garbage after (due to disk quantum).
       So next read might not be in lcm(16, pkt).
       So buffer pump used to pad the end of chunk up to lcm(16, pkt).
       However, the address would be then non-4K-aligned, so disk will
       use intermediate buffer - so why bother do all this.
     */
#if 0
    if (XFALSE)
    {
	/*
	   Set the start packet to the lcm of packet and sector size
	   or lcm of packet and required alignment (the lower)
	*/
	/* TODO: Add query for sector size and put it in a job */
	dest_query.tag = E_DEST_QUERY_TAG_READ_REQUIREMENTS;
	m_p_attached_dest->QueryProp(this, &dest_query);
	/*
	   since the destination also needs to receive whole packets
	   the required alignment for each push is actually the lcm of the
	   required alignment in bytes and the packet size in bytes
	   todo: check sector size dynamically
	*/
	lcm = MSUTILS::Lcm(
	    m_p_item->GetPacketSize(),
	    MIN(dest_query.data.read_requirements_data.alignment_bytes, 512));

	XI64SetLong(&temp64, 0, lcm/ITEM_GetPacketSize(m_p_item));
	XI64Div(p_start_packet_number, p_start_packet_number, &temp64);
	XI64Mul(p_start_packet_number, p_start_packet_number, &temp64);
    }
#endif

    /* Get the length. */
    if (p_meta_entry->frameLength > 0)
    {
	/* add number of packets from start of lcm to packet count,
	   if start point was moved back above. */
	XI64Sub(&temp64, &p_meta_entry->packetNum, p_start_packet_number);
	MS_ASSERT(MSUTILS::XI64Hi(&temp64) == 0);
	*p_number_of_packets = p_meta_entry->frameLength + MSUTILS::XI64Low(&temp64);
    }
    else /* i-frames length is not known - use heuristic */
    {
	MS_ASSERT_ZERO("heuristic i-frame length estimation not expected");
	*p_number_of_packets = MaxEstimationOfIFrame;
    }

    XDEBUG_TRACE3_3("Moved back start pkt: packetNum = (%ld, %lu), "
		    "frameLength = %d(packets)",
		    MSUTILS::XI64Hi(p_start_packet_number),
		    MSUTILS::XI64Low(p_start_packet_number),
		    *p_number_of_packets);
    return;
}

/*---------------------------------------------------------------------------*/
void POSITIONER_FILTER::GetNextSmoothRewindBlockParams(
    _out_ TRICK_STATUS      *p_result,
    _out_ XI64              *p_start_packet_number,
    _out_ int               *p_number_of_packets,
    _out_ XI64              *p_start_packet_time)
/*!<
  \Description: Gets the start packet number and the length of the next
  smooth rewind block to inject
  If the information about the next smooth rewind block is missing,
  p_result is filled with false.
  \Parameters:
  \- p_result : will specify whether the info was found, missing or
                we reached edge of file
  \- p_start_packet_number : will store the packet number of the block
  \- p_number_of_packets: will store the number of packets in the block
  \- p_start_packet_time : will store the time of the first packet in the block
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("GetNextSmoothRewindBlockParams");
    XI64 number_of_packets64 = ms_minus_one64;
    XBOOL block_entry_found = XFALSE;

    /* sanity: make sure that this method was called in smooth rewind */
    MS_ASSERT((m_config_params.mode == E_PB_MODE_REVERSE_BLOCKS) &&
	      (m_trick_info.num_entries == 0));

    /* check if the next block's end time was already updated in trick_info,
       that it is the correct skip number, and that last skip was not done yet */
    if ((m_trick_info.block_entry.is_valid == XTRUE) &&
	(m_trick_info.block_entry.skip_num == m_trick_info.num_skips))
    {
	XDEBUG_TRACE1_9("found block entry of skip num %d. start: time=(%ld,%lu) "
			"packet=(%ld,%lu). end: time=(%ld,%lu) packet=(%ld,%lu)",
			m_trick_info.num_skips,
			MSUTILS::XI64Hi(&m_trick_info.block_entry.start_time),
			MSUTILS::XI64Low(&m_trick_info.block_entry.start_time),
			MSUTILS::XI64Hi(&m_trick_info.block_entry.start_packet_num),
			MSUTILS::XI64Low(&m_trick_info.block_entry.start_packet_num),
			MSUTILS::XI64Hi(&m_trick_info.block_entry.end_time),
			MSUTILS::XI64Low(&m_trick_info.block_entry.end_time),
			MSUTILS::XI64Hi(&m_trick_info.block_entry.end_packet_num),
			MSUTILS::XI64Low(&m_trick_info.block_entry.end_packet_num));
	block_entry_found = XTRUE;
    }
    else
    {
	XDEBUG_TRACE1_4("block entry matching skip num %d was NOT found. "
			"block entry: valid=%s, skip_num=%d, made_last_skip=%s",
			m_trick_info.num_skips,
			XBOOL_TO_STRING(m_trick_info.block_entry.is_valid),
			m_trick_info.block_entry.skip_num,
			XBOOL_TO_STRING(WasLastSkipMade(&m_trick_info)));
    }

    if(block_entry_found == XFALSE)
    {
	/* info not found - find the reason and return it */
	/* detect EOF when no-i-frame-indexing */
	if ((m_mdi_time_based_i_frames_eof || m_mdi_time_based_i_frames_bof))
	{
	    *p_result = E_TRICK_STATUS_EDGE_OF_FILE;
	}
	else
	{
	    /* info just not ready yet */
	    *p_result = E_TRICK_STATUS_NOT_READY;
	}
	XDEBUG_TRACE1_1("smooth rewind info status: %s",
			(*p_result == E_TRICK_STATUS_EDGE_OF_FILE) ?
			"edge of file" : "block info missing");
    }
    else
    {
	*p_result = E_TRICK_STATUS_OK;

	/* get the block start time */
	*p_start_packet_time = m_trick_info.block_entry.start_time;

	/* get the block start packet number */
	*p_start_packet_number = m_trick_info.block_entry.start_packet_num;

	MS_ASSERT(XI64GE(&m_trick_info.block_entry.end_packet_num,
			     &m_trick_info.block_entry.start_packet_num));
	/* Get the length */
	XI64Sub(&number_of_packets64,
		&m_trick_info.block_entry.end_packet_num,
		&m_trick_info.block_entry.start_packet_num);

	MS_ASSERT(MSUTILS::XI64Hi(&number_of_packets64) == 0);

	*p_number_of_packets = MSUTILS::XI64Low(&number_of_packets64) + 1;
    }
}


/*---------------------------------------------------------------------------*/
void POSITIONER_FILTER::GetNextDSFFChunkParams(
    _out_ TRICK_STATUS      *p_result,
    _out_ XI64              *p_start_packet_number,
    _out_ int               *p_number_of_packets,
    _out_ XI64              *p_start_packet_time)
/*!<
  \Description: Gets the param of the next chunk in the Discontinous Fast
  forward playback. If the information about the next chunk is missing,
  p_paramters_found is filled with false.
  \Parameters:
  \- p_result : will specify whether the info was found, missing or
                we reached edge of file
  \- p_start_packet_number : will store the packet number of the first packet
  \- p_number_of_packets : will store the number of packets in the next chunk
  \- p_start_packet_time : will store the time of the first packet in the chunk
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("GetNextDSFFChunkParams");

    META_ENTRY *p_meta_entry_begin;
    META_ENTRY *p_meta_entry_end;
    XI64 time64;
    XI64 temp64;

    XDEBUG_TRACE3_1("IN this= %#x\n", this);

    /* Sanity check */
    MS_ASSERT(m_config_params.mode == E_PB_MODE_DSFF);

    /*
       calculate the time for the next chunk
       time64 = start_time + (skips * time spent in each skip * speed)
       for example : if we spend 2 seconds after each skip and we made to 4 skips
       and we are playing 4 times as fast - then we should skip
       to 2*4*4 = 32 seconds + start_time
    */

    /* set time64 to (skips * time spend in each skip * speed) */
    XI64SetLong(
	&time64,
	0,
	m_trick_info.num_skips *
	m_config_params.params.dsff_config_params.time_between_skips);
    XI64Add(&time64, &time64, &m_config_params.start_time64);

    /* get the entry of the i-frame closest to the required time */
    p_meta_entry_begin = GetIFrameByTime(&time64);
    if (p_meta_entry_begin == NULL)
    {
	/* info not found - find the reason and return it */
	if (NumMDIEntriesToRequest > m_trick_info.num_entries)
	{
	    *p_result = E_TRICK_STATUS_EDGE_OF_FILE;
	}
	else
	{
	    *p_result = E_TRICK_STATUS_NOT_READY;
	}
    }
    else
    {
	/* time64 += time_length_of_chunk */
	XI64SetLong(
	    &temp64,
	    0,
	    m_config_params.params.dsff_config_params.time_length_of_chunk);
	XI64Add(&time64, &time64, &temp64);

	/* get the entry of the i-frame closest to the end of the chunk */
	p_meta_entry_end = GetIFrameByTime(&time64);
	if (p_meta_entry_end == NULL)
	{
	    /* info not found - find the reason and return it */
	    if (NumMDIEntriesToRequest > m_trick_info.num_entries)
	    {
		*p_result = E_TRICK_STATUS_EDGE_OF_FILE;
	    }
	    else
	    {
		*p_result = E_TRICK_STATUS_NOT_READY;
	    }
	}
	else
	{
	    /*
	       get the params of the chunk starting at the first entry and
	       ending at the second entry
	    */
	    GetChunkParams(p_meta_entry_begin,
			   p_meta_entry_end,
			   p_start_packet_number,
			   p_number_of_packets,
			   p_start_packet_time);

	    *p_result = E_TRICK_STATUS_OK;
	}
    }
}

/*---------------------------------------------------------------------------*/
void POSITIONER_FILTER::GetChunkParams(
    _in_  META_ENTRY        *p_meta_entry_begin,
    _in_  META_ENTRY        *p_meta_entry_end,
    _out_ XI64              *p_start_packet_number,
    _out_ int               *p_number_of_packets,
    _out_ XI64              *p_start_packet_time)
/*!<
  \Description: Get the chunk that starts at the first entry and ends at the
  second entry.
  \Parameters:
  \- p_meta_entry_first : The entry in which the chunk starts
  \- p_meta_entry_end : The entry at which the chunk ends (not including)
  \- p_start_packet_number : will store the packet number of the previous GOP
  \- p_number_of_packets: will store the number of packets in the previous GOP
  \- p_start_packet_time : will store the time of the first packet in the chunk
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("GetChunkParams");

    XI64 temp64;
    XLONG high;
    XULONG low;

    /* get the packet number */
    *p_start_packet_number = p_meta_entry_begin->packetNum;

    /* get the packet time */
    *p_start_packet_time = p_meta_entry_begin->time;

    /* calculate the length */
    XI64Sub(&temp64,
	    &p_meta_entry_end->packetNum,
	    &p_meta_entry_begin->packetNum);
    XI64GetLong(&temp64, &high, &low);
    MS_ASSERT(high == 0);

#ifdef ENABLE_LP64_SUPPORT
    *p_number_of_packets = (int)low;
#else
    *p_number_of_packets = (XULONG)low;
#endif

#ifdef JETHEAD
    /*
       TODO: remove this alignment - JETHEAD BUG - in DSFF
       we have to drop some packets in order to continue to the next dsff chunk
    */
    *p_number_of_packets -= *p_number_of_packets % 8;
#endif

    XDEBUG_TRACE3_3("Current DSFF chunk start (%ld, %lu) size is %d ",
		    MSUTILS::XI64Hi(p_start_packet_number),
		    MSUTILS::XI64Low(p_start_packet_number),
		    *p_number_of_packets);
}

/*---------------------------------------------------------------------------*/
void POSITIONER_FILTER::RequestTimingInfo()
/*!<
  \Description: performs the following:
  1. Limits the number of bytes requested to end of chunk.
  2. calculate the end of chunk packet and request a packet to time conversion.
  \Parameters:
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("RequestTimingInfo");

    XULONG        added_packets;
    XI64          end_of_chunk_packet_num64;
    ITEM_VARIABLE item_var;

    XDEBUG_TRACE3_1("IN this= %#x\n", this);

    /* This function can be called only at smooth speed */
    MS_ASSERT(IsInTrickMode() == XFALSE);

    /*
       Calculate the end of chunk packet and request a
       packet to time converion.

       set the end_of_chunk_time64 to invalid until we get response
       from MDI
    */
    m_end_of_chunk_time64 = ms_minus_one64;

    /*
          added_packets = num_bytes / packet_size
          end_of_chunk_packet = current_packet + added_packets
    */
    added_packets =
	(m_pending_read_info.num_bytes +
	 m_offset_into_first_packet)
	/ m_p_item->GetPacketSize();
    XI64SetLong(&end_of_chunk_packet_num64, 0, added_packets);
    XI64Add(&end_of_chunk_packet_num64,
	    &m_current_packet_num64,
	    &end_of_chunk_packet_num64);

    /* 3. Request time stamp for the last packet. */

    XDEBUG_TRACE3_5("Converting packet 2 time - end packet is (%lu,%ld), current=[%d, %lu], "
		    "added_packets=%ld.",
		    MSUTILS::XI64Hi(&end_of_chunk_packet_num64),
		    MSUTILS::XI64Low(&end_of_chunk_packet_num64),
		    MSUTILS::XI64Hi(&m_current_packet_num64),
		    MSUTILS::XI64Low(&m_current_packet_num64),
		    added_packets);

    m_p_item->GetVariable(E_ITEM_VAR_TYPE_MD_CONTEXT, &item_var);
    MDI_SERVER_MetaConvertPacketToTime_MsPacketCount(
	ConvertPacketToTimeCallback,
	this,
	item_var.u.metadata_context.context,
	end_of_chunk_packet_num64);
}

/*---------------------------------------------------------------------------*/
void POSITIONER_FILTER::TruncateRequestToMdiEdgeOfFile()
/*!<
  \Description: In case MDI limited the request due to EOF, this function
  will truncate the read request to the last packet known to MDI
  \*---------------------------------------------------------------------------*/
{
   XDEBUG_DEFINE_FUNC_INFO("TruncateRequestToMdiEdgeOfFile");

    XI64 num_packets64;
    XLONG high;
    XULONG num_packets;

    /* this function should only be called in case MDI reached EOF */
    MS_ASSERT(m_mdi_reached_eof || m_mdi_reached_bof);

    /* Sanity check - end packet number must not be invalid by now */
    MS_ASSERT(!XI64Equal(&m_end_of_chunk_packet_num64,
			 &ms_minus_one64));

    /*
       Calculate the packet diff between the first and last
       packet of the chunk

       num_packets64 = end_of_chunk_packet_num64 - current_packet_num64
    */
    XI64Sub(&num_packets64,
	    &m_end_of_chunk_packet_num64,
	    &m_current_packet_num64);

	if(XI64Negative(&num_packets64))
	{
		XDEBUG_WARN1_0("Packet diff is negative. This is not correct");
		m_pending_read_info.num_bytes = 0;
	}
	else
	{
    XI64GetLong(&num_packets64, &high, &num_packets);
    MS_ASSERT(high == 0);

    /* set num bytes to read till END of the last packet */
	    m_pending_read_info.num_bytes =
		(num_packets*m_p_item->GetPacketSize()) -
 		m_offset_into_first_packet;
	}

    XDEBUG_TRACE3_3("num pkts of last chunk %d, total bytes %d (%d)",
		    num_packets,
		    m_pending_read_info.num_bytes,
		    m_pending_read_info.num_bytes);
}


/*---------------------------------------------------------------------------*/
void POSITIONER_FILTER::ProcessReadDone(
    _in_ MS_STATUS         		 ms_status,
    _in_ const DEST_PULL_READ_DONE_INFO *p_read_done_info)
/*!<
  \Description: performs the following:
  1. Caculates the end of chunk packet from the result of the Read (may be
  less than the value that was expected)
  2. Calculate the end of chunk time if less packets were read that the number
  that was epxected (calculation is done using linear interpolation)
  3. Update the ReadDone header with time stamps and flags about the result
  chunk
  4. Advance the filtst to the end of the current chunk.
  5. update the number of bytes left till end of chunk.
  6. Send ReadDone.
  \Parameters:
  \- ms_status : Status of ReadDone event.
  \- p_read_done_info: pointer to read done info
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("ProcessReadDone");

    /* copy read_done_info, since we want to modify it */
    DEST_PULL_READ_DONE_INFO read_done_info = *p_read_done_info;

    /* if status is bad, just change state and pass on to destination */
    XERR_GO(ms_status == MS_STATUS_OK);

    XDEBUG_TRACE3_3("first packet number (%ld, %lu), "
		    "packet_bytes_data=%d",
		    MSUTILS::XI64Hi(&p_read_done_info->header.first_packet_number),
		    MSUTILS::XI64Low(&p_read_done_info->header.first_packet_number),
		    p_read_done_info->header.packet_bytes_data);

    XDEBUG_TRACE3_4("current packet=(%ld,%lu), offset_into_first_packet=%d, "
		    "bytes_till_trick_skip=%d",
		    MSUTILS::XI64Hi(&m_current_packet_num64),
		    MSUTILS::XI64Low(&m_current_packet_num64),
		    m_offset_into_first_packet,
		    m_bytes_till_trick_skip);

    /* make sure the read done info returns expected values */
    MS_ASSERT(
	XI64Equal(&p_read_done_info->header.first_packet_number,
		  &m_current_packet_num64));
    MS_ASSERT(
	p_read_done_info->header.offset_into_first_packet ==
	m_offset_into_first_packet);

    /* handle cases of EOF from disk or from MDI */
    UpdateEdgeOfFileInfo(&read_done_info);

    /* update the header with time stamps, and other flags */
    UpdateDestHeader(&read_done_info);

    /* advance current_packet and offset_into_first_packet */
    m_offset_into_first_packet =
	(read_done_info.header.packet_bytes_data +
	 m_offset_into_first_packet)
	% m_p_item->GetPacketSize();
    m_current_packet_num64 = m_end_of_chunk_packet_num64;
    m_current_time64 = m_end_of_chunk_time64;

    XDEBUG_TRACE3_4("new current_packet_num64=[%d, %lu], new current_time64=[%d, %lu].",
		    MSUTILS::XI64Hi(&m_current_packet_num64),
		    MSUTILS::XI64Low(&m_current_packet_num64),
		    MSUTILS::XI64Hi(&m_current_time64),
		    MSUTILS::XI64Low(&m_current_time64));

    /* reset end_of_chunk params */
    m_end_of_chunk_packet_num64 = ms_minus_one64;
    m_end_of_chunk_time64 = ms_minus_one64;

    /* if in trick mode - update number of bytes left until skip */
    if (IsInTrickMode())
    {
	/*
	   bytes copied shall be exactly what we expected
	   (excluding garbage bytes).
	   Unless the bytes read are less than step end, e.g. if the chunk is
	   larger than buffer size, or is read in pieces
	   (more likely to happen with DVB (non-exact) i-frames, which are huge).
	*/
	if (m_bytes_till_trick_skip >=
	    read_done_info.header.packet_bytes_data)
	{
	    XDEBUG_TRACE1_3("bytes read=%d, left to skip were =%d, now=%d",
			    read_done_info.header.packet_bytes_data,
			    m_bytes_till_trick_skip,
			    m_bytes_till_trick_skip -
			    read_done_info.header.packet_bytes_data);
	    m_bytes_till_trick_skip -=
		read_done_info.header.packet_bytes_data;
	}
	else
	{
	    XDEBUG_WARN1_2("bytes read (%lu) are more than left to skip (%lu)",
			   read_done_info.header.packet_bytes_data,
			   m_bytes_till_trick_skip);
	    m_bytes_till_trick_skip = 0;
	}
    }

XDEBUG_EXIT_POINT:
    /* switch state */
    ReadingFsmSetState(E_POS_READING_ST_IDLE);

    /* pass the read done downstream */
    m_p_attached_dest->ReadDone(this,
		      ms_status,
		      &read_done_info);
}

/*---------------------------------------------------------------------------*/
void POSITIONER_FILTER::UpdateEdgeOfFileInfo(
    _in_out_ DEST_PULL_READ_DONE_INFO 	*p_read_done_info)
/*!<
  \Description: Handles cases of EOF from disk or from MDI.
  EOF from disk in rewind should be ignored.
  EOF from disk may require to update of the time of the last packet.
  EOF from MDI should be inserted to the content header.
  \Parameters:
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("UpdateEdgeOfFileInfo");

    XULONG number_of_packets_read;
    XI64 real_end_of_chunk_packet_num64;

    /* if we got an EOF when going backwards, don't process this i-frame
       and skip to the previous one

       TODO: Check the edge case where half i-frame was already read and
       is in the buffer
    */
    if ((m_config_params.mode == E_PB_MODE_I_FRAMES_REVERSE) &&
	p_read_done_info->header.is_end_of_file)
    {
	/*
	   Explaination for the assert check below:
	   Eventually we have to reach a location in the file that was
	   already flushed. Therefore we can assert that we did not skip
	   too much.
	   10 I-frames should be 5 seconds of content, and that it a lot
	   of data that should be flushed.
	   If stream is very low bit rate - we can have a lot of time
	   in the buffer that was not flushed yet.
	*/
	MS_ASSERT(m_trick_info.num_skips < 10);
	XDEBUG_ERR1_0("Disk reached edge during rewind - skipping I-frame");
	p_read_done_info->header.garbage_bytes_before = 0;
	p_read_done_info->header.packet_bytes_data = 0;
	p_read_done_info->header.garbage_bytes_after = 0;
	p_read_done_info->header.is_end_of_file = XFALSE;
	m_bytes_till_trick_skip = 0; /* so that we will try to
					      read the next i-frame */
    }

    /* if we got an EOF when going backwards at smooth rewind, we already injeted
       part of the block so we have to insure we will inject reverse discontinuity
       because the data isn't 0 the is_end_of_reverse_block wil reach display_chunk

       TODO: Check the edge case that data = 0, then the flag won't reach display chunk,
       and it won't inject reverse discontinuity after this block.
    */
    if ((m_config_params.mode == E_PB_MODE_REVERSE_BLOCKS) &&
	p_read_done_info->header.is_end_of_file)
    {
	/*
	   Explaination for the assert check below:
	   Eventually we have to reach a location in the file that was
	   already flushed. Therefore we can assert that we did not skip
	   too much.
	   5 smooth rewind block should be 5 seconds of content, and that it a lot
	   of data that should be flushed.
	   If stream is very low bit rate - we can have a lot of time
	   in the buffer that was not flushed yet.
	*/
	MS_ASSERT(m_trick_info.num_skips < 5);
	XDEBUG_WARN1_0("Disk reached edge during rewind - might be missing data in slock");
	/* don't zero the data, pass what ever data we have,
	   is_end_of_reverse_block will be set to true by UpdateSmoothRewindFieldsOfDestHeader */
	p_read_done_info->header.is_end_of_file = XFALSE;
	m_bytes_till_trick_skip = 0; /* so that we will try to
					      read the next i-frame */
    }


     /* If MDI reached edge - we must not end in middle of packet */
    if (m_mdi_reached_eof || m_mdi_reached_bof)
    {
	MS_ASSERT(((p_read_done_info->header.offset_into_first_packet +
		    p_read_done_info->header.packet_bytes_data) %
		   (m_p_item->GetPacketSize())) == 0);
    }

    /* If MDI reached EOF - mark EOF */
    if (m_mdi_reached_eof)
    {
	XDEBUG_TRACE1_0("MDI reached end - informing end");
	p_read_done_info->header.is_end_of_file = XTRUE;
	p_read_done_info->header.is_virtual_boundary_reached = m_upper_boundary.is_set;
	m_mdi_reached_eof = XFALSE;
    }

    /* If MDI reached BOF - mark BOF */
    if (m_mdi_reached_bof)
    {
	XDEBUG_TRACE1_0("MDI reached begining - informing begining");
	p_read_done_info->header.is_begin_of_file = XTRUE;
	p_read_done_info->header.is_virtual_boundary_reached = m_lower_boundary.is_set;
	m_mdi_reached_bof = XFALSE ;
    }


    /*
       calculate the end of chunk - may be less than the requested chunk

       number_of_packets_read =
           (packet_bytes_data + offset_into_first_packet) / packet size
       real_end_of_chunk_packet_num = number_of_packets_read + current_packet_num
    */
    number_of_packets_read =
	(p_read_done_info->header.packet_bytes_data +
	 m_offset_into_first_packet) /
	m_p_item->GetPacketSize();
    XI64SetLong(&real_end_of_chunk_packet_num64, 0, number_of_packets_read);
    XI64Add(&real_end_of_chunk_packet_num64,
	    &m_current_packet_num64,
	    &real_end_of_chunk_packet_num64);

    /* If disk read less packets - calculate the time of the new end packet */
    if (XI64GR(&m_end_of_chunk_packet_num64, &real_end_of_chunk_packet_num64))
    {
	/* update m_end_of_chunk_time64 */

	XDEBUG_TRACE3_4("currrent TIME: (%ld,%lu), end (%ld,%lu)",
			MSUTILS::XI64Hi(&m_current_time64),
			MSUTILS::XI64Low(&m_current_time64),
			MSUTILS::XI64Hi(&m_end_of_chunk_time64),
			MSUTILS::XI64Low(&m_end_of_chunk_time64));
	/* KTAL: why not from MDI ? */
	MSUTILS::Interpolate(&m_current_packet_num64,
			    &m_current_time64,
			    &m_end_of_chunk_packet_num64,
			    &m_end_of_chunk_time64,
			    &real_end_of_chunk_packet_num64,
			    &m_end_of_chunk_time64);

	/* update m_end_of_chunk_packet_num64 */
	m_end_of_chunk_packet_num64 = real_end_of_chunk_packet_num64;
    }
}


/*---------------------------------------------------------------------------*/
void POSITIONER_FILTER::SendReadDoneEdgeOfFile()
/*!<
  \Description: Sends a ReadDone to the destination reporting that EOF or BOF
  (depending on the playback direction) was reached and that no data was read.
  \Parameters:
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("SendReadDoneEdgeOfFile");
    XDEBUG_TRACE1_0("In");

    DEST_PULL_READ_DONE_INFO read_done_info;
    bool need_to_set_EOF = false;
    bool need_to_set_BOF = false;

    memset(&read_done_info, 0, sizeof(read_done_info));

    /* no bytes were read */
    read_done_info.header.garbage_bytes_before = 0;
    read_done_info.header.packet_bytes_data = 0;
    read_done_info.header.garbage_bytes_after = 0;

    /* set EOF/BOF according to the play direction */
    switch (m_config_params.mode)
    {
	case E_PB_MODE_SMOOTH:
	case E_PB_MODE_I_FRAMES_FORWARD:
	case E_PB_MODE_DSFF:
	    if(m_mdi_reached_bof == XTRUE)
	    {
		XDEBUG_WARN1_0("Got BOF while not playing backword! assuming the file was trimmed. mark BOF in header.");
		need_to_set_BOF = true;
	    }
	    else
	    {
		need_to_set_EOF = true;
	    }
	    break;
	case E_PB_MODE_I_FRAMES_REVERSE:
	case E_PB_MODE_REVERSE_BLOCKS:
	    need_to_set_BOF = true;
	    break;
	case E_PB_MODE_INVALID:
	case E_PB_MODE_LAST:
	    MS_ASSERT_ZERO("Unknown mode");
	    break;
    }
    if(need_to_set_EOF)
    {
	read_done_info.header.is_begin_of_file = XFALSE;
	read_done_info.header.is_end_of_file = XTRUE;
	read_done_info.header.is_virtual_boundary_reached = m_upper_boundary.is_set;
	m_mdi_reached_eof = XFALSE; /* clear eof flag, as we inform it in the read done */
    }
    else if(need_to_set_BOF)/* need to set BOF */
    {
	read_done_info.header.is_begin_of_file = XTRUE;
	read_done_info.header.is_end_of_file = XFALSE;
	read_done_info.header.is_virtual_boundary_reached = m_lower_boundary.is_set;
	m_mdi_reached_bof = XFALSE; /* clear bof flag, as we inform it in the read done */
    }
    else
    {
	/* Do nothing */
    }

    /* send the response downstream */
    ReadingFsmSetState(E_POS_READING_ST_IDLE);
    m_p_attached_dest->ReadDone(this,
            MS_STATUS_OK,
            &read_done_info);
}

/*---------------------------------------------------------------------------*/
META_ENTRY* POSITIONER_FILTER::GetIFrameByTime(
    _in_  XI64              *p_time)
/*!<
  \Description: Returns a pointer to the entry that is closest to the given time
  \Parameters:
  \- p_time : The time by the I-frame should be searched.
  \Returns : A pointer to the entry that is closest to the given time
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("GetIFrameByTime");

    unsigned int i;

    XDEBUG_TRACE3_2("*p_time=(%ld,%lu)", MSUTILS::XI64Hi(p_time), MSUTILS::XI64Low(p_time));

    /* if the entries array is not filled - return null  */

    if (m_trick_info.num_entries == 0)
    {
	/* before giving up, check if there is an entry by time
	   (i.e. instead of by MDI i-frame indexing) */
	if (m_trick_info.is_entry_by_time)
	{
	    XDEBUG_TRACE3_4("checking if the entry-by-time we have matches: "
			    "required (%ld,%lu), existing (%ld,%lu)",
			    MSUTILS::XI64Hi(p_time),
			    MSUTILS::XI64Low(p_time),
			    MSUTILS::XI64Hi(&m_trick_info.entry_by_time.time),
			    MSUTILS::XI64Low(&m_trick_info.entry_by_time.time));
	    if (XI64Equal(p_time, &m_trick_info.entry_by_time.time))
	    {
		return &m_trick_info.entry_by_time;
	    }
	}
	return NULL;
    }

    /* only search the array if it has valid entries */
    if (m_trick_info.is_valid)
    {
	if (m_trick_info.are_next_entries)
	{
	    /*
	     * the reason we check for greater or EQUAL is to cover a case in which
	     * p_time equals to m_trick_info.entries_array[0] and we've only
	     * one entry
	     */
	    if (XI64GE(&m_trick_info.entries_array[0].time, p_time))
	    {
		/*
		   time is before the first entry and
		   therefore before all entries - check if it after the entry
		   in the other direction
		*/
		if (m_trick_info.num_entries_in_other_direction)
		{
		    if (XI64GE(p_time, &m_trick_info.entry_in_other_direction.time))
		    {
			/* it is after the entry in the other direction but before the
			   first entry in the array - choose the closer one and return it */
			return ChooseCloserEntry(
			    p_time,
			    &m_trick_info.entry_in_other_direction,
			    &m_trick_info.entries_array[0]);
		    }
		    /* it is also before the entry in the other direction - return null */
		    return NULL;
		}
		/* we do not have any entry in the other direction -
		   the best we can do is return the first entry */
		return &m_trick_info.entries_array[0];
	    }

	    /* search in the array - times in the array ascend */
	    for (i=1 ; i<m_trick_info.num_entries; ++i)
	    {
		/* find two entries where p_time is in between. */
		XDEBUG_TRACE3_3("Searching forward...  index=%d, time=(%ld,%lu)",
				i,
				MSUTILS::XI64Hi(&m_trick_info.entries_array[i].time),
				MSUTILS::XI64Low(&m_trick_info.entries_array[i].time));

		/* find the first entry that is >= p_time */
		if (XI64GE(&m_trick_info.entries_array[i].time, p_time))
		{
		    XDEBUG_TRACE3_1("Found proper entry at %d", i);

		    /* if we are between two entries - find the closer one */
		    return ChooseCloserEntry(
			p_time,
			&m_trick_info.entries_array[i-1],
			&m_trick_info.entries_array[i]);
		}
	    }
	}
	else /* array is filled with previous entries */
	{
	    if (XI64GE(p_time, &m_trick_info.entries_array[0].time))
	    {
		/*
		   time is after the first entry and
		   therefore after all entries - check if it before the entry
		   in the other direction
		*/
		if (m_trick_info.num_entries_in_other_direction)
		{
		    if (XI64GE(&m_trick_info.entry_in_other_direction.time, p_time))
		    {
			/* it is before the entry in the other direction but after the
			   first entry in the array - choose the closer one and return it */
			return ChooseCloserEntry(
			    p_time,
			    &m_trick_info.entries_array[0],
			    &m_trick_info.entry_in_other_direction);
		    }
		    /* it is also after the entry in the other direction - return null */
		    return NULL;
		}
		/* we do not have any entry in the other direction -
		   the best we can do is return the first entry */
		return &m_trick_info.entries_array[0];
	    }

	    /* search in the array - times in the array descend */
	    for (i=1 ; i<m_trick_info.num_entries; ++i)
	    {
		XDEBUG_TRACE3_3("Searching backwards...  index=%d, time=(%ld,%lu)",
				i,
				MSUTILS::XI64Hi(&m_trick_info.entries_array[i].time),
				MSUTILS::XI64Low(&m_trick_info.entries_array[i].time));

		/* find the first entry that is <= p_time */
		if (!XI64GR(&m_trick_info.entries_array[i].time, p_time))
		{
		    XDEBUG_TRACE3_1("Found proper entry at %d", i);

		    /* if we are between two entries - find the closer one */
		    return ChooseCloserEntry(
			p_time,
			&m_trick_info.entries_array[i],
			&m_trick_info.entries_array[i-1]);
		}
	    }
	}
    }

    /* no entry found - return null */
    return NULL;
}



/*---------------------------------------------------------------------------*/
META_ENTRY* POSITIONER_FILTER::ChooseCloserEntry(
    _in_     const XI64           *p_time,
    _in_     META_ENTRY           *p_first_entry,
    _in_     META_ENTRY           *p_second_entry)
/*!<
  \Description: Returns the entry which is closer in time to the given time
  the specified time should be between the times of the two entries.
  The time of the first entry should be BEFORE the time of the second entry
  \Parameters:
  \- p_time : the given time
  \- p_first_entry : the first entry
  \- p_second_entry : the next entry (its time must be after the time fo the
                      first entry

  \Returns: the entry which is closer in time to the given time
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("ChooseCloserEntry");

    XULONG 	low;
    XLONG  	high;
    XI64   	temp64;
    XULONG    	diff;

    MS_ASSERT(XI64GE(p_time, &p_first_entry->time));
    MS_ASSERT(XI64GE(&p_second_entry->time, p_time));

    XI64Sub(&temp64,
	    p_time,
	    &p_first_entry->time);
    XI64GetLong(&temp64, &high, &low);
    if (low >= 5000)
    {
	XDEBUG_ERR1_4("more than 5 seconds gap from first entry, "
		      "required time=[%ld,%lu], closest entry time=[%ld,%lu]",
		      MSUTILS::XI64Hi(p_time), MSUTILS::XI64Low(p_time),
		      MSUTILS::XI64Hi(&p_first_entry->time), MSUTILS::XI64Low(&p_first_entry->time));
    }
    diff = low;

    XI64Sub(&temp64,
	    &p_second_entry->time,
	    p_time);
    XI64GetLong(&temp64, &high, &low);
    if (low >= 5000)
    {
	XDEBUG_ERR1_4("more than 5 seconds gap from second entry, "
		      "required time=[%ld,%lu], closest entry time=[%ld,%lu]",
		      MSUTILS::XI64Hi(p_time), MSUTILS::XI64Low(p_time),
		      MSUTILS::XI64Hi(&p_second_entry->time), MSUTILS::XI64Low(&p_second_entry->time));
    }

    if (diff < low)
    {
	return p_first_entry;
    }
    return p_second_entry;
}

/*---------------------------------------------------------------------------*/
void POSITIONER_FILTER::UpdateDestHeader(
    _in_out_ DEST_PULL_READ_DONE_INFO 	*p_read_done_info)
/*!<
  \Description: Updates the pending ReadDone header according to the current
  status of the filter. The updated fields are:
  (a) first and last packet time stamps.
  (b) discontinuity
  Iframe specific info:
  (c) end_of_i_frame
  (d) beginning_of_i_frame
  (e) i_frame_id
  Smooth reverse specific info:
  (f) is reverse block
  (g) end of smooth reverse block

  \Parameters:
  \- p_info : the info that should be updated
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("UpdateDestHeader");

    XDEBUG_TRACE3_1("IN this= %#x\n", this);

    /*  make sure that source returns expected values */
    MS_ASSERT(
	XI64Equal(
	    &m_current_packet_num64,
	    &p_read_done_info->header.first_packet_number));
    MS_ASSERT(
	m_offset_into_first_packet ==
	p_read_done_info->header.offset_into_first_packet);

    /* Set time stamps */
    p_read_done_info->header.first_packet_time_stamp =
	m_current_time64;
    p_read_done_info->header.last_packet_time_stamp =
	m_end_of_chunk_time64;

    /* update iframe specific info in the header */
    UpdateIFrameFieldsOfDestHeader(p_read_done_info);

    /* update smooth reverse specific info in the header */
    UpdateSmoothRewindFieldsOfDestHeader(p_read_done_info);

    /* if new chunk - mark discontinuity */
    if (m_has_skipped)
    {
        p_read_done_info->header.is_discontinuity = XTRUE;
    }
    else
    {
        p_read_done_info->header.is_discontinuity = XFALSE;
    }
    m_has_skipped = XFALSE;

    return;
}

/*---------------------------------------------------------------------------*/
void POSITIONER_FILTER::UpdateIFrameFieldsOfDestHeader(
    _in_out_ DEST_PULL_READ_DONE_INFO 	*p_read_done_info)
/*!<
  \Description: Updates the pending ReadDone header according to the current
  status of the filter. The updated fields are:
  (c) end_of_i_frame
  (d) beginning_of_i_frame
  (e) i_frame_id
  \Parameters:
  \- p_info : the info that should be updated
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("UpdateIFrameFieldsOfDestHeader");

    XDEBUG_TRACE3_1("IN this= %#x\n", this);

    /* mark the start of an i-frame if we skipped in i-frame mode. */
    if (m_has_skipped &&
	(IS_I_FRAME_TM(m_config_params.mode)))
    {
	p_read_done_info->header.is_begin_of_key_frame = XTRUE;

	/* increment i-frame ID, as a new i-frame started */
	if (m_trick_info.last_i_frame_id == 0xFFFFFFFF)
	{
	    m_trick_info.last_i_frame_id = 1;
	}
	else
	{
	    m_trick_info.last_i_frame_id++;
	}
    }
    else
    {
	p_read_done_info->header.is_begin_of_key_frame = XFALSE;
    }

    /* mark end of i-frame if in i-frames only mode and these are
       the last bytes of the frame. */
    if ((IS_I_FRAME_TM(m_config_params.mode)) &&
	(m_bytes_till_trick_skip <=
	p_read_done_info->header.packet_bytes_data))
    {
        p_read_done_info->header.is_end_of_key_frame = XTRUE;
	/* if we know that the last skip was made, we can notify now about edge of file
	   otherwise, it will be send in the next header which might be empty and won't
	   pass from buffer pump to diagnostic filter */
	if (m_trick_info.made_last_skip )
	{
	    /* set EOF/BOF according to the play direction */
	    switch (m_config_params.mode)
	    {
		case E_PB_MODE_SMOOTH:
		case E_PB_MODE_I_FRAMES_FORWARD:
		case E_PB_MODE_DSFF:
		    XDEBUG_TRACE1_0("setting eof");
		    p_read_done_info->header.is_begin_of_file = XFALSE;
		    p_read_done_info->header.is_end_of_file = XTRUE;
		    p_read_done_info->header.is_virtual_boundary_reached = m_upper_boundary.is_set;
		    break;
		case E_PB_MODE_I_FRAMES_REVERSE:
		case E_PB_MODE_REVERSE_BLOCKS:
		    XDEBUG_TRACE1_0("setting bof");
		    p_read_done_info->header.is_begin_of_file = XTRUE;
		    p_read_done_info->header.is_end_of_file = XFALSE;
		    p_read_done_info->header.is_virtual_boundary_reached = m_lower_boundary.is_set;
		    break;
		default:
		    MS_ASSERT_ZERO("Unknown mode");
		    break;
	    }

	}
    }
    else
    {
        p_read_done_info->header.is_end_of_key_frame = XFALSE;
    }

    /* if in I-Frame mode, mark if non-exact i frame. */
    if ((IS_I_FRAME_TM(m_config_params.mode)) &&
	(m_trick_info.is_i_frame_indexing == XFALSE))
    {
	p_read_done_info->header.is_dvb_i_frame = XTRUE;
    }
    else
    {
	p_read_done_info->header.is_dvb_i_frame = XFALSE;
    }

    /* if in I-Frame mode, give a Unique, incremential ID to the I-Frame */
    if (IS_I_FRAME_TM(m_config_params.mode))
    {
	p_read_done_info->header.i_frame_id = m_trick_info.last_i_frame_id;
    }
    else
    {
	p_read_done_info->header.i_frame_id = 0;
    }

    return;
}

/*---------------------------------------------------------------------------*/
void POSITIONER_FILTER::UpdateSmoothRewindFieldsOfDestHeader(
    _in_out_ DEST_PULL_READ_DONE_INFO 	*p_read_done_info)
/*!<
  \Description: Updates the pending ReadDone header according to the current
  status of the filter. The updated fields are:
  (a) is reverse block
  (b) end of reverse block
  \Parameters:
  \- p_info : the info that should be updated
  \*---------------------------------------------------------------------------*/
    {
    XDEBUG_DEFINE_FUNC_INFO("UpdateSmoothRewindFieldsOfDestHeader");

    p_read_done_info->header.is_begin_of_reverse_block = XFALSE;

    if (m_config_params.mode == E_PB_MODE_REVERSE_BLOCKS)
    {
	XDEBUG_TRACE1_3("bytes_till_trick_skip=%d, "
			"header.packet_bytes_data=%d (num_skips=%d).",
			m_bytes_till_trick_skip,
			p_read_done_info->header.packet_bytes_data,
			m_trick_info.num_skips);

        /* mark the start of an i-frame if we skipped in i-frame mode. */
        if (m_has_skipped)
        {
	   p_read_done_info->header.is_begin_of_reverse_block = XTRUE;
	   XDEBUG_TRACE1_0("begin of slock");
        }

    /* mark end of smooth rewind block, if in smooth rewind mode and these are
       the last bytes of the block. */
    if (m_bytes_till_trick_skip <=
	p_read_done_info->header.packet_bytes_data)
    {
	XDEBUG_TRACE1_0("is_end_of_reverse_block set to true");
        p_read_done_info->header.is_end_of_reverse_block = XTRUE;
    }

    }
    return;
}

/*---------------------------------------------------------------------------*/
void POSITIONER_FILTER::RequestTrickInfo()
/*!<
  \Description: Request from the MDI server to update the trick info
  according to the current play direction and TM strategy
  (smooth rewind block/indexed-iframe array/time-based glock entry)
  \Parameters:
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("RequestTrickInfo");
    POSITIONER_TRICK_FSM_EVENT trick_fsm_event;

    XDEBUG_TRACE3_1("IN this= %#x\n", this);

    /* currently condition is always undefined */

    /* until we get the reponse - the next pos info is not ready */
    m_trick_info.next_pos_trick_status = E_TRICK_STATUS_NOT_READY;

    /* next skip is valid as long as we have not already make the last skip */
    if (IsNextSkipValid() == XFALSE)
    {
	/*
	 * we've reached EOF/BOF and we've diplayed last I-Frame ,
	 * no entries should be retrieved , notify done
	 */
	trick_fsm_event.type = E_POS_TRICK_EV_REQ_ENTRIES_DONE;
	trick_fsm_event.data.entries_complete_result = MS_META_SUCCESS;
	TrickFsm(&trick_fsm_event);
    }
    else /* ask for next trick info */
    {
	if(m_config_params.mode == E_PB_MODE_REVERSE_BLOCKS)
	{
	    /* request to fill with entry for smooth rewind */
	    XDEBUG_TRACE1_0("goto update smooth rewind trick info");
	    RequestSmoothRewindTrickInfo();
	}
	else /* request to fill IFrame Trick info (entry by time, or indexed array) */
	{
	    MS_ASSERT(
		(m_config_params.mode == E_PB_MODE_I_FRAMES_REVERSE) ||
		(m_config_params.mode == E_PB_MODE_I_FRAMES_FORWARD));
	    XDEBUG_TRACE1_0("goto update iframe trick info");
	    RequestIFrameTrickInfo();
	}
    }
}


/*---------------------------------------------------------------------------*/
void POSITIONER_FILTER::RequestSmoothRewindTrickInfo()
/*!<
  \Description: Request from the MDI server to update the smooth rewind Trick
  Info (next block of smooth rewind)
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("RequestSmoothRewindTrickInfo");
    XI64  end_of_block_time = ms_minus_one64;

    XDEBUG_TRACE1_1("IN this= %#x\n", this);

    /* calculate the next block's end_time (in smooth rewind, this is the
       info we can calculate before MDI conversions)
     */
    CalculateNextEndOfBlockTime(&end_of_block_time);

    XDEBUG_TRACE1_2("update of smooth rewind Trick Info: "
		    "end of block time (%ld,%lu).",
		    MSUTILS::XI64Hi(&end_of_block_time),
		    MSUTILS::XI64Low(&end_of_block_time));

    /*
     * in case of a negative value , simply set the offset to zero. ,
     * this is done as MDI can't receive negative values.
     */
    if(XI64Negative(&end_of_block_time))
    {
	end_of_block_time = ms_zero64;
    }

    /* request fill next block entry. */
    XDEBUG_TRACE1_0("goto retrieve block info by-time");
    RequestTimedBlockEntry(&end_of_block_time);

    return;
}

/*---------------------------------------------------------------------------*/
void POSITIONER_FILTER::RequestIFrameTrickInfo()
/*!<
  \Description: Request fromt he MDI server to update the i-frames array
  according to the current play direction.
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("RequestIFrameTrickInfo");

    XI64 		ms_offset64;
    XI64 		temp64;

    XUSHORT             time_between_skips =
	m_config_params.params.i_frames_config_params.time_between_skips;

    XDEBUG_TRACE3_1("IN this= %#x\n", this);

    /*
      in reverse trick modes without I-frame indexing - we may need
      to reset the initial position to avoid converting beyond EOF
      TBD: move to prepareForTrickModeConfiguration - this is required
      only for time-based i-frame trick modes.
      YB: Also, Glock size shouldn't be used in MPEG4. If it is - need to calculate
      according to Mpeg4GopSizeInMilli instead.
    */
    if ((m_trick_info.num_skips == FIRST_SKIP) &&
	(m_config_params.mode == E_PB_MODE_I_FRAMES_REVERSE) &&
	(GlockSizeInMillis > time_between_skips))
    {
	XI64SetLong(&temp64,
		    0,
		    GlockSizeInMillis - time_between_skips);
	XI64Sub(&m_config_params.start_time64,
		&m_config_params.start_time64,
		&temp64);
    }

    if( CalculateNextSkipTime(&ms_offset64) == XFALSE )
    {
	/* impossible as we have just queried if the next
	   skip is valid */
	MS_ASSERT_ZERO("next skip time should be valid "
			   "(IsNextSkipValid = XTRUE)");
    }
    else /* continue to ask entries */
    {
	/*
	 * in case of a negative value , simply set the offset to zero. ,
	 * this is done as MDI can't receive negative values.
	 */
	if(XI64Negative(&ms_offset64))
	{
	    XI64Set(&ms_offset64 , NULL);
	}
	/* request fill with entries in the correct direction. */
	if (m_trick_info.is_i_frame_indexing)
	{
	    XDEBUG_TRACE3_0("goto retrieve i-frame info by-Index");
	    RequestIndexedIFrameEntry(&ms_offset64);
	}
	else
	{
	    XDEBUG_TRACE3_0("goto retrieve i-frame info by-time");
	    RequestTimedIFrameEntry(&ms_offset64);
	}
    }
    return;
}

/**
 * @brief request indexed entries from MDI
 *
 * @param offset64  offset in the file.
 *
 * @temporal asynchronous, long
 * @sa RequestTrickInfo
 */
void POSITIONER_FILTER::RequestIndexedIFrameEntry(
    _in_     const XI64                   *offset64)
{
    XDEBUG_DEFINE_FUNC_INFO("RequestIndexedIFrameEntry");
    ITEM_VARIABLE 	item_var;
    META_CONDITION 	meta_condition;
    META_ENTRY_TYPE 	meta_entry_type = META_ENTRY_TYPE_UNDEFINED ;

    meta_condition.conditionType 	= META_CONDITION_UNDEFINED;

    /* choose the correct types of entries */
    m_p_item->GetVariable(
	E_ITEM_VAR_TYPE_VIDEO_ENCODING_TYPE,
	&item_var);

    MS_ASSERT(item_var.u.video_encoding.type !=
	      E_ITEM_VIDEO_ENCODING_TYPE_INVALID);

    if((item_var.u.video_encoding.type == E_ITEM_VIDEO_ENCODING_TYPE_MPEG4)||(item_var.u.video_encoding.type == E_ITEM_VIDEO_ENCODING_TYPE_HEVC))
    {
	switch(m_config_params.mode)
	{
	    case E_PB_MODE_I_FRAMES_FORWARD:
	    case E_PB_MODE_I_FRAMES_REVERSE:
		meta_entry_type = (META_ENTRY_TYPE)
		    ((uint32_t)META_ENTRY_TYPE_IFRAME |
		    (uint32_t)META_ENTRY_TYPE_APOINT);
		break;

	    case E_PB_MODE_REVERSE_BLOCKS:
	    case E_PB_MODE_DSFF:
		meta_entry_type = META_ENTRY_TYPE_APOINT;
		break;

	    default:
		MS_ASSERT_ZERO("Invalid playback mode");
		break;
	}
    }
    else  /* ENCODING_TYPE_MPEG2 */
    {
	meta_entry_type = META_ENTRY_TYPE_IFRAME;
    }

    /* get metadata context */
    m_p_item->GetVariable(E_ITEM_VAR_TYPE_MD_CONTEXT, &item_var);

    if ((m_config_params.mode == E_PB_MODE_I_FRAMES_FORWARD)  	||
	(m_config_params.mode == E_PB_MODE_DSFF))
    {
	m_trick_info.are_next_entries = XTRUE;
	MDI_SERVER_MetaGetEntriesByTypeInBothDirections(
	    RequestEntriesOperationComplete,
	    this, 	/* user data */
	    item_var.u.metadata_context.context,
	    meta_entry_type,
	    meta_condition,	/* condition */
	    (int)META_ORIGIN_RECORD_BEGIN,	/* time origin */
	    *offset64,	/* time offset */
	    NumMDIEntriesToRequest,
	    m_trick_info.entries_array,
	    1,
	    &m_trick_info.entry_in_other_direction,
	    &m_trick_info.num_entries,
	    &m_trick_info.num_entries_in_other_direction);

    }
    else 		/*E_PB_MODE_I_FRAMES_REVERSE */
    {
	m_trick_info.are_next_entries = XFALSE;
	MDI_SERVER_MetaGetEntriesByTypeInBothDirections (
	    RequestEntriesOperationComplete,
	    this, 	/* user data */
	    item_var.u.metadata_context.context,
	    meta_entry_type,
	    meta_condition,	/* condition */
	    (int)META_ORIGIN_RECORD_BEGIN,	/* time origin */
	    *offset64,	/* time offset */
	    1,
	    &m_trick_info.entry_in_other_direction,
	    NumMDIEntriesToRequest,
	    m_trick_info.entries_array,
	    &m_trick_info.num_entries_in_other_direction,
	    &m_trick_info.num_entries);
    }

}
/**
 * @brief request metadata information when we don't have i-frame indexing.
 *   we will define a block of time, and request MDI to convert start and end time
 *   to packet numbers.
 * @param offset64 offset in the file.
 *
 * @temporal asynchronous, long
 * @sa RequestIndexedIFrameEntry
 */
/*---------------------------------------------------------------------------*/
void POSITIONER_FILTER::RequestTimedIFrameEntry(
    _in_    const XI64                 *offset64)
{
    XDEBUG_DEFINE_FUNC_INFO("RequestTimedIFrameEntry");

    /* Calculate the start and end time of the next chunk */
    XI64 end_time64;
    ITEM_VARIABLE item_var;

    XDEBUG_TRACE3_0("IN");
    m_trick_info.num_entries = 0;
    m_trick_info.num_entries_in_other_direction = 0;


    /*
       calculate the end time of the next i-frame chunk
       (a block where we assume there is an i-frame somewhere).
       end_time = start_time + GlockSizeInMillis
    */
    XI64SetLong(&end_time64, 0, GlockSizeInMillis);
    XI64Add(&end_time64, &end_time64, offset64);

    /* mark that we have no valid data for this time */
    m_trick_info.is_entry_by_time = XFALSE;

    XDEBUG_TRACE2_4("requesting to convert start time (%ld,%lu), end time (%ld,%lu)",
		    MSUTILS::XI64Hi(offset64),
		    MSUTILS::XI64Low(offset64),
		    MSUTILS::XI64Hi(&end_time64),
		    MSUTILS::XI64Low(&end_time64));

    /* copy to array to pass to MDI server */
    XI64Set(&(m_trick_info.entries_by_time_conevrsion_data.time_array[0]),
	    offset64);
    XI64Set(&(m_trick_info.entries_by_time_conevrsion_data.time_array[1]),
	    &end_time64);

    m_p_item->GetVariable(E_ITEM_VAR_TYPE_MD_CONTEXT, &item_var);
    MDI_SERVER_MetaMstConvertTimeArray(
	ConvertStartEndTimeToPacketsCallback,
	this,
	item_var.u.metadata_context.context,
	(int)META_ORIGIN_RECORD_BEGIN,
	2, /* num entries to convert. */
	m_trick_info.entries_by_time_conevrsion_data.time_array,
	&(m_trick_info.entries_by_time_conevrsion_data.num_filled_entries),
	m_trick_info.entries_by_time_conevrsion_data.new_time_array,
	m_trick_info.entries_by_time_conevrsion_data.new_packet_array);

}

/**
 * @brief request metadata information when for a block of data.
 * (used in smooth rewind).  we will define a block size and time, and request
 * MDI to convert return start time, start packet number, and end packet number
 * @param offset64 offset in the file.
 *
 * @temporal asynchronous, long
 * @sa RequestIndexedIFrameEntry, RequestTimedIFrameEntry
 */
/*---------------------------------------------------------------------------*/
void POSITIONER_FILTER::RequestTimedBlockEntry(
    _in_  const XI64                *p_end_time)
{
    XDEBUG_DEFINE_FUNC_INFO("RequestTimedBlockEntry");
    unsigned int  size_in_packets = 0;
    ITEM_VARIABLE item_var;
    ITEM_VARIABLE item_var_enc; /* for video encoding type */
    XI64          block_max_time64;
    int           gop_size_in_milli = 0;
    /* Calculate the start time and packet number, and
       end time and packet number of the next block.
    The calculations are done based on end time of the block
    and block size in packets */

    m_trick_info.num_entries = 0;
    m_trick_info.num_entries_in_other_direction = 0;
    /* for now, no usage of iframe indexing for smooth rewind */
    m_trick_info.is_i_frame_indexing = XFALSE;

    /* mark block_entry as invalid */
    m_trick_info.block_entry.is_valid = XFALSE;

    /* mark that this block_entry matches the next skip number */
    m_trick_info.block_entry.skip_num++;

    /* translate from bytes to packets */
    size_in_packets =
	m_config_params.params.reverse_blocks_config_params.max_injection /
	m_p_item->GetPacketSize();

    /* smooth rewind is supported only on Mpeg2 */
    m_p_item->GetVariable(
	E_ITEM_VAR_TYPE_VIDEO_ENCODING_TYPE,
	&item_var_enc);
    MS_ASSERT(item_var_enc.u.video_encoding.type == E_ITEM_VIDEO_ENCODING_TYPE_MPEG2);
    gop_size_in_milli = Mpeg2GopSizeInMilli;

    /* Max block to request in milli is the max_number_of_gops * size_of_gop */
    XI64SetLong(&block_max_time64, 0, (SmoothRewindMaxGopsInjection * gop_size_in_milli));

    XDEBUG_TRACE1_5("requesting to convert block: end time=(%ld,%lu), size_in_bytes=%ld "
		    "size_in_packets %ld, max_time=%d msecs",
		    MSUTILS::XI64Hi(p_end_time),
		    MSUTILS::XI64Low(p_end_time),
		    m_config_params.params.reverse_blocks_config_params.max_injection,
		    size_in_packets,
		    MSUTILS::XI64Low(&block_max_time64));

    m_p_item->GetVariable(E_ITEM_VAR_TYPE_MD_CONTEXT, &item_var);
    MDI_SERVER_MetaConvertBlockByEndTime(
	ConvertBlockByEndTimeCallback,
	this,
	item_var.u.metadata_context.context,
	(int)META_ORIGIN_RECORD_BEGIN,
	*p_end_time, /* _in_ end_time of block */
	size_in_packets, /* _in_  size of block in packets */
	block_max_time64);  /* _in_ max time of block in millis */
}


/*---------------------------------------------------------------------------*/
void POSITIONER_FILTER::RequestEntriesOperationComplete(
    _in_ void *                 user_data,
    _in_ const MDI_SERVER_INFO  *p_info)
/*!<
  \Description: Callback from MDI services
  Fires an event to the I-frames fsm that the request entries operation is
  complete
  If an error occurred - the item is notified of a fatal error.
  \Parameters:
  identifying the request which was completed.
  \- user_handle : handle to thie filter.
  \- p_info : info describing the completed operation.
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("RequestEntriesOperationComplete");

    POSITIONER_FILTER *p_positioner = (POSITIONER_FILTER*)user_data;
    POSITIONER_TRICK_FSM_EVENT mdi_entries_event;
    unsigned int                      entry_index ;
    XI64                              new_time_vb ;
    XI64                              new_packet_vb ;
    POSITIONER_VIRTUAL_BOUNDARY_STATE pvb_state;

    XDEBUG_TRACE3_1("IN p_positioner= %#x\n", user_data);

    /* Here we check only the entries in the direction of the playback, and not in the other direction.
       This is as if MDI_SERVER returns no entries in both directions POSITIONER assumes an error in MDI files.

       This will cause as to display one frame beyond the virtual boundary - this may be up to 4 seconds after the boundary
       in the worst case.
       The correct solution is to take the last presented frame as the last indexed Iframe to present in case all entries in both directions
       are after the virtual boundary. This is highly complicated and therefore will not be chosen as the solution.
     */
    if ((XTRUE == p_positioner->m_lower_boundary.is_set) ||
	(XTRUE == p_positioner->m_upper_boundary.is_set))
    {

	for (entry_index = 0 ; entry_index < p_positioner->m_trick_info.num_entries; ++entry_index)
	{
	    p_positioner->TimeAndPacketVirtualBoundaryCheck(&p_positioner->m_trick_info.entries_array[entry_index].time,
							    &p_positioner->m_trick_info.entries_array[entry_index].packetNum,
							    &new_time_vb,
							    &new_packet_vb,
							    &pvb_state);
	    if ( ((POSITIONER_VIRTUAL_BOUNDARY_STATE_AFTER_END == pvb_state) &&
		(XTRUE == p_positioner->m_trick_info.are_next_entries))
                 ||
                 ((POSITIONER_VIRTUAL_BOUNDARY_STATE_BEFORE_BEGIN == pvb_state) &&
		 (XFALSE == p_positioner->m_trick_info.are_next_entries)) )
	    {
		p_positioner->m_trick_info.num_entries = entry_index ;
		break ;
	    }
	}
    }

    mdi_entries_event.type =
	E_POS_TRICK_EV_REQ_ENTRIES_DONE;
    mdi_entries_event.data.entries_complete_result = p_info->ms_meta_status;

    p_positioner->TrickFsm(&mdi_entries_event);
}


/*---------------------------------------------------------------------------*/
void POSITIONER_FILTER::PrepareForNewConfiguration(
    _in_  const POSITIONER_CONFIG_PARAMS *p_config_params)
/*!<
  \Description: Prepares the filter to run in the given strategy
  \Parameters:
  \- p_config_params : pointer to the new strategy.
  \Returns: void
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("PrepareForNewConfiguration");

#ifdef POSITION_AT_SECTOR_AND_PACKET_LCM
    int lcm;
    XI64 temp64;
#endif

    /* store the new strategy */
    m_config_params = *p_config_params;

    /* set new time */
    m_current_time64 = p_config_params->start_time64;

#ifdef POSITION_AT_SECTOR_AND_PACKET_LCM
    /* @note KTAL - this code will not work if PMT change happens!
       At this case, we must start the injection at the exact packet
       number (or after it). Consider to change the code to round up
       to LCM instead of round down ! */
    MS_ASSERT_ZERO("Cannot support position aligned to LCM!"
		   "(not expected to work on PMT change scenarios is Fusion).");
    /*
       In general this is not needed if the final dest takes cares of
       alignement issues.
       It is also not needed as optimization if the source reads in LCMs
       and dest alignment is 1 or 2 bytes. In this case we are able to release
       any packet and we will never have a split packet on the wraparound
    */

    /*
       set the new packet number -
       go back to the first sector before the new packet num, that starts
       with a whole packet (to avoid garbage before)
       current_packet_num64 = (current_packet_num64/lcm)*lcm
    */
    /* TODO: Add query for sector size */
    lcm = MSUTILS::Lcm(ITEM_GetPacketSize(m_p_item), 512);
    XI64SetLong(&temp64, 0, lcm/ITEM_GetPacketSize(m_p_item));
    XI64Div(&m_current_packet_num64,
	    &p_config_params->start_packet_num64,
	    &temp64);
    XI64Mul(&m_current_packet_num64,
	    &m_current_packet_num64,
	    &temp64);
#else
    /* the next packet is the start packet */
    m_current_packet_num64 = p_config_params->start_packet_num64;
#endif

	if((m_lower_boundary.is_set==XTRUE) && \
			XI64Equal0(&m_current_packet_num64))
	{
		m_current_packet_num64 = m_lower_boundary.packet_pos;
	}

    XDEBUG_TRACE1_5("Preparing for strategy %s, time=(%ld,%lu), "
		    "packet number=(%ld,%lu)",
		    MSUTILS::PlaybackModeToString(p_config_params->mode),
		    MSUTILS::XI64Hi(&m_current_time64),
		    MSUTILS::XI64Low(&m_current_time64),
		    MSUTILS::XI64Hi(&m_current_packet_num64),
		    MSUTILS::XI64Low(&m_current_packet_num64));

    /*
       reset offset into first packet to zero - since we are starting with
       a whole packet
    */
    m_offset_into_first_packet = 0;

    /* prepare for the new configuration according to the mode */
    if (!IsInTrickMode())
    {
	PrepareForContinousProcessing();
    }
    else
    {
	PrepareForTrickModeProcessing();
    }
    return;
}


/*---------------------------------------------------------------------------*/
void POSITIONER_FILTER::PrepareForContinousProcessing()
/*!<
  \Description: Prepare the filter to start processing the stream continuously
  \Returns: void
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("PrepareForContinousProcessing");

    SRC_CMD  src_cmd;

    XDEBUG_TRACE3_0("");

    /* set length of trick chunk to invalid */
    m_bytes_till_trick_skip = ms_max_ulong;

    XDEBUG_TRACE1_4("Sending set position command and running in smooth: "
		    "current_packet_num64=[%d, %lu], current_time64=[%d, %lu].",
		    MSUTILS::XI64Hi(&m_current_packet_num64),
		    MSUTILS::XI64Low(&m_current_packet_num64),
		    MSUTILS::XI64Hi(&m_current_time64),
		    MSUTILS::XI64Low(&m_current_time64));

    /* send new packet offset command (hint for security filter) */
    SendNewPacketOffsetCommand(m_current_packet_num64,
			       ms_max_ulong,
			       m_current_time64);

    /* set the source position */
    src_cmd.tag = E_SRC_CMD_SET_POSITION_TAG;
    src_cmd.data.set_position_data.position = m_current_packet_num64;

    m_p_attached_src->Command(this, &src_cmd);
    return;
}


/*---------------------------------------------------------------------------*/
void POSITIONER_FILTER::PrepareForTrickModeProcessing()
/*!<
  \Description: Prepares the filter to start processing in non-continuous mode
  \Returns: void
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("PrepareForTrickModeProcessing");

    POSITIONER_TRICK_FSM_EVENT event;

    XDEBUG_TRACE1_0("");

    ResetTrickInfo();

    /* new chunk */
    m_bytes_till_trick_skip = 0;


    /* we'll set this to true only when we issue the first read request after a skip */
    m_has_skipped = XFALSE;

    /* reset eof/bof flag - we should retry playing, maybe the file has grown
       or maybe we are now playing backwards.. */
    m_mdi_time_based_i_frames_eof = XFALSE;
    m_mdi_time_based_i_frames_bof = XFALSE;

    m_mdi_reached_bof = XFALSE;
    m_mdi_reached_eof = XFALSE;

    /*
       request the positioning info fsm to get the first position
       in the trick mode.
    */
    event.type = E_POS_TRICK_EV_POS_REQUIRED;
    TrickFsm(&event);

    return;
}


/*---------------------------------------------------------------------------*/
void POSITIONER_FILTER::ConvertPacketToTimeCallback(
    _in_ void *                 user_data,
    _in_ const MDI_SERVER_INFO  *p_info)
/*!<
  \Description: Callback function for the MetaConvertPacket
  \Parameters:
  \- user_data : pointer to the filter
  \- p_info : results of the conversion.
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("ConvertPacketToTimeCallback");

    POSITIONER_FILTER *p_positioner = (POSITIONER_FILTER*)user_data;
    POSITIONER_READING_FSM_EVENT event;
    MS_STATUS ms_status = MS_STATUS_OK;
    XI64 new_time;
    XI64 new_packet;
    DEST_PULL_READ_DONE_INFO read_done_info;


    XDEBUG_TRACE3_6("packet 2 time conversion complete - result is "
		    " newTime=(%ld, %lu), packet=(%ld, %lu). requested packet=[%ld, %lu].",
		    MSUTILS::XI64Hi(&p_info->u.convert_data.new_time),
		    MSUTILS::XI64Low(&p_info->u.convert_data.new_time),
		    MSUTILS::XI64Hi(&p_info->u.convert_data.new_packet_num),
		    MSUTILS::XI64Low(&p_info->u.convert_data.new_packet_num),
		    MSUTILS::XI64Hi(&p_positioner->m_current_packet_num64),
		    MSUTILS::XI64Low(&p_positioner->m_current_packet_num64));

    /* returned packet number must be >= than current packet - even at EOF */
    MS_ASSERT(XI64GE(&p_info->u.convert_data.new_packet_num,
		     &p_positioner->m_current_packet_num64));

    /* returned time stamp must be >= than current time stamp */
    MS_ASSERT(XI64GE(&p_info->u.convert_data.new_time,
		     &p_positioner->m_current_time64));

    /* reset EOF/BOF and set if needed */
    p_positioner->m_mdi_reached_eof = XFALSE;
    p_positioner->m_mdi_reached_bof = XFALSE;
    switch(p_info->ms_meta_status)
    {
	case MS_META_SUCCESS:
	    break;

	case MS_META_WARN_BEFORE_BEGIN:
	    XDEBUG_TRACE1_0("MDI convert packet reached begin");
	    p_positioner->m_mdi_reached_bof = XTRUE;
	    break;

	case MS_META_WARN_AFTER_END:
	    XDEBUG_TRACE1_0("MDI convert packet reached end");
	    p_positioner->m_mdi_reached_eof = XTRUE;
	    break;

	default:
	    /* metadata error */
	    XDEBUG_ERR1_1("Error received from mdi while converting "
			  "packet to time. ms_meta_status=%s",
			  MsMetaStatusToString(p_info->ms_meta_status));
	    XERR_RAISE(ms_status,
		       MS_COMMON::ConvertMdiStatus(p_info->ms_meta_status));
	    break;
    }

    XI64Set(&new_time, &p_info->u.convert_data.new_time);
    XI64Set(&new_packet, &p_info->u.convert_data.new_packet_num);

    if ((XTRUE == p_positioner->m_lower_boundary.is_set) ||
	(XTRUE == p_positioner->m_upper_boundary.is_set))
    {
	XI64 new_time_vb ;
	XI64 new_packet_vb ;
	POSITIONER_VIRTUAL_BOUNDARY_STATE pvb_state;

	p_positioner->TimeAndPacketVirtualBoundaryCheck(&new_time, &new_packet, &new_time_vb, &new_packet_vb, &pvb_state);
	switch(pvb_state)
	{
	    case POSITIONER_VIRTUAL_BOUNDARY_STATE_NONE:
		break;

	    case POSITIONER_VIRTUAL_BOUNDARY_STATE_BEFORE_BEGIN:
		XDEBUG_TRACE1_0("Virtual Boundary convert packet reached begin");
		p_positioner->m_mdi_reached_bof = XTRUE;
		XI64Set(&new_time, &new_time_vb);
		XI64Set(&new_packet, &new_packet_vb);
		break;

	    case POSITIONER_VIRTUAL_BOUNDARY_STATE_AFTER_END:
		XDEBUG_TRACE1_0("Virtual Boundary convert packet reached end");
		p_positioner->m_mdi_reached_eof = XTRUE;
		XI64Set(&new_time, &new_time_vb);
		XI64Set(&new_packet, &new_packet_vb);
		break;

	    case POSITIONER_VIRTUAL_BOUNDARY_STATE_INVALID:
	    case POSITIONER_VIRTUAL_BOUNDARY_STATE_LAST:
		MS_ASSERT("a state was reached which should never occur");
		break;
	}
    }

XDEBUG_EXIT_POINT:
    if (ms_status == MS_STATUS_OK)
    {
	/* fire an event */
	event.type = E_POS_READING_EV_TIME_STAMP_READY;
	event.data.time_stamp_info.p_time_stamp64 =
	    &new_time;
	event.data.time_stamp_info.p_packet_num64 =
	    &new_packet;
	p_positioner->ReadingFsm(&event);
    }
    else
    {
	MS_ASSERT_ZERO("failed to convert packet to time");
	p_positioner->ReadingFsmSetState(E_POS_READING_ST_ERROR);

	/* return read error */
	memset(&read_done_info, 0, sizeof(read_done_info));
	p_positioner->m_p_attached_dest->ReadDone(p_positioner,
			  ms_status,
			  &read_done_info);

    }
}

/*---------------------------------------------------------------------------*/
void POSITIONER_FILTER::ConvertStartEndTimeToPacketsCallback(
    _in_ void *                 user_data,
    _in_ const MDI_SERVER_INFO  *p_info)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("ConvertStartEndTimeToPacketsCallback");

    POSITIONER_FILTER            *p_positioner = (POSITIONER_FILTER*)user_data;
    POSITIONER_TRICK_FSM_EVENT   mdi_entries_event;
    XI64                         frame_length64;
    MS_META_STATUS               local_meta_status ;

    XDEBUG_TRACE3_1("ConvertTimeToPacket returned %d", p_info->ms_meta_status );
    MS_ASSERT((p_info->ms_meta_status == MS_META_SUCCESS) ||
	      (p_info->ms_meta_status == MS_META_WARN_BEFORE_BEGIN) ||
	      (p_info->ms_meta_status == MS_META_WARN_AFTER_END));

    /* reset EOF/BOF and set if needed */
    p_positioner->m_mdi_time_based_i_frames_eof = XFALSE;
    p_positioner->m_mdi_time_based_i_frames_bof = XFALSE;

    switch(p_info->ms_meta_status)
    {
	case MS_META_SUCCESS:
	    break;

	case MS_META_WARN_BEFORE_BEGIN:
	    XDEBUG_WARN1_0("Trying to convert time before begin");
	    p_positioner->m_mdi_time_based_i_frames_bof = XTRUE;
	    break;

	case MS_META_WARN_AFTER_END:
	    XDEBUG_WARN1_0("Trying to convert time after end");
	    p_positioner->m_mdi_time_based_i_frames_eof = XTRUE;
	    break;

	default:
	    break; /* errors will be raised later */
    }

    local_meta_status = p_info->ms_meta_status ;
    /* if a virtaul boundary was set*/
    if ((XTRUE == p_positioner->m_lower_boundary.is_set) ||
	(XTRUE == p_positioner->m_upper_boundary.is_set))
    {
	XI64 new_time_vb ;
	XI64 new_packet_vb ;
	POSITIONER_VIRTUAL_BOUNDARY_STATE pvb_state;
	XDEBUG_ASSERT(p_positioner->m_trick_info.entries_by_time_conevrsion_data.num_filled_entries > 0);

	p_positioner->TimeAndPacketVirtualBoundaryCheck(&p_positioner->m_trick_info.entries_by_time_conevrsion_data.new_time_array[1],
							&p_positioner->m_trick_info.entries_by_time_conevrsion_data.new_packet_array[1],
							&new_time_vb,
							&new_packet_vb,
							&pvb_state);
	if (POSITIONER_VIRTUAL_BOUNDARY_STATE_AFTER_END == pvb_state)
	{
	    XDEBUG_TRACE1_0("last entry is after virtual boundary end");
	    p_positioner->m_mdi_time_based_i_frames_eof = XTRUE;
	    local_meta_status = MS_META_WARN_AFTER_END ;
	}
	p_positioner->TimeAndPacketVirtualBoundaryCheck(&p_positioner->m_trick_info.entries_by_time_conevrsion_data.new_time_array[0],
							&p_positioner->m_trick_info.entries_by_time_conevrsion_data.new_packet_array[0],
							&new_time_vb,
							&new_packet_vb,
							&pvb_state);
	if (POSITIONER_VIRTUAL_BOUNDARY_STATE_BEFORE_BEGIN == pvb_state)
	{
	    XDEBUG_TRACE1_0("first entry is before virtual boundary begin");
	    p_positioner->m_mdi_time_based_i_frames_bof = XTRUE;
	    local_meta_status = MS_META_WARN_BEFORE_BEGIN ;
	}
    }

    /* if there was no error and we have both times converted - continue */
    if (local_meta_status == MS_META_SUCCESS)
    {
        p_positioner->m_trick_info.is_entry_by_time = XTRUE;

	/* packet num */
	XI64Set(&(p_positioner->m_trick_info.entry_by_time.packetNum),
		&(p_positioner->m_trick_info.entries_by_time_conevrsion_data.new_packet_array[0]));

	/* time */
	XI64Set(&(p_positioner->m_trick_info.entry_by_time.time),
		&(p_positioner->m_trick_info.entries_by_time_conevrsion_data.new_time_array[0]));

	/* if we reached a negative time, set to 0 */
	if (XI64Equal(&p_positioner->m_trick_info.entry_by_time.time , &ms_zero64))
	{
	    /*
	     * in case the returned time equals to zero , we'll lit the bof flag.
	     * the reason is that it could be that if we've reqeusted start time
	     * 0 , though it's the begining of the file , we wouldn't receive bof
	     */
	    XDEBUG_TRACE1_0("Reached start time zero, lit begin flag");
	    p_positioner->m_mdi_time_based_i_frames_bof = XTRUE;
	}

	/* frame length = end_block_pkt_num - start_block_pkt_num */
	XI64Sub(&frame_length64,
		&(p_positioner->m_trick_info.entries_by_time_conevrsion_data.new_packet_array[1]),
		&(p_positioner->m_trick_info.entries_by_time_conevrsion_data.new_packet_array[0]));

	MS_ASSERT(MSUTILS::XI64Hi(&frame_length64) == 0);
	p_positioner->m_trick_info.entry_by_time.frameLength = MSUTILS::XI64Low(&frame_length64);

	/* entry type - set something there, even though it did not come from MDI.
	   or maybe we should set it to META_ENTRY_TYPE_UNDEFINED?? */
	p_positioner->m_trick_info.entry_by_time.type = META_ENTRY_TYPE_TIME;

	XDEBUG_TRACE3_5("start time = (%ld,%lu),"
			"start packet = (%ld,%lu), frame length = %d",
			MSUTILS::XI64Hi(&(p_positioner->m_trick_info.entry_by_time.time)),
			MSUTILS::XI64Low(&(p_positioner->m_trick_info.entry_by_time.time)),
			MSUTILS::XI64Hi(&(p_positioner->m_trick_info.entry_by_time.packetNum)),
			MSUTILS::XI64Low(&(p_positioner->m_trick_info.entry_by_time.packetNum)),
			        p_positioner->m_trick_info.entry_by_time.frameLength);
    }

    /* post message to FSM */
    mdi_entries_event.type =
	E_POS_TRICK_EV_REQ_ENTRIES_DONE;
    mdi_entries_event.data.entries_complete_result = local_meta_status;
    p_positioner->TrickFsm(&mdi_entries_event);
}

/*---------------------------------------------------------------------------*/
void POSITIONER_FILTER::ConvertBlockByEndTimeCallback(
    _in_ void *                 user_data,
    _in_ const MDI_SERVER_INFO  *p_info)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("ConvertBlockByEndTimeCallback");

    POSITIONER_FILTER            *p_positioner = (POSITIONER_FILTER*)user_data;
    POSITIONER_TRICK_FSM_EVENT   mdi_entries_event;
    XI64                         start_time ;
    XI64                         start_packet ;
    XBOOL                        has_hit_edge ;
    XBOOL                        is_fatal_virtual_boundary_error = XFALSE ;
    XBOOL                        is_before_begin_virtual_boundary = XFALSE ;

    XDEBUG_TRACE1_1("ConvertBlockByEndTime returned %d", p_info->ms_meta_status);
    MS_ASSERT((p_info->ms_meta_status == MS_META_SUCCESS) ||
	      (p_info->ms_meta_status == MS_META_WARN_BEFORE_BEGIN) ||
	      (p_info->ms_meta_status == MS_META_WARN_AFTER_END));

    /* reset EOF/BOF and set if needed */
    p_positioner->m_mdi_time_based_i_frames_eof = XFALSE;
    p_positioner->m_mdi_time_based_i_frames_bof = XFALSE;

    switch(p_info->ms_meta_status)
    {
	case MS_META_SUCCESS:
	    break;

	case MS_META_WARN_BEFORE_BEGIN:
	    XDEBUG_WARN1_0("Trying to convert time before BOF");
	    p_positioner->m_mdi_time_based_i_frames_bof = XTRUE;
	    break;

	case MS_META_WARN_AFTER_END:
	    XDEBUG_WARN1_0("Trying to convert time after EOF");
	    p_positioner->m_mdi_time_based_i_frames_eof = XTRUE;
	    break;

	default:
	    break; /* errors will be raised later */
    }

    start_time = p_info->u.convert_block_data.new_start_time;
    start_packet = p_info->u.convert_block_data.new_start_packet_num;
    has_hit_edge = p_info->u.convert_block_data.has_hit_edge;

    /* if did not hit real boundary from MDI, check virtual boundary */
    if ((XTRUE == p_positioner->m_lower_boundary.is_set) ||
	(XTRUE == p_positioner->m_upper_boundary.is_set))
    {
	XI64 new_time_vb ;
	XI64 new_packet_vb ;
	POSITIONER_VIRTUAL_BOUNDARY_STATE pvb_state;
	/* check the last entry in the array */
	p_positioner->TimeAndPacketVirtualBoundaryCheck(&p_info->u.convert_block_data.new_end_time, &p_info->u.convert_block_data.new_end_packet_num, &new_time_vb, &new_packet_vb, &pvb_state);
	if (POSITIONER_VIRTUAL_BOUNDARY_STATE_AFTER_END == pvb_state)
	{
	    XDEBUG_WARN1_0("End of block should never be after end");
	    is_fatal_virtual_boundary_error = XTRUE ;
	} else if (POSITIONER_VIRTUAL_BOUNDARY_STATE_BEFORE_BEGIN == pvb_state)
	{
	    XDEBUG_TRACE1_0("end of block time before virtual boundary begin");
	    is_before_begin_virtual_boundary = XTRUE ;
	    p_positioner->m_mdi_time_based_i_frames_bof = XTRUE;
	}
	else
	{
	    p_positioner->TimeAndPacketVirtualBoundaryCheck(&p_info->u.convert_block_data.new_start_time, &p_info->u.convert_block_data.new_start_packet_num, &new_time_vb, &new_packet_vb, &pvb_state);
	    if (POSITIONER_VIRTUAL_BOUNDARY_STATE_AFTER_END == pvb_state)
	    {
		XDEBUG_WARN1_0("start of block should never be after end");
		is_fatal_virtual_boundary_error = XTRUE ;
	    } else if (POSITIONER_VIRTUAL_BOUNDARY_STATE_BEFORE_BEGIN == pvb_state)
	    {
		XDEBUG_TRACE1_0("start of block time before virtual boundary begin");
		start_time = new_time_vb;
		start_packet = new_packet_vb;
		has_hit_edge = XTRUE;
	    }
	    else
	    {
		/* just to suppress MISRA.IF.NO_ELSE warning */
	    }
	}
    }

    if(! ((p_info->ms_meta_status == MS_META_SUCCESS) ||
	  (p_info->ms_meta_status == MS_META_WARN_BEFORE_BEGIN) ||
	  (is_fatal_virtual_boundary_error == XFALSE )))
    {
	XDEBUG_ERR1_1("mdi server convert block returned error %d",
		      p_info->ms_meta_status);
	MS_ASSERT_ZERO("mdi server convert block returned error");
	p_positioner->m_trick_info.block_entry.is_valid = XFALSE;
    }
    else if ((p_info->ms_meta_status == MS_META_WARN_BEFORE_BEGIN) ||
	     (is_before_begin_virtual_boundary == XTRUE))
    {
	/* ALL block is before bof - data is not valid */
	XDEBUG_TRACE1_0("before bof. invalidate entry");
	p_positioner->m_trick_info.block_entry.is_valid = XFALSE;
    }
    else /* meta_status == META_SUCCESS or (is_before_begin_virtual_boundary == false and not in fatal error state)*/
    {
	/* update all the block info */
        p_positioner->m_trick_info.block_entry.is_valid = XTRUE;

        p_positioner->m_trick_info.block_entry.start_time =
	    start_time;
        p_positioner->m_trick_info.block_entry.start_packet_num =
	    start_packet;
        p_positioner->m_trick_info.block_entry.end_time =
	    p_info->u.convert_block_data.new_end_time;
        p_positioner->m_trick_info.block_entry.end_packet_num =
 	    p_info->u.convert_block_data.new_end_packet_num;

	/* if hit edge - raise bof flag */
	if (has_hit_edge == XTRUE)
	{
	    XDEBUG_TRACE1_0("set BOF flag, as convert block has hit edge");

	    p_positioner->m_mdi_time_based_i_frames_bof = XTRUE;
	    p_positioner->m_trick_info.is_last_skip = XTRUE;
	}

	XDEBUG_TRACE1_8("-MS_SMOOTH_REWIND- block: "
			"start time = (%ld,%lu), start packet = (%ld,%lu), "
			"end time = (%ld,%lu), end packet = (%ld,%lu).",
			MSUTILS::XI64Hi(&(p_positioner->m_trick_info.block_entry.start_time)),
			MSUTILS::XI64Low(&(p_positioner->m_trick_info.block_entry.start_time)),
			MSUTILS::XI64Hi(&(p_positioner->m_trick_info.block_entry.start_packet_num)),
			MSUTILS::XI64Low(&(p_positioner->m_trick_info.block_entry.start_packet_num)),
			MSUTILS::XI64Hi(&(p_positioner->m_trick_info.block_entry.end_time)),
			MSUTILS::XI64Low(&(p_positioner->m_trick_info.block_entry.end_time)),
			MSUTILS::XI64Hi(&(p_positioner->m_trick_info.block_entry.end_packet_num)),
			MSUTILS::XI64Low(&(p_positioner->m_trick_info.block_entry.end_packet_num)));
    } /* end of meta_status == META_SUCCESS or (is_before_begin_virtual_boundary == false and not in fatal error state) */

    /* post message to FSM */
    mdi_entries_event.type = E_POS_TRICK_EV_REQ_ENTRIES_DONE;
    mdi_entries_event.data.entries_complete_result = p_info->ms_meta_status;
    p_positioner->TrickFsm(&mdi_entries_event);
}


/*---------------------------------------------------------------------------*/
void POSITIONER_FILTER::SendNewPacketOffsetCommand(
    _in_ XI64               offset,
    _in_ XULONG             num_packets,
    _in_ XI64               packet_time)
/*!<
  \Description: Sends a new packet offset command to the destination informing
  the destination that the positioner intends to skip to that packet offset.

  \Parameters:
  \- offset: first packet at new position
  \- num_packets: number of packets at new position
  \- packet_time: time of first packet at new position
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("SendNewPacketOffsetCommand");

    DEST_CMD new_packet_offset_cmd;
    XI64 end_of_new_packet_offset;
    XI64 new_packet_offset_len;

    XI64SetLong(&new_packet_offset_len, 0, num_packets);
    XI64Add(&end_of_new_packet_offset,
	    &offset,
	    &new_packet_offset_len);

    XDEBUG_TRACE2_5("NewPacketOffset: (%lu,%ld)->(%lu,%ld). length=%d.",
		    MSUTILS::XI64Hi(&offset),
		    MSUTILS::XI64Low(&offset),
		    MSUTILS::XI64Hi(&end_of_new_packet_offset),
		    MSUTILS::XI64Low(&end_of_new_packet_offset),
		    num_packets);

    new_packet_offset_cmd.tag = E_DEST_CMD_NEW_PACKET_OFFSET_TAG;
    new_packet_offset_cmd.data.new_packet_offset_data.packet_offset = offset;
    new_packet_offset_cmd.data.new_packet_offset_data.num_packets = num_packets;
    new_packet_offset_cmd.data.new_packet_offset_data.packet_time = packet_time;

    m_p_attached_dest->Command(this, &new_packet_offset_cmd);
    return;
}

/*---------------------------------------------------------------------------*/
void POSITIONER_FILTER::HandlePersistentConnectionConfigPositionCommand( _in_ const XI64 *start_time,
								  _in_ const XI64 *start_packet)
/*!<
  \Description: configure position according to the requested position on persistent connection
  (to horizontal client). this function handles PERSISTENT_CONNECTION_CONFIG_POSITION command
  and should be called only in state E_POS_READING_ST_IDLE.
  note that on persistent connection trick mode is not expected.

  \Parameters:
  \- start_time: new start position time
  \- start_packets: new start position packet
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("HandlePersistentConnectionConfigPositionCommand");
    MS_STATUS                ms_status;
    POSITIONER_CONFIG_PARAMS new_config_params;

    if (m_reading_fsm_state == E_POS_READING_ST_IDLE)
    {
	if ((!IsInTrickMode()) &&(!IsTrickSkipRequired()))
	{
	    /* configure new position.
	       since there is no trick mode on persistent connection:
	       1. there is no need to do UnConfigure() as its relevant only for trick mode.
	       2. there is no change in PLAYBACK_MODE.
	    */
	    new_config_params = m_config_params; /* current config */
	    new_config_params.start_time64 = *start_time;
	    new_config_params.start_packet_num64 = *start_packet;
	    ms_status = Configure(&new_config_params);
	    if (ms_status != MS_STATUS_OK)
	    {
		XDEBUG_ERR1_0("failed to configure new position on persistent connection");
		ReadingFsmSetState(E_POS_READING_ST_ERROR);
	    }
	}
	else
	{
	    MS_ASSERT_ZERO("trick mode is not expected on persistent connection!");
	}
    }
    else
    {
	MS_ASSERT_ZERO("Config Position on persistent connection is only allowed in idle state!");
    }
}


/**
 * @brief chooses according to the bitrate the stream definition.
 *
 * @param job_id      - job id to exectue
 * @param operation   - do or undo op.
 * @param p_user_data - cookie.
 *
 * @temporal asynchronous, long
 */

void POSITIONER_FILTER::HandleDetermineStreamBitrateJob(
    uint32_t        job_id,
    JOB_OPERATION   operation,
    void           *p_user_data)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("HandleDetermineStreamBitrateJob");

    POSITIONER_FILTER 	*p_positioner    = (POSITIONER_FILTER*)p_user_data;
    ITEM_VARIABLE 	 item_var;

    MS_ASSERT(job_id == MS_JOB_ID_DETERMINE_STREAM_BITRATE);

    /* get the MDI context from the item variables */
    p_positioner->m_p_item->GetVariable(E_ITEM_VAR_TYPE_MD_CONTEXT, &item_var);

    switch (operation)
    {
	case E_JOB_OPERATION_DO:

	    MS_ASSERT(p_positioner->m_bitrate_monitor_state == E_BITRATE_MONITOR_IDLE);
	    /* no timer is needed here. simply change for state impling we're
	       waiting on MDI calback */
	    p_positioner->BitrateFsmSetState(E_BITRATE_MONITOR_WAITING_MDI_CLBK);

	    /* retrieve the bitrate of the stream from mdi_server. */
	    MDI_SERVER_GetStreamBitRate(
		FirstGetStreamBitRateClbk ,  /*clbk*/
		p_positioner,
		item_var.u.metadata_context.context);
	    break;

	case E_JOB_OPERATION_UNDO:
	    switch(p_positioner->m_bitrate_monitor_state)
	    {
		case E_BITRATE_MONITOR_WAITING_MDI_CLBK:
		    /* if undo is called but we're still waiting for a callback from
		       MDI , simply set to the appropiate state and wait for the callback.*/
		    p_positioner->BitrateFsmSetState(E_BITRATE_MONITOR_WAITING_MDI_CLBK_AND_UNDO_JOB);
		    break;

		case E_BITRATE_MONITOR_WAITING_TICK:
		    /* if we're waiting for the Timer to expire, simply cancel
		       the timer event , and noitfy job undo has ended*/
		    MS_ASSERT(p_positioner->m_bitrate_monitor_timer.IsSet());
		    p_positioner->m_bitrate_monitor_timer.Cancel();
		    p_positioner->BitrateFsmSetState(E_BITRATE_MONITOR_IDLE);
		    p_positioner->m_p_item->JobUndone(MS_JOB_ID_DETERMINE_STREAM_BITRATE);
		    break;

		case E_BITRATE_MONITOR_WAITING_MDI_CLBK_AND_UNDO_JOB:
		    /*shouldn't happen*/
		    MS_ASSERT_ZERO("Undo job already requested ??? ");
		    break;

		case E_BITRATE_MONITOR_IDLE:
		    MS_ASSERT_ZERO("Request to Undo job in wrong state");
		    break;
	    }
	    break;

	case E_JOB_OPERATION_INVALID:
	case E_JOB_OPERATION_LAST:
	    XDEBUG_ERR1_0("Invalid type of operation");
	    break;
    }
}

/**
 * @brief retrival of bitrate from mdi has ended. determine streams
 *        bitrate accordingly.
 *
 * @param user_data pointer to item.
 * @param p_info    streams bitrate.
 *
 * @temporal synchronous, immediate
 * @sa HandleDetermineStreamBitrateJob
 */

void POSITIONER_FILTER::FirstGetStreamBitRateClbk (
    _in_ void                   *p_user_data,
    _in_ const MDI_SERVER_INFO  *p_info)
{
    MS_STATUS 	ms_status = MS_STATUS_OK;

    POSITIONER_FILTER 	*p_positioner    = (POSITIONER_FILTER*)p_user_data;

    SetStreamBitRateClbk (p_user_data, p_info);

    p_positioner->m_p_item->JobDone(
	MS_JOB_ID_DETERMINE_STREAM_BITRATE,
	ms_status);
}

/**
 * @brief callback returned from MDI with the stream bitrate.
 *
 * @param p_user_data - pointer to positioner filter
 * @param p_info      - bitrate information.
 *
 * @temporal synchronous, immediate
 * @sa BitrateMonitorTimerTickEvent
 */
void POSITIONER_FILTER::SetStreamBitRateClbk(
    _in_ void                   *p_user_data,
    _in_ const MDI_SERVER_INFO  *p_info)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("SetStreamBitRateClbk");

    POSITIONER_FILTER 	*p_positioner = (POSITIONER_FILTER*)p_user_data;
    ITEM_VARIABLE 	 item_var;

    XDEBUG_TRACE1_1("bitrate returned from mdi is %d kbit-sec  " ,
		    p_info->u.get_bitrate_data.kbitrate_data );

    switch(p_positioner->m_bitrate_monitor_state)
    {
	case E_BITRATE_MONITOR_WAITING_MDI_CLBK:

	    /*
	       In case we got success or even before begin or after end,
	       we will use the results from MDI to calculate the stream
	       average bit rate and store it in item.
	    */
	    if ((p_info->ms_meta_status == MS_META_SUCCESS) ||
		(p_info->ms_meta_status == MS_META_WARN_BEFORE_BEGIN) ||
		(p_info->ms_meta_status == MS_META_WARN_AFTER_END))
	    {
		if ((p_info->ms_meta_status == MS_META_WARN_BEFORE_BEGIN) ||
		    (p_info->ms_meta_status == MS_META_WARN_AFTER_END))
		{
		    MS_MIL_DBG_1("Request bitrate from MDI has returned "
				 "before begin or after end. This is probably "
				 "related to CQ216666. "
				 "Using results in any case ms_meta_status=%s",
				 MsMetaStatusToString(p_info->ms_meta_status));
		}

		/* update bitrate in item variables. */
		memset(&item_var, 0, sizeof(ITEM_VARIABLE));
		p_positioner->m_p_item->GetVariable(E_ITEM_VAR_TYPE_STREAM_BITRATE, &item_var);

		/* print warning only if there is really a new bitrate */
		if (item_var.u.stream_bitrate.bitrate !=
		    p_info->u.get_bitrate_data.kbitrate_data)
		{
		    XDEBUG_WARN2_2("New bitrate: %ld, Old bitrate: %ld.",
				   p_info->u.get_bitrate_data.kbitrate_data,
				   item_var.u.stream_bitrate.bitrate);
		}

		memset(&item_var, 0, sizeof(ITEM_VARIABLE));
		item_var.type = E_ITEM_VAR_TYPE_STREAM_BITRATE;
		item_var.u.stream_bitrate.bitrate =
		    p_info->u.get_bitrate_data.kbitrate_data;
		p_positioner->m_p_item->SetVariable(&item_var);
	    }
	    else /* real error from MDI - don't use the results*/
	    {
		XDEBUG_ERR1_1("Request bitrate from MDI has failed."
			      "ms_meta_status=%s. Not using results from MDI "
			      "Will try again later...",
			      MsMetaStatusToString(p_info->ms_meta_status));
	    }

	    /* set timer for time left */
	    p_positioner->BitrateFsmSetState(E_BITRATE_MONITOR_WAITING_TICK);

	    XDEBUG_TRACE3_1("Timeout to wait : %ld" ,
	            p_positioner->m_stream_bitrate_query_timeout);

	    p_positioner->m_bitrate_monitor_timer.Set(p_positioner->m_stream_bitrate_query_timeout);

	    /* set next timeout to be double the current timeout, so that we
	       don't exhaust the system unnecessarily. But don't grow too much.. */
	    if ((p_positioner->m_stream_bitrate_query_timeout * 2) < MS_MAX_TIMEOUT)
	    {
	        p_positioner->m_stream_bitrate_query_timeout *= 2;
	    }
	    break;

	case E_BITRATE_MONITOR_WAITING_MDI_CLBK_AND_UNDO_JOB:
	    p_positioner->m_p_item->JobUndone(MS_JOB_ID_DETERMINE_STREAM_BITRATE);
	    break;

	case E_BITRATE_MONITOR_IDLE:
	case E_BITRATE_MONITOR_WAITING_TICK:
	    MS_ASSERT_ZERO("received callback in a wrong state");
	    break;
    }
}

/**
 * @brief timer's timeout function.
 *
 * @param event          event causing timer to be called.
 * @param p_timer_owner  pointer to positioner filter.
 *
 * @temporal asynchronous, long
 */
void POSITIONER_FILTER::BitrateMonitorTimerTickEvent(
    _in_ TIMER_EVENT 	 event,
    _in_ void 		*p_timer_owner)
{
    POSITIONER_FILTER   *p_positioner = (POSITIONER_FILTER *)p_timer_owner;
    ITEM_VARIABLE 	 item_var;

    /* get the MDI context from the item variables */
    p_positioner->m_p_item->GetVariable(E_ITEM_VAR_TYPE_MD_CONTEXT, &item_var);

    if (event == E_TIMER_EVENT_TICKED)
    {
	/* set timer for time left */
        p_positioner->BitrateFsmSetState(E_BITRATE_MONITOR_WAITING_MDI_CLBK);

	MDI_SERVER_GetStreamBitRate(
	    SetStreamBitRateClbk ,  /*clbk*/
	    p_positioner,
	    item_var.u.metadata_context.context);
    }
}


/*---------------------------------------------------------------------------*/
void POSITIONER_FILTER::TimeAndPacketVirtualBoundaryCheck(_in_ const XI64* p_time_to_check,
							    _in_ const XI64* p_packet_to_check,
							    _out_ XI64* p_new_time,
							    _out_ XI64* p_new_packet,
							    _out_ POSITIONER_VIRTUAL_BOUNDARY_STATE* p_pvb_state)
/*!<
  \Description: check the time and packet against the virtual boundary. return the relative state of the
                given packet/time. if the given packet time is beyond a boundary,
		the function will return the virtual boundary packet/time. otherwise, it will return
		the same value as the given packet/time.
		the function check first if the given is before begin, and then after end.
		so if the packet time are both before begin and after end, it will return after end.

  \Parameters:
  \- p_time_to_check : time to check
  \- p_packet_to_check : packet to check
  \- p_new_time : new time as described above
  \- p_new_packet : new packet as described above
  \- p_pvb_state : the relative state of the packet/time to check against the virtual boundary
  \*---------------------------------------------------------------------------*/
{
    *p_pvb_state = POSITIONER_VIRTUAL_BOUNDARY_STATE_NONE;
    XI64Set(p_new_time, p_time_to_check);
    XI64Set(p_new_packet, p_packet_to_check);

    if (XTRUE == m_lower_boundary.is_set)
    {
	if (XI64GR(&m_lower_boundary.time_pos, p_time_to_check) || XI64GR(&m_lower_boundary.packet_pos, p_packet_to_check))
	{
	    *p_pvb_state = POSITIONER_VIRTUAL_BOUNDARY_STATE_BEFORE_BEGIN;
	    XI64Set(p_new_time, &m_lower_boundary.time_pos);
	    XI64Set(p_new_packet, &m_lower_boundary.packet_pos);
	}
    }

    if (XTRUE == m_upper_boundary.is_set)
    {
	if (XI64GR(p_time_to_check, &m_upper_boundary.time_pos) || XI64GR(p_packet_to_check, &m_upper_boundary.packet_pos))
	{
	    *p_pvb_state = POSITIONER_VIRTUAL_BOUNDARY_STATE_AFTER_END;
	    XI64Set(p_new_time, &m_upper_boundary.time_pos);
	    XI64Set(p_new_packet, &m_upper_boundary.packet_pos);
	}
    }

}

/* printing functions are not compiled in non_debug version */
#if (XDEBUG_CONFIG_COMPILE_LEVEL > XDEBUG_LEVEL_NONE)
/*---------------------------------------------------------------------------*/
const char *POSITIONER_FILTER::PositionerReadingFsmEventToString(
    _in_ POSITIONER_READING_FSM_EVENT_TYPE positioner_reading_fsm_event_type)
/*!<
  \Description: returns a string representation of a
                POSITIONER_READING_FSM_EVENT_TYPE
  \Parameters:
  \- positioner_reading_fsm_event_type : a POSITIONER_READING_FSM_EVENT_TYPE
  \Returns: a string matching the positioner_reading_fsm_event_type
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("PositionerReadingFsmEventToString");

    switch(positioner_reading_fsm_event_type)
    {
	case E_POS_READING_EV_INVALID:
	    return "E_POS_READING_EV_INVALID";
        case E_POS_READING_EV_CONFIGURE:
            return "E_POS_READING_EV_CONFIGURE";
        case E_POS_READING_EV_UNCONFIGURE:
            return "E_POS_READING_EV_UNCONFIGURE";
        case E_POS_READING_EV_READ:
            return "E_POS_READING_EV_READ";
        case E_POS_READING_EV_DONE_RETRIEVING_INFO:
            return "E_POS_READING_EV_DONE_RETRIEVING_INFO";
        case E_POS_READING_EV_READ_DONE:
            return "E_POS_READING_EV_READ_DONE";
        case E_POS_READING_EV_TIME_STAMP_READY:
            return "E_POS_READING_EV_TIME_STAMP_READY";
        case E_POS_READING_EV_CANCEL_READ:
            return "E_POS_READING_EV_CANCEL_READ";
        case E_POS_READING_EV_LAST:
            return "E_POS_READING_EV_LAST";
    }


    MS_ASSERT_ZERO("Invalid POSITIONER_READING_FSM_EVENT_TYPE to print");
    return "Illegal POSITIONER_READING_FSM_EVENT_TYPE";
}

/*---------------------------------------------------------------------------*/
const char *POSITIONER_FILTER::PositionerTrickFsmEventToString(
    _in_ POSITIONER_TRICK_FSM_EVENT_TYPE positioner_trick_fsm_event_type)
/*!<
  \Description: returns a string representation of a POSITIONER_TRICK_FSM_EVENT_TYPE
  \Parameters:
  \- positioner_trick_fsm_event_type : a POSITIONER_TRICK_FSM_EVENT_TYPE
  \Returns: a string matching the positioner_trick_fsm_event_type
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("PositionerTrickFsmEventToString");

    switch(positioner_trick_fsm_event_type)
    {
        case E_POS_TRICK_EV_INVALID:
            return "E_POS_TRICK_EV_INVALID";
        case E_POS_TRICK_EV_POS_REQUIRED:
            return "E_POS_TRICK_EV_POS_REQUIRED";
        case E_POS_TRICK_EV_REQ_ENTRIES_DONE:
            return "E_POS_TRICK_EV_REQ_ENTRIES_DONE";
	case E_POS_TRICK_EV_ABORT_ENTRIES_REQ:
	    return "E_POS_TRICK_EV_ABORT_ENTRIES_REQ";
        case E_POS_TRICK_EV_LAST:
            return "E_POS_TRICK_EV_LAST";
    }


    MS_ASSERT_ZERO("Invalid POSITIONER_TRICK_FSM_EVENT_TYPE to print");
    return "Illegal POSITIONER_TRICK_FSM_EVENT_TYPE";
}

/*---------------------------------------------------------------------------*/
const char *POSITIONER_FILTER::PositionerReadingFsmStateToString(
    _in_ POSITIONER_READING_FSM_STATE positioner_reading_fsm_state)
/*!<
  \Description: returns a string representation of a POSITIONER_READING_FSM_STATE
  \Parameters:
  \- positioner_reading_fsm_state : a POSITIONER_READING_FSM_STATE
  \Returns: a string matching the positioner_reading_fsm_state
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("PositionerReadingFsmStateToString");

    switch(positioner_reading_fsm_state)
    {
        case E_POS_READING_ST_INVALID:
            return "E_POS_READING_ST_INVALID";
        case E_POS_READING_ST_IDLE:
            return "E_POS_READING_ST_IDLE";
        case E_POS_READING_ST_WAIT_TRICK_INFO:
            return "E_POS_READING_ST_WAIT_TRICK_INFO";
        case E_POS_READING_ST_WAIT_TIMESTAMP:
            return "E_POS_READING_ST_WAIT_TIMESTAMP";
        case E_POS_READING_ST_WAIT_READ_DONE:
            return "E_POS_READING_ST_WAIT_READ_DONE";
        case E_POS_READING_ST_ERROR:
            return "E_POS_READING_ST_ERROR";
        case E_POS_READING_ST_LAST:
            return "E_POS_READING_ST_LAST";
    }


    MS_ASSERT_ZERO("Invalid POSITIONER_READING_FSM_STATE to print");
    return "Illegal POSITIONER_READING_FSM_STATE";
}

/*---------------------------------------------------------------------------*/
const char *POSITIONER_FILTER::PositionerTrickFsmStateToString(
    _in_ POSITIONER_TRICK_FSM_STATE positioner_trick_fsm_state)
/*!<
  \Description: returns a string representation of a POSITIONER_TRICK_FSM_STATEes
  \Parameters:
  \- positioner_trick_fsm_state : a POSITIONER_TRICK_FSM_STATE
  \Returns: a string matching the positioner_trick_fsm_state
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("PositionerTrickFsmStateToString");

    switch(positioner_trick_fsm_state)
    {
        case E_POS_TRICK_ST_INVALID:
            return "E_POS_TRICK_ST_INVALID";
        case E_POS_TRICK_ST_IDLE:
            return "E_POS_TRICK_ST_IDLE";
        case E_POS_TRICK_ST_WAITING_ENTRIES:
            return "E_POS_TRICK_ST_WAITING_ENTRIES";
        case E_POS_TRICK_ST_UPDATE_REQUIRED:
            return "E_POS_TRICK_ST_UPDATE_REQUIRED";
	case E_POS_TRICK_ST_ABORTING:
	    return "E_POS_TRICK_ST_ABORTING";
        case E_POS_TRICK_ST_ERROR:
            return "E_POS_TRICK_ST_ERROR";
        case E_POS_TRICK_ST_LAST:
            return "E_POS_TRICK_ST_LAST";
    }


    MS_ASSERT_ZERO("Invalid POSITIONER_TRICK_FSM_STATE to print");
    return "Illegal POSITIONER_TRICK_FSM_STATE";
}


const char *POSITIONER_FILTER::BitRateTimerFsmStateToString(
    _in_ BITRATE_MONITOR_TIMER_FSM_STATE stream_bitrate_fsm_state)
/*!<
  \Description: returns a string representation of a POSITIONER_TRICK_FSM_STATEes
  \Parameters:
  \- positioner_trick_fsm_state : a POSITIONER_TRICK_FSM_STATE
  \Returns: a string matching the positioner_trick_fsm_state
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("BitRateTimerFsmStateToString");

    switch(stream_bitrate_fsm_state)
    {
        case E_BITRATE_MONITOR_IDLE:
            return "E_BITRATE_MONITOR_IDLE";

        case E_BITRATE_MONITOR_WAITING_TICK:
            return "E_BITRATE_MONITOR_WAITING_TICK";

        case E_BITRATE_MONITOR_WAITING_MDI_CLBK:
            return "E_BITRATE_MONITOR_WAITING_MDI_CLBK";

        case E_BITRATE_MONITOR_WAITING_MDI_CLBK_AND_UNDO_JOB:
            return "E_BITRATE_MONITOR_WAITING_MDI_CLBK_AND_UNDO_JOB";

    }


    MS_ASSERT_ZERO("Invalid BitRateTimerFsmStateToString to print");
    return "Illegal BITRATE_MONITOR_TIMER_FSM_STATE";
}

#endif /* end of if (XDEBUG_CONFIG_COMPILE_LEVEL > XDEBUG_LEVEL_NONE) */



#ifndef _MIL_PVR_DEBUG_H
#define _MIL_PVR_DEBUG_H
/* PVR Milestones */
/* Version: 0.6   */
#include "mil_xtv_sub_components.h"

#define MS_COMPONENTS_ID	    MS_COMP_XTV  
#define MS_SUB_COMPONENTS_ID	_MIL_G_PVR

typedef enum
{
	/* Record Module Milestones */
	/* Start recording request */
	START_RECORDING_REQUEST__PROG_ID_d_XCON_d = 1,
	/* Recording started */
	STARTED_RECORDING__PROG_ID_d_XCON_d_REC_REASON_d,
	/* Stop recording request */
	STOP_RECORDING_REQUEST__PROG_ID_d_XCON_d_IS_CANCEL_d,
	/* Recording stopped */
	STOPPED_RECORDING__PROG_ID_d_XCON_d_REC_REASON_d,

	/* Play Module Milestones */
	/* Start play request */
	START_PLAY_REQUEST__PROG_ID_d_XCON_d_DEST_s_ORIGIN_d_OFFSET_IN_MS_d_SPEED_d_IS_RB_d,
	/* Playback started */
	STARTED_PLAY__PROG_ID_d_XCON_d_REC_REASON_d,
	/* Stop playback request */
	STOP_PLAY_REQUEST__PROG_ID_d_XCON_d,
	/* Playback stopped */
	STOPPED_PLAY__PROG_ID_d_XCON_d_REC_REASON_d,
	/* Set playback speed */
	SET_PLAY_SPEED_REQUEST__XCON_d_SPEED_d,
	/* Playback speed has been set */
	PLAY_SPEED_HAS_BEEN_SET__XCON_d_SPEED_d,
	/* Set Playback position */
	SET_PLAY_POSITION_REQUEST__XCON_d_ORIGIN_d_OFFSET_IN_MS_d,
	/* Playback position has been set */
	PLAY_POSITION_HAS_BEEN_SET__XCON_d_OFFSET_IN_MS_d,

	/* VOD Play Module Milestones */
	/* Start VODPlay request */
	START_VOD_PLAY_REQUEST__SRC_s_XCON_d_PROG_ID_d_DEST_d_ORIGIN_d_OFFSET_IN_MS_d_SPEED_d_IS_RB_d,
	/* VOD Play started */
	STARTED_VOD_PLAY__PROG_ID_d_XCON_d_REC_REASON_d,
	/* Stop VOD play request */
	STOP_VOD_PLAY_REQUEST__PROG_ID_d_XCON_d,
	/* VOD Play stopped */
	STOPPED_VOD_PLAY__PROG_ID_d_XCON_d,
	/* Set VOD Play speed */
	SET_VOD_PLAY_SPEED_REQUEST__XCON_d_SPEED_d,
	/* VOD Playk speed has been set */
	VOD_PLAY_SPEED_HAS_BEEN_SET__XCON_d_SPEED_d,
	/* Set VOD_Play position */
	SET_VOD_PLAY_POSITION_REQUEST__XCON_d_ORIGIN_d_OFFSET_IN_MS_d,
	/* VOD_Playback position has been set */
	VOD_PLAY_POSITION_HAS_BEEN_SET__XCON_d_ORIGIN_d_OFFSET_IN_MS_d,

	/* Live Module Milestones */
	/* Start live request */
	START_LIVE_REQUEST__SRC_s_XCON_d_DEST_s_LIVE_ACTION_d_LIVE_STRATEGY_x_LIVE_PRIORITY_d_PTUNER_d_STAT_d,
	/* Live started */
	STARTED_LIVE__XCON_d_REC_REASON_d,
	/* Stop live request */
	STOP_LIVE_REQUEST__XCON_d,
	/* Live request stopped */
	STOPPED_LIVE__XCON_d_REC_REASON_d,
	/* Set Ip LIve speed */
	SET_LIVE_SPEED_REQUEST__XCON_d_SPEED_d,
	/* Ip LIve speed has been set */
	LIVE_SPEED_HAS_BEEN_SET__XCON_d_SPEED_d,
	/* Set Ip LIve position */
	SET_LIVE_POSITION_REQUEST__XCON_d_ORIGIN_d_OFFSET_IN_MS_d,
	/* Ip LIve position has been set */
	LIVE_POSITION_HAS_BEEN_SET__XCON_d_OFFSET_IN_MS_d,

	/* Review Buffer Milestones */
	/* Start RB request */
	START_RB_REQUEST__PROG_ID_d_REC_XCON_d_SRC_s_DEST_s,
	/* RB started */
	STARTED_RB__PROG_ID_d_REC_XCON_d,
	/* Stop RB request */
	STOP_RB_REQUEST__PROG_ID_d_REC_XCON_d_PLAY_XCON_d,
	/* RB stopped */
	STOPPED_RB__PROG_ID_d_REC_XCON_d_PLAY_XCON_d,
	/* RB Cut */
	RB_CUT__REC_FILENAME_s_OFFSET_TYPE_d_DURATION_d,
	/* RB Cut-and-save */
	RB_CUT_AND_SAVE__REC_FILENAME_s_SAVE_FILENAME_s_OFFSET_TYPE_d_DURATION_d,
	/* RB Split */
	RB_SPLIT__PROG_ID_d_REC_XCON_d,
	/* RB Play request */
	RB_PLAY__PROG_ID_d_PLAY_XCON_d_DEST_s_SPEED_d_ORIGIN_d_OFFSET_IN_MS_d,

	/* PVR Notifications */

	/* Beginning of Play Reached */
	NOTIFY_PLAY_BEGINNING_REACHED__PROG_ID_d_XCON_d,
	/* End of Play Reached */
	NOTIFY_PLAY_END_REACHED__PROG_ID_d_XCON_d,
	/* Interruption Reached during Play */
	NOTIFY_PLAY_INTERRUPTION_REACHED__PROG_ID_d_XCON_d_DURATION_x,
	/* New Event Reached during Play */
	NOTIFY_PLAY_NEW_EVENT_REACHED__PROG_ID_d_XCON_d_OFFSET_IN_MS_d,

	/* Beginning of VOD Play Reached */
	NOTIFY_VOD_PLAY_BEGINNING_REACHED__PROG_ID_d_XCON_d,
	/* End of VOD Play Reached */
	NOTIFY_VOD_PLAY_END_REACHED__PROG_ID_d_XCON_d,

	/* RB Split */
	NOTIFY_RB_SPLIT__PROG_ID_d_XCON_d


} XTV_PVR_MILESTONES;
#endif

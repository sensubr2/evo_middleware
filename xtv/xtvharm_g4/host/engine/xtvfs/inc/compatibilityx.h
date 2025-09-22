/*****************************************************************************
******************************************************************************
**                                                                          **
**   (c) 2000 OpenTV Inc.   All Rights Reserved.                            **
**                                                                          **
******************************************************************************
*****************************************************************************/
/*****************************************************************************
******************************************************************************
*
* FFR (By hand. Again!)  06-01-2000
*
*
* This file must only be used in conjunction with the MT-SS project.
*
* This file serves a compatibility interface between previous opentvx.h
* releases (created by hand) and the current opentvx.h (created by the
* compiler). To allow manufacturers to use definitions specified in the
* early opentvx.h and hence not having to change all their code OpenTV
* has created this file which converts old definitions to the new ones. Note
* that this file is created by hand and after a specific date all
* manufactueres have to comply with the new definitions in their drivers.
* After that date OpenTV will not continue to maintain or issue a
* compatibilityx.h file.
*
******************************************************************************
*****************************************************************************/

#ifndef __COMPATIBILITYX_H__
#define __COMPATIBILITYX_H__
/* @@@ These have not yet been defined, so are set as ints to keep everyone quiet!! */
typedef int offset_origin_t;
typedef int playback_mode_t;
#if 1

typedef enum
{
   SEEK_ABSOLUTE,
   SEEK_RELATIVE
}  seek_t;

#endif
#define u_int64_t  u_int64
#define int64_t    int64

#define pipe_tag_t  o_pipe_tag_t
#define pipe_ref_t  o_pipe_ref_t

#define PIPE_NAME_MAX  O_PIPE_NAME_MAX
#define SRC_NAME_MAX   O_SRC_NAME_MAX
#define DEST_NAME_MAX  O_DEST_NAME_MAX

#define PL_OK O_PL_OK
#define PL_ERROR O_PL_ERROR

#define PL_ETYPE_TUNER      O_PL_ETYPE_TUNER
#define PL_ETYPE_DEMUX      O_PL_ETYPE_DEMUX
#define PL_ETYPE_DISK_PLAY  O_PL_ETYPE_DISK_PLAY
#define PL_ETYPE_CA         O_PL_ETYPE_CA
#define PL_ETYPE_A_DECOD    O_PL_ETYPE_A_DECOD
#define PL_ETYPE_V_DECOD    O_PL_ETYPE_V_DECOD
#define PL_ETYPE_DISK_REC   O_PL_ETYPE_DISK_REC
#define PL_ETYPE_VBI        O_PL_ETYPE_VBI
#define PL_ETYPE_EOL        O_PL_ETYPE_EOL
#define pl_elm_type_t       o_pl_elm_type_t

#define PL_ELEM_STATUS_BAD_TYPE     O_PL_ESTATUS_BAD_TYPE
#define PL_ELEM_STATUS_BAD_ID       O_PL_ESTATUS_BAD_ID
#define PL_ELEM_STATUS_BUSY         O_PL_ESTATUS_BUSY
#define PL_ELEM_STATUS_OK           O_PL_ESTATUS_OK
#define PL_ELEM_STATUS_SHARED_DATA  O_PL_ESTATUS_SHARED_DATA
  
#define PIPE_STATUS_DEFINED   O_PIPE_STATUS_DEFINED
#define PIPE_STATUS_REALIZED  O_PIPE_STATUS_REALIZED
#define PIPE_STATUS_SELECTED  O_PIPE_STATUS_SELECTED
#define PIPE_STATUS_MASTER    O_PIPE_STATUS_MASTER
#define pipe_status_t         o_pipe_status_t

#define elm_description_t  o_elm_description_t

#define pipe_description_t  o_pipe_description_t

#define SEEK_ABSOLUTE  OTV_SEEK_SET
#define SEEK_RELATIVE  OTV_SEEK_CUR

#define REC_TRACK_CHANGE_OK			 O_REC_TRACK_CHANGE_OK
#define REC_TRACK_CHANGE_STOP_START	 O_REC_TRACK_CHANGE_STOP_START
#define REC_CIRCULAR_MODE_OK		    O_REC_CIRCULAR_MODE_OK
#define REC_APPEND_MODE_OK			    O_REC_APPEND_MODE_OK

#define REC_CIRCULAR  O_REC_CIRCULAR
#define REC_TRUNCATE  O_REC_TRUNCATE
#define REC_APPEND    O_REC_APPEND
#define rec_mode_t    o_rec_mode_t

#define RCD_COND_FAILED         O_RCD_COND_FAILED
#define RCD_COND_READY          O_RCD_COND_READY
#define RCD_COND_SPACE_WARNING  O_RCD_COND_SPACE_WARNING
#define RCD_COND_WRAP           O_RCD_COND_WRAP
#define RCD_COND_STARTED        O_RCD_COND_STARTED
#define RCD_COND_STOPPED        O_RCD_COND_STOPPED
#define RCD_COND_CLOSED         O_RCD_COND_CLOSED
#define rec_drv_cond_t          o_rec_drv_cond_t

#define RCD_REASON_AS_REQUESTED     O_RCD_REASON_AS_REQUESTED
#define RCD_REASON_OUT_OF_SPACE     O_RCD_REASON_OUT_OF_SPACE
#define RCD_REASON_END_OF_FILE      O_RCD_REASON_END_OF_FILE
#define RCD_REASON_COULD_NOT_START  O_RCD_REASON_COULD_NOT_START
#define RCD_REASON_COULD_NOT_OPEN   O_RCD_REASON_COULD_NOT_OPEN
#define RCD_REASON_NOT_SUPPORTED    O_RCD_REASON_NOT_SUPPORTED
#define RCD_REASON_CRITICAL_FAILURE O_RCD_REASON_CRITICAL_FAILURE
#define rec_drv_reason_t            o_rec_drv_reason_t

#define PB_VIRT_PMT           O_PBD_COND_VIRT_PMT
#define PB_EOF                O_PBD_COND_EOF
#define playback_condition_t  o_playback_cond_t
#define playback_reason_t	o_playback_reason_t

#define tuner_nfy_fct          o_tuner_nfy_fct
#define ca_nfy_fct             o_ca_nfy_fct
#define demux_pes_nfy_fct      o_demux_pes_nfy_fct
#define demux_header_nfy_fct   o_demux_header_nfy_fct
#define demux_section_nfy_fct  o_demux_section_nfy_fct
#define record_notify          o_record_nfy_fct
#define playback_nfy_fct       o_playback_nfy_fct

#define tuner_fct_t     o_tuner_ftable_t
#define ca_fct_t        o_ca_ftable_t
#define demux_fct_t     o_demux_ftable_t
#define record_fct_t    o_record_ftable_t
#define playback_fct_t  o_playback_ftable_t

/* added */
#define PBD_COND_VIRT_PMT						O_PBD_COND_VIRT_PMT
#define PBD_COND_EOF							O_PBD_COND_EOF
#define PBD_COND_CLOSED							O_PBD_COND_CLOSED  
#define PBD_COND_SET_SPEED						O_PBD_COND_SET_SPEED	
#define PBD_COND_SET_POSITION					O_PBD_COND_SET_POSITION
#define PBD_REASON_AS_REQUESTED					O_PBD_REASON_AS_REQUESTED
#define PBD_REASON_COULD_NOT_OPEN				O_PBD_REASON_COULD_NOT_OPEN
#define PBD_REASON_FILE_REMOVED					O_PBD_REASON_FILE_REMOVED
#define PBD_REASON_CRITICAL_FAILURE				O_PBD_REASON_CRITICAL_FAILURE


#endif


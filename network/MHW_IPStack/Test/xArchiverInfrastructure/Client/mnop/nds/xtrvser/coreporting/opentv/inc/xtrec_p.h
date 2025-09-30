/*****************************************************************************
*  Copyright (c) 2000  : NDS - News Digital Systems
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in News Digital Systems Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  XTV PSC
*  Task/Module Name    :
*  File Name           :  xtrec_p.h
*  Author              :  Reuven Wachtfogel
*  Originated          :  01/06/00  09:52:51
*
*  Description         : tuner/recorder porting glue
*					   :
*                      :
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision: 23 $$Author: Bbabai $$Date: 5/11/04 10:17a $
*
******************************************************************************/
/*record reasoning improved*/
/****************************************************************
*							VSS									*
*****************************************************************
*$Archive: /Tree/ENVIRONMENTS/Sky+/NEC_OpenTV_PACE_Phase3.1/XTVSer/PSCSer/CorePorting_SkyPlus/Inc/xtrec_p.h $Author:
*$Date: 5/11/04 10:17a $
*$Modtime: 5/11/04 10:16a $
*$Revision: 23 $
*$Workfile: xtrec_p.h $
*$History: xtrec_p.h $
 *
 * *****************  Version 23  *****************
 * User: Bbabai       Date: 5/11/04    Time: 10:17a
 * Updated in $/Tree/ENVIRONMENTS/Sky+/NEC_OpenTV_PACE_Phase3.1/XTVSer/PSCSer/CorePorting_SkyPlus/Inc
 *
 * *****************  Version 22  *****************
 * User: Bbabai       Date: 4/25/04    Time: 10:45a
 * Updated in $/Tree/ENVIRONMENTS/Sky+/NEC_OpenTV_PACE_Phase3.1/XTVSer/PSCSer/CorePorting_SkyPlus/Inc
 *
 * *****************  Version 21  *****************
 * User: Bbabai       Date: 1/07/04    Time: 5:11p
 * Updated in $/Tree/ENVIRONMENTS/Sky+/NEC_OpenTV_PACE_Phase3.1/XTVSer/PSCSer/CorePorting_SkyPlus/Inc
 *
 * *****************  Version 20  *****************
 * User: Bbabai       Date: 12/28/03   Time: 3:49p
 * Updated in $/Tree/ENVIRONMENTS/Sky+/NEC_OpenTV_PACE_Phase3.1/XTVSer/PSCSer/CorePorting_SkyPlus/Inc
 *
 * *****************  Version 19  *****************
 * User: Bbabai       Date: 12/28/03   Time: 12:23p
 * Updated in $/Tree/ENVIRONMENTS/Sky+/NEC_OpenTV_PACE_Phase3.1/XTVSer/PSCSer/CorePorting_SkyPlus/Inc
 * Core Porting for Phase 3.1
 *
 * *****************  Version 18  *****************
 * User: Sarmon       Date: 9/15/03    Time: 5:02p
 * Updated in $/Tree/ENVIRONMENTS/Sky+/NEC_OpenTV_PACE_Phase4/XTVSer/PSCSer/CorePorting_SkyPlus/Inc
 *
 * *****************  Version 15  *****************
 * User: Dkharito     Date: 7/23/03    Time: 1:07p
 * Updated in $/Tree/ENVIRONMENTS/Sky+/NEC_OpenTV_PACE_Phase3/XTVSer/PSCSer/CorePorting_SkyPlus/Inc
 *
 * *****************  Version 19  *****************
 * User: Rnimrod      Date: 6/29/03    Time: 3:18p
 * Updated in $/Tree/ENVIRONMENTS/Sky+/NEC_OpenTV_PACE_2SR/XTVSer/PSCSer/CorePorting_SkyPlus/Inc
 * handle loosing XSI PIP
 *
 * *****************  Version 17  *****************
 * User: Rnimrod      Date: 6/15/03    Time: 11:42a
 * Updated in $/Tree/ENVIRONMENTS/Sky+/NEC_OpenTV_PACE_2SR/XTVSer/PSCSer/CorePorting_SkyPlus/Inc
 * isStopRequested
 *
 * *****************  Version 16  *****************
 * User: Rnimrod      Date: 6/09/03    Time: 4:15p
 * Updated in $/Tree/ENVIRONMENTS/Sky+/NEC_OpenTV_PACE_2SR/XTVSer/PSCSer/CorePorting_SkyPlus/Inc
 * NVOD_TIME_SHIFTED_SVC
 *
 * *****************  Version 15  *****************
 * User: Rnimrod      Date: 5/22/03    Time: 8:50p
 * Updated in $/Tree/ENVIRONMENTS/Sky+/NEC_OpenTV_PACE_2SR/XTVSer/PSCSer/CorePorting_SkyPlus/Inc
 * IsIdle
 *
 * *****************  Version 14  *****************
 * User: Rnimrod      Date: 3/27/03    Time: 9:56p
 * Updated in $/Tree/ENVIRONMENTS/Sky+/NEC_OpenTV_PACE_2SR/XTVSer/PSCSer/CorePorting_SkyPlus/Inc
 *
 * *****************  Version 13  *****************
 * User: Sarmon       Date: 3/10/03    Time: 1:30p
 * Updated in $/Tree/ENVIRONMENTS/Sky+/NEC_OpenTV_PACE_2SR/XTVSer/PSCSer/CorePorting_SkyPlus/Inc
 *
 * *****************  Version 12  *****************
 * User: Rnimrod      Date: 3/02/03    Time: 4:18p
 * Updated in $/Tree/ENVIRONMENTS/Sky+/NEC_OpenTV_PACE_2SR/XTVSer/PSCSer/CorePorting_SkyPlus/Inc
 *
 * *****************  Version 11  *****************
 * User: Admin        Date: 1/22/03    Time: 8:37p
 * Updated in $/Tree/ENVIRONMENTS/Sky+/NEC_OpenTV_PACE_2SR/XTVSer/PSCSer/CorePorting_SkyPlus/Inc
 * Merge 2SR & SRB
 *
 * *****************  Version 6  *****************
 * User: Snovogro     Date: 11/08/02   Time: 8:58p
 * Updated in $/Tree/ENVIRONMENTS/Sky+/NEC_OpenTV_PACE/XTVSer/PSCSer/CorePorting_SkyPlus/Inc
 * Ignore RUN_START_FAILURE in WAIT_RUN_STOP state.
 *
 * *****************  Version 5  *****************
 * User: Rnimrod      Date: 7/16/02    Time: 6:24p
 * Updated in $/Tree/ENVIRONMENTS/Sky+/NEC_OpenTV_PACE/XTVSer/PSCSer/CorePorting_SkyPlus/Inc
 * Handle TREC_MAX_EIT_ERRORS = 3
 *
 * *****************  Version 4  *****************
 * User: Rnimrod      Date: 6/03/02    Time: 1:44p
 * Updated in $/Tree/ENVIRONMENTS/Sky+/NEC_OpenTV_PACE/XTVSer/PSCSer/CorePorting_SkyPlus/Inc
 *
 * *****************  Version 3  *****************
 * User: Ninbari      Date: 11/29/01   Time: 7:56p
 * Updated in $/NEW/Modules/PSC/CP_SkyPlus/Inc
 * Fixed MSky1383
 *
 * *****************  Version 2  *****************
 * User: Ninbari      Date: 11/28/01   Time: 9:40a
 * Updated in $/NEW/Modules/PSC/CP_SkyPlus/Inc
 * Fixed MSky1368
 *
 * *****************  Version 1  *****************
 * User: Ninbari      Date: 11/20/01   Time: 2:50p
 * Created in $/NEW/Modules/PSC/CP_SkyPlus/Inc
 *
 * *****************  Version 28  *****************
 * User: Snovogro     Date: 17-10-01   Time: 4:40p
 * Updated in $/XTV/XTV_0_5/Environment/NEC/NEC_NDS_Lib/XTVSer/TunerRec/INC
 * Increased nax number of xsi handles to 13.
 *
 * *****************  Version 27  *****************
 * User: Snovogro     Date: 11-10-01   Time: 8:50p
 * Updated in $/XTV/XTV_0_5/Environment/NEC/NEC_NDS_Lib/XTVSer/TunerRec/INC
 * Do retry on TUNE_STOP_SUCCESS only when needed.
 *
 * *****************  Version 26  *****************
 * User: Snovogro     Date: 16-09-01   Time: 7:40p
 * Updated in $/XTV/XTV_0_5/Environment/NEC/NEC_NDS_Lib/XTVSer/TunerRec/INC
 * Add actual end time to trec struct
 *
 * *****************  Version 25  *****************
 * User: Snovogro     Date: 9-08-01    Time: 8:42p
 * Updated in $/XTV/XTV_0_5/Environment/NEC/NEC_NDS_Lib/XTVSer/TunerRec/INC
 * Don't do retry if check EIT fails.
 *
 * *****************  Version 24  *****************
 * User: Snovogro     Date: 7-08-01    Time: 3:39p
 * Updated in $/XTV/XTV_0_5/Environment/NEC/NEC_NDS_Lib/XTVSer/TunerRec/INC
 * Added actual_time,actual_duration
 *
 * *****************  Version 23  *****************
 * User: Snovogro     Date: 6-08-01    Time: 4:05p
 * Updated in $/XTV/XTV_0_5/Environment/NEC/NEC_NDS_Lib/XTVSer/TunerRec/INC
 * Add state and inputs for EIT/SKEVT issue.
 * Add next program info to struct TREC
 *
 * *****************  Version 24  *****************
 * User: Snovogro     Date: 30-07-01   Time: 6:49p
 * Updated in $/XTV/XTV_0_5/Experiment/XTVSer/TunerRec/INC
 * Add Next Program to object.
 * Add struct for catalog_info of program.
 * Removed Nominal time states.
 * Added inputs and state transitions for handling EIT/SKEVT issue
 *
 * *****************  Version 22  *****************
 * User: Snovogro     Date: 18-06-01   Time: 10:13p
 * Updated in $/XTV/XTV_0_5/Environment/NEC/NEC_NDS_Lib/XTVSer/TunerRec/INC
 * In tune only mode, stay in run_start and not run_stop state, to enable
 * retries in case of tuner disconnect.
 *
 * *****************  Version 21  *****************
 * User: Snovogro     Date: 17-06-01   Time: 2:31p
 * Updated in $/XTV/XTV_0_5/Environment/NEC/NEC_NDS_Lib/XTVSer/TunerRec/INC
 * Added prototype for TREC_PostMessage
 *
 * *****************  Version 18  *****************
 * User: Snovogro     Date: 20-05-01   Time: 1:58p
 * Updated in $/XTV/XTV_0_5/Environment/NEC/NEC_NDS_Lib/XTVSer/TunerRec/INC
 * Added subtitle stream mask
 *
 * *****************  Version 17  *****************
 * User: Snovogro     Date: 30-04-01   Time: 7:34p
 * Updated in $/XTV/XTV_0_5/Environment/NEC/NEC_NDS_Lib/XTVSer/TunerRec/INC
 * ignore run_statrt_failure in waitTune. In case of tune_only go directly
 * to waitRunStop
 *
 * *****************  Version 16  *****************
 * User: Snovogro     Date: 30-04-01   Time: 3:16p
 * Updated in $/XTV/XTV_0_5/Environment/NEC/NEC_NDS_Lib/XTVSer/TunerRec/INC
 * Added reasons
 *
 * *****************  Version 14  *****************
 * User: Snovogro     Date: 23-04-01   Time: 6:28p
 * Updated in $/XTV/XTV_0_5/Environment/NEC/NEC_NDS_Lib/XTVSer/TunerRec/INC
 * changed handling of tune_failure in wait_run_stop to be default.Ignore
 * run_stop in start state.
 *
 * *****************  Version 13  *****************
 * User: Snovogro     Date: 19-04-01   Time: 6:45p
 * Updated in $/XTV/XTV_0_5/Environment/NEC/NEC_NDS_Lib/XTVSer/TunerRec/INC
 * changed some states to do retry on errors.
 * chnaged abort to wait until stop message received, before notifying psc
 * about stop.
 *
 * *****************  Version 12  *****************
 * User: Snovogro     Date: 18-04-01   Time: 2:38p
 * Updated in $/XTV/XTV_0_5/Environment/NEC/NEC_NDS_Lib/XTVSer/TunerRec/INC
 * Added eit start time, duration & flags.
 *
 * *****************  Version 11  *****************
 * User: Snovogro     Date: 1-04-01    Time: 5:03p
 * Updated in $/XTV/XTV_0_5/Environment/NEC/NEC_NDS_Lib/XTVSer/TunerRec/INC
 * Added new state - wait_realize, right after start.
 *
 * *****************  Version 10  *****************
 * User: Snovogro     Date: 26-03-01   Time: 7:22p
 * Updated in $/XTV/XTV_0_5/Environment/NEC/NEC_NDS_Lib/XTVSer/TunerRec/INC
 * Added constants for duration_end test.
 *
 * *****************  Version 9  *****************
 * User: Snovogro     Date: 26-03-01   Time: 3:12p
 * Updated in $/XTV/XTV_0_5/Environment/NEC/NEC_NDS_Lib/XTVSer/TunerRec/INC
 * Added message for duration end
 *
 * *****************  Version 8  *****************
 * User: Mkraus       Date: 3/19/01    Time: 3:45p
 * Updated in $/XTV/XTV_0_5/Environment/PC/PC_PSC_OpenTV/TunerRecorder/INC
 * added headers to public h files
***********************************************************/
#ifndef _INC_TREC_P
#define _INC_TREC_P

#include "CorePortingCommon.h"

typedef enum _trec_states {
	TREC_ST_START,
    TREC_ST_WAIT_UNREALIZE,
    TREC_ST_WAIT_REALIZE,
	TREC_ST_WAIT_SVL,
	TREC_ST_WAIT_SVL_INDEX,
    TREC_ST_WAIT_TUNE,
	TREC_ST_WAIT_SERVICE,
	TREC_ST_CONFIGURED,
	TREC_ST_WAIT_EIT_PRESENT,
	TREC_ST_CHECK_EIT_PRESENT,
	TREC_ST_WAIT_RUN_START,
	TREC_ST_WAIT_RUN_STOP,
    TREC_ST_WAIT_RETRY_READY
} TREC_STATES;

typedef enum _trec_inputs {
	TREC_INP_NULL,			// not a real input, will be ignored
	TREC_INP_RUN,
	TREC_INP_ABORT,
    TREC_INP_CURRENT_CHANGED,
    TREC_INP_NEXT_CHANGED,
    TREC_INP_GUARD_TIME_CHANGED,
    TREC_INP_UNREALIZE_FAILURE,
    TREC_INP_UNREALIZE_SUCCESS,
	TREC_INP_UNREALIZE_ALL_SUCCESS,
    TREC_INP_REALIZE_FAILURE,
    TREC_INP_REALIZE_SUCCESS,
	TREC_INP_REALIZE_ALL_SUCCESS,
    TREC_INP_SVL_FAILURE,
	TREC_INP_SVL_SUCCESS,
	TREC_INP_SVL_INDEX_FAILURE,
	TREC_INP_SVL_INDEX_SUCCESS,
	TREC_INP_TUNE_FAILURE,
	TREC_INP_TUNE_SUCCESS,
	TREC_INP_SERVICE_FAILURE,
	TREC_INP_SERVICE_SUCCESS,
	TREC_INP_TRIGGER_REQUEST,
    TREC_INP_EIT_PRESENT_FAILURE,
	TREC_INP_EIT_PRESENT_SUCCESS,
	TREC_INP_CHECK_EIT_PRESENT_FAILURE,
	TREC_INP_CHECK_EIT_PRESENT_SUCCESS_START,
	TREC_INP_CHECK_EIT_PRESENT_SUCCESS_STOP,
	TREC_INP_CHECK_EIT_PRESENT_SUCCESS_UNUSED,
	TREC_INP_CATALOG_TIME_SUCCESS_START,
	TREC_INP_CATALOG_TIME_SUCCESS_STOP,
    TREC_INP_CATALOG_DURATION_END_SUCCESS,
	TREC_INP_RUN_START_FAILURE,
	TREC_INP_RUN_START_SUCCESS,
    TREC_INP_RUN_FAILURE,
    TREC_INP_TUNE_ONLY_SUCCESS,
	TREC_INP_TUNE_STOP_SUCCESS,
	TREC_INP_RUN_STOP_SUCCESS,
	TREC_INP_RETRY_READY_SUCCESS
} TREC_INPUT;

typedef struct _TREC_ALARM_INFO {
	TREC_INPUT alarmID;
} TREC_ALARM_INFO;


/*----------------------------------------------------------*/
/*in real systems this should be defined else where-could be in app*/
#define C_C_STREAM_RUNNING          40
#define C_S_STREAM_RUNNING          41
#define C_C_STREAM_WAITING          42
#define C_S_STREAM_WAITING          43


/*----------------------------------------------------------*/
/*mika:the next lines try to immitate  message-but I have no idea if this is true*/
#define XSTREAM_INFO_TRACK_TYPE			message_track_type
#define XSTREAM_INFO_TRACK_DEFAULT		message_track_default
#define	XSTREAM_INFO_TRACK_PROGRAM		message_track_program
#define XSTREAM_INFO_TRACK_TAG			message_track_tag

#define XLANGTAG						message_track_tag

#define X_SI_TYPE(_msg)	      (o_si_object_get_type ((o_handle)(_msg->X_SI_HANDLE)))

#define TAG2STR(tag,target,index) (target)[(index)]=(unsigned char)((tag)>>24); \
                            (target)[(index)+1]=(unsigned char)((tag)>>16); \
                            (target)[(index)+2]=(unsigned char)((tag)>>8);  \
                            (target)[(index)+3]=(unsigned char)((tag)>>0);

#define TAG2LANG(tag,target)(target)[0]=(char)((tag)>>24); \
                            (target)[1]=(char)((tag)>>16); \
                            (target)[2]=(char)((tag)>>8);


//#define XINFO_PROGRAM_HANDLE	message_program_handle
//#define XINFO_PROGRAM_CODE	message_service_info
//#define XINFO_CONTROL_COND	message_control_cond

#define XINFO_AV_COMMAND		INFO_AV_COMMAND
#define XINFO_AV_STREAM			INFO_AV_STREAM

#define TREC_EIT_SIZE      2
#define TREC_EIT_PRESENT   0
#define TREC_EIT_FOLLOWING 1

#define TREC_MAX_SVL_NAME 10
#define TREC_MAX_HANDLES  13        /* maximum # of SI handles for this client */
#define TREC_MAX_TAGS	  10
#define TREC_MAX_RECORDING_TIME	 1000*60*60*10L // 10 hours of milliseconds
#define TREC_MAX_EIT_ERRORS 60000		/* !!! use nominal times after EIT has failed this many times */

#define TREC_MAX_RETRIES_FOR_EIT  (10)

/*----------------------------------------------------------*/
/* DANGER!!! These numbers for tags and types may clash with
/* other modules due to lack of a standard namespace mechanism
/*----------------------------------------------------------*/

#define TREC_TAGS_BEGIN0				3501
#define TREC_TAGS_BEGIN1				(TREC_TAGS_BEGIN0 + TREC_MAX_TAGS)
#define TREC_TAGS_BEGIN2				(TREC_TAGS_BEGIN1 + TREC_MAX_TAGS)
#define TREC_TAGS_BEGIN3                (TREC_TAGS_BEGIN2 + TREC_MAX_TAGS)
#define TREC_TAGS_BEGIN4                (TREC_TAGS_BEGIN3 + TREC_MAX_TAGS)
#define TREC_TAGS_BEGIN5                (TREC_TAGS_BEGIN4 + TREC_MAX_TAGS)

#define TREC_SERVICE_TAG				((void *)(this->first_tag +1))
#define TREC_PRESENT_TAG				((void *)(this->first_tag +2))
#define TREC_SVL_TAG					((o_svl_tag)(this->first_tag +3))
#define TREC_USER_MESSAGE_TAG			((long)(this->first_tag +4))
#define TREC_REF_SERVICE_TAG	   		((void *)(this->first_tag +5))
#define TREC_FIRST_REF_EVENT_TAG   		((void *)(this->first_tag +6))
#define TREC_REF_EVENT_TAG   			((void *)(this->first_tag +7))
#define TREC_USER_CLASS_TYPE			3500
#define TREC_PIPE_MSG_TYPE              TREC_USER_CLASS_TYPE+50
// this line copied from opentv.h

#define ASTRA_SVL_ID			2
#define TREC_SKY_SVL_ID			ASTRA_SVL_ID

#define TREC_SKY_SVL_NAME       "SVL_ID:2"

#define TREC_LANG_LENGTH 3
#define TREC_FAV_LANG    "eng" /*eng-english, fra-france etc..*/

#define TREC_MAX_STREAMS 32
#define TREC_STREAM_TYPES_BITMASK ((1<<VIDEO_T)|(1<<AUDIO_T)|(1<<TELETEXT_T)|(1<<SUBTITLE_T))

#define TREC_MANAGER_NAME ((XCHAR*)"xtv_tuner")

#define TREC_MAX_NOTIFY			2
#define TREC_MAX_CONNECTIONS	2
#define TREC_MAX_FNAME			80

#define TREC_SVL_FIRST_ID		777
#define TREC_CONNECTION_TR1		11
#define TREC_CONNECTION_TR2		12

#define TREC_DURATION_END_DEFAULT (5*3600*1000)
#define TREC_DURATION_END_ADD     1.20

#define TREC_EIT_MAX_TRANS_TIME (1*30*1000)



typedef struct {
	size_t		size;	/*num of entries in new svl*/
	XUSHORT		id;		/*id of svl created*/
	o_svl_tag	tag;	/*tag of svl created*/
	XCHAR		name [TREC_MAX_SVL_NAME];	/*name of svl created*/
	XBOOL		first;
} MySvl;

typedef struct {
	XUSHORT		onid;	/*original network id*/
	XUSHORT		tsid;	/*transport stream id*/
	XUSHORT		sid;	/*service id*/
	int			index;	/*index in service list- has to be int*/
	XUSHORT		key;	/*channel key*/
	XUSHORT		svl_id;	/*search for channel key in this service list*/
} MyService;

typedef struct {
  /*maybe needs svl id here?*/
	XUSHORT		evid;		/*event id*/
} MyProg;

typedef struct {
	o_stream_t	type;	/*type:video , audio etc*/
	XUCHAR		def;    /*is default*/
	XUSHORT		prog;	/*needed?*/
	av_stream	pid;	/*needed?*/
	XULONG		tag;	/*tag of stream*/
	XCHAR		lang [TREC_LANG_LENGTH]; /*language*/
    XBOOL       isFav;  /*in favourite language or not*/
    XBOOL       isSet;  /* is this stream set or not */
} MyStream;

typedef struct {
    XHANDLE            catalog_prog_id;
    XTIME              start_time;
    XDURATION          duration;
    XPRIORITY priority;
} MyCatalogInfo;


typedef struct {

	// items initialized once

	Xconnection		con;
	o_handle		client_handle;		/* client handle registered */
	XCHAR			tune_pipe_name[O_PIPE_NAME_MAX]; /* pipe name for this pipe */
	XCHAR			realize_pipe_name[O_PIPE_NAME_MAX]; /* pipe name for pipe to use for realizing */
	XCHAR			realize_pipe_name_other[O_PIPE_NAME_MAX]; /* another pipe name that needs to be realized */
	XCHAR			unrealize_pipe_name[O_PIPE_NAME_MAX]; /* pipe name that needs to be unrealized */
	XCHAR			unrealize_pipe_name_other[O_PIPE_NAME_MAX]; /* another pipe name that needs to be unrealized */
	o_pipe_tag_t	pipe_tag;			/* pipe tag for this pipe */
	o_pipe_tag_t	realize_pipe_tag;	/* pipe tag for this pipe */
	XULONG			first_tag;			/* value to use as base for tags */
	XHANDLE			fsm;				/*handle of finite state machine*/

	// items initialized by START parameters

    MyCatalogInfo   current_program;
    XCHAR           file_name[TREC_MAX_FNAME]; /* filename for this recording */

	TREC_NotifyFunc *notifyFunc[TREC_MAX_NOTIFY];
	TREC_FLAGS		flags;				/*see TREC_FLAGS */
	MySvl			svl;
	MyService		serv;
	MyProg			prog;

    // items set externally
//    MyCatalogInfo   next_program;

	// items set by the state machine

	o_handle		svl_handle;			/* SVL handle */
	o_handle		service_handle;		/* Service handle */
	o_handle		present_handle;		/* present event handle */
	o_handle		ref_service_handle;		/* reference Service handle */
	o_handle		first_ref_event_handle;		/* first reference event handle */
	program_h		pr_handle;			/* program handle */

    ALARM_REL       retry;              /* timer for retries */
	ALARM_ABS		trigger;			/* timer for program start/end time notifications */
    ALARM_REL       duration_end;       /* timer to discover EIT failures on end of program */
    ALARM_REL       run_timeout;        /* timer to discover tuning or record timeout */
    ALARM_REL       eit_trans_timeout;  /* Make sure EIT handle doesn't stay in transition forever */

    XULONG          eit_errors;         /* number of EIT-Present acquisition errors */
	XUCHAR			num_streams;		/* number of streams we're waiting for */
	XBOOL			isTuneRequested;	/* there is an outstanding tune request */
	/*XBOOL			isStopRequested;*/	/* there is an outstanding stop request */	/*RemOut - StopRec TimeOut*/
	XBOOL			isRunning;			/* already recording (need to stop) or need to start */
    XBOOL           isTuned;            /* already tuned (need to stop) or need to start */
	XBOOL			isAborting;			/* holds pending abort so as not to interrupt realize/unrealize phase */
    XBOOL			Reached_Configuration;
	XBOOL			IsFreeConnAbort;
	XBOOL			IsIdle;
    XBOOL           IsStopping;
    XCONNECTION     WaitFreeCon;
	XULONG          stop_reason;        /* latest reason recording has stopped */
	XULONG			core_reason;		/*the core reason why record stopped*/
    XDURATION       actual_duration;    /* accumulated actual recording time from start of recording */
    XTIME           actual_start_time;  /* most recent time of receiving record started notification from OTV */
    XTIME           actual_end_time;   /* most recent time of receiving record closed notification from OTV */

    TREC_EIT_FLAGS  eit_flags;
	XWL_EIT_INFO	eit_info;
    //SARA: Need to find a better solution.
    MW_CACHED_PRIVATE_DATA  extended_cached;
    MW_CACHED_PRIVATE_DATA  linked_cached;
    MW_EXTENDED_PRIVATE_DATA extended_ext;
    MW_EXTENDED_PRIVATE_DATA linked_ext;

	TIME_SHIFTED_DESC ts_event_info;

	XUCHAR			f_triggered_by;
    XTIME           eit_start_time;
    XDURATION       eit_duration;

	MyStream		vpid;				/* video */
	MyStream		apid;				/* audio */
	MyStream		tpid;				/* teletext */
	MyStream		spid;				/* subtitles */

	o_track_info_t	streams [TREC_MAX_STREAMS]; /*streams in program*/
	XLONG			streamsnum;                 /*amount of streams in program*/
	XBOOL			isFirstRecRB;				/*NEW_TRUNC - Open recording file in Truncate mode*/

	XLONG			num_tune_requests;
	XLONG			num_stream_requests;
	XLONG			num_stop_requests;

#ifdef ABORT_MODE
	ALARM_ABS		abort_timer;
#endif

	int				num_messages;  /* number of outstanding messages */
	XBOOL			is_event_info_updated;
	int				num_retries_for_eit; /* number of retries for eit off counter */
} TREC;

typedef struct {
	Xconnection		conn;
	MySvl			svl;
} MySvlConnection;


/*-----------friend functions: used by messages-----------*/
PKGFUNC XSTATUS TREC_New (TREC *this _out_, XCHAR *name _in_);
PKGFUNC XSTATUS TREC_Delete (TREC *this _in_out_);
PKGFUNC XSTATUS TREC_Input (TREC *this _in_, TREC_INPUT input);
PKGFUNC XSTATUS TREC_PostMessage (TREC *this _in_out_ ,TREC_INPUT input _in_);
PKGFUNC XSTATUS TREC_QueryStreams (TREC *this _in_out_);
PKGFUNC XSTATUS TREC_StreamChange (TREC * this _in_out_,optv_message *msg _in_ );
PKGFUNC XSTATUS TREC_RetryMessage (ALARM_REL *alarm);
PKGFUNC XSTATUS TREC_RunTimeoutMessage (ALARM_REL *alarm);
PKGFUNC XSTATUS TREC_EITTransEndMessage (ALARM_REL *alarm);
PKGFUNC XSTATUS TREC_TriggerMessage (ALARM_ABS *alarm);
PKGFUNC	TREC_INPUT TREC_EitError(TREC *this);
PKGFUNC	TREC_INPUT TREC_NewRecEvent(TREC *this);	//NEW_RB
PKGFUNC XSTATUS TREC_DurationEndMessage (ALARM_REL *alarm) ;
PKGFUNC XSTATUS TREC_SetNameServer (TREC *this _in_out_) ;
PUBFUNC XSTATUS TREC_NotifyAll(TREC_INPUT input );
PUBFUNC void TREC_WaitLiveUnrealized (_in_ TREC *this);
PKGFUNC XSTATUS TREC_RequestFirstRefEvent ( _in_out_ TREC *this) ;
PKGFUNC XSTATUS TREC_AcquireRefEventInfo ( _in_out_ TREC *this);
XBOOL TREC_isDisconnected(o_pipe_tag_t pipe_tag);

#define PKGTUNESTATE PKGFUNC


PKGTUNESTATE void TREC_WaitUnrealized(TREC *this _in_out_);
PKGTUNESTATE void TREC_WaitRealize(TREC *this _in_out_);
PKGTUNESTATE void TREC_WaitSVL(TREC *this _in_out_);
PKGTUNESTATE void TREC_WaitSvlIndex(TREC *this _in_out_);
PKGTUNESTATE void TREC_WaitTune(TREC *this _in_out_);
PKGTUNESTATE void TREC_WaitService(TREC *this _in_out_);
PKGTUNESTATE void TREC_WaitEITPresent(TREC *this _in_out_);
PKGTUNESTATE void TREC_CheckEITPresent(TREC *this _in_out_);
PKGTUNESTATE void TREC_WaitRunStart(TREC *this _in_out_);
PKGTUNESTATE void TREC_WaitRunStop(TREC *this _in_out_);
PKGTUNESTATE void TREC_WaitRetryReady(TREC *this _in_out_);
PKGTUNESTATE void TREC_Abort(TREC *this _in_out_);
PKGTUNESTATE void TREC_BackToIdle (	_in_out_ TREC *this );

XSTATUS	TREC_CheckXSIPresent(void);

#ifdef _DEF_HERE

#define E(w,x,y,z) {w,x,y,z,#w,#x}

static FSM_ENTRY TRECEntries[] = {

    E(  FSM_ALL_STATES,                 /* state */
        TREC_INP_RUN_STOP_SUCCESS,     /* input */
        TREC_ST_WAIT_RETRY_READY,       /* new state */
        (FSM_ACTION)TREC_WaitRetryReady),           /* action */

	E(	FSM_ALL_STATES,					/* state */
		TREC_INP_ABORT,					/* input */
        TREC_ST_WAIT_RUN_STOP,                  /* new state */
        (FSM_ACTION)TREC_Abort ),                   /* action */

    E(  FSM_ALL_STATES,                 /* state */
		TREC_INP_TUNE_FAILURE,			/* input */
		TREC_ST_WAIT_RETRY_READY, 		/* new state */
        (FSM_ACTION)TREC_WaitRetryReady),           /* action */

    E(  FSM_ALL_STATES,                 /* state */
        TREC_INP_RUN_FAILURE,                 /* input */
        TREC_ST_WAIT_RUN_STOP,                  /* new state */
        (FSM_ACTION)TREC_Abort ),                   /* action */

     E(  TREC_ST_START,                  /* state */
        TREC_INP_RUN_STOP_SUCCESS,     /* input */
		TREC_ST_START,					/* new state */
		(FSM_ACTION)TREC_BackToIdle ),	/* action */

   E(  TREC_ST_START,                  /* state */
		TREC_INP_ABORT,					/* input */
		TREC_ST_START,					/* new state */
		(FSM_ACTION)TREC_BackToIdle ),	/* action */

    E(  TREC_ST_WAIT_SVL,                  /* state */
		TREC_INP_ABORT,					/* input */
		TREC_ST_START,					/* new state */
		(FSM_ACTION)TREC_BackToIdle ),	/* action */

    E(  TREC_ST_START,                  /* state */
		TREC_INP_TUNE_FAILURE,			/* input */
		TREC_ST_START, 					/* new state */
		(FSM_ACTION)TREC_BackToIdle ),	/* action */

	E(	TREC_ST_WAIT_RETRY_READY,		/* state */
		TREC_INP_RETRY_READY_SUCCESS,	/* input */
		TREC_ST_WAIT_SVL, 				/* new state */
        (FSM_ACTION)TREC_WaitSVL ),                 /* action */

	E(	TREC_ST_START,					/* state */
		TREC_INP_RUN,					/* input */
        TREC_ST_WAIT_UNREALIZE,           /* new state */
        (FSM_ACTION)TREC_WaitUnrealized ), /* action */

	E(	TREC_ST_WAIT_UNREALIZE,	        /* state */
		TREC_INP_UNREALIZE_SUCCESS,		/* input */
        TREC_ST_WAIT_UNREALIZE,           /* new state */
        (FSM_ACTION)TREC_WaitUnrealized ), /* action */

	// ignore aborts during realize and unrealize phase
	// these will set isAborting flag to be dealt with later

	E(	TREC_ST_WAIT_UNREALIZE,	        /* state */
		TREC_INP_ABORT,					/* input */
        TREC_ST_WAIT_UNREALIZE,         /* new state */
        NULL ),							/* action */

	E(	TREC_ST_WAIT_REALIZE,	        /* state */
		TREC_INP_ABORT,					/* input */
        TREC_ST_WAIT_REALIZE,			/* new state */
        NULL ),							/* action */

	E(	TREC_ST_WAIT_UNREALIZE,	        /* state */
		TREC_INP_UNREALIZE_ALL_SUCCESS,	/* input */
        TREC_ST_WAIT_REALIZE,               /* new state */
        (FSM_ACTION)TREC_WaitRealize ),                 /* action */

    E(  TREC_ST_WAIT_REALIZE,                  /* state */
        TREC_INP_REALIZE_ALL_SUCCESS,                   /* input */
		TREC_ST_WAIT_SVL, 				/* new state */
        (FSM_ACTION)TREC_WaitSVL ),                 /* action */

	E(  TREC_ST_WAIT_REALIZE,                  /* state */
        TREC_INP_REALIZE_SUCCESS,                   /* input */
		TREC_ST_WAIT_REALIZE, 				/* new state */
        (FSM_ACTION)TREC_WaitRealize ),                 /* action */

    E(  TREC_ST_WAIT_SVL,               /* state */
		TREC_INP_SVL_SUCCESS,			/* input */
		TREC_ST_WAIT_SVL_INDEX, 		/* new state */
        (FSM_ACTION)TREC_WaitSvlIndex ),            /* action */

	E(	TREC_ST_WAIT_SVL,				/* state */
		TREC_INP_SVL_FAILURE,			/* input */
		TREC_ST_WAIT_RETRY_READY, 		/* new state */
        (FSM_ACTION)TREC_WaitRetryReady),           /* action */

	E(	TREC_ST_WAIT_SVL_INDEX,			/* state */
		TREC_INP_SVL_INDEX_SUCCESS,		/* input */
		TREC_ST_WAIT_TUNE, 				/* new state */
        (FSM_ACTION)TREC_WaitTune ),                /* action */

	E(	TREC_ST_WAIT_SVL_INDEX,			/* state */
		TREC_INP_SVL_INDEX_FAILURE,		/* input */
		TREC_ST_WAIT_RETRY_READY, 		/* new state */
        (FSM_ACTION)TREC_WaitRetryReady),           /* action */

    E(  TREC_ST_WAIT_SVL_INDEX,               /* state */
		TREC_INP_SVL_FAILURE,			/* input */
		TREC_ST_WAIT_RETRY_READY, 		/* new state */
        (FSM_ACTION)TREC_WaitRetryReady),           /* action */

    E(  TREC_ST_WAIT_TUNE,              /* state */
		TREC_INP_TUNE_SUCCESS,			/* input */
		TREC_ST_WAIT_SERVICE, 			/* new state */
        (FSM_ACTION)TREC_WaitService ),             /* action */

    E(  TREC_ST_WAIT_SERVICE,           /* state */
		TREC_INP_SERVICE_SUCCESS,		/* input */
		TREC_ST_CONFIGURED,		 		/* new state */
        NULL ),							/* action */

	E(	TREC_ST_WAIT_SERVICE,			/* state */
		TREC_INP_SERVICE_FAILURE,		/* input */
		TREC_ST_WAIT_RETRY_READY, 		/* new state */
        (FSM_ACTION)TREC_WaitRetryReady),           /* action */

    E(  TREC_ST_WAIT_SERVICE,                 /* state */
		TREC_INP_TUNE_STOP_SUCCESS,		/* input */
        TREC_ST_WAIT_RETRY_READY,       /* new state */
        (FSM_ACTION)TREC_WaitRetryReady),           /* action */

    E(  TREC_ST_CONFIGURED,				/* state */
		TREC_INP_TRIGGER_REQUEST,		/* input */
		TREC_ST_WAIT_EIT_PRESENT, 		/* new state */
        (FSM_ACTION)TREC_WaitEITPresent ),/* action */

    E(  TREC_ST_WAIT_EIT_PRESENT,		/* state */	/*NEW_SRB*/
		TREC_INP_TRIGGER_REQUEST,		/* input */
		TREC_ST_WAIT_EIT_PRESENT, 		/* new state */
	    (FSM_ACTION)TREC_WaitEITPresent ),/* action */

    E(  TREC_ST_CHECK_EIT_PRESENT, /* state */	/*NEW_SRB*/
		TREC_INP_TRIGGER_REQUEST,	/* input */
		TREC_ST_WAIT_EIT_PRESENT,		/* new state */
        (FSM_ACTION)TREC_WaitEITPresent ),            /* action */

    E(  TREC_ST_CONFIGURED,				/* state */
		TREC_INP_CATALOG_TIME_SUCCESS_START,	/* input */
		TREC_ST_WAIT_RUN_START,		/* new state */
        (FSM_ACTION)TREC_WaitRunStart ),            /* action */

    E(  TREC_ST_WAIT_EIT_PRESENT,       /* state */
		TREC_INP_EIT_PRESENT_SUCCESS,	/* input */
		TREC_ST_CHECK_EIT_PRESENT, 		/* new state */
        (FSM_ACTION)TREC_CheckEITPresent ),         /* action */

	E(	TREC_ST_WAIT_EIT_PRESENT,		/* state */
		TREC_INP_CHECK_EIT_PRESENT_SUCCESS_STOP,	/* input */
		TREC_ST_WAIT_RUN_STOP, 		/* new state */
        (FSM_ACTION)TREC_WaitRunStop ),         /* action */

    E(  TREC_ST_WAIT_EIT_PRESENT,       /* state */
		TREC_INP_EIT_PRESENT_FAILURE,	/* input */
		TREC_ST_WAIT_EIT_PRESENT, 		/* new state */
        (FSM_ACTION)TREC_WaitEITPresent ),          /* action */

    E(  TREC_ST_WAIT_EIT_PRESENT,       /* state */
        TREC_INP_CATALOG_DURATION_END_SUCCESS,   /* input */
		TREC_ST_WAIT_EIT_PRESENT, 		/* new state */
        (FSM_ACTION)TREC_WaitEITPresent ),          /* action */

    E(  TREC_ST_WAIT_EIT_PRESENT,       /* state */
        TREC_INP_GUARD_TIME_CHANGED,   /* input */
		TREC_ST_WAIT_EIT_PRESENT, 		/* new state */
        (FSM_ACTION)TREC_WaitEITPresent ),          /* action */

    E(  TREC_ST_WAIT_EIT_PRESENT, /* state */
		TREC_INP_CATALOG_TIME_SUCCESS_START,	/* input */
		TREC_ST_WAIT_RUN_START,		/* new state */
        (FSM_ACTION)TREC_WaitRunStart ),            /* action */

    E(  TREC_ST_WAIT_EIT_PRESENT, /* state */
		TREC_INP_CATALOG_TIME_SUCCESS_STOP,	/* input */
		TREC_ST_WAIT_RUN_STOP,		/* new state */
        (FSM_ACTION)TREC_WaitRunStop ),         /* action */

    E(  TREC_ST_WAIT_EIT_PRESENT,                 /* state */
		TREC_INP_TUNE_STOP_SUCCESS,		/* input */
        TREC_ST_WAIT_RETRY_READY,       /* new state */
        (FSM_ACTION)TREC_WaitRetryReady),           /* action */

    E(  TREC_ST_WAIT_EIT_PRESENT,      /* state */
		TREC_INP_CHECK_EIT_PRESENT_SUCCESS_START,	/* input */
		TREC_ST_WAIT_RUN_START, 		/* new state */
        (FSM_ACTION)TREC_WaitRunStart ),            /* action */

    E(  TREC_ST_CHECK_EIT_PRESENT,      /* state */
		TREC_INP_CHECK_EIT_PRESENT_SUCCESS_START,	/* input */
		TREC_ST_WAIT_RUN_START, 		/* new state */
        (FSM_ACTION)TREC_WaitRunStart ),            /* action */

	E(	TREC_ST_CHECK_EIT_PRESENT,		/* state */
		TREC_INP_CHECK_EIT_PRESENT_SUCCESS_STOP,	/* input */
		TREC_ST_WAIT_RUN_STOP, 		/* new state */
        (FSM_ACTION)TREC_WaitRunStop ),         /* action */

	E(	TREC_ST_CHECK_EIT_PRESENT,		/* state */
		TREC_INP_CHECK_EIT_PRESENT_SUCCESS_UNUSED,	/* input */
		TREC_ST_WAIT_EIT_PRESENT, 		/* new state */
		NULL ),							/* action */

    E(  TREC_ST_CHECK_EIT_PRESENT, /* state */
		TREC_INP_CATALOG_TIME_SUCCESS_START,	/* input */
		TREC_ST_WAIT_RUN_START,		/* new state */
        (FSM_ACTION)TREC_WaitRunStart ),            /* action */

    E(  TREC_ST_CHECK_EIT_PRESENT, /* state */
		TREC_INP_CATALOG_TIME_SUCCESS_STOP,	/* input */
		TREC_ST_WAIT_RUN_STOP,		/* new state */
        (FSM_ACTION)TREC_WaitRunStop ),         /* action */

    E(  TREC_ST_CONFIGURED, /* state */
        TREC_INP_TUNE_ONLY_SUCCESS, /* input */
        TREC_ST_WAIT_RUN_START,      /* new state */
        NULL),         /* action */

    E(  TREC_ST_CHECK_EIT_PRESENT,      /* state */
		TREC_INP_CHECK_EIT_PRESENT_FAILURE,			/* input */
        TREC_ST_WAIT_EIT_PRESENT,       /* new state */
        (FSM_ACTION)TREC_WaitEITPresent),           /* action */

    E(  TREC_ST_CHECK_EIT_PRESENT,       /* state */
		TREC_INP_EIT_PRESENT_SUCCESS,	/* input */
		TREC_ST_CHECK_EIT_PRESENT, 		/* new state */
        (FSM_ACTION)TREC_CheckEITPresent ),         /* action */

    E(  TREC_ST_CHECK_EIT_PRESENT,       /* state */
		TREC_INP_EIT_PRESENT_FAILURE,	/* input */
		TREC_ST_WAIT_EIT_PRESENT, 		/* new state */
        (FSM_ACTION)TREC_WaitEITPresent ),          /* action */

    E(  TREC_ST_CHECK_EIT_PRESENT,       /* state */
        TREC_INP_CATALOG_DURATION_END_SUCCESS,   /* input */
		TREC_ST_WAIT_EIT_PRESENT, 		/* new state */
        (FSM_ACTION)TREC_WaitEITPresent ),          /* action */

    E(  TREC_ST_CHECK_EIT_PRESENT,       /* state */
        TREC_INP_GUARD_TIME_CHANGED,   /* input */
		TREC_ST_WAIT_EIT_PRESENT, 		/* new state */
        (FSM_ACTION)TREC_WaitEITPresent ),          /* action */

    E(  TREC_ST_CHECK_EIT_PRESENT,                 /* state */
		TREC_INP_TUNE_STOP_SUCCESS,		/* input */
        TREC_ST_WAIT_RETRY_READY,       /* new state */
        (FSM_ACTION)TREC_WaitRetryReady),           /* action */

    E(  TREC_ST_WAIT_RUN_START,     /* state */
		TREC_INP_RUN_START_SUCCESS,	/* input */
		TREC_ST_WAIT_EIT_PRESENT, 		/* new state */
        (FSM_ACTION)TREC_WaitEITPresent ),          /* action */

    E(  TREC_ST_WAIT_RUN_START,     /* state */
		TREC_INP_RUN_START_FAILURE,	/* input */
		TREC_ST_WAIT_RETRY_READY, 		/* new state */
        (FSM_ACTION)TREC_WaitRetryReady),           /* action */

    E(  TREC_ST_WAIT_RUN_START,     /* state */
		TREC_INP_TUNE_ONLY_SUCCESS,		/* input */
        TREC_ST_WAIT_RUN_START,       /* new state */
		NULL ),							/* action */

    E(  TREC_ST_WAIT_RUN_START,                 /* state */
		TREC_INP_TUNE_STOP_SUCCESS,		/* input */
        TREC_ST_WAIT_RETRY_READY,       /* new state */
        (FSM_ACTION)TREC_WaitRetryReady),           /* action */

    E(  TREC_ST_WAIT_RUN_STOP,      /* state */
		TREC_INP_RUN_STOP_SUCCESS,	/* input */
        TREC_ST_WAIT_RUN_STOP,                  /* new state */
		NULL ),							/* action */

    E(  TREC_ST_WAIT_RUN_STOP,                 /* state */
        TREC_INP_RUN_START_FAILURE,                 /* input */
        TREC_ST_WAIT_RUN_STOP,                  /* new state */
        NULL ),                   /* action */
		/* mika 26/04/01
		if program off is received assume record is off with an error
		*/

		E(  TREC_ST_WAIT_RUN_STOP,
		TREC_INP_TUNE_FAILURE,
        TREC_ST_START,
		(FSM_ACTION)TREC_BackToIdle ),	/* action */



    E(  TREC_ST_WAIT_RUN_STOP,      /* state */
        TREC_INP_TUNE_STOP_SUCCESS,  /* input */
        TREC_ST_START,                  /* new state */
		(FSM_ACTION)TREC_BackToIdle ),	/* action */


};

#endif

/*****************************************************
** THE FOLLOWING FUNCTION ARE *NOT* FOR GENERAL USE **
******************************************************/

PKGFUNC TREC *TREC_FindThisByProgramHandle ( program_h program_handle );
PKGFUNC TREC *TREC_FindThisByRecordHandle ( record_h record_handle );
PKGFUNC TREC *TREC_FindThisByPipeTag ( o_pipe_tag_t pipe_tag );
PKGFUNC TREC *TREC_FindThisByRealizedPipeTag ( o_pipe_tag_t pipe_tag );
PKGFUNC TREC *TREC_FindThisByTag ( XULONG tag );
PKGFUNC TREC *TREC_FindThisById (_in_ Xconnection conn_id) ;
PKGFUNC TREC *TREC_FindThisByCurrent (void);
PKGFUNC void TREC_MessageHandler (optv_message *msg	_in_);
PKGFUNC void TREC_Handler (optv_message *msg _in_);

PKGFUNC XSTATUS TREC_setStopReason (TREC *this,E_RECORD_REASON reason,XBOOL must_override);
PKGFUNC XSTATUS TREC_getStopReason (TREC *this,E_RECORD_REASON *reason);
PKGFUNC XSTATUS TREC_setCoreReason (TREC *this,XULONG reason,XBOOL must_override);
PKGFUNC XSTATUS TREC_getCoreReason (TREC *this,XULONG *reason);

PKGFUNC XSTATUS TREC_RetryForEit (	_in_out_ TREC *this );


#ifdef MOD_ENV
XSTATUS TREC_DebugStart (void);
#endif





#endif

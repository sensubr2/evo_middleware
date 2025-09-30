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
*  File Name           :  xtrec.h
*  Author              :  Reuven Wachtfogel
*  Originated          :  01/06/00  09:52:51
*
*  Description         : tuner recorder glue to OTV
*					   :
*                      :
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision: 17 $$Author: Bbabai $$Date: 1/27/04 3:23p $
*
******************************************************************************/
/*record reasoning improved*/
/****************************************************************
*							VSS									*
*****************************************************************
*$Archive: /Tree/ENVIRONMENTS/Sky+/NEC_OpenTV_PACE_Phase3.1/XTVSer/PSCSer/CorePorting_SkyPlus/Inc/Xtrec.h $Author:
*$Date: 1/27/04 3:23p $
*$Modtime: 1/27/04 2:11p $
*$Revision: 17 $
*$Workfile: Xtrec.h $
*$History: Xtrec.h $
 * 
 * *****************  Version 17  *****************
 * User: Bbabai       Date: 1/27/04    Time: 3:23p
 * Updated in $/Tree/ENVIRONMENTS/Sky+/NEC_OpenTV_PACE_Phase3.1/XTVSer/PSCSer/CorePorting_SkyPlus/Inc
 * 
 * *****************  Version 16  *****************
 * User: Bbabai       Date: 12/28/03   Time: 12:23p
 * Updated in $/Tree/ENVIRONMENTS/Sky+/NEC_OpenTV_PACE_Phase3.1/XTVSer/PSCSer/CorePorting_SkyPlus/Inc
 * Core Porting for Phase 3.1
 * 
 * *****************  Version 15  *****************
 * User: Sarmon       Date: 9/15/03    Time: 5:02p
 * Updated in $/Tree/ENVIRONMENTS/Sky+/NEC_OpenTV_PACE_Phase4/XTVSer/PSCSer/CorePorting_SkyPlus/Inc
 * 
 * *****************  Version 12  *****************
 * User: Dkharito     Date: 5/05/03    Time: 8:59p
 * Updated in $/Tree/ENVIRONMENTS/Sky+/NEC_OpenTV_PACE_Phase3/XTVSer/PSCSer/CorePorting_SkyPlus/Inc
 * 
 * *****************  Version 12  *****************
 * User: Rnimrod      Date: 3/01/03    Time: 11:25p
 * Updated in $/Tree/ENVIRONMENTS/Sky+/NEC_OpenTV_PACE_2SR/XTVSer/PSCSer/CorePorting_SkyPlus/Inc
 * 
 * *****************  Version 8  *****************
 * User: Admin        Date: 1/22/03    Time: 8:24p
 * Updated in $/Tree/ENVIRONMENTS/Sky+/NEC_OpenTV_PACE_2SR/XTVSer/PSCSer/CorePorting_SkyPlus/Inc
 * Merge 2SR & SRB
 * 
 * *****************  Version 3  *****************
 * User: Rnimrod      Date: 6/03/02    Time: 1:44p
 * Updated in $/Tree/ENVIRONMENTS/Sky+/NEC_OpenTV_PACE/XTVSer/PSCSer/CorePorting_SkyPlus/Inc
 * 
 * *****************  Version 2  *****************
 * User: Snovogro     Date: 10/03/02   Time: 7:53p
 * Updated in $/NEW/PVR1/SkyPlus/PACE_NEC_OpenTV/XTVSer/CorePorting_SkyPlus/Inc
 * Added SKYGetStreamInfo function.
 *
 * *****************  Version 1  *****************
 * User: Snovogro     Date: 18/12/01   Time: 8:47p
 * Created in $/NEW/PVR1/SkyPlus/PACE_NEC_OpenTV/XTVSer/CorePorting_SkyPlus/Inc
 *
 * *****************  Version 2  *****************
 * User: Ninbari      Date: 12/13/01   Time: 3:55p
 * Updated in $/NEW/Modules/XTVSer/Include
 *
 * *****************  Version 1  *****************
 * User: Ninbari      Date: 11/20/01   Time: 2:43p
 * Created in $/NEW/Modules/PSC/Include
 *
 * *****************  Version 19  *****************
 * User: Snovogro     Date: 30-09-01   Time: 9:06p
 * Updated in $/XTV/XTV_0_5/Environment/NEC/NEC_NDS_Lib/XTVSer/INCLUDE
 * Added function TREC_StoreStartRecordData
 *
 * *****************  Version 18  *****************
 * User: Snovogro     Date: 16-09-01   Time: 7:32p
 * Updated in $/XTV/XTV_0_5/Environment/NEC/NEC_NDS_Lib/XTVSer/INCLUDE
 * Add actual end-time to GetActualTime
 *
 * *****************  Version 17  *****************
 * User: Snovogro     Date: 7-08-01    Time: 3:36p
 * Updated in $/XTV/XTV_0_5/Environment/NEC/NEC_NDS_Lib/XTVSer/INCLUDE
 * Add function getactualtimeinfo
 *
 * *****************  Version 16  *****************
 * User: Snovogro     Date: 6-08-01    Time: 3:24p
 * Updated in $/XTV/XTV_0_5/Environment/NEC/NEC_NDS_Lib/XTVSer/INCLUDE
 * Add flag USE_EIT_ONLY
 * Add set/get next, current program, guard time.
 * Add priority to TREC_Start
 *
 * *****************  Version 18  *****************
 * User: Snovogro     Date: 1-08-01    Time: 1:27p
 * Updated in $/XTV/XTV_0_5/Experiment/XTVSer/INCLUDE
 * Add EIT message type
 *
 * *****************  Version 17  *****************
 * User: Snovogro     Date: 30-07-01   Time: 6:32p
 * Updated in $/XTV/XTV_0_5/Experiment/XTVSer/INCLUDE
 * Added TR_F_USE_EIT_ONLY flag.
 *
 * Added functions for handling set guardtime, set,get,remove next
 * program,update & get current program info.
 *
 * Added priority to TREC_Start
 *
 * *****************  Version 15  *****************
 * User: Mkraus       Date: 7/05/01    Time: 5:29p
 * Updated in $/XTV/XTV_0_5/Environment/PC/PC_PSC_OpenTV/include
 * support favourite language in audion and subtitles
 *
 * *****************  Version 14  *****************
 * User: Mkraus       Date: 6/13/01    Time: 10:23p
 * Updated in $/XTV/XTV_0_5/Environment/PC/PC_PSC_OpenTV/include
 * see comments on label 1.9 of trec
 *
 * *****************  Version 13  *****************
 * User: Mkraus       Date: 6/06/01    Time: 2:42p
 * Updated in $/XTV/XTV_0_5/Environment/PC/PC_PSC_OpenTV/include
 * relate to OTV_LINKED_FLAG_BIT in event flags
 *
 * *****************  Version 12  *****************
 * User: Snovogro     Date: 1-05-01    Time: 2:29p
 * Updated in $/XTV/XTV_0_5/Environment/NEC/NEC_NDS_Lib/XTVSer/INCLUDE
 * Added reason current_event_is_later
 *
 * *****************  Version 10  *****************
 * User: Snovogro     Date: 23-04-01   Time: 6:30p
 * Updated in $/XTV/XTV_0_5/Environment/NEC/NEC_NDS_Lib/XTVSer/INCLUDE
 * Changed define WARN_UNKNOWN to ERR_UNKNOWN
 *
 * *****************  Version 9  *****************
 * User: Snovogro     Date: 18-04-01   Time: 2:39p
 * Updated in $/XTV/XTV_0_5/Environment/NEC/NEC_NDS_Lib/XTVSer/INCLUDE
 * Added eit flags, removed eit messages,added functions to get eit
 * start_stime & duration and eit flags.
 *
 * *****************  Version 8  *****************
 * User: Mkraus       Date: 4/15/01    Time: 7:39p
 * Updated in $/XTV/XTV_0_5/Environment/PC/PC_PSC_OpenTV/include
 * Added a function to get svl handle in record time
 *
 * *****************  Version 7  *****************
 * User: Snovogro     Date: 26-03-01   Time: 3:12p
 * Updated in $/XTV/XTV_0_5/Environment/NEC/NEC_NDS_Lib/XTVSer/INCLUDE
 *
 * *****************  Version 6  *****************
 * User: Mkraus       Date: 3/22/01    Time: 1:24p
 * Updated in $/XTV/XTV_0_5/Environment/PC/PC_PSC_OpenTV/include
 * OV_BEFORE_FOCUS sould be in xgeneral.h since all trec files include it
 *
 * *****************  Version 5  *****************
 * User: Mkraus       Date: 3/22/01    Time: 12:38p
 * Updated in $/XTV/XTV_0_5/Environment/PC/PC_PSC_OpenTV/include
 * to support focus messages, if no focus yet in otv , use
 * OTV_BEFORE_FOCUS
 *
 * *****************  Version 4  *****************
 * User: Mkraus       Date: 3/19/01    Time: 3:45p
 * Updated in $/XTV/XTV_0_5/Environment/PC/PC_PSC_OpenTV/include
 * added headers to public h files
*********************************************************************/
#include "xt_t048.h"
#include "tdate.h"
#include "xgeneral.h"

#ifndef XTREC_H
#define XTREC_H

typedef XSTATUS E_TREC;

#define _TREC_MODULE		8

#define	W_RECORD_BUSY	    X_ERR_CREATE  (_TREC_MODULE,1,"record connection busy")

typedef enum _trec_flags
{
	TR_F_CURRENT_EVENT			= 0x0001,	/* ignore event reference and record whatever is on */
										/* now on the target service*/
	TR_F_USE_NOMINAL_TIMES		= 0x0002,	/* trigger on/off by nominal times not EIT present*/
	TR_F_SKY_EVENT_REF			= 0x0004,   /* use the SKY event reference not the DVB event ref*/
	TR_F_FG_SERVICE				= 0x0008,	/* ignore both the SKY and DVB event refs and tune */
										/* to the service on the default "foreground" pipeline*/
	TR_F_TUNE_ONLY				= 0x0010,	/* tune only without recording*/
	TR_F_FIRST_SERVICE			= 0x0020,	/* tune to first service in svl -- debug use*/
    TR_F_LOOP					= 0x0040,   /* future use for looping file recording*/
    TR_F_EPG_DATA_SERVICE		= 0x0080,   /* Tune to EPG transponder */
    TR_F_USE_EIT_ONLY			= 0x0100,   /* trigger on/off only on EIT without any guard times */
    TR_F_WITHOUT_GUARD_TIME     = 0x0400,   /* recording without guard time */
    TR_F_CONTIGUOUS_EVENTS_MODE = 0x0800,   /* recording non stop in contiguous events mode - Duration=-1 */    /* NEW_RB */
	TR_F_REALIZE_ONLY			= 0x2000,   /* Realize only. No Tune. For XSI. */
	TR_F_TRUNCATE_RECORD_FILE	= 0x4000,   /* Start recording in Truncate Mode Only for the first start record */	/* RB_SAVE */
	TR_F_SKY_SVL_INDEX			= 0x8000	/* A special SKY event ref - svl_id and index only */
} TREC_FLAGS;

typedef enum _trec_eit_flags
{
    TR_F_EIT_PRESENT        = 0x0001,   /* EIT exists for this event */
    TR_F_EIT_EXTENDED       = 0x0002,   /* EIT extended info exists for this event*/
    TR_F_EIT_LINKED         = 0x0004   /* EIT linked event info exists for this event*/
} TREC_EIT_FLAGS;

#define OTV_LINKED_FLAG_BIT 0x800

/*Play*/
#define PLAY_MSG_REACHED_BEGIN		E_PSC_NOTIFY_INTERNAL_REACHED_BEGIN
#define PLAY_MSG_REACHED_END		E_PSC_NOTIFY_INTERNAL_REACHED_END
#define PLAY_MSG_REACHED_INTERRUPTION E_PSC_NOTIFY_INTERNAL_REACHED_INTERRUPTION
#define PLAY_MSG_START              E_PSC_NOTIFY_INTERNAL_START_PLAY
#define PLAY_MSG_STOP				E_PSC_NOTIFY_INTERNAL_STOP_PLAY
#define PLAY_MSG_SPEED_SET			E_PSC_NOTIFY_INTERNAL_SPEED
#define PLAY_MSG_OFFSET_SET			E_PSC_NOTIFY_INTERNAL_OFFSET

#define PLAY_MSG_STOP_REQUESTED		E_REC_ERR_REASON_REQUESTED
#define PLAY_MSG_STOP_BEFORE_START	E_REC_ERR_REASON_STOP_BEFORE_START

/*Record*/
#define TREC_MSG_START				E_PSC_NOTIFY_INTERNAL_START_RECORD
#define TREC_MSG_STOP				E_PSC_NOTIFY_INTERNAL_STOP_RECORD
#define TREC_MSG_EIT                E_PSC_NOTIFY_INTERNAL_EIT

/* Reasons for PROBLEMS in recording */
#define TREC_MSG_WARN_TUNING				E_REC_WARN_REASON_TUNE_FAILED
#define TREC_MSG_WARN_SDT					E_REC_WARN_REASON_SERVICE_FAILED
#define TREC_MSG_WARN_PMT					E_REC_WARN_REASON_PROGRAM_FAILED
#define TREC_MSG_WARN_STREAM				E_REC_WARN_REASON_STREAM_FAILED
#define TREC_MSG_WARN_RECORD				E_REC_WARN_REASON_RECORD_FAILED


XSTATUS TREC_Init(void);
XSTATUS TREC_Term(void);


/*************************************/
/*TREC File Functions.
/*************************************/

/* Delete Record File*/
XSTATUS TREC_DeleteFile (
						 XCHAR* file_name			/*path to file*/
						 );

/*Get file size in kilo bytes*/
XSTATUS TREC_GetFileSize  (
						   XCHAR* file_name _in_ ,	/*path to file*/
						   XULONG *size _out_		/*file size in Kilo bytes*/
						   );

/*************************************/
/* TREC event information.
/*************************************/

#ifndef MAX_TEXT_NAME
#define MAX_TEXT_NAME 256
#endif

typedef struct
{
	XUSHORT				service_key;
	XUSHORT				event_id;
	XTIME				start_time;
	XDURATION			duration;
    XCHAR				channel_name [MAX_DVB_SERVICE_NAME+1];
    XUSHORT				logical_channel_id;

   XTIME_IN        buying_window_start;
   XTIME_IN        buying_window_end;
   XULONG	flags;
   XUSHORT	dth_window_price;
   XUSHORT	telephone_code;
   XUSHORT	fecm_bundle_id;
   XUSHORT	video_inset_svc_key;
   XUCHAR 	genre;
   XUCHAR	parental_rating;
   XUCHAR	ca_flags;
   XCHAR	short_event_name [MAX_DVB_TEXT+1];
   XCHAR	visual_information_name [MAX_TEXT_NAME+1];
    XSTREAM_DEFINITION_TYPE   definition_type;  /* definition type */
}  ext_event_info;

typedef struct _fecm_context_desc {
    XUCHAR      descriptor_tag;
    XUCHAR      descriptor_length;
} TREC_FECM_CONTEXT_DESC;

typedef struct _fecm_context_info {
    XUCHAR      info_tag;
    int         info_length;
    XBOOL       is_info_valid;
    XUCHAR      fecm_info[MW_MAX_PURCHASE_DATA_SIZE];
} TREC_FECM_CONTEXT_INFO;

typedef struct _event_desc {
    XUCHAR    descriptor_tag;			/* do not use */
    XUCHAR    descriptor_length;		/* do not use */
    XUCHAR    ISO_639_language_code[3];	/* do not use */
    XUCHAR    event_name_length;
    XUCHAR    event_name_char[MAX_TEXT_NAME + 1];
    XUCHAR    text_length;
    XUCHAR    text_char[MAX_TEXT_NAME + 1];

    ext_event_info  ExEventInfo;
} TREC_EXTENDED_INFO;

typedef struct _linked_event_info_t {
	XUSHORT				service_key;
	XUSHORT				event_id;
	XTIME			time;
    XDURATION           duration;
	XUSHORT				flags;
	XUCHAR				rating;
	XUCHAR				genre;
	XUCHAR				subgenre;
	XCHAR				short_name[MAX_SI_NAME+1];
    XCHAR				channel_name [MAX_DVB_SERVICE_NAME];
    XUSHORT				logical_channel_id;
    XSTREAM_DEFINITION_TYPE     definition_type;  /* definition type */
} TREC_LINKED_INFO;



typedef struct _time_shifted_desc {
    XUCHAR    descriptor_tag;
    XUCHAR    descriptor_length;
	XUSHORT	  ref_service_id;
	XUSHORT   ref_event_id;
} TIME_SHIFTED_DESC;

/*************************************/
/* TREC messages. Defines and Macros */
/*************************************/

#define TREC_MSG_CLASS(msg)			(msg)->class
#define TREC_MSG_TYPE(msg)			(msg)->type
#define TREC_MSG_REASON(msg)		(msg)->PVR_MSG_REASON
#define TREC_MSG_CONNECTION(msg)	(msg)->PVR_MSG_CONNECTION_ID

PUBFUNC XBOOL ConnId2Str (const _in_  XUSHORT  usConnId,
                                _out_ char     **pszConnId);

PUBFUNC void  TREC_TuneXSI(_in_ XUSHORT i, 
                           _in_ XBOOL bRealizeOnly);

typedef XMSG TREC_NOTIFY_PARAMS;

typedef XSTATUS (TREC_NotifyFunc) (TREC_NOTIFY_PARAMS *params);

XSTATUS TREC_SetNotify(
	TREC_NotifyFunc *func
);

/*mika added 15/04/01 Get SVL Handle- will work only in record time !!!*/
PUBFUNC XSTATUS TREC_GetSvlHandle (XCON_ID conn_id,o_handle *svl_handle);
/*XSTATUS TREC_GetActualTimeInfo(XconnectionId conn_id,XTIME *start_time,XTIME *end_time,XDURATION *duration);*/

/*mika added 29/04/01 to get core error reason*/
PUBFUNC XSTATUS TREC_GetCoreErrorReason (XCON_ID conn_id,XULONG *reason);

/*mika added 05/07/01 set favourite language*/
PUBFUNC XSTATUS TREC_SetLang (XUCHAR *lang);

PUBFUNC XSTATUS TREC_GetLang (XUCHAR *lang);

/* Get information of specific stream in the current recording */
PUBFUNC XSTATUS TREC_SKYGetStreamInfo(XconnectionId conn_id, XSTREAM_TYPE stream_type, XBOOL *is_present, XULONG *pr_handle, XULONG *tag);

/* Set guard time */
/*
//PUBFUNC XSTATUS XPANEL_SetStartGuardTime(XDURATION start_guard_time);
//PUBFUNC XSTATUS TREC_SetEndGuardTime(XDURATION end_guard_time);
*/
/* Set next and current program info */
/*
//PUBFUNC XSTATUS TREC_SetNextProgram (XCON_ID conn_id,XPROGRAM_ID prog_id,XTIME start_time, XDURATION duration, E_PROGRAM_PRIORITY priority);
//PUBFUNC XSTATUS TREC_GetNextProgram (XCON_ID conn_id,XPROGRAM_ID *prog_id,XTIME *start_time, XDURATION *duration, E_PROGRAM_PRIORITY *priority);
//PUBFUNC XSTATUS TREC_UpdateCurrentProgram (XCON_ID conn_id,XTIME start_time,XDURATION duration, E_PROGRAM_PRIORITY priority);
//PUBFUNC XSTATUS TREC_GetCurrentProgram (XCON_ID conn_id,XPROGRAM_ID *prog_id,XTIME *start_time, XDURATION *duration, E_PROGRAM_PRIORITY *priority);
//PUBFUNC XSTATUS TREC_RemoveNext(XCON_ID conn_id);
*/
/* Function to be called by MetaData when starting a recording*/
/*PKGFUNC void TREC_StoreStartRecordData(META_CONTEXT           contextHandle,
                                        XCONNECTION            connectionHandle,
                                        char                  *pDataBuffer,
                                        unsigned int           bufferLength,
                                        unsigned int          *pDataLength) ;

*/
#endif


/*****************************************************************************\
  Copyright (C) 2004  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  \Implementation details:

  ===========================================================================
  VSS file:    $Workfile: CAConvert.c $    $Revision: 7 $
  VSS last change:    $Author: Isloutsk $    $Date: 9/02/04 5:29p $    $Modtime: 9/02/04 5:28p $

\*****************************************************************************/


/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */
#include "xdebug_ng.h"
#include "pscser_common.h"

/* project include files */
#include "meta_def.h"
#include "meta_srv.h"
#include "fsm.h"
#include "xinfo.h"
#include "ctlg.h"
#include "event.h"
#include "xca.h"
#include "pscca.h"
#include "caconvert.h"
#include "expiry.h"
#include "ppvman.h"
#include "xinit_int.h"

/*****************************************************************************\
  \Definitions
\*****************************************************************************/

/* Possible state machine inputs */
typedef enum E_CONVERT_INP_
{
	E_CONVERT_INP_NULL,
	E_CONVERT_INP_ALLOCATE,		/*Allocate entry for conversion */
	E_CONVERT_INP_CHECK,		/*Check if conversion is possible*/
	E_CONVERT_INP_START,		/*Start conversion*/
	E_CONVERT_INP_CANCEL,		/*Cancel conversion*/
	E_CONVERT_INP_FAIL,			/*Conversion failed*/
	E_CONVERT_INP_COMPLETE,		/*Conversion completed*/
	E_CONVERT_INP_STOP,			/*Stop conversion*/
	E_CONVERT_INP_STOPPED,		/*Meta data stopped conversion*/
	E_CONVERT_INP_FATAL,		/*Fatal error in conversion*/
	E_CONVERT_INP_FREE,			/*Free entry*/

	E_CONVERT_INP_LAST			

}E_CONVERT_INP;

/* Possible state machine states */
typedef enum E_CONVERT_INT_ST_
{
	E_CONVERT_INT_ST_NULL = CACONVERT_DEFAULT_STATE,
	E_CONVERT_INT_ST_CONV_REQUIRED,			/*An event requires conversion*/
	E_CONVERT_INT_ST_CHECKING,				/*Checking if conversion is possible*/
	E_CONVERT_INT_ST_CONVERTING,			/*Conversion of an event*/
	E_CONVERT_INT_ST_CONV_CANCELLING,		/*Cancelling of a conversion, conversion in future is required*/
	E_CONVERT_INT_ST_RETRY,					/*Conversion failed, but retry in future required*/
	E_CONVERT_INT_ST_STOPPING,				/*Stopping of a conversion, conversion in future is not required*/
	E_CONVERT_INT_ST_CONV_NOT_REQUIRED		/*Conversion for an event is not required*/

}E_CONVERT_INT_ST;

/* Conversion entry*/
typedef struct CACONVERT_INFO_
{
	XPROGRAM_ID		prog_id;
	META_CONTEXT	context;
	XHANDLE       	fsm;
	ALARM_ABS		convert_timer;
	E_CONVERT_INP	next_input;

}CACONVERT_INFO;

/* The id of the program to which this message is related. */
#define CACONVERT_MSG_PROGRAM_ID info.l[0]
/* The input to the FSM for that program */
#define CACONVERT_MSG_FSM_INPUT info.s[2]
/* conversion rights of an event are approved or no*/
#define CACONVERT_MSG_CONVERSION_RESPONSE info.l[1]
/*conversion message types */
typedef enum E_CACONVERT_MSG_TYPE_ {
	E_CACONVERT_MSG_TYPE_FSM = E_PSC_NOTIFY_INTERNAL_CACONVERT_MODULE_RANGE_START, /* message containing FSM input */
	E_CACONVERT_MSG_TYPE_HANDLE_END, /*handle end of playing back, recording, rb cutting*/
	E_CACONVERT_MSG_TYPE_RIGHT_CHECK, /* checking conversion rioghts finished */
	E_CACONVERT_MSG_TYPE_STOPPED,	/*conversion or checking is canceled */
	E_CACONVERT_MSG_TYPE_COMPLETED,	/*conversion or stopping is completed */
	E_CACONVERT_MSG_TYPE_FAILED,	/*conversion failed, but retry in the future is possible */
	E_CACONVERT_MSG_TYPE_FATAL		/*fatal error occured*/
} E_CACONVERT_MSG_TYPE;


#define MAX_CONVERSIONS		1 /*maximum possible simultaneous conversions */

#define RETRY_DURATION		(1*MILI_PER_HOUR) /* duration between retries */

#define CONVERSION_GUARD_TIME	(2*MILI_PER_DAY) /*time before PED, when should do PECM conversion */

#define CACONVERT_ERR_NO_MATCH		X_ERR_CREATE(_CACONVERT_MODULE,XSTATUS_NO_MATCH,"")
#define CACONVERT_ERR_WAIT_STOP_CONVERSION X_ERR_CREATE(_CACONVERT_MODULE, XSTATUS_WAIT_STOP_CONVERSION, "")

/*****************************************************************************\
  \Constants
\*****************************************************************************/


/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/

/*  State transition functions */
PRVFUNC void CACONVERT_RequestConversion(_in_out_ CACONVERT_INFO* pInfo);

PRVFUNC void CACONVERT_WaitPermission(_in_out_ CACONVERT_INFO* pInfo);

PRVFUNC void CACONVERT_CancellingChecking(_in_out_ CACONVERT_INFO* pInfo);

PRVFUNC void CACONVERT_StoppingChecking(_in_out_ CACONVERT_INFO* pInfo);

PRVFUNC void CACONVERT_WaitConverting(_in_out_ CACONVERT_INFO* pInfo);

PRVFUNC void CACONVERT_CancellingConversion(_in_out_ CACONVERT_INFO* pInfo);

PRVFUNC void CACONVERT_RetryRequired(_in_out_ CACONVERT_INFO* pInfo);

PRVFUNC void CACONVERT_Stopping(_in_out_ CACONVERT_INFO* pInfo);

PRVFUNC void CACONVERT_ConversionCompleted(_in_out_ CACONVERT_INFO* pInfo);

PRVFUNC void CACONVERT_ConversionNotRequired(_in_out_ CACONVERT_INFO* pInfo);

PRVFUNC void CACONVERT_EmptyEntry(_in_out_ CACONVERT_INFO* pInfo);
/*  End of state transition functions */

PRVFUNC XSTATUS CACONVERT_FindNextToConvert(XPROGRAM_ID* pNext_prog_id);

PRVFUNC XBOOL CACONVERT_IsEmpty(CACONVERT_INFO* pInfo);

PRVFUNC XSTATUS CACONVERT_SetEmpty(CACONVERT_INFO* pInfo);

PRVFUNC XSTATUS CACONVERT_SetToConvert(CACONVERT_INFO* pInfo,
									   XPROGRAM_ID prog_id);

PRVFUNC XSTATUS CACONVERT_StartConversionInternal(CACONVERT_INFO* pInfo);

PRVFUNC XSTATUS CACONVERT_CancelConversionInternal(CACONVERT_INFO* pInfo);

PRVFUNC XSTATUS CACONVERT_StopConversionInternal(CACONVERT_INFO* pInfo);

PRVFUNC XBOOL CACONVERT_Filter(XCATHANDLE cat_handle,
							   XPROGHANDLE prog_handle);

PRVFUNC XLONG CACONVERT_Sort(XCATHANDLE cat_handle,
							 XPROGHANDLE prog_handle1,
							 XPROGHANDLE prog_handle2);

PRVFUNC XSTATUS CACONVERT_GetConversionTime(XCATHANDLE cat_handle,
											XPROGHANDLE prog_handle,
											XTIME* pTime);

PRVFUNC XSTATUS CACONVERT_GetHandle(XCATHANDLE *cat_handle);

PRVFUNC XSTATUS CACONVERT_TimerHandler(_in_out_ ALARM_ABS *pAlarm);

PRVFUNC XSTATUS CACONVERT_Lock(void);

PRVFUNC XSTATUS CACONVERT_Unlock(void);

PRVFUNC XSTATUS CACONVERT_HandleFSMInput(_in_ CACONVERT_INFO *pInfo,
										 _in_ E_CONVERT_INP fsm_input,
										 _in_ XBOOL is_async);

PRVFUNC XSTATUS CACONVERT_SendMessage(_in_  XMSG *pMsg);

PRVFUNC XSTATUS CACONVERT_FindByProgID(XPROGRAM_ID prog_id,
									   CACONVERT_INFO** pInfo);

PRVFUNC XSTATUS CACONVERT_UpdateState(void);

PRVFUNC XSTATUS CACONVERT_OnConversionRightCheck(CACONVERT_INFO* pInfo,
												 XMW_CA_REQUEST_CONVERSION_RESPONSE eConversionAllowed);

PRVFUNC XSTATUS CACONVERT_OnEvent(CACONVERT_INFO* pInfo, E_CONVERT_INP fsm_input);

PRVFUNC XSTATUS CACONVERT_HandleStart(XPROGRAM_ID prog_id);

PRVFUNC XSTATUS CACONVERT_HandleEnd(XPROGRAM_ID prog_id);

PRVFUNC XSTATUS CACONVERT_GetRequestTag(XPROGRAM_ID prog_id, XULONG *pRequest_tag);

PRVFUNC XSTATUS CACONVERT_GetProgramIdFromTag(XULONG request_tag, XPROGRAM_ID* pProg_id);

PRVFUNC XSTATUS CACONVERT_CA_Request(XCATHANDLE cat_handle,
									 XPROGHANDLE prog_handle,
									 XMW_CA_REQUEST_TYPE ca_request_type);

PRVFUNC XSTATUS CACONVERT_Disable(void);

PRVFUNC XSTATUS CACONVERT_Enable(void);


/*metadata  callback functions*/
void CACONVERT_cbConversionCompleted(META_CONTEXT contextHandle,
									 META_STATUS conversionStatus);

void CACONVERT_cbConversionProgress(META_CONTEXT contextHandle,
									META_TIME convertedSoFar,
									META_STATUS conversionStatus);


/*****************************************************************************\
  \Variables
\*****************************************************************************/

XDEBUG_DEFINE_FILE(__FILE__, XPSCHED)

/* entries for Conversion state machine*/
static FSM_ENTRY ConvertEntries[] = {

    E(  FSM_ALL_STATES,                 				/* 1 state */
        E_CONVERT_INP_FATAL,                 			/* input */
		E_CONVERT_INT_ST_CONV_NOT_REQUIRED,				/* new state */
        (FSM_ACTION)CACONVERT_ConversionNotRequired),	/* action */

    E(  E_CONVERT_INT_ST_NULL,			   				/* 2 state */
        E_CONVERT_INP_FATAL,                			/* input */
		E_CONVERT_INT_ST_NULL,							/* new state */
        (FSM_ACTION)XNULL),								/* action */

    E(  E_CONVERT_INT_ST_NULL,			   				/* 3 state */
        E_CONVERT_INP_ALLOCATE,                			/* input */
		E_CONVERT_INT_ST_CONV_REQUIRED,					/* new state */
        (FSM_ACTION)CACONVERT_RequestConversion),		/* action */

    E(  E_CONVERT_INT_ST_CONV_REQUIRED,    				/* 4 state */
        E_CONVERT_INP_FREE,                 			/* input */
		E_CONVERT_INT_ST_NULL,							/* new state */
        (FSM_ACTION)CACONVERT_EmptyEntry),				/* action */

	E(  E_CONVERT_INT_ST_CONV_REQUIRED,    				/* 4 state */
        E_CONVERT_INP_CANCEL,                 			/* input */
		E_CONVERT_INT_ST_NULL,							/* new state */
        (FSM_ACTION)CACONVERT_EmptyEntry),				/* action */

	E(  E_CONVERT_INT_ST_CONV_REQUIRED,    				/* 5 state */
        E_CONVERT_INP_CHECK,                 			/* input */
		E_CONVERT_INT_ST_CHECKING,						/* new state */
        (FSM_ACTION)CACONVERT_WaitPermission),			/* action */

    E(  E_CONVERT_INT_ST_CHECKING,	    				/* 6 state */
        E_CONVERT_INP_START,                 			/* input */
		E_CONVERT_INT_ST_CONVERTING,					/* new state */
        (FSM_ACTION)CACONVERT_WaitConverting),			/* action */

    E(  E_CONVERT_INT_ST_CHECKING,	    				/* 7 state */
        E_CONVERT_INP_CANCEL,                 			/* input */
		E_CONVERT_INT_ST_RETRY,							/* new state */
        (FSM_ACTION)CACONVERT_CancellingChecking),		/* action */

    E(  E_CONVERT_INT_ST_CHECKING,	    				/* 8 state */
        E_CONVERT_INP_FAIL,                 			/* input */
		E_CONVERT_INT_ST_RETRY,							/* new state */
        (FSM_ACTION)CACONVERT_RetryRequired),			/* action */

    E(  E_CONVERT_INT_ST_CHECKING,	    				/* 9 state */
        E_CONVERT_INP_STOP,                 			/* input */
		E_CONVERT_INT_ST_CONV_NOT_REQUIRED,				/* new state */
        (FSM_ACTION)CACONVERT_StoppingChecking),		/* action */

    E(  E_CONVERT_INT_ST_CONVERTING,    				/* 10 state */
        E_CONVERT_INP_FAIL,                 			/* input */
		E_CONVERT_INT_ST_RETRY,							/* new state */
        (FSM_ACTION)CACONVERT_RetryRequired),			/* action */

    E(  E_CONVERT_INT_ST_RETRY,		    				/* 11 state */
        E_CONVERT_INP_FREE,                 			/* input */
		E_CONVERT_INT_ST_NULL,							/* new state */
        (FSM_ACTION)CACONVERT_EmptyEntry),				/* action */

    E(  E_CONVERT_INT_ST_CONVERTING,    				/* 12 state */
        E_CONVERT_INP_CANCEL,				   			/* input */
		E_CONVERT_INT_ST_CONV_CANCELLING,				/* new state */
        (FSM_ACTION)CACONVERT_CancellingConversion),	/* action */

	E(  E_CONVERT_INT_ST_CONV_CANCELLING,  				/* 13 state */
        E_CONVERT_INP_COMPLETE,                 		/* input */
		E_CONVERT_INT_ST_CONV_NOT_REQUIRED,				/* new state */
        (FSM_ACTION)CACONVERT_ConversionCompleted),		/* action */

	E(  E_CONVERT_INT_ST_CONV_CANCELLING,  				/* 14 state */
        E_CONVERT_INP_STOPPED,					 		/* input */
		E_CONVERT_INT_ST_RETRY,							/* new state */
        (FSM_ACTION)CACONVERT_RetryRequired),			/* action */

    E(  E_CONVERT_INT_ST_CONVERTING,    				/* 15 state */
        E_CONVERT_INP_STOP,					   			/* input */
		E_CONVERT_INT_ST_STOPPING,						/* new state */
        (FSM_ACTION)CACONVERT_Stopping),				/* action */

	E(  E_CONVERT_INT_ST_CONV_REQUIRED,                	/* 16 state */
        E_CONVERT_INP_STOP,                 			/* input */
		E_CONVERT_INT_ST_CONV_NOT_REQUIRED,				/* new state */
        (FSM_ACTION)CACONVERT_ConversionNotRequired),	/* action */

	E(  E_CONVERT_INT_ST_RETRY,		                	/* 17 state */
        E_CONVERT_INP_STOP,                 			/* input */
		E_CONVERT_INT_ST_CONV_NOT_REQUIRED,				/* new state */
        (FSM_ACTION)CACONVERT_ConversionNotRequired),	/* action */

	E(  E_CONVERT_INT_ST_CONV_CANCELLING,              	/* 18 state */
        E_CONVERT_INP_STOP,                 			/* input */
		E_CONVERT_INT_ST_STOPPING,						/* new state */
        (FSM_ACTION)XNULL),								/* action */

	E(  E_CONVERT_INT_ST_CONVERTING,    				/* 19 state */
        E_CONVERT_INP_COMPLETE,                			/* input */
		E_CONVERT_INT_ST_CONV_NOT_REQUIRED,				/* new state */
        (FSM_ACTION)CACONVERT_ConversionCompleted),		/* action */

	E(  E_CONVERT_INT_ST_STOPPING,	    				/* 20 state */
        E_CONVERT_INP_COMPLETE,                			/* input */
		E_CONVERT_INT_ST_CONV_NOT_REQUIRED,				/* new state */
        (FSM_ACTION)CACONVERT_ConversionCompleted),		/* action */

	E(  E_CONVERT_INT_ST_STOPPING,	    				/* 21 state */
        E_CONVERT_INP_STOPPED,                			/* input */
		E_CONVERT_INT_ST_CONV_NOT_REQUIRED,				/* new state */
        (FSM_ACTION)CACONVERT_ConversionNotRequired),	/* action */

	E(  E_CONVERT_INT_ST_CONV_NOT_REQUIRED,    			/* 22 state */
        E_CONVERT_INP_FREE,                 			/* input */
		E_CONVERT_INT_ST_NULL,							/* new state */
        (FSM_ACTION)CACONVERT_EmptyEntry),				/* action */

	E(  E_CONVERT_INT_ST_CONV_CANCELLING,              	/* 23 state */
        E_CONVERT_INP_FAIL,			           			/* input */
		E_CONVERT_INT_ST_RETRY,							/* new state */
        (FSM_ACTION)CACONVERT_RetryRequired),			/* action */

	E(  E_CONVERT_INT_ST_STOPPING,	    				/* 24 state */
        E_CONVERT_INP_FAIL,			           			/* input */
		E_CONVERT_INT_ST_CONV_NOT_REQUIRED,				/* new state */
        (FSM_ACTION)CACONVERT_ConversionNotRequired),	/* action */

};

/* catalog handle of events that awaiting for conversion*/
static XCATHANDLE CAConvert_handle;

/* Stores the programs are being converted now */
static CACONVERT_INFO Conversions[MAX_CONVERSIONS];

/* Active or not refreshing of the conversions array */
static XBOOL RefreshIsActive;

static XBOOL Terminating;

static XBOOL CAConvertIsEnabled = XFALSE;

/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/

/*===========================================================================*/
PUBFUNC XSTATUS CACONVERT_Init(void)
{
	XDEBUG_DEFINE_FUNC(CACONVERT_Init)

  	XSTATUS	stat = X_OK;

  	FSM_INIT	init; /* FSM initialization structure */
  	int		i = 0;

	XDEBUG_APIENTER_0(0u, "started");

	CAConvert_handle = XCATHANDLE_ILLEGAL;

	RefreshIsActive = XFALSE;

	Terminating = XFALSE;

  	/* initialize fields to null values */
  	memset(Conversions, 0, sizeof(CACONVERT_INFO) * MAX_CONVERSIONS);

	for (i=0; i<MAX_CONVERSIONS; i++) {
  		/* create an associated finite state machine per item */
		if(Conversions[i].fsm != 0){
					FSM_Term( Conversions[ i ].fsm );

			Conversions[i].fsm  = 0;

			}
  		memset( &init, 0, sizeof(FSM_INIT));

  		init.num_entries  = XELEMENTS(ConvertEntries);
  		init.entries      = ConvertEntries;
  		init.data		  = (void *)(&(Conversions[i]));
  		strcpy((char *)init.name, "");

		Conversions[i].prog_id = XPROGRAM_ID_ILLEGAL;

		Conversions[i].fsm = FSM_Init(&init);

		/* Initialize fsm timer */
		Conversions[i].convert_timer.timer_proc = CACONVERT_TimerHandler;
		Conversions[i].convert_timer.userdata = (void *)(&(Conversions[i]));
  	}

	XDEBUG_APIEXIT_1(0u, "Finished with status = %d", (XLONG)stat);

	CAConvertIsEnabled = XFALSE;

	return stat;
}

/*===========================================================================*/
PUBFUNC XSTATUS CACONVERT_Term(void)
{
	XDEBUG_DEFINE_FUNC(CACONVERT_Term)

  	XSTATUS	stat = X_OK;
	XSTATUS lock_stat = X_ERROR;
	XULONG i = 0;
	XBOOL conversions_finished = XTRUE;
    XULONG          ticksPerSec=0;

	XDEBUG_APIENTER_0(0u, "started");

	if (stat == X_OK)
	{
        lock_stat = CACONVERT_Lock ();
		stat = lock_stat;
	}

	Terminating = XTRUE;

	for(i = 0 ; i<MAX_CONVERSIONS; i++)
	{
		if(!CACONVERT_IsEmpty(&(Conversions[i])))
		{
			conversions_finished = XFALSE;
			/* if conversions is active then we make cancel */
			stat = CACONVERT_HandleFSMInput(&(Conversions[i]),E_CONVERT_INP_CANCEL, XFALSE);
			/* in other cases entry should be freed */
			if(stat == X_OK)
			{
				stat = CACONVERT_SetEmpty(&(Conversions[i]));
			}
		}
	}
	/* unlock the record module data */
	if (lock_stat == X_OK)
	{
        lock_stat = CACONVERT_Unlock ();
	}

	if(stat == X_OK)
	{
		stat = lock_stat;
	}

	while(!conversions_finished)
	{
		
	    ticksPerSec = X_NDS_OS_Time_Tick_Per_Sec();
		XDEBUG_EXTAFTER_1(0u, "X_NDS_OS_Time_Tick_Per_Sec, ticks per second = %d", ticksPerSec);

		XDEBUG_EXTBEFORE_1(0u, "X_NDS_OS_Time_Delay, delay = %d", (unsigned long)(0.1 * ticksPerSec));
		X_NDS_OS_Time_Delay((unsigned long)(0.1 * ticksPerSec));
		XDEBUG_EXTAFTER_0(0u, "X_NDS_OS_Time_Delay");

		conversions_finished = XTRUE;
		for(i = 0; i<MAX_CONVERSIONS; i++)
		{
			if(!CACONVERT_IsEmpty(&(Conversions[i])))
			{
				conversions_finished = XFALSE;
			}
		}
	}

	for( i = 0; i < MAX_CONVERSIONS; i++ )
	{
		if( 0 == Conversions[ i ].fsm )
			continue;

		FSM_Term( Conversions[ i ].fsm );
		Conversions[ i ].fsm = 0;
	}

	Terminating = XFALSE;

	XDEBUG_APIEXIT_1(0u, "Finished with status = %d", (XLONG)stat);

	return stat;
}

/*===========================================================================*/
PUBFUNC XSTATUS CACONVERT_EnterMode(XSYSTEM_MODE_BITMASK mode,
									XSYSTEM_MODE_ACTION action,
									XINIT_CHANGE_MODE_CALLBACK cb_func,
									XULONG compTag)
{
	XDEBUG_DEFINE_FUNC(CACONVERT_EnterMode)

	XSTATUS stat = XSTATUS_OK;

	if ((mode & (E_XMODE_PVR|E_XMODE_PDL))==0) 
	{
		if (action == E_XMODE_ACTION_RUN) 
		{
			stat = CACONVERT_Disable();
			XERR_GO(stat == XSTATUS_OK);
		}
	} 
	else /* one of the modes requiring XQuota is ON */
	{
		if (action == E_XMODE_ACTION_RUN) 
		{
			stat = CACONVERT_Enable();
			XERR_GO(stat == XSTATUS_OK);
		}
	}

XDEBUG_EXIT_POINT;

	XDEBUG_LOW_REPORT_3(0u, "mode requested = %d, action = %d, stat = %d", mode, action, stat);
	return stat;
}

/*===========================================================================*/
PUBFUNC XSTATUS CACONVERT_StopDeviceActivity(XDEVMAN_LOGICAL_DEVICE_HANDLE hDevice,
											 XSTOP_DEVICE_REASON reason,
											 XINIT_STOP_DEVICE_CALLBACK cb_func,
											 XULONG compTag)
{
	/*Currently we do not check disk related to the conversions, 
	because this module is used only in DirecTV project with only one disk*/

	return CACONVERT_Disable();
}

/*===========================================================================*/
PUBFUNC XSTATUS CACONVERT_Notify(_in_ E_PSC_EVENT event,
								 _in_ PSC_EVENT_DATA * pEventData)
{
	XDEBUG_DEFINE_FUNC(CACONVERT_Notify)

  	XSTATUS	stat = X_OK;
	XSTATUS lock_stat = X_ERROR;
	XMSG msg;

	XDEBUG_HIGH_REPORT_1(0u, "Event = %d", event);

	/* lock the record module data */
	if (stat == X_OK)
	{
        lock_stat = CACONVERT_Lock ();
		stat = lock_stat;
	}

	if (stat == X_OK)
	{
		/* pass notification to the appropriate function according to type of change */
		switch (event)
		{
			case E_PSC_EVENT_CATALOG_PROP_CHANGED:
				switch ((pEventData->catalog_data).prop_num) {
	   				/* handle only the relevant property changes */
					case E_XCATALOG_PROP_PED:
					case E_XCATALOG_PROP_PURCHASE_PACKET_VALID:
						stat = CACONVERT_Refresh();
						break;
					default:
						break;
				} /* switch */
				break;
			case E_PSC_EVENT_RECORD_STARTED:
			case E_PSC_EVENT_PLAY_STARTED:
				if((pEventData->play_record_data).prog_id != XPROGRAM_ID_ILLEGAL)
				{
					stat = CACONVERT_HandleStart((pEventData->play_record_data).prog_id);
				}
				else
				{
					XDEBUG_ERROR_0(0u, "Illegal prog_id at record start!");
				}
				break;
			case E_PSC_EVENT_RECORD_ENDED:
			case E_PSC_EVENT_RB_SAVED:
			case E_PSC_EVENT_PLAY_ENDED:
				if((pEventData->play_record_data).prog_id != XPROGRAM_ID_ILLEGAL)
				{
					msg.type = E_CACONVERT_MSG_TYPE_HANDLE_END;
					msg.CACONVERT_MSG_PROGRAM_ID =(pEventData->play_record_data).prog_id;
					stat = CACONVERT_SendMessage (&msg);
				}
				else
				{
					XDEBUG_ERROR_0(0u, "Illegal prog_id at record start!");
				}
				break;
			default:
				break;
  		} /* switch */
	}

	/* unlock the record module data */
	if (lock_stat == X_OK)
	{
        lock_stat = CACONVERT_Unlock ();
	}

	if(stat == X_OK)
	{
		stat = lock_stat;
	}

	XDEBUG_HIGH_REPORT_1(0u, "Finished with status = %d", (XLONG)stat);

	return stat;
}

/*===========================================================================*/
PUBFUNC XSTATUS CACONVERT_ReceiveMessage(_in_ XMSG *msg)
{
	XDEBUG_DEFINE_FUNC(CACONVERT_ReceiveMessage)

  	XSTATUS	stat = X_OK;
	XSTATUS lock_stat = X_ERROR;
	CACONVERT_INFO* info = NULL;

	XDEBUG_APIENTER_1(0u, "Message type = %d", msg->type);

	if (stat == X_OK) {
        lock_stat = CACONVERT_Lock ();
		stat = lock_stat;
	}

	/* message type that does not have event in conversions array so CACONVERT_INFO cann`t be retrieved for it */
	if(stat == X_OK && msg->type == E_CACONVERT_MSG_TYPE_HANDLE_END)
	{
		stat = CACONVERT_HandleEnd(msg->CACONVERT_MSG_PROGRAM_ID);
	}
	else if(stat == X_OK)
	{
		/* locate the object related to the messasge */
        stat = CACONVERT_FindByProgID(msg->CACONVERT_MSG_PROGRAM_ID, &info);
		if (stat == X_OK) {
		/* dispatch message to the appropriate message according to the msg type */
  			switch (msg -> type) {
				case E_CACONVERT_MSG_TYPE_FSM:
					if((msg->CACONVERT_MSG_FSM_INPUT >= E_CONVERT_INP_NULL) && 
						(msg->CACONVERT_MSG_FSM_INPUT < E_CONVERT_INP_LAST))
					{
						stat = CACONVERT_HandleFSMInput (info, (E_CONVERT_INP)(msg->CACONVERT_MSG_FSM_INPUT), XFALSE);
					}
					break;
				case E_CACONVERT_MSG_TYPE_RIGHT_CHECK:
					stat = CACONVERT_OnConversionRightCheck(info,
						(XMW_CA_REQUEST_CONVERSION_RESPONSE)(msg->CACONVERT_MSG_CONVERSION_RESPONSE));
					break;
				case E_CACONVERT_MSG_TYPE_STOPPED:
					stat = CACONVERT_OnEvent(info, E_CONVERT_INP_STOPPED);
					break;
				case E_CACONVERT_MSG_TYPE_FAILED:
					stat = CACONVERT_OnEvent(info, E_CONVERT_INP_FAIL);
					break;
				case E_CACONVERT_MSG_TYPE_COMPLETED:
					stat = CACONVERT_OnEvent(info, E_CONVERT_INP_COMPLETE);
					break;
				case E_CACONVERT_MSG_TYPE_FATAL:
					stat = CACONVERT_OnEvent(info, E_CONVERT_INP_FATAL);
					break;
				default:
					XDEBUG_ASSERT_ZERO ("Unknown message type");
					break;
  			}
		}
	}

	if(stat == CACONVERT_ERR_NO_MATCH)
	{
		XDEBUG_ERROR_1(0u, "prog %d not in conversions array", msg->CACONVERT_MSG_PROGRAM_ID);
		stat = X_OK;
	}

	/* unlock the record module data */
	if (lock_stat == X_OK) {
        lock_stat = CACONVERT_Unlock ();
	}

	XDEBUG_APIEXIT_1(0u, "Finished with status = %d", (XLONG)stat);

	return stat;
}

/*===========================================================================*/
void X48_Notify_CA_Request (_in_ XMW_CA_REQUEST_RESPONSE *pResponse,
							_in_ XULONG request_tag)
{
	XDEBUG_DEFINE_FUNC(X48_Notify_CA_Request )

	XSTATUS stat = X_OK;
	XPROGRAM_ID prog_id = XPROGRAM_ID_ILLEGAL;
	XMSG msg;

	XDEBUG_EAPIENTER_3(0u,"Response type = %d, response status = %d,  request tag = %d", 
		pResponse->type, pResponse->request_status, request_tag);

	if(stat == X_OK)
	{
		stat = CACONVERT_GetProgramIdFromTag(request_tag, &prog_id);
	}

	if(stat == X_OK)
	{
		if(pResponse->request_status != X_OK)
		{
/*			stat = X_ERROR;*/
		}
	}

	if(stat == X_OK)
	{
		switch(pResponse->type)
		{
		case E_XMW_CA_REQUEST_TYPE_CONVERSION:
		  	msg.type = E_CACONVERT_MSG_TYPE_RIGHT_CHECK;
			msg.CACONVERT_MSG_PROGRAM_ID =prog_id;
			msg.CACONVERT_MSG_CONVERSION_RESPONSE = (XULONG)(pResponse->ca_req_resp.conversion_response);
			stat = CACONVERT_SendMessage (&msg);
			break;
		case E_XMW_CA_REQUEST_TYPE_CLOSE_SLOT:
			break;
		default:
			XDEBUG_ASSERT_ZERO("Unknown response type!");
			break;
		}
	}

	/* Added to check that we always get proper data from Core */
	XDEBUG_ASSERT(stat == X_OK);

	XDEBUG_EAPIEXIT_1(0u, "Finished with status = %d", stat);
}

/*===========================================================================*/
PUBFUNC XSTATUS CACONVERT_SetConversionRequired(XPROGRAM_ID prog_id,
												XBOOL conversion_required)
{
	XDEBUG_DEFINE_FUNC(CACONVERT_SetConversionRequired)

	XSTATUS stat = X_OK;
	XSTATUS lock_stat = X_ERROR;
	XSTATUS handle_stat = X_ERROR;
	XCATHANDLE cat_handle = XCATHANDLE_ILLEGAL;
	XPROGHANDLE prog_handle = XPROGHANDLE_ILLEGAL;
	XBOOL isConverting = XFALSE;

	XDEBUG_APIENTER_2(0u, "Program id = %d, Conversion is required = %d", prog_id, conversion_required);

	if(stat == X_OK)
	{
		stat = CACONVERT_ProgramIsConverting(prog_id, &isConverting);
	}

	if((stat == X_OK)&&(isConverting))
	{
		stat = CACONVERT_ERR_WAIT_STOP_CONVERSION;
	}

	if(stat == X_OK)
	{
		stat = CATALOG_GetHandle(&cat_handle);
	}
	/* lock because accessing to some properties of the catalog */
	if(stat == X_OK)
	{
		lock_stat = XCATALOG_Lock(cat_handle);
		stat = lock_stat;
	}

	if(stat == X_OK)
	{
		handle_stat = XCATALOG_FindById(cat_handle, &prog_handle, prog_id);
		stat = handle_stat;
	}

	if(stat == X_OK)
	{
		if(conversion_required)
		{
			stat = XCATALOG_SetPropNumber(cat_handle, prog_handle, E_XCATALOG_PROP_PECM_STATE,
				(XUCHAR)E_CONVERT_INT_ST_CONV_REQUIRED);
		}
		else
		{
			stat = XCATALOG_SetPropNumber(cat_handle, prog_handle, E_XCATALOG_PROP_PECM_STATE,
				(XUCHAR)E_CONVERT_INT_ST_CONV_NOT_REQUIRED);
		}
	}

	if(handle_stat == X_OK)
	{
		handle_stat = XCATALOG_FreeProgramHandle(cat_handle, prog_handle);
	}

	if(stat == X_OK)
	{
		stat = handle_stat;
	}

	if(lock_stat == X_OK)
	{
		lock_stat = XCATALOG_Unlock(cat_handle);
	}

	if(stat == X_OK)
	{
		stat = lock_stat;
	}

	if(stat == X_OK)
	{
		stat = CACONVERT_Refresh();
	}

	XDEBUG_APIEXIT_1(0u, "Finished with status = %d", (XLONG)stat);

	return stat;
}

/*===========================================================================*/
PUBFUNC XSTATUS CACONVERT_GetConversionRequired(XCATHANDLE cat_handle,
												XPROGHANDLE prog_handle,
												XBOOL* pConversion_required)
{
	XDEBUG_DEFINE_FUNC(CACONVERT_GetConversionRequired)
	XSTATUS stat = X_OK;
	XUCHAR state = 0;

	XDEBUG_APIENTER_2(0u, "Catalog handle = 0x%x, Program handle = %d", cat_handle, prog_handle);

	*pConversion_required = XFALSE;

	if(stat == X_OK)
	{
		stat = XCATALOG_GetPropU8(cat_handle, prog_handle, E_XCATALOG_PROP_PECM_STATE, &state);
	}

	if(stat == X_OK)
	{
		switch((E_CONVERT_INT_ST)(state))
		{
			/* if there is coversio required, retry or converting now flag, then return true */
			case E_CONVERT_INT_ST_CONV_REQUIRED:
			case E_CONVERT_INT_ST_RETRY:
			case E_CONVERT_INT_ST_CONVERTING:
				*pConversion_required = XTRUE;
				break;
			/* otherwise - false */
			case E_CONVERT_INT_ST_NULL:
			case E_CONVERT_INT_ST_CONV_NOT_REQUIRED:
				*pConversion_required = XFALSE;
				break;
			default:
				XDEBUG_ASSERT_ZERO("Unknown PECM state!");
				break;
		}
	}

	XDEBUG_APIEXIT_2(0u, "Finished with status = %d, Conversion is required = %d", (XLONG)stat, *pConversion_required);

	return stat;
}

/*===========================================================================*/
PUBFUNC XSTATUS CACONVERT_ProgramIsConverting(XPROGRAM_ID prog_id,
											  XBOOL* pIsConverting)
{
	XDEBUG_DEFINE_FUNC(CACONVERT_ProgramIsConverting)

	XSTATUS stat = X_OK;
	XSTATUS lock_stat = X_ERROR;
	XSTATUS handle_stat = X_ERROR;
	XCATHANDLE cat_handle = XCATHANDLE_ILLEGAL;
	XPROGHANDLE prog_handle = XPROGHANDLE_ILLEGAL;
	XUCHAR state = 0;

	XDEBUG_APIENTER_1(0u, "Program id = %d", prog_id);

	*pIsConverting = XFALSE;

	if(stat == X_OK)
	{
		stat = CATALOG_GetHandle(&cat_handle);
	}
	/* lock because accessing to some properties of the catalog */
	if(stat == X_OK)
	{
		lock_stat = XCATALOG_Lock(cat_handle);
		stat = lock_stat;
	}

	if(stat == X_OK)
	{
		handle_stat = XCATALOG_FindById(cat_handle, &prog_handle, prog_id);
		stat = handle_stat;
	}

	if(stat == X_OK)
	{
		stat = XCATALOG_GetPropU8(cat_handle, prog_handle, E_XCATALOG_PROP_PECM_STATE, &state);
	}

	if(stat == X_OK)
	{
		if((E_CONVERT_INT_ST)state == E_CONVERT_INT_ST_CONVERTING)
		{
			*pIsConverting = XTRUE;
		}
		else
		{
			*pIsConverting = XFALSE;
		}
	}

	if(handle_stat == X_OK)
	{
		handle_stat = XCATALOG_FreeProgramHandle(cat_handle, prog_handle);
	}

	if(stat == X_OK)
	{
		stat = handle_stat;
	}

	if(lock_stat == X_OK)
	{
		lock_stat = XCATALOG_Unlock(cat_handle);
	}

	if(stat == X_OK)
	{
		stat = lock_stat;
	}

	XDEBUG_APIEXIT_2(0u, "Finished with status = %d, Is converting = %d", (XLONG)stat, *pIsConverting);

	return stat;

}

/*===========================================================================*/
PUBFUNC XSTATUS CACONVERT_StopConversion(XPROGRAM_ID prog_id)
{
	XDEBUG_DEFINE_FUNC(CACONVERT_StopConversion)

	XSTATUS stat = X_OK;
	XSTATUS lock_stat = X_ERROR;
	CACONVERT_INFO* pInfo = NULL;

	XDEBUG_APIENTER_1(0u, "Program id = %d", prog_id);

	if(stat == X_OK)
	{
		lock_stat = CACONVERT_Lock();
		stat = lock_stat;
	}
	if(stat == X_OK)
	{
		stat = CACONVERT_FindByProgID(prog_id, &pInfo);
	}

	if(stat == X_OK)
	{
		stat = CACONVERT_HandleFSMInput(pInfo, E_CONVERT_INP_STOP, XTRUE);
	}

	if(lock_stat == X_OK)
	{
		lock_stat = CACONVERT_Unlock();
	}

	if(stat == X_OK)
	{
		stat = lock_stat;
	}

	XDEBUG_APIEXIT_1(0u, "Finished with status = %d", (XLONG)stat);

	return stat;
}

/*===========================================================================*/
PUBFUNC XSTATUS CACONVERT_IsScheduled(XPROGRAM_ID prog_id, XBOOL* pIsScheduled)
{
	XDEBUG_DEFINE_FUNC(CACONVERT_IsScheduled)

  	XSTATUS	stat = X_OK;
	XSTATUS lock_stat = X_ERROR;
	XCATHANDLE cat_handle = XCATHANDLE_ILLEGAL;

	XULONG j = 0;

	XDEBUG_APIENTER_1(0u, "Program id = %d", prog_id);

	*pIsScheduled = XFALSE;

	//Check if CaConvert module is running already
	if(stat == X_OK)
	{
		stat = CACONVERT_GetHandle(&cat_handle);
	}

	if(stat == X_OK)
	{
		lock_stat = CACONVERT_Lock();
		stat = lock_stat;
	}
	for(j = 0; j<MAX_CONVERSIONS && stat==X_OK; j++)
	{
		if(Conversions[j].prog_id == prog_id)
		{
			*pIsScheduled = XTRUE;
		}
	}

	if(lock_stat == X_OK)
	{
		lock_stat = CACONVERT_Unlock();
	}

	if(stat == X_OK)
	{
		stat = lock_stat;
	}

	//if module is not running, then no programs yet scheduled to CA conversion
	if(stat == E_CATALOG_NULL_POINTER)
	{
		*pIsScheduled = XFALSE;
		stat = X_OK;
	}

	XDEBUG_APIEXIT_2(0u, "Finished with status = %d, Is scheduled = %d", (XLONG)stat, *pIsScheduled);

	return stat;
}

/*===========================================================================*/
PUBFUNC XBOOL CACONVERT_ConversionIsActive(void)
{
	XDEBUG_DEFINE_FUNC(CACONVERT_ConversionIsActive)

  	XSTATUS	stat = X_OK;
	XSTATUS lock_stat = X_ERROR;
	XULONG i = 0;
	XBOOL isActive = XFALSE;
	XBOOL isConverting = XFALSE;

	XDEBUG_APIENTER_0(0u, "started");

	if(stat == X_OK)
	{
		lock_stat = CACONVERT_Lock();
		stat = lock_stat;
	}

	for(i=0; i<MAX_CONVERSIONS && stat==X_OK; i++)
	{
		if(!CACONVERT_IsEmpty(&(Conversions[i])))
		{
			stat = CACONVERT_ProgramIsConverting(Conversions[i].prog_id, &isConverting);

			if((stat == X_OK)&&(isConverting))
			{
				isActive = XTRUE;
				break;
			}
		}
	}

	if(lock_stat == X_OK)
	{
		lock_stat = CACONVERT_Unlock();
	}

	if(stat == X_OK)
	{
		stat = lock_stat;
	}

	XDEBUG_ASSERT(stat == X_OK);

	XDEBUG_APIEXIT_2(0u, "Finished with status = %d, Is Active = %d", (XLONG)stat, isActive);

	return isActive;
}

/*===========================================================================*/
PUBFUNC XSTATUS CACONVERT_Refresh(void)
{
	XDEBUG_DEFINE_FUNC(CACONVERT_Refresh)

  	XSTATUS	stat = X_OK;
	XSTATUS lock_stat = X_ERROR;
	XULONG i = 0;
	XPROGRAM_ID prog_id = XPROGRAM_ID_ILLEGAL;
	XBOOL isConverting = XFALSE;

	XDEBUG_APIENTER_0(0u, "started");

	if(stat == X_OK)
	{
		lock_stat = CACONVERT_Lock();
		stat = lock_stat;
	}

	RefreshIsActive = XTRUE;

	for(i = 0; i<MAX_CONVERSIONS && stat == X_OK; i++)
	{
		if(!CACONVERT_IsEmpty(&(Conversions[i])))
		{
			stat = CACONVERT_ProgramIsConverting(Conversions[i].prog_id, &isConverting);
		}

		if((stat == X_OK)&&(!isConverting))
		{
		stat = CACONVERT_SetEmpty(&(Conversions[i]));
	}

	}

	for(i = 0; i<MAX_CONVERSIONS && stat == X_OK; i++)
	{
		if(CACONVERT_IsEmpty(&(Conversions[i])))
		{
			stat = CACONVERT_FindNextToConvert(&prog_id);

			if(stat == X_OK)
			{
				if (prog_id == XPROGRAM_ID_ILLEGAL)
				{
					break;
				}
				stat = CACONVERT_SetToConvert(&(Conversions[i]), prog_id);
			}
		}

	}

	RefreshIsActive = XFALSE;

	if(lock_stat == X_OK)
	{
		lock_stat = CACONVERT_Unlock();
	}

	if(stat == X_OK)
	{
		stat = lock_stat;
	}

	XDEBUG_APIEXIT_1(0u, "Finished with status = %d", (XLONG)stat);

	return stat;
}

/*===========================================================================*/
/*  State transition functions */
/*===========================================================================*/

/*---------------------------------------------------------------------------*/
PRVFUNC void CACONVERT_RequestConversion(_in_out_ CACONVERT_INFO* pInfo)
/*!<
  \Description:		requests or sets a timer to request start of the conversion
  \Parameters:
      \- pInfo :	info about a conversion
  \Returns:
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(CACONVERT_RequestConversion)

	XSTATUS stat = X_OK;
	XSTATUS handle_stat = X_ERROR;
	XSTATUS cat_lock_stat = X_ERROR;
	XSTATUS lock_stat = X_ERROR;
	XCATHANDLE cat_handle = XCATHANDLE_ILLEGAL;
	XPROGHANDLE prog_handle = XPROGHANDLE_ILLEGAL;
	XTIME conversion_time = XTIME_NULL;
	XTIME now = XTIME_NULL;

	XDEBUG_ASSERT(pInfo);

	if(stat == X_OK)
	{
		lock_stat = CACONVERT_Lock();
		stat = lock_stat;
	}

	if(stat == X_OK)
	{
		stat = CACONVERT_GetHandle(&cat_handle);
	}
	/* lock because accessing to some properties of the catalog */
	if(stat == X_OK)
	{
		cat_lock_stat = XCATALOG_Lock(cat_handle);
		stat = cat_lock_stat;
	}

	if(stat == X_OK)
	{
		handle_stat = XCATALOG_FindById (cat_handle, &prog_handle, pInfo->prog_id);
		stat = handle_stat;
	}

	if(stat == X_OK)
	{
		conversion_time.milli = 0;
		stat = CACONVERT_GetConversionTime(cat_handle, prog_handle, &conversion_time);
	}

	if(stat == X_OK)
	{
		stat = TDATE_GetCurrent(&now);
	}

	if(stat == X_OK)
	{
		if (TDATE_Compare (conversion_time, now) <= 0)
		{
			XDEBUG_HIGH_REPORT_0(0u, "Convert now!");
			stat = CACONVERT_HandleFSMInput (pInfo, E_CONVERT_INP_CHECK, XTRUE);
		}
		else
		{
			XDEBUG_HIGH_REPORT_0(0u, "Convert later");
			pInfo->next_input = E_CONVERT_INP_CHECK;
			pInfo->convert_timer.time = conversion_time;
			stat = ALARM_SetABS(&(pInfo->convert_timer));
		}
	}

	if(stat == XINFO_WARN_NO_MATCH)
	{
		XDEBUG_ERROR_1(0u, "The scheduled to PECM conversio event %d disappeared from catalog",
			pInfo->prog_id);
		stat = CACONVERT_HandleFSMInput (pInfo, E_CONVERT_INP_CANCEL, XTRUE);
	}

	if(handle_stat == X_OK)
	{
		handle_stat = XCATALOG_FreeProgramHandle(cat_handle, prog_handle);
		if(stat == X_OK)
		{
			stat = handle_stat;
		}
	}

	if(cat_lock_stat == X_OK)
	{
		cat_lock_stat = XCATALOG_Unlock(cat_handle);
	}

	if(stat == X_OK)
	{
		stat = cat_lock_stat;
	}

	if(lock_stat == X_OK)
	{
		lock_stat = CACONVERT_Unlock();
	}

	if(stat == X_OK)
	{
		stat = lock_stat;
	}

	XDEBUG_ASSERT(stat == X_OK);

	return;
}

/*---------------------------------------------------------------------------*/
PRVFUNC void CACONVERT_WaitPermission(_in_out_ CACONVERT_INFO* pInfo)
/*!<
  \Description:		Sets event`s state as converting.
  \Parameters:
      \- pInfo :	info about a conversion
  \Returns:
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(CACONVERT_WaitPermission)

  	XSTATUS	stat = X_OK;
	XSTATUS handle_stat = X_ERROR;
	XSTATUS cat_lock_stat = X_ERROR;
	XSTATUS lock_stat = X_ERROR;
	XCATHANDLE cat_handle = XCATHANDLE_ILLEGAL;
	XPROGHANDLE prog_handle = XPROGHANDLE_ILLEGAL;

	XDEBUG_ASSERT(pInfo);


	if(stat == X_OK)
	{
		lock_stat = CACONVERT_Lock();
		stat = lock_stat;
	}

	if(stat == X_OK)
	{
		stat = CATALOG_GetHandle(&cat_handle);
	}
	/* lock because accessing to some properties of the catalog */
	if(stat == X_OK)
	{
		cat_lock_stat = XCATALOG_Lock(cat_handle);
		stat = cat_lock_stat;
	}

	XDEBUG_ASSERT_ZERO("If this line reached - the following lines should be replaced by XDEVMAN API calls");

/*	if(stat == X_OK)
	{
        stat = DISKMON_SetDiskPower (XTRUE);
	}

    for robustness wait for power on in any case - the wait should return immediately and its better then fail later 
    if (stat == X_OK)
	{
        stat = DISKMON_WaitDiskPower (XTRUE);  wait for disk power 
	}
*/
	if(stat == X_OK)
	{
		handle_stat = XCATALOG_FindById (cat_handle, &prog_handle, pInfo->prog_id);
		stat = handle_stat;
	}

	if(stat == X_OK)
	{
		stat = CATALOG_SetPropNumberInternal(cat_handle, prog_handle, E_XCATALOG_PROP_PECM_STATE, (XUCHAR)E_CONVERT_INT_ST_CONVERTING, XTRUE);
	}

	if(stat == X_OK)
	{
		stat = CACONVERT_CA_Request(cat_handle, prog_handle, E_XMW_CA_REQUEST_TYPE_CONVERSION);
	}

	if(handle_stat == X_OK)
	{
		handle_stat = XCATALOG_FreeProgramHandle(cat_handle, prog_handle);
	}

	if(stat == X_OK)
	{
		stat = handle_stat;
	}

	if(cat_lock_stat == X_OK)
	{
		cat_lock_stat = XCATALOG_Unlock(cat_handle);
	}

	if(stat == X_OK)
	{
		stat = cat_lock_stat;
	}

	if(lock_stat == X_OK)
	{
		lock_stat = CACONVERT_Unlock();
	}

	if(stat == X_OK)
	{
		stat = lock_stat;
	}

	XDEBUG_ASSERT(stat == X_OK);

	return;
}

/*---------------------------------------------------------------------------*/
PRVFUNC void CACONVERT_CancellingChecking(_in_out_ CACONVERT_INFO* pInfo)
/*!<
  \Description:		Cancels checking in verifier
  \Parameters:
      \- pInfo :	info about a conversion
  \Returns:
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(CACONVERT_CancellingChecking)

  	XSTATUS	stat = X_OK;
	XSTATUS lock_stat = X_ERROR;
	XULONG request_tag = 0;

	XDEBUG_ASSERT(pInfo);

	if(stat == X_OK)
	{
		lock_stat = CACONVERT_Lock();
		stat = lock_stat;
	}
	if(stat == X_OK)
	{
		stat = CACONVERT_GetRequestTag(pInfo->prog_id, &request_tag);
	}

	if(stat == X_OK)
	{
		XDEBUG_EXTBEFORE_1(0u, "XMW_CA_CancelRequest, request_tag = %d", request_tag);
		stat = XMW_CA_CancelRequest (request_tag);
		XDEBUG_EXTAFTER_1(0u, "XMW_CA_CancelRequest, status = %d", stat);
	}

	if(stat == X_OK)
	{
		CACONVERT_RetryRequired(pInfo);
	}

	if(lock_stat == X_OK)
	{
		lock_stat = CACONVERT_Unlock();
	}

	if(stat == X_OK)
	{
		stat = lock_stat;
	}

	XDEBUG_ASSERT(stat == X_OK);
	return;
}

/*---------------------------------------------------------------------------*/
PRVFUNC void CACONVERT_StoppingChecking(_in_out_ CACONVERT_INFO* pInfo)
/*!<
  \Description:		Cancels checking in verifier.
					Conversion is not required in the future
  \Parameters:
      \- pInfo :	info about a conversion
  \Returns:
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(CACONVERT_StoppingChecking)

  	XSTATUS	stat = X_OK;
	XSTATUS lock_stat = X_ERROR;
	XULONG request_tag = 0;

	XDEBUG_ASSERT(pInfo);

	if(stat == X_OK)
	{
		lock_stat = CACONVERT_Lock();
		stat = lock_stat;
	}
	if(stat == X_OK)
	{
		stat = CACONVERT_GetRequestTag(pInfo->prog_id, &request_tag);
	}

	if(stat == X_OK)
	{
		XDEBUG_EXTBEFORE_1(0u, "XMW_CA_CancelRequest, request_tag = %d", request_tag);
		stat = XMW_CA_CancelRequest (request_tag);
		XDEBUG_EXTAFTER_1(0u, "XMW_CA_CancelRequest, status = %d", stat);
	}

	if(stat == X_OK)
	{
		CACONVERT_ConversionNotRequired(pInfo);
	}

	if(lock_stat == X_OK)
	{
		lock_stat = CACONVERT_Unlock();
	}

	if(stat == X_OK)
	{
		stat = lock_stat;
	}

	XDEBUG_ASSERT(stat == X_OK);
	return;
}

/*---------------------------------------------------------------------------*/
PRVFUNC void CACONVERT_WaitConverting(_in_out_ CACONVERT_INFO* pInfo)
/*!<
  \Description:		Starts converting of an event
  \Parameters:
      \- pInfo :	info about a conversion
  \Returns:
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(CACONVERT_WaitConverting)

  	XSTATUS	stat = X_OK;
	XSTATUS lock_stat = X_ERROR;

	XDEBUG_ASSERT(pInfo);

	if(stat == X_OK)
	{
		lock_stat = CACONVERT_Lock();
		stat = lock_stat;
	}

	if(stat == X_OK)
	{
		stat = CACONVERT_StartConversionInternal(pInfo);
	}

	if(lock_stat == X_OK)
	{
		lock_stat = CACONVERT_Unlock();
	}

	if(stat == X_OK)
	{
		stat = lock_stat;
	}
	XDEBUG_ASSERT(stat == X_OK);
	return;
}

/*---------------------------------------------------------------------------*/
PRVFUNC void CACONVERT_CancellingConversion(_in_out_ CACONVERT_INFO* pInfo)
/*!<
  \Description:		Cancels conversion of an event
  \Parameters:
      \- pInfo :	info about a conversion
  \Returns:
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(CACONVERT_CancellingConversion)

  	XSTATUS	stat = X_OK;
	XSTATUS lock_stat = X_ERROR;

	XDEBUG_ASSERT(pInfo);

	if(stat == X_OK)
	{
		lock_stat = CACONVERT_Lock();
		stat = lock_stat;
	}

	if(stat == X_OK)
	{
		stat = CACONVERT_CancelConversionInternal(pInfo);
	}

	if(lock_stat == X_OK)
	{
		lock_stat = CACONVERT_Unlock();
	}

	if(stat == X_OK)
	{
		stat = lock_stat;
	}

	XDEBUG_ASSERT(stat == X_OK);
	return;
}

/*---------------------------------------------------------------------------*/
PRVFUNC void CACONVERT_RetryRequired(_in_out_ CACONVERT_INFO* pInfo)
/*!<
  \Description:		Sets an event as retry required.
  \Parameters:
      \- pInfo :	info about a conversion
  \Returns:
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(CACONVERT_RetryRequired)

  	XSTATUS	stat = X_OK;
	XSTATUS handle_stat = X_ERROR;
	XSTATUS lock_stat = X_ERROR;
	XSTATUS cat_lock_stat = X_ERROR;
	XCATHANDLE cat_handle = XCATHANDLE_ILLEGAL;
	XPROGHANDLE prog_handle = XPROGHANDLE_ILLEGAL;
	XTIME now = XTIME_NULL;

	XDEBUG_ASSERT(pInfo);

	if(stat == X_OK)
	{
		lock_stat = CACONVERT_Lock();
		stat = lock_stat;
	}

	if(stat == X_OK)
	{
		stat = CATALOG_GetHandle(&cat_handle);
	}
	/* lock because accessing to some properties of the catalog */
	if(stat == X_OK)
	{
		cat_lock_stat = XCATALOG_Lock(cat_handle);
		stat = cat_lock_stat;
	}

	if(stat == X_OK)
	{
		handle_stat = XCATALOG_FindById (cat_handle, &prog_handle, pInfo->prog_id);
		stat = handle_stat;
	}

	if(stat == X_OK)
	{
		stat = TDATE_GetCurrent(&now);
	}

	if(stat == X_OK)
	{
		now = TDATE_Add(now, RETRY_DURATION);
		stat = CATALOG_SetPropNumberInternal(cat_handle, prog_handle, E_XCATALOG_PROP_RETRY_TIME,
			(XULONG)(now.time), XTRUE);
	}

	if(stat == X_OK)
	{
		stat = CATALOG_SetPropNumberInternal(cat_handle, prog_handle, E_XCATALOG_PROP_PECM_STATE,
			(XUCHAR)E_CONVERT_INT_ST_RETRY,XTRUE);
	}

	if(handle_stat == X_OK)
	{
		handle_stat = XCATALOG_FreeProgramHandle(cat_handle, prog_handle);
	}

	if(stat == X_OK)
	{
		stat = handle_stat;
	}

	if(stat == X_OK)
	{
		stat = CACONVERT_HandleFSMInput(pInfo, E_CONVERT_INP_FREE,XTRUE);
	}

	if(cat_lock_stat == X_OK)
	{
		cat_lock_stat = XCATALOG_Unlock(cat_handle);
	}

	if(stat == X_OK)
	{
		stat = cat_lock_stat;
	}

	if(lock_stat == X_OK)
	{
		lock_stat = CACONVERT_Unlock();
	}

	if(stat == X_OK)
	{
		stat = lock_stat;
	}

	XDEBUG_ASSERT(stat == X_OK);
	return;
}

/*---------------------------------------------------------------------------*/
PRVFUNC void CACONVERT_Stopping(_in_out_ CACONVERT_INFO* pInfo)
/*!<
  \Description:		Stops conversion. Conversion is not required in the future
  \Parameters:
      \- pInfo :	info about a conversion
  \Returns:
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(CACONVERT_Stopping)

  	XSTATUS	stat = X_OK;
	XSTATUS lock_stat = X_ERROR;

	XDEBUG_ASSERT(pInfo);

	if(stat == X_OK)
	{
		lock_stat = CACONVERT_Lock();
		stat = lock_stat;
	}

	if(stat == X_OK)
	{
		stat = CACONVERT_StopConversionInternal(pInfo);
	}

	if(lock_stat == X_OK)
	{
		lock_stat = CACONVERT_Unlock();
	}

	if(stat == X_OK)
	{
		stat = lock_stat;
	}
	XDEBUG_ASSERT(stat == X_OK);
	return;
}

/*---------------------------------------------------------------------------*/
PRVFUNC void CACONVERT_ConversionCompleted(_in_out_ CACONVERT_INFO* pInfo)
/*!<
  \Description:		Conversion finished succesfully.
					Does changes for Expiry, Ppvman  modules
					Deletes slot in a smartcard if needed
  \Parameters:
      \- pInfo :	info about a conversion
  \Returns:
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(CACONVERT_ConversionCompleted)

	XSTATUS	stat = X_OK;
	XSTATUS lock_stat = X_ERROR;
	XSTATUS handle_stat = X_ERROR;
	XCATHANDLE cat_handle = XCATHANDLE_ILLEGAL;
	XPROGHANDLE prog_handle = XPROGHANDLE_ILLEGAL;
	XBOOL isMultipart = XFALSE;
	PPVMAN_ID ppvman_id = PPVMAN_ILLEGAL_ID;


	if(stat == X_OK)
	{
		stat = CATALOG_GetHandle(&cat_handle);
	}
	/* lock because accessing to some properties of the catalog */
	if(stat == X_OK)
	{
		lock_stat = XCATALOG_Lock(cat_handle);
		stat = lock_stat;
	}

	if(stat == X_OK)
	{
		handle_stat = XCATALOG_FindById (cat_handle, &prog_handle, pInfo->prog_id);
		stat = handle_stat;
	}

	//Set PED and MED property to illegal values
	if (stat == X_OK)
	{
		stat = CATALOG_SetPropNumberInternal(cat_handle, prog_handle, E_XCATALOG_PROP_MED,
			(XULONG)XCATALOG_EXP_DATE_DEFAULT, XFALSE );
	}
	if (stat == X_OK)
	{
		stat = CATALOG_SetPropNumberInternal(cat_handle, prog_handle, E_XCATALOG_PROP_PED,
			(XULONG)XCATALOG_EXP_DATE_DEFAULT, XFALSE );
	}

	//set Pip valid property to false
	if (stat == X_OK)
	{
		stat = CATALOG_SetPropBooleanInternal(cat_handle, prog_handle, E_XCATALOG_PROP_PURCHASE_PACKET_VALID,
			XFALSE, XFALSE);
	}

	if (stat == X_OK)
	{
		stat = XCATALOG_GetPropNumber(cat_handle, prog_handle, E_XCATALOG_PROP_PPVMAN_ID, &ppvman_id);
	}

	if(ppvman_id != PPVMAN_ILLEGAL_ID)
	{
		//delete event from smartcard if it is not multipart
		if (stat == X_OK)
		{
			stat = XCATALOG_GetPropBool(cat_handle, prog_handle, E_XCATALOG_PROP_MULTI_PART, &isMultipart);
		}

		if((stat == X_OK)&&(!isMultipart))
		{
			stat = CACONVERT_CA_Request(cat_handle, prog_handle, E_XMW_CA_REQUEST_TYPE_CLOSE_SLOT);
		}

		//delete event from PPVMAN db
		if (stat == X_OK)
		{
			stat = PSCCA_DeleteItem(cat_handle, prog_handle, XFALSE);
		}
	}

	if(handle_stat == X_OK)
	{
		handle_stat = XCATALOG_FreeProgramHandle(cat_handle, prog_handle);
	}

	if(stat == X_OK)
	{
		stat = handle_stat;
	}

	//Set event to "Conversion is not required" state and free CAConvert entry
	if(stat == X_OK)
	{
		CACONVERT_ConversionNotRequired(pInfo);
	}

	if(lock_stat == X_OK)
	{
		lock_stat = XCATALOG_Unlock(cat_handle);
	}

	if(stat == X_OK)
	{
		stat = lock_stat;
	}

}

/*---------------------------------------------------------------------------*/
PRVFUNC void CACONVERT_ConversionNotRequired(_in_out_ CACONVERT_INFO* pInfo)
/*!<
  \Description:		Conversion`s finish.
					Sets an event as conversion not required
  \Parameters:
      \- pInfo :	info about a conversion
  \Returns:
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(CACONVERT_ConversionNotRequired)

  	XSTATUS	stat = X_OK;
	XSTATUS lock_stat = X_ERROR;
	XSTATUS cat_lock_stat = X_ERROR;
	XSTATUS handle_stat = X_ERROR;
	XCATHANDLE cat_handle = XCATHANDLE_ILLEGAL;
	XPROGHANDLE prog_handle = XPROGHANDLE_ILLEGAL;

	XDEBUG_ASSERT(pInfo);

	if(stat == X_OK)
	{
		lock_stat = CACONVERT_Lock();
		stat = lock_stat;
	}

	if(stat == X_OK)
	{
		stat = CATALOG_GetHandle(&cat_handle);
	}
	/* lock because accessing to some properties of the catalog */
	if(stat == X_OK)
	{
		cat_lock_stat = XCATALOG_Lock(cat_handle);
		stat = cat_lock_stat;
	}


	if(stat == X_OK)
	{
		handle_stat = XCATALOG_FindById (cat_handle, &prog_handle, pInfo->prog_id);
		stat = handle_stat;
	}

	if(stat == X_OK)
	{
		stat = CATALOG_SetPropNumberInternal(cat_handle, prog_handle, E_XCATALOG_PROP_PECM_STATE,
			(XUCHAR)E_CONVERT_INT_ST_CONV_NOT_REQUIRED,XTRUE);
	}

	if(handle_stat == X_OK)
	{
		handle_stat = XCATALOG_FreeProgramHandle(cat_handle, prog_handle);
	}

	if(stat == X_OK)
	{
		stat = handle_stat;
	}

	if(stat == X_OK)
	{
		stat = CACONVERT_HandleFSMInput(pInfo, E_CONVERT_INP_FREE,XTRUE);
	}

	if(cat_lock_stat == X_OK)
	{
		cat_lock_stat = XCATALOG_Unlock(cat_handle);
	}

	if(stat == X_OK)
	{
		stat = cat_lock_stat;
	}

	if(lock_stat == X_OK)
	{
		lock_stat = CACONVERT_Unlock();
	}

	if(stat == X_OK)
	{
		stat = lock_stat;
	}

	XDEBUG_ASSERT(stat == X_OK);
	return;
}

/*---------------------------------------------------------------------------*/
PRVFUNC void CACONVERT_EmptyEntry(_in_out_ CACONVERT_INFO* pInfo)
/*!<
  \Description:		Frees conversion entry
  \Parameters:
      \- pInfo :	info about a conversion
  \Returns:
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(CACONVERT_EmptyEntry)
	XSTATUS stat = X_OK;
	XSTATUS lock_stat = X_ERROR;
	XPROGRAM_ID prog_id=XPROGRAM_ID_ILLEGAL;
	PSC_EVENT_DATA event_data;

	XDEBUG_ASSERT(pInfo);

	if(stat == X_OK)
	{
		lock_stat = CACONVERT_Lock();
		stat = lock_stat;
	}

	if(stat == X_OK)
	{
		event_data.play_record_data.xcon = XCONNECTION_INVALID;
		event_data.play_record_data.prog_id = pInfo->prog_id;
		ALARM_ClearABS (&(pInfo->convert_timer));
		pInfo->prog_id = XPROGRAM_ID_ILLEGAL;
		pInfo->next_input = E_CONVERT_INP_NULL;
		pInfo->context = 0;

		if(stat == X_OK)
		{
			stat = XTV_Notify(E_PSC_EVENT_CACONVERT_ENDED, &event_data);
		}

		/* should not search new events for conversion in cases of refreshing or terminating */
		if((stat == X_OK)&&(RefreshIsActive == XFALSE)&&(Terminating == XFALSE))
		{
			XDEBUG_ASSERT_ZERO("If this line reached - the following lines should be replaced by XDEVMAN API calls");

			/*In DiskPowerOffAllowed function is checked if no conversions at this moment
			stat = DISKMON_SetDiskPower(XFALSE);*/

			if(stat == X_OK)
			{
				stat = CACONVERT_FindNextToConvert(&prog_id);
			}

			if((stat == X_OK)&&(prog_id!=XPROGRAM_ID_ILLEGAL))
			{
				stat = CACONVERT_SetToConvert(pInfo, prog_id);
			}
		}
	}

	if(lock_stat == X_OK)
	{
		lock_stat = CACONVERT_Unlock();
	}

	XDEBUG_ASSERT(stat == X_OK && lock_stat == X_OK);
	return;
}

/*===========================================================================*/
/*  End of state transition functions */
/*===========================================================================*/

/*===========================================================================*/
/* Metadata callback functions */
/*===========================================================================*/

/*---------------------------------------------------------------------------*/
void CACONVERT_cbConversionCompleted(META_CONTEXT contextHandle,
									 META_STATUS conversionStatus)
/*!<
  \Description:				Callback function for metadata.
							Signals that a conversion in metadata finished
  \Parameters:
      \- contextHandle :	context of the conversion
      \- conversionStatus : reason of the conversion`s end
  \Returns:
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(CACONVERT_cbConversionCompleted)
	
	XSTATUS lock_stat = X_ERROR;
	XULONG i = 0;
	XBOOL cont = XTRUE;
	XMSG msg;

	XDEBUG_EAPIENTER_2(0u,"Context handle = %d, conversion status = %d", 
		contextHandle, conversionStatus);

	lock_stat = CACONVERT_Lock();

	for (i=0; i<MAX_CONVERSIONS && cont; i++)
	{
		if(Conversions[i].context == contextHandle)
		{
			switch(conversionStatus)
			{
			case META_SUCCESS:
		  		msg.type = E_CACONVERT_MSG_TYPE_COMPLETED;
				msg.CACONVERT_MSG_PROGRAM_ID = Conversions[i].prog_id;
				CACONVERT_SendMessage (&msg);
				cont=XFALSE;
				break;
			case META_FAIL_CONV_STOPPED:
			case META_WARN_CONV_UNCHANGED:/* this may be success. Ask Eric */
		  		msg.type = E_CACONVERT_MSG_TYPE_STOPPED;
				msg.CACONVERT_MSG_PROGRAM_ID = Conversions[i].prog_id;
				CACONVERT_SendMessage (&msg);
				cont=XFALSE;
				break;
			case META_FAIL_CONV_VER_ABORT:
			case META_FAIL_CONV_VER_TEMP:
			case META_FAIL_CONV_VERIFIER:
		  		msg.type = E_CACONVERT_MSG_TYPE_FAILED;
				msg.CACONVERT_MSG_PROGRAM_ID = Conversions[i].prog_id;
				CACONVERT_SendMessage (&msg);
				cont=XFALSE;
				break;
			default:
		  		msg.type = E_CACONVERT_MSG_TYPE_FATAL;
				msg.CACONVERT_MSG_PROGRAM_ID = Conversions[i].prog_id;
				CACONVERT_SendMessage (&msg);
				cont=XFALSE;
				break;
			}
		}
	}
	if(cont)
	{
		XDEBUG_ASSERT_ZERO("Unknown meta context handle");
	}
	if(lock_stat == X_OK)
	{
		lock_stat = CACONVERT_Unlock();
	}
	
	XDEBUG_EAPIEXIT_0(0u, "finished");

	return;
}

/*---------------------------------------------------------------------------*/
void CACONVERT_cbConversionProgress(META_CONTEXT contextHandle,
									META_TIME convertedSoFar,
									META_STATUS conversionStatus)
/*!<
  \Description:				Callback function for metadata.
							Signals about progress in a conversion of an event
  \Parameters:
      \- contextHandle :	context of the conversion
      \- convertedSoFar :	amount of converted data
      \- conversionStatus :	status of conversion
  \Returns:
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(CACONVERT_cbConversionProgress)
	return;
}

/*===========================================================================*/
/* End of metadata callback functions */
/*===========================================================================*/

/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS CACONVERT_FindNextToConvert(XPROGRAM_ID* pNext_prog_id)
/*!<
  \Description:			Searches next event to be converted
  \Parameters:
      \- pNext_prog_id : prog_id of the event
  \Returns:
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(CACONVERT_FindNextToConvert)

  	XSTATUS	stat = X_OK;
	XSTATUS handle_stat = X_ERROR;
	XSTATUS lock_stat = X_ERROR;
	XULONG i = 0;
	XULONG num = 0;
	XCATHANDLE cat_handle = XCATHANDLE_ILLEGAL;
	XPROGHANDLE prog_handle = XPROGHANDLE_ILLEGAL;
	XPROGRAM_ID prog_id = XPROGRAM_ID_ILLEGAL;
	XBOOL is_scheduled = XFALSE;
	XBOOL cont = XTRUE;

	*pNext_prog_id = XPROGRAM_ID_ILLEGAL;

	if(stat == X_OK)
	{
		lock_stat = CACONVERT_Lock();
		stat = lock_stat;
	}

	if(CAConvertIsEnabled == XTRUE)
	{
		if(stat == X_OK)
		{
			stat = CACONVERT_GetHandle(&cat_handle);
		}

		if (stat == X_OK)
		{
			stat = XCATALOG_GetNumItems(cat_handle, &num);
		}
		/*search for all programs*/
		for (i = 0;i < num && stat == X_OK && cont;i++)
		{
			handle_stat = XCATALOG_GetItem (cat_handle, &prog_handle, i);

			if(handle_stat != X_OK)
			{
				stat = handle_stat;
			}

			if(stat == X_OK)
			{
				stat = XCATALOG_GetPropNumber(cat_handle, prog_handle, E_XCATALOG_PROP_PROGRAM_ID, &prog_id);
			}

			if(stat == X_OK)
			{
				stat = CACONVERT_IsScheduled(prog_id, &is_scheduled);
			}

			if((stat == X_OK)&&(!is_scheduled))
			{
				*pNext_prog_id = prog_id;
				cont = XFALSE;
			}

			if(handle_stat == X_OK)
			{
				handle_stat = XCATALOG_FreeProgramHandle(cat_handle, prog_handle);
			}

			if(stat == X_OK)
			{
				stat = handle_stat;
			}
		}
	}

	if(lock_stat == X_OK)
	{
		lock_stat = CACONVERT_Unlock();
	}

	if(stat == X_OK)
	{
		stat = lock_stat;
	}

	return stat;
}

/*---------------------------------------------------------------------------*/
PRVFUNC XBOOL CACONVERT_IsEmpty(CACONVERT_INFO* pInfo)
/*!<
  \Description:		Checks if an entry is empty
  \Parameters:
      \- pInfo :	Entry to check
  \Returns:
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(CACONVERT_IsEmpty)

	XDEBUG_ASSERT(pInfo);

	if(pInfo->prog_id == XPROGRAM_ID_ILLEGAL)
	{
		return XTRUE;
	}

	return XFALSE;
}

/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS CACONVERT_SetEmpty(CACONVERT_INFO* pInfo)
/*!<
  \Description:		Sends FSm input to free an entry
  \Parameters:
      \- pInfo :	Entry to free
  \Returns:
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(CACONVERT_SetEmpty)

	XSTATUS stat = X_OK;

	XDEBUG_ASSERT(pInfo);

	if((stat == X_OK)&&(!CACONVERT_IsEmpty(pInfo)))
	{
		stat = CACONVERT_HandleFSMInput(pInfo,E_CONVERT_INP_FREE, XFALSE);
	}

	return stat;
}

/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS CACONVERT_SetToConvert(CACONVERT_INFO* pInfo,
									   XPROGRAM_ID prog_id)
/*!<
  \Description:		Sets a program to convert
  \Parameters:
      \- pInfo :	Entry that will be used for conversion
      \- prog_id :	program to be converted
  \Returns:
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(CACONVERT_SetToConvert)

  	XSTATUS	stat = X_OK;
	XCHAR name_str[20] = "";

	if(CACONVERT_IsEmpty(pInfo))
	{
		pInfo->prog_id = prog_id;

		sprintf ((char *)name_str, "convert:%lu", prog_id);
		FSM_SetName (pInfo -> fsm, name_str);

		stat = CACONVERT_HandleFSMInput(pInfo, E_CONVERT_INP_ALLOCATE, XTRUE);
	}

	return stat;
}

/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS CACONVERT_StartConversionInternal(CACONVERT_INFO* pInfo)
/*!<
  \Description:	Starts conversion in metadata
  \Parameters:
      \- pInfo : Conversion entry
  \Returns:
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(CACONVERT_StartConversionInternal)

  	XSTATUS	stat = X_OK;

	XSTATUS lock_stat = X_ERROR;
	XSTATUS handle_stat = X_ERROR;
	META_STATUS meta_stat = META_SUCCESS;
	XCATHANDLE cat_handle = XCATHANDLE_ILLEGAL;
	XPROGHANDLE prog_handle = XPROGHANDLE_ILLEGAL;
	#ifdef XTVSER_FEATURE_EXTERNAL_EXPANSION_DISK
	XUCHAR fileName[XFILE_FULL_PATH_NAME_MAX_LEN];
	#else
	XUCHAR fileName[XFILE_NAME_MAX_LEN];
	#endif

	XDEBUG_ASSERT(pInfo);

	memset(fileName, 0, XFILE_NAME_MAX_LEN);

	if(stat == X_OK)
	{
		stat = CATALOG_GetHandle(&cat_handle);
	}


	/* lock because accessing to some properties of the catalog */
	if(stat == X_OK)
	{
		lock_stat = XCATALOG_Lock(cat_handle);
		stat = lock_stat;
	}

	if(stat == X_OK)
	{
		handle_stat = XCATALOG_FindById(cat_handle, &prog_handle, pInfo->prog_id);
		stat = handle_stat;
	}

	if(stat == X_OK)
	{
#ifdef XTVSER_FEATURE_EXTERNAL_EXPANSION_DISK

		stat = XCATALOG_GetPropString(cat_handle, prog_handle, E_XCATALOG_PROP_FULL_FILE_PATH, fileName);
#else
		stat = XCATALOG_GetPropString(cat_handle, prog_handle, E_XCATALOG_PROP_FILE_NAME, fileName);
#endif

	}

	if(handle_stat == X_OK)
	{
		stat = XCATALOG_FreeProgramHandle(cat_handle, prog_handle);
	}

	if(stat == X_OK)
	{
		stat = handle_stat;
	}

	if(lock_stat == X_OK)
	{
		lock_stat = XCATALOG_Unlock(cat_handle);
	}

	if(stat == X_OK)
	{
		stat = lock_stat;
	}
#ifndef XTVSER_ENABLE_ANDROID_PLATFORM
	if(stat == X_OK)
	{
		XDEBUG_EXTBEFORE_6(0u, "MetaStartCaConversion, file name = %s, connection handle = %d, resume is allowed = %d, \
							   Conversion end callback = 0x%x, Conversion progress callback = %d, \
							   pointer to context handle = 0x%x", fileName, 0, XTRUE, CACONVERT_cbConversionCompleted,
							   CACONVERT_cbConversionProgress, &(pInfo->context));

		meta_stat = MetaStartCaConversion	((META_FILE_DIR)fileName,0,XTRUE,
			(META_FN_CONVERT_END)CACONVERT_cbConversionCompleted,
			(META_FN_CONVERT_PROG)CACONVERT_cbConversionProgress,&(pInfo->context));
		XDEBUG_EXTAFTER_2(0u, "MetaStartCaConversion, status = %d, context handle = %d", meta_stat, pInfo->context);

	}
#endif
	if (meta_stat != META_SUCCESS)
	{
		XDEBUG_ASSERT_ZERO("Conversion start failed");
		stat = X_ERROR;
	}

	return stat;
}

/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS CACONVERT_CancelConversionInternal(CACONVERT_INFO* pInfo)
/*!<
  \Description:		Cancels conversion in metadata.
					Conversion will restart in the future
  \Parameters:
      \- pInfo :	Conversion to be canceled
  \Returns:
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(CACONVERT_CancelConversionInternal)

  	META_STATUS	meta_stat = META_SUCCESS;

	XDEBUG_ASSERT(pInfo);
#ifndef XTVSER_ENABLE_ANDROID_PLATFORM
	XDEBUG_EXTBEFORE_2(0u, "MetaStopCaConversion, Context handle = %d, resume later = %d", pInfo->context,XTRUE);
	meta_stat = MetaStopCaConversion	(pInfo->context,XTRUE);
	XDEBUG_EXTAFTER_1(0u, "MetaStartCaConversion, status = %d", meta_stat);
#endif
	if(meta_stat != X_OK)
	{
		XDEBUG_HIGH_REPORT_1(0u, "Conversion cancel is called, metadata status is %d",meta_stat);
	}
	/* currently in any case returns X_OK , because X_ERROR possible only in case that
	METADATA already finished the conversion ??Eric??*/
	return X_OK;
}

/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS CACONVERT_StopConversionInternal(CACONVERT_INFO* pInfo)
/*!<
  \Description:	Stops an conversion. Conversion is not required in the future
  \Parameters:
      \- pInfo : Conversion to be stopped
  \Returns:
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(CACONVERT_StopConversionInternal)

  	XSTATUS	stat = X_OK;
	
  	META_STATUS	meta_stat = META_SUCCESS;

	XDEBUG_ASSERT(pInfo);
#ifndef XTVSER_ENABLE_ANDROID_PLATFORM
	XDEBUG_EXTBEFORE_2(0u, "MetaStopCaConversion, Context handle = %d, resume later = %d", pInfo->context,XFALSE);
	meta_stat = MetaStopCaConversion	(pInfo->context,XFALSE);
	XDEBUG_EXTAFTER_1(0u, "MetaStartCaConversion, status = %d", meta_stat);
#endif
	if(meta_stat != X_OK)
	{
		XDEBUG_HIGH_REPORT_1(0u, "Conversion stop is called, metadata status is %d",meta_stat);
	}
	/* currently in any case returns X_OK , because X_ERROR possible only in case that
	METADATA already finished the conversion ??Eric??*/
	return stat;
}

/*---------------------------------------------------------------------------*/
PRVFUNC XBOOL CACONVERT_Filter(XCATHANDLE cat_handle,
							   XPROGHANDLE prog_handle)
/*!<
  \Description:	Filters events that needs conversion
  \Parameters:
      \- cat_handle :	catalog handle
      \- prog_handle :	program handle
  \Returns:
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(CACONVERT_Filter)

	E_CONVERT_INT_ST pecm_state = E_CONVERT_INT_ST_NULL;
	XBOOL isDeleted = XFALSE;
	XBOOL pip_is_valid = XFALSE;
	XUCHAR state = 0;
	XULONG ped = 0;
	XHISTORY_STATE history_state = E_XHISTORY_STATE_UNDEF;

	XDEBUG_ASSERT(cat_handle!=XCATHANDLE_ILLEGAL && prog_handle!=XPROGHANDLE_ILLEGAL);
 
	XCATALOG_GetPropU8(cat_handle, prog_handle, E_XCATALOG_PROP_PECM_STATE, &state);
	pecm_state = (E_CONVERT_INT_ST)state;

	if((pecm_state != E_CONVERT_INT_ST_CONV_REQUIRED) &&
		(pecm_state != E_CONVERT_INT_ST_RETRY) &&
		(pecm_state != E_CONVERT_INT_ST_CONVERTING))
	{
		return XFALSE;
	}

	XCATALOG_GetPropBool(cat_handle, prog_handle, E_XCATALOG_PROP_PURCHASE_PACKET_VALID, &pip_is_valid);

	if(!pip_is_valid)
	{
		return XFALSE;
	}

	XCATALOG_GetPropNumber(cat_handle, prog_handle, E_XCATALOG_PROP_PED, &ped);
	if(ped == 0)
	{
		return XFALSE;
	}

	if(!EVENT_IsRecorded(cat_handle, prog_handle))
	{
		return XFALSE;
	}

	if(EVENT_IsFailed(cat_handle, prog_handle))
	{
		return XFALSE;
	}

	if(EVENT_InPlayingState(cat_handle, prog_handle))
	{
		return XFALSE;
	}

	if(CATALOG_IsReviewBuffer(cat_handle, prog_handle))
	{
		return XFALSE;
	}

	CATALOG_IsToBeDeletedItem(cat_handle, prog_handle, &isDeleted);
	if(isDeleted)
	{
		return XFALSE;
	}

	XCATALOG_GetPropNumber(cat_handle, prog_handle, E_XCATALOG_PROP_HISTORY_STATE,
		(XULONG *)&history_state);

	if ((history_state == E_XHISTORY_STATE_SAVED)  ||
		(history_state == E_XHISTORY_STATE_SAVING))
	{
		return XFALSE;
	}

	return XTRUE;
}

/*---------------------------------------------------------------------------*/
PRVFUNC XLONG CACONVERT_Sort(XCATHANDLE cat_handle,
							 XPROGHANDLE prog_handle1,
							 XPROGHANDLE prog_handle2)
/*!<
  \Description:	Sorts events to be converted
  \Parameters:
      \- cat_handle :	catalog handle
      \- progHandle1 :	program handle
      \- progHandle2 :	program handle
  \Returns:
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(CACONVERT_Sort)

    XPROGRAM_ID progID1, progID2;		/*programs id's*/
    XSTATUS stat1 = X_OK, stat2 = X_OK ;
	XTIME conv_time1 = XTIME_NULL;
	XTIME conv_time2 = XTIME_NULL;
	XUCHAR state = 0;


    XCATALOG_GetPropNumber (cat_handle, prog_handle1,
		E_XCATALOG_PROP_PROGRAM_ID, (XULONG *)&progID1);
    XCATALOG_GetPropNumber (cat_handle, prog_handle2,
		E_XCATALOG_PROP_PROGRAM_ID, (XULONG *)&progID2);
    if (progID1 == progID2) /*same program*/
        return 0;

	stat1 = XCATALOG_GetPropU8(cat_handle, prog_handle1, E_XCATALOG_PROP_PECM_STATE, &state);
	stat2 = XCATALOG_GetPropU8(cat_handle, prog_handle2, E_XCATALOG_PROP_PECM_STATE, &state);

    if (stat2 != X_OK)
        return -1;
    if (stat1 != X_OK)
        return 1;

	stat1 = CACONVERT_GetConversionTime(cat_handle, prog_handle1, &conv_time1);

	stat2 = CACONVERT_GetConversionTime(cat_handle, prog_handle2, &conv_time2);

    if (stat2 != X_OK)
        return -1;
    if (stat1 != X_OK)
        return 1;

	if(TDATE_Compare (conv_time1, conv_time2) != 0)
	{
		return TDATE_Compare (conv_time1, conv_time2);
	}
	else
	{
		if(progID1<progID2)
		{
			return -1;
		}
		else
		{
			return 1;
		}
	}

}

/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS CACONVERT_GetConversionTime(XCATHANDLE cat_handle,
											XPROGHANDLE prog_handle,
											XTIME* pTime)
/*!<
  \Description:	Gets conversion time of an event. It can be PED - 6 hours or
				retry time.
  \Parameters:
      \- cat_handle : catalog handle
      \- prog_handle : program handle
      \- bRetry :	if XTRUE then gets retry time, in another case it is PED - 6 hours
      \- pTime :	received time
  \Returns:
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(CACONVERT_GetConversionTime)

	XSTATUS stat = X_OK;
	XULONG temp_time = 0;
	XUCHAR state = 0;
	E_CONVERT_INT_ST pecm_state = E_CONVERT_INT_ST_NULL;


	stat = XCATALOG_GetPropU8(cat_handle, prog_handle, E_XCATALOG_PROP_PECM_STATE, &state);
	if (stat == X_OK)
	{
		pecm_state = (E_CONVERT_INT_ST)state;
		if(pecm_state == E_CONVERT_INT_ST_RETRY)
		{
			stat = XCATALOG_GetPropNumber(cat_handle, prog_handle, E_XCATALOG_PROP_RETRY_TIME, &temp_time);
			if(stat==X_OK)
			{
				pTime->time = temp_time;
				pTime->milli = 0;
			}
		}
		else
		{
			stat = XCATALOG_GetPropNumber(cat_handle, prog_handle, E_XCATALOG_PROP_PED, &temp_time);

			if(stat == X_OK)
			{
				pTime->time = temp_time;
				pTime->milli = 0;
				*pTime = TDATE_Add( *pTime, -1*(CONVERSION_GUARD_TIME));
			}
		}
	}

	XDEBUG_HIGH_REPORT_2(0u, "Conversion time is %d, prog_handle is %d",pTime->time, prog_handle);

	return stat;
}

/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS CACONVERT_GetHandle(XCATHANDLE *cat_handle)
/*!<
  \Description: Gets catalog handle of the events that required conversion
  \Parameters:
      \- cat_handle : the catalog handle
  \Returns:
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(CACONVERT_GetHandle)

  	XSTATUS	stat = X_OK;

	if(CAConvert_handle!=XCATHANDLE_ILLEGAL)
	{
		*cat_handle = CAConvert_handle;
	}
    else
	{
        stat = E_CATALOG_NULL_POINTER;
    }

	return stat;
}

/*----------------------------------------------------------------------------*/
PRVFUNC XSTATUS CACONVERT_TimerHandler(_in_out_ ALARM_ABS *pAlarm)
/*!<
  \Description: Callback function executed when the timer expires.
  \Parameters:
		alarm - the timer that expired.
  \Returns:
\*----------------------------------------------------------------------------*/
{
	/* lock is not done in this function because it is called within the timer context */
	XDEBUG_DEFINE_FUNC(CACONVERT_TimerHandler)

	XSTATUS stat = X_OK;
	CACONVERT_INFO *pInfo = XNULL;

	/* get the conversion info */
	pInfo = (CACONVERT_INFO *) (pAlarm->userdata);

	/* process the input associated with the timer */
	if (stat == X_OK) {
		stat = CACONVERT_HandleFSMInput (pInfo, pInfo->next_input, XTRUE);
	}

	return stat;
}

/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS CACONVERT_Lock(void)
/*!<
  \Description: Locks a catalog
  \Parameters:
  \Returns:
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(CACONVERT_Lock)

  	XSTATUS	stat = X_OK;
	XCATHANDLE cat_handle = XCATHANDLE_ILLEGAL;

	// obtain a catalog handle
	if (stat == X_OK) {
        stat = CACONVERT_GetHandle (&cat_handle);
	}
	// do the actual lock
	if (stat == X_OK) {
        stat = XCATALOG_Lock (cat_handle);
	}

	XDEBUG_ASSERT (stat == X_OK);

	return stat;
}

/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS CACONVERT_Unlock(void)
/*!<
  \Description: Unlocks a catalog
  \Parameters:
  \Returns:
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(CACONVERT_Unlock)

  	XSTATUS	stat = X_OK;
	XCATHANDLE cat_handle = XCATHANDLE_ILLEGAL;

	// obtain a catalog handle
	if (stat == X_OK) {
        stat = CACONVERT_GetHandle (&cat_handle);
	}
	// do the actual unlock
	if (stat == X_OK) {
        stat = XCATALOG_Unlock (cat_handle);
	}

	XDEBUG_ASSERT (stat == X_OK);

	return stat;
}

/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS CACONVERT_HandleFSMInput(_in_ CACONVERT_INFO *pInfo,
										 _in_ E_CONVERT_INP fsm_input,
										 _in_ XBOOL is_async)
/*!<
  \Description: Handles FSM input. It can be done synchronously or asynchronously
  \Parameters:
      \- pInfo :		conversion to which the input will be applied
      \- fsm_input :	FSM input
      \- is_async :		synchronous or asynchronous handling of the input
  \Returns:
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(CACONVERT_HandleFSMInput)

  	XSTATUS	stat = X_OK;
	XMSG msg;     /* message to be sent in case of asynchronous handling */

	XDEBUG_ASSERT(pInfo!=NULL);

	if (is_async == XTRUE) {
		/* send message to handle state transitions */
  		msg.type = E_CACONVERT_MSG_TYPE_FSM;
		msg.CACONVERT_MSG_PROGRAM_ID = pInfo -> prog_id;
		msg.CACONVERT_MSG_FSM_INPUT = fsm_input;
		stat = CACONVERT_SendMessage (&msg);
	} else {
		/* process the input by the FSM immediately */
		if (pInfo ->prog_id != XPROGRAM_ID_ILLEGAL) {
			stat = FSM_Input (pInfo -> fsm, fsm_input);
		}
	}


	return stat;

}

/*----------------------------------------------------------------------------*/
PRVFUNC XSTATUS CACONVERT_SendMessage(_in_  XMSG *pMsg)
/*!<
  \Description: Sends an internal message to the CACONVERT module.
  \Parameters:
		pMsg - the message to be sent.
  \Returns:
\*----------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(CACONVERT_SendMessage)

	XSTATUS	stat = X_OK;

	pMsg -> XCLASS = PSC_MSG_CLASS;

	/* send the message */
	if (stat == X_OK) {
		stat = XTV_SendMessage (pMsg);
	}

	return stat;
}


/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS CACONVERT_FindByProgID(XPROGRAM_ID prog_id,
									   CACONVERT_INFO** pInfo)
/*!<
  \Description: Searches conversion entry by prog_id
  \Parameters:
      \- prog_id :	the prog_id
      \- pInfo :	the conversion entry
  \Returns:
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(CACONVERT_FindByProgID)

	XSTATUS	stat = X_OK;
	XSTATUS lock_stat = X_ERROR;
	XULONG i = 0;

	XDEBUG_ASSERT(prog_id!=XPROGRAM_ID_ILLEGAL);

	*pInfo=XNULL;

	if(stat == X_OK)
	{
		lock_stat = CACONVERT_Lock();
		stat = lock_stat;
	}

	for(i=0;i<MAX_CONVERSIONS;i++)
	{
		if(Conversions[i].prog_id == prog_id)
		{
			*pInfo = &(Conversions[i]);
			break;
		}
	}

	if(*pInfo==XNULL)
	{
		stat = CACONVERT_ERR_NO_MATCH;
	}

	if(lock_stat == X_OK)
	{
		lock_stat = CACONVERT_Unlock();
	}

	if(stat == X_OK)
	{
		stat = lock_stat;
	}

	return stat;
}

/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS CACONVERT_UpdateState(void)
/*!<
  \Description: Updates converting state of an event from converting to retry
				Should be called at initialization of the CACONVERT module
  \Parameters:
  \Returns:
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(CACONVERT_UpdateState)

	XSTATUS stat = X_OK;
	XSTATUS lock_stat = X_ERROR;
	XSTATUS handle_stat = X_ERROR;
	XCATHANDLE cat_handle = XCATHANDLE_ILLEGAL;
	XPROGHANDLE prog_handle = XPROGHANDLE_ILLEGAL;
	XULONG i = 0;
	XULONG num = 0;
	E_CONVERT_INT_ST pecm_state = E_CONVERT_INT_ST_NULL;
	XUCHAR state = 0;

	if(stat == X_OK)
	{
		stat = CATALOG_GetHandle(&cat_handle);
	}
	/* lock because accessing to some properties of the catalog */
	if(stat == X_OK)
	{
		lock_stat = XCATALOG_Lock(cat_handle);
		stat = lock_stat;
	}

	if(stat == X_OK)
	{
		stat = XCATALOG_GetNumItems(cat_handle, &num);
	}

	for(i = 0; i<num && stat == X_OK; i++)
	{
        handle_stat = XCATALOG_GetItem (cat_handle, &prog_handle , i);
		stat = handle_stat;

		if(stat == X_OK)
		{
			stat = XCATALOG_GetPropU8(cat_handle, prog_handle, E_XCATALOG_PROP_PECM_STATE, &state);
		}
		if(stat == X_OK)
		{
			pecm_state =(E_CONVERT_INT_ST)state;
		}

		if((stat == X_OK)&&(pecm_state==E_CONVERT_INT_ST_CONVERTING))
		{
			stat = CATALOG_SetPropNumberInternal(cat_handle, prog_handle, E_XCATALOG_PROP_PECM_STATE,
				(XUCHAR)E_CONVERT_INT_ST_RETRY, XTRUE);
		}

		if(handle_stat == X_OK)
		{
			handle_stat = XCATALOG_FreeProgramHandle(cat_handle, prog_handle);
		}
		if(stat == X_OK)
		{
			stat = handle_stat;
		}
	}

	if(lock_stat == X_OK)
	{
		lock_stat = XCATALOG_Unlock(cat_handle);
	}

	if(stat == X_OK)
	{

		stat = lock_stat;
	}

	return stat;
}

/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS CACONVERT_OnConversionRightCheck(CACONVERT_INFO* pInfo,
												 XMW_CA_REQUEST_CONVERSION_RESPONSE eConversionAllowed)
/*!<
  \Description: Handles result of cheking conversion rights for an event
  \Parameters:
      \- pInfo : Conversion entry
      \- bConversionAllowed : Result of the checking
  \Returns:
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(CACONVERT_OnConversionRightCheck)

	XSTATUS	stat = X_OK;
	XSTATUS prog_handle_stat = X_ERROR;

	XCATHANDLE cat_handle = XCATHANDLE_ILLEGAL;
	XPROGHANDLE prog_handle = XPROGHANDLE_ILLEGAL;

	XTIME current_time = XTIME_NULL;
	XTIME expiration_time = XTIME_NULL;

	XDEBUG_ASSERT(pInfo);

	if(stat == X_OK)
	{
		stat = CATALOG_GetHandle(&cat_handle);
	}

	if(stat == X_OK)
	{
		prog_handle_stat = XCATALOG_FindById(cat_handle, &prog_handle, pInfo->prog_id);
	}

	if(stat == X_OK)
	{
		stat = prog_handle_stat;
	}


	if(stat == X_OK)
	{
		stat = TDATE_GetCurrent(&current_time);
	}

	/* We use the filter here instead of using of the CACONVERT catalog
	because event could have dissapeared because of start playback.
	If the playback is in WAIT_RUN state, I did not yet receive the PLAY_STARTED message */

	if((stat == X_OK)&&(!CACONVERT_Filter(cat_handle, prog_handle)))
	{
		stat = CACONVERT_HandleFSMInput(pInfo, E_CONVERT_INP_CANCEL, XTRUE);
	}
	else switch(eConversionAllowed)
	{
		case E_XMW_CA_REQUEST_CONVERSION_RESPONSE_POSSIBLE_NOW:
			if(stat == X_OK)
			{
				stat = CACONVERT_HandleFSMInput(pInfo, E_CONVERT_INP_START, XTRUE);
			}
			break;
		case E_XMW_CA_REQUEST_CONVERSION_RESPONSE_POSSIBLE_LATER:
			if(stat == X_OK)
			{
				stat = XCATALOG_GetPropNumber(cat_handle, prog_handle,
					E_XCATALOG_PROP_FED, (XULONG*)&(expiration_time.time));
			}
			/* no break here, code continues in the next section*/
		case E_XMW_CA_REQUEST_CONVERSION_RESPONSE_NOT_POSSIBLE:
			if((stat == X_OK)&&
				(eConversionAllowed == E_XMW_CA_REQUEST_CONVERSION_RESPONSE_NOT_POSSIBLE))
			{
				stat = XCATALOG_GetPropNumber(cat_handle, prog_handle,
					E_XCATALOG_PROP_EXPIRATION_TIME, (XULONG*)&(expiration_time.time));
			}
			if(stat == X_OK)
			{
				if((expiration_time.time != XCATALOG_EXP_DATE_DEFAULT) &&
					(TDATE_Compare(current_time,expiration_time)>0))
				{
					stat = CACONVERT_HandleFSMInput(pInfo, E_CONVERT_INP_STOP, XTRUE);
				}
				else
				{
					stat = CACONVERT_HandleFSMInput(pInfo, E_CONVERT_INP_FAIL, XTRUE);
				}
			}
			break;
		default:
			/* if there is any problem in the Core we assume that the conversion possible later */
			if(stat == X_OK)
			{
				stat = CACONVERT_HandleFSMInput(pInfo, E_CONVERT_INP_FAIL, XTRUE);
			}
			break;
	}

	if(prog_handle_stat == X_OK)
	{
		prog_handle_stat = XCATALOG_FreeProgramHandle(cat_handle, prog_handle);
	}
	if (stat == X_OK)
	{
		stat = prog_handle_stat;
	}

	XDEBUG_HIGH_REPORT_3(0u, "Program id %d, program handle %d, status %d",
		pInfo->prog_id, prog_handle, stat);

	XDEBUG_ASSERT(stat == X_OK);

	return stat;
}


/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS CACONVERT_OnEvent(CACONVERT_INFO* pInfo, E_CONVERT_INP fsm_input)
/*!<
  \Description: Handles events for time of a conversion
				(OnCancel, OnConversionCompleted, OnFatal)
  \Parameters:
      \- pInfo : Conversion entry
      \- fsm_input : FSM input
  \Returns:
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(CACONVERT_OnCheckingCanceled)

	XSTATUS	stat = X_OK;

	XDEBUG_ASSERT(pInfo);

	if(stat == X_OK)
	{
		stat = CACONVERT_HandleFSMInput(pInfo, fsm_input, XTRUE);
	}

	return stat;
}

/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS CACONVERT_HandleStart(XPROGRAM_ID prog_id)
/*!<
  \Description: Handles start of recording or playing back
  \Parameters:
      \- prog_id : id of a program
  \Returns:
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(CACONVERT_HandleStart)

	XSTATUS stat = X_OK;
	XSTATUS lock_stat = X_ERROR;
	XULONG i = 0;
	XBOOL bFound = XFALSE;

	if(stat == X_OK)
	{
		lock_stat = CACONVERT_Lock();
	}

	for (i = 0; (i<MAX_CONVERSIONS) && (bFound == XFALSE); i++)
	{
		if(Conversions[i].prog_id==prog_id)
		{
			stat = CACONVERT_HandleFSMInput(&(Conversions[i]), E_CONVERT_INP_CANCEL, XTRUE);
			bFound = XTRUE;
		}
	}
	if(lock_stat == X_OK)
	{
		lock_stat = CACONVERT_Unlock();
	}

	if(stat == X_OK)
	{
		stat = lock_stat;
	}

	return stat;
}


/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS CACONVERT_HandleEnd(XPROGRAM_ID prog_id)
/*!<
  \Description: Handles end of recoding, playing back or cut&save in RB
  \Parameters:
      \- prog_id : program id
  \Returns:
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(CACONVERT_HandleEnd)

	XSTATUS stat = X_OK;
	XSTATUS lock_stat = X_ERROR;
	XSTATUS handle_stat = X_ERROR;
	XCATHANDLE cat_handle = XCATHANDLE_ILLEGAL;
	XPROGHANDLE prog_handle = XPROGHANDLE_ILLEGAL;
	XTIME current_time = XTIME_NULL;
	XTIME start_time = XTIME_NULL;
	XTIME retry_time = XTIME_NULL;
	XDURATION duration = XDURATION_NULL;
	XUCHAR state = 0;
	PPVMAN_ID ppvman_id = PPVMAN_ILLEGAL_ID;
	XBOOL is_ca_viewed = XFALSE;
	XBOOL is_oppv = XFALSE;

	if(stat == X_OK)
	{
		stat = CACONVERT_GetHandle(&cat_handle);
	}
	/* lock because accessing to some properties of the catalog */
	if(stat == X_OK)
	{
		lock_stat = XCATALOG_Lock(cat_handle);
		stat = lock_stat;
	}

	if(stat == X_OK)
	{
		handle_stat = XCATALOG_FindById(cat_handle, &prog_handle, prog_id);
		stat = handle_stat;
	}

	/*if the event is past then set retry_mode and retry_time=(now+20sec)*/
	if(stat == X_OK)
	{
		stat =  XCATALOG_GetPropU8 (cat_handle, prog_handle, E_XCATALOG_PROP_PECM_STATE, &state);

		XDEBUG_HIGH_REPORT_2(0u, "Conversion state for the program %d is %d", prog_id, state);

		if((stat == X_OK) && (((E_CONVERT_INT_ST)state == E_CONVERT_INT_ST_CONV_REQUIRED)||
			((E_CONVERT_INT_ST)state == E_CONVERT_INT_ST_RETRY)))
		{
			stat = XCATALOG_GetPropBool(cat_handle, prog_handle,
					E_XCATALOG_PROP_OPPV, &is_oppv);

			if((stat == X_OK) && (!is_oppv))
			{
				stat = XCATALOG_GetPropNumber(cat_handle, prog_handle,
					E_XCATALOG_PROP_PPVMAN_ID, &ppvman_id);
			}

			if((stat == X_OK) && (ppvman_id != PPVMAN_ILLEGAL_ID))
			{
				stat = XCATALOG_GetPropBool(cat_handle, prog_handle,
					E_XCATALOG_PROP_CA_VIEWED, &is_ca_viewed);
			}

			XDEBUG_HIGH_REPORT_4(0u, "Program %d, oppv %d, ppvman_id %d, ca_viewed %d",
				prog_id, is_oppv, ppvman_id, is_ca_viewed);

			if(is_oppv || is_ca_viewed)
			{
				if(stat == X_OK)
				{
					stat = TDATE_GetCurrent(&current_time);
				}

				if (stat == X_OK)
				{
					start_time.milli = 0;
					stat = XCATALOG_GetPropNumber (cat_handle, prog_handle, E_XCATALOG_PROP_START_TIME_EXTENDED, (XULONG*) & (start_time.time) );
				}
				if (stat == X_OK)
				{
					stat = XCATALOG_GetPropNumber (cat_handle, prog_handle, E_XCATALOG_PROP_DURATION_EXTENDED, (XULONG *)&duration);
				}

				if(stat == X_OK)
				{
					retry_time = TDATE_Add(start_time, duration);
					if(TDATE_Diff (retry_time, current_time) > 0)
					{
						retry_time = current_time;
						XDEBUG_HIGH_REPORT_2(0u, "Retry time for program %d was changed to current %d",
							prog_id, retry_time.time);
					}
				}

				if(stat == X_OK)
				{
					stat = CATALOG_SetPropNumberInternal(cat_handle, prog_handle, E_XCATALOG_PROP_RETRY_TIME,
						(XULONG)(retry_time.time), XFALSE);
				}

				if(stat == X_OK)
				{
					stat = CATALOG_SetPropNumberInternal(cat_handle, prog_handle, E_XCATALOG_PROP_PECM_STATE,
						(XUCHAR)E_CONVERT_INT_ST_RETRY, XTRUE);
				}
			}

			if(stat == X_OK)
			{

				stat  = CACONVERT_Refresh();
			}
		}
	}

	if(handle_stat == X_OK)
	{
		handle_stat = XCATALOG_FreeProgramHandle(cat_handle, prog_handle);
	}

	if(stat == X_OK)
	{
		stat = handle_stat;
	}

	if(stat == XINFO_WARN_NO_MATCH)
	{
		stat = X_OK;
	}

	if(lock_stat == X_OK)
	{
		lock_stat = XCATALOG_Unlock(cat_handle);
	}

	if(stat == X_OK)
	{
		stat = lock_stat;
	}

	return stat;
}

PRVFUNC XSTATUS CACONVERT_GetRequestTag(XPROGRAM_ID prog_id,
										XULONG *pRequest_tag)
{
	XDEBUG_DEFINE_FUNC(CACONVERT_GetRequestTag)

	XSTATUS stat = X_OK;

	XDEBUG_ASSERT(prog_id!=XPROGRAM_ID_ILLEGAL);

	*pRequest_tag = (XULONG)prog_id;
	return stat;
}

PRVFUNC XSTATUS CACONVERT_GetProgramIdFromTag(XULONG request_tag,
												   XPROGRAM_ID* pProg_id)
{
	XDEBUG_DEFINE_FUNC(CACONVERT_GetProgramIdFromTag)

	XSTATUS stat = X_OK;

	*pProg_id = (XPROGRAM_ID)request_tag;

	if(*pProg_id == XPROGRAM_ID_ILLEGAL)
	{
		stat = CACONVERT_ERR_NO_MATCH;
	}
	return stat;
}

/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS CACONVERT_CA_Request(XCATHANDLE cat_handle,
									 XPROGHANDLE prog_handle,
									 XMW_CA_REQUEST_TYPE ca_request_type)
/*!<
  \Description:		Requestes CA for an action: permission for conversion,
						delete slot for the event from smartcard
  \Parameters:
		cat_handle:
		prog_handle:
		ca_request_type:	type of action
  \Returns:
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(CACONVERT_CA_Request)

	XSTATUS stat = X_OK;
	XPROGRAM_ID prog_id = XPROGRAM_ID_ILLEGAL;
	XBOOL is_req_info_available = XTRUE;
	CACONVERT_INFO* pInfo = XNULL;

#ifdef XTVSER_CONFIG_PROJECT_DIRECTV
	XUCHAR buffer[MW_MAX_PIPS_DATA];
#else
	XUCHAR buffer[1];
#endif
	XUCHAR ca_buffer[XCA_SERV_DATA_MAX_LEN];
	XMW_CA_REQUEST_INFO request_info;
	XULONG request_tag=0;

	if(stat == X_OK)
	{
		stat = XCATALOG_GetPropNumber(cat_handle, prog_handle, E_XCATALOG_PROP_PROGRAM_ID, (XULONG*)&prog_id);
	}

	switch (ca_request_type)
	{
	case E_XMW_CA_REQUEST_TYPE_CONVERSION:

		XDEBUG_HIGH_REPORT_1(0u, "Request conversion permission prog_handle %d", prog_handle);

		if(stat == X_OK)
		{
#ifdef XTVSER_CONFIG_PROJECT_DIRECTV
			memset(buffer,'\0', MW_MAX_PIPS_DATA);
			request_info.ca_req_info.purchase_packets.length = MW_MAX_PIPS_DATA;
#else
			request_info.ca_req_info.purchase_packets.length = 1;
#endif
			request_info.ca_req_info.purchase_packets.data = buffer;

			stat = XCATALOG_GetPropBool(cat_handle, prog_handle,
				E_XCATALOG_PROP_PURCHASE_PACKET_VALID, &is_req_info_available);
		}

		if((stat == X_OK) && is_req_info_available)
		{
			stat = XCATALOG_GetPropData(cat_handle, prog_handle, E_XCATALOG_PROP_PURCHASE_PACKETS,
				&(request_info.ca_req_info.purchase_packets));
		}
		else
		{
			if(stat == X_OK)
			{
				is_req_info_available = XFALSE;
				XDEBUG_ASSERT_ZERO("Purchase packets must be valid for the event!");
				stat = CACONVERT_FindByProgID(prog_id, &pInfo);
			}

			if(stat == X_OK)
			{
				stat = CACONVERT_HandleFSMInput(pInfo, E_CONVERT_INP_STOP, XTRUE);
			}
		}
		break;
	case E_XMW_CA_REQUEST_TYPE_CLOSE_SLOT:

		XDEBUG_HIGH_REPORT_1(0u, "Request slot close prog_handle %d", prog_handle);

		if(stat == X_OK)
		{
			memset(ca_buffer,'\0', XCA_SERV_DATA_MAX_LEN);
			request_info.ca_req_info.ca_record_handle.data = ca_buffer;

			stat = XCATALOG_GetPropShort(cat_handle, prog_handle,
				E_XCATALOG_PROP_CA_SERV_DATA_LENGTH,
				&(request_info.ca_req_info.ca_record_handle.length));
		}

		if((stat == X_OK) && (request_info.ca_req_info.ca_record_handle.length == 0))
		{
			is_req_info_available = XFALSE;
		}

		if((stat == X_OK) && is_req_info_available)
		{
			stat = XCATALOG_GetPropData(cat_handle, prog_handle,
				E_XCATALOG_PROP_CA_SERV_DATA, &(request_info.ca_req_info.ca_record_handle));
		}

		break;
	default:
		if(stat == X_OK)
		{
			XDEBUG_ASSERT_ZERO("Invalid CA request type!!!");
			stat = CACONVERT_ERR_NO_MATCH;
		}
		break;
	}


	if(is_req_info_available)
	{
		if(stat == X_OK)
		{
			stat = CACONVERT_GetRequestTag(prog_id, &request_tag);
		}

		if(stat == X_OK)
		{
			request_info.type = ca_request_type;

			XDEBUG_EXTBEFORE_2(0u, "XMW_CA_Request, Request info type = %d, request tag = %d", ca_request_type, request_tag);
			stat = XMW_CA_Request(&request_info, request_tag);
			XDEBUG_EXTAFTER_1(0u, "MetaStartCaConversion, status = %d", stat);
		}
	}
	else
	{
		XDEBUG_ERROR_2(0u, "The info is not available for the CA request %d for program %d",
			ca_request_type, prog_handle);
	}

	XDEBUG_ASSERT(stat == X_OK);

	return stat;
}


#if defined(XTVSER_CONFIG_PROJECT_SKY_PLUS)

/* Stubs for X48 interface*/
#ifndef XTVSER_CONFIG_PROJECT_MOR
XSTATUS XMW_CA_Request(_in_ XMW_CA_REQUEST_INFO *pRequest_info,
					   _in_ XULONG request_tag)
{
	return X_OK;
}

XSTATUS XMW_CA_CancelRequest (_in_ XULONG request_tag)
{
	return X_OK;
}
#endif

#endif


/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS CACONVERT_Disable(void)
{
	XSTATUS	stat = X_OK;
	XSTATUS lock_stat = X_ERROR;
	XULONG i = 0;
	XBOOL conversions_finished = XTRUE;
	XULONG          ticksPerSec=0;

	if(CAConvertIsEnabled == XTRUE)
	{
		if (stat == X_OK)
		{
			lock_stat = CACONVERT_Lock ();
			stat = lock_stat;
		}

		Terminating = XTRUE;

		for(i = 0 ; i<MAX_CONVERSIONS; i++)
		{
			if(!CACONVERT_IsEmpty(&(Conversions[i])))
			{
				conversions_finished = XFALSE;
				/* if conversions is active then we make cancel */
				stat = CACONVERT_HandleFSMInput(&(Conversions[i]),E_CONVERT_INP_CANCEL, XFALSE);
				/* in other cases entry should be freed */
				if(stat == X_OK)
				{
					stat = CACONVERT_SetEmpty(&(Conversions[i]));
				}
			}
		}
		/* unlock the record module data */
		if (lock_stat == X_OK)
		{
			lock_stat = CACONVERT_Unlock ();
		}

		if(stat == X_OK)
		{
			stat = lock_stat;
		}

		while(!conversions_finished)
		{
			ticksPerSec = X_NDS_OS_Time_Tick_Per_Sec();
			X_NDS_OS_Time_Delay((unsigned long)(0.1 * ticksPerSec));
			conversions_finished = XTRUE;
			for(i = 0; i<MAX_CONVERSIONS; i++)
			{
				if(!CACONVERT_IsEmpty(&(Conversions[i])))
				{
					conversions_finished = XFALSE;
				}
			}
		}

		if(stat == X_OK)
		{
			stat = XCATALOG_Close(CAConvert_handle);
		}

		if(stat == X_OK)
		{
			CAConvertIsEnabled = XFALSE;
		}
	}

	return stat;
}

/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS CACONVERT_Enable(void)
{
    XDEBUG_DEFINE_FUNC(CACONVERT_Enable)

    XSTATUS		stat = X_OK;

#ifdef XTVSER_FEATURE_DB_OVER_SQLITE
	XDB_FILTER  CACONVERTfilterfunc;
	XDB_SORT 	CACONVERTsortfunc;
#endif 

	if(CAConvertIsEnabled == XFALSE)
	{

#ifndef XTVSER_FEATURE_DB_OVER_SQLITE
		stat = CATALOG_OpenPSCCatalog (&(CAConvert_handle),
				(XDB_FILTER) CACONVERT_Filter, (XDB_SORT) CACONVERT_Sort, (XUCHAR *) "CAConvert");

#else 
		/*For Sqlite.now uses temporary handle. replace with orignal handle*/
		if (stat == X_OK) {
			stat = APPFUNC_GetSortByType(E_XSORT_CACONVERT, &CACONVERTsortfunc);
		}

		XDEBUG_LOW_REPORT_1(0u,  "APPFUNC_GetSortByType(E_XSORT_CACONVERT) stat = %d",stat);
		if (stat == X_OK) {
			stat = APPFUNC_GetFilterByType(E_XFILTER_CACONVERT,&CACONVERTfilterfunc);
		}

		XDEBUG_LOW_REPORT_1(0u,  "APPFUNC_GetFilterByType(E_XFILTER_CACONVERT) stat = %d",stat);

		stat = CATALOG_OpenPSCCatalog (&(CAConvert_handle),CACONVERTfilterfunc, CACONVERTsortfunc, (XUCHAR *) "CAConvert");

		XDEBUG_LOW_REPORT_1(0u,  "CATALOG_OpenPSCCatalog(CACONVERT) stat = %d",stat);

#endif  

		if(stat == X_OK)
		{
			stat = CACONVERT_UpdateState();
		}

		if (stat == X_OK)
		{
			CAConvertIsEnabled = XTRUE;
		}

	}
    return stat;
}

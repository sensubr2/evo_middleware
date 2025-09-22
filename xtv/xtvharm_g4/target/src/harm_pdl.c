/*****************************************************************************
\INCLUDE FILES
\*****************************************************************************/
/* System include files */

// #define XDEBUG_LEVEL_FATAL_ENABLE
// #define XDEBUG_LEVEL_ERROR_ENABLE
// #define XDEBUG_LEVEL_WARNING_ENABLE
// #define XDEBUG_LEVEL_CAUTION_ENABLE
// #define XDEBUG_LEVEL_MILESTONE_ENABLE
// #define XDEBUG_LEVEL_LOW_REPORT_ENABLE
// #define XDEBUG_LEVEL_HIGH_REPORT_ENABLE
// #define XDEBUG_LEVEL_ALL_OLD_ENABLE
// #define XDEBUG_LEVEL_MSG_ENABLE
// #define XDEBUG_LEVEL_API_ENABLE
// #define XDEBUG_LEVEL_EVN_ENABLE


#include <time.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
//#include "xtvtypes.h"
#include "fsbastests.h"
#include "xdebug_ng.h"
#include "harmonizer.h"
#include "harmutil.h"
#include "xhdebug.h"
#include "fstestdef.h"
#include "xporting.h"
//#include "alarm.h"
#include "ms_pdl.h"
#include "priorities.h"
#include "index_converter.h"
#include "harm_pdl.h"
#include "vod_api.h"
#include "fsbastestsApi.h"
/*****************************************************************************\
\Definitions
\*****************************************************************************/
#ifdef DSS_PLATFORM
#define SYSTEM 	"(DSS)"
#else
#define SYSTEM 	"(DVB)"
#endif

//const char *harm_ver_version_str = "0.0.0.0";
//
//XDEBUG_DEFINE_VAR(HARM)
XDEBUG_DEFINE_FILE("harm_pdl.c", HARM)

/*****************************************************************************\
\Constants
\*****************************************************************************/


/*typedef void ( * Monitor_Nty )(
								XCONNECTION          xcon,
								XULONG               monitorId,
								MS_STATUS            status,
								const MS_ITEM_EVENT *p_event) ;*/ 
//static MSNFY_MonitorEvent Monitor_Nty;
extern unsigned long				PdlTestTaskHandleVod;
extern XI64     bytes_from_start;
void Vod_ID_setFileName(char *dest_file);
 void STOPPING_DL(void);
 XBOOL HARM_TEST_PDL_CurrentState(void);
 
 void HARM_NfyState(XCONNECTION	       xcon,
					MS_STATUS	       error_state_status,
					MS_ITEM_STATE      newState);
					
void MSEofReached(XCONNECTION xcon, XBOOL is_end_of_file); 

XSTATUS setup_test(PDL_FSM **fsm,XCONNECTION xcon); 

void IMPORT_MD_IndexConverterCb(void* tag,INDEX_CONVERTER_CALLBACK_EVENT event1,XSTATUS stat);
					
void Monitor_Nty(XCONNECTION          xcon,
				   XULONG               monitorId,
				   MS_STATUS            status,
				   const MS_ITEM_EVENT *p_event)
{
	int msg;
	XLONG           sizeHigh;
    XULONG          sizeLow;

	XDEBUG_DEFINE_FUNC(Monitor_Nty)
	XI64GetLong(&p_event->data.byte_progress.bytes_from_start, &sizeHigh, &sizeLow);
	
	XDEBUG_HIGH_REPORT_4(0u,"xcon=%lu monitorId=%lu  MS_STATUS=%d  p_event->data.byte_progress.bytes_from_start=%lu ",xcon,
				   monitorId,
				   status,
				   sizeLow);	
	msg=5;
	bytes_from_start=p_event->data.byte_progress.bytes_from_start;
	X_NDS_OS_Send_MessageEx(PdlTestTaskHandleVod,(void *) &msg,sizeof(int));
}


PDL_FSM_MSG msg;
static XULONG monitorId1;
static MS_MONITOR_REQUEST monitorRequest;
static PDL_FSM AllFSMsArray[MAX_FSM_INSTANCES];

static int IndexConverterDone=0;
/**********************************/
/*prototype of the static function*/
/**********************************/
static PDL_EVENT switch_MS_State(MS_ITEM_STATE      newState);
XSTATUS FSM_GetFSMByXcon(XCONNECTION  xcon,/*int *index*/ PDL_FSM **pPdlFsm);
/**********************************/
/*The  functions implementation*/
/**********************************/



XBOOL HARM_TEST_PDL_CurrentState(void)
{
	if(AllFSMsArray[0].xcon!=PDL_XCONN)
		return XFALSE;
	if(AllFSMsArray[0].current_state > WAITING_4_RUNNING_STATE && AllFSMsArray[0].current_state < WAITING_4_STOPPED_STATE)
		return XTRUE;
	return XFALSE;
}
XSTATUS HARM_TEST_PDL_RegisterNfyRunning(XCONNECTION  xcon,FSM_NFY_RUNNING   func)
{
	
	
	PDL_FSM *pPdlFsm;
	XDEBUG_DEFINE_FUNC(HARM_TEST_PDL_RegisterNfyRunning);
	if(FSM_GetFSMByXcon(xcon,&pPdlFsm ))
		return XSTATUS_ERROR;
	XDEBUG_HIGH_REPORT_1(0u, "pPdlFsm->running_cb=%X", pPdlFsm->running_cb);
	pPdlFsm->running_cb=func;
	XDEBUG_HIGH_REPORT_1(0u, "pPdlFsm->running_cb=%X", pPdlFsm->running_cb);
	return XSTATUS_OK;
}
XSTATUS HARM_TEST_PDL_RegisterNfyEOF(XCONNECTION  xcon,FSM_NFY_EOF   func)
{	
	
	PDL_FSM *pPdlFsm;
	XDEBUG_DEFINE_FUNC(HARM_TEST_PDL_RegisterNfyEOF);
	if(FSM_GetFSMByXcon(xcon, &pPdlFsm))
		return XSTATUS_ERROR;
	XDEBUG_HIGH_REPORT_1(0u, "pPdlFsm->eof_cb=%X", pPdlFsm->eof_cb);
	pPdlFsm->eof_cb=func;
	XDEBUG_HIGH_REPORT_1(0u, "pPdlFsm->eof_cb=%X", pPdlFsm->eof_cb);
	return XSTATUS_OK;
}
XSTATUS HARM_TEST_PDL_RegisterNfyError(XCONNECTION  xcon,FSM_NFY_ERROR   func)
{
	PDL_FSM *pPdlFsm;
	
	XDEBUG_DEFINE_FUNC(HARM_TEST_PDL_RegisterNfyError);
	
	if(FSM_GetFSMByXcon(xcon, &pPdlFsm))
		return XSTATUS_ERROR;
	XDEBUG_HIGH_REPORT_1(0u, "pPdlFsm->error_cb = %X",pPdlFsm->error_cb);		
	pPdlFsm->error_cb=func;	
	XDEBUG_HIGH_REPORT_1(0u, "pPdlFsm->error_cb = %X",pPdlFsm->error_cb);
	return XSTATUS_OK;
}
XSTATUS HARM_TEST_PDL_RegisterNfyFinished(XCONNECTION  xcon,FSM_NFY_FINISHED   func)
{
	
	PDL_FSM *pPdlFsm;
	XDEBUG_DEFINE_FUNC(HARM_TEST_PDL_RegisterNfyFinished);
	if(FSM_GetFSMByXcon(xcon,/*&i*/&pPdlFsm))
		return XSTATUS_ERROR;
	XDEBUG_HIGH_REPORT_1(0u, "pPdlFsm->finished_cb= %X",pPdlFsm->finished_cb);
	pPdlFsm->finished_cb=func;
	XDEBUG_HIGH_REPORT_1(0u, "pPdlFsm->finished_cb = %X",pPdlFsm->finished_cb);
	return XSTATUS_OK;
}
XSTATUS FSM_GetFSMByXcon(XCONNECTION  xcon,/*int *index*/ PDL_FSM **pPdlFsm)
{
	int i=0;

	XDEBUG_DEFINE_FUNC(FSM_GetFSMByXcon);
	XDEBUG_HIGH_REPORT_1(0u, "xcon:  = %X",xcon);
	
	for(i=0;i<MAX_FSM_INSTANCES;i++)
	{
		if(AllFSMsArray[i].xcon==xcon)
		{
			
			*pPdlFsm=&AllFSMsArray[i];

			return XSTATUS_OK;
		}
			
	}
	

	return XSTATUS_ERROR;

}

PDL_EVENT switch_MS_State(MS_ITEM_STATE      newState)
{
	switch(newState)
	{
		case MS_ITEM_STATE_LAST:
		case MS_ITEM_STATE_INVALID:
			return PDL_EVENT_IDLE;
		case MS_ITEM_OPENED:
			return PDL_EVENT_MS_OPENED;
		case MS_ITEM_PREPARED:
			return PDL_EVENT_MS_PREPARED;
		case MS_ITEM_RUNNING:
			return PDL_EVENT_MS_RUNNING;
		case MS_ITEM_STOPPED:
			return PDL_EVENT_MS_STOPPED;
		case MS_ITEM_CLOSED:
			return PDL_EVENT_MS_CLOSED;
		case MS_ITEM_ERROR:
			return PDL_EVENT_MS_ERROR;
		case MS_ITEM_UNSOLICITED_ERROR:
			return PDL_EVENT_MS_UNSOLICITED_ERROR;
		default:
			return PDL_EVENT_IDLE;

	}


}
void HARM_NfyState(XCONNECTION	       xcon,
					MS_STATUS	       error_state_status,
					MS_ITEM_STATE      newState)
{

	PDL_FSM_MSG pdl_msg;
	
	if(error_state_status)
		pdl_msg.error_state_status=error_state_status;
	
	FSM_GetFSMByXcon(xcon, &(pdl_msg.fsm));
		
	pdl_msg.pdl_fsm_event=switch_MS_State(newState);
	
	X_NDS_OS_Send_MessageEx(PdlTestTaskHandle,(void *) &pdl_msg,sizeof(PDL_FSM_MSG));
	if(pdl_msg.pdl_fsm_event==PDL_EVENT_MS_RUNNING)
	{
		Vod_ID_setFileName(gDestFileTemp);
	//	RUNNING();		
	}
	if(pdl_msg.pdl_fsm_event==PDL_EVENT_MS_STOPPED)
	{
		//Vod_ID_setFileName(gDestFileTemp);
		STOPPING_DL();		
	}
	return;
		
}
void MSEofReached(XCONNECTION xcon, XBOOL is_end_of_file) 
{	

	PDL_FSM_MSG pdl_msg;
	XDEBUG_DEFINE_FUNC(MSEofReached);
	XDEBUG_HIGH_REPORT_1(0u, "is_end_of_file = %d", is_end_of_file);

	if(is_end_of_file)
	{
	
		FSM_GetFSMByXcon(xcon, &(pdl_msg.fsm));
		
		pdl_msg.pdl_fsm_event=PDL_EVENT_MS_EOF;
		X_NDS_OS_Send_MessageEx(PdlTestTaskHandle,(void *) &pdl_msg,sizeof(PDL_FSM_MSG));
	}
	

}
void TEST_TASK(void)
{
	
	PDL_FSM_MSG pdl_msg;

	XDEBUG_DEFINE_FUNC(TEST_TASK);
	XDEBUG_HIGH_REPORT_0(0u, " TEST_TASK1");
	
	
	while(1)
	{		
		if(X_NDS_OS_Get_MessageEx(PdlTestTaskHandle,(void*)&pdl_msg,sizeof(PDL_FSM_MSG)))	
		{
			XDEBUG_HIGH_REPORT_1(0u, "TEST_TASK1 xcon=%d",pdl_msg.fsm->xcon);
			return;
		}		
		XDEBUG_HIGH_REPORT_1(0u, "TEST_TASK1 xcon=%d",pdl_msg.fsm->xcon);
		PDL_HARM_FSM(/*&*/pdl_msg);
	}
}

XSTATUS PDL_HARM_FSM(PDL_FSM_MSG/***/ message)
{	
	int delay;
	XDEBUG_DEFINE_FUNC(PDL_HARM_FSM);
	XDEBUG_HIGH_REPORT_3(0u,"old state=%d new event=%lu sec2Wait=%d", message.fsm->current_state,message.pdl_fsm_event, message.fsm->sec2Wait);
	delay = X_NDS_OS_Time_Tick_Per_Sec();

	
	switch(message.fsm->current_state) /* States */
	{
		case SM_IDLE_STATE:// state
			switch(message.pdl_fsm_event)/* Events */
			{
				case PDL_EVENT_USER_START_DOWNLOAD: // event					
					message.fsm->current_state = WAITING_4_OPENED_STATE;
					MS_OpenItem(message.fsm->xcon, MS_XCON_TYPE_FILE_TRANSFER, message.fsm->pdl_event_data.start.ms_string);					
				break;					
				default:					
					message.fsm->current_state = SM_IDLE_STATE;

					if(message.fsm->error_cb)
					{
						message.fsm->error_cb(message.fsm->xcon,message.pdl_fsm_event,message.fsm->current_state);
						if(message.fsm->finished_cb)						
							message.fsm->finished_cb(message.fsm->xcon,XTRUE);
						
					}

					break;
			}
			break;
		case WAITING_4_OPENED_STATE: // state
			switch(message.pdl_fsm_event)
			{
				case PDL_EVENT_MS_OPENED:
					
					message.fsm->current_state = WAITING_4_PREPARED_STATE;
					MS_PrepareItem(message.fsm->xcon,"");
					break;					
				default:					

					if(message.fsm->error_cb)
						(message.fsm->error_cb)(message.fsm->xcon,message.pdl_fsm_event,message.fsm->current_state);

					message.fsm->current_state=SM_IDLE_STATE;
					break;
			}	
			break;
		case WAITING_4_PREPARED_STATE:				
			switch(message.pdl_fsm_event)
			{
				case PDL_EVENT_MS_PREPARED:
					
					message.fsm->current_state = WAITING_4_RUNNING_STATE;
					MS_RunItem(message.fsm->xcon);
					break;	
				
				default:

					if(message.fsm->error_cb)
						(message.fsm->error_cb)(message.fsm->xcon,message.pdl_fsm_event,message.fsm->current_state);
					
					message.fsm->current_state = WAITING_4_CLOSED_STATE;
					MS_CloseItem(message.fsm->xcon);
					
					break;
			}	
			break;
		case WAITING_4_RUNNING_STATE:
			switch(message.pdl_fsm_event)
			{
				case PDL_EVENT_MS_RUNNING:
					if(MS_CreateItemMonitor(PDL_XCONN, Monitor_Nty,&monitorRequest, &monitorId1))
					{
						XDEBUG_HIGH_REPORT_0(0u,"!!!!!!!!!!MS_CreateItemMonitor  FAILED!!!!!!!!!!!");		
					}
					else
					{
						XDEBUG_HIGH_REPORT_0(0u,"!!!!!!!!!!MS_CreateItemMonitor  SUCCEED!!!!!!!!!!!");
						MS_StartItemMonitor(monitorId1);
						XDEBUG_HIGH_REPORT_0(0u,"!!!!!!!!!!MS_StartItemMonitor  SEND!!!!!!!!!!!");
					}
					if(message.fsm->running_cb)
					{						
						message.fsm->current_state=WAITING_4_USER_STOP_DL_STATE;
						message.fsm->running_cb(message.fsm->xcon,XTRUE);
						break;
					}

					message.fsm->current_state=WAITING_4_EOF_REACHED_STATE;
					break;	

				default:
					
					if(message.fsm->error_cb)
						(message.fsm->error_cb)(message.fsm->xcon,message.pdl_fsm_event,message.fsm->current_state);

					message.fsm->current_state = WAITING_4_STOPPED_STATE;						
					MS_StopItem(message.fsm->xcon);
										
					break;
			}	
			break;
		case WAITING_4_USER_STOP_DL_STATE:
			switch(message.pdl_fsm_event)
			{
				case PDL_EVENT_MS_EOF:
					if(message.fsm->eof_cb)
					{
						message.fsm->current_state=WAITING_4_USER_STOP_DL_STATE;
						(message.fsm->eof_cb)(message.fsm->xcon,XTRUE);					
					}						
					break;
				case PDL_EVENT_USER_STOP_DOWNLOAD:
						X_NDS_OS_Time_Delay ((message.fsm->sec2Wait)*delay);
						XDEBUG_HIGH_REPORT_2(0u,"state=WAITING_4_USER_STOP_DL_STATE event=PDL_EVENT_USER_STOP_DOWNLOAD sec2Wait=%d delay=%d Passed", 
							message.fsm->sec2Wait,delay);
						message.fsm->current_state=WAITING_4_STOPPED_STATE;
						MS_StopItemMonitor(monitorId1);
						MS_DestroyItemMonitor(monitorId1);
						MS_StopItem(message.fsm->xcon);

					break;
				default:

					message.fsm->current_state = WAITING_4_STOPPED_STATE;						
					MS_StopItemMonitor(monitorId1);
					MS_DestroyItemMonitor(monitorId1);
					MS_StopItem(message.fsm->xcon);

					if(message.fsm->error_cb)
						message.fsm->error_cb(message.fsm->xcon,message.pdl_fsm_event,message.fsm->current_state);
					break;
			}
			break;
		case WAITING_4_EOF_REACHED_STATE:
			switch(message.pdl_fsm_event)
			{	
				
				case PDL_EVENT_MS_EOF:
				
					if(message.fsm->eof_cb)
					{
						message.fsm->current_state=WAITING_4_USER_STOP_DL_STATE;
						message.fsm->eof_cb(message.fsm->xcon,XTRUE);						
					}
					else
					{
						MS_StopItemMonitor(monitorId1);
						MS_DestroyItemMonitor(monitorId1);
						message.fsm->current_state=WAITING_4_STOPPED_STATE;
						MS_StopItem(message.fsm->xcon);
					}
					
					break;
				default:
															
					message.fsm->current_state=WAITING_4_STOPPED_STATE;
					MS_StopItem(message.fsm->xcon);						
					
					if(message.fsm->error_cb)
						(message.fsm->error_cb)(message.fsm->xcon,message.pdl_fsm_event,message.fsm->current_state);
					
					break;
			}	
			break;
		case WAITING_4_STOPPED_STATE:
			switch(message.pdl_fsm_event)
			{
				case PDL_EVENT_MS_STOPPED:
					message.fsm->current_state=WAITING_4_CLOSED_STATE;						
					MS_CloseItem(message.fsm->xcon);						
					break;	
				case PDL_EVENT_MS_EOF:
					break;
				default:

					message.fsm->current_state = WAITING_4_CLOSED_STATE;						
					MS_CloseItem(message.fsm->xcon);					
					
					if(message.fsm->error_cb)
						(message.fsm->error_cb)(message.fsm->xcon,message.pdl_fsm_event,message.fsm->current_state);
					
					
					break;
			}	
			break;
		case WAITING_4_CLOSED_STATE:
			switch(message.pdl_fsm_event)
			{
				case PDL_EVENT_MS_CLOSED:
					if(message.fsm->finished_cb)						
							message.fsm->finished_cb(message.fsm->xcon,XTRUE);
					
					message.fsm->current_state = SM_IDLE_STATE;					
					break;	
				
				default:
					message.fsm->current_state = SM_IDLE_STATE;
					if(message.fsm->error_cb)
						message.fsm->error_cb(message.fsm->xcon,message.pdl_fsm_event,message.fsm->current_state);
					
					break;
			}	
			break;

	}
	XDEBUG_HIGH_REPORT_1(0u," new  state=%lu",message.fsm->current_state);	
	return XSTATUS_OK;
}



XSTATUS InitPdlTestTask(void)
{			
	static int initFlag=0;
	MS_STATUS ms_status;
	XDEBUG_DEFINE_FUNC(InitPdlTestTask);	
	
	if(initFlag==1)
		return XSTATUS_ERROR;
	initFlag=1;
	/*XDEBUG_REGISTER(HARM, XTRUE, EXTRA_DEBUG,harm_ver_version_str, XDEBUG_UNIT_TEST_NONE);*/

	XDEBUG_HIGH_REPORT_0(0u,"InitPdlTestTask");
	ms_status=MS_PDL_RegisterNfyState(HARM_NfyState);
	XDEBUG_HIGH_REPORT_1(0u,"InitPdlTestTask ms_status=%d",ms_status);
	ms_status=MS_PDL_RegisterNfyEOF(MSEofReached);
	XDEBUG_HIGH_REPORT_1(0u,"InitPdlTestTask ms_status=%d",ms_status);
	if (X_NDS_OS_CreateProcess("PDL_TEST_TASK",
	   						(X_NDS_OS_MAIN_FUNCTION*)TEST_TASK,
							 XTVHARMONIZER_PRIORITY_7,
							 PDL_TEST_TASK_SIZE,
							 TASK_QUEUE_LENGTH,
							 sizeof(PDL_FSM_MSG),
                             &PdlTestTaskHandle) != X_NDS_OS_STATUS_OK)
	{
		return XSTATUS_ERROR;
	}
	
	return XSTATUS_OK;
}





// pdl_tests.c


void InitXconArray(void)
{
	
	int i;
	
	for(i=0;i<MAX_FSM_INSTANCES;i++)
	{
		AllFSMsArray[i].xcon=0;
		AllFSMsArray[i].current_state=SM_IDLE_STATE;
	}

}

 /* Check to make sure that there's an FSM available */
XSTATUS FSM_PDL_InitFSM(XCONNECTION *xcon,int sec2Wait)
{
	int i=0;
	unsigned long gNotifyBytesProgressed =10485760 /*24064*/;//10mbyte
	monitorRequest.type = MS_MONITOR_TYPE_NFY_PROGRESS_IN_BYTES;
	monitorRequest.min_time_between_notifications=0;	
	monitorRequest.is_min_time_defined=XFALSE;
	monitorRequest.max_time_between_notifications=0	;
	monitorRequest.is_max_time_defined=XFALSE;
	monitorRequest.data.notify_bytes_progressed=(unsigned long)gNotifyBytesProgressed;

	
	

	while((long)(AllFSMsArray[i].xcon)!=0)
	{
		i++;
		if(i==MAX_FSM_INSTANCES)
			 return XSTATUS_ERROR ;
	}
	AllFSMsArray[i].xcon=PDL_XCONN;
	AllFSMsArray[i].sec2Wait=sec2Wait;
	*xcon=AllFSMsArray[i].xcon;
	return XSTATUS_OK;
}
//
//void FSM_FreeFSM(XCONNECTION xcon)
//{
//	PDL_FSM_MSG pdl_msg;
//	FSM_GetFSMByXcon(xcon, &(pdl_msg.fsm));
//	
//	//Print  state
//	if((STATE_FLAG>WAITING_4_PREPARED_STATE) && (STATE_FLAG<WAITING_4_STOPPED_STATE))
//	{
//		pdl_msg.pdl_fsm_event=PDL_EVENT_USER_STOP_DOWNLOAD;
//		X_NDS_OS_Send_MessageEx(PdlTestTaskHandle,(void *) &pdl_msg,sizeof(pdl_msg));
//	}
//	else
//	{
//		pdl_msg.pdl_fsm_event=PDL_EVENT_USER_CLOSE_DOWNLOAD;
//		X_NDS_OS_Send_MessageEx(PdlTestTaskHandle,(void *) &pdl_msg,sizeof(pdl_msg));
//	}
//	
//
//}

XSTATUS setup_test(PDL_FSM **fsm,XCONNECTION xcon)
{		
	XSTATUS xstatus;
	
	xstatus = FSM_GetFSMByXcon(xcon,fsm /*&i*/);
		
	return xstatus;

}
void resetXcon(XCONNECTION xcon)
{
	int i=0;
	for(i=0;i<MAX_FSM_INSTANCES;i++)
	{
		if(AllFSMsArray[i].xcon==xcon)
		{
			AllFSMsArray[i].xcon=0;
			break;
		}
	}
}
XSTATUS PDL_API_Start_Complete_DL(char *itemExtInfo,XCONNECTION xcon)
{
	XSTATUS xstatus;
	
	int delay;
	PDL_FSM_MSG pdl_msg;
	
	unsigned long invalidHandle=-1;
	
	XDEBUG_DEFINE_FUNC(PDL_API_Start_Complete_DL);	
	XDEBUG_HIGH_REPORT_1(0u,"PDL_API_Start_Complete_DL xcon=%X",xcon);
	delay = X_NDS_OS_Time_Tick_Per_Sec();
	xstatus = FSM_GetFSMByXcon(xcon,&pdl_msg.fsm );
	/*xstatus = setup_test(&pdl_msg.fsm,xcon);*/
	if(xstatus)
		return XSTATUS_ERROR;
	XDEBUG_HIGH_REPORT_2(0u,"PDL_API_Start_Complete_DL xcon=%X  pdl_msg.fsm->xcon=%X",xcon,pdl_msg.fsm->xcon);
	/*if(pdl_msg.fsm->current_state!=SM_IDLE_STATE)
		return XSTATUS_ERROR;*/	
	
	//pdl_msg.fsm->xcon=xcon;	
	pdl_msg.fsm->current_state=SM_IDLE_STATE;
	pdl_msg.pdl_fsm_event=PDL_EVENT_USER_START_DOWNLOAD;
	strcpy(pdl_msg.fsm->pdl_event_data.start.ms_string, itemExtInfo);

	while (PdlTestTaskHandle == invalidHandle) 
	{
		 X_NDS_OS_Time_Delay (delay);
	}
		
	xstatus=X_NDS_OS_Send_MessageEx(PdlTestTaskHandle,(void *) &pdl_msg,sizeof(PDL_FSM_MSG));
	
	if(xstatus == X_NDS_OS_STATUS_OK)
	{			
		return XSTATUS_OK;
	}
	else
		return XSTATUS_ERROR;

}
XSTATUS PDL_API_Stop_DL(XCONNECTION xcon)
{
	XSTATUS xstatus;	
	PDL_FSM_MSG pdl_msg;	
	int delay;
	XDEBUG_DEFINE_FUNC(PDL_API_Stop_DL);
	delay = X_NDS_OS_Time_Tick_Per_Sec();
	//X_NDS_OS_Time_Delay(delay);
	XDEBUG_HIGH_REPORT_0(0u,"PDL_API_Stop_DL have been called");

	xstatus = FSM_GetFSMByXcon(xcon,&pdl_msg.fsm );	
	XDEBUG_HIGH_REPORT_2(0u,"xcon= %d xstatus=%d",xcon,xstatus);
	if(xstatus)
		return XSTATUS_ERROR;
//	pdl_msg.fsm->xcon=xcon;	
//	pdl_msg.fsm->current_state=SM_IDLE_STATE;
	pdl_msg.pdl_fsm_event=PDL_EVENT_USER_STOP_DOWNLOAD;
	xstatus=X_NDS_OS_Send_MessageEx(PdlTestTaskHandle,(void *) &pdl_msg,sizeof(pdl_msg));

	
	if(xstatus==X_NDS_OS_STATUS_OK)
	{
		
		
		return XSTATUS_OK;
	}
	else
		return XSTATUS_ERROR;

}


//XSTATUS PDL_API_Start_DL_Till_Running(char *itemExtInfo,int sec2Wait) 
//{
//	int delay;
//	PDL_FSM_MSG msg;
//	XCONNECTION xcon;
//	int RUNNING=1;
//	int EndOfDownload=0;
//	XDEBUG_DEFINE_FUNC(PDL_API_Start_DL_Till_Running)
//
//	
//	delay = X_NDS_OS_Time_Tick_Per_Sec();
//	
//	setup_test(itemExtInfo,&msg.fsm,&xcon);
//
//	msg.fsm->xcon=xcon;
//	msg.fsm->current_state=SM_IDLE_STATE;
//	msg.pdl_fsm_event = PDL_EVENT_USER_START_DOWNLOAD;
//	strcpy(msg.fsm->pdl_event_data.start.ms_string, itemExtInfo);
//	while (PdlTestTaskHandle == -1)
//	{
//		 X_NDS_OS_Time_Delay (3*delay);
//	}
//	X_NDS_OS_Send_MessageEx(PdlTestTaskHandle,(void *) &msg,sizeof(msg));
//		
//	return XSTATUS_OK;
//	
//
//}
//XSTATUS PDL_API_Start_DL_Till_EOF(char *itemExtInfo,int sec2Wait) 
//{
//	int delay;
//	PDL_FSM_MSG msg;
//	XCONNECTION xcon;
//	int RUNNING=0;
//	int EndOfDownload=1;
//	XDEBUG_DEFINE_FUNC(PDL_API_Start_DL_Till_EOF)
//
//	
//	delay = X_NDS_OS_Time_Tick_Per_Sec();
//	
//	setup_test(itemExtInfo,&msg.fsm,&xcon/*,RUNNING,EndOfDownload*/);
//	//FSM_GetFSMByXcon(PDL_XCONN,&(msg.fsm) /*&i*/);
//	msg.fsm->xcon=xcon;
//	msg.fsm->current_state=SM_IDLE_STATE;
//	msg.pdl_fsm_event = PDL_EVENT_USER_START_DOWNLOAD;
//	strcpy(msg.fsm->pdl_event_data.start.ms_string, itemExtInfo);
//	while (PdlTestTaskHandle == -1)
//	{
//		 X_NDS_OS_Time_Delay (3*delay);
//	}
//	X_NDS_OS_Send_MessageEx(PdlTestTaskHandle,(void *) &msg,sizeof(msg));
//		
//	return XSTATUS_OK;
//	
//
//}
void IMPORT_MD_IndexConverterCb(void* tag,INDEX_CONVERTER_CALLBACK_EVENT event1,XSTATUS stat)
{
	XDEBUG_DEFINE_FUNC(IMPORT_MD_IndexConverterCb)
	XDEBUG_HIGH_REPORT_2(0u,"IMPORT_MD_IndexConverterCb stat=%d event=%d",stat,event1);
	switch(event1)
	{
	case E_INDEX_CONVERTER_CALLBACK_EVENT_DONE:
		IndexConverterDone=1;
		break;
	case E_INDEX_CONVERTER_CALLBACK_EVENT_ABORTED:
		IndexConverterDone=2;
		break;
	case E_INDEX_CONVERTER_CALLBACK_EVENT_ERROR:
		IndexConverterDone=2;
		break;
	default:
		IndexConverterDone=2;
		break;
	}
}

// XSTATUS ImportNffFile(XCONNECTION xcon,char *filename,char *mdFileDirectory,unsigned long streamFileSize)
// {
	
	// INDEX_CONVERTER_FS_INFO fsInfo;
	// INDEX_CONVERTER_VERIFIER_INFO verifierInfo;
	// INDEX_CONVERTER_MD_INFO mdInfo;
	// int delay;
	// int tag;
	// XSTATUS status;
	
	// XDEBUG_DEFINE_FUNC(ImportNffFile);

	// delay = X_NDS_OS_Time_Tick_Per_Sec();
	////strcpy(filename,"A:\\asset4\\indexobj.nff");
	// XDEBUG_LOW_REPORT_1(0u ,"Metadata  file = %s",filename);
	// tag=1;
	// XI64SetLong(&mdInfo.streamFileSize,0,streamFileSize/*325187924*//*1361F954*/); 
	// strcpy(fsInfo.indexFilePath,filename);
	// verifierInfo.assetIdLength = 0; 
	// verifierInfo.fecmLength = 0;
	// verifierInfo.isFecmValid = XFALSE;
	// verifierInfo.xconnection = XCONNECTION_INVALID;	
	// strcpy((char*)mdInfo.mdFileDirectory,mdFileDirectory/*"A:\\asset4"*/ );/*Target path*/ 

	// status = INDEX_CONVERTER_Convert(fsInfo,
									// verifierInfo,
									// mdInfo,
									// IMPORT_MD_IndexConverterCb,
									// XNULL);
	
	// XERR_GO(status == XSTATUS_OK);
	
	// while(IndexConverterDone==0)
	// {
		 // X_NDS_OS_Time_Delay (delay);
	// }
	// XDEBUG_LOW_REPORT_0(0u ,"Metadata files are been processed ...");

	// XDEBUG_EXIT_POINT;
	// if(IndexConverterDone==1)
	// {
		// XDEBUG_LOW_REPORT_0(0u ,"Metadata_files IMPORT are been succeed ...");
		// return XSTATUS_OK;
	// }
	// XDEBUG_LOW_REPORT_0(0u ,"Metadata_files IMPORT are been failed ...");
	// return XSTATUS_ERROR;

// }

/*****************************************************************************
	Copyright (C) 2008  : NDS Ltd.

	P R O P R I E T A R Y        C O N F I D E N T I A L

	The copyright of this document is vested in NDS Ltd. without whose prior
	written permission its contents must not be published,adapted
	or reproduced in any form or disclosed or issued to any third party.

	===========================================================================
	\Imxlmentation details:

	===========================================================================
	\File       : xlTimer.c
	\Created    : Mai 07, 2009
	\Author     : C^c C^v
\*****************************************************************************/

/* INCLUDES *******************************************************************/
//#include <string.h> 
/* for memcpy */
//#include <stdio.h> 
/* for sprintf */
#include "xdebug_ng.h"
#include "ple_config.h"
#include "xtvser_common.h"
#include "xtvtypes.h"
#include "xtvlite.h"
#include "xtvliteh.h"
#include "ucos.h"
#include "xlTask.h"
/* XDEBUG definitions */
XDEBUG_DEFINE_FILE(__FILE__,HARM)


/* Define the XL Task queue */
OS_EVENT *XL_EV_QUEUE;
/* Define the XL task stack*/
static ULONG xlTaskStack[XL_TASK_STACK_SIZE / 4];
/*define XL queue*/
static void *xl_queue[XLQ_SIZE];
/* defines */

/*
	Define macros for standard and NDS-UK identification strings.
*/


#ifndef DSS_PLATFORM
#define COREDriverDebug XTV_Harm_trace
#endif
static const char * XL_MESSAGE_STRING[] = 
{
	"XL_MESSAGE_TYPE_UNDEFINED",
	"XL_MESSAGE_TYPE_RETURN_SYNC",
	"XL_MESSAGE_TYPE_RASP_EVENT",
	"XL_MESSAGE_LV_OPEN",
	"XL_MESSAGE_LV_STOPPED",
	"XL_MESSAGE_PB_OPEN",
	"XL_MESSAGE_PB_CLOSED",
	"XL_MESSAGE_REC_OPEN",
	"XL_MESSAGE_REC_CLOSED",
	"XL_MESSAGE_RB_PB_OPEN",
	"XL_MESSAGE_RB_PB_CLOSED",
	"XL_MESSAGE_RB_PB_EOF",
	"XL_MESSAGE_RB_REC_OPEN",
	"XL_MESSAGE_RB_REC_CLOSED",
	"XL_MESSAGE_TICK_EVENT",
	"XL_MESSAGE_OPEN_PLAY_IN_LIVE",
	"XL_MESSAGE_FREE_PLAY_IN_LIVE",
    "XL_MESSAGE_HANDLE_SPLICE_PMT",
	"XL_MESSAGE_JUST_TO_SAY_I_LOVE_XL_TASK"
};
/* Define the XL Task queue */
OS_EVENT *XL_TIMER_EV_QUEUE;
/* Define the XL task stack*/
static ULONG xlTimerTaskStack[XL_TIMER_TASK_STACK_SIZE / 4];
extern XULONG tag;
XULONG checkShared(XCONNECTION live, XCONNECTION rec);
static XULONG xl_state_flags = 0;
void XLTask (void *pdata){

	XDEBUG_DEFINE_FUNC(XLTask)

	UBYTE     os_err;
	OSMsg 	  *pMsg;
	XCONNECTION xCon;
	ULONG		absPos;
	static XCONNECTION live_xcon = (XCONNECTION)0, play_xcon = (XCONNECTION)0, 
		rb_xcon = (XCONNECTION)0, rec_xcon = (XCONNECTION)0, rb_rec_xcon = (XCONNECTION)0;
	XSTATUS xlStatus = XSTATUS_OK;
	XL_MESSAGE_TYPE event;
	XUCHAR rec_file_name[TARGET_MAX_FILE_NAME], pb_file_name[TARGET_MAX_FILE_NAME];
	PL_ID pl_id = ILLEGAL_PL_ID;
	SO_HANDLE so_handle = ILLEGAL_SO_HANDLE;
#ifndef XTVSER_CONFIG_PROJECT_HARM_CORE
	/* Wait for the task syncronisation semaphore */
	OSSemPend (task_sync_sem, 0,  &os_err);
	/* Now return the semaphore back to the system */
	(void)OSSemPost(task_sync_sem);
#endif
	
	/* Wait till the task queue is ready */
	while (1)
	{
		pMsg = OSQPend(XL_EV_QUEUE, 0, &os_err);	
		/* If using a pending mailbox then get the function status and return it to the sender */
		/*if (pMsg->mailbox)*/
		
		/*XDEBUG_ASSERT(pMsg && (pMsg->msg_ev == XL_MESSAGE_TICK_EVENT || !pMsg->msg_pl || (xCon=((XL_MESSAGE_PAYLOAD*)pMsg->msg_pl)->xCon))); */// mind the assignment

		event = (XL_MESSAGE_TYPE)pMsg->msg_ev;
		if (XL_MESSAGE_TICK_EVENT!=event) {
			xCon = ((XL_MESSAGE_PAYLOAD*)pMsg->msg_pl)->xCon;
			XDEBUG_HIGH_REPORT_2(0u, "Received event: %s for xCon %d", XL_MESSAGE_STRING[pMsg->msg_ev], xCon);
			PLE_TEST_GetPLID(xCon, &pl_id);
			
		}
		if (pl_id==ILLEGAL_PL_ID)
		{
			//not yet open on this level (messages get from XH and some pl. created only on XH
		}
		switch (event)
		{
			case XL_MESSAGE_OPEN_PLAY_IN_LIVE:
#ifdef MOR_PLATFORM
		    XL_OpenPlayInLive((*((XCONNECTION*)pMsg->msg_pl)));
#else
			XDEBUG_ASSERT_ZERO("Not implemented");
#endif
		    break;
		case XL_MESSAGE_FREE_PLAY_IN_LIVE:
#ifdef MOR_PLATFORM
		    XL_FreePlayInLive((*((XCONNECTION*)pMsg->msg_pl)));
#else
			XDEBUG_ASSERT_ZERO("Not implemented");
#endif
		    break;
		    
		case XL_MESSAGE_HANDLE_SPLICE_PMT:
#ifdef MOR_PLATFORM
		    CoreHandleSplicePMTTransfer(pMsg->msg_pl);
#else
			XDEBUG_ASSERT_ZERO("Not implemented");
#endif
		    break;

			case XL_MESSAGE_TICK_EVENT:        
				if (xl_state_flags & XLSTATE_RBPB)
				{					 PLE_TEST_UpdateRbPbRange(rb_xcon);				}		
#ifdef DSS_PLATFORM // no need of these in MOR currently
				if (tag)
				{						PLE_GetPlayPosition(tag,&absPos);					}
#endif
				break;
			case XL_MESSAGE_TYPE_RASP_EVENT:
				break;
			case XL_MESSAGE_LV_OPEN:
				xl_state_flags |= XLSTATE_LIVE;
				live_xcon = xCon;
				/*if (PLE_TEST_IsRB(pl_id))
				{
				too late here, moved to XH_LiveOpen
					PLE_TEST_ConvertPlaylist(pl_id, E_PL_LIVE, LIVE_FILENAME);
				}*/
				break;
			case XL_MESSAGE_LV_STOPPED:
					
					XDEBUG_ASSERT(pl_id!=ILLEGAL_PL_ID);
					if (PLE_TEST_IsRB(pl_id))
					{
						xlStatus = PLO_GetSoHandleFromPlId(pl_id, &so_handle);
						XDEBUG_ASSERT(xlStatus==XSTATUS_OK && so_handle!=ILLEGAL_SO_HANDLE);
						xlStatus = SO_UpdateSOType(so_handle, SO_LIVE, XFALSE);
						XDEBUG_ASSERT(xlStatus==XSTATUS_OK);
					}
					else
					{
						PLE_TEST_SetGlobalHandle(ILLEGAL_PL_ID);
						PLE_TEST_Store(xCon, ILLEGAL_PL_ID);
					}

				live_xcon = (XCONNECTION)0;
				xl_state_flags &= ~XLSTATE_LIVE;
				break;
			case XL_MESSAGE_REC_OPEN:
				xl_state_flags |= XLSTATE_REC;
				rec_xcon = xCon;
				strncpy(rec_file_name, &((XL_MESSAGE_PAYLOAD*)pMsg->msg_pl)->fileName, TARGET_MAX_FILE_NAME);
				if (strncmp(rec_file_name, RB_FILENAME, 2)==0)
				{
					xl_state_flags |= XLSTATE_RBREC; //TODO statuses etc
					rb_rec_xcon = xCon;
					PLE_TEST_GetPLID(live_xcon, &pl_id);
					XDEBUG_ASSERT(pl_id!=ILLEGAL_PL_ID);
					xlStatus = PLO_GetSoHandleFromPlId(pl_id, &so_handle);
					XDEBUG_ASSERT(xlStatus==XSTATUS_OK && so_handle!=ILLEGAL_SO_HANDLE);
					xlStatus = SO_UpdateSOType(so_handle, SO_RECORD, XTRUE);
					XDEBUG_ASSERT(xlStatus==XSTATUS_OK);
					
				}
				break;
			case XL_MESSAGE_REC_CLOSED:
				xl_state_flags &= ~XLSTATE_REC;
				rec_xcon = (XCONNECTION)0;
				if (strncmp(rec_file_name, RB_FILENAME, 2)==0)
				{
					xl_state_flags &= ~XLSTATE_RBREC;
					rb_rec_xcon = (XCONNECTION)0;
					PLE_TEST_GetPLID(live_xcon, &pl_id);
					XDEBUG_ASSERT(pl_id!=ILLEGAL_PL_ID);
					xlStatus = PLO_GetSoHandleFromPlId(pl_id, &so_handle);
					XDEBUG_ASSERT(xlStatus==XSTATUS_OK && so_handle!=ILLEGAL_SO_HANDLE);
					xlStatus = SO_UpdateSOType(so_handle, SO_RECORD, XFALSE);
					XDEBUG_ASSERT(xlStatus==XSTATUS_OK);
				}
				
				break;
			case XL_MESSAGE_PB_OPEN:
				xl_state_flags |= XLSTATE_PB;
				play_xcon = xCon;
				strncpy(pb_file_name, &((XL_MESSAGE_PAYLOAD*)pMsg->msg_pl)->fileName, TARGET_MAX_FILE_NAME);
				if (PLE_TEST_IsRB(pl_id))
				{
						XDEBUG_ASSERT(strncmp(pb_file_name, rec_file_name, TARGET_MAX_FILE_NAME)==0);
						xl_state_flags |= XLSTATE_RBPB;
						xlStatus = PLO_GetSoHandleFromPlId(pl_id, &so_handle);
						XDEBUG_ASSERT(xlStatus==XSTATUS_OK && so_handle!=ILLEGAL_SO_HANDLE);
						xlStatus = SO_UpdateSOType(so_handle, SO_PLAY, XTRUE);
						XDEBUG_ASSERT(xlStatus==XSTATUS_OK);
						//PLE_TEST_ConvertPlaylist(pl_id, E_PL_PLAY, &pb_file_name);
				}
				break;
			case XL_MESSAGE_PB_CLOSED:
				xl_state_flags &= ~XLSTATE_PB;
				if (PLE_TEST_IsRB(pl_id))
				{
						xl_state_flags &= ~XLSTATE_RBPB;
						/*
						might be too late here, moved onto xh_playstop
						xlStatus = PLO_GetSoHandleFromPlId(pl_id, &so_handle);
						XDEBUG_ASSERT(xlStatus==XSTATUS_OK && so_handle!=ILLEGAL_SO_HANDLE);
						xlStatus = SO_UpdateSOType(so_handle, SO_PLAY, XFALSE);
						XDEBUG_ASSERT(xlStatus==XSTATUS_OK);
						*/
				}
				else
				{
						PLE_TEST_SetGlobalHandle(ILLEGAL_PL_ID);
						PLE_TEST_Store(xCon, ILLEGAL_PL_ID);
				}
				//xl_state_flags &= ~XLSTATE_RBPB; // TODO condition this
				play_xcon = (XCONNECTION)0;
				break;
			case XL_MESSAGE_RB_PB_OPEN:				
				xl_state_flags |= XLSTATE_RBPB;
				XDEBUG_ASSERT_ZERO("Unexpected message");
				break;
			case XL_MESSAGE_RB_PB_CLOSED:
				xl_state_flags &= ~XLSTATE_RBPB;
				XDEBUG_ASSERT_ZERO("Unexpected message");
				break;
			case XL_MESSAGE_RB_PB_EOF:
				//TODO ASSERTS QUANTUM SATIS
				
				if (xl_state_flags&XLSTATE_RBPB)
				{
					xl_state_flags &= ~XLSTATE_RBPB;
					XM_C2L((xCon)?xCon:play_xcon);
				}
				else
				{
					XDEBUG_HIGH_REPORT_0(0u, "Note we're get this while not in RB PB!");
				}
				break;
			case XL_MESSAGE_RB_REC_OPEN:
				xl_state_flags |= XLSTATE_RBREC;
				rb_rec_xcon = xCon;
				XDEBUG_ASSERT_ZERO("Unexpected message");
				break;
			case XL_MESSAGE_RB_REC_CLOSED:
				xl_state_flags &= ~XLSTATE_RBREC;
				rb_rec_xcon = (XCONNECTION)0;
				
				break;
			default:
				XDEBUG_ASSERT_ZERO("Undefined event");
				break;
		}
		/* Free the messagebuffer if there is a message */
		if (pMsg)
		{
			OSFreeMsgBuffer(pMsg);
		}
	}
	return;
}

void	XL_tickEvent(void)
{

	OSQEasyPost(NULL,
	(UBYTE)0, 
	XL_EV_QUEUE,
	XL_API,
	XL_TASK,
	(ULONG)XL_MESSAGE_TICK_EVENT);
	
}

/*XL_raspEventCallback()
	//we got the event
	//we check the pts
	//if it's out pts, we
*/

XSTATUS XLTimerInitOsResources(void) {

	XDEBUG_DEFINE_FUNC(XLTimerInitOsResources)

	XSTATUS stat = XSTATUS_OK;
	OS_STATUS	osStatus = OS_NO_ERR;
//#ifdef XTVSER_CONFIG_PROJECT_HARM_CORE

	osStatus = OSAddTask(XLTimerTask, XL_TIMER_TASK_PRIORITY,
	xlTimerTaskStack, XL_TIMER_TASK_STACK_SIZE);
	if (osStatus == OS_NO_ERR)	
	{
		XDEBUG_LOW_REPORT_0(0u, "XLTimerTask created");
	}
	else
	{
		XDEBUG_ERROR_0(0u, "XLTimerTask creation failed");
		stat = XSTATUS_ERROR;
	}

//#endif 
	return stat;
}
//#ifdef XTVSER_CONFIG_PROJECT_HARM_CORE

void XLTimerTask (void *pdata){

	XDEBUG_DEFINE_FUNC(XLTimerTask)
	/* send message every 500 mSec */
	while (1)
	{
		OSTimeDly(TIMER_DELAY);
		XL_tickEvent();
		
	}
}
//#endif
XSTATUS XLInitOsResources() 
 {

    XDEBUG_DEFINE_FUNC(XLInitOsResources)
		OS_STATUS	osStatus = OS_NO_ERR;
    XSTATUS stat = XSTATUS_OK;
	XL_EV_QUEUE = OSQCreate(xl_queue, XLQ_SIZE);
		if (!XL_EV_QUEUE)		{
			XDEBUG_ERROR_0(0u, "xlTask creation failed");
			return XSTATUS_ERROR;
		}
	osStatus = OSAddTask(XLTask, XL_TASK_PRIORITY,
              xlTaskStack, XL_TASK_STACK_SIZE);
		if (osStatus == OS_NO_ERR)	
	{
		XDEBUG_LOW_REPORT_0(0u, "xlTask created");
	}
	else
	{
		XDEBUG_ERROR_0(0u, "xlTask creation failed");
		stat = XSTATUS_ERROR;
	}
    return stat;
}

XULONG XL_isRBPB(XCONNECTION xcon)
{
	return (xl_state_flags & XLSTATE_RBPB);
}

XULONG XL_isPB(XCONNECTION xcon)
{
	return (xl_state_flags & XLSTATE_PB);
}


XULONG checkShared(XCONNECTION live, XCONNECTION rec)
{
	XH_PROGRAM_DESCRIPTOR lpd, rpd;
	XH_STATUS status;
	int i;
	XDEBUG_ASSERT(live|rec);
	status = DEVMGR_GetXConProgramDescriptor(live, &lpd);
	XDEBUG_ASSERT(status == XH_OK);
	status = DEVMGR_GetXConProgramDescriptor(rec, &rpd);
	XDEBUG_ASSERT(status == XH_OK);
	if (lpd.numPids!=rpd.numPids)
		return 0;
	for (i=0;i<lpd.numPids;i++)
	{
		if ((lpd.pidList[i].pid!=rpd.pidList[i].pid)||(lpd.pidList[i].pidType!=rpd.pidList[i].pidType))
			return 0;
	}
	return 1;
}

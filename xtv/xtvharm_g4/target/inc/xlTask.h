/*****************************************************************************\
  Copyright (C) 2008  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  \Implementation details:

  ===========================================================================
  \File       : xlTimerTask.h
  \Created    : March 16, 2009
  \Author     : ItzikD :)
 \*****************************************************************************/
#ifndef XL_TASK_H
#define XL_TASK_H 

/* tasks defines */

#define XL_TASK_PRIORITY			23 /* (31) */ /*for now*/
#define XL_TASK_STACK_SIZE			8192
#define XL_TASK_QUEUE_LENGTH		100
#define XLQ_SIZE               (100u)
#define XL_TASK            (0xdau)
#define XL_API							(0xdbu)

#define XL_TIMER_TASK_PRIORITY			(252u) /*for now*/
#define XL_TIMER_TASK_STACK_SIZE			8192
#define XL_TIMER_TASK_QUEUE_LENGTH		100
#define XL_TIMERQ_SIZE               (100u)
#define XL_TIMER_TASK				(0xdcu)


#define TIMER_DELAY (100u)  /* Time to delay for sending ticks to the main task , means 100 ms, ain't it*/
#define TIMER_PERIOD TIMER_DELAY*4

#define XLSTATE_OFF 0x00000000
#define XLSTATE_LIVE 0x00000001
#define XLSTATE_REC 0x00000002
#define XLSTATE_RBREC 0x00000004
#define XLSTATE_PB 0x00000008
#define XLSTATE_RBPB 0x00000010

extern void XLTask (void *pdata);
/* core task synchronisation semaphore */
extern OS_EVENT *task_sync_sem;
extern OS_EVENT *XL_EV_QUEUE;
extern void XLTimerTask (void *pdata);
XSTATUS	XLInitOsResources(void);
XSTATUS XLTimerInitOsResources(void) ;
void	XL_tickEvent(void);
XULONG XL_isRBPB(XCONNECTION xCon);
XULONG XL_isPB(XCONNECTION xcon);
extern OS_EVENT *XL_TIMER_EV_QUEUE;

/*strings below - be careful when editing this here*/
typedef enum {
  XL_MESSAGE_TYPE_UNDEFINED = 0,
	XL_MESSAGE_TYPE_RETURN_SYNC,
	XL_MESSAGE_TYPE_RASP_EVENT,
	XL_MESSAGE_LV_OPEN,
	XL_MESSAGE_LV_STOPPED,
	XL_MESSAGE_PB_OPEN,
	XL_MESSAGE_PB_CLOSED,
	XL_MESSAGE_REC_OPEN,
	XL_MESSAGE_REC_CLOSED,
	XL_MESSAGE_RB_PB_OPEN,
	XL_MESSAGE_RB_PB_CLOSED,
	XL_MESSAGE_RB_PB_EOF,
	XL_MESSAGE_RB_REC_OPEN,
	XL_MESSAGE_RB_REC_CLOSED,
	XL_MESSAGE_TICK_EVENT,
    XL_MESSAGE_OPEN_PLAY_IN_LIVE,
    XL_MESSAGE_FREE_PLAY_IN_LIVE,
    XL_MESSAGE_HANDLE_SPLICE_PMT,
	XL_MESSAGE_JUST_TO_SAY_I_LOVE_XL_TASK
} XL_MESSAGE_TYPE;

typedef struct
{
  XCONNECTION				xCon;
	TAG fileHandle;
	XUCHAR fileName[TARGET_MAX_FILE_NAME];
} XL_MESSAGE_PAYLOAD;




#endif

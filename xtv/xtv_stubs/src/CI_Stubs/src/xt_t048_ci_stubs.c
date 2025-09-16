/*****************************************************************************\
  Copyright (c) NDS Limited 2007
  
  P R O P R I E T A R Y & C O N F I D E N T I A L
  
  The copyright of this code and related documentation together with
  any other associated intellectual property rights are vested in
  NDS Limited and may not be used except in accordance with the terms
  of the licence that you have entered into with NDS Limited
  Use of this material without an express licence from NDS Limited
  shall be an infringement of copyright and any other intellectual
  property rights that may be incorporated with this material.
  */
/*****************************************************************************\
  \Implementation details: Stub
  
  
\*****************************************************************************/
  
/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */

/* project include files */
#include "xt_t048_ci_stubs.h"
#include "xt_t048_ci_stubs_utils.h"

/*****************************************************************************\
  \Definitions
\*****************************************************************************/

typedef struct _TIMER_STRUCT
{
	XULONG TimerID;
	MW_ALARM_CALLBACK* pCBFunc;
}TIMER_STRUCT;

/*****************************************************************************\
  \Constants
\*****************************************************************************/

/*****************************************************************************\
  \Variables
\*****************************************************************************/

static TIMER_STRUCT pTimers[20];

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/

PRVFUNC void TimerProc(unsigned long hwnd,unsigned int  uMsg, 
					   unsigned int idEvent,unsigned long dwTime);

/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/

/*===========================================================================*/
PUBFUNC void XT_T048_COMMON_IMPL_AlarmInit()
{
	int i = 0;
	for (i=0;i<20;i++)
	{
		pTimers[i].TimerID = 0xFFFFFFFF;
	}
}
                                                                
/*===========================================================================*/
PUBFUNC XSTATUS XMW_ALARM_COMMON_IMPL_Set(_in_ const XDURATION           time_offset,
								  _in_ MW_ALARM_CALLBACK   pCb_function,
								  _out_ MW_ALARM_TAG *pAlarm_tag)
{
	int i = 0;
	XULONG nTimerID = 0xFFFFFFFF;

	nTimerID = XT_T048_COMMON_IMPL_UTILS_SetTimer(XNULL,0,time_offset, TimerProc);

	if(nTimerID!=0xFFFFFFFF)
	{
		for(i=0; i<20; i++)
		{
			if(pTimers[i].TimerID == 0xFFFFFFFF)
			{
				pTimers[i].TimerID=nTimerID;
				pTimers[i].pCBFunc = pCb_function;
				*pAlarm_tag = pTimers+i;
				break;
			}
		}
	}

	return X_OK;
}

/*===========================================================================*/
PUBFUNC XSTATUS XMW_ALARM_COMMON_IMPL_Cancel(_in_ MW_ALARM_TAG alarm_tag)
{
	int i =0;
	for(i=0; i<20 && (alarm_tag != XNULL); i++)
	{
		if(pTimers[i].TimerID == ((TIMER_STRUCT*)(alarm_tag))->TimerID)
		{
			XT_T048_COMMON_IMPL_UTILS_KillTimer(XNULL,pTimers[i].TimerID);
			pTimers[i].TimerID = 0xFFFFFFFF;
			break;
		}
	}

	return X_OK;
}

/*===========================================================================*/
PUBFUNC XSTATUS XMW_ALARM_COMMON_IMPL_Query(_in_  MW_ALARM_TAG         alarm_tag,
									_out_ XDURATION           *remaining_time,
									_out_ MW_ALARM_CALLBACK   *ppCb_function)
{
	int i =0;
	for(i=0; i<20 && (alarm_tag != XNULL); i++)
	{
		if(pTimers[i].TimerID == ((TIMER_STRUCT*)(alarm_tag))->TimerID)
		{
			*remaining_time	= 1;
			*ppCb_function=pTimers[i].pCBFunc;
			break;
		}	
	}
	return X_OK;
}

/*===========================================================================*/
PUBFUNC XSTATUS XMW_TIME_COMMON_IMPL_ConvertToLocal(XTIME utc_time,
													XTIME* pLocal_time)
{
	if(pLocal_time != XNULL)
	{
		pLocal_time->time = utc_time.time + 7200;
		pLocal_time->milli = utc_time.milli;
	}
	else
	{
		return X_ERROR;
	}
}

/*---------------------------------------------------------------------------*/      
PRVFUNC void TimerProc(unsigned long hwnd,
					  unsigned int  uMsg, 
					  unsigned int idEvent,
					  unsigned long dwTime)
{
	int i = 0;

	for(i=0;i<20;i++)	
	{
		if(idEvent == pTimers[i].TimerID)
		{
			pTimers[i].pCBFunc(pTimers+i);
			pTimers[i].TimerID = 0xFFFFFFFF;
			break;
		}
	}
}


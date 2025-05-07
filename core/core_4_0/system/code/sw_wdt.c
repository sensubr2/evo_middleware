/*****************************************************************************
*  Copyright © 2006: NDS Limited
*
*  P R O P R I E T A R Y & C O N F I D E N T I A L
*
*  The copyright of this code and related documentation together with any
*  other associated intellectual property rights are vested in NDS Limited
*  and may not be used except in accordance with the terms of the licence
*  that you have entered into with NDS Limited. Use of this material without
*  an express licence from NDS Limited shall be an infringement of copyright
*  and any other intellectual property rights that may be incorporated with
*  this material.
*
******************************************************************************
*
*  Project Name 	:  CORE
*  Task/Module Name     :  Software Watchdog Timer
*  File Name		:  sw_wdt.c
*  Author		:  PVR_INTERGRATION_TEAM
*  Originated		:  10 Feb 2011
*
*  Description		:  Provides the facility for a Client to register
*						  with the Watchdog Timer.
*						  The Watchdog Timer provides a recovery mechanism
*						  for STB software lock ups.
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:	1.0  $$Author:	 PVR Integration Team  $$Date:	 Feb 10 2011 14:36:20  $
*
******************************************************************************/
/* General includes */
#include "type.h"
#include "ucos.h"

/* HDI includes */
#include "hditype.h"
#include "hdisys.h"

/* API includes */
#include "apitype.h"
#include "apixdbg.h"
#include "apirtc.h"

/* Intramodule includes */
#include "coredbg.h"
#include "rtc.h"
#include "sw_wdt.h"

#ifdef FEATURE_PERSIST_CRITICAL_ERROR
#include "diag_error_logging.h"
#endif

/* ULive00854217 */
#ifdef SW_WATCHDOG_SUPPORT

#define BIT_POSITION_INVALID	(0xFF)
#define NUM_OF_BITS_IN_BYTE        (8)

/* Configurable use to set MAX TIME OUT period for task response */
#ifndef SW_WDT_MAX_TIMEOUT_IN_SECS
#define SW_WDT_MAX_TIMEOUT_IN_SECS  (2*60) /* One minute */
#endif

#define SW_WDT_CLRBIT(__WORD__, __BIT_POS__) (__WORD__ &= ~(1U << __BIT_POS__))
#define SW_WDT_SET_ALL_BITS(__WORD__, __BIT_ID_COUNT) (__WORD__=(1 << __BIT_ID_COUNT) - 1)
/* PROTOTYPES */

/* Global Variables */
/* global variable use to set the taskes are alive or dead */
static ULONG g_ui32SwWdtTaskAliveSetBit;
static UBYTE g_ui8TaskBitIdCount;
static ULONG g_ui32StartTimeInSecs;			/* Take current time in sec, while starting watch dog timer */

static UBYTE g_task_id_list[sizeof(ULONG)*NUM_OF_BITS_IN_BYTE] = {0};
static ULONG f_event[sizeof(ULONG)*NUM_OF_BITS_IN_BYTE] = {0};

/* Static  */
static ULONG SW_WDT_GetCurrentTimeInSecs ( void );
static void SW_WDT_STBReboot ( void );
static BOOLEAN SW_WDT_IsAllTaskAlive ( void );

/*******************************************************************************
 *
 *	Function Name : SW_WDT_GetCurrentTimeInSecs
 *	Description   : UTILS API use get current time in seconds
 *	Parameters	  : None
 *	Changes 	  :
 *	Returns 	  : current time in seconds
 *
 ******************************************************************************/
static ULONG SW_WDT_GetCurrentTimeInSecs ( void )
{
	return (OSTimeGet()/NUMBER_OF_OS_TICKS_PER_SECOND);
}


/*******************************************************************************
 *
 *	Function Name : SW_WDT_Init
 *	Description   : API is used to init the software watch dog timer
 *	Parameters	  : void
 *	Changes 	  :
 *	Returns 	  : void
 *
 ******************************************************************************/
void SW_WDT_Init ( void )
{
	g_ui8TaskBitIdCount = 0;
	g_ui32StartTimeInSecs = SW_WDT_GetCurrentTimeInSecs ( );
}

/****************************************************************************
 *
 *	Function Name : SW_WDT_STBReboot
 *	Description   : This function performs a reboot of the STB.
 *	Input Params  : none
 *	Output Params : none
 *	Changes 	  : Nothing
 *	Returns 	  : Nothing
 *
 ****************************************************************************/
static void SW_WDT_STBReboot ( void )
{
/*CQ:1263993*/
#ifndef DEBUG
    SW_WDT_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "SW_WDT_STBReboot", "g_ui32SwWdtTaskAliveSetBit=0x%x",
                g_ui32SwWdtTaskAliveSetBit));
    OSTimeDly(100);
    HDIResetSTB();
#else
   
    ULONG *crash = NULL;

    SW_WDT_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "SW_WDT_STBReboot", "Forcible crash in Debug mode!!! g_ui32SwWdtTaskAliveSetBit=0x%x",
                g_ui32SwWdtTaskAliveSetBit));
    OSTimeDly(100);
    *crash = 0x123;
#endif    
}

/*******************************************************************************
 *
 *	Function Name : SW_WDT_GetTaskBitPosition
 *	Description   : API is call from client, its use to the regitered task bit position
 *	Parameters	  : task label
 *	Changes 	  : g_ui8TaskBitIdCount
 *	Returns 	  : status
 *
 ******************************************************************************/
UBYTE SW_WDT_GetTaskBitIdPosition ( void )
{
	UBYTE ui8TaskBitIdPosition;

	ui8TaskBitIdPosition= g_ui8TaskBitIdCount;

    if(g_ui8TaskBitIdCount < ((sizeof(ULONG)) * NUM_OF_BITS_IN_BYTE))
    {
	g_ui8TaskBitIdCount++;
    }
    else
    {
	ui8TaskBitIdPosition = BIT_POSITION_INVALID;
        SW_WDT_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "SW_WDT_GetTaskBitIdPosition",
                    "FATAL!!! All slots to monitor the tasks are finished"));
    }

    SW_WDT_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "SW_WDT_GetTaskBitIdPosition",
                "task_id=%u ui8TaskBitIdPosition=%d max_slots=%d",
                CORE_GET_TASK_ID,ui8TaskBitIdPosition, ((sizeof(ULONG)) * NUM_OF_BITS_IN_BYTE)));

	g_task_id_list[ui8TaskBitIdPosition] = CORE_GET_TASK_ID;

	/* The Bit positin will return to each register task, count will increament after return */
	return (ui8TaskBitIdPosition);
}

/*******************************************************************************
 *
 *	Function Name : SW_WDT_SetAlive
 *	Description   : API is call from client, its use to monitor the task is alive or dead
 *	Parameters	  : task label
 *	Changes 	  : g_ui32SwWdtTaskAliveSetBit
 *	Returns 	  : status
 *
 ******************************************************************************/
	STATUS SW_WDT_SetAlive ( UBYTE _ui8TaskBitPosition, ULONG event)

{
	STATUS status = OK;

    SW_WDT_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "SW_WDT_SetAlive", "clearing the bit position _ui8TaskBitPosition = %d",
                _ui8TaskBitPosition));
    /* Macro will clear all given task bit position i.e, set to zero. */
	SW_WDT_CLRBIT (g_ui32SwWdtTaskAliveSetBit, _ui8TaskBitPosition);
	f_event[_ui8TaskBitPosition] = event;
	return status;
}


/*******************************************************************************
 *
 *	Function Name : SW_WDT_IsAllTaskAlive
 *	Description   : API is used to check the task is alive
 *	Parameters	  :
 *	Changes 	  :
 *	Returns 	  :
 *
 ******************************************************************************/
static BOOLEAN SW_WDT_IsAllTaskAlive ( void )
{
	BOOLEAN status = FALSE;

	if ( g_ui32SwWdtTaskAliveSetBit == 0 )
	{
		status = TRUE;
	}
    SW_WDT_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "SW_WDT_IsAllTaskAlive", "status = %s",status?"TRUE":"FALSE"));
	return status;
}

/*******************************************************************************
 *
 *	Function Name : SW_WDT_MonitorAllSubscibedTaskEverySecond
 *	Description   : API is called from RTC task, use monitor all task in every seconds
 *	Parameters	  : none
 *	Changes 	  :
 *	Returns 	  : none
 *
 ******************************************************************************/
void SW_WDT_MonitorAllTaskEverySecond( void )
{
	ULONG ui32CurrentTimeInSecs;
#ifdef FEATURE_PERSIST_CRITICAL_ERROR	
	static BOOLEAN to_write = TRUE;
	UBYTE idx = 0;
	UBYTE err[CRITICAL_ERROR_MSG_SIZE] = {0};
	ULONG bit = g_ui32SwWdtTaskAliveSetBit;
	UBYTE bits = sizeof(ULONG)*NUM_OF_BITS_IN_BYTE;
#endif

	/* Getting current time in Secs */
	ui32CurrentTimeInSecs = SW_WDT_GetCurrentTimeInSecs( );

	if ( SW_WDT_IsAllTaskAlive( ) == TRUE)
	{
		/* Reset */
		g_ui32StartTimeInSecs = ui32CurrentTimeInSecs;
		SW_WDT_SET_ALL_BITS(g_ui32SwWdtTaskAliveSetBit, g_ui8TaskBitIdCount);
	}

    SW_WDT_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "SW_WDT_IsAllTaskAlive",
                "g_ui32StartTimeInSecs=%d ui32CurrentTimeInSecs=%d SW_WDT_MAX_TIMEOUT_IN_SECS=%d",
                g_ui32StartTimeInSecs, ui32CurrentTimeInSecs, SW_WDT_MAX_TIMEOUT_IN_SECS));

	/* Checking is all task alive in max time out period */
	if ( ( ui32CurrentTimeInSecs - g_ui32StartTimeInSecs ) >= SW_WDT_MAX_TIMEOUT_IN_SECS )
	{
#ifdef FEATURE_PERSIST_CRITICAL_ERROR
		if(to_write == TRUE)
		{
			for(idx=0; idx<bits; idx++)
			{
				if(bit & (1 << idx))
				{
					sprintf(err, "Event=x%x, Task=%d is not alive since %d seconds",
							f_event[idx], g_task_id_list[idx], (ui32CurrentTimeInSecs - g_ui32StartTimeInSecs));
					STORE_CRITICAL_ERROR(err, TRUE);
					to_write = FALSE;
					break;
				}
			}
		}
#else
		SW_WDT_STBReboot ( );
#endif	
		
	}
}
#else
UBYTE dummy_var;
#endif /* SW_WATCHDOG_SUPPORT */



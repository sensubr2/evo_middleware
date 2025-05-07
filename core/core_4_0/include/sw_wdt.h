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
*  Project Name        	:  CORE 
*  Task/Module Name    :  Software Watchdog Timer
*  File Name           	:  sw_wdt.h
*  Author              		:  PVR_INTERGRATION_TEAM
*  Originated          	:  10 Feb 2011
*
*  Description         :  Provides the facility for a Client to register
*                         with the Watchdog Timer.
*                         The Watchdog Timer provides a recovery mechanism
*                         for STB software lock ups.
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.0  $$Author:   PVR Integration Team  $$Date:   Feb 10 2011 14:36:20  $
*
******************************************************************************/

#ifndef SW_WDT_INCLUDED
#define SW_WDT_INCLUDED

/* INCLUDES */

/* DEFINES */

/* PROTOTYPES */
void SW_WDT_Init ( void );
UBYTE SW_WDT_GetTaskBitIdPosition ( void );
STATUS SW_WDT_SetAlive ( UBYTE _ui8TaskBitPosition, ULONG event);
void SW_WDT_MonitorAllTaskEverySecond ( void );

/* EXTERNS */

#endif /* SW_WDT_INCLUDED */


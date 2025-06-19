/*****************************************************************************
*  Copyright (c) 2001  : NDS - News Digital Systems
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in News Digital Systems Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  PSC Light
*  Task/Module Name    :  Serial Debug Module
*  File Name           :  debuglog.c
*  Author              :  Trevor Whinmill
*  Originated          :  20/11/03
*
*  Description         :  Debug message wrapper
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.0  $$Author:   satisha  $$Date:   Sep 22 2006 19:26:24  $
*
******************************************************************************/

#include <stdarg.h>
#include <stdio.h>
#include <string.h>

#include "xt_t048.h"

#include "debuglog.h"
#include "tdate.h"

#ifdef PSC_SERIAL_DEBUG

#ifdef WIN32
/*extern void __stdcall OutputDebugStringA(const char *lpOutputString);*/
void EPGS_OutputDebugString(const char *szFormat,...);
#define SEND_DEBUG_STRING(a) { EPGS_OutputDebugString(a);} (void)0
#else
#define SEND_DEBUG_STRING(a) XMW_Printf ((XUCHAR*)a)
/*#define SEND_DEBUG_STRING(a) printf(a)*/
#endif

static char psc_buf[1024] = "PSCLITE :";
#define MSG_OFFSET 9

/*********************************************************************/
/* Function: PSC_debuglogf      		                             */
/*                                                                   */
/* Description: Output debug message with header and format string   */
/*				and any parameters.									 */
/*                                                                   */
/* Returns:                                                          */
/*   XTRUE      when time notify has been received from the core.    */
/*   XFALSE     otherwise			                                 */
/*                                                                   */
/* Parameters:                                                       */
/*  const char*   IN String to output to serial port.                */
/*  [argument]... IN Optional arguements to insert in the string.    */   
/*																	 */
/*********************************************************************/

int PSC_debuglogf(const char *fmt, ...)
{
    int i = MSG_OFFSET;
    va_list alist;

#if 0
    static XBOOL enabled = XFALSE;

    if(enabled == XFALSE)
    {
        APIEnableDebugOutput(DEBUG_FROM_XTVSERV, TRUE);
        enabled = XTRUE;
    }
#endif
    
    XTIME current_time = { 0, 0 };
    TDATE_GREGORIAN gregorian_time;
    XMW_TIME_GetCurrent(&current_time);
    TDATE_ToGregorian(current_time, &gregorian_time);
    
    i += sprintf(psc_buf + i, "%02d:%02d:%02d; ", gregorian_time.hours, gregorian_time.mins, gregorian_time.secs);
    
    va_start(alist, fmt);
    
    i += vsprintf(psc_buf + i, fmt, alist);
    
    va_end(alist);

    i += sprintf(psc_buf + i, ";\n");
    
    SEND_DEBUG_STRING(psc_buf);
 

    return i;
}


/*
{  \
  XTIME current_time = { 0, 0 }; \
  XMW_TIME_GetCurrent(&current_time); \
  printf("%d;", current_time.time); \
printf (a); printf("\n");} (void)0  
#endif*/

#endif /* PSC_SERIAL_DEBUG */

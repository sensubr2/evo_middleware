/*****************************************************************************
*  Copyright (c) 2004-2005  : NDS Ltd.
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  EPGServices
*  Task/Module Name    :  EPGServices
*  File Name           :  debugtrace.cpp
*  Author              :  ibriskma
*  Originated          :  2005/09/04  8:36:00 GMT
*
******************************************************************************/

#ifdef PSC_SERIAL_DEBUG

#include <stdarg.h>
#include <stdio.h>
#include <string.h>

extern "C"
{
  #include "xt_t048.h"
  #include "tdate.h"
}

#include "debugtrace.hpp"

#ifdef WIN32
//extern "C" void __stdcall OutputDebugStringA(const char *lpOutputString);
extern "C" void EPGS_OutputDebugString(const char *szFormat,...);
#define PRINT_STRING(a) { EPGS_OutputDebugString(a);} (void)0
#else
#define PRINT_STRING(a) XMW_Printf ((XUCHAR*)a)
//#define PRINT_STRING(a) printf (a)
#endif

static char psc_buf[1024] = "EPGS@NDS:";
#define PREFIX_OFFSET 9

static const char* LevelStr[] = {"", "MUST_INFO", "INFO", "WARNING", "ERROR", "FATAL_ERROR"};
static const char* ComponentStr[] = {"DB", "AUTOBOOKER", "CATALOG", "CLIENT", "UTILS", "PVR", "CONFLICT", "SEMS",};

tTraceLevel tTraceDebug::levels_[8];

int tTraceDebug::current_level_;
int tTraceDebug::current_component_;

//---------------------------------------------------------------------------
// Class: tTraceDebug
// Method: Print
// Purpose:
// Arguments:
//---------------------------------------------------------------------------
int tTraceDebug::Print(const char *format, va_list lst)
{
  int i = PREFIX_OFFSET;
  int comp_pos = -1;
  
  XTIME current_time = { 0, 0 };
  TDATE_GREGORIAN gregorian_time;
  XMW_TIME_GetCurrent(&current_time);
  TDATE_ToGregorian(current_time, &gregorian_time);

  while(current_component_)
  {
    current_component_ = current_component_ >> 1;
    comp_pos++;
  }

  if (comp_pos == -1)
    return 0;

  if (levels_[comp_pos] & current_level_)
  { 
    int lev_pos = 0;
    if (current_level_ & TRACE_MUST_INFO)
      lev_pos = 1;
    else if (current_level_ & TRACE_INFO)
      lev_pos = 2;
    else if (current_level_ & TRACE_WARNING)
      lev_pos = 3;
    else if (current_level_ & TRACE_ERROR)
      lev_pos = 4;
    else if (current_level_ & TRACE_FATAL_ERROR)
      lev_pos = 5;
    
    i += sprintf(psc_buf + i, "%02d:%02d:%02d; %s; %s; ", gregorian_time.hours, gregorian_time.mins, gregorian_time.secs, ComponentStr[comp_pos], LevelStr[lev_pos]);

    i += vsprintf(psc_buf + i, format, lst);
  
    i += sprintf(psc_buf + i, ";\n");
  
    PRINT_STRING(psc_buf);
  }
  
  return i;
}//Print

#endif

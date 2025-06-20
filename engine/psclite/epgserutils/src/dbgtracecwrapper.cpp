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
*  File Name           :  DbgtraceCwrapper.cpp
*  Author              :  ibriskma
*  Originated          :  2005/09/04  8:35:57 GMT
*
******************************************************************************/

#ifdef PSC_SERIAL_DEBUG

extern "C"
{
  #include "dbgtracecwrapper.h"
}

#include "debugtrace.hpp"

void SetTraceLevel(tTraceComponent component, tTraceLevel level)
{
  tTraceDebug::SetTraceLevel(component, level);
}

void SetType(tTraceComponent component, tTraceLevel level)
{
  tTraceDebug::SetType(component, level);
}

int DebugPrint(tTraceComponent component, tTraceLevel level, const char *format, ...)
{
     
  va_list alist;
  va_start(alist, format);
  int result =  tTraceDebug::Print(component, level, format, alist);
  va_end(alist);
  return result;
}

int DebugPrint2(const char *format, ...)
{
    
  va_list alist;
  va_start(alist, format);
  int result =  tTraceDebug::Print(format, alist);
  va_end(alist);
  return result;
}

#endif

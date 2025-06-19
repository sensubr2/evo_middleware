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
*  File Name           :  debugtrace.hpp
*  Author              :  ibriskma
*  Originated          :  2005/09/04  8:35:53 GMT
*
******************************************************************************/

#ifndef DEBUG_TRACE_HPP
#define DEBUG_TRACE_HPP

extern "C"
{
  #include "dbgtracecwrapper.h"
}

#ifdef PSC_SERIAL_DEBUG

#include <stdarg.h>
// -----------------------------------------------------------------------
// Class name:  tTraceDebug
// Description:	 
// Base class: 
// -----------------------------------------------------------------------
class tTraceDebug 
{
public:
  static void SetTraceLevel(tTraceComponent component = TRACE_ALL, tTraceLevel level = TRACE_FULL)
  {
    int comp_int = (int)component;

    for (int i=0;i<8;i++)
    {
      if (comp_int & 1)
        levels_[i] = level;
      comp_int = (int)comp_int >> 1;
    }
  }
  static void SetType(tTraceComponent component, tTraceLevel level)
  {
    current_level_ = level;
    current_component_ = component;
  }

  static int Print(const char *format, ...)
  {
    va_list alist;
    va_start(alist, format);
    int result = tTraceDebug::Print(format, alist);
    va_end(alist);
    return result;
  }

  static int Print(tTraceComponent component, tTraceLevel level, const char *format, ...)
  {
    va_list alist;
    va_start(alist, format);
    tTraceDebug::SetType(component,level);
    int result = tTraceDebug::Print(format, alist);
    va_end(alist);
    return result;
  }

  static int Print(tTraceComponent component, tTraceLevel level, const char *format, va_list lst)
  {
    tTraceDebug::SetType(component, level);
    int result = tTraceDebug::Print(format, lst);
    return result;
  }

  static int Print(const char *format, va_list lst);

private:
  static tTraceLevel levels_[8];
  
  static int current_level_;
  static int current_component_;
};//tTraceDebug

#endif

#endif //DEBUG_TRACE_HPP

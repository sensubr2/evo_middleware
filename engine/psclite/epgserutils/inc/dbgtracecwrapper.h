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
*  File Name           :  DbgtraceCwrapper.h
*  Author              :  ibriskma
*  Originated          :  2005/09/04  8:35:50 GMT
*
******************************************************************************/

#ifndef DEBUG_TRACE_C_WRAPPER_H
#define DEBUG_TRACE_C_WRAPPER_H

#if (defined(BCM_MIPS32) && defined(__cplusplus)) ||((defined(ST20ICC) && defined(__cplusplus)) || (!defined(ST20ICC) && !defined(BCM_MIPS32) ))
extern "C" 
{
/* These two enumerations must be define outside of #ifdef to please SDE compiler*/
typedef enum _tTraceLevel {TRACE_DISABLED = 0
                          ,TRACE_MUST_INFO = 1
                          ,TRACE_INFO = 2
                          ,TRACE_WARNING = 4
                          ,TRACE_ERROR = 8
                          ,TRACE_FATAL_ERROR = 16
                          ,TRACE_FULL = 0xFF}
tTraceLevel;

typedef enum _tTraceComponent {TRACE_DB = 1
                              ,TRACE_AUTOBOOKER = 2
                              ,TRACE_CATALOG = 4
                              ,TRACE_CLIENT = 8
                              ,TRACE_UTILS = 16
                              ,TRACE_PVR = 32
                              ,TRACE_CONFLICT = 64
                              ,TRACE_SEMS = 128
                              ,TRACE_ALL = 0xFF}
tTraceComponent;


#ifdef PSC_SERIAL_DEBUG

void SetTraceLevel(tTraceComponent component, tTraceLevel level);
void SetType(tTraceComponent component, tTraceLevel level);
int DebugPrint(tTraceComponent component, tTraceLevel level, const char *format, ...);
int DebugPrint2(const char *format, ...);

#define PSC_TRACE(s) DebugPrint s

#define COMPONENT_TYPE(t)\
  static tTraceComponent component_type__ = t;

#define PSC_TRACE_MUST(s)\
{\
  SetType(component_type__, TRACE_MUST_INFO);\
  DebugPrint2 s;\
}
#define PSC_TRACE_INFO(s)\
{\
  SetType(component_type__, TRACE_INFO);\
  DebugPrint2 s;\
}
#define PSC_TRACE_WARNING(s)\
{\
  SetType(component_type__, TRACE_WARNING);\
  DebugPrint2 s;\
}
#define PSC_TRACE_ERROR(s)\
{\
  SetType(component_type__, TRACE_ERROR);\
  DebugPrint2 s;\
}
#define PSC_TRACE_FATAL(s)\
{\
  SetType(component_type__, TRACE_FATAL_ERROR);\
  DebugPrint2 s;\
}



#else

#define PSC_TRACE(s) {(void)0;}
#define COMPONENT_TYPE(t)
#define PSC_TRACE_MUST(s) {(void)0;}
#define PSC_TRACE_INFO(s) {(void)0;}
#define PSC_TRACE_WARNING(s) {(void)0;}
#define PSC_TRACE_ERROR(s) {(void)0;}
#define PSC_TRACE_FATAL(s) {(void)0;}

#endif /*PSC_SERIAL_DEBUG*/ 

#define PSC_TRACE_RETURN_ERROR(s, err)\
{\
  PSC_TRACE_ERROR(s);\
  return err;\
}

#define PSC_TRACE_IF_ERROR(s, err)\
if (err != XSTATUS_OK)\
{\
  PSC_TRACE_ERROR(s);\
}

#define PSC_TRACE_IF_ERROR_RETURN(s, err)\
if (err != XSTATUS_OK)\
{\
  PSC_TRACE_ERROR(s);\
  return err;\
}
}
#endif/*(defined(ST20ICC) && defined(__cplusplus)) || (!defined (ST20ICC))*/

#endif /*DEBUG_TRACE_C_WRAPPER_H*/

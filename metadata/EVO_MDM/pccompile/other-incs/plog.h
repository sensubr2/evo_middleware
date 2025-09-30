/*****************************************************************************\
  Copyright (C) 2003  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  \Purpose: PLOG API

  ===========================================================================

  \*****************************************************************************/

#ifndef _PLOG_H_
#define _PLOG_H_

/*****************************************************************************\
  \Include files
  \*****************************************************************************/
/* system include files */
#include <stdarg.h>

/* project include files */
#include "xtvtypes.h"

#ifdef __cplusplus
extern "C" {
#endif

    /*****************************************************************************\
      \Definitions
      \*****************************************************************************/

#if defined(XTVSER_FEATURE_PMON_ON)

#define PLOG_SCENARIO(entity, operation, instance) PLOG_Print("scenario", entity, operation, instance, NULL);
#define PLOG_SCENARIO_0(entity, operation, instance, fmt) PLOG_Print("scenario", entity, operation, instance, fmt);
#define PLOG_SCENARIO_1(entity, operation, instance, fmt, p1) PLOG_Print("scenario", entity, operation, instance, fmt, p1);
#define PLOG_SCENARIO_2(entity, operation, instance, fmt, p1, p2) PLOG_Print("scenario", entity, operation, instance, fmt, p1, p2);
#define PLOG_SCENARIO_3(entity, operation, instance, fmt, p1, p2, p3) PLOG_Print("scenario", entity, operation, instance, fmt, p1, p2, p3);
#define PLOG_SCENARIO_4(entity, operation, instance, fmt, p1, p2, p3, p4) PLOG_Print("scenario", entity, operation, instance, fmt, p1, p2, p3, p4);

#define PLOG_MARK(entity, operation, instance) PLOG_Print("mark", entity, operation, instance, NULL);
#define PLOG_MARK_0(entity, operation, instance, fmt) PLOG_Print("mark", entity, operation, instance, fmt);
#define PLOG_MARK_1(entity, operation, instance, fmt, p1) PLOG_Print("mark", entity, operation, instance, fmt, p1);
#define PLOG_MARK_2(entity, operation, instance, fmt, p1, p2) PLOG_Print("mark", entity, operation, instance, fmt, p1, p2);
#define PLOG_MARK_3(entity, operation, instance, fmt, p1, p2, p3) PLOG_Print("mark", entity, operation, instance, fmt, p1, p2, p3);
#define PLOG_MARK_4(entity, operation, instance, fmt, p1, p2, p3, p4) PLOG_Print("mark", entity, operation, instance, fmt, p1, p2, p3, p4);

#define PLOG_TRACE(entity, operation, instance) PLOG_Print("trace", entity, operation, instance, NULL);
#define PLOG_TRACE_0(entity, operation, instance, fmt) PLOG_Print("trace", entity, operation, instance, fmt);
#define PLOG_TRACE_1(entity, operation, instance, fmt, p1) PLOG_Print("trace", entity, operation, instance, fmt, p1);
#define PLOG_TRACE_2(entity, operation, instance, fmt, p1, p2) PLOG_Print("trace", entity, operation, instance, fmt, p1, p2);
#define PLOG_TRACE_3(entity, operation, instance, fmt, p1, p2, p3) PLOG_Print("trace", entity, operation, instance, fmt, p1, p2, p3);
#define PLOG_TRACE_4(entity, operation, instance, fmt, p1, p2, p3, p4) PLOG_Print("trace", entity, operation, instance, fmt, p1, p2, p3, p4);

#define PLOG_REPORT(entity, operation, instance) PLOG_Print("report", entity, operation, instance, NULL);
#define PLOG_REPORT_0(entity, operation, instance, fmt) PLOG_Print("report", entity, operation, instance, fmt);
#define PLOG_REPORT_1(entity, operation, instance, fmt, p1) PLOG_Print("report", entity, operation, instance, fmt, p1);
#define PLOG_REPORT_2(entity, operation, instance, fmt, p1, p2) PLOG_Print("report", entity, operation, instance, fmt, p1, p2);
#define PLOG_REPORT_3(entity, operation, instance, fmt, p1, p2, p3) PLOG_Print("report", entity, operation, instance, fmt, p1, p2, p3);
#define PLOG_REPORT_4(entity, operation, instance, fmt, p1, p2, p3, p4) PLOG_Print("report", entity, operation, instance, fmt, p1, p2, p3, p4);

#define PLOG_ENABLE PLOG_Enable(XTRUE)
#define PLOG_DISABLE PLOG_Enable(XFALSE)
#define PLOG_DUMP PLOG_Dump()
#define PLOG_INIT PLOG_Init()

#else /* !XTVSER_FEATURE_PMON_ON */

#define PLOG_SCENARIO(entity, operation, instance)
#define PLOG_SCENARIO_0(entity, operation, instance, fmt)
#define PLOG_SCENARIO_1(entity, operation, instance, fmt, p1)
#define PLOG_SCENARIO_2(entity, operation, instance, fmt, p1, p2)
#define PLOG_SCENARIO_3(entity, operation, instance, fmt, p1, p2, p3)
#define PLOG_SCENARIO_4(entity, operation, instance, fmt, p1, p2, p3, p4)

#define PLOG_MARK(entity, operation, instance)
#define PLOG_MARK_0(entity, operation, instance, fmt)
#define PLOG_MARK_1(entity, operation, instance, fmt, p1)
#define PLOG_MARK_2(entity, operation, instance, fmt, p1, p2)
#define PLOG_MARK_3(entity, operation, instance, fmt, p1, p2, p3)
#define PLOG_MARK_4(entity, operation, instance, fmt, p1, p2, p3, p4)

#define PLOG_TRACE(entity, operation, instance)
#define PLOG_TRACE_0(entity, operation, instance, fmt)
#define PLOG_TRACE_1(entity, operation, instance, fmt, p1)
#define PLOG_TRACE_2(entity, operation, instance, fmt, p1, p2)
#define PLOG_TRACE_3(entity, operation, instance, fmt, p1, p2, p3)
#define PLOG_TRACE_4(entity, operation, instance, fmt, p1, p2, p3, p4)

#define PLOG_REPORT(entity, operation, instance)
#define PLOG_REPORT_0(entity, operation, instance, fmt)
#define PLOG_REPORT_1(entity, operation, instance, fmt, p1)
#define PLOG_REPORT_2(entity, operation, instance, fmt, p1, p2)
#define PLOG_REPORT_3(entity, operation, instance, fmt, p1, p2, p3)
#define PLOG_REPORT_4(entity, operation, instance, fmt, p1, p2, p3, p4)

#define PLOG_ENABLE
#define PLOG_DISABLE
#define PLOG_DUMP
#define PLOG_INIT 

#endif /* !XTVSER_FEATURE_PMON_ON */

    /* Note: do not use these APIs; use the macros above! */
    /*===========================================================================*/
    /*lint -save -e960 */ /* var_args */
    void PLOG_Print(char * cclass, char * entity, char * operation, int instance, char * fmt, ...);
    /*lint -restore */
    /*!<
      \Description: print a formatted message with the XDEBUG message info at trace level 'level' to the output streams
      \Parameters:
      \- msgInfo : pointer to message info, or NULL if this message has no extra info
      \- level : message trace level - to be compared with the trace level of the message file, group, etc.
      \- format : same as C printf() format and its arguments
      \Returns: XSTATUS_OK if ok, other if failed
      \*===========================================================================*/

    /*===========================================================================*/
    void PMON_Init(void);
    /*!<
      \Description: Initialize PMON
      \Parameters:
      \Returns: void
      \*===========================================================================*/

    /*===========================================================================*/
    void PLOG_Init(void);
    /*!<
      \Description: Initialize PMON
      \Parameters:
      \Returns: void
      \*===========================================================================*/


    /*===========================================================================*/
    void PLOG_Enable(XBOOL enabled);
    /*!<
      \Description: Enables / disables PLOG data collection
      \Parameters:
      \Returns: void
      \*===========================================================================*/

    /*===========================================================================*/
    void PLOG_Dump(void);
    /*!<
      \Description: Dumps the stored PLOG file
      \Parameters:
      \Returns: void
      \*===========================================================================*/



#ifdef __cplusplus
}
#endif

#endif /*_PLOG_H_*/


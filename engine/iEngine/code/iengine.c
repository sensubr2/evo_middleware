/*****************************************************************************
*  Copyright (c) 1995-1999  : NDS Ltd.
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        : iEngine
*  Task/Module Name    : General purpose routines
*  File Name           : iengine.c
*  Author              : Will Gibson
*  Originated          : Will Gibson
*
*  Description         : General purpose routines such as reporting of errors,
*                        warnings and memory usage
*                      :
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.2  $$Author:   kavithap  $$Date:   Dec 26 2005 14:37:38  $
*
******************************************************************************/

#include "ieng_cfg.h"

#ifdef ITV_CA_DEBUG
extern void CaDebugPrintLine(unsigned char *text);
#endif

#if defined(OUTPUT_DEBUG_INFO) || defined(REPORT_WARNINGS)
#include <stdio.h>
#include <string.h>
#include <stdarg.h>
#endif

#include "type.h"
#if API >= 40
#include "xtvtypes.h"
#endif
#include "apitype.h"
#include "api_ieng.h"
#include "iengine.h"

#ifdef _WINDOWS
#define OutputDebugString(x)    OutputDebugStringA(x)
extern void __stdcall OutputDebugStringA(const char *lpOutputString);

/* Outputs to the windows simulator error window */
extern void PrintErrorLine(const char*);
#endif

#ifdef OUTPUT_DEBUG_INFO
#define DEBUG_INFO_BUFFER_LENGTH    (256)

extern void InteractiveSendRs232Info(UBYTE *debug_str);


#if API == 42
extern void CoreDebug(const char *msg_str, ...);
#endif /* API == 42 */
#endif /* OUTPUT_DEBUG_INFO */

/* General purpose URL bufer */
UBYTE g_iengineUrlBuffer[MAX_URL_LENGTH + 1];


#ifdef REPORT_WARNINGS
/*****************************************************************************
*
* Function Name : IEngine_ReportWarning
* Description   : Reports a warning message.  Within the Windows simulator
*                 this will be output to the error window.
*
* Parameters    : fmt - Message format
*                 ... - Variable length argument list
* Changes       :
*
* Returns       :
*
*****************************************************************************/
void IEngine_ReportWarning(char *fmt, ...)
{
    static char buffer[2048];
    va_list args;

    va_start(args, fmt);
    sprintf(buffer, "iEngine: ");
    vsprintf((char *)(buffer + strlen(buffer)), fmt, args);

#ifdef _WINDOWS
    OutputDebugString(buffer);
    PrintErrorLine(buffer);
#else
    InteractiveSendRs232Info((UBYTE *)buffer);
#endif

    va_end(args);
}
#endif /* REPORT_WARNINGS */

#ifdef OUTPUT_DEBUG_INFO
/*****************************************************************************
*
* Function Name : IEngine_OutputDebugInfo
* Description   : Outputs debug information using the RS232 port
*
* Arguments     : IN: fmt - String format
*                 IN: ... - Variable arguments list
* Modifies      :
* Returns       :
*
*****************************************************************************/
void IEngine_OutputDebugInfo(char *fmt, ...)
{
#if defined(ITV_CA_DEBUG) || defined(_WINDOWS) || defined(_ICC)
    static char buffer[DEBUG_INFO_BUFFER_LENGTH];
    va_list args;

    va_start(args, fmt);
    sprintf((char *)buffer, "iEngine: ");
    vsprintf((buffer + strlen(buffer)), fmt, args);

    va_end(args);

#ifdef ITV_CA_DEBUG
    CaDebugPrintLine((unsigned char *)buffer);
#elif defined(_WINDOWS)
    OutputDebugString(buffer);
#else
   InteractiveSendRs232Info((UBYTE *)buffer);
#endif
#endif /* _WINDOWS || _ICC */
}
#endif /* OUTPUT_DEBUG_INFO */

/*****************************************************************************
*
* Function Name : IEngine_ReportError
* Description   : Reports an error message
*
* Parameters    : err_no        - Error number
*                 szDescription - Error message
* Changes       :
*
* Returns       :
*
*****************************************************************************/
void IEngine_ReportError(USHORT err_no, UBYTE *szDescription)
{
#ifdef REPORT_WARNINGS
    IEngine_ReportWarning("ERROR(%d) : %s\n", err_no, (char *)szDescription);
#endif
}

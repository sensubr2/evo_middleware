/*****************************************************************************
*  Copyright (c) 2003 : NDS Ltd
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name     : 
*  Task/Module Name : Kernel 2 (OS)
*  File Name        : ucosDebug.h
*  Author           : Ben Ross
*  Creation Date    : 06/01/2003
*
*  Description      :                        uCOS
*                   : Microcomputer Real-Time Multitasking Operating System
*                   :                 Debug Declarations
*                      
******************************************************************************
*
*  Modification History
*  --------------------
*
*  $Revision:   1.1  $$Author:   cerqueia  $$Date:   Aug 22 2007 16:58:24  $
*
******************************************************************************/

#ifndef UCOSDEBUG_INCLUDED
#define UCOSDEBUG_INCLUDED

/* KERNEL DEBUG OUTPUT THROUGH CORE:
   This feature is only implemented in Core 4.2 at the moment.
   The code which uses this interface in the kernel is enabled only
   if we define DEBUG_TRACE in the make files */
#define KERNEL_LOG_FATAL_ERROR      (0u) /* LQ-Q350 fatal error */
#define KERNEL_LOG_ERROR            (1u) /* LQ-Q350 error */
#define KERNEL_LOG_WARNING          (2u) /* LQ-Q350 warning */
#define KERNEL_LOG_CAUTION          (3u) /* LQ-Q350 caution */
#define KERNEL_LOG_NOTICE           (4u) /* LQ-Q350 notice */
#define KERNEL_LOG_DEBUG            (5u) /* LQ-Q350 debug */
#define KERNEL_LOG_API              (6u) /* LQ-Q350 API tracing */
#define KERNEL_LOG_OTHER            (7u) /* LQ-Q350 other log */

extern void OSDebugLogMessage(const UBYTE severity,
                              const char  *module_name,
                              const char  *function_name, 
                              const ULONG line,
                              const char  *functionality,
                              const char  *msg,
                              va_list     *p_va_list);

extern ULONG OSDebugTaskCountForPriority( USHORT priority );

extern ULONG OSDebugGetSemaphoreCount(void);

extern ULONG OSDebugGetMessageQueueCount(void);

extern ULONG OSDebugGetMailBoxCount(void);


#endif  /* UCOSDEBUG_INCLUDED */


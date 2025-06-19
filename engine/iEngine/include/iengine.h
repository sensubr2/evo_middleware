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
*  Task/Module Name    : General purpose routines header
*  File Name           : iengine.h
*  Author              : Will Gibson
*  Originated          : Will Gibson
*
*  Description         : (header file) General purpose routines such as
*                        reporting of errors, warnings and memory usage
*                      :
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.2  $$Author:   kavithap  $$Date:   Dec 26 2005 14:37:58  $
*
******************************************************************************/ 

#ifndef _IENGINE_H
#define _IENGINE_H

/* Error codes */
#define IERROR_INVALID          ((USHORT)-1)
#define IERROR_UNKNOWN          (USHORT)(1)
#define IERROR_NO_MEMORY_LEFT   (USHORT)(2)
#define IERROR_FILE_NOT_FOUND   (USHORT)(3)


#ifdef REPORT_WARNINGS
extern void IEngine_ReportWarning(char *fmt, ...);
#endif   /* REPORT_WARNINGS */

extern void IEngine_ReportError(USHORT err_no, UBYTE *description);
extern void IEngine_OutputDebugInfo(char *fmt, ...);

#if defined(REPORT_WARNINGS) && defined(OUTPUT_DEBUG_INFO)
extern UBYTE *IENGINE_DumpIENGINEMemStats(void);
#endif

extern char *iEngine_GetVersion(void);

/* General purpose URL buffer */
extern UBYTE g_iengineUrlBuffer[];

#endif /* _IENGINE_H */

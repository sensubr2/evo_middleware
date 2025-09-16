/*****************************************************************************\
  Copyright (C) 2003  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  \Implementation details:

  ===========================================================================
  VSS file:    $Workfile: xdbg_printf.c $    $Revision: 21 $
  VSS last change:    $Author: Szak $    $Date: 10/16/03 9:30 $    $Modtime: 10/15/03 13:44 $

\*****************************************************************************/


#include <stdarg.h>
#ifndef __KERNEL__
#include <stdio.h>
#endif /* __KERNEL__*/

#include "xtvporting.h" 
#include "xtvfs.h"
#include "xtvdisk.h"
#include "xtvfs_xdebug.h"
#ifdef XTVFS_UNIT
XDEBUG_DEFINE_FILE("xdbg_printf.c",XFS)
#endif
void XDBG_Printf( const char *format, ...)
{
	char str[300];
#ifdef XTVFS_UNIT
	XDEBUG_DEFINE_FUNC(XDBG_Printf)
#endif
#ifndef MASS_PRODUCTION
	va_list	marker;
	va_start( marker, format );
#ifndef XTVFS_UNIT
	XDEBUG_Xtvfs_Msg( (char *)format, marker);
#else
	vsprintf(str, format, marker);
	XDEBUG_LOW_REPORT_1(0u,"%s",str);
#endif
	va_end( marker );
#else	
	ARGSUSED_PVOID((PFVOID)format);
#endif
	ARGSUSED_PVOID((PFVOID)str);
}


XTVFSSTATUS XTVFS_Report_XDAT(
	XDAT_TEST test,
	XDAT_LOG_LEVEL level,
	char *format,
	...)
{
	return (XTVFS_SUCCEED);
#if 0	/* wrong use of va_start */
    va_list marker;
    void    *parm[10];
    int     i;
    XSTATUS stat;

    /* print to debug log in case of a problem in addition to XDAT report */
    va_start( marker, format );
    for (i=0; i<10; i++) {
        parm[i] = va_arg(marker, char *);
    }
    /* report to XDAT */
    stat = XDAT_LOG_Store2(E_XDAT_COMPONENT_XTVFS, test, level, format,
                           parm[0], parm[1], parm[2], parm[3], parm[4],
                           parm[5], parm[6], parm[7], parm[8], parm[9] );
    va_end( marker );

    if ( XSTATUS_OK == stat ) {
        return (XTVFS_SUCCEED);
    }
    else {
        return (XTVFS_ERROR);
    }
#endif	
}



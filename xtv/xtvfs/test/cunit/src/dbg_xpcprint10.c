/****************************************************************************
	(C) NDS Technologies Israel, Ltd., 2000
	All rights reserved

	Project:		XTV
	Module:			XTVFS
  File:       PcPrint10.c
  Author:     Semion Zak

  Description:  XTVFS disk format

  Last changed by $Author: Szak $
  $Modtime: 7/29/04 14:01 $
  $Revision: 1 $
  $History: XPcPrint10.c $
 * 
 * *****************  Version 1  *****************
 * User: Szak         Date: 8/04/04    Time: 18:05
 * Created in $/Tree/MODULES/XTVSer/XTVFS_Ph3.2/Platform/Platform_lnx/src
 * 
 * *****************  Version 1  *****************
 * User: Szak         Date: 1/05/04    Time: 12:36
 * Created in $/Tree/MODULES/XTVSer/XTVFS/xdebug/src
 * 
 * *****************  Version 5  *****************
 * User: Szak         Date: 11/28/01   Time: 3:12p
 * Updated in $/XTV/XTV_2_0/Modules/XTVFS/Test
 * 
 * *****************  Version 4  *****************
 * User: Szak         Date: 1/01/01    Time: 11:31a
 * Updated in $/XTV/XTV_0_5/Modules/XTVFS/PC/SRC
 * return to printf in place of o_printf
****************************************************************************/
 
#include <stdio.h>
#include <stdarg.h>
#include "xtvtypes.h"
#include "xtvfs_xdebug.h"

typedef void* V10[10];

void XDBG_Printf( const char *format, ...)
{
	va_list	marker;
	void	*parm[10];
	int		i;

	va_start( marker, format );
	for (i=0; i<10; i++) {
		parm[i] = va_arg(marker, char *);
	}
	printf(format,
				parm[0], parm[1], parm[2], parm[3], parm[4], 
				parm[5], parm[6], parm[7], parm[8], parm[9] );
	va_end( marker );
}

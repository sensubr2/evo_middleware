/****************************************************************************
	(C) NDS Technologies Israel, Ltd., 2000
	All rights reserved
 
	Project:		XTV
	Module:			XTVFS
	File:			XI64h.c
	Author:			Semion Zak, Noam Inbari
	Date:			11/10/2000
 
	Description:	Poor men OO 64 bit long platform independent interface. 
					Implementation is platform dependent.
					hardware implementation
	Last changed by $Author: Szak $ 
	$Modtime: 10/10/03 11:35a $ 
	$Revision: 1 $ 
 
****************************************************************************/
#ifndef __KERNEL__
#include "xtvfs_common.h"
#include "xtvtypes.h"
#include <string.h>
#include <stdlib.h>
#include <stdio.h>
#include <assert.h>
#include <math.h>
/* Platform independent functions */

void XI64Set(XI64* ptarget, XI64* porigin)
{
	if(porigin) {
		*ptarget = *porigin;
	} else {
		ptarget->DontUseIt[0] = 0;
		ptarget->DontUseIt[1] = 0;
	}
}

XBOOL64	XI64Equal(XI64* ptarget, XI64* porigin)
{
	return (XBOOL64)((ptarget->DontUseIt[0] == porigin->DontUseIt[0]) &&
					 (ptarget->DontUseIt[1] == porigin->DontUseIt[1]));
}

XBOOL64	XI64Equal0(XI64* ptarget)
{
	return (XBOOL64)((ptarget->DontUseIt[0] == 0) &&
					 (ptarget->DontUseIt[1] == 0));
}
/* character representation, 10 based */
char*	XI64ToChar(XI64* ptarget)
{
	XLONG  high;
	XULONG low;
	static char s_buffer[50];

	if(ptarget) {
		XI64GetLong(ptarget, &high, &low);
		sprintf(s_buffer,"(%ld, %lu)", high, low);
	} else
		strcpy(s_buffer, "00");
	return s_buffer;
}
#endif /* __KERNEL__ */

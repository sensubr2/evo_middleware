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
#include <stdlib.h>
#include <stdio.h>
#include <assert.h>
#include <math.h>
#include <string.h>
#else
#include <linux/string.h>
#include <linux/kernel.h>
#endif /*__KERNEL__*/
#include "xtvtypes.h"
#include "xtvfs_common.h"
/* Platform independent functions */

void XI64Set(XI64* ptarget, const XI64* porigin)
{
	if(porigin) {
		*ptarget = *porigin;
	} else {
		ptarget->DontUseIt[0] = 0;
		ptarget->DontUseIt[1] = 0;
	}
}

XBOOL64	XI64Equal(const XI64* ptarget, const XI64* porigin)
{
	return (XBOOL64)((ptarget->DontUseIt[0] == porigin->DontUseIt[0]) &&
					 (ptarget->DontUseIt[1] == porigin->DontUseIt[1]));
}

XBOOL64	XI64Equal0(const XI64* ptarget)
{
	return (XBOOL64)((ptarget->DontUseIt[0] == 0) &&
					 (ptarget->DontUseIt[1] == 0));
}
/* character representation, 10 based */
static void XI64ToCharBuf(const XI64* ptarget, char *buffer)
{
	XLONG  high;
	XULONG low;
	if(ptarget) {
		XI64GetLong(ptarget, &high, &low);
		sprintf(buffer,"(%ld, %lu)", high, low);
	} else {
		strcpy(buffer, "00");
	}
}

char*	XI64ToChar(const XI64* ptarget)
{
	static char s_buffer[50];
	XI64ToCharBuf(ptarget, s_buffer);
	return s_buffer;
}

/* character representation, 10 based
    This function is equal to XI64ToChar but use its 
    own s_buffer in order to enable printing two XI64 in the same print.
*/
char*	XI64ToChar1(const XI64* ptarget)
{
	static char s_buffer[50];
	XI64ToCharBuf(ptarget, s_buffer);
	return s_buffer;
}

char*	XI64ToChar2(const XI64* ptarget)
{
	static char s_buffer[50];
	XI64ToCharBuf(ptarget, s_buffer);
	return s_buffer;
}

/* character representation, 10 based 
This function is equal to XI64ToChar and XI64ToChar2 but use its 
own s_buffer in order to enable printing three XI64 in the same print.
*/
char*	XI64ToChar3(const XI64* ptarget)
{
	static char s_buffer[50];
	XI64ToCharBuf(ptarget, s_buffer);
	return s_buffer;
}



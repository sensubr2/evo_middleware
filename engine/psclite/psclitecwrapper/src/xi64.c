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
*  File Name           :  xi64.c
*  Author              :  ibriskma
*  Originated          :  2005/05/19 15:22:34 GMT
*
******************************************************************************/

#include "xtvtypes.h"
#include <string.h>
#include <stdlib.h>
#include <stdio.h>
#include <assert.h>
#include <math.h>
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
char* XI64ToChar(const XI64* ptarget)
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


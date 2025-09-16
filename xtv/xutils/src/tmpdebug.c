/*****************************************************************************
*  Copyright (c) 2000  : NDS - News Digital Systems
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in News Digital Systems Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name			:  XUTILS
*  Task/Module Name		:
*  File Name			:  tmpdebug.c
*  Author				:  Yigal Reiss
*  Originated			:  
******************************************************************************/
#include "tmpdebug.h"
#include "xt_t048.h"

#ifdef DEBUG /* should compile only if in debug mode */
 
/*
* check the value of val.
* prints str if the check fails
* aborts if the check fails and the abort flag is on
*/
void tmpdbg_assert(void * val, 
			   char *str, 
			   XBOOL abort)
{
	int i;

	if ( ! val ) {

 		XMW_Printf((XUCHAR *) "\n\nMLC2ASSERT: ");
		XMW_Printf((XUCHAR *) str);
 		XMW_Printf((XUCHAR *) "\n\n");

		for (i=0;i<2; i++)
			XMW_Printf((XUCHAR *) " A s s e r t i o n   A b o v e            \n");

		if (abort)
		{
			i=5;
			i/=(i-5);
		}
	}
}


#endif /* DEBUG */

/******************************************************************************
*           Copyright (c) 2006       : NDS                                    *
*                                                                             *
*            P R O P R I E T A R Y       C O N F I D E N T I A L              *
*******************************************************************************
* The copyright of this document is vested in News Digital Systems Ltd.       *
* without whose prior written permission its contents must not be published,  *
* adapted or reproduced in any form or disclosed or issued to any third party.*
*******************************************************************************
*                                                                             *
*  Project Name        :  AppEngine                                           *
*  Task/Module Name    :  stubs                                               *
*  File Name           :  stubs.c                                             *
*  Author              :  Franklin Suvi Jesudhas                              *
*  Originated          :                                                      *
*                                                                             *
*  Description         :  Stub functions.                                     *
*                      :                                                      *
*                                                                             *
*******************************************************************************
*                                                                             *
*  Last Modification  (Ref. PVCS for Modification History)                    *
*  -------------------------------------------------------                    *
*  $Revision:   1.0  $$Author:   FranklinJ  $$Date:   May 18 2010  12:13:12   *
*                                                                             *
******************************************************************************/

#include <stdio.h>

#include "type.h"

void EngineDebug (const char *msg, ...)
{
	return ;
}

void EngineDebugHeader (ULONG  severityFlags, const UBYTE compId, const char* fileName, const char* funcName, ULONG nLine)
{
	return;
}

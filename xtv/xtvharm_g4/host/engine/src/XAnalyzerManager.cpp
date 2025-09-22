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
*  Project Name        : XTV Harmonizer
*  Task/Module Name    :
*  File Name           : XAnalayzerManager.cpp
*  Author              : Rivka Vizen
*  Originated          : 30/07/01 
*
*  Description         : This file is responsable to parse the add1 of a message.
*						 The XAnalyzerParser function is used for this.
*						 For each action in add1 are called the relevant set of functions. 
*                      :
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision: 1 $$Author: Obental $$Date: 7/20/05 9:01p $
*
******************************************************************************/


#include <string.h>
#include <stdlib.h>
#include <stdio.h>
#include "stdafx.h"
#include "XtvTypes.h"


/******************** TYPE DEFINITIONS ****************************************/

/******************** LOCAL FUNCTION PROTOTYPES *******************************/

/******************** MODULE-LEVEL DATA ***************************************/

/******************** GLOBAL FUNCTIONS ****************************************/






/*****************************************************************************/
XSTATUS XAnalyzerParser(message_item item)
{
	switch (item.add1)
	{
		case 1: 
            if(getGCallBackFunc()!=NULL)
				getGCallBackFunc()(item.add2,(void*)item.data,item.length);
			else
			{
				SEND_DBNLog_MsgARGS(10,6,"The callback function was not initialized!");
				return (X_ERROR);
			}
			break;
		
	}
	return(X_OK);
}

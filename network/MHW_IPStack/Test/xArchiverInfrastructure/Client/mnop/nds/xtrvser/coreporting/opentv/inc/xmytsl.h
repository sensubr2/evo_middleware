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
*  Project Name        :  XTV PSC
*  Task/Module Name    :  
*  File Name           :  xmytsl.h
*  Author              :  Reuven Wachtfogel
*  Originated          :  01/06/00  09:52:51
*
*  Description         : build TSL and SVL in OTV
*					   : 
*                      :
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision: 1 $$Author: Ninbari $$Date: 11/20/01 2:50p $
*
******************************************************************************/

/****************************************************************
*							VSS									*
*****************************************************************
*$Archive: /NEW/Modules/PSC/CP_SkyPlus/Inc/xmytsl.h $
*$Author: Ninbari $ 										
*$Date: 11/20/01 2:50p $
*$Modtime: 11/07/01 3:28p $ 
*$Revision: 1 $
*$Workfile: xmytsl.h $								
*$History: xmytsl.h $
 * 
 * *****************  Version 1  *****************
 * User: Ninbari      Date: 11/20/01   Time: 2:50p
 * Created in $/NEW/Modules/PSC/CP_SkyPlus/Inc
 * 
 * *****************  Version 3  *****************
 * User: Mkraus       Date: 3/19/01    Time: 3:51p
 * Updated in $/XTV/XTV_0_5/Environment/PC/PC_PSC_OpenTV/TunerRecorder/INC
 * added headers to trec private header files
 * 
 * *****************  Version 16  *****************
 * User: Mkraus       Date: 3/08/01    Time: 11:04a
 * Updated in $/XTV/XTV_0_5/Environment/PC/PC_PSC_OpenTV/TunerRecorder/SRC
 * added header files
 * removed o_last_message_pipe
********************************************************************/

#ifndef XTSL_H
#define XTSL_H

#define _TSL_MODULE				9


XSTATUS TSL_Init(void);
XSTATUS TSL_Term(void);

XSTATUS TSL_Start(void);
XSTATUS TSL_Stop(void);

typedef optv_message TSL_NOTIFY_PARAMS;

typedef XSTATUS (TSL_NOTIFY_FUNC) (TSL_NOTIFY_PARAMS *params);

#define TSL_MSG_TYPE(msg)			(msg)->type

#define TSL_MSG_FAILED				1
#define TSL_MSG_TSL_FOUND			2

XSTATUS TSL_SetNotify
(
	TSL_NOTIFY_FUNC *func
);


/* This is a "friend" function not for general use */

void TSL_Handler
(
	optv_message *msg _in_
);

#endif









/*****************************************************************************
*  Copyright (c) 2001  : NDS - Limited
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Limited without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  XTV
*  Task/Module Name    :  Service Monitor (Core) (Servmon)
*  File Name           :  null_con.h
*  Author              :  Anxo Cerqueiro
*  Originated          :  05-11-2001
*
*  Description         :  Public functions in null-consumer handling code.
*
*                      :  Note. Common XTV types are defined in xtype.h
******************************************************************************
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.1  $$Author:   MARKARIK  $$Date:   Mar 15 2002 16:24:16  $
******************************************************************************/


#ifndef NULL_CON_H
#define NULL_CON_H

void XCNullConsumerInitConstruct(XC_NULL_CONSUMER *pnc, DEVICE_NO indx);

void XCNullConsumerInitMethods(CONSUMER_CLASS * cons_class);

#endif


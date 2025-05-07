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
*  File Name           :  res_mang.h
*  Author              :  David White
*  Originated          :  18/12/2000
*
*  Description         :  Public functions in decoder-consumer handling code.
*
*                      :  Note. Common XTV types are defined in xtype.h
******************************************************************************
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.8  $$Author:   CERQUEIA  $$Date:   Apr 11 2002 11:15:20  $
******************************************************************************/


#ifndef DEC_CONS_H
#define DEC_CONS_H

void XCInitializeDecoderClassMethods(CONSUMER_CLASS * cons_class);
void XCDecoderInitConstruct(XC_DECODER_CONSUMER *pdc, DEVICE_NO indx);
#endif

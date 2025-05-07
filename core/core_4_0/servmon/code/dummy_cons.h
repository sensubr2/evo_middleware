/*****************************************************************************
*  Copyright (c) 2013  : Cisco - Limited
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
*  File Name           :  dummy_cons.h
*  Author              :
*  Originated          :
*
*  Description         :  Public functions in dummy-consumer handling code.
*
******************************************************************************/


#ifndef DUMMY_CONS_H
#define DUMMY_CONS_H

void XCDummyConsumerInitConstruct(XC_CONSUMER *pcons,DEVICE_NO indx);
void XCDummyConsumerInitMethods(CONSUMER_CLASS *cons_class);

#endif /* DUMMY_CONS_H */



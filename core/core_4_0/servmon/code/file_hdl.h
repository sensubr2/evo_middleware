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
*  File Name           :  file_hdl.h
*  Author              :  Anxo Cerqueiro
*  Originated          :  20-09-01
*
*  Description         :  This file contain the prototypes of public functions
*                         in module file_hdl.c (file-consumer and file-producer
*                         handling code).
*
*                      :  Note. Common XTV types are defined in xtype.h
******************************************************************************
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.6  $$Author:   CERQUEIA  $$Date:   Oct 13 2003 12:40:10  $
******************************************************************************/

#ifndef FILE_HDL_H
#define FILE_HDL_H

void XCInitializeFileConsClassMethods(CONSUMER_CLASS *cons_class);
void XCFileConsumerInitConstruct(XC_FILE_CONSUMER *pfc, DEVICE_NO indx);
void XCInitializeFileProdClassMethods(PRODUCER_CLASS * prod_class);
void XCFileProducerInitConstruct(XC_FILE_PRODUCER *pfp, DEVICE_NO indx);

UBYTE XCIsVideoRecording(XC_CONSUMER *pcons);

STATUS ActionXConnFileError(void *payload);

BOOLEAN XCIsContentDRMProtected(CORE_CONNECTION *pcc );
BOOLEAN XCIsContentAuthorisedForDecoding(CORE_CONNECTION *pcc );


#endif /* TV_CORE_H */


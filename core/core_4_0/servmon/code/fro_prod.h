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
*  File Name           :  fro_prod.h
*  Author              :  David White
*  Originated          :  18/12/2000
*
*  Description         :  Public functions in front-end producer handling code
*
*                      :  Note. Common XTV types are defined in xtype.h
******************************************************************************
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.9  $$Author:   CERQUEIA  $$Date:   Jul 03 2002 14:39:28  $
******************************************************************************/

#ifndef FRO_PROD_H
#define FRO_PROD_H

void XCInitializeRFClassMethods(PRODUCER_CLASS * prod_class);
void XCFrontendSelectService(CORE_CONNECTION *pcc);
void XCRFFrontendInitConstruct(XC_FRONTEND_PRODUCER *pfp);

#endif

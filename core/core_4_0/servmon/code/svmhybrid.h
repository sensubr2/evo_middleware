/*****************************************************************************
*  Copyright (c) 1995  : DMV - DigiMedia Vision
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in DigiMedia Vision Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name     : CORE
*  Task/Module Name : SVM
*  File Name        : svmhybrid.h
*  Author           : Thangarasu/Hemanth M
*  Originated       :
*
*  Description      :
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.112  $$Author:   thangarasuk  $$Date:   Mar 19 2015 15:01:42  $
*
******************************************************************************/

#ifndef SVMHYBRID_INCLUDED
#define SVMHYBRID_INCLUDED

/* As of now this is hardcode as 2 by considering Astro hybrid use case */
#define MAX_MULTIPLE_DELIVERY_FRONT_END_TYPES 2

void ResetNULLConsDescList(FRONTEND_TYPE primary_frontend_type);
void InitFrontEndForNullCons(void);
STATUS GetAlternateNULLConsumerDescriptor(UBYTE desc_tag, DELIVERY_DESC *alternate_desc);
void SetRegisteredNULLConsDescPrimaryFrontEnd(FRONTEND_TYPE front_end_type);
STATUS UpdateRegisteredNULLConsDesc(DELIVERY_DESC *delivery_desc, BOOLEAN update_null_cons_desc);
FRONTEND_TYPE GetRegisteredNULLConsDescPrimaryFrontEnd(void);
void InitFrontEndForHybridService(void);
void SetFrontEndForHybridService(FRONTEND_TYPE front_end_type);
FRONTEND_TYPE GetFrontEndForHybridService(void);
STATUS ResetNullConsFrontEndInfo(void);
STATUS ResetHybridServiceFrontEndInfo(void);
STATUS GetNULLConsumerDescbyTag(DELIVERY_DESC *del_desc);
STATUS GetNULLConsumerDescTagOfNonIpFrontEnd(UBYTE *desc_tag);
void XCCheckCommonXconnOnIpStatus(ULONG ip_status);
void XCCheckCommonXconnOnSignalLoss(XCONNECTION xconnection);
STATUS ActionCheckCommonXconnOnSignalLoss(void *payload);
STATUS ActionRegisterAlternateFrontEndDeliveryDescriptor(void *payload);
STATUS UpdateIPManualTuneDeliveryDescriptor(DELIVERY_DESC *delivery_desc);

#endif /* SVMHYBRID_INCLUDED */



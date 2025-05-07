/*****************************************************************************
*  Copyright (c) 2001  : NDS Limited
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Limited without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  DirecTV XTV
*  Task/Module Name    :  XTV Event Trigger
*  File Name           :  trgmain.h
*  Author              :  Richard Mckee
*  Originated          :  27/11/03
*
*  Description         :  header file with prototypes to deal with event
*                         trigger issues.
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.0  $$Author:   CERQUEIA  $$Date:   17 Dec 2003 15:50:06  $
*
******************************************************************************/ 

#ifndef TRGMAIN_HEADER
#define TRGMAIN_HEADER

void TrgInitEventTrigger(void);
void TrgEitAcquired(TAG eit_handle);
/* CQ:791200 */
void TrgRepostEitAcquired(TAG eit_handle);


STATUS ActionTrgStartMonitoring(void *payload);
STATUS ActionTrgEitAcquired(void *payload);
STATUS ActionTrgStopMonitoring(void *payload);
STATUS ActionTrgNotifyPSC(void *payload);
void PurchaseDataBundle(DVB_EVENT_REF * event_ref, UBYTE * purchase_bundle_tag,TAG connection);


#endif /* TRGMAIN_HEADER */

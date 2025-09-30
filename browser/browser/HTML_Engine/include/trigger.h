/*****************************************************************************
*  Copyright (c) 1997-2000  : NDS Ltd.
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  NDS Browser
*  Task/Module Name    :  OFS trigger event handler
*  File Name           :  trigger.h
*  Author              :  Steve Taylor
*  Originated          :  Steve Taylor
*
*  Description         :
*                      :
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.6  $$Author:   TAYLORST  $$Date:   Jun 22 2001 15:00:00  $
*
******************************************************************************/

#ifndef _TRIGGER_H
#define _TRIGGER_H

extern STATUS Trigger_HandleEvent(ULONG event, void *payload);

#ifdef ATVEF_TRIGGERS_SUPPORTED
extern STATUS ParseATVEFTrigger(const UBYTE *szTriggerText, UBYTE **szUrl, UBYTE **szName, UBYTE **szScript, NDS_TIME *expiry);
#endif /* ATVEF_TRIGGERS_SUPPORTED */


#endif /* _TRIGGER_H */

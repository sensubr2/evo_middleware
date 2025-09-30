/*****************************************************************************
*  Copyright (c) 2002  : NDS Ltd.
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  IEngine (Browser)
*  Task/Module Name    :  JavaScript VOD Support
*  File Name           :  JSVod.c
*  Author              :  Steve Coul
*  Originated          :  Steve Coul
*
*  Description         :  
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.0  $$Author:   CoulS  $$Date:   Oct 04 2002 16:56:20  $
*
******************************************************************************/

#ifndef __jsvod_h__
#define __jsvod_h__

/****************************************************************************
 *
 *  Function Name : JSVOD_BrowserEvent
 *  Description   : Handle incoming VOD events (The event handler has made 
 *                  sure this routine only gets events in the EV_VOD range - 
 *                  so if I don't handle it - it should never of got here, and 
 *                  is an error.
 *
 *  Arguments     : ev				Event Code.
 *                  payload			Event Payload.
 *  Modifies      : Nothing.
 *                  
 *  Returns       : OK if handled, ERROR otherwise.
 *    
 ******************************************************************************/

extern STATUS JSVOD_BrowserEvent(ULONG event, void *payload);

#endif /* __jsvod_h__ */

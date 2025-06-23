/*****************************************************************************
*  Copyright (c) 2002 : NDS Ltd.
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        : iEngine
*  Task/Module Name    : Vod
*  File Name           : vod_int.h
*  Author              : Steve Coul
*  Originated          : Steve Coul
*
*  Description         : Private Messaging Internals for the API->VOD bridge.
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.0  $$Author:   CoulS  $$Date:   Oct 04 2002 16:50:04  $
*
******************************************************************************/ 

#ifndef __vod_int_h__
#define __vod_int_h__

/****************************************************************************
 *
 *  Function Name : VODBridge_HandleEvent
 *  Description   : This function is called by the iEngine task when received 
 *					an EV_VOD_xxx message. The message is decoded and farmed 
 *					out to the VOD component.
 *
 *  Arguments     : msg					Kernel Message Definition.
 *  Modifies      : Nothing.
 *
 *  Returns       : OK		Handled Event.
 *					ERROR	Didn't handle event.
 *    
 ******************************************************************************/

extern STATUS VODBridge_HandleEvent(OSMsg *msg);

/* ***************************************************************************
 * END OF HEADER
 ****************************************************************************/

#endif /* __vod_int_h__ */

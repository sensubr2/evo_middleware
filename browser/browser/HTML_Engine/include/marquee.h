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
*  Task/Module Name    :  Marquee (Scroller) Handler Header
*  File Name           :  marquee.h
*  Author              :  Steve Taylor
*
*  Description         :  This module handles the Marquee tag and the scrolling of the text
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.6  $$Author:   GIBSONW  $$Date:   25 Apr 2002 12:10:04  $
*
******************************************************************************/

#ifndef _MARQUEE_H
#define _MARQUEE_H

#ifdef MARQUEE_SUPPORTED

#define MARQUEE_DEFAULT_SCROLL_DELAY	(90)
#define MARQUEE_DEFAULT_SCROLL_AMOUNT	(6)

extern STATUS Marquee_CreateMarquee(FRAME *frame, USHORT width, USHORT height, USHORT border, 
									USHORT scroll_delay, USHORT scroll_amount, BOOLEAN bRightToLeft);
extern STATUS Marquee_CurrentSetText(UBYTE *szText);
extern void Marquee_DestroyFrame(FRAME *frame);

extern void Marquee_StartHTML( void );
extern void Marquee_EndHTML( void );

#endif /* MARQUEE_SUPPORTED */

#endif /* _MARQUEE_H */


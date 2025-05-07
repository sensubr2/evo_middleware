/*****************************************************************************
*  Copyright (c) 1995-1999  : NDS Ltd.
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        : Core 2.5
*  Task/Module Name    : GFX Task
*  File Name           : gfx.h
*  Author              : A.J. Goodwin
*  Originated          :
*
*  Description         : Graphics Effects task's private header file
*                      :
*
******************************************************************************
*
*  Modification History
*  --------------------
*               Issue             Author           Date        Time
*  $Revision:   1.1  $$Author:   Couls  $$Date:   01 Mar 2002 13:06:52  $
*
******************************************************************************/
                                 
#ifndef _GFX_H_INCLUDED
#define _GFX_H_INCLUDED

/* typdefs used only by GFX task internal events */ 

typedef enum image_plane
{
    STILL_PLANE,
    VIDEO_PLANE
} IMAGE_PLANE;

/* internal prototypes */

extern STATUS GFXSendMessage(ULONG msg_event, void *payload, USHORT payload_size, OS_EVENT *queue);

/* marquee timer vector */
extern void MarqueeTimer( void );

#endif  /* _GFX_H_INCLUDED */


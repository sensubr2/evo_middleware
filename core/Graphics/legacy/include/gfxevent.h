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
*  File Name           : gfxevent.h
*  Author              : B. Ross
*  Originated          :
*
*  Description         : Graphics Effects task's private header file
*                      : containing event numbers and payloads
*
******************************************************************************
*
*  Modification History
*  --------------------
*               Issue             Author           Date        Time
*  $Revision:   1.0  $$Author:   rguru  $$Date:   Nov 22 2006 14:09:18  $
*
******************************************************************************/
                                 
#ifndef GFXEVENT_H_INCLUDED
#define GFXEVENT_H_INCLUDED

/* Events used internally by gfx task */

/* Events from API routines */

#if defined(BUILD_STILL_PLANE_SUPPORT) || defined(BUILD_VIDEO_PLANE_SUPPORT)

#define GFX_EV_CLEAR_STILL_PLANE            (GFXEVENTS_OFFSET + 0x100)

typedef struct
{
    USHORT      x;
    USHORT      y;
    USHORT      width;
    USHORT      height;
    YUV_COLOUR  colour;
} GFX_PL_CLEAR_STILL_PLANE;

#define GFX_EV_DRAW_STILL_PICT_MEM          (GFXEVENTS_OFFSET + 0x102)

typedef struct
{
    IMAGE_PLANE image_plane;    
    USHORT     x;
    USHORT     y;
    ULONG      num_bytes;
    UBYTE      *i_frame;
    UBYTE      event_qualifier;
} GFX_PL_DRAW_STILL_PICT_MEM;

#define GFX_EV_DRAW_STILL_PICT_OBJ         (GFXEVENTS_OFFSET + 0x103)

typedef struct
{
    IMAGE_PLANE image_plane;
    USHORT      x;
    USHORT      y;
    TAG         obj_ref;
    UBYTE       event_qualifier;
} GFX_PL_DRAW_STILL_PICT_OBJ;

/* Events from the Peripheral Control Task */

#define GFX_EV_FRAME_LOAD_COMPLETE         (GFXEVENTS_OFFSET + 0x200)

typedef struct
{
    TAG         request_tag;
    UBYTE       event_qualifier;
} GFX_PL_FRAME_LOAD_COMPLETE;

#endif /* defined(BUILD_STILL_PLANE_SUPPORT) || defined(BUILD_VIDEO_PLANE_SUPPORT) */

/* PNG decode support */

#define GFX_EV_DECODE_PNG                    (GFXEVENTS_OFFSET + 0x300)

typedef struct
{
   TAG area;
   USHORT x;
   USHORT y;
   const void *png_data;
   TAG png_tag;
} GFX_PL_DECODE_PNG;

/* MARQUEE Text Scrollers */			

#define GFX_EV_MARQUEE_TIMER				(GFXEVENTS_OFFSET + 0x500)
/* No payload with above event */

/* Asynchronous iframe decoding */

extern OS_EVENT *GFX_EV_QUEUE;


/******************************************************************************
 *
 *  Function Name : GFXSendMessage
 *  Description   : This routine sends a message whose contents and destination
 *                  are specified by the input parameters.
 *
 *  Parameters    : msg_event - The message event type to be sent
 *                  payload   - pointer to the contents of the message
 *                  payload_size - number of bytes in the payload
 *                  queue        - queue to send the message to  
 *  Changes       :
 *  Returns       : OK    - successful
 *                  ERROR - failed to send message
 *    
 ******************************************************************************/
STATUS GFXSendMessage(ULONG msg_event, void *payload, USHORT payload_size, OS_EVENT *queue);

#endif /* GFXEVENT_H_INCLUDED */


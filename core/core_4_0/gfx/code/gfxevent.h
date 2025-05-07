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
*  $Revision:   1.5  $$Author:   lokeshb  $$Date:   Mar 22 2007 18:41:10  $
*
******************************************************************************/
                                 
#ifndef GFXEVENT_H_INCLUDED
#define GFXEVENT_H_INCLUDED

/* Events used internally by gfx task */

/* Reference base for GFX events */
#define GFX_OFFSET                          0x54000000UL

/* Events from API routines */

#if defined(BUILD_STILL_PLANE_SUPPORT) || defined(BUILD_VIDEO_PLANE_SUPPORT)

#define GFX_EV_CLEAR_STILL_PLANE            (GFX_OFFSET + 0x100)

typedef struct
{
    USHORT      x;
    USHORT      y;
    USHORT      width;
    USHORT      height;
    YUV_COLOUR  colour;
} GFX_PL_CLEAR_STILL_PLANE;

#define GFX_EV_DRAW_STILL_PICT_MEM          (GFX_OFFSET + 0x102)

typedef struct
{
    IMAGE_PLANE image_plane;    
    USHORT     x;
    USHORT     y;
    ULONG      num_bytes;
    UBYTE      *i_frame;
    UBYTE      event_qualifier;
} GFX_PL_DRAW_STILL_PICT_MEM;

#define GFX_EV_DRAW_STILL_PICT_OBJ         (GFX_OFFSET + 0x103)

typedef struct
{
    IMAGE_PLANE image_plane;
    USHORT      x;
    USHORT      y;
    TAG         obj_ref;
    UBYTE       event_qualifier;
} GFX_PL_DRAW_STILL_PICT_OBJ;

/* Events from the Peripheral Control Task */

#define GFX_EV_FRAME_LOAD_COMPLETE         (GFX_OFFSET + 0x200)

typedef struct
{
    TAG         request_tag;
    UBYTE       event_qualifier;
} GFX_PL_FRAME_LOAD_COMPLETE;

#endif /* defined(BUILD_STILL_PLANE_SUPPORT) || defined(BUILD_VIDEO_PLANE_SUPPORT) */

/* PNG decode support */

#define GFX_EV_DECODE_PNG                    (GFX_OFFSET + 0x300)

typedef struct
{
   TAG area;
   USHORT x;
   USHORT y;
   const void *png_data;
   TAG png_tag;
} GFX_PL_DECODE_PNG;

/* MARQUEE Text Scrollers */			

#define GFX_EV_MARQUEE_TIMER				(GFX_OFFSET + 0x500)
/* No payload with above event */

#endif /* GFXEVENT_H_INCLUDED */


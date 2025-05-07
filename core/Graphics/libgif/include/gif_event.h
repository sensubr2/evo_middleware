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
*  Project Name        : Core
*  Task/Module Name    : GIF
*  File Name           : gifevent.h
*  Author              : LokeshB
*  Originated          :
*
*  Description         : Gif module's internal header file
*                      : containing event numbers and payloads
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.0  $$Author:   lokeshb  $$Date:   Mar 22 2007 18:45:06  $
*
******************************************************************************/

#ifndef GIFEVENT_H_INCLUDED
#define GIFEVENT_H_INCLUDED

/* Events used internally by Gif task */

/* Reference base for Gif events */
#define GIF_OFFSET                          0x54000000UL	/* this offset is same as GFX event offset */

typedef struct advanced_gif_options
{
   BOOLEAN  load_palette;
   USHORT   keep_colour_mask;
   BOOLEAN  defer_animation_start;
   BOOLEAN  use_gif_background_colour;
} ADVANCED_GIF_OPTIONS;

typedef enum
{
	START,	
	STOP,
	SHOW,
	HIDE
}ANIMATION_OPTION;

typedef struct
{
   TAG fg_area;
   TAG offscreen_area;
   USHORT x;
   USHORT y;
   USHORT dest_width;
   USHORT dest_height;
   ANIMATION_OPTION animation_option;
   const void *gif_data;
   ADVANCED_GIF_OPTIONS ago;
   TAG gif_tag;
} GFX_PL_DECODE_GIF;

/*
typedef struct
{
   TAG gif_tag;
   ANIMATION_STATE state;
   BOOLEAN clear_area;
} GFX_PL_GIF_STATE;
*/

#define GIF_INITIALIZE_EVENT			(GIF_OFFSET + 0x600)
#define GIF_START_EVENT					(GIF_OFFSET + 0x601)
#define GIF_STOP_EVENT					(GIF_OFFSET + 0x602)
#define GIF_DESTROY_EVENT				(GIF_OFFSET + 0x603)
#define GIF_NEXT_DECODING_FRAME			(GIF_OFFSET + 0x604)
#define GIF_EV_RETURN					(GIF_OFFSET + 0x605)

#endif /* GIFEVENT_H_INCLUDED */

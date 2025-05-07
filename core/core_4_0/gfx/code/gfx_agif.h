/*****************************************************************************
*  Copyright (c) 1996-1999  : NDS Ltd.
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        : Core 2.5
*  Task/Module Name    : GFX task - animated GIFs
*  File Name           : gfx_agif.h
*  Author              : A.R.Isaac
*  Originated          :
*
*  Description         :
*                      :
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.3  $$Author:   HOWROYDN  $$Date:   Jul 05 2001 12:01:32  $
*
******************************************************************************/

#ifndef GFX_AGIF_INCLUDED
#define GFX_AGIF_INCLUDED

/* Typedef enums for animation */

typedef enum {          /* Disposal Method: How we intend to clear the current bitmap */
   UNDEFINED = 0,       /* do nothing */
   DM_NONE = 1,         /* do nothing */
   BACKGROUND = 2,      /* replace with what was there before */
   PREVIOUS = 3         /* replace with previous image below gif - unsupported */
} DISPOSAL_METHOD;

typedef enum  {         /* Gif State: State of the image defined by the structure */
   UNUSED,              /* Structure not used   */
   DECODE_START,        /* We want to decode bu we haven't started yet */
   DECODING,            /* Currently decoding into this structure */
   DECODING_AND_DISPLAY,/* Currently decoding into this structure, display after decode   */
   DISPLAYED,           /* Currently displayed  */
   HIDDEN,              /* Decoded but not currently displayed */
   DISCARDING           /* We are in the process of discarding this image */
} GIF_STATE;

/* Typedef data structures for animation */

typedef struct animation_control { /* information on each image in animation*/
   USHORT src_x;  /* position of bitmap in background buffer (used in animation only) */
   USHORT src_y;  /* position of bitmap in background buffer (used in animation only) */
   USHORT width;  /* width of actual image within logical screen (usually same as logical screen) */
   USHORT height; /* height of actual image within logical screen (usually same as logical screen) */
   USHORT dest_x; /* offset into the logical screen */
   USHORT dest_y; /* offset into the logical screen */
   USHORT frame_delay;  /* in 1/100ths of a second */
   DISPOSAL_METHOD disposal_method; /* Method to use to remove image from picture */
   struct animation_control *next;  /* Pointer to the animtion block to use after this one */
}ANIMATION_CONTROL;

typedef struct _animated_bitmap {/* Infomation on displayed image */
#ifdef CMM_USED
   MEMORY_TAG next_mem_tag;         /* Tag of next animated bitmap control block */
   MEMORY_TAG prev_mem_tag;         /* Tag of previous animated bitmap control block */
#endif
   TAG fg_area_tag;              /* Foreground tag of area to display in */
   TAG offscreen_area_tag;           /* Tag of area containing animation images */
   GIF_STATE state;              /* Status of the data in this structure */
   USHORT bitmap_x;              /* X position of displayed logical screen */
   USHORT bitmap_y;              /* Y position of displayed logical screen */
   USHORT log_screen_width;      /* Width in pixels of logical screen */
   USHORT log_screen_height;     /* Height in lines of logical screen */
   UBYTE num_frames;             /* Number of frames in the animated bitmap */
   UBYTE background_x;           /* Offset to background stored in animation images */
   USHORT time_to_next_frame;    /* Time left until the next frame must be displayed */
   ANIMATION_CONTROL *first_control;  /* Pointer to the first animation control block */
   ANIMATION_CONTROL *current_control;/* Pointer to the animation control block currently being used */
} ANIMATED_GIF;

/* Function prototypes for gif animation */

extern STATUS AnimateCopyNextFrame(BOOLEAN starting_animation);
extern STATUS AnimateSetGifState(TAG ani_tag, ANIMATION_STATE animate_state, BOOLEAN clear_area);
extern STATUS AnimateSetGifStateEvent(GFX_PL_GIF_STATE *payload);
extern STATUS PutControlBlockChainOnFreeList(ANIMATION_CONTROL *block);

#ifdef CMM_USED
extern void AddAnimatedGifMemory( MEMORY_TAG mem_tag );
extern void RemoveAnimatedGifMemory( MEMORY_TAG mem_tag );
#endif

/* Data for gif animation */
#ifndef CMM_USED
extern ANIMATED_GIF animated_gif[];
#endif

#endif /* #ifndef GFX_AGIF_INCLUDED */

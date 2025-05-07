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
*  Project Name        : Core
*  Task/Module Name    : GIF
*  File Name           : gif_agif.h
*  Author              : LokeshB
*  Originated          :
*
*  Description         : Internal structures declarations
*                      :
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.0  $$Author:   lokeshb  $$Date:   Mar 22 2007 18:45:06  $
*
******************************************************************************/

#ifndef GIF_AGIF_INCLUDED
#define GIF_AGIF_INCLUDED


#define NUM_CODES (4096)  /* GIF defined maximum - 12 bits */

/* Typedef enums for animation */

typedef enum  {         /* Gif State: State of the image defined by the structure */
   UNUSED,              /* Structure not used   */
   DECODE_START,        /* We want to decode bu we haven't started yet */
   DECODING,            /* Currently decoding into this structure */
   DECODING_AND_DISPLAY,/* Currently decoding into this structure, display after decode   */
   DISPLAYED,           /* Currently displayed  */
   DISCARDING           /* We are in the process of discarding this image */
} GIF_STATE;

typedef struct _GIFHeader       /* GIF header  */
{
	char m_cSignature[3]; /* Signature - Identifies the GIF Data Stream
						   This field contains the fixed value 'GIF' */
	char m_cVersion[3];	/* Version number. May be one of the following:
						 "87a" or "89a" */
}GIFHeader;

typedef enum {
    DONT_SET_PALETTE,
    DO_SET_PALETTE,
    PALETTE_SET
} SET_OSD_PALETTE;

typedef struct file_emulator
{
    const UBYTE *first_byte;
    ULONG file_position;
} FILE_EMULATOR;

typedef enum _disposal_method		/* Disposal Method: specifies how to clear the current image */
{
	UNSPECIFIED,	/* do nothing */
	DONT_DISPOSE,	/* do nothing */
	TO_BACKGROUND,	/* restore with what was there before */
	TO_PREVIOUS		/* replace with previous image below gif - not supported */
}DISPOSAL_METHOD;

/* tells each image description in the gif */
typedef struct _gif_image_desc
{
	USHORT draw_x;		/* X position of the image */
	USHORT draw_y;		/* Y position of the image */
	USHORT width;		/* width of the image */
	USHORT height;		/* height of the image */
}
GIF_IMAGE_DESC;

typedef struct _animated_bitmap {	/* Information on displayed image */
	TAG	next_mem_tag;				/* Use this for next giftag */
	TAG	prev_mem_tag;				/* Use this for prev giftag */
	TAG fg_area_tag;				/* Foreground tag of area to display in */
	GIF_STATE state;				/* Status of the data in this structure */
	GIF_IMAGE_DESC prev_image;		/* previous image details */
	GIF_IMAGE_DESC cur_image;		/* current image details */
	USHORT gif_x;					/* X position on the screen to which gif has to be displayed */
	USHORT gif_y;					/* Y position on the screen to which gif has to be displayed */
	UBYTE num_frames;				/* Number of frames in the animated bitmap */
	USHORT time_to_next_frame;		/* Time left until the next frame must be displayed */
	USHORT disp_time;				/* actual display time */
	TAG	gif_info;					/* Gif Information Pointer */
	USHORT dest_width;				/* Destination Width of the Frame */
	USHORT dest_height;				/* Destination Height of the Frame */
	BOOLEAN gif_background_status;	/* Background information extraction status */
	TAG actual_background_tag;		/* Memory to store actual resolution of the image */
	ULONG *backgroundBuffer;		/* Pointer to background information */
	TAG buffer_m_tag;				/* Buffer to which info is decoded */
	ULONG *pBufferContent;			/* Pointer to decoded information of the frame */
	DISPOSAL_METHOD disposal_method;/* disposal method for animated gif */
	BOOLEAN scaling;				/* scaling support for gif */
	BOOLEAN change_area;			/* To check whether area tag has been changed or not */
	const UBYTE *gif_data;			/* Gifdata stream pointer */
	ANIMATION_STATUS ani_status;	/* To expose the status of the gif */
	BOOLEAN anim_infinite;			/* Rotation of the gif */
	USHORT to_stop_at_frame;		/* for animate once */
       BOOLEAN isAnimated;
} ANIMATED_GIF;

/* Data used while decoding gif */
typedef struct {
    TAG hw_fg_area_tag;                 /* Area that gif will appear on */
    BPP area_bpp;                    /* bits per pixel of areas.  Both must be the same */
    USHORT gif_x;                    /* Position of image on Output OSD Area */
    USHORT gif_y;
	USHORT dest_width;				 /* destination width & height for scaling */
	USHORT dest_height;
    USHORT log_screen_width;         /* Total size of gif image, union of all contained images */
    USHORT log_screen_height;
    UBYTE global_colour_table;       /* Use global colour table flag */
    UBYTE local_colour_table;        /* Use local colour table flag */
    USHORT global_colour_size;       /* size of global colour table */
    USHORT local_colour_size;        /* size of local colour table */
    UBYTE global_sorted;             /* Set if the global colour table is ordered */
    UBYTE local_sorted;              /* Set if the local colour table is ordered */
    UBYTE num_frames;                /* Number of frames we have decoded */
    UBYTE interlaced;                /* Interlaced flag */
    UBYTE background_index;          /* Background colour colour index */
    UBYTE transparent_flag;          /* Transparent colour flag */
    USHORT transparent_index;        /* Transparent colour colour index */
    UBYTE palette_transparent_index; /* Transparent colour in OSD area palette */
    SET_OSD_PALETTE set_osd_palette; /* State of the osd colour palette */
    USHORT keep_colour_mask;         /* Mask of colour indexs to keep from current palette */
    BOOLEAN use_gif_bg_colour;       /* Set to use the gif background colour */
    BOOLEAN transparent_index_constant; /* Set if the transparent colour is the same for all images */
    FILE_EMULATOR file;              /* Control for our data access */
    ANIMATED_GIF *ani_gif_ptr;	     /* Pointer to animated bitmap structure */
	ULONG Data_offset_File_Postion;  /* last offset of the file position */
	UBYTE gif_global_color_map[256]; /* maintained for the global palette */
	UBYTE gif_local_color_map[256];	 /* maintained for the local palette */
	UBYTE gif_global_colour_palette[256*3];  /* Colour palette of the particular gif */
}GIF_INFO;

/* Function prototypes for gif animation */
extern void   AddAnimatedGifMemory(TAG gif_tag);
extern STATUS RemoveAnimatedGifMemory(TAG gif_tag);
extern STATUS ExtractGif(TAG fg_area,TAG gif_tag, TAG tgif_info, UBYTE *imageBuffer, OSDYUVCOLOUR *palette);
extern STATUS DecodeGif(GFX_PL_DECODE_GIF * payload);
extern STATUS DrawScaledGif(TAG gif_tag, USHORT dx, USHORT dy, USHORT dw, USHORT dh);
extern STATUS SetTimerForAnimation(void);
extern void   ClearGif(ANIMATED_GIF *ani_gif_ptr);
extern STATUS Gif_Draw(TAG gif_tag, USHORT dest_x, USHORT dest_y);
extern STATUS GFXSendMessage(ULONG msg_event, void *payload, USHORT payload_size, OS_EVENT *queue);
extern STATUS PostImageDecodeStatus(IMAGE_TYPE image_type, TAG image_tag, STATUS status);
extern STATUS GetGifSize(const UBYTE *gif_data, USHORT *width, USHORT *height);
extern void   GifEventInitialise(OSMsg * msg);
extern void   GifEventStartorShow(OSMsg * msg);
extern void   GifEventStoporHide(OSMsg * msg);
extern void   GifEventDestroy(OSMsg * msg);
extern void   GifEventNextFrameDecode(OSMsg * msg);

/* Data for gif animation */
#define MAX_ANIMATED_GIF (10)         /* Maximum number of animated gifs supported */


/* Configuration of GIF */

/* Define RENDER_STATIC_GIF_DIRECT_RENDER to render static gif directly to screen from GIF Decoder */
#undef RENDER_STATIC_GIF_DIRECT_RENDER
#define  FAST_GIF
/* Configuration of GIF Ends */


#endif /* GIF_AGIF_INCLUDED */


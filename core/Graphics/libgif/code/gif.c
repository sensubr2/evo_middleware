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
*  File Name           : gif.c
*  Author              : LokeshB
*  Originated          :
*
*  Description         : GIF functions for decoding and display.
*                      :
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.8  $$Author:   lokeshb  $$Date:   Mar 22 2007 18:43:32  $
*
******************************************************************************/

#include <string.h>
#include "type.h"
#include "ucos.h"
#include "hditype.h"
#include "apitype.h"
#include "apigui.h"
#include "apigfx.h"


#include "coretask.h"
#include "hdiosd.h"
#include "coregui.h"
#include "gif_event.h"
#include "gif_agif.h"
#include "cmi_cmm.h"
#include "scrnman.h"
#include "davinciapi.h"
#include "davinciheap.h"


/* Module Definitions */

#define NULL_COLOUR_INDEX 0xffff

#define GIF_NULL_BLOCK 0x00
#define GIF_EXTENSION_INTRODUCER 0x21
#define GIF_GRAPHIC_CONTROL_EXTENSION 0xF9
#define GIF_APPLICATION_EXTENSION 0xFF
#define GIF_COMMENT_EXTENSION 0xFE
#define GIF_IMAGE_DESCRIPTOR 0x2C
#define GIF_PLAIN_TEXT_EXTENSION 0x01
#define GIF_TRAILER 0x3B

#define GIF_HEADER_SIZE 6
#define GIF_GRAPHIC_EXTENSION_BLOCK_SIZE 4

#define BIT_MASK_7   0x80
#define BIT_MASK_6   0x40
#define BIT_MASK_654 0x70
#define BIT_MASK_5   0x20
#define BIT_MASK_432 0x1C
#define BIT_MASK_3   0x08
#define BIT_MASK_210 0x07
#define BIT_MASK_0   0x01

#define MAX_MASKABLE_COLOURS (16) /* Maximum number of colours that we can keep from original palette */

#define MAXIMUM_CODES (4096)	/* maximum code table size 2**12 */

/* structure for decoder */
typedef struct _codetable
{	
	UBYTE first_code;
	UBYTE suffix_code;
	struct _codetable *prefix_code;
}CODETABLE;

/* global variables used by decoder */
CODETABLE codetable[MAXIMUM_CODES];		/* LZW compression code data */
static UBYTE codestack[MAXIMUM_CODES];
int min_code_size, codesize, maskcode;	/* Decoder working variables */
int clr_code, end_of_image;				/* Special codes */

#ifdef RENDER_STATIC_GIF_DIRECT_RENDER
static ULONG row_no =0;
#endif

extern TAG gif_data_partition_tag;	/* memory partition to use */

static OSDYUVCOLOUR gif_yuv_palette[256];
static UBYTE gif_rgb_palette[256*3];

static GIF_INFO gif_info[MAX_ANIMATED_GIF];

/* Function Prototypes */
//static STATUS GenerateGifColourMap(TAG fg_area, GIF_INFO *gif_info, USHORT colour_size, UBYTE sorted, UBYTE *map);
//static STATUS GeneratePalette(GIF_INFO *gif_info, OSDYUVCOLOUR *palette);
static UBYTE  ExtractUByte(FILE_EMULATOR *file);
static USHORT ExtractUShort(FILE_EMULATOR *file);
static STATUS ExtractTable(FILE_EMULATOR *file, void *data, USHORT size);
static UBYTE  ExtractBitsFromUByte(UBYTE mask, UBYTE data);
static STATUS ExtractCommentExtension(FILE_EMULATOR *file);
static STATUS ExtractApplicationExtension(FILE_EMULATOR *file);
static STATUS ExtractPlainTextExtension(FILE_EMULATOR *file);
static STATUS ExtractGifHeader(GIF_INFO *gif_info);
static STATUS ExtractLogicalScreenDesc(GIF_INFO *gif_info);
static STATUS ExtractExtension(GIF_INFO *gif_info);
static STATUS ExtractImageInformation(GIF_INFO *gif_info);
static STATUS ExtractGraphicControlExtension(GIF_INFO *gif_info);
//static STATUS GetOSDDataRunTime( GFX_PL_DECODE_GIF *payload, GIF_INFO *gif_info );
static STATUS ExtractImage(TAG fg_area, GIF_INFO *gif_info,USHORT file_position, UBYTE *imageBuffer);
static STATUS ReadLZWImage(ULONG *buffer, GIF_INFO *gif_info);


extern STATUS LGDrawRowExt(TAG area_tag, USHORT x, USHORT y, USHORT width, UBYTE *l_buf, BPP bpp, ULONG mode);
extern STATUS LGReadRow(TAG area_tag, USHORT area_x, USHORT area_y, UBYTE *read_buffer, USHORT num_pixels);
extern STATUS LGReadBlock(TAG area_tag, USHORT area_x, USHORT area_y, USHORT width, USHORT height, UBYTE *read_buffer, USHORT num_pixels);

/*****************************************************************************
Function:      GetGifSize
Description:   Returns the size of the GIF (logical screen size)
Parameters:    gif_data, width, height
Returns:       OK 
               ERROR - Problem processing GIF 
******************************************************************************/
STATUS GetGifSize(const UBYTE *gif_data, USHORT *width, USHORT *height)
{
    STATUS status = ERROR;
    GIF_INFO gif_info_data;

	if(gif_data != NULL) 
	{
	    gif_info_data.file.first_byte = gif_data;
	    gif_info_data.file.file_position = 0;
	    status = ExtractGifHeader(&gif_info_data);
	    if (OK == status)
	    {
			status = ExtractLogicalScreenDesc(&gif_info_data);
	    }
	    *width = gif_info_data.log_screen_width;
	    *height = gif_info_data.log_screen_height;
	}
    return (status);
}

/*****************************************************************************
Function:      scaleLineBuffer
Description:   Expands source data to destination
Parameters:    source buffer, source width, destination buffer, destination width
Returns:       None
******************************************************************************/
static void scaleLineBuffer( UBYTE *source, LONG sw, UBYTE *dest, LONG dw )
{

	LONG	sx	=	0;
	LONG	sdx	=	( sw * 32768 ) / dw;
	LONG	dx	=	0;
	register int index_base=0;
	register int dx4= 0;
	for ( dx = 0; dx < dw; dx ++ )
	{
	    index_base = (sx/32768) * 4;
	    dx4 = dx*4;
		dest[dx4] = source[ index_base ];
		dest[dx4+1] = source[ index_base +1 ];
		dest[dx4+2] = source[ index_base +2 ];
		dest[dx4+3] = source[ index_base +3];

		sx += sdx;
	}
}

/*****************************************************************************
Function:		DrawScaledGif
Description:	Draws the scaled Gif using the parameters specified
Parameters:		gif_tag,	- tag of the existing gif
				dx, dy,		- destination x and y
				dw, dh		- destination width and height in pixels
Returns:		OK
				ERROR

Note:	This function doesn't support scaling for interlaced images
******************************************************************************/
STATUS DrawScaledGif(TAG gif_tag, USHORT dx, USHORT dy, USHORT dw, USHORT dh)	/* dw & dh are scaling factors including image height & width */
{
	ULONG sw, sh;
	USHORT top, i;
	ULONG curr_index;
	STATUS status = OK;
	ULONG currSY = 0;
	ULONG dSY = 0;
	MEMORY_TAG m_tag;
	ULONG buffer[720 ], *destination;
	ULONG *dataBuffer; 
	ULONG *bg_buffer;
	ANIMATED_GIF *ani_gif_ptr;
	GIF_INFO *gif_info;
	USHORT actual_width, actual_height;
	USHORT prev_x, prev_y, curr_x, curr_y;
	USHORT int_y, int_step, int_next;

	if(gif_tag != NULL)
	{
		ani_gif_ptr = (ANIMATED_GIF *)gif_tag;
		gif_info = (GIF_INFO *)ani_gif_ptr->gif_info;

		/* extract actual width and height */
		actual_width = gif_info->log_screen_width;
		actual_height = gif_info->log_screen_height;
		/* extract source width and height of current image */
		sw = ani_gif_ptr->cur_image.width;
		sh = ani_gif_ptr->cur_image.height;
		/* given destination values gets updated */
		dw = (USHORT)(sw * (float)ani_gif_ptr->dest_width / actual_width);
		dh = (USHORT)(sh * (float)ani_gif_ptr->dest_height / actual_height);
		/* calculate x and y values, and resize accordingly */
		/* for current image */
		curr_x = (USHORT)((ani_gif_ptr->cur_image.draw_x - gif_info->gif_x) * ((float)ani_gif_ptr->dest_width / actual_width));
		curr_y = (USHORT)((ani_gif_ptr->cur_image.draw_y - gif_info->gif_y) * ((float)ani_gif_ptr->dest_height / actual_height));

		dataBuffer = ((ANIMATED_GIF *)gif_tag)->pBufferContent;

		if (ani_gif_ptr->gif_background_status == TRUE)
		{
			/* initial disposal_method */
			ani_gif_ptr->disposal_method = TO_BACKGROUND;
			ani_gif_ptr->gif_background_status = FALSE;
		}

		/* Disposal method and background extraction */
		if(ani_gif_ptr->disposal_method == UNSPECIFIED || 
			ani_gif_ptr->disposal_method == DONT_DISPOSE)
		{
			m_tag = (MEMORY_TAG)daVinciHEAP_allocateMoveableBlock( dh * dw * 4, DAVINCI_HEAP_USER_SCRATCH);
			if(m_tag != NULL)
			{
				bg_buffer = daVinciHEAP_lock(m_tag);

				if(bg_buffer == NULL)
				    status = NOT_OK;
			}
			else
			{
				return (NOT_ENOUGH_MEMORY);
			}
			if (status == OK)
			{
				/* read the contents into buffer */
#if 1
				/* read the contents into buffer */
			    LGReadBlock(gif_info->hw_fg_area_tag, (USHORT)(curr_x + gif_info->gif_x), (USHORT)(curr_y + gif_info->gif_y ), dw, dh, bg_buffer, 0 /* Unused */);
#else				
				for (top = 0; (top < dh) && (ani_gif_ptr->ani_status == RUNNING); top++)
				{
					LGReadRow(gif_info->hw_fg_area_tag, 
						(USHORT)(curr_x + gif_info->gif_x), 
						(USHORT)(curr_y + gif_info->gif_y + top), 
						(UBYTE *)(bg_buffer + top * dw ), 
						(USHORT)dw
						);
				}
#endif
			}
		}
		else 
		{
			if(ani_gif_ptr->prev_image.draw_x != ani_gif_ptr->cur_image.draw_x || 
			ani_gif_ptr->prev_image.draw_y != ani_gif_ptr->cur_image.draw_y)
			{
				/* for previous image, calculate x and y values */
				prev_x = (USHORT)((ani_gif_ptr->prev_image.draw_x - gif_info->gif_x) * ((float)ani_gif_ptr->dest_width / actual_width));
				prev_y = (USHORT)((ani_gif_ptr->prev_image.draw_y - gif_info->gif_y) * ((float)ani_gif_ptr->dest_height / actual_height));

				for(top = 0; 
				top < (ani_gif_ptr->prev_image.height * ((float)ani_gif_ptr->dest_height / actual_height)) && 
					(ani_gif_ptr->ani_status == RUNNING);
				top++)
				{
					/* calculate where exactly to jump */
					curr_index = (prev_y + top) * ani_gif_ptr->dest_width + prev_x;
					/* get rid of the previous image */

					LGDrawRowExt(gif_info->hw_fg_area_tag, 
					    (USHORT)(prev_x + gif_info->gif_x), 
					    (USHORT)(prev_y + gif_info->gif_y + top), 
					    (USHORT)(ani_gif_ptr->prev_image.width * (float)ani_gif_ptr->dest_width / actual_width), 
					    (UBYTE *)(ani_gif_ptr->backgroundBuffer + curr_index ), 
					    BPP8,
					    BLITMODE_NO_TRANSPARENT);
				}
			}
			/* update previous image details */
			ani_gif_ptr->prev_image.draw_x = ani_gif_ptr->cur_image.draw_x;
			ani_gif_ptr->prev_image.draw_y = ani_gif_ptr->cur_image.draw_y;
			ani_gif_ptr->prev_image.width = ani_gif_ptr->cur_image.width;
			ani_gif_ptr->prev_image.height = ani_gif_ptr->cur_image.height;
		}

		/* Calculate fractional component in 16:15 fixed point */
		currSY = 0;
		dSY = ( ( sh * 32768 ) / dh );

		/* doesn't support scaling of interlaced images */
		curr_index = 0;
		for (top = 0; (top < dh) && (ani_gif_ptr->ani_status == RUNNING); top++)
		{
			/* Interlaced Image */
			if ( gif_info->interlaced == 1 )
			{
				if ( top == 0 )
				{
					int_y = 0;
					int_step = 8;
					int_next = 8;
				}
				else
				{
	            	int_y += int_step;
	                if ( int_y >= dh)
	                {
	                	if (int_step == 8 && int_next == 8)
	                    {
	                    	int_next = 4;
	                    	int_y = 4;
	                    }
	                    else
	                    {
	                    	int_step = int_next;
	                        int_next /= 2;
	                        int_y = int_next;
	                    }
	                }

				}
			}
			else 
			{
				/* if non-interlaced image */
				int_y = top;
			}
			destination = dataBuffer + (currSY / 32768) * (sw);
			currSY += dSY;
			scaleLineBuffer(destination, sw, buffer, dw);
			curr_index = ((curr_y + int_y) * ani_gif_ptr->dest_width ) + curr_x;

			/* mask with the transparent pixels */
			if (ani_gif_ptr->disposal_method == UNSPECIFIED || 
				ani_gif_ptr->disposal_method == DONT_DISPOSE)
			{
				for (i = 0; i < dw; i++)
				{
					if (((*(buffer + i)) & 0xFF000000) == 0)
					{
						*(buffer + i) = *(bg_buffer + (top * dw ) + i);
					}

				}				
			}
			else
			{
				for (i = 0; i < dw; i++)
				{
					if ((*(buffer + i)  & 0xFF000000) == 0)
					{
						*(buffer + i) = *(ani_gif_ptr->backgroundBuffer + curr_index + i);
					}
				}
			}
			/* draw row by row */
			if(ani_gif_ptr->ani_status == RUNNING)
			{
			    LGDrawRowExt(gif_info->hw_fg_area_tag, 
			                (USHORT)(curr_x + gif_info->gif_x),
			                (USHORT)(curr_y + gif_info->gif_y + int_y),
			                (USHORT)(ani_gif_ptr->cur_image.width * ((float)ani_gif_ptr->dest_width / actual_width)),
			                (UBYTE *)buffer, 
			                BPP8,
			                BLITMODE_NO_TRANSPARENT);

			}
		}
		/* free the allocated buffer */
		if (ani_gif_ptr->disposal_method == DONT_DISPOSE || ani_gif_ptr->disposal_method == UNSPECIFIED)
		{
			if(daVinciHEAP_unlock( m_tag) == OK)
			{
                status = daVinciHEAP_releaseMoveableBlock(m_tag);
			}
		}
	}
	return status;
}

/*****************************************************************************
Function:		Gif_Draw
Description:	Draws the normal Gif using the parameters specified
Parameters:		gif_tag,	- tag of the existing gif
				dest_x, dest_y,		- destination x and y
Returns:		OK
				ERROR

Note:	This function supports drawing of interlaced images
******************************************************************************/
STATUS Gif_Draw(TAG gif_tag, USHORT dest_x, USHORT dest_y)
{
	USHORT top;
	USHORT int_y, i;
	ULONG curr_index;
	UBYTE int_step;
	UBYTE int_next;
	STATUS status = OK;
	MEMORY_TAG m_tag;
	ULONG *buffer;
	ULONG *dataBuffer; 
	ULONG *backgroundBuffer;
	USHORT height, width;
	ANIMATED_GIF *ani_gif_ptr;
	GIF_INFO *gif_info;
	uint32_t *image_direct_memory;

	if(gif_tag != NULL)
	{
	    MEMORY_TAG p_tag_image_direct_memory;
	    
		ani_gif_ptr = (ANIMATED_GIF *)gif_tag;
		gif_info = (GIF_INFO *)ani_gif_ptr->gif_info;

		width = ani_gif_ptr->cur_image.width;
		height = ani_gif_ptr->cur_image.height;
		
	    p_tag_image_direct_memory = (MEMORY_TAG)daVinciHEAP_allocateMoveableBlock(width*height*4, DAVINCI_HEAP_USER_SCRATCH);
	    if(p_tag_image_direct_memory != NULL)
	    {
	        image_direct_memory = daVinciHEAP_lock( p_tag_image_direct_memory);
	        if(image_direct_memory == NULL)
	        {
	            return ERROR;
	        }    
	    }
		else
		{
		    return ERROR;
		}
		
		    
		dataBuffer = ((ANIMATED_GIF *)gif_tag)->pBufferContent;
		backgroundBuffer = ((ANIMATED_GIF *)gif_tag)->backgroundBuffer;

		if (ani_gif_ptr->buffer_m_tag == NULL)
		{
			/* no content is there to blit */
			return (BLIT_ERROR);
		}
		
		if (ani_gif_ptr->gif_background_status == TRUE)
		{
			/* initial disposal_method */
			ani_gif_ptr->disposal_method = TO_BACKGROUND;
			ani_gif_ptr->gif_background_status = FALSE;
		}

		/* Disposal method and background extraction */
		if(ani_gif_ptr->disposal_method == UNSPECIFIED || 
			ani_gif_ptr->disposal_method == DONT_DISPOSE)
		{
			m_tag = (MEMORY_TAG) daVinciHEAP_allocateMoveableBlock(height * width * 4, DAVINCI_HEAP_USER_SCRATCH);
			if(m_tag != NULL)
			{
				buffer = daVinciHEAP_lock(m_tag);
			}
			else
			{
				return (NOT_ENOUGH_MEMORY);
			}
			if (buffer != NULL)
			{
#if 1
                LGReadBlock(gif_info->hw_fg_area_tag, (USHORT)dest_x, (USHORT)(dest_y), width, height, buffer, 0/*Unused */);
#else
				/* read the contents into buffer */
				for (top = 0; (top < height) && (ani_gif_ptr->ani_status == RUNNING); top++)
				{
					LGReadRow(gif_info->hw_fg_area_tag,
						(USHORT)dest_x, 
						(USHORT)(dest_y + top), 
						(UBYTE *)(buffer + top*width ), 
						(USHORT)width);
				}
#endif
			}
		}
		else	/* disposal method is assumed to be TO_BACKGROUND */
		{
			/* X and Y varying, so clear the previous image */
			if(ani_gif_ptr->prev_image.draw_x != dest_x || 
				ani_gif_ptr->prev_image.draw_y != dest_y)
			{
				for(top = 0; 
				top < ani_gif_ptr->prev_image.height && (ani_gif_ptr->ani_status == RUNNING);
				top++)
				{
					curr_index = (ani_gif_ptr->prev_image.draw_y - gif_info->gif_y + top) * 
						gif_info->log_screen_width + (ani_gif_ptr->prev_image.draw_x - gif_info->gif_x);

#if 0
                    memcpy(image_direct_memory + (top *gif_info->log_screen_width),(ani_gif_ptr->backgroundBuffer + curr_index), 4 *gif_info->log_screen_width );
#else
					LGDrawRowExt(gif_info->hw_fg_area_tag, 
						ani_gif_ptr->prev_image.draw_x, 
						(USHORT)(ani_gif_ptr->prev_image.draw_y + top),  
						ani_gif_ptr->prev_image.width, 
						(UBYTE *)(ani_gif_ptr->backgroundBuffer + curr_index ), 
						BPP8,
						BLITMODE_NO_TRANSPARENT);
#endif						
				}
			}
			/* update previous image details */
			ani_gif_ptr->prev_image.draw_x = dest_x;
			ani_gif_ptr->prev_image.draw_y = dest_y;
			ani_gif_ptr->prev_image.width = width;
			ani_gif_ptr->prev_image.height = height;
		}

		/* for interlaced images */
		for(top = 0; (top < height) && (ani_gif_ptr->ani_status == RUNNING); ++top)
		{
			/* Interlaced Image */
			if ( gif_info->interlaced == 1 )
			{
				if ( top == 0 )
				{
					int_y = 0;
					int_step = 8;
					int_next = 8; 
				}
				else
				{
	            	int_y += int_step;
	                if ( int_y >= height)
	                {
	                	if (int_step == 8 && int_next == 8)
	                    {
	                    	int_next = 4;
	                    	int_y = 4;
	                    }
	                    else
	                    {
	                    	int_step = int_next;
	                        int_next /= 2;
	                        int_y = int_next;
	                    }
	                }

				}
			}
			else 
			{
				/* if non-interlaced image */
				int_y = top;
			}

			/* very important to keep track of this variable */
			curr_index = ((ani_gif_ptr->cur_image.draw_y - gif_info->gif_y + int_y) * gif_info->log_screen_width ) + ((ani_gif_ptr->cur_image.draw_x - gif_info->gif_x) ); 

			/* check for disposal value -  to mask with the transparent value */
			if(ani_gif_ptr->disposal_method == DONT_DISPOSE || 
				ani_gif_ptr->disposal_method == UNSPECIFIED)
			{
				for (i = 0; i < width; i++)
				{
					if ((*(dataBuffer + top*width + i) & 0xFF000000) == 0)
					{
						*(dataBuffer + top*width + i) = *(buffer + int_y*width + i);
					}
				}
			}
			else
			{
				for(i = 0; i < width; i++)
				{
					if((*(dataBuffer + top*width + i)  & 0xFF000000) == 0 )
					{
						*(dataBuffer + top*width + i) = *(ani_gif_ptr->backgroundBuffer + curr_index + i);
					}
				}
			}
			
			/* draw the actual content */
			if (ani_gif_ptr->ani_status == RUNNING)
			{

#if 1
                    memcpy((void *)(image_direct_memory + int_y *width),(UBYTE *)(dataBuffer + top*width), 4 *width );
#else
			
			    LGDrawRowExt(gif_info->hw_fg_area_tag, 
					dest_x, 
					(USHORT)(dest_y + int_y),
					(USHORT) width, 
                    (UBYTE *)(dataBuffer + top*width), 
					BPP8,
					BLITMODE_NO_TRANSPARENT);

#endif					
			}
		}
    
        /* Display the GIF */
           LGDrawBlock(gif_info->hw_fg_area_tag, dest_x, dest_y, width, height, image_direct_memory,  BPP8,BLITMODE_NO_TRANSPARENT );
		
		/* free the allocated buffer */
         if( OK == daVinciHEAP_unlock(p_tag_image_direct_memory))
             status = daVinciHEAP_releaseMoveableBlock(p_tag_image_direct_memory);
	     else
             status = NOT_OK;	
        if (ani_gif_ptr->disposal_method == DONT_DISPOSE || ani_gif_ptr->disposal_method == UNSPECIFIED)
        {
             if(daVinciHEAP_unlock( m_tag) == OK)
            {
                 status |= daVinciHEAP_releaseMoveableBlock(m_tag);
            }
	        else
                status = NOT_OK;	
        }
	}
	return status;
}

/*****************************************************************************
Function:      ExtractImage
Description:   Extracts the contents of the image into the Buffer.
Parameters:    
Returns:       OK 
               ERROR - Problem processing GIF 
******************************************************************************/
static STATUS ExtractImage(TAG fg_area, GIF_INFO *gif_info,USHORT file_position, UBYTE *imageBuffer)
{
    STATUS status = ERROR;
    USHORT lcs;
    USHORT draw_x;
    USHORT draw_y;
    UBYTE flags;
	USHORT width, height;

	if(gif_info != NULL)
	{
		/* Extract the X and Y positions of the Image */    
		draw_x = gif_info->gif_x + ExtractUShort(&(gif_info->file));
		draw_y = gif_info->gif_y + ExtractUShort(&(gif_info->file));

		/* logical screen width and height of each frame */	
		width  = ExtractUShort(&(gif_info->file));		
		height = ExtractUShort(&(gif_info->file));

		gif_info->ani_gif_ptr->cur_image.width = width;
		gif_info->ani_gif_ptr->cur_image.height = height;

		/* logical X and Y screen position to draw the gif */
		gif_info->ani_gif_ptr->cur_image.draw_x = draw_x;
		gif_info->ani_gif_ptr->cur_image.draw_y = draw_y;

		/* check whether image buffer given by calling function */
		if (imageBuffer == NULL)
		{			
			if (gif_info->ani_gif_ptr->buffer_m_tag == NULL)
			{
				/* allocate the maximum */
				gif_info->ani_gif_ptr->buffer_m_tag = daVinciHEAP_allocateMoveableBlock(gif_info->log_screen_height * gif_info->log_screen_width *4,DAVINCI_HEAP_USER_SCRATCH);
				if(gif_info->ani_gif_ptr->buffer_m_tag != NULL)
				{
					gif_info->ani_gif_ptr->pBufferContent = daVinciHEAP_lock(gif_info->ani_gif_ptr->buffer_m_tag);
					if(gif_info->ani_gif_ptr->pBufferContent == NULL)
					{
						return (NOT_ENOUGH_MEMORY);
					}
					else
						status = OK;
				}
				else
				{
					return (NOT_ENOUGH_MEMORY);
				}
			}
			else	/* already buffer allocated */
			{
				status = OK;
			}
		}
		else
		{
			/* got the imageBuffer from the calling function */
            
            /* Application must make sure that imageBuffer is word aligned - janaki*/
			gif_info->ani_gif_ptr->pBufferContent = (ULONG *)imageBuffer;
			status = OK;
		}
        /* No issues with memory, so, proceed further */
		if(OK == status)
		{
			flags = ExtractUByte(&(gif_info->file));
			gif_info->local_colour_table = ExtractBitsFromUByte(BIT_MASK_7, flags);
			gif_info->interlaced  = ExtractBitsFromUByte(BIT_MASK_6, flags);
			gif_info->local_sorted  = ExtractBitsFromUByte(BIT_MASK_5, flags);
			lcs  = ExtractBitsFromUByte(BIT_MASK_210, flags);
			gif_info->local_colour_size  = 3 * (2 << lcs); 

			if (gif_info->local_colour_table == 1)
			{
				ExtractTable(&gif_info->file, &(gif_info->gif_global_colour_palette[0]), gif_info->local_colour_size);
//				GenerateGifColourMap(fg_area, gif_info, gif_info->local_colour_size, gif_info->local_sorted, gif_info->gif_local_color_map);
				/* If this was the first image and we haven't managed to set the palette
				yet stop trying to set it as it will upset the colour mappings used 
				for previous images */
				if ((gif_info->num_frames == 0) && (gif_info->set_osd_palette == DO_SET_PALETTE))
				{
					gif_info->set_osd_palette = DONT_SET_PALETTE;
				}
			}

			/* decode the LZW image */
			if ( ReadLZWImage(gif_info->ani_gif_ptr->pBufferContent, gif_info) != OK )
			{
				return (DECODE_ERROR);
			}

			gif_info->num_frames++; /* one more image has been decoded */
			gif_info->ani_gif_ptr->num_frames++;
		}
	}	
	return(status);
}

/*****************************************************************************
Function:      ExtractGif
Description:   Start processing the Gif
Parameters:    
Returns:       OK 
               ERROR - Problem processing GIF 
******************************************************************************/
STATUS ExtractGif(TAG fg_area,TAG gif_tag, TAG tgif_info, UBYTE *imageBuffer, OSDYUVCOLOUR *palette)
{
	STATUS status = OK;
	BOOLEAN	fdecode = TRUE;
    UBYTE block_type = GIF_NULL_BLOCK;
	ULONG	file_position; 
		
	GIF_INFO *gif_info = (GIF_INFO*)tgif_info;

	if(gif_info == NULL)
	{
		return ERROR;
	}
	/* Use This to Store the File Position once again */
	file_position = gif_info->file.file_position;
	
	if ( gif_info->file.file_position == 0 && gif_info->file.first_byte != NULL)
	{
		ExtractGifHeader( gif_info );
		ExtractLogicalScreenDesc( gif_info );
		
		/* No Control Blocks Here */
		if ((gif_info->set_osd_palette == DO_SET_PALETTE) && (gif_info->use_gif_bg_colour == TRUE)) 
		{
		    gif_info->transparent_index = NULL_COLOUR_INDEX;
		   	gif_info->transparent_index_constant = TRUE;
		}
		else
		{
			gif_info->transparent_index_constant = FALSE;
		}
    	
		if (gif_info->global_colour_table == 1) /* optional global colour table */
		{
			ExtractTable(&gif_info->file, &(gif_info->gif_global_colour_palette[0]), gif_info->global_colour_size);
#if 0  /* JANAKI */              
			if (imageBuffer == NULL)
			{
				/* generate the YUV palette from the RGB palette  - YUV Palette extracted from area tag */
				status = GenerateGifColourMap(fg_area, 
										  gif_info, 
										  gif_info->global_colour_size, 
										  gif_info->global_sorted, 
										  gif_info->gif_global_color_map);
			}
			else
			{
                            /* generate the YUV palette from the RGB palette - YUV palette given by calling function */
                            status = GeneratePalette(gif_info, palette);
			}
#endif
		}
		else if (gif_info->use_gif_bg_colour == TRUE)
		{
			gif_info->use_gif_bg_colour = FALSE;
		}
		/* the next file position for animation starts from here - which is starting of data blocks */
		gif_info->Data_offset_File_Postion = (USHORT) gif_info->file.file_position;
	}    
	

	if (status == OK)
	{
		block_type = ExtractUByte(&gif_info->file);
	}
	
	/* Control Block Not Needed */    
	while ((status == OK) && (block_type != GIF_TRAILER) && fdecode)
	{
		switch(block_type)
		{
			case GIF_EXTENSION_INTRODUCER:
				status = ExtractExtension(gif_info);
				break;
		            
		    case GIF_IMAGE_DESCRIPTOR:
				status  = ExtractImage(fg_area, gif_info, (USHORT)file_position, imageBuffer);
				fdecode = FALSE;
				break;
		            
		    case GIF_NULL_BLOCK:
				status = OK;
				break;
		            
		    default: 
				status = ERROR; /* unknown block */
				break;
		}        
		if (status == OK && fdecode )
		{
			block_type = ExtractUByte(&gif_info->file);
		}
	}
	
	if (status != OK)
	{
		/* 
		 * Nothing To do More 
		 * Just Return Back the Error 
		 */
		return status;
	}
	
/* TODO: Rework on this and set the palette accordingly */
/*	if ((gif_info->set_osd_palette == PALETTE_SET)    &&
	        (gif_info->use_gif_bg_colour == TRUE)         &&
	        (gif_info->transparent_index_constant == TRUE)&&
	        (gif_info->transparent_flag == 1)               )
	{
		gif_yuv_palette[gif_info->transparent_index].transp = 0x00;
		HDISetOSDAreaPaletteColour(gif_info->hw_fg_area_tag, 
		gif_yuv_palette, 
		(UBYTE)gif_info->transparent_index);
	}
*/	
	if(block_type == GIF_TRAILER)
	{
		/* To start the animation once again */
		gif_info->file.file_position = gif_info->Data_offset_File_Postion;
		gif_info->num_frames = (UBYTE)-1;	/* To meet the condition for animate once */
		gif_info->ani_gif_ptr->num_frames = (UBYTE)-1;
		status = ExtractGif(fg_area, gif_tag, tgif_info, imageBuffer, palette);
	}
	return status;
}

/*****************************************************************************
Function:      DecodeGif

Description:   Processes the GIF stream.
               Either Animated or Still GIFs may be displayed.

Parameters:    payload - payload of message sent to decode gif containing required data

Returns:       OK all images drawn, GFX task / GIF task informed to start animating.
               ERROR - Problem processing GIF - image may be corrupted on screen
               or no. of gifs displaying is greater than MAX_ANIMATED_GIF
******************************************************************************/
STATUS DecodeGif(GFX_PL_DECODE_GIF *payload)
{
	USHORT	loop, value;
	STATUS	status = ERROR;
	SHORT	gif_slot = -1;
	ANIMATED_GIF *ani_gif_ptr;
	USHORT top, width, height;

	if(payload->gif_tag != NULL)
	{
		ani_gif_ptr = (ANIMATED_GIF *) payload->gif_tag;
		for (loop = 0; loop < MAX_ANIMATED_GIF; ++loop)
		{
			if (gif_info[loop].ani_gif_ptr == NULL)
			{
				gif_slot = loop;
				for (value = 0; value < 256; value++)
				{
					gif_info[loop].gif_global_color_map[value] = (UBYTE)value;
					gif_info[loop].gif_local_color_map[value] = (UBYTE)value;
				}
				break;
			}
			else if(gif_info[loop].ani_gif_ptr == (ANIMATED_GIF *)payload->gif_tag)
			{
				gif_slot = loop;
				break;
			}
		}

		if (gif_slot == -1 )
		{
			/* Already no free slots available in the Gif*/
			return ERROR;
		}

		gif_info[gif_slot].ani_gif_ptr = (ANIMATED_GIF *)payload->gif_tag;
		ani_gif_ptr->gif_background_status = TRUE;	/* initialize to store background pixels of the active gif */

		/* "Open" file */
		gif_info[gif_slot].file.first_byte = payload->gif_data;
		gif_info[gif_slot].file.file_position = 0;
		/* Initialise gif info from payload */
		gif_info[gif_slot].gif_x = payload->x;
		gif_info[gif_slot].gif_y = payload->y;
		gif_info[gif_slot].dest_width = payload->dest_width;
		gif_info[gif_slot].dest_height = payload->dest_height;
        gif_info[gif_slot].hw_fg_area_tag  = payload->fg_area;
		/* number of frames has to be -1 initially */
		gif_info[gif_slot].ani_gif_ptr->num_frames = (UBYTE)-1;
		if (payload->ago.load_palette == TRUE)
		{
			gif_info[gif_slot].set_osd_palette = DO_SET_PALETTE;
		}
		else
		{
			gif_info[gif_slot].set_osd_palette = DONT_SET_PALETTE;
		}
		gif_info[gif_slot].keep_colour_mask = payload->ago.keep_colour_mask;
		gif_info[gif_slot].use_gif_bg_colour = payload->ago.use_gif_background_colour;
		ani_gif_ptr->gif_info = &gif_info[gif_slot]; /* update the gif_info of ANIMATED_GIF */
		if (ani_gif_ptr->buffer_m_tag == NULL)
		{
			AddAnimatedGifMemory(payload->gif_tag); /* add gif_tag to the list */
		}
		
		/* start processing the Gif stream - this decodes first frame */
		status = ExtractGif(payload->fg_area,payload->gif_tag, &gif_info[gif_slot], 0, 0);

		ani_gif_ptr = gif_info[gif_slot].ani_gif_ptr;
		/* height and width to extract background contents of the GIF */
		if (ani_gif_ptr->scaling == TRUE)
		{
			height = gif_info[gif_slot].dest_height;
			width = gif_info[gif_slot].dest_width;
		}
		else
		{
			height = gif_info[gif_slot].log_screen_height;
			width = gif_info[gif_slot].log_screen_width;
		}

		if(ani_gif_ptr->actual_background_tag == NULL && status == OK)
		{
			/* to store the background contents of actual resolution */
			ani_gif_ptr->actual_background_tag = daVinciHEAP_allocateMoveableBlock( height * width *4, DAVINCI_HEAP_USER_SCRATCH);
			if(ani_gif_ptr->actual_background_tag != NULL)
			{
				ani_gif_ptr->backgroundBuffer = daVinciHEAP_lock(ani_gif_ptr->actual_background_tag);
				if(ani_gif_ptr->backgroundBuffer != NULL)
				{
				    LGReadBlock(gif_info[gif_slot].hw_fg_area_tag, (USHORT)gif_info[gif_slot].gif_x, (USHORT)(gif_info[gif_slot].gif_y), width, height, ani_gif_ptr->backgroundBuffer, 0 /*this argument is not in use */);
#if 0				    
					/* to store the background pixels of the gif */
					for(top = 0; top < height; ++top)
					{
						LGReadRow (gif_info[gif_slot].hw_fg_area_tag, (USHORT)gif_info[gif_slot].gif_x, (USHORT)(gif_info[gif_slot].gif_y + top),
										(UBYTE *)(ani_gif_ptr->backgroundBuffer + top*width), (USHORT)width);
					}
#endif					
				}
			}
			else
			{
				status = NOT_ENOUGH_MEMORY;
			}
		}

		/* initially previous image contents are same as current image */
		ani_gif_ptr->prev_image.draw_x = ani_gif_ptr->cur_image.draw_x;
		ani_gif_ptr->prev_image.draw_y = ani_gif_ptr->cur_image.draw_y;
		ani_gif_ptr->prev_image.height = ani_gif_ptr->cur_image.height;
		ani_gif_ptr->prev_image.width = ani_gif_ptr->cur_image.width;		

		if ( status != OK )
		{
			/*Remove the Tag From Further More Processing*/
			RemoveAnimatedGifMemory((MEMORY_TAG)payload->gif_tag);
		}
	}
	return(status);
}


#if 0
				if(APIMemoryRequest( &ani_gif_ptr->actual_background_tag, 0, height * width * 4) == OK)
					status = APIMemoryLock( ani_gif_ptr->actual_background_tag, (void **)&ani_gif_ptr->backgroundBuffer);
/*****************************************************************************
Function:      GeneratePalette
Description:   Generates the YUV palette from the gif RGB palette
Parameters:   
Returns:       Returns with the status OK
*****************************************************************************/
static STATUS GeneratePalette(GIF_INFO *gif_info, OSDYUVCOLOUR *palette)
{
	STATUS status = ERROR;
	OSDRGBCOLOUR rgb;
	USHORT gif_num_cols = 256;
	USHORT loop;

	if(gif_info != NULL && palette != NULL)
	{
		gif_num_cols = gif_info->global_colour_size / 3;
		for (loop = 0; loop < gif_num_cols; loop++)
		{
		    /* For each colour in the GIF global palette find the nearest match in the OSD palette */
		    rgb.r = gif_info->gif_global_colour_palette[(loop*3)+0];
		    rgb.g = gif_info->gif_global_colour_palette[(loop*3)+1];
		    rgb.b = gif_info->gif_global_colour_palette[(loop*3)+2];
		    gif_info->gif_global_color_map[loop] = NearestColourYuv(&rgb, palette, 256, 0);
		}
		/* assuming the given palette's transparency index is at 0th location */
		gif_info->palette_transparent_index = 0;
		status = OK;
	}
	return status;
}
#endif 

/*****************************************************************************
Function:      ExtractUByte
Description:   Extract UBYTE from GIF stream and increment data_offset to 
               next new byte.
Parameters:   
               file - Data access control structure pointer 
               data_offset - offset into the GIF data stream to extract info
                             from, this is updated to the byte after the extracted
                             information.
Returns:       Value of byte 
*****************************************************************************/
static UBYTE ExtractUByte(FILE_EMULATOR *file)
{
    UBYTE ret_val;
    
    ret_val = (UBYTE)(*(file->first_byte + (file->file_position++)));
    
    return(ret_val);
}

/*****************************************************************************
Function:      ExtractUShort
Description:   Extract USHORT from GIF stream and increment data_offset to 
               next new byte.
Parameters:   
               file - Data access control structure pointer 
               data_offset - offset into the GIF data stream to extract info
                             from, this is updated to the byte after the extracted
                             information.
Returns:       Value of 2 byte quantity in order LS followed by MS byte
*****************************************************************************/
static USHORT ExtractUShort(FILE_EMULATOR *file)
{
    USHORT ret_val;
    UBYTE lobyte, hibyte;
    
    lobyte = (UBYTE)(*(file->first_byte + (file->file_position++)));
    hibyte = (UBYTE)(*(file->first_byte + (file->file_position++)));
    ret_val = lobyte + (hibyte << 8);
    
    return(ret_val);
}

/*****************************************************************************
Function:      ExtractTable
Description:   Extract a number of bytes into a given buffer
Parameters:    file  - Data access control structure pointer 
               data - Pointer to place to put data
               size - number of bytes to copy
Returns:       Status
 *****************************************************************************/

static STATUS ExtractTable(FILE_EMULATOR *file, void *data, USHORT size)
{
    memcpy(data, (void *)((file->first_byte + file->file_position)), size);
    file->file_position+=size;
    return(OK);
}

/*****************************************************************************
Function:      ExtractBitsFromUByte
Description:   
               Extract value corresponding to the byte mask shifted to the 
               LS position.
               eg a mask of 0x80 is the top bit of the byte, the value 0 or 1
               is returned.
               
Parameters:   
               gif_data - The beginning of the GIF data stream.
               data_offset - offset into the GIF data stream to extract info
                             from.
               mask   - mask of bits to calculate value.
               increment - if TRUE increment the data_offset
Returns:       Value of bits in mask
 *****************************************************************************/

static UBYTE ExtractBitsFromUByte(UBYTE mask, UBYTE data)
{
    UBYTE ret_val;
    
    ret_val = data & mask;
    
    while ((mask & 0x01) == 0) /* Keep shifting right until the LS bit of the mask reaches bit 0 */
    {
        mask = mask>>1;
        ret_val = ret_val >>1;
    }
    
    return(ret_val);
}

/*****************************************************************************
Function:      ExtractGifHeader

Description:   Extract header from GIF stream and increment data_offset to 
               next new byte.

Parameters:    gif_info - Structure to put info about GIF stream in.

Returns:       OK 
               ERROR - Problem processing GIF 
 *****************************************************************************/

static STATUS ExtractGifHeader(GIF_INFO *gif_info)
{
	STATUS status = ERROR;
	GIFHeader *m_GifHeader;
	m_GifHeader = (GIFHeader *) gif_info->file.first_byte;

	if(gif_info != NULL && gif_info->file.first_byte != NULL)
	{
		/* Check the GifHeader that are supported */
		if ((memcmp(m_GifHeader->m_cSignature, "GIF", 3) != 0 &&
			(memcmp(m_GifHeader->m_cVersion, "87a", 3) != 0 ||
			 memcmp(m_GifHeader->m_cVersion, "89a", 3) != 0)) == OK)
		{
			gif_info->file.file_position = GIF_HEADER_SIZE;	/* set the file position to 0 */
			gif_info->num_frames = 0;	/* initialize the num_frames to 0 */
			status = OK;
		}
		else
		{
			status = ERROR;
		}
	}
	return status;
}

/*****************************************************************************
Function:      ExtractLogicalScreenDesc

Description:   Extract appropriate info from GIF stream and increment data_offset to 
               next new byte.

Parameters:    gif_info - Structure to put info about GIF stream in.

Returns:       OK 
               ERROR - Problem processing GIF 
 *****************************************************************************/
static STATUS ExtractLogicalScreenDesc(GIF_INFO *gif_info)
{
    USHORT gcs;
    UBYTE flags;
    
    gif_info->log_screen_width     = ExtractUShort(&(gif_info->file));
    gif_info->log_screen_height    = ExtractUShort(&(gif_info->file));
    flags                          = ExtractUByte(&(gif_info->file));
    gif_info->global_colour_table  = ExtractBitsFromUByte(BIT_MASK_7, flags);
    /*  gif_info->colour_resolution    = ExtractBitsFromMask(BIT_MASK_654, gif_data, data_offset, FALSE);*/
    gif_info->global_sorted        = ExtractBitsFromUByte(BIT_MASK_3, flags);
    gcs                            = ExtractBitsFromUByte(BIT_MASK_210, flags);
    gif_info->global_colour_size   = 3 * (2 << gcs); 
    gif_info->background_index     = ExtractUByte(&(gif_info->file)); 
    /* gif_info->pixel_aspect_ratio */ ExtractUByte(&(gif_info->file));
    return(OK);
}

/*****************************************************************************
Function:      ExtractGraphicControlExtension

Description:   Extract the GraphicControlExtension block.

Parameters:    gif_info - Structure to put info about GIF stream in.

Returns:       OK 
               ERROR - Problem processing GIF 
 *****************************************************************************/
static STATUS ExtractGraphicControlExtension(GIF_INFO *gif_info)
{
	UBYTE block_size;
	UBYTE transparent_flag;
	UBYTE transparent_index;
	UBYTE flags;
	STATUS status = OK;

	block_size = ExtractUByte(&(gif_info->file)); 
	if (block_size == GIF_GRAPHIC_EXTENSION_BLOCK_SIZE && gif_info != NULL)
	{
		if (status == OK)
		{
			flags  = ExtractUByte(&(gif_info->file));
			transparent_flag= ExtractBitsFromUByte(BIT_MASK_0, flags);
			/* Extract Disposal Method*/
			gif_info->ani_gif_ptr->disposal_method = ExtractBitsFromUByte(BIT_MASK_432, flags);
			if ( (gif_info->ani_gif_ptr->time_to_next_frame = ExtractUShort(&(gif_info->file))) == 0 )
				gif_info->ani_gif_ptr->time_to_next_frame = 1;

			transparent_index = ExtractUByte(&(gif_info->file)); 
			ExtractUByte(&(gif_info->file)); /* Block Terminator */

			/* A complex little if statment but basically saying:
			 if are have or are going to set the osd palette
			 and we are going to use the gif background colour
			 then
			 if we have already got a transparent index
			 then
			 if the current index is not equal to the previous index
			 or the current flag is not equal to the previous flag
			 then clear the flag indicating that all images have the 
			 same transparent colour */
			if (((gif_info->set_osd_palette == DO_SET_PALETTE) ||
			    (gif_info->set_osd_palette == PALETTE_SET)      ) &&
			    (gif_info->use_gif_bg_colour == TRUE)                ) 
			{
			    if (gif_info->transparent_index != NULL_COLOUR_INDEX)
			    {
			        if ((gif_info->transparent_index != transparent_index) ||
			            (gif_info->transparent_flag  != transparent_flag)    )
			        {
			            gif_info->transparent_index_constant = FALSE;
			        }
			    }
			}
			gif_info->transparent_flag  = transparent_flag;
			gif_info->transparent_index = transparent_index;
		}
	}
	return(status);
}

/*****************************************************************************
Function:      ExtractExtension

Description:   Extract the various control extension blocks.

Parameters:    gif_info - Structure to put info about GIF stream in.

Returns:       OK 
               ERROR - Problem processing GIF 
 *****************************************************************************/
static STATUS ExtractExtension(GIF_INFO *gif_info )
{
    STATUS status = ERROR;
    UBYTE extension_type;

	if(gif_info != NULL)
	{
		extension_type = ExtractUByte(&(gif_info->file));
		switch(extension_type)
		{
		case GIF_GRAPHIC_CONTROL_EXTENSION:
			status = ExtractGraphicControlExtension(gif_info);
		    break;
		    
		case GIF_COMMENT_EXTENSION:
		    status = ExtractCommentExtension(&(gif_info->file));
		    break;
		    
		case GIF_PLAIN_TEXT_EXTENSION:
		    status = ExtractPlainTextExtension(&(gif_info->file));
		    break;
		    
		case GIF_APPLICATION_EXTENSION:
		    status = ExtractApplicationExtension(&(gif_info->file));
		    break;
		    
		default:
		    status = ERROR; /* Unknown Extension */
		    break;
		}
	}
    return(status);
}

/*****************************************************************************
Function:      ExtractCommentExtension

Description:   Extract the comment extention block.

Parameters:    file - File pointer.

Returns:       OK 
               ERROR - Problem processing GIF 
 *****************************************************************************/

static STATUS ExtractCommentExtension(FILE_EMULATOR *file)
{
    STATUS status;

    status = ExtractApplicationExtension(file); /* These two have the same format and are unused */

    return(status);
}

/*****************************************************************************
Function:      ExtractApplicationExtension

Description:   Extract the Application extention block.

Parameters:    file - File pointer.

Returns:       OK 
               ERROR - Problem processing GIF 
 *****************************************************************************/
static STATUS ExtractApplicationExtension(FILE_EMULATOR *file)
{
    UBYTE block_size;
    STATUS status = OK;
    
    block_size = ExtractUByte(file); 
    /* read past all the data - it is not used in this implementation */
    while ((block_size != 0) && (status == OK))
    {
        file->file_position += block_size;
        block_size = ExtractUByte(file); 
    }
    
    return(status);
}

/*****************************************************************************
Function:      ExtractPlainTextExtension

Description:   Extract the PlainText extention block.

Parameters:    file - File pointer.

Returns:       OK 
               ERROR - Problem processing GIF 
 *****************************************************************************/
static STATUS ExtractPlainTextExtension(FILE_EMULATOR *file)
{
    STATUS status;

    status = ExtractApplicationExtension(file); /* These two have the same format and are unused */

    return(status);
}


/*****************************************************************************
Function:      ClearGif
Description:   Clears the gif from the screen
Parameters:   
Returns:       
 *****************************************************************************/
void ClearGif(ANIMATED_GIF *ani_gif_ptr)
{
	USHORT i,height,width;
	GIF_INFO *gif_info;
	gif_info = (GIF_INFO *)ani_gif_ptr->gif_info;

	if(gif_info != NULL && ani_gif_ptr != NULL)
	{
		if (ani_gif_ptr->scaling == TRUE)
		{
			height = gif_info->dest_height;
			width = gif_info->dest_width;
		}
		else
		{
			height = gif_info->log_screen_height;
			width = gif_info->log_screen_width;
		}
		
		if (ani_gif_ptr->actual_background_tag != NULL)
		{
			for (i = 0; i < height; i++)
			{
			    LGDrawRowExt(gif_info->hw_fg_area_tag,
							gif_info->gif_x,
							(USHORT)(gif_info->gif_y + i),
							width, 
							(UBYTE *)(ani_gif_ptr->backgroundBuffer + i * width) , 
							BPP8,
							BLITMODE_NO_TRANSPARENT);
			}
		}
	}
}

/*****************************************************************************
Function:      APIIsAnimatedGif

Description:   Checks whether gif is animated one or not

Parameters:   

Returns:       OK
			   ERROR	error processing gif
 *****************************************************************************/
STATUS APIIsAnimatedGif(const UBYTE *gif_data, BOOLEAN *isAnimated)
{
	GIF_INFO gif_info = {0};
	ANIMATED_GIF ani_gif_ptr = {0};
	STATUS status = ERROR;
	UBYTE block_type = GIF_NULL_BLOCK;

	if(gif_data != NULL)
	{
		gif_info.file.first_byte = gif_data;
		gif_info.ani_gif_ptr = &ani_gif_ptr;
		ExtractGifHeader(&gif_info);
		ExtractLogicalScreenDesc(&gif_info);
		if (gif_info.global_colour_table == 1)
		{
			gif_info.file.file_position += gif_info.global_colour_size;
		}
		while ((block_type = ExtractUByte(&gif_info.file)) != GIF_TRAILER)
		{
			switch(block_type)
			{
				case GIF_EXTENSION_INTRODUCER:
					status = ExtractExtension(&gif_info);
					break;
						
				case GIF_IMAGE_DESCRIPTOR:
					status = ExtractImageInformation(&gif_info);
					break;
						
				case GIF_NULL_BLOCK:
					status = OK;
					break;
						
				default: 
					status = ERROR; /* unknown block */
					break;
			}
			if (OK == status)
			{
				if (gif_info.num_frames > 1)
				{
					break;
				}
			}
		}

		if (status != ERROR)
		{
			if (gif_info.num_frames > 1)
			{
				*isAnimated = TRUE;
			}
			else
			{
				*isAnimated = FALSE;
			}
		}
	}
	return status;
}

/*****************************************************************************
Function:      ExtractImageInformation

Description:   This function extracts each image information 

Parameters:   

Returns:       OK
			   ERROR
 *****************************************************************************/
static STATUS ExtractImageInformation(GIF_INFO *gif_info)
{
	STATUS status = OK;
	UBYTE flags;
	USHORT lcs, blocks;
	UBYTE LZW_minimum_code_size;
	UBYTE block_size;

	if(gif_info != NULL)
	{
		/* extract X and Y positions - dummy */
		ExtractUShort(&(gif_info->file));
		ExtractUShort(&(gif_info->file));

		/* extract width and height */
		ExtractUShort(&(gif_info->file));
		ExtractUShort(&(gif_info->file));

		flags = ExtractUByte(&(gif_info->file));
		gif_info->local_colour_table = ExtractBitsFromUByte(BIT_MASK_7, flags);
		gif_info->interlaced  = ExtractBitsFromUByte(BIT_MASK_6, flags);
		gif_info->local_sorted  = ExtractBitsFromUByte(BIT_MASK_5, flags);
		lcs  = ExtractBitsFromUByte(BIT_MASK_210, flags);
		gif_info->local_colour_size  = 3 * (2 << lcs);
		if (gif_info->local_colour_table == 1)
		{
			gif_info->file.file_position += gif_info->local_colour_size;
		}
		LZW_minimum_code_size = ExtractUByte(&(gif_info->file));
		blocks = 0;
		while((block_size = ExtractUByte(&(gif_info->file))) != 0)
		{
			blocks++;
			gif_info->file.file_position += block_size;
		}
		gif_info->num_frames++;		
	}
	return status;
}

/*****************************************************************************
Function:		OutPutCode

Description:	This function outputs the codes into the given buffer.

Parameters:		ptr - codetable pointer
				bufptr - buffer pointer
				gif_info - GIF info structure
				color_map - color map to use

Returns:		none
******************************************************************************/
void OutPutCode(register CODETABLE *ptr, register ULONG **bufptr, GIF_INFO *gif_info, UBYTE *color_map)
{
    UBYTE suffix = 0;
    USHORT stack_index = 0;
    ULONG argb=0;

    while (ptr)
    {
        /* push to codestack */
        codestack[stack_index++] = ptr->suffix_code;
        ptr = ptr->prefix_code;
    }
    while (stack_index)
    {
        int suffix3times ;
        /* pop out from codestack */
        suffix = codestack[--stack_index];
        if (gif_info->transparent_flag != 0 && gif_info->transparent_index == suffix)
        {
            *((*bufptr)++)  = 0;
        }
        else
        {
            /* put the palette's mapping color */
            suffix3times = suffix *3;
            *((*bufptr)++) = 0xFF000000 | 
                            (gif_info->gif_global_colour_palette[suffix3times] << 16) |
                            (gif_info->gif_global_colour_palette[suffix3times + 1] << 8) |
                            (gif_info->gif_global_colour_palette[suffix3times + 2]);
        }
    }
}

#ifdef RENDER_STATIC_GIF_DIRECT_RENDER
/* This function is for static gif rendering for HTML ENGINE */
void OutPutCode_Render(register CODETABLE *ptr, register ULONG **bufptr, GIF_INFO *gif_info, UBYTE *color_map)
{
	UBYTE suffix = 0;
	USHORT stack_index = 0;
       
       static ULONG counter =0;
       ULONG argb=0;

    while (ptr)
    {
        /* push to codestack */
        codestack[stack_index++] = ptr->suffix_code;
        ptr = ptr->prefix_code;
    }

    
    if((counter + stack_index) >= gif_info->log_screen_width)
    {
        while (stack_index)
        {
            counter++;

            /* pop out from codestack */
            suffix = codestack[--stack_index];
            if (gif_info->transparent_flag != 0 && gif_info->transparent_index == suffix)
            {
                argb = 0;
                
                *((*bufptr))  = argb;
                (*bufptr) += 1;
            }
            else
            {
                argb = 0xFF000000;
                argb |= (gif_info->gif_global_colour_palette[suffix *3] << 16);
                argb |= (gif_info->gif_global_colour_palette[suffix *3 + 1] << 8);
                argb |= (gif_info->gif_global_colour_palette[suffix *3 + 2]);

                /* put the palette's mapping color */
                *((*bufptr))  = argb;
                (*bufptr) += 1;
            }
                   
            if(counter == gif_info->log_screen_width)
            {
                (*bufptr) = (*bufptr) - (gif_info->log_screen_width );
                GifRenderOutputLineBuffer(*bufptr,gif_info->log_screen_width,row_no);
                row_no++;
                counter = 0;
            }   
        }
    
    }
    else
    {
        counter += stack_index;
        while (stack_index)
        {
            /* pop out from codestack */
            suffix = codestack[--stack_index];
            if (gif_info->transparent_flag != 0 && gif_info->transparent_index == suffix)
            {
                argb = 0;
                
                *((*bufptr))  = argb;
                (*bufptr) += 1;
            }
            else
            {
                /* put the palette's mapping color */
                argb = 0xFF000000;
                argb |= (gif_info->gif_global_colour_palette[suffix *3] << 16);
                argb |= (gif_info->gif_global_colour_palette[suffix *3 + 1] << 8);
                argb |= (gif_info->gif_global_colour_palette[suffix *3 + 2]);

                /* put the palette's mapping color */
                *((*bufptr))  = argb;
                (*bufptr) += 1;
            }
        }
    }
}

#endif

/*****************************************************************************
Function:		InsertCodeIntoTable

Description:	This function inserts the new code into the code table.

Parameters:		code - code to insert into the table
				bufptr - buffer pointer
				gif_info - GIF info structure
				color_map - color map to use

Returns:		OK
				DECODE_ERROR
******************************************************************************/
static STATUS InsertCodeIntoTable(register int code, ULONG **bufptr, GIF_INFO *gif_info, UBYTE *color_map)
{
	static available, oldcode;
	register CODETABLE *ptr;

	/* reset if code equals clear code */
	if (code == clr_code)
	{
		codesize = min_code_size + 1;
		maskcode = (1 << codesize) - 1;
		available = clr_code + 2;
		oldcode = -1;
	}
	else if (code < available)
	{
		/* output the current code */
		OutPutCode(&codetable[code], bufptr, gif_info, color_map);
		if (oldcode != -1)
		{
			/* current free slot */
			ptr = &codetable[available++];
			/* update the prefix with the old code */
			ptr->prefix_code = &codetable[oldcode];
			ptr->first_code = ptr->prefix_code->first_code;
			/* update the suffix code with the current code's first code */
			ptr->suffix_code = codetable[code].first_code;
			if ((available & maskcode) == 0 && available < MAXIMUM_CODES)
			{
				codesize++;
				maskcode += available;
			}
		}
		/* update the old code */
		oldcode = code;
	}
	else if (code == available && oldcode != -1)
	{
		/* current free slot */
		ptr = &codetable[available++];
		/* update the prefix with the old code */
		ptr->prefix_code = &codetable[oldcode];
		ptr->first_code = ptr->prefix_code->first_code;
		/* update suffix code */
		ptr->suffix_code = ptr->first_code;

		/* output the codes */
		OutPutCode(ptr, bufptr, gif_info, color_map);
		if ((available & maskcode) == 0 && available < MAXIMUM_CODES)
		{
			codesize++;
			maskcode += available;
		}
		/* update the old code */
		oldcode = code;
	}
	else
	{
		/* illegal code in code stream */
		return (DECODE_ERROR);
	}

	return (OK);
}

/*****************************************************************************
Function:		InitializeTable

Description:	Initializes the GIF code table.

Parameters:		clr_code - initial number of colors.

Returns:		none
******************************************************************************/
static void InitializeTable(register int clr_code)
{
	register int code;

	/* initialize the code table with the available number of colors */
	for (code = 0; code < clr_code; code++)
	{
		codetable[code].prefix_code = (CODETABLE*)0;
		codetable[code].first_code = code;
		codetable[code].suffix_code = code;
	}
}

/*****************************************************************************
Function:		ReadLZWImage

Description:	This function decodes the lzw image and stores it in buffer.

Parameters:		buffer - pointer to the actual buffer
				gif_info - GIF info structure

Returns:		OK
				DECODE_ERROR
******************************************************************************/
static STATUS ReadLZWImage(ULONG *buffer, GIF_INFO *gif_info)
{
	FILE_EMULATOR *input_file;
	unsigned int width, height; 
	ULONG *bufptr = buffer;
	UBYTE buf[256];
	register int bits = 0;
	register unsigned int count, data = 0;
	register UBYTE *ch;
	register int code;
	UBYTE *color_map;

	input_file = &gif_info->file;
	width = gif_info->ani_gif_ptr->cur_image.width;
	height = gif_info->ani_gif_ptr->cur_image.height;

	/* check for which color_map to use */
	color_map = gif_info->gif_global_color_map;
	if (gif_info->local_colour_table)
	{
		color_map = gif_info->gif_local_color_map;
	}

	/* get LZW code size, i.e., bits per code */
	min_code_size = ExtractUByte(input_file);
	clr_code = 1 << min_code_size;
	end_of_image = clr_code + 1;
	codesize = min_code_size + 1;
	maskcode = (1 << codesize) - 1;

	/* initialize the GIF table */
	InitializeTable(clr_code);


	for (count = ExtractUByte(input_file); count > 0; count = ExtractUByte(input_file))
	{
		ExtractTable(input_file, buf, (USHORT)count);
		for (ch = buf; count-- > 0; ch++)
		{
			data += *ch << bits;
			bits += 8;
			while (bits >= codesize)
			{
				code = data & maskcode;
				data >>= codesize;
				bits -= codesize;
				if (code == end_of_image)	/* some GIF files aren't standard */
				{
					/* completed decoding */
					if (bufptr ==  buffer + width * height )
					{
#ifdef RENDER_STATIC_GIF_DIRECT_RENDER
					    row_no = 0; /* Next image should start from 1st row */
#endif
						/* Zero length sub block ending data, ignore the byte */
						ExtractUByte(input_file);
						return (OK);
					}
					else
					{
						return (DECODE_ERROR);
					}
				}
				/* insert into the codetable and output the decoded codes */
				if ( InsertCodeIntoTable(code, &bufptr, gif_info, color_map) != OK )
				{
					return (DECODE_ERROR);
				}
			}
		}
	}
	return (OK);
}



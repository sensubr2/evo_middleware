/* ***************************************************************************
*  Copyright (c) 2002  : NDS Ltd.
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        : Core 3.x
*  Task/Module Name    : GFX
*  File Name           : marquee.c
*  Author              : Steve Coul
*  Originated          : Steve Coul
*
*  Description         : Marquee API
*                      :
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.10  $$Author:   MOOREI  $$Date:   Oct 08 2003 11:14:12  $
*
******************************************************************************/ 

/************

  Notes:

  1)	This code scales input timer values (in Ms) to an internal form used
		by the core timers. (See the value below for the define MS_TO_TICK_RATIO).

		Eventually it is expected that the timer code will be changed to work
		in milliseconds rather than "ticks". At this point this code will need
		to be changed to remove the scaling.

  2)	OSDRow conflicts.

		This code uses HDIDrawOSDRow(). This is potentially unsafe as the OSD 
		buffers are protected within the GUI module rather than GFX. 

		It may become necessary at some future time to provide "better" access
		to the GUI module's protection of the OSD writes to stop multiple tasks
		accessing the OSD at the same time. (Potentially the M5 will have a problem)

  3)	Text Buffer

		Currently a pointer is passed to text on creation and this code allocates CMM
		storage for it. 

		Perhaps, the core architecture would be better served by passing the TAG from
		the application - and transferring ownership to core at that time.

  4)	Color Depth

		This code assumes 8 bit color depth for the OSD areas. Since it's only clients
		at this time are the HTML engine and JVM, this is okay. 

		If this code is to be called from an IPG, it may be necessary to implement other
		color depths.

************/

/* ANSI includes */
#include <string.h>

/* General includes */
#include "type.h"
#include "ucos.h"

/* HDI includes */
#include "hditype.h"
#include "hdiosd.h"

/* API includes */
#include "apitype.h"
#include "apigui.h"
#include "apigfx.h"
#include "api_cmm.h"
#include "apirtc.h"

/* Intermodule includes */
#include "coregui.h"		/* for text render */
#include "coretask.h"
#include "scrnman.h"
#include "rtc.h"
#include "guiheap.h"
#include "cmi_cmm.h"

/* Intramodule includes */
#include "gfxevent.h"


typedef struct tagTEXT_MARQUEE
{
	struct	tagTEXT_MARQUEE		*previous;					/* previous marquee */
	struct	tagTEXT_MARQUEE		*next;						/* next marquee */

	ULONG						unique_tag;					/* An ID unique to this marquee */
	ULONG						group_tag;					/* A group ID value */

	TAG							osd_render;					/* Which OSD area to draw on */
	BPP							bits_per_pixel;				/* BPP of OSD area */

	MEMORY_TAG					text_tag;					/* CMM TAG for text buffer */
	MEMORY_TAG					bitmap_tag;					/* CMM TAG of marquee memory */

	BOOLEAN						double_byte_characters;		/* Does the text string use double-byte characters? */

	USHORT						text_len;					/* Number of characters in marquee text */
	USHORT						max_char_width;				/* maximum pixel width of a marquee character */
	USHORT						pos_x;						/* Where to draw marquee */
	USHORT						pos_y;
	USHORT						width;
	USHORT						height;
	USHORT						border;						/* width of any border */
	USHORT						tick_delay;					/* Current ticks to next update */
	USHORT						tick_delay_reload;			/* Ticks between updates */
	USHORT						scroll_step;				/* How much do we scroll by */
	USHORT						text_offset;				/* Offset in characters to the next char in the text field for display */
	USHORT						scroll_offset;				/* How many pixels have we scrolled into the current character */
	USHORT						width_scrolling_char;		/* How wide is the current character */
	USHORT						bitmap_width;				/* width in pixels of bitmap memory */

	UBYTE						character_encoding;			/* Encoding type of text */
	UBYTE						marquee_mode;

	FONT_FORMAT					font_format;				/* Look and Feel of the marquee Text */
} TEXT_MARQUEE;

/* ------------------------------------------------------------------------ */

/* Conversion ratio between client Ms value, and our timer tick rate */
#define	MS_TO_TICK_RATIO	(40)		

/* Highest possible number for a timer delay. Dependant on size/type of f_marquee_timer_delay */
#define MAX_TIMER_DELAY		(0x07FFFFFFF)

/* ------------------------------------------------------------------------ */

void MarqueeTimer( void );

/* ------------------------------------------------------------------------ */

/* Semaphore for protection of marquee list */
static OS_EVENT                     *f_marquee_semaphore = NULL;

/* List of marquee objects */
static TEXT_MARQUEE					*f_marquee_list	=	NULL;

/* Tick time used for the last trigger of the MarqueeTimer() handler. */
static ULONG						f_marquee_timer_delay = 1;

/* Marquee Timer running flag */
static BOOLEAN                      f_marquee_timer_running = FALSE;

/* ------------------------------------------------------------------------ */

/*******************************************************************************
 *
 *  Function Name : MarqueeInitialiseSemaphore
 *  Description   : Initialises the marquee semaphore
 *  Parameters    : None
 *  Returns       : nothing
 *    
 ******************************************************************************/
static void	MarqueeInitialiseSemaphore( void )
{
	if ( f_marquee_semaphore == NULL )
	{
		f_marquee_semaphore = OSSemCreate(1);	
	}
}

/*******************************************************************************
 *
 *  Function Name : MarqueeStartListUpdate
 *  Description   : Acquires the marquee semaphore in preparation for updating
 *                  the list of marquee objects
 *  Parameters    : None
 *  Returns       : nothing
 *    
 ******************************************************************************/
static void	MarqueeStartListUpdate( void )
{
	UBYTE	err;
	MarqueeInitialiseSemaphore();
	OSSemPend( f_marquee_semaphore, 0, &err );	
}

/*******************************************************************************
 *
 *  Function Name : MarqueeEndListUpdate
 *  Description   : Releases the marquee semaphore.  This should be called
 *                  once updates are complete on the list of marquee objects.
 *  Parameters    : None
 *  Returns       : nothing
 *    
 ******************************************************************************/
static void	MarqueeEndListUpdate( void )
{
    OSSemPost( f_marquee_semaphore );	
}

/*******************************************************************************
 *
 *  Function Name : MarqueeSetText
 *  Description   : Setup the text descriptions for a marquee based on a given
 *				  : line of text. Detects double-byte-characters etc, stores
 *				  : character encoding field for later use. etc.
 *  Parameters    : t	-	Marquee structure pointer
 *				  : text	Text string to associate with marquee.
 *  Returns       : nothing
 *    
 ******************************************************************************/

static STATUS MarqueeSetText( TEXT_MARQUEE *t, UBYTE *text )
{
	STATUS rc = ERROR;
	int	copy_len = 0;
	int x,y;

	UBYTE	spaceBuffer[5];
	USHORT	spaceWidth;
	USHORT	numSpaces = 0;

	UBYTE	*bitmap_pointer		=	NULL;
	UBYTE	*text_data_pointer	=	NULL;

	if (t != NULL)
	{
		t->text_offset				=	0;
		t->scroll_offset			=	0;
		t->width_scrolling_char		=	0;
		t->text_len					=	0;

		/* Fill the bitmap with bg_colour and draw top and bottom borders */

		if (CMIMemoryLock(t->bitmap_tag, (void**)&bitmap_pointer ) == OK)
		{
			memset(bitmap_pointer, t->font_format.bg_colour, t->bitmap_width * t->height);
			for (y = 0; y < t->border; y ++)
			{
				for (x = 0; x < t->bitmap_width; x++)
				{
					bitmap_pointer[ ( y * t->bitmap_width ) + x ] = t->font_format.fg_colour;	
				}
			}

			for (y = t->height - t->border; y < t->height; y ++)
			{
				for (x = 0; x < t->bitmap_width; x++)
				{
					bitmap_pointer[ ( y * t->bitmap_width ) + x ] = t->font_format.fg_colour;	
				}
			}
			CMIMemoryUnlock(t->bitmap_tag);
		}

		/* Add text if requested */
		if (text!=NULL)
		{

			switch(text[0])
			{
			case DVB_UNICODE_PRE:
				t->character_encoding		=	text[0];
				t->double_byte_characters	=	TRUE;
				text++;
				break;
			case DVB_CYRILLIC_PRE:
			case DVB_ARABIC_PRE:      
			case DVB_GREEK_PRE:       
			case DVB_HEBREW_PRE:     
			case DVB_LATIN5_PRE:   
			case DVB_8859_EXT_PRE:
			case DVB_GB2312_PRE:
			case NDS_REVERSED_HEBREW:
				t->character_encoding		=	text[0];
				t->double_byte_characters	=	FALSE;
				text++;
				break;
			default:
				t->character_encoding		=	t->font_format.core_font->char_set;
				t->double_byte_characters	=	FALSE;
				break;
			}

			if (t->double_byte_characters == TRUE)
			{
				copy_len = 0;
				while ( ! ( ( text[copy_len] == '\0' ) && ( text[copy_len+1] == '\0' ) ) )
				{
					copy_len+=2;
				}
				t->text_len = (USHORT)(copy_len / 2);
			} else {
				copy_len = (int)strlen( (char*)text );
				t->text_len = (USHORT)copy_len;
			}

			if (t->character_encoding != CHARSET_ANSI)
			{
				spaceBuffer[0] = t->character_encoding;
				if ( t->double_byte_characters == TRUE )
				{
					spaceBuffer[1] = 0;
					spaceBuffer[2] = ' ';
					spaceBuffer[3] = '\0';
					spaceBuffer[4] = '\0';
				} else {
					spaceBuffer[1] = ' ';
					spaceBuffer[2] = '\0';
				}
			} else {
				spaceBuffer[0] = ' ';
				spaceBuffer[1] = '\0';
			}

			if (APIStringFontWidth(spaceBuffer, &(t->font_format), &spaceWidth) != OK)
			{
				/* ah well :-) */
				spaceWidth = t->max_char_width / 2;
			}
			if (spaceWidth > 0)
			{
				numSpaces = t->width / spaceWidth;
			} else {
				numSpaces = 1;	/* should be impossible, but I'm paranoid (SJC) */
			}

			t->text_len+=numSpaces;

			if (t->double_byte_characters)
			{
				rc = APIMemoryRequest(&(t->text_tag), NO_DISCARD, (size_t)(copy_len+(numSpaces*2)) );
			} else {
				rc = APIMemoryRequest(&(t->text_tag), NO_DISCARD, (size_t)(copy_len+numSpaces) );
			}

			if (rc == OK)
			{
				if(CMIMemoryLock(t->text_tag, (void**)&text_data_pointer) == OK)
				{
					if (t->marquee_mode & MARQUEE_MODE_RIGHT)
					{
						while (numSpaces > 0)
						{
							if (t->double_byte_characters) *text_data_pointer++ = 0;
							*text_data_pointer++ = ' ';
							numSpaces--;
						}
						memcpy(text_data_pointer, text, (unsigned int)copy_len);
					} 
					else 
					{
						memcpy(text_data_pointer, text, (unsigned int)copy_len);
						text_data_pointer += copy_len;
						while ( numSpaces > 0 )
						{
							if (t->double_byte_characters) *text_data_pointer++ = 0;
							*text_data_pointer++ = ' ';
							numSpaces--;
						}
					}
					
					CMIMemoryUnlock(t->text_tag);
				}								

				/* If scrolling towards the right, start text and *end* of string */
				if (t->marquee_mode & MARQUEE_MODE_RIGHT)
				{
					t->text_offset = t->text_len - 1;
				}


				rc = OK;
			} 

		} else {
			rc = OK;
		}
	}
	return rc;
}

/*******************************************************************************
 *
 *  Function Name : MarqueeDestroyObject
 *  Description   : Unlink a marquee object from the internal list and free 
 *				  : resources.
 *  Parameters    : m	-	Marquee structure pointer
 *  Returns       : nothing
 *    
 ******************************************************************************/

static void MarqueeDestroyObject( TEXT_MARQUEE *m )
{
	if (m != NULL)
	{
		if (m->previous != NULL) 
		{
			m->previous->next = m->next;
		}
		if (m->next != NULL)
		{
			m->next->previous = m->previous;
		}
		if (f_marquee_list == m)
		{
			f_marquee_list = m->next;
		}

		if (m->bitmap_tag != NULL)
		{
			APIMemoryRelease(&(m->bitmap_tag));
		}
		if (m->text_tag != NULL)
		{
			APIMemoryRelease(&(m->text_tag));
		}

		GUIFree(m);
	}
}

/*******************************************************************************
 *
 *  Function Name : MarqueeCreate
 *  Description   : Create a new marquee structure.
 *  Parameters    : text		text to associate with marquee.
 *				  : ff			Font format describing the "look" of the 
 *				  :				marquee text.
 *				  : scrollStep	Number of pixels the marquee will "move" by each
 *				  :				update.
 *				  : mode		Marquee display mode. Currently only supports
 *				  :				SCROLLING. 
 *				  : tickDelay	Time between marquee updates.
 *				  : border		Pixel width of border (0 is valid, disabled)
 *				  : osdRender	OSD Area to display the marquee on.
 *				  : x,y,w,h		Position and Size of marquee on screen.
 *				  : groupid		Group ID to associate with marquee.
 *				  :
 *  Returns       : Newly created and ready marquee structure, or NULL on error.
 *    
 ******************************************************************************/

static TEXT_MARQUEE *MarqueeCreate( UBYTE *text, FONT_FORMAT *ff, USHORT scroll_step, UBYTE mode, 
					 			    USHORT tick_delay, USHORT border, TAG osd_render, USHORT x, 
								    USHORT y, USHORT w, USHORT h, ULONG group_id )
{
	UBYTE temp;
	TEXT_MARQUEE *rc		=	GUIMalloc( sizeof(TEXT_MARQUEE) );
 
	if (rc != NULL)
	{
		memset(rc, 0, sizeof(TEXT_MARQUEE));		/* Zero all fields */

		GetAreaBitsPerPixel(osd_render, &(rc->bits_per_pixel));
        
		rc->unique_tag				=	(ULONG)rc;		/* As good a way as any for a unique id */
		rc->group_tag				=	group_id;
		rc->font_format				=	*ff;
		rc->osd_render				=	osd_render;

		rc->marquee_mode			=	mode;

		rc->tick_delay_reload		=	tick_delay;
		if (rc->tick_delay_reload == 0) 
		{
			rc->tick_delay_reload = 1;	/* Fastest possible, 1 tick */
		}
		rc->tick_delay				=	rc->tick_delay_reload;	/* init timer */

		rc->pos_x					=	x;
		rc->pos_y					=	y;
		rc->height					=	h;	

		rc->text_offset				=	0;
		rc->scroll_offset			=	0;
		rc->width_scrolling_char	=	0;


		if (rc->bits_per_pixel == BPP4)   /* 16 colour case*/
		{
			/* For simplicity and speed, several parameters need to correspond to
			   integral numbers of bytes and so are rounded up to next even number */
			rc->border = border;
			if (rc->border & 1)
			{
				rc->border++;
			}
			rc->width = w;
			if (rc->width & 1)
			{
				rc->width++;
			}
			rc->max_char_width = ( ff->point_size * 110 ) / 100;
			if (rc->max_char_width & 1)
			{
				rc->max_char_width++;
			}

			rc->bitmap_width = (rc->width + rc->max_char_width) >> 1;   /* Express in bytes */

			/* Convert from pixels to an integral number of bytes rounding up if reqd */
			rc->scroll_step = (scroll_step + 1) >> 1;
    
			/* Double up fg and bg colours so that 1 byte contains 2 pixels */
			rc->font_format.fg_colour &= 0x0f;
			temp = (rc->font_format.fg_colour << 4);
			rc->font_format.fg_colour += temp;

			rc->font_format.bg_colour &= 0x0f;
			temp = (rc->font_format.bg_colour << 4);
			rc->font_format.bg_colour += temp;
		}
		else   /* Assume BPP8 for now as this is the only other implementation */
		{
			rc->border          = border;
			rc->width           = w;
			rc->scroll_step     = scroll_step;
			rc->max_char_width  = ( ff->point_size * 110 ) / 100;
			rc->bitmap_width    = rc->width + rc->max_char_width;
		}
		    
        if (APIMemoryRequest(&(rc->bitmap_tag), NO_DISCARD, (size_t)(rc->bitmap_width*rc->height)) != OK)
		{
			MarqueeDestroyObject( rc );
			rc = NULL;
		} else {
			if (MarqueeSetText( rc, text ) != OK)
			{
				MarqueeDestroyObject( rc );
				rc = NULL;
			}
		}
	}

	return rc;
}

/*******************************************************************************
 *
 *  Function Name : MarqueeDisplay
 *  Description   : Render the marquee to selected screen.
 *  Parameters    : m			Marquee descriptor.
 *  Returns       : An API status code. 
 *    
 ******************************************************************************/

static STATUS MarqueeDisplay( TEXT_MARQUEE *m, USHORT pix_per_byte )
{
	UBYTE	*ptr			=	NULL;
	USHORT	loop			=	m->pos_y;
	USHORT	loop_end		=	m->pos_y + m->height;
	UBYTE	*bitmap_pointer	=	NULL;
	TAG		hw_area_tag;

	if (CMIMemoryLock(m->bitmap_tag, (void**)&bitmap_pointer ) == OK)
	{
		if (GetAreaHardwareTag( m->osd_render, &hw_area_tag) == OK)
		{
			if (m->marquee_mode & MARQUEE_MODE_RIGHT)
			{ 
				ptr = &(bitmap_pointer[ m->max_char_width /pix_per_byte]);
			} else {
				ptr = &(bitmap_pointer[ 0 ]);
			} 

			AccessLineBuf();

			for (loop = loop; loop < loop_end; loop ++)
			{
				HDIDrawOSDRow(hw_area_tag, (USHORT)m->pos_x, loop, ptr, (USHORT)m->width);
				HDIDrawOSDRow(hw_area_tag, (USHORT)m->pos_x, loop, bitmap_pointer, (USHORT)m->border );	
				HDIDrawOSDRow(hw_area_tag, (USHORT)(m->pos_x + m->width - m->border), loop, bitmap_pointer, (USHORT)m->border );	
				ptr += m->bitmap_width;
			}

			ReleaseLineBuf();
		}
		CMIMemoryUnlock(m->bitmap_tag);
	}
	return OK;
}

/*******************************************************************************
 *
 *  Function Name : MarqueeUpdate
 *  Description   : Update the marquee. Scroll as required, appending characters
 *				  : as required. Any visible changes are rendered.
 *  Parameters    : m			Marquee descriptor.
 *  Returns       : An API status code. 
 *    
 ******************************************************************************/

static STATUS MarqueeUpdate( TEXT_MARQUEE *m )
{
	STATUS	rc	=	ERROR;
	USHORT	loop = 0;
	USHORT	iloop = 0;
	USHORT	loop2 = 0;
	UBYTE	*sptr = NULL;
	UBYTE	temp_string[5];
	USHORT	to_scroll;
	USHORT  pix_per_byte;
	BITMAP	text_bitmap;
	UBYTE	*bitmap_pointer		=	NULL;
	UBYTE	*ptr = NULL;
	UBYTE	*text_data_pointer	=	NULL;
	
	if (m != NULL)
	{
		if (m->text_len > 0)
		{
			if (m->tick_delay > f_marquee_timer_delay)
			{
				m->tick_delay-=(USHORT)f_marquee_timer_delay;
				return OK;
			}

			m->tick_delay = m->tick_delay_reload;

			/* Distinguish between 16 and 256 colour */
			text_bitmap.bits_per_pixel = m->bits_per_pixel;
			if (m->bits_per_pixel == BPP4)
			{
				pix_per_byte = 2;
			}
			else
			{
				pix_per_byte = 1;
			}

			if (CMIMemoryLock(m->bitmap_tag, (void**)&bitmap_pointer ) == OK)
			{

				iloop = m->scroll_step;   /* scroll_step is in bytes */
				while ( iloop > 0 )
				{
					if (m->scroll_offset == m->width_scrolling_char)
					{
						/* Need the next character dude */

						m->scroll_offset = 0;		/* reset scroll offset */

						/* Get the next character */

						if (CMIMemoryLock(m->text_tag, (void**)&text_data_pointer ) == OK)
						{
							if (m->character_encoding == CHARSET_ANSI)
							{
								temp_string[0] = text_data_pointer[ (m->text_offset * 1)+0 ];
	 							temp_string[1] = 0;
							} else {
								temp_string[0] = m->character_encoding;
								if (m->double_byte_characters)
								{
									temp_string[1] = text_data_pointer[ (m->text_offset * 2)+0 ];
									temp_string[2] = text_data_pointer[ (m->text_offset * 2)+1 ];
									temp_string[3] = '\0';
									temp_string[4] = '\0';
								} else {
									temp_string[1] = text_data_pointer[ (m->text_offset * 1)+0 ];
		 							temp_string[2] = 0;
								}
							}
							CMIMemoryUnlock(m->text_tag);
						} else {
							/* If failed to lock memory for character, use NULL string */
							temp_string[0] = m->character_encoding;
							temp_string[1] = '\0';
							temp_string[2] = '\0';
						}

						if (m->marquee_mode & MARQUEE_MODE_RIGHT)
						{
							if (m->text_offset == 0)
							{
								m->text_offset = m->text_len - 1;
							} else {
								m->text_offset--;
							}
						} else {
							m->text_offset++;
							if (m->text_offset == m->text_len)
							{
								m->text_offset = 0;
							}
						}

						/* If we have unicode text, but our font isn't unicode, we'll try
						   collapsing the character to ANSI. This gives us some output
						   for english in Java (with some luck). */
						if ((m->font_format.core_font->char_set != CHARSET_UNICODE) && (m->character_encoding == DVB_UNICODE_PRE))
						{
							temp_string[0] = temp_string[2];
							temp_string[1] = 0;
						}

						/* Render next character to a memory buffer and copy to the correct end
						   of the marquee area */
						text_bitmap.data = NULL;
						TextRender((UBYTE*)temp_string, &(m->font_format), (USHORT)(m->max_char_width), &text_bitmap);
						if (text_bitmap.data == NULL)
						{
							break; /* Avoid endless loop */
						}
						else
						{
					    	m->width_scrolling_char = text_bitmap.width / pix_per_byte;  /* text_bitmap.width is in pixels */
						    /* get offset to character to be added */
						    if (m->marquee_mode & MARQUEE_MODE_RIGHT)
							{
								ptr = &(bitmap_pointer[ ((m->max_char_width / pix_per_byte) - m->width_scrolling_char) ] );	
							} else {
								ptr = &(bitmap_pointer[ m->width / pix_per_byte ] );
							}
							/* then add offset to account for top border. Note - bitmap_width already in bytes */
							ptr = &(ptr[ m->border * m->bitmap_width ]);
							sptr = (UBYTE *)text_bitmap.data;

							/* get height to copy (most possible of what's in the bitmap */
							loop = (USHORT)(m->height - ( 2 * m->border ));
							loop2 = 0;
							if (text_bitmap.height < loop)       /* text_bitmap.height is the height of the font in pixels */
							{
								loop2 = loop - text_bitmap.height; /* the number of free lines in the marquee area */
								loop = text_bitmap.height;         /* the number of font lines */
							}

							/* char is written first - hence, font is top justified */
							while(loop != 0)
							{
								memcpy( ptr, sptr, m->width_scrolling_char ); /* m->width_scrolling_char now in bytes */
								sptr+=m->width_scrolling_char;
								ptr+=m->bitmap_width;                         /* m->bitmap_width already in bytes */
								loop--;
							}

							/* remaining lines filled with bg_colour */
							while(loop2 != 0)
							{
								memset( ptr, m->font_format.bg_colour , m->width_scrolling_char );
								ptr+=m->bitmap_width;
								loop2--;
							}

							GUIFree((void*)text_bitmap.data);
						}
						/* Done update */
					} 
					/* Find how much I can safely scroll by */

					to_scroll = m->width_scrolling_char - m->scroll_offset; 
					if (iloop < to_scroll) to_scroll = iloop; 


					/* Scroll Buffer by 'loop' */
					ptr = &(bitmap_pointer[ m->bitmap_width * m->border ]);	 /* Offset to start of non-border region */
					loop = (USHORT)(( m->height - ( m->border * 2 ) ) * m->bitmap_width); /* Num of bytes in the banner */

					if (m->marquee_mode & MARQUEE_MODE_RIGHT)
					{
						memmove( &(ptr[to_scroll]), &(ptr[0]), loop - to_scroll );
					} else {
						memcpy( &(ptr[0]), &(ptr[to_scroll]), loop - to_scroll );
					}
					m->scroll_offset+=to_scroll;
					iloop-=to_scroll;
				}
				CMIMemoryUnlock(m->bitmap_tag);
			}
			rc = MarqueeDisplay(m, pix_per_byte);
		}
		else /*text length is < 0 so nothing to do*/
		{
			return OK;
		}
	}
	return rc;
}

/* ------------------------------------------------------------------------ */

/*******************************************************************************
 *
 *  Function Name : APIMarqueeCreate
 *  Description   : Attempt to construct a marquee with the given parameters, and
 *				  : if successful add to the internal list ready for updates.
 *  Parameters    : osdRender		Area TAG for screen display
 *				  : x,y,w,h			Position and size of marquee on screen.
 *				  : text			Text to scroll.
 *				  : ff				Fontformat describing marquee text.
 *				  : scrollStep		Number of pixels to "update" by.
 *				  :	mode			Marquee display mode bitmask.
 *				  : tickDelay		Ms between updates.
 *				  : border			Pixel width of any border to apply.
 *				  : groupId			Id to associate for group deletion.
 *				  : id				Pointer to return result, giving unique id for
 *				  :					this marquee if successfully created.
 *  Returns       : An API status code. 
 *    
 ******************************************************************************/

STATUS APIMarqueeCreate( TAG osd_render, USHORT x, USHORT y, USHORT w, USHORT h,
						 UBYTE *text, FONT_FORMAT *ff, 
						 USHORT scroll_step, UBYTE mode, USHORT tick_delay,
						 USHORT border, 
						 ULONG group_id, ULONG *id )
{
	STATUS rc = ERROR;
	TEXT_MARQUEE *t = MarqueeCreate( text, ff, scroll_step, mode, (USHORT)(tick_delay/MS_TO_TICK_RATIO), border, osd_render, x, y, w, h, group_id );

	if ( t!= NULL )
	{
		*id = (ULONG)t;

		MarqueeStartListUpdate();

		t->next = f_marquee_list;
		if ( t->next != NULL )
		{
			t->next->previous = t;
		}
		f_marquee_list = t;

		MarqueeEndListUpdate();

		rc = OK;

		if (f_marquee_timer_running == FALSE)
		{
			MarqueeTimer();
		}

	} else {
		rc = ERROR;
	}

	return rc;
}

/*******************************************************************************
 *
 *  Function Name : APIMarqueeDestroy
 *  Description   : Search the active list for a marquee with the given unique
 *				  : ID and delete it.
 *  Parameters    : id				Unique ID of the marquee to remove.
 *  Returns       : OK, or ERROR if the ID was not recognized.
 *    
 ******************************************************************************/

STATUS APIMarqueeDestroy( ULONG id )
{
	STATUS rc = ERROR;
	TEXT_MARQUEE *t = f_marquee_list;

    MarqueeStartListUpdate();

	while ( t != NULL )
	{
		if ( t->unique_tag == id ) 
		{
			MarqueeDestroyObject( t );
			rc = OK;
			break;
		}
		t = t->next;
	}

    MarqueeEndListUpdate();

    return rc;
}
 
/*******************************************************************************
 *
 *  Function Name : APIMarqueeDestroyGroup
 *  Description   : Walk the active list and delete any marquee which
 *				  : has the given group ID.
 *  Parameters    : group_id			Group ID of the marquee(s) to remove.
 *  Returns       : OK
 *    
 ******************************************************************************/

STATUS APIMarqueeDestroyGroup( ULONG group_id )
{
	TEXT_MARQUEE *t = f_marquee_list;
	TEXT_MARQUEE *n = NULL;

    MarqueeStartListUpdate();

	while ( t!= NULL )
	{
		n = t->next;
		if ( t->group_tag == group_id )
		{
			MarqueeDestroyObject( t );
		}
		t = n;
	}

    MarqueeEndListUpdate();

	return OK;
}

/* ------------------------------------------------------------------------ */

/*******************************************************************************
 *
 *  Function Name : MarqueeTimer
 *  Description   : Event handler for the marquee tick event. Walks the list of
 *				  : active marquee's. Update any which are still "alive".
 *				  : At the end of the walk,
 *				  : if there are still any active marquee's, run a timer to come
 *				  : back here again for the next update.
 *  Parameters    : None.
 *  Returns       : Nothing.
 *    
 ******************************************************************************/

void MarqueeTimer( void )
{
	static ULONG marquee_timer_id;

	TEXT_MARQUEE *t = NULL;

    MarqueeStartListUpdate();

	t = f_marquee_list;

	/* Update marquees. */
	while ( t!= NULL )
	{
		MarqueeUpdate( t );
		t = t->next;
	}

	/* If we still have active marquee's, we need to retrigger the timer */

	if ( f_marquee_list == NULL )
	{
        f_marquee_timer_running = FALSE;
	}
	else
	{
		/* Walk list of marquee's looking for the shortest delay for a scroll */

		f_marquee_timer_delay = MAX_TIMER_DELAY;
		t = f_marquee_list;
		while ( t!=NULL )
		{
			if ( t->tick_delay < f_marquee_timer_delay )
			{
				f_marquee_timer_delay = t->tick_delay;
			}
			t = t->next;
		}

		/* Set timer for longest delay possible to trigger first active marquee */

        f_marquee_timer_running = TRUE;
		(void)TimerSetTimerEx(	&marquee_timer_id,
						f_marquee_timer_delay, 
						GFX_EV_QUEUE, GFX_TASK, GFX_TASK,
						GFX_EV_MARQUEE_TIMER );
	} 

    MarqueeEndListUpdate();
}

/* ------------------------------------------------------------------------ */


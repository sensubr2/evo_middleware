/*****************************************************************************
*  Copyright (c) 1995-1999  : NDS Ltd.
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :    Core 2.5
*  Task/Module Name    :    GUI
*  File Name           :
*  Author              :    Peter Rogers
*  Originated          :
*
*  Description         :
*                      :
*
******************************************************************************
*
*  Modification History
*  --------------------
*  Issue    Author   Date     Time     Comment
*
*  $Revision:   1.22  $$Author:   EDWARDSL  $$Date:   Oct 14 2003 17:35:18  $
*
******************************************************************************/

#include <string.h> 

#include "type.h" 
#include "apitype.h"
#include "apigui.h"
#include "api_cmm.h"

#include "guicfg.h"
#include "osdobj.h"
#include "guipool.h"
#include "gui.h"
#include "guiheap.h"

#include "scrnman.h"

#include "hditype.h"
#include "hdiosd.h"

#define MAX_STRING 200 /* Increased from 80 to 200 to support more characters, 
                        * taking into account the maximum number of characters 
                        * of minimal width that could be displayed in a single line */

#ifdef DOUBLEBYTE_CHARSET_USED
#define QUESTION_MARK   (0x7f) /* For displaying un-supported Unicode characters */
#endif

static const USHORT expand_lut[256] = {
    0x0000, 0x0003, 0x000C, 0x000F, 0x0030, 0x0033, 0x003C, 0x003F,
    0x00C0, 0x00C3, 0x00CC, 0x00CF, 0x00F0, 0x00F3, 0x00FC, 0x00FF,
    0x0300, 0x0303, 0x030C, 0x030F, 0x0330, 0x0333, 0x033C, 0x033F,
    0x03C0, 0x03C3, 0x03CC, 0x03CF, 0x03F0, 0x03F3, 0x03FC, 0x03FF,
    0x0C00, 0x0C03, 0x0C0C, 0x0C0F, 0x0C30, 0x0C33, 0x0C3C, 0x0C3F,
    0x0CC0, 0x0CC3, 0x0CCC, 0x0CCF, 0x0CF0, 0x0CF3, 0x0CFC, 0x0CFF,
    0x0F00, 0x0F03, 0x0F0C, 0x0F0F, 0x0F30, 0x0F33, 0x0F3C, 0x0F3F,
    0x0FC0, 0x0FC3, 0x0FCC, 0x0FCF, 0x0FF0, 0x0FF3, 0x0FFC, 0x0FFF,
    0x3000, 0x3003, 0x300C, 0x300F, 0x3030, 0x3033, 0x303C, 0x303F,
    0x30C0, 0x30C3, 0x30CC, 0x30CF, 0x30F0, 0x30F3, 0x30FC, 0x30FF,
    0x3300, 0x3303, 0x330C, 0x330F, 0x3330, 0x3333, 0x333C, 0x333F,
    0x33C0, 0x33C3, 0x33CC, 0x33CF, 0x33F0, 0x33F3, 0x33FC, 0x33FF,
    0x3C00, 0x3C03, 0x3C0C, 0x3C0F, 0x3C30, 0x3C33, 0x3C3C, 0x3C3F,
    0x3CC0, 0x3CC3, 0x3CCC, 0x3CCF, 0x3CF0, 0x3CF3, 0x3CFC, 0x3CFF,
    0x3F00, 0x3F03, 0x3F0C, 0x3F0F, 0x3F30, 0x3F33, 0x3F3C, 0x3F3F,
    0x3FC0, 0x3FC3, 0x3FCC, 0x3FCF, 0x3FF0, 0x3FF3, 0x3FFC, 0x3FFF,
    0xC000, 0xC003, 0xC00C, 0xC00F, 0xC030, 0xC033, 0xC03C, 0xC03F,
    0xC0C0, 0xC0C3, 0xC0CC, 0xC0CF, 0xC0F0, 0xC0F3, 0xC0FC, 0xC0FF,
    0xC300, 0xC303, 0xC30C, 0xC30F, 0xC330, 0xC333, 0xC33C, 0xC33F,
    0xC3C0, 0xC3C3, 0xC3CC, 0xC3CF, 0xC3F0, 0xC3F3, 0xC3FC, 0xC3FF,
    0xCC00, 0xCC03, 0xCC0C, 0xCC0F, 0xCC30, 0xCC33, 0xCC3C, 0xCC3F,
    0xCCC0, 0xCCC3, 0xCCCC, 0xCCCF, 0xCCF0, 0xCCF3, 0xCCFC, 0xCCFF,
    0xCF00, 0xCF03, 0xCF0C, 0xCF0F, 0xCF30, 0xCF33, 0xCF3C, 0xCF3F,
    0xCFC0, 0xCFC3, 0xCFCC, 0xCFCF, 0xCFF0, 0xCFF3, 0xCFFC, 0xCFFF,
    0xF000, 0xF003, 0xF00C, 0xF00F, 0xF030, 0xF033, 0xF03C, 0xF03F,
    0xF0C0, 0xF0C3, 0xF0CC, 0xF0CF, 0xF0F0, 0xF0F3, 0xF0FC, 0xF0FF,
    0xF300, 0xF303, 0xF30C, 0xF30F, 0xF330, 0xF333, 0xF33C, 0xF33F,
    0xF3C0, 0xF3C3, 0xF3CC, 0xF3CF, 0xF3F0, 0xF3F3, 0xF3FC, 0xF3FF,
    0xFC00, 0xFC03, 0xFC0C, 0xFC0F, 0xFC30, 0xFC33, 0xFC3C, 0xFC3F,
    0xFCC0, 0xFCC3, 0xFCCC, 0xFCCF, 0xFCF0, 0xFCF3, 0xFCFC, 0xFCFF,
    0xFF00, 0xFF03, 0xFF0C, 0xFF0F, 0xFF30, 0xFF33, 0xFF3C, 0xFF3F,
    0xFFC0, 0xFFC3, 0xFFCC, 0xFFCF, 0xFFF0, 0xFFF3, 0xFFFC, 0xFFFF };

static BYTE w_arr[MAX_STRING+1];
static const UBYTE *f_arr[MAX_STRING+1];
static UBYTE sl_arr[MAX_STRING+1];  /* the start line of supplied data */
static UBYTE cl_arr[MAX_STRING+1];  /* the number of actual lines supplied */
static UBYTE ch_arr[MAX_STRING+2];  /* the character supplied */
#ifdef DOUBLEBYTE_CHARSET_USED
static UBYTE emphasis_arr[MAX_STRING+1];
#endif

/* used by several low level drawing functions and need semaphore protection */

UBYTE line_buf[SCREEN_WIDTH];  /* enough for a whole line of pixels in 256 colour mode */

static const USHORT gui_bit_masks[4]={0x0000,0x5555,0xAAAA,0xFFFF};

static const UBYTE maska[8] ={0x01,0x02,0x04,0x08,0x10,0x20,0x40,0x80};
static const UBYTE maskda[4] ={0x03,0x0C,0x30,0xC0};
static const UBYTE maskdb[4] ={0x02,0x08,0x20,0x80};
static const UBYTE maskdc[4] ={0x01,0x04,0x10,0x40};


static STATUS RenderTextLine4ColourBm(const UBYTE string[], USHORT fontlines, int total_width,
                               const FONT_FORMAT *font_format, BOOLEAN *emphasis_on, UBYTE numchars, BITMAP *text_bitmap);
static STATUS RenderTextLine16ColourBm(const UBYTE string[], USHORT fontlines, int total_width,
                               const FONT_FORMAT *font_format, BOOLEAN *emphasis_on, UBYTE numchars, BITMAP *text_bitmap);
static STATUS RenderTextLine256ColourBm(const UBYTE string[], USHORT fontlines, int total_width,
                               const FONT_FORMAT *font_format, BOOLEAN *emphasis_on, UBYTE numchars, BITMAP *text_bitmap);



/* Functions used to actutually render the font */

/* Single byte text only - double byte uses RenderTextLine4ColourDBBm */
/* ST - do we really need to still support 2 bit text anyway? */
static STATUS RenderTextLine4ColourBm(const UBYTE string[], USHORT fontlines, int total_width,
                               const FONT_FORMAT *font_format, BOOLEAN *emphasis_on, UBYTE numchars, BITMAP *text_bitmap)
{
    BYTE w;             /* width of the char. in pixels -ve value are used */
    UBYTE *lb;          /* the data output array (line buffer) for HDI call */
    BYTE *pw;
    UBYTE *psl;
    UBYTE *pcl;
    UBYTE **pf;
    USHORT line;         /* count of lines to be output */
    USHORT frcolor, bkcolor; /* dynamically chaged between normal and highlight colours */
    SHORT pixels_free;   /* can go negative */
    ULONG ip, op;        /* pixels read from font and ready to write out */
    const UBYTE *pch;          /* characters to be output */
    USHORT fg;
    USHORT bg;
    USHORT fg_h;
    USHORT bg_h;
	BOOLEAN emphasis=*emphasis_on;

	STATUS status = OK;
	USHORT bitmap_size;

	/* round the bitmap size up to the nearest byte */
    text_bitmap->width = (USHORT)((total_width % 4) ? 
							(total_width + (4 - (total_width % 4))) : total_width);
    text_bitmap->height = fontlines;
    text_bitmap->compression = BMP_CMPR_NONE;
    text_bitmap->bits_per_pixel = BPP2;
	bitmap_size = (USHORT)(text_bitmap->height * (text_bitmap->width / 4));
	if(bitmap_size > 0)
	{
    	text_bitmap->data = GUIMalloc((size_t)bitmap_size);
        if (text_bitmap->data != NULL)
        {
            memset((void *)text_bitmap->data, (int)font_format->bg_colour, (size_t)bitmap_size);
    	}
    	else
    	{
    		return ERROR; /* ST -  I can't be bothered to indent all the code below for now... */
    	}

    	fg = font_format->fg_colour;
    	bg = font_format->bg_colour;
    	fg_h = font_format->emphasis_fg;
    	bg_h = font_format->emphasis_bg;


        /* modify index to bitmask */
        fg   = gui_bit_masks[(fg   & 0x03)];
        fg_h = gui_bit_masks[(fg_h & 0x03)];
        bg   = gui_bit_masks[(bg   & 0x03)];
        bg_h = gui_bit_masks[(bg_h & 0x03)];

        for(line = 0; line < fontlines; line++)
        {
    		emphasis = *emphasis_on;
    		if(emphasis != 0)
    		{
    			frcolor = fg_h;
    			bkcolor = bg_h;
    		}
    		else
    		{
    			frcolor = fg;
    			bkcolor = bg;
    		}

            pch = string;
            pw = w_arr;
            pf = (UBYTE **) f_arr;
            pcl = cl_arr;
            psl = sl_arr;
    		/* ST - I have not been able to test this... !! */
    		lb = (UBYTE *)(text_bitmap->data + (line * ((total_width / 4) + ((total_width % 4) ? 1 : 0))));
            *lb = 0;  /* always ensure this first byte is clear to allow driver to OR-in the read pixels */

            w = w_arr[0];
            pixels_free = 8;	/* Beginning byte. ALl bits are free - starting at 0,0 */
            op = 0;
            for(;;) /* will loop across 1 scan line */
            {
                while(w<=0) /* end of character width, load new char. */
                {
                    ++pch;
                    if(!*pch)
                    {
                        break;         /* break from inner while loop */
                    }
                    pf++;
                    psl++;
                    pcl++;
                    
                    w = *(++pw);              /* get its width */
                }

                if(!*pch) break; /* break from line scan while loop */
                
                if((line<(USHORT)*psl) || (line>=(USHORT)(*psl+*pcl))) /* background only */
                {
                    ip = bkcolor;
                }
                else /* extract pixels from font */
                {            
                    ip = expand_lut[*((*pf)++)];  /* read a byte which is 8 pixels and convert to 16 bits */
                    ip = (ip&frcolor)|((~ip)&bkcolor); /* setup fore and back colors */
                }    
                
                if(w < 8)   /* remaining width in pixels */
                {
                    ip = (ip & (0xFFFFFFFF<<(16-(2*w)))) << (2*pixels_free);
                    pixels_free -= w;
                }
                else
                {
                    ip = ip << (2*pixels_free);
                    pixels_free -= 8;
                }
                op |= ip;
        
                w -= 8;
                if(pixels_free <= 0)
                {
                    *(lb++) = (UBYTE) (op >> 24); /* write 4 pixels */
                    *(lb++) = (UBYTE) (op >> 16); /* write 4 pixels */
                    pixels_free += 8;
                    op = op << 16;                
                }
            }  /* finished scan of 1 line */

            if(pixels_free < 8)  /* if any remaining pixels in temp buffer */
            {
                *(lb++) = (UBYTE) (op >> 24); /* write last pixels */
                *(lb++) = (UBYTE) (op >> 16); /* write last pixels */
            }
        }  /* for each line of the character */
    	*emphasis_on = emphasis;
	}
	else
	{
	    text_bitmap->data = NULL;
	    status = OK;
	}

	return(status); 
}




static STATUS RenderTextLine16ColourBm(const UBYTE string[], USHORT fontlines, int total_width,
                               const FONT_FORMAT *font_format, BOOLEAN *emphasis_on, UBYTE numchars, BITMAP *text_bitmap)
{
    int w;					/* width of the char. in pixels -ve value are used */
	int n;					/* loop for number of characetrs */
	int xpos;
	int ow;
	int i;
    unsigned int line;		/* count of lines to be output */
    UBYTE *lb;				/* the data output array (line buffer) for HDI call */
    BYTE *pw;				/* pointer into width array */
    UBYTE *psl;
    UBYTE *pcl;
    UBYTE **pf;				/* pointer to font data pointer array */
	UBYTE* olb;
	UBYTE* pem;
#ifdef DOUBLEBYTE_CHARSET_USED
    UBYTE *pemph;
#endif
    BOOLEAN odd_pixel; 
	BOOLEAN emphasis=*emphasis_on;
	UBYTE byte;		/* read byte from bitmap font */
    UBYTE frcolor, bkcolor; /* dynamically chaged between normal and highlight colours */
	STATUS status =OK;
	USHORT bitmap_size;

	/* round the bitmap size up to the nearest byte */
    text_bitmap->width = (USHORT)((total_width % 2) ? (total_width + 1) : total_width);
    text_bitmap->height = fontlines;
    text_bitmap->compression = BMP_CMPR_NONE;
    text_bitmap->bits_per_pixel = BPP4;
	bitmap_size = (USHORT)(text_bitmap->height * (text_bitmap->width / 2));
    if(bitmap_size > 0)
    {
    	text_bitmap->data = GUIMalloc((size_t)bitmap_size);
        if (text_bitmap->data != NULL)
        {
            memset((void *)text_bitmap->data, (int)((font_format->bg_colour<<4) | font_format->bg_colour), 
    				(size_t)(bitmap_size));
    	}
    	else
    	{
    		return ERROR; /* ST -  I can't be bothered to indent all the code below for now... */
    	}

        for(line = 0; line < fontlines; line++)
        {
    		emphasis = *emphasis_on;
    		if(emphasis != 0)
    		{
    			frcolor = font_format->emphasis_fg;
    			bkcolor = font_format->emphasis_bg;
    		}
    		else
    		{
    			frcolor = font_format->fg_colour;
    			bkcolor = font_format->bg_colour;
    		}

            pw = w_arr;
            pf = (UBYTE **) f_arr;
            psl = sl_arr;
            pcl = cl_arr;
    		pem = ch_arr;
    		lb = (UBYTE *)(text_bitmap->data + (line * ((total_width / 2) + (total_width % 2))));
            *lb = 0;
    		xpos = 0;
    		n = numchars;
#ifdef DOUBLEBYTE_CHARSET_USED
            pemph = emphasis_arr;
#endif
    		while(n--) 
            {
    			odd_pixel = (xpos & 1);
                w = *(pw++);              /* get its width */
    			xpos += w;
#ifdef DOUBLEBYTE_CHARSET_USED
                if (*(pemph++) == 1)
#endif /* DOUBLEBYTE_CHARSET_USED */
                {
    			    if(*pem == DVB_EMPHASIS_ON_SB)  /* these have width of zero */
    			    {
    				    frcolor = font_format->emphasis_fg;
    				    bkcolor = font_format->emphasis_bg;
    				    emphasis = 1;
    			    }
    			    else if(*pem == DVB_EMPHASIS_OFF_SB)
    			    {
    				    frcolor = font_format->fg_colour;
    				    bkcolor = font_format->bg_colour;
    				    emphasis = 0;
    			    }
                }

    			if (w != 0)
                {
    				ow = w;
    				olb =lb;
    				switch(font_format->scaling_factor)
    				{
    					case SCALE_1_1:
    					case SCALE_1_2:
    						if(odd_pixel)
    						{
    							*lb++ |= bkcolor;
    							w--;
    						}
    						while(w > 1)
    						{
    							*lb++ = (UBYTE)((bkcolor<<4) | bkcolor);
    							w -= 2;
    						}
    						if(w)
    						{
    							*lb = (UBYTE)(bkcolor<<4);
    							w--;
    						}

    						break;
    					case SCALE_2_2:
    					case SCALE_2_1:
    						if(odd_pixel)
    						{
    							*lb++ |= bkcolor;
    							w--;
    						}
    						while (w-- != 0)
    						{
    							*lb++ = (UBYTE)((bkcolor<<4) | bkcolor);
    						}
    						if(odd_pixel)
    						{
    							*lb = (UBYTE)(bkcolor<<4);
    						}
    						break;
    					default:
    						break;
    				}
    				if((line < (USHORT)*psl) || (line >= (USHORT)(*psl + *pcl))) /* output full line of background */
    				{
    					w=0;
    				}
    				else /* extract pixels from font */
    				{   
    					w = ow;
    					lb = olb;
    					while(w)  
    					{
    						byte = **pf;
    						switch(font_format->scaling_factor)
    						{
    							case SCALE_1_1:
    							case SCALE_1_2:
    								if(odd_pixel)	/* non byte align */
    								{
    									i = 8;
    									while ((w >= 2) && (i))
    									{
    										if((byte & maska[--i]) != 0)
    										{
    											*lb = (UBYTE)((*lb & 0xf0) | frcolor);
    										}
    										lb++;
    										if((byte & maska[--i]) != 0)
    										{
    											*lb = (UBYTE)((*lb & 0x0f) | (frcolor<<4));
    										}
    										w -=2;
    									}
    									if( i != 0)
    									{
    										if(w) 
    										{
    											if((byte & maska[--i]) != 0)
    											{
    											*lb = (UBYTE)((*lb & 0xf0) | frcolor);
    											}
    											lb++;
    											w = 0;
    										}
    									}
    								}
    								else	/* byte aligned */
    								{
    									i = 4;
    									while ((w >= 2) && (i))
    									{
    										if((byte & maskda[--i]) == maskda[i])
    										{
    											*lb = (UBYTE)((frcolor<<4) | frcolor);
    										}
    										else if((byte & maskdb[i]) != 0)
    										{
    											*lb = (UBYTE)((frcolor<<4) | bkcolor);
    										}
    										else if((byte & maskdc[i]) != 0)
    										{
    											*lb = (UBYTE)((bkcolor<<4) | frcolor);

    										}
    										lb++;
    										w -=2;
    									}
    									if( i != 0)
    									{
    										if(w) 
    										{
    											if((byte & maska[((--i * 2) + 1)]) != 0)
    											{
    												*lb = (UBYTE)((*lb & 0x0f) | (frcolor<<4));
    											}
    											w = 0;
    										}
    									}
    								}
    								break;
    							case SCALE_2_2:
    							case SCALE_2_1:
    								{
    									i = 8; 
    									if(odd_pixel)  /* not byte aligned */
    									{
    										while ((w) && (i))
    										{
    											if((byte & maska[--i]) != 0)
    											{
    												*(lb++) = (UBYTE)((*lb & 0xf0) | frcolor);
    												*lb = (UBYTE)((*lb & 0x0f) | (frcolor<<4));
    											}
    											else
    											{
    												lb++;
    											}
    											w--;
    										}
    									}
    									else
    									{
    										while ((w) && (i))
    										{
    											if((byte & maska[--i]) != 0)
    											{
    												*lb = (UBYTE) ((frcolor<<4) | frcolor);
    											}
    											lb++;
    											w--;
    										}
    									}
    								}
    								break;

    							default:/* if not 1 or 2 x forget it - for now*/
    								w = 0;
    								break;

    						} /* switch font format */
    						(*pf)++; /* move on */                
    					}            
    				}
    			} 
                pf++;
                psl++;
                pcl++;
    			pem++;
            }	
    		if (total_width % 2)
    		{
    			*lb |= bkcolor;
    		}
            /* finished scan of 1 line */
        }  /* for each line of the character */

    	*emphasis_on = emphasis;
    }
    else
    {
        text_bitmap->data = NULL;          
        status = OK;
    }

    return(status);
}


static STATUS RenderTextLine256ColourBm(const UBYTE string[], USHORT fontlines, int total_width,
                               const FONT_FORMAT *font_format, BOOLEAN *emphasis_on, UBYTE numchars, BITMAP *text_bitmap)
{
    int w;					/* width of the char. in pixels -ve value are used */
	int n;					/* loop for number of characetrs */
	int ow;
	int i;
    unsigned int line;		/* count of lines to be output */
    UBYTE *lb;				/* the data output array (line buffer) for HDI call */
    BYTE *pw;				/* pointer into width array */
    UBYTE *psl;
    UBYTE *pcl;
    UBYTE **pf;				/* pointer to font data pointer array */
	UBYTE* olb;
	UBYTE* pem;
#ifdef DOUBLEBYTE_CHARSET_USED
    UBYTE *pemph;
#endif
	BOOLEAN emphasis=*emphasis_on;
	UBYTE byte;		/* read byte from bitmap font */
    UBYTE frcolor, bkcolor; /* dynamically chaged between normal and highlight colours */
	STATUS status = OK;
	USHORT bitmap_size;

    /*
     * CQ13933: The cause of this fault was pinpointed to an assignment to
     * *lb (highlighted below) after an GUIMalloc request for zero bytes.
     * i.e. writing into a zero length buffer causes corruption of
     * neighbouring data. To avoid any attempt
     * to allocate a zero length buffer the body of this function is not
     * entered if either the total_width or fontlines are zero, i.e. the product
     * of these two arguments equates to zero. It must be noted than zero
     * length characters i.e. DVB_EMPHASIS_ON_SB and DVB_EMPHASIS_OFF_SB will
     * now no longer be processed if located at the start of the supplied string
     * for which a zero rendering width has been specified. Before this 
     * modification all switches of emphasis would have been reflected in the
     * input/output parameter emphasis_on irrespective of width.
     */
    bitmap_size = (USHORT)(total_width * fontlines);
    text_bitmap->width = total_width;
    text_bitmap->height = fontlines;
    text_bitmap->compression = BMP_CMPR_NONE;
    text_bitmap->bits_per_pixel = BPP8;
    
    if (bitmap_size > 0)
    {
        text_bitmap->data = GUIMalloc((size_t)bitmap_size);
        if (text_bitmap->data != NULL)
        {
            memset((void *)text_bitmap->data, (int)font_format->bg_colour, (size_t)bitmap_size);
    	}
    	else
    	{
    		return ERROR; /* ST -  I can't be bothered to indent all the code below for now... */
    	}

        for(line = 0; line < fontlines; line++)
        {
    		emphasis = *emphasis_on;
    		if(emphasis != 0)
    		{
    			frcolor = font_format->emphasis_fg;
    			bkcolor = font_format->emphasis_bg;
    		}
    		else
    		{
    			frcolor = font_format->fg_colour;
    			bkcolor = font_format->bg_colour;
    		}

            pw = w_arr;
            pf = (UBYTE **) f_arr;
            psl = sl_arr;
            pcl = cl_arr;
    		pem = ch_arr;
    		lb = (UBYTE *)(text_bitmap->data + (line * total_width));
    		/****
    		 **** CQ13933 FAULT INDUCED IN FOLLOWING ASSIGNMENT (*lb = 0) WHEN
    		 **** GUIMalloc() (above) REQUESTS ALLOCATION OF 0 BYTES.
    		 ****/
            *lb = 0;
    		n = numchars;
#ifdef DOUBLEBYTE_CHARSET_USED
            pemph = emphasis_arr;
#endif
    		while(n--) 
            {
                w = *(pw++);              /* get its width */
#ifdef DOUBLEBYTE_CHARSET_USED
                if (*(pemph++) == 1)
#endif /* DOUBLEBYTE_CHARSET_USED */
                {
    			    if(*pem == DVB_EMPHASIS_ON_SB)  /* these have width of zero */
    			    {
    				    frcolor = font_format->emphasis_fg;
    				    bkcolor = font_format->emphasis_bg;
    				    emphasis = 1;
    			    }
    			    else if(*pem == DVB_EMPHASIS_OFF_SB)
    			    {
    				    frcolor = font_format->fg_colour;
    				    bkcolor = font_format->bg_colour;
    				    emphasis = 0;
    			    }
                }

    			if (w != 0)
                {
    				ow = w;
    				olb =lb;
    				switch(font_format->scaling_factor)
    				{
    				/* Fill background colour */
    					case SCALE_1_1:
    					case SCALE_1_2:
    					    while(w)
    						{
    						   *lb++ = bkcolor;  
    						   w--;
    						}
    						break;
    					case SCALE_2_2:
    					case SCALE_2_1:
    					    while(w)
    						{
    						   *lb++ = bkcolor;  
    						   *lb++ = bkcolor;  
    						   w--;
    						}
    						break;
    					default:
    						break;
    				}
    				if((line < (USHORT)*psl) || (line >= (USHORT)(*psl + *pcl))) /* output full line of background */
    				{
    					w=0;
    				}
    				else /* extract pixels from font */
    				{   
    					w = ow;
    					lb = olb;
    					while(w)  
    					{
    						byte = **pf;
    						switch(font_format->scaling_factor)
    						{
    							case SCALE_1_1:
    							case SCALE_1_2:
    								i = 8;
    								while ((w > 0) && (i))
    								{
    									if((byte & maska[--i]) != 0)
    									{
    										*lb = frcolor;
    									}
    									lb ++;
    									w--;
    								}
    								break;
    							case SCALE_2_2:
    							case SCALE_2_1:
    									i = 8;
    									while ((w > 0) && (i))
    									{
    										if((byte & maska[--i]) != 0)
    										{
    											*lb++ = frcolor;
    											*lb++ = frcolor;
    										}
    										else
    										{
    											lb += 2;
    										}
    										w--;
    									}
    								break;

    							default:/* if not 1 or 2 x forget it - for now*/
    								w = 0;
    								break;

    						} /* switch fornt format */
    						(*pf)++; /* move on */                
    					}            
    				}
    			} 
                pf++;
                psl++;
                pcl++;
    			pem++;
            }	
            /* finished scan of 1 line */
        }  /* for each line of the character */

    	*emphasis_on = emphasis;
	}
    else
    {
        text_bitmap->data = NULL;
        status = OK;
    }
    
    return(status);
}




/* Functions used to prepare the text for line rendering */

STATUS DrawTextLineBm( const UBYTE string[], const FONT_FORMAT *font_format, 
					  const UBYTE *c2f_lut, BOOLEAN *emphasis_on, BITMAP *text_bitmap)
{
	STATUS status = ERROR;
    UBYTE w;             /* number of chars*/
    int total_width;  /* the total width of pixels to output */
    const UBYTE *pch;          /* characters to be output */
    const BM_FONT *font;

	if (font_format && font_format->core_font && (font_format->core_font->font_type==TYPE_BM_FONT) && font_format->core_font->font_ptr.bm_font)
	{
		font = font_format->core_font->font_ptr.bm_font;

		/* setup local storage of font data for multi-use */
		total_width = 0;
#ifdef DOUBLEBYTE_CHARSET_USED
        memset(emphasis_arr, 1, sizeof(emphasis_arr));
#endif

		for(pch = string, w = 0; (*pch)&&( w < MAX_STRING); pch++, w++)
		{
			total_width += w_arr[w] = font->char_width[((c2f_lut == NULL)? *pch : c2f_lut[*pch])];
			f_arr[w] = font->char_offset[((c2f_lut == NULL)? *pch : c2f_lut[*pch])];
			sl_arr[w] = font->char_start_line[((c2f_lut == NULL)? *pch : c2f_lut[*pch])];
			cl_arr[w] = font->char_lines[((c2f_lut == NULL)? *pch : c2f_lut[*pch])];
			ch_arr[w] = ((c2f_lut == NULL)? *pch : c2f_lut[*pch]);
		}

		switch(text_bitmap->bits_per_pixel)
		{
			case BPP2:
				status = RenderTextLine4ColourBm( string, font->lines, total_width, 
													font_format, emphasis_on, w, text_bitmap);
			break;
			case BPP4:
				status = RenderTextLine16ColourBm( string, font->lines, total_width, 
													font_format, emphasis_on, w, text_bitmap);
			break;
			case BPP8:
				status = RenderTextLine256ColourBm( string, font->lines, total_width, 
													font_format, emphasis_on, w, text_bitmap);
			break;
			case BPP1:
				/* Not Supported */
			default:
			break;
		}
	}
	return(status); 
}






USHORT StringWidthBm(const UBYTE *string, const FONT_FORMAT *font_format, const UBYTE *c2f_lut)
{
    USHORT w=0;

    while(*string)
    {
        w += CharWidthBm(string, font_format, c2f_lut);
        string++;
    }
    return(w);
}

UBYTE CharWidthBm(const UBYTE *ch, const FONT_FORMAT *font_format, const UBYTE *c2f_lut)
{
    UBYTE WidthScaleFactor = 1;
    
    if (font_format->scaling_factor == SCALE_1_2 || font_format->scaling_factor == SCALE_2_2)
    {
        WidthScaleFactor = 2;
    }

    if (c2f_lut == NULL)
    {
        return ((UBYTE)(font_format->core_font->font_ptr.bm_font->char_width[*ch] * WidthScaleFactor));
    } else {
        return ((UBYTE)(font_format->core_font->font_ptr.bm_font->char_width[c2f_lut[*ch]] * WidthScaleFactor));
    }
}






#ifdef DOUBLEBYTE_CHARSET_USED

STATUS DrawTextLineDBBm(const UBYTE string[], const FONT_FORMAT *font_format, 
						BOOLEAN *emphasis_on, BITMAP *text_bitmap)
{
    UBYTE w;             /* number charcaters */
    int total_width;  /* the total width of pixels to output */
    const UBYTE *pch;          /* characters to be output */
    const BM_FONT *font;
    const DOUBLE_BYTE_BM_FONT *uni_font;
	UBYTE fontpage;
	STATUS status = ERROR;

	if (font_format && font_format->core_font && (font_format->core_font->font_type==TYPE_DOUBLE_BYTE_BM_FONT) && font_format->core_font->font_ptr.unicode_bm_font)
	{
		uni_font = font_format->core_font->font_ptr.unicode_bm_font;
		font = NULL;

		/* setup local storage of font data for multi-use */
		total_width = 0;
		pch = string;
		w=0;
        memset(emphasis_arr, 0, sizeof(emphasis_arr));

		do{
			fontpage = *pch;
			pch++;
			if((fontpage == 0) && (*pch == 0))
			{
				break;
			}
			else
			{
				font = uni_font->bm_font_page[fontpage];
				if( font == NULL)
				{
					font = uni_font->bm_font_page[0];
					total_width += w_arr[w] = font->char_width[QUESTION_MARK];
					f_arr[w] = font->char_offset[QUESTION_MARK];
					sl_arr[w] = font->char_start_line[QUESTION_MARK];
					cl_arr[w] = font->char_lines[QUESTION_MARK];
					ch_arr[w] = QUESTION_MARK;
				}
				else
				{
					total_width += w_arr[w] = font->char_width[*pch];
					f_arr[w] = font->char_offset[*pch];
					sl_arr[w] = font->char_start_line[*pch];
					cl_arr[w] = font->char_lines[*pch];
					ch_arr[w] = *pch;
				}

				if((*pch == DVB_EMPHASIS_OFF_SB) || (*pch == DVB_EMPHASIS_ON_SB))
				{
					if(fontpage == DVB_SPECIAL_UNI_PRE)
					{
                        total_width -= w_arr[w];
						w_arr[w] = 0;
                        emphasis_arr[w]=1;
					}
				}

			}
			pch++;
			w++;
		}while(w < MAX_STRING);

		if (font_format->scaling_factor == SCALE_1_2 || font_format->scaling_factor == SCALE_2_2)
		{
			total_width *= 2;
		}

		if (font)
		{
			switch(text_bitmap->bits_per_pixel)
			{
				case BPP2:
					/* Currently not supported 
					status = RenderTextLine4ColourBm( string, font->lines, total_width, font_format, emphasis_on, w);
					*/
					break;
				case BPP4:
					status = RenderTextLine16ColourBm( string, font->lines, total_width, font_format, 
														emphasis_on, w, text_bitmap);
					break;
				case BPP8:
					status = RenderTextLine256ColourBm( string, font->lines, total_width, font_format, 
														emphasis_on, w, text_bitmap);
					break;
				case BPP1:
					/* Not supported */
				default:
					break;
			}
		}
	}
	return(status); 

}






USHORT StringWidthDBBm(const UBYTE *string, const FONT_FORMAT *font_format)
{
    USHORT w;

    w = 0;

    while((*string != 0) || (*(string + 1) != 0))
    {
        w += CharWidthDBBm(string, font_format);
        string+=2;
    }
    return(w);
}

UBYTE CharWidthDBBm(const UBYTE *ch, const FONT_FORMAT *font_format)
{
	const FONT *font;
    UBYTE WidthScaleFactor = 1;
    
    if (font_format->scaling_factor == SCALE_1_2 || font_format->scaling_factor == SCALE_2_2)
    {
        WidthScaleFactor = 2;
    }

    font = font_format->core_font->font_ptr.unicode_bm_font->bm_font_page[*ch];
	if( font == NULL)
	{
		return((UBYTE)((font_format->core_font->font_ptr.unicode_bm_font->bm_font_page[0]->char_width[QUESTION_MARK]) * WidthScaleFactor));
	}
    return((UBYTE)((font->char_width[*(ch + 1)]) * WidthScaleFactor));
}

#endif /* DOUBLEBYTE_CHARSET_USED */



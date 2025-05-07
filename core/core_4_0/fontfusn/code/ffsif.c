/*****************************************************************************
*  Copyright (c) 1999  : NDS Ltd.
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :    Core 2.5
*  Task/Module Name    :    FFS
*  File Name           :    FFSIF.c
*  Author              :    James Wilson
*  Originated          :    T2KIF.C
*
*  Description         :    FontFusion font engine support
*                      :
* 
******************************************************************************
*
*  Modification History
*  --------------------
*  Issue    Author   Date     Time     Comment
*
*  $Revision:   1.28  $$Author:   BARNESR  $$Date:   Oct 24 2003 10:21:28  $
*
******************************************************************************/


#include <string.h>
#include <stdlib.h>

#include "type.h"
#include "hditype.h"
#include "apitype.h"
#include "apigui.h"
#include "api_cmm.h"
#include "scrnman.h"
#include "guiheap.h"

#include "t2k.h"
#include "ffsif.h"

#ifdef FONTFUSION_USED

/* **************************************************************************************** */

/* Sanity check! */
#if defined (FAST_FLICKER_FILTER) && defined(ANTIALIASE)
#error FFSIF.C : Cannot have Fast flicker filter and Anti-Aliasing
#elif defined (FAST_FLICKER_FILTER) && defined(SLOW_FLICKER_FILTER)
#error FFSIF.C : Cannot have Fast flicker filter and Slow flicker filter
#endif

#define SET_RIGHT_PIXEL(screen_buffer, colour4bits) (UBYTE)(screen_buffer & 0xF0 | colour4bits)
#define SET_LEFT_PIXEL(screen_buffer, colour4bits) (UBYTE)(screen_buffer & 0x0F | colour4bits << 4)
#define SET_BOTH_NIBBLES(colourByte) (UBYTE)(((colourByte&0x0F)<<4)|(colourByte&0x0F))

#define MAX_CACHE_SIZE      (8 * 1024)   /* KB of rendered glyph cache*/
#define MAX_FFS_FONTS       (10)        
#define HASH_SIZE           (128)

#define CHAR_MISSING        ' '         /* Character to display when no glyph found */

#define CALC_HASH_INDEX(charCode) (charCode % (HASH_SIZE-1))

/* T2K font engine functions */
static int FFSTextOut16(UBYTE string[], const FONT_FORMAT *font_format, BITMAP *text_bitmap);
static int FFSTextOut256(UBYTE string[], const FONT_FORMAT *font_format, BITMAP *text_bitmap);

typedef struct bitmap_cache_struct
{
    USHORT charCode;
    USHORT fontSize;
    long xAdvanceWidth16Dot16;
    long width;
    long height;
    long rowBytes;
    long fTop;
    long fLeft16Dot16;
    struct bitmap_cache_struct *next; 
    BPP  bpp;
} BITMAP_CACHE_STRUCT;

#if defined(ANTIALIASE) 

typedef struct {
    ULONG y;
    ULONG u;
    ULONG v;
} OSDYUVCOLOUR_ULONG;

typedef struct {
    ULONG r;
    ULONG g;
    ULONG b;
} OSDRGBCOLOUR_ULONG;
#endif  /* ANTIALIASE  */

static BITMAP_CACHE_STRUCT* IsCharInCache(USHORT search_char, const FONT_FORMAT *ff, BPP bpp);
static void CacheChar(USHORT charCode, const FONT_FORMAT *ff, BPP bpp);
static void ClearCache(void);
static STATUS ReduceCache(void);

/* moved so can be reset on unregister */
static short current_point_size = 0;
static UBYTE current_font_SF = (UBYTE)-1;
static const FONT_FORMAT *last_ff = NULL;
static const void *last_ffs_font = NULL;

#ifdef SLOW_FLICKER_FILTER
extern void FFS_SlowFlickerFilter( T2K *t, void *params );
#endif

BITMAP_CACHE_STRUCT *bitmap_cache[HASH_SIZE] = {NULL, };  /* HASH_SIZE = 128 */

static InputStream  *f_InputStream[MAX_FFS_FONTS] = {NULL};
static tsiMemObject *f_tsiMemObject[MAX_FFS_FONTS] = {NULL};
static sfntClass    *f_sfntClass[MAX_FFS_FONTS] = {NULL};
static T2K          *f_scaler[MAX_FFS_FONTS] = {NULL};
static const UBYTE  *f_pLastFont = NULL;

static UBYTE f_numRegisteredFonts = 0;

static ULONG  fCacheSize = 0;
static USHORT fDescenderOffset=0;

#if defined(ANTIALIASE) 


/*****************************************************************************
Function:      NearestColourYuv
Description:   Returns the nearest colour in the YUV palette passed in to the 
               RGB colour passed in
                copied from gui\draw.c
               
Parameters:   
               rgb - RGB colour to match
               rgb_palette - osd palette
               cols - number of colours in osd palette
               exclude - palette entry to exclude (for example because it's a transparent colour)

Returns:       Nearest colour in palette
 *****************************************************************************/
static UBYTE FFS_NearestColourYuv(OSDRGBCOLOUR *rgb, OSDYUVCOLOUR *yuv_palette, USHORT cols, USHORT exclude, int transp )
{
    UBYTE closest = 0;  /* closet colour in palette */
    ULONG min_diff = 0xFFFFFFFF; /* minimum colour difference found */
    ULONG diff;    /*  colour diference found */
    USHORT loop;
    OSDRGBCOLOUR rgb_pal_colour;
    
    for (loop = 0; loop < cols; loop++)
    {
        if (loop != exclude)
        {
            APIYuv2Rgb(&(yuv_palette[loop]), &rgb_pal_colour);
            if ((rgb->r == rgb_pal_colour.r)
                && (rgb->g == rgb_pal_colour.g)
                && (rgb->b == rgb_pal_colour.b))
            {
                /* found exact match - no need to look further! */
                closest = (UBYTE)loop;
                break; /* out of the for loop */
            }
            diff  = (rgb->r - rgb_pal_colour.r) * (rgb->r - rgb_pal_colour.r);
            diff += (rgb->g - rgb_pal_colour.g) * (rgb->g - rgb_pal_colour.g);
            diff += (rgb->b - rgb_pal_colour.b) * (rgb->b - rgb_pal_colour.b);
            diff += (transp - yuv_palette[loop].transp );
            if (diff < min_diff)
            {
                min_diff = diff;
                closest = (UBYTE)loop;
            }
        }
    }
    return (closest);
}

#endif  /* ANTIALIASE */

#if defined(ANTIALIASE)

/* getAAColour
Puropse: Calculate a colour based on the background with <scaler> amount of foreground.
         All values are scaled by 100
Parameters: 
    rgb_b : background RGB colour, scaled by 100
    rgb_f : foreground colour, scaled by 100
    scaler : amount of foreground to use, as percent (0-100)
    pal   : The colour palette (YUV)
    cols  : number of colors in palette
*/
static UBYTE getAAColour(OSDRGBCOLOUR_ULONG rgb_b, OSDRGBCOLOUR_ULONG rgb_f, USHORT scaler, OSDYUVCOLOUR *pal, USHORT cols, int transp )
{
    OSDRGBCOLOUR rgb;
    if ((rgb_b.r==0) && (rgb_b.g==0) && (rgb_b.b==0))
    {
        rgb.r = (UBYTE)((rgb_f.r*scaler)/10000);
        rgb.g = (UBYTE)((rgb_f.g*scaler)/10000);
        rgb.b = (UBYTE)((rgb_f.b*scaler)/10000);
    }
    else
    {
        rgb.r = (UBYTE)(((rgb_b.r*(100-scaler)) + (rgb_f.r*scaler))/10000);
        rgb.g = (UBYTE)(((rgb_b.g*(100-scaler)) + (rgb_f.g*scaler))/10000);
        rgb.b = (UBYTE)(((rgb_b.b*(100-scaler)) + (rgb_f.b*scaler))/10000);
    }
    return FFS_NearestColourYuv(&rgb, pal, cols, 0, transp);
}
#endif  /* ANTIALIASE */


#if defined(ANTIALIASE)

/* The T2K font engine outputs grey scale bitmaps at 8bpp with each byte in the range 0..126.
   The cols array is used to map these values to colour palette entries */
static UBYTE    colour_entry[129];     


/* setCols256Colour
Puropse: Set up the colour mapping table for anti-aliasing colours.
         Makes the assumption that 4 olours are being used for anti-aliasing. 
Parameters: 
    index  : index to start setting from
    colour : colour to set index+32 bytes to
*/
void setCols256Colour(UBYTE index, UBYTE colour)
{
    int i;
    for (i=index; i < index+32; i++)
    {
        colour_entry[i] = colour;
    }
}
#endif  /* ANTIALIASE */

STATUS RegisterFontFFS(CORE_FONT *font)
{
    int errCode;
    UBYTE font_index=MAX_FFS_FONTS;
    STATUS status=ERROR;

    ULONG length;
    const UBYTE *ffs;
    UBYTE platform_id; 
    UBYTE platform_specific_id; 

    if ( font->font_type == TYPE_FFS_FONT ) 
    {
        length                  = font->font_ptr.ffs_font->length;
        ffs                     = font->font_ptr.ffs_font->ffs;
        platform_id             = font->font_ptr.ffs_font->platform_id;
        platform_specific_id    = font->font_ptr.ffs_font->platform_specific_id;
    } else {
        length                  = font->font_ptr.ffs_ext_font->length;
        ffs                     = font->font_ptr.ffs_ext_font->ffs;
        platform_id             = font->font_ptr.ffs_ext_font->platform_id;
        platform_specific_id    = font->font_ptr.ffs_ext_font->platform_specific_id;
    }

    /* Quick (dumb) test to see whether we are trying to register the same font twice */
    if ((!f_pLastFont) || (f_pLastFont && (f_pLastFont!=ffs)))
    {
        if (f_numRegisteredFonts < MAX_FFS_FONTS)
        {
            if (f_numRegisteredFonts!=0)
            {
                UBYTE count;
                
                for(count=0; count<=f_numRegisteredFonts; count++)
                {
                    if ((f_InputStream[count] == NULL)
                        && (f_tsiMemObject[count] == NULL)
                        && (f_sfntClass[count] == NULL)
                        && (f_scaler[count] == NULL))
                    {
                        font_index = count;
                        break; /* out of the for loop */
                    }
                }
            }
            else
            {
                font_index = 0;
            }

            if (font_index != MAX_FFS_FONTS)
            {
                f_tsiMemObject[font_index]  = tsi_NewMemhandler( &errCode );

                if (f_tsiMemObject[font_index])
                {
                    f_InputStream[font_index] = New_InputStream3(   f_tsiMemObject[font_index], 
                                                                    (unsigned char *)ffs, 
                                                                    length, 
                                                                    &errCode);

                    if (f_InputStream[font_index])
                    {
                        f_sfntClass[font_index] = New_sfntClass(    f_tsiMemObject[font_index], 
                                                                    FONT_TYPE_TT_OR_T2K, 
                                                                    f_InputStream[font_index], 
                                                                    NULL,
                                                                    &errCode);
                        if (f_sfntClass[font_index])
                        {
                            f_scaler[font_index] = NewT2K(f_sfntClass[font_index]->mem, f_sfntClass[font_index], &errCode);

                            if (f_scaler[font_index])
                            {
                                /* following two lines added as per Q&A section of original T2K.H. Allows
                                   Unicode characters to work. */
                                Set_PlatformID( f_scaler[font_index], platform_id );
                                Set_PlatformSpecificID( f_scaler[font_index], platform_specific_id );   

                                if ( font->font_type == TYPE_FFS_FONT )
                                {
                                    font->font_ptr.ffs_font->font_index = font_index;
                                } else {
                                    font->font_ptr.ffs_ext_font->font_index = font_index;
                                }

                                f_numRegisteredFonts++;

                                status = OK;
                            }
                        }
                    }
                }
            }
        }
    }

    if (status==OK)
    {
        if (f_pLastFont)
        {
            if (f_pLastFont != ffs)
            {
                ClearCache();
            }
        }
        f_pLastFont = ffs;
    }
    
    return(status);
} /* end of RegisterFFSFont() */

STATUS UnregisterFontFFS(CORE_FONT *font)
{
    int errCode;

    const UBYTE *ffs;
    UBYTE font_index;
    void *font_structure = NULL;

    if ( font->font_type == TYPE_FFS_FONT ) 
    {
        ffs             = font->font_ptr.ffs_font->ffs;
        font_index      = font->font_ptr.ffs_font->font_index;
        font_structure  = font->font_ptr.ffs_font;
    } else {
        ffs             = font->font_ptr.ffs_ext_font->ffs;
        font_index      = font->font_ptr.ffs_ext_font->font_index;
        font_structure  = font->font_ptr.ffs_ext_font;
    }

    if (f_numRegisteredFonts && (font_index < MAX_FFS_FONTS))
    {
        if (f_scaler[font_index])
        {
            DeleteT2K(f_scaler[font_index], &errCode);
            f_scaler[font_index] = NULL;
        }
        if (f_sfntClass[font_index])
        {
            Delete_sfntClass(f_sfntClass[font_index], &errCode);
            f_sfntClass[font_index] = NULL;
        }
        if (f_InputStream[font_index])
        {
            Delete_InputStream(f_InputStream[font_index], &errCode);
            f_InputStream[font_index] = NULL;
        }
        if (f_tsiMemObject[font_index])
        {
            tsi_DeleteMemhandler(f_tsiMemObject[font_index]);
            f_tsiMemObject[font_index] = NULL;
        }
        
        if ( font->font_type == TYPE_FFS_FONT ) 
        {
            font->font_ptr.ffs_font->font_index = MAX_FFS_FONTS;
        } else {
            font->font_ptr.ffs_ext_font->font_index = MAX_FFS_FONTS;
        }

        /* Clear the cache if freeing the last font registered */
        if (f_pLastFont)
        {
            if (f_pLastFont == ffs )
            {
                ClearCache();
                f_pLastFont = NULL;
            }
        }

        /* Reset the last used parameters if the last used fon is un - registered */
        if(last_ffs_font != NULL)
        { 
            if(last_ffs_font == font_structure )
            {
                current_point_size = 0;
                current_font_SF = (UBYTE)-1;
                last_ff = NULL;
                last_ffs_font = NULL;
            }
        }

        f_numRegisteredFonts--;
    }
    
    return(OK);
} /* end of RegisterFFSFont() */

#define GET_CHAR_CODE(ushort, pbyte)    { (ushort) = ((USHORT)(*(pbyte) << 8) & 0xFF00); (ushort) = (ushort) | (USHORT)(*(pbyte+1)); }

static USHORT RenderTextLine(UBYTE *p_string, BOOLEAN single_char, BOOLEAN unicode, long *line_width_16Dot16, const FONT_FORMAT *ff, BPP bpp)
{
    int errCode; 
    USHORT charCode;
    BITMAP_CACHE_STRUCT *bitmap_cache_ptr;
    USHORT char_count = 0;
    uint8 bitmapType;

    UBYTE font_index;

    if ( ff->core_font->font_type == TYPE_FFS_FONT ) 
    {
        font_index      = ff->core_font->font_ptr.ffs_font->font_index;
    } else {
        font_index      = ff->core_font->font_ptr.ffs_ext_font->font_index;
    }
    
    if (unicode)
    {
        GET_CHAR_CODE(charCode, p_string);
    } else {
        charCode = (USHORT)(*p_string);
    }

#ifdef ANTIALIASE
    if (bpp == BPP8)
    {
        /* Generate 8bpp grey scale bitmaps */
        bitmapType = GREY_SCALE_BITMAP_LOW_QUALITY;
    }
    else
    {
        bitmapType = BLACK_AND_WHITE_BITMAP;
    }
#else   
    /* For non-antialiased, just generate 1bpp bitmaps */
    bitmapType = BLACK_AND_WHITE_BITMAP;
#endif
    while ( charCode )
    {        
        bitmap_cache_ptr = IsCharInCache(charCode, ff, bpp); /* returns tag and locked pointer if in cache */
        if (bitmap_cache_ptr == NULL) /* character NOT in cache so need to generate glyph */
        {
            /* Render the character */
            T2K_RenderGlyph( f_scaler[font_index], charCode, 0, 0, bitmapType, T2K_NAT_GRID_FIT | T2K_SCAN_CONVERT, &errCode );
            if (f_scaler[font_index]->glyphIndex == 0)
            {
                /* ... otherwise, draw a CHAR_MISSING character */
                T2K_RenderGlyph( f_scaler[font_index], CHAR_MISSING, 0, 0, bitmapType, T2K_NAT_GRID_FIT | T2K_SCAN_CONVERT, &errCode );
            }
#if defined(SLOW_FLICKER_FILTER) && defined(ANTIALIASE)
            if (bpp==BPP8) 
            {
                FFS_SlowFlickerFilter( f_scaler[font_index], NULL );
            }
#endif
            /* scaler struct contains character bitmap and metrics */
            CacheChar(charCode, ff, bpp);
            *line_width_16Dot16 += f_scaler[font_index]->xAdvanceWidth16Dot16;
        }
        else /* char in cache */
        {
            *line_width_16Dot16 += bitmap_cache_ptr->xAdvanceWidth16Dot16;
        }

        char_count++;

        if (single_char)
            break; /* after first character in string buffer */
        else /* p_string points to a string of null terminated text */
        {
            /* continue with next character */
            if (unicode)
            {
                GET_CHAR_CODE(charCode, &(p_string[2*char_count]) );
            } else {
                charCode = (USHORT)((UBYTE *)p_string)[char_count];
            }
      }
    }

    return(char_count);
}
    
    
        
static int FFSTextOut16(UBYTE string[], const FONT_FORMAT *font_format, BITMAP *text_bitmap)
{               
    long xOut = 0L;
    long xPos;
    long bitmap_size;
    long line_width_16Dot16 = 0;
    USHORT length_of_string;
    int i, x, y, bitmap_width_bytes;
    int yoffset ; 
    unsigned char *src_buf;
    unsigned char *dest_buf;
    unsigned char   *orig_src_buf; 
    unsigned char   *orig_dest_buf; 
    int odd_pixel_out;
    BITMAP_CACHE_STRUCT *bitmap_cache_ptr;
    UBYTE fg_colour = font_format->fg_colour;
    BOOLEAN text_is_unicode = (font_format->core_font->char_set == CHARSET_UNICODE);
    UBYTE both_nibbles_bg_colour = (UBYTE)SET_LEFT_PIXEL(0, font_format->bg_colour) | SET_RIGHT_PIXEL(0, font_format->bg_colour);
#ifdef OPTIMAL_ALGORITHM
    UBYTE s;
    UBYTE src_byte;
#endif
    STATUS ret;
#if defined(FAST_FLICKER_FILTER)
    int bitmap_width_bytes_2;
    UBYTE bg_colour = font_format->bg_colour;
#endif

    length_of_string = RenderTextLine(string, FALSE, text_is_unicode, &line_width_16Dot16, font_format, BPP4);
    
    text_bitmap->width = (short)((line_width_16Dot16)>> 16);
    text_bitmap->height = font_format->point_size;
    text_bitmap->compression = BMP_CMPR_NONE;
    text_bitmap->bits_per_pixel = BPP4;

    /* round up and divide by 2 - for 4 bits per pixel only */
    if (text_bitmap->width%2)
    {
        text_bitmap->width++;
    }
    
    bitmap_width_bytes = text_bitmap->width >> 1;        
                
    bitmap_size = (int)(text_bitmap->height * bitmap_width_bytes);

    /* It is valid for this function to be called with no string.    */
    /* if this is the case then there is no point in doing all this, */
    /* just return with text_bitmap filled in and a status of OK     */
    if(bitmap_size > 0)
    {
        text_bitmap->data = CLIENT_MALLOC((size_t)bitmap_size);
        if (text_bitmap->data != NULL)
        {            
            memset((void *)text_bitmap->data, (int)both_nibbles_bg_colour, (size_t)bitmap_size);
            xPos = 0; /* assuming xStart is byte aligned */
            for (i = 0; i < length_of_string; i++)
            {
                USHORT chCode;
                if (text_is_unicode)
                {
                    GET_CHAR_CODE(chCode, &(string[2*i]));
                } else {
                    chCode = (USHORT)((UBYTE *)string)[i];
                }

                bitmap_cache_ptr = IsCharInCache((USHORT)chCode, font_format, BPP4);
                if (bitmap_cache_ptr==NULL)
                {
                    /* It's possible that the character isn't in the cache, even though RenderTextLine has been called
                       previously. This can happen if the cache got too big and was flushed, or just simply wasn't large
                       enough to hold the whole string of glyphs */
                    long tmp1;  
                    UBYTE tmpstr[4]={0,0,0,0};
                    if (text_is_unicode)
                    {
                        tmpstr[0] = (UBYTE)(chCode >> 8);
                        tmpstr[1] = chCode&0xFF;
                    }
                    else
                    {
                        tmpstr[0] = (UBYTE)chCode;
                    }
                    RenderTextLine(tmpstr, FALSE, text_is_unicode, &tmp1, font_format, BPP4);
                    /*CacheChar(chCode, font_format, BPP4); Removed CQ 5663 */
                    bitmap_cache_ptr = IsCharInCache((USHORT)chCode, font_format, BPP4);
                }
                src_buf =  (unsigned char *)bitmap_cache_ptr;
                src_buf += sizeof(BITMAP_CACHE_STRUCT);
                
                xOut = (xPos + bitmap_cache_ptr->fLeft16Dot16 + 0x8000) >> 16;
                if (xOut < 0) 
                {
                    xOut = 0;
                }
                
                yoffset = (int) (text_bitmap->height - bitmap_cache_ptr->fTop - fDescenderOffset);

                if ( yoffset < 0 )
                {
                   /* character would start off the top of the bitmap, fix it.
                      we'll start rendering at the top of our output bitmap, and skip
                      'n' lines of the source bitmap.
                      Our "lines-to-do" variable 'y' will then be modified.
                    */
                    dest_buf = (unsigned char *)text_bitmap->data + (xOut>>1);
                    src_buf += ( (-yoffset) * (int) bitmap_cache_ptr->rowBytes );
                    y = (int) (bitmap_cache_ptr->height + yoffset);
                    yoffset = 0;
                }
                else
                {
                    /*  character starts with Y within range, calculate our output bitmap
                        offset based on the available descent and flag that we will copy
                        all lines
                    */
                    dest_buf = (unsigned char *)text_bitmap->data +  (yoffset*bitmap_width_bytes) + (xOut>>1);
                    y = (int) bitmap_cache_ptr->height;
                }

                /* It's still possible, that text will go below the bottom of the output bitmap
                   based on our Y offset and number of lines to copy, truncate the lines to
                   copy as necessary.
                */
                if (  (yoffset+y) > text_bitmap->height )
                {
                   y = text_bitmap->height - yoffset;
                }
                
                while( y != 0 )
                {           
                    odd_pixel_out = (int)(xOut);
                    orig_dest_buf = dest_buf;
                    orig_src_buf = src_buf;
#ifdef OPTIMAL_ALGORITHM
                    /* Optimised code. Possibly too big though? */
                    x = bitmap_cache_ptr->width;
                    if (x > 0)
                    {
                        while (x >= 8)
                        {
                            src_byte = *src_buf;
                            if (odd_pixel_out)
                            {
                                /* Set the RH nibble in the current byte, then move on to the next byte */
                                if (src_byte&0x80) *dest_buf = SET_RIGHT_PIXEL(*dest_buf, fg_colour);
                                dest_buf++;
                                /* Set both nibbles and move on */
                                if (src_byte&0x40) *dest_buf = SET_LEFT_PIXEL(*dest_buf, fg_colour);
                                if (src_byte&0x20) *dest_buf = SET_RIGHT_PIXEL(*dest_buf, fg_colour);
                                dest_buf++; /* increment ptr on to next byte */
                                if (src_byte&0x10) *dest_buf = SET_LEFT_PIXEL(*dest_buf, fg_colour);
                                if (src_byte&0x08) *dest_buf = SET_RIGHT_PIXEL(*dest_buf, fg_colour);
                                dest_buf++; /* increment ptr on to next byte */
                                if (src_byte&0x04) *dest_buf = SET_LEFT_PIXEL(*dest_buf, fg_colour);
                                if (src_byte&0x02) *dest_buf = SET_RIGHT_PIXEL(*dest_buf, fg_colour);
                                dest_buf++; /* increment ptr on to next byte */
                                /* set the LH nibble, but don't move on as the RH nibble is not set yet */
                                if (src_byte&0x01) *dest_buf = SET_LEFT_PIXEL(*dest_buf, fg_colour);
                            }
                            else
                            {
                                /* The simple case. Just set both nibbles of the byte, move on. */
                                if (src_byte&0x80) *dest_buf = SET_LEFT_PIXEL(*dest_buf, fg_colour);
                                if (src_byte&0x40) *dest_buf = SET_RIGHT_PIXEL(*dest_buf, fg_colour);
                                dest_buf++; /* increment ptr on to next byte */
                                if (src_byte&0x20) *dest_buf = SET_LEFT_PIXEL(*dest_buf, fg_colour);
                                if (src_byte&0x10) *dest_buf = SET_RIGHT_PIXEL(*dest_buf, fg_colour);
                                dest_buf++; /* increment ptr on to next byte */
                                if (src_byte&0x08) *dest_buf = SET_LEFT_PIXEL(*dest_buf, fg_colour);
                                if (src_byte&0x04) *dest_buf = SET_RIGHT_PIXEL(*dest_buf, fg_colour);
                                dest_buf++; /* increment ptr on to next byte */
                                if (src_byte&0x02) *dest_buf = SET_LEFT_PIXEL(*dest_buf, fg_colour);
                                if (src_byte&0x01) *dest_buf = SET_RIGHT_PIXEL(*dest_buf, fg_colour);
                                dest_buf++; /* increment ptr on to next byte */
                            }
                            x -= 8;     /* Set 8 pixels at a go */
                            src_buf++;  /* Move on to next src byte */
                        }
                        /* Deal with less than 8 pixels, for exampole narrow character or remainder on wider character */
                        s = 0;  /* Bit mask for src byte */
                        src_byte = *src_buf;
                        while (x>=0)
                        {
                            if (src_byte & (0x80 >> s) )
                            {
                                *dest_buf = (odd_pixel_out) ? SET_RIGHT_PIXEL(*dest_buf, fg_colour) :
                                                              SET_LEFT_PIXEL(*dest_buf, fg_colour);
                            }                    
                            if(odd_pixel_out)
                            {
                                dest_buf++; /* increment ptr on to next byte */
                            }
                            odd_pixel_out = !odd_pixel_out;
                            x--;
                            s++;
                        }
                    }
#else
                    /* The original, compact and slightly sluggish code */
                    for(x = 0; x < bitmap_cache_ptr->width; x++)
                    {
                        if ( src_buf[x>>3] & (0x80 >> (x&7)) )
                        {
                            *dest_buf = (odd_pixel_out) ? SET_RIGHT_PIXEL(*dest_buf, fg_colour) :
                                                          SET_LEFT_PIXEL(*dest_buf, fg_colour);
                        }                    
                        if(odd_pixel_out)
                        {
                            dest_buf++; /* increment ptr on to next byte */
                        }
                        odd_pixel_out = !odd_pixel_out;
                    }
#endif
                    src_buf = orig_src_buf;
                    src_buf += bitmap_cache_ptr->rowBytes; /* next line */
                    dest_buf = orig_dest_buf;
                    dest_buf += bitmap_width_bytes;
                    y--;
                }
                xPos += bitmap_cache_ptr->xAdvanceWidth16Dot16;
            }
#if defined(FAST_FLICKER_FILTER)
            /* Check for and remove single horizontal pixels by inserting extra pixels above or below */
            dest_buf = (unsigned char *)text_bitmap->data+bitmap_width_bytes; /* start at 1 scan line in */
            bitmap_width_bytes_2 = bitmap_width_bytes<<1;
            /* Count through the bitmap pixels ending one scan line from the bottom */
            for (x=0; x < bitmap_size - bitmap_width_bytes; x++) 
            {
                /* *** LEFT PIXEL *** */
                if (((*dest_buf>>4) == fg_colour) &&
                    (((dest_buf[bitmap_width_bytes]>>4)==bg_colour) && ((dest_buf[-bitmap_width_bytes]>>4)==bg_colour)))
                {
                    /* We have a foreground pixel with background pixels immediately above and below.
                       Check two scan lines above and below for foreground pixels to try and avoid placing
                       the new foreground pixel next to these which would create a 'blocky' character. */
                    if ((dest_buf[-bitmap_width_bytes_2]>>4)==bg_colour)
                    {
                        dest_buf[-bitmap_width_bytes] = SET_LEFT_PIXEL(dest_buf[-bitmap_width_bytes],fg_colour);
                    }
#ifdef FAVOUR_CHARACTER_ACCURACY
                    /* For character accuracy don't double up pixels in the case where inserting pixels would
                       destroy legibility. This leads to some flickery characters */
                    else if ((dest_buf[bitmap_width_bytes_2]>>4)==bg_colour)
#else /*!FAVOUR_CHARACTER_ACCURACY */
                    /* Otherwise, just stick the pixel in and ignore the consequences. Makes some characters slightly
                       blocky but reduces flicker well. */
                    else
#endif /* FAVOUR_CHARACTER_ACCURACY */
                    {
                        dest_buf[bitmap_width_bytes] = SET_LEFT_PIXEL(dest_buf[bitmap_width_bytes],fg_colour);
                    }
                }
                /* *** RIGHT PIXEL *** */
                if (
                    ((*dest_buf&0x0F) == fg_colour) &&
                    (((dest_buf[bitmap_width_bytes]&0x0F)==bg_colour) && ((dest_buf[-bitmap_width_bytes]&0x0F)==bg_colour))
                   )
                {
                    /* We have a foreground pixel with background pixels immediately above and below.
                       Check two scan lines above and below for foreground pixels to try and avoid placing
                       the new foreground pixel next to these which would create a 'blocky' character. */
                    if ((dest_buf[-bitmap_width_bytes_2]&0x0F)==bg_colour)
                    {
                        dest_buf[-bitmap_width_bytes] = SET_RIGHT_PIXEL(dest_buf[-bitmap_width_bytes],fg_colour);
                    }
#ifdef FAVOUR_CHARACTER_ACCURACY
                    /* For character accuracy don't double up pixels in the case where inserting pixels would
                       destroy legibility. This leads to some flickery characters */
                    else if ((dest_buf[bitmap_width_bytes_2]&0x0F)==bg_colour)
#else /*!FAVOUR_CHARACTER_ACCURACY */
                    /* Otherwise, just stick the pixel in and ignore the consequences. Makes some characters slightly
                       blocky but reduces flicker well. */
                    else
#endif /* FAVOUR_CHARACTER_ACCURACY */
                    {
                        dest_buf[bitmap_width_bytes] = SET_RIGHT_PIXEL(dest_buf[bitmap_width_bytes],fg_colour);
                    }
                }
                dest_buf++;
            }
#endif  /* FAST_FLICKER_FILTER */
            ret = OK;
        }
        else
        {
            /* Couldn't allocate bitmap buffer */
            ret = ERROR;
        }
    }
    else
    {
        text_bitmap->data = NULL;
        ret = OK;
    }
    return(ret);
} /* FFSTextOut16() */

#ifdef TWOFIVESIX_COLOURS_USED

static int FFSTextOut256(UBYTE string[], const FONT_FORMAT *font_format, BITMAP *text_bitmap)
{                 
    long            xOut = 0L;
    long            xPos;
    long            bitmap_size;
    long            line_width_16Dot16 = 0;
    int             i, y, length_of_string, bitmap_width_bytes;
    int             yoffset;
    long            x;
    unsigned char   *src_buf;
    unsigned char   *orig_src_buf; 
    unsigned char   *dest_buf;
    unsigned char   *orig_dest_buf;
    BITMAP_CACHE_STRUCT *bitmap_cache_ptr;
    UBYTE           fg_colour = font_format->fg_colour;
    UBYTE           bg_colour = font_format->bg_colour;
    BOOLEAN         text_is_unicode = (font_format->core_font->char_set == CHARSET_UNICODE);
    STATUS          ret;
#ifdef ANTIALIASE
    OSDYUVCOLOUR    *pal;
    OSDRGBCOLOUR    rgb_f, rgb_b;
    OSDRGBCOLOUR_ULONG rgb_f_ul, rgb_b_ul;
    static UBYTE    old_fg_colour=0;
    static UBYTE    old_bg_colour=0;
#else
    UBYTE           src_byte;
#endif

#if defined(FAST_FLICKER_FILTER)
    int             bitmap_width_bytes_2;
#endif
    
    length_of_string = RenderTextLine(string, FALSE, text_is_unicode, &line_width_16Dot16, font_format, BPP8);

    text_bitmap->width = (short)((line_width_16Dot16 + 0x8000)>> 16);
    text_bitmap->height = font_format->point_size;
    text_bitmap->compression = BMP_CMPR_NONE;
    text_bitmap->bits_per_pixel = BPP8;

    bitmap_width_bytes = text_bitmap->width;
                
    bitmap_size = (long)(text_bitmap->height * (long) bitmap_width_bytes);

    /* It is valid for this function to be called with no string.    */
    /* if this is the case then there is no point in doing all this, */
    /* just return with text_bitmap filled in and a status of OK     */
    if(bitmap_size > 0)
    {
        text_bitmap->data = CLIENT_MALLOC((size_t)bitmap_size);
        if (text_bitmap->data != NULL)
        {
            memset((void *)text_bitmap->data, (int)bg_colour, (size_t)bitmap_size);
            xPos = 0; /* assuming xStart is byte aligned */
#ifdef ANTIALIASE
            if ((old_fg_colour != fg_colour) || (old_bg_colour != bg_colour))
            {
                /* If either the foreground or background colour has changed since the last
                   string that we drew then re-calculate the antialiasing colours */
                APIGetAreaPalette(area_tag, &pal);
                APIYuv2Rgb(&pal[fg_colour], &rgb_f);
                rgb_f_ul.r = (USHORT)(rgb_f.r*100);
                rgb_f_ul.g = (USHORT)(rgb_f.g*100);
                rgb_f_ul.b = (USHORT)(rgb_f.b*100);
                if (bg_colour==0)
                {
                    rgb_b_ul.r = 0;
                    rgb_b_ul.g = 0;
                    rgb_b_ul.b = 0;
                }
                else
                {
                    APIYuv2Rgb(&pal[bg_colour], &rgb_b);
                    rgb_b_ul.r = (USHORT)(rgb_b.r*100);
                    rgb_b_ul.g = (USHORT)(rgb_b.g*100);
                    rgb_b_ul.b = (USHORT)(rgb_b.b*100);
                }
                setCols256Colour(0,bg_colour);
                setCols256Colour(32, getAAColour(rgb_b_ul,rgb_f_ul,40,pal,256, -1));
                setCols256Colour(64, getAAColour(rgb_b_ul,rgb_f_ul,80,pal,256, -1));
                setCols256Colour(96, fg_colour);
                old_fg_colour = fg_colour;
                old_bg_colour = bg_colour;
            }
#endif  /* ANTIALIASE */
            for (i = 0; i < length_of_string; i++)
            {
                USHORT chCode;

                if (text_is_unicode)
                {
                    GET_CHAR_CODE(chCode, &(string[2*i]));
                } 
                else 
                {
                    chCode = (USHORT)((UBYTE *)string)[i];
                }


                bitmap_cache_ptr = IsCharInCache((USHORT)chCode, font_format, BPP8);
                if (bitmap_cache_ptr==NULL)
                {
                    /* It's possible that the character isn't in the cache, even though RenderTextLine has been called
                       previously. This can happen if the cache got too big and was flushed, or just simply wasn't large
                       enough to hold the whole string of glyphs */
                    long tmp1;
                    UBYTE tmpstr[4]={0,0,0,0};
                    if (text_is_unicode)
                    {
                        tmpstr[0] = (UBYTE)(chCode >> 8);
                        tmpstr[1] = chCode&0xFF;
                    }
                    else
                    {
                        tmpstr[0] = (UBYTE)chCode;
                    }
                    RenderTextLine(tmpstr, FALSE, text_is_unicode, &tmp1, font_format, BPP8);
                    /*CacheChar(chCode, font_format, BPP8);*/
                    bitmap_cache_ptr = IsCharInCache((USHORT)chCode, font_format, BPP8);
                }
                src_buf =  (unsigned char *)bitmap_cache_ptr;
                src_buf += sizeof(BITMAP_CACHE_STRUCT);
                xOut = (xPos + bitmap_cache_ptr->fLeft16Dot16 + 0x8000) >> 16;
                if (xOut < 0) 
                {
                    xOut = 0;
                }
                
                
                yoffset = (int) (text_bitmap->height - bitmap_cache_ptr->fTop - fDescenderOffset);
                    
                if ( yoffset < 0 )
                {
                    /*  character would start off the top of the bitmap, fix it.
                        we'll start rendering at the top of our output bitmap, and skip
                        'n' lines of the source bitmap.
                        Our "lines-to-do" variable 'y' will then be modified.
                    */
                    dest_buf = (unsigned char *)text_bitmap->data + xOut;
                    src_buf += ( (-yoffset) * (int) bitmap_cache_ptr->rowBytes );
                    y = (int) (bitmap_cache_ptr->height + yoffset);
                    yoffset = 0;
                } 
                else 
                {
                    /*  character starts with Y within range, calculate our output bitmap
                        offset based on the available descent and flag that we will copy
                        all lines
                    */
                    dest_buf = (unsigned char *)text_bitmap->data + (yoffset*bitmap_width_bytes) + xOut;
                    y = (int) bitmap_cache_ptr->height;
                }

                /*  It's still possible, that text will go below the bottom of the output bitmap
                    based on our Y offset and number of lines to copy, truncate the lines to
                    copy as necessary.
                */
                if (  (yoffset+y) > text_bitmap->height )
                {
                    y = text_bitmap->height - yoffset;
                }

                while ( y != 0 )
                {           
                    x = bitmap_cache_ptr->width;
                    orig_src_buf = src_buf;
                    orig_dest_buf = dest_buf;
                    while (x!=0)
                    {
#ifdef ANTIALIASE
                        /* src_byte in range 0..126. Map colour using cols setup previously */
                        *dest_buf++ = colour_entry[*src_buf++];
                        x--;
#else
                        /* For the 1bpp case, we need to walk the bitmap and check each bit. If a bit
                           is set, then set the byte in the 8bpp output bitmap to the foreground colour */
                        src_byte = *src_buf;
                        if (x >=8)
                        {
                            /* do a whole byte of pixel data in one go */
                            if (src_byte&0x80) 
                            {
                                dest_buf[0] = fg_colour;
                            }
                            if (src_byte&0x40) 
                            {
                                dest_buf[1] = fg_colour;
                            }
                            if (src_byte&0x20) 
                            {
                                dest_buf[2] = fg_colour;
                            }
                            if (src_byte&0x10) 
                            {
                                dest_buf[3] = fg_colour;
                            }
                            if (src_byte&0x08) 
                            {
                                dest_buf[4] = fg_colour;
                            }
                            if (src_byte&0x04) 
                            {
                                dest_buf[5] = fg_colour;
                            }
                            if (src_byte&0x02) 
                            {
                                dest_buf[6] = fg_colour;
                            }
                            if (src_byte&0x01) 
                            {
                                dest_buf[7] = fg_colour;
                            }
                            /* move on by 8 pixels */
                            dest_buf += 8;
                            x -= 8;
                            src_buf++;
                            src_byte = *src_buf;
                        }
                        else
                        {
                            /* deal with the straggling bits that don't make up a complete byte */
                            if (src_byte&0x80) 
                            {
                                dest_buf[0] = fg_colour;
                            }
                            if (--x==0) 
                            {
                                break;
                            }
                            if (src_byte&0x40) 
                            {
                                dest_buf[1] = fg_colour;
                            }
                            if (--x==0) 
                            {
                                break;
                            }
                            if (src_byte&0x20) 
                            {
                                dest_buf[2] = fg_colour;
                            }
                            if (--x==0) 
                            {
                                break;
                            }
                            if (src_byte&0x10) 
                            {
                                dest_buf[3] = fg_colour;
                            }
                            if (--x==0) 
                            {
                                break;
                            }
                            if (src_byte&0x08) 
                            {
                                dest_buf[4] = fg_colour;
                            }
                            if (--x==0) 
                            {
                                break;
                            }
                            if (src_byte&0x04) 
                            {
                                dest_buf[5] = fg_colour;
                            }
                            if (--x==0) 
                            {
                                break;
                            }
                            if (src_byte&0x02) 
                            {
                                dest_buf[6] = fg_colour;
                            }
                        }
#endif  /* !ANTIALIASE */
                    } /* while (x) */
                    /* src_buf and dest_buf are corrupted by the above bitmap walking code so restore them */
                    src_buf = orig_src_buf;
                    dest_buf = orig_dest_buf;
                    src_buf  += bitmap_cache_ptr->rowBytes; /* next line */
                    dest_buf += bitmap_width_bytes;               
                    y--;
                } /* while (y) */
                xPos += bitmap_cache_ptr->xAdvanceWidth16Dot16;
            } /* for (i) */

#if defined(FAST_FLICKER_FILTER)
            /* Check for and remove single horizontal pixels by inserting extra pixels above or below */
            dest_buf = (unsigned char *)text_bitmap->data+bitmap_width_bytes; /* start at 1 scan line in */
            bitmap_width_bytes_2 = bitmap_width_bytes<<1;
            /* Count through the bitmap pixels ending one scan line from the bottom */
            for (x=0; x < bitmap_size - bitmap_width_bytes; x++)
            {
                if (
                    (*dest_buf==fg_colour) &&
                    ((dest_buf[bitmap_width_bytes]==bg_colour) && (dest_buf[-bitmap_width_bytes]==bg_colour))
                   )
                {
                    /* We have a foreground pixel with background pixels immediately above and below.
                       Check two scan lines above and below for foreground pixels to try and avoid placing
                       the new foreground pixel next to these which would create a 'blocky' character. */
                    if (dest_buf[-bitmap_width_bytes_2]==bg_colour)
                    {
                        dest_buf[-bitmap_width_bytes] = fg_colour;
                    }
#ifdef FAVOUR_CHARACTER_ACCURACY
                    /* For character accuracy don't double up pixels in the case where inserting pixels would
                       destroy legibility. This leads to some flickery characters */
                    else if (dest_buf[bitmap_width_bytes_2]==bg_colour)
#else /*!FAVOUR_CHARACTER_ACCURACY */
                    /* Otherwise, just stick the pixel in and ignore the consequences. Makes some characters slightly
                       blocky but reduces flicker well. */
                    else
#endif /* FAVOUR_CHARACTER_ACCURACY */
                    {
                        dest_buf[bitmap_width_bytes] = fg_colour;
                    }
                }
                dest_buf++;
            }
#endif  /* FAST_FLICKER_FILTER */

            ret = OK;
        }
        else
        {
            /* Couldn't allocate bitmap buffer */
            ret = ERROR;
        }
    }
    else
    {
        text_bitmap->data = NULL;
        ret = OK;
    }
    return ret;
}


#endif /* TWOFIVESIX_COLOURS_USED */

static BITMAP_CACHE_STRUCT* IsCharInCache(USHORT search_char, const FONT_FORMAT *ff, BPP bpp)
{
    BITMAP_CACHE_STRUCT *bitmap_cache_ptr; 
    int hash_index;

    hash_index = CALC_HASH_INDEX(search_char);

    bitmap_cache_ptr = bitmap_cache[hash_index];

    while ( bitmap_cache_ptr != NULL )     
    {
        /* proceed through linked list */
        if ( (bitmap_cache_ptr->charCode == search_char) 
            && (bitmap_cache_ptr->fontSize==ff->point_size)
            && (bitmap_cache_ptr->bpp==bpp)
            )
        {
            break;
        }
        else
        {
            bitmap_cache_ptr = bitmap_cache_ptr->next;
        }
    }
    
    return(bitmap_cache_ptr); /* returns bitmap cache struct if search_char in cache, NULL otherwise */
}

void CacheChar(USHORT charCode, const FONT_FORMAT *ff, BPP bpp)
{
    size_t size_of_char_cache;
    int hash_index;
    BITMAP_CACHE_STRUCT *bitmap_cache_ptr, *prev_bitmap_cache_ptr, *cache_search_ptr;
    STATUS status = OK;
    UBYTE font_index;

    bitmap_cache_ptr = NULL;

    if ( ff->core_font->font_type == TYPE_FFS_FONT ) 
    {
        font_index      = ff->core_font->font_ptr.ffs_font->font_index;
    } else {
        font_index      = ff->core_font->font_ptr.ffs_ext_font->font_index;
    }

    size_of_char_cache = (size_t)sizeof(BITMAP_CACHE_STRUCT) + 
                         (size_t)(f_scaler[font_index]->height * 
                                  f_scaler[font_index]->rowBytes);
    
    /* 
    * If max size of cache is about to be exceeded then reduce cache until new character will fit.
    * Should only take 1 or 2 calls to ReduceCache()
    * Doesn't guarantee success of subsequent malloc - may free fragmented memory
    */
    while ((status == OK) && (size_of_char_cache + fCacheSize) > MAX_CACHE_SIZE)
    {
        status = ReduceCache();
    }
    
    while (status == OK)
    {
        bitmap_cache_ptr = CLIENT_MALLOC(size_of_char_cache);
        if (bitmap_cache_ptr != NULL)
        {
            fCacheSize += size_of_char_cache;
            break;
        }
        else
        {
            /* Reduce cache again if we fail to allocate memory */
            status = ReduceCache();
        }
    }

    if (bitmap_cache_ptr != NULL)
    {        
        bitmap_cache_ptr->charCode             = charCode;
        bitmap_cache_ptr->fontSize             = ff->point_size;
        bitmap_cache_ptr->xAdvanceWidth16Dot16 = f_scaler[font_index]->xAdvanceWidth16Dot16;
        bitmap_cache_ptr->width                = f_scaler[font_index]->width;
        bitmap_cache_ptr->height               = f_scaler[font_index]->height;
        bitmap_cache_ptr->rowBytes             = f_scaler[font_index]->rowBytes;
        bitmap_cache_ptr->fTop                 = f_scaler[font_index]->fTop26Dot6 >> 6;
        bitmap_cache_ptr->fLeft16Dot16         = f_scaler[font_index]->fLeft26Dot6 << 10;
        bitmap_cache_ptr->bpp                  = bpp;
        bitmap_cache_ptr->next                 = NULL;

        /* copy bitmap data */
        memcpy((char *)bitmap_cache_ptr + sizeof(BITMAP_CACHE_STRUCT), 
                f_scaler[font_index]->baseAddr, 
                (size_t)(f_scaler[font_index]->height * 
                         f_scaler[font_index]->rowBytes));

        hash_index = CALC_HASH_INDEX(charCode);        
        cache_search_ptr = bitmap_cache[hash_index];
        
        if (cache_search_ptr == NULL)
        {
            bitmap_cache[hash_index] = bitmap_cache_ptr;
        }
        else
        {
            while (cache_search_ptr != NULL)
            {
                /* proceed through to end of list */
                prev_bitmap_cache_ptr = cache_search_ptr;
                cache_search_ptr = cache_search_ptr->next;      
            }
            prev_bitmap_cache_ptr->next = bitmap_cache_ptr;
        }
    }
}


void ClearCache()
{
    UBYTE i = 0;
    BITMAP_CACHE_STRUCT *bitmap_cache_ptr, *next_bitmap_cache_ptr;
    
    for (;i<HASH_SIZE; ++i)
    {
        bitmap_cache_ptr = bitmap_cache[i];
    
        while ( bitmap_cache_ptr != NULL )     
        {
            /* proceed through linked list */
            next_bitmap_cache_ptr = bitmap_cache_ptr->next;
            CLIENT_FREE(bitmap_cache_ptr);
            bitmap_cache_ptr = next_bitmap_cache_ptr;
        }
        bitmap_cache[i] = NULL;
    }
    fCacheSize = 0;
}

/*******************************************************************************
 *
 *  Function Name : ReduceCache
 *  Description   : Reduce Cache by one entry
 *
 * Not amazingly clever..
 * Runs through cache array and removes one linked list head per call. Head of 
 * list is oldest in that list, but array is ordered by character code so this 
 * isn't propoer FIFO. This seems to work OK though.
 *
 *  Parameters    :
 *  Changes       : bitmap_cache, f_ReduceCachePos, fCacheSize
 *  Returns       : OK or ERROR if fCacheSize is 0
 *    
 ******************************************************************************/
STATUS ReduceCache()
{
    static UBYTE f_ReduceCachePos = 0;
    BITMAP_CACHE_STRUCT *free_cache_ptr;
    STATUS status = ERROR;

    if (fCacheSize != 0)
    {
        while (status != OK)
        {
            if (bitmap_cache[f_ReduceCachePos] != NULL)
            {
                fCacheSize -= sizeof(BITMAP_CACHE_STRUCT) + 
                              (bitmap_cache[f_ReduceCachePos]->height * 
                               bitmap_cache[f_ReduceCachePos]->rowBytes);
                free_cache_ptr = bitmap_cache[f_ReduceCachePos];
                bitmap_cache[f_ReduceCachePos] = bitmap_cache[f_ReduceCachePos]->next;
                CLIENT_FREE(free_cache_ptr);
                status = OK;
            }
            /* make sure we wrap around at the end of the array */
            f_ReduceCachePos = (f_ReduceCachePos + 1) % HASH_SIZE;
        }
    }
    return (status);
}

void SetFFSFontParams(const FONT_FORMAT *font_format)
{
    BOOLEAN newtransformation = FALSE;
    int errCode;

    UBYTE font_index;

    if ( font_format->core_font->font_type == TYPE_FFS_FONT ) 
    {
        font_index      = font_format->core_font->font_ptr.ffs_font->font_index;
    } else {
        font_index      = font_format->core_font->font_ptr.ffs_ext_font->font_index;
    }

    if (font_format->font_style == FONT_STYLE_BOLD) 
    {
        f_scaler[font_index]->font->StyleFunc = tsi_SHAPET_BOLD_GLYPH;
        f_scaler[font_index]->font->StyleMetricsFunc = tsi_SHAPET_BOLD_METRICS;
        f_scaler[font_index]->font->params[0] = 5L << 14; 
    }
    else
    {
        f_scaler[font_index]->font->StyleFunc = NULL;
        f_scaler[font_index]->font->StyleMetricsFunc = NULL;
        f_scaler[font_index]->font->params[0] = 0L;
    }
    if ((font_format->point_size != current_point_size) || (!last_ff) || (last_ff && (last_ff!=font_format)))
    {
        current_point_size = font_format->point_size;
        newtransformation = TRUE;
    }
    if ((font_format->scaling_factor != current_font_SF) || (!last_ff) || (last_ff && (last_ff!=font_format)))
    {
        current_font_SF = font_format->scaling_factor;
        newtransformation = TRUE;
    }
    
    last_ff = font_format;
    if ( font_format->core_font->font_type == TYPE_FFS_FONT )
    {
        last_ffs_font = (void *)font_format->core_font->font_ptr.ffs_font;
    } else {
        last_ffs_font = (void *)font_format->core_font->font_ptr.ffs_ext_font;
    }

    if (newtransformation)
    {
        T2K_TRANS_MATRIX trans;
        short height, width;
        
        switch(font_format->scaling_factor)
        {
            case(SCALE_1_1):
                width = height = current_point_size;
                break;

            case(SCALE_1_2):
                width = current_point_size << 1; /* twice the width */
                height = current_point_size;
                break;

            case(SCALE_2_1):
                width = current_point_size;
                height = current_point_size << 1; /* twice the height */
                break;          

            case(SCALE_2_2):
                width = height = current_point_size << 1;
                break;

            default:
                width = height = current_point_size;
                break;
        }
        trans.t00 = (long)width * 0x10000;
        trans.t01 = 0;
        trans.t10 = 0;
        trans.t11 = (long)height * 0x10000;

        /* Set the transformation */
        T2K_NewTransformation( f_scaler[font_index], true, 72, 72, &trans, true, &errCode );

        /* MStock 27th Aug 2002 
           CQ11628 - Add support for changing FontFusion font weight across the API 
           Change the weighting of the font (taken from t2k.h)  */
        if(font_format->core_font->font_ptr.ffs_ext_font->render_mode == FFS_EXT_RENDERMODE_HEAVY)
        {
           if ( T2K_GetNumAxes( f_scaler[font_index] ) == 1 ) 
           {
              T2K_SetCoordinate( f_scaler[font_index], 0, 0x10000*75/100 ); /* instead of default 0x10000/2 */
           }
        }
        
        
        if (f_scaler[font_index]->horizontalFontMetricsAreValid!=0)
        {
            /* There is no documentation in the font fusion release on this!
               Looks like the yDescender field is an offset of the maximum descender for this
               font relative to the base line, and is therefore negative. It is a 16 bit real
               formatted as 16.16 stroed in a 32 bit int. */
            /* Bitstream state descender offset should be yDescender/(yAscender+yDescender) */
            /* note that current_point_size here really means line spacing (which is not correct at the moment) */          
            /* CQ11539 Vertical alignment of characters using Font Fusion can be incorrect */
            fDescenderOffset = (USHORT)(-(f_scaler[font_index]->yDescender * current_point_size) / ((f_scaler[font_index]->yAscender) - (f_scaler[font_index]->yDescender)));
        }
        else
        {
            /* If the font metrics are invalid, assume 0. This will not produce a good 
               looking display but will also not cause things to crash! */
            /* don't assume zero! assume about 80% down the height of the font */
            /* CQ11539 Vertical alignment of characters using Font Fusion can be incorrect */
            fDescenderOffset = ((current_point_size * 80)/100);
        }
    }
}

STATUS DrawTextLineFFS( const UBYTE string[], const FONT_FORMAT *font_format,
                       BITMAP *text_bitmap)
{    
    STATUS status = ERROR;

    switch(text_bitmap->bits_per_pixel)
    {
        case BPP4:
            FFSTextOut16((UBYTE *)string, font_format, text_bitmap);
            status = OK;
            break;
        case BPP8:
            status = FFSTextOut256((UBYTE*)string, font_format, text_bitmap);
            break;
        case BPP1:
            /* not supported */
        case BPP2:
            /* not supported */
        default:
            break;
    }

    return(status); 
}
    

USHORT StringWidthFFS(const UBYTE *string, const FONT_FORMAT *font_format)
{
    long line_width_16Dot16=0;
    RenderTextLine((UBYTE *)string, FALSE, font_format->core_font->char_set == CHARSET_UNICODE, &line_width_16Dot16, font_format, BPP8);

    return((USHORT)(line_width_16Dot16 >> 16));
}


UBYTE CharWidthFFS(const UBYTE *ch, const FONT_FORMAT *font_format)
{   
    long line_width_16Dot16=0;

    RenderTextLine((UBYTE *)ch, TRUE, font_format->core_font->char_set == CHARSET_UNICODE, &line_width_16Dot16, font_format, BPP8);
    return((UBYTE)(line_width_16Dot16 >> 16));
}

void InitialiseFontFusion(void)
{
    /* Called from initgui.c at system startup */
    memset (bitmap_cache,0,sizeof(TAG)*HASH_SIZE);
}

#endif /* FONTFUSION_USED */






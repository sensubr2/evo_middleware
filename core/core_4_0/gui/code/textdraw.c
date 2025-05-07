/*****************************************************************************
*  Copyright (c) 1995  : DMV - DigiMedia Vision
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in DigiMedia Vision Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :    Phase One API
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
*  $Revision:   1.67  $$Author:   rameshbabup  $$Date:   Jul 19 2007 15:01:12  $
*
******************************************************************************/
/* ANSI includes */
#include <string.h> /* for strncpy */

/* General includes */
#include "type.h"
#include "ucos.h"

/* API includes */
#include "apitype.h"
#include "apigui.h"
#include "api_cmm.h"
#include "apixdbg.h"
#include "apiinit.h"

/* Intermodule includes */
#include "ffsif.h"
#include "scrnman.h"
#include "guiheap.h"
#include "coretask.h"
#include "coregui.h"
#include "core_cfg.h"
#include "coredbg.h"
#ifdef BORAZONEFONT_USED
#include "bzfontif.h"
#endif /*BORAZONEFONT_USED*/
#ifdef SINOTYPEFONT_USED
#include "sinfntif.h"
#endif /*SINOTYPEFONT_USED*/
#include "dvbstrng.h"

/* Intramodule includes */
#include "guicfg.h"
#include "osdobj.h"
#include "guipool.h"
#include "gui.h"

typedef struct
{
    ULONG r;
    ULONG g;
    ULONG b;
} OSDRGBCOLOUR_SHADOW;


#ifdef DOUBLEBYTE_CHARSET_USED
#define UNICODE_STR_LENGTH  1024
#if (defined(FONTFUSION_USED) || defined (BORAZONEFONT_USED) || defined (SINOTYPEFONT_USED) || defined (PANORAMA_FONT_USED))
static ULONG f_arr_unicodestring[UNICODE_STR_LENGTH/4];
static UBYTE *f_unicodestring = (UBYTE *)f_arr_unicodestring; /* made it as word aligned address */
#endif
#endif


#ifdef DOUBLEBYTE_CHARSET_USED
#define SIZE_OF_TEXTBUF (170)   /* enough chars for one line */
#else
#define SIZE_OF_TEXTBUF (80)   /* enough chars for one line */
#endif

/* Porting Implementation from DV3 to DV2 to support suffix and improve performance*/
#define SUFFIX_WIDTH (6)                      /* Maximum characters given to Suffix */
#define MAX_CHARS_APPEND (6)                      /* Maximum characters can be appended in place of suffix (Unicode) */
static FONT_FORMAT f_current_suffix_font;       /* Structure to store the font */
static USHORT f_suffix_width_fs = 0;        /* Suffix width */
static UBYTE f_suffix_buf[SUFFIX_WIDTH + 1];  /* suffix buffer */
/* Dv3 to DV2 */

/* these tables are used to convert from the DVB defined character sets to the font */
/* the font has 255 characters that combine the two supported character sets */

static const UBYTE dvbdef_lut[256] = {
    0x7F,0x7F,0x7F,0x7F,0x7F,0x7F,0x7F,0x7F,0x7F,0x7F,0x7F,0x7F,0x7F,0x7F,0x7F,0x7F,
    0x7F,0x7F,0x7F,0x7F,0x7F,0x7F,0x7F,0x7F,0x7F,0x7F,0x7F,0x7F,0x7F,0x7F,0x7F,0x7F,
    0x20,0x21,0x22,0x23,0x24,0x25,0x26,0x27,0x28,0x29,0x2A,0x2B,0x2C,0x2D,0x2E,0x2F,
    0x30,0x31,0x32,0x33,0x34,0x35,0x36,0x37,0x38,0x39,0x3A,0x3B,0x3C,0x3D,0x3E,0x3F,
    0x40,0x41,0x42,0x43,0x44,0x45,0x46,0x47,0x48,0x49,0x4A,0x4B,0x4C,0x4D,0x4E,0x4F,
    0x50,0x51,0x52,0x53,0x54,0x55,0x56,0x57,0x58,0x59,0x5A,0x5B,0x5C,0x5D,0x5E,0x5F,
    0x60,0x61,0x62,0x63,0x64,0x65,0x66,0x67,0x68,0x69,0x6A,0x6B,0x6C,0x6D,0x6E,0x6F,
    0x70,0x71,0x72,0x73,0x74,0x75,0x76,0x77,0x78,0x79,0x7A,0x7B,0x7C,0x7D,0x7E,0x7F,
    0x80,0x81,0x82,0x83,0x84,0x85,0x86,0x87,0x88,0x89,0x8A,0x8B,0x8C,0x8D,0x8E,0x8F,
    0x90,0x91,0x92,0x93,0x94,0x95,0x96,0x97,0x98,0x99,0x9A,0x9B,0x9C,0x9D,0x9E,0x7F,
    0xA0,0xA1,0xA2,0xA3,0x9F,0xA5,0x7F,0xA7,0xA4,0x27,0x22,0xAB,0x01,0x15,0x11,0x1F,
    0xB0,0xB1,0xB2,0xB3,0xB4,0xB0,0xB6,0xB7,0xB8,0x27,0x22,0xBB,0xBC,0xBD,0xBE,0xBF,
    0x7F,0x7F,0x7F,0x7F,0x7F,0x7F,0x7F,0x7F,0x7F,0x7F,0x7F,0x7F,0x7F,0x7F,0x7F,0x7F, /* no-space accents are ignored */
    0xAF,0xB9,0xAE,0xA9,0x03,0x05,0xAC,0xA6,0x7F,0x7F,0x7F,0x7F,0x09,0x19,0x0B,0x1B,
    0x00,0xC6,0x02,0xAA,0x04,0x7F,0x06,0x07,0x08,0xD8,0x0A,0xBA,0x0C,0x0D,0x0E,0x0F,
    0x10,0xE6,0x12,0x13,0x14,0xFD,0x16,0x17,0x18,0xF8,0x1A,0xDF,0x1C,0x1D,0x1E,0x7F }; /* SHY -> no char */

static const UBYTE dvb5_lut[256] = {
    0x7F,0x7F,0x7F,0x7F,0x7F,0x7F,0x7F,0x7F,0x7F,0x7F,0x7F,0x7F,0x7F,0x7F,0x7F,0x7F,
    0x7F,0x7F,0x7F,0x7F,0x7F,0x7F,0x7F,0x7F,0x7F,0x7F,0x7F,0x7F,0x7F,0x7F,0x7F,0x7F,
    0x20,0x21,0x22,0x23,0x24,0x25,0x26,0x27,0x28,0x29,0x2A,0x2B,0x2C,0x2D,0x2E,0x2F,
    0x30,0x31,0x32,0x33,0x34,0x35,0x36,0x37,0x38,0x39,0x3A,0x3B,0x3C,0x3D,0x3E,0x3F,
    0x40,0x41,0x42,0x43,0x44,0x45,0x46,0x47,0x48,0x49,0x4A,0x4B,0x4C,0x4D,0x4E,0x4F,
    0x50,0x51,0x52,0x53,0x54,0x55,0x56,0x57,0x58,0x59,0x5A,0x5B,0x5C,0x5D,0x5E,0x5F,
    0x60,0x61,0x62,0x63,0x64,0x65,0x66,0x67,0x68,0x69,0x6A,0x6B,0x6C,0x6D,0x6E,0x6F,
    0x70,0x71,0x72,0x73,0x74,0x75,0x76,0x77,0x78,0x79,0x7A,0x7B,0x7C,0x7D,0x7E,0x7F,
    0x80,0x81,0x82,0x83,0x84,0x85,0x86,0x87,0x88,0x89,0x8A,0x8B,0x8C,0x8D,0x8E,0x8F,
    0x90,0x91,0x92,0x93,0x94,0x95,0x96,0x97,0x98,0x99,0x9A,0x9B,0x9C,0x9D,0x9E,0x7F,
    0xA0,0xA1,0xA2,0xA3,0xA4,0xA5,0xA6,0xA7,0xA8,0xA9,0xAA,0xAB,0xAC,0x7F,0xAE,0xAF, /* SHY -> no char */
    0xB0,0xB1,0xB2,0xB3,0xB4,0xB0,0xB6,0xB7,0xB8,0xB9,0xBA,0xBB,0xBC,0xBD,0xBE,0xBF,
    0xC0,0xC1,0xC2,0xC3,0xC4,0xC5,0xC6,0xC7,0xC8,0xC9,0xCA,0xCB,0xCC,0xCD,0xCE,0xCF,
    0xD0,0xD1,0xD2,0xD3,0xD4,0xD5,0xD6,0xD7,0xD8,0xD9,0xDA,0xDB,0xDC,0xDD,0xDE,0xDF,
    0xE0,0xE1,0xE2,0xE3,0xE4,0xE5,0xE6,0xE7,0xE8,0xE9,0xEA,0xEB,0xEC,0xED,0xEE,0xEF,
    0xF0,0xF1,0xF2,0xF3,0xF4,0xF5,0xF6,0xF7,0xF8,0xF9,0xFA,0xFB,0xFC,0xFD,0xFE,0xFF };

/* Text Drawing - textdraw.c  */
#ifdef BORAZONEFONT_USED
static const UBYTE maska[8] ={0x01,0x02,0x04,0x08,0x10,0x20,0x40,0x80};
#endif    /*BORAZONEFONT_USED*/

/* Function Prototypes for local functions */
#ifdef OLD_FONT_DEF_USED
static STATUS DrawMultiText(TAG area, USHORT x, USHORT y, USHORT h, USHORT w, const TEXTFORMAT *t_f, USHORT lm, USHORT rm, USHORT tm, USHORT bm, const UBYTE *s);
#endif
static STATUS DrawMultiTextFont(TAG area, USHORT x, USHORT y, USHORT height, USHORT width, const FONT_FORMAT *f_format, USHORT lm, USHORT rm, USHORT tm, USHORT bm, const UBYTE *string);
static STATUS WordFit(UBYTE **t_in, UBYTE *t_out, USHORT len, USHORT width, const FONT_FORMAT *font_format, const UBYTE *c2f_lut);
static UBYTE CharWidth(const UBYTE *ch, const FONT_FORMAT *font_format, const UBYTE *c2f_lut);
static BOOLEAN IsNullString(const UBYTE *str, BOOLEAN unicode);

#ifdef BORAZONEFONT_USED
STATUS DrawTextLineBorazone( const UBYTE string[], const FONT_FORMAT *font_format, BITMAP *text_bitmap);
static STATUS BorazoneTextOut16(const UBYTE *string, LONG total_width, const FONT_FORMAT *font_format, UBYTE numchars, BITMAP *text_bitmap);
static STATUS BorazoneTextOut256(const UBYTE *string, LONG total_width, const FONT_FORMAT *font_format, UBYTE numchars, BITMAP *text_bitmap);
#endif	/*BORAZONEFONT_USED*/

#ifdef SINOTYPEFONT_USED
STATUS DrawTextLineSinoFont( const UBYTE string[], const FONT_FORMAT *font_format, BITMAP *text_bitmap);
STATUS SinoFontTextOut16(const UBYTE *string, LONG total_width, const FONT_FORMAT *font_format, UBYTE TotalNumberOfChars, BITMAP *text_bitmap);
STATUS SinoFontTextOut256(const UBYTE *string, LONG total_width, const FONT_FORMAT *font_format, UBYTE TotalNumberOfChars, BITMAP *text_bitmap);
#endif	/*SINOTYPEFONT_USED*/

#ifdef DOUBLEBYTE_CHARSET_USED
/* Double-byte character set support: */
static STATUS WordFitDB(UBYTE **pt_in, UBYTE *t_out, USHORT len, USHORT width, const FONT_FORMAT *font_format);
static USHORT SuffixFitDB(const FONT_FORMAT *font_format, const UBYTE *psuffix);
static STATUS WordFitDBWithSuffix(const UBYTE *pt_in, UBYTE *t_out, USHORT len, USHORT width, const FONT_FORMAT *font_format, const UBYTE *c2f_lut, const UBYTE *psuffix);
#ifdef PANORAMA_FONT_USED
static STATUS PanoramaWordFitDBWithSuffix(const UBYTE *string, UBYTE *t_out, USHORT len, USHORT fit_width, const FONT_FORMAT *font_format, const UBYTE *psuffix);
#endif
#endif

#ifdef PANORAMA_FONT_USED
/* panormif.c */
extern	STATUS PANORAMA_RegisterFont(CORE_FONT *font);		/* Register the Panorama Font*/
extern STATUS PANORAMA_UnregisterFont(CORE_FONT *font);	/*	UnRegister Panorama Font */
extern STATUS PANORAMA_GetStringWidth( UBYTE *string,  /*  Get the width of the string to be rendered*/
						const FONT_FORMAT  *format,
						USHORT             *width);
extern STATUS PANORAMA_GetCharWidth(const UBYTE  *uni_char, /* Get the width of the character */
						const FONT_FORMAT *format,
						UBYTE             *width );
extern int PANORAMA_RenderText ( UBYTE     string[],       /* Render using Panorama font Engine */
						const FONT_FORMAT *font,
						BITMAP            *text_bitmap );
#endif /* PANORAMA_FONT_USED */
static STATUS RenderTextBitmap( const UBYTE *text_buf, const FONT_FORMAT *f_format,
                               const UBYTE *c2f_lut, BOOLEAN *emphasis_on, BITMAP *text_bitmap);
static STATUS PrepareTextString(const UBYTE **string, const UBYTE **c2f_lut, const FONT_FORMAT *f_format);

static STATUS WordFitWithSuffix(const UBYTE *pt_in, UBYTE *t_out, USHORT len, USHORT width, const FONT_FORMAT *font_format, const UBYTE *c2f_lut, const UBYTE *psuffix);
static USHORT SuffixFit(const FONT_FORMAT *font_format, const UBYTE *c2f_lut, const UBYTE *psuffix);
static STATUS CheckNullString(UBYTE* string, FONT_FORMAT *ff);
/* API Functions */

/* API Draw Text                                                                                */
/* Uses multi-line text drawing                                                                 */
/* can be called from within the core eg fingerprinting and subtitles */
STATUS GuiDrawText(TAG area_tag, USHORT x, USHORT y, USHORT width, USHORT height, const UBYTE string[], const TEXTFORMAT *format)
{
    static CORE_FONT core_font;
    static FONT_FORMAT font_format;

    core_font.font_type = TYPE_BM_FONT;
    core_font.font_ptr.bm_font = (BM_FONT *)format->font; /* FONT and BM_FONT are identical */

    /* map the old TEXTFORMAT to the new FONT_FORMAT */
    font_format.core_font = &core_font;
    font_format.point_size = 0; /* not use for BM_FONT */
    font_format.font_style = FONT_STYLE_ANY;
    font_format.line_spacing = format->line_spacing;
    font_format.scaling_factor = (UBYTE)(format->text_size); /* 1:1 mapping of enum SF to #define'd SCALE_x_y */
    font_format.justification = (UBYTE)(format->justification); /* 1:1 mapping of enum JFY to #define'd JUSTIFICATION_x_y */
    font_format.bg_colour = format->colour_bg;
    font_format.fg_colour = format->colour_fg;
    font_format.emphasis_bg = format->emphasis_bg;
    font_format.emphasis_fg = format->emphasis_fg;

    return(DrawMultiTextFont(area_tag, x, y, height, width, &font_format, 0, 0, 0, 0, string));
}

STATUS APIDrawTextFont(TAG area_tag, USHORT x, USHORT y, USHORT width, USHORT height, const UBYTE string[], const FONT_FORMAT *format)
{
    STATUS  status = ERROR;
    USHORT  area_width, area_height;

    /* Validate parameters */
    if ((width > 0) && (height > 0) && (string))
    {
        /* Check text will fit in area */
        status = GetAreaSize(area_tag, &area_width, &area_height);

        if((status == OK)&&
           ((x + width) <= area_width)&&
           ((y + height) <= area_height))
        {
            /* Text fits in area */
            status = DrawMultiTextFont(area_tag, x, y, height, width, format, 0, 0, 0, 0, string);
        }
        else
        {
            status = ERROR;
        }
    }

    return(status);
}


STATUS APIRegisterFont(CORE_FONT *font)
{
    STATUS status=ERROR;

    switch(font->font_type)
    {
        case TYPE_BM_FONT:
        case TYPE_DOUBLE_BYTE_BM_FONT:
            status = OK;
            break;
#ifdef FONTFUSION_USED
        case TYPE_FFS_EXT_FONT:
        case TYPE_FFS_FONT:
            status = RegisterFontFFS(font);
            break;
#endif  /*FONTFUSION_USED*/
#ifdef  SINOTYPEFONT_USED
        case TYPE_SINOTYPE_FONT:
            if ( ( font->font_ptr.sino_type_font->sino_type= (void *)RegisterSinofont ( font ) )!= NULL )
            {
                status = OK;
            }
            break;
#endif  /*SINOTYPEFONT_USED*/
#ifdef    BORAZONEFONT_USED
        case TYPE_BORAZONEFONT:
            status = bz_load_font(font);
            break;
#endif    /*BORAZONEFONT_USED*/
#ifdef PANORAMA_FONT_USED
        case TYPE_PANORAMA_FONT:
            status = PANORAMA_RegisterFont(font);
            break;
#endif /* PANORAMA_FONT_USED */
        default:
            break;
    }

    return(status);
}

STATUS APIUnregisterFont(CORE_FONT *font)
{
    STATUS status=ERROR;

    switch(font->font_type)
    {
        case TYPE_BM_FONT:
        case TYPE_DOUBLE_BYTE_BM_FONT:
            status = OK;
            break;
#ifdef FONTFUSION_USED
        case TYPE_FFS_EXT_FONT:
        case TYPE_FFS_FONT:
            status = UnregisterFontFFS(font);
            break;
#endif  /*FONTFUSION_USED*/
#ifdef  SINOTYPEFONT_USED
        case TYPE_SINOTYPE_FONT:
            status = UnregisterSinofont ( font );
            break;
#endif  /*SINOTYPEFONT_USED*/
#ifdef    BORAZONEFONT_USED
        case TYPE_BORAZONEFONT:
            status = bz_unload_font(font);
            break;
#endif    /*BORAZONEFONT_USED*/

#ifdef PANORAMA_FONT_USED
        case TYPE_PANORAMA_FONT:
            status = PANORAMA_UnregisterFont(font);
            break;
#endif /* PANORAMA_FONT_USED */
        default:
            break;
    }

    return(status);
}


#ifdef OLD_FONT_DEF_USED
STATUS APIDrawText(TAG area_tag, USHORT x, USHORT y, USHORT width, USHORT height, const UBYTE string[], const TEXTFORMAT *format)
{
    STATUS  status = ERROR;
    USHORT  area_width, area_height;

    /* Validate parameters */
    if((width > 0)&&
       (height > 0)&&
       (string))
    {
        /* Check text will fit in area */
        status = GetAreaSize(area_tag, &area_width, &area_height);

        if((status == OK)&&
           ((x + width) <= area_width)&&
           ((y + height) <= area_height))
        {
            /* Text fits in area */
            status = DrawMultiText(area_tag, x, y, height, width, format, 0, 0, 0, 0, string);
        }
        else
        {
            status = ERROR;
        }
    }

    return(status);
}
#endif /* OLD_FONT_DEF_USED */

/* Local Functions   */

/* Draw Multi Text Obj                                                                          */
/* Extracts object co-ordinates for use with gen. purpose function.                             */
/* Prototype                                                                                    */
/* STATUS DrawMultiTextObj(TAG obj, USHORT x_off, USHORT y_off, TEXTFORMAT *format, UBYTE *string); */
/* Parameters                                                                                   */
/* � obj : used for area, x, y co-  ordinates                                                   */
/* � format                                                                                     */
/* � string                                                                                     */
/* Return                                                                                       */
/* � OK                                                                                         */
/* � WRONG_OBJECT_TYPE                                                                          */
/* � AREA_HAS_NO_MEMORY                                                                         */
#ifdef OLD_FONT_DEF_USED
STATUS DrawMultiTextObj(TAG tag, const TEXTFORMAT *format, USHORT lm, USHORT rm, USHORT tm, USHORT bm, const UBYTE *string)
{
    OSDOBJ *o;

    if((o = LocateTagMemory(tag, OBJECT)) == NULL)
    {
        return(ERROR);
    }

    return(DrawMultiText(o->area, o->x, o->y, o->height, o->width, format, lm, rm, tm, bm, string, NULL));
}

/* Draw Multi Text                                                                              */
/* Is responsible for breaking down multi-line text                                             */
/* into separate strings for single line drawing. Word fitting will be used.                    */
/* Uses x, y, justification and margins to determine co-ordinates to locate at.                 */
/* Prototype                                                                                    */
/* STATUS DrawMultiText(TAG area, USHORT x, USHORT y, USHORT height,                            */
/*            USHORT width, TEXTFORMAT *format, UBYTE *string);                                 */
/* Parameters                                                                                   */
/* � area : the area to be drawn on.                                                            */
/* � x, y : start co-ordinates.                                                                 */
/* � height, width : x, y constraints for text                                                  */
/* � format : used here for margins and line spacing.                                           */
/* � string : the string to be drawn.                                                           */
/* Return                                                                                       */

static STATUS DrawMultiText(TAG area, USHORT x, USHORT y, USHORT height, USHORT width, const TEXTFORMAT *t_format,
                                    USHORT lm, USHORT rm, USHORT tm, USHORT bm, const UBYTE *string)
{
    CORE_FONT core_font;
    FONT_FORMAT font_format;

    core_font.font_type = TYPE_BM_FONT;
    core_font.font_ptr.bm_font = (BM_FONT *)t_format->font; /* FONT and BM_FONT are identical */

    /* map the old TEXTFORMAT to the new FONT_FORMAT */
    font_format.core_font = &core_font;
    font_format.point_size = 0; /* not use for BM_FONT */
    font_format.font_style = FONT_STYLE_ANY;
    font_format.line_spacing = t_format->line_spacing;
    font_format.scaling_factor = (UBYTE)(t_format->text_size); /* 1:1 mapping of enum SF to #define'd SCALE_x_y */
    font_format.justification = (UBYTE)(t_format->justification); /* 1:1 mapping of enum JFY to #define'd JUSTIFICATION_x_y */
    font_format.bg_colour = t_format->colour_bg;
    font_format.fg_colour = t_format->colour_fg;
    font_format.emphasis_bg = t_format->emphasis_bg;
    font_format.emphasis_fg = t_format->emphasis_fg;

    return(DrawMultiTextFont(area, x, y, height, width, &font_format, lm, rm, tm, bm, string));
}
#endif

#ifdef CORE_WORD_WRAP_USED
/* Word Fit (Single Byte Text)                                                                  */
/* Takes a string and will extract enough characters to word fill the width specified.          */
/*  Word gaps are determined by space, soft-hyphen and DVB CR.                                  */
/*  Destination will be NULL terminated within space allocated.                                 */
/*  Source string pointer will be left at next char to be output                                */
/* Prototype                                                                                    */
/* STATUS WordFit(UBYTE *t_in, UBYTE *t_out, USHORT len, USHORT width, CORE_FONT *font);        */
/* Parameters                                                                                   */
/* � t_in : the string to read from                                                             */
/* � t_out : the string to copy chars to.                                                       */
/* � len : the max. number of chars that can be copied                                          */
/* � width  : the width the string must fit into.                                               */
/* � font : the font to be used.                                                                */
/* Return                                                                                       */
/* � OK                                                                                         */
/* � DEST_TOO_SHORT                                                                             */
/* � NO_WORD_BREAKS     no chars copied                                                         */

/* implementation so far does not cover */
/* soft hyphen */
/* DVB CR */

static STATUS WordFit(UBYTE **pt_in, UBYTE *t_out, USHORT len, USHORT width, const FONT_FORMAT *font_format, const UBYTE *c2f_lut)
{
    UBYTE *t_in;
    UBYTE soft_hyphen_char;
    UBYTE hyphen = '-';
    USHORT hyphen_width;

    USHORT total_width;
    UBYTE char_width;
    USHORT bytes_read;
    USHORT end_count;  /* used to store a reference point before searching for word breaks to enable the ability to return if no breaks found */

    bytes_read = 0;
    total_width = 0;

    t_in = *pt_in;

    while((bytes_read<len-1)&&(*t_in)&&(*t_in != DVB_NEW_LINE_SB)) /* copy characters until full width is used */
    {
        if(total_width + (char_width = CharWidth(t_in, font_format, c2f_lut)) > width)
        {
            break;
        }
        else
        {
            total_width += char_width;
        }
        *(t_out++) = *(t_in++);
        bytes_read++;
    }
    /*   there are four exit routes from this loop */
    /*   reached end of string *tin = NULL  - return OK */
    /*   run out of width for more characters - find best word break return error */
    /*   run out of character space in output string (this should never happen, but null terminate and return an error */
    /*   hit a DVB CR.  this is the line break so return error */
    if(!*t_in)
    {
        *t_out = (UBYTE)'\0';
        return(OK);
    }
    else if(bytes_read == len-1)
    {
        *t_out = (UBYTE)'\0';
        return(NOT_OK);
    }
    else if(*t_in == DVB_NEW_LINE_SB)
    {
        *pt_in += bytes_read+1;  /* point back to the next char after the CR */
        *t_out = (UBYTE)'\0';
        return(NOT_OK);
    }
    else  /* do the word wrap */
    {
        t_out--; /* point back to last char writen */
        end_count = bytes_read;

        if(c2f_lut == dvbdef_lut)  /* determine the representation of a soft hyphen */
        {
            soft_hyphen_char = 0xFF;
        }
        else if(c2f_lut == dvb5_lut)
        {
            soft_hyphen_char = 0xAD;
        }
        else
        {
            soft_hyphen_char = 0x00;
        }
        hyphen_width = CharWidth(&hyphen, font_format, c2f_lut);

        while(TRUE)
        {
            /* work back to the previous word break */

            if(*t_out == (UBYTE)' ')
            {
                *t_out = (UBYTE)'\0';  /* NULL terminate on top of space */
                *pt_in += bytes_read;
                return(NOT_OK);  /* this is an error because not all chars were used up */
            }
            if(*t_out == (UBYTE)'-')
            {
                *(t_out+1) = (UBYTE)'\0';  /* NULL terminate after hyphen */
                *pt_in += bytes_read;
                return(NOT_OK);  /* this is an error because not all chars were used up */
            }
            if(*t_out == soft_hyphen_char)
            {
               if(total_width + hyphen_width <= width)  /* there is space for a real hyphen */
               {
                   *t_out = hyphen;       /* insert a real hyphen */
                   *(t_out+1) = (UBYTE)'\0';  /* NULL terminate after hyphen */
                    *pt_in += bytes_read;
                   return(NOT_OK);
               }
            }

            total_width -= CharWidth(t_out, font_format, c2f_lut);
            t_out--;
            t_in--;
            if(bytes_read == 0)  /* null terminate at end point */
            {
                *(t_out + end_count+2) = '\0';
                *pt_in += end_count;
                return(NOT_OK);  /* no word breaks */
            }
            else
            {
                bytes_read--;
            }
        }
    }
}
#else /* CORE_WORD_WRAP_USED */
static STATUS WordFit(UBYTE **pt_in, UBYTE *t_out, USHORT len, USHORT width, const FONT_FORMAT *font_format, const UBYTE *c2f_lut)
{
    UBYTE *t_in;
    USHORT bytes_read=0;
    USHORT total_width=0;
    UBYTE char_width=0;

    t_in = *pt_in;

    while((bytes_read<len)&&(*t_in)&&(*t_in != DVB_NEW_LINE_SB)) /* copy characters until full width is used */
    {
        if(total_width + (char_width = CharWidth(t_in, font_format, c2f_lut)) > width)
        {
            break;
        }
        else
        {
            total_width += char_width;
        }
        *(t_out++) = *(t_in++);
        bytes_read++;
    }
    /* there are three exit routes from this loop */
    /*   reached end of string *tin = NULL  - return OK */
    /*   not enough space to render the complete string */
    /*   run out of character space in output string (this should never happen, but null terminate and return an error */
    /*   hit a DVB CR.  this is the line break so return error */
    if(!*t_in)
    {
        *t_out = (UBYTE)'\0';
        return(OK);
    }
    else if(*t_in == DVB_NEW_LINE_SB)
    {
        *pt_in += bytes_read+1;  /* point back to the next char after the CR */
        *t_out = (UBYTE)'\0';
        return(NOT_OK);
    }
    else if ((total_width + char_width) > width)
    {
        /* don't draw further than we have space, but don't wrap either... */
        *t_out = (UBYTE)'\0';
        return (OK);
    }
    else if(bytes_read == len)
    {
        *t_out = (UBYTE)'\0';
        return(NOT_OK);
    }

    return (ERROR);
}
#endif /*CORE_WORD_WRAP_USED */


STATUS APIStringFontWidth(const UBYTE *string, const FONT_FORMAT *format, USHORT *width)
{
    const UBYTE *c2f_lut;
    STATUS status = OK;

    if (!format || !format->core_font)
    {
        status = ERROR;
    }
    else
    {
        switch(format->core_font->font_type)
        {
            case TYPE_BM_FONT:
                    if(*string == DVB_LATIN5_PRE) /* DVB table 5 */
                    {
                        c2f_lut = dvb5_lut;
                        string++; /* move string on a byte so as not to output the 0x05 char */
                    }
                    else if(*string == DVB_UNICODE_PRE) /* DVB unicode table */
                    {
                        c2f_lut = dvbdef_lut;
                        ++string;
                    }
                    else if((*string >= 0x20) && (*string != NDS_REVERSED_HEBREW)) /* DVB default table */
                    {
                        c2f_lut = dvbdef_lut;
                    }
                    else /* unsupported character table use direct map of character code to font. */
                    {
                        c2f_lut = NULL;
                        ++string;
                    }

                    *width = StringWidthBm(string, format, c2f_lut); /* FONT and BM_FONT are identical */
                break;
#ifdef DOUBLEBYTE_CHARSET_USED
            case TYPE_DOUBLE_BYTE_BM_FONT:
                    if(*string == DVB_UNICODE_PRE) /* DVB unicode table */
                    {
                        ++string;
                    }
                    *width = StringWidthDBBm(string, format);
                break;
#endif
#ifdef FONTFUSION_USED
            case TYPE_FFS_EXT_FONT:
            case TYPE_FFS_FONT:
                    SetFFSFontParams(format); /* update FontFusion with new f_format details */
#ifdef DOUBLEBYTE_CHARSET_USED
                    if (format->core_font->char_set == CHARSET_UNICODE)
                    {
                        USHORT str_length;
                        APIStrLen(string, &str_length);

                        memset(f_unicodestring, 0, UNICODE_STR_LENGTH);

                        if (*string != DVB_UNICODE_PRE)
                        {
                            memcpy(f_unicodestring, &(string[0]), str_length);
                            ANSIToUnicode(f_unicodestring, UNICODE_STR_LENGTH);
                        }
                        else
                        {
                            memcpy(f_unicodestring, &(string[1]), str_length - 1);
                        }

                        *width = StringWidthFFS(f_unicodestring, format);
                    }
                    else
                    {
                        *width = StringWidthFFS(string, format);
                    }
#else
                    *width = StringWidthFFS(string, format);
#endif
                break;
#endif  /*FONTFUSION_USED*/
#ifdef  SINOTYPEFONT_USED
        case TYPE_SINOTYPE_FONT:
#ifdef DOUBLEBYTE_CHARSET_USED
            if (format->core_font->char_set == CHARSET_UNICODE)
            {
                USHORT str_length, FontHeight;
                APIStrLen(string, &str_length);

                memset(f_unicodestring, 0, UNICODE_STR_LENGTH);

                if (*string != DVB_UNICODE_PRE)
                {
                    memcpy(f_unicodestring, &(string[0]), str_length);
                    ANSIToUnicode(f_unicodestring, UNICODE_STR_LENGTH);
                }
                else
                {
                    memcpy(f_unicodestring, &(string[1]), str_length - 1);
                }

                StringWidthSinoFont(width,
                                                    &FontHeight,
                                                    (const UBYTE *)f_unicodestring,
                                                    format );
            }
            else
            {
                USHORT   FontHeight;
                StringWidthSinoFont(width, &FontHeight, (const UBYTE *)string, format);
            }
#else
            {
                USHORT    FontHeight;
                StringWidthSinoFont(width, &FontHeight, (const UBYTE *) string, format);
            }
#endif  /*DOUBLEBYTE_CHARSET_USED*/
        break;
#endif  /*SINOTYPEFONT_USED*/
#ifdef BORAZONEFONT_USED
            case TYPE_BORAZONEFONT:
#ifdef    DOUBLEBYTE_CHARSET_USED
                if (format->core_font->char_set == CHARSET_UNICODE)
                {
                    USHORT str_length;
                    APIStrLen(string, &str_length);

                    memset(f_unicodestring, 0, UNICODE_STR_LENGTH);

                    if (*string != DVB_UNICODE_PRE)
                    {
                        memcpy(f_unicodestring, &(string[0]), str_length);
                        ANSIToUnicode(f_unicodestring, UNICODE_STR_LENGTH);
                    }
                    else
                    {
                        memcpy(f_unicodestring, &(string[1]), str_length - 1);
                    }

                    if ( format->point_size == 20 )
                        *width = bz_get_string_width( BZ_TV_DOTUM20_FONT_INDEX, f_unicodestring );
                    else if ( format->point_size == 24 )
                        *width = bz_get_string_width( BZ_TV_DOTUM24_FONT_INDEX, f_unicodestring );
                }
#endif    /*DOUBLEBYTE_CHARSET_USED*/
                break;
#endif    /*BORAZONEFONT_USED*/
#ifdef PANORAMA_FONT_USED
            case TYPE_PANORAMA_FONT:
#ifdef DOUBLEBYTE_CHARSET_USED
	            if (format->core_font->char_set == CHARSET_UNICODE)
	            {
					USHORT str_length;
					APIStrLen(string, &str_length);

					memset(f_unicodestring, 0, UNICODE_STR_LENGTH);

					if (*string != DVB_UNICODE_PRE)
					{
						memcpy(f_unicodestring, &(string[0]), str_length);
						ANSIToUnicode(f_unicodestring, UNICODE_STR_LENGTH);
					}
					else
					{
						memcpy(f_unicodestring, &(string[1]), str_length - 1);
					}

			        status = PANORAMA_GetStringWidth(f_unicodestring, format, width);
	            }
	            else
	            {
					status = PANORAMA_GetStringWidth((UBYTE *)string, format, width);
	            }
#else
				{
					status = PANORAMA_GetStringWidth((UBYTE *)string, format, width);
				}
#endif /* DOUBLEBYTE_CHARSET_USED */
                break;
#endif /* PANORAMA_FONT_USED */

            default:
                    status = ERROR;
                break;
        }
    }

    return(status);
}

#ifdef OLD_FONT_DEF_USED
STATUS APIStringWidth(UBYTE string[], const FONT *font, USHORT *width)
{
    const UBYTE *c2f_lut;
    CORE_FONT core_font;
    FONT_FORMAT font_format;

    if(*string == DVB_LATIN5_PRE) /* DVB table 5 */
    {
        c2f_lut = dvb5_lut;
        string++; /* move string on a byte so as not to output the 0x05 char */
    }
    else if(*string >= 0x20) /* DVB default table */
    {
        c2f_lut = dvbdef_lut;
    }
    else /* unsupported character table use direct map of character code to font.*/
    {
        c2f_lut = NULL;
        string++;
    }

    /* create a temporary core_font and font_format */
    core_font.font_type = TYPE_BM_FONT;
    core_font.font_ptr.bm_font = (BM_FONT *)font; /* FONT and BM_FONT are identical */

    /* map the old TEXTFORMAT to the new FONT_FORMAT */
    font_format.core_font = &core_font;
    font_format.point_size = 0; /* not used for BM_FONT */
    font_format.font_style = FONT_STYLE_ANY;
    font_format.scaling_factor = SCALE_1_1;

    *width =  StringWidthBm((const UBYTE *)string, &font_format, c2f_lut);
    return(OK);
}
#endif /* OLD_FONT_DEF_USED */



/* Char Width                                                                                    */
/* Calculates the width of the specified character                                              */
/* Prototype                                                                                    */
/* UBYTE CharWidth(UBYTE *ch, CORE_FONT *core_font);                                            */
/* Parameters                                                                                   */
/* � ch                                                                                         */
/* � font                                                                                       */
/* Return                                                                                       */
/* � width                                                                                      */
static UBYTE CharWidth(const UBYTE *ch, const FONT_FORMAT *font_format, const UBYTE *c2f_lut)
{
    UBYTE ret;
#ifdef BORAZONEFONT_USED
    USHORT        code;
    Font_Char_Metrics    *fontcharmatrics;
#endif    /*BORAZONEFONT_USED*/

    switch(font_format->core_font->font_type)
    {
        case TYPE_BM_FONT:
            ret = CharWidthBm(ch, font_format, c2f_lut);
            break;
#ifdef DOUBLEBYTE_CHARSET_USED
        case TYPE_DOUBLE_BYTE_BM_FONT:
            ret = CharWidthDBBm(ch, font_format);
            break;
#endif
#ifdef FONTFUSION_USED
        case TYPE_FFS_EXT_FONT:
        case TYPE_FFS_FONT:
            ret = CharWidthFFS(ch, font_format);
            break;
#endif  /*FONTFUSION_USED*/
#ifdef  SINOTYPEFONT_USED
     case TYPE_SINOTYPE_FONT:
        ret = CharWidthSinofont ( ch, font_format );
        break;
#endif  /*SINOTYPEFONT_USED*/
#ifdef BORAZONEFONT_USED
        case TYPE_BORAZONEFONT:
            ret = 0;
            code= ( ( ch [ 0 ] << 8)  |(ch [ 1 ] ));

            if ( font_format->point_size == 20 )
                fontcharmatrics = bz_get_font_data( BZ_TV_DOTUM20_FONT_INDEX, code );
            else if ( font_format->point_size == 24 )
                fontcharmatrics = bz_get_font_data( BZ_TV_DOTUM24_FONT_INDEX, code );

            if ( fontcharmatrics != NULL )
            {
                ret = fontcharmatrics->advance;
            }
            break;
#endif    /*BORAZONEFONT_USED*/
#ifdef PANORAMA_FONT_USED
        case TYPE_PANORAMA_FONT:
			 PANORAMA_GetCharWidth(ch, font_format, &ret);
            break;
#endif /* PANORAMA_FONT_USED */
        default:
            ret = 0;
            break;
    }
    return(ret);
}


/* Draw Multi Text Font Obj                                                                          */
/* Extracts object co-ordinates for use with gen. purpose function.                             */
/* Prototype                                                                                    */
/* STATUS DrawMultiTextFontObj(TAG obj, USHORT x_off, USHORT y_off, FONT_FORMAT *format, UBYTE *string); */
/* Parameters                                                                                   */
/* � obj : used for area, x, y co-  ordinates                                                   */
/* � format                                                                                     */
/* � string                                                                                     */
/* Return                                                                                       */
/* � OK                                                                                         */
/* � WRONG_OBJECT_TYPE                                                                          */
/* � AREA_HAS_NO_MEMORY                                                                         */
STATUS DrawMultiTextFontObj(TAG tag, const FONT_FORMAT *format, USHORT lm, USHORT rm, USHORT tm, USHORT bm, const UBYTE *string)
{
    OSDOBJ *o;

    if((o = LocateTagMemory(tag, OBJECT)) == NULL)
    {
        return(ERROR);
    }

    return(DrawMultiTextFont(o->area, o->x, o->y, o->height, o->width, format, lm, rm, tm, bm, string));
}

/* *******************************************************************

  Text output bitmap post-processing : DROP SHADOW effect

******************************************************************* */

/*******************************************************************************
 *
 *  Function Name : GetPixel16
 *  Description   : Get a given pixel in a 16 color bitmap data field.
 *  Parameters    : bitmap_data        Pointer to bitmap data field.
 *                  : offset            Pixel offset to query.
 *  Returns       : color value of given pixel
 *
 ******************************************************************************/
static UBYTE GetPixel16( UBYTE *bitmap_data, int offset )
{
    UBYTE    pixel = bitmap_data[ offset/2 ];
    if ( ( offset & 1 ) == 0 )
    {
        pixel>>=4;
    }
    pixel&=0x0F;
    return pixel;
}

/*******************************************************************************
 *
 *  Function Name : SetPixel16
 *  Description   : Set a given pixel in a 16 color bitmap data field.
 *  Parameters    : bitmap_data        Pointer to bitmap data field.
 *                  : offset            Pixel offset to set.
 *                  : pixel            Color value to set.
 *  Returns       : nothing.
 *
 ******************************************************************************/
static void SetPixel16( UBYTE *bitmap_data, int offset, UBYTE pixel )
{
    pixel&=0x0F;
    if ( offset & 1 )
    {
        bitmap_data[ offset / 2 ] &= 0x0F0;
        bitmap_data[ offset / 2 ] |= pixel;
    } else {
        pixel<<=4;
        bitmap_data[ offset / 2 ] &= 0x00F;
        bitmap_data[ offset / 2 ] |= pixel;
    }
}

/*******************************************************************************
 *
 *  Function Name : DropShadowEffectPass16
 *  Description   : Scan given bitmap, performing a single pixel shadow effect
 *                  : using the given color.
 *  Parameters    : bitmap            Target bitmap to post-process.
 *                  : back_color        Active background color.
 *                  : shadow_color    Color to use for shadow effect.
 *  Returns       : nothing.
 *
 ******************************************************************************/

static void DropShadowEffectPass16( BITMAP *bitmap, UBYTE back_color, UBYTE shadow_color )
{
    UBYTE    *ptr    =    (UBYTE *)&(bitmap->data[ (bitmap->height-1) * (bitmap->width/2) ]);
    int x, y, ex;

    ex = bitmap->width - 1;

    for ( y = 0; y < bitmap->height; y++ )
    {
        for ( x = ex; x>=0; x-- )
        {
            if ( GetPixel16( ptr, x ) != back_color )
            {
                if ( x != ex )
                {
                    if ( GetPixel16( ptr, x+1 ) == back_color )
                    {
                        SetPixel16( ptr, x+1, shadow_color );
                    }
                }
                if ( y != 0 )
                {
                    if ( x != ex )
                    {
                        if ( GetPixel16( ptr, x+bitmap->width+1 ) == back_color )
                        {
                            SetPixel16( ptr, x+bitmap->width+1, shadow_color );
                        }
                    }
                    if ( GetPixel16( ptr, x+bitmap->width ) == back_color )
                    {
                        SetPixel16( ptr, x+bitmap->width, shadow_color );
                    }
                }
            }
        }
        ptr-=(bitmap->width/2);
    }
    /* BEWARE : ptr is no longer a valid pointer */
}

/*******************************************************************************
 *
 *  Function Name : DropShadowEffectPass256
 *  Description   : Scan given bitmap, performing a single pixel shadow effect
 *                  : using the given color.
 *  Parameters    : bitmap            Target bitmap to post-process.
 *                  : back_color        Active background color.
 *                  : shadow_color    Color to use for shadow effect.
 *  Returns       : nothing.
 *
 ******************************************************************************/

static void DropShadowEffectPass256( BITMAP *bitmap, UBYTE back_color, UBYTE shadow_color )
{
    UBYTE    *ptr    =    (UBYTE *)&(bitmap->data[ (bitmap->height-1) * bitmap->width ]);
    int x, y, ex;

    ex = bitmap->width - 1;

    for ( y = 0; y < bitmap->height; y++ )
    {
        for ( x = ex; x>=0; x-- )
        {
            if ( ptr[x] != back_color )
            {
                if ( x != ex )
                {
                    if ( ptr[x+1] == back_color )
                    {
                        ptr[x+1] = shadow_color;
                    }
                }
                if ( y != 0 )
                {
                    if ( x!= ex )
                    {
                        if ( ptr[x+bitmap->width+1] == back_color )
                        {
                            ptr[x+bitmap->width+1] = shadow_color;
                        }
                    }
                    if ( ptr[x+bitmap->width] == back_color )
                    {
                        ptr[x+bitmap->width] = shadow_color;
                    }
                }
            }
        }
        ptr-=bitmap->width;
    }
    /* BEWARE : ptr is no longer a valid pointer */
}

/*******************************************************************************
 *
 *  Function Name : NearestColor
 *  Description   : Find the color in a palette which closest matches a request.
 *                  :
 *  Parameters    : rgb                Describes color the match should be fore.
 *                  : yuv_palette        Pointer to palette to search.
 *                  : cols            Number of colors in yuv_palette.
 *                  : exclude            Color index which must never be matched against.
 *                  : transp            Transparency requested.
 *  Returns       : Palette index of closest match.
 *
 ******************************************************************************/

static UBYTE NearestColor(OSDRGBCOLOUR *rgb, OSDYUVCOLOUR *yuv_palette, USHORT cols, USHORT exclude, int transp )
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
            diff += (ULONG)(transp - yuv_palette[loop].transp );
            if (diff < min_diff)
            {
                min_diff = diff;
                closest = (UBYTE)loop;
            }
        }
    }
    return (closest);
}

/*******************************************************************************
 *
 *  Function Name : GetShadowColor
 *  Description   : Find the color in the given palette most suitable for shadow color.
 *                  : The shadow color is a scaled ratio between the given foreground and background.
 *  Parameters    : rgb_f            Foreground color.
 *                  : rgb_b            Background color.
 *                  : ratio            % ratio between background and foreground color to find.
 *                  : palette            Palette to search for match.
 *                  : cols            Number of colors in palette.
 *                  : transp            Transparency requested.
 *  Returns       : Palette index for drop shadow color.
 *
 ******************************************************************************/

static UBYTE GetShadowColor( OSDRGBCOLOUR_SHADOW rgb_f, OSDRGBCOLOUR_SHADOW rgb_b, USHORT scaler, OSDYUVCOLOUR *palette, USHORT cols, int transp )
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
    return NearestColor(&rgb, palette, cols, 0, transp);
}

/*******************************************************************************
 *
 *  Function Name : DropShadowEffect
 *  Description   : Post process a font bitmap to include drop shadow effect.
 *                  :
 *  Parameters    : area_tag        OSD Area which bitmap will be displayed on.
 *                  : bitmap            Text Bitmap to post-process.
 *                  : fore_color        Foreground color of text.
 *                  : back_color        Background color of text.
 *                  : b_double        TRUE if using double pixel shadow, FALSE for single.
 *                  : b_use_black        TRUE if the calculation for shadow color
 *                  :                    should assume a pure black background.
 *                  :    ratio            % ratio between background and foreground colors
 *                  :                    to use for shadow.
 *  Returns       : Nothing
 *
 ******************************************************************************/

static void DropShadowEffect( TAG area_tag, BITMAP *bitmap, UBYTE fore_color, UBYTE back_color, BOOLEAN b_double, BOOLEAN b_use_black, UBYTE ratio )
{
    UBYTE    shadow_color = 0;
    OSDYUVCOLOUR    *palette;
    UBYTE            transp;
    OSDRGBCOLOUR    rgb;
    OSDYUVCOLOUR    yuv;

    OSDRGBCOLOUR_SHADOW l_rgb_f;
    OSDRGBCOLOUR_SHADOW l_rgb_b;

    if ( bitmap != NULL )
    {
        if ( bitmap->data != NULL )
        {
            APIGetAreaPalette(area_tag, &palette);
            yuv = palette[ fore_color ];
            transp = yuv.transp;
            APIYuv2Rgb(&yuv, &rgb);
            l_rgb_f.r = rgb.r*100;
            l_rgb_f.g = rgb.g*100;
            l_rgb_f.b = rgb.b*100;

            if ( b_use_black )
            {
                l_rgb_b.r = 0;
                l_rgb_b.g = 0;
                l_rgb_b.b = 0;
            } else {
                yuv = palette[ back_color ];
                APIYuv2Rgb(&yuv, &rgb);
                l_rgb_b.r = rgb.r*100;
                l_rgb_b.g = rgb.g*100;
                l_rgb_b.b = rgb.b*100;
            }

            switch( bitmap->bits_per_pixel )
            {
            case BPP4:
                shadow_color = GetShadowColor( l_rgb_f, l_rgb_b, ratio, palette, 16, transp );
                if ( b_double )
                {
                    DropShadowEffectPass16( bitmap, back_color, shadow_color );
                }
                DropShadowEffectPass16( bitmap, back_color, shadow_color );
                break;
            case BPP8:
                shadow_color = GetShadowColor( l_rgb_f, l_rgb_b, ratio, palette, 256, transp );
                if ( b_double )
                {
                    DropShadowEffectPass256( bitmap, back_color, shadow_color );
                }
                DropShadowEffectPass256( bitmap, back_color, shadow_color );
                break;
            case BPP1:
            case BPP2:
                /* drop shadow not supported for BPP1 and BPP2 .. fall through */
            default:
                break;
            }
        }
    }
}

/* *******************************************************************

  End of drop shadow effect code.

******************************************************************* */

/*******************************************************************************
 *
 *  Function Name : PostProcessFontBitmap
 *  Description   : Post process a font bitmap before rendering. Currently deals
 *                  : with font shadowing as specified within an FFS_EXT font.
 *  Parameters    : area_dest        OSD Area which bitmap will be displayed on.
 *                  : bitmap            Text Bitmap to post-process.
 *                  : ff                Font format descriptor.
 *  Returns       : Nothing.
 *
 ******************************************************************************/

static void PostProcessFontBitmap( TAG area_dest, BITMAP *bitmap, const FONT_FORMAT *ff )
{
    /* Drop shadow effect for registered fonts */
    if ( ff->core_font->font_type == TYPE_FFS_EXT_FONT )
    {
        switch( ff->core_font->font_ptr.ffs_ext_font->render_mode )
        {
        case FFS_EXT_RENDERMODE_SHADOW1:
                /* single pixel - use black - 0% */
                DropShadowEffect( area_dest, bitmap, ff->fg_colour, ff->bg_colour, FALSE, TRUE, 0 );
                break;
        case FFS_EXT_RENDERMODE_SHADOW2:
                /* double pixel - use black - 0% */
                DropShadowEffect( area_dest, bitmap, ff->fg_colour, ff->bg_colour, TRUE, TRUE, 0 );
                break;
        case FFS_EXT_RENDERMODE_SHADOW3:
                /* single pixel - use black - 50% */
                DropShadowEffect( area_dest, bitmap, ff->fg_colour, ff->bg_colour, FALSE, TRUE, 50 );
                break;
        case FFS_EXT_RENDERMODE_SHADOW4:
                /* double pixel - use black - 50% */
                DropShadowEffect( area_dest, bitmap, ff->fg_colour, ff->bg_colour, TRUE, TRUE, 50 );
                break;
        case FFS_EXT_RENDERMODE_SHADOW5:
                /* single pixel - use mid-color - 50% */
                DropShadowEffect( area_dest, bitmap, ff->fg_colour, ff->bg_colour, FALSE, FALSE, 50 );
                break;
        case FFS_EXT_RENDERMODE_SHADOW6:
                /* double pixel - use mid-color - 50% */
                DropShadowEffect( area_dest, bitmap, ff->fg_colour, ff->bg_colour, TRUE, FALSE, 50 );
                break;
        default:
                /* Unknown render style - ignore */
                break;
        }

    }
}

/* Draw Multi Text Font                                                                              */
/* Is responsible for breaking down multi-line text                                             */
/* into separate strings for single line drawing. Word fitting will be used (if defined in format)  */
/* Uses x, y, justification and margins to determine co-ordinates to locate at.                 */
/* Prototype                                                                                    */
/* STATUS DrawMultiTextFont(TAG area, USHORT x, USHORT y, USHORT height,                            */
/*            USHORT width, FONT_FORMAT *format, UBYTE *string);                                */
/* Parameters                                                                                   */
/* � area : the area to be drawn on.                                                            */
/* � x, y : start co-ordinates.                                                                 */
/* � height, width : x, y constraints for text                                                  */
/* � format : used here for margins and line spacing.                                           */
/* � string : the string to be drawn.                                                           */
/* Return                                                                                       */
static STATUS DrawMultiTextFont(TAG area, USHORT x, USHORT y, USHORT height, USHORT width, const FONT_FORMAT *f_format,
                                    USHORT lm, USHORT rm, USHORT tm, USHORT bm, const UBYTE *string)
{
    USHORT h_space, v_space;
    USHORT x_pos = 0;
    USHORT y_pos;
    STATUS fit_status=OK;
    UBYTE text_buf[SIZE_OF_TEXTBUF + 1];
    const UBYTE *c2f_lut;
    BOOLEAN emphasis_on = FALSE;
    STATUS status = OK;

    status = PrepareTextString(&string, &c2f_lut, f_format);
    if (status != OK)
    {
        return(status);
    }

    /* range check object coordinates against area */
    /* this does not check the illegal combinations of the margins, offsets and width */
    if(width > (lm + rm))
    {
        h_space = (USHORT)(width - lm - rm);
    }
    else
    {
        h_space = 0;
    }

    if(height > (tm + bm))
    {
        v_space = (USHORT)(height - tm - bm);
    }
    else
    {
        v_space = 0;
    }
    y_pos = (USHORT)(tm + y); /* add actual object position */

    /* Don't try word wrap if line_spacing is zero, but must loop at least once */
    if ((f_format->line_spacing==0)
        || (f_format->line_spacing && (v_space >= f_format->line_spacing)))
    {
        fit_status = NOT_OK; /* start loop off */
    }

    while((v_space >= f_format->line_spacing) && (fit_status!=OK))
    {
        if (f_format->line_spacing)
        {
            switch(f_format->core_font->char_set)
            {
                case CHARSET_ANSI:
                    fit_status = WordFit((UBYTE **)&string, text_buf, sizeof(text_buf), h_space, f_format, c2f_lut);
                    /* will return OK when all chars have been copied out */
                    break;

#ifdef DOUBLEBYTE_CHARSET_USED
                case CHARSET_UNICODE:
                    fit_status = WordFitDB((UBYTE **)&string, text_buf, sizeof(text_buf), h_space, f_format);
                    /* will return OK when all chars have been copied out */
                    break;
#endif
                default:
                    fit_status = WordFit((UBYTE **)&string, text_buf, sizeof(text_buf), h_space, f_format, c2f_lut);
                    /* will return OK when all chars have been copied out */
                    break;
            }
        }
        else
        {
            memcpy((void *)text_buf, (void *)string, SIZE_OF_TEXTBUF);
            text_buf[SIZE_OF_TEXTBUF] = '\0';
        }
        switch(f_format->justification) /* x_pos changes on each line */
        {
        case JUSTIFY_RIGHT:
            switch(f_format->core_font->font_type)
            {
                case TYPE_BM_FONT:
                        x_pos = (USHORT)(width - StringWidthBm((const UBYTE *)text_buf, f_format, c2f_lut) - rm);
                    break;
#ifdef DOUBLEBYTE_CHARSET_USED
                case TYPE_DOUBLE_BYTE_BM_FONT:
                        x_pos = (USHORT)(width - StringWidthDBBm((const UBYTE *)text_buf, f_format) - rm);
                    break;
#endif
#ifdef FONTFUSION_USED
                case TYPE_FFS_EXT_FONT:
                case TYPE_FFS_FONT:
                        x_pos = (USHORT)(width - StringWidthFFS((const UBYTE *)text_buf, f_format) - rm);
                    break;
#endif  /*FONTFUSION_USED*/
#ifdef  SINOTYPEFONT_USED
                case TYPE_SINOTYPE_FONT:
                    {
                        USHORT FontWidth, FontHeight;
                        FontWidth =  FontHeight = f_format->point_size;
                        StringWidthSinoFont ( &FontWidth, &FontHeight, (const UBYTE *)text_buf, f_format);
                        x_pos = (USHORT)(width - FontWidth - rm);
                    }
                    break;
#endif  /*SINOTYPEFONT_USED*/
#ifdef BORAZONEFONT_USED
            case TYPE_BORAZONEFONT:
                if ( f_format->point_size == 20 )
                    x_pos = (USHORT)(width - bz_get_string_width( BZ_TV_DOTUM20_FONT_INDEX, text_buf ) - rm );
                else if ( f_format->point_size == 24 )
                    x_pos = (USHORT)(width - bz_get_string_width( BZ_TV_DOTUM24_FONT_INDEX, text_buf ) - rm );
                break;
#endif    /*BORAZONEFONT_USED*/
#ifdef PANORAMA_FONT_USED
			        case TYPE_PANORAMA_FONT:
					{
						USHORT FontWidth;
			            status = PANORAMA_GetStringWidth(( UBYTE *)text_buf, f_format, &FontWidth);
						x_pos = (USHORT)(width - FontWidth - rm);
					}
			            break;
#endif /* PANORAMA_FONT_USED */
                default:
                    break;
            }
            break;

            case JUSTIFY_CENTRE:
                switch(f_format->core_font->font_type)
                {
                case TYPE_BM_FONT:
                        x_pos = (USHORT)((width - StringWidthBm((const UBYTE *)text_buf, f_format, c2f_lut))/2);
                    break;
#ifdef DOUBLEBYTE_CHARSET_USED
                case TYPE_DOUBLE_BYTE_BM_FONT:
                        x_pos = (USHORT)((width - StringWidthDBBm((const UBYTE *)text_buf, f_format))/2);
                    break;
#endif
#ifdef FONTFUSION_USED
                case TYPE_FFS_EXT_FONT:
                case TYPE_FFS_FONT:
                        x_pos = (USHORT)((width - StringWidthFFS((const UBYTE *)text_buf, f_format))/2);
                    break;
#endif  /*FONTFUSION_USED*/
#ifdef  SINOTYPEFONT_USED
                case TYPE_SINOTYPE_FONT:
                    {
                        USHORT FontWidth, FontHeight;
                        StringWidthSinoFont ( &FontWidth, &FontHeight, (const UBYTE *)text_buf, f_format);
                        x_pos = (USHORT)(( width - FontWidth)/2);
                    }
                    break;
#endif  /*SINOTYPEFONT_USED*/
#ifdef BORAZONEFONT_USED
            case TYPE_BORAZONEFONT:
                if ( f_format->point_size == 20 )
                    x_pos = (USHORT)((width - bz_get_string_width( BZ_TV_DOTUM20_FONT_INDEX, text_buf))/2 );
                else if ( f_format->point_size == 24 )
                    x_pos = (USHORT)((width - bz_get_string_width( BZ_TV_DOTUM24_FONT_INDEX, text_buf))/2 );
                break;
#endif    /*BORAZONEFONT_USED*/
#ifdef PANORAMA_FONT_USED
			        case TYPE_PANORAMA_FONT:
					{
						USHORT FontWidth;
			            status = PANORAMA_GetStringWidth(( UBYTE *)text_buf, f_format, &FontWidth);
						x_pos = (USHORT)(( width - FontWidth)/2);
					}
		            break;
#endif /* PANORAMA_FONT_USED */
                default:
                    break;
                }
                break;

                case JUSTIFY_LEFT:
                default:
                    x_pos = lm;
                    break;
        }

        /* Have added test here improve clarity and reduce code size */

        if( (f_format->line_spacing <= SCREEN_HEIGHT) &&     /* validate number of lines */
            !IsNullString(text_buf, f_format->core_font->char_set == CHARSET_UNICODE) )     /* and not a null string */
        {
            BITMAP text_bitmap;
            BPP area_bpp;

            /* if this function is being used to draw text based subtitles AND  */
            /* a Java EPG is active, then use the graphic object display method */
#ifdef ENABLE_SUBT_SUPPORT
            if ((CoreOSDDisabled() == TRUE) && (OSGetTaskID() == SUB_PRIORITY))
            {
                if (GuiGetGraphicObjectBPP(area, &area_bpp) == OK)
                {
                    text_bitmap.bits_per_pixel = area_bpp;

                    if (RenderTextBitmap(text_buf, f_format, c2f_lut,
                                           &emphasis_on, &text_bitmap) == OK)
                    {

                        PostProcessFontBitmap(area, &text_bitmap, f_format);

                        GuiDrawGraphicObjectBlock(area, (USHORT)(x_pos + x), y_pos, &text_bitmap);

                        GUIFree((void *)text_bitmap.data);
                    }
                }
            }
            else
#endif /* ENABLE_SUBT_SUPPORT */
            {
                if (GetAreaBitsPerPixel(area, &area_bpp) == OK)
                {
                    text_bitmap.bits_per_pixel = area_bpp;

                    if (RenderTextBitmap(text_buf, f_format, c2f_lut,
                                           &emphasis_on, &text_bitmap) == OK)
                    {

                        PostProcessFontBitmap(area, &text_bitmap, f_format);

                        /* Note, the text rendering has already applied the scaling_factor (I think)
                           so we pass a scale of 1_1 to the bitmap render */
                        switch(area_bpp)
                        {
                            case BPP8:
                                DrawDirectBitmap256Colour(area, (USHORT)(x_pos+x), y_pos, &text_bitmap, SCALE_1_1 );
                                break;
                            case BPP4:
                                DrawDirectBitmap16Colour(area, (USHORT)(x_pos+x), y_pos, &text_bitmap, SCALE_1_1 );
                                break;
                            case BPP2:
                                DrawDirectBitmap4Colour(area, (USHORT)(x_pos+x), y_pos, &text_bitmap, SCALE_1_1 );
                                break;
                            case BPP1:
                                /* not supported .. fall through */
                            default:
                                break;
                        }
                        GUIFree((void *)text_bitmap.data);
                    }
                }
            }
        }
        if(f_format->line_spacing == 0)
        {
            fit_status=OK; /* this will terminate the loop */
        }
        else if(v_space >= f_format->line_spacing)
        {
            v_space -= f_format->line_spacing;
        }
        else
        {
            v_space = 0;
        }

        if(v_space >= f_format->line_spacing)
        {
            y_pos += f_format->line_spacing;
        }
        else
        {
            v_space = 0;  /* this will terminate the loop */
        }
    }

    return(OK);
}

#ifdef DOUBLEBYTE_CHARSET_USED
#ifdef CORE_WORD_WRAP_USED
/* Double-byte character set support: */
static STATUS WordFitDB(UBYTE **pt_in, UBYTE *t_out, USHORT len, USHORT width, const FONT_FORMAT *font_format)
{
    UBYTE *t_in;
    USHORT total_width;
    UBYTE char_width;
    USHORT bytes_read;
    USHORT NewLine;

    bytes_read = 0;
    total_width = 0;

    t_in = *pt_in;

    while(bytes_read<(len - 2))
    {
        /* end of string */
        if((*t_in == 0) && (*(t_in + 1) == 0))
        {
            break;
        }

        /* DVB cr */
        NewLine = (*t_in << 8) & 0xFF00;
        NewLine += *(t_in +1);
        if(NewLine == DVB_NEW_LINE_DB)
        {
            bytes_read += 2;
            break;
        }


        /* too long */
        if(total_width + (char_width = CharWidth(t_in, font_format, NULL)) > width)
        {
            break;
        }
        else
        {
            total_width += char_width;
        }

        *(t_out++) = *(t_in++);
        bytes_read++;
        *(t_out++) = *(t_in++);
        bytes_read++;
    }

    if((*t_in == 0) && (*(t_in + 1) == 0))
    {
        *t_out++ = (UBYTE)'\0';
        *t_out = (UBYTE)'\0';
        return(OK);
    }
    else if(bytes_read == len)
    {
        *pt_in += bytes_read;
        *t_out++ = (UBYTE)'\0';
        *t_out = (UBYTE)'\0';
        return(NOT_OK);
    }
    else
    {
        *pt_in += bytes_read;
        *t_out++ = (UBYTE)'\0';
        *t_out = (UBYTE)'\0';
        return(NOT_OK);
    }
}
#else    /* CORE_WORD_WRAP_USED */
static STATUS WordFitDB(UBYTE **pt_in, UBYTE *t_out, USHORT len, USHORT width, const FONT_FORMAT *font_format)
{
    UBYTE *t_in;
    USHORT bytes_read = 0;
    USHORT NewLine;
    USHORT total_width=0;
    UBYTE  char_width=0;

    t_in = *pt_in;

    while(bytes_read<(len - 2))
    {
        /* end of string */
        if((*t_in == 0) && (*(t_in + 1) == 0))
        {
            break;
        }

        /* DVB cr */
        NewLine = (USHORT)((*t_in << 8) & 0xFF00);
        NewLine += *(t_in +1);
        if(NewLine == DVB_NEW_LINE_DB)
        {
            bytes_read += 2;
            break;
        }

        /* too long */

#ifndef PANORAMA_FONT_USED

        if(total_width + (char_width = CharWidth(t_in, font_format, NULL)) > width)
        {
            break;
        }
        else
        {
            total_width += char_width;
        }
#endif

        *(t_out++) = *(t_in++);
        bytes_read++;
        *(t_out++) = *(t_in++);
        bytes_read++;
    }

    if((*t_in == 0) && (*(t_in + 1) == 0))
    {
        *t_out++ = (UBYTE)'\0';
        *t_out = (UBYTE)'\0';
        return(OK);
    }
    else if(bytes_read == len)
    {
        *pt_in += bytes_read;
        *t_out++ = (UBYTE)'\0';
        *t_out = (UBYTE)'\0';
        return(NOT_OK);
    }
    else if (NewLine == DVB_NEW_LINE_DB)
    {
        *pt_in += bytes_read;
        *t_out++ = (UBYTE)'\0';
        *t_out = (UBYTE)'\0';
        return(NOT_OK);
    }
    else
    {
        /* don't draw further than we have space, but don't wrap either... */
        *t_out++ = (UBYTE)'\0';
        *t_out = (UBYTE)'\0';
        return (OK);
    }
}
#endif   /* CORE_WORD_WRAP_USED */


void ANSIToUnicode(UBYTE *str, int max_size)
{
    UBYTE Buf[UNICODE_STR_LENGTH];
    unsigned int i;

    if (max_size > UNICODE_STR_LENGTH)
    {
        max_size = UNICODE_STR_LENGTH;
    }
    memcpy (Buf, str, max_size);
    for (i=0; i<=strlen((char *)Buf) && i*2<(unsigned int)(max_size-2); ++i)
    {
        if (Buf[i] == DVB_NEW_LINE_SB)
        {
            str[(2*i)] = (UBYTE)((DVB_NEW_LINE_DB & 0xFF00) >> 8);
            str[(2*i)+1] = (UBYTE)((DVB_NEW_LINE_DB & 0x00FF));
        } else if (Buf[i] == DVB_EMPHASIS_ON_SB) {
            str[(2*i)] = (UBYTE)((DVB_EMPHASIS_ON_DB & 0xFF00) >> 8);
            str[(2*i)+1] = (UBYTE)((DVB_EMPHASIS_ON_DB & 0x00FF));
        } else if (Buf[i] == DVB_EMPHASIS_OFF_SB) {
            str[(2*i)] = (UBYTE)((DVB_EMPHASIS_OFF_DB & 0xFF00) >> 8);
            str[(2*i)+1] = (UBYTE)((DVB_EMPHASIS_OFF_DB & 0x00FF));
        } else {
            str[(2*i)] = 0x00;
            str[(2*i)+1] = Buf[i];
        }
    }

    str[2*i] = 0x00;
    str[(2*i)+1] = 0x00;
}
#endif /* DOUBLEBYTE_CHARSET_USED */

static BOOLEAN IsNullString(const UBYTE *str, BOOLEAN Unicode)
{
    BOOLEAN IsNull = FALSE;

    if(Unicode)
    {
        if ( (str[0]==0x00) && (str[1]==0x00) )
        {
            IsNull = TRUE;
        }
    } else {
        if (str[0] == 0x00)
        {
            IsNull = TRUE;
        }
    }

    return IsNull;
}


static STATUS RenderTextBitmap( const UBYTE *text_buf, const FONT_FORMAT *f_format,
                               const UBYTE *c2f_lut, BOOLEAN *emphasis_on, BITMAP *text_bitmap)
{
    STATUS draw_ret = ERROR;

    switch(f_format->core_font->font_type)
    {
        case TYPE_BM_FONT:
            draw_ret = DrawTextLineBm( text_buf, f_format,
                                        c2f_lut, emphasis_on, text_bitmap);
            break;
#ifdef DOUBLEBYTE_CHARSET_USED
        case TYPE_DOUBLE_BYTE_BM_FONT:
            draw_ret = DrawTextLineDBBm( text_buf, f_format,
                                            emphasis_on, text_bitmap);
            break;
#endif /* DOUBLEBYTE_CHARSET_USED */
#ifdef FONTFUSION_USED
        case TYPE_FFS_EXT_FONT:
        case TYPE_FFS_FONT:
            draw_ret = DrawTextLineFFS( text_buf, f_format, text_bitmap);
            break;
#endif /* FONTFUSION_USED */
#ifdef  SINOTYPEFONT_USED
        case TYPE_SINOTYPE_FONT:
            draw_ret = DrawTextLineSinoFont( text_buf, f_format, text_bitmap);
            break;
#endif  /*SINOTYPEFONT_USED*/
#ifdef BORAZONEFONT_USED
        case TYPE_BORAZONEFONT:
            draw_ret = DrawTextLineBorazone( text_buf, f_format, text_bitmap);
            break;
#endif /* BORAZONEFONT_USED */
#ifdef PANORAMA_FONT_USED
        case TYPE_PANORAMA_FONT:
            draw_ret = PANORAMA_RenderText( (UBYTE*)text_buf, f_format, text_bitmap);
            break;
#endif /* PANORAMA_FONT_USED */
        default:
            break;
    }
    return (draw_ret);
}

static STATUS PrepareTextString(const UBYTE **string, const UBYTE **c2f_lut, const FONT_FORMAT *f_format)
{
#ifdef DOUBLEBYTE_CHARSET_USED
    static UBYTE ConvertBuf[SIZE_OF_TEXTBUF + 1];
#endif
    STATUS status = OK;

#ifdef FONTFUSION_USED
    if ( (f_format->core_font->font_type == TYPE_FFS_FONT) || (f_format->core_font->font_type == TYPE_FFS_EXT_FONT) )
    {
        SetFFSFontParams(f_format);
    }
#endif

    switch(**string)
    {   /* determine which char set to use and set global varibale */
    case DVB_CYRILLIC_PRE:
        {
            *c2f_lut = NULL;
            if (f_format->core_font->char_set != CHARSET_CYRILLIC)
            {
                status = API_ERR_CHARACTER_SET_MISMATCH;
            }
            else
            {
                ++(*string);
            }
            break;
        }
    case DVB_ARABIC_PRE:
        {
            *c2f_lut = NULL;
            if (f_format->core_font->char_set != CHARSET_ARABIC)
            {
                status = API_ERR_CHARACTER_SET_MISMATCH;
            }
            else
            {
                ++(*string);
            }
            break;
        }
    case DVB_GREEK_PRE:
    case DVB_HEBREW_PRE:
    case NDS_REVERSED_HEBREW:
        {
            *c2f_lut = NULL;
            if (f_format->core_font->char_set != CHARSET_HEBREW)
            {
                status = API_ERR_CHARACTER_SET_MISMATCH;
            }
            else
            {
                ++(*string);
            }
            break;
        }
    case DVB_LATIN5_PRE:
        {
            *c2f_lut = dvb5_lut;
            if (f_format->core_font->char_set != CHARSET_ANSI)
            {
                status = API_ERR_CHARACTER_SET_MISMATCH;
            }
            else
            {
                ++(*string);
            }
            break;
        }
    case(DVB_UNICODE_PRE):
        {
            *c2f_lut = dvbdef_lut;
            if (f_format->core_font->char_set != CHARSET_UNICODE)
            {
                status = API_ERR_CHARACTER_SET_MISMATCH;
            }
            else
            {
                ++(*string);
            }
            break;
        }
    default: /* ANSI so use the DVB default table */
        {
            *c2f_lut = dvbdef_lut;
#ifdef DOUBLEBYTE_CHARSET_USED
            if (f_format->core_font->char_set == CHARSET_UNICODE)
            {
                memcpy(ConvertBuf, *string, SIZE_OF_TEXTBUF);
                ConvertBuf[SIZE_OF_TEXTBUF-1] = 0x00;
                ConvertBuf[SIZE_OF_TEXTBUF-2] = 0x00;
                ANSIToUnicode(ConvertBuf, SIZE_OF_TEXTBUF);
                *string = ConvertBuf;
            }
#endif
            break;
        }
    }
    return(status);
}


/***********************************************************************************************
 *
 * Function Name:   TextRender
 * Description:     Render the given text string (single or double byte) into the BITMAP structure
 *                    provided (dynamically allocating the bitmap data).
 *
 *
 * Parameters:
 *      text        : text to be rendered (including optional DVB prefix char)
 *        ff            : font format
 *        maxWidth    : the maximum width allowed for the text bitmap (if truncated, bitmap is not padded to maxWidth)
 *        text_bitmap    : BITMAP structure for returned bitmap (bits_per_pixel, with and height must be set )
 *
 * Changes:
 *        text_bitmap    : if successful, text_bitmap->data is allocated by GUIMalloc
 *                      and must be freed by the calling process using GUIFree
 * Returns:
 *      status      : OK
 *
 **********************************************************************************************/
STATUS TextRender(const UBYTE *text, const FONT_FORMAT *ff, USHORT maxWidth, BITMAP *text_bitmap)
{
    UBYTE text_buf[SIZE_OF_TEXTBUF + 1]; /* ST - wonder whether this can be made global to save the double buffers? */
    STATUS status = ERROR;
    const UBYTE *c2f_lut;
    BOOLEAN emphasis_on = FALSE;
    const UBYTE *ptext = text;

    status = PrepareTextString(&ptext, &c2f_lut, ff);
    if (status == OK)
    {
        switch(ff->core_font->char_set)
        {
            case CHARSET_ANSI:
                WordFit((UBYTE **)&ptext, text_buf, sizeof(text_buf), maxWidth, ff, c2f_lut);
                break;

#ifdef DOUBLEBYTE_CHARSET_USED
            case CHARSET_UNICODE:
                WordFitDB((UBYTE **)&ptext, text_buf, sizeof(text_buf), maxWidth, ff);
                break;
#endif
            default:
                WordFit((UBYTE **)&ptext, text_buf, sizeof(text_buf), maxWidth, ff, c2f_lut);
                break;
        }
        status = RenderTextBitmap( text_buf, ff, c2f_lut, &emphasis_on, text_bitmap);

    }

    return(status);
}



/***********************************************************************************************
 *
 * Function Name    : ReleaseTextBitmap
 * Description      : Function to free a text bitmap previously rendered by TextRender.
 *
 * Parameters:
 *      text_bitmap : Pointer to bitmap data to be free'd.  This MUST of been rendered
 *                  : using TextRender.
 * Changes:
 *        data        : The data pointed to by 'data' will no longer be valid.
 * Returns:         : Nothing
 *
 **********************************************************************************************/
void ReleaseTextBitmap(void *bitmap_data)
{
    GUIFree(bitmap_data);
}

#ifdef  SINOTYPEFONT_USED
STATUS DrawTextLineSinoFont( const UBYTE string[], const FONT_FORMAT *font_format,
                       BITMAP *text_bitmap)
{
    UBYTE numchars;             /* number charcaters */
    USHORT total_width;  /* the total width of pixels to output */
    STATUS status = ERROR;
    USHORT FontHeight;

    if (font_format && font_format->core_font && (font_format->core_font->font_type==TYPE_SINOTYPE_FONT) && font_format->core_font->font_ptr.sino_type_font->sino_type)
    {
        /* setup local storage of font data for multi-use */
        numchars = StringWidthSinoFont ( &total_width, &FontHeight, (const UBYTE *)string, font_format);

        switch(text_bitmap->bits_per_pixel)
        {
            case BPP4:
                status = SinoFontTextOut16( (UBYTE*)string, total_width, font_format,
                                            numchars, text_bitmap);
                break;
            case BPP8:
                status = SinoFontTextOut256( (UBYTE*)string, total_width, font_format,
                                            numchars, text_bitmap);
                break;
            case BPP1:
            /* not supported */
            case BPP2:
            /* not supported */
            default:
                break;
        }
    }

    return(status);
}

STATUS SinoFontTextOut16(const UBYTE *string, LONG total_width, const FONT_FORMAT *font_format, UBYTE TotalNumberOfChars, BITMAP *text_bitmap)
{
    long            bitmap_size;
    int             charIndex, UnicodeCharIndex;
    STATUS          ret;
    UBYTE   *src_buf, *dst_buf;
    UBYTE tmpstr[2]={0,0};
    USHORT  dstWidth;
    USHORT fontlines;

    fontlines = font_format->point_size;

    text_bitmap->width =total_width;
    text_bitmap->height = fontlines;
    text_bitmap->compression = BMP_CMPR_NONE;
    text_bitmap->bits_per_pixel = BPP4;

    bitmap_size = (long)(text_bitmap->height * text_bitmap->width );

    /* It is valid for this function to be called with no string.    */
    /* if this is the case then there is no point in doing all this, */
    /* just return with text_bitmap filled in and a status of OK     */

    if ( bitmap_size > 0 )
    {
        int fontsizew, fontsizeh;
        int SrcWidthlndex, DstWidthlndex, HeightIndex;

        text_bitmap->data = (UBYTE *) GUIMalloc((size_t)bitmap_size);

        if ( text_bitmap->data != NULL )
        {
            dst_buf = ( UBYTE * ) text_bitmap->data;

            fontsizew = fontlines;
            fontsizeh = text_bitmap->height;

            dstWidth =total_width>>1;

            src_buf = ( UBYTE * ) GUIMalloc( ( size_t ) ( fontsizew * fontsizeh ) );

            if ( src_buf != NULL )
            {
                memset ( ( void * )dst_buf, ( int )( font_format->bg_colour<<4 ) | font_format->bg_colour, ( size_t ) bitmap_size );

                for (charIndex = 0, UnicodeCharIndex = 0; charIndex < TotalNumberOfChars; charIndex++, UnicodeCharIndex+=2)
                {
                    tmpstr [ 0 ] = string [ UnicodeCharIndex + 1 ];
                    tmpstr [ 1 ] = string [ UnicodeCharIndex ];

                    fontsizew = fontlines;
                    fontsizeh = text_bitmap->height;

                    if (    NOT_OK == St_Maindraw (&fontsizew, &fontsizeh, tmpstr, WORD_CODE_MODE, HALFFHID, font_format->core_font->font_ptr.sino_type_font->sino_type,
                            src_buf, ANTILEVEL, MODE, font_format->bg_colour, font_format->fg_colour, GOUBIAN_COL, IS_BUF_WORD, USE_FD, ZOOM_PARAMETERS, 16 ) ) /*the space is considered as whole transparent*/
                    {
                        memset((void *)src_buf, (int)((font_format->bg_colour<<4) | font_format->bg_colour), (size_t)(fontsizew * fontsizeh));
                    }

                    for ( HeightIndex = 0; HeightIndex < fontlines; HeightIndex++)
                    {
                        for ( SrcWidthlndex =0, DstWidthlndex =0; SrcWidthlndex < (fontsizew-1); SrcWidthlndex+=2, DstWidthlndex++)
                        {
                            *( dst_buf + ( HeightIndex * dstWidth ) + DstWidthlndex ) =
                                        ((*( src_buf + ( HeightIndex * fontlines ) + SrcWidthlndex) ) << 4)|(*( src_buf + ( HeightIndex * fontlines ) + SrcWidthlndex+ 1));
                        }
                    }

                    dst_buf += (fontsizew>>1);

                }

                GUIFree((UBYTE *)src_buf);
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
    }
    else
    {
        /* Couldn't allocate bitmap buffer */
        ret = ERROR;
    }

    return ret;
}

STATUS SinoFontTextOut256(const UBYTE *string, LONG total_width, const FONT_FORMAT *font_format, UBYTE TotalNumberOfChars, BITMAP *text_bitmap)
{
    long            bitmap_size;
    int             charIndex, UnicodeCharIndex;
    STATUS          ret;
    UBYTE   *src_buf, *dst_buf;
    UBYTE tmpstr[2]={0,0};
    USHORT fontlines;
    LONG usefd=ST_FLAG_ANTIBLINKING;
    LONG render_mode;

    fontlines = font_format->point_size;
    text_bitmap->width =total_width; /*  fontlines * numchars  */
    text_bitmap->height = fontlines;
    text_bitmap->compression = BMP_CMPR_NONE;
    text_bitmap->bits_per_pixel = BPP8;

    bitmap_size = (long)(text_bitmap->height * text_bitmap->width);

    /* It is valid for this function to be called with no string.    */
    /* if this is the case then there is no point in doing all this, */
    /* just return with text_bitmap filled in and a status of OK     */

    if ( bitmap_size > 0 )
    {
        int fontsizew, fontsizeh;
        OSDYUVCOLOUR    *palette;
        int SrcWidthlndex = 0;

        text_bitmap->data = (UBYTE *) GUIMalloc((size_t)bitmap_size);

        if (text_bitmap->data != NULL)
        {
            TAG areatag;
            COLOUR_DEPTH osd_cd;

            memset((void *)text_bitmap->data, (int)font_format->bg_colour, (size_t)(bitmap_size));

            dst_buf = (UBYTE *) text_bitmap->data;

            GetFullScreenInfo(&areatag, &osd_cd);

            GetOSDAreaPalette(areatag, &palette);

            render_mode = font_format->core_font->font_ptr.sino_type_font->render_mode;
            St_AutoMatch (font_format->fg_colour, font_format->bg_colour, 0, palette, ANTILEVEL, 256, render_mode );

            fontsizew = fontlines;
            fontsizeh = text_bitmap->height;

            src_buf = (UBYTE *) GUIMalloc((size_t)(fontsizew * fontsizeh));

            if (src_buf != NULL)
            {
                if (render_mode == (SINO_RENDER_MODE_TRANSPARENT | SINO_RENDER_OPTION_STROKE))
                {
                    usefd = ST_FLAG_ANTIBLINKING | ST_FLAG_STROKE_1;
                }
                else
                {
                    usefd=ST_FLAG_ANTIBLINKING;
                }

                for (charIndex = 0, UnicodeCharIndex = 0; charIndex < TotalNumberOfChars; charIndex++, UnicodeCharIndex+=2)
                {
                    tmpstr [ 0 ] = string [ UnicodeCharIndex + 1 ];
                    tmpstr [ 1 ] = string [ UnicodeCharIndex ];

                    fontsizew = fontlines;
                    fontsizeh = text_bitmap->height;

                    if (    NOT_OK == St_Maindraw (&fontsizew, &fontsizeh, tmpstr, WORD_CODE_MODE, HALFFHID, font_format->core_font->font_ptr.sino_type_font->sino_type,
                            src_buf, ANTILEVEL, MODE, font_format->bg_colour, font_format->fg_colour, GOUBIAN_COL, IS_BUF_WORD, usefd, ZOOM_PARAMETERS, 256 ) ) /*the space is considered as whole transparent*/
                    {
                        memset((void *)src_buf, (int)font_format->bg_colour, (size_t)(fontsizew * fontsizeh));
                    }

                    for ( SrcWidthlndex = 0 ; SrcWidthlndex < fontlines; SrcWidthlndex++)
                    {
                        memcpy ((void *)( dst_buf + ( SrcWidthlndex * total_width ) ), (void *)( src_buf + ( SrcWidthlndex * fontlines) ), (size_t)fontsizew);
                    }

                    dst_buf += fontsizew;

                }/* for (i) */

                GUIFree((UBYTE *)src_buf);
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
    }
    else
    {
        if ( TotalNumberOfChars == (UBYTE)0 )
        {
            ret = OK;                     /* If the first character is Newline character return OK */
        }
        else
        {
            ret = ERROR;                  /* Couldn't allocate bitmap buffer */
        }
    }

    return ret;
}
#endif  /*SINOTYPEFONT_USED*/

#ifdef BORAZONEFONT_USED
STATUS DrawTextLineBorazone( const UBYTE *string, const FONT_FORMAT *font_format,
                       BITMAP *text_bitmap)
{
    UBYTE numchars;             /* number charcaters */
    LONG total_width;  /* the total width of pixels to output */
    STATUS status = ERROR;
    USHORT i = 0, code;
    Font_Char_Metrics    *fontcharmatrics;

    if (font_format && font_format->core_font && (font_format->core_font->font_type==TYPE_BORAZONEFONT) && font_format->core_font->font_ptr.borazone_font)
    {
        total_width = numchars = 0;

         while ( (string[i] != 0x00) || (string[i+1] != 0x00) )
        {
            code= ( ( string [ i ] << 8)  |(string [ i + 1] ));

            if ( font_format->point_size == 20 )
                fontcharmatrics = bz_get_font_data( BZ_TV_DOTUM20_FONT_INDEX, code );
            else if ( font_format->point_size == 24 )
                fontcharmatrics = bz_get_font_data( BZ_TV_DOTUM24_FONT_INDEX, code );

            if ( fontcharmatrics != NULL )
            {
                total_width += fontcharmatrics->advance;
            }
            else
            {
                total_width += font_format->point_size;
            }
            numchars++;
            i+=2;
        }
        switch(text_bitmap->bits_per_pixel)
        {
            case BPP4:
                status = BorazoneTextOut16( (UBYTE*)string, total_width, font_format,
                                            numchars, text_bitmap);
                break;
            case BPP8:
                status = BorazoneTextOut256( (UBYTE*)string, total_width, font_format,
                                            numchars, text_bitmap);
                break;
            case BPP1:
            /* not supported */
            case BPP2:
            /* not supported */
            default:
                break;
        }
    }

    return(status);
}

static STATUS BorazoneTextOut16(const UBYTE *string, LONG total_width,
                               const FONT_FORMAT *font_format, UBYTE numchars, BITMAP *text_bitmap)
{
    LONG            bitmap_size;
    LONG             i, j;
    STATUS          ret;
    UBYTE   *src_buf = NULL, *dst_buf = NULL;
    USHORT    dstWidth, fontlines, fontwidth;

    fontlines = font_format->point_size;
       fontwidth = font_format->point_size;

    text_bitmap->width = (USHORT)((total_width % 2) ? (total_width + 1) : total_width);
    text_bitmap->height = fontlines;
    text_bitmap->compression = BMP_CMPR_NONE;
    text_bitmap->bits_per_pixel = BPP4;

    bitmap_size = (LONG)(text_bitmap->height * text_bitmap->width);

    /* It is valid for this function to be called with no string.    */
    /* if this is the case then there is no point in doing all this, */
    /* just return with text_bitmap filled in and a status of OK     */

    if(bitmap_size > 0)
    {
        LONG Srclndex, Dstlndex, SrcHeightIndex;

        text_bitmap->data = (UBYTE *) GUIMalloc((size_t)bitmap_size);

        if (text_bitmap->data != NULL)
        {
            dst_buf = (UBYTE *) text_bitmap->data;

            dstWidth =text_bitmap->width>>1;

            memset((void *)dst_buf, (LONG)(font_format->bg_colour<<4)|font_format->bg_colour, (size_t)bitmap_size);

            src_buf = (UBYTE *) GUIMalloc((size_t)(fontwidth * text_bitmap->height));

            if (src_buf != NULL)
            {
                for (i = 0, j = 0; i < numchars; i++, j+=2)
                {
                    LONG line, width;
                    UBYTE *lb;                /* the data output array (line buffer) for HDI call */
                    UBYTE *olb;    /*temp line buffer*/
                    UBYTE *pf;                /* pointer to font data pointer array */
                    UBYTE extractedbyte, temp;        /* read byte from bitmap font */
                    USHORT        code;
                    Font_Char_Metrics    *fontcharmatrics;

                    code= ( ( string [ j ] << 8)  |(string [ j+1] ));

                    if ( fontlines == 20 )
                        fontcharmatrics = bz_get_font_data( BZ_TV_DOTUM20_FONT_INDEX, code );
                    else if ( fontlines == 24 )
                        fontcharmatrics = bz_get_font_data( BZ_TV_DOTUM24_FONT_INDEX, code );

                    if ( fontcharmatrics != NULL )
                    {
                        pf = (UBYTE *) fontcharmatrics->data;

                        for(line = 0;line <text_bitmap->height;line++)
                        {
                                lb = (UBYTE *)(src_buf + (line * fontlines));

                            olb = lb;
                            width = fontcharmatrics->width;

                            if ( width != 0)
                            {
                                switch(font_format->scaling_factor)
                                {
                                    /* Fill background colour */
                                    case SCALE_1_1:
                                    case SCALE_1_2:
                                        while(width)
                                        {
                                            *lb++ = font_format->bg_colour;
                                            width--;
                                        }
                                        break;
                                    case SCALE_2_2:
                                    case SCALE_2_1:
                                        while(width)
                                        {
                                            *lb++ = font_format->bg_colour;
                                            *lb++ = font_format->bg_colour;
                                            width--;
                                        }
                                        break;
                                    default:
                                        break;
                                }

                                width = fontcharmatrics->width;
                                lb = olb;

                                while(width)
                                {
                                    extractedbyte = *pf;

                                    switch(font_format->scaling_factor)
                                    {
                                        case SCALE_1_1:
                                        case SCALE_1_2:
                                            temp = 8;
                                            while ((width > 0) && (temp))
                                            {
                                                if((extractedbyte & maska[--temp]) != 0)
                                                {
                                                    *lb = font_format->fg_colour;
                                                }
                                                lb ++;
                                                width--;
                                            }
                                            break;
                                        case SCALE_2_2:
                                        case SCALE_2_1:
                                            temp = 8;
                                            while ((width > 0) && (temp))
                                            {
                                                if((extractedbyte & maska[--temp]) != 0)
                                                {
                                                    *lb++ = font_format->fg_colour;
                                                    *lb++ = font_format->fg_colour;
                                                }
                                                else
                                                {
                                                    lb += 2;
                                                }
                                                width--;
                                            }
                                            break;

                                        default:/* if not 1 or 2 x forget it - for now*/
                                            width = 0;
                                            break;
                                    } /* switch fornt format */

                                    pf++; /* move on */

                                }
                            }
                        }

                        for ( SrcHeightIndex = 0; SrcHeightIndex < fontlines; SrcHeightIndex++)
                        {
                            for ( Srclndex =0, Dstlndex =0; Srclndex < (fontcharmatrics->advance-1); Srclndex+=2, Dstlndex++)
                            {
                                *( dst_buf + ( SrcHeightIndex * dstWidth ) + Dstlndex ) =
                                    ((*( src_buf + ( SrcHeightIndex * fontcharmatrics->width ) + Srclndex) ) << 4)|
                                    (*( src_buf + ( SrcHeightIndex * fontcharmatrics->width ) + Srclndex+ 1));
                            }
                        }

                        dst_buf += (fontcharmatrics->advance>>1);
                    }
                    else
                    {
                        dst_buf += (fontlines>>1);
                    }
                }

                GUIFree((UBYTE *)src_buf);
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
    }
    else
    {
        /* Couldn't allocate bitmap buffer */
        ret = ERROR;
    }

    return ret;
}

static STATUS BorazoneTextOut256(const UBYTE *string, LONG total_width,
                               const FONT_FORMAT *font_format, UBYTE TotalNumberOfChars, BITMAP *text_bitmap)
{
    LONG            bitmap_size;
    LONG             charIndex, UnicodeCharIndex;
    STATUS          ret;
    UBYTE   *src_buf = NULL, *dst_buf = NULL;
    USHORT fontlines, fontwidth;

    fontlines = font_format->point_size;
       fontwidth = font_format->point_size;
    text_bitmap->width =total_width;
    text_bitmap->height = fontlines;
    text_bitmap->compression = BMP_CMPR_NONE;
    text_bitmap->bits_per_pixel = BPP8;

    bitmap_size = (LONG)(text_bitmap->height * text_bitmap->width);

    /* It is valid for this function to be called with no string.    */
    /* if this is the case then there is no point in doing all this, */
    /* just return with text_bitmap filled in and a status of OK     */

    if ( bitmap_size > 0 )
    {
        LONG SrcWidthlndex = 0;

        text_bitmap->data = (UBYTE *) GUIMalloc((size_t)bitmap_size);

        if (text_bitmap->data != NULL)
        {
            memset((void *)text_bitmap->data, (LONG)font_format->bg_colour, (size_t)(bitmap_size));

            dst_buf = (UBYTE *) text_bitmap->data;

            src_buf = (UBYTE *) GUIMalloc((size_t)(fontwidth * text_bitmap->height));

            if (src_buf != NULL)
            {
                for (charIndex = 0, UnicodeCharIndex = 0; charIndex < TotalNumberOfChars; charIndex++, UnicodeCharIndex+=2)
                {
                    LONG line, width;
                    UBYTE *lb;                /* the data output array (line buffer) for HDI call */
                    UBYTE *olb;    /*temp line buffer*/
                    UBYTE *pf;                /* pointer to font data pointer array */
                    UBYTE extractedbyte, temp;        /* read byte from bitmap font */
                    USHORT        code;
                    Font_Char_Metrics    *fontcharmatrics;

                    code= ( ( string [ UnicodeCharIndex ] << 8)  | ( string [ UnicodeCharIndex + 1 ] ));

                    if ( fontlines == 20 )
                    fontcharmatrics = bz_get_font_data( BZ_TV_DOTUM20_FONT_INDEX, code );
                    else if ( fontlines == 24 )
                    fontcharmatrics = bz_get_font_data( BZ_TV_DOTUM24_FONT_INDEX, code );

                    if ( fontcharmatrics != NULL )
                    {
                        pf = (UBYTE *) fontcharmatrics->data;

                        for(line = 0;line <text_bitmap->height;line++)
                        {
                            lb = (UBYTE *)(src_buf + (line * fontcharmatrics->width));

                            olb = lb;
                            width = fontcharmatrics->width;

                            if ( width != 0)
                            {
                                switch(font_format->scaling_factor)
                                    {
                                    /* Fill background colour */
                                    case SCALE_1_1:
                                    case SCALE_1_2:
                                    while(width)
                                    {
                                    *lb++ = font_format->bg_colour;
                                    width--;
                                    }
                                    break;
                                    case SCALE_2_2:
                                    case SCALE_2_1:
                                    while(width)
                                    {
                                    *lb++ = font_format->bg_colour;
                                    *lb++ = font_format->bg_colour;
                                    width--;
                                    }
                                    break;
                                    default:
                                    break;
                                }

                                width = fontcharmatrics->width;
                                lb = olb;

                                while(width)
                                {
                                    extractedbyte = *pf;

                                    switch(font_format->scaling_factor)
                                    {
                                        case SCALE_1_1:
                                        case SCALE_1_2:
                                            temp = 8;
                                            while ((width > 0) && (temp))
                                            {
                                            if((extractedbyte & maska[--temp]) != 0)
                                            {
                                            *lb = font_format->fg_colour;
                                            }
                                            lb ++;
                                            width--;
                                            }
                                            break;
                                        case SCALE_2_2:
                                        case SCALE_2_1:
                                            temp = 8;
                                            while ((width > 0) && (temp))
                                            {
                                            if((extractedbyte & maska[--temp]) != 0)
                                            {
                                            *lb++ = font_format->fg_colour;
                                            *lb++ = font_format->fg_colour;
                                            }
                                            else
                                            {
                                            lb += 2;
                                            }
                                            width--;
                                            }
                                            break;

                                        default:/* if not 1 or 2 x forget it - for now*/
                                            width = 0;
                                            break;
                                    } /* switch fornt format */

                                    pf++; /* move on */

                                }
                            }
                        }

                        for ( SrcWidthlndex = 0 ; SrcWidthlndex < fontcharmatrics->width; SrcWidthlndex++)
                        {
                            memcpy ((void *)( dst_buf + ( SrcWidthlndex * total_width ) ), (void *)( src_buf + ( SrcWidthlndex * fontcharmatrics->width) ), (size_t)fontcharmatrics->advance);
                        }

                        dst_buf += fontcharmatrics->advance;
                    }
                    else
                    {
                        dst_buf += fontlines;
                    }
                }/* for (i) */

                GUIFree((UBYTE *)src_buf);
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
    }
    else
    {
        /* Couldn't allocate bitmap buffer */
        ret = ERROR;
    }

    return ret;
    }
#endif /* BORAZONEFONT_USED */

/*******************************************************************************
 *
 *  Function Name : CheckNullString
 *  Description   : Inspect the charatcer string, whether it ahs valid
 *                  characters ot not.
 *
 *  Parameters    : UBYTE *text      -> text to inspect
 *                : FONT_FORMAT *ff  -> font format for the text
 *
 *  Returns       : STATUS  OK  -> if the text is a valid one
 *                          STATUS_CONTINUE -> if the text has NULL terminator
 *                          NOT_OK  -> If character set does not match at all.
 *
 ******************************************************************************/
static STATUS CheckNullString(UBYTE* string, FONT_FORMAT *ff)
{
    STATUS status = NOT_OK;

    switch(ff->core_font->char_set)
    {
        case CHARSET_ANSI:
            if(string[0] == '\0')
            {
                status = STATUS_CONTINUE;
            }
            else
            {
                status = OK;
            }
            break;
        case CHARSET_UNICODE:
            if((string[0] == '\0') && (string[1] == '\0'))
            {
                status = STATUS_CONTINUE;
            }
            else
            {
                status = OK;
            }
            break;
        default:
            if(string[0] == '\0')
            {
                status = STATUS_CONTINUE;
            }
            else
            {
                status = OK;
            }
            break;
    }
    return (status);
}

/*******************************************************************************
 *
 *  Function Name : TextRenderWithSuffix
 *  Description   : Render the given text string with Suffix (single or double
 *                : byte) into the BITMAP structure provided.
 *
 *  Parameters    : const UBYTE *text      -> text to be rendered
 *                : const FONT_FORMAT *ff  -> font format for the text
 *                : USHORT maxWidth        -> the maximum width allowed for the
 *                                     text bitmap with Suffix
 *                : BITMAP *text_bitmap    -> BITMAP structure for returned bitmap
 *                                     (bits_per_pixel, with and height must be set)
 *                : const UBYTE *suffix    -> ellipse to de added at the end of bitmap
 *                                     if the input string is morethan the maxwidth
 *  Changes       : text_bitmap
 *  Returns       : STATUS
 *
 ******************************************************************************/
STATUS TextRenderWithSuffix(const UBYTE *text, const FONT_FORMAT *ff, USHORT maxWidth, BITMAP *text_bitmap, const UBYTE *suffix)
{
    STATUS status = ERROR;
    UBYTE text_buf[SIZE_OF_TEXTBUF + 1] = {0};
    const UBYTE *c2f_lut = NULL;
    BOOLEAN emphasis_on = FALSE;
    const UBYTE *ptext = text;
    const UBYTE *psuffix = suffix;

    if(ptext != NULL)
    {
        status = PrepareTextString(&ptext, &c2f_lut, ff);

        if (status == OK)
        {
            status = CheckNullString((UBYTE *)ptext, (FONT_FORMAT *)ff);

            if(status == OK)
            {
                switch(ff->core_font->char_set)
                {
                    case CHARSET_ANSI:
                        status = WordFitWithSuffix(ptext, text_buf, sizeof(text_buf), maxWidth, ff, c2f_lut, psuffix);
                        break;
#ifdef DOUBLEBYTE_CHARSET_USED
                    case CHARSET_UNICODE:
                        if(ff->core_font->font_type == TYPE_PANORAMA_FONT)
                        {
#ifdef PANORAMA_FONT_USED
                            status = PanoramaWordFitDBWithSuffix(ptext, text_buf, sizeof(text_buf), maxWidth, ff, psuffix);
#endif
                        }
                        else
                        {
                            status = WordFitDBWithSuffix(ptext, text_buf, sizeof(text_buf), maxWidth, ff, c2f_lut, psuffix);
                        }
                        break;
#endif
                    default:
                        status = WordFitWithSuffix(ptext, text_buf, sizeof(text_buf), maxWidth, ff, c2f_lut, psuffix);
                        break;
                }
                if(status != STATUS_CONTINUE)
                {
                    status = RenderTextBitmap( text_buf, ff, c2f_lut, &emphasis_on, text_bitmap);
                }
            }
        }
    }
    else
    {
        status = STATUS_CONTINUE;
    }
    if(status == STATUS_CONTINUE)
    {
        text_bitmap->height = 0;
        text_bitmap->width = 0;
        text_bitmap->data = NULL;
        status = OK;
    }

    return(status);
}

/*******************************************************************************
 *
 *  Function Name : SuffixFit
 *  Description   : This function stores the font format if there is any change
 *                : in font to the next coming ellipse, in order to avoid
 *                : decoding Suffix everytime
 *  Parameters    : const FONT_FORMAT *font_format -> Font format for taht Suffix
 *                : const UBYTE *c2f_lut           -> Colour look up table
 *                : UBYTE **psuffix                -> Ellipse string
 *  Changes       : NONE
 *  Returns       : Suffix_Width
 *
 ******************************************************************************/
static USHORT SuffixFit(const FONT_FORMAT *font_format, const UBYTE *c2f_lut, const UBYTE *psuffix)
{
    const UBYTE *t_suffix = psuffix;
    UBYTE *text_buf = f_suffix_buf;
    UBYTE suffix_width = 0;

    while(*t_suffix)
    {
        suffix_width += CharWidth(t_suffix, font_format, c2f_lut);
        *(text_buf++) = *(t_suffix++);
    }
    *text_buf = 0x00;
    return suffix_width;
}
#ifdef DOUBLEBYTE_CHARSET_USED
/*******************************************************************************
 *
 *  Function Name : SuffixFitDB
 *  Description   : This function stores the font format if there is any change
 *                : in font to the next coming ellipse, in order to avoid
 *                : decoding Suffix everytime
 *  Parameters    : const FONT_FORMAT *font_format -> Font format for taht Suffix
 *                : UBYTE *psuffix                -> Ellipse string
 *  Changes       : NONE
 *  Returns       : Suffix_Width
 *
 ******************************************************************************/
static USHORT SuffixFitDB(const FONT_FORMAT *font_format, const UBYTE *psuffix)
{
    USHORT string_width = 0;
    UBYTE suffix_buf[SUFFIX_WIDTH + 2];  /* suffix buffer (considering "..." as max suffix)*/
    UBYTE copy_bytes = 1;

    while(((psuffix[copy_bytes] != 0x00) || (psuffix[copy_bytes + 1] != 0x00)) && (copy_bytes < 7))
    {
        copy_bytes += 2;
    }
    (void)memcpy(suffix_buf, psuffix + 1, copy_bytes - 1);
    suffix_buf[copy_bytes] = '\0';
    suffix_buf[copy_bytes - 1] = '\0';

    switch(font_format->core_font->font_type)
    {
#ifdef PANORAMA_FONT_USED
        case TYPE_PANORAMA_FONT:
            (void)PANORAMA_GetStringWidth(suffix_buf, font_format, &string_width);
            break;
#endif
        case TYPE_DOUBLE_BYTE_BM_FONT:
            string_width = StringWidthDBBm(suffix_buf, font_format);
            break;
        default:
            break;
    }
    return string_width;
}
#endif
/*******************************************************************************
 *
 *  Function Name : WordFitWithSuffix (Single Byte Text)
 *  Description   : This function Takes a string and will extract enough
 *                  characters to word fill the width specified.
 *                  Destination will be NULL terminated within space allocated.
 *
 *                : returns the text buffer
 *
 *  Parameters    : const UBYTE *pt_in -> The string to read from
 *                : UBYTE *t_out  -> The string to copy chars to
 *                : USHORT len    -> The max. number of chars that can be copied
 *                : USHORT width  -> The width the string must fit into
 *                : const FONT_FORMAT *font_format -> The font to be used
 *                : const UBYTE *c2f_lut           -> Colour lookup Table
 *                : UBYTE *psuffix                -> Ellipse to be added at
 *                                    the end of text buffer if the source string is
 *                                    not fit into the maxwidth.
 *  Changes       : t_out -> text rendered to text buffer
 *  Returns       : STATUS - OK  -> Successfully rendered to Bitmap
 *                          ERROR -> If writing to buffer fails
 *                          NOT_OK -> if the buffer size exactly fits number of chars
 *                          STATUS_CONTINUE -> in case of a bitmap cannot be prepared
 *
 ******************************************************************************/
static STATUS WordFitWithSuffix(const UBYTE *pt_in, UBYTE *t_out, USHORT len, USHORT width, const FONT_FORMAT *font_format, const UBYTE *c2f_lut, const UBYTE *psuffix)
{
    const UBYTE *t_in = NULL;
    UBYTE *t_in_loc = NULL;
    USHORT bytes_read = 0;
    USHORT total_width = 0;
    UBYTE char_width = 0, remain_char_width = 0;
    UBYTE *t_suffix_buf = f_suffix_buf;
    UBYTE copy_bytes[3] = {0};
    STATUS status = ERROR;
    ULONG length = 0;
    SHORT effective_width = (SHORT)width;
    BOOLEAN is_font_format_changed = FALSE;

    t_in = pt_in;
    t_in_loc = copy_bytes;

    if(memcmp(&f_current_suffix_font, font_format, sizeof(FONT_FORMAT)))/* if the font is same then core doesn't decode suffix everytime Assuming that we are getting "..." */
    {
        (void)memcpy(&f_current_suffix_font, font_format, sizeof(FONT_FORMAT));
        is_font_format_changed = TRUE;
    }
    if ((TRUE == is_font_format_changed) || !f_suffix_width_fs)
    {
        f_suffix_width_fs = SuffixFit(&f_current_suffix_font, c2f_lut, psuffix);
    }

    effective_width =(SHORT)(effective_width - f_suffix_width_fs);

    /*
     * This is to check if the character size is less than the suffix width.
     * Application can send single characters where the size can be less than the suffix width.
     */
    if(effective_width < 0)
    {
        /* Assign the width allocated by the application. If application allocated width is
           greater than the short characters width, it should be rendered on screen.*/
        effective_width = (SHORT)width;

        /* Make sure the ellipse does not get displayed, since the effective width is less than 0;
           which means there is not enough space to accomoodate ellipse. */
        f_suffix_width_fs = 0;
    }
    if(effective_width >= 0)
    {
        while((bytes_read<len)&&(*t_in)&&(*t_in != DVB_NEW_LINE_SB)) /* copy characters until full width is used */
        {
            char_width = CharWidth(t_in, font_format, c2f_lut);
            if((total_width + char_width) > effective_width)
            {
                length = strlen((char*)t_in);

                if((length > 0) && (length < 3)) /* This is to fit either suffix or the last characters */
                {
                    (void)memcpy((char*)t_in_loc, (char*)t_in, length);
                    t_in_loc[length] = 0;
                    while(*t_in)
                    {
                        remain_char_width += CharWidth(t_in, font_format, c2f_lut);
                        t_in++;
                    }
                    if((total_width + remain_char_width) <= (effective_width + f_suffix_width_fs)) /* The last few characters are exact fit to the given width */
                    {
                        while(*t_in_loc)
                        {
                            *(t_out++) = *(t_in_loc++);
                            bytes_read++;
                        }
                        total_width += remain_char_width;
                        break;
                    }
                }
                /* If the last few char's are not exact fit then add suffix*/
                while((bytes_read<len)&&(*t_suffix_buf)&&(total_width < width))
                {
                    total_width += CharWidth(t_suffix_buf, font_format, c2f_lut);
                    *(t_out++) = *(t_suffix_buf++);
                    bytes_read++;
                }
                break;
            }
            else
            {
                total_width += char_width;
            }
            *(t_out++) = *(t_in++);
            bytes_read++;
        }
    }
    /*  there are three exit routes from this loop */
    /*   reached end of string *tin = NULL  - return OK */
    /*   not enough space to render the complete string */
    /*   run out of character space in output string (this should never happen, but null terminate and return an error */
    /*   hit a DVB CR.  this is the line break so return error */

    if(effective_width < 0)
    {
        *t_out = (UBYTE)'\0';
        status = STATUS_CONTINUE;
    }
    else if((!*t_in) || (!*t_in_loc) || (!*t_suffix_buf))
    {
        *t_out = (UBYTE)'\0';
        status = OK;
    }
    else if(*t_in == DVB_NEW_LINE_SB)
    {
        pt_in += bytes_read + 1;  /* point back to the next char after the CR */
        *t_out = (UBYTE)'\0';
        status = NOT_OK;
    }
    else if ((total_width + remain_char_width) > effective_width)
    {
        /* don't draw further than we have space, but don't wrap either... */
        *t_out = (UBYTE)'\0';
        status = OK;
    }
    else if(bytes_read == len)
    {
        *t_out = (UBYTE)'\0';
        status = NOT_OK;
    }

    return (status);
}
#ifdef DOUBLEBYTE_CHARSET_USED
/*******************************************************************************
 *
 *  Function Name : WordFitDBWithSuffix (Double Byte Text)
 *  Description   : This function Takes a string and will extract enough
 *                  characters to word fill the width specified.
 *                  Destination will be NULL terminated within space allocated.
 *
 *                : returns the text buffer
 *
 *  Parameters    : const UBYTE *string -> The string to read from
 *                : UBYTE *t_out  -> The string to copy chars to
 *                : USHORT len    -> The max. number of chars that can be copied
 *                : USHORT width  -> The width the string must fit into
 *                : const FONT_FORMAT *font_format -> The font to be used
 *                : const UBYTE *c2f_lut           -> Colour lookup Table
 *                : UBYTE *psuffix                -> Ellipse to be added at
 *                                    the end of text buffer if the source string is
 *                                    not fit into the maxwidth.
 *  Changes       : t_out -> text rendered to text buffer
 *  Returns       : STATUS - OK  -> Successfully rendered to Bitmap
 *                          ERROR -> If writing to buffer fails
 *                          NOT_OK -> If the font type is not supported
 *                          STATUS_CONTINUE -> in case of a bitmap cannot be prepared
 *
 ******************************************************************************/
static STATUS WordFitDBWithSuffix(const UBYTE *string, UBYTE *t_out, USHORT len, USHORT fit_width, const FONT_FORMAT *font_format, const UBYTE *c2f_lut, const UBYTE *psuffix)
{
    const UBYTE *t_in = NULL;
    USHORT newline = 0;
    USHORT bytes_read = 0;
    USHORT total_width = 0;
    UBYTE char_width = 0, remain_char_width = 0;
    UBYTE *suffix_buff = (UBYTE*)psuffix;
    UBYTE t_in_loc[MAX_CHARS_APPEND] = {0};
    STATUS status = ERROR;
    USHORT length = 0;
    USHORT spl_index = 0; /* it is a special index which can be initialized anywhere and can be used */
    SHORT effective_width = (SHORT)fit_width;
    BOOLEAN is_font_format_changed = FALSE;

    t_in = string;

    if(memcmp(&f_current_suffix_font, font_format, sizeof(FONT_FORMAT)))/* if the font is same then core doesn't decode suffix everytime Assuming that we are getting "..." */
    {
        (void)memcpy(&f_current_suffix_font, font_format, sizeof(FONT_FORMAT));
        is_font_format_changed = TRUE;
    }
    if ((TRUE == is_font_format_changed) || !f_suffix_width_fs)
    {
        f_suffix_width_fs = SuffixFitDB(&f_current_suffix_font, psuffix);
    }

    effective_width = (SHORT)(effective_width - f_suffix_width_fs);
    /*
     * Check if the string size is less than the suffix - ellipse's("...") width. This happens
     * when Application sends single characters, the size of which can be less than the sufix width.
     */
    if(effective_width < 0)
    {
        /* Assign the width allocated by the application. If application allocated width is
           greater than the short characters width, it should be rendered on screen.*/
        effective_width = (SHORT)fit_width;

        /* Make sure the ellipse does not get displayed, since the effective width is less than 0;
           which means there is not enough space to accomoodate ellipse. */
        f_suffix_width_fs = 0;
    }

    if(effective_width >= 0)
    {
        spl_index = 0;

        while(bytes_read < (len - 2)) /* copy characters until full width is used */
        {
            /* end of string */
            if((*t_in == 0) && (*(t_in + 1) == 0))
            {
                break;
            }

            /* DVB cr */
            newline = (USHORT)((*t_in << 8) & 0xFF00);
            newline += *(t_in +1);

            if(newline == DVB_NEW_LINE_DB)
            {
                bytes_read += 2;
                break;
            }

            /* too long */
            char_width = CharWidth(t_in, font_format, c2f_lut);
            if((total_width + char_width) > effective_width)
            {
                if(*t_in == DVB_UNICODE_PRE)
                {
                    (void)DvbStrLen(t_in, &length);
                }
                else
                {
                    while ((t_in[spl_index] != 0x00) || (t_in[spl_index+1] != 0x00))
                    {
                        spl_index+=2;
                    }
                    length = spl_index;
                }

                if((length > 0) && (length < 5)) /* This is to fit either suffix or the last characters */
                {
                    (void)memcpy((char*)t_in_loc, (char*)t_in, length);
                    t_in_loc[length] = '\0';
                    t_in_loc[length + 1] = '\0';
                    spl_index = 0;
                    while((t_in[spl_index] != 0x00) || (t_in[spl_index + 1] != 0x00))
                    {
                        remain_char_width += CharWidth(&(t_in[spl_index]), font_format, c2f_lut);
                        spl_index += 2;
                    }
                    spl_index = 0;
                    if((total_width + remain_char_width) <= (effective_width + f_suffix_width_fs)) /* The last few characters are exact fit to the given width */
                    {
                        while((bytes_read < (len - 2)) && ((t_in_loc[spl_index] != 0x00) || (t_in_loc[spl_index + 1] != 0x00)))
                        {
                            *(t_out++) = t_in_loc[spl_index];
                            *(t_out++) = t_in_loc[spl_index + 1];
                            spl_index += 2;
                            bytes_read += 2;
                        }
                        total_width += remain_char_width;
                        break;
                    }
                }
                /* If the last few char's are not exact fit then add suffix*/
                spl_index = 1;
                while((bytes_read < (len - 2)) && (total_width < fit_width))
                {
                    if((suffix_buff[spl_index] != 0x00) || (suffix_buff[spl_index + 1] != 0x00))
                    {
                        total_width += CharWidth(&(suffix_buff[spl_index]), font_format, c2f_lut);
                        if(total_width > fit_width)
                        {
                            break;
                        }
                        *(t_out++) = suffix_buff[spl_index];
                        *(t_out++) = suffix_buff[spl_index + 1];
                        bytes_read += 2;
                        spl_index+=2;
                    }
                    else
                    {
                        break;
                    }
                }
                break;
            }
            else
            {
                total_width += char_width;
            }
            *(t_out++) = *(t_in++);
            bytes_read++;
            *(t_out++) = *(t_in++);
            bytes_read++;
        }
    }
    /*  there are three exit routes from this loop */
    /*   reached end of string *tin = NULL  - return OK */
    /*   not enough space to render the complete string */
    /*   run out of character space in output string (this should never happen, but null terminate and return an error */
    /*   hit a DVB CR.  this is the line break so return error */
    if(effective_width < 0)
    {
        *t_out++ = (UBYTE)'\0';
        *t_out = (UBYTE)'\0';
        status = STATUS_CONTINUE;
    }
    else if((*t_in == 0) && (*(t_in + 1) == 0))
    {
        *t_out++ = (UBYTE)'\0';
        *t_out = (UBYTE)'\0';
        status = (OK);
    }
    else if((*suffix_buff == 0) && (*(suffix_buff + 1) != 0))
    {
        *t_out++ = (UBYTE)'\0';
        *t_out = (UBYTE)'\0';
        status = (OK);
    }
    else if (newline == DVB_NEW_LINE_DB)
    {
        *t_out++ = (UBYTE)'\0';
        *t_out = (UBYTE)'\0';
        status = (NOT_OK);
    }
    else if ((total_width + remain_char_width) > effective_width)
    {
        /* don't draw further than we have space, but don't wrap either... */
        *t_out++ = (UBYTE)'\0';
        *t_out = (UBYTE)'\0';
        status = OK;
    }
    else if(bytes_read == len)
    {
        *t_out++ = (UBYTE)'\0';
        *t_out = (UBYTE)'\0';
        status = NOT_OK;
    }
    else
    {
        /* don't draw further than we have space, but don't wrap either... */
        *t_out++ = (UBYTE)'\0';
        *t_out = (UBYTE)'\0';
        status = (OK);
    }

    return (status);
}
#ifdef PANORAMA_FONT_USED
/*******************************************************************************
 *
 *  Function Name : PanoramaWordFitDBWithSuffix (Double Byte Text)
 *  Description   : This function Takes a string and will extract enough
 *                  characters to word fill the width specified.
 *                  Destination will be NULL terminated within space allocated.
 *
 *                : returns the text buffer
 *
 *  Parameters    : const UBYTE *string -> The string to read from
 *                : UBYTE *t_out  -> The string to copy chars to
 *                : USHORT len    -> The max. number of chars that can be copied
 *                : USHORT width  -> The width the string must fit into
 *                : const FONT_FORMAT *font_format -> The font to be used
 *                : UBYTE *psuffix                -> Ellipse to be added at
 *                                    the end of text buffer if the source string is
 *                                    not fit into the maxwidth.
 *  Changes       : t_out -> text rendered to text buffer
 *  Returns       : STATUS - OK  -> Successfully rendered to Bitmap
 *                          ERROR -> If writing to buffer fails
 *                          NOT_OK -> If the font type is not supported
 *                          STATUS_CONTINUE -> in case of a bitmap cannot be prepared
 *
 ******************************************************************************/
static STATUS PanoramaWordFitDBWithSuffix(const UBYTE *string, UBYTE *t_out, USHORT len, USHORT fit_width, const FONT_FORMAT *font_format, const UBYTE *psuffix)
{
    USHORT *string_buffer = NULL;
    ULONG char_count_temp = 0;
    SHORT effective_fitwidth;
    ULONG char_count = 0;
    ULONG bytes_count = 0;
    ULONG index = 0;
    USHORT str_width_temp = 0;
    USHORT string_width = 1;
    ULONG total_chars;
    USHORT suffix_ind = 1;
    USHORT length = 0;
    USHORT buff_index;
    USHORT text_in_buffer[SIZE_OF_TEXTBUF + 1];
    UBYTE *ptr = NULL;
    STATUS status = ERROR;
    USHORT bytes_read = 0;

    /* if the font is same then core doesn't decode suffix everytime Assuming that we are getting "..." */
    if(memcmp(&f_current_suffix_font, font_format, sizeof(FONT_FORMAT)))
    {
        (void)memcpy(&f_current_suffix_font, font_format, sizeof(FONT_FORMAT));
        f_suffix_width_fs = SuffixFitDB(&f_current_suffix_font, psuffix);
    }
    effective_fitwidth = (SHORT)(fit_width - f_suffix_width_fs);

    if(effective_fitwidth >= 0)
    {
        while(string[bytes_count]!= 0x00 || string[bytes_count+1]!= 0x00)
        {
            bytes_count+=2;
        }
        char_count = (bytes_count/2);
        for (buff_index = 0; (buff_index < char_count); buff_index++)
        {
            text_in_buffer[buff_index] = (((USHORT)string[length+1]) << 8 ) | string[length];
            length+=2;
        }
        text_in_buffer[char_count] = 0x00;

        (void)PANORAMA_GetStringWidth((UBYTE *)text_in_buffer, font_format, &string_width);

        status = ERROR; /* This is to confirm that string is written to the text buffer */
        if(string_width <= fit_width)
        {
            /* This bytes_read is to check for maximum length of the buffer */
            while(((string[index]!= 0) || (string[index+1]!= 0))&&(bytes_read < (len - 2)))
            {
                t_out[index] = string[index];
                t_out[index+1] = string[index+1];
                index+=2;
                bytes_read+=2;
            }
            t_out[index] = 0;
            t_out[index+1] = 0;
            status = OK;
        }
        else
        {
            char_count_temp = (char_count * (USHORT)effective_fitwidth * 50)/(string_width * 100); /* Take 50% of the string */

            string_buffer = GUIMalloc(3*(char_count+1));
            if(string_buffer != NULL)
            {
                for( ; (char_count_temp < char_count) && text_in_buffer[char_count_temp] ;char_count_temp++)
                {
                    for (buff_index = 0; buff_index < char_count_temp; buff_index++)
                    {
                        string_buffer[buff_index] = ((USHORT)(text_in_buffer[buff_index] >> 8)) | ((USHORT)(text_in_buffer[buff_index] << 8));
                    }

                    string_buffer[char_count_temp] = 0; /* Mark end of String  */

                    (void)PANORAMA_GetStringWidth((UBYTE *)string_buffer, font_format, &str_width_temp);

                    if( effective_fitwidth <= str_width_temp)
                    {
                        break;
                    }
                }
                string_buffer[char_count_temp-1] = 0; /* Mark end of String  */
                total_chars = char_count_temp;

                ptr = (UBYTE *)string_buffer;
                /* This bytes_read is to check for maximum length of the buffer */
                while((index < ((total_chars * 2) - 2)) && (bytes_read < (len - 2)))
                {
                    t_out[index] = ptr[index+1];
                    t_out[index + 1] = ptr[index];
                    index+=2;
                    bytes_read += 2;
                }
                /* This bytes_read is to check for maximum length of the buffer */
                while(((psuffix[suffix_ind]!= 0) || (psuffix[suffix_ind+1]!= 0)) && (bytes_read < (len - 2)))
                {
                    ((t_out))[index] = ((psuffix)) [suffix_ind];
                    ((t_out))[index+1] = ((psuffix)) [suffix_ind+1];
                    index+=2;
                    suffix_ind+=2;
                    bytes_read += 2;
                }
                t_out[index] = 0;
                t_out[index+1] = 0;

                GUIFree(string_buffer);
                status = OK;
            }
        }
    }
    else
    {
        status = STATUS_CONTINUE;
    }
    return (status);
}
#endif /* PANORAMA_FONT_USED */
#endif /* DOUBLEBYTE_CHARSET_USED */


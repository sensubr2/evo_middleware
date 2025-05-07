/*****************************************************************************
*  Copyright (c) 1995 - 2005  : NDS Limited
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this code and related documentation is vested in NDS Limited
*  and may not be used except in accordance with the terms of the licence that you
*  have entered into with NDS Limited.
*  Use of this material without an express licence from NDS Limited shall be an
*  infringement of copyright and any other intellectual property rights that may
*  be incorporated with this material.
******************************************************************************
*
*  Project Name        :    Closed Captioning
*  Task/Module Name    :    Font Management
*  File Name           :    ccfont.c
*  Author              :    Luc Kennedy-Lamb
*  Creation Date       :    Mon 11 April 2005
*
*  Description         :    Closed Captioning Font Management
*
*                           This module is designed to implement the font
*                           management interface to the CC render task.  If
*                           the underlying font engine changes, only this
*                           sub-system needs to be re-implemented.
*
*                           Currently designed for direct FontFusion interface.
*
******************************************************************************
*
*  Modification History
*  --------------------
*
*  $Revision:   1.23  $$Author:   charreta  $$Date:   Feb 23 2007 16:04:16  $
*
******************************************************************************/

#include <stdio.h>
#include <string.h>

#include "type.h"
#include "ucos.h"
#include "apitype.h"
#include "apixdbg.h"

#include "cctypes.h"
#include "hditype.h"
#include "hdivideo.h"

#include "cmi_cmm.h"
#include "scrnman.h"
#include "apigui.h"
#include "xtvtypes.h"
#include "apicc.h"
#include "coregui.h"
#include "guiheap.h"
#include "gfxwrap.h"
#include "ccgfx.h"
#include "ffsif.h"
#include "hdiosd.h"
#include "cc.h"
#include "ccfont.h"

/* subtitle file includes*/
#include "sttype.h"
#include "stadtrg.h"
#include "stadtpg.h"
#include "stcbwrp.h"

#include <stdarg.h>
#include "ccdebug.h"
#include "coredbg.h"

#include "apigui.h"
#include "apigui32.h"


/******************************************
 *
 * Macros
 *
 ******************************************/

/* Number of CC fonts */
#define CC_NUM_FONTS                    8

/* Number of unique font sizes */
#define CC_NUM_POINT_SIZES              3

#define CC_GET_SAFE_PEN_SIZE(pen_size)     (((pen_size) > 2) ? 2 : (pen_size))
#define CC_GET_SAFE_PEN_STYLE(font_style)     (((font_style) > 7) ? 0 : (font_style))


/***********************************/
/* CC Font Engine Interface Macros */

extern SUB_CB_ACTIONS sub_cb_actions;

/******************************************
 *
 * Typedefs
 *
 ******************************************/
typedef struct {
    USHORT width;
    USHORT height;
}MAX_FONT_DIMENSIONS;

/******************************************
 *
 * Local Static Variables
 *
 ******************************************/
/* Array of maximum character widths and height */
static MAX_FONT_DIMENSIONS f_arr_max_char_width[CC_NUM_FONTS][CC_NUM_POINT_SIZES] = {{{0}}};

/* ULive01713769 : The global varibale is changed to CLIENT_FONT_EX, to hold the whole configuration values set from engine */
/* List of fonts for each style and size. */
static CLIENT_FONT_EX *f_cc_font_mapping_table[CC_NUM_FONTS] = {0};

/* CC Font structure */
static CC_FONT_CFG cc_default_font = {0};

/* const array of font point sizes */
static const UBYTE f_arr_point_sizes[CC_NUM_POINT_SIZES]=
{
    23, /* Small */
    32, /* Standard */
    40, /* Large */
};

CORE_FONT * ccFontGetFont(USHORT font_style);
UBYTE ccFontGetPointSize(USHORT pen_size);
UBYTE ccFontGetRegisteredPointSize(USHORT font_style);

/******************************************
 *
 * Local Static Functions
 *
 ******************************************/

/****************************************************************************
 *
 *  Function Name : ccFontSetFonts
 *  Description   : Sets the fonts that closed captions must use for display.
 *                  The structure passed contains (7 style * 3 sizes) = 21
 *                  individual font defintions.
 *
 *  Arguments In  : default_font        The default font style
 *                  font1               Font style 1
 *                  font2               Font style 2
 *                  font3               Font style 3
 *                  font4               Font style 4
 *                  font5               Font style 5
 *                  font6               Font style 6
 *                  font7               Font style 7
 *
 *  Modifies      : Internal list of CC font mappings.
 *
 *  Returns       : OK      Fonts accepted.
 *                  ERROR   One or more fonts were not accepted or missing.
 *
 ******************************************************************************/
STATUS ccFontSetFonts(CLIENT_FONT_EX *default_font, CLIENT_FONT_EX *font1,
                              CLIENT_FONT_EX *font2, CLIENT_FONT_EX *font3,
                              CLIENT_FONT_EX *font4, CLIENT_FONT_EX *font5,
                              CLIENT_FONT_EX *font6, CLIENT_FONT_EX *font7)
{
    STATUS ret = NOT_OK;

    /* Validate all fonts in the list */
    /* CORE_FONT pointer must not be NULL
     * and must be of the correct TYPE_CCAPTION_FONT type.
     */
    if((default_font) && (font1) && (font2) && (font3) && (font4) && (font5) && (font6) && (font7))
    {
        /* Assign to the font mapping table */
        f_cc_font_mapping_table[0] = default_font;
        f_cc_font_mapping_table[1] = font1;
        f_cc_font_mapping_table[2] = font2;
        f_cc_font_mapping_table[3] = font3;
        f_cc_font_mapping_table[4] = font4;
        f_cc_font_mapping_table[5] = font5;
        f_cc_font_mapping_table[6] = font6;
        f_cc_font_mapping_table[7] = font7;

        CCDISP_DBG((CORE_SEVERITY_NONE,
                    INS_FILE_LINE,
                    "ccFontSetFonts",
                    "Setting fonts Font Types default_font %d %d %d %d %d %d %d %d",
                    default_font->core_font->font_type,
                    font1->core_font->font_type,
                    font2->core_font->font_type,
                    font3->core_font->font_type,
                    font4->core_font->font_type,
                    font5->core_font->font_type,
                    font6->core_font->font_type,
                    font7->core_font->font_type));
        ret = OK;
    }

    return ret;
}

CORE_FONT * ccFontGetFont(USHORT font_style)
{
    UBYTE safe_pen_style = CC_GET_SAFE_PEN_STYLE(font_style);

    return (f_cc_font_mapping_table[safe_pen_style]->core_font);
}

UBYTE ccFontGetRegisteredPointSize(USHORT font_style)
{
    UBYTE safe_pen_style = CC_GET_SAFE_PEN_STYLE(font_style);

    return (f_cc_font_mapping_table[safe_pen_style]->point_size);
}

UBYTE ccFontGetPointSize(USHORT pen_size)
{
    UBYTE safe_pen_size = CC_GET_SAFE_PEN_SIZE(pen_size);

    return (f_arr_point_sizes[safe_pen_size]);
}


STATUS ccFontSetMaxCharDimensions(void)
{
    FONT_FORMAT_TRUECOLOUR ff;
    UBYTE  string[CCGFX_MAX_STRING_LEN] = {0,0,0,0,0,0,0,0};
    USHORT temp_width = 0;
    USHORT temp_height = 0;
    eCCGFX_FONTSTYLE font_style;
    eCCGFX_PENSIZE pen_size;
    STATUS ret_status = OK;
    /* ULive01713769 : function pointer to hold the function to get pointer size based on font */
    UBYTE (*PTempccFontGetPointSize)(USHORT) = NULL;

    /* initialize the array */
    memset((void *)f_arr_max_char_width, 0, sizeof(f_arr_max_char_width));

    /* Loop through all supported font styles */
    for(font_style = fs0_Default; font_style <= fs7_SmallCaps; font_style++)
    {
        /* Get font */
        ff.core_font = ccFontGetFont((USHORT)font_style);
        if (ff.core_font == NULL)
        {
            CCDISP_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"ccFontSetMaxCharDimensions","Registered Font Is NULL"));
            continue; /* No font configured for rendering */
        }

        /* ULive01713769 : for Bit Map font get the registered point size, get the standard font size for other fonts */
        PTempccFontGetPointSize = (ff.core_font->font_type == TYPE_BM_FONT) ? ccFontGetRegisteredPointSize : ccFontGetPointSize;

        /* Loop through all supported pen sizes */
        for(pen_size = eSmall; pen_size < ePenSizeDefault; pen_size++)
        {
            ff.point_size = PTempccFontGetPointSize((USHORT)pen_size);
            ff.font_style = FONT_STYLE_BOLD | FONT_STYLE_ITALIC | FONT_STYLE_UNDERLINE; /* FONT_STYLE_ANY; */
            ff.line_spacing = 0;
            ff.emphasis_bg = 0;
            ff.emphasis_fg = 0;
            ff.scaling_factor = SCALE_1_1;
            ff.justification = JUSTIFY_LEFT;
            ff.edgeEffect.type = DROP_SHADOW_LEFT;
            ff.edgeEffect.boarderColor1 = 0xFFFF0000;
            ff.edgeEffect.boarderColor2 = 0xFF00FF00;

            ret_status = sub_cb_actions.SubCbActionGetFontHeight(&temp_height, (void *)&ff);

            /* ULive01473916 */
            ret_status = ccgfxPrepareStringBasedOnFontType(
                        ff.core_font->font_type,
                        'W', string);
            CCDISP_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"ccFontSetMaxCharDimensions",
                  "ccgfxPrepareStringBasedOnFontType ret_status : %d", ret_status));
            if((OK == ret_status) &&
                (OK == (ret_status = sub_cb_actions.SubCbActionGetStringWidth(&temp_width, string, (void *)&ff))))
            {
                CCDISP_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"ccFontSetMaxCharDimensions","font_style = %d pen_size = %d temp_width = %d temp_height = %d",font_style, pen_size, temp_width, temp_height));
                f_arr_max_char_width[font_style][pen_size].width  = temp_width;
                f_arr_max_char_width[font_style][pen_size].height = temp_height;
            }
            else if (FEATURE_NOT_SUPPORTED == ret_status)
            {
                CCDISP_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"ccFontSetMaxCharDimensions","Failed, Graphics interfaces not supported"));
                return NOT_OK;
            }
            else
            {
                CCDISP_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"ccFontSetMaxCharDimensions","Getting Font dimensions failed "));
            }
        }
    }
    return OK;
}

/****************************************************************************
 *
 *  Function Name : ccFontGetMaxCharDimensions
 *  Description   : Gets the maximum pixel width and heigt for a character
 *                  rendered in a specific font style and size.
 *
 *  Arguments In  : font_style   Specifies the font style
 *                       : pen_size     Specifies the pen size
 *
 *  Modifies      :
 *  Returns       : width       the maximum character width
 *                    : height      the maximum character height
 *
 ******************************************************************************/
void ccFontGetMaxCharDimensions(USHORT font_style, USHORT pen_size, USHORT *width, USHORT *height)
{
    UBYTE safe_pen_size = CC_GET_SAFE_PEN_SIZE(pen_size);
    UBYTE safe_pen_style = CC_GET_SAFE_PEN_STYLE(font_style);

    *width = f_arr_max_char_width[safe_pen_style][safe_pen_size].width;
    *height= f_arr_max_char_width[safe_pen_style][safe_pen_size].height;
}

/****************************************************************************
 *
 * Function Name: CCGetFont
 *
 * Description: Gets the font configurated for this font style
 *
 * Parameters: font_style     The font Style ID to get
 *                    pen_size     Pen size for font
 *
 * Changes:
 *
 * Returns: Pointer to cc font structure , if found or else NULL
 *
 ***************************************************************************/
CC_FONT_CFG * CCGetFont(USHORT font_style, USHORT pen_size)
{

    if(NULL == (cc_default_font.font = ccFontGetFont(font_style)))
    {
        /* If CORE_FONT for the corresponding style is not found, return NULL*/
        return NULL;
    }
    /* ULive01713769: to get the point size registered from engine, 
        instead of giving the default point size, only in case of Bit Map Font */
    /* Currently TYPE_BM_FONT is supported and as TYPE_DOUBLE_BYTE_BM_FONT is not supported, 
        changes are not done for TYPE_DOUBLE_BYTE_BM_FONT */

    cc_default_font.point_size = (cc_default_font.font->font_type == TYPE_BM_FONT)? 
            ccFontGetRegisteredPointSize(font_style) : ccFontGetPointSize(pen_size) ;

    return &cc_default_font;
}


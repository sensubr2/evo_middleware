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
*  Project Name          : Core 4.2
*  Task/Module Name : SUBTITLE (Closed Captions)
*  File Name               : ccGfxRender.c
*  Author                    : Andy Bolt
*  Originated               :
*
*  Description              : Renders closed captions
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.1  $$Author:   charreta  $$Date:   Feb 23 2007 16:04:16  $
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
/* intra module includes */
#include "ccutil.h"
#include "parser.h"

/*#include "mw_debug.h"*/

extern SUB_CB_ACTIONS sub_cb_actions;


/*==========================================================================
File scope constant definitions.
=========================================================================*/

#ifdef CC_4BPP
/* We need to implement 8 solid colours, 8 translucent colours and 'transparent'. */
/* This requires us to use 17 palette entries out of the 16 available. To                */
/* overcome this problem we will actually only implement 7 translucent colours    */
/* and hope this is OK. This constant defines the index of the (solid version of      */
/* the) colour to steal from cc_palette. It should be in the range 0 - 7.                 */
#define COLOUR_TO_STEAL_TO_DO_TRANSPARENCY 7

#define TRANSLUCENT(palette_pos) (((palette_pos)==COLOUR_TO_STEAL_TO_DO_TRANSPARENCY)?(palette_pos):((palette_pos) + 8))

#define TRANSPARENT (COLOUR_TO_STEAL_TO_DO_TRANSPARENCY + 8)
#else
#define TRANSLUCENT(palette_pos) ((palette_pos) + 8)

#define TRANSPARENT 16 /* TODO */
#endif

#if 0
#define HONOR_LEFTJUST_SPECIAL_CASES            0 /* SP 20/9/2004 - Prevent sending a new bitmap to EPG for every new left justified character rendered */
#else
#define HONOR_LEFTJUST_SPECIAL_CASES            1 /* SGS 17112004 - Sending a new bitmap to EPG for every new left justified character rendered */
#endif

#define LINE_BREAK_SPL_CHAR   (0x0008)      /* As per the CC608 standard, '0x14 0x72' misc control code doesnt represent anything.
                                             * But VBI CC decoder converts it as LINE BREAK command, which is not handled in CORE.
                                             * So we are adding the support to handle this as Line Break
                                             */
    /* Number of CC fonts */
#define CC_NUM_FONTS                    8

#define CC_BLANK_SPACE_CHAR_CODE    0x0020
    /* Number of unique font sizes */
#define CC_NUM_POINT_SIZES              3

UBYTE cc_4_to_255_color_map[4] = {0x0, 0x55, 0xAA, 0xFF}; /* Array map to convert two bit color information to corresponding 256 look up information */

UBYTE cc_4_to_255_alpha_map[4] = {0xFF, 0xFF, 0x7F, 0x0}; /* Array map to convert two bit color information to corresponding 256 look up information */

#define UPGRADE_COL(pubByte) (cc_4_to_255_color_map[((pubByte  >> 4) & 0x03)] << 16 | \
                                cc_4_to_255_color_map[((pubByte >> 2) & 0x03)] << 8 | \
                                cc_4_to_255_color_map[(pubByte & 0x03)])
#define UPGRADE_ALPHA(pubByte) (cc_4_to_255_alpha_map[pubByte & 0x03] << 24)
/*==========================================================================
File scope macros.
=========================================================================*/

/* Convert RGB and opacity to OSDYUVCOLOUR */
#define RGBO_TO_YUVO(r,g,b,o) {(UBYTE)((r)*0.299 + (g)*.587 + (b)*.114), \
                               (UBYTE)(-(r)*.169 - (g)*.332 + (b)*.500 + 128), \
                               (UBYTE)((r)* .500 - (g)*.419 - (b)*.0813 + 128), \
                               (o)}

/*=========================================================================
Private (i.e. file scope) structures/unions & typedef's.
NB. All structures/unions must be typedef'd.
=========================================================================*/

/*=========================================================================
File scope function prototypes.
=========================================================================*/

UBYTE PRV_CCGFX_RENDER_GetEdgeType(UBYTE * pubByte);

/*=========================================================================
Local (i.e. static ) variables.
=========================================================================*/

#define MAX_FONTS   8

/* 708 specifies 3 possible palettes. One with 8 entries, one with 22 and one with */
/* 64. Since we aer using 16 colour OSD areas we must use the 8 entry version      */
/* which is defined as follows:                                                    */
/*
    Color   Red     Green   Blue
    Black   0       0       0
    White   2       2       2
    Red     2       0       0
    Green   0       2       0
    Blue    0       0       2
    Yellow  2       2       0
    Magenta 2       0       2
    Cyan    0       2       2   */
/* The colours received in this module are encoded in a RGB(2,2,2) format in a     */
/* single byte (giving a numerical range of 0 - 64). This will be mapped down to 8 */
/* colours via the following lookup table.                                         */
/* The RGB encoding looks like this: RGB222(r,g,b)  (((r)<<4) | ((g)<<2) | (b))    */
/* The rules for downconversion are:                                               */
/*  - All one (1) values are to be changed to 0                                    */
/*  - All two (2) values are to remain unchanged                                   */
/*  - All three (3) values are to be changed to 2                                  */

#if 0
#else
#define NUM_PALETTE_ENTRIES_USED 17
const OSDYUVCOLOUR cc_palette[256] = {

    /* Solid colors */
    RGBO_TO_YUVO(  0,  0,  0,0xFF),  /* 0 Black */
    RGBO_TO_YUVO(170,170,170,0xFF),  /* 1 White */
    RGBO_TO_YUVO(170,  0,  0,0xFF),  /* 2 Red */
    RGBO_TO_YUVO(  0,170,  0,0xFF),  /* 3 Green */
    RGBO_TO_YUVO(  0,  0,170,0xFF),  /* 4 Blue */
    RGBO_TO_YUVO(170,170,  0,0xFF),  /* 5 Yellow */
    RGBO_TO_YUVO(170,  0,170,0xFF),  /* 6 Magenta */
    RGBO_TO_YUVO(  0,170,170,0xFF),  /* 7 Cyan */

    /* Translucent colors */
    RGBO_TO_YUVO(  0,  0,  0,170),  /* 8 Black */
    RGBO_TO_YUVO(170,170,170,170),  /* 9 White */
    RGBO_TO_YUVO(170,  0,  0,170),  /* 10 Red */
    RGBO_TO_YUVO(  0,170,  0,170),  /* 11 Green */
    RGBO_TO_YUVO(  0,  0,170,170),  /* 12 Blue */
    RGBO_TO_YUVO(170,170,  0,170),  /* 13 Yellow */
    RGBO_TO_YUVO(170,  0,170,170),  /* 14 Magenta */
    RGBO_TO_YUVO(  0,170,170,170),  /* 15 Cyan */

    /* Transparent */
    RGBO_TO_YUVO(  0,  0,  0,  0)}; /* 16 TRANSPARENT */
#endif

/*=========================================================================
Definitions of local (file scope) functions.
=========================================================================*/

BOOLEAN PRV_CCGFX_RENDER_IsPrintable(USHORT usChar, eCCGFX_TEXT_TAG eTextTag);
void PRV_CCGFX_RENDER_CalcDirectionalValues(
                                                        CCGFX_WINDOW * pw,
                                                        int ** ppPrimaryRC,
                                                        int ** ppSecondaryRC,
                                                        int * pPrimaryRCInc,
                                                        int * pSecondaryRCInc,
                                                        int * pPrimaryRCReset,
                                                        int * pSecondaryRCLimit);

/* ULive01473916 : CLONE of 1473409: [LIVE] Character ‘p’ is appended in
   Closed caption on 1305 TLC HD Service */
typedef struct PRV_MapToNDSBitmapFont_tag
{
    USHORT unicode_char_code;
    UBYTE  bm_char_code;
}PRV_MapToNDSBitmapFont;
static PRV_MapToNDSBitmapFont f_mapToNDSBitmapFont[] =
{
    {CCS_PARSER_EIA708_UNICODE_CAPITAL_S_WITH_CARON, 0x00},
    {CCS_PARSER_EIA708_UNICODE_CAPITAL_LIGATURE_OE, 0x01},
    {CCS_PARSER_EIA708_UNICODE_SOLID_BLOCK, 0x02},
    {CCS_PARSER_EIA708_UNICODE_TM_SYMBOL, 0x03},
    {CCS_PARSER_EIA708_UNICODE_SMALL_S_WITH_CARON, 0x04},
    {CCS_PARSER_EIA708_UNICODE_SMALL_LIGATURE_OE, 0x05},
    {CCS_PARSER_EIA708_UNICODE_CAPITAL_Y_WITH_DIAERESIS, 0x06},
    {CCS_PARSER_EIA708_UNICODE_SM_SYMBOL, 0x07},
    {CCS_PARSER_EIA708_UNICODE_BULLET, 0xB7}
};
static UBYTE ccgfxTranslateToNDSBitmap(USHORT char_code);
static BOOLEAN Is_G2_G3_Char_Code(USHORT character);
static void PRV_CCGFX_RENDER_SetTextColours(CCGFX_WINDOW * pstWnd, FONT_FORMAT_TRUECOLOUR *ff);
static void PRV_CCGFX_RENDER_SetPen(CCGFX_WINDOW * pw, int ts, int char_indx);
UBYTE PRV_CCGFX_RENDER_GetEdgeType(UBYTE * pubByte)
{
    return (*pubByte & 0x07);
}

/*=========================================================================
Definitions of external linkage (i.e. public) functions.
=========================================================================*/

BOOLEAN PRV_CCGFX_RENDER_IsPrintable(USHORT usChar, eCCGFX_TEXT_TAG eTextTag)
{
    if ((usChar >= 0x20) && (eTextTag != eTEXT_TAG_15_HIDDEN))
    {
        return TRUE;
    }
    else
    {
        return FALSE;
    }
}

void PRV_CCGFX_RENDER_CalcDirectionalValues(
    CCGFX_WINDOW * pw,
    int ** ppPrimaryRC,
    int ** ppSecondaryRC,
    int * pPrimaryRCInc,
    int * pSecondaryRCInc,
    int * pPrimaryRCReset,
    int * pSecondaryRCLimit)
{

    if ( pw->WindowAttr.PrintDirection == dLeftToRight ||  pw->WindowAttr.PrintDirection == dRightToLeft )
    {
        /* horizontal */
        *ppPrimaryRC = &pw->Pen.Col;
        *ppSecondaryRC = &pw->Pen.Row;
        *pPrimaryRCInc = ((pw->WindowAttr.PrintDirection == dLeftToRight) ? 1 : -1);
        *pSecondaryRCInc = ((pw->WindowAttr.ScrollDirection == dBottomToTop) ? 1 : -1);
        *pPrimaryRCReset = ((pw->WindowAttr.PrintDirection == dLeftToRight) ? 0 : pw->WindowDef.ColCount);
        *pSecondaryRCLimit = pw->WindowDef.RowCount + 1;
    }
    else
    {
        /* vertical */
        *ppPrimaryRC = &pw->Pen.Row;
        *ppSecondaryRC = &pw->Pen.Col;
        *pPrimaryRCInc = ((pw->WindowAttr.PrintDirection == dTopToBottom) ? 1 : -1);
        *pSecondaryRCInc = ((pw->WindowAttr.ScrollDirection == dRightToLeft) ? 1 : -1);
        *pPrimaryRCReset = ((pw->WindowAttr.PrintDirection == dTopToBottom) ? 0 : pw->WindowDef.RowCount);
        *pSecondaryRCLimit = pw->WindowDef.ColCount + 1;
    }

}

/****************************************************************
 *
 * Function:        PRV_CCGFX_RENDER_SetPen
 *
 * Input:           pw     - pointer to window structure
 *                     ts       - text segment number.
 *                    char_indx   - character index in the text segment
 *
 * Output:
 *
 * Returns:         <void>
 *
 * Description:
 *
 * This function sets all the pen attributes for the character to be drawn.
 *
 *****************************************************************/
static void PRV_CCGFX_RENDER_SetPen(CCGFX_WINDOW * pw, int ts, int char_indx)
{

    eCCGFX_OPACITY FgOpacity = eOpacityDefault;
    UBYTE FgColor = 0xFF;
    eCCGFX_OPACITY BgOpacity = eOpacityDefault;
    UBYTE BgColor = 0xFF;
    eCCGFX_PENSIZE PenSize = ePenSizeDefault;
    BOOLEAN PenItalics = FALSE;
    BOOLEAN PenUnderline = FALSE;
    eCCGFX_EDGE PenEdgeType = eNone;
    UBYTE PenEdgeColor = 0xFF;
    eCCGFX_FONTSTYLE PenFontStyle = fs0_Default;
    CCGFX_PEN_OVERRIDE_ATTR pstPenOverrideAttr;
    USHORT PenOverrideMask = 0;

    PenOverrideMask = CCGFX_RENDER_GetPenOverrides(&pstPenOverrideAttr);
    /* FG Opacity */
    if(PenOverrideMask & CCGFX_PEN_OVERRIDE_FG_OPACITY_MASK)
    {
        FgOpacity = pstPenOverrideAttr.FgOpacity;
    }
    else
    {
        FgOpacity = (eCCGFX_OPACITY)CCGFX_GetOpacity(&pw->WndBuf.aTextSeg[ts].aCharInfo[char_indx].FgColorByte);
    }
    /* FG Color */
    if(PenOverrideMask & CCGFX_PEN_OVERRIDE_FGCOLOR_MASK)
    {
        FgColor = pstPenOverrideAttr.FgColor;
    }
    else
    {
        FgColor = CCGFX_GetColor(&pw->WndBuf.aTextSeg[ts].aCharInfo[char_indx].FgColorByte);
    }
    /* BG Opacity */
    if(PenOverrideMask & CCGFX_PEN_OVERRIDE_BG_OPACITY_MASK)
    {
        BgOpacity = pstPenOverrideAttr.BgOpacity;
    }
    else
    {
        BgOpacity = (eCCGFX_OPACITY)CCGFX_GetOpacity(&pw->WndBuf.aTextSeg[ts].aCharInfo[char_indx].BgColorByte);
    }
    /* BG Color */
    if(PenOverrideMask & CCGFX_PEN_OVERRIDE_BGCOLOR_MASK)
    {
        BgColor = pstPenOverrideAttr.BgColor;
    }
    else
    {
        BgColor= CCGFX_GetColor(&pw->WndBuf.aTextSeg[ts].aCharInfo[char_indx].BgColorByte);
    }

    if (BgColor != pw->Pen.Color.BgColor)
    {
        ccgfxSetPenBgColor(pw, BgColor);
    }
    if (FgColor != pw->Pen.Color.FgColor)
    {
        ccgfxSetPenFgColor(pw, FgColor);
    }
    if (BgOpacity != pw->Pen.Color.BgOpacity)
    {
        ccgfxSetPenBgOpacity(pw, BgOpacity);
    }
    if (FgOpacity != pw->Pen.Color.FgOpacity)
    {
        ccgfxSetPenFgOpacity(pw, FgOpacity);
    }

    PenEdgeColor = CCGFX_GetColor(&pw->WndBuf.aTextSeg[ts].aCharInfo[char_indx].EdgeColorByte);

    PenSize = (eCCGFX_PENSIZE)CCGFX_GetPenSizeCmd(&pw->WndBuf.aTextSeg[ts].aCharInfo[char_indx].PenCmd1);

    if (PenSize != pw->Pen.Attr.PenSize)
    {
        ccgfxSetPenSize(pw, PenSize);
    }

    PenItalics = CCGFX_GetItalicCmd(&pw->WndBuf.aTextSeg[ts].aCharInfo[char_indx].PenCmd1);

    if (PenItalics != (BOOLEAN)pw->Pen.Attr.Italics)
    {
        ccgfxSetPenItalics(pw, PenItalics);
    }

    PenUnderline = CCGFX_GetUnderlineCmd(&pw->WndBuf.aTextSeg[ts].aCharInfo[char_indx].PenCmd1);

    if (PenUnderline != (BOOLEAN)pw->Pen.Attr.Underline)
    {
        ccgfxSetPenUnderline(pw, PenUnderline);
    }

    PenEdgeType = (eCCGFX_EDGE)PRV_CCGFX_RENDER_GetEdgeType(&pw->WndBuf.aTextSeg[ts].aCharInfo[char_indx].PenCmd2);

    if ((PenEdgeType != pw->Pen.Attr.EdgeType) || (PenEdgeColor != pw->Pen.Color.EdgeColor))
    {
        ccgfxSetPenEdge(pw, PenEdgeType, PenEdgeColor);
    }

    PenFontStyle = (eCCGFX_FONTSTYLE)CCGFX_GetPenFontStyleCmd(&pw->WndBuf.aTextSeg[ts].aCharInfo[char_indx].PenCmd1);

    if (PenFontStyle != pw->Pen.Attr.FontStyle)
    {
        ccgfxSetPenFontStyle(pw, PenFontStyle);
    }

}

/****************************************************************
 *
 * Function:        ccgfxRenderBegin
 *
 * Input:           WndId           - window identifier
 *                  Row             - zero-based, wnd-based row
 *                  Incremental     - 1 for incremental, 0 for full
 *                  RenderWithFlash - non-zero if at least one char in subsequent
 *                                    ccgfxRenderChar calls has flash opacity
 *                  FlashCycleState - non-zero for 'flash' phase
 *
 * Output:
 *
 * Returns:         <void>
 *
 * Description:
 *
 * This function allows the interface to prepare for subsequent
 * calls to ccgfxRenderChar.
 *
 *****************************************************************/
void ccgfxRenderBegin(CCGFX_WINDOW * pstWindow, int row, int ts) /* NOT SUPPORTED */
{
    UBYTE surface;
#ifdef CC_4BPP
    UBYTE two_pixels;
#endif
    USHORT TextWidth = 0;

    CCDISP_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"ccgfxRenderBegin", "started"));

    /* Find the start position of text rendered in this row. */
    if((pstWindow->WindowAttr.Justify == jRight) ||
        (pstWindow->WindowAttr.Justify == jCenter) )
    {
        /* 
                * In case of  Right justified or Centre justified,
                * start position of the text should be calculated based on actual text width
                */
        UBYTE txt_idx = 0;
        for ( txt_idx = 0; txt_idx < pstWindow->WndBuf.aTextSeg[ts].iBeyondLastChar; txt_idx++ )
        {
            
            TextWidth += ccgfxGetCharWidth(pstWindow,pstWindow->WndBuf.aTextSeg[ts].aCharInfo[txt_idx].ch);
        }
    }

    /* Figure out horizontal offset to copy text to screen buffer */
    switch (pstWindow->WindowAttr.Justify)
    {
        case jRight:
            pstWindow->row_render_x = pstWindow->WindowDef.width - TextWidth;
            break;
        case jCenter:
            pstWindow->row_render_x = (pstWindow->WindowDef.width - TextWidth) / 2;
            break;
        case jLeft:
            /* Fall through */
        case jFull:
            /* Fall through */
        default:
            pstWindow->row_render_x = TextWidth;
            break;
    }

    /* check col required is less than max columns in window. */

    pstWindow->win_render_y = row * pstWindow->WindowDef.row_height;

    for (surface = 0; surface < pstWindow->num_surfaces; surface++)
    {
        /* Set all pixels in off screen buffer to fill colour */
        if (pstWindow->win_render_buff[surface] != NULL)
        {
            ULONG col = ccgfxGetWndFillColour(pstWindow, (BOOLEAN)surface);
#ifdef CC_4BPP
            two_pixels = (col << 4) | col;

            if (OK != sub_cb_actions.SubCbActionFillRect(pstWindow->win_render_buff[surface],
                                    pstWindow->row_render_x,
                                    pstWindow->win_render_y,
                                    pstWindow->WindowDef.width,
                                    pstWindow->WindowDef.row_height,
                                                two_pixels))
            {
                CCDISP_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"ccgfxRenderBegin",   \
                            "Window Fill Color failed wnd_id = %d", pstWindow->WndId));
            }
#else
            if(OK != sub_cb_actions.SubCbActionFillRect(pstWindow->win_render_buff[surface],
                                    pstWindow->row_render_x,
                                    pstWindow->win_render_y,
                                    pstWindow->WindowDef.width,
                                    pstWindow->WindowDef.row_height,
                                                col))
            {
                CCDISP_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"ccgfxRenderBegin",   \
                            "Window Fill Color failed wnd_id = %d", pstWindow->WndId));
            }

#endif /* CC_4BPP */
        }
        else
        {
            CCDISP_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"ccgfxRenderBegin",   \
                "ERROR - render_buffer is null\n"));
        }
    }
    CCDISP_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"ccgfxRenderBegin","Exiting Function"));

}

/****************************************************************
 *
 * Function:        ccgfxRenderEnd
 *
 * Input:
 *
 * Output:
 *
 * Returns:         <void>
 *
 * Description:
 *
 * This function announces the end of character rendering.  It
 * allows the interface the opportunity to copy the rendering
 * to the appropriate location on screen.
 *
 *****************************************************************/
void ccgfxRenderEnd(CCGFX_WINDOW * pstWindow)
{

    CCDISP_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"ccgfxRenderEnd",
            "render end WndId %d", pstWindow->WndId));

    ccgfxUpdateWindow(pstWindow);
    pstWindow = NULL;

}

/* ULive01473916 */
/****************************************************************
 *
 * Function:        Is_G2_G3_Char_Code
 *
 * Input:           USHORT character
 *
 * Output:          none
 *
 * Returns:         BOOLEAN
 *
 * Description:     This function checks that whether character code belongs to
 *                  either G2 or G3 or not.
 *
 *****************************************************************/
static BOOLEAN Is_G2_G3_Char_Code(USHORT character)
{
    BOOLEAN is_g2_g3 = FALSE;

    /* If incoming char code belongs to G2 or G3 then it will match with any of
       the below cases and is_g0_g2 flag will become TRUE */
    switch(character)
    {
        case CCS_PARSER_EIA708_UNICODE_CAPITAL_S_WITH_CARON :
        case CCS_PARSER_EIA708_UNICODE_CAPITAL_LIGATURE_OE :
        case CCS_PARSER_EIA708_UNICODE_SOLID_BLOCK :
        case CCS_PARSER_EIA708_UNICODE_TM_SYMBOL :
        case CCS_PARSER_EIA708_UNICODE_SMALL_S_WITH_CARON :
        case CCS_PARSER_EIA708_UNICODE_SMALL_LIGATURE_OE :
        case CCS_PARSER_EIA708_UNICODE_CAPITAL_Y_WITH_DIAERESIS :
        case CCS_PARSER_EIA708_UNICODE_SM_SYMBOL :
        case CCS_PARSER_EIA708_UNICODE_BULLET :
            is_g2_g3 = TRUE;
            break;
        default :
            /* Does not belong to G2 or G3 */
            is_g2_g3 = FALSE;
            break;
    }
    /* return the flag is_g0_g2 */
    return is_g2_g3;
}

/****************************************************************
 *
 * Function:        ccgfxTranslateToNDSBitmap
 *
 * Input:           USHORT char_code
 *
 * Output:          none
 *
 * Returns:         UBYTE
 *
 * Description:     This function remaps the unicode character code index to the
 *                  proper index of the font table
 *
 *****************************************************************/
static UBYTE ccgfxTranslateToNDSBitmap(USHORT char_code)
{
    USHORT search_index = 0;
    USHORT max_search_range = sizeof(f_mapToNDSBitmapFont) / (sizeof(f_mapToNDSBitmapFont[0]));
    /* Initialised with the index of space */
    UBYTE bitmap_char = CCS_PARSER_EIA708_ASCII_UNSUPPORTED_CHARACTER;
    while(search_index < max_search_range)
    {
        /* Check whether character code is matching with the predefined
           index array "f_mapToNDSBitmapFont" */
        if(f_mapToNDSBitmapFont[search_index].unicode_char_code == char_code)
        {
            bitmap_char = f_mapToNDSBitmapFont[search_index].bm_char_code;
            break;
        }
        search_index++;
    }
    return bitmap_char;
}

/****************************************************************
 *
 * Function:        ccgfxPrepareStringBasedOnFontType
 *
 * Input:           UBYTE font_type
 *
 * Output:          USHORT ch
 *
 * Returns:         STATUS
 *
 * Description:     This function prepares the string based on
 *                  the font type.
 *
 *****************************************************************/
STATUS ccgfxPrepareStringBasedOnFontType(
                            UBYTE font_type,
                            USHORT ch,
                            UBYTE *string_out)
{
    STATUS status = OK;
    BOOLEAN is_g2_g3_char = FALSE;

    CCDISP_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
                "ccgfxPrepareStringBasedOnFontType", "Entry"));

    /* Check for the NULL string */
    if(NULL == string_out)
    {
        CCDISP_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                   "ccgfxPrepareStringBasedOnFontType", "string_out is NULL"));
        /* If the string_out is NULL make then make status as NOT_OK and return */
        status = NOT_OK;
        return status;
    }

    /* Check for the font_type */
    if(TYPE_FFS_EXT_FONT == font_type)
    {
        /* If font_type is TYPE_FFS_FONT then first byte should be DVB_UNICODE_PRE 
         * As per the Unicode standard we need to append two NULL charcters
         */
        sprintf((char *)string_out, "%c%c%c%c%c", DVB_UNICODE_PRE, ch >> 8, (UBYTE)ch, '\0', '\0');
    }
    else if(TYPE_BM_FONT == font_type)
    {
        is_g2_g3_char = Is_G2_G3_Char_Code(ch);
        /* if char code belongs to G2 or G3 then translate it to NDS bitmap format */
        if(TRUE == is_g2_g3_char)
        {
            ch = (UBYTE)ccgfxTranslateToNDSBitmap(ch);
        }
        /* If font_type is TYPE_FFS_FONT first byte should be DVB_8859_EXT_PRE */
        sprintf((char *)string_out, "%c%c%c%c%c", DVB_8859_EXT_PRE, 0x00, 0x01, (UBYTE)ch, '\0');
    }
    else
    {
        /* if font type is other than TYPE_FFS_EXT_FONT or TYPE_BM_FONT status
        will be NOT_OK */
        status = NOT_OK;
    }

    CCDISP_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE,
                "ccgfxPrepareStringBasedOnFontType", "Exit status = %d", status));

    return status;
}

/****************************************************************
 *
 * Function:        ccgfxRenderChar
 *
 * Input:           ch              - character to render
 *
 * Output:
 *
 * Returns:         <void>
 *
 * Description:
 *
 * This function renders the given character.  It may be rendered
 * directly to the screen or to a temporary surface which is later
 * copied to an on-screen surface during ccgfxRenderEnd().
 * NOTE: This function assumes all characters are rendered at an
 * even width which seems to be a fair asssumption (so far). If this
 * is not the case because it's 4BPP we'll need to do some bit-
 * shifting in some cases to maintain correct alignment.
 *
 *****************************************************************/
void ccgfxRenderChar(CCGFX_WINDOW * pstWnd, USHORT ch)
{
    UBYTE  string[CCGFX_MAX_STRING_LEN] = {0,0,0,0,0,0,0,0}; /* Should be more than big enough */
    CC_FONT_CFG * font_cfg = NULL;
    FONT_FORMAT_TRUECOLOUR ff;
    USHORT start_x;
    UBYTE surface;
    USHORT stringWidth = 0;
    STATUS ret_status = NOT_OK;

    if (pstWnd == NULL)
        return;

    start_x = pstWnd->row_render_x;

    /* Get font */
    font_cfg = CCGetFont((USHORT)pstWnd->Pen.Attr.FontStyle, (USHORT)pstWnd->Pen.Attr.PenSize);
    if (font_cfg == NULL)
    {
        /* Try default font if this one not set up */
        font_cfg = CCGetFont((USHORT)fs0_Default, (USHORT)pstWnd->Pen.Attr.PenSize);

        if (font_cfg == NULL)
        {
            CCDISP_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"ccgfxRenderChar",
                    "render char NO FONT SET UP"));
            return; /* No font configured for rendering */
        }
    }

    ff.core_font = font_cfg->font;
    ff.point_size = font_cfg->point_size;
    ff.font_style = FONT_STYLE_ANY;
    if (pstWnd->Pen.Attr.Italics)
    {
        ff.font_style |= FONT_STYLE_ITALIC;
    }
    if (pstWnd->Pen.Attr.Underline)
    {
        ff.font_style |= FONT_STYLE_UNDERLINE;
    }

    ff.line_spacing = 1; /* Since we only render one char at a time this shouldn't matter */
    ff.emphasis_bg = 0; /* I don't think this is used */
    ff.emphasis_fg = 0; /* I don't think this is used */
    ff.scaling_factor = SCALE_1_1;
    ff.justification = JUSTIFY_LEFT;
    ff.edgeEffect.type = (CharEdgeEffectType)pstWnd->Pen.Attr.EdgeType;
    ff.edgeEffect.boarderThickness_x = 2;
    ff.edgeEffect.boarderThickness_y = 2;

    /* ULive01473916 */
    ret_status = ccgfxPrepareStringBasedOnFontType(
                        ff.core_font->font_type,
                        ch, string);
    CCDISP_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "ccgfxRenderChar",
        "ccgfxPrepareStringBasedOnFontType ret_status = %d", ret_status));

    for (surface = 0; surface < pstWnd->num_surfaces; surface++)
    {
        PRV_CCGFX_RENDER_SetTextColours(pstWnd, &ff);

        if(pstWnd->win_render_buff[surface] != NULL)
        {
            ret_status = sub_cb_actions.SubCbActionGetStringWidth(&stringWidth, string, (void *)&ff);

            if((ret_status == OK)&&(stringWidth)&&((start_x + stringWidth) <= pstWnd->WindowDef.width))
            {
                if( OK != sub_cb_actions.SubCbActionDrawTextTrueColor(
                                        pstWnd->win_render_buff[surface],
                                        start_x,
                                        pstWnd->win_render_y,
                                        stringWidth,
                                        pstWnd->WindowDef.row_height,
                                        string,
                                        (void *)&ff))
                {
                    CCDISP_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"ccgfxRenderChar", "Draw Text Failed Wnd_id = %d", pstWnd->WndId));
                }

                CCDISP_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"ccgfxRenderChar",                                                            \
                            "go_tag = %p x = %d y = %d string = %s width = %d height = %d fg_col = 0x%x bg_col = 0x%x ret_status = 0x%x\n", \
                            pstWnd->win_render_buff[0], start_x, pstWnd->win_render_y, string, stringWidth,                                 \
                            pstWnd->WindowDef.row_height, ff.fg_colour, ff.bg_colour, ret_status));
                if (surface == 0)
                {
                        pstWnd->row_render_x += stringWidth;
                }
            }
            else
            {
                CCDISP_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,                                                                      \
                            "ccgfxRenderChar",                                                                                      \
                            "Character will not fit into the window stringWidth = %d start_x = %d pstWnd->WindowDef.width = %d ",   \
                            stringWidth,start_x,pstWnd->WindowDef.width));
            }
        }
    }
}

/****************************************************************
 *
 * Function:        ccgfxRenderChar
 *
 * Input:           ch              - character to render
 *
 * Output:
 *
 * Returns:         <void>
 *
 * Description:
 *
 * This function renders the given character.  It may be rendered
 * directly to the screen or to a temporary surface which is later
 * copied to an on-screen surface during ccgfxRenderEnd().
 * NOTE: This function assumes all characters are rendered at an
 * even width which seems to be a fair asssumption (so far). If this
 * is not the case because it's 4BPP we'll need to do some bit-
 * shifting in some cases to maintain correct alignment.
 *
 *****************************************************************/
USHORT ccgfxGetCharWidth(CCGFX_WINDOW * pstWnd, USHORT ch)
{
    UBYTE  string[CCGFX_MAX_STRING_LEN] = {0,0,0,0,0,0,0,0}; /* Should be more than big enough */
    CC_FONT_CFG * font_cfg = NULL;
    FONT_FORMAT_TRUECOLOUR ff;
    USHORT stringWidth = 0;
    STATUS status = NOT_OK;

    /* Get font */
    font_cfg = CCGetFont((USHORT)pstWnd->Pen.Attr.FontStyle, (USHORT)pstWnd->Pen.Attr.PenSize);
    if (font_cfg == NULL)
    {
        /* Try default font if this one not set up */
        font_cfg = CCGetFont((USHORT)fs0_Default, (USHORT)pstWnd->Pen.Attr.PenSize);

        if (font_cfg == NULL)
        {
            CCDISP_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"ccgfxGetCharWidth",  \
                "ERROR - NO FONT SET UP, exiting func"));
            return stringWidth; /* No font configured for rendering */
        }
    }

    ff.core_font = font_cfg->font;
    ff.point_size = font_cfg->point_size;
    ff.font_style = FONT_STYLE_ANY;
    if (pstWnd->Pen.Attr.Italics)
    {
        ff.font_style |= FONT_STYLE_ITALIC;
    }
    if (pstWnd->Pen.Attr.Underline)
    {
        ff.font_style |= FONT_STYLE_UNDERLINE;
    }

    ff.line_spacing = 1; /* Since we only render one char at a time this shouldn't matter */
    ff.emphasis_bg = 0; /* I don't think this is used */
    ff.emphasis_fg = 0; /* I don't think this is used */
    ff.scaling_factor = SCALE_1_1;
    ff.justification = JUSTIFY_LEFT;
    ff.edgeEffect.type = (CharEdgeEffectType)pstWnd->Pen.Attr.EdgeType;
    ff.edgeEffect.boarderThickness_x = 2;
    ff.edgeEffect.boarderThickness_y = 2;
    PRV_CCGFX_RENDER_SetTextColours(pstWnd, &ff);

    /* ULive01473916 */
    status = ccgfxPrepareStringBasedOnFontType(
                        ff.core_font->font_type,
                        ch, string);
    CCDISP_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"ccgfxGetCharWidth",  \
            "ccgfxPrepareStringBasedOnFontType status = %d", status));

    if( OK != sub_cb_actions.SubCbActionGetStringWidth(&stringWidth, string, (void *)&ff))
    {
        stringWidth = 0;
        CCDISP_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"ccgfxGetCharWidth",  \
            "Getting string width failed from Graphics"));
    }

    return stringWidth;
}

/****************************************************************
 *
 * Function:        SetTextColours
 *
 * Input:           ff  Structure to update with fg/bg colours
 *
 * Output:
 *
 * Returns:         <void>
 *
 * Description:
 *
 * Populates the fg_colour and bg_colour members of ff for based
 * on the properties of render_window.
 *
 *****************************************************************/
static void PRV_CCGFX_RENDER_SetTextColours(CCGFX_WINDOW * pstWnd, FONT_FORMAT_TRUECOLOUR *ff)
{

    if (ff == NULL)
        return;

    if (pstWnd == NULL)
        return;

    /* Determine text foreground colour */
    switch (pstWnd->Pen.Color.FgOpacity)
    {
        case oFlash:
            if (pstWnd->flash_cycle_state == 0)
            {
                ff->fg_colour = UPGRADE_COL(pstWnd->Pen.Color.FgColor);
            }
            else
            {
                ff->fg_colour = UPGRADE_COL(pstWnd->Pen.Color.BgColor);
            }
            break;
        case oTranslucent:
            /* Fall through */
        case oTransparent:
            /* Fall through */
        case oSolid:
            /* Fall through */
        default:
            ff->fg_colour = UPGRADE_COL(pstWnd->Pen.Color.FgColor);
            ff->edgeEffect.boarderColor1 = UPGRADE_COL(pstWnd->Pen.Color.EdgeColor);
            /* boderColor2 should be a lighter color when compared to borderColor1 */
            ff->edgeEffect.boarderColor2 = UPGRADE_COL(pstWnd->Pen.Color.EdgeColor);
            break;
    }

    ff->fg_colour |= UPGRADE_ALPHA(pstWnd->Pen.Color.FgOpacity);
    ff->edgeEffect.boarderColor1 |= UPGRADE_ALPHA(pstWnd->Pen.Color.FgOpacity);
    /* boderColor2 should be a lighter color when compared to borderColor1 */
    ff->edgeEffect.boarderColor2 |= UPGRADE_ALPHA(pstWnd->Pen.Color.FgOpacity);

    /* Determine text background colour */
    switch (pstWnd->Pen.Color.BgOpacity)
    {
        case oFlash:
            if (pstWnd->flash_cycle_state == 0)
            {
                ff->bg_colour = UPGRADE_COL(pstWnd->Pen.Color.BgColor);
            }
            else
            {
                switch (pstWnd->WindowAttr.FillOpacity)
                {
                    case oTranslucent:
                        ff->bg_colour = UPGRADE_COL(pstWnd->WindowAttr.FillColor);
                        break;
                    case oTransparent:
                        ff->bg_colour = UPGRADE_COL(pstWnd->Pen.Color.BgColor);
                        break;
                    case oFlash:
                        /* Fall through */
                    case oSolid:
                        /* Fall through */
                    default:
                        ff->bg_colour = UPGRADE_COL(pstWnd->WindowAttr.FillColor);
                        break;
                }
            }
            break;
        case oTranslucent:
            ff->bg_colour = UPGRADE_COL(pstWnd->WindowAttr.FillColor);
            break;
        case oTransparent:
            ff->bg_colour = UPGRADE_COL(pstWnd->WindowAttr.FillColor);
            break;
        case oSolid:
            /* Fall through */
        default: /* Do _somthing_ if invalid value specified */
            ff->bg_colour = UPGRADE_COL(pstWnd->Pen.Color.BgColor);
            break;
    }

    ff->bg_colour |= UPGRADE_ALPHA(pstWnd->Pen.Color.BgOpacity);

}

void CCGFX_RENDER_AccumulateChar(CCGFX_WINDOW * pstWindow, USHORT ch)
{
    BOOLEAN fPrintable;
    int * pPrimaryRC;
    int * pSecondaryRC;
    int PrimaryRCInc, SecondaryRCInc, PrimaryRCReset, SecondaryRCLimit;
    int ts;

    CCDISP_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"CCGFX_RENDER_AccumulateChar",
            "accumulate char WndId %d 0x%04x ('%c')", pstWindow->WndId, ch, ch & 0xff));


    PRV_CCGFX_RENDER_CalcDirectionalValues(pstWindow,
                                            &pPrimaryRC, &pSecondaryRC,
                                            &PrimaryRCInc, &SecondaryRCInc,
                                            &PrimaryRCReset, &SecondaryRCLimit
                                          );

    ts = (*pSecondaryRC + pstWindow->WndBuf.TsRowScrollAdj) % (pstWindow->WindowDef.RowCount + 1);

    fPrintable = PRV_CCGFX_RENDER_IsPrintable(ch, pstWindow->Pen.Attr.TextTag);
            CCDISP_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"CCGFX_RENDER_AccumulateChar",
            "fPrintable = %d", fPrintable));

    if ( fPrintable )
    {
        /* Check the new character would not put the cursor over end of row */
        if (*pPrimaryRC + PrimaryRCInc <= (int)pstWindow->WindowDef.ColCount + 1)
        {
            /* assign the character */
            pstWindow->WndBuf.aTextSeg[ts].aCharInfo[*pPrimaryRC].ch = ch;
            if (pstWindow->Pen.LocationChanged == 1)
            {
                /* add char position as in where the current column setting is! */
                /* If the character is inset in the row, pad all characters to
                         * the left with spaces. */

                if (pstWindow->WndBuf.aTextSeg[ts].iBeyondLastChar < pstWindow->Pen.Col)
                {
                    while (pstWindow->WndBuf.aTextSeg[ts].iBeyondLastChar < pstWindow->Pen.Col)
                    {
                        /* New window space type to display window
                                           * background colour instead of character 
                                           * background colour. 
                                           */
                        pstWindow->WndBuf.aTextSeg[ts].aCharInfo[pstWindow->WndBuf.aTextSeg[ts].iBeyondLastChar].ch
                                            = CC_BLANK_SPACE_CHAR_CODE;
                        pstWindow->WndBuf.aTextSeg[ts].aCharInfo[pstWindow->WndBuf.aTextSeg[ts].iBeyondLastChar].PenCmd1
                                            = pstWindow->Pen.Attr.PenCmd1;
                        pstWindow->WndBuf.aTextSeg[ts].aCharInfo[pstWindow->WndBuf.aTextSeg[ts].iBeyondLastChar].PenCmd2
                                            = pstWindow->Pen.Attr.PenCmd2;
                        /* We need to Fill Window Fill Color  instead of character BG Color */
                        pstWindow->WndBuf.aTextSeg[ts].aCharInfo[pstWindow->WndBuf.aTextSeg[ts].iBeyondLastChar].FgColorByte
                                            = pstWindow->Pen.Color.Foreground;
                        pstWindow->WndBuf.aTextSeg[ts].aCharInfo[pstWindow->WndBuf.aTextSeg[ts].iBeyondLastChar].BgColorByte
                                              = (UBYTE)(((ULONG)pstWindow->WindowAttr.FillOpacity << 6)| pstWindow->WindowAttr.FillColor);
                        pstWindow->WndBuf.aTextSeg[ts].aCharInfo[pstWindow->WndBuf.aTextSeg[ts].iBeyondLastChar].EdgeColorByte
                                            = pstWindow->Pen.Color.Edge;
                        pstWindow->WndBuf.aTextSeg[ts].iBeyondLastChar++;
                        
                    }
                }
            }

            pstWindow->WndBuf.aTextSeg[ts].iBeyondLastChar = 1 + *pPrimaryRC;

            /* copy pen command and colour setting for each char */
            pstWindow->WndBuf.aTextSeg[ts].aCharInfo[*pPrimaryRC].PenCmd1 = pstWindow->Pen.Attr.PenCmd1;
            pstWindow->WndBuf.aTextSeg[ts].aCharInfo[*pPrimaryRC].PenCmd2 = pstWindow->Pen.Attr.PenCmd2;
            pstWindow->WndBuf.aTextSeg[ts].aCharInfo[*pPrimaryRC].FgColorByte = pstWindow->Pen.Color.Foreground;
            pstWindow->WndBuf.aTextSeg[ts].aCharInfo[*pPrimaryRC].BgColorByte = pstWindow->Pen.Color.Background;
            pstWindow->WndBuf.aTextSeg[ts].aCharInfo[*pPrimaryRC].EdgeColorByte = pstWindow->Pen.Color.Edge;

            pstWindow->WndBuf.aTextSeg[ts].fRenderNeeded = 1;

            /* If the Justify is Left justify, then draw characterwise */
            if((pstWindow->WindowAttr.Justify == jLeft) && (pstWindow->WindowDef.Visible) &&
               (!pstWindow->Pen.LocationChanged) /* For Testing */
              )
            {
                CCGFX_RENDER_RenderRow(pstWindow, *pSecondaryRC, ts, FALSE, TRUE);
            }
            else if ((pstWindow->Pen.LocationChanged) && 
                     (pstWindow->WindowAttr.Justify == jLeft) && 
                     (pstWindow->WindowDef.Visible)
                    )
            {
                CCGFX_RENDER_RenderRow(pstWindow, *pSecondaryRC, ts, FALSE, FALSE);
            }
            /* Reset the Pen Location Changed Flag */
            pstWindow->Pen.LocationChanged = 0;
            /* Update the Pen position */
            *pPrimaryRC += PrimaryRCInc;

             CCDISP_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,                                  \
                         "CCGFX_RENDER_AccumulateChar",                                      \
                         "WndId = %d , ch = 0x%04x ['%c'] ts = %d",   \
                         pstWindow->WndId, ch, ch & 0xff,ts));
        }
        else
        {
            CCDISP_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,                                  \
                        "CCGFX_RENDER_AccumulateChar",                                      \
                        "render Ignored character beyond last column [%d vs %d] ch = %c",   \
                        *pPrimaryRC, pstWindow->WindowDef.ColCount, ch));
        }
    }
    else
    {
        CCDISP_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,                      \
                    "CCGFX_RENDER_AccumulateChar",                          \
                    "accumulate char CHARACTER UNPRINTABLE 0x%04x", ch));
    }

    switch (ch)
    {
        case 0x0d:  /* CR */
        {
            *pPrimaryRC = PrimaryRCReset;
            *pSecondaryRC += SecondaryRCInc;
            /* check for scroll */
            if (*pSecondaryRC >= SecondaryRCLimit)
            {
                pstWindow->WndBuf.TsRowScrollAdj++ ;
                *pSecondaryRC -= SecondaryRCInc ;
                /* Scroll */
                ccgfxScroll(pstWindow);
                ts = (*pSecondaryRC + pstWindow->WndBuf.TsRowScrollAdj) % (pstWindow->WindowDef.RowCount + 1);
                CCGFX_ClearTextSegment(pstWindow, ts);
            }
            else if ((pstWindow->WindowAttr.Justify != jLeft) && (pstWindow->WindowDef.Visible))
            {
                /* Draw the complete row */
                CCGFX_RENDER_RenderRow(pstWindow, *pSecondaryRC, ts, FALSE, FALSE);
            }
        }
        break;
        case 0x03:
        {
            if ((pstWindow->WindowAttr.Justify != jLeft) && (pstWindow->WindowDef.Visible))
            {
                /* Draw the complete row */
                CCGFX_RENDER_RenderRow(pstWindow, *pSecondaryRC, ts, FALSE, FALSE);
            }
        }
        break;
        case 0x0C: /* FF */
        {
            CCDISP_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"CCGFX_RENDER_AccumulateChar",
                    "accumulate char UPDATE WindowClear & PenLocation"));
            pstWindow->Pen.Row = 0;
            pstWindow->Pen.Col = PrimaryRCReset;
            ccgfxWndClear(pstWindow);
            ccgfxUpdateWindow(pstWindow);
            CCGFX_ClearAllTextSegments(pstWindow);

        }
        break;
        case 0x0E: /* HCR */
        {
            CCDISP_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"CCGFX_RENDER_AccumulateChar",
                    "accumulate char FillRow & ClearST"));
            ccgfxFillRow(pstWindow, pstWindow->Pen.Row);
            pstWindow->Pen.Col = PrimaryRCReset;
            CCGFX_ClearTextSegment(pstWindow,ts);
        }
        break;
        case 0x08: /* Backspace */
        {
            CCDISP_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"CCGFX_RENDER_AccumulateChar",
                    "Got a BackSpace"));
            if(*pPrimaryRC != PrimaryRCReset)
            {
                USHORT charWidth = 0;
                charWidth = ccgfxGetCharWidth(pstWindow,pstWindow->WndBuf.aTextSeg[ts].aCharInfo[*pPrimaryRC - PrimaryRCInc].ch);
                pstWindow->WndBuf.aTextSeg[ts].aCharInfo[*pPrimaryRC - PrimaryRCInc].ch = CC_BLANK_SPACE_CHAR_CODE;
                if(pstWindow->row_render_x > 0)
                {
                    pstWindow->row_render_x -= charWidth;
                    CCGFX_RENDER_RenderRow(pstWindow, *pSecondaryRC, ts, FALSE, TRUE);
                }
                *pPrimaryRC -= PrimaryRCInc;
            }
        }
        break;
        default: /* No action */
        break;
    }
} /* gifxAccumulateChar */

void CCGFX_RENDER_RenderWnd(CCGFX_WINDOW * pw)
{
    int row;
    int ts;

    CCDISP_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"CCGFX_RENDER_RenderWnd",
            "Wnd_id = %d",pw->WndId));

    for ( row=0; row < pw->WindowDef.RowCount + 1; row++ )
    {
        ts = (row + pw->WndBuf.TsRowScrollAdj) % (pw->WindowDef.RowCount + 1);
        CCGFX_RENDER_RenderRow(pw, row, ts, TRUE, FALSE);
    }
}

void CCGFX_RENDER_RenderRow(CCGFX_WINDOW * pw, int Row, int ts, BOOLEAN fForce, BOOLEAN fDrawChar)
{
    int i, render_start = 0;
    USHORT ch;

    CCDISP_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"CCGFX_RENDER_RenderRow", \
            "render rowWndId %d, Row %d", pw->WndId, Row));

    /* if rendering is not needed, bail out */
    if ( ! (fForce || pw->WndBuf.aTextSeg[ts].fRenderNeeded) )
    {
        CCDISP_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"CCGFX_RENDER_RenderRow", \
                    "returning... fForce is Zero"));
        return;
    }

    /* if nothing in the text buffer, bail out */
    if ( 0 == pw->WndBuf.aTextSeg[ts].iBeyondLastChar )
    {
        CCDISP_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"CCGFX_RENDER_RenderRow", \
                    "returning... iBeyondLastChar is Zero"));
        return;
    }

    if(fDrawChar == TRUE)
    {
        /* left justified render character wise */
        render_start = pw->WndBuf.aTextSeg[ts].iBeyondLastChar - 1;
    }

    if(render_start == 0)
    {
        ccgfxRenderBegin(pw, Row, ts);
    }

    for ( i = render_start; i < pw->WndBuf.aTextSeg[ts].iBeyondLastChar; i++ )
    {
        ch = pw->WndBuf.aTextSeg[ts].aCharInfo[i].ch;

        CCDISP_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"CCGFX_RENDER_RenderRow", \
                "render char %c (0x%x)", ch, ch));

        if ( ch )
        {
            PRV_CCGFX_RENDER_SetPen(pw, ts, i);
        }

        ccgfxRenderChar(pw, ch);
    }

    ccgfxRenderEnd(pw);

    pw->WndBuf.aTextSeg[ts].fRenderNeeded = 0;

}

/****************************************************************
 *
 * Function:        ccgfxWndShow
 *
 * Input:           wnd_id          - window identifier
 *                  show_state      - 0 for hide; 1 for display
 *
 * Output:
 *
 * Returns:         <void>
 *
 * Description:
 *
 * ccgfxWndShow() changes the given window's display/hide
 * state according to the given ShowState.
 *
 *****************************************************************/
STATUS ccgfxWndShow(CCGFX_WINDOW * pstWindow, eCCGFX_SHOWSTATE stShowState)
{
    STATUS RetVal = CCGFX_NO_ERROR;
    BOOLEAN show = (stShowState == eHide) ? FALSE : TRUE;

    CCDISP_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"ccgfxWndShow",
            "show WndId %d, ShowState %s", pstWindow->WndId, stShowState?"DISPLAY":"HIDE"));

    if (show) /* Draw window on screen */
    {
        if(OK != sub_cb_actions.SubCbActionShowWindow(pstWindow->win_render_buff[0]))
        {
            CCDISP_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"ccgfxWndShow","Show Window Failed "));
            RetVal = CCGFX_COMMAND_NOT_DONE;
        }
    }
    else /* Hide window */
    {
        if (OK != sub_cb_actions.SubCbActionHideWindow(pstWindow->win_render_buff[0]))
        {
            CCDISP_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"ccgfxWndShow","Hide Window Failed "));
            RetVal = CCGFX_COMMAND_NOT_DONE;
        }
    }

    return RetVal;
}

/****************************************************************
 *
 * Function:        ccgfxGetWndFillColour
 *
 * Input:           this_window     Window handle
 *                  flash           TRUE to get 'flash' colour,
 *                                  FALSE for basic colour
 *
 * Output:
 *
 * Returns:         <void>
 *
 * Description:
 *
 * Gets the backhround fill palette index for the window.
 *
 *****************************************************************/
ULONG ccgfxGetWndFillColour(CCGFX_WINDOW *this_window, BOOLEAN flash)
{
    ULONG col;
    CCGFX_WND_OVERRIDE_ATTR pstWndOverrideAttr;
    USHORT WndOverrideMask = 0;
    eCCGFX_OPACITY WndOpacity;
    UBYTE WndColor;

    WndOverrideMask = CCGFX_RENDER_GetWndOverrides(&pstWndOverrideAttr);

    if(WndOverrideMask & CCGFX_WND_OVERRIDE_WNDOPACITY_MASK)
    {
        WndOpacity = pstWndOverrideAttr.WndOpacity;
    }
    else
    {
        WndOpacity = this_window->WindowAttr.FillOpacity;
    }

    if(WndOverrideMask & CCGFX_WND_OVERRIDE_WNDCOLOR_MASK)
    {
        WndColor = pstWndOverrideAttr.WndColor;
    }
    else
    {
        WndColor = this_window->WindowAttr.FillColor;
    }

    switch (WndOpacity)
    {
    case oTranslucent:
        col = UPGRADE_COL(WndColor);
        col |= UPGRADE_ALPHA(WndOpacity);
        break;
    case oTransparent:
        col = 0x00FFFFFF;
        break;
    case oFlash:
        if (flash)
        {
            col = 0x00FFFFFF;
        }
        else
        {
            col = UPGRADE_COL(WndColor);
#ifdef ENABLE_LP64_SUPPORT
        col |= (int32_t)UPGRADE_ALPHA((int32_t)WndOpacity);
#else
            col |= UPGRADE_ALPHA(WndOpacity);
#endif
        }
        break;
    case oSolid:
        /* Fall through */
    default:
        col = UPGRADE_COL(WndColor);
#ifdef ENABLE_LP64_SUPPORT
        col |= (int32_t)UPGRADE_ALPHA((int32_t)WndOpacity);
#else
        col |= UPGRADE_ALPHA(WndOpacity);
#endif
        break;
    }

    return col;
}


/****************************************************************
 *
 * Function:        ccgfxWndClear
 *
 * Input:           wnd_id          - window identifier
 *
 * Output:
 *
 * Returns:         <void>
 *
 * Description:
 *
 * This function clears the given window by filling it with
 * the current fill color/opacity.
 *
 *****************************************************************/
void ccgfxWndClear(CCGFX_WINDOW * pstWindow)
{
    UBYTE surface;

    CCDISP_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"ccgfxWndClear",
            "clear WndId %d", pstWindow->WndId));

    for (surface = 0; surface < pstWindow->num_surfaces; surface++)
    {
        if (NULL != pstWindow->win_render_buff[surface])
        {
            ULONG col = ccgfxGetWndFillColour(pstWindow, (BOOLEAN)surface);

#ifdef CC_4BPP
            UBYTE two_pixels = (col << 4) | col;
            if (OK != sub_cb_actions.SubCbActionFillColour(pstWindow->win_render_buff[surface],two_pixels))
            {
                CCDISP_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"ccgfxWndClear",
                "clear Failed WndId %d", pstWindow->WndId));
            }
#else
            if (OK != sub_cb_actions.SubCbActionFillColour(pstWindow->win_render_buff[surface],col))
            {
                CCDISP_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"ccgfxWndClear",
                "clear Failed WndId %d", pstWindow->WndId));
            }
#endif /* CC_4BPP */
        }
    }
}

/****************************************************************
 *
 * Function:        ccgfxUpdateWindow
 *
 * Input:           this_window         - Handle to window to update
 *
 * Output:
 *
 * Returns:         <void>
 *
 * Description:
 *
 * Copies the off-screen buffer to the OSD for the specified
 * window.
 *
 *****************************************************************/
void ccgfxUpdateWindow(CCGFX_WINDOW *this_window)
{
    USHORT surface = 0;
    USHORT dummy_index = 0;

    for (surface = 0; surface < this_window->num_surfaces; surface++)
    {
        if (NULL != this_window->win_render_buff[surface])
        {
            if (OK != sub_cb_actions.SubCbActionDisplay(this_window->win_render_buff[0],&dummy_index))
            {
                CCDISP_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"ccgfxUpdateWindow",  \
                    "ERROR - Call to GuiDisplayGraphicObject(): Failed"));
            }
        }
    }
}

/****************************************************************
 *
 * Function:        ccgfxFillRow
 *
 * Input:           WndId           - window identifier
 *                  row             - zero-based, wnd-based row
 *
 * Output:
 *
 * Returns:         <void>
 *
 * Description:
 *
 * This function fills the given wnd row with the window fill color.
 *
 *****************************************************************/
void ccgfxFillRow(CCGFX_WINDOW * pstWindow, int row)
{
    UBYTE surface;

    if (row > pstWindow->WindowDef.RowCount)
        return;

    for (surface = 0; surface < pstWindow->num_surfaces; surface++)
    {
        if (pstWindow->win_render_buff[surface])
        {
            ULONG col = ccgfxGetWndFillColour(pstWindow, (BOOLEAN)surface);
            if ( OK != sub_cb_actions.SubCbActionFillRect(pstWindow->win_render_buff[0],
                            0,
                            (row * pstWindow->WindowDef.row_height),
                            pstWindow->WindowDef.width,
                            pstWindow->WindowDef.row_height,
                            col))
            {
                CCDISP_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"ccgfxFillRow",   \
                    "Window Fill Color Failed Wnd_id = %d", pstWindow->WndId));
            }
        }
    }

    ccgfxUpdateWindow(pstWindow);
}


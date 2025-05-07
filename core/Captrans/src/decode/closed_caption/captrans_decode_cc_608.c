/*
Copyright (c) 2002  : NDS - News Digital Systems
---------------------------------------------------------------------------
P R O P R I E T A R Y    &    C O N F I D E N T I A L
---------------------------------------------------------------------------
The copyright of this document is vested in DigiMedia Vision Ltd. without
whose prior written permission its contents must not be published,adapted
or reproduced in any form or disclosed or issued to any third party.
*/

/*
---------------------------------------------------------------------------
Purpose:    This module processes the byte stream to parse caption commands
            and data bytes. The bytes processed by this module is defined in
            section 7 of EIA-608 document.
---------------------------------------------------------------------------
Last Modification  (Ref. PVCS for Modification History)
$Revision:   1.18  $$Author:   parryr  $$Date:   Oct 31 2007 12:06:48  $
=========================================================================*/

/*=========================================================================
Header files.
=========================================================================*/

#include <string.h>

#include <semaphore.h>
#include "systemobject.h"
#include "systemobject_clci.h"
#include "systemitc_api.h"
#include "captrans_common.h"
#include "captrans_private_common.h"
#include "captrans_config.h"
#include "captrans_utils.h"
#include "captrans_decode_cc.h"
#include "captrans_decode_cc_private.h"
#include "captrans_decode_cc_attributes.h"

#define CAPTRANS_DECODE_CC_608_SEMI_TRASNPARENT 0x10U

static CAPTRANS_OUTPUT_STYLE_Colour f_captrans_decode_608_clut[CAPTRANS_DECODE_CC_608_NUM_COLOURS] =
{
    {0xFFU, 0xFFU, 0xFFU, 0xFFU},   /* White */
    {0x00U, 0xFFU, 0x00U, 0xFFU},   /* Green */
    {0x00U, 0x00U, 0xFFU, 0xFFU},   /* Blue */
    {0x00U, 0xFFU, 0xFFU, 0xFFU},   /* Cyan */
    {0xFFU, 0x00U, 0x00U, 0xFFU},   /* Red */
    {0xFFU, 0xFFU, 0x00U, 0xFFU},   /* Yellow */
    {0xFFU, 0x00U, 0xFFU, 0xFFU},   /* Magenta */
    {0xFFU, 0xFFU, 0xFFU, 0xFFU},   /* Black */
    {0xFFU, 0xFFU, 0xFFU, 0x7FU},   /* Semi-Transparent White */
    {0x00U, 0xFFU, 0x00U, 0x7FU},   /* Semi-Transparent Green */
    {0x00U, 0x00U, 0xFFU, 0x7FU},   /* Semi-Transparent Blue */
    {0x00U, 0xFFU, 0xFFU, 0x7FU},   /* Semi-Transparent Cyan */
    {0xFFU, 0x00U, 0x00U, 0x7FU},   /* Semi-Transparent Red */
    {0xFFU, 0xFFU, 0x00U, 0x7FU},   /* Semi-Transparent Yellow */
    {0xFFU, 0x00U, 0xFFU, 0x7FU},   /* Semi-Transparent Magenta */
    {0xFFU, 0xFFU, 0xFFU, 0x7FU},   /* Semi-Transparent Black */
    {0x00U, 0x00U, 0x00U, 0x00U},   /* Transparent */
};

static uint8_t f_captrans_decode_608_row_code[16U] =
{
    10U, 11U, 0U, 1U, 2U, 3U, 11U, 12U, 13U, 14U, 4U, 5U, 6U, 7U, 8U, 9U
};

static uint16_t f_captrans_decode_608_spanish_utf16[8U] =
{
    0x00C1U, /* capital A with acute accent */
    0x00C9U, /* capital E with acute accent */
    0x00D3U, /* capital O with acute accent */
    0x00DAU, /* capital U with acute accent */
    0x00DCU, /* capital U with umlaut */
    0x00FCU, /* small u with umlaut */
    0x2018U, /* open single quote */
    0x00A1U, /* inverted exclamation mark */
};

static uint16_t f_captrans_decode_608_miscellaneous_utf16[8U] =
{
    0x002AU, /* Asterisk */
    0x0027U, /* plane single quote */
    0x2014U, /* em dash */
    0x00A9U, /* Copyright */
    0x2120U, /* Servicemark */
    0x2022U, /* round bullet */
    0x201CU, /* opening double quotes */
    0x201DU, /* closing double quotes */
};

static uint16_t f_captrans_decode_608_french_utf16[16U] =
{
    0x00C0U, /* capital A with grave accent */
    0x00C2U, /* capital A with circumflex accent */
    0x00C7U, /* capital C with cedilla */
    0x00C8U, /* capital E with grave accent */
    0x00CAU, /* capital E circumflex accent */
    0x00CBU, /* capital E with umlaut mark */
    0x00EBU, /* small e with umlaut */
    0x00CCU, /* capital I with circumflex accent */
    0x00CFU, /* capital I with umlaut mark */
    0x00EFU, /* small i with umlaut */
    0x00D2U, /* capital O with circumflex accent */
    0x00D9U, /* capital U with grave accent */
    0x00F9U, /* small u with grave accent */
    0x00DBU, /* capital U with circumflex accent */
    0x00ABU, /* opening guillemets */
    0x00BBU, /* closing guillemets */
};

static uint16_t f_captrans_decode_608_portuguese_utf16[16U] =
{
    0x00C3U, /* capital A with tilde */
    0x00E3U, /* small a with tilde */
    0x00CDU, /* capital I with acute accent */
    0x00CCU, /* capital I with grave accent */
    0x00ECU, /* small i with grave accent */
    0x00D2U, /* capital O with grave accent */
    0x00F2U, /* small o with grave accent */
    0x00D5U, /* capital O with tilde */
    0x00F5U, /* small o with tilde */
    0x007BU, /* opening brace */
    0x007DU, /* closing brace */
    0x005CU, /* backslash */
    0x005EU, /* caret */
    0x005FU, /* Underbar */
    0x00A6U, /* pipe */
    0x007EU, /* tilde */
};

static uint16_t f_captrans_decode_608_german_utf16[8U] =
{
    0x00C4U, /* capital A with umlaut */
    0x00E4U, /* small a with umlaut */
    0x00D6U, /* capital O with umlaut */
    0x00F6U, /* small o with umlaut */
    0x00DFU, /* eszert */
    0x00A5U, /* yen */
    0x00A4U, /* non-specific currency sign */
    0x007CU, /* vertical bar */
};

static uint16_t f_captrans_decode_608_danish_utf16[8U] =
{
    0x00C5U, /* capital A with ring */
    0x00E5U, /* small a with ring */
    0x00D8U, /* capital O with slash */
    0x00F8U, /* small o with slash */
    0x2308U, /* upper left corner */
    0x2309U, /* upper right corner */
    0x230AU, /* lower left corner */
    0x230BU, /* lower right corner */
};

static uint16_t f_captrans_decode_608_special_characters_utf16[16] =
{
    0x00AEU, /* registration mark */
    0x00B0U, /* degree sign */
    0x00BDU, /* 1/2 */
    0x00BFU, /* Inverse query */
    0x2122U, /* Trademark symbol */
    0x00A2U, /* Cent sign */
    0x00A3U, /* Pounds Sterling sign */
    0x266AU, /* Music note */
    0x00E0U, /* small a with grave accent */
    0x0020U, /* transparent space */
    0x00E8U, /* small e with grave accent */
    0x00E2U, /* small a with circumflex */
    0x00EAU, /* small e with circumflex */
    0x00EEU, /* small i with circumflex */
    0x00F4U, /* small o with circumflex */
    0x00FBU /* small u with circumflex */
};

static uint16_t f_captrans_decode_608_char_codes_utf16[0x80] =
{
    0x0000U,  0x0001U, 0x0002U, 0x0003U, 0x0004U, 0x0005U, 0x0006U, 0x0007U, 0x0008U, 0x0009U, 0x000AU, 0x000BU, 0x000CU, 0x000DU, 0x000EU, 0x000FU,
    0x0010U,  0x0011U, 0x0012U, 0x0013U, 0x0014U, 0x0015U, 0x0016U, 0x0017U, 0x0018U, 0x0019U, 0x001AU, 0x001BU, 0x001CU, 0x001DU, 0x001EU, 0x001FU,
    0x0020U,  0x0021U, 0x0022U, 0x0023U, 0x0024U, 0x0025U, 0x0026U, 0x0027U, 0x0028U, 0x0029U, 0x00C1U, 0x002BU, 0x002CU, 0x002DU, 0x002EU, 0x002FU,
    0x0030U,  0x0031U, 0x0032U, 0x0033U, 0x0034U, 0x0035U, 0x0036U, 0x0037U, 0x0038U, 0x0039U, 0x003AU, 0x003BU, 0x003CU, 0x003DU, 0x003EU, 0x003FU,
    0x0040U,  0x0041U, 0x0042U, 0x0043U, 0x0044U, 0x0045U, 0x0046U, 0x0047U, 0x0048U, 0x0049U, 0x004AU, 0x004BU, 0x004CU, 0x004DU, 0x004EU, 0x004FU,
    0x0050U,  0x0051U, 0x0052U, 0x0053U, 0x0054U, 0x0055U, 0x0056U, 0x0057U, 0x0058U, 0x0059U, 0x005AU, 0x005BU, 0x00C9U, 0x005DU, 0x00EDU, 0x00F3U,
    0x00DAU,  0x0061U, 0x0062U, 0x0063U, 0x0064U, 0x0065U, 0x0066U, 0x0067U, 0x0068U, 0x0069U, 0x006AU, 0x006BU, 0x006CU, 0x006DU, 0x006EU, 0x006FU,
    0x0070U,  0x0071U, 0x0072U, 0x0073U, 0x0074U, 0x0075U, 0x0076U, 0x0077U, 0x0078U, 0x0079U, 0x007AU, 0x00C7U, 0x00F7U, 0x00D1U, 0x00F1U, 0x2588U,
};

static bool CAPTRANS_DECODE_CC_CEA608_StyleEqual(const CAPTRANS_DECODE_CC_608_Cell *cell_a, const CAPTRANS_DECODE_CC_608_Cell *cell_b);
static uint16_t CAPTRANS_DECODE_CC_DecodeExtendedCharacterSet(const uint8_t * code);
static void CAPTRANS_DECODE_CC_DecodeMiscellaneousControlCodes14(CAPTRANS_DECODE_CC_Decoder *decoder, const uint8_t *code);
static void CAPTRANS_DECODE_CC_DecodeMiscellaneousControlCodes17(CAPTRANS_DECODE_CC_Decoder *decoder, const uint8_t *code, uint16_t *char_code);

/*=========================================================================
Definitions of external linkage (i.e. public) functions.
=========================================================================*/

/*--------------------------------------------------------------------------
Function Name: CAPTRANS_DECODE_CC_CEA608_OpenModule
*/
CAPTRANS_STATUS CAPTRANS_DECODE_CC_CEA608_Init(CAPTRANS_DECODE_CC_Decoder *decoder)
{
    CAPTRANS_STATUS status = CAPTRANS_STATUS_OK;
    CAPTRANS_OUTPUT_ATTRIBUTE_Font font;

    decoder->default_font.family = (const uint8_t*)"\"CEA-608\",monospace,\"Tiresias\",sans-serif";
    decoder->default_font.size = CAPTRANS_DECODE_CC_608_GRID_CELL_HEIGHT;
    decoder->default_font.width= CAPTRANS_DECODE_CC_608_GRID_CELL_WIDTH;
    decoder->default_font.font_style = CAPTRANS_OUTPUT_STYLE_FONT_STYLE_Normal;
    decoder->default_font.bold = false;

    font.family = (const uint8_t*)"\"Teletext Double Height\",\"Teletext\",monospace,\"Tiresias\",sans-serif";
    font.size = 2U*CAPTRANS_DECODE_CC_608_GRID_CELL_HEIGHT;
    font.width = CAPTRANS_DECODE_CC_608_GRID_CELL_WIDTH;
    status |= CAPTRANS_OUTPUT_addFont(decoder->output_handle, &decoder->cea608.font_double_handle);
    status |= CAPTRANS_OUTPUT_setFontAttributes(decoder->cea608.font_double_handle, &font);

    decoder->default_style.parent_style_handle = CAPTRANS_HANDLE_INVALID;
    decoder->default_style.flags = 0U;
    decoder->default_style.wrap = false;

    CAPTRANS_MEMSET(&decoder->default_region, 0, sizeof(decoder->default_region));
    decoder->default_region.region_id = (const uint8_t*)"Default";
    decoder->default_region.regionAnchorX = 0U;
    decoder->default_region.regionAnchorY = 0U;
    decoder->default_region.regionViewportAnchorX = 0U;
    decoder->default_region.regionViewportAnchorY = 0U;
    decoder->default_region.scroll = CAPTRANS_OUTPUT_REGION_Scroll_Unset;

    decoder->safe_x = (CAPTRANS_DECODE_CC_608_SCREEN_WIDTH - (CAPTRANS_DECODE_CC_608_GRID_COLUMNS*CAPTRANS_DECODE_CC_608_GRID_CELL_WIDTH))/2U;
    decoder->safe_y = (CAPTRANS_DECODE_CC_608_SCREEN_HEIGHT - (CAPTRANS_DECODE_CC_608_GRID_LINES*CAPTRANS_DECODE_CC_608_GRID_CELL_HEIGHT))/2U;
    decoder->safe_width = CAPTRANS_DECODE_CC_608_GRID_COLUMNS*CAPTRANS_DECODE_CC_608_GRID_CELL_WIDTH;
    decoder->safe_height = CAPTRANS_DECODE_CC_608_GRID_LINES*CAPTRANS_DECODE_CC_608_GRID_CELL_HEIGHT;
    decoder->default_region.width = CAPTRANS_DECODE_CC_608_SCREEN_WIDTH;
    decoder->default_region.height = CAPTRANS_DECODE_CC_608_SCREEN_HEIGHT;
    decoder->default_region.lines = CAPTRANS_DECODE_CC_608_SCREEN_HEIGHT/CAPTRANS_DECODE_CC_608_GRID_CELL_HEIGHT;
    decoder->default_region.aspect_width = 4U;
    decoder->default_region.aspect_height = 3U;
    decoder->default_region.hard_of_heaing = false;

    decoder->cea608.sub_channel = 2U; /* chauses invalid chnnel match until control code is recieved */
    decoder->cea608.last_code[0U] = 0U;
    decoder->cea608.last_code[1U] = 0U;
    decoder->cea608.open_cue_count = 0U;
    CAPTRANS_MEMSET(decoder->cea608.open_cue_handle, 0, sizeof(decoder->cea608.open_cue_handle));
    decoder->cea608.mode = CAPTRANS_DECODE_CC_608_MODE_POP_ON;
    decoder->cea608.row = 0U;
    decoder->cea608.column = 0U;
    decoder->cea608.roll_up = 0U;
    decoder->cea608.roll_up_row = 0U;
    decoder->cea608.foreground = 0x00U;
    decoder->cea608.background = 0x07U;
    decoder->cea608.style_flags = 0U;
    CAPTRANS_MEMSET(decoder->cea608.page, 0, sizeof(decoder->cea608.page));
    decoder->cea608.front_page = 0U;

    return status;
}

/*--------------------------------------------------------------------------
Function Name: CAPTRANS_DECODE_CC_CEA608_CloseModule
*/
CAPTRANS_STATUS CAPTRANS_DECODE_CC_CEA608_Term(CAPTRANS_DECODE_CC_Decoder *decoder)
{
    CAPTRANS_STATUS status = CAPTRANS_STATUS_OK;

    status |= CAPTRANS_OUTPUT_removeFont(decoder->cea608.font_double_handle);
    decoder->cea608.font_double_handle = CAPTRANS_HANDLE_INVALID;
    return status;
}

static uint16_t CAPTRANS_DECODE_CC_DecodeExtendedCharacterSet(const uint8_t * code)
{
    uint16_t char_code = 0x0020U;

    if(code[0] ==0x12U)
    {
        /* Extended Character Set */
        if((code[1U] >= 0x20U) && (code[1U] <= 0x27U))
        {
            char_code = f_captrans_decode_608_spanish_utf16[code[1U]&0x07U];
        }
        else if((code[1U] >= 0x28U) && (code[1U] <= 0x2FU))
        {
            char_code = f_captrans_decode_608_miscellaneous_utf16[code[1U]&0x07U];
        }
        else if((code[1U] >= 0x30U) && (code[1U] <= 0x3FU))
        {
            char_code = f_captrans_decode_608_french_utf16[code[1U]&0x0FU];
        }
        else
        {
            /* Unknown code */
        }
    }
    else if(code[0U] ==0x13U)
    {
        /* Extended Character Set */
        if((code[1U] >= 0x20U) && (code[1U] <= 0x2FU))
        {
            char_code = f_captrans_decode_608_portuguese_utf16[code[1U]&0x0FU];
        }
        else if((code[1U] >= 0x30U) && (code[1U] <= 0x37U))
        {
            char_code = f_captrans_decode_608_german_utf16[code[1U]&0x07U];
        }
        else if((code[1U] >= 0x37U) && (code[1U] <= 0x3FU))
        {
            char_code = f_captrans_decode_608_danish_utf16[code[1U]&0x07U];
        }
        else
        {
            /* Unknown code */
        }
    }
    else
    {
        /* Unknown code */
    }
    return char_code;
}

static void CAPTRANS_DECODE_CC_DecodeMiscellaneousControlCodes14(CAPTRANS_DECODE_CC_Decoder *decoder, const uint8_t *code)
{
    CAPTRANS_DECODE_CC_608_Cell *cell;
    DIAG_DECLARE_FUNCTION("CAPTRANS_DECODE_CC_DecodeMiscellaneousControlCodes14");

    /* Range check row and column to access arrays safely */
    if(decoder->cea608.row >= CAPTRANS_DECODE_CC_608_GRID_LINES)
    {
        decoder->cea608.row = CAPTRANS_DECODE_CC_608_GRID_LINES - 1U;
    }
    if(decoder->cea608.column >= CAPTRANS_DECODE_CC_608_GRID_COLUMNS)
    {
        decoder->cea608.column = CAPTRANS_DECODE_CC_608_GRID_COLUMNS - 1U;
    }

    /* Miscellaneous Control Codes 0x14 */
    switch(code[1U])
    {
    case 0x20U:
        /* (RCL) Resume caption loading (Pop-On Style) */
        DIAG_LOG_INFO(CAPTRANS_LogID, ("RCL"));
        decoder->cea608.mode = CAPTRANS_DECODE_CC_608_MODE_POP_ON;
        decoder->cea608.roll_up = 0U;
        break;
    case 0x21U:
        /* (BS) Backspace */
        DIAG_LOG_INFO(CAPTRANS_LogID, ("BS"));
        if(decoder->cea608.column > 0U)
        {
            decoder->cea608.column--;
        }
        if(CAPTRANS_DECODE_CC_608_MODE_POP_ON == decoder->cea608.mode)
        {
            cell = &decoder->cea608.page[(decoder->cea608.front_page + 1U) & 0x1U][decoder->cea608.row][decoder->cea608.column];
        }
        else
        {
            cell = &decoder->cea608.page[decoder->cea608.front_page][decoder->cea608.row][decoder->cea608.column];
            decoder->update = true;
        }
        CAPTRANS_MEMSET(cell, 0, sizeof(CAPTRANS_DECODE_CC_608_Cell));
        break;
    case 0x22U:
        /* (AOF) Reserved (formaly Alarm Off) */
        DIAG_LOG_INFO(CAPTRANS_LogID, ("AOF"));
        break;
    case 0x23U:
        /* (AON) Reserved (formaly Alarm On) */
        DIAG_LOG_INFO(CAPTRANS_LogID, ("AON"));
        break;
    case 0x24U:
        /* (DER) Delete End of Row */
        DIAG_LOG_INFO(CAPTRANS_LogID, ("DER"));
        if(CAPTRANS_DECODE_CC_608_MODE_POP_ON == decoder->cea608.mode)
        {
            CAPTRANS_MEMSET(&decoder->cea608.page[(decoder->cea608.front_page + 1U) & 0x1U][decoder->cea608.row][decoder->cea608.column], 0, ((size_t)CAPTRANS_DECODE_CC_608_GRID_COLUMNS - (size_t)decoder->cea608.column)*sizeof(CAPTRANS_DECODE_CC_608_Cell));
        }
        else
        {
            CAPTRANS_MEMSET(&decoder->cea608.page[decoder->cea608.front_page][decoder->cea608.row][decoder->cea608.column], 0, ((size_t)CAPTRANS_DECODE_CC_608_GRID_COLUMNS - (size_t)decoder->cea608.column)*sizeof(CAPTRANS_DECODE_CC_608_Cell));
            decoder->update = true;
        }
        break;
    case 0x25U:
        /* (RU2) Roll-Up Captions-2 Rows */
        DIAG_LOG_INFO(CAPTRANS_LogID, ("RU2"));
        decoder->cea608.mode = CAPTRANS_DECODE_CC_608_MODE_ROLL_UP;
        decoder->cea608.roll_up = 2U;
        if(decoder->cea608.row >= decoder->cea608.roll_up)
        {
            decoder->cea608.roll_up_row = decoder->cea608.row;
        }
        else
        {
            decoder->cea608.roll_up_row = decoder->cea608.roll_up;
        }
        break;
    case 0x26U:
        /* (RU3) Roll-Up Captions-3 Rows */
        DIAG_LOG_INFO(CAPTRANS_LogID, ("RU3"));
        decoder->cea608.mode = CAPTRANS_DECODE_CC_608_MODE_ROLL_UP;
        decoder->cea608.roll_up = 3U;
        decoder->cea608.roll_up_row = decoder->cea608.row;
        if(decoder->cea608.row >= decoder->cea608.roll_up)
        {
            decoder->cea608.roll_up_row = decoder->cea608.row;
        }
        else
        {
            decoder->cea608.roll_up_row = decoder->cea608.roll_up;
        }
        break;
    case 0x27U:
        /* (RU4) Roll-Up Captions-4 Rows */
        DIAG_LOG_INFO(CAPTRANS_LogID, ("RU4"));
        decoder->cea608.mode = CAPTRANS_DECODE_CC_608_MODE_ROLL_UP;
        decoder->cea608.roll_up = 4U;
        decoder->cea608.roll_up_row = decoder->cea608.row;
        if(decoder->cea608.row >= decoder->cea608.roll_up)
        {
            decoder->cea608.roll_up_row = decoder->cea608.row;
        }
        else
        {
            decoder->cea608.roll_up_row = decoder->cea608.roll_up;
        }
        break;
    case 0x28U:
        /* (FON) Flash On */
        DIAG_LOG_INFO(CAPTRANS_LogID, ("FON"));
        break;
    case 0x29U:
        /* (RDC) Resume Direct Captioning (Paint-On Style) */
        DIAG_LOG_INFO(CAPTRANS_LogID, ("RCD"));
        decoder->cea608.mode = CAPTRANS_DECODE_CC_608_MODE_PAINT_ON;
        decoder->cea608.roll_up = 0U;
        break;
    case 0x2AU:
        /* (TR) Text Restart (Text Mode) */
        DIAG_LOG_INFO(CAPTRANS_LogID, ("TR"));
        decoder->cea608.mode = CAPTRANS_DECODE_CC_608_MODE_TEXT;
        decoder->cea608.roll_up = 14U;
        decoder->cea608.roll_up_row = decoder->cea608.roll_up;
        decoder->cea608.row = 0U;
        decoder->cea608.column = 0U;
        break;
    case 0x2BU:
        /* (RTD) Resume Text Display (Text Mode) */
        DIAG_LOG_INFO(CAPTRANS_LogID, ("RTD"));
        decoder->cea608.mode = CAPTRANS_DECODE_CC_608_MODE_TEXT;
        decoder->cea608.roll_up = 14U;
        decoder->cea608.roll_up_row = decoder->cea608.roll_up;
        decoder->cea608.row = 0U;
        decoder->cea608.column = 0U;
        break;
    case 0x2CU:
        /* (EDM) Erase Display Memory */
        DIAG_LOG_INFO(CAPTRANS_LogID, ("EDM"));
        CAPTRANS_MEMSET(decoder->cea608.page[decoder->cea608.front_page], 0, sizeof(decoder->cea608.page[decoder->cea608.front_page]));
        decoder->update = true;
        break;
    case 0x2DU:
        /* (CR) Carriage Return */
        DIAG_LOG_INFO(CAPTRANS_LogID, ("CR"));
        if(0U != decoder->cea608.roll_up)
        {
            if(decoder->cea608.row >= decoder->cea608.roll_up_row)
            {
                memmove(decoder->cea608.page[decoder->cea608.front_page][decoder->cea608.roll_up_row-1U],
                        decoder->cea608.page[decoder->cea608.front_page][decoder->cea608.roll_up_row],
                        ((size_t)decoder->cea608.roll_up-1U)*sizeof(decoder->cea608.page[decoder->cea608.front_page][decoder->cea608.roll_up_row]));
            }
        }
        else
        {
            decoder->cea608.row++;
        }
        decoder->cea608.column = 0U;
        break;
    case 0x2EU:
        /* (ENM) Erase Non-Displayed Memory */
        DIAG_LOG_INFO(CAPTRANS_LogID, ("ENM"));
        CAPTRANS_MEMSET(decoder->cea608.page[(decoder->cea608.front_page + 1U) & 0x1U], 0, sizeof(decoder->cea608.page[(decoder->cea608.front_page + 1U) & 0x1U]));
        break;
    case 0x2FU:
        /* (EOC) End of Caption (Flip Memories) */
        DIAG_LOG_INFO(CAPTRANS_LogID, ("EOC"));
        decoder->cea608.mode = CAPTRANS_DECODE_CC_608_MODE_POP_ON;
        decoder->cea608.front_page = (decoder->cea608.front_page + 1U) & 0x1U;
        decoder->update = true;
        break;
    default:
        /* Unknown code */
        break;
    }
}

static void CAPTRANS_DECODE_CC_DecodeMiscellaneousControlCodes17(CAPTRANS_DECODE_CC_Decoder *decoder, const uint8_t *code, uint16_t *char_code)
{
    DIAG_DECLARE_FUNCTION("CAPTRANS_DECODE_CC_DecodeMiscellaneousControlCodes17");

    /* Miscellaneous Control Codes 0x17 */
    switch(code[1U])
    {
    case 0x2DU:
        /* (BT) Background Transparent */
        DIAG_LOG_INFO(CAPTRANS_LogID, ("BT"));
        char_code[0] = 0x0020U;
        decoder->cea608.background = 0x10U;
        break;
    case 0x2EU:
        /* (FA) Foreground Black */
        DIAG_LOG_INFO(CAPTRANS_LogID, ("FA"));
        char_code[0] = 0x0020U;
        decoder->cea608.foreground = 0x07U;
        decoder->cea608.style_flags = decoder->cea608.style_flags & (uint8_t)(~CAPTRANS_DECODE_CC_608_STYLE_UNDERLINE);
        break;
    case 0x2FU:
        /* (FAU) Foreground Black Underline */
        DIAG_LOG_INFO(CAPTRANS_LogID, ("FAU"));
        char_code[0] = 0x0020U;
        decoder->cea608.foreground = 0x07U;
        decoder->cea608.style_flags = decoder->cea608.style_flags | CAPTRANS_DECODE_CC_608_STYLE_UNDERLINE;
        break;

    /* Miscellaneous Control Codes */
    case 0x21U:
        /* (TO1) Tab Offset 1 Column */
        DIAG_LOG_INFO(CAPTRANS_LogID, ("TO1"));
        decoder->cea608.column += 1U;
        break;
    case 0x22U:
        /* (TO2) Tab Offset 2 Columns */
        DIAG_LOG_INFO(CAPTRANS_LogID, ("TO2"));
        decoder->cea608.column += 2U;
        break;
    case 0x23U:
        /* (TO3) Tab Offset 3 Columns */
        DIAG_LOG_INFO(CAPTRANS_LogID, ("TO3"));
        decoder->cea608.column += 3U;
        break;

    /* Special Assignments */
    case 0x24U:
        /* Standard character set */
        decoder->cea608.style_flags = decoder->cea608.style_flags & (uint8_t)(~CAPTRANS_DECODE_CC_608_STYLE_DOUBLE_HEIGHT);
        break;
    case 0x25U:
        /* Standard character set - double height */
        decoder->cea608.style_flags = decoder->cea608.style_flags | CAPTRANS_DECODE_CC_608_STYLE_DOUBLE_HEIGHT;
        break;
    case 0x26U:
        /* 1st private character set */
        /* not supported */
        break;
    case 0x27U:
        /* 2nd private character set */
        /* not supported */
        break;
    case 0x28U:
        /* People's Repoblic of China character set */
        /* not supported */
        break;
    case 0x29U:
        /* Korean Standard character set */
        /* not supported */
        break;
    case 0x2AU:
        /* 1st registered character set */
        /* not supported */
        break;
    default:
        /* Unknown code */
        break;
    }
}

void CAPTRANS_DECODE_CC_DecodeField(CAPTRANS_DECODE_CC_Decoder *decoder, uint8_t code_length, uint8_t *code, bool even_field)
{
    uint8_t i;
    uint8_t j;
    uint8_t channel;
    uint8_t row_code;
    uint16_t char_code[2];
    CAPTRANS_DECODE_CC_608_Cell *cell;

    DIAG_DECLARE_FUNCTION("CAPTRANS_DECODE_CC_DecodeField");
    for(i = 0U; i < code_length; i+=2U)
    {
        if(CAPTRANS_UTILS_OddParityError(code[i]))
        {
            DIAG_LOG_WARN(CAPTRANS_LogID, ("parity error field %u byte 0 0x%02X", even_field, code[i]));
        }
        else if(CAPTRANS_UTILS_OddParityError(code[i+1U]))
        {
            DIAG_LOG_WARN(CAPTRANS_LogID, ("parity error field %u byte 1 0x%02X", even_field, code[i+1U]));
        }
        else
        {
            /* drop parity bits now */
            code[i] &= 0x7FU;
            code[i+1U] &= 0x7FU;

            if(code[i] != 0x00U)
            {
                if(even_field)
                {
                    channel = 3U;
                }
                else
                {
                    channel = 1U;
                }
                if(code[i] < 0x20U)
                {
                    decoder->cea608.sub_channel = (uint8_t)(code[i] >> 3U) & 1U;
                    /* drop channel bit now */
                    code[i] &= 0xF7U;
                }
                channel += decoder->cea608.sub_channel;


                if(channel == decoder->caption_service_number)
                {
                    char_code[0] = 0x0000U;
                    char_code[1] = 0x0000U;

                    if((code[i] & 0x70U) == 0x00U)
                    {
                        /* Extended data service not needed */
                    }
                    else if((code[i] & 0x70U) == 0x10U)
                    {
                        /* Control code */

                        /* Check for repeat control codes (This is normal for signal robustness) */
                        if((code[i] != decoder->cea608.last_code[0U]) || (code[i+1U] != decoder->cea608.last_code[1U]))
                        {
                            decoder->cea608.last_code[0U] = code[i];
                            decoder->cea608.last_code[1U] = code[i+1U];

                            if((code[i+1U] & 0x40U) == 0x40U)
                            {
                                /* preamble code */
                                if(CAPTRANS_DECODE_CC_608_MODE_TEXT != decoder->cea608.mode)
                                {
                                    row_code = (uint8_t)((code[i] & 0x7U) << 1U) | (uint8_t)((code[i+1U] & 0x20U) >> 5U);
                                    decoder->cea608.row = f_captrans_decode_608_row_code[row_code & 0x0FU];
                                }

                                if((code[i+1U] & 0x10U) == 0x10U)
                                {
                                    /* Row Preamble Indent */
                                    decoder->cea608.column = (uint8_t)((code[i+1U] & 0x0EU) << 1U);
                                    DIAG_LOG_INFO(CAPTRANS_LogID, ("PAC row=%u column=%u", decoder->cea608.row, decoder->cea608.column));
                                }
                                else
                                {
                                    decoder->cea608.column = 0U;

                                    /* Row Preamble Colour */
                                    decoder->cea608.foreground = (uint8_t)((code[i+1U] & 0x0EU) >> 1U);
                                    if(decoder->cea608.foreground == 0x07U)
                                    {
                                        decoder->cea608.foreground = 0x00U;
                                        decoder->cea608.style_flags = decoder->cea608.style_flags | CAPTRANS_DECODE_CC_608_STYLE_ITALIC;
                                    }
                                    else
                                    {
                                        decoder->cea608.style_flags = decoder->cea608.style_flags & (uint8_t)(~CAPTRANS_DECODE_CC_608_STYLE_ITALIC);
                                    }
                                    DIAG_LOG_INFO(CAPTRANS_LogID, ("PAC row=%u colour=%u", decoder->cea608.row, decoder->cea608.foreground));
                                }
                                if((code[i+1U] & 0x01U) == 0x01U)
                                {
                                    decoder->cea608.style_flags = decoder->cea608.style_flags | CAPTRANS_DECODE_CC_608_STYLE_UNDERLINE;
                                }
                                else
                                {
                                    decoder->cea608.style_flags = decoder->cea608.style_flags & (uint8_t)(~CAPTRANS_DECODE_CC_608_STYLE_UNDERLINE);
                                }
                            }
                            else
                            {
                                switch(code[i])
                                {
                                case 0x10U:
                                    if((code[i+1U] & 0x30U) == 0x20U)
                                    {
                                        /* Mid row codes */
                                        char_code[0] = 0x0020U;
                                        decoder->cea608.background = (uint8_t)((code[i+1U] & 0x0EU) >> 1U);
                                        if((code[i+1U] & 0x01U) == 0x01U)
                                        {
                                            decoder->cea608.background |= CAPTRANS_DECODE_CC_608_SEMI_TRASNPARENT;
                                        }
                                    }
                                    break;

                                case 0x11U:
                                    if((code[i+1U] & 0x30U) == 0x20U)
                                    {
                                        /* Mid row codes */
                                        char_code[0] = 0x0020U;
                                        decoder->cea608.foreground = (uint8_t)((code[i+1U] & 0x0EU) >> 1U);
                                        if(decoder->cea608.foreground == 0x07U)
                                        {
                                            decoder->cea608.foreground = 0x00U;
                                            decoder->cea608.style_flags = decoder->cea608.style_flags | CAPTRANS_DECODE_CC_608_STYLE_ITALIC;
                                        }
                                        else
                                        {
                                            decoder->cea608.style_flags = decoder->cea608.style_flags & (uint8_t)(~CAPTRANS_DECODE_CC_608_STYLE_ITALIC);
                                        }
                                        if((code[i+1U] & 0x01U) == 0x01U)
                                        {
                                            decoder->cea608.style_flags = decoder->cea608.style_flags | CAPTRANS_DECODE_CC_608_STYLE_UNDERLINE;
                                        }
                                        else
                                        {
                                            decoder->cea608.style_flags = decoder->cea608.style_flags & (uint8_t)(~CAPTRANS_DECODE_CC_608_STYLE_UNDERLINE);
                                        }
                                        DIAG_LOG_INFO(CAPTRANS_LogID, ("MRC column=%u colour=%u style_flags=%u", decoder->cea608.column, decoder->cea608.foreground, decoder->cea608.style_flags));
                                    }
                                    else if((code[i+1U] & 0x30U) == 0x30U)
                                    {
                                        /* Special Characters */
                                        char_code[0] = f_captrans_decode_608_special_characters_utf16[code[i+1U] & 0x0FU];
                                    }
                                    else
                                    {
                                        /* Not handled */
                                    }
                                    break;

                                case 0x12U:
                                    /* Extended Character Set */
                                    char_code[0] = CAPTRANS_DECODE_CC_DecodeExtendedCharacterSet(&code[i]);
                                    break;

                                case 0x13U:
                                    /* Extended Character Set */
                                    char_code[0] = CAPTRANS_DECODE_CC_DecodeExtendedCharacterSet(&code[i]);
                                    break;

                                case 0x14U:
                                    /* Miscellaneous Control Codes 0x14 */
                                    CAPTRANS_DECODE_CC_DecodeMiscellaneousControlCodes14(decoder, &code[i]);
                                    break;

                                case 0x17U:
                                    /* Miscellaneous Control Codes 0x17 */
                                    CAPTRANS_DECODE_CC_DecodeMiscellaneousControlCodes17(decoder, &code[i], char_code);
                                    break;
                                default:
                                    /* Unknown code */
                                    break;
                                }
                            }
                        }
                    }
                    else
                    {
                        /* character codes */
                        char_code[0] = f_captrans_decode_608_char_codes_utf16[code[i]];
                        char_code[1] = f_captrans_decode_608_char_codes_utf16[code[i+1U]];
                    }

                    /* range check any cursor moves from above */
                    if(decoder->cea608.row >= CAPTRANS_DECODE_CC_608_GRID_LINES)
                    {
                        decoder->cea608.row = CAPTRANS_DECODE_CC_608_GRID_LINES - 1U;
                    }
                    if(decoder->cea608.column >= CAPTRANS_DECODE_CC_608_GRID_COLUMNS)
                    {
                        decoder->cea608.column = CAPTRANS_DECODE_CC_608_GRID_COLUMNS - 1U;
                    }

                    for(j = 0U; j < 2U; j++)
                    {
                        if(char_code[j] != 0x0000U)
                        {
                            if(CAPTRANS_DECODE_CC_608_MODE_POP_ON == decoder->cea608.mode)
                            {
                                cell = &decoder->cea608.page[(decoder->cea608.front_page + 1U) & 0x1U][decoder->cea608.row][decoder->cea608.column];
                            }
                            else
                            {
                                cell = &decoder->cea608.page[decoder->cea608.front_page][decoder->cea608.row][decoder->cea608.column];
                                decoder->update = true;
                            }
                            cell->foreground = decoder->cea608.foreground;
                            cell->background = decoder->cea608.background;
                            cell->style_flags = decoder->cea608.style_flags;
                            cell->code = char_code[j];
                            DIAG_LOG_INFO(CAPTRANS_LogID, ("char %c", (char)cell->code));

                            /* transparent space */
                            if((code[i] == 0x11U) && (code[i+1U] == 0x39U))
                            {
                                cell->visible = false;
                            }
                            else
                            {
                                cell->visible = true;
                            }

                            decoder->cea608.column++;
                            if(decoder->cea608.column >= CAPTRANS_DECODE_CC_608_GRID_COLUMNS)
                            {
                                decoder->cea608.column = CAPTRANS_DECODE_CC_608_GRID_COLUMNS - 1U;
                            }
                        }
                    }
                }
            }
        }
    }
}

static bool CAPTRANS_DECODE_CC_CEA608_StyleEqual(const CAPTRANS_DECODE_CC_608_Cell *cell_a, const CAPTRANS_DECODE_CC_608_Cell *cell_b)
{
    bool rv = true;

    if (cell_a->style_flags != cell_b->style_flags)
    {
        rv = false;
    }
    if(cell_a->background != cell_b->background)
    {
        rv = false;
    }
    if(cell_a->foreground != cell_b->foreground)
    {
        rv = false;
    }

    return rv;
}

void CAPTRANS_DECODE_CC_CEA608_Output(CAPTRANS_DECODE_CC_Decoder *decoder, ClockValue pts)
{
    uint8_t row;
    uint8_t cs; /* cue start x position */
    uint8_t ce; /* cue end position */
    uint8_t cse; /* cue span end position */
    uint8_t x;
    CAPTRANS_DECODE_CC_608_Cell* cells;
    CAPTRANS_DECODE_CC_608_Cell* cell;
    CAPTRANS_OUTPUT_CueHandle cue_handle = CAPTRANS_HANDLE_INVALID;
    CAPTRANS_OUTPUT_ATTRIBUTE_Cue cue;
    CAPTRANS_OUTPUT_Span span;
    CAPTRANS_OUTPUT_ATTRIBUTE_Style style;
    CAPTRANS_OUTPUT_StyleHandle style_handle;
    uint8_t span_text[(3U*CAPTRANS_DECODE_CC_608_GRID_COLUMNS)+1U]; /* allow utf16->utf8 and space for '\0' at and */
    uint8_t st_pos;
    CAPTRANS_OUTPUT_Time cue_time;
    uint32_t i;
    uint32_t j;
    uint32_t k;

    DIAG_DECLARE_FUNCTION("CAPTRANS_DECODE_CC_CEA608_Output");
    DIAG_LOG_FN_ENTRY(CAPTRANS_LogID);

    /* clear style cache */
    CAPTRANS_MEMSET(decoder->cea608.style_handle_cache, 0, sizeof(decoder->cea608.style_handle_cache));
    CAPTRANS_MEMSET(decoder->cea608.style_handle_cache_styles, 0, sizeof(decoder->cea608.style_handle_cache_styles));
    CAPTRANS_MEMSET(decoder->cea608.style_handle_cache_foregrounds, 0, sizeof(decoder->cea608.style_handle_cache_foregrounds));
    CAPTRANS_MEMSET(&cue_time, 0, sizeof(cue_time));

    cue_time.pts.high = pts.high;
    cue_time.pts.low = pts.low;

    if(decoder->cea608.open_cue_count != 0U)
    {
        for(i = 0U; i < decoder->cea608.open_cue_count; i++)
        {
            (void)CAPTRANS_OUTPUT_setCueEndTime(decoder->cea608.open_cue_handle[i], &cue_time);
        }
        if(!SYSTEM_STATUS_IS_OK(decoder->post_cue(decoder->control_handle, CAPTRANS_HANDLE_INVALID)))
        {
            DIAG_LOG_WARN(CAPTRANS_LogID, ("Failed to updated pending cues in control"));
        }
        decoder->cea608.open_cue_count = 0U;
    }


    for (row = 0U; row < CAPTRANS_DECODE_CC_608_GRID_LINES; row++)
    {
        cells = decoder->cea608.page[decoder->cea608.front_page][row];
        for (cs = 0U; cs < CAPTRANS_DECODE_CC_608_GRID_COLUMNS; cs++)
        {
            if (cells[cs].visible)
            {
                for (ce = (cs+1U); ce < CAPTRANS_DECODE_CC_608_GRID_COLUMNS; ce++)
                {
                    if (!(cells[ce].visible))
                    {
                        break;
                    }
                }

                cue.leftToRight = true;
                cue.vertical = CAPTRANS_OUTPUT_WritingDirection_Horizontal;
                cue.snapToLines = false;
                cue.line = row;
                cue.position = cs;
                cue.size = (uint32_t)ce - (uint32_t)cs;
                cue.align = CAPTRANS_OUTPUT_CUE_Align_Left;
                (void)CAPTRANS_OUTPUT_addCue(decoder->output_handle, &cue, &cue_handle);
                (void)CAPTRANS_OUTPUT_setCueInRegion(cue_handle, decoder->default_region_handle);

                for (x = cs; x < ce; x = cse)
                {
                    cell  = &cells[x];
                    st_pos = 0U;

                    for (cse = x; cse < ce; cse++)
                    {

                        if(!CAPTRANS_DECODE_CC_CEA608_StyleEqual(&cells[cse], cell))
                        {
                            break;
                        }
                        /* utf16 to utf8 */
                        if(st_pos < (sizeof(span_text)-3U))
                        {
                            if(cells[cse].code < 0x80U)
                            {
                                span_text[st_pos++] = (uint8_t)cells[cse].code;
                            }
                            else if(cells[cse].code < 0x800U)
                            {
                                span_text[st_pos++] = (uint8_t)((uint16_t)(cells[cse].code >> 6U ) | 0xC0U);
                                span_text[st_pos++] = (uint8_t)((cells[cse].code & 0x3FU ) | 0x80U);
                            }
                            else
                            {
                                span_text[st_pos++] = (uint8_t)((uint16_t)(cells[cse].code >> 12U ) | 0xE0U);
                                span_text[st_pos++] = (uint8_t)(((uint16_t)(cells[cse].code >> 6U) & 0x3FU) | 0x80U);
                                span_text[st_pos++] = (uint8_t)((cells[cse].code & 0x3FU ) | 0x80U);
                            }
                        }
                    }
                    if(st_pos < sizeof(span_text))
                    {
                        span_text[st_pos++] = 0x00U;
                    }

                    if(decoder->cea608.style_handle_cache[cell->style_flags][cells[x].foreground][cells[x].background] == CAPTRANS_HANDLE_INVALID)
                    {
                        CAPTRANS_MEMSET(&style, 0, sizeof(CAPTRANS_OUTPUT_ATTRIBUTE_Style));
                        style.parent_style_handle = decoder->default_style_handle;
                        style.flags = CAPTRANS_OUTPUT_STYLE_FLAGS_COLOUR | CAPTRANS_OUTPUT_STYLE_FLAGS_BACKGROUND;
                        style.colour.red = f_captrans_decode_608_clut[cells[x].foreground].red;
                        style.colour.green = f_captrans_decode_608_clut[cells[x].foreground].green;
                        style.colour.blue = f_captrans_decode_608_clut[cells[x].foreground].blue;
                        style.colour.alpha = f_captrans_decode_608_clut[cells[x].foreground].alpha;
                        style.background.red = f_captrans_decode_608_clut[cells[x].background].red;
                        style.background.green = f_captrans_decode_608_clut[cells[x].background].green;
                        style.background.blue = f_captrans_decode_608_clut[cells[x].background].blue;
                        style.background.alpha = f_captrans_decode_608_clut[cells[x].background].alpha;
                        if(cell->style_flags & CAPTRANS_DECODE_CC_608_STYLE_DOUBLE_HEIGHT)
                        {
                            style.font_handle = decoder->cea608.font_double_handle;
                        }
                        else
                        {
                            /* use default single hight font */
                            style.font_handle = CAPTRANS_HANDLE_INVALID;
                        }
                        (void)CAPTRANS_OUTPUT_addStyle(decoder->output_handle, &style_handle);
                        (void)CAPTRANS_OUTPUT_setStyleAttributes(style_handle, &style);

                        decoder->cea608.style_handle_cache[cell->style_flags][cells[x].foreground][cells[x].background] = style_handle;
                        decoder->cea608.style_handle_cache_styles[cell->style_flags] = true;
                        decoder->cea608.style_handle_cache_foregrounds[cells[x].foreground] = true;
                    }
                    else
                    {
                        style_handle = decoder->cea608.style_handle_cache[cell->style_flags][cells[x].foreground][cells[x].background];
                    }

                    span.style_handle = style_handle;
                    span.utf8_text = span_text;

                    (void)CAPTRANS_OUTPUT_addSpan(cue_handle, &span);

                }

                cs = ce-1U;

                (void)CAPTRANS_OUTPUT_setCueStartTime(cue_handle, &cue_time);
                if(decoder->cea608.open_cue_count < (CAPTRANS_DECODE_CC_608_GRID_COLUMNS*CAPTRANS_DECODE_CC_608_GRID_LINES))
                {
                    decoder->cea608.open_cue_handle[decoder->cea608.open_cue_count++] = cue_handle;
                }
                if(!SYSTEM_STATUS_IS_OK(decoder->post_cue(decoder->control_handle, cue_handle)))
                {
                    DIAG_LOG_WARN(CAPTRANS_LogID, ("Failed to post cue to control"));
                }
            }
        }
    }


    for(i = 0U; i < 8U; i++)
    {
        if(decoder->cea608.style_handle_cache_styles[i])
        {
            for(j = 0U; j < CAPTRANS_DECODE_CC_608_NUM_COLOURS; j++)
            {
                if(decoder->cea608.style_handle_cache_foregrounds[j])
                {
                    for(k = 0U; k < CAPTRANS_DECODE_CC_608_NUM_COLOURS; k++)
                    {
                        if(CAPTRANS_HANDLE_INVALID != decoder->cea608.style_handle_cache[i][j][k])
                        {
                            (void)CAPTRANS_OUTPUT_removeStyle(decoder->cea608.style_handle_cache[i][j][k]);
                            decoder->cea608.style_handle_cache[i][j][k] = CAPTRANS_HANDLE_INVALID;
                        }
                    }
                }
            }
        }
    }
    if(decoder->cea608.open_cue_count > 0U)
    {
        /* Ask CONTROL to process pending caption cue */
        if(!SYSTEM_STATUS_IS_OK(decoder->post_cue(decoder->control_handle, CAPTRANS_HANDLE_INVALID)))
        {
            DIAG_LOG_WARN(CAPTRANS_LogID, ("Failed ask CONTROL to process pending caption cue"));
        }
    }

    DIAG_LOG_FN_EXIT(CAPTRANS_LogID, 0U);
}

/***************************************************************************/
/*=========================================================================
End of File.
=========================================================================*/


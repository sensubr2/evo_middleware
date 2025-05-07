/* File: stdrawob.c */
/****************************************************************************
*  Copyright (c) 1995  : DMV - DigiMedia Vision
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in DigiMedia Vision Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
*****************************************************************************
*
*  Project Name        :
*  Task/Module Name    :  %qEnter Task/Module name:$
*  File Name           :  %-r%%-e%
*  Author              :  %qEnter Author / company:$
*  Originated          :  %date%ml2%dc2%ml6%dc3%mr3%date%ml5%dc3%mr2 %time
*
*  Description         :  stdrawob.c - These routines are used to draw and
*                      :  erase objects as part of the DrawPage function.
*
* Changes:-
*
* |Date    |Modified By      |Modifiation and reference
* ---------------------------------------------------------------------------
* |20/02/96|R L Morgan SSIL  |new GUI calls for text and bitmap
* |        |                 |drawing OBS004/LCC003
* |23/02/96|R L Morgan SSIL  |printf for debugging. remove the
* |        |                 |define to ignore the printf's
* |14/03/96|K Weatherhead SSL|OBS7516 tidy headers and change call
* |        |                 |from GuiDrawText to DrawUnicodeText
* |15/03/96|K Weatherhead SSL|OBS7517 remove area_pre_empted_flag.
* |21/03/96|K Weatherhead SSL|OBS7534 Add GuiDrawUnifiedText function.
* |09/04/96|K Weatherhead SSL|OBS7555 Allow bitmaps bigger then 8192 bytes.
* |09/04/96|K Weatherhead SSL|OBS7556 define maximum size of pixel buffer.
* |09/04/96|K Weatherhead SSL|OBS7557 RGGetObjectList to return array.
* |16/04/96|K Weatherhead SSL|OBS7559 Use bitmap data twice if bottom field=0
*
*****************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.18  $$Author:   rameshbabup  $$Date:   Jul 19 2007 15:02:08  $
*
*
****************************************************************************/


/* ANSI includes */
#include <stdio.h>
#include <string.h>

/* General includes */
#include "type.h"
#include "ucos.h"

/* HDI includes */
#include "hditype.h"

/* API includes */
#include "apitype.h"
#include "apigui.h"
#include "apiinit.h"
#ifdef GRAPHICS_DV3_USED
#include "apigui32.h"
#endif /* GRAPHICS_DV3_USED */
#include "apixdbg.h"

/* Intermodule includes */
#include "coregui.h"
#include "dfiltbuf.h"
#include "subevent.h"
#include "scrnman.h"
#include "core_cfg.h"
#include "gfx_core.h"
#include "coredbg.h"

/* Intramodule includes */
#include "stcnst.h"
#include "sttype.h"
#include "stadtpg.h"
#include "stadtcl.h"
#include "stadtrg.h"
#include "stadtob.h"
#include "stdraw.h"
#include "subtitle.h"
#include "stadtdp.h"
#include "ststore.h"
#include "sdfbuff.h"
#include "sttimers.h"
#include "ststoutl.h"
#include "stcbwrp.h"
#ifdef ENABLE_TTML_SUBTITLES
#include "ttml_sub_if.h"
#endif

#ifdef TRACE_OUTPUT
   /* MTH output file handle */
   extern FILE * test_results_file_handle;
#endif

/*Macro to return maximum of two numbers*/
#define MAX(a, b)  (((a) > (b)) ? (a) : (b))
  /*Macro to return minimum of two numbers*/
#define MIN(a, b)  (((a) < (b)) ? (a) : (b))

 /* maximum length of string to be output */
#define MAX_STRING_LEN (50)

/* line spacing for text drawing */
#define GC_LINE_SPACING (1)

/* Teletext_Subtitle */
#define ZERO_PACKET_DATA_LENGTH     (32)
#define OTHER_PACKET_DATA_LENGTH    (40)
#define TTXT_PAGE_TIME_OUT          (10)
#define TXT_SUB_PACKET_DATA_LENGTH  (40)

#define TXT_SUB_NUM_REGION_COLOR    (4)
#define TXT_SUB_COLOR_R             (255)
#define TXT_SUB_COLOR_G             (255)
#define TXT_SUB_COLOR_B             (255)

#define TXT_SUB_COLOR_BACKGROUND    (1)
#define TXT_SUB_COLOR_FOREGROUND    (2)
#define TXT_SUB_EMPHASIS_BACKGROUND (1)
#define TXT_SUB_EMPHASIS_FOREGROUND (0)

#define TXT_SUB_TRANSP_0            (0)
#define TXT_SUB_TRANSP_2            (255)

#define TXT_SUB_REGION_LEFT_MARGIN_PERCENTAGE        (0.167) /* 16.7% of 720 ~ 120 for SD UI */
#define TXT_SUB_GET_REGION_LEFT_MARGIN(screen_width) (USHORT)(screen_width * TXT_SUB_REGION_LEFT_MARGIN_PERCENTAGE)

#define TXT_SUB_REGION_RIGHT_MARGIN (0)
#define TXT_SUB_TEXT_LEFT_MARGIN    (2)
#define TXT_SUB_TEXT_RIGHT_MARGIN   (2)

#define MAX_FONT_MAP_INDEX          (0xFF)

#undef DEBUG_TXT_DISPLAY_ALL_CHARACTERS

#define TXT_GET_INDEX_FROM_MODE(mode)   (UBYTE)(mode & 0xF)

#define SUBTITLE_FONT_COUNT_ONE (1)
#define DECIDE_HD_RES_WIDTH(res)    (res == (USHORT)SUB_1920X1080_RESOLUTION)? HD_1080i_OSD_SCREEN_WIDTH: HD_720p_OSD_SCREEN_WIDTH;
#define DECIDE_HD_RES_HEIGHT(res)   (res == (USHORT)SUB_1920X1080_RESOLUTION)? HD_1080i_OSD_SCREEN_HEIGHT: HD_720p_OSD_SCREEN_HEIGHT;

#define SUB_UNIVERSAL_RES_MASK (ULONG)(SUB_1920X1080_RESOLUTION | SUB_1280X720_RESOLUTION | SUB_720X480_RESOLUTION | SUB_720X576_RESOLUTION)
#define GET_POSSIBLY_SUPPORTED_RES(curr_screen_res)    (SUB_UNIVERSAL_RES_MASK & ~(curr_screen_res))

#ifdef ENABLE_TTML_SUBTITLES
#define TTML_SUB_NUM_REGION_COLOR    (4)

#define TTML_SUB_COLOR_BACKGROUND    (1)
#define TTML_SUB_COLOR_FOREGROUND    (2)
#define TTML_SUB_EMPHASIS_BACKGROUND (1)
#define TTML_SUB_EMPHASIS_FOREGROUND (0)

#define TTML_SUB_REGION_BOTTOM_MARGIN_PERCENTAGE        (0.1) /* 10% of 720 ~ 72 for SD UI */

#define TTML_SUB_TEXT_LEFT_MARGIN    (2)
#define TTML_SUB_TEXT_RIGHT_MARGIN   (2)
#define TTML_SUB_REGION_LEFT_MARGIN_PERCENTAGE        (0.06)
#define TTML_SUB_REGION_RIGHT_MARGIN_PERCENTAGE        (0.06)

/* UTF-8 to Unicode conversion */
#define ONE_OCTET_BASE          0x00    /* 0xxxxxxx */
#define ONE_OCTET_MASK          0x7F    /* x1111111 */
#define CONTINUING_OCTET_BASE   0x80    /* 10xxxxxx */
#define CONTINUING_OCTET_MASK   0x3F    /* 00111111 */
#define TWO_OCTET_BASE          0xC0    /* 110xxxxx */
#define TWO_OCTET_MASK          0x1F    /* 00011111 */
#define THREE_OCTET_BASE        0xE0    /* 1110xxxx */
#define THREE_OCTET_MASK        0x0F    /* 00001111 */
#define CHAR_INVALID_REPLACEMENT (0xFFFD) /* a diamond with a question mark in it */

static STATUS ConvertUTF8StringArrayToUnicode(unsigned char *UTF8String, USHORT UTF8StringLen, USHORT *unicodeString, USHORT *unicodeStringLen);
static bool is_big_endian(void);
static STATUS PrepareUnicodeSubBufferFromUTF8String(unsigned char *UTF8SubString, USHORT UTF8SubStringLen);
#endif

#undef DEBUG_TXT_TEST_SET_TRIPLET
#ifdef DEBUG_TXT_TEST_SET_TRIPLET
static ISO639 f_lit_lang = { {'l','i','t'} };
static ISO639 f_lav_lang = { {'l','a','v'} };

static TELETEXT_TRIPLET f_teletext_replacement_triplet[] =
    {
        {0x82, 0x2, 0x67},
        {0x7F, 0x5, 0x61},
        {0x81, 0x5, 0x65},
        {0x83, 0x5, 0x69},
        {0x8A, 0x5, 0x41},
        {0x8C, 0x5, 0x45},
        {0x8E, 0x5, 0x49},
        {0x93, 0x5, 0x55},
        {0x82, 0xB, 0x67},
        {0x84, 0xB, 0x6B},
        {0x85, 0xB, 0x6C},
        {0x86, 0xB, 0x6E},
        {0x8D, 0xB, 0x47},
        {0x8F, 0xB, 0x4B},
        {0x90, 0xB, 0x4C},
        {0x91, 0xB, 0x4E},
        {0x95, 0xE, 0x41},
        {0x96, 0xE, 0x45},
        {0x98, 0xE, 0x49},
        {0x99, 0xE, 0x55},
        {0x9B, 0xE, 0x65},
        {0x9D, 0xE, 0x69},
        {0x8B, 0xF, 0x43}
    };

static TELETEXT_TRIPLET_DETAILS f_test_teletext_triplet_details[] =
    {
        { &f_lit_lang, f_teletext_replacement_triplet, 23},
        { &f_lav_lang, f_teletext_replacement_triplet, 23}
    };
#endif /* DEBUG_TXT_TEST_SET_TRIPLET */

typedef enum {
    /* Latin National Option Sub-sets */
    /* 0  */ ENG_LANG_INDEX    = 0,
    /* 1  */ GER_LANG_INDEX,
    /* 2  */ SWE_HUN_SVE_LANG_INDEX,
    /* 3  */ FIN_LANG_INDEX,
    /* 4  */ ITA_LANG_INDEX,
    /* 5  */ FRE_LANG_INDEX,
    /* 6  */ POR_SPA_LANG_INDEX,
    /* 7  */ CZE_SLO_LANG_INDEX,
    /* 8  */ EST_LANG_INDEX,
    /* 9  */ LIT_LAV_LANG_INDEX,
    /* 10 */ NOR_LANG_INDEX,
    /* 11 */ DAN_LANG_INDEX,
    /* 12 */ DUT_LANG_INDEX,

    /* 13 */ MAX_LANG_INDEX,    /* Should be the last but one entry of the enum */
    /* 14 */ INVALID_LANG_INDEX /* Should be the last entry of the enum         */
} TTXT_LANG_INDEX;

/* Buffer containing one line of subtitle string */
static UBYTE f_sub_line_buffer[GC_SUB_OB_BUFFER_SIZE];

/* Variable to hold current colour details */
static ULONG f_txt_colour_bg = 0;
static ULONG f_txt_colour_fg = 0;
static ULONG f_txt_colour_emphasis_bg = 0;
static ULONG f_txt_colour_emphasis_fg = 0;

/* Current OSD mode of the display */
static ULONG f_curr_osd_resolution = (ULONG)SUB_720X576_RESOLUTION;

/*
 * Pointer to the list of subtitle fonts registered by EPG/EPGE
 * If set to NULL, it means there are no multiple fonts registered with core and
 * subtitle would use single font set through APISetSubitleFont().
 */
static const SUBTITLE_FONTS *f_subtitle_font_list = NULL;

/* Number of multiple subtitle fonts registered with core */
static USHORT f_subtitle_font_list_count = 0;

/* Stores the current subitle font & language used */
static CORE_FONT f_curr_core_font = {0};
static ISO639 f_curr_subtitle_lang = { {0, 0, 0} };

/* Current subtitle font details to be used for display */
static SUBTITLE_FONTS f_curr_subtitle_font = {0};

static void GetCurrentSubtitleFontDimension(
                                    SUBTITLE_FONT_FLAGS curr_screen_res,
                                    USHORT *curr_screen_width,
                                    USHORT *curr_screen_height);
static void CheckForResolutionMatch(
                        USHORT *curr_screen_width, USHORT *curr_screen_height);

/* Character set to be used for current font and given language */
static USHORT f_curr_font_map[MAX_FONT_MAP_INDEX] = {0};

/* Latin national option sub sets */
static USHORT f_latin_national_subsets[MAX_LANG_INDEX][DVB_SUB_SET_CHARACTERS_PER_LANG] = {
   /* As per ETSI EN 300 706 V1.2.1 */
   /* 23,  24,  40,  5B,  5C,  5D,  5E,  5F,  60,  7B,  7C,  7D,  7E - Character Index */
    { 35,  36,  64,  91,  92,  93,  94,  95,  96, 123, 124, 125, 126}, /* Index 0  English */
    { 35,  36, 167, 196, 214, 220,  94,  95, 176, 228, 246, 252, 223}, /* Index 1  German */
    { 35,  36, 201, 196, 214, 197, 220,  95, 233, 228, 246, 229, 252}, /* Index 2  Swedish/Hungarian/Svenska */
    { 35,  36,  64, 196, 214, 197, 220,  95, 233, 228, 246, 229, 252}, /* Index 3  Finnish */
    {163,  36, 233, 176, 231,  93,  94,  95, 249, 224, 242, 232, 236}, /* Index 4  Italian */
    {233, 239, 224, 235, 234, 249, 238,  35, 232, 226, 244, 251, 231}, /* Index 5  French */
    {231,  36, 161, 225, 233, 237, 243, 250, 191, 252, 241, 232, 224}, /* Index 6  Portuguese/Spanish */
    { 35,  36,  64,  91,  97, 253, 237,  95, 233, 225, 124, 250,  97}, /* Index 7  Czech/Slovak */
    { 35, 245, 146, 196, 214, 148, 220, 213, 135, 228, 246, 137, 252}, /* Index 8  Estonian */
    { 35,  36, 146, 156, 155, 148, 128, 136, 135, 154, 158, 137, 157}, /* Index 9  Lithuanian/Latvian */
    { 35,  36, 201, 198, 216, 197,  94,  95, 233, 230, 248, 229, 175}, /* Index 10 Norwegian */
    { 35,  36,  64, 198, 216, 197,  94,  95,  96, 230, 248, 229, 126}, /* Index 11 Danish/Dansk */
    {163,  36, 190, 255, 189, 129,  94,  95,  96, 168, 129, 188, 180}, /* Index 12 Dutch(Nederland) */
};

/* Replacement triplet details */
static const TELETEXT_TRIPLET_DETAILS *f_teletext_triplet_details = NULL;
static USHORT f_teletext_triplet_details_count = 0;
static const TELETEXT_TRIPLET_DETAILS *f_curr_teletext_triplet_details = NULL;

static BOOLEAN f_app_exclusive_area_active = FALSE;

static OSD_WINDOW f_app_exclusive_area = {0,0,0,0};

static SUBTITLE_STANDARD f_current_subtitle_type = STANDARD_NONE;

/* local function prototypes. */
static TTXT_LANG_INDEX GetLanguageIndex(ISO639* language);

static void SetFontMap(USHORT* font_map,
                          USHORT* replacement_map,
                          USHORT map_offset,
                          USHORT map_length);

static void ReplaceCharactersInString(UBYTE *string,
                                           USHORT ttxt_pkt_no);

static STATUS DrawObjectLine(AREA_TAG  area_tag,
                                 OB_HEADER ob_header,
                                 RG_OBJECT rg_object,
                                 USHORT    output_length,
                                 USHORT    line_number,
                                 BOOLEAN   double_line_data,
                                 BOOLEAN   even_startline_flag);

static STATUS DrawUnicodeText(TAG area_tag,
                                       USHORT x,
                                       USHORT y,
                                       USHORT width,
                                       USHORT height,
                                       const USHORT instring[],
                                       const TEXTFORMAT *format);

static USHORT GetObjectAreaBPP(const PG_REGION *i_region_list,
                                    RG_OBJECT **p_rg_object_list,
                                    USHORT i_num_regions,
                                    USHORT object_id);

static STATUS SetAppExclusiveArea (
                OSD_WINDOW *app_exclusive_area );

#ifdef GRAPHICS_DV3_USED
static void GetTrueColour(UBYTE palette_idx, ULONG *argb);
#endif /* GRAPHICS_DV3_USED */

void SetSubtitleResolution (USHORT screen_width, USHORT screen_height);

extern SUB_CB_ACTIONS sub_cb_actions;
extern TELETEXT_TRIPLET g_teletext_triplet[TXT_MAX_TRIPLET_COUNT];
extern BOOLEAN LanguageEquivalent(ISO639 *language_a, ISO639 *language_b);
extern BOOLEAN LanguageEquivalentWithString(ISO639 *language_a, UBYTE *language_b);

/****************************************************************************
 *
 * Function Name: APIRegisterTeletextTriplets()
 *
 * Description: This API added in Core 4.0 to have support for Latin G2
 *    character set for EBU subtitle. It will be used to register the multiple
 *    replacement triplets for different language with Core.
 *
 * Parameters:
 *    *teletext_triplet_details (IN) - Pointer to a list of replacement triplets
 *                                     . Each entry in the list specifies the
 *                                     language for which the triplete should
 *                                     be used.
 *
 * Returns:
 *    OK - If the new triplete list is registered with core.
 *    ILLEGAL_PARAMETER - If wrong parameter is passed or language is NULL for
 *                        an entries.
 *
 ***************************************************************************/
STATUS APIRegisterTeletextTriplets(
                    const TELETEXT_TRIPLET_DETAILS * teletext_triplet_details,
                    USHORT count)
{
    STATUS status = OK;
    USHORT i;
    const TELETEXT_TRIPLET_DETAILS *temp_teletext_triplet_details;

    TTXT_SUB_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "APIRegisterTeletextTriplets",
        "Enter to set multiple replacement characters. teletext_triplet_details: %ld, Count: %d",
            (ULONG)teletext_triplet_details, count));

    /* Unset the previous list & reset the count */
    f_teletext_triplet_details = NULL;
    f_teletext_triplet_details_count = 0;

    /* Check parameter */
    if ((teletext_triplet_details == NULL) || (count == 0))
    {
        TTXT_SUB_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE, "APIRegisterTeletextTriplets",
            "ERROR: teletext_triplet_details: %ld, Count: %d", (ULONG)teletext_triplet_details, count));
        status = ILLEGAL_PARAMETER;
    }
    else
    {
        /* Check for invalid entries, if any */
        temp_teletext_triplet_details = teletext_triplet_details;

        /* Loop through the list */
        for (i = 0; i < count; i++)
        {
            /* If language is NULL */
            if ( (temp_teletext_triplet_details[i].language == NULL) ||
                 (temp_teletext_triplet_details[i].teletext_triplets == NULL) ||
                 (temp_teletext_triplet_details[i].triplet_count == 0) )
            {
                TTXT_SUB_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE, "APIRegisterTeletextTriplets",
                    "ERROR: Language is NULL [%d] or Triplet is NULL [%d] or triplet count is ZERO [%d]",
                        temp_teletext_triplet_details[i].language,
                        temp_teletext_triplet_details[i].teletext_triplets,
                        temp_teletext_triplet_details[i].triplet_count));
                status = ILLEGAL_PARAMETER;
                break;
            }
        }

        if (status == OK)
        {
            TTXT_SUB_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "APIRegisterTeletextTriplets",
                "teletext_triplet_details & count is updated"));

            f_teletext_triplet_details = teletext_triplet_details;
            f_teletext_triplet_details_count = count;
        }
    }

    /* Reset the current font used for displaying subtitle, ignore error */
    (void)SetCurrentSubtitleLanguage(&f_curr_subtitle_lang, (ULONG)f_curr_subtitle_font.flags);

    TTXT_SUB_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "APIRegisterTeletextTriplets",
        "Exit with status: %d teletext_triplet_details: %ld", status, (ULONG)teletext_triplet_details));

    return (status);
}

/****************************************************************************
 *
 * Function Name: APIRegisterSubtitleFonts()
 *
 * Description: This API is used to register the list of fonts with the
 *     Core for text based subtitles.
 *
 * Parameters:
 *    *subtitle_fonts (IN) - Pointer to a list of subtitle fonts. Each entry
 *                           in the list specifies the language and font details.
 *
 * Returns:
 *    OK - If the new font is registered with core.
 *    ILLEGAL_PARAMETER - If wrong parameter is passed or illegal flags for
 *                        subtitle fonts.
 *
 ***************************************************************************/
STATUS APIRegisterSubtitleFonts (
                const SUBTITLE_FONTS *subtitle_fonts,
                USHORT count )
{
    STATUS status = OK;
    USHORT i;
    const SUBTITLE_FONTS *subtitle_fonts_list;

    TTXT_SUB_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "APIRegisterSubtitleFonts",
        "Enter to register multiple fonts for subtitle."));

    /* Unregister the previous font list & reset the count */
    f_subtitle_font_list = NULL;
    f_subtitle_font_list_count = 0;

    /* Check parameter */
    if ((subtitle_fonts == NULL) || (count == 0))
    {
        TTXT_SUB_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE, "APIRegisterSubtitleFonts",
            "ERROR: subtitle_fonts: %ld, Count: %d", (ULONG)subtitle_fonts, count));
        status = ILLEGAL_PARAMETER;
    }
    else
    {
        /* Check for invalid entries, if any */
        subtitle_fonts_list = subtitle_fonts;

        /* Loop through the font list */
        for (i = 0; i < count; i++)
        {
            /* Font should not be NULL */
            if (subtitle_fonts_list[i].font == NULL)
            {
                TTXT_SUB_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE, "APIRegisterSubtitleFonts",
                    "ERROR: Font pointer is NULL, font: 0x%X", subtitle_fonts_list[i].font));
                status = ILLEGAL_PARAMETER;
                break;
            }

            /* If flags say to use custom map and if map pointer is null */
            if ((subtitle_fonts_list[i].flags & USE_CUSTOM_MAP) && (subtitle_fonts_list[i].font_map == NULL))
            {
                TTXT_SUB_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE, "APIRegisterSubtitleFonts",
                    "ERROR: Custom font map is NULL, flag: 0x%X", subtitle_fonts_list[i].font_map));
                status = ILLEGAL_PARAMETER;
                break;
            }

            /* Do not use map and use map flags are used togather */
            if ((subtitle_fonts_list[i].flags & USE_CUSTOM_MAP) && (subtitle_fonts_list[i].flags & DO_NOT_USE_MAP))
            {
                TTXT_SUB_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE, "APIRegisterSubtitleFonts",
                    "ERROR: Subtitle flags (replacement map) are not valid., flag: 0x%X", subtitle_fonts_list[i].font_map));
                status = ILLEGAL_PARAMETER;
                break;
            }

            /* Check if either SD or HD flag is present */
            if (!(subtitle_fonts_list[i].flags & SUB_720X576_RESOLUTION) &&
                !(subtitle_fonts_list[i].flags & SUB_720X480_RESOLUTION) &&
                !(subtitle_fonts_list[i].flags & SUB_1280X720_RESOLUTION) &&
                !(subtitle_fonts_list[i].flags & SUB_1920X1080_RESOLUTION))
            {
                TTXT_SUB_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE, "APIRegisterSubtitleFonts",
                    "ERROR: Subtitle flags (Usage SD/HD mode) are not valid., flag: 0x%X", subtitle_fonts_list[i].font_map));
                status = ILLEGAL_PARAMETER;
                break;
            }

            /* Check if either DVB text or Teletext or TTML subtitle flag is set */
            if (!(subtitle_fonts_list[i].flags & DVB_TEXT_SUBTITLE) && !(subtitle_fonts_list[i].flags & TELETEXT_SUBTITLE) && !(subtitle_fonts_list[i].flags & TTML_SUBTITLE))
            {
                TTXT_SUB_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE, "APIRegisterSubtitleFonts",
                    "ERROR: Subtitle flags (Scope DVB/EBU/TTML subtitle) are not valid., flag: 0x%X", subtitle_fonts_list[i].font_map));
                status = ILLEGAL_PARAMETER;
                break;
            }
        }

        if (status == OK)
        {
            f_subtitle_font_list = subtitle_fonts;
            f_subtitle_font_list_count = count;
        }
    }

    /* Reset the current font used for displaying subtitle, ignore error */
    (void)SetCurrentSubtitleLanguage(&f_curr_subtitle_lang, (ULONG)f_curr_subtitle_font.flags);

    TTXT_SUB_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "APIRegisterSubtitleFonts",
        "Exit with status: %d subtitle_fonts: %ld", status, (ULONG)subtitle_fonts));

#ifdef DEBUG_TXT_TEST_SET_TRIPLET
    status = APIRegisterTeletextTriplets(f_test_teletext_triplet_details, (USHORT)(sizeof(f_test_teletext_triplet_details)/sizeof(TELETEXT_TRIPLET_DETAILS)));
#endif /* DEBUG_TXT_TEST_SET_TRIPLET */

    return status;
}

/****************************************************************************
 *
 * Function Name: APISetSubtitleFont()
 *
 * Description: Function used to set the font for subtitle display. This will
 *    override all the previously registered lanagues through
 *    APIRegisterSubtitleFont().
 *
 * Parameter:
 *    font (IN) - font to be used.
 *
 * Returns:
 *    OK - Always
 *
 ***************************************************************************/
STATUS APISetSubtitleFont(const FONT *font)
{
#ifdef TRACE_OUTPUT
    fprintf(test_results_file_handle,"APISetSubtitleFont\n");
#endif

    TTXT_SUB_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "APISetSubtitleFont",
        "Single font set for subtitle."));

    /* Unregister the subtitle font list & reset the count */
    f_subtitle_font_list = NULL;
    f_subtitle_font_list_count = 0;
    f_teletext_triplet_details = NULL;
    f_teletext_triplet_details_count = 0;
    f_curr_teletext_triplet_details = NULL;

    /* Set core fonts */
    f_curr_core_font.char_set = DVB_LATIN5_PRE;
    f_curr_core_font.font_type = TYPE_BM_FONT;
    f_curr_core_font.font_ptr.bm_font = (BM_FONT*)font;

    /* Reset the current font used for displaying subtitle, ignore error */
    (void)SetCurrentSubtitleLanguage(&f_curr_subtitle_lang, (ULONG)f_curr_subtitle_font.flags);

    return (OK);
}

/****************************************************************************
 *
 * Function Name: GetCurrentSubtitleFontHeight()
 *
 * Description: Gets the height of the current font.
 *
 * Parameter: none
 *
 * Returns:
 *    USHORT - Current height of the font.
 *
 ***************************************************************************/
USHORT GetCurrentSubtitleFontHeight (void)
{
    return (f_curr_subtitle_font.point_size);
}

/****************************************************************************
 *
 * Function Name: DrawAllObjects() - Refer to section A 5.3.1.
 *
 * Description: This function gets the objects from the segment buffer and
 *              draws them in each region that they exist in
 *
 * inputs: none
 *
 * outputs: function status
 *
 ***************************************************************************/
STATUS DrawAllObjects(PG_REGION *i_region_list, USHORT i_num_regions)
{
   STATUS         status = OK;
   STATUS         copy_segment_status;
   STATUS         draw_status;
   SEGMENT_LENGTH segment_size;
   USHORT         irg;
   USHORT         irgob;
   RG_OBJECT     *p_rg_object_list[GC_MAX_NUM_REGIONS_PER_PAGE]={NULL};
   OB_HEADER      ob_header;
   ULONG          ob_data_length;
   BOOLEAN        first_line_flag;
   DATAPTR        ptr_line_of_data;
   USHORT         output_length;
   USHORT         line_number;
   BOOLEAN        double_line_data;
   BOOLEAN        all_objects_done;
   UBYTE          segment_type;
   BOOLEAN        even_startline_flag;
   USHORT         object_bits_per_pixel = 0;
#ifdef ENABLE_HD_SUBTITLE
   UBYTE		  object_segment_count = 0;
#endif /* ENABLE_HD_SUBTITLE */

   DVB_SUB_DBG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, "DrawAllObjects", \
                        "called"));

   for (irg=0; (irg<i_num_regions) && (irg<GC_MAX_NUM_REGIONS_PER_PAGE);irg++)
   {
      status = RGGetObjectListPointer(i_region_list[irg].hndrg, &p_rg_object_list[irg]);

      /* If failed to get object list set the number of objects to zero */
      if (status != OK)
      {
         p_rg_object_list[irg] = NULL;
      }
      else
      {
         for (irgob=0;
              (irgob<GC_MAX_NUM_OBJECTS_PER_REGION)                     &&
              (p_rg_object_list[irg][irgob].object_used != FALSE);
              irgob++)
         {
            OBRegisterId(p_rg_object_list[irg][irgob].object_id);
         }
      }
   }

   OBInquireReceivedAll(&all_objects_done);

   DVB_SUB_DBG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, "AF InquireAll", \
                    "all_objects_done[%d]", all_objects_done));

   copy_segment_status = OK;

   while ((all_objects_done == FALSE) &&
          (copy_segment_status == OK)   )
   {
      copy_segment_status = GetNextSubtitleSegmentType(&segment_type);

      DVB_SUB_DBG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, "outer while", \
                        "next_seg_type[0x%x]", segment_type));

      if ((copy_segment_status != OK)        ||
          (segment_type != GD_OBJECT_SEGMENT)  )
      {
        all_objects_done = TRUE;
      }
      else
      {

         copy_segment_status = CopySegmentToBuffer(&segment_size);

         if (copy_segment_status == OK)
         {
            /* decode and store the object data header */
            status = ParseObjectData(&ob_header, &ob_data_length);

            if( status == OK )
            {
                object_bits_per_pixel = GetObjectAreaBPP(i_region_list,
                                                         p_rg_object_list,
                                                         i_num_regions,
                                                         ob_header.object_id);

                if( object_bits_per_pixel == 0 ) /* The object was not used in any region */
                {
                    status = ERROR;
                }
            }

            if (status == OK)
            {
               first_line_flag = TRUE;
               ptr_line_of_data = f_sub_line_buffer;
               status = OK;

               while (status == OK)
               {
                  status = OBGetNextLine(ob_header.object_coding_method,
                                         ptr_line_of_data,
                                         &output_length,
                                         GC_SUB_OB_BUFFER_SIZE,
                                         object_bits_per_pixel,
                                         &line_number,
                                         first_line_flag,
                                         &double_line_data);
                  first_line_flag = FALSE;

                  if ((status == OK    )||
                      (status == EST_OB_END_OF_DATA)  )
                  {
                     for (irg=0; (irg<i_num_regions) &&
                                 (irg<GC_MAX_NUM_REGIONS_PER_PAGE);irg++)
                     {
                        if ((i_region_list[irg].area_tag != NULL_AREA_TAG) &&
                            (p_rg_object_list[irg] != NULL)                   )
                        {
                           for (irgob=0;
                                (irgob<GC_MAX_NUM_OBJECTS_PER_REGION)              &&
                                (p_rg_object_list[irg][irgob].object_used != FALSE);
                                irgob++)
                           {
                              if (ob_header.object_id ==
                                  p_rg_object_list[irg][irgob].object_id)
                              {
                                 /* Calculate whether the bitmap starts on an odd or even scanline */
                                 if ( (i_region_list[irg].region_vertical_address +
                                       p_rg_object_list[irg][irgob].object_vertical_position) % 2 )
                                 {
                                     even_startline_flag = FALSE;
                                 }
                                 else
                                 {
                                     even_startline_flag = TRUE;
                                 }

                                 draw_status = DrawObjectLine(i_region_list[irg].area_tag,
                                                              ob_header,
                                                              p_rg_object_list[irg][irgob],
                                                              output_length,
                                                              line_number,
                                                              double_line_data,
                                                              even_startline_flag);

                                 if( draw_status == OK )
                                 {
                                     i_region_list[irg].objects_drawn = TRUE;
                                 }
                              }
                           } /* End region objects loop irgob */
                        }
                     } /* End regions loop irg */
                  }
               } /* End Object line loop */
               /* Register that we have recieved the id */
               OBReceivedId(ob_header.object_id);
            }

#ifdef ENABLE_HD_SUBTITLE
            /* tell SDF that the buffer is free to be used again */
			/* CQ994352:
			 * if we notify SDF task only once after processing all the object segment
			 * that's enough to initiate next packet processing if data is there in SDF.
			 * instead SDF_EV_DATA_TRANSFERRED_OUT was sent to SDF for each object segment
			 * in a subtitle page and queued up in SDF task Queue, which results in
			 * out-of-sync problem in HD subtitle stream where we have DDS segment
			 * data before to PAGE segment. So, splitted TransferredSubtlDataOut
			 * functionality into two parts.
			 * 1. SubtlObjectTransferredOut-->read pointer updation
			 * 2. NotifyTransferredOutToSDF-->Notify SDF through SDF_EV_DATA_TRANSFERRED_OUT
			 * So, read pointer updation will happen for each object segment as it is.
			 * But SDF task will be notified only once after processing all the object segment
			 */
            SubtlObjectTransferredOut(SUBTITLE_READ_INDEX_IDENTIFIER, segment_size);
			object_segment_count++;
#else		/* Keep the legacy behaviour as it is for subtitle other than HD subtitle */
            /* tell SDF that the buffer is free to be used again */
            TransferredSubtlDataOut(SUBTITLE_READ_INDEX_IDENTIFIER, segment_size);

#endif /* ENABLE_HD_SUBTITLE */

         }

         /* See if we have completed all objects */
         OBInquireReceivedAll(&all_objects_done);
      }
   } /* End objects loop all_objects_done*/

   DVB_SUB_DBG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, "B4 OBClearList", \
                    "all_objects_done[%d]", all_objects_done));

#ifdef ENABLE_HD_SUBTITLE
   /* CQ994352:
    * Avoid posting SDF_EV_DATA_TRANSFERRED_OUT to SDF if there is no object segment,
    * in dummy page case and hence stick to legacy behavior.
    */
   if(object_segment_count > 0)
   {
   		NotifyTransferredOutToSDF();
   }
#endif /* ENABLE_HD_SUBTITLE */

   /* No more objects segments */
   OBClearList();

   if (status == EST_OB_END_OF_DATA)
   {
      status = OK;
   }

   return(status);
}

/****************************************************************************
 *
 * Function Name: DrawObjectLine()
 *
 * Description: This function controls the drawing of objects.
 *              It prepares an object for displaying on the screen by first
 *              obtaining an object tag. It then retrieves and decodes the
 *              data in the object using the bitmap decoding functions if
 *              the object is a bitmap. Finally it displays the object on
 *              the screen.
 *
 * inputs: hndob
 *         area_tag
 *         object_id
 *
 * outputs: function status
 *
 ***************************************************************************/
static STATUS DrawObjectLine(AREA_TAG  area_tag,
                             OB_HEADER ob_header,
                             RG_OBJECT rg_object,
                             USHORT    output_length,
                             USHORT    line_number,
                             BOOLEAN   double_line_data,
                             BOOLEAN   even_startline_flag)
{
   STATUS      status;
   TEXTFORMAT  format;
   USHORT      instring[MAX_STRING_LEN];
   USHORT      i;
   USHORT      j;
   UBYTE       StringLen;
   DATAPTR     ptr_line_of_data;
   USHORT      bitmap_line_position;
   USHORT      height = 0, width = 0;


   #ifdef TRACE_OUTPUT
   fprintf(test_results_file_handle,
           "DrawObjectLine area tag = %d\n", area_tag);
   #endif

   ptr_line_of_data = f_sub_line_buffer;

   /*if bitmap object */
   if (ob_header.object_coding_method == COB_PIXELS)
   {
      /* DVB_SUB_DBG_LEVEL2((CORE_SEVERITY_NONE, INS_FILE_LINE, "DrawObjectLine", "..bitmap object")); */
      /* draw using GuiDrawRow() or GuiDrawGraphicObjectRow */
      if (output_length == 0)
      {
         status = ERROR;
      }
      else
      {
         bitmap_line_position = rg_object.object_vertical_position+line_number;

#ifdef TOP_FIELD_ALWAYS_ON_EVEN_LINE
         /* If the object starts on an odd scan line, we must draw */
         /* the bottom field lines above the top field lines */
         if ( even_startline_flag == FALSE)
         {
            if ( line_number % 2 ) /* Line from the bottom field - move it up one line */
            {
               bitmap_line_position -= 1;
            }
            else /* Line from top field */
            {
               bitmap_line_position += 1;
            }
         }
#endif

        /* No need of null checking, Because this function pointer always will have valid address */
        status = sub_cb_actions.SubCbActionDrawRow(area_tag, rg_object.object_horizontal_position,
                                    bitmap_line_position, ptr_line_of_data, output_length, TRUE);

         if (double_line_data)
         {
#ifdef TOP_FIELD_ALWAYS_ON_EVEN_LINE
            /* If the bitmap starts on an even line, then the bottom field is drawn below the top field */
            /* Otherwise it is drawn above it. */
            if ( even_startline_flag == TRUE)
            {
               bitmap_line_position += 1;
            }
            else
            {
               bitmap_line_position -= 1;
            }
#endif
            /* No need of null checking, Because this function pointer always will have valid address */
            status = sub_cb_actions.SubCbActionDrawRow(area_tag, rg_object.object_horizontal_position,
                                        bitmap_line_position, ptr_line_of_data, output_length, FALSE);
         }
      }
   }
   else /* must be a text object */
   {
      if (f_curr_subtitle_font.flags & DVB_TEXT_SUBTITLE)
      {
         format.colour_bg     = rg_object.background_pixel_code;
         format.colour_fg     = rg_object.foreground_pixel_code;
         format.emphasis_bg   = rg_object.background_pixel_code+1;
         format.emphasis_bg   %= GC_XBIT_COLOUR_PALETTE;
         format.emphasis_fg   = rg_object.foreground_pixel_code+1;
         format.emphasis_fg   %= GC_XBIT_COLOUR_PALETTE;
         format.font          = f_curr_subtitle_font.font->font_ptr.bm_font;
         format.line_spacing  = GC_LINE_SPACING;
         format.text_size     = SF_1_1;
         format.justification = JFY_LEFT;

         /* convert the bytes stored from the bit-stream into a
          * UNICODE stream of 16bit values.
          */

         StringLen = (*((UBYTE*)ptr_line_of_data));

         j = 1; /* skip the byte which contains StringLen */
         for (i = 0; ((i < (MAX_STRING_LEN-1))&&
                      (i <  StringLen        )  ); i++ )
         {
            instring[i] =  (USHORT)(*((BYTE*)ptr_line_of_data + j) << 8);
            j++;
            instring[i] += (USHORT)(*((BYTE*)ptr_line_of_data + j));
            j++;
         } /* end for */
         instring[i] = 0x0000; /* terminate the string */

         GetOSDAreaDimensions(&width, &height);
         /* Adjust to fit in the osd area. */
         if(width > rg_object.object_horizontal_position)
         {
           width -= rg_object.object_horizontal_position;
         }
         if(height > rg_object.object_vertical_position)
         {
           height -= rg_object.object_vertical_position;
         }
         status = DrawUnicodeText(area_tag,
                              rg_object.object_horizontal_position,
                              rg_object.object_vertical_position,
                              width,
                              height,
                              &instring[0],
                              &format);
      }
      else
      {
         status = EST_FONT_NOT_SET;
      }
   }

   return (status);
}

/****************************************************************************
 *
 * Function Name: AlignDrawBuffer()
 *
 * Description:
 *
 * inputs: bits_per_pixel
 *         start_x
 *
 * outputs:
 *
 ***************************************************************************/
void AlignDrawBuffer(BPP bits_per_pixel, USHORT start_x, USHORT output_length)
{
    SHORT i;
    SHORT j;
    UBYTE mod_value;

    if(bits_per_pixel == BPP4)
    {
        /* right shift by 4 bits */
        if((start_x % 2) == 1)
        {
            for(i = ((output_length + 1) / 2); i >= 0; i--)
            {
                j = i - 1;
                f_sub_line_buffer[i] = (f_sub_line_buffer[i] & 0xF0) >> 4;

                if(j >= 0)
                {
                    f_sub_line_buffer[i] = f_sub_line_buffer[i] | (f_sub_line_buffer[j] & 0x0F) << 4;;
                }
            }
        }
    }

    if(bits_per_pixel == BPP2)
    {
        mod_value = start_x % 4;

        if(mod_value != 0)
        {
            switch(mod_value)
            {
                /* right shift by 2 bits */
                case 1:
                    for(i = ((output_length + 3) / 4); i >= 0; i--)
                    {
                        j = i - 1;
                        f_sub_line_buffer[i] = (f_sub_line_buffer[i] & 0xFC) >> 2;

                        if(j >= 0)
                        {
                            f_sub_line_buffer[i] = f_sub_line_buffer[i] | (f_sub_line_buffer[j] & 0x03) << 6;
                        }
                    }

                break;

                /* right shift by 4 bits */
                case 2:
                    for(i = ((output_length + 3) / 4); i >= 0; i--)
                    {
                        j = i - 1;
                        f_sub_line_buffer[i] = (f_sub_line_buffer[i] & 0xF0) >> 4;

                        if(j >= 0)
                        {
                            f_sub_line_buffer[i] = f_sub_line_buffer[i] | (f_sub_line_buffer[j] & 0x0F) << 4;
                        }
                    }

                break;

                /* right shift by 6 bits */
                case 3:
                    for(i = ((output_length + 3) / 4); i >= 0; i--)
                    {
                        j = i - 1;
                        f_sub_line_buffer[i] = (f_sub_line_buffer[i] & 0xC0) >> 6;

                        if(j >= 0)
                        {
                            f_sub_line_buffer[i] = f_sub_line_buffer[i] | (f_sub_line_buffer[j] & 0x3F) << 2;
                        }
                    }

                break;
                default:
                break;
            }
        }
    }
}

#ifdef GRAPHICS_DV3_USED
/****************************************************************************
 *
 *  Function Name : GetTrueColour
 *
 *  Description   : This function populates the argb value for the passed
 *                  index value.
 *
 *  Parameters    : [IN]  UBYTE palette_idx - index to look into the palette array
 *                  [OUT] ULONG *argb       - colour in ARGB
 *
 *  Changes       :  none
 *
 *  Returns       :  none
 *
 ******************************************************************************/
static void GetTrueColour(UBYTE palette_idx, ULONG *argb)
{
    OSDYUVCOLOUR yuv         = {0,0,0,0};
    OSDYUVCOLOUR *palette    = NULL;
    OSDRGBCOLOUR rgb         = {0,0,0,0};

    /* Get the address of the palette */
    GetPalette(&palette);
    /* Get the yuv colour for the required index */
    yuv = palette[palette_idx];
    /* Convert the yuv colour value into rgb value */
    (void)APIYuv2Rgb(&yuv, &rgb);

    *argb = (ULONG)rgb.transp;
    *argb = (ULONG)((*argb << 8) | rgb.r);
    *argb = (ULONG)((*argb << 8) | rgb.g);
    *argb = (ULONG)((*argb << 8) | rgb.b);

    return;
}
#endif /* GRAPHICS_DV3_USED */

/****************************************************************************
 *
 *  Function Name : DrawUnicodeText
 *
 *  Description   :  Draws text encoded with ISO10646-1 (UNICODE) 16-bit
 *                   character references.  By stripping out the lower order
 *                   byte wrom each word.
 *
 *  Parameters    :  as for GuiDrawText.
 *
 *  Changes       :  none.
 *
 *  Returns       :  status from GuiDrawText.
 *
 ******************************************************************************/
static STATUS DrawUnicodeText(TAG area_tag,
                          USHORT x,
                          USHORT y,
                          USHORT width,
                          USHORT height,
                          const USHORT instring[],
                          const TEXTFORMAT *format)
{
   UBYTE outstring[MAX_STRING_LEN]; /* What is the max. number of chars per line ? */
   int i = 0;
   STATUS status;
   ULONG fg_colour = 0;
#ifdef GRAPHICS_DV3_USED
    FONT_FORMAT_TRUECOLOUR format_truecolour;
#endif /* GRAPHICS_DV3_USED */

   outstring[0] = (UBYTE)(instring[0] & 0xFF); /* Extract lowest byte */

    while(outstring[i])
    {
      i++;
      outstring[i] = (UBYTE)(instring[i] & 0xFF); /* Extract lowest byte */
    }

    if(GetNativeRenderSupport() == TRUE)
    {
#ifdef GRAPHICS_DV3_USED

        format_truecolour.core_font = f_curr_subtitle_font.font;

        /* ULive01712012:CLONE of 1492948: [Romtel Kaon ] Subtitles not shown
         * on service 121 and 122
         */
        /* Get argb value for background colour */
        GetTrueColour(format->colour_bg, &format_truecolour.bg_colour);

        /* Get argb value for foreground colour */
        GetTrueColour(format->colour_fg, &fg_colour);
#ifdef ENABLE_LP64_SUPPORT
        format_truecolour.fg_colour = (uint32_t)fg_colour;
#else
        format_truecolour.fg_colour = fg_colour;
#endif

        /* Get argb value for emphasis background colour */
        GetTrueColour(format->emphasis_bg, &format_truecolour.emphasis_bg);

        /* Get argb value for emphasis foreground colour */
        GetTrueColour(format->emphasis_fg, &format_truecolour.emphasis_fg);

        format_truecolour.font_style = f_curr_subtitle_font.font_style;
        format_truecolour.justification = f_curr_subtitle_font.justification;
        format_truecolour.line_spacing = GC_LINE_SPACING;
        format_truecolour.point_size = f_curr_subtitle_font.point_size;
        format_truecolour.scaling_factor = f_curr_subtitle_font.scaling_factor;
        status = GuiDrawTextTrueColor( area_tag,
                                       x,
                                       y,
                                       width,
                                       height,
                                       outstring,
                                       &format_truecolour);
#endif /* GRAPHICS_DV3_USED */

    }
    else
    {
        status = GuiDrawText(area_tag, x, y, width, height, outstring, format);
    }

   return(status);
}


/* ***************************************************************************** */
/* **** Get the colour depth of the first region which contains this object **** */
/* ***************************************************************************** */
static USHORT GetObjectAreaBPP( const PG_REGION *i_region_list,
                                RG_OBJECT **p_rg_object_list,
                                USHORT i_num_regions,
                                USHORT object_id)
{
    USHORT irg;
    USHORT irgob;

    USHORT object_bits_per_pixel = 0;
    BPP temp_bpp;

    for (irg=0; (irg<i_num_regions)&&(irg<GC_MAX_NUM_REGIONS_PER_PAGE);irg++)
    {
        if ((i_region_list[irg].area_tag != NULL_AREA_TAG) &&
            (p_rg_object_list[irg] != NULL))
        {
            for (irgob=0;
                (irgob<GC_MAX_NUM_OBJECTS_PER_REGION) &&
                (p_rg_object_list[irg][irgob].object_used != FALSE);
                irgob++)
            {
                if (object_id == p_rg_object_list[irg][irgob].object_id)
                {
                    /* No need of null checking, Because this function pointer always will have valid address */
                    (void)sub_cb_actions.SubCbActionGetBPP((TAG)i_region_list[irg].area_tag, &temp_bpp);
                        switch( temp_bpp )
                        {
                            case BPP2 : object_bits_per_pixel = 2;
                                    break;
                            case BPP4 : object_bits_per_pixel = 4;
                                    break;
#if (HDI > 2)
                            case BPP8 : object_bits_per_pixel = 8;
                                    break;
#endif /*HDI*/
                            default   : object_bits_per_pixel = 4;
                                    break;
                        }
                    break;
                }
            }
            if( object_bits_per_pixel != 0 )
            {
                break;
            }

        }
    }

    return (object_bits_per_pixel);
}

/****************************************************************************
 *
 * Function Name:    DrawTtxtPage ()
 *
 * Description:    Draw the whole page for Teletext subtitle,
 *                 This is the main entry point to the
 *                      Draw Page section of the Teletext Subtitling System.
 *
 * Parameters:    None
 *
 * Changes:
 *
 * Returns:        Drawing Status
 *
 ***************************************************************************/
STATUS DrawTtxtPage (void)
{
    STATUS status;
    UBYTE ttxt_pkt_no;
    UBYTE ttxt_pervious_pkt_no[25] ={0};
    UBYTE ttxt_pkt_counter[25] ={0};
    UBYTE pkt_count = 0;
    USHORT ttxt_pg_size;
    USHORT bytes_processed;
  	UBYTE suppress_header;
    AREA_TAG area_tag ;
    UBYTE displayable_pkt_count = 0;

#ifdef TRACE_OUTPUT
    fprintf(test_results_file_handle,"DrawPage\n");
#endif

    TTXT_SUB_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "DrawTtxtPage",
        "called"));

    status = PGGetTtxtPageSize(&ttxt_pg_size);
    bytes_processed = ttxt_pg_size + TTXT_PACKET_LENGTH;  /* Discard Pkt 0 */

    if (ttxt_pg_size >= TTXT_PACKET_LENGTH)
    {
        status = EraseTtxtPage();
    }

    /* CQ606921-Refresh page of size 44 bytes(Page header) will be sent to erase
     * the displayed page if no subsequent teletext subtitle page transmitted for
     * few seconds. Page was drawn even for empty teletext subtitle page or Refresh
     * page unnecessarily. With below change, Page will be drawn only for teletext
     * subtitle page whose size is greater than 44 bytes.
     */
    /* ULive01461000
     * Checking for size will not be sufficient in some cases.
     * eg:packet26 may come for packet0, in this case size will be 88 Byets
     * but displayable_pkt_count will be still 0.
     * So while creating the region checking for the displayable_pkt_count also.
     */
    (void)PGGetTtxtPagePacketCount(&displayable_pkt_count);
    if ((ttxt_pg_size > TTXT_PACKET_LENGTH) && (displayable_pkt_count > 0))
    {
        status = CreateTtxtRegion();
        status = PGGetTtxtRegionAreaTag(&area_tag);

        /* Empty the teletext triplet list */
        g_teletext_triplet[0].address = TXT_TRIPLET_INVALID_ADDRESS;
        g_teletext_triplet[0].mode = TXT_TRIPLET_INVALID_MODE;
        g_teletext_triplet[0].data = TXT_TRIPLET_INVALID_DATA;

        while (ttxt_pg_size > 0)
        {
            status = ParseTtxtPacketNumber (&ttxt_pkt_no);
            if(status == OK)
            {
                if(ttxt_pkt_no == 0)
                {
                    status = ParseExtraHeader(&suppress_header);
                    (void)OBGetNextRowString(ttxt_pkt_no);

                }
                else if (ttxt_pkt_no != TXT_PACKET_26)
                {
                    if(ttxt_pervious_pkt_no[ttxt_pkt_no] == TRUE)
                    {
                        pkt_count = ttxt_pkt_counter[ttxt_pkt_no];
                    }
                    (void)DrawTtxtRows(ttxt_pkt_no,pkt_count);
                    ttxt_pervious_pkt_no[ttxt_pkt_no] = TRUE;
                    ttxt_pkt_counter[ttxt_pkt_no] = pkt_count;
                    pkt_count++;
                }
            }

            ttxt_pg_size -= TTXT_PACKET_LENGTH;

        }

        /* No need of null checking, Because this function pointer always will have valid address */
        /* Here second argu is the dummy param just to match the protype */
        status = sub_cb_actions.SubCbActionDisplay(area_tag, NULL);

        /* After drawing whole page set the page timer */
        (void)STSetTtxtPageTimeoutTimer(TTXT_PAGE_TIME_OUT);
    }

    TransferredTtxtDataOut (bytes_processed);

    TTXT_SUB_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "DrawTtxtPage",
        "exit with status: %d", status));
    return (status);
}


/****************************************************************************
 *
 * Function Name:    EraseTtxtPage ()
 *
 * Description:
 *
 *
 * Parameters:    None
 *
 * Changes:
 *
 * Returns:
 *
 ***************************************************************************/
STATUS EraseTtxtPage(void)
{
    STATUS status;
    AREA_TAG area_tag;

    TTXT_SUB_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "EraseTtxtPage",
        "called"));

    status = PGGetTtxtRegionAreaTag(&area_tag);

    if(area_tag != NULL_AREA_TAG)
    {
        /* No need of null checking, Because this function pointer always will have valid address */
        status |= sub_cb_actions.SubCbActionRemove((TAG)area_tag);
        area_tag = NULL_AREA_TAG;
    }

    status |= PGSetTtxtRegionAreaTag(area_tag);

    /* Clear Page Timeout Timer for this page */
    status |= STClearPageTimeoutTimer();

    TTXT_SUB_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "EraseTtxtPage",
        "exit with status: %d", status));

    return (status);
}


/****************************************************************************
 *
 * Function Name:    CreateTtxtRegion ()
 *
 * Description:
 *
 *
 *
 * Parameters:    None
 *
 * Changes:
 *
 * Returns:
 *
 ***************************************************************************/
STATUS CreateTtxtRegion(void)
{
    STATUS status = OK;
    AREA_TAG area_tag;
    OSDAREA osdarea = {0};
    OSDYUVCOLOUR palette[GC_COLOURS_AVAILABLE];
    OSDRGBCOLOUR rgb_colour[GC_COLOURS_AVAILABLE];
    USHORT num_region_colours = TXT_SUB_NUM_REGION_COLOR;
    USHORT page_y = 0;
    USHORT page_height = 0;
    USHORT curr_screen_width = 0;
    USHORT curr_screen_height = 0;
    GraphicObjectV2 subtitle_object = {0};

    TTXT_SUB_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "CreateTtxtRegion",
        "called"));

    /* Set RGB colours for palette */
    rgb_colour[0].r = 0;
    rgb_colour[0].g = 0;
    rgb_colour[0].b = 0;
    rgb_colour[0].transp = TXT_SUB_TRANSP_0;
    rgb_colour[1].r = 0;
    rgb_colour[1].g = 0;
    rgb_colour[1].b = 0;
    rgb_colour[1].transp = GetTeletextSubtitleBgTransparency();
    rgb_colour[2].r = TXT_SUB_COLOR_R;
    rgb_colour[2].g = TXT_SUB_COLOR_G;
    rgb_colour[2].b = TXT_SUB_COLOR_B;
    rgb_colour[2].transp = TXT_SUB_TRANSP_2;

    /* Set palette colours from RGB */
    (void)APIRgb2Yuv (&rgb_colour[0], &palette[0]);
    (void)APIRgb2Yuv (&rgb_colour[1], &palette[1]);
    (void)APIRgb2Yuv (&rgb_colour[2], &palette[2]);

    /* Set transperency */
    palette[0].transp = rgb_colour[0].transp;
    palette[1].transp = rgb_colour[1].transp;
    palette[2].transp = rgb_colour[2].transp;

    /* Set the current colours to be used for text draw */
#ifdef GRAPHICS_DV3_USED
    /* For DV we need ARGB true colour values */
#ifdef ENABLE_LP64_SUPPORT
    f_txt_colour_bg = (int32_t) ( (rgb_colour[TXT_SUB_COLOR_BACKGROUND].transp << 24) |
                        (rgb_colour[TXT_SUB_COLOR_BACKGROUND].r << 16) |
                        (rgb_colour[TXT_SUB_COLOR_BACKGROUND].g << 8) |
                        (rgb_colour[TXT_SUB_COLOR_BACKGROUND].b) );
#else
    f_txt_colour_bg = ( (rgb_colour[TXT_SUB_COLOR_BACKGROUND].transp << 24) |
                        (rgb_colour[TXT_SUB_COLOR_BACKGROUND].r << 16) |
                        (rgb_colour[TXT_SUB_COLOR_BACKGROUND].g << 8) |
                        (rgb_colour[TXT_SUB_COLOR_BACKGROUND].b) );
#endif
#ifdef ENABLE_LP64_SUPPORT
    f_txt_colour_fg = (int32_t) ( (rgb_colour[TXT_SUB_COLOR_FOREGROUND].transp << 24) |
                        (rgb_colour[TXT_SUB_COLOR_FOREGROUND].r << 16) |
                        (rgb_colour[TXT_SUB_COLOR_FOREGROUND].g << 8) |
                        (rgb_colour[TXT_SUB_COLOR_FOREGROUND].b) );
#else
    f_txt_colour_fg = ( (rgb_colour[TXT_SUB_COLOR_FOREGROUND].transp << 24) |
                        (rgb_colour[TXT_SUB_COLOR_FOREGROUND].r << 16) |
                        (rgb_colour[TXT_SUB_COLOR_FOREGROUND].g << 8) |
                        (rgb_colour[TXT_SUB_COLOR_FOREGROUND].b) );
#endif
#ifdef ENABLE_LP64_SUPPORT
    f_txt_colour_emphasis_bg = (int32_t)( (rgb_colour[TXT_SUB_EMPHASIS_BACKGROUND].transp << 24) |
                                 (rgb_colour[TXT_SUB_EMPHASIS_BACKGROUND].r << 16) |
                                 (rgb_colour[TXT_SUB_EMPHASIS_BACKGROUND].g << 8) |
                                 (rgb_colour[TXT_SUB_EMPHASIS_BACKGROUND].b) );
#else
    f_txt_colour_emphasis_bg = ( (rgb_colour[TXT_SUB_EMPHASIS_BACKGROUND].transp << 24) |
                                 (rgb_colour[TXT_SUB_EMPHASIS_BACKGROUND].r << 16) |
                                 (rgb_colour[TXT_SUB_EMPHASIS_BACKGROUND].g << 8) |
                                 (rgb_colour[TXT_SUB_EMPHASIS_BACKGROUND].b) );
#endif
#ifdef ENABLE_LP64_SUPPORT
    f_txt_colour_emphasis_fg = (int32_t)( (rgb_colour[TXT_SUB_EMPHASIS_FOREGROUND].transp << 24) |
                                 (rgb_colour[TXT_SUB_EMPHASIS_FOREGROUND].r << 16) |
                                 (rgb_colour[TXT_SUB_EMPHASIS_FOREGROUND].g << 8) |
                                 (rgb_colour[TXT_SUB_EMPHASIS_FOREGROUND].b) );
#else
    f_txt_colour_emphasis_fg = ( (rgb_colour[TXT_SUB_EMPHASIS_FOREGROUND].transp << 24) |
                                 (rgb_colour[TXT_SUB_EMPHASIS_FOREGROUND].r << 16) |
                                 (rgb_colour[TXT_SUB_EMPHASIS_FOREGROUND].g << 8) |
                                 (rgb_colour[TXT_SUB_EMPHASIS_FOREGROUND].b) );
#endif
#else /* !GRAPHICS_DV3_USED */
    /* For non-DV we need palette index for colours */
    f_txt_colour_bg = TXT_SUB_COLOR_BACKGROUND;
    f_txt_colour_fg = TXT_SUB_COLOR_FOREGROUND;
    f_txt_colour_emphasis_bg = TXT_SUB_EMPHASIS_BACKGROUND;
    f_txt_colour_emphasis_fg = TXT_SUB_EMPHASIS_FOREGROUND;
#endif /* GRAPHICS_DV3_USED */

    /* ULive01461000 */
    (void)PGGetTtxtPageCordinate(&page_y,&page_height);
    /* CQ:1280867 */
    GetSubtitleScreenDimension(&curr_screen_width, &curr_screen_height);

    osdarea.x_start = TXT_SUB_GET_REGION_LEFT_MARGIN(curr_screen_width);
    osdarea.y_start = page_y;
    osdarea.width = (curr_screen_width - (osdarea.x_start + TXT_SUB_REGION_RIGHT_MARGIN));
    osdarea.height = page_height;
    osdarea.c4_16 = SIXTEEN_COLOURS;
    osdarea.palette = &palette[0];

    memset(&subtitle_object, 0 , sizeof(subtitle_object));
    subtitle_object.type = SUBTITLE;
    subtitle_object.data.st.display_height = curr_screen_height;
    subtitle_object.data.st.display_width = curr_screen_width;
    subtitle_object.data.st.num_colours = num_region_colours;
    subtitle_object.data.st.palette = &palette[0];
    subtitle_object.data.st.x = osdarea.x_start;
    subtitle_object.data.st.y = osdarea.y_start;
    subtitle_object.data.st.width = osdarea.width;
    subtitle_object.data.st.height = osdarea.height;

    TTXT_SUB_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "CreateTtxtRegion",
        "TTXT Region (%d, %d, %d, %d) Screen Dimension (%d, %d)",
            osdarea.x_start, osdarea.y_start, osdarea.width, osdarea.height,
            curr_screen_width, curr_screen_height));

    PGGetTtxtRegionAreaTag(&area_tag);

    if(area_tag == NULL_AREA_TAG)
    {
        /* No need of null checking, Because this function pointer always will have valid address */
        status = sub_cb_actions.SubCbActionCreate(&osdarea, &area_tag, num_region_colours, SUBTITLE, &subtitle_object);
    }

    if (status != OK)
    {
        area_tag = NULL_AREA_TAG;
    }
    else
    {
        /* No need of null checking, Because this function pointer always will have valid address */
        status = sub_cb_actions.SubCbActionClear(area_tag,0);
    }

    status |= PGSetTtxtRegionAreaTag(area_tag);

    TTXT_SUB_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "CreateTtxtRegion",
        "exit with status: %d", status));

    return (status);
}

/****************************************************************************
 *
 * Function Name:    DrawTtxtRows ()
 *
 * Description:
 *
 *
 *
 * Parameters:    UBYTE ttxt_pkt_no;
 *
 * Changes:
 *
 * Returns:
 *
 ***************************************************************************/
STATUS DrawTtxtRows(UBYTE ttxt_pkt_no, UBYTE pkt_count)
{
    STATUS status = OK;
    USHORT row_x;
    USHORT row_y;
    USHORT row_width;
    USHORT row_height;
    AREA_TAG area_tag;

    TTXT_SUB_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "DrawTtxtRows", "called"));

    (void)CalculateRowCordinate(ttxt_pkt_no,
                          pkt_count,
                          &row_x,
                          &row_y,
                          &row_width,
                          &row_height);

    PGGetTtxtRegionAreaTag(&area_tag);

    status = OBGetNextRowString ((UBYTE)ttxt_pkt_no);
    if(status == OK)
    {
        status = DrawTtxtObjectLine(    area_tag,
                                        (UBYTE)ttxt_pkt_no,
                                        row_x,
                                        row_y,
                                        row_width,
                                        row_height);
    }

    TTXT_SUB_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "DrawTtxtRows", "exit with status: %d", status));

    return (status);
}


/****************************************************************************
 *
 * Function Name:    CalculateRowCordinate ()
 *
 * Description:
 *
 *
 *
 * Parameters:    USHORT ttxt_pkt_no;
 *                USHORT *row_x,
 *                USHORT *row_y,
 *                USHORT *row_width,
 *                USHORT *row_height
 *
 * Changes:
 *
 * Returns:
 *
 ***************************************************************************/
STATUS CalculateRowCordinate( USHORT ttxt_pkt_no,
                                   UBYTE pkt_count,
                                   USHORT *row_x,
                                   USHORT *row_y,
                                   USHORT *row_width,
                                   USHORT *row_height)
{
    USHORT subtitle_font_height;
    USHORT curr_screen_width, curr_screen_height;

    subtitle_font_height = GetCurrentSubtitleFontHeight();

/* CSCux11477: Font Size correction when used OpenSans Bold TTF Font File
 *(object height can be from 1.25 to 1.5 times of font height)
 */
#ifdef TXT_SUB_FONT_HEIGHT_CORRECTION
    subtitle_font_height = (subtitle_font_height * TXT_SUB_FONT_HEIGHT_CORRECTION) / 100;
#endif

    /* CQ:1280867 */
    GetSubtitleScreenDimension(&curr_screen_width, &curr_screen_height);

    *row_x   =  TXT_SUB_TEXT_LEFT_MARGIN;
    *row_width = (curr_screen_width - (/*TXT_SUB_REGION_LEFT_MARGIN +*/
                                       TXT_SUB_GET_REGION_LEFT_MARGIN(curr_screen_width) +
                                       TXT_SUB_REGION_RIGHT_MARGIN +
                                       TXT_SUB_TEXT_LEFT_MARGIN +
                                       TXT_SUB_TEXT_RIGHT_MARGIN));

    *row_y  =   subtitle_font_height * pkt_count;
    *row_height = subtitle_font_height;

    return (OK);
}

/****************************************************************************
 *
 * Function Name:    OBGetNextRowString ()
 *
 * Description: Function extracts the string for the given packet number.
 *
 * Parameters:
 *                UBYTE ttxt_pkt_no
 *
 * Changes: f_sub_line_buffer - Modifies the global string buffer with
 *                              the requested strig.
 *
 * Returns:
 *
 ***************************************************************************/
STATUS OBGetNextRowString (UBYTE ttxt_pkt_no)
{
    STATUS status = OK;
    USHORT num_bytes;
    USHORT bytes_in_buff;
    UBYTE  *local_string;
    UBYTE  string[TXT_SUB_PACKET_DATA_LENGTH + 1];/* array size is increased to 41 inorder to copy space as first byte */
    UBYTE  count = 0;
    ULONG  num_bits = 0L;
    USHORT i;
    USHORT j;
    UBYTE  data;
    BOOLEAN txt_use_triplets = FALSE;

    /*
    ** First character is for the charset prefix.
    ** This will be modified based on the language
    */
    f_sub_line_buffer[0] = DVB_LATIN5_PRE;

    local_string = f_sub_line_buffer + 1;

    if(ttxt_pkt_no == 0)
    {
        /* Should be 24, remove the current time bytes from byte 38 to 45(8 bytes) */
        num_bytes = ZERO_PACKET_DATA_LENGTH;
    }
    else
    {
        num_bytes = OTHER_PACKET_DATA_LENGTH;
    }

    StreamRemainingData (&num_bits);

    bytes_in_buff = (USHORT)num_bits / 8;

    if (bytes_in_buff >= num_bytes)
    {
        /*
         * Set triplet flag based on the triplet array and current triplet characters
         * If the first triplet value is not valid than list terminates.
        */
        txt_use_triplets = ( (g_teletext_triplet[0].address != TXT_TRIPLET_INVALID_ADDRESS) &&
                             (g_teletext_triplet[0].mode != TXT_TRIPLET_INVALID_MODE) &&
                             (f_curr_teletext_triplet_details != NULL) );

        for (i = 0, j = 0; i < num_bytes; i++)
        {
            StreamExtract08 (8, &data);

            data = ((data >> 1) & 0x55) | ((data << 1) & 0xAA);
            data = ((data >> 2) & 0x33) | ((data << 2) & 0xCC);
            data = ((data >> 4) & 0x0F) | ((data << 4) & 0xF0);

            /* Remove the odd parity Bit(MSB) from Byte */
            data = data & 0x7f;

            /* Copy the chracter if triplet is found or character is in valid teletext range */
            if( (txt_use_triplets) ||
                ((data >= 0x20) && (data <= 0x7F)) )
            {
                 *(local_string +j) = data ;
                 j++;
            }
        }

        *(local_string +j) = '\0';

        /* Replace the sub-set and X26 charaters from the string */
        ReplaceCharactersInString(&f_sub_line_buffer[0], ttxt_pkt_no);

        /*
        ** To remove the extra space characters at the end the packet,
        ** as to keep background banner of same length as of text length.
        */
        for (count = (j - 1); ; count--)
        {
            if (*(local_string + count) == 0x20)
            {
                /*
                ** Check if we have reached the begining of the string
                ** than the string must be a empty, So, ignore it for display.
                */
                if (count == 0)
                {
                    *local_string = '\0';

                    TTXT_SUB_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE, "OBGetNextRowString",
                        "Warning: Packet No %d, Got the EMPTY Subtitle string of length %d, Ignored for Display.",
                                        ttxt_pkt_no, j));
                    break;
                }
            }
            else
            {
                /* Adding the NULL character after once space character at the end */
                *(local_string + (count + 2)) = '\0';
                break;
            }
        }

        /*
        ** Check if the string is not empty or
        ** If the space character is not present at the start of string,
        ** add one space character at start of string in local buffer,
        ** then copy entire text from global array to local array and
        ** then copy local buffer with space character to global array.
        */
        if ( (*local_string != '\0') && (*local_string != 0x20) )
        {
            string[0] = 0x20;

            (void)memcpy (&string[1], local_string, (sizeof(string) - 1));
            (void)memset (local_string, 0x00, (sizeof(f_sub_line_buffer) - 1));
            (void)memcpy (local_string, string, sizeof (string));
        }

#ifdef CORE_TTXT_SUB_DBG
        {
            BYTE text[TXT_SUB_PACKET_DATA_LENGTH * 10];
            BYTE *temp_buff = text;

            TTXT_SUB_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "OBGetNextRowString",
                    "Final String after all conversions is follows from next line"));

            for (i = 0; i < TXT_SUB_PACKET_DATA_LENGTH; i++)
            {
                sprintf(temp_buff, "%02d => %02X ", i, f_sub_line_buffer[i]);

                if (f_sub_line_buffer[i] == '\0')
                {
                    *temp_buff = '\0';
                    TTXT_SUB_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "Complete final string [%s]", text));
                    break;
                }

                temp_buff += 9;
            }
        }
#endif /* CORE_TTXT_SUB_DBG */

    }
    else
    {
        status = EST_TTXT_DATA_COPYING_ERROR;
    }

    StreamRemainingData (&num_bits);
    bytes_in_buff = (USHORT)num_bits/8;

    return (status);
}


/****************************************************************************
 *
 * Function Name:    DrawTtxtObjectLine ()
 *
 * Description:
 *
 *
 *
 * Parameters:    AREA_TAG area_tag;
 *                UBYTE ttxt_pkt_no,
 *                USHORT row_x,
 *                USHORT row_y,
 *                USHORT row_width,
 *                USHORT row_height
 *
 * Changes:
 *
 * Returns:
 *
 ***************************************************************************/
STATUS DrawTtxtObjectLine( AREA_TAG area_tag,
                               UBYTE ttxt_pkt_no,
                               USHORT row_x,
                               USHORT row_y,
                               USHORT row_width,
                               USHORT row_height)
{
    STATUS status = OK;
#ifdef GRAPHICS_DV3_USED
    FONT_FORMAT_TRUECOLOUR format_truecolour;
#else /* !GRAPHICS_DV3_USED */
    TEXTFORMAT format;
#endif /* GRAPHICS_DV3_USED */

    if (f_curr_subtitle_font.flags & TELETEXT_SUBTITLE)
    {
        TTXT_SUB_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "DrawTtxtObjectLine",
            "TTXT Lang: [%c%c%c] String [%s]",
                f_curr_subtitle_font.language->lang[0],
                f_curr_subtitle_font.language->lang[1],
                f_curr_subtitle_font.language->lang[2],
                f_sub_line_buffer));

#ifdef GRAPHICS_DV3_USED

	/* Right now this needs to be overriden only for Viasat Project - Cyrillic Font */
#ifdef OVERRIDE_TELETEXT_CHARSET
        f_sub_line_buffer[0] = f_curr_subtitle_font.font->char_set;
#endif /* OVERRIDE_TELETEXT_CHARSET */

/* CSCux11477:
 * This character set is introduced, not to touch standard LATIN 5 character set.
 * In the character set, unused character values of LATIN 5(0X7F, 0X80..0X8F, 0X90..0X9E)
 * are mapped to special charactres of Baltic Languages (Estonian Lithuanian Latvian).
 * Ex:0X7F is used to represent a character of some European language.
 * Similarly all unused values are expected to represent some characters of European language.
 */
#ifdef USE_TXT_SUB_LATIN5_EXTENDED_CHAR_SET
        f_sub_line_buffer[0] = NDS_DVB_LATIN5_EXTENDED_CHARSET;
#endif

        format_truecolour.core_font = f_curr_subtitle_font.font;
        format_truecolour.bg_colour = f_txt_colour_bg;
        format_truecolour.fg_colour = f_txt_colour_fg;
        format_truecolour.emphasis_bg = f_txt_colour_emphasis_bg;
        format_truecolour.emphasis_fg = f_txt_colour_emphasis_fg;
        format_truecolour.font_style = f_curr_subtitle_font.font_style;
        format_truecolour.justification = f_curr_subtitle_font.justification;
        format_truecolour.line_spacing = GC_LINE_SPACING;
        format_truecolour.point_size = f_curr_subtitle_font.point_size;
        format_truecolour.scaling_factor = f_curr_subtitle_font.scaling_factor;
        status = GuiDrawTextTrueColor( area_tag,
                                       row_x,
                                       row_y,
                                       row_width,
                                       row_height,
                                       f_sub_line_buffer,
                                       &format_truecolour);
#else /* !GRAPHICS_DV3_USED */
        format.colour_bg = (UBYTE)f_txt_colour_bg;
        format.colour_fg = (UBYTE)f_txt_colour_fg;
        format.emphasis_bg = (UBYTE)f_txt_colour_emphasis_bg;
        format.emphasis_fg = (UBYTE)f_txt_colour_emphasis_fg;
        format.font = f_curr_subtitle_font.font->font_ptr.bm_font;
        format.line_spacing = GC_LINE_SPACING;
        format.text_size = f_curr_subtitle_font.scaling_factor;
        format.justification = f_curr_subtitle_font.justification;

        status = GuiDrawText( area_tag,
                              row_x,
                              row_y,
                              row_width,
                              row_height,
                              f_sub_line_buffer,
                              &format);
#endif /* GRAPHICS_DV3_USED */
    }
    else
    {
        TTXT_SUB_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE, "DrawTtxtObjectLine",
            "ERROR: Invalid subtitle flag: 0x%X for teletext subtitles.", f_curr_subtitle_font.flags));
        status = EST_FONT_NOT_SET;
    }

    TTXT_SUB_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "DrawTtxtObjectLine", "exit with status: %d", status));

    return (status);
}

/****************************************************************************
 *
 * Function Name: SetCurrentSubtitleLanguage ()
 *
 * Description: Function sets the current font details and language used for
 *     subtitle display.
 *
 * Parameters:
 *    *language (IN)     - Pointer to a ISO639 language structure.
 *    subtitle_type (IN) - Subtitle type ie., DVB or EBU.
 *
 * Returns:
 *    OK - If the font found for given langauge and subtitle type.
 *    ERROR - If no font matching the current language and subtitle type is found.
 *    ILLEGAL_PARAMETER - If NULL or wrong parameter passed.
 *
 ***************************************************************************/
STATUS SetCurrentSubtitleLanguage (ISO639* language, ULONG subtitle_type)
{
    STATUS status = OK;
    USHORT i;
    TTXT_LANG_INDEX ttxt_lang_index;
    const SUBTITLE_FONTS *subtitle_fonts;
    const SUBTITLE_FONTS *curr_subtitle_fonts = NULL;
    const SUBTITLE_FONTS *default_subtitle_fonts = NULL;
    const TELETEXT_TRIPLET_DETAILS *temp_teletext_triplet_details = NULL;

    SUB_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "SetCurrentSubtitleLanguage",
        "Entered current subtitle language '%c%c%c'", language->lang[0], language->lang[1], language->lang[2]));

    /* Check parameters */
    if (language == NULL)
    {
        status = ILLEGAL_PARAMETER;
    }
    else if ( (language->lang[0] == 0) ||
              (language->lang[1] == 0) ||
              (language->lang[2] == 0) )
    {
        status = ILLEGAL_PARAMETER;
    }
    else if (subtitle_type == 0)
    {
        status = ILLEGAL_PARAMETER;
    }

    if (status == OK)
    {
        /* Reset current font details and triplet details */
        f_curr_subtitle_font.language = NULL;
        f_curr_subtitle_font.flags = 0;
        f_curr_subtitle_font.font = NULL;
        f_curr_subtitle_font.point_size = 0;
        f_curr_subtitle_font.font_style = 0;
        f_curr_subtitle_font.scaling_factor = 0;
        f_curr_subtitle_font.justification = 0;
        f_curr_subtitle_font.font_map = NULL;
        f_curr_teletext_triplet_details = NULL;

        /* Reset the font map */
        for (i = 0; i < MAX_FONT_MAP_INDEX; i++)
        {
            f_curr_font_map[i] = i;
        }

        /* Check if multiple language is registered */
        if ((f_subtitle_font_list != NULL) && (f_subtitle_font_list_count > 0))
        {
            /* Search for the language match and set current subtitle fonts */
            subtitle_fonts = f_subtitle_font_list;
            for (i = 0; i < f_subtitle_font_list_count; i++)
            {
                /* Match subtitle type */
                if ( (subtitle_fonts[i].flags & subtitle_type) &&
                     (subtitle_fonts[i].flags & f_curr_osd_resolution) )
                {
                    /* If default language found store it */
                    if (subtitle_fonts[i].language == NULL)
                    {
                        default_subtitle_fonts = &subtitle_fonts[i];
                    }
                    else if (LanguageEquivalent(language, subtitle_fonts[i].language) == TRUE)
                    {
                        /* Exact language match found */
                        curr_subtitle_fonts = &subtitle_fonts[i];
                    }
                }
            }
            /* CQ:1280867, 1300406 */
            /* When none of the font is selected and also f_subtitle_font_list_count
               is equal to one, then select the available font */
            if((NULL == curr_subtitle_fonts) &&
               (SUBTITLE_FONT_COUNT_ONE == f_subtitle_font_list_count))
            {
                if(!((ULONG)subtitle_fonts[0].flags & f_curr_osd_resolution))
                {
                    if (subtitle_fonts[0].language == NULL)
                    {
                        default_subtitle_fonts = &subtitle_fonts[0];
                    }
                    else if (LanguageEquivalent(language, subtitle_fonts[0].language) == TRUE)
                    {
                        /* Exact language match found */
                        curr_subtitle_fonts = &subtitle_fonts[0];
                    }
                }
            }

            /* Copy default language match if exact match is not found */
            if ( curr_subtitle_fonts == NULL )
            {
                curr_subtitle_fonts = default_subtitle_fonts;
            }

            if (curr_subtitle_fonts != NULL)
            {
                /* Found atleast one entry in the list for the given language, copy it to local structure */
                (void)memcpy((void*)&f_curr_subtitle_font, (void*)curr_subtitle_fonts, sizeof(SUBTITLE_FONTS));

                /* Check for replacement map */
                if (f_curr_subtitle_font.flags & USE_CUSTOM_MAP)
                {
                    SUB_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "SetCurrentSubtitleLanguage",
                        "Using custom map for replacement characters."));

                    SetFontMap( &f_curr_font_map[0],
                                &f_curr_subtitle_font.font_map->replacement_map[0],
                                f_curr_subtitle_font.font_map->map_offset,
                                f_curr_subtitle_font.font_map->map_length);
                }
                else if (!(f_curr_subtitle_font.flags & DO_NOT_USE_MAP))
                {
                    /* Use default map for teletext subtitle only */
                    if (subtitle_type & TELETEXT_SUBTITLE)
                    {
                        ttxt_lang_index = GetLanguageIndex(language);
                        if (ttxt_lang_index != INVALID_LANG_INDEX)
                        {
                            SetFontMap( &f_curr_font_map[0],
                                        &f_latin_national_subsets[ttxt_lang_index][0],
                                        0,
                                        DVB_SUB_SET_CHARACTERS_PER_LANG);
                        }
                        else
                        {
                            SUB_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE, "SetCurrentSubtitleLanguage",
                                "WARNING: Found no default relacement map for language '%c%c%c'",
                                    language->lang[0], language->lang[1], language->lang[2]));
                        }
                    }
                }
            }
            else
            {
                /* No match found for the given language */
                status = ERROR;
                SUB_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE, "SetCurrentSubtitleLanguage",
                    "ERROR: No font matching the Language '%c%c%c' found in the registered list. Subtitle will not be displayed.",
                        language->lang[0], language->lang[1], language->lang[2]));
            }
        }
        else if(f_curr_core_font.font_ptr.bm_font != NULL)/* Single font for all subtitle text. */
        {
            /* Set the current font to be used for subtitle display */
            f_curr_subtitle_font.language = &f_curr_subtitle_lang;
            /* f_curr_subtitle_font.flags is bitmask. So we should not overide
               Instead Do the bitwise OR. */
            f_curr_subtitle_font.flags |= (DVB_TEXT_SUBTITLE | TELETEXT_SUBTITLE | TTML_SUBTITLE);
            f_curr_subtitle_font.font = &f_curr_core_font;
            f_curr_subtitle_font.point_size = (UBYTE)(f_curr_core_font.font_ptr.bm_font->lines);
            f_curr_subtitle_font.font_style = FONT_STYLE_ANY;
            f_curr_subtitle_font.scaling_factor = (UBYTE)SF_1_1;
            f_curr_subtitle_font.justification = (UBYTE)JFY_LEFT;
            f_curr_subtitle_font.font_map = NULL;
            f_curr_teletext_triplet_details = NULL;

            /* Use default map for teletext subtitle only */
            if (subtitle_type & TELETEXT_SUBTITLE)
            {
                ttxt_lang_index = GetLanguageIndex(language);
                if (ttxt_lang_index != INVALID_LANG_INDEX)
                {
                    SetFontMap( &f_curr_font_map[0],
                                &f_latin_national_subsets[ttxt_lang_index][0],
                                0,
                                DVB_SUB_SET_CHARACTERS_PER_LANG);
                }
                else
                {
                    SUB_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE, "SetCurrentSubtitleLanguage",
                        "WARNING: Found no relacement map for language '%c%c%c'",
                            language->lang[0], language->lang[1], language->lang[2]));
                }
            }
        }
        else
        {
            /* No subtitle font is set/registered */
            status = ERROR;
            SUB_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE, "SetCurrentSubtitleLanguage",
                "ERROR: No font is set to display subtitle."));
        }

        if (status == OK)
        {
            /* Search and set triplete from the list for teletext subtitle */
            if ( (f_teletext_triplet_details != NULL) &&
                 (subtitle_type & TELETEXT_SUBTITLE) )
            {
                temp_teletext_triplet_details = f_teletext_triplet_details;
                for (i = 0; i < f_teletext_triplet_details_count; i++)
                {
                    if (LanguageEquivalent(temp_teletext_triplet_details[i].language, language) == TRUE)
                    {
                        /* Set current triplet to be used and continue to override if there are duplicate entries */
                        f_curr_teletext_triplet_details = temp_teletext_triplet_details;
                        TTXT_SUB_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE, "SetCurrentSubtitleLanguage",
                            "Found teletext triplet for language '%c%c%c'",
                                language->lang[0], language->lang[1], language->lang[2]));
                        break;
                    }
                }

#ifdef CORE_TTXT_SUB_DBG
                if (f_curr_teletext_triplet_details == NULL)
                {
                    TTXT_SUB_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE, "SetCurrentSubtitleLanguage",
                        "WARNING: Found no teletext triplet for language '%c%c%c'",
                            language->lang[0], language->lang[1], language->lang[2]));
                }
            }
            else
            {
                TTXT_SUB_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE, "SetCurrentSubtitleLanguage",
                    "WARNING: Found no teletext triplet list for language '%c%c%c'",
                        language->lang[0], language->lang[1], language->lang[2]));
#endif /* CORE_TTXT_SUB_DBG */
            }


            /* Set the current langauge & subtitle type */
            f_curr_subtitle_lang.lang[0] = language->lang[0];
            f_curr_subtitle_lang.lang[1] = language->lang[1];
            f_curr_subtitle_lang.lang[2] = language->lang[2];
            f_curr_subtitle_font.language = &f_curr_subtitle_lang;
            /* f_curr_subtitle_font.flags is bitmask. So we should not overide
               Instead Do the bitwise OR. */
            f_curr_subtitle_font.flags |= (SUBTITLE_FONT_FLAGS)subtitle_type;

            TTXT_SUB_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "SetCurrentSubtitleLanguage",
                "Font map is set for language '%c%c%c'", language->lang[0], language->lang[1], language->lang[2]));
            TTXT_SUB_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "SetCurrentSubtitleLanguage",
                "Font map 0x20-0x2F: 0x%02X 0x%02X 0x%02X 0x%02X 0x%02X 0x%02X 0x%02X 0x%02X 0x%02X 0x%02X 0x%02X 0x%02X 0x%02X 0x%02X 0x%02X 0x%02X",
                                f_curr_font_map[0x20], f_curr_font_map[0x21], f_curr_font_map[0x22], f_curr_font_map[0x23], f_curr_font_map[0x24], f_curr_font_map[0x25], f_curr_font_map[0x26], f_curr_font_map[0x27],
                                f_curr_font_map[0x28], f_curr_font_map[0x29], f_curr_font_map[0x2A], f_curr_font_map[0x2B], f_curr_font_map[0x2C], f_curr_font_map[0x2D], f_curr_font_map[0x2E], f_curr_font_map[0x2F]));
            TTXT_SUB_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "SetCurrentSubtitleLanguage",
                "Font map 0x30-0x3F: 0x%02X 0x%02X 0x%02X 0x%02X 0x%02X 0x%02X 0x%02X 0x%02X 0x%02X 0x%02X 0x%02X 0x%02X 0x%02X 0x%02X 0x%02X 0x%02X",
                                f_curr_font_map[0x30], f_curr_font_map[0x31], f_curr_font_map[0x32], f_curr_font_map[0x33], f_curr_font_map[0x34], f_curr_font_map[0x35], f_curr_font_map[0x36], f_curr_font_map[0x37],
                                f_curr_font_map[0x38], f_curr_font_map[0x39], f_curr_font_map[0x3A], f_curr_font_map[0x3B], f_curr_font_map[0x3C], f_curr_font_map[0x3D], f_curr_font_map[0x3E], f_curr_font_map[0x3F]));
            TTXT_SUB_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "SetCurrentSubtitleLanguage",
                "Font map 0x40-0x4F: 0x%02X 0x%02X 0x%02X 0x%02X 0x%02X 0x%02X 0x%02X 0x%02X 0x%02X 0x%02X 0x%02X 0x%02X 0x%02X 0x%02X 0x%02X 0x%02X",
                                f_curr_font_map[0x40], f_curr_font_map[0x41], f_curr_font_map[0x42], f_curr_font_map[0x43], f_curr_font_map[0x44], f_curr_font_map[0x45], f_curr_font_map[0x46], f_curr_font_map[0x47],
                                f_curr_font_map[0x48], f_curr_font_map[0x49], f_curr_font_map[0x4A], f_curr_font_map[0x4B], f_curr_font_map[0x4C], f_curr_font_map[0x4D], f_curr_font_map[0x4E], f_curr_font_map[0x4F]));
            TTXT_SUB_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "SetCurrentSubtitleLanguage",
                "Font map 0x50-0x5F: 0x%02X 0x%02X 0x%02X 0x%02X 0x%02X 0x%02X 0x%02X 0x%02X 0x%02X 0x%02X 0x%02X 0x%02X 0x%02X 0x%02X 0x%02X 0x%02X",
                                f_curr_font_map[0x50], f_curr_font_map[0x51], f_curr_font_map[0x52], f_curr_font_map[0x53], f_curr_font_map[0x54], f_curr_font_map[0x55], f_curr_font_map[0x56], f_curr_font_map[0x57],
                                f_curr_font_map[0x58], f_curr_font_map[0x59], f_curr_font_map[0x5A], f_curr_font_map[0x5B], f_curr_font_map[0x5C], f_curr_font_map[0x5D], f_curr_font_map[0x5E], f_curr_font_map[0x5F]));
            TTXT_SUB_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "SetCurrentSubtitleLanguage",
                "Font map 0x60-0x6F: 0x%02X 0x%02X 0x%02X 0x%02X 0x%02X 0x%02X 0x%02X 0x%02X 0x%02X 0x%02X 0x%02X 0x%02X 0x%02X 0x%02X 0x%02X 0x%02X",
                                f_curr_font_map[0x60], f_curr_font_map[0x61], f_curr_font_map[0x62], f_curr_font_map[0x63], f_curr_font_map[0x64], f_curr_font_map[0x65], f_curr_font_map[0x66], f_curr_font_map[0x67],
                                f_curr_font_map[0x68], f_curr_font_map[0x69], f_curr_font_map[0x6A], f_curr_font_map[0x6B], f_curr_font_map[0x6C], f_curr_font_map[0x6D], f_curr_font_map[0x6E], f_curr_font_map[0x6F]));
            TTXT_SUB_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "SetCurrentSubtitleLanguage",
                "Font map 0x70-0x7F: 0x%02X 0x%02X 0x%02X 0x%02X 0x%02X 0x%02X 0x%02X 0x%02X 0x%02X 0x%02X 0x%02X 0x%02X 0x%02X 0x%02X 0x%02X 0x%02X",
                                f_curr_font_map[0x70], f_curr_font_map[0x71], f_curr_font_map[0x72], f_curr_font_map[0x73], f_curr_font_map[0x74], f_curr_font_map[0x75], f_curr_font_map[0x76], f_curr_font_map[0x77],
                                f_curr_font_map[0x78], f_curr_font_map[0x79], f_curr_font_map[0x7A], f_curr_font_map[0x7B], f_curr_font_map[0x7C], f_curr_font_map[0x7D], f_curr_font_map[0x7E], f_curr_font_map[0x7F]));
        }
    }

    SUB_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "SetCurrentSubtitleLanguage",
        "Exit with status: %d for language '%c%c%c'", status, language->lang[0], language->lang[1], language->lang[2]));

    return (status);

}

/****************************************************************************
 *
 * Function Name: ReplaceCharactersInString()
 *
 * Description: Function replaces the character from given string using the
 *     current replacement map (font map).
 *
 * Parameters:
 *    *string (IN)     - Pointer to a string.
 *    ttxt_pkt_no (IN) - Teletext packet number.
 *
 * Returns: None.
 *
 ***************************************************************************/
static void ReplaceCharactersInString(UBYTE *string, USHORT ttxt_pkt_no)
{
    UBYTE i;
    UBYTE j;
    UBYTE string_length;
    UBYTE curr_active_row;

    TTXT_SUB_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "ReplaceCharactersInString",
        "entered with ttxt_pkt_no: %d string: %s", ttxt_pkt_no, string));

    /* Find the maximum string length based on the packet number */
    if (ttxt_pkt_no == 0)
    {
        string_length = ZERO_PACKET_DATA_LENGTH;
    }
    else
    {
        string_length = OTHER_PACKET_DATA_LENGTH;
    }

#ifdef DEBUG_TXT_DISPLAY_ALL_CHARACTERS
{
    static UBYTE current_index = 0x20;
    UBYTE j;

    for (j = 1; j <= 0x10; j++)
    {
        string[j] = current_index;
        if (current_index == 0x7F)
            current_index = 0x20;
        else
            current_index++;
    }
    string[j] = '\0';

}
#endif /* DEBUG_TXT_DISPLAY_ALL_CHARACTERS */

    TTXT_SUB_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "ReplaceCharactersInString",
        "String Length: %d and String Before conversion is follows from next line", string_length));
#ifdef CORE_TTXT_SUB_DBG
	{
	    BYTE text[TXT_SUB_PACKET_DATA_LENGTH * 4];
	    BYTE *temp_buff = text;

	    for (i = 0; i < string_length; i++)
	    {
	        sprintf(temp_buff, "%02X ", string[i]);

	        if (string[i] == '\0')
	        {
	            *temp_buff = '\0';
	            TTXT_SUB_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "Complete final string [%s]", text));
	            break;
	        }

	        temp_buff += 3;
	    }
	}
#endif /* CORE_TTXT_SUB_DBG */

    /* Replace the chracter from current font map */
    for (i = 0; i < string_length; i++)
    {
        string[i] = (UBYTE)f_curr_font_map[string[i]];
        if (string[i] == '\0') break;
    }

    /* Check for X26 replacement triplets */
    if (f_curr_teletext_triplet_details != NULL)
    {
        curr_active_row = TXT_PACKET_INVALID;
        for (i = 0; i < TXT_MAX_TRIPLET_COUNT; i++)
        {
            /* Check if the row select triplet */
            if (g_teletext_triplet[i].address > 39)
            {
                /* Break if we have row selection as address and mode is invalid */
                if (g_teletext_triplet[i].mode == TXT_TRIPLET_INVALID_MODE)
                {
                    TTXT_SUB_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "ReplaceCharactersInString",
                        "Found %d number of teletext triplets", i));
                    break;
                }
                else if (g_teletext_triplet[i].mode == TXT_TRIPLET_ROW_SELECT) /* Check if row select mode */
                {
                    /* Address is 40 than select row 24 */
                    if (g_teletext_triplet[i].address == 40)
                    {
                        curr_active_row = 24;
                    }
                    else
                    {
                        curr_active_row = g_teletext_triplet[i].address - 40;
                    }

                    TTXT_SUB_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "ReplaceCharactersInString",
                        "Found active row triplet curr_active_row: %d", curr_active_row));
                }
            }
            else if ( (curr_active_row != TXT_PACKET_INVALID) &&
                      (curr_active_row == ttxt_pkt_no)) /* Current row is set and match is found */
            {
                /* Check for valid column index range */
                if ( g_teletext_triplet[i].address <= 39)
                {
                    TTXT_SUB_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "ReplaceCharactersInString",
                        "SEARCH: X26 replacement triplet for row: %d, Address: %d, mode: %d, data: %d",
                            curr_active_row, g_teletext_triplet[i].address,
                            g_teletext_triplet[i].mode,
                            g_teletext_triplet[i].data));
                    /* Search for replacement character from current triplet */
                    for (j = 0; j < f_curr_teletext_triplet_details->triplet_count; j++)
                    {
                        /* Check for data and mode match */
                        if ( (TXT_GET_INDEX_FROM_MODE(g_teletext_triplet[i].mode) == f_curr_teletext_triplet_details->teletext_triplets[j].mode) &&
                             (g_teletext_triplet[i].data == f_curr_teletext_triplet_details->teletext_triplets[j].data) )
                        {
                            /* '0'th character is "Character set" so skip first character of global buffer */
                            f_sub_line_buffer[1 + g_teletext_triplet[i].address] = f_curr_teletext_triplet_details->teletext_triplets[j].address;

                            TTXT_SUB_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "ReplaceCharactersInString",
                                "FOUND: X26 replacement triplet for row: %d, character at %d, new value: 0x%02X",
                                    curr_active_row, 1 + g_teletext_triplet[i].address,
                                    f_sub_line_buffer[1 + g_teletext_triplet[i].address]));
                            break;
                        }
#ifdef CORE_TTXT_SUB_DBG
                        if (j == f_curr_teletext_triplet_details->triplet_count)
                        {
                            TTXT_SUB_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "ReplaceCharactersInString",
                                "ERROR: X26 replacement triplet NOT FOUND for row: %d, Address: %d, mode: %d, data: %d",
                                    curr_active_row, g_teletext_triplet[i].address,
                                    g_teletext_triplet[i].mode,
                                    g_teletext_triplet[i].data));
                        }
#endif /* CORE_TTXT_SUB_DBG */
                    }
                }
            }
        }
    }
#ifdef CORE_TTXT_SUB_DBG
    else
    {
        TTXT_SUB_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "ReplaceCharactersInString",
            "WARNING: f_curr_teletext_triplet_details == NULL"));
    }
#endif /* CORE_TTXT_SUB_DBG */

    TTXT_SUB_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "ReplaceCharactersInString",
        "String Length: %d and String After  conversion is follows from next line", string_length));
#ifdef CORE_TTXT_SUB_DBG
	{
	    BYTE text[TXT_SUB_PACKET_DATA_LENGTH * 4];
	    BYTE *temp_buff = text;

	    for (i = 0; i < string_length; i++)
	    {
	        sprintf(temp_buff, "%02X ", string[i]);

	        if (string[i] == '\0')
	        {
	            *temp_buff = '\0';
	            TTXT_SUB_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "Complete final string [%s]", text));
	            break;
	        }

	        temp_buff += 3;
	    }
	}
#endif /* CORE_TTXT_SUB_DBG */
}

/****************************************************************************
 *
 * Function Name: SetFontMap()
 *
 * Description: Set the current font map for teletext subtitle.
 *
 * Parameters:
 *    *font_map (OUT)  - Pointer to the font map to be filled.
 *    *replacement_map (IN) - Replacement map to be used for generating font
 *                            map.
 *    map_offset (IN)  - Offset from which the replacement map starts.
 *    map_length (IN)  - Length of characters present in replacement map.
 *
 * Returns: None.
 *
 ***************************************************************************/
static void SetFontMap ( USHORT* font_map,
                            USHORT* replacement_map,
                            USHORT map_offset,
                            USHORT map_length)
{
    USHORT i;

    /* Check for national option sub-set */
    if (map_length == DVB_SUB_SET_CHARACTERS_PER_LANG)
    {
        font_map[0x23] = replacement_map[0];
        font_map[0x24] = replacement_map[1];
        font_map[0x40] = replacement_map[2];
        font_map[0x5B] = replacement_map[3];
        font_map[0x5C] = replacement_map[4];
        font_map[0x5D] = replacement_map[5];
        font_map[0x5E] = replacement_map[6];
        font_map[0x5F] = replacement_map[7];
        font_map[0x60] = replacement_map[8];
        font_map[0x7B] = replacement_map[9];
        font_map[0x7C] = replacement_map[10];
        font_map[0x7D] = replacement_map[11];
        font_map[0x7E] = replacement_map[12];
    }
    else
    {
        for (i = 0; i < map_length; i++)
        {
            font_map[i + map_offset] = replacement_map[i];
        }
    }
}

/****************************************************************************
 *
 * Function Name: GetLanguageIndex()
 *
 * Description: Gets the language index for given language.
 *
 * Parameters:
 *    *language (IN) - Pointer to the language.
 *
 * Returns:
 *    TTXT_LANG_INDEX - Index of the given language if language is found
 *    INVALID_LANG_INDEX - if no language match is found.
 *
 ***************************************************************************/
static TTXT_LANG_INDEX GetLanguageIndex(ISO639* language)
{
    TTXT_LANG_INDEX ttxt_lang_index = INVALID_LANG_INDEX;

    if (LanguageEquivalentWithString(language, (UBYTE*)"eng") == TRUE)
    {
        /* English */
        ttxt_lang_index = ENG_LANG_INDEX;
    }
    else if ( (LanguageEquivalentWithString(language, (UBYTE*)"deu") == TRUE) ||
              (LanguageEquivalentWithString(language, (UBYTE*)"ger") == TRUE) )
    {
        /* German */
        ttxt_lang_index = GER_LANG_INDEX;
    }
    else if ( (LanguageEquivalentWithString(language, (UBYTE*)"swe") == TRUE) ||
              (LanguageEquivalentWithString(language, (UBYTE*)"sve") == TRUE) ||
              (LanguageEquivalentWithString(language, (UBYTE*)"hun") == TRUE) )
    {
        /* Swedish(Svenska) */
        ttxt_lang_index = SWE_HUN_SVE_LANG_INDEX;
    }
    else if (LanguageEquivalentWithString(language, (UBYTE*)"fin") == TRUE)
    {
        /* Finnish */
        ttxt_lang_index = FIN_LANG_INDEX;
    }
    else if (LanguageEquivalentWithString(language, (UBYTE*)"ita") == TRUE)
    {
        /* Italain */
        ttxt_lang_index = ITA_LANG_INDEX;
    }
    else if ((LanguageEquivalentWithString(language, (UBYTE*)"fre") == TRUE) ||
              (LanguageEquivalentWithString(language, (UBYTE*)"fra") == TRUE) )
    {
        /* French */
        ttxt_lang_index = FRE_LANG_INDEX;
    }
    else if ( (LanguageEquivalentWithString(language, (UBYTE*)"por") == TRUE) ||
               (LanguageEquivalentWithString(language, (UBYTE*)"spa") == TRUE) ||
               (LanguageEquivalentWithString(language, (UBYTE*)"esl") == TRUE) )
    {
        /* Portuguese/Spanish */
        ttxt_lang_index = POR_SPA_LANG_INDEX;
    }
    else if ( (LanguageEquivalentWithString(language, (UBYTE*)"cze") == TRUE) ||
               (LanguageEquivalentWithString(language, (UBYTE*)"ces") == TRUE) ||
               (LanguageEquivalentWithString(language, (UBYTE*)"slo") == TRUE) ||
               (LanguageEquivalentWithString(language, (UBYTE*)"slk") == TRUE) )
    {
        /* Czech/Slovak */
        ttxt_lang_index = CZE_SLO_LANG_INDEX;
    }
    else if (LanguageEquivalentWithString(language, (UBYTE*)"est") == TRUE)
    {
        /* Estonian */
        ttxt_lang_index = EST_LANG_INDEX;
    }
    else if ( (LanguageEquivalentWithString(language, (UBYTE*)"lit") == TRUE) ||
              (LanguageEquivalentWithString(language, (UBYTE*)"lav") == TRUE) )
    {
        /* Lithuanian/Latvian */
        ttxt_lang_index = LIT_LAV_LANG_INDEX;
    }
    else if ( (LanguageEquivalentWithString(language, (UBYTE*)"nor") == TRUE) ||
               (LanguageEquivalentWithString(language, (UBYTE*)"nno") == TRUE) )
    {
        /* Norwegian/Nynorsk */
        ttxt_lang_index = NOR_LANG_INDEX;
    }
    else if (LanguageEquivalentWithString(language, (UBYTE*)"dan") == TRUE)
    {
        /* Danish */
        ttxt_lang_index = DAN_LANG_INDEX;
    }
    else if ( (LanguageEquivalentWithString(language, (UBYTE*)"dut") == TRUE) ||
              (LanguageEquivalentWithString(language, (UBYTE*)"nla") == TRUE) )
    {
        /* Dutch(Nederland) */
        ttxt_lang_index = DUT_LANG_INDEX;
    }

    TTXT_SUB_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "GetLanguageIndex",
        "Lang index [%d] for language '%c%c%c'", ttxt_lang_index, language->lang[0], language->lang[1], language->lang[2]));
    return (ttxt_lang_index);
}

/****************************************************************************
 *
 * Function Name: SetSubtitleResolution()
 *
 * Description: Sets the subtitle OSD resolution.
 *
 * Parameters:
 *    new_resolution (IN) - New resolution value.
 *
 * Returns: None.
 *
 ***************************************************************************/
void SetSubtitleResolution (USHORT screen_width, USHORT screen_height)
{
    ULONG new_resolution;

    TTXT_SUB_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "SetSubtitleResolution",
        "Enter with resolution (%d, %d)", screen_width, screen_height));

    if ( (screen_width == SD_PAL_OSD_SCREEN_WIDTH) &&
         (screen_height == SD_PAL_OSD_SCREEN_HEIGHT) )
    {
        new_resolution = (ULONG)SUB_720X576_RESOLUTION;
    }
    else if ( (screen_width == SD_NTSC_OSD_SCREEN_WIDTH) &&
              (screen_height == SD_NTSC_OSD_SCREEN_HEIGHT) )
    {
        new_resolution = (ULONG)SUB_720X480_RESOLUTION;
    }
    else if ( (screen_width == HD_720p_OSD_SCREEN_WIDTH) &&
              (screen_height == HD_720p_OSD_SCREEN_HEIGHT) )
    {
        new_resolution = (ULONG)SUB_1280X720_RESOLUTION;
    }
    else if ( (screen_width == HD_1080i_OSD_SCREEN_WIDTH) &&
              (screen_height == HD_1080i_OSD_SCREEN_HEIGHT) )
    {
        new_resolution = (ULONG)SUB_1920X1080_RESOLUTION;
    }
    else
    {
        new_resolution = 0;
        TTXT_SUB_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "SetSubtitleResolution",
            "ERROR: Invalid screen dimensions (%d, %d)", screen_width, screen_height));
    }

    /* Check and update new resolution */
    if ((new_resolution != 0) && (new_resolution != f_curr_osd_resolution))
    {
        f_curr_osd_resolution = new_resolution;

        /* Reset the current font used for displaying subtitle, if multiple font are available */
        if ((f_subtitle_font_list != NULL) && (f_subtitle_font_list_count > 0))
        {
            (void)SetCurrentSubtitleLanguage(&f_curr_subtitle_lang, (ULONG)f_curr_subtitle_font.flags);
        }
    }

    TTXT_SUB_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "SetSubtitleResolution",
        "Exit, new resolution with subtitle f_curr_osd_resolution: %ld", f_curr_osd_resolution));
}

/****************************************************************************
 *
 * Function Name: GetCurrentSubtitleFontDimension()
 *
 * Description  : This is used to get the screen dimension based on the font resolution.
 *                There is a mismatch in the resolution supported by the font
 *                file and the screen resolution; so gather the other possible
 *                font resolutions and compare to see which screen resolution is matched
 *                by the font file - corresponding height and width will be passed out.
 *                CQ1300406, CQ1280867.
 *
 * Parameters   : curr_screen_res - res. for which width and height to fetched.
 *               *curr_screen_width[OUT] - screen width
 *               *curr_screen_height[OUT] - screen height
 *
 * Returns      : None.
 *
 ***************************************************************************/
static void GetCurrentSubtitleFontDimension(
                                    SUBTITLE_FONT_FLAGS curr_screen_res,
                                    USHORT *curr_screen_width,
                                    USHORT *curr_screen_height)
{
    ULONG check_resolution = 0;
    ULONG *hd_res_order = NULL;
    SUBTITLE_FONT_FLAGS hd_resolution_check_order[] = {SUB_1920X1080_RESOLUTION, SUB_1280X720_RESOLUTION};
    /* For SD case, the resoltions are kept in a best fit manner for SD. */
    SUBTITLE_FONT_FLAGS sd_resolution_check_order[] = {SUB_1280X720_RESOLUTION, SUB_1920X1080_RESOLUTION};

    /* hd_res_order is chosen for a scenario, say: screen res. is SD and font file can support HD
     * modes: 1920*1080 and 1280*720. So, choosing 1280*720 can help in getting a lesser
     * scaling factor so that fonts are of better size than by choosing 1920*1080. */
    switch(curr_screen_res)
    {
        case SUB_1920X1080_RESOLUTION:
        case SUB_1280X720_RESOLUTION:
            check_resolution = GET_POSSIBLY_SUPPORTED_RES((ULONG)curr_screen_res);
            hd_res_order = (ULONG*)hd_resolution_check_order;
            break;

        case SUB_720X576_RESOLUTION:
        case SUB_720X480_RESOLUTION:
            check_resolution = GET_POSSIBLY_SUPPORTED_RES((ULONG)curr_screen_res);
            hd_res_order = (ULONG *)sd_resolution_check_order;
        break;
        default:
            break;
    }

    if((check_resolution != 0) && (NULL != hd_res_order))
    {
        if((check_resolution & hd_res_order[0])&&
           ((ULONG)f_curr_subtitle_font.flags & hd_res_order[0]))
        {
            *curr_screen_width = DECIDE_HD_RES_WIDTH(hd_res_order[0]);
            *curr_screen_height = DECIDE_HD_RES_HEIGHT(hd_res_order[0]);
        }
        else if((check_resolution & hd_res_order[1])&&
                ((ULONG)f_curr_subtitle_font.flags & hd_res_order[1]))
        {
            *curr_screen_width = DECIDE_HD_RES_WIDTH(hd_res_order[1]);
            *curr_screen_height = DECIDE_HD_RES_HEIGHT(hd_res_order[1]);
        }
        else if((check_resolution & (ULONG)SUB_720X576_RESOLUTION)&&
                (f_curr_subtitle_font.flags & SUB_720X576_RESOLUTION))
        {
            /* If resolution is SD (PAL), then set the corresponding dimension */
            *curr_screen_width = SD_PAL_OSD_SCREEN_WIDTH;
            *curr_screen_height = SD_PAL_OSD_SCREEN_HEIGHT;
        }
        else if((check_resolution & (ULONG)SUB_720X480_RESOLUTION)&&
                (f_curr_subtitle_font.flags & SUB_720X480_RESOLUTION))
        {
            /* If resolution is SD (NTSC), then set the corresponding dimension */
            *curr_screen_width = SD_NTSC_OSD_SCREEN_WIDTH;
            *curr_screen_height = SD_NTSC_OSD_SCREEN_HEIGHT;
        }
    }
    return;
}

/****************************************************************************
 *
 * Function Name: CheckForResolutionMatch()
 *
 * Description  : In case we have only one subtitle font file for both HD and SD,
 *                choose the best fit resolution to create the graphic objects.
 *                Use the output resolution and the resolution supported by the
 *                subtitle font to determine it. CQ1300406.
 *
 * Parameters   :
 *               *curr_screen_width[OUT] - screen width
 *               *curr_screen_height[OUT] - screen height
 *
 * Returns      : None.
 *
 ***************************************************************************/
static void CheckForResolutionMatch(
                        USHORT *curr_screen_width, USHORT *curr_screen_height)
{
    SUB_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
          "CheckForResolutionMatch", "Entry"));

    /* Check if the output resolution and the subtitle font resolution matches. */
    if(!((ULONG)f_curr_subtitle_font.flags & f_curr_osd_resolution))
    {
        GetCurrentSubtitleFontDimension(
                            (SUBTITLE_FONT_FLAGS)f_curr_osd_resolution,
                            curr_screen_width, curr_screen_height);
    }
    SUB_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE,
                    "CheckForResolutionMatch",
                    "Exit curr_screen_width : %d,curr_screen_height = %d flags %d",
                    *curr_screen_width, *curr_screen_height, f_curr_subtitle_font.flags));
    return;
}

/****************************************************************************
 *
 * Function Name: GetSubtitleScreenDimension()
 *
 * Description  : This is used to get the screen dimension for creating
 *                subtitle graphic object. Screen dimension will be considered as the font
 *                resolution(if provided), so that proper scaling is applied by Graphics.
 *                CQ1300406, CQ1280867.
 *
 * Parameters   :
 *               *screen_width[OUT]  - screen width
 *               *screen_height[OUT] - screen height
 *
 * Returns      : None.
 *
 ***************************************************************************/
void GetSubtitleScreenDimension(USHORT *screen_width, USHORT *screen_height)
{
    SUB_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
                  "GetSubtitleScreenDimension", "entry"));

    /* Get the current output window resolution */
    (void)CORE_GetScreenDimension(screen_width, screen_height);

    SUB_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,
          "GetSubtitleScreenDimension",
          "CORE_GetScreenDimension screen_width : %d,screen_height : %d",
          *screen_width, *screen_height));

    /*
     * Get the best resolution for creating subtitle objects based on the
     * resolutions supported by the subtitle fonts, only when the fonts are
     * specified in font list. If a single font is specified(not in font list),
     * current screen resolution is considered for creating subtitle objects.
     */
    if((f_subtitle_font_list_count > 0)&&(f_subtitle_font_list != NULL))
    {
        /*  */
        CheckForResolutionMatch(screen_width,screen_height);

        SUB_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"GetSubtitleScreenDimension",
          "Overwriting the screen resolution with font resolution. screen_width : %d,screen_height : %d",
          *screen_width,*screen_height));

    }

    SUB_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE,
                  "GetSubtitleScreenDimension",
                  "Exit screen_width : %d,screen_height : %d",
                  *screen_width,*screen_height));
    return;
}

/****************************************************************************
 *
 * Function Name: APISetAppExclusiveArea()
 *
 * Description: This API is used to set the exclusive screen area used by the application/epg
 *     and subtitles should not be displayed in this area when the player banner is up.
 *
 * Parameters:
 *    *app_exclusive_area (IN) - Pointer to the exclusive screen coordinates used by application.
 *
 * Returns:
 *    OK - If the exclusive area is successfulyy stored and appropriate and actions are taken.
 *    ILLEGAL_PARAMETER - If wrong parameter is passed.
 *
 *********************i******************************************************/
STATUS APISetAppExclusiveArea (
                OSD_WINDOW *app_exclusive_area )
{
    STATUS status = OK;
    SUBTITLE_STANDARD subtitle_type;
    int32_t display_state = 0;

    TTXT_SUB_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "APISetAppExclusiveArea",
        "Enter to set the exclusive screen area set by application."));

    if(NULL != app_exclusive_area)
    {
        TTXT_SUB_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "APISetAppExclusiveArea",
        "app_exclusive_area.x,y,width,height = %u,%u,%u,%u", app_exclusive_area->x,app_exclusive_area->y, app_exclusive_area->width, app_exclusive_area->height));
        
        /* Sets the App Exclusive area as active and store the exclusive area co-ordinates */
        status = SetAppExclusiveArea(app_exclusive_area);

        subtitle_type = GetCurrentSubtitleType();
        if(STANDARD_DVB_SUBTITLE == subtitle_type)
        {
            /* Check any subtitle is displaying now */
            sub_cb_actions.SubCbActionGetDisplayState(&display_state);
            if(display_state)
            {
                /* Need to repostion the currently displaying subtitle acc to the exclusive area */
                HandleAppExclusiveArea();
            }
        }
#ifdef ENABLE_TTML_SUBTITLES
        status = TtmlHandleAppExclusiveArea(app_exclusive_area);
#endif
    }
    else
    {
        status = ILLEGAL_PARAMETER;
    }

    TTXT_SUB_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "APISetAppExclusiveArea",
        "Exit with status: %d ", status));

    return status;
}

/****************************************************************************
 *
 * Function Name: SetCurrentSubtitleType ()
 *
 * Description: Function sets the current subtitle type
 *
 * Parameters:
 *    subtitle_type (IN)
 *
 * Returns: None
 *
 ***************************************************************************/
void SetCurrentSubtitleType (SUBTITLE_STANDARD subtitle_type)
{
    Subtitle_Lock();
    f_current_subtitle_type = subtitle_type;
    Subtitle_Unlock();
}

/****************************************************************************
 *
 * Function Name: GetCurrentSubtitleType ()
 *
 * Description: Function to get the current subtitle type
 *
 * Parameters:
 *    subtitle_type (IN)
 *
 * Returns: None
 *
 ***************************************************************************/
SUBTITLE_STANDARD GetCurrentSubtitleType()
{
    SUBTITLE_STANDARD curr_subtitle_type = STANDARD_NONE;

    Subtitle_Lock();
    curr_subtitle_type = f_current_subtitle_type;
    Subtitle_Unlock();

    return curr_subtitle_type;
}

/****************************************************************************
 *
 * Function Name: IsCurrentSubtitleAreaIntersectAppExclusiveArea ()
 *
 * Description: Function to check given areas overlap or not
 *
 * Parameters:
 *      curr_subtitle_area (IN)
 *      app_exclusive_area (IN)
 *
 * Returns: True if it overlaps else False
 *
 ***************************************************************************/
BOOLEAN IsCurrentSubtitleAreaIntersectAppExclusiveArea(OSD_WINDOW  curr_subtitle_area, OSD_WINDOW app_exclusive_area)
{
    uint32_t x =0;
    uint32_t y=0;
    uint32_t w =0;
    uint32_t h =0;
    BOOLEAN ret_value = FALSE;

    x      =   MAX( curr_subtitle_area.x, app_exclusive_area.x);
    w      =   MIN( curr_subtitle_area.x + curr_subtitle_area.width, app_exclusive_area.x + app_exclusive_area.width);
    y      =   MAX( curr_subtitle_area.y, app_exclusive_area.y);
    h      =   MIN( curr_subtitle_area.y + curr_subtitle_area.height, app_exclusive_area.y + app_exclusive_area.height);

    if ( ((w - x)<0) || ((h - y)<0) )
    {
        SUB_DBG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                  "IsCurrentSubtitleAreaIntersectAppExclusiveArea", "No Overlap"));
        ret_value = FALSE;
    }
    else
    {
        SUB_DBG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                  "IsCurrentSubtitleAreaIntersectAppExclusiveArea", "Overlapped"));
       ret_value = TRUE;
    }

    return ret_value;

}

/****************************************************************************
 *
 * Function Name: IsSetAppExclusiveArea ()
 *
 * Description: Function to check App Exclusive area is set
 *
 * Parameters:None
 *
 * Returns: True if it is set else False
 *
 ***************************************************************************/
BOOLEAN IsSetAppExclusiveArea()
{
    BOOLEAN is_set = FALSE;

    Subtitle_Lock();
    is_set = f_app_exclusive_area_active;
    Subtitle_Unlock();

    return is_set;
}

/****************************************************************************
 *
 * Function Name: GetAppExclusiveArea ()
 *
 * Description: Function to get App Exclusive area co ordinates
 *
 * Parameters:app_exclusive_area[OUT]
 *
 * Returns: OK
 *
 ***************************************************************************/
STATUS GetAppExclusiveArea(OSD_WINDOW * app_exclusive_area)
{

    Subtitle_Lock();
    memcpy(app_exclusive_area, &f_app_exclusive_area, sizeof(OSD_WINDOW));
    Subtitle_Unlock();

    return OK;
}

/****************************************************************************
 *
 * Function Name: SetAppExclusiveArea ()
 *
 * Description: Function to sets the App Exclusive area as active and 
 * stores the exclusive area co-ordinates 
 *
 * Parameters:app_exclusive_area[OUT]
 *
 * Returns: OK
 *
 ***************************************************************************/
static STATUS SetAppExclusiveArea (
                OSD_WINDOW *app_exclusive_area )
{

    Subtitle_Lock();
    if(app_exclusive_area->x== 0 && app_exclusive_area->y ==0 && app_exclusive_area->height==0 && app_exclusive_area->width == 0)
    {
         f_app_exclusive_area_active = FALSE;
         DVB_SUB_DBG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                   "SetAppExclusiveArea", "App Exclusive Area Deactivated"));
    }
    else
    {
         f_app_exclusive_area_active = TRUE;
         DVB_SUB_DBG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                   "SetAppExclusiveArea", "App Exclusive Area Activated"));
    }

    /* Stores the exclusive area co-ordinates */
    (void)memcpy((void *)&f_app_exclusive_area,(void *) app_exclusive_area, sizeof(OSD_WINDOW));
    Subtitle_Unlock();

    return OK;
}

/****************************************************************************
 *
 * Function Name: HandleAppExclusiveArea ()
 *
 * Description: Function to repostion the currently displaying subtitle 
 *              acc to the exclusive area
 *
 * Parameters:app_exclusive_area[OUT]
 *
 * Returns: None
 *
 ***************************************************************************/
void HandleAppExclusiveArea(void)
{
    OSD_WINDOW  curr_subtitle_area[GC_MAX_NUM_REGIONS_PER_PAGE] = {0,0,0,0};
    DISP_PAGE_INFO disp_page_info;
    OSD_WINDOW  app_exclusive_area = {0,0,0,0};
    BOOLEAN overlapped = FALSE;
    USHORT screen_width = 0;
    USHORT screen_height = 0;
    SHORT i =0 ,j = 0;
    USHORT reposition_height = 0;
    USHORT num_regions = 0;
    USHORT y_before_reposition = 0;

    DVB_SUB_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "HandleAppExclusiveArea",
         "Enter to Handle the exclusive screen area set by application."));

    memset(&disp_page_info, 0x0, sizeof(DISP_PAGE_INFO));

    GetCurrentSubtitlePageInfo(&disp_page_info);
    GetAppExclusiveArea(&app_exclusive_area);
    CORE_GetScreenDimension(&screen_width, &screen_height);

    num_regions = disp_page_info.num_regions;
    if(disp_page_info.num_regions > 0 && disp_page_info.num_regions <= GC_MAX_NUM_REGIONS_PER_PAGE)
    {
        for(i =num_regions - 1; i >= 0; i--)
        {
            /* Below logic is based on SD/HD subtitle and current screen dimension */
            curr_subtitle_area[i].x = (disp_page_info.st_object[i].x * screen_width)/disp_page_info.st_object[i].display_width;
            curr_subtitle_area[i].y = (disp_page_info.st_object[i].y * screen_height)/disp_page_info.st_object[i].display_height;
            curr_subtitle_area[i].width = disp_page_info.st_object[i].width;
            curr_subtitle_area[i].height= disp_page_info.st_object[i].height;
            y_before_reposition = curr_subtitle_area[i].y;

            if(app_exclusive_area.x == 0 && app_exclusive_area.y == 0 && app_exclusive_area.width == 0 && app_exclusive_area.height == 0)
            {
                SUB_DBG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                          "HandleAppExclusiveArea", "Restting App Exclusive Area "));
            }
            else
            {
                if(overlapped == FALSE && IsCurrentSubtitleAreaIntersectAppExclusiveArea(curr_subtitle_area[i], app_exclusive_area))
                {
                    overlapped =TRUE;
                    if(curr_subtitle_area[i].y > app_exclusive_area.y)
                    {
                        curr_subtitle_area[i].y = app_exclusive_area.y - curr_subtitle_area[i].height;
                    }
                    else
                    {
                        curr_subtitle_area[i].y = curr_subtitle_area[i].y - ((curr_subtitle_area[i].y + curr_subtitle_area[i].height) - app_exclusive_area.y);
                    }
                    reposition_height = y_before_reposition - curr_subtitle_area[i].y ;
                }
                else if(overlapped ==TRUE)
                {
                    curr_subtitle_area[i].y = curr_subtitle_area[i].y - reposition_height - 1;
                }
            }
        }
        /* Reposition all the active regions according to the calculated value above */
       for(i = 0; i < disp_page_info.num_regions; i++)
       {
            if(disp_page_info.pg_region[i].area_tag != NULL)
                sub_cb_actions.SubCbActionRePosition(disp_page_info.pg_region[i].area_tag, curr_subtitle_area[i].x,curr_subtitle_area[i].y );
        }
    }

    DVB_SUB_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "HandleAppExclusiveArea",
        "Exits"));

}

#ifdef ENABLE_TTML_SUBTITLES
/****************************************************************************
 *
 * Function Name:    RePositionTtmlDisplayRegion ()
 *
 * Description:
 *
 *
 * Parameters:    TAG area_tag  - TTML Display area tag
 *                USHORT x - new x position of the  TTML Display region
 *                USHORT y - new y position of the  TTML Display region
 *
 * Changes:
 *
 * Returns: ststus of reposition opertion. OK means completed successfully.
 *
 ***************************************************************************/
STATUS RePositionTtmlDisplayRegion(TAG area_tag, USHORT x, USHORT y)
{
    STATUS status = OK;

    TTML_SUB_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "RePositionTtmlDisplayRegion",
        "called.  new x,y = %u, %u", x,y));

    if(area_tag != NULL_AREA_TAG)
    {
        /* No need of null checking, Because this function pointer always will have valid address */
        status = sub_cb_actions.SubCbActionRePosition(area_tag, x, y);
        TTML_SUB_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "RePositionTtmlDisplayRegion",
            "SubCbActionRePosition ststus = %d", status));
    }

    TTML_SUB_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "RePositionTtmlDisplayRegion",
        "exit with status: %d", status));

    return (status);
}
/****************************************************************************
 *
 * Function Name:    EraseTtmlDisplayPage ()
 *
 * Description:
 *
 *
 * Parameters:    None
 *
 * Changes:
 *
 * Returns:
 *
 ***************************************************************************/
STATUS EraseTtmlDisplayPage(TAG area_tag)
{
    STATUS status = OK;

    TTML_SUB_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "EraseTtmlDisplayPage",
        "called"));

    if(area_tag != NULL_AREA_TAG)
    {
        /* No need of null checking, Because this function pointer always will have valid address */
        status = sub_cb_actions.SubCbActionRemove(area_tag);
        area_tag = NULL_AREA_TAG;
    }

    TTML_SUB_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "EraseTtmlDisplayPage",
        "exit with status: %d", status));

    return (status);
}

/****************************************************************************
 *
 * Function Name:    GetTTMLRowHeight ()
 *
 * Description:
 *
 *
 *
 * Parameters:    bool isOutlined        - TTMLstring is outlined or not
 *                UBYTE OutlineThickness - TTML outline thickness
 *                USHORT *row_height[OUT] - height of a single row
 *
 * Changes:
 *
 * Returns:       STATUS
 *
 ***************************************************************************/
STATUS GetTTMLRowHeight(bool isOutlined, UBYTE OutlineThickness, uint32_t fontSize, USHORT *row_height)
{
    USHORT subtitle_font_height = 0;
    STATUS status = OK;
    FONT_FORMAT_TRUECOLOUR format_truecolour;

    if( (NULL != row_height) && (f_curr_subtitle_font.flags & TTML_SUBTITLE) )
    {
        format_truecolour.core_font = f_curr_subtitle_font.font;
        format_truecolour.font_style = f_curr_subtitle_font.font_style;
        format_truecolour.line_spacing = 0;
        format_truecolour.point_size = f_curr_subtitle_font.point_size;

        if(true == CLIENT_IsTTMLFontSizeUsed() && fontSize >0)
        {
            format_truecolour.point_size= fontSize;
        }

        format_truecolour.scaling_factor = f_curr_subtitle_font.scaling_factor;
        format_truecolour.justification = JUSTIFY_LEFT;

        if(isOutlined)
        {
            format_truecolour.edgeEffect.type = BORDER;
            format_truecolour.edgeEffect.boarderColor1 = (ULONG)0xFF000000;//color doesn't matter for getting string height.
            format_truecolour.edgeEffect.boarderColor2 = (ULONG)0xFF000000;
            format_truecolour.edgeEffect.boarderThickness_x = OutlineThickness;
            format_truecolour.edgeEffect.boarderThickness_y = OutlineThickness;
            format_truecolour.font_style = FONT_STYLE_BORDERED;
        }
        else
        {
            format_truecolour.edgeEffect.type = EFFECT_NONE;
            format_truecolour.edgeEffect.boarderColor1 = 0;
            format_truecolour.edgeEffect.boarderColor2 = 0;
            format_truecolour.edgeEffect.boarderThickness_x = 0;
            format_truecolour.edgeEffect.boarderThickness_y = 0;
            format_truecolour.font_style = FONT_STYLE_ANY;
        }

        status = sub_cb_actions.SubCbActionGetFontHeight(&subtitle_font_height, (void *)&format_truecolour);
        if(OK != status)
        {
            TTML_SUB_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE, "GetTTMLRowHeight()",
                    "ERROR: sub_cb_actions.SubCbActionGetFontHeight failed."));
        }

        subtitle_font_height += (OutlineThickness * 2);

        TTML_SUB_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "GetTTMLRowHeight()", "font height = %u", subtitle_font_height));
    }
    else
    {
        TTML_SUB_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE, "GetTTMLRowHeight()",
                "ERROR: wrong input or no font set/invalid subtitle flag."));
        status = ERROR;
    }


    *row_height = subtitle_font_height;

    TTML_SUB_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "GetTTMLRowHeight",
        "*row_height = %d", *row_height));

    return (OK);
}

#if 0
/****************************************************************************
 *
 * Function Name:    CalculateRowHeight ()
 *
 * Description:
 *
 *
 *
 * Parameters:    USHORT *row_height
 *
 * Changes:
 *
 * Returns:
 *
 ***************************************************************************/
STATUS CalculateRowHeight(USHORT *row_height)
{
    USHORT subtitle_font_height;

    subtitle_font_height = GetCurrentSubtitleFontHeight();
/* CSCux11477: Font Size correction when used OpenSans Bold TTF Font File
 *(object height can be from 1.25 to 1.5 times of font height)
 */
#ifdef TXT_SUB_FONT_HEIGHT_CORRECTION
    subtitle_font_height = (subtitle_font_height * TXT_SUB_FONT_HEIGHT_CORRECTION) / 100;
#endif
    *row_height = subtitle_font_height;

    TTML_SUB_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "CalculateRowHeight",
        "*row_height = %d", *row_height));

    return (OK);
}
#endif

/****************************************************************************
 *
 * Function Name:    CreateTtmlRegion ()
 *
 * Description:
 *
 *
 *
 * Parameters:    None
 *
 * Changes:
 *
 * Returns:
 *
 ***************************************************************************/
STATUS CreateTtmlRegion(TTML_Page *pDisplayPage, TAG *area_tag, USHORT num_rows)
{
    STATUS status = OK;
    OSDAREA osdarea = {0};
    OSDYUVCOLOUR palette[GC_COLOURS_AVAILABLE];
    OSDRGBCOLOUR rgb_colour[GC_COLOURS_AVAILABLE];
    USHORT num_region_colours = TTML_SUB_NUM_REGION_COLOR;
    USHORT page_y = 0;
    USHORT page_height = 0;
    USHORT page_x = 0;
    USHORT page_width = 0;
    USHORT curr_screen_width = 0;
    USHORT curr_screen_height = 0;
    GraphicObjectV2 subtitle_object = {0};
    USHORT row_height;

    TTML_SUB_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "CreateTtmlRegion",
        "called"));


    /* Set RGB colours for palette */
    /* Emphasis Foreground color. just set to 00000000 */
    rgb_colour[0].r = 0;
    rgb_colour[0].g = 0;
    rgb_colour[0].b = 0;
    rgb_colour[0].transp = 0;

    /* background color. We get ARGB color values for TTML font and background color. rgb_colour array is RGBA. so convert and store */
    rgb_colour[1].r = ((pDisplayPage->BackgroundColor) & 0x00FF0000) >> 16;
    rgb_colour[1].g = ((pDisplayPage->BackgroundColor) & 0x0000FF00) >> 8;
    rgb_colour[1].b = ((pDisplayPage->BackgroundColor) & 0x000000FF);
    rgb_colour[1].transp = ((pDisplayPage->BackgroundColor) & 0xFF000000) >> 24; //TODO: check bg transparency
    /* Foreground color */
    rgb_colour[2].r = ((pDisplayPage->FontColor)  & 0x00FF0000) >> 16;
    rgb_colour[2].g = ((pDisplayPage->FontColor)  & 0x0000FF00) >> 8;
    rgb_colour[2].b = ((pDisplayPage->FontColor)  & 0x000000FF);
    rgb_colour[2].transp = ((pDisplayPage->FontColor) & 0xFF000000) >> 24;

    /* Set palette colours from RGB */
    (void)APIRgb2Yuv (&rgb_colour[0], &palette[0]);
    (void)APIRgb2Yuv (&rgb_colour[1], &palette[1]);
    (void)APIRgb2Yuv (&rgb_colour[2], &palette[2]);

    /* Set transperency */
    palette[0].transp = rgb_colour[0].transp;
    palette[1].transp = rgb_colour[1].transp;
    palette[2].transp = rgb_colour[2].transp;

    /* Set the current colours to be used for text draw */
#ifdef GRAPHICS_DV3_USED
    /* For DV we need ARGB true colour values */
    f_txt_colour_bg = (ULONG)pDisplayPage->BackgroundColor;
    f_txt_colour_fg = (ULONG)pDisplayPage->FontColor;
    f_txt_colour_emphasis_bg = (ULONG)pDisplayPage->BackgroundColor;
    f_txt_colour_emphasis_fg = (ULONG)pDisplayPage->BackgroundColor;
#else /* !GRAPHICS_DV3_USED */
    /* For non-DV we need palette index for colours */
    f_txt_colour_bg = TTML_SUB_COLOR_BACKGROUND;
    f_txt_colour_fg = TTML_SUB_COLOR_FOREGROUND;
    f_txt_colour_emphasis_bg = TTML_SUB_EMPHASIS_BACKGROUND;
    f_txt_colour_emphasis_fg = TTML_SUB_EMPHASIS_FOREGROUND;
#endif /* GRAPHICS_DV3_USED */

    GetSubtitleScreenDimension(&curr_screen_width, &curr_screen_height);

    if(pDisplayPage->isDefaultRegion)
    {
        GetTTMLRowHeight(pDisplayPage->isOutlined, pDisplayPage->OutlineThickness, pDisplayPage->fontSize, &row_height);

        page_height = (row_height * num_rows) + (GC_LINE_SPACING * num_rows);
        page_y = (curr_screen_height - ((curr_screen_height * TTML_SUB_REGION_BOTTOM_MARGIN_PERCENTAGE) + page_height));

        page_x = curr_screen_width * TTML_SUB_REGION_LEFT_MARGIN_PERCENTAGE;
        page_width = curr_screen_width - (curr_screen_width * TTML_SUB_REGION_LEFT_MARGIN_PERCENTAGE) - (curr_screen_width * TTML_SUB_REGION_RIGHT_MARGIN_PERCENTAGE);

        /* Fill the origin and extend info in pDisplayPage. */
        pDisplayPage->regionWidth = page_width;
        pDisplayPage->regionHeight = page_height;

        /* Fill the x and y in the pDisplayPage. */
        pDisplayPage->originX = page_x;
        pDisplayPage->originY = page_y;
    }
    else
    {
        page_y = pDisplayPage->originY ;
        page_height = pDisplayPage->regionHeight;
        page_x = pDisplayPage->originX ;
        page_width = pDisplayPage->regionWidth;
    }

    osdarea.x_start = page_x;
    osdarea.y_start = page_y;
    osdarea.width = page_width;
    osdarea.height = page_height;

    osdarea.c4_16 = SIXTEEN_COLOURS;
    osdarea.palette = &palette[0];

    memset(&subtitle_object, 0 , sizeof(subtitle_object));
    subtitle_object.type = SUBTITLE;
    subtitle_object.data.st.display_height = curr_screen_height;
    subtitle_object.data.st.display_width = curr_screen_width;
    subtitle_object.data.st.num_colours = num_region_colours;
    subtitle_object.data.st.palette = &palette[0];
    subtitle_object.data.st.x = osdarea.x_start;
    subtitle_object.data.st.y = osdarea.y_start;
    subtitle_object.data.st.width = osdarea.width;
    subtitle_object.data.st.height = osdarea.height;

    TTML_SUB_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "CreateTtmlRegion",
        "TTML Region (%d, %d, %d, %d) Screen Dimension (%d, %d)",
            osdarea.x_start, osdarea.y_start, osdarea.width, osdarea.height,
            curr_screen_width, curr_screen_height));

    /* No need of null checking, Because this function pointer always will have valid address */
    status = sub_cb_actions.SubCbActionCreate(&osdarea, area_tag, num_region_colours, SUBTITLE, &subtitle_object);
    TTML_SUB_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "CreateTtmlRegion",
        "After sub_cb_actions.SubCbActionCreate() status = %d", status));

    if (status != OK)
    {
        *area_tag = NULL;
    }
    else
    {
        /* No need of null checking, Because this function pointer always will have valid address */
        status = sub_cb_actions.SubCbActionClear(*area_tag,0);
    }

    TTML_SUB_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "CreateTtmlRegion",
        "exit with status: %d", status));

    return (status);
}

STATUS CreateTtmlImageRegion(TTML_Page *pDisplayPage, TAG *area_tag)
{
    STATUS status = OK;
    OSDAREA osdarea = {0};
    USHORT page_x = 0;
    USHORT page_y = 0;
    USHORT page_width = 0;
    USHORT page_height = 0;
    USHORT curr_screen_width = 0;
    USHORT curr_screen_height = 0;
    USHORT safeBottomMargin = 0;
    GraphicObjectV2 subtitle_object = {0};

    TTML_SUB_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "CreateTtmlImageRegion","called"));
    /*TODO: We have to consider the actual input resolution of the subtile for which this subtile image prepared.
        , not the screen Domensions
    */
    GetSubtitleScreenDimension(&curr_screen_width, &curr_screen_height);

    page_width = pDisplayPage->regionWidth;
    page_height = pDisplayPage->regionHeight;
    /* if the image dimension is bigger than screen resolution, then
    try to show the full image instead of cropping */
    if(page_width > curr_screen_width)
    {
        page_width = curr_screen_width;
    }
    if(page_height > curr_screen_height)
    {
        page_height = curr_screen_height;
    }
    if(pDisplayPage->isDefaultRegion)
    {   /* Horzantally center aligned */
        page_x = (curr_screen_width - page_width) / 2;
        /* Vertically botom safe margin aligned */
        safeBottomMargin = (curr_screen_height * TTML_SUB_REGION_BOTTOM_MARGIN_PERCENTAGE);
        if(curr_screen_height > (page_height + safeBottomMargin))
        {
            page_y = curr_screen_height - (page_height + safeBottomMargin);
        }
        else/* vertically top aligned*/
        {
            page_y = 0;
        }

        /* Fill the region coordinates in pDisplayPage, so that it can be later used for repositioning use cases. */
        pDisplayPage->originX = page_x;
        pDisplayPage->originY = page_y;
        pDisplayPage->regionHeight = page_height;
        pDisplayPage->regionWidth = page_width;
    }
    else
    {
        page_y = pDisplayPage->originY;
        page_x = pDisplayPage->originX;
    }

    osdarea.x_start = page_x;
    osdarea.y_start = page_y;
    osdarea.width = page_width;
    osdarea.height = page_height;

    memset(&subtitle_object, 0 , sizeof(subtitle_object));
    subtitle_object.type = SUBTITLE;
    subtitle_object.data.st.display_height = curr_screen_height;
    subtitle_object.data.st.display_width = curr_screen_width;
    subtitle_object.data.st.x = osdarea.x_start;
    subtitle_object.data.st.y = osdarea.y_start;
    subtitle_object.data.st.width = osdarea.width;
    subtitle_object.data.st.height = osdarea.height;

    TTML_SUB_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "CreateTtmlImageRegion","TTML Image Region (%d, %d, %d, %d) Screen Dimension (%d, %d)",
            osdarea.x_start, osdarea.y_start, osdarea.width, osdarea.height, curr_screen_width, curr_screen_height));

    /* No need of null checking, Because this function pointer always will have valid address */
    status = sub_cb_actions.SubCbActionCreate(&osdarea, area_tag, 0, SUBTITLE, &subtitle_object);
    TTML_SUB_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "CreateTtmlImageRegion", "After sub_cb_actions.SubCbActionCreate() status = %d", status));

    if (status != OK)
    {
        *area_tag = NULL;
    }
    else
    {
        /* No need of null checking, Because this function pointer always will have valid address */
        status = sub_cb_actions.SubCbActionClear(*area_tag,0);
    }
    TTML_SUB_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "CreateTtmlImageRegion",
        "exit with status: %d", status));
    return (status);
}
/********************************************************************************************
 *
 * Function Name : ConvertUTF8StringArrayToUnicode
 *
 * Description   : Converts a UTF-8 string byte array into unicode string.
 *
 * Parameters    : char* UTF8String IN:  UTF-8 String array.
 *               : USHORT UTF8StringLen IN: Length of the byte array.
 *               : USHORT *unicodeString OUT: Unicode string.
 *               : USHORT *unicodeStringLen OUT: Length of the converted unicode string
 *
 * Changes       :
 *
 * Returns       : Status of operation
 *
 ******************************************************************************************/
static STATUS ConvertUTF8StringArrayToUnicode(unsigned char *UTF8String, USHORT UTF8StringLen, USHORT *unicodeString, USHORT *unicodeStringLen)
{
    USHORT character = 0;
    STATUS status = NOT_OK;


    if((UTF8String == NULL) || (UTF8StringLen == 0) || (unicodeStringLen == NULL))
    {
        return status;
    }
    *unicodeStringLen = 0;
    status = OK;
    while( UTF8StringLen != 0 )
    {
        character = 0;
        if ( ( UTF8String[0] & (~ONE_OCTET_MASK) ) == ONE_OCTET_BASE )
        {
            /* One byte */
            character = (USHORT)((*UTF8String++) & ONE_OCTET_MASK );
            UTF8StringLen--;
        } else {
            if ( ( UTF8String[0] & (~TWO_OCTET_MASK) ) == TWO_OCTET_BASE )
            {
                /* Two byte encoding  */
                if ( UTF8StringLen < 2 )
                {
                    status = NOT_OK;
                    break;
                }
                if ( ( UTF8String[1] & (~CONTINUING_OCTET_MASK) ) != CONTINUING_OCTET_BASE )
                {
                    UTF8String += 2; /* Skip this invalid character */
                    UTF8StringLen -= 2;
                    (*unicodeStringLen)++;
                    *unicodeString++ = CHAR_INVALID_REPLACEMENT;
                    continue;
                }

                character = (USHORT)(((*UTF8String++) & TWO_OCTET_MASK ) << 6 );
                character|= (USHORT)(((*UTF8String++) & CONTINUING_OCTET_MASK ));
                UTF8StringLen-=2;

            } else {
                if ( ( UTF8String[0] & (~THREE_OCTET_MASK) ) == THREE_OCTET_BASE )
                {
                    /* Three byte encoding  */
                    if ( UTF8StringLen < 3 )
                    {
                        status = NOT_OK;
                        break;
                    }
                    if (( ( UTF8String[2] & (~CONTINUING_OCTET_MASK) ) != CONTINUING_OCTET_BASE ) || ( ( UTF8String[1] & (~CONTINUING_OCTET_MASK) ) != CONTINUING_OCTET_BASE ))
                    {
                        UTF8StringLen -= 3; /* Skip invalid character */
                        UTF8String += 3;
                        (*unicodeStringLen)++;
                        *unicodeString++ = CHAR_INVALID_REPLACEMENT;
                        continue;
                    }

                    character = (USHORT)(((*UTF8String++) & THREE_OCTET_MASK ) << 12 );
                    character|= (USHORT)(((*UTF8String++) & CONTINUING_OCTET_MASK ) << 6 );
                    character|= (USHORT)(((*UTF8String++) & CONTINUING_OCTET_MASK ));
                    UTF8StringLen-=3;

                    if(character == 0xFEFF)
                    {
                        /* Found ByteOrderMark (BOM) for this UTF-8 String.
                           Skipping this to avoid any failure in finding character glyph.
                         */
                        continue;
                    }

                } else {
                    /* Illegal encoding */
                    status = NOT_OK;
                    break;
                }
            }
        }
        /* Got a new character */
        (*unicodeStringLen)++;
        if(unicodeString != NULL)
        {
            *unicodeString++ = character;
        }
    }
    if(unicodeString != NULL)
    {
        *unicodeString++ = '\0';
    }
    return status;
}

/* returns the endianess of the system */
static bool is_big_endian(void)
{
    unsigned char  *val_8;
    unsigned short  val_16 = 0xFF00;
    bool big_endian = FALSE;

    val_8 = (unsigned char  *)&val_16;

    if (*val_8 == 0xFF)
    {
        SUB_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"is_big_endian", "System is BIG Endian"));
        big_endian = TRUE;
    }
    else
    {
        SUB_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"is_big_endian", "System is Little Endian"));
        big_endian = FALSE;
    }

    return big_endian;
}

/********************************************************************************************
 *
 * Function Name : PrepareUnicodeSubBufferFromUTF8String
 *
 * Description   : Converts a UTF-8 string byte array into unicode string and store it in f_sub_line_buffer.
 *
 * Parameters    : char* UTF8SubString IN:  UTF-8 String array.
 *               : USHORT UTF8SubStringLen IN: Length of the byte array.
 *               : UBYTE *unicodeString OUT: Unicode string.
 *
 * Changes       :
 *
 * Returns       : Status of operation
 *
 ******************************************************************************************/
static STATUS PrepareUnicodeSubBufferFromUTF8String(unsigned char *UTF8SubString, USHORT UTF8SubStringLen)
{
    STATUS status = NOT_OK;
    UBYTE  *local_string;
    USHORT unicode_string[GC_SUB_OB_BUFFER_SIZE/2] = {0};
    USHORT unicode_string_size = 0;
    USHORT i = 0;

    /*
    ** First character is for the charset prefix.
    ** This will be modified based on the language
    */
    f_sub_line_buffer[0] = DVB_UNICODE_PRE;

    if(UTF8SubStringLen < (sizeof(unicode_string)) )
    {
        status = ConvertUTF8StringArrayToUnicode(UTF8SubString, UTF8SubStringLen, unicode_string, &unicode_string_size);
        if((status == OK) && (unicode_string_size < (sizeof(unicode_string)) ) )
        {
            local_string = f_sub_line_buffer + 1;
            (void)memset (local_string, 0x00, (sizeof(f_sub_line_buffer) - 1));

            if(!is_big_endian())
            {
                /* In little endian systems, swap the bytes before copying from short array to byte array */
                for(i = 0; i < unicode_string_size; i++)
                {
                    unicode_string[i] = ((unicode_string[i] & 0xFF) << 8) | ((unicode_string[i] >> 8) & 0xFF);
                }
            }

            memcpy((char*)local_string, (char*)unicode_string, (size_t)unicode_string_size * sizeof(USHORT));
            local_string[(unicode_string_size *sizeof(USHORT))] = '\0'; //NULL terminate the character buffer
        }
        else
        {
            TTML_SUB_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE, "PrepareUnicodeSubBufferFromUTF8String",
                "ERROR: UTF-8 to unicode conversion failed. status = %d, unicode_string_size = %d. Setting Status to NOT_OK.", status, unicode_string_size));
            status = NOT_OK;
        }
    }
    else
    {
        TTML_SUB_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE, "PrepareUnicodeSubBufferFromUTF8String",
                "ERROR: UTF8SubString is too big. Cant proceed!!!. UTF8SubStringLen = %d ", UTF8SubStringLen));
    }

    return status;
}

/****************************************************************************
 *
 * Function Name : GetSubStringWidth()
 *
 * Description   : Calculates the width of a given UTF-8 subtitle string
 *
 *
 *
 * Parameters    : char* UTF8SubString IN:  UTF-8 String array.
 *               : USHORT UTF8SubStringLen IN: Length of the byte array.
 *               : USHORT *sub_string_width: width of this string calculated by graphics.
 *
 * Changes:
 *
 * Returns       : Status of operation
 *
 ***************************************************************************/
STATUS GetSubStringWidth(unsigned char *UTF8SubString, USHORT UTF8SubStringLen, uint32_t fontSize, bool isOutlined, UBYTE OutlineThickness, USHORT* sub_string_width)
{
    STATUS status = OK;
    #ifdef GRAPHICS_DV3_USED
    FONT_FORMAT_TRUECOLOUR format_truecolour;
#else /* !GRAPHICS_DV3_USED */
    TEXTFORMAT format;
#endif /* GRAPHICS_DV3_USED */

    if( (NULL != UTF8SubString) && (f_curr_subtitle_font.flags & TTML_SUBTITLE) )
    {
        format_truecolour.core_font = f_curr_subtitle_font.font;
        format_truecolour.font_style = f_curr_subtitle_font.font_style;
        format_truecolour.line_spacing = 0;
        format_truecolour.point_size = f_curr_subtitle_font.point_size;

        if(true == CLIENT_IsTTMLFontSizeUsed() && fontSize >0)
        {
            format_truecolour.point_size= fontSize;
        }

        format_truecolour.scaling_factor = f_curr_subtitle_font.scaling_factor;

        if(isOutlined)
        {
            format_truecolour.edgeEffect.type = BORDER;
            format_truecolour.edgeEffect.boarderColor1 = (ULONG)0xFF000000;//color doesn't matter for getting string width.
            format_truecolour.edgeEffect.boarderColor2 = (ULONG)0xFF000000;
            format_truecolour.edgeEffect.boarderThickness_x = OutlineThickness;
            format_truecolour.edgeEffect.boarderThickness_y = OutlineThickness;
            format_truecolour.font_style = FONT_STYLE_BORDERED;
        }
        else
        {
            format_truecolour.edgeEffect.type = EFFECT_NONE;
            format_truecolour.edgeEffect.boarderColor1 = 0;
            format_truecolour.edgeEffect.boarderColor2 = 0;
            format_truecolour.edgeEffect.boarderThickness_x = 0;
            format_truecolour.edgeEffect.boarderThickness_y = 0;
            format_truecolour.font_style = FONT_STYLE_ANY;
        }

        status = PrepareUnicodeSubBufferFromUTF8String(UTF8SubString, UTF8SubStringLen);
        if(OK == status)
        {
            status = sub_cb_actions.SubCbActionGetStringWidth(sub_string_width, f_sub_line_buffer, (void *)&format_truecolour);
            if(OK != status)
            {
                TTML_SUB_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE, "GetSubStringWidth()",
                    "ERROR: sub_cb_actions.SubCbActionGetStringWidth failed."));
            }
            TTML_SUB_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "GetSubStringWidth()", "string_width = %u", *sub_string_width));
        }
        else
        {
            TTML_SUB_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE, "GetSubStringWidth()",
                "ERROR: UTF-8 to unicode conversion failed, so PrepareUnicodeSubBufferFromUTF8String() faled."));
        }
    }
    else
    {
        TTML_SUB_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE, "GetSubStringWidth()",
                "ERROR: wrong input or no font set/Invalid subtitle flag."));

        status = ERROR;
        *sub_string_width = 0;
    }


    TTML_SUB_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "GetSubStringWidth()", "exit with status: %d", status));
    return status;
}

/****************************************************************************
 *
 * Function Name:    DrawTtmlRows ()
 *
 * Description:
 *
 *
 *
 * Parameters:       UBYTE ttxt_pkt_no;
 *
 * Changes:
 *
 * Returns:          Drawing Status
 *
 ***************************************************************************/
STATUS DrawTtmlRows(TAG area_tag, TTML_Page *pDisplayPage, USHORT row_no)
{
    STATUS status = OK;
    USHORT row_x;
    USHORT row_y;
    USHORT row_width;
    USHORT row_height;
#ifdef GRAPHICS_DV3_USED
    FONT_FORMAT_TRUECOLOUR format_truecolour;
#else /* !GRAPHICS_DV3_USED */
    TEXTFORMAT format;
#endif /* GRAPHICS_DV3_USED */

    TTML_SUB_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "DrawTtmlRows", "called"));

    /* Set the current colours to be used for text draw */
#ifdef GRAPHICS_DV3_USED
    /* For DV we need ARGB true colour values */
    f_txt_colour_bg = (ULONG)pDisplayPage->BackgroundColor;
    f_txt_colour_fg = (ULONG)pDisplayPage->FontColor;
    f_txt_colour_emphasis_bg = (ULONG)pDisplayPage->BackgroundColor;
    f_txt_colour_emphasis_fg = (ULONG)pDisplayPage->BackgroundColor;
#else /* !GRAPHICS_DV3_USED */
    /* For non-DV we need palette index for colours. Palete is specified in CreateTtmlRegion */
    f_txt_colour_bg = TTML_SUB_COLOR_BACKGROUND;
    f_txt_colour_fg = TTML_SUB_COLOR_FOREGROUND;
    f_txt_colour_emphasis_bg = TTML_SUB_EMPHASIS_BACKGROUND;
    f_txt_colour_emphasis_fg = TTML_SUB_EMPHASIS_FOREGROUND;
#endif /* GRAPHICS_DV3_USED */

    row_x = pDisplayPage->StringXpos;
    row_y = pDisplayPage->RowStartYpos;
    row_width = pDisplayPage->StringWidth;
    row_height = pDisplayPage->StringHeight;

    TTML_SUB_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "DrawTtmlRows",
                "row_x = %d, row_y = %d, row_width = %d, row_height = %d",
                    row_x, row_y, row_width, row_height));

    status = PrepareUnicodeSubBufferFromUTF8String(pDisplayPage->subtString, pDisplayPage->subtStringSize);
    if(status == OK)
    {
        if (f_curr_subtitle_font.flags & TTML_SUBTITLE)
        {
            TTML_SUB_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "DrawTtmlRows",
                "TTML Lang: [%c%c%c] String [%s]",
                    f_curr_subtitle_font.language->lang[0],
                    f_curr_subtitle_font.language->lang[1],
                    f_curr_subtitle_font.language->lang[2],
                    f_sub_line_buffer));
#ifdef GRAPHICS_DV3_USED
            format_truecolour.core_font = f_curr_subtitle_font.font;
            format_truecolour.bg_colour = f_txt_colour_bg;
            format_truecolour.fg_colour = f_txt_colour_fg;
            format_truecolour.emphasis_bg = f_txt_colour_emphasis_bg;
            format_truecolour.emphasis_fg = f_txt_colour_emphasis_fg;
            format_truecolour.font_style = f_curr_subtitle_font.font_style;
            format_truecolour.justification = JFY_LEFT; /* Always use this, since x,y positions already set according to alignment. */
            format_truecolour.line_spacing = 0;
            format_truecolour.point_size = f_curr_subtitle_font.point_size;

            if(true == CLIENT_IsTTMLFontSizeUsed() && pDisplayPage->fontSize > 0)
            {
                format_truecolour.point_size= pDisplayPage->fontSize;
            }
            format_truecolour.scaling_factor = f_curr_subtitle_font.scaling_factor;

           if(pDisplayPage->isOutlined)
           {
               format_truecolour.edgeEffect.type = BORDER;
               format_truecolour.edgeEffect.boarderColor1 = (ULONG)pDisplayPage->OutlineColor;
               format_truecolour.edgeEffect.boarderColor2 = (ULONG)pDisplayPage->OutlineColor;
               format_truecolour.edgeEffect.boarderThickness_x = pDisplayPage->OutlineThickness;
               format_truecolour.edgeEffect.boarderThickness_y = pDisplayPage->OutlineThickness;
               format_truecolour.font_style = FONT_STYLE_BORDERED;
           }
           else
           {
               format_truecolour.edgeEffect.type = EFFECT_NONE;
               format_truecolour.edgeEffect.boarderColor1 = 0;
               format_truecolour.edgeEffect.boarderColor2 = 0;
               format_truecolour.edgeEffect.boarderThickness_x = 0;
               format_truecolour.edgeEffect.boarderThickness_y = 0;
               format_truecolour.font_style = FONT_STYLE_ANY;
           }

            status = GuiDrawTextTrueColor( area_tag,
                                       row_x,
                                       row_y,
                                       row_width,
                                       row_height,
                                       f_sub_line_buffer,
                                       &format_truecolour);
#else /* !GRAPHICS_DV3_USED */
            format.colour_bg = (UBYTE)f_txt_colour_bg;
            format.colour_fg = (UBYTE)f_txt_colour_fg;
            format.emphasis_bg = (UBYTE)f_txt_colour_emphasis_bg;
            format.emphasis_fg = (UBYTE)f_txt_colour_emphasis_fg;
            format.font = f_curr_subtitle_font.font->font_ptr.bm_font;
            format.line_spacing = GC_LINE_SPACING;
            format.text_size = f_curr_subtitle_font.scaling_factor;
            format_truecolour.justification = JFY_LEFT; /* Always use this, since x,y positions already set according to alignment. */

            status = GuiDrawText( area_tag,
                              row_x,
                              row_y,
                              row_width,
                              row_height,
                              f_sub_line_buffer,
                              &format);
#endif /* GRAPHICS_DV3_USED */
            if(status == OK)
            {
                /* No need of null checking, Because this function pointer always will have valid address */
                /* Here second argu is the dummy param just to match the protype */
                status = sub_cb_actions.SubCbActionDisplay(area_tag, NULL);
            }
            else
            {
                TTML_SUB_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE, "DrawTtmlRows",
                        "ERROR: Text drawing failed with status = %d", status));
            }
        }
        else
        {
            TTML_SUB_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE, "DrawTtmlRows",
                "ERROR: Invalid subtitle flag: 0x%X for TTML subtitles.", f_curr_subtitle_font.flags));
            status = EST_FONT_NOT_SET;
        }
    }
    else
    {
        TTML_SUB_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE, "DrawTtmlRows",
                "ERROR: UTF-8 to unicode conversion failed, so PrepareUnicodeSubBufferFromUTF8String() faled."));
    }

    TTML_SUB_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "DrawTtmlRows", "exit with status: %d", status));

    return (status);
}
 STATUS ReadDimensionFromImageHeader(uint8_t *imageData, uint32_t imageDataLength, uint16_t *aWidth, uint16_t *aHeight)
{
    STATUS status = OK;

    TTML_SUB_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "ReadDimensionFromImageHeader", "called"));
    status = sub_cb_actions.SubCbActionReadDimensionFromImageHeader(imageData, imageDataLength, aWidth, aHeight);
    TTML_SUB_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "ReadDimensionFromImageHeader", "exit with status: %d", status));

    return (status);
}

STATUS DisplayTtmlImage(TAG *area_tag,
                                uint8_t *imageData,
                                uint32_t imageDataSize,
                                uint32_t bg_colour)
{
    STATUS status = sub_cb_actions.SubCbActionDrawImage(area_tag, 0, 0, imageData, (ULONG)imageDataSize);
    TTML_SUB_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"DisplayTtmlImage", "SubCbActionDrawImage return status = %d", status));
    if(status == NOT_OK)
    {
        status = sub_cb_actions.SubCbActionFillColour(area_tag, (ULONG)bg_colour);
        TTML_SUB_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE,"DisplayTtmlImage", "SubCbActionFillColour(image decode failed, so dispaly bgcolor) return status = %d, bg_colour = 0X%X", status, bg_colour));
    }
    if(status == OK)/*if any of the image decode or fill bg is scuccesfull then only it make sence to display*/
    {
        status = sub_cb_actions.SubCbActionDisplay(area_tag, NULL);
        TTML_SUB_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"DisplayTtmlImage", "SubCbActionDisplay return status = %d", status));
    }
    return status;
}

#endif


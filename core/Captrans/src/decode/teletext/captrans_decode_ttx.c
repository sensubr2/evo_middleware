/*
    Copyright (c) NDS Limited 2005

    P R O P R I E T A R Y  & C O N F I D E N T I A L

    The copyright of this code and related documentation together with
    any other associated intellectual property rights are vested in
    NDS Limited and may not be used except in accordance with the terms
    of the licence that you have entered into with NDS Limited.
    Use of this material without an express licence from NDS Limited
    shall be an infringement of copyright and any other intellectual
    property rights that may be incorporated with this material.
*/


#include "systemobject.h"
#include "systemobject_tti.h"
#include "systemlang.h"
#include "captrans_private_common.h"
#include "captrans_decode_ttx.h"
#include "captrans_output.h"
#include "captrans_utils.h"

#define CAPTRANS_DECODE_TTX_COLUMNS 40U
#define CAPTRANS_DECODE_TTX_COLUMNS_ROW0 32U
#define CAPTRANS_DECODE_TTX_ROWS 25U
#define CAPTRANS_DECODE_TTX_CHAR_WIDTH 10U
#define CAPTRANS_DECODE_TTX_CHAR_HEIGHT 12U

#define CAPTRANS_DECODE_TTX_NUM_COLOURS 32U

#define DEFAULT_ROW_COLOR     7U   /*  white foreground  */
#define DEFAULT_BACK_COLOR    0U   /*  black background  */

#define  TTX_BASE_HEADER0   0U
#define  TTX_BASE_ROW26     25U
#define  TTX_BASE_ROW28     (TTX_BASE_ROW26+16U)  /* 16 X/26 packets        */
#define  TTX_BASE_MAX       (TTX_BASE_ROW28+1U)   /* only the X/28/0 packet */

#define TTX_FLAG_VISIBLE       (1U)  /* cell is visible                     */
#define TTX_FLAG_MARK          (2U)  /* character code + mark index         */
#define TTX_FLAG_NO_NATIONAL   (4U)  /* ignore national preferences         */
#define TTX_FLAG_DOUBLE_HEIGHT (8U)  /* double-height character             */

#define  TTX_PAGE_PACKET(d,n)  ((d)->bytes + ((n)*CAPTRANS_DECODE_TTX_COLUMNS))
#define  TTX_PAGE_BYTE(d,n,o)  (TTX_PAGE_PACKET((d),(n)) + ((o)-6U))

/* the different kinds of G0 character sets
 */
#define CAPTRANS_DECODE_TTX_G0_LATIN        0U
#define CAPTRANS_DECODE_TTX_G0_CYRILLIC_1   1U
#define CAPTRANS_DECODE_TTX_G0_CYRILLIC_2   2U
#define CAPTRANS_DECODE_TTX_G0_CYRILLIC_3   3U
#define CAPTRANS_DECODE_TTX_G0_GREEK        4U
#define CAPTRANS_DECODE_TTX_G0_ARABIC       5U
#define CAPTRANS_DECODE_TTX_G0_HEBREW       6U

/* the different kinds of G2 character sets
 */
#define CAPTRANS_DECODE_TTX_G2_LATIN        0U
#define CAPTRANS_DECODE_TTX_G2_CYRILLIC     1U
#define CAPTRANS_DECODE_TTX_G2_GREEK        2U
#define CAPTRANS_DECODE_TTX_G2_ARABIC       3U

/* the possible national preferences for G0 character sets
 */
#define CAPTRANS_DECODE_TTX_LANG_DEFAULT    0U  /* same as ENGLISH most of the time */
#define CAPTRANS_DECODE_TTX_LANG_GERMAN     1U
#define CAPTRANS_DECODE_TTX_LANG_SWEDISH    2U
#define CAPTRANS_DECODE_TTX_LANG_ITALIAN    3U
#define CAPTRANS_DECODE_TTX_LANG_FRENCH     4U
#define CAPTRANS_DECODE_TTX_LANG_PORTUGUESE 5U
#define CAPTRANS_DECODE_TTX_LANG_CZECH      6U
#define CAPTRANS_DECODE_TTX_LANG_POLISH     7U
#define CAPTRANS_DECODE_TTX_LANG_TURKISH    8U
#define CAPTRANS_DECODE_TTX_LANG_SERBIAN    9U
#define CAPTRANS_DECODE_TTX_LANG_RUMANIAN   10U
#define CAPTRANS_DECODE_TTX_LANG_ESTONIAN   11U
#define CAPTRANS_DECODE_TTX_LANG_LETTISH    12U
#define CAPTRANS_DECODE_TTX_LANG_MAX        13U

 /* the following are stored in each cell to record which character set
 * of the current charset designation to use
 */
#define CAPTRANS_DECODE_TTX_CSET_G0         0U  /* primary G0 set, with or without national preferences   */
#define CAPTRANS_DECODE_TTX_CSET_G0_ALT     1U  /* alternate G0 set, with or without national preferences */
#define CAPTRANS_DECODE_TTX_CSET_G1         2U  /* mosaics set */
#define CAPTRANS_DECODE_TTX_CSET_G2         3U  /* G2 set */
#define CAPTRANS_DECODE_TTX_CSET_G3         4U  /* line drawing / smooth mosaics set */

typedef struct CAPTRANS_DECODE_TTX_CSetMatch_tag
{
    uint8_t     value;
    uint8_t     g0;
    uint8_t     g2;
    uint8_t     national;
} CAPTRANS_DECODE_TTX_CSetMatch;

typedef struct CAPTRANS_DECODE_TTX_Charset_tag
{
    uint8_t     first_g0;
    uint8_t     first_lang;
    uint8_t     first_g2;
    uint8_t     second_g0;
    uint8_t     second_lang;
} CAPTRANS_DECODE_TTX_Charset;

/* the following is used to store information about each displayable
 * cell of the Teletext grid
 */
typedef struct CAPTRANS_DECODE_TTX_PageCell_tag
{
    uint8_t     code;
    uint8_t     flags;
    uint8_t     cset;
    uint8_t     back;
    uint8_t     fore;

} CAPTRANS_DECODE_TTX_PageCell;

typedef struct CAPPRES_TTX_PageData_tag
{
    uint32_t              bitflags[ (TTX_BASE_MAX+31U)/32U ];
    uint8_t               bytes   [ TTX_BASE_MAX*CAPTRANS_DECODE_TTX_COLUMNS ];
    CAPTRANS_DECODE_TTX_Charset   cset;
} CAPTRANS_DECODE_TTX_PageData;


typedef struct CAPTRANS_DECODE_TTX_Decoder_tag
{
    CAPTRANS_OUTPUT_Handle          output_handle;
    CAPTRANS_CONTROL_Handle         control_handle;
    CAPTRANS_DECODE_PostCue_func    post_cue;
    CAPTRANS_OUTPUT_FontHandle      font_handle;
    CAPTRANS_OUTPUT_FontHandle      font_double_handle;
    CAPTRANS_OUTPUT_StyleHandle     style_handle;
    CAPTRANS_OUTPUT_StyleHandle     style_handle_cache[2U][CAPTRANS_DECODE_TTX_NUM_COLOURS][CAPTRANS_DECODE_TTX_NUM_COLOURS];
    bool                            style_handle_cache_styles[2U];
    bool                            style_handle_cache_foregrounds[CAPTRANS_DECODE_TTX_NUM_COLOURS];
    uint8_t                         mag_number;
    uint8_t                         page_number;
    ClockValue                      last_pts;
    ClockValue                      pts;
    uint32_t                        open_cue_count;
    CAPTRANS_OUTPUT_CueHandle       open_cue_handle[CAPTRANS_DECODE_TTX_COLUMNS*CAPTRANS_DECODE_TTX_ROWS]; /* This is larger than we could possibly need */
    CAPTRANS_DECODE_TTX_PageData    page[1U];
    CAPTRANS_DECODE_TTX_PageCell    cells[CAPTRANS_DECODE_TTX_COLUMNS*CAPTRANS_DECODE_TTX_ROWS];
    bool                            in_page;
    bool                            serialTransmissionMode;
    uint8_t                         default_row_color;
    uint8_t                         default_back_color;
    CAPTRANS_OUTPUT_RegionHandle    default_region_handle;
} CAPTRANS_DECODE_TTX_Decoder;

/* this corresponds to table 32 in the specification
 * note that table 33 is identical, except that the "g2" value is ignored
 */
 static const CAPTRANS_DECODE_TTX_CSetMatch captrans_decode_ttx_cset_matches[] =
 {
    { 0x00U, CAPTRANS_DECODE_TTX_G0_LATIN,      CAPTRANS_DECODE_TTX_G2_LATIN,    CAPTRANS_DECODE_TTX_LANG_DEFAULT    },  /* ENGLISH */
    { 0x01U, CAPTRANS_DECODE_TTX_G0_LATIN,      CAPTRANS_DECODE_TTX_G2_LATIN,    CAPTRANS_DECODE_TTX_LANG_GERMAN     },
    { 0x02U, CAPTRANS_DECODE_TTX_G0_LATIN,      CAPTRANS_DECODE_TTX_G2_LATIN,    CAPTRANS_DECODE_TTX_LANG_SWEDISH    },
    { 0x03U, CAPTRANS_DECODE_TTX_G0_LATIN,      CAPTRANS_DECODE_TTX_G2_LATIN,    CAPTRANS_DECODE_TTX_LANG_ITALIAN    },
    { 0x04U, CAPTRANS_DECODE_TTX_G0_LATIN,      CAPTRANS_DECODE_TTX_G2_LATIN,    CAPTRANS_DECODE_TTX_LANG_FRENCH     },
    { 0x05U, CAPTRANS_DECODE_TTX_G0_LATIN,      CAPTRANS_DECODE_TTX_G2_LATIN,    CAPTRANS_DECODE_TTX_LANG_PORTUGUESE },
    { 0x06U, CAPTRANS_DECODE_TTX_G0_LATIN,      CAPTRANS_DECODE_TTX_G2_LATIN,    CAPTRANS_DECODE_TTX_LANG_CZECH      },

    { 0x08U, CAPTRANS_DECODE_TTX_G0_LATIN,      CAPTRANS_DECODE_TTX_G2_LATIN,    CAPTRANS_DECODE_TTX_LANG_POLISH     },
    { 0x09U, CAPTRANS_DECODE_TTX_G0_LATIN,      CAPTRANS_DECODE_TTX_G2_LATIN,    CAPTRANS_DECODE_TTX_LANG_GERMAN     },
    { 0x0AU, CAPTRANS_DECODE_TTX_G0_LATIN,      CAPTRANS_DECODE_TTX_G2_LATIN,    CAPTRANS_DECODE_TTX_LANG_SWEDISH    },
    { 0x0BU, CAPTRANS_DECODE_TTX_G0_LATIN,      CAPTRANS_DECODE_TTX_G2_LATIN,    CAPTRANS_DECODE_TTX_LANG_ITALIAN    },
    { 0x0CU, CAPTRANS_DECODE_TTX_G0_LATIN,      CAPTRANS_DECODE_TTX_G2_LATIN,    CAPTRANS_DECODE_TTX_LANG_FRENCH     },
    { 0x0EU, CAPTRANS_DECODE_TTX_G0_LATIN,      CAPTRANS_DECODE_TTX_G2_LATIN,    CAPTRANS_DECODE_TTX_LANG_CZECH      },

    { 0x10U, CAPTRANS_DECODE_TTX_G0_LATIN,      CAPTRANS_DECODE_TTX_G2_LATIN,    CAPTRANS_DECODE_TTX_LANG_DEFAULT    }, /* ENGLISH */
    { 0x11U, CAPTRANS_DECODE_TTX_G0_LATIN,      CAPTRANS_DECODE_TTX_G2_LATIN,    CAPTRANS_DECODE_TTX_LANG_GERMAN     },
    { 0x12U, CAPTRANS_DECODE_TTX_G0_LATIN,      CAPTRANS_DECODE_TTX_G2_LATIN,    CAPTRANS_DECODE_TTX_LANG_SWEDISH    },
    { 0x13U, CAPTRANS_DECODE_TTX_G0_LATIN,      CAPTRANS_DECODE_TTX_G2_LATIN,    CAPTRANS_DECODE_TTX_LANG_ITALIAN    },
    { 0x14U, CAPTRANS_DECODE_TTX_G0_LATIN,      CAPTRANS_DECODE_TTX_G2_LATIN,    CAPTRANS_DECODE_TTX_LANG_FRENCH     },
    { 0x15U, CAPTRANS_DECODE_TTX_G0_LATIN,      CAPTRANS_DECODE_TTX_G2_LATIN,    CAPTRANS_DECODE_TTX_LANG_PORTUGUESE },
    { 0x16U, CAPTRANS_DECODE_TTX_G0_LATIN,      CAPTRANS_DECODE_TTX_G2_LATIN,    CAPTRANS_DECODE_TTX_LANG_TURKISH    },

    { 0x1DU, CAPTRANS_DECODE_TTX_G0_LATIN,      CAPTRANS_DECODE_TTX_G2_LATIN,    CAPTRANS_DECODE_TTX_LANG_SERBIAN    },
    { 0x1FU, CAPTRANS_DECODE_TTX_G0_LATIN,      CAPTRANS_DECODE_TTX_G2_LATIN,    CAPTRANS_DECODE_TTX_LANG_RUMANIAN   },

    { 0x20U, CAPTRANS_DECODE_TTX_G0_CYRILLIC_1, CAPTRANS_DECODE_TTX_G2_CYRILLIC, CAPTRANS_DECODE_TTX_LANG_DEFAULT  }, /* SERBIAN */
    { 0x21U, CAPTRANS_DECODE_TTX_G0_LATIN,      CAPTRANS_DECODE_TTX_G2_LATIN,    CAPTRANS_DECODE_TTX_LANG_GERMAN   },
    { 0x22U, CAPTRANS_DECODE_TTX_G0_LATIN,      CAPTRANS_DECODE_TTX_G2_LATIN,    CAPTRANS_DECODE_TTX_LANG_ESTONIAN },
    { 0x23U, CAPTRANS_DECODE_TTX_G0_LATIN,      CAPTRANS_DECODE_TTX_G2_LATIN,    CAPTRANS_DECODE_TTX_LANG_LETTISH  },
    { 0x24U, CAPTRANS_DECODE_TTX_G0_CYRILLIC_2, CAPTRANS_DECODE_TTX_G2_CYRILLIC, CAPTRANS_DECODE_TTX_LANG_DEFAULT }, /* RUSSION */
    { 0x25U, CAPTRANS_DECODE_TTX_G0_CYRILLIC_3, CAPTRANS_DECODE_TTX_G2_CYRILLIC, CAPTRANS_DECODE_TTX_LANG_DEFAULT }, /* UKRANIAN */
    { 0x26U, CAPTRANS_DECODE_TTX_G0_LATIN,      CAPTRANS_DECODE_TTX_G2_LATIN,    CAPTRANS_DECODE_TTX_LANG_CZECH },

    { 0x36U, CAPTRANS_DECODE_TTX_G0_LATIN,      CAPTRANS_DECODE_TTX_G2_LATIN,    CAPTRANS_DECODE_TTX_LANG_TURKISH },
    { 0x37U, CAPTRANS_DECODE_TTX_G0_GREEK,      CAPTRANS_DECODE_TTX_G2_GREEK,    CAPTRANS_DECODE_TTX_LANG_DEFAULT }, /* GREEK */

    { 0x40U, CAPTRANS_DECODE_TTX_G0_LATIN,      CAPTRANS_DECODE_TTX_G2_ARABIC,   CAPTRANS_DECODE_TTX_LANG_DEFAULT }, /* ENGLISH */
    { 0x44U, CAPTRANS_DECODE_TTX_G0_LATIN,      CAPTRANS_DECODE_TTX_G2_ARABIC,   CAPTRANS_DECODE_TTX_LANG_FRENCH  },
    { 0x4FU, CAPTRANS_DECODE_TTX_G0_ARABIC,     CAPTRANS_DECODE_TTX_G2_ARABIC,   CAPTRANS_DECODE_TTX_LANG_DEFAULT },

    { 0x55U, CAPTRANS_DECODE_TTX_G0_HEBREW,     CAPTRANS_DECODE_TTX_G2_ARABIC,   CAPTRANS_DECODE_TTX_LANG_DEFAULT }, /* HEBREW */
    { 0x5FU, CAPTRANS_DECODE_TTX_G0_ARABIC,     CAPTRANS_DECODE_TTX_G2_ARABIC,   CAPTRANS_DECODE_TTX_LANG_DEFAULT }, /* ARABIC */

    { 0xFFU, 0xFFU, 0xFFU, 0xFFU }  /* end of table */
 };

static const CAPTRANS_OUTPUT_STYLE_Colour captrans_decode_ttx_palette[ 32 ] =
{
    {0x00U, 0x00U, 0x00U, 0xFFU},
    {0xFFU, 0x00U, 0x00U, 0xFFU},
    {0x00U, 0xFFU, 0x00U, 0xFFU},
    {0xFFU, 0xFFU, 0x00U, 0xFFU},
    {0x00U, 0x00U, 0xFFU, 0xFFU},
    {0xFFU, 0x00U, 0xFFU, 0xFFU},
    {0x00U, 0xFFU, 0xFFU, 0xFFU},
    {0xFFU, 0xFFU, 0xFFU, 0xFFU},
    {0x00U, 0x00U, 0x00U, 0x00U},
    {0x7FU, 0x00U, 0x00U, 0xFFU},
    {0x00U, 0x7FU, 0x00U, 0xFFU},
    {0x7FU, 0x7FU, 0x00U, 0xFFU},
    {0x00U, 0x00U, 0x7FU, 0xFFU},
    {0x7FU, 0x00U, 0x7FU, 0xFFU},
    {0x00U, 0x7FU, 0x7FU, 0xFFU},
    {0x7FU, 0x7FU, 0x7FU, 0xFFU},
    {0xFFU, 0x00U, 0x55U, 0xFFU},
    {0xFFU, 0x7FU, 0x00U, 0xFFU},
    {0x00U, 0xFFU, 0x7FU, 0xFFU},
    {0xFFU, 0xFFU, 0xBBU, 0xFFU},
    {0x00U, 0xCCU, 0xAAU, 0xFFU},
    {0x55U, 0x00U, 0x00U, 0xFFU},
    {0x5CU, 0x55U, 0x22U, 0xFFU},
    {0xCCU, 0x7FU, 0x7FU, 0xFFU},
    {0x33U, 0x33U, 0x33U, 0xFFU},
    {0xFFU, 0x7FU, 0x7FU, 0xFFU},
    {0x7FU, 0xFFU, 0x7FU, 0xFFU},
    {0xFFU, 0xFFU, 0x7FU, 0xFFU},
    {0x7FU, 0x7FU, 0xFFU, 0xFFU},
    {0xFFU, 0x7FU, 0xFFU, 0xFFU},
    {0x7FU, 0xFFU, 0xFFU, 0xFFU},
    {0xDDU, 0xDDU, 0xDDU, 0xFFU}
};

/**************************************************************************************/
static SYSTEM_STATUS CAPTRANS_DECODE_TTX_ProcessPacket(CAPTRANS_DECODE_TTX_Decoder* decoder, const uint8_t* data);
static void CAPTRANS_DECODE_TTX_CSetX28Check(CAPTRANS_DECODE_TTX_Charset*  cset, uint8_t primary, uint8_t secondary);
static SYSTEM_STATUS CAPTRANS_DECODE_TTX_SendPage(CAPTRANS_DECODE_TTX_Decoder *decoder);
static void CAPTRANS_DECODE_TTX_FillCells(CAPTRANS_DECODE_TTX_Decoder *decoder);
static void CAPTRANS_DECODE_TTX_AdjustCells(CAPTRANS_DECODE_TTX_Decoder *decoder);
static SYSTEM_STATUS CAPTRANS_DECODE_TTX_Output(CAPTRANS_DECODE_TTX_Decoder *decoder);
static bool CAPTRANS_DECODE_TTX_TestBit(const CAPTRANS_DECODE_TTX_PageData* page, uint8_t n);
static void CAPTRANS_DECODE_TTX_SetBit(CAPTRANS_DECODE_TTX_PageData* page, uint8_t n);
/**************************************************************************************/


/**************************************************************************************/
/*===========================================================================*/
/**  @brief Create a new decode context.
  *
  *  @param[out] decode - returns decode handle
  *
  *  @return CAPTRANS_STATUS_OK upon successful completion
  *  @return CAPTRANS_STATUS_NOT_OK on any error.
  */
/*===========================================================================*/
SYSTEM_STATUS CAPTRANS_DECODE_TTX_New(CAPTRANS_DECODER_Handle *decode)
{
    SYSTEM_STATUS status = CAPTRANS_STATUS_NOT_OK;
    CAPTRANS_DECODE_TTX_Decoder* aDecoder;

    DIAG_DECLARE_FUNCTION("CAPTRANS_DECODE_TTX_New");
    DIAG_LOG_FN_ENTRY(CAPTRANS_LogID);

    aDecoder = (CAPTRANS_DECODE_TTX_Decoder*)CAPTRANS_ALLOC(sizeof (CAPTRANS_DECODE_TTX_Decoder));
    if (aDecoder)
    {
        CAPTRANS_MEMSET(aDecoder, 0, sizeof(CAPTRANS_DECODE_TTX_Decoder));
        aDecoder->mag_number          = 8U; /* Invalid magazine */
        aDecoder->page_number         = 0U;
        aDecoder->default_row_color   = DEFAULT_ROW_COLOR;
        aDecoder->default_back_color  = DEFAULT_BACK_COLOR;

        status = SYSTEMUTIL_HDL_Create(g_captrans_utils_hdl_client_id, aDecoder, decode);
        if(!SYSTEM_STATUS_IS_OK(status))
        {
            DIAG_LOG_ERROR(CAPTRANS_LogID, ("Failed to create handle for decoder"));
            (void)CAPTRANS_FREE(aDecoder);
            status = CAPTRANS_STATUS_NOT_OK;
        }
        else
        {
            status = CAPTRANS_STATUS_OK;
        }
    }

    DIAG_LOG_FN_EXIT(CAPTRANS_LogID, status);
    return status;
}


/*===========================================================================*/
/**  @brief Deletes a decode context.
  *
  *  @param[in] decode - decode handle of context
  *
  *  @return CAPTRANS_STATUS_OK upon successful completion
  *  @return CAPTRANS_STATUS_NOT_OK on any error.
  */
/*===========================================================================*/
SYSTEM_STATUS CAPTRANS_DECODE_TTX_Delete(CAPTRANS_DECODER_Handle decode)
{
    SYSTEM_STATUS status = CAPTRANS_STATUS_OK;
    CAPTRANS_DECODE_TTX_Decoder* aDecoder;

    DIAG_DECLARE_FUNCTION("CAPTRANS_DECODE_TTX_Delete");
    DIAG_LOG_FN_ENTRY(CAPTRANS_LogID);

    status = SYSTEMUTIL_HDL_GetObject(decode,(void**)&aDecoder);
    if(!SYSTEM_STATUS_IS_OK(status) || (aDecoder == NULL))
    {
        DIAG_LOG_ERROR(CAPTRANS_LogID, ("Failed to get decoder from handle"));
        status = CAPTRANS_STATUS_NOT_OK;
    }
    else
    {
        (void)CAPTRANS_FREE(aDecoder);
    }

    status |= SYSTEMUTIL_HDL_Destroy(decode);
    if(!SYSTEM_STATUS_IS_OK(status))
    {
        DIAG_LOG_ERROR(CAPTRANS_LogID, ("Failed to destroy handle for decoder"));
        status = CAPTRANS_STATUS_NOT_OK;
    }
    else
    {
        status = CAPTRANS_STATUS_OK;
    }

    DIAG_LOG_FN_EXIT(CAPTRANS_LogID, status);
    return status;
}


/*===========================================================================*/
/**  @brief Initializes a decode context.
  *
  *  @param[in] decode          - decode handle of context
  *  @param[in] output_handle   - handle of output content
  *  @param[in] control_handle  - handle of control job to post cues to
  *  @param[in] post_cue        - callback function to use to post cues to control
  *  @param[in] tti_handle      - TTI System object containing decoder config
  *
  *  @return CAPTRANS_STATUS_OK upon successful completion
  *  @return CAPTRANS_STATUS_NOT_OK on any error.
  */
/*===========================================================================*/
SYSTEM_STATUS CAPTRANS_DECODE_TTX_Init(CAPTRANS_DECODER_Handle decode, CAPTRANS_OUTPUT_Handle output_handle, CAPTRANS_CONTROL_Handle control_handle, CAPTRANS_DECODE_PostCue_func post_cue, SYSTEMOBJECT_HANDLE tti_handle)
{
    SYSTEM_STATUS status = CAPTRANS_STATUS_OK;
    CAPTRANS_DECODE_TTX_Decoder* aDecoder;
    CAPTRANS_OUTPUT_ATTRIBUTE_Font font;
    CAPTRANS_OUTPUT_ATTRIBUTE_Style style;
    CAPTRANS_OUTPUT_ATTRIBUTE_Region region;
    uint32_t magazine_number;
    uint32_t page_number;
    uint32_t subtitle_type;
    SYSTEMLANG_ISO639 language;

    DIAG_DECLARE_FUNCTION("CAPTRANS_DECODE_TTX_Init");
    DIAG_LOG_FN_ENTRY(CAPTRANS_LogID);

    status = SYSTEMOBJECT_GetInteger(tti_handle, SYSTEMOBJECT_TTI_PROPID_I_MAGAZINE_NUMBER, &magazine_number);
    if(!SYSTEM_STATUS_IS_OK(status))
    {
        DIAG_LOG_WARN(CAPTRANS_LogID, ("Failed to get magazine number"));
    }
    status |= SYSTEMOBJECT_GetInteger(tti_handle, SYSTEMOBJECT_TTI_PROPID_I_PAGE_NUMBER, &page_number);
    if(!SYSTEM_STATUS_IS_OK(status))
    {
        DIAG_LOG_WARN(CAPTRANS_LogID, ("Failed to get page number"));
    }
    status |= SYSTEMOBJECT_GetInteger(tti_handle, SYSTEMOBJECT_TTI_PROPID_I_TYPE, &subtitle_type);
    if(!SYSTEM_STATUS_IS_OK(status))
    {
        DIAG_LOG_WARN(CAPTRANS_LogID, ("Failed to type"));
    }
    status = SYSTEMOBJECT_GetLanguage(tti_handle, SYSTEMOBJECT_TTI_PROPID_LANG_ISO639, &language);
    if(!SYSTEM_STATUS_IS_OK(status))
    {
        DIAG_LOG_WARN(CAPTRANS_LogID, ("Failed to get language"));
    }

    status |= SYSTEMUTIL_HDL_GetObject(decode,(void**)&aDecoder);
    if(!SYSTEM_STATUS_IS_OK(status) || (aDecoder == NULL))
    {
        DIAG_LOG_ERROR(CAPTRANS_LogID, ("Failed to get decoder from handle"));
        status = CAPTRANS_STATUS_NOT_OK;
    }
    else
    {
        DIAG_LOG_INFO(CAPTRANS_LogID, ("Configured TELETEXT Decoder magazine_number=%u, page_number=%u", magazine_number, page_number));

        status = CAPTRANS_STATUS_OK;
        aDecoder->output_handle           = output_handle;
        aDecoder->control_handle          = control_handle;
        aDecoder->post_cue                = post_cue;
        aDecoder->mag_number              = (uint8_t)magazine_number;
        aDecoder->page_number             = (uint8_t)page_number;
        aDecoder->pts.high                = 0U;
        aDecoder->pts.low                 = 0U;
        aDecoder->last_pts.high           = 0U;
        aDecoder->last_pts.low            = 0U;
        aDecoder->open_cue_count          = 0U;
        aDecoder->in_page                 = false;
        aDecoder->serialTransmissionMode  = false;
        aDecoder->default_row_color       = DEFAULT_ROW_COLOR;
        aDecoder->default_back_color      = DEFAULT_BACK_COLOR;

        CAPTRANS_MEMSET(aDecoder->open_cue_handle, 0, sizeof(aDecoder->open_cue_handle));

        font.family = (const uint8_t*)"\"Teletext\",monospace,\"Tiresias\",sans-serif";
        font.size = CAPTRANS_DECODE_TTX_CHAR_HEIGHT;
        font.width = CAPTRANS_DECODE_TTX_CHAR_WIDTH;
        font.font_style = CAPTRANS_OUTPUT_STYLE_FONT_STYLE_Normal;
        font.bold = false;

        status |= CAPTRANS_OUTPUT_addFont(aDecoder->output_handle, &aDecoder->font_handle);
        status |= CAPTRANS_OUTPUT_setFontAttributes(aDecoder->font_handle, &font);

        font.family = (const uint8_t*)"\"Teletext Double Height\",\"Teletext\",monospace,\"Tiresias\",sans-serif";
        font.size = 2U*CAPTRANS_DECODE_TTX_CHAR_HEIGHT;
        font.width = CAPTRANS_DECODE_TTX_CHAR_WIDTH;
        status |= CAPTRANS_OUTPUT_addFont(aDecoder->output_handle, &aDecoder->font_double_handle);
        status |= CAPTRANS_OUTPUT_setFontAttributes(aDecoder->font_double_handle, &font);

        style.parent_style_handle = CAPTRANS_HANDLE_INVALID;
        style.flags = 0U;
        style.font_handle = aDecoder->font_handle;
        style.wrap = false;

        status |= CAPTRANS_OUTPUT_addStyle(aDecoder->output_handle, &aDecoder->style_handle);
        status |= CAPTRANS_OUTPUT_setStyleAttributes(aDecoder->style_handle, &style);

        CAPTRANS_MEMSET(&region, 0, sizeof(region));
        region.region_id = (const uint8_t*)"Default";
        region.width = CAPTRANS_DECODE_TTX_COLUMNS*CAPTRANS_DECODE_TTX_CHAR_WIDTH;
        region.height = CAPTRANS_DECODE_TTX_ROWS*CAPTRANS_DECODE_TTX_CHAR_HEIGHT;
        region.lines = CAPTRANS_DECODE_TTX_ROWS;
        region.regionAnchorX = 0U;
        region.regionAnchorY = 0U;
        region.regionViewportAnchorX = 0U;
        region.regionViewportAnchorY = 0U;
        region.scroll = CAPTRANS_OUTPUT_REGION_Scroll_Unset;
        region.style_handle = aDecoder->style_handle;
        region.language = language;
        if(SYSTEMOBJECT_TTI_TELETEXT_TYPE_SUBTITLE_PAGE_HEARING_IMPAIRED == subtitle_type)
        {
            region.hard_of_heaing = true;
        }
        else
        {
            region.hard_of_heaing = false;
        }
        region.aspect_width = 4U;
        region.aspect_height = 3U;

        CAPTRANS_MEMSET(aDecoder->page, 0, sizeof(*aDecoder->page));

        status |= CAPTRANS_OUTPUT_addRegion(aDecoder->output_handle, &aDecoder->default_region_handle);
        status |= CAPTRANS_OUTPUT_setRegionAttributes(aDecoder->default_region_handle, &region);
        status |= CAPTRANS_OUTPUT_setDefaultRegion(aDecoder->output_handle, aDecoder->default_region_handle);
    }

    DIAG_LOG_FN_EXIT(CAPTRANS_LogID, status);
    return status;
}

/*===========================================================================*/
/**  @brief Terminates a decode context. The decode should output any
  *  pending data at this point
  *
  *  @param[in] decode - decode handle of context
  *
  *  @return CAPTRANS_STATUS_OK upon successful completion
  *  @return CAPTRANS_STATUS_NOT_OK on any error.
  */
/*===========================================================================*/
SYSTEM_STATUS CAPTRANS_DECODE_TTX_Term(CAPTRANS_DECODER_Handle decode)
{
    SYSTEM_STATUS status = CAPTRANS_STATUS_OK;
    CAPTRANS_DECODE_TTX_Decoder *aDecoder;

    DIAG_DECLARE_FUNCTION("CAPTRANS_DECODE_TTX_Term");
    DIAG_LOG_FN_ENTRY(CAPTRANS_LogID);

    status = SYSTEMUTIL_HDL_GetObject(decode,(void**)&aDecoder);
    if(!SYSTEM_STATUS_IS_OK(status) || (aDecoder == NULL))
    {
        DIAG_LOG_ERROR(CAPTRANS_LogID, ("Failed to get decoder from handle"));
        status = CAPTRANS_STATUS_NOT_OK;
    }
    else
    {
        status = CAPTRANS_STATUS_OK;
        status |= CAPTRANS_OUTPUT_setDefaultRegion(aDecoder->output_handle, CAPTRANS_HANDLE_INVALID);
        status |= CAPTRANS_OUTPUT_removeFont(aDecoder->font_handle);
        status |= CAPTRANS_OUTPUT_removeFont(aDecoder->font_double_handle);
        status |= CAPTRANS_OUTPUT_removeStyle(aDecoder->style_handle);
        status |= CAPTRANS_OUTPUT_removeRegion(aDecoder->default_region_handle);
    }

    DIAG_LOG_FN_EXIT(CAPTRANS_LogID, status);
    return status;
}

/*===========================================================================*/
/**  @brief Decodes a section of data
  *
  *  @param[in] decode      - decode handle of context
  *  @param[in] pts         - presentation time stamp associated with data
  *  @param[in] data        - data to decode
  *  @param[in] data_length - the number of bytes that are ready for reading from the
  *             transfer buffer
  *  @param[in] aux_data - a bitfield that contains the data_complete and
  *             reset_occurred flags
  *
  *  @return CAPTRANS_STATUS_OK upon successful completion
  *  @return CAPTRANS_STATUS_NOT_OK on any error.
  */
/*===========================================================================*/
SYSTEM_STATUS CAPTRANS_DECODE_TTX_DecodeData(CAPTRANS_DECODER_Handle decode, ClockValue pts, const uint8_t* data, uint32_t data_length, CAPTRANS_INPUT_FLAGS aux_data)
{
    SYSTEM_STATUS status = CAPTRANS_STATUS_OK;
    CAPTRANS_DECODE_TTX_Decoder* aDecoder;
    uint32_t offset = 0U;
    uint8_t unit_id;
    uint8_t unit_len;
    uint32_t offset2;

    DIAG_DECLARE_FUNCTION("CAPTRANS_DECODE_TTX_DecodeData");

    status = SYSTEMUTIL_HDL_GetObject(decode,(void**)&aDecoder);
    if(!SYSTEM_STATUS_IS_OK(status) || (aDecoder == NULL))
    {
        DIAG_LOG_ERROR(CAPTRANS_LogID, ("Failed to get decoder from handle"));
        status = CAPTRANS_STATUS_NOT_OK;
    }
    else
    {
        status = CAPTRANS_STATUS_OK;
        if(aux_data == CAPTRANS_INPUT_FLAG_RESET_OCCURRED)
        {
            DIAG_LOG_INFO(CAPTRANS_LogID, ("Reset TELETEXT decoder"));
            aDecoder->pts.high                  = 0U;
            aDecoder->pts.low                   = 0U;
            aDecoder->last_pts.high             = 0U;
            aDecoder->last_pts.low              = 0U;
            aDecoder->open_cue_count            = 0U;
            CAPTRANS_MEMSET(aDecoder->page, 0, sizeof(*aDecoder->page));
            CAPTRANS_MEMSET(aDecoder->cells, 0, sizeof(*aDecoder->cells));
            aDecoder->in_page                   = false;
            aDecoder->serialTransmissionMode    = false;
        }
        else if(aux_data == CAPTRANS_INPUT_FLAG_DATA_COMPLETE)
        {
            DIAG_LOG_INFO(CAPTRANS_LogID, ("TELETEXT decoder recieved %u bytes of data", data_length));
            if(data_length < 1U)
            {
                DIAG_LOG_WARN(CAPTRANS_LogID, ("*** invalid data_length"));
                status = CAPTRANS_STATUS_NOT_OK;
            }
            else if ((data[offset] < 0x10U) || (data[offset] > 0x1FU)) /*teletext data are carried in packet with data_identifier between 0x10 and 0x1F*/
            {
                DIAG_LOG_WARN(CAPTRANS_LogID, ("*** invalid teletext packet header"));
                status = CAPTRANS_STATUS_NOT_OK;
            }
            else
            {
                offset++;
                while((offset+2U) <= data_length)
                {
                    unit_id  = data[offset++];
                    unit_len = data[offset++];

                    offset2 = offset + unit_len;

                    /* ETSI EN 300 472 specifies DVB carage */
                    /*check the data_unit_id, should be to 0x03 : we support teletext system B,
                    625-line system, subtitle data*/
                    /*check the data_unit_length, shall be to 0x2C for data units carrying Teletext data*/
                    if ((unit_id == 0x03U) && (unit_len == 0x2CU))
                    {
                        offset++;
                        if (data[offset++] == (uint8_t)0xE4U)  /*teletext framing code to identify a teletext packet*/
                        {
                            aDecoder->pts.high           = pts.high;
                            aDecoder->pts.low            = pts.low;
                            status |= CAPTRANS_DECODE_TTX_ProcessPacket(aDecoder, &data[offset]);
                        }
                    }
                    offset = offset2;
                }
            }
        }
        else
        {
            DIAG_LOG_ERROR(CAPTRANS_LogID, ("Invalid aux_data flags %u", aux_data));
        }
    }

    return status;
}


/**************************************************************************************/
static SYSTEM_STATUS CAPTRANS_DECODE_TTX_ProcessPacket(CAPTRANS_DECODE_TTX_Decoder* aDecoder,
                                const uint8_t*          data)

{
    SYSTEM_STATUS status = CAPTRANS_STATUS_OK;
    uint8_t magazine;
    uint8_t pagenum;
    uint8_t row;
    uint8_t packet[42U];
    uint8_t nn;
    uint8_t designation;
    bool code_error = false;
    CAPTRANS_DECODE_TTX_PageData* pagedata;
    CAPTRANS_OUTPUT_Time cue_time;
    uint32_t i;

    DIAG_DECLARE_FUNCTION("CAPTRANS_DECODE_TTX_ProcessPacket");

    CAPTRANS_MEMSET(&cue_time, 0, sizeof(cue_time));

    /* copy data into packet buffer, then invert bit order
    */
    for (nn = 0U; nn < 42U; nn++)
    {
        uint8_t  q = data[nn];
        q = (((uint8_t)(q >> 1U) & 0x55U) | ((uint8_t)(q << 1U) & 0xAAU));
        q = (((uint8_t)(q >> 2U) & 0x33U) | ((uint8_t)(q << 2U) & 0xCCU));
        q = (((uint8_t)(q >> 4U) & 0x0FU) | ((uint8_t)(q << 4U) & 0xF0U));

        packet[nn] = q;
    }

    /* byte 0 = magazine, byte 1 = row, bytes 2-42 packet data */
    magazine = CAPTRANS_UTILS_hamm8_4(&packet[0U], &code_error);
    row      = CAPTRANS_UTILS_hamm8_4(&packet[1U], &code_error);

    if(code_error)
    {
        DIAG_LOG_WARN(CAPTRANS_LogID, ("Code Error in magazine row bytes [0x%02X 0x%02X]", packet[0U], packet[1U]));
    }
    else
    {
        /* Row is the packet number */
        row = ((uint8_t)(row << (uint8_t)1U) | (uint8_t)(magazine >> (uint8_t)3U));
        magazine &= 0x7U;

        pagedata = aDecoder->page;

        if(aDecoder->in_page)
        {
            /* Process Packet according to packet number */
            if(row == 0U)
            {
                /* Get the page number */
                pagenum = CAPTRANS_UTILS_hamm16_8(&packet[2U], &code_error);

                DIAG_LOG_INFO(CAPTRANS_LogID, ("InPage=>M%d-P0x%x wait M%d-P0x%x (%d)",magazine,  pagenum, aDecoder->mag_number, aDecoder->page_number,aDecoder->page_number));

                /* Special processing for page header packets */
                if(aDecoder->serialTransmissionMode)
                {
                    /* Serial Transmission mode, present page now */
                    DIAG_LOG_INFO(CAPTRANS_LogID, ("InPage=> send page serial"));

                    status |= CAPTRANS_DECODE_TTX_SendPage(aDecoder);
                    CAPTRANS_MEMSET(aDecoder->page->bitflags, 0, sizeof(aDecoder->page->bitflags));

                    /* Is it the good magazine number? */
                    if(magazine != aDecoder->mag_number)
                    {
                        /* Need to wait for a new header */
                        aDecoder->in_page = false;
                    }
                    else
                    {
                        /* Check the page number validity */
                        /* page number is 00-FF, but convention is to only use BCD numbers */
                        if(pagenum == aDecoder->page_number)
                        {
                            /* Start a new page, read the transmission mode */
                            /* Read Control bit C11 serial transmission mode */
                            aDecoder->serialTransmissionMode = ((CAPTRANS_UTILS_hamm8_4(&packet[9U], &code_error) & 1U) == 1U);
                            if(!code_error)
                            {
                                /* Store page data */
                                CAPTRANS_DECODE_TTX_SetBit(pagedata, row);
                                CAPTRANS_MEMCPY(TTX_PAGE_PACKET(pagedata, row), &packet[2U], (size_t)CAPTRANS_DECODE_TTX_COLUMNS);

                                aDecoder->last_pts.high = aDecoder->pts.high;
                                aDecoder->last_pts.low = aDecoder->pts.low;

                                cue_time.pts.high = aDecoder->pts.high;
                                cue_time.pts.low = aDecoder->pts.low;

                                for(i = 0U; i < aDecoder->open_cue_count; i++)
                                {
                                    (void)CAPTRANS_OUTPUT_setCueEndTime(aDecoder->open_cue_handle[i], &cue_time);
                                }
                                if(!SYSTEM_STATUS_IS_OK(aDecoder->post_cue(aDecoder->control_handle, CAPTRANS_HANDLE_INVALID)))
                                {
                                    DIAG_LOG_WARN(CAPTRANS_LogID, ("Failed to updated pending cues in control"));
                                }
                                aDecoder->open_cue_count = 0U;
                            }
                        }
                        else
                        {
                            /* Need to wait for a new header */
                            aDecoder->in_page = false;
                        }
                    }
                }
                else
                {
                    /* Parallel transmission mode */
                    /* Is it the good magazine number? */
                    if(magazine == aDecoder->mag_number)
                    {
                        DIAG_LOG_INFO(CAPTRANS_LogID, ("InPage=> send page parallel"));

                        /* Present previous page now */
                        status |= CAPTRANS_DECODE_TTX_SendPage(aDecoder);
                        CAPTRANS_MEMSET(aDecoder->page->bitflags, 0, sizeof aDecoder->page->bitflags);

                        /* Get the page number */
                        /* Check the page number validity */
                        if(pagenum == aDecoder->page_number)
                        {
                            /* Start a new page, read the transmission mode */
                            /* Read Control bit C11 serial transmission mode */
                            aDecoder->serialTransmissionMode = ((CAPTRANS_UTILS_hamm8_4(&packet[9U], &code_error) & 1U) == 1U);
                            if(!code_error)
                            {
                                /* Store page data */
                                CAPTRANS_DECODE_TTX_SetBit(pagedata, row);
                                CAPTRANS_MEMCPY(TTX_PAGE_PACKET(pagedata, row), &packet[2U], (size_t)CAPTRANS_DECODE_TTX_COLUMNS);

                                aDecoder->last_pts.high = aDecoder->pts.high;
                                aDecoder->last_pts.low = aDecoder->pts.low;

                                cue_time.pts.high = aDecoder->pts.high;
                                cue_time.pts.low = aDecoder->pts.low;

                                for(i = 0U; i < aDecoder->open_cue_count; i++)
                                {
                                    (void)CAPTRANS_OUTPUT_setCueEndTime(aDecoder->open_cue_handle[i], &cue_time);
                                }
                                if(!SYSTEM_STATUS_IS_OK(aDecoder->post_cue(aDecoder->control_handle, CAPTRANS_HANDLE_INVALID)))
                                {
                                    DIAG_LOG_WARN(CAPTRANS_LogID, ("Failed to updated pending cues in control"));
                                }
                                aDecoder->open_cue_count = 0U;
                            }
                        }
                        else
                        {
                            /* Need to wait for a new header */
                            aDecoder->in_page = false;
                        }
                    }
                }
            }
            else if(magazine == aDecoder->mag_number) /* Only packet with a good magazine number are kept */
            {
                if (row <= 24U)
                {
                    DIAG_LOG_INFO(CAPTRANS_LogID, (" Packet received for row (%d), magazine (%d)", row, magazine));
                    /* store page data */
                    CAPTRANS_DECODE_TTX_SetBit(pagedata, row);
                    CAPTRANS_MEMCPY(TTX_PAGE_PACKET(pagedata, row), &packet[2U], (size_t)CAPTRANS_DECODE_TTX_COLUMNS);
                }
                else if (row == 26U)
                {
                    designation = CAPTRANS_UTILS_hamm8_4(&packet[2U], &code_error);
                    if(!code_error)
                    {
                        designation += TTX_BASE_ROW26;

                        CAPTRANS_DECODE_TTX_SetBit(pagedata, designation);
                        CAPTRANS_MEMCPY(TTX_PAGE_PACKET(pagedata, designation),&packet[2U], (size_t)CAPTRANS_DECODE_TTX_COLUMNS);
                    }
                }
                else if (row == 28U)
                {
                    /* we only keep a single X/28/0 packet */
                    designation = CAPTRANS_UTILS_hamm8_4(&packet[2U], &code_error);
                    if(!code_error)
                    {
                        CAPTRANS_DECODE_TTX_SetBit(pagedata, TTX_BASE_ROW28);
                        CAPTRANS_MEMCPY(TTX_PAGE_PACKET(pagedata, TTX_BASE_ROW28), &packet[2U], (size_t)CAPTRANS_DECODE_TTX_COLUMNS);
                    }
                }
                else
                {
                    /*MISRA*/
                }
            }
            else
            {
                /*MISRA*/
            }
        }
        else
        {
            /* aDecoder->in_page == false, No current page */
            /* Process only header packet */
            if(row == 0U)
            {
                /* Is it the good magazine number? */
                if(magazine == aDecoder->mag_number)
                {
                    /* Get the page number */
                    pagenum = CAPTRANS_UTILS_hamm16_8(&packet[2U], &code_error);

                    /* Check the page number validity */
                    if(pagenum == aDecoder->page_number)
                    {
                        /* Start a new page, read the transmission mode */
                        /* Read Control bit C11 serial transmission mode */
                        aDecoder->serialTransmissionMode = ((CAPTRANS_UTILS_hamm8_4(&packet[9U], &code_error) & 1U) == 1U);
                        if(!code_error)
                        {
                            /* Store page data */
                            CAPTRANS_DECODE_TTX_SetBit(pagedata, row);
                            CAPTRANS_MEMCPY(TTX_PAGE_PACKET(pagedata, row), &packet[2U], (size_t)CAPTRANS_DECODE_TTX_COLUMNS);

                            aDecoder->in_page = true;
                            aDecoder->last_pts.high = aDecoder->pts.high;
                            aDecoder->last_pts.low = aDecoder->pts.low;

                            cue_time.pts.high = aDecoder->pts.high;
                            cue_time.pts.low = aDecoder->pts.low;

                            for(i = 0U; i < aDecoder->open_cue_count; i++)
                            {
                                (void)CAPTRANS_OUTPUT_setCueEndTime(aDecoder->open_cue_handle[i], &cue_time);
                            }
                            if(!SYSTEM_STATUS_IS_OK(aDecoder->post_cue(aDecoder->control_handle, CAPTRANS_HANDLE_INVALID)))
                            {
                                DIAG_LOG_WARN(CAPTRANS_LogID, ("Failed to updated pending cues in control"));
                            }
                            aDecoder->open_cue_count = 0U;
                        }
                    }
                }
            }
        }
    }

    return status;
}


/**************************************************************************************/
/* try to determine the current character sets from the triplet in
 * the X/28/0 packet.
 */
static void CAPTRANS_DECODE_TTX_CSetX28Check(CAPTRANS_DECODE_TTX_Charset*  cset,
                    uint8_t primary,
                    uint8_t secondary)
{
    const CAPTRANS_DECODE_TTX_CSetMatch*  match = captrans_decode_ttx_cset_matches;

    cset->first_g0 = 0xFFU;
    cset->second_g0 = 0xFFU;

    while(match->value != 0xFFU)
    {
        if (match->value == primary)
        {
            cset->first_g0   = match->g0;
            cset->first_lang = match->national;
            cset->first_g2   = match->g2;
        }
        if (match->value == secondary)
        {
            cset->second_g0   = match->g0;
            cset->second_lang = match->national;
        }
        match++;
    }

    if ((cset->first_g0  == 0xFFU) || (cset->second_g0 == 0xFFU))
    {
        /* it's better to display garbage than nothing at all !! */
        cset->first_g0    = CAPTRANS_DECODE_TTX_G0_LATIN;
        cset->first_lang  = CAPTRANS_DECODE_TTX_LANG_DEFAULT;
        cset->first_g2    = CAPTRANS_DECODE_TTX_G2_LATIN;
        cset->second_g0   = CAPTRANS_DECODE_TTX_G0_LATIN;
        cset->second_lang = CAPTRANS_DECODE_TTX_LANG_DEFAULT;
    }
}


/**************************************************************************************/
static SYSTEM_STATUS CAPTRANS_DECODE_TTX_SendPage(CAPTRANS_DECODE_TTX_Decoder *aDecoder)
{
    SYSTEM_STATUS status = CAPTRANS_STATUS_OK;
    CAPTRANS_DECODE_TTX_PageData*   data = aDecoder->page;
    CAPTRANS_DECODE_TTX_Charset cset = {0U, 0U, 0U, 0U, 0U};
    const uint8_t*  p;
    uint32_t triplet;
    uint8_t code;
    uint8_t nn;
    bool inhibit_display = false;
    bool code_error = false;
    bool found_codeset = false;
    uint8_t primary;
    uint8_t secondary;

    DIAG_DECLARE_FUNCTION("CAPTRANS_DECODE_TTX_SendPage");
    DIAG_LOG_FN_ENTRY(CAPTRANS_LogID);

    /* Check C6 bit (Subtitle)*/
    code = CAPTRANS_UTILS_hamm8_4(TTX_PAGE_BYTE(data, 0U, 11U), &code_error);
    if (code & 0x08U)
    {
        DIAG_LOG_INFO(CAPTRANS_LogID, ("C6 subtitle"));
    }
    else
    {
        DIAG_LOG_INFO(CAPTRANS_LogID, ("C6 subtitle not set in page"));
        inhibit_display = true;
    }

    /* handle control bit C4 (erase page)*/
    code = CAPTRANS_UTILS_hamm8_4(TTX_PAGE_BYTE(data, 0U, 9U), &code_error);
    if (code & 0x08U)
    {
        for (nn = 1U; nn < TTX_BASE_ROW26; nn++)
        {
            if (!CAPTRANS_DECODE_TTX_TestBit(data, nn))
            {
                CAPTRANS_MEMSET(TTX_PAGE_PACKET(data, nn), 0, (size_t)CAPTRANS_DECODE_TTX_COLUMNS);
            }
        }
        DIAG_LOG_INFO(CAPTRANS_LogID, ("C4 erase page"));
    }

    /* handle control bit C10 (inhibit display)*/
    code = CAPTRANS_UTILS_hamm8_4(TTX_PAGE_BYTE(data, 0U, 12U), &code_error);
    if (code & 8U)
    {
        inhibit_display = true;
        DIAG_LOG_INFO(CAPTRANS_LogID, ("C10 inhibit display"));
    }


    code = CAPTRANS_UTILS_hamm8_4(TTX_PAGE_BYTE(data, 0U, 12U), &code_error);
    /* handle control bit C7 (suppress header)*/
    /*if (code & 1U) -- !!!!!!!!disabled, some streams do not set the bit correctly */
    {
        DIAG_LOG_INFO(CAPTRANS_LogID, ("C7 suppress header_n"));
    }

    /* compute current charsets for this page */
    /* check for X/28/0 format 1 */
    if (CAPTRANS_DECODE_TTX_TestBit(data, TTX_BASE_ROW28))
    {
        p = TTX_PAGE_BYTE(data, TTX_BASE_ROW28, 7U);
        triplet = CAPTRANS_UTILS_hamm24_18(p, &code_error);  /* read first triplet */

        primary   = (uint8_t)((triplet >> 7U)  & 0x7FU);
        secondary   = (uint8_t)((triplet >> 14U)  & 0x0FU);


        p = TTX_PAGE_BYTE(data, TTX_BASE_ROW28, 10U);
        triplet = CAPTRANS_UTILS_hamm24_18(p, &code_error);  /* read the 2nd triplet */
        secondary |= (uint8_t)((triplet << 4U) & 0x70U);

        CAPTRANS_DECODE_TTX_CSetX28Check(&cset, primary, secondary);
        found_codeset = true;
    }
    if(!found_codeset)
    {
        /* check page header */
        code = CAPTRANS_UTILS_hamm8_4(TTX_PAGE_BYTE(data, 0U, 13U), &code_error);

        /* we need to shuffle bits a little here, because the control
        * bits in the page header are inverted, when compared to the
        * low-order X/28/0 packet triplets !
        */
        code = (uint8_t)(((uint8_t)(code >> (uint8_t)3U) & 1U) | ((uint8_t)(code >> (uint8_t)1U) & 2U) | ((uint8_t)(code << (uint8_t)1U) & 4U));

        CAPTRANS_DECODE_TTX_CSetX28Check(&cset, code, code);
        found_codeset = true;
    }

    if (!code_error)
    {
        if(!inhibit_display)
        {
            (void) CAPTRANS_MEMCPY(&(aDecoder->page->cset),&cset,sizeof(CAPTRANS_DECODE_TTX_Charset));
            status |= CAPTRANS_DECODE_TTX_Output(aDecoder);
        }
    }
    else
    {
        DIAG_LOG_INFO(CAPTRANS_LogID, ("Page contained bit errors"));
    }

    DIAG_LOG_FN_EXIT(CAPTRANS_LogID, status);
    return status;
}



/**************************************************************************************/
static void CAPTRANS_DECODE_TTX_FillCells(CAPTRANS_DECODE_TTX_Decoder *aDecoder)
{
    uint8_t row;
    uint8_t col;
    CAPTRANS_DECODE_TTX_PageCell* cell;
    uint8_t flags;
    uint8_t fore;
    uint8_t back;
    uint8_t cset;
    bool altg0;
    uint8_t* p;
    bool start_box;
    uint8_t a;
    uint8_t c0;
    uint8_t c;

    DIAG_DECLARE_FUNCTION("CAPTRANS_DECODE_TTX_FillCells");
    DIAG_LOG_FN_ENTRY(CAPTRANS_LogID);

    CAPTRANS_ARG_COULD_BE_CONST(aDecoder);

    for (row = 0U; row < CAPTRANS_DECODE_TTX_ROWS; row++)
    {
        flags  =  0U /*TTX_FLAG_VISIBLE*/;  /* until start box, All characters are non-displayable {Refer to Annex G.3.1}*/
        fore   =  aDecoder->default_row_color;
        back   =  aDecoder->default_back_color;
        cset   =  CAPTRANS_DECODE_TTX_CSET_G0;
        altg0  =  false;
        start_box = false;


        p    = TTX_PAGE_PACKET(aDecoder->page, row);
        if(row == 0U)
        {
            p += (CAPTRANS_DECODE_TTX_COLUMNS-CAPTRANS_DECODE_TTX_COLUMNS_ROW0);
        }
        cell = aDecoder->cells + (CAPTRANS_DECODE_TTX_COLUMNS*row);

        for (col = 0U; col < CAPTRANS_DECODE_TTX_COLUMNS; col++)
        {
            if((row == 0U) && (col >= CAPTRANS_DECODE_TTX_COLUMNS_ROW0))
            {
                cell += (CAPTRANS_DECODE_TTX_COLUMNS-CAPTRANS_DECODE_TTX_COLUMNS_ROW0);
                break;
            }
            a  = *p;
            c0 = a & 0x7FU;
            c  = 32U;

            cell->flags  = 0U;

            if (a != 0U)
            {
                if (CAPTRANS_UTILS_OddParityError(a))
                {
                    c0 = 32U;  /*a single error is detected! reject the byte and replace it by a space*/
                    DIAG_LOG_INFO(CAPTRANS_LogID, ("Page contained bit errors"));
                }
            }

            /* XXX: : we don't implement mosaics. */

            if (start_box)
            {
                /* {Refer to Annex G.3.1} */
                /*  {Section 12.2 } each character space occupied by a spacing attribute is displayed as a SPACE */

                cell->code   = 32U;
                cell->flags  = flags;
                cell->cset   = cset;
                cell->back   = back;
                cell->fore   = fore;
            }

            switch (c0)
            {
            case 0: case 1: case 2: case 3:  /* text color */
            case 4: case 5: case 6: case 7:
                fore   = (uint8_t)c0;
                cset   = altg0 ? CAPTRANS_DECODE_TTX_CSET_G0_ALT : CAPTRANS_DECODE_TTX_CSET_G0;
                break;

            /* 0/A and 0/B
            {Section 12.2 } Characters outside this area are not displayed, but changes in display mode, colour, height etc., will affect the boxed area.
            Cancelled by an End Box code (0/A) or by the start of a new row.*/

            case 0x0AU:
                start_box = false;
                flags &= (uint8_t)~TTX_FLAG_VISIBLE;
                break;

            case 0x0BU:
                start_box = true;
                flags |= TTX_FLAG_VISIBLE;
                break;

            case 0x0CU: /* normal size */
                flags &= (uint8_t)~TTX_FLAG_DOUBLE_HEIGHT;
                break;

            case 0x0DU: /* double size */
                flags |= TTX_FLAG_DOUBLE_HEIGHT;
                break;

            case 0x10U: case 0x11U: case 0x12U: case 0x13U: /* mosaics color */
            case 0x14U: case 0x15U: case 0x16U: case 0x17U:
                fore = (c0-0x10U);
                cset = CAPTRANS_DECODE_TTX_CSET_G1;
                break;

            case 0x1BU: /* toggle G0 set */
                altg0  = !altg0;
                c0     = 32U;
                break;

            case 0x1CU: /* black background */
                back = 0U;
                break;

            case 0x1DU: /* new background */
                back = fore;
                break;

            default:
                if ((c0 >= 32U) && (start_box == 1))
                {
                    c = c0;
                }

                cell->code   = c;
                cell->flags  = flags;
                cell->cset   = cset;
                cell->back   = back;
                cell->fore   = fore;
                break;
            }
            p++;
            cell++;
        }
    }

    DIAG_LOG_FN_EXIT(CAPTRANS_LogID, NULL);
}


/**************************************************************************************/
static void CAPTRANS_DECODE_TTX_AdjustCells(CAPTRANS_DECODE_TTX_Decoder *aDecoder)
{
    bool code_error = false;
    uint8_t n_26;
    uint8_t row_26;
    CAPTRANS_DECODE_TTX_PageCell* cell = aDecoder->cells;
    uint8_t* p;
    uint8_t row;
    uint8_t column;
    uint8_t count;
    uint32_t triplet;
    uint8_t address;
    uint8_t mode;
    uint8_t data;
    uint16_t position;
    uint8_t nn;
    uint8_t color;
    uint8_t small_code;

    DIAG_DECLARE_FUNCTION("CAPTRANS_DECODE_TTX_AdjustCells");
    DIAG_LOG_FN_ENTRY(CAPTRANS_LogID);

    CAPTRANS_ARG_COULD_BE_CONST(aDecoder);

    /* first, we read the content of the X/26/n packets and
    * update the content of the "cells" table adequately
    */
    for (n_26 = 0U; n_26 < 16U; n_26++)
    {
        row_26 = TTX_BASE_ROW26+n_26;

        if (CAPTRANS_DECODE_TTX_TestBit(aDecoder->page, row_26))
        {
            p = TTX_PAGE_BYTE(aDecoder->page, row_26, 7U);
            row = 0u;
            column = 0u;
            for (count = 0U; count < 13U; count++)
            {
                triplet = CAPTRANS_UTILS_hamm24_18(p, &code_error);
                address = (uint8_t)(triplet & 0x3FU);
                mode    = (uint8_t)((triplet >> 6U) & 0x1FU);
                data    = (uint8_t)((triplet >> 11U) & 0x7FU);

                if (address >= CAPTRANS_DECODE_TTX_COLUMNS)  /* row address */
                {
                    switch (mode)
                    {
                    case 4U: /* set active position */
                        if (data < CAPTRANS_DECODE_TTX_COLUMNS)
                        {
                            row = (address-CAPTRANS_DECODE_TTX_COLUMNS);
                            if(row == 0U)
                            {
                                row = 24U;
                            }
                            column = data;
                        }
                        break;

                    case 7U: /* address display row 0 */
                        if (address == 0x3FU)
                        {
                            row = 0U;
                            column = 0U;
                        }
                        break;

                    default:
                        break;
                    }
                }
                else  /* column address */
                {
                    switch (mode)
                    {
                    case 0U:  /* foreground color */
                        column = address;
                        if (!(data & 0x60U))
                        {
                            color = data & 0x1FU;

                            for (nn = column; nn < CAPTRANS_DECODE_TTX_COLUMNS; nn++)
                            {
                                position=(CAPTRANS_DECODE_TTX_COLUMNS*(uint16_t)row)+(uint16_t)nn;
                                if (cell[position].flags & TTX_FLAG_VISIBLE)
                                {
                                    cell[position].fore = color;
                                }
                            }
                        }
                        break;

                    case 1U:  /* block mosaic */
                        column = address;
                        if (data >=0x20U)
                        {
                            position=(CAPTRANS_DECODE_TTX_COLUMNS*(uint16_t)row)+(uint16_t)column;
                            cell[position].cset   = CAPTRANS_DECODE_TTX_CSET_G1;
                            cell[position].code   = data;
                        }
                        break;

                    case 2U:  /* smooth mosaic / line drawing */
                        column = address;
                        if (data >=0x20U)
                        {
                            position=(CAPTRANS_DECODE_TTX_COLUMNS*(uint16_t)row)+(uint16_t)column;
                            cell[position].cset   = CAPTRANS_DECODE_TTX_CSET_G3;
                            cell[position].code   = data;
                        }
                        break;

                    case 3U:  /* background color */
                        column = address;
                        if (!(data & 0x60U))
                        {
                            color = data & 0x1FU;

                            for (nn = column; nn < CAPTRANS_DECODE_TTX_COLUMNS; nn++)
                            {
                                position = (CAPTRANS_DECODE_TTX_COLUMNS*(uint16_t)row)+(uint16_t)nn;
                                if (cell[position].flags & TTX_FLAG_VISIBLE)
                                {
                                    cell[position].back = color;
                                }
                            }
                        }
                        break;

                    case 15U: /* character from G2 set */
                        column = address;
                        if (data >=0x20U)
                        {
                            position=(CAPTRANS_DECODE_TTX_COLUMNS*(uint16_t)row)+(uint16_t)column;
                            cell[position].cset = CAPTRANS_DECODE_TTX_CSET_G2;
                            cell[position].code = data;
                        }
                        break;

                    default:
                        if (mode >= 16U)  /* characters including diacritics */
                        {
                            column = address;

                            if (data >= 0x20U)
                            {
                                position=(CAPTRANS_DECODE_TTX_COLUMNS*(uint16_t)row)+(uint16_t)column;

                                small_code = data | (uint8_t)((mode & 0x0FU) << 8U);
                                cell[position].code   = small_code;
                                cell[position].flags |= TTX_FLAG_MARK;

                                if ((mode == 16U) && (data == 0x2AU))
                                {
                                    /* special case to display the '@' character !!*/
                                    cell[position].code   = 0x40U;
                                    cell[position].cset   = CAPTRANS_DECODE_TTX_CSET_G0_ALT;
                                    cell[position].flags |= TTX_FLAG_NO_NATIONAL;
                                }
                            }
                        }
                        break;
                    }
                }
                p += 3U;
            }
        }
    }
    DIAG_LOG_FN_EXIT(CAPTRANS_LogID, NULL);
}

/**************************************************************************************/

static SYSTEM_STATUS CAPTRANS_DECODE_TTX_Output(CAPTRANS_DECODE_TTX_Decoder *aDecoder)
{
    SYSTEM_STATUS status = CAPTRANS_STATUS_OK;
    uint8_t row;
    uint8_t cs; /* cue start x position */
    uint8_t ce; /* cue end position */
    uint8_t cse; /* cue span end position */
    uint8_t x;
    CAPTRANS_DECODE_TTX_PageCell* cells;
    CAPTRANS_DECODE_TTX_PageCell* cell;
    CAPTRANS_OUTPUT_CueHandle cue_handle = CAPTRANS_HANDLE_INVALID;
    CAPTRANS_OUTPUT_ATTRIBUTE_Cue cue;
    CAPTRANS_OUTPUT_Span span;
    CAPTRANS_OUTPUT_ATTRIBUTE_Style style;
    CAPTRANS_OUTPUT_StyleHandle style_handle;
    uint8_t span_text[CAPTRANS_DECODE_TTX_COLUMNS+1U]; /* allow space for '\0' at and */
    uint8_t st_pos;
    CAPTRANS_OUTPUT_Time cue_time;
    uint32_t double_height;
    uint32_t i;
    uint32_t j;

    DIAG_DECLARE_FUNCTION("CAPTRANS_DECODE_TTX_Output");
    DIAG_LOG_FN_ENTRY(CAPTRANS_LogID);

    /* clear style cache */
    CAPTRANS_MEMSET(aDecoder->style_handle_cache, 0, sizeof(aDecoder->style_handle_cache));
    CAPTRANS_MEMSET(aDecoder->style_handle_cache_styles, 0, sizeof(aDecoder->style_handle_cache_styles));
    CAPTRANS_MEMSET(aDecoder->style_handle_cache_foregrounds, 0, sizeof(aDecoder->style_handle_cache_foregrounds));
    CAPTRANS_MEMSET(&cue_time, 0, sizeof(cue_time));

    /* fill the cells array */
    CAPTRANS_MEMSET(aDecoder->cells, 0, sizeof(aDecoder->cells));
    CAPTRANS_DECODE_TTX_FillCells(aDecoder);
    CAPTRANS_DECODE_TTX_AdjustCells(aDecoder);

    cue_time.pts.high = aDecoder->pts.high;
    cue_time.pts.low = aDecoder->pts.low;

    cells = aDecoder->cells;

    for (row = 0U; row < CAPTRANS_DECODE_TTX_ROWS; row++)
    {
        for (cs = 0U; cs < CAPTRANS_DECODE_TTX_COLUMNS; cs++)
        {
            if((row == 0U) && (cs >= CAPTRANS_DECODE_TTX_COLUMNS_ROW0))
            {
                break;
            }
            if (cells[cs].flags & TTX_FLAG_VISIBLE)
            {
                for (ce = (cs+1U); ce < CAPTRANS_DECODE_TTX_COLUMNS; ce++)
                {
                    if((row > 0U) || (ce < CAPTRANS_DECODE_TTX_COLUMNS_ROW0))
                    {
                        if (!(cells[ce].flags & TTX_FLAG_VISIBLE))
                        {
                            break;
                        }
                    }
                }

                cue.leftToRight = true;
                cue.vertical = CAPTRANS_OUTPUT_WritingDirection_Horizontal;
                cue.snapToLines = false;
                cue.line = row;
                cue.position = cs;
                cue.size = (uint32_t)ce - (uint32_t)cs;
                cue.align = CAPTRANS_OUTPUT_CUE_Align_Left;
                status |= CAPTRANS_OUTPUT_addCue(aDecoder->output_handle, &cue, &cue_handle);
                status |= CAPTRANS_OUTPUT_setCueInRegion(cue_handle, aDecoder->default_region_handle);

                if(!SYSTEM_STATUS_IS_OK(status))
                {
                    DIAG_LOG_WARN(CAPTRANS_LogID, ("Failed to add cue to output"));
                }

                for (x = cs; x < ce; x = cse)
                {
                    cell  = &cells[x];
                    st_pos = 0U;

                    for (cse = x; cse < ce; cse++)
                    {
                        if ((cells[cse].flags != cell->flags) ||
                            (cells[cse].cset != cell->cset) ||
                            (cells[cse].back != cell->back) ||
                            (cells[cse].fore != cell->fore))
                        {
                            break;
                        }
                        span_text[st_pos++] = cells[cse].code;
                    }
                    span_text[st_pos++] = 0x00U;

                    double_height = 0U;
                    if(cell->flags & TTX_FLAG_DOUBLE_HEIGHT)
                    {
                        double_height = 1U;
                    }
                    if(aDecoder->style_handle_cache[double_height][cells[x].fore][cells[x].back] == CAPTRANS_HANDLE_INVALID)
                    {
                        CAPTRANS_MEMSET(&style, 0, sizeof(CAPTRANS_OUTPUT_ATTRIBUTE_Style));
                        style.parent_style_handle = aDecoder->style_handle;
                        style.flags = CAPTRANS_OUTPUT_STYLE_FLAGS_COLOUR | CAPTRANS_OUTPUT_STYLE_FLAGS_BACKGROUND;
                        style.colour.red = captrans_decode_ttx_palette[cells[x].fore].red;
                        style.colour.green = captrans_decode_ttx_palette[cells[x].fore].green;
                        style.colour.blue = captrans_decode_ttx_palette[cells[x].fore].blue;
                        style.colour.alpha = captrans_decode_ttx_palette[cells[x].fore].alpha;
                        style.background.red = captrans_decode_ttx_palette[cells[x].back].red;
                        style.background.green = captrans_decode_ttx_palette[cells[x].back].green;
                        style.background.blue = captrans_decode_ttx_palette[cells[x].back].blue;
                        style.background.alpha = captrans_decode_ttx_palette[cells[x].back].alpha;
                        if(cell->flags & TTX_FLAG_DOUBLE_HEIGHT)
                        {
                            style.font_handle = aDecoder->font_double_handle;
                        }
                        else
                        {
                            /* use default single hight font */
                            style.font_handle = CAPTRANS_HANDLE_INVALID;
                        }
                        status |= CAPTRANS_OUTPUT_addStyle(aDecoder->output_handle, &style_handle);
                        status |= CAPTRANS_OUTPUT_setStyleAttributes(style_handle, &style);

                        aDecoder->style_handle_cache[double_height][cells[x].fore][cells[x].back] = style_handle;
                        aDecoder->style_handle_cache_styles[double_height] = true;
                        aDecoder->style_handle_cache_foregrounds[cells[x].fore] = true;
                    }
                    else
                    {
                        style_handle = aDecoder->style_handle_cache[double_height][cells[x].fore][cells[x].back];
                    }

                    span.style_handle = style_handle;
                    span.utf8_text = span_text;

                    status |= CAPTRANS_OUTPUT_addSpan(cue_handle, &span);
                    if(!SYSTEM_STATUS_IS_OK(status))
                    {
                        DIAG_LOG_WARN(CAPTRANS_LogID, ("Failed to add span to cue"));
                    }

                }

                cs = ce-1U;

                cue_time.pts.high = aDecoder->last_pts.high;
                cue_time.pts.low = aDecoder->last_pts.low;

                status |= CAPTRANS_OUTPUT_setCueStartTime(cue_handle, &cue_time);
                if(!SYSTEM_STATUS_IS_OK(status))
                {
                    DIAG_LOG_WARN(CAPTRANS_LogID, ("Failed to set cue start time"));
                }
                if(aDecoder->open_cue_count < (CAPTRANS_DECODE_TTX_COLUMNS*CAPTRANS_DECODE_TTX_ROWS))
                {
                    aDecoder->open_cue_handle[aDecoder->open_cue_count++] = cue_handle;
                }
                status |= aDecoder->post_cue(aDecoder->control_handle, cue_handle);
                if(!SYSTEM_STATUS_IS_OK(status))
                {
                    DIAG_LOG_WARN(CAPTRANS_LogID, ("Failed to post cue to control"));
                }
            }
        }
        cells += CAPTRANS_DECODE_TTX_COLUMNS;
    }


    for(double_height = 0U; double_height < 2U; double_height++)
    {
        if(aDecoder->style_handle_cache_styles[double_height])
        {
            for(i = 0U; i < CAPTRANS_DECODE_TTX_NUM_COLOURS; i++)
            {
                if(aDecoder->style_handle_cache_foregrounds[i])
                {
                    for(j = 0U; j < CAPTRANS_DECODE_TTX_NUM_COLOURS; j++)
                    {
                        if(CAPTRANS_HANDLE_INVALID != aDecoder->style_handle_cache[double_height][i][j])
                        {
                            status |= CAPTRANS_OUTPUT_removeStyle(aDecoder->style_handle_cache[double_height][i][j]);
                            if(!SYSTEM_STATUS_IS_OK(status))
                            {
                                DIAG_LOG_WARN(CAPTRANS_LogID, ("Failed to remove style from output"));
                            }
                            aDecoder->style_handle_cache[double_height][i][j] = CAPTRANS_HANDLE_INVALID;
                        }
                    }
                }
            }
        }
    }
    /* Ask CONTROL to process pending caption cue */
    status = aDecoder->post_cue(aDecoder->control_handle, CAPTRANS_HANDLE_INVALID);
    if(!SYSTEM_STATUS_IS_OK(status))
    {
        DIAG_LOG_WARN(CAPTRANS_LogID, ("Failed ask CONTROL to process pending caption cue"));
    }

    DIAG_LOG_FN_EXIT(CAPTRANS_LogID, status);
    return status;
}


/**************************************************************************************/

static bool CAPTRANS_DECODE_TTX_TestBit(const CAPTRANS_DECODE_TTX_PageData* page, uint8_t n)
{
    uint32_t cell = (uint32_t)n;
    const uint32_t* flags = &page->bitflags[cell >> 5U];
    uint32_t data;
    bool test = false;

    cell &= 0x1FU;
    data = *flags;
    data &= (uint32_t)((uint32_t)1U << cell);
    if(data != 0U)
    {
        test = true;
    }
    return test;
}

/**************************************************************************************/

static void CAPTRANS_DECODE_TTX_SetBit(CAPTRANS_DECODE_TTX_PageData* page, uint8_t n)
{
    uint32_t cell = (uint32_t)n;
    uint32_t* flags = &page->bitflags[cell >> 5U];
    uint32_t data;

    cell &= 0x1FU;
    data = (uint32_t)((uint32_t)1U << cell);

    *flags |= data;
}

/**************************************************************************************/



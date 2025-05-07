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

#include "captrans_test_internal.h"

#define CAPTRANS_TEST_REAL_STREAMS

#if 0
static CAPTRANS_OUTPUT_FontHandle   CAPTRANS_END2END_TEST_next_font_handle   = (CAPTRANS_OUTPUT_FontHandle)1U;
static CAPTRANS_OUTPUT_StyleHandle  CAPTRANS_END2END_TEST_next_style_handle  = (CAPTRANS_OUTPUT_StyleHandle)1U;
static CAPTRANS_OUTPUT_CueHandle    CAPTRANS_END2END_TEST_next_cue_handle    = (CAPTRANS_OUTPUT_CueHandle)1U;
#endif

#define CAPTRANS_END2END_TEST_MAGAZINE 0U /* for 8th mag */
#define CAPTRANS_END2END_TEST_PAGE 0x88U /* for page [8]88 */

#define CAPTRANS_DECODE_DVB_TEST_COMPOSITION_PAGE_ID 0x100U
#define CAPTRANS_DECODE_DVB_TEST_ANCILLARY_PAGE_ID 0x200U


static const uint8_t HELLO_WORLD[] = {0x0BU,  0x0BU, (uint8_t)'H', (uint8_t)'e', (uint8_t)'l', (uint8_t)'l', (uint8_t)'o', (uint8_t)' ', (uint8_t)'W', (uint8_t)'o', (uint8_t)'r', (uint8_t)'l', (uint8_t)'d', 0x0AU};

#define EXPECTED_SPAN_COUNT(a) ((uint32_t)sizeof((a))/(uint32_t)sizeof(char*) - 1U)

#define CAPTRANS_END2END_TEST_CONTROL_ERASE_PAGE                         0x0008U
#define CAPTRANS_END2END_TEST_CONTROL_NEWS_FLASH                         0x0010U
#define CAPTRANS_END2END_TEST_CONTROL_SUBTITLE                           0x0020U
#define CAPTRANS_END2END_TEST_CONTROL_SUPPRESS_HEADER                    0x0040U
#define CAPTRANS_END2END_TEST_CONTROL_UPDATE_INDICATOR                   0x0080U
#define CAPTRANS_END2END_TEST_CONTROL_INTERRUPTED_SEQUENCE               0x0100U
#define CAPTRANS_END2END_TEST_CONTROL_INHIBIT_DISPLAY                    0x0200U
#define CAPTRANS_END2END_TEST_CONTROL_MAGAZINE_SERIAL                    0x0400U
#define CAPTRANS_END2END_TEST_CONTROL_NATIONAL_OPTION_CHARACTER_SUBSET(a)   ((uint16_t)(((uint16_t)(a) & 0x7U) << 11U))


/*****************************************************************************/
/**                                                                         **/
/**                              Static Prototypes                          **/
/**                                                                         **/
/*****************************************************************************/

static void CAPTRANS_TEST_MakePes(uint32_t PESnumber, uint8_t stream_id, ClockValue pts, const uint8_t * data, uint16_t data_length);

#if 0
static SYSTEM_STATUS CAPTRANS_END2END_TEST_AddFont(CAPTRANS_OUTPUT_Handle output_handle, CAPTRANS_OUTPUT_FontHandle *font_handle);
static SYSTEM_STATUS CAPTRANS_END2END_TEST_RemoveFont(CAPTRANS_OUTPUT_FontHandle font_handle);
static SYSTEM_STATUS CAPTRANS_END2END_TEST_SetFontAttributes(CAPTRANS_OUTPUT_FontHandle font_handle, const CAPTRANS_OUTPUT_ATTRIBUTE_Font *font);
static SYSTEM_STATUS CAPTRANS_END2END_TEST_GetFontAttributes(CAPTRANS_OUTPUT_FontHandle font_handle, CAPTRANS_OUTPUT_ATTRIBUTE_Font *font);

static SYSTEM_STATUS CAPTRANS_END2END_TEST_AddStyle(CAPTRANS_OUTPUT_Handle output_handle, CAPTRANS_OUTPUT_StyleHandle *style_handle);
static SYSTEM_STATUS CAPTRANS_END2END_TEST_RemoveStyle(CAPTRANS_OUTPUT_StyleHandle style_handle);
static SYSTEM_STATUS CAPTRANS_END2END_TEST_SetStyleAttributes(CAPTRANS_OUTPUT_StyleHandle style_handle, const CAPTRANS_OUTPUT_ATTRIBUTE_Style *style);
static SYSTEM_STATUS CAPTRANS_END2END_TEST_GetStyleAttributes(CAPTRANS_OUTPUT_StyleHandle style_handle, CAPTRANS_OUTPUT_ATTRIBUTE_Style *style);

static SYSTEM_STATUS CAPTRANS_END2END_TEST_AddSpan(CAPTRANS_OUTPUT_CueHandle cue_handle, const CAPTRANS_OUTPUT_Span *span);
static SYSTEM_STATUS CAPTRANS_END2END_TEST_GetNumSpans(CAPTRANS_OUTPUT_CueHandle cue_handle, uint32_t *num_spans);
static SYSTEM_STATUS CAPTRANS_END2END_TEST_GetSpans(CAPTRANS_OUTPUT_CueHandle cue_handle, uint32_t num_spans, CAPTRANS_OUTPUT_Span *span);

static SYSTEM_STATUS CAPTRANS_END2END_TEST_AddCue(CAPTRANS_OUTPUT_Handle output_handle, const CAPTRANS_OUTPUT_ATTRIBUTE_Cue *cue, CAPTRANS_OUTPUT_CueHandle *cue_handle);
static SYSTEM_STATUS CAPTRANS_END2END_TEST_RemoveCue(CAPTRANS_OUTPUT_CueHandle cue_handle);
static SYSTEM_STATUS CAPTRANS_END2END_TEST_CloneCue(CAPTRANS_OUTPUT_CueHandle cue_handle, CAPTRANS_OUTPUT_CueHandle *clone_cue_handle);

static SYSTEM_STATUS CAPTRANS_END2END_TEST_CueInRegion(CAPTRANS_OUTPUT_CueHandle cue_handle, CAPTRANS_OUTPUT_RegionHandle region_handle);
static SYSTEM_STATUS CAPTRANS_END2END_TEST_SetCueStartTime(CAPTRANS_OUTPUT_CueHandle cue_handle, const CAPTRANS_OUTPUT_Time *start_time);
static SYSTEM_STATUS CAPTRANS_END2END_TEST_SetCueEndTime(CAPTRANS_OUTPUT_CueHandle cue_handle, const CAPTRANS_OUTPUT_Time *end_time);
static SYSTEM_STATUS CAPTRANS_END2END_TEST_GetCueStartTime(CAPTRANS_OUTPUT_CueHandle cue_handle, CAPTRANS_OUTPUT_Time *start_time);
static SYSTEM_STATUS CAPTRANS_END2END_TEST_GetCueEndTime(CAPTRANS_OUTPUT_CueHandle cue_handle, CAPTRANS_OUTPUT_Time *end_time);
static SYSTEM_STATUS CAPTRANS_END2END_TEST_GetCueAttributes(CAPTRANS_OUTPUT_CueHandle cue_handle, CAPTRANS_OUTPUT_ATTRIBUTE_Cue *cue);

static SYSTEM_STATUS CAPTRANS_END2END_TEST_AddRegion(CAPTRANS_OUTPUT_Handle output_handle, CAPTRANS_OUTPUT_RegionHandle *region_handle);
static SYSTEM_STATUS CAPTRANS_END2END_TEST_RemoveRegion(CAPTRANS_OUTPUT_RegionHandle region_handle);
static SYSTEM_STATUS CAPTRANS_END2END_TEST_SetRegionAttributes(CAPTRANS_OUTPUT_RegionHandle region_handle, const CAPTRANS_OUTPUT_ATTRIBUTE_Region *region);
static SYSTEM_STATUS CAPTRANS_END2END_TEST_GetRegionAttributes(CAPTRANS_OUTPUT_RegionHandle region_handle, CAPTRANS_OUTPUT_ATTRIBUTE_Region *region);
static SYSTEM_STATUS CAPTRANS_END2END_TEST_SetDefaultRegion(CAPTRANS_OUTPUT_Handle output_handle, CAPTRANS_OUTPUT_RegionHandle region_handle);
static SYSTEM_STATUS CAPTRANS_END2END_TEST_GetDefaultRegion(CAPTRANS_OUTPUT_Handle output_handle, CAPTRANS_OUTPUT_RegionHandle *region_handle);

static SYSTEM_STATUS CAPTRANS_END2END_TEST_PostCue(CAPTRANS_CONTROL_Handle control_handle, CAPTRANS_OUTPUT_CueHandle cue_handle);
#endif


/*****************************************************************************/
/**                                                                         **/
/**                              Static Variables                           **/
/**                                                                         **/
/*****************************************************************************/

static MPM_ESDECODE_STREAM_HANDLE f_stream_handle = 0xE2EU;

static uint8_t f_PESPacket[16][0x4000];
static uint32_t f_PESPacketLen[16] = {0U};


#define SIMPLE_PIC_WIDTH 16U
#define SIMPLE_PIC_HEIGHT 16U

#define CAPTRANS_DECODE_DVB_TEST_MAX_EXPECTED_BMP 1U

static uint8_t f_simple_pic[SIMPLE_PIC_HEIGHT*SIMPLE_PIC_WIDTH] =
    {
        0x00U, 0x00U, 0x00U, 0x00U, 0x00U, 0x00U, 0x00U, 0x00U, 0x00U, 0x00U, 0x00U, 0x00U, 0x00U, 0x00U, 0x00U, 0x00U,
        0x00U, 0x00U, 0x00U, 0x00U, 0x00U, 0x00U, 0x00U, 0x00U, 0x00U, 0x00U, 0x00U, 0x00U, 0x00U, 0x00U, 0x00U, 0x00U,
        0x00U, 0x00U, 0x01U, 0x01U, 0x01U, 0x01U, 0x01U, 0x01U, 0x01U, 0x01U, 0x01U, 0x01U, 0x01U, 0x01U, 0x00U, 0x00U,
        0x00U, 0x00U, 0x01U, 0x01U, 0x01U, 0x01U, 0x01U, 0x01U, 0x01U, 0x01U, 0x01U, 0x01U, 0x01U, 0x01U, 0x00U, 0x00U,
        0x00U, 0x00U, 0x01U, 0x01U, 0x01U, 0x01U, 0x01U, 0x01U, 0x01U, 0x01U, 0x01U, 0x01U, 0x01U, 0x01U, 0x00U, 0x00U,
        0x00U, 0x00U, 0x01U, 0x01U, 0x01U, 0x01U, 0x01U, 0x01U, 0x01U, 0x01U, 0x01U, 0x01U, 0x01U, 0x01U, 0x00U, 0x00U,
        0x00U, 0x00U, 0x01U, 0x01U, 0x00U, 0x00U, 0x00U, 0x00U, 0x00U, 0x00U, 0x00U, 0x00U, 0x01U, 0x01U, 0x00U, 0x00U,
        0x00U, 0x00U, 0x01U, 0x01U, 0x00U, 0x00U, 0x00U, 0x00U, 0x00U, 0x00U, 0x00U, 0x00U, 0x01U, 0x01U, 0x00U, 0x00U,
        0x00U, 0x00U, 0x01U, 0x01U, 0x00U, 0x00U, 0x00U, 0x00U, 0x00U, 0x00U, 0x00U, 0x00U, 0x01U, 0x01U, 0x00U, 0x00U,
        0x00U, 0x00U, 0x01U, 0x01U, 0x00U, 0x00U, 0x00U, 0x00U, 0x00U, 0x00U, 0x00U, 0x00U, 0x01U, 0x01U, 0x00U, 0x00U,
        0x00U, 0x00U, 0x01U, 0x01U, 0x01U, 0x01U, 0x01U, 0x01U, 0x01U, 0x01U, 0x01U, 0x01U, 0x01U, 0x01U, 0x00U, 0x00U,
        0x00U, 0x00U, 0x01U, 0x01U, 0x01U, 0x01U, 0x01U, 0x01U, 0x01U, 0x01U, 0x01U, 0x01U, 0x01U, 0x01U, 0x00U, 0x00U,
        0x00U, 0x00U, 0x01U, 0x01U, 0x01U, 0x01U, 0x01U, 0x01U, 0x01U, 0x01U, 0x01U, 0x01U, 0x01U, 0x01U, 0x00U, 0x00U,
        0x00U, 0x00U, 0x01U, 0x01U, 0x01U, 0x01U, 0x01U, 0x01U, 0x01U, 0x01U, 0x01U, 0x01U, 0x01U, 0x01U, 0x00U, 0x00U,
        0x00U, 0x00U, 0x00U, 0x00U, 0x00U, 0x00U, 0x00U, 0x00U, 0x00U, 0x00U, 0x00U, 0x00U, 0x00U, 0x00U, 0x00U, 0x00U,
        0x00U, 0x00U, 0x00U, 0x00U, 0x00U, 0x00U, 0x00U, 0x00U, 0x00U, 0x00U, 0x00U, 0x00U, 0x00U, 0x00U, 0x00U, 0x00U
    };

static CAPTRANS_TEST_DVB_PageCompositionSegmentRegion f_simple_regions[] =
    {
        {
            0x00U,      /* region_id */
            0x0000U,    /* region_horizontal_address */
            0x0000U     /* region_vertical_address */
        }
    };
static uint16_t f_simple_region_count = (uint16_t)(sizeof(f_simple_regions)/sizeof(CAPTRANS_TEST_DVB_PageCompositionSegmentRegion));

static CAPTRANS_TEST_DVB_PageCompositionSegment f_simple_page_composition =
    {
        0x00U,                                          /* page_time_out */
        0x00U,                                          /* page_version_number */
        CAPTRANS_TEST_DVB_PAGE_STATE_ACQUISITION_POINT, /* page_state */
        0x0000U,                                        /* region_count */
        NULL                                            /* region */
    };

static CAPTRANS_TEST_DVB_RegionCompositionSegmentObject f_simple_objects[] =
    {
        {
            0x0000U,                                /* object_id */
            CAPTRANS_TEST_DVB_OBJECT_TYPE_BITMAP,   /* object_type */
            0x00U,                                  /* object_provider_flag */
            0x0000U,                                /* object_horizontal_position */
            0x0000U,                                /* object_vertical_position */
            0x01U,                                  /* foreground_pixel_code */
            0x00U                                   /* background_pixel_code */
        }
    };
static uint16_t f_simple_object_count = (uint16_t)(sizeof(f_simple_objects)/sizeof(CAPTRANS_TEST_DVB_RegionCompositionSegmentObject));

static CAPTRANS_TEST_DVB_RegionCompositionSegment f_simple_region_composition_8_8 =
    {
        0x00U,              /* region_id */
        0x00U,              /* region_version_number */
        false,              /* region_fill_flag */
        SIMPLE_PIC_WIDTH,   /* region_width */
        SIMPLE_PIC_HEIGHT,  /* region_height */
        0x03U,              /* region_level_of_compatibility */
        0x03U,              /* region_depth */
        0x00U,              /* CLUT_id */
        0x00U,              /* region_8_bit_pixel_code */
        0x00U,              /* region_4_bit_pixel_code */
        0x00U,              /* region_2_bit_pixel_code */
        0x0000U,             /* object_count */
        NULL                /* object */
    };

  static CAPTRANS_TEST_DVB_ClutDefinitionSegmentEntry f_simple_clut_entries_8[] =
    {       /* CLUT_entry_id    _2_bit_entry_CLUT_flag  _4_bit_entry_CLUT_flag  _8_bit_entry_CLUT_flag  full_range_flag     Y_value     Cr_value    Cb_value    T_value*/
        {   0x00U,              false,                  false,                  true,                   true,               0x00U,      0x00U,      0x00U,      0xFFU,  },
        {   0x01U,              false,                  false,                  true,                   true,               0xFFU,      0x80U,      0x80U,      0x00U,  },
            /* Saturation branch coverage */
        {   0x02U,              false,                  false,                  true,                   true,               0x20U,      0x00U,      0x00U,      0xFFU,  },
        {   0x02U,              false,                  false,                  true,                   true,               0x20U,      0xFFU,      0xFFU,      0xFFU,  },
        {   0x02U,              false,                  false,                  true,                   true,               0xFFU,      0xFFU,      0xFFU,      0xFFU,  },
        {   0x02U,              false,                  false,                  true,                   true,               0xFFU,      0x00U,      0x00U,      0xFFU,  }
    };
static uint16_t f_simple_clut_entry_count_8 = (uint16_t)(sizeof(f_simple_clut_entries_8)/sizeof(CAPTRANS_TEST_DVB_ClutDefinitionSegmentEntry));

static CAPTRANS_TEST_DVB_ClutDefinitionSegment f_simple_clut_definition =
    {
        0x00U,          /* CLUT_id */
        0x00U,          /* CLUT_version_number */
        0x0000U,        /* entry_count */
        NULL            /* entry */
    };

static uint8_t f_simple_map_table_2_4[4U] = {0x00U, 0x01U, 0x02U, 0x03U};
static uint8_t f_simple_map_table_2_8[4U] = {0x00U, 0x01U, 0x02U, 0x03U};
static uint8_t f_simple_map_table_4_8[16U] = {0x00U, 0x01U, 0x02U, 0x03U, 0x04U, 0x05U, 0x06U, 0x07U, 0x08U, 0x09U, 0x0AU, 0x0BU, 0x0CU, 0x0DU, 0x0EU, 0x0FU};

static CAPTRANS_TEST_DVB_ObjectDataSegmentPixelDataSubBlock f_simple_top_field_data_blocks[3U+16U];
/* f_simple_top_field_data_block_count does not include the three map tabled */
static uint16_t f_simple_top_field_data_block_count = ((uint16_t)(sizeof(f_simple_top_field_data_blocks)/sizeof(CAPTRANS_TEST_DVB_ObjectDataSegmentPixelDataSubBlock)));

static CAPTRANS_TEST_DVB_ObjectDataSegmentPixelDataSubBlock f_simple_bottom_field_data_blocks[3U+16U];
static uint16_t f_simple_bottom_field_data_block_count = (uint16_t)(sizeof(f_simple_bottom_field_data_blocks)/sizeof(CAPTRANS_TEST_DVB_ObjectDataSegmentPixelDataSubBlock));

static CAPTRANS_TEST_DVB_ObjectDataSegment f_simple_object_data[] =
    {
        {
            0x0000U,                                        /* object_id */
            0x00U,                                          /* object_version_number */
            CAPTRANS_TEST_DVB_OBJECT_CODING_METHOD_PIXELS,  /* object_coding_method */
            false,                                          /* non_modifying_colour_flag */
            0x0000U,                                        /* top_field_data_block_count */
            NULL,                                           /* top_field_data_block */
            0x0000U,                                        /* bottom_field_data_block_count */
            NULL,                                           /* bottom_field_data_block */
            0x00U,                                          /* number_of_codes */
            {0x0000U}                                       /* character_code[255] */
        },
    };

static CAPTRANS_TEST_DVB_DisplayDefinitionSegment f_simple_display_definition =
    {
        0x00U,      /* dds_version_number */
        false,      /* display_window_flag */
        720U,       /* display_width */
        576U,       /* display_height */
        0x0000U,    /* display_window_horizontal_position_minimum */
        0x0000U,    /* display_window_horizontal_position_maximum */
        0x0000U,    /* display_window_vertical_position_minimum */
        0x0000U     /* display_window_vertical_position_maximum */
    };

static uint8_t f_data[0x10000];


/*****************************************************************************/
/**                                                                         **/
/**                              MakePes                                    **/
/**                                                                         **/
/*****************************************************************************/
static void CAPTRANS_TEST_MakePes(uint32_t PESnumber, uint8_t stream_id, ClockValue pts, const uint8_t * data, uint16_t data_length)
{
    uint32_t pos = 0U;
    uint16_t packet_data_length = 8U + data_length;

    f_PESPacket[PESnumber][pos++] = 0x00U;
    f_PESPacket[PESnumber][pos++] = 0x00U;
    f_PESPacket[PESnumber][pos++] = 0x01U;
    f_PESPacket[PESnumber][pos++] = stream_id;
    f_PESPacket[PESnumber][pos++] = (uint8_t)((uint16_t)(packet_data_length >> 8U) & 0xFFU);
    f_PESPacket[PESnumber][pos++] = (uint8_t)(packet_data_length & 0xFFU);
    f_PESPacket[PESnumber][pos++] = 0x80U;
    f_PESPacket[PESnumber][pos++] = 0x80U;
    f_PESPacket[PESnumber][pos++] = 0x05U;
    f_PESPacket[PESnumber][pos++] = 0x21U | (uint8_t)(uint32_t)((pts.high & 0x1U) << (uint32_t)3U) | (uint8_t)(uint32_t)((pts.low & 0xC0000000U) >> (uint32_t)29U);
    f_PESPacket[PESnumber][pos++] = (uint8_t)(uint32_t)((pts.low & 0x3FC00000U) >> (uint32_t)22U);
    f_PESPacket[PESnumber][pos++] = 0x01U | (uint8_t)(uint32_t)((pts.low & 0x003F8000U) >> (uint32_t)14U);
    f_PESPacket[PESnumber][pos++] = (uint8_t)(uint32_t)((pts.low & 0x00007F80U) >> (uint32_t)7U);
    f_PESPacket[PESnumber][pos++] = 0x01U | (uint8_t)(uint32_t)((pts.low & 0x0000007FU) << (uint32_t)1U);
    if((data_length > 0U) && ((data_length + pos) < (uint32_t)sizeof(f_PESPacket[PESnumber])))
    {
        memcpy(&f_PESPacket[PESnumber][pos], data, (size_t)data_length);
    }
    pos += data_length;
    f_PESPacketLen[PESnumber] = pos;
}

void CAPTRANS_END2END_TEST_init(void)
{
    uint32_t b;

    f_simple_page_composition.region_count = f_simple_region_count;
    f_simple_page_composition.region = f_simple_regions;

    f_simple_region_composition_8_8.object_count = f_simple_object_count;
    f_simple_region_composition_8_8.object = f_simple_objects;

    f_simple_object_data[0].top_field_data_block_count = f_simple_top_field_data_block_count;
    f_simple_object_data[0].top_field_data_block = f_simple_top_field_data_blocks;

    f_simple_object_data[0].bottom_field_data_block_count = f_simple_bottom_field_data_block_count;
    f_simple_object_data[0].bottom_field_data_block = f_simple_bottom_field_data_blocks;

    f_simple_top_field_data_blocks[0U].data_type = CAPTRANS_TEST_DVB_OBJECT_DATA_TYPE_2_BIT_TO_4_BIT_MAP_TABLE_DATA;
    f_simple_top_field_data_blocks[0U].data_count = sizeof(f_simple_map_table_2_4);
    f_simple_top_field_data_blocks[0U].data = f_simple_map_table_2_4;
    f_simple_top_field_data_blocks[1U].data_type = CAPTRANS_TEST_DVB_OBJECT_DATA_TYPE_2_BIT_TO_8_BIT_MAP_TABLE_DATA;
    f_simple_top_field_data_blocks[1U].data_count = sizeof(f_simple_map_table_2_8);
    f_simple_top_field_data_blocks[1U].data = f_simple_map_table_2_8;
    f_simple_top_field_data_blocks[2U].data_type = CAPTRANS_TEST_DVB_OBJECT_DATA_TYPE_4_BIT_TO_8_BIT_MAP_TABLE_DATA;
    f_simple_top_field_data_blocks[2U].data_count = sizeof(f_simple_map_table_4_8);
    f_simple_top_field_data_blocks[2U].data = f_simple_map_table_4_8;
    for(b = 3U; b < f_simple_top_field_data_block_count; b+=2U)
    {
        f_simple_top_field_data_blocks[b   ].data_type = CAPTRANS_TEST_DVB_OBJECT_DATA_TYPE_8_BIT_PIXEL_CODE_STRING;
        f_simple_top_field_data_blocks[b   ].data_count = SIMPLE_PIC_WIDTH;
        f_simple_top_field_data_blocks[b   ].data = &f_simple_pic[(b - 3U)*SIMPLE_PIC_WIDTH];

        f_simple_top_field_data_blocks[b+1U].data_type = CAPTRANS_TEST_DVB_OBJECT_DATA_TYPE_END_OF_OBJECT_LINE_CODE;
        f_simple_top_field_data_blocks[b+1U].data_count = 0U;
        f_simple_top_field_data_blocks[b+1U].data = NULL;
    }

    f_simple_bottom_field_data_blocks[0U].data_type = CAPTRANS_TEST_DVB_OBJECT_DATA_TYPE_2_BIT_TO_4_BIT_MAP_TABLE_DATA;
    f_simple_bottom_field_data_blocks[0U].data_count = sizeof(f_simple_map_table_2_4);
    f_simple_bottom_field_data_blocks[0U].data = f_simple_map_table_2_4;
    f_simple_bottom_field_data_blocks[1U].data_type = CAPTRANS_TEST_DVB_OBJECT_DATA_TYPE_2_BIT_TO_8_BIT_MAP_TABLE_DATA;
    f_simple_bottom_field_data_blocks[1U].data_count = sizeof(f_simple_map_table_2_8);
    f_simple_bottom_field_data_blocks[1U].data = f_simple_map_table_2_8;
    f_simple_bottom_field_data_blocks[2U].data_type = CAPTRANS_TEST_DVB_OBJECT_DATA_TYPE_4_BIT_TO_8_BIT_MAP_TABLE_DATA;
    f_simple_bottom_field_data_blocks[2U].data_count = sizeof(f_simple_map_table_4_8);
    f_simple_bottom_field_data_blocks[2U].data = f_simple_map_table_4_8;
    for(b = 3U; b < f_simple_bottom_field_data_block_count; b+=2U)
    {
        f_simple_bottom_field_data_blocks[b   ].data_type = CAPTRANS_TEST_DVB_OBJECT_DATA_TYPE_8_BIT_PIXEL_CODE_STRING;
        f_simple_bottom_field_data_blocks[b   ].data_count = SIMPLE_PIC_WIDTH;
        f_simple_bottom_field_data_blocks[b   ].data = &f_simple_pic[(b - 2U)*SIMPLE_PIC_WIDTH];

        f_simple_bottom_field_data_blocks[b+1U].data_type = CAPTRANS_TEST_DVB_OBJECT_DATA_TYPE_END_OF_OBJECT_LINE_CODE;
        f_simple_bottom_field_data_blocks[b+1U].data_count = 0U;
        f_simple_bottom_field_data_blocks[b+1U].data = NULL;
    }
}

/*****************************************************************************/
/**                                                                         **/
/**                              Real Test Cases                            **/
/**                                                                         **/
/*****************************************************************************/


/** @brief CAPTRANS_END2END_TEST_Simple_DVB_TTML
  * Configures and runs CAPTRANS for a DVB job.
  */
 void CAPTRANS_END2END_TEST_Simple_DVB_TTML(void)
{
    SYSTEM_STATUS status;
    SYSTEMOBJECT_HANDLE sti_handle;
    ClockValue pts = {0U, 0U};
    xint64_t orig_PTS = i64zero;
    xint64_t tx_PTS = i64zero;
    xint64_t tx_ms = i64zero;
    MCM_MEDIACONN_HANDLE mediaconn_handle = 0x103U;
    MPM_ESDECODE_DATA_SOURCE data_source;
    SYSTEMLOCATOR_Handle content;
    SYSTEMLOCATOR_Handle source;
    SYSTEMLOCATOR_Handle destination;
    char path[] = "/dev/nds/demux0/elementaryfilter";
    uint32_t request_handle;
    uint32_t data_len;

    static CAPTRANS_TEST_DVB_Segment segments[6U];

    DIAG_DECLARE_FUNCTION("CAPTRANS_END2END_TEST_Simple_DVB_TTML");
    DIAG_LOG_FN_ENTRY(CAPTRANS_TEST_LogID);

    /* 8 bit BMP */
    f_simple_clut_definition.entry_count = f_simple_clut_entry_count_8;
    f_simple_clut_definition.entry = f_simple_clut_entries_8;

    segments[0U].segment_type   = CAPTRANS_TEST_DVB_SEGMENT_TYPE_DISPLAY_DEFINITION;
    segments[0U].page_id        = CAPTRANS_DECODE_DVB_TEST_COMPOSITION_PAGE_ID;
    memcpy(&segments[0U].segment_data_field.display_definition, &f_simple_display_definition, sizeof(f_simple_display_definition));

    segments[1U].segment_type   = CAPTRANS_TEST_DVB_SEGMENT_TYPE_PAGE_COMPOSITION;
    segments[1U].page_id        = CAPTRANS_DECODE_DVB_TEST_COMPOSITION_PAGE_ID;
    memcpy(&segments[1U].segment_data_field.page_composition, &f_simple_page_composition, sizeof(f_simple_page_composition));

    segments[2U].segment_type   = CAPTRANS_TEST_DVB_SEGMENT_TYPE_REGION_COMPOSITION;
    segments[2U].page_id        = CAPTRANS_DECODE_DVB_TEST_COMPOSITION_PAGE_ID;
    memcpy(&segments[2U].segment_data_field.region_composition, &f_simple_region_composition_8_8, sizeof(f_simple_region_composition_8_8));

    segments[3U].segment_type   = CAPTRANS_TEST_DVB_SEGMENT_TYPE_CLUT_DEFINITION;
    segments[3U].page_id        = CAPTRANS_DECODE_DVB_TEST_COMPOSITION_PAGE_ID;
    memcpy(&segments[3U].segment_data_field.clut_definition, &f_simple_clut_definition, sizeof(f_simple_clut_definition));

    segments[4U].segment_type   = CAPTRANS_TEST_DVB_SEGMENT_TYPE_OBJECT_DATA;
    segments[4U].page_id        = CAPTRANS_DECODE_DVB_TEST_COMPOSITION_PAGE_ID;
    memcpy(&segments[4U].segment_data_field.object_data, f_simple_object_data, sizeof(f_simple_object_data));

    segments[5U].segment_type   = CAPTRANS_TEST_DVB_SEGMENT_TYPE_END_OF_DISPLAY_SET;
    segments[5U].page_id        = CAPTRANS_DECODE_DVB_TEST_COMPOSITION_PAGE_ID;

    data_len = CAPTRANS_TEST_DVB_MakePesDataField(segments, 6U, f_data);


    /* send to enable sync */
    CAPTRANS_TEST_MakePes(0U, 0xBDU, pts, f_data, (uint16_t)0U);

    pts.low = 1000U*90U;
    CAPTRANS_TEST_MakePes(1U, 0xBDU, pts, f_data, (uint16_t)data_len);

    /* send next cue */
    pts.low = 3500U*90U;
    CAPTRANS_TEST_MakePes(2U, 0xBDU, pts, f_data, (uint16_t)data_len);

    CAPTRANS_TEST_common_start( &source,&destination,&content,true);

    status = SYSTEMOBJECT_Create(SYSTEMOBJECT_TYPE_STI, &sti_handle);
    CAPTRANS_TEST_CU_ASSERT_STATUS(status, SYSTEMOBJECT_STATUS_OK);
    status = SYSTEMOBJECT_SetInteger(sti_handle,SYSTEMOBJECT_STI_PROPID_I_COMPOSITION_PAGE_ID,CAPTRANS_DECODE_DVB_TEST_COMPOSITION_PAGE_ID);
    CAPTRANS_TEST_CU_ASSERT_STATUS(status, SYSTEMOBJECT_STATUS_OK);
    status = SYSTEMOBJECT_SetInteger(sti_handle,SYSTEMOBJECT_STI_PROPID_I_ANCILLARY_PAGE_ID,CAPTRANS_DECODE_DVB_TEST_ANCILLARY_PAGE_ID);
    CAPTRANS_TEST_CU_ASSERT_STATUS(status, SYSTEMOBJECT_STATUS_OK);
    status = SYSTEMOBJECT_SetInteger(sti_handle,SYSTEMOBJECT_STI_PROPID_I_TYPE,SYSTEMOBJECT_STI_SUBTITLE_TYPE_STANDARD_4_TO_3);
    CAPTRANS_TEST_CU_ASSERT_STATUS(status, SYSTEMOBJECT_STATUS_OK);
    status = SYSTEMOBJECT_SetLanguage(sti_handle,SYSTEMOBJECT_STI_PROPID_LANG_ISO639,SYSTEMLANG_ISO639_english);
    CAPTRANS_TEST_CU_ASSERT_STATUS(status, SYSTEMOBJECT_STATUS_OK);

    data_source.data_type = SVM_CAPTRANS_ESDECODE_DATA_TYPE_DVB_SUBTITLES;
    data_source.data_system_object = sti_handle;
    data_source.data_locator.pes_locator.tpid_filter_id = 0U;
    memcpy(data_source.data_locator.pes_locator.es_filter_path, path, sizeof(path));

    status = CAPTRANS_TEST_OpenDecoder(f_stream_handle, true);
    CAPTRANS_TEST_CU_ASSERT_STATUS(status, MPM_ESDECODE_STATUS_OK);

    /* Decoder must be configured before delivery is enabled!! */
    status = CAPTRANS_TEST_ConfigDecoder(mediaconn_handle,
                                               f_stream_handle,
                                               data_source,
                                               MCM_MEDIACONN_TYPE_TRANSCODE_TO_HTTP);
    CAPTRANS_TEST_CU_ASSERT_STATUS(status, MPM_ESDECODE_STATUS_OK);

    status = CAPTRANS_TEST_SetLocators(f_stream_handle, source, destination);
    CAPTRANS_TEST_CU_ASSERT_STATUS(status, MPM_ESDECODE_STATUS_OK);

    status = CAPTRANS_TEST_StartFiltering(f_stream_handle);
    CAPTRANS_TEST_CU_ASSERT_STATUS(status, MPM_ESDECODE_STATUS_OK);

    status = CAPTRANS_TEST_StartDecoding(f_stream_handle);
    CAPTRANS_TEST_CU_ASSERT_STATUS(status, MPM_ESDECODE_STATUS_OK);

    /* Allow the device monitor thread to run */
    (void)usleep(1000U);

    g_httpserver_mock_criteria.dump = true;
    /* Start HTTP connection */
    test_HTTPSERVER_createClientConn(&request_handle);

    /* Allow connection to be handled */
    (void)usleep(1000U);

    /* Notify 1 second */
    orig_PTS = i32_to_xint64_t(0, 90000U);
    tx_PTS = i32_to_xint64_t(0, 90000U);
    tx_ms = i32_to_xint64_t(0, 1000U);
    CAPTRANS_TEST_NotifyTranscodeTiming(mediaconn_handle, orig_PTS, tx_PTS, tx_ms);
    (void)usleep(CAPTRANS_TEST_TENTH_OF_A_SECOND);

    /* Send the PES data to the test server */
    status = CAPTRANS_TEST_LoadPesData(f_PESPacketLen[0], f_PESPacket[0], false);
    CAPTRANS_TEST_CU_ASSERT_STATUS(status, CAPTRANS_STATUS_OK);

    /* This causes CAPTRANS_TEST to generate simulated CDI events
    indicating that data is available. It then supplies known dummy data
    to the CAPTRANS server component. */
    status = CAPTRANS_TEST_PlayDataStream(f_stream_handle, CAPTRANS_TEST_CONTROL_NONE);
    CAPTRANS_TEST_CU_ASSERT_STATUS(status, CAPTRANS_STATUS_OK);

    (void)usleep(CAPTRANS_TEST_TENTH_OF_A_SECOND);

    /* Send the PES data to the test server */
    status = CAPTRANS_TEST_LoadPesData(f_PESPacketLen[1], f_PESPacket[1], false);
    CAPTRANS_TEST_CU_ASSERT_STATUS(status, CAPTRANS_STATUS_OK);

    /* This causes CAPTRANS_TEST to generate simulated CDI events
    indicating that data is available. It then supplies known dummy data
    to the CAPTRANS server component. */
    status = CAPTRANS_TEST_PlayDataStream(f_stream_handle, CAPTRANS_TEST_CONTROL_NONE);
    CAPTRANS_TEST_CU_ASSERT_STATUS(status, CAPTRANS_STATUS_OK);

    (void)usleep(CAPTRANS_TEST_TENTH_OF_A_SECOND);

    /* SCR = 1 second */
    CAPTRANS_TEST_SetCurrentStreamTime(mediaconn_handle, 0U, 90000U, false);

    (void)usleep(CAPTRANS_TEST_TENTH_OF_A_SECOND);

    /* SCR = 2 second */
    CAPTRANS_TEST_SetCurrentStreamTime(mediaconn_handle, 0U, 180000U, false);
    (void)usleep(CAPTRANS_TEST_TENTH_OF_A_SECOND);

    /* SCR = 3 second */
    CAPTRANS_TEST_SetCurrentStreamTime(mediaconn_handle, 0U, 270000U, false);
    (void)usleep(CAPTRANS_TEST_TENTH_OF_A_SECOND);

    /* Send the PES data to the test server */
    status = CAPTRANS_TEST_LoadPesData(f_PESPacketLen[2], f_PESPacket[2], false);
    CAPTRANS_TEST_CU_ASSERT_STATUS(status, CAPTRANS_STATUS_OK);

    /* This causes CAPTRANS_TEST to generate simulated CDI events
    indicating that data is available. It then supplies known dummy data
    to the CAPTRANS server component. */
    status = CAPTRANS_TEST_PlayDataStream(f_stream_handle, CAPTRANS_TEST_CONTROL_NONE);
    CAPTRANS_TEST_CU_ASSERT_STATUS(status, CAPTRANS_STATUS_OK);

    (void)usleep(CAPTRANS_TEST_TENTH_OF_A_SECOND);


    /* SCR = 4 second */
    CAPTRANS_TEST_SetCurrentStreamTime(mediaconn_handle, 0U, 360000U, false);
    (void)usleep(CAPTRANS_TEST_TENTH_OF_A_SECOND);

    /* Notify 3 seconds */
    orig_PTS = i32_to_xint64_t(0, 270000U);
    tx_PTS = i32_to_xint64_t(0, 270000U);
    tx_ms = i32_to_xint64_t(0, 3000U);
    CAPTRANS_TEST_NotifyTranscodeTiming(mediaconn_handle, orig_PTS, tx_PTS, tx_ms);
    (void)usleep(CAPTRANS_TEST_TENTH_OF_A_SECOND);

    (void)usleep(CAPTRANS_TEST_TENTH_OF_A_SECOND);

    status = CAPTRANS_TEST_StopDecoding(f_stream_handle);
    CAPTRANS_TEST_CU_ASSERT_STATUS(status, MPM_ESDECODE_STATUS_OK);

    status = CAPTRANS_TEST_StopFiltering(f_stream_handle);
    CAPTRANS_TEST_CU_ASSERT_STATUS(status, MPM_ESDECODE_STATUS_OK);

    status = CAPTRANS_TEST_CloseDecoder(f_stream_handle);
    CAPTRANS_TEST_CU_ASSERT_STATUS(status, MPM_ESDECODE_STATUS_OK);

    CAPTRANS_INPUT_TESTUnRegisterEsDecoders();

    g_httpserver_mock_criteria.dump = false;

    /* CAPTRANS_TEST_CU_ASSERT_EQUAL_UINT(f_expected_bmp_found,1U); */

    (void)SYSTEMOBJECT_Delete(sti_handle);
    CAPTRANS_TEST_common_end(source,destination,content);

    DIAG_LOG_FN_EXIT(CAPTRANS_TEST_LogID, 0);
}



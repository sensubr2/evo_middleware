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

static CAPTRANS_CONTROL_Handle      CAPTRANS_DECODE_DVB_TEST_control_handle     = (CAPTRANS_CONTROL_Handle)0x12345678U;

#define CAPTRANS_DECODE_DVB_TEST_COMPOSITION_PAGE_ID 0x100U
#define CAPTRANS_DECODE_DVB_TEST_ANCILLARY_PAGE_ID 0x200U

#define CAPTRANS_DECODE_DVB_TEST_MAX_EXPECTED_BMP 8U

#define EXPECTED_SPAN_COUNT(a) ((uint32_t)sizeof((a))/(uint32_t)sizeof(char*) - 1U)

#define CAPTRANS_DECODE_DVB_TEST_CONTROL_ERASE_PAGE                         0x0008U
#define CAPTRANS_DECODE_DVB_TEST_CONTROL_NEWS_FLASH                         0x0010U
#define CAPTRANS_DECODE_DVB_TEST_CONTROL_SUBTITLE                           0x0020U
#define CAPTRANS_DECODE_DVB_TEST_CONTROL_SUPPRESS_HEADER                    0x0040U
#define CAPTRANS_DECODE_DVB_TEST_CONTROL_UPDATE_INDICATOR                   0x0080U
#define CAPTRANS_DECODE_DVB_TEST_CONTROL_INTERRUPTED_SEQUENCE               0x0100U
#define CAPTRANS_DECODE_DVB_TEST_CONTROL_INHIBIT_DISPLAY                    0x0200U
#define CAPTRANS_DECODE_DVB_TEST_CONTROL_MAGAZINE_SERIAL                    0x0400U
#define CAPTRANS_DECODE_DVB_TEST_CONTROL_NATIONAL_OPTION_CHARACTER_SUBSET(a)   ((uint16_t)(((uint16_t)(a) & 0x7U) << 11U))


/*****************************************************************************/
/**                                                                         **/
/**                              Static Prototypes                          **/
/**                                                                         **/
/*****************************************************************************/
static SYSTEM_STATUS CAPTRANS_DECODE_DVB_TEST_PostCue(CAPTRANS_CONTROL_Handle control_handle, CAPTRANS_OUTPUT_CueHandle cue_handle);
static void CAPTRANS_DECODE_DVB_TEST_Cleanup(void);

/*****************************************************************************/
/**                                                                         **/
/**                              Static Variables                           **/
/**                                                                         **/
/*****************************************************************************/

static uint8_t f_data[0x10000];

static CAPTRANS_DECODE_DVB_TEST_EXPECTED_BMP* f_expexted_bmp[CAPTRANS_DECODE_DVB_TEST_MAX_EXPECTED_BMP];
static uint32_t f_expected_bmp_found = 0U;

#define MAX_CUES 0x100U
static CAPTRANS_OUTPUT_CueHandle f_seenCueHandles[MAX_CUES];
static uint32_t f_seenCueHandleCount = 0U;

#define SIMPLE_PIC_WIDTH 16U
#define SIMPLE_PIC_HEIGHT 16U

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

#define SIMPLE_PIC_CLUT_COUNT 2U
static CAPTRANS_UTILS_ClutEntry f_simple_clut[SIMPLE_PIC_CLUT_COUNT] = {{0x00U, 0x00U, 0x00U, 0x00U}, {0xFFU, 0xFFU, 0xFFU, 0xFFU}};
static CAPTRANS_UTILS_ClutEntry f_simple_reduced_clut[SIMPLE_PIC_CLUT_COUNT] = {{0x00U, 0x00U, 0x00U, 0x00U}, {0xFCU, 0xFCU, 0xFCU, 0xFFU}};

static CAPTRANS_DECODE_DVB_TEST_EXPECTED_BMP f_simple_pic_expected_bmp =
{
    f_simple_pic,
    (const CAPTRANS_UTILS_ClutEntry*)f_simple_clut,
    SIMPLE_PIC_CLUT_COUNT,
    SIMPLE_PIC_WIDTH,
    SIMPLE_PIC_HEIGHT
};

static CAPTRANS_DECODE_DVB_TEST_EXPECTED_BMP f_simple_pic_expected_bmp_reduced =
{
    f_simple_pic,
    (const CAPTRANS_UTILS_ClutEntry*)f_simple_reduced_clut,
    SIMPLE_PIC_CLUT_COUNT,
    SIMPLE_PIC_WIDTH,
    SIMPLE_PIC_HEIGHT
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
        0x0000U,            /* object_count */
        NULL                /* object */
    };

static CAPTRANS_TEST_DVB_RegionCompositionSegment f_simple_region_composition_4_4 =
    {
        0x00U,              /* region_id */
        0x00U,              /* region_version_number */
        false,              /* region_fill_flag */
        SIMPLE_PIC_WIDTH,   /* region_width */
        SIMPLE_PIC_HEIGHT,  /* region_height */
        0x02U,              /* region_level_of_compatibility */
        0x02U,              /* region_depth */
        0x00U,              /* CLUT_id */
        0x00U,              /* region_8_bit_pixel_code */
        0x00U,              /* region_4_bit_pixel_code */
        0x00U,              /* region_2_bit_pixel_code */
        0x0000U,            /* object_count */
        NULL                /* object */
    };

static CAPTRANS_TEST_DVB_RegionCompositionSegment f_simple_region_composition_2_2 =
    {
        0x00U,              /* region_id */
        0x00U,              /* region_version_number */
        false,              /* region_fill_flag */
        SIMPLE_PIC_WIDTH,   /* region_width */
        SIMPLE_PIC_HEIGHT,  /* region_height */
        0x01U,              /* region_level_of_compatibility */
        0x01U,              /* region_depth */
        0x00U,              /* CLUT_id */
        0x00U,              /* region_8_bit_pixel_code */
        0x00U,              /* region_4_bit_pixel_code */
        0x00U,              /* region_2_bit_pixel_code */
        0x0000U,            /* object_count */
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

static CAPTRANS_TEST_DVB_ClutDefinitionSegmentEntry f_simple_clut_entries_reduced_8[] =
    {       /* CLUT_entry_id    _2_bit_entry_CLUT_flag  _4_bit_entry_CLUT_flag  _8_bit_entry_CLUT_flag  full_range_flag     Y_value     Cr_value    Cb_value    T_value*/
        {   0x00U,              false,                  false,                  true,                   false,               0x00U,      0x00U,      0x00U,      0xFFU,  },
        {   0x01U,              false,                  false,                  true,                   false,               0xFFU,      0x80U,      0x80U,      0x00U,  }
    };
static uint16_t f_simple_clut_entry_count_reduced_8 = (uint16_t)(sizeof(f_simple_clut_entries_reduced_8)/sizeof(CAPTRANS_TEST_DVB_ClutDefinitionSegmentEntry));

static CAPTRANS_TEST_DVB_ClutDefinitionSegmentEntry f_simple_clut_entries_4[] =
    {       /* CLUT_entry_id    _2_bit_entry_CLUT_flag  _4_bit_entry_CLUT_flag  _8_bit_entry_CLUT_flag  full_range_flag     Y_value     Cr_value    Cb_value    T_value*/
        {   0x00U,              false,                  true,                   false,                  true,               0x00U,      0x00U,      0x00U,      0xFFU,  },
        {   0x01U,              false,                  true,                   false,                  true,               0xFFU,      0x80U,      0x80U,      0x00U,  }
    };
static uint16_t f_simple_clut_entry_count_4 = (uint16_t)(sizeof(f_simple_clut_entries_4)/sizeof(CAPTRANS_TEST_DVB_ClutDefinitionSegmentEntry));

static CAPTRANS_TEST_DVB_ClutDefinitionSegmentEntry f_simple_clut_entries_2[] =
    {       /* CLUT_entry_id    _2_bit_entry_CLUT_flag  _4_bit_entry_CLUT_flag  _8_bit_entry_CLUT_flag  full_range_flag     Y_value     Cr_value    Cb_value    T_value*/
        {   0x00U,              true,                   false,                  false,                  true,               0x00U,      0x00U,      0x00U,      0xFFU,  },
        {   0x01U,              true,                   false,                  false,                  true,               0xFFU,      0x80U,      0x80U,      0x00U,  }
    };
static uint16_t f_simple_clut_entry_count_2 = (uint16_t)(sizeof(f_simple_clut_entries_2)/sizeof(CAPTRANS_TEST_DVB_ClutDefinitionSegmentEntry));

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

static SYSTEM_STATUS CAPTRANS_DECODE_DVB_TEST_PostCue(CAPTRANS_CONTROL_Handle control_handle, CAPTRANS_OUTPUT_CueHandle cue_handle)
{
    CAPTRANS_OUTPUT_RegionHandle region_handle;
    const uint8_t* utf8_image;
    CAPTRANS_UTILS_ChunkList chunk_list_image;
    bool b_match_expected;

    DIAG_DECLARE_FUNCTION("CAPTRANS_DECODE_DVB_TEST_PostCue");
    DIAG_LOG_FN_ENTRY(CAPTRANS_TEST_LogID);

    /* Ignore cue flush calls */
    if(cue_handle != CAPTRANS_HANDLE_INVALID)
    {
        (void)CAPTRANS_OUTPUT_getCueInRegion(cue_handle, &region_handle);
        (void)CAPTRANS_OUTPUT_getRegionImage(region_handle, &utf8_image);

        CAPTRANS_UTILS_ChunkListInit(&chunk_list_image,(uint32_t)strlen((const char*)utf8_image),p_captrans_test_mem_pool_handle);
        (void)CAPTRANS_UTILS_ChunkListWriteBytes(&chunk_list_image,utf8_image,(uint32_t)strlen((const char*)utf8_image));

        b_match_expected = CAPTRANS_TEST_PNGCheck(&chunk_list_image,
            f_expexted_bmp[f_expected_bmp_found]->data,
            f_expexted_bmp[f_expected_bmp_found]->clut,
            f_expexted_bmp[f_expected_bmp_found]->clut_count,
            f_expexted_bmp[f_expected_bmp_found]->width,
            f_expexted_bmp[f_expected_bmp_found]->height);
        CAPTRANS_TEST_CU_ASSERT_TRUE(b_match_expected);

        CAPTRANS_UTILS_ChunkListFreeChunks(&chunk_list_image);

        if(b_match_expected)
        {
            f_expected_bmp_found++;
        }

        if(f_seenCueHandleCount < MAX_CUES)
        {
            f_seenCueHandles[f_seenCueHandleCount++] = cue_handle;
        }
        else
        {
            (void)CAPTRANS_OUTPUT_removeCue(cue_handle);
        }
    }

    DIAG_LOG_FN_EXIT(CAPTRANS_TEST_LogID, CAPTRANS_STATUS_OK);
    return CAPTRANS_STATUS_OK;
}

static void CAPTRANS_DECODE_DVB_TEST_Cleanup(void)
{
    uint32_t s;
    for(s = 0U; s < f_seenCueHandleCount; s++)
    {
        (void)CAPTRANS_OUTPUT_removeCue(f_seenCueHandles[s]);
    }
    f_seenCueHandleCount = 0U;
}

 void CAPTRANS_DECODE_DVB_TEST_init(void)
{
    uint32_t b;

    f_simple_page_composition.region_count = f_simple_region_count;
    f_simple_page_composition.region = f_simple_regions;

    f_simple_region_composition_8_8.object_count = f_simple_object_count;
    f_simple_region_composition_8_8.object = f_simple_objects;

    f_simple_region_composition_4_4.object_count = f_simple_object_count;
    f_simple_region_composition_4_4.object = f_simple_objects;

    f_simple_region_composition_2_2.object_count = f_simple_object_count;
    f_simple_region_composition_2_2.object = f_simple_objects;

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

/** @brief CAPTRANS_DECODE_DVB_TEST_Simple
  * Configures and runs CAPTRANS for a teletext job.
  */
 void CAPTRANS_DECODE_DVB_TEST_Simple(void)
{
    SYSTEM_STATUS status;
    SYSTEMOBJECT_HANDLE sti_handle;
    ClockValue pts = {0U, 0U};
    uint32_t data_len;
    CAPTRANS_OUTPUT_Handle output_handle;
    CAPTRANS_DECODER_Handle decoder;
    uint32_t b;

    static CAPTRANS_TEST_DVB_Segment segments[6U];

    DIAG_DECLARE_FUNCTION("CAPTRANS_DECODE_DVB_TEST_Simple");
    DIAG_LOG_FN_ENTRY(CAPTRANS_TEST_LogID);

    f_expected_bmp_found = 0U;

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

    status = CAPTRANS_OUTPUT_Init(&output_handle);
    CAPTRANS_TEST_CU_ASSERT_STATUS(status, CAPTRANS_STATUS_OK);

    status = CAPTRANS_DECODE_DVB_New(&decoder);
    CAPTRANS_TEST_CU_ASSERT_STATUS(status, CAPTRANS_STATUS_OK);

    status = CAPTRANS_DECODE_DVB_Init(decoder, output_handle, CAPTRANS_DECODE_DVB_TEST_control_handle, CAPTRANS_DECODE_DVB_TEST_PostCue, sti_handle);
    CAPTRANS_TEST_CU_ASSERT_STATUS(status, CAPTRANS_STATUS_OK);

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

    f_expexted_bmp[0U] = &f_simple_pic_expected_bmp;

    data_len = CAPTRANS_TEST_DVB_MakePesDataField(segments, 6U, f_data);
    status = CAPTRANS_DECODE_DVB_DecodeData(decoder, pts, f_data, data_len, CAPTRANS_INPUT_FLAG_DATA_COMPLETE);
    CAPTRANS_TEST_CU_ASSERT_STATUS(status, CAPTRANS_STATUS_OK);

    /* 4bit BMP */
    f_simple_clut_definition.entry_count = f_simple_clut_entry_count_4;
    f_simple_clut_definition.entry = f_simple_clut_entries_4;
    for(b = 3U; b < f_simple_top_field_data_block_count; b+=2U)
    {
        f_simple_top_field_data_blocks[b   ].data_type = CAPTRANS_TEST_DVB_OBJECT_DATA_TYPE_4_BIT_PIXEL_CODE_STRING;
        f_simple_bottom_field_data_blocks[b   ].data_type = CAPTRANS_TEST_DVB_OBJECT_DATA_TYPE_4_BIT_PIXEL_CODE_STRING;
    }

    segments[0U].segment_type   = CAPTRANS_TEST_DVB_SEGMENT_TYPE_DISPLAY_DEFINITION;
    segments[0U].page_id        = CAPTRANS_DECODE_DVB_TEST_COMPOSITION_PAGE_ID;
    memcpy(&segments[0U].segment_data_field.display_definition, &f_simple_display_definition, sizeof(f_simple_display_definition));

    segments[1U].segment_type   = CAPTRANS_TEST_DVB_SEGMENT_TYPE_PAGE_COMPOSITION;
    segments[1U].page_id        = CAPTRANS_DECODE_DVB_TEST_COMPOSITION_PAGE_ID;
    memcpy(&segments[1U].segment_data_field.page_composition, &f_simple_page_composition, sizeof(f_simple_page_composition));

    segments[2U].segment_type   = CAPTRANS_TEST_DVB_SEGMENT_TYPE_REGION_COMPOSITION;
    segments[2U].page_id        = CAPTRANS_DECODE_DVB_TEST_COMPOSITION_PAGE_ID;
    memcpy(&segments[2U].segment_data_field.region_composition, &f_simple_region_composition_4_4, sizeof(f_simple_region_composition_4_4));

    segments[3U].segment_type   = CAPTRANS_TEST_DVB_SEGMENT_TYPE_CLUT_DEFINITION;
    segments[3U].page_id        = CAPTRANS_DECODE_DVB_TEST_COMPOSITION_PAGE_ID;
    memcpy(&segments[3U].segment_data_field.clut_definition, &f_simple_clut_definition, sizeof(f_simple_clut_definition));

    segments[4U].segment_type   = CAPTRANS_TEST_DVB_SEGMENT_TYPE_OBJECT_DATA;
    segments[4U].page_id        = CAPTRANS_DECODE_DVB_TEST_COMPOSITION_PAGE_ID;
    memcpy(&segments[4U].segment_data_field.object_data, f_simple_object_data, sizeof(f_simple_object_data));

    segments[5U].segment_type   = CAPTRANS_TEST_DVB_SEGMENT_TYPE_END_OF_DISPLAY_SET;
    segments[5U].page_id        = CAPTRANS_DECODE_DVB_TEST_COMPOSITION_PAGE_ID;

    f_expexted_bmp[1U] = &f_simple_pic_expected_bmp;

    data_len = CAPTRANS_TEST_DVB_MakePesDataField(segments, 6U, f_data);
    status = CAPTRANS_DECODE_DVB_DecodeData(decoder, pts, f_data, data_len, CAPTRANS_INPUT_FLAG_DATA_COMPLETE);
    CAPTRANS_TEST_CU_ASSERT_STATUS(status, CAPTRANS_STATUS_OK);

    /* 2bit BMP */
    f_simple_clut_definition.entry_count = f_simple_clut_entry_count_2;
    f_simple_clut_definition.entry = f_simple_clut_entries_2;
    for(b = 3U; b < f_simple_top_field_data_block_count; b+=2U)
    {
        f_simple_top_field_data_blocks[b   ].data_type = CAPTRANS_TEST_DVB_OBJECT_DATA_TYPE_2_BIT_PIXEL_CODE_STRING;
        f_simple_bottom_field_data_blocks[b   ].data_type = CAPTRANS_TEST_DVB_OBJECT_DATA_TYPE_2_BIT_PIXEL_CODE_STRING;
    }

    segments[0U].segment_type   = CAPTRANS_TEST_DVB_SEGMENT_TYPE_DISPLAY_DEFINITION;
    segments[0U].page_id        = CAPTRANS_DECODE_DVB_TEST_COMPOSITION_PAGE_ID;
    memcpy(&segments[0U].segment_data_field.display_definition, &f_simple_display_definition, sizeof(f_simple_display_definition));

    segments[1U].segment_type   = CAPTRANS_TEST_DVB_SEGMENT_TYPE_PAGE_COMPOSITION;
    segments[1U].page_id        = CAPTRANS_DECODE_DVB_TEST_COMPOSITION_PAGE_ID;
    memcpy(&segments[1U].segment_data_field.page_composition, &f_simple_page_composition, sizeof(f_simple_page_composition));

    segments[2U].segment_type   = CAPTRANS_TEST_DVB_SEGMENT_TYPE_REGION_COMPOSITION;
    segments[2U].page_id        = CAPTRANS_DECODE_DVB_TEST_COMPOSITION_PAGE_ID;
    memcpy(&segments[2U].segment_data_field.region_composition, &f_simple_region_composition_2_2, sizeof(f_simple_region_composition_2_2));

    segments[3U].segment_type   = CAPTRANS_TEST_DVB_SEGMENT_TYPE_CLUT_DEFINITION;
    segments[3U].page_id        = CAPTRANS_DECODE_DVB_TEST_COMPOSITION_PAGE_ID;
    memcpy(&segments[3U].segment_data_field.clut_definition, &f_simple_clut_definition, sizeof(f_simple_clut_definition));

    segments[4U].segment_type   = CAPTRANS_TEST_DVB_SEGMENT_TYPE_OBJECT_DATA;
    segments[4U].page_id        = CAPTRANS_DECODE_DVB_TEST_COMPOSITION_PAGE_ID;
    memcpy(&segments[4U].segment_data_field.object_data, f_simple_object_data, sizeof(f_simple_object_data));

    segments[5U].segment_type   = CAPTRANS_TEST_DVB_SEGMENT_TYPE_END_OF_DISPLAY_SET;
    segments[5U].page_id        = CAPTRANS_DECODE_DVB_TEST_COMPOSITION_PAGE_ID;

    f_expexted_bmp[2U] = &f_simple_pic_expected_bmp;

    data_len = CAPTRANS_TEST_DVB_MakePesDataField(segments, 6U, f_data);
    status = CAPTRANS_DECODE_DVB_DecodeData(decoder, pts, f_data, data_len, CAPTRANS_INPUT_FLAG_DATA_COMPLETE);
    CAPTRANS_TEST_CU_ASSERT_STATUS(status, CAPTRANS_STATUS_OK);

    /* 4bit to 8 bit BMP */
    f_simple_clut_definition.entry_count = f_simple_clut_entry_count_8;
    f_simple_clut_definition.entry = f_simple_clut_entries_8;
    for(b = 3U; b < f_simple_top_field_data_block_count; b+=2U)
    {
        f_simple_top_field_data_blocks[b   ].data_type = CAPTRANS_TEST_DVB_OBJECT_DATA_TYPE_4_BIT_PIXEL_CODE_STRING;
        f_simple_bottom_field_data_blocks[b   ].data_type = CAPTRANS_TEST_DVB_OBJECT_DATA_TYPE_4_BIT_PIXEL_CODE_STRING;
    }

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

    f_expexted_bmp[3U] = &f_simple_pic_expected_bmp;

    data_len = CAPTRANS_TEST_DVB_MakePesDataField(segments, 6U, f_data);
    status = CAPTRANS_DECODE_DVB_DecodeData(decoder, pts, f_data, data_len, CAPTRANS_INPUT_FLAG_DATA_COMPLETE);
    CAPTRANS_TEST_CU_ASSERT_STATUS(status, CAPTRANS_STATUS_OK);

    /* 2bit to 8 bit BMP */
    f_simple_clut_definition.entry_count = f_simple_clut_entry_count_8;
    f_simple_clut_definition.entry = f_simple_clut_entries_8;
    for(b = 3U; b < f_simple_top_field_data_block_count; b+=2U)
    {
        f_simple_top_field_data_blocks[b   ].data_type = CAPTRANS_TEST_DVB_OBJECT_DATA_TYPE_2_BIT_PIXEL_CODE_STRING;
        f_simple_bottom_field_data_blocks[b   ].data_type = CAPTRANS_TEST_DVB_OBJECT_DATA_TYPE_2_BIT_PIXEL_CODE_STRING;
    }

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

    f_expexted_bmp[4U] = &f_simple_pic_expected_bmp;

    data_len = CAPTRANS_TEST_DVB_MakePesDataField(segments, 6U, f_data);
    status = CAPTRANS_DECODE_DVB_DecodeData(decoder, pts, f_data, data_len, CAPTRANS_INPUT_FLAG_DATA_COMPLETE);
    CAPTRANS_TEST_CU_ASSERT_STATUS(status, CAPTRANS_STATUS_OK);

    /* 2bit to 4 bit BMP */
    f_simple_clut_definition.entry_count = f_simple_clut_entry_count_4;
    f_simple_clut_definition.entry = f_simple_clut_entries_4;
    for(b = 3U; b < f_simple_top_field_data_block_count; b+=2U)
    {
        f_simple_top_field_data_blocks[b   ].data_type = CAPTRANS_TEST_DVB_OBJECT_DATA_TYPE_2_BIT_PIXEL_CODE_STRING;
        f_simple_bottom_field_data_blocks[b   ].data_type = CAPTRANS_TEST_DVB_OBJECT_DATA_TYPE_2_BIT_PIXEL_CODE_STRING;
    }

    segments[0U].segment_type   = CAPTRANS_TEST_DVB_SEGMENT_TYPE_DISPLAY_DEFINITION;
    segments[0U].page_id        = CAPTRANS_DECODE_DVB_TEST_COMPOSITION_PAGE_ID;
    memcpy(&segments[0U].segment_data_field.display_definition, &f_simple_display_definition, sizeof(f_simple_display_definition));

    segments[1U].segment_type   = CAPTRANS_TEST_DVB_SEGMENT_TYPE_PAGE_COMPOSITION;
    segments[1U].page_id        = CAPTRANS_DECODE_DVB_TEST_COMPOSITION_PAGE_ID;
    memcpy(&segments[1U].segment_data_field.page_composition, &f_simple_page_composition, sizeof(f_simple_page_composition));

    segments[2U].segment_type   = CAPTRANS_TEST_DVB_SEGMENT_TYPE_REGION_COMPOSITION;
    segments[2U].page_id        = CAPTRANS_DECODE_DVB_TEST_COMPOSITION_PAGE_ID;
    memcpy(&segments[2U].segment_data_field.region_composition, &f_simple_region_composition_4_4, sizeof(f_simple_region_composition_4_4));

    segments[3U].segment_type   = CAPTRANS_TEST_DVB_SEGMENT_TYPE_CLUT_DEFINITION;
    segments[3U].page_id        = CAPTRANS_DECODE_DVB_TEST_COMPOSITION_PAGE_ID;
    memcpy(&segments[3U].segment_data_field.clut_definition, &f_simple_clut_definition, sizeof(f_simple_clut_definition));

    segments[4U].segment_type   = CAPTRANS_TEST_DVB_SEGMENT_TYPE_OBJECT_DATA;
    segments[4U].page_id        = CAPTRANS_DECODE_DVB_TEST_COMPOSITION_PAGE_ID;
    memcpy(&segments[4U].segment_data_field.object_data, f_simple_object_data, sizeof(f_simple_object_data));

    segments[5U].segment_type   = CAPTRANS_TEST_DVB_SEGMENT_TYPE_END_OF_DISPLAY_SET;
    segments[5U].page_id        = CAPTRANS_DECODE_DVB_TEST_COMPOSITION_PAGE_ID;

    f_expexted_bmp[5U] = &f_simple_pic_expected_bmp;

    data_len = CAPTRANS_TEST_DVB_MakePesDataField(segments, 6U, f_data);
    status = CAPTRANS_DECODE_DVB_DecodeData(decoder, pts, f_data, data_len, CAPTRANS_INPUT_FLAG_DATA_COMPLETE);
    CAPTRANS_TEST_CU_ASSERT_STATUS(status, CAPTRANS_STATUS_OK);

    /* ANCILLARY Page */
    f_simple_clut_definition.entry_count = f_simple_clut_entry_count_8;
    f_simple_clut_definition.entry = f_simple_clut_entries_8;

    segments[0U].segment_type   = CAPTRANS_TEST_DVB_SEGMENT_TYPE_DISPLAY_DEFINITION;
    segments[0U].page_id        = CAPTRANS_DECODE_DVB_TEST_ANCILLARY_PAGE_ID;
    memcpy(&segments[0U].segment_data_field.display_definition, &f_simple_display_definition, sizeof(f_simple_display_definition));

    segments[1U].segment_type   = CAPTRANS_TEST_DVB_SEGMENT_TYPE_PAGE_COMPOSITION;
    segments[1U].page_id        = CAPTRANS_DECODE_DVB_TEST_ANCILLARY_PAGE_ID;
    memcpy(&segments[1U].segment_data_field.page_composition, &f_simple_page_composition, sizeof(f_simple_page_composition));

    segments[2U].segment_type   = CAPTRANS_TEST_DVB_SEGMENT_TYPE_REGION_COMPOSITION;
    segments[2U].page_id        = CAPTRANS_DECODE_DVB_TEST_ANCILLARY_PAGE_ID;
    memcpy(&segments[2U].segment_data_field.region_composition, &f_simple_region_composition_8_8, sizeof(f_simple_region_composition_8_8));

    segments[3U].segment_type   = CAPTRANS_TEST_DVB_SEGMENT_TYPE_CLUT_DEFINITION;
    segments[3U].page_id        = CAPTRANS_DECODE_DVB_TEST_ANCILLARY_PAGE_ID;
    memcpy(&segments[3U].segment_data_field.clut_definition, &f_simple_clut_definition, sizeof(f_simple_clut_definition));

    segments[4U].segment_type   = CAPTRANS_TEST_DVB_SEGMENT_TYPE_OBJECT_DATA;
    segments[4U].page_id        = CAPTRANS_DECODE_DVB_TEST_ANCILLARY_PAGE_ID;
    memcpy(&segments[4U].segment_data_field.object_data, f_simple_object_data, sizeof(f_simple_object_data));

    segments[5U].segment_type   = CAPTRANS_TEST_DVB_SEGMENT_TYPE_END_OF_DISPLAY_SET;
    segments[5U].page_id        = CAPTRANS_DECODE_DVB_TEST_ANCILLARY_PAGE_ID;

    f_expexted_bmp[6U] = &f_simple_pic_expected_bmp;

    data_len = CAPTRANS_TEST_DVB_MakePesDataField(segments, 6U, f_data);
    status = CAPTRANS_DECODE_DVB_DecodeData(decoder, pts, f_data, data_len, CAPTRANS_INPUT_FLAG_DATA_COMPLETE);
    CAPTRANS_TEST_CU_ASSERT_STATUS(status, CAPTRANS_STATUS_OK);

    /* Reduced range clut Page */
    f_simple_clut_definition.entry_count = f_simple_clut_entry_count_reduced_8;
    f_simple_clut_definition.entry = f_simple_clut_entries_reduced_8;

    segments[0U].segment_type   = CAPTRANS_TEST_DVB_SEGMENT_TYPE_DISPLAY_DEFINITION;
    segments[0U].page_id        = CAPTRANS_DECODE_DVB_TEST_ANCILLARY_PAGE_ID;
    memcpy(&segments[0U].segment_data_field.display_definition, &f_simple_display_definition, sizeof(f_simple_display_definition));

    segments[1U].segment_type   = CAPTRANS_TEST_DVB_SEGMENT_TYPE_PAGE_COMPOSITION;
    segments[1U].page_id        = CAPTRANS_DECODE_DVB_TEST_ANCILLARY_PAGE_ID;
    memcpy(&segments[1U].segment_data_field.page_composition, &f_simple_page_composition, sizeof(f_simple_page_composition));

    segments[2U].segment_type   = CAPTRANS_TEST_DVB_SEGMENT_TYPE_REGION_COMPOSITION;
    segments[2U].page_id        = CAPTRANS_DECODE_DVB_TEST_ANCILLARY_PAGE_ID;
    memcpy(&segments[2U].segment_data_field.region_composition, &f_simple_region_composition_8_8, sizeof(f_simple_region_composition_8_8));

    segments[3U].segment_type   = CAPTRANS_TEST_DVB_SEGMENT_TYPE_CLUT_DEFINITION;
    segments[3U].page_id        = CAPTRANS_DECODE_DVB_TEST_ANCILLARY_PAGE_ID;
    memcpy(&segments[3U].segment_data_field.clut_definition, &f_simple_clut_definition, sizeof(f_simple_clut_definition));

    segments[4U].segment_type   = CAPTRANS_TEST_DVB_SEGMENT_TYPE_OBJECT_DATA;
    segments[4U].page_id        = CAPTRANS_DECODE_DVB_TEST_ANCILLARY_PAGE_ID;
    memcpy(&segments[4U].segment_data_field.object_data, f_simple_object_data, sizeof(f_simple_object_data));

    segments[5U].segment_type   = CAPTRANS_TEST_DVB_SEGMENT_TYPE_END_OF_DISPLAY_SET;
    segments[5U].page_id        = CAPTRANS_DECODE_DVB_TEST_ANCILLARY_PAGE_ID;

    f_expexted_bmp[7U] = &f_simple_pic_expected_bmp_reduced;

    data_len = CAPTRANS_TEST_DVB_MakePesDataField(segments, 6U, f_data);
    status = CAPTRANS_DECODE_DVB_DecodeData(decoder, pts, f_data, data_len, CAPTRANS_INPUT_FLAG_DATA_COMPLETE);
    CAPTRANS_TEST_CU_ASSERT_STATUS(status, CAPTRANS_STATUS_OK);


    status = CAPTRANS_DECODE_DVB_Term(decoder);
    CAPTRANS_TEST_CU_ASSERT_STATUS(status, CAPTRANS_STATUS_OK);

    (void)CAPTRANS_DECODE_DVB_Delete(decoder);
    CAPTRANS_DECODE_DVB_TEST_Cleanup();
    (void)CAPTRANS_OUTPUT_Term(output_handle);

    (void)SYSTEMOBJECT_Delete(sti_handle);

    CAPTRANS_TEST_CU_ASSERT_EQUAL_UINT(f_expected_bmp_found,8U);

    DIAG_LOG_FN_EXIT(CAPTRANS_TEST_LogID, 0);
}

/** @brief CAPTRANS_DECODE_DVB_TEST_InvalidData
  * Configures and runs CAPTRANS for a teletext job with invalid data.
  */
void CAPTRANS_DECODE_DVB_TEST_InvalidData(void)
{
    SYSTEM_STATUS status;
    SYSTEMOBJECT_HANDLE sti_handle;
    ClockValue pts = {0U, 0U};
    uint32_t data_len;
    CAPTRANS_OUTPUT_Handle output_handle;
    CAPTRANS_DECODER_Handle decoder;

    static CAPTRANS_TEST_DVB_Segment segments[6U];

    DIAG_DECLARE_FUNCTION("CAPTRANS_DECODE_DVB_TEST_InvalidData");
    DIAG_LOG_FN_ENTRY(CAPTRANS_TEST_LogID);

    f_expected_bmp_found = 0U;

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

    status = CAPTRANS_OUTPUT_Init(&output_handle);
    CAPTRANS_TEST_CU_ASSERT_STATUS(status, CAPTRANS_STATUS_OK);

    status = CAPTRANS_DECODE_DVB_New(&decoder);
    CAPTRANS_TEST_CU_ASSERT_STATUS(status, CAPTRANS_STATUS_OK);

    status = CAPTRANS_DECODE_DVB_Init(decoder, output_handle, CAPTRANS_DECODE_DVB_TEST_control_handle, CAPTRANS_DECODE_DVB_TEST_PostCue, sti_handle);
    CAPTRANS_TEST_CU_ASSERT_STATUS(status, CAPTRANS_STATUS_OK);

    /* 8 bit BMP */
    f_simple_clut_definition.entry_count = f_simple_clut_entry_count_8;
    f_simple_clut_definition.entry = f_simple_clut_entries_8;

    segments[0U].segment_type   = CAPTRANS_TEST_DVB_SEGMENT_TYPE_DISPLAY_DEFINITION;
    segments[0U].page_id        = 0xFFU;
    memcpy(&segments[0U].segment_data_field.display_definition, &f_simple_display_definition, sizeof(f_simple_display_definition));

    segments[1U].segment_type   = CAPTRANS_TEST_DVB_SEGMENT_TYPE_PAGE_COMPOSITION;
    segments[1U].page_id        = 0xFFU;
    memcpy(&segments[1U].segment_data_field.page_composition, &f_simple_page_composition, sizeof(f_simple_page_composition));

    segments[2U].segment_type   = CAPTRANS_TEST_DVB_SEGMENT_TYPE_REGION_COMPOSITION;
    segments[2U].page_id        = 0xFFU;
    memcpy(&segments[2U].segment_data_field.region_composition, &f_simple_region_composition_8_8, sizeof(f_simple_region_composition_8_8));

    segments[3U].segment_type   = CAPTRANS_TEST_DVB_SEGMENT_TYPE_CLUT_DEFINITION;
    segments[3U].page_id        = 0xFFU;
    memcpy(&segments[3U].segment_data_field.clut_definition, &f_simple_clut_definition, sizeof(f_simple_clut_definition));

    segments[4U].segment_type   = CAPTRANS_TEST_DVB_SEGMENT_TYPE_OBJECT_DATA;
    segments[4U].page_id        = 0xFFU;
    memcpy(&segments[4U].segment_data_field.object_data, f_simple_object_data, sizeof(f_simple_object_data));

    segments[5U].segment_type   = CAPTRANS_TEST_DVB_SEGMENT_TYPE_END_OF_DISPLAY_SET;
    segments[5U].page_id        = 0xFFU;

    f_expexted_bmp[0U] = &f_simple_pic_expected_bmp;

    data_len = CAPTRANS_TEST_DVB_MakePesDataField(segments, 6U, f_data);

    /* data_identifier != 0x20U */
    f_data[0U] = 0xFFU;
    status = CAPTRANS_DECODE_DVB_DecodeData(decoder, pts, f_data, data_len, CAPTRANS_INPUT_FLAG_DATA_COMPLETE);
    CAPTRANS_TEST_CU_ASSERT_STATUS(status, CAPTRANS_STATUS_NOT_OK);
    data_len = CAPTRANS_TEST_DVB_MakePesDataField(segments, 6U, f_data);

    /* subtitle_stream_id != 0x00U */
    f_data[1U] = 0xFFU;
    status = CAPTRANS_DECODE_DVB_DecodeData(decoder, pts, f_data, data_len, CAPTRANS_INPUT_FLAG_DATA_COMPLETE);
    CAPTRANS_TEST_CU_ASSERT_STATUS(status, CAPTRANS_STATUS_NOT_OK);
    data_len = CAPTRANS_TEST_DVB_MakePesDataField(segments, 6U, f_data);

    /* sync byte != 0x0FU */
    f_data[2U] = 0x0CU;
    status = CAPTRANS_DECODE_DVB_DecodeData(decoder, pts, f_data, data_len, CAPTRANS_INPUT_FLAG_DATA_COMPLETE);
    CAPTRANS_TEST_CU_ASSERT_STATUS(status, CAPTRANS_STATUS_NOT_OK);
    data_len = CAPTRANS_TEST_DVB_MakePesDataField(segments, 6U, f_data);

    /* segment_length  > data_length */
    f_data[6U] = 0xFFU;
    status = CAPTRANS_DECODE_DVB_DecodeData(decoder, pts, f_data, data_len, CAPTRANS_INPUT_FLAG_DATA_COMPLETE);
    CAPTRANS_TEST_CU_ASSERT_STATUS(status, CAPTRANS_STATUS_NOT_OK);
    data_len = CAPTRANS_TEST_DVB_MakePesDataField(segments, 6U, f_data);

    /* unmatched page */
    status = CAPTRANS_DECODE_DVB_DecodeData(decoder, pts, f_data, data_len, CAPTRANS_INPUT_FLAG_DATA_COMPLETE);
    CAPTRANS_TEST_CU_ASSERT_STATUS(status, CAPTRANS_STATUS_OK);
    data_len = CAPTRANS_TEST_DVB_MakePesDataField(segments, 6U, f_data);

    status = CAPTRANS_DECODE_DVB_Term(decoder);
    CAPTRANS_TEST_CU_ASSERT_STATUS(status, CAPTRANS_STATUS_OK);

    (void)CAPTRANS_DECODE_DVB_Delete(decoder);
    CAPTRANS_DECODE_DVB_TEST_Cleanup();
    (void)CAPTRANS_OUTPUT_Term(output_handle);

    (void)SYSTEMOBJECT_Delete(sti_handle);

    CAPTRANS_TEST_CU_ASSERT_EQUAL_UINT(f_expected_bmp_found,0U);

    DIAG_LOG_FN_EXIT(CAPTRANS_TEST_LogID, 0);
}

/** @brief CAPTRANS_DECODE_DVB_TEST_NegativeTests
 * Checks invalid parameter operations.
 */
void CAPTRANS_DECODE_DVB_TEST_NegativeTests(void)
{
    SYSTEM_STATUS status;
    MEMMAN_API_MemoryPoolHandle  *mem_pool_handle = p_captrans_test_mem_pool_handle;
    ClockValue pts = {0U, 0U};
    CAPTRANS_Handle new_handle;
    CAPTRANS_Handle null_handle;

    DIAG_DECLARE_FUNCTION("CAPTRANS_DECODE_DVB_TEST_NegativeTests");
    DIAG_LOG_FN_ENTRY(CAPTRANS_TEST_LogID);

    p_captrans_test_mem_pool_handle = NULL;
    status = CAPTRANS_DECODE_DVB_New(&new_handle);
    CAPTRANS_TEST_CU_ASSERT_STATUS(status, CAPTRANS_STATUS_NOT_OK);
    p_captrans_test_mem_pool_handle = mem_pool_handle;

    status = CAPTRANS_DECODE_DVB_Delete(CAPTRANS_HANDLE_INVALID);
    CAPTRANS_TEST_CU_ASSERT_STATUS(status, CAPTRANS_STATUS_NOT_OK);
    status = CAPTRANS_DECODE_DVB_Init(CAPTRANS_HANDLE_INVALID, CAPTRANS_HANDLE_INVALID, CAPTRANS_HANDLE_INVALID, NULL, SYSTEMOBJECT_HANDLE_INVALID);
    CAPTRANS_TEST_CU_ASSERT_STATUS(status, CAPTRANS_STATUS_NOT_OK);
    status = CAPTRANS_DECODE_DVB_Term(CAPTRANS_HANDLE_INVALID);
    CAPTRANS_TEST_CU_ASSERT_STATUS(status, CAPTRANS_STATUS_NOT_OK);
    status = CAPTRANS_DECODE_DVB_DecodeData(CAPTRANS_HANDLE_INVALID, pts, NULL, 0U, CAPTRANS_INPUT_FLAG_DATA_COMPLETE);
    CAPTRANS_TEST_CU_ASSERT_STATUS(status, CAPTRANS_STATUS_NOT_OK);

    (void)SYSTEMUTIL_HDL_Create(g_captrans_utils_hdl_client_id, NULL, &null_handle);
    status = CAPTRANS_DECODE_DVB_Delete(null_handle);
    CAPTRANS_TEST_CU_ASSERT_STATUS(status, CAPTRANS_STATUS_NOT_OK);
    status = CAPTRANS_DECODE_DVB_Init(null_handle, CAPTRANS_HANDLE_INVALID, CAPTRANS_HANDLE_INVALID, NULL, SYSTEMOBJECT_HANDLE_INVALID);
    CAPTRANS_TEST_CU_ASSERT_STATUS(status, CAPTRANS_STATUS_NOT_OK);
    status = CAPTRANS_DECODE_DVB_Term(null_handle);
    CAPTRANS_TEST_CU_ASSERT_STATUS(status, CAPTRANS_STATUS_NOT_OK);
    status = CAPTRANS_DECODE_DVB_DecodeData(null_handle, pts, NULL, 0U, CAPTRANS_INPUT_FLAG_DATA_COMPLETE);
    CAPTRANS_TEST_CU_ASSERT_STATUS(status, CAPTRANS_STATUS_NOT_OK);
    (void)SYSTEMUTIL_HDL_Destroy(null_handle);

    DIAG_LOG_FN_EXIT(CAPTRANS_TEST_LogID, 0);
}


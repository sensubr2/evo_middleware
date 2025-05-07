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

#ifndef CAPTRANS_TEST_TEST_UTILS_H_
#define CAPTRANS_TEST_TEST_UTILS_H_


#include "captrans_utils.h"

#define CAPTRANS_TEST_DVB_SEGMENT_TYPE_PAGE_COMPOSITION     0x10U
#define CAPTRANS_TEST_DVB_SEGMENT_TYPE_REGION_COMPOSITION   0x11U
#define CAPTRANS_TEST_DVB_SEGMENT_TYPE_CLUT_DEFINITION      0x12U
#define CAPTRANS_TEST_DVB_SEGMENT_TYPE_OBJECT_DATA          0x13U
#define CAPTRANS_TEST_DVB_SEGMENT_TYPE_DISPLAY_DEFINITION   0x14U
#define CAPTRANS_TEST_DVB_SEGMENT_TYPE_END_OF_DISPLAY_SET   0x80U
#define CAPTRANS_TEST_DVB_SEGMENT_TYPE_STUFFING             0xFFU

#define CAPTRANS_TEST_DVB_PAGE_STATE_NORMAL                 0x00U
#define CAPTRANS_TEST_DVB_PAGE_STATE_ACQUISITION_POINT      0x01U
#define CAPTRANS_TEST_DVB_PAGE_STATE_MODE_CHANGE            0x02U
#define CAPTRANS_TEST_DVB_PAGE_STATE_RESERVED               0x03U

#define CAPTRANS_TEST_DVB_OBJECT_TYPE_BITMAP                0x00U
#define CAPTRANS_TEST_DVB_OBJECT_TYPE_CHARACTER             0x01U
#define CAPTRANS_TEST_DVB_OBJECT_TYPE_STRING                0x02U
#define CAPTRANS_TEST_DVB_OBJECT_TYPE_RESERVED              0x03U

#define CAPTRANS_TEST_DVB_OBJECT_CODING_METHOD_PIXELS       0x00U
#define CAPTRANS_TEST_DVB_OBJECT_CODING_METHOD_STRING       0x01U

#define CAPTRANS_TEST_DVB_OBJECT_DATA_TYPE_2_BIT_PIXEL_CODE_STRING          0x10U
#define CAPTRANS_TEST_DVB_OBJECT_DATA_TYPE_4_BIT_PIXEL_CODE_STRING          0x11U
#define CAPTRANS_TEST_DVB_OBJECT_DATA_TYPE_8_BIT_PIXEL_CODE_STRING          0x12U
#define CAPTRANS_TEST_DVB_OBJECT_DATA_TYPE_2_BIT_TO_4_BIT_MAP_TABLE_DATA    0x20U
#define CAPTRANS_TEST_DVB_OBJECT_DATA_TYPE_2_BIT_TO_8_BIT_MAP_TABLE_DATA    0x21U
#define CAPTRANS_TEST_DVB_OBJECT_DATA_TYPE_4_BIT_TO_8_BIT_MAP_TABLE_DATA    0x22U
#define CAPTRANS_TEST_DVB_OBJECT_DATA_TYPE_END_OF_OBJECT_LINE_CODE          0xF0U

extern xint64_t last_orig_PTS;
extern xint64_t last_tx_PTS;
extern xint64_t last_tx_ms;

typedef struct
{
    uint8_t     region_id;
    uint16_t    region_horizontal_address;
    uint16_t    region_vertical_address;
}CAPTRANS_TEST_DVB_PageCompositionSegmentRegion;

typedef struct
{
    uint8_t     page_time_out;
    uint8_t     page_version_number;
    uint8_t     page_state;
    uint16_t    region_count;
    CAPTRANS_TEST_DVB_PageCompositionSegmentRegion* region;
}CAPTRANS_TEST_DVB_PageCompositionSegment;

typedef struct
{
    uint16_t    object_id;
    uint8_t     object_type;
    uint8_t     object_provider_flag;
    uint16_t    object_horizontal_position;
    uint16_t    object_vertical_position;
    uint8_t     foreground_pixel_code;
    uint8_t     background_pixel_code;
}CAPTRANS_TEST_DVB_RegionCompositionSegmentObject;

typedef struct
{
    uint8_t     region_id;
    uint8_t     region_version_number;
    bool        region_fill_flag;
    uint16_t    region_width;
    uint16_t    region_height;
    uint8_t     region_level_of_compatibility;
    uint8_t     region_depth;
    uint8_t     CLUT_id;
    uint8_t     region_8_bit_pixel_code;
    uint8_t     region_4_bit_pixel_code;
    uint8_t     region_2_bit_pixel_code;
    uint16_t    object_count;
    CAPTRANS_TEST_DVB_RegionCompositionSegmentObject* object;
}CAPTRANS_TEST_DVB_RegionCompositionSegment;

typedef struct
{
    uint8_t     CLUT_entry_id;
    bool        _2_bit_entry_CLUT_flag;
    bool        _4_bit_entry_CLUT_flag;
    bool        _8_bit_entry_CLUT_flag;
    bool        full_range_flag;
    uint8_t     Y_value;
    uint8_t     Cr_value;
    uint8_t     Cb_value;
    uint8_t     T_value;
}CAPTRANS_TEST_DVB_ClutDefinitionSegmentEntry;

typedef struct
{
    uint8_t     CLUT_id;
    uint8_t     CLUT_version_number;
    uint16_t    entry_count;
    CAPTRANS_TEST_DVB_ClutDefinitionSegmentEntry* entry;
}CAPTRANS_TEST_DVB_ClutDefinitionSegment;

typedef struct
{
    uint8_t     data_type;
    uint32_t    data_count;
    uint8_t*    data;
}CAPTRANS_TEST_DVB_ObjectDataSegmentPixelDataSubBlock;

typedef struct
{
    uint16_t    object_id;
    uint8_t     object_version_number;
    uint8_t     object_coding_method;
    bool        non_modifying_colour_flag;
    uint16_t    top_field_data_block_count;
    CAPTRANS_TEST_DVB_ObjectDataSegmentPixelDataSubBlock* top_field_data_block;
    uint16_t    bottom_field_data_block_count;
    CAPTRANS_TEST_DVB_ObjectDataSegmentPixelDataSubBlock* bottom_field_data_block;
    uint8_t     number_of_codes;
    uint16_t    character_code[255];
}CAPTRANS_TEST_DVB_ObjectDataSegment;

typedef struct
{
    uint8_t     dds_version_number;
    bool        display_window_flag;
    uint16_t    display_width;
    uint16_t    display_height;
    uint16_t    display_window_horizontal_position_minimum;
    uint16_t    display_window_horizontal_position_maximum;
    uint16_t    display_window_vertical_position_minimum;
    uint16_t    display_window_vertical_position_maximum;
}CAPTRANS_TEST_DVB_DisplayDefinitionSegment;

typedef struct
{
    uint8_t segment_type;
    uint16_t page_id;
    union
    {
        CAPTRANS_TEST_DVB_PageCompositionSegment    page_composition;
        CAPTRANS_TEST_DVB_RegionCompositionSegment  region_composition;
        CAPTRANS_TEST_DVB_ClutDefinitionSegment     clut_definition;
        CAPTRANS_TEST_DVB_ObjectDataSegment         object_data;
        CAPTRANS_TEST_DVB_DisplayDefinitionSegment  display_definition;
    }segment_data_field;
}CAPTRANS_TEST_DVB_Segment;

typedef struct
{
    const uint8_t* data;
    const CAPTRANS_UTILS_ClutEntry* clut;
    uint16_t clut_count;
    uint16_t width;
    uint16_t height;
}CAPTRANS_DECODE_DVB_TEST_EXPECTED_BMP;



uint8_t CAPTRANS_TEST_TTX_OddParity(uint8_t data);
uint8_t CAPTRANS_TEST_TTX_Hamming_8_4(uint8_t data);
uint8_t CAPTRANS_TEST_TTX_Hamming_24_18(uint32_t data, uint8_t* data_out);
uint8_t CAPTRANS_TEST_TTX_MakePacket(uint8_t magazine, uint8_t packet_number, uint8_t *data);
void CAPTRANS_TEST_TTX_MakePageHeaderPacket(uint8_t magazine, uint8_t page, uint16_t page_subcode, uint16_t control_bits, const uint8_t *codes, uint8_t *data);
void CAPTRANS_TEST_TTX_MakeNormalPacket(uint8_t magazine, uint8_t packet_number,  const uint8_t *codes, uint8_t *data);
void CAPTRANS_TEST_TTX_MakeEnhancementDataPacket(uint8_t magazine, uint8_t packet_number,  uint8_t designation_code, const uint32_t *triplets, uint8_t *data);
void CAPTRANS_TEST_TTX_MakeX26(uint8_t magazine, uint8_t designation_code, uint8_t count, const uint8_t (*amd)[3], uint8_t *data);
void CAPTRANS_TEST_TTX_MakeX28(uint8_t magazine, uint8_t primary, uint8_t secondary, uint8_t *data);

uint32_t CAPTRANS_TEST_DVB_MakePesDataField(const CAPTRANS_TEST_DVB_Segment* p_segment, uint32_t segment_count, uint8_t* buf);

uint32_t CAPTRANS_TEST_Make608UserData(const uint8_t* codes, uint32_t codes_count, bool     even_field,     ClockValue pts_end, bool h264, uint32_t max_data_buffer_size, uint32_t buffers_count, ClockValue* pts_buffers, uint8_t* const * data_buffers, uint32_t* data_buffer_sizes);
uint32_t CAPTRANS_TEST_Make708UserData(const uint8_t* codes, uint32_t codes_count, uint8_t  service_number, ClockValue pts_end, bool h264, uint32_t max_data_buffer_size, uint32_t buffers_count, ClockValue* pts_buffers, uint8_t* const * data_buffers, uint32_t* data_buffer_sizes);

extern void CAPTRANS_TEST_VrmJobs(bool coverage,
                                  SYSTEMLOCATOR_Handle source,     /* null means destroy */
                                  SYSTEMLOCATOR_Handle destination);

#define CAPTRANS_TEST_SEMWAIT(a, b)     CAPTRANS_TEST_SemWait((a), (b), __FILE__, __LINE__)
#define CAPTRANS_TEST_SEMPOST(a)        sem_post((a))

void CAPTRANS_TEST_SemWait(sem_t * sem, uint32_t timeout, const char * file, uint32_t line);

uint32_t xint64_t_low(const xint64_t * origin);
int32_t xint64_t_high(const xint64_t * origin);
xint64_t i32_to_xint64_t(int32_t origin_high, uint32_t origin_low);

#endif


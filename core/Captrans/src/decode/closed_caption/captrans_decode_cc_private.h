#ifndef __CAPTRANS_DECODE_CC_PRIVATE_H__
#define __CAPTRANS_DECODE_CC_PRIVATE_H__

#define CAPTRANS_DECODER_CC_MAX_QUEUED_DATA 8U
#define CAPTRANS_DECODER_CC_MAX_QUEUED_DATA_LENGTH 256U
#define CAPTRANS_DECODER_CC_708_NUM_WINDOWS 8U
#define CAPTRANS_DECODE_CC_708_MAX_OPEN_CUES 256U


/* to simplify maths use safe area with grid cell 14x9 */
#define CAPTRANS_DECODE_CC_708_GRID_CELL_WIDTH 9U
#define CAPTRANS_DECODE_CC_708_GRID_CELL_HEIGHT 14U
#define CAPTRANS_DECODE_CC_708_4_3_SCREEN_WIDTH 1440U
#define CAPTRANS_DECODE_CC_708_4_3_SCREEN_HEIGHT 1080U
#define CAPTRANS_DECODE_CC_708_4_3_GRID_COLUMNS 160U
#define CAPTRANS_DECODE_CC_708_4_3_GRID_LINES 75U
#define CAPTRANS_DECODE_CC_708_16_9_SCREEN_WIDTH 1920U
#define CAPTRANS_DECODE_CC_708_16_9_SCREEN_HEIGHT 1080U
#define CAPTRANS_DECODE_CC_708_16_9_GRID_COLUMNS 210U
#define CAPTRANS_DECODE_CC_708_16_9_GRID_LINES 75U

#define CAPTRANS_DECODE_CC_608_GRID_CELL_WIDTH 18U
#define CAPTRANS_DECODE_CC_608_GRID_CELL_HEIGHT 32U
#define CAPTRANS_DECODE_CC_608_SCREEN_WIDTH 720U
#define CAPTRANS_DECODE_CC_608_SCREEN_HEIGHT 576U
#define CAPTRANS_DECODE_CC_608_GRID_COLUMNS 32U
#define CAPTRANS_DECODE_CC_608_GRID_LINES 15U
#define CAPTRANS_DECODE_CC_608_NUM_COLOURS 0x11U

#define CAPTRANS_DECODE_CC_CIRCULAR_BUFFER_SIZE 4096U /**< circular buffer size */
#define CAPTRANS_DECODE_CC_RESERVE_BUFFER_SIZE  1024U /**< size of reserve segment in circular buffer */


typedef struct CAPTRANS_DECODER_CC_QueuedData_tag
{
    ClockValue pts;
    const uint8_t data[CAPTRANS_DECODER_CC_MAX_QUEUED_DATA_LENGTH];
    uint32_t data_length;
}CAPTRANS_DECODER_CC_QueuedData;


typedef struct CAPTRANS_DECODER_CC_708_Window_Style_tag
{
    uint8_t     justification;
    uint8_t     printDirection;
    uint8_t     scrollDirection;
    bool        enableWordWrapping;
    uint8_t     displayEffect;
    uint8_t     effectDirection;
    uint8_t     effectSpeed;
    CAPTRANS_OUTPUT_STYLE_Colour fillColor;
    uint8_t     borderType;
    CAPTRANS_OUTPUT_STYLE_Colour borderColor;
}CAPTRANS_DECODER_CC_708_WindowStyle;

typedef struct CAPTRANS_DECODER_CC_708_PenStyle_tag
{
    uint8_t penSize;
    uint8_t fontStyle;
    uint8_t offset;
    bool italic;
    bool underlined;
    uint8_t edgeType;
    uint8_t foreGroundColor;
    uint8_t foreGroundOpacity;
    uint8_t backGroundColor;
    uint8_t backGroundOpacity;
    uint8_t edgeColor;
}CAPTRANS_DECODER_CC_708_PenStyle;

typedef struct CAPTRANS_DECODER_CC_708_Cell_tag
{
    bool visible;
    uint16_t code;
    CAPTRANS_DECODER_CC_708_PenStyle style;
}CAPTRANS_DECODER_CC_708_Cell;

typedef struct CAPTRANS_DECODER_CC_708_Window_tag
{
    uint8_t priority;
    uint8_t anchorPointId;
    bool useRelativeCoordinates;
    uint8_t anchorVerticalPosition;
    uint8_t anchorHorizontalPosition;
    uint8_t rowCount;
    uint8_t columnCount;
    bool rowLocked;
    bool columnLocked;
    bool visible;
    bool valid;

    CAPTRANS_DECODER_CC_708_WindowStyle    window_style;
    CAPTRANS_DECODER_CC_708_PenStyle        pen_style;

    uint8_t                             cur_row;
    uint8_t                             cur_col;

    CAPTRANS_DECODER_CC_708_Cell        *cells;
}CAPTRANS_DECODER_CC_708_Window;

typedef enum CAPTRANS_DECODE_CC_608_Mode_tag
{
    CAPTRANS_DECODE_CC_608_MODE_TEXT,
    CAPTRANS_DECODE_CC_608_MODE_ROLL_UP,
    CAPTRANS_DECODE_CC_608_MODE_PAINT_ON,
    CAPTRANS_DECODE_CC_608_MODE_POP_ON,
}CAPTRANS_DECODE_CC_608_Mode;

#define CAPTRANS_DECODE_CC_608_STYLE_UNDERLINE      0x01U
#define CAPTRANS_DECODE_CC_608_STYLE_ITALIC         0x02U
#define CAPTRANS_DECODE_CC_608_STYLE_DOUBLE_HEIGHT  0x04U


typedef struct CAPTRANS_DECODE_CC_608_Cell_tag
{
    uint8_t foreground;
    uint8_t background;
    uint8_t style_flags;
    uint16_t code;
    bool visible;
}CAPTRANS_DECODE_CC_608_Cell;

typedef struct CAPTRANS_DECODE_CC_608_Decoder_tag
{
    uint8_t sub_channel;
    uint8_t last_code[2U];
    uint32_t open_cue_count;
    CAPTRANS_OUTPUT_CueHandle open_cue_handle[CAPTRANS_DECODE_CC_608_GRID_LINES*CAPTRANS_DECODE_CC_608_GRID_COLUMNS]; /* This is larger than we could possibly need */
    CAPTRANS_OUTPUT_FontHandle font_double_handle;
    CAPTRANS_DECODE_CC_608_Mode mode;
    uint8_t row;
    uint8_t column;
    uint8_t roll_up;
    uint8_t roll_up_row;
    uint8_t foreground;
    uint8_t background;
    uint8_t style_flags;
    CAPTRANS_DECODE_CC_608_Cell page[2U][CAPTRANS_DECODE_CC_608_GRID_LINES][CAPTRANS_DECODE_CC_608_GRID_COLUMNS];
    uint8_t front_page;
    CAPTRANS_OUTPUT_StyleHandle     style_handle_cache[8U][CAPTRANS_DECODE_CC_608_NUM_COLOURS][CAPTRANS_DECODE_CC_608_NUM_COLOURS];
    bool style_handle_cache_styles[8U];
    bool style_handle_cache_foregrounds[CAPTRANS_DECODE_CC_608_NUM_COLOURS];
}CAPTRANS_DECODE_CC_608_Decoder;

typedef struct CAPTRANS_DECODE_CC_708_Decoder_tag
{
    uint8_t* caption_channel_packet_buf;
    uint8_t* service_block_buffer_buf;
    uint8_t* block_data_buffer_buf;
    CAPTRANS_UTILS_Buffer* caption_channel_packet;
    CAPTRANS_UTILS_Buffer* service_block_buffer;
    CAPTRANS_UTILS_Buffer* block_data_buffer;

    uint8_t                         active_window_id;
    CAPTRANS_DECODER_CC_708_Window  window[CAPTRANS_DECODER_CC_708_NUM_WINDOWS];

    uint32_t open_cue_count;
    CAPTRANS_OUTPUT_CueHandle open_cue_handle[CAPTRANS_DECODE_CC_708_MAX_OPEN_CUES];
}CAPTRANS_DECODE_CC_708_Decoder;

typedef struct CAPTRANS_DECODE_CC_Decoder_tag
{
    uint32_t caption_service_number;
    uint32_t video_component_id;
    uint32_t wide_aspect_ratio;
    uint32_t caption_type;
    SYSTEMLANG_ISO639 language;

    CAPTRANS_INPUT_DATA_TYPE data_type;
    CAPTRANS_CONTROL_Handle output_handle;
    CAPTRANS_CONTROL_Handle control_handle;
    CAPTRANS_DECODE_PostCue_func post_cue;

    uint32_t next_region_id;

    CAPTRANS_OUTPUT_FontHandle     default_font_handle;
    CAPTRANS_OUTPUT_ATTRIBUTE_Font default_font;
    CAPTRANS_OUTPUT_StyleHandle    default_style_handle;
    CAPTRANS_OUTPUT_ATTRIBUTE_Style default_style;
    CAPTRANS_OUTPUT_RegionHandle    default_region_handle;
    CAPTRANS_OUTPUT_ATTRIBUTE_Region default_region;

    CAPTRANS_DECODER_CC_QueuedData queued_data[CAPTRANS_DECODER_CC_MAX_QUEUED_DATA];
    uint32_t queued_data_count;

    uint8_t* cea708_cc_data_packet_buf;
    CAPTRANS_UTILS_Buffer* cea708_cc_data_packet;

    uint32_t                        safe_x;
    uint32_t                        safe_y;
    uint32_t                        safe_width;
    uint32_t                        safe_height;

    bool update;

    CAPTRANS_DECODE_CC_608_Decoder  cea608;
    CAPTRANS_DECODE_CC_708_Decoder  cea708;
} CAPTRANS_DECODE_CC_Decoder;

CAPTRANS_STATUS CAPTRANS_DECODE_CC_CEA708_Init(CAPTRANS_DECODE_CC_Decoder *decoder);
CAPTRANS_STATUS CAPTRANS_DECODE_CC_CEA708_Term(CAPTRANS_DECODE_CC_Decoder *decoder);
void CAPTRANS_DECODE_CC_CEA708_ProcessCaption_ClosedCaptionDataPacket(CAPTRANS_DECODE_CC_Decoder *decoder, ClockValue pts);

CAPTRANS_STATUS CAPTRANS_DECODE_CC_CEA608_Init(CAPTRANS_DECODE_CC_Decoder *decoder);
CAPTRANS_STATUS CAPTRANS_DECODE_CC_CEA608_Term(CAPTRANS_DECODE_CC_Decoder *decoder);
void CAPTRANS_DECODE_CC_DecodeField(CAPTRANS_DECODE_CC_Decoder *decoder, uint8_t code_length, uint8_t *code, bool even_field);
void CAPTRANS_DECODE_CC_CEA608_Output(CAPTRANS_DECODE_CC_Decoder *decoder, ClockValue pts);

#endif /* __CAPTRANS_DECODE_CC_PRIVATE_H__ */

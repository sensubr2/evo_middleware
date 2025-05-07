#ifndef __CAPTRANS_DECODE_WEBVTT_PRIVATE_H__
#define __CAPTRANS_DECODE_WEBVTT_PRIVATE_H__

#define CAPTRANS_DECODE_WEBVTT_MAX_INPUT_CHUNK_SIZE 0x1000U
#define CAPTRANS_DECODE_MAX_REGIONS 64U
#define CAPTRANS_DECODE_MAX_REGION_ID_LENGTH 64U
/* TODO: RST: Make this dynamic, or enfroce to prevent buffer overflow */
#define CAPTRANS_DECODE_MAX_CUE_TEXT_LENGTH 512U
#define CAPTRANS_DECODE_WEBVTT_MAX_ANNOTATION 128U
#define CAPTRANS_DECODE_WEBVTT_TIMING_MAX_SETTINGS 16U
#define CAPTRANS_DECODE_WEBVTT_MAX_SETTING_LENGTH 64U

#define CAPTRANS_DECODE_WEBVTT_MAX_SELECTOR_LENGTH 64U
#define CAPTRANS_DECODE_WEBVTT_MAX_SELECTORS 100U
#define CAPTRANS_DECODE_MAX_CLASSES 100U

typedef struct
{
    uint8_t name[CAPTRANS_DECODE_WEBVTT_MAX_SELECTOR_LENGTH];
    CAPTRANS_OUTPUT_StyleHandle style_handle;
}CAPTRANS_DECODE_WEBVTT_SELECTOR;

typedef struct CAPTRANS_DECODE_WEBVTT_Decoder_tag
{
    CAPTRANS_OUTPUT_Handle output_handle;
    CAPTRANS_CONTROL_Handle control_handle;
    CAPTRANS_DECODE_PostCue_func post_cue;
    CAPTRANS_OUTPUT_StyleHandle default_style_handle;
    CAPTRANS_UTILS_ChunkList input_chunk_list;
    int step;
    bool b_need_new_line;
    bool b_new_line;
    bool b_already_collected_line_flag;
    CAPTRANS_OUTPUT_RegionHandle regions[CAPTRANS_DECODE_MAX_REGIONS];
    uint8_t regions_ids[CAPTRANS_DECODE_MAX_REGIONS][CAPTRANS_DECODE_MAX_REGION_ID_LENGTH];
    uint32_t region_count;
    CAPTRANS_OUTPUT_RegionHandle cue_region_handle;
    CAPTRANS_OUTPUT_ATTRIBUTE_Cue cue_attributes;
    uint8_t cue_text[CAPTRANS_DECODE_MAX_CUE_TEXT_LENGTH];
    uint32_t cue_text_length;
    CAPTRANS_DECODE_WEBVTT_SELECTOR class_selector[CAPTRANS_DECODE_WEBVTT_MAX_SELECTORS];
    uint32_t class_selector_count;
    CAPTRANS_OUTPUT_Time cue_start_time;
    CAPTRANS_OUTPUT_Time cue_end_time;
}CAPTRANS_DECODE_WEBVTT_Decoder;

typedef enum
{
    CAPTRANS_DECODE_WEBVTT_InternalNodeObject_Type_Unknown,
    CAPTRANS_DECODE_WEBVTT_InternalNodeObject_Type_Class,
    CAPTRANS_DECODE_WEBVTT_InternalNodeObject_Type_Italic,
    CAPTRANS_DECODE_WEBVTT_InternalNodeObject_Type_Bold,
    CAPTRANS_DECODE_WEBVTT_InternalNodeObject_Type_Underline,
    CAPTRANS_DECODE_WEBVTT_InternalNodeObject_Type_Ruby,
    CAPTRANS_DECODE_WEBVTT_InternalNodeObject_Type_RubyText,
    CAPTRANS_DECODE_WEBVTT_InternalNodeObject_Type_Voice,
    CAPTRANS_DECODE_WEBVTT_InternalNodeObject_Type_Language,
    CAPTRANS_DECODE_WEBVTT_InternalNodeObject_Type_Text,
    CAPTRANS_DECODE_WEBVTT_InternalNodeObject_Type_Timestamp
}CAPTRANS_DECODE_WEBVTT_InternalNodeObject_Type;

typedef struct CAPTRANS_DECODE_WEBVTT_InternalNodeObject_tag
{
    CAPTRANS_DECODE_WEBVTT_InternalNodeObject_Type type;
    uint8_t *classes[CAPTRANS_DECODE_MAX_CLASSES];
    uint32_t classes_length;
    uint8_t *text;
    xint64_t timestamp;

    struct CAPTRANS_DECODE_WEBVTT_InternalNodeObject_tag* next_sibling;
    struct CAPTRANS_DECODE_WEBVTT_InternalNodeObject_tag* child;
    struct CAPTRANS_DECODE_WEBVTT_InternalNodeObject_tag* parent;
}CAPTRANS_DECODE_WEBVTT_InternalNodeObject;

typedef struct
{
    uint8_t *property;
    uint8_t *value;
    uint32_t value_length;
}CAPTRANS_DECODE_WEBVTT_CSS_DECLARATION;

typedef struct
{
    uint32_t selector_count;
    uint8_t *selector[100];
    uint32_t declaration_count;
    CAPTRANS_DECODE_WEBVTT_CSS_DECLARATION declaration[100];
}CAPTRANS_DECODE_WEBVTT_CSS_SELECTION;



typedef struct
{
    uint32_t selection_count;
    CAPTRANS_DECODE_WEBVTT_CSS_SELECTION selection[100];
}CAPTRANS_DECODE_WEBVTT_CSS_SELECTIONS;


void CAPTRANS_DECODE_WEBVTT_ProcessInputChunkList(CAPTRANS_DECODE_WEBVTT_Decoder *aDecoder);
void CAPTRANS_DECODE_WEBVTT_ParseStyle(CAPTRANS_DECODE_WEBVTT_Decoder *aDecoder, const uint8_t *input, uint32_t input_length);
void CAPTRANS_DECODE_WEBVTT_OutputCue(const CAPTRANS_DECODE_WEBVTT_Decoder* aDecoder, const CAPTRANS_DECODE_WEBVTT_InternalNodeObject *result);

#endif /* __CAPTRANS_DECODE_WEBVTT_PRIVATE_H__ */

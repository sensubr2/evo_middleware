#ifndef __CAPTRANS_DECODE_WEBVTT_LEXER_H__
#define __CAPTRANS_DECODE_WEBVTT_LEXER_H__

typedef enum CAPTRANS_DECODE_WEBVTT_Step_tag
{
    CAPTRANS_DECODE_WEBVTT_STEP_FIND_WEBVTT,
    CAPTRANS_DECODE_WEBVTT_STEP_HEADER,
    CAPTRANS_DECODE_WEBVTT_STEP_META_DATA_HEADER_LOOP,
    CAPTRANS_DECODE_WEBVTT_STEP_CUE_LOOP,
    CAPTRANS_DECODE_WEBVTT_STEP_CUE_CREATION,
    CAPTRANS_DECODE_WEBVTT_STEP_TIMINGS,
    CAPTRANS_DECODE_WEBVTT_STEP_CUE_TEXT_LOOP,
    CAPTRANS_DECODE_WEBVTT_STEP_CUE_TEXT_PROCESSING,
    CAPTRANS_DECODE_WEBVTT_STEP_BAD_CUE,
    CAPTRANS_DECODE_WEBVTT_STEP_BAD_CUE_LOOP,
    CAPTRANS_DECODE_WEBVTT_STEP_END,
}CAPTRANS_DECODE_WEBVTT_Step;

typedef enum
{
    CAPTRANS_DECODE_WEBVTT_TIMMING_MostSignificantUnit_minutes,
    CAPTRANS_DECODE_WEBVTT_TIMMING_MostSignificantUnit_hours
}CAPTRANS_DECODE_WEBVTT_TIMMING_MostSignificantUnit;

typedef enum
{
    CAPTRANS_DECODE_WEBVTT_CueTextTokenType_Unknown,
    CAPTRANS_DECODE_WEBVTT_CueTextTokenType_String,
    CAPTRANS_DECODE_WEBVTT_CueTextTokenType_StartTag,
    CAPTRANS_DECODE_WEBVTT_CueTextTokenType_EndTag,
    CAPTRANS_DECODE_WEBVTT_CueTextTokenType_Timestamp,
}CAPTRANS_DECODE_WEBVTT_CueTextTokenType;

typedef struct CAPTRANS_DECODE_WEBVTT_CueTextToken_tag
{
    CAPTRANS_DECODE_WEBVTT_CueTextTokenType type;
    uint8_t tag_name[5];
    uint8_t annotation[CAPTRANS_DECODE_WEBVTT_MAX_ANNOTATION];
    uint8_t *classes[CAPTRANS_DECODE_MAX_CLASSES];
    uint32_t classes_length;
    uint8_t result[CAPTRANS_DECODE_MAX_CUE_TEXT_LENGTH];
    uint32_t result_length;
}CAPTRANS_DECODE_WEBVTT_CueTextToken;

typedef enum
{
    CAPTRANS_DECODE_WEBVTT_TOKENIZER_data_state,
    CAPTRANS_DECODE_WEBVTT_TOKENIZER_escape_state,
    CAPTRANS_DECODE_WEBVTT_TOKENIZER_tag_state,
    CAPTRANS_DECODE_WEBVTT_TOKENIZER_start_tag_state,
    CAPTRANS_DECODE_WEBVTT_TOKENIZER_start_tag_class_state,
    CAPTRANS_DECODE_WEBVTT_TOKENIZER_start_tag_annotation_state,
    CAPTRANS_DECODE_WEBVTT_TOKENIZER_end_tag_state,
    CAPTRANS_DECODE_WEBVTT_TOKENIZER_timestamp_tag_state,
}CAPTRANS_DECODE_WEBVTT_TOKENIZER_State;


PRIVATE void CAPTRANS_DECODE_WEBVTT_CueTextProcessing(const CAPTRANS_DECODE_WEBVTT_Decoder *aDecoder, const uint8_t* input, uint32_t input_length, CAPTRANS_DECODE_WEBVTT_InternalNodeObject *result);
PRIVATE void CAPTRANS_DECODE_WEBVTT_ParseRegion(const CAPTRANS_DECODE_WEBVTT_Decoder *aDecoder, const uint8_t *input, uint32_t input_length, CAPTRANS_OUTPUT_ATTRIBUTE_Region *region);
PRIVATE bool CAPTRANS_DECODE_WEBVTT_ParseAPercentageString(const uint8_t *input, uint32_t input_length, float *percentage);
PRIVATE bool CAPTRANS_DECODE_WEBVTT_ParseTimings(CAPTRANS_DECODE_WEBVTT_Decoder *aDecoder, const uint8_t *line, uint32_t line_length);
PRIVATE bool CAPTRANS_DECODE_WEBVTT_CollectTimestamp(const uint8_t* input, uint32_t input_length, uint32_t *position, xint64_t *timestamp);

#endif /* __CAPTRANS_DECODE_WEBVTT_LEXER_H__ */

#ifndef __CAPTRANS_DECODE_TTML_PRIVATE_H__
#define __CAPTRANS_DECODE_TTML_PRIVATE_H__

#define CAPTRANS_DECODE_TTML_MAX_PREFIX_LEN 16U

typedef struct CAPTRANS_DECODE_TTML_Context_tag
{
    char tt_prefix[CAPTRANS_DECODE_TTML_MAX_PREFIX_LEN];
    char ttp_prefix[CAPTRANS_DECODE_TTML_MAX_PREFIX_LEN];
    char tts_prefix[CAPTRANS_DECODE_TTML_MAX_PREFIX_LEN];
    char ttm_prefix[CAPTRANS_DECODE_TTML_MAX_PREFIX_LEN];
    char profile_prefix[CAPTRANS_DECODE_TTML_MAX_PREFIX_LEN];
    char feature_prefix[CAPTRANS_DECODE_TTML_MAX_PREFIX_LEN];
    char extension_prefix[CAPTRANS_DECODE_TTML_MAX_PREFIX_LEN];
    char smpte_prefix[CAPTRANS_DECODE_TTML_MAX_PREFIX_LEN];

    bool valid;

    xint64_t begin_time;
    xint64_t end_time;

    xint64_t sibling_begin_time;
}CAPTRANS_DECODE_TTML_Context;

typedef struct CAPTRANS_DECODE_TTML_Decoder_tag
{
    CAPTRANS_OUTPUT_Handle output_handle;
    CAPTRANS_CONTROL_Handle control_handle;
    CAPTRANS_DECODE_PostCue_func post_cue;
    CAPTRANS_OUTPUT_StyleHandle default_style_handle;

    uint32_t frame_rate;
    uint32_t tick_rate;
}CAPTRANS_DECODE_TTML_Decoder;

#endif /* __CAPTRANS_DECODE_TTML_PRIVATE_H__ */

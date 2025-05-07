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


SYSTEM_STATUS OUTPUT_GetRefCount(uint32_t handle, uint32_t *ref_count);

/*****************************************************************************/
/**                                                                         **/
/**                                Test Data                                **/
/**                                                                         **/
/*****************************************************************************/
#define NUM_TEST_CAPTIONS 6U
#define NUM_TEST_FONT_ATTRIBUTES 3U
#define NUM_TEST_STYLE_ATTRIBUTES 5U
#define NUM_TEST_CUE_ATTRIBUTES 6U
#define NUM_TEST_REGION_ATTRIBUTES 4U
                                   /* red   green blue transparency*/
#define TEST_COLOR_WHITE              {255U, 255U, 255U,  255U}
#define TEST_COLOR_BLACK              {  0U,   0U,   0U,  255U}
#define TEST_COLOR_GRAY              {200U, 200U, 200U,  200U}

                                  /*thickness blur     colour */
#define TEST_TEXT_OUTLINE_A          {2U,      2U, TEST_COLOR_WHITE} /* Murphy: The unit should be px? */
#define TEST_TEXT_OUTLINE_B          {4U,      0U, TEST_COLOR_BLACK}
                                  /*h_shadow v_shadow blur     color*/
#define TEST_TEXT_SHADOW_A             {0,       0,    0U, TEST_COLOR_GRAY}
#define TEST_TEXT_SHADOW_B             {2,       2,    0U, TEST_COLOR_GRAY}
#define TEST_TEXT_SHADOW_C             {1,       2,    0U, TEST_COLOR_BLACK}

#define TEST_START_TIME {{100U, 10U}, 0}
#define TEST_END_TIME {{110U, 20U}, 0}

const uint8_t* f_test_OUTPUT_captions_utf8[NUM_TEST_CAPTIONS] =
{
    (const uint8_t*)"I'd rather have my heart broken, than break one.",
    (const uint8_t*)"You can't have everything. Where would you put it?",
    (const uint8_t*)"He who waits on God never waits too long.",
    (const uint8_t*)"Love the art in yourself, not yourself in the art.",
    (const uint8_t*)"I wasn't kissing her, I was whispering in her mouth.",
    (const uint8_t*)"Through humor, you can soften some of the worst blows that life delivers. And once you find laughter, no matter how painful your situation might be, you can survive it."
};

CAPTRANS_OUTPUT_ATTRIBUTE_Font f_test_OUTPUT_font_attributes[NUM_TEST_FONT_ATTRIBUTES] =
{
/*       font family                                        font size   font width  font style                                  bold     */
    {(const uint8_t*)"arial,sans-serif",                    12U,        12U,        CAPTRANS_OUTPUT_STYLE_FONT_STYLE_Normal,    false},
    {(const uint8_t*)"\"Times_New_Roman\",Georgia,Serif",   10U,        10U,        CAPTRANS_OUTPUT_STYLE_FONT_STYLE_Italic,    true},
    {(const uint8_t*)"\"Teletext\",monospace,sans-serif",   30U,        30U,        CAPTRANS_OUTPUT_STYLE_FONT_STYLE_Normal,    false}
};

CAPTRANS_OUTPUT_ATTRIBUTE_Style f_test_OUTPUT_style_attributes[NUM_TEST_STYLE_ATTRIBUTES] =
{
/*   parent_style_handle        font_handle                     flags                             colour          background                visibility                                 text decoration                         text outline          text shadow      wrap */
    {CAPTRANS_HANDLE_INVALID, CAPTRANS_HANDLE_INVALID, CAPTRANS_OUTPUT_STYLE_FLAGS_COLOUR,         TEST_COLOR_WHITE, TEST_COLOR_BLACK, CAPTRANS_OUTPUT_STYLE_Visibility_Visible, CAPTRANS_OUTPUT_STYLE_TextDecoration_UnDef,       TEST_TEXT_OUTLINE_A, TEST_TEXT_SHADOW_A, true },
    {CAPTRANS_HANDLE_INVALID, CAPTRANS_HANDLE_INVALID, CAPTRANS_OUTPUT_STYLE_FLAGS_BACKGROUND,     TEST_COLOR_WHITE, TEST_COLOR_BLACK, CAPTRANS_OUTPUT_STYLE_Visibility_Visible, CAPTRANS_OUTPUT_STYLE_TextDecoration_Underline,   TEST_TEXT_OUTLINE_A, TEST_TEXT_SHADOW_C, true },
    {CAPTRANS_HANDLE_INVALID, CAPTRANS_HANDLE_INVALID, CAPTRANS_OUTPUT_STYLE_FLAGS_VISIBILITY,     TEST_COLOR_WHITE, TEST_COLOR_GRAY,  CAPTRANS_OUTPUT_STYLE_Visibility_Hidden,  CAPTRANS_OUTPUT_STYLE_TextDecoration_Overline,    TEST_TEXT_OUTLINE_B, TEST_TEXT_SHADOW_A, false},
    {CAPTRANS_HANDLE_INVALID, CAPTRANS_HANDLE_INVALID, CAPTRANS_OUTPUT_STYLE_FLAGS_TEXTDECORATION, TEST_COLOR_BLACK, TEST_COLOR_WHITE, CAPTRANS_OUTPUT_STYLE_Visibility_Visible, CAPTRANS_OUTPUT_STYLE_TextDecoration_LineThrough, TEST_TEXT_OUTLINE_B, TEST_TEXT_SHADOW_B, true },
    {CAPTRANS_HANDLE_INVALID, CAPTRANS_HANDLE_INVALID, CAPTRANS_OUTPUT_STYLE_FLAGS_TEXTOUTLINE,    TEST_COLOR_BLACK, TEST_COLOR_GRAY,  CAPTRANS_OUTPUT_STYLE_Visibility_Hidden,  CAPTRANS_OUTPUT_STYLE_TextDecoration_Blink,       TEST_TEXT_OUTLINE_B, TEST_TEXT_SHADOW_B, true }
};

CAPTRANS_OUTPUT_ATTRIBUTE_CueInternal f_test_OUTPUT_cue_attributes[NUM_TEST_CUE_ATTRIBUTES] =
{
    /*   leftToRight                vertical                        snapToLInes line position size            align                        region handle  start time            end time      */
        {{true,  CAPTRANS_OUTPUT_WritingDirection_Horizontal,          true,    0U,   0U,   10U, CAPTRANS_OUTPUT_CUE_Align_Start},  CAPTRANS_HANDLE_INVALID,  TEST_START_TIME, TEST_END_TIME},
        {{true,  CAPTRANS_OUTPUT_WritingDirection_Horizontal,          true,   10U,  10U,   11U, CAPTRANS_OUTPUT_CUE_Align_Middle}, CAPTRANS_HANDLE_INVALID,  TEST_START_TIME, TEST_END_TIME},
        {{false, CAPTRANS_OUTPUT_WritingDirection_UnDef,               true,   20U,  20U,   12U, CAPTRANS_OUTPUT_CUE_Align_End}, CAPTRANS_HANDLE_INVALID,  TEST_START_TIME, TEST_END_TIME},
        {{true,  CAPTRANS_OUTPUT_WritingDirection_Horizontal,          true,   30U,  30U,   13U, CAPTRANS_OUTPUT_CUE_Align_Left},   CAPTRANS_HANDLE_INVALID,  TEST_START_TIME, TEST_END_TIME},
        {{true,  CAPTRANS_OUTPUT_WritingDirection_VerticalGrowingLeft, true,   40U,  40U,   14U, CAPTRANS_OUTPUT_CUE_Align_Right},  CAPTRANS_HANDLE_INVALID,  TEST_START_TIME, TEST_END_TIME},
        {{true,  CAPTRANS_OUTPUT_WritingDirection_VerticalGrowingRight,true,   50U,  50U,   15U, CAPTRANS_OUTPUT_CUE_Align_UnDef},  CAPTRANS_HANDLE_INVALID,  TEST_START_TIME, TEST_END_TIME}
};

CAPTRANS_OUTPUT_ATTRIBUTE_Region f_test_OUTPUT_region_attributes[NUM_TEST_REGION_ATTRIBUTES] =
{
/*  style handle                region_id                   width   height  lines   AnchorX AnchorY ViewportAnchorX viewportAnchorY     scroll                                  language            hard_of_heaing  aspect_width    aspect_height*/
    {CAPTRANS_HANDLE_INVALID,   (const uint8_t*)"region01", 100U,   500U,   50U,    0U,     0U,     0U,             0U,                 CAPTRANS_OUTPUT_REGION_Scroll_Unset,    SYSTEMLANG_NONE,    false,          1U,             1U},
    {CAPTRANS_HANDLE_INVALID,   (const uint8_t*)"region02",  80U,   300U,   30U,    0U,     100U,   0U,             0U,                 CAPTRANS_OUTPUT_REGION_Scroll_Unset,    SYSTEMLANG_NONE,    false,          1U,             1U},
    {CAPTRANS_HANDLE_INVALID,   (const uint8_t*)"region03",  60U,   600U,   60U,    100U,   0U,     10U,            0U,                 CAPTRANS_OUTPUT_REGION_Scroll_Up,       SYSTEMLANG_NONE,    false,          1U,             1U},
    {CAPTRANS_HANDLE_INVALID,   (const uint8_t*)"region04",  50U,   400U,   40U,    0U,     50U,    0U,             0U,                 CAPTRANS_OUTPUT_REGION_Scroll_Up,       SYSTEMLANG_NONE,    false,          1U,             1U}
};

/**
 * @brief CAPTRANS_OUTPUT_TEST_fontHandling
 */
 void CAPTRANS_OUTPUT_TEST_fontHandlingSucceed(void)
{
    SYSTEM_STATUS status;
    CAPTRANS_OUTPUT_ATTRIBUTE_Font font_attributes;
    CAPTRANS_OUTPUT_FontHandle font_handle = CAPTRANS_HANDLE_INVALID;
    CAPTRANS_OUTPUT_Handle output_handle = CAPTRANS_HANDLE_INVALID;

    DIAG_DECLARE_FUNCTION("CAPTRANS_OUTPUT_TEST_fontHandling");
    DIAG_LOG_FN_ENTRY(CAPTRANS_TEST_LogID);

    status = CAPTRANS_OUTPUT_Init(&output_handle);
    CAPTRANS_TEST_CU_ASSERT_STATUS(status, CAPTRANS_STATUS_OK);

    status = CAPTRANS_OUTPUT_addFont(output_handle, &font_handle);
    CAPTRANS_TEST_CU_ASSERT_STATUS(status, CAPTRANS_STATUS_OK);

    status = CAPTRANS_OUTPUT_setFontAttributes(font_handle, &f_test_OUTPUT_font_attributes[0U]);
    CAPTRANS_TEST_CU_ASSERT_STATUS(status, CAPTRANS_STATUS_OK);
    status = CAPTRANS_OUTPUT_getFontAttributes(font_handle, &font_attributes);
    CAPTRANS_TEST_CU_ASSERT_STATUS(status, CAPTRANS_STATUS_OK);
    CAPTRANS_TEST_CU_ASSERT_EQUAL_UINT(f_test_OUTPUT_font_attributes[0U].size, font_attributes.size);
    CAPTRANS_TEST_CU_ASSERT_EQUAL_INT(f_test_OUTPUT_font_attributes[0U].bold, font_attributes.bold);
    CAPTRANS_TEST_CU_ASSERT_EQUAL_UINT(f_test_OUTPUT_font_attributes[0U].font_style, font_attributes.font_style);
    CAPTRANS_TEST_CU_ASSERT_STRING(f_test_OUTPUT_font_attributes[0U].family, font_attributes.family);

    status = CAPTRANS_OUTPUT_removeFont(font_handle);
    CAPTRANS_TEST_CU_ASSERT_STATUS(status, CAPTRANS_STATUS_OK);

    status = CAPTRANS_OUTPUT_Term(output_handle);
    CAPTRANS_TEST_CU_ASSERT_STATUS(status, CAPTRANS_STATUS_OK);
    DIAG_LOG_FN_EXIT(CAPTRANS_TEST_LogID, 0);
}


/**
 * @brief CAPTRANS_OUTPUT_TEST_fontHandling
 */
 void CAPTRANS_OUTPUT_TEST_fontHandlingFail(void)
{
    SYSTEM_STATUS status;

    DIAG_DECLARE_FUNCTION("CAPTRANS_OUTPUT_TEST_fontHandlingFail");
    DIAG_LOG_FN_ENTRY(CAPTRANS_TEST_LogID);

    status = CAPTRANS_OUTPUT_Init(NULL);
    CAPTRANS_TEST_CU_ASSERT_NOT_STATUS(status, CAPTRANS_STATUS_OK);

    status = CAPTRANS_OUTPUT_addFont(CAPTRANS_HANDLE_INVALID, NULL);
    CAPTRANS_TEST_CU_ASSERT_NOT_STATUS(status, CAPTRANS_STATUS_OK);

    status = CAPTRANS_OUTPUT_setFontAttributes(CAPTRANS_HANDLE_INVALID, NULL);
    CAPTRANS_TEST_CU_ASSERT_NOT_STATUS(status, CAPTRANS_STATUS_OK);

    status = CAPTRANS_OUTPUT_getFontAttributes(CAPTRANS_HANDLE_INVALID, NULL);
    CAPTRANS_TEST_CU_ASSERT_NOT_STATUS(status, CAPTRANS_STATUS_OK);

    status = CAPTRANS_OUTPUT_Term(CAPTRANS_HANDLE_INVALID);
    CAPTRANS_TEST_CU_ASSERT_NOT_STATUS(status, CAPTRANS_STATUS_OK);

    DIAG_LOG_FN_EXIT(CAPTRANS_TEST_LogID, 0);
}

/**
 * @brief CAPTRANS_OUTPUT_TEST_styleHandling
 */
 void CAPTRANS_OUTPUT_TEST_styleHandlingSucceed(void)
{
    SYSTEM_STATUS status;
    CAPTRANS_OUTPUT_ATTRIBUTE_Style l_attributes;
    CAPTRANS_OUTPUT_FontHandle l_handle = CAPTRANS_HANDLE_INVALID;
    int is_equal = -1;
    CAPTRANS_OUTPUT_Handle output_handle = CAPTRANS_HANDLE_INVALID;
    CAPTRANS_OUTPUT_FontHandle font_handle = CAPTRANS_HANDLE_INVALID;

    DIAG_DECLARE_FUNCTION("CAPTRANS_OUTPUT_TEST_styleHandling");
    DIAG_LOG_FN_ENTRY(CAPTRANS_TEST_LogID);

    status = CAPTRANS_OUTPUT_Init(&output_handle);
    CAPTRANS_TEST_CU_ASSERT_STATUS(status, CAPTRANS_STATUS_OK);

    status = CAPTRANS_OUTPUT_addStyle(output_handle, &l_handle);
    CAPTRANS_TEST_CU_ASSERT_STATUS(status, CAPTRANS_STATUS_OK);

    status = CAPTRANS_OUTPUT_addFont(output_handle, &font_handle);
    CAPTRANS_TEST_CU_ASSERT_STATUS(status, CAPTRANS_STATUS_OK);

    f_test_OUTPUT_style_attributes[0U].font_handle = font_handle;

    status = CAPTRANS_OUTPUT_setStyleAttributes(l_handle, &f_test_OUTPUT_style_attributes[0U]);
    CAPTRANS_TEST_CU_ASSERT_STATUS(status, CAPTRANS_STATUS_OK);

    status = CAPTRANS_OUTPUT_getStyleAttributes(l_handle, &l_attributes);
    CAPTRANS_TEST_CU_ASSERT_STATUS(status, CAPTRANS_STATUS_OK);

    is_equal = memcmp(&l_attributes, &f_test_OUTPUT_style_attributes[0U], sizeof(CAPTRANS_OUTPUT_ATTRIBUTE_Style));
    CAPTRANS_TEST_CU_ASSERT_EQUAL_INT(0, is_equal);

    status = CAPTRANS_OUTPUT_removeStyle(l_handle);
    CAPTRANS_TEST_CU_ASSERT_STATUS(status, CAPTRANS_STATUS_OK);

    f_test_OUTPUT_style_attributes[0U].font_handle = CAPTRANS_HANDLE_INVALID;

    status = CAPTRANS_OUTPUT_Term(output_handle);
    CAPTRANS_TEST_CU_ASSERT_STATUS(status, CAPTRANS_STATUS_OK);

    DIAG_LOG_FN_EXIT(CAPTRANS_TEST_LogID, 0);
}

/**
 * @brief CAPTRANS_OUTPUT_TEST_styleHandling
 */
 void CAPTRANS_OUTPUT_TEST_styleHandlingFail(void)
{
    SYSTEM_STATUS status;

    DIAG_DECLARE_FUNCTION("CAPTRANS_OUTPUT_TEST_styleHandlingFail");
    DIAG_LOG_FN_ENTRY(CAPTRANS_TEST_LogID);

    status = CAPTRANS_OUTPUT_addStyle(CAPTRANS_HANDLE_INVALID, NULL);
    CAPTRANS_TEST_CU_ASSERT_NOT_STATUS(status, CAPTRANS_STATUS_OK);

    status = CAPTRANS_OUTPUT_setStyleAttributes(CAPTRANS_HANDLE_INVALID, NULL);
    CAPTRANS_TEST_CU_ASSERT_NOT_STATUS(status, CAPTRANS_STATUS_OK);

    status = CAPTRANS_OUTPUT_getStyleAttributes(CAPTRANS_HANDLE_INVALID, NULL);
    CAPTRANS_TEST_CU_ASSERT_NOT_STATUS(status, CAPTRANS_STATUS_OK);

    DIAG_LOG_FN_EXIT(CAPTRANS_TEST_LogID, 0);

}

/**
 * @brief CAPTRANS_OUTPUT_TEST_cueHandline
 */
 void CAPTRANS_OUTPUT_TEST_cueHandlingSucceed(void)
{
    SYSTEM_STATUS status;
    CAPTRANS_OUTPUT_CueHandle l_handle = CAPTRANS_HANDLE_INVALID;
    CAPTRANS_OUTPUT_CueHandle cloned_handle = CAPTRANS_HANDLE_INVALID;
    CAPTRANS_OUTPUT_RegionHandle region_handle = CAPTRANS_HANDLE_INVALID;
    CAPTRANS_OUTPUT_StyleHandle style_handle = CAPTRANS_HANDLE_INVALID;
    CAPTRANS_OUTPUT_Span l_span_data;
    uint32_t i;
    uint32_t num_spans = 0U;
    int is_equal = -1;
    CAPTRANS_OUTPUT_Handle output_handle = CAPTRANS_HANDLE_INVALID;
    CAPTRANS_OUTPUT_Time cue_present_time;
    CAPTRANS_OUTPUT_Time test_start_time = TEST_START_TIME;
    CAPTRANS_OUTPUT_Time test_end_time = TEST_END_TIME;
    CAPTRANS_OUTPUT_Span *p_span_list = NULL;
    CAPTRANS_OUTPUT_ATTRIBUTE_Cue l_attributes;
    CAPTRANS_OUTPUT_ATTRIBUTE_Cue cloned_attributes;

    DIAG_DECLARE_FUNCTION("CAPTRANS_OUTPUT_TEST_cueHandlingSucceed");
    DIAG_LOG_FN_ENTRY(CAPTRANS_TEST_LogID);

    status = CAPTRANS_OUTPUT_Init(&output_handle);
    CAPTRANS_TEST_CU_ASSERT_STATUS(status, CAPTRANS_STATUS_OK);

    status = CAPTRANS_OUTPUT_addStyle(output_handle, &style_handle);
    CAPTRANS_TEST_CU_ASSERT_STATUS(status, CAPTRANS_STATUS_OK);

    status = CAPTRANS_OUTPUT_addCue(output_handle, &f_test_OUTPUT_cue_attributes[0U].attribute, &l_handle);
    CAPTRANS_TEST_CU_ASSERT_STATUS(status, CAPTRANS_STATUS_OK);

    status = CAPTRANS_OUTPUT_setCueStartTime(l_handle, &f_test_OUTPUT_cue_attributes[0U].start_time);
    CAPTRANS_TEST_CU_ASSERT_STATUS(status, CAPTRANS_STATUS_OK);

    status = CAPTRANS_OUTPUT_setCueEndTime(l_handle, &f_test_OUTPUT_cue_attributes[0U].end_time);
    CAPTRANS_TEST_CU_ASSERT_STATUS(status, CAPTRANS_STATUS_OK);

    status = CAPTRANS_OUTPUT_getCueAttributes(l_handle, &l_attributes);
    CAPTRANS_TEST_CU_ASSERT_STATUS(status, CAPTRANS_STATUS_OK);

    is_equal = memcmp(&l_attributes, &f_test_OUTPUT_cue_attributes[0U].attribute, sizeof(CAPTRANS_OUTPUT_ATTRIBUTE_Cue));
    CAPTRANS_TEST_CU_ASSERT_STATUS(0, is_equal);

    for (i = 0U; i < NUM_TEST_CAPTIONS; i++)
    {
        l_span_data.utf8_text = f_test_OUTPUT_captions_utf8[i];
        l_span_data.style_handle = style_handle;

        status = CAPTRANS_OUTPUT_addSpan(l_handle, &l_span_data);
        CAPTRANS_TEST_CU_ASSERT_STATUS(status, CAPTRANS_STATUS_OK);
    }

    status = CAPTRANS_OUTPUT_getNumSpans(l_handle, &num_spans);
    CAPTRANS_TEST_CU_ASSERT_STATUS(status, CAPTRANS_STATUS_OK);
    CAPTRANS_TEST_CU_ASSERT_EQUAL_UINT(num_spans, NUM_TEST_CAPTIONS);

    p_span_list = MEMMAN_API_AllocStaticP(p_captrans_test_mem_pool_handle, num_spans*sizeof(CAPTRANS_OUTPUT_Span));
    status = CAPTRANS_OUTPUT_getSpan(l_handle, num_spans, p_span_list);
    CAPTRANS_TEST_CU_ASSERT_STATUS(status, CAPTRANS_STATUS_OK);

    for (i = 0U; i < num_spans; i++)
    {
        CAPTRANS_TEST_CU_ASSERT_STRING((const char*)p_span_list[i].utf8_text, (const char*)f_test_OUTPUT_captions_utf8[i]);
        CAPTRANS_TEST_CU_ASSERT_EQUAL_UINT(p_span_list[i].style_handle, style_handle);
    }

    (void)MEMMAN_API_FreeStaticP(p_captrans_test_mem_pool_handle, p_span_list);
    status = CAPTRANS_OUTPUT_addRegion(output_handle, &region_handle);
    CAPTRANS_TEST_CU_ASSERT_STATUS(status, CAPTRANS_STATUS_OK);

    status = CAPTRANS_OUTPUT_setCueInRegion(l_handle, region_handle);
    CAPTRANS_TEST_CU_ASSERT_STATUS(status, CAPTRANS_STATUS_OK);

    status = CAPTRANS_OUTPUT_getCueInRegion(l_handle, &region_handle);
    CAPTRANS_TEST_CU_ASSERT_STATUS(status, CAPTRANS_STATUS_OK);

    status = CAPTRANS_OUTPUT_getCueStartTime(l_handle, &cue_present_time);
    CAPTRANS_TEST_CU_ASSERT_STATUS(status, CAPTRANS_STATUS_OK);
    is_equal = memcmp(&cue_present_time, &test_start_time, sizeof(CAPTRANS_OUTPUT_Time));
    CAPTRANS_TEST_CU_ASSERT_EQUAL_INT(0, is_equal);

    status = CAPTRANS_OUTPUT_getCueEndTime(l_handle, &cue_present_time);
    CAPTRANS_TEST_CU_ASSERT_STATUS(status, CAPTRANS_STATUS_OK);
    is_equal = memcmp(&cue_present_time, &test_end_time, sizeof(CAPTRANS_OUTPUT_Time));
    CAPTRANS_TEST_CU_ASSERT_EQUAL_INT(0, is_equal);

    test_start_time.pts.high = 101U;
    test_start_time.pts.low = 11U;
    test_start_time.ms = i64one;

    status = CAPTRANS_OUTPUT_setCueStartTime(l_handle, &test_start_time);
    CAPTRANS_TEST_CU_ASSERT_STATUS(status, CAPTRANS_STATUS_OK);

    memset(&cue_present_time, 0x00, sizeof(CAPTRANS_OUTPUT_Time));
    status = CAPTRANS_OUTPUT_getCueStartTime(l_handle, &cue_present_time);
    CAPTRANS_TEST_CU_ASSERT_STATUS(status, CAPTRANS_STATUS_OK);
    is_equal = memcmp(&cue_present_time, &test_start_time, sizeof(CAPTRANS_OUTPUT_Time));
    CAPTRANS_TEST_CU_ASSERT_EQUAL_INT(0, is_equal);

    test_end_time.pts.high = 111U;
    test_end_time.pts.low = 21U;
    test_end_time.ms = i64one;

    memcpy(&cue_present_time, &test_start_time, sizeof(CAPTRANS_OUTPUT_Time));
    status = CAPTRANS_OUTPUT_setCueEndTime(l_handle, &test_end_time);
    CAPTRANS_TEST_CU_ASSERT_STATUS(status, CAPTRANS_STATUS_OK);

    memset(&cue_present_time, 0x00, sizeof(CAPTRANS_OUTPUT_Time));
    status = CAPTRANS_OUTPUT_getCueEndTime(l_handle, &cue_present_time);
    CAPTRANS_TEST_CU_ASSERT_STATUS(status, CAPTRANS_STATUS_OK);
    is_equal = memcmp(&cue_present_time, &test_end_time, sizeof(CAPTRANS_OUTPUT_Time));
    CAPTRANS_TEST_CU_ASSERT_EQUAL_INT(0, is_equal);

    status = CAPTRANS_OUTPUT_cloneCue(l_handle, &cloned_handle);
    CAPTRANS_TEST_CU_ASSERT_STATUS(status, CAPTRANS_STATUS_OK);
    status = CAPTRANS_OUTPUT_getCueAttributes(l_handle, &l_attributes);
    CAPTRANS_TEST_CU_ASSERT_STATUS(status, CAPTRANS_STATUS_OK);
    status = CAPTRANS_OUTPUT_getCueAttributes(cloned_handle, &cloned_attributes);
    CAPTRANS_TEST_CU_ASSERT_STATUS(status, CAPTRANS_STATUS_OK);
    is_equal = memcmp(&l_attributes, &cloned_attributes, sizeof(CAPTRANS_OUTPUT_ATTRIBUTE_Cue));
    CAPTRANS_TEST_CU_ASSERT_EQUAL_INT(0, is_equal);

    status = CAPTRANS_OUTPUT_removeCue(l_handle);
    CAPTRANS_TEST_CU_ASSERT_STATUS(status, CAPTRANS_STATUS_OK);

    status = CAPTRANS_OUTPUT_Term(output_handle);
    CAPTRANS_TEST_CU_ASSERT_STATUS(status, CAPTRANS_STATUS_OK);

    DIAG_LOG_FN_EXIT(CAPTRANS_TEST_LogID, 0);
}

/**
 * @brief CAPTRANS_OUTPUT_TEST_cueHandline
 */
 void CAPTRANS_OUTPUT_TEST_cueHandlingFail(void)
{
    SYSTEM_STATUS status;

    DIAG_DECLARE_FUNCTION("CAPTRANS_OUTPUT_TEST_cueHandlingFail");
    DIAG_LOG_FN_ENTRY(CAPTRANS_TEST_LogID);

    status = CAPTRANS_OUTPUT_Init(NULL);
    CAPTRANS_TEST_CU_ASSERT_NOT_STATUS(status, CAPTRANS_STATUS_OK);

    status = CAPTRANS_OUTPUT_addCue(CAPTRANS_HANDLE_INVALID, NULL, NULL);
    CAPTRANS_TEST_CU_ASSERT_NOT_STATUS(status, CAPTRANS_STATUS_OK);

    status = CAPTRANS_OUTPUT_cloneCue(CAPTRANS_HANDLE_INVALID, NULL);
    CAPTRANS_TEST_CU_ASSERT_NOT_STATUS(status, CAPTRANS_STATUS_OK);

    status = CAPTRANS_OUTPUT_setCueInRegion(CAPTRANS_HANDLE_INVALID, CAPTRANS_HANDLE_INVALID);
    CAPTRANS_TEST_CU_ASSERT_NOT_STATUS(status, CAPTRANS_STATUS_OK);

    status = CAPTRANS_OUTPUT_getCueInRegion(CAPTRANS_HANDLE_INVALID, NULL);
    CAPTRANS_TEST_CU_ASSERT_NOT_STATUS(status, CAPTRANS_STATUS_OK);

    status = CAPTRANS_OUTPUT_setCueStartTime(CAPTRANS_HANDLE_INVALID, NULL);
    CAPTRANS_TEST_CU_ASSERT_NOT_STATUS(status, CAPTRANS_STATUS_OK);

    status = CAPTRANS_OUTPUT_setCueEndTime(CAPTRANS_HANDLE_INVALID, NULL);
    CAPTRANS_TEST_CU_ASSERT_NOT_STATUS(status, CAPTRANS_STATUS_OK);

    status = CAPTRANS_OUTPUT_getCueStartTime(CAPTRANS_HANDLE_INVALID, NULL);
    CAPTRANS_TEST_CU_ASSERT_NOT_STATUS(status, CAPTRANS_STATUS_OK);

    status = CAPTRANS_OUTPUT_getCueEndTime(CAPTRANS_HANDLE_INVALID, NULL);
    CAPTRANS_TEST_CU_ASSERT_NOT_STATUS(status, CAPTRANS_STATUS_OK);

    status = CAPTRANS_OUTPUT_getCueAttributes(CAPTRANS_HANDLE_INVALID, NULL);
    CAPTRANS_TEST_CU_ASSERT_NOT_STATUS(status, CAPTRANS_STATUS_OK);

    status = CAPTRANS_OUTPUT_addSpan(CAPTRANS_HANDLE_INVALID, NULL);
    CAPTRANS_TEST_CU_ASSERT_NOT_STATUS(status, CAPTRANS_STATUS_OK);

    status = CAPTRANS_OUTPUT_getNumSpans(CAPTRANS_HANDLE_INVALID, NULL);
    CAPTRANS_TEST_CU_ASSERT_NOT_STATUS(status, CAPTRANS_STATUS_OK);

    status = CAPTRANS_OUTPUT_getSpan(CAPTRANS_HANDLE_INVALID, 0U, NULL);
    CAPTRANS_TEST_CU_ASSERT_NOT_STATUS(status, CAPTRANS_STATUS_OK);

    status = CAPTRANS_OUTPUT_removeCue(CAPTRANS_HANDLE_INVALID);
    CAPTRANS_TEST_CU_ASSERT_NOT_STATUS(status, CAPTRANS_STATUS_OK);

    status = CAPTRANS_OUTPUT_Term(CAPTRANS_HANDLE_INVALID);
    CAPTRANS_TEST_CU_ASSERT_NOT_STATUS(status, CAPTRANS_STATUS_OK);

    DIAG_LOG_FN_EXIT(CAPTRANS_TEST_LogID, 0);
}

/**
 * @brief CAPTRANS_OUTPUT_TEST_regionHandling
 */
 void CAPTRANS_OUTPUT_TEST_regionHandlingSucceed(void)
{
    SYSTEM_STATUS status;
    CAPTRANS_OUTPUT_RegionHandle l_handle = CAPTRANS_HANDLE_INVALID;
    CAPTRANS_OUTPUT_ATTRIBUTE_Region l_attributes;
    bool is_equal = false;
    CAPTRANS_OUTPUT_Handle output_handle = CAPTRANS_HANDLE_INVALID;
    CAPTRANS_OUTPUT_StyleHandle style_handle = CAPTRANS_HANDLE_INVALID;

    DIAG_DECLARE_FUNCTION("CAPTRANS_OUTPUT_TEST_regionHandling");
    DIAG_LOG_FN_ENTRY(CAPTRANS_TEST_LogID);

    status = CAPTRANS_OUTPUT_Init(&output_handle);
    CAPTRANS_TEST_CU_ASSERT_STATUS(status, CAPTRANS_STATUS_OK);

    status = CAPTRANS_OUTPUT_addRegion(output_handle, &l_handle);
    CAPTRANS_TEST_CU_ASSERT_STATUS(status, CAPTRANS_STATUS_OK);

    status = CAPTRANS_OUTPUT_addStyle(output_handle, &style_handle);
    CAPTRANS_TEST_CU_ASSERT_STATUS(status, CAPTRANS_STATUS_OK);

    f_test_OUTPUT_region_attributes[0U].style_handle = style_handle;

    status = CAPTRANS_OUTPUT_setRegionAttributes(l_handle, &f_test_OUTPUT_region_attributes[0U]);
    CAPTRANS_TEST_CU_ASSERT_STATUS(status, CAPTRANS_STATUS_OK);

    status = CAPTRANS_OUTPUT_getRegionAttributes(l_handle, &l_attributes);
    CAPTRANS_TEST_CU_ASSERT_STATUS(status, CAPTRANS_STATUS_OK);

    CAPTRANS_TEST_CU_ASSERT_EQUAL_UINT(l_attributes.style_handle, f_test_OUTPUT_region_attributes[0U].style_handle);
    is_equal = (strcmp((const char*)l_attributes.region_id, (const char*)f_test_OUTPUT_region_attributes[0U].region_id) == 0);
    CAPTRANS_TEST_CU_ASSERT_TRUE(is_equal);
    CAPTRANS_TEST_CU_ASSERT_EQUAL_UINT(l_attributes.width, f_test_OUTPUT_region_attributes[0U].width);
    CAPTRANS_TEST_CU_ASSERT_EQUAL_UINT(l_attributes.lines, f_test_OUTPUT_region_attributes[0U].lines);
    CAPTRANS_TEST_CU_ASSERT_EQUAL_UINT(l_attributes.regionAnchorX, f_test_OUTPUT_region_attributes[0U].regionAnchorX);
    CAPTRANS_TEST_CU_ASSERT_EQUAL_UINT(l_attributes.regionAnchorY, f_test_OUTPUT_region_attributes[0U].regionAnchorY);
    CAPTRANS_TEST_CU_ASSERT_EQUAL_UINT(l_attributes.regionViewportAnchorX, f_test_OUTPUT_region_attributes[0U].regionViewportAnchorX);
    CAPTRANS_TEST_CU_ASSERT_EQUAL_UINT(l_attributes.regionViewportAnchorY, f_test_OUTPUT_region_attributes[0U].regionViewportAnchorY);
    CAPTRANS_TEST_CU_ASSERT_EQUAL_INT(l_attributes.scroll, f_test_OUTPUT_region_attributes[0U].scroll);

    status = CAPTRANS_OUTPUT_removeRegion(l_handle);
    CAPTRANS_TEST_CU_ASSERT_STATUS(status, CAPTRANS_STATUS_OK);

    status = CAPTRANS_OUTPUT_Term(output_handle);
    CAPTRANS_TEST_CU_ASSERT_STATUS(status, CAPTRANS_STATUS_OK);

    f_test_OUTPUT_region_attributes[0U].style_handle = CAPTRANS_HANDLE_INVALID;

    DIAG_LOG_FN_EXIT(CAPTRANS_TEST_LogID, 0);
}

/**
 * @brief CAPTRANS_OUTPUT_TEST_regionHandling
 */
 void CAPTRANS_OUTPUT_TEST_regionHandlingFail(void)
{
    SYSTEM_STATUS status;

    DIAG_DECLARE_FUNCTION("CAPTRANS_OUTPUT_TEST_regionHandlingFail");
    DIAG_LOG_FN_ENTRY(CAPTRANS_TEST_LogID);

    status = CAPTRANS_OUTPUT_addRegion(CAPTRANS_HANDLE_INVALID, NULL);
    CAPTRANS_TEST_CU_ASSERT_NOT_STATUS(status, CAPTRANS_STATUS_OK);

    status = CAPTRANS_OUTPUT_setRegionAttributes(CAPTRANS_HANDLE_INVALID, NULL);
    CAPTRANS_TEST_CU_ASSERT_NOT_STATUS(status, CAPTRANS_STATUS_OK);

    status = CAPTRANS_OUTPUT_getRegionAttributes(CAPTRANS_HANDLE_INVALID, NULL);
    CAPTRANS_TEST_CU_ASSERT_NOT_STATUS(status, CAPTRANS_STATUS_OK);

    status = CAPTRANS_OUTPUT_getDefaultRegion(CAPTRANS_HANDLE_INVALID, CAPTRANS_HANDLE_INVALID);
    CAPTRANS_TEST_CU_ASSERT_NOT_STATUS(status, CAPTRANS_STATUS_OK);

    status = CAPTRANS_OUTPUT_setDefaultRegion(CAPTRANS_HANDLE_INVALID, CAPTRANS_HANDLE_INVALID);
    CAPTRANS_TEST_CU_ASSERT_NOT_STATUS(status, CAPTRANS_STATUS_OK);

    DIAG_LOG_FN_EXIT(CAPTRANS_TEST_LogID, 0);
}

 void CAPTRANS_OUTPUT_TEST_DataRefCount(void)
{
    SYSTEM_STATUS status;
    CAPTRANS_OUTPUT_FontHandle l_font_handles[NUM_TEST_FONT_ATTRIBUTES] = {0U};
    CAPTRANS_OUTPUT_StyleHandle l_style_handles[NUM_TEST_STYLE_ATTRIBUTES] = {0U};
    CAPTRANS_OUTPUT_CueHandle l_cue_handles[NUM_TEST_CUE_ATTRIBUTES] = {0U};
    CAPTRANS_OUTPUT_RegionHandle l_region_handles[NUM_TEST_REGION_ATTRIBUTES] = {0U};
    uint32_t i;
    uint32_t l_index;
    uint32_t ref_count = 0U;
    uint32_t expected_ref_count = 0U;
    CAPTRANS_OUTPUT_Handle output_handle = CAPTRANS_HANDLE_INVALID;

    DIAG_DECLARE_FUNCTION("CAPTRANS_OUTPUT_TEST_DataRefCount");
    DIAG_LOG_FN_ENTRY(CAPTRANS_TEST_LogID);

    status = CAPTRANS_OUTPUT_Init(&output_handle);
    CAPTRANS_TEST_CU_ASSERT_STATUS(status, CAPTRANS_STATUS_OK);

    for (i = 0U; i < NUM_TEST_FONT_ATTRIBUTES; i++)
    {
        status = CAPTRANS_OUTPUT_addFont(output_handle, &l_font_handles[i]);
        CAPTRANS_TEST_CU_ASSERT_STATUS(status, CAPTRANS_STATUS_OK);
        status = CAPTRANS_OUTPUT_setFontAttributes(l_font_handles[i], &f_test_OUTPUT_font_attributes[i]);
        CAPTRANS_TEST_CU_ASSERT_STATUS(status, CAPTRANS_STATUS_OK);

        status = OUTPUT_GetRefCount(l_font_handles[i], &ref_count);
        CAPTRANS_TEST_CU_ASSERT_STATUS(status, CAPTRANS_STATUS_OK);
        expected_ref_count = 1U;
        CAPTRANS_TEST_CU_ASSERT_EQUAL_UINT(ref_count, expected_ref_count);
    }

    for (i = 0U; i < NUM_TEST_STYLE_ATTRIBUTES; i++)
    {
        status = CAPTRANS_OUTPUT_addStyle(output_handle, &l_style_handles[i]);
        CAPTRANS_TEST_CU_ASSERT_STATUS(status, CAPTRANS_STATUS_OK);
        l_index = i % NUM_TEST_FONT_ATTRIBUTES; /* Just assign a random font to this style.*/
        f_test_OUTPUT_style_attributes[i].font_handle = l_font_handles[l_index];
        if (i > 0U)
        {
             /* Use the previous style as its parent style. */
            f_test_OUTPUT_style_attributes[i].parent_style_handle = l_style_handles[i-1U];
        }
        status = CAPTRANS_OUTPUT_setStyleAttributes(l_style_handles[i], &f_test_OUTPUT_style_attributes[i]);
        CAPTRANS_TEST_CU_ASSERT_STATUS(status, CAPTRANS_STATUS_OK);

        /* Verity the ref counting for font handles. */
        status = OUTPUT_GetRefCount(l_font_handles[l_index], &ref_count);
        CAPTRANS_TEST_CU_ASSERT_STATUS(status, CAPTRANS_STATUS_OK);
        expected_ref_count = 2U + (i/NUM_TEST_FONT_ATTRIBUTES);
        CAPTRANS_TEST_CU_ASSERT_EQUAL_UINT(ref_count, expected_ref_count);

        /* Verity the ref counting for font handles. */
        if (i > 0U)
        {
            status = OUTPUT_GetRefCount(l_style_handles[i-1U], &ref_count);
            CAPTRANS_TEST_CU_ASSERT_STATUS(status, CAPTRANS_STATUS_OK);
            expected_ref_count = 2U;
            CAPTRANS_TEST_CU_ASSERT_EQUAL_UINT(ref_count, expected_ref_count);
        }
    }

    for (i = 0U; i < NUM_TEST_REGION_ATTRIBUTES; i++)
    {
        status = CAPTRANS_OUTPUT_addRegion(output_handle, &l_region_handles[i]);
        l_index = i % NUM_TEST_STYLE_ATTRIBUTES;
        f_test_OUTPUT_region_attributes[i].style_handle = l_style_handles[l_index];
        status = CAPTRANS_OUTPUT_setRegionAttributes(l_region_handles[i], &f_test_OUTPUT_region_attributes[i]);

        status = OUTPUT_GetRefCount(l_style_handles[l_index], &ref_count);
        CAPTRANS_TEST_CU_ASSERT_STATUS(status, CAPTRANS_STATUS_OK);
        expected_ref_count = 3U;
        CAPTRANS_TEST_CU_ASSERT_EQUAL_UINT(ref_count, expected_ref_count);
    }

    for (i = 0U; i < NUM_TEST_CUE_ATTRIBUTES; i++)
    {
        status = CAPTRANS_OUTPUT_addCue(output_handle, &f_test_OUTPUT_cue_attributes[i].attribute, &l_cue_handles[i]);
        l_index = i % NUM_TEST_REGION_ATTRIBUTES; /* Just pick up a random region to assign. */
        status = CAPTRANS_OUTPUT_setCueInRegion(l_cue_handles[i], l_region_handles[l_index]);

        status = OUTPUT_GetRefCount(l_region_handles[l_index], &ref_count);
        CAPTRANS_TEST_CU_ASSERT_STATUS(status, CAPTRANS_STATUS_OK);
        expected_ref_count = 2U + (i/NUM_TEST_REGION_ATTRIBUTES);
        CAPTRANS_TEST_CU_ASSERT_EQUAL_UINT(ref_count, expected_ref_count);

    }

    /* font#0 <- style#0 <- region#0 <- cue#0
       font#0 <- style#3
       style#0 <- style#1
       region#0 <- cue#4*/
    status = CAPTRANS_OUTPUT_removeCue(l_cue_handles[0U]);
    CAPTRANS_TEST_CU_ASSERT_STATUS(status, CAPTRANS_STATUS_OK);

    status = OUTPUT_GetRefCount(l_region_handles[0U], &ref_count);
    CAPTRANS_TEST_CU_ASSERT_STATUS(status, CAPTRANS_STATUS_OK);
    CAPTRANS_TEST_CU_ASSERT_EQUAL_UINT(ref_count, 2U);

    status = CAPTRANS_OUTPUT_removeCue(l_cue_handles[4U]);
    CAPTRANS_TEST_CU_ASSERT_STATUS(status, CAPTRANS_STATUS_OK);

    status = OUTPUT_GetRefCount(l_region_handles[0U], &ref_count);
    CAPTRANS_TEST_CU_ASSERT_STATUS(status, CAPTRANS_STATUS_OK);
    CAPTRANS_TEST_CU_ASSERT_EQUAL_UINT(ref_count, 1U);

    status = OUTPUT_GetRefCount(l_style_handles[0U], &ref_count);
    CAPTRANS_TEST_CU_ASSERT_STATUS(status, CAPTRANS_STATUS_OK);
    CAPTRANS_TEST_CU_ASSERT_EQUAL_UINT(ref_count, 3U);

    status = OUTPUT_GetRefCount(l_font_handles[0U], &ref_count);
    CAPTRANS_TEST_CU_ASSERT_STATUS(status, CAPTRANS_STATUS_OK);
    CAPTRANS_TEST_CU_ASSERT_EQUAL_UINT(ref_count, 3U);

    status = CAPTRANS_OUTPUT_removeFont(l_font_handles[0U]);
    CAPTRANS_TEST_CU_ASSERT_STATUS(status, CAPTRANS_STATUS_OK);

    status = OUTPUT_GetRefCount(l_font_handles[0U], &ref_count);
    CAPTRANS_TEST_CU_ASSERT_STATUS(status, CAPTRANS_STATUS_OK);
    CAPTRANS_TEST_CU_ASSERT_EQUAL_UINT(ref_count, 2U);

    f_test_OUTPUT_style_attributes[3U].font_handle = l_font_handles[1U];
    status = CAPTRANS_OUTPUT_setStyleAttributes(l_style_handles[3U], &f_test_OUTPUT_style_attributes[3U]);
    CAPTRANS_TEST_CU_ASSERT_STATUS(status, CAPTRANS_STATUS_OK);

    status = OUTPUT_GetRefCount(l_font_handles[0U], &ref_count);
    CAPTRANS_TEST_CU_ASSERT_STATUS(status, CAPTRANS_STATUS_OK);
    CAPTRANS_TEST_CU_ASSERT_EQUAL_UINT(ref_count, 1U);

    f_test_OUTPUT_style_attributes[0U].font_handle = l_font_handles[1U];
    status = CAPTRANS_OUTPUT_setStyleAttributes(l_style_handles[0U], &f_test_OUTPUT_style_attributes[0U]);
    CAPTRANS_TEST_CU_ASSERT_STATUS(status, CAPTRANS_STATUS_OK);

    status = OUTPUT_GetRefCount(l_font_handles[0U], &ref_count);
    CAPTRANS_TEST_CU_ASSERT_NOT_STATUS(status, CAPTRANS_STATUS_OK);

    f_test_OUTPUT_style_attributes[1U].parent_style_handle = CAPTRANS_HANDLE_INVALID;
    status = CAPTRANS_OUTPUT_setStyleAttributes(l_style_handles[1U], &f_test_OUTPUT_style_attributes[1U]);
    CAPTRANS_TEST_CU_ASSERT_STATUS(status, CAPTRANS_STATUS_OK);

    status = CAPTRANS_OUTPUT_removeStyle(l_style_handles[0U]);
    CAPTRANS_TEST_CU_ASSERT_STATUS(status, CAPTRANS_STATUS_OK);

    status = OUTPUT_GetRefCount(l_style_handles[0U], &ref_count);
    CAPTRANS_TEST_CU_ASSERT_STATUS(status, CAPTRANS_STATUS_OK);
    CAPTRANS_TEST_CU_ASSERT_EQUAL_UINT(ref_count, 1U);

    status = CAPTRANS_OUTPUT_removeRegion(l_region_handles[0U]);
    CAPTRANS_TEST_CU_ASSERT_STATUS(status, CAPTRANS_STATUS_OK);

    status = OUTPUT_GetRefCount(l_style_handles[0U], &ref_count);
    CAPTRANS_TEST_CU_ASSERT_NOT_STATUS(status, CAPTRANS_STATUS_OK);

    status = CAPTRANS_OUTPUT_Term(output_handle);
    CAPTRANS_TEST_CU_ASSERT_STATUS(status, CAPTRANS_STATUS_OK);

    DIAG_LOG_FN_EXIT(CAPTRANS_TEST_LogID, 0);
}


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

#define NUM_TEST_SPANS_IN_EACH_CUE 2U
#define NUM_TEST_FONTS 2U
#define NUM_TEST_STYLES 3U
#define NUM_TEST_CUES 3U
#define NUM_TEST_REGIONS 2U


#define MAX_BUF_LENGTH 2000U

#define EXPECTED_SPAN_COUNT(a) (((uint32_t)sizeof((a))/(uint32_t)sizeof(char*)) - 1U)

/*****************************************************************************/
/**                                                                         **/
/**                                Test Data                                **/
/**                                                                         **/
/*****************************************************************************/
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
#define TEST_START_TIME {{100U, 10U}, 1000000}
#define TEST_END_TIME {{110U, 20U},   1010200}

static CAPTRANS_OUTPUT_ATTRIBUTE_Font f_test_ENCODE_TTML_fonts[NUM_TEST_FONTS] =
{
/*  font family                                             font size   font width  font style                                  bold     */
    {(const uint8_t*)"arial,sans-serif",                    12U,        10U,        CAPTRANS_OUTPUT_STYLE_FONT_STYLE_Normal,    false},
    {(const uint8_t*)"\"Times New Roman\",Georgia,Serif",   10U,        8U,         CAPTRANS_OUTPUT_STYLE_FONT_STYLE_Italic,    true},
};

static CAPTRANS_OUTPUT_ATTRIBUTE_Style f_test_ENCODE_TTML_styles[NUM_TEST_STYLES] =
{
/*   parent_style_handle      font_handle                    flags                    colour          background                visibility                                 text decoration                         text outline                text shadow                  wrap */
    {CAPTRANS_HANDLE_INVALID,    1U,    CAPTRANS_OUTPUT_STYLE_FLAGS_NO_OVERRIDDEN, TEST_COLOR_WHITE, TEST_COLOR_BLACK, CAPTRANS_OUTPUT_STYLE_Visibility_Visible, CAPTRANS_OUTPUT_STYLE_TextDecoration_UnDef,     TEST_TEXT_OUTLINE_A,        TEST_TEXT_SHADOW_A,             true },
    {        1U,                 2U,    CAPTRANS_OUTPUT_STYLE_FLAGS_TEXTDECORATION | CAPTRANS_OUTPUT_STYLE_FLAGS_TEXTSHADOW, TEST_COLOR_WHITE, TEST_COLOR_BLACK, CAPTRANS_OUTPUT_STYLE_Visibility_Visible, CAPTRANS_OUTPUT_STYLE_TextDecoration_Underline, TEST_TEXT_OUTLINE_A,        TEST_TEXT_SHADOW_C,             true },
    {        1U,                 1U,    CAPTRANS_OUTPUT_STYLE_FLAGS_VISIBILITY,    {0U, 0U, 0U, 0U}, {0U, 0U, 0U, 0U},  CAPTRANS_OUTPUT_STYLE_Visibility_Hidden, CAPTRANS_OUTPUT_STYLE_TextDecoration_UnDef,     {0U, 0U, {0U, 0U, 0U, 0U}}, {0, 0, 0U, {0U, 0U, 0U, 0U}}, false},
};

static const CAPTRANS_OUTPUT_Span f_test_ENCODE_TTML_spans[] =
{
        {1U, (const uint8_t*)"Through humor."},
        {2U, (const uint8_t*)"You can't have everything. Where would you put it?"},
        {2U, (const uint8_t*)"He who waits on God never waits too long"},
        {2U, (const uint8_t*)"Love the art in yourself, not yourself in the art"},
        {2U, (const uint8_t*)"I wasn't kissing her, I was whispering in her mouth."},
        {3U, (const uint8_t*)"I'd rather have my heart broken, than break one"}
};

#define SMPTE_logo16 (const uint8_t *) \
    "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" \
    "MABfygf6VwIk7QAAAABJRU5ErkJggg=="

static CAPTRANS_OUTPUT_ATTRIBUTE_CueInternal f_test_ENCODE_TTML_cues[NUM_TEST_CUES] =
{
/*leftToRight                vertical                        snapToLInes line position size            align                      region handle    start time         end time      */
    {{true,      CAPTRANS_OUTPUT_WritingDirection_Horizontal,       true,    0U,   0U,    10U, CAPTRANS_OUTPUT_CUE_Align_Start},  1U, TEST_START_TIME, TEST_END_TIME},
    {{true,      CAPTRANS_OUTPUT_WritingDirection_Horizontal,       true,   10U,  10U,    11U, CAPTRANS_OUTPUT_CUE_Align_Middle}, 2U, TEST_START_TIME, TEST_END_TIME},
    {{false,     CAPTRANS_OUTPUT_WritingDirection_UnDef,            true,   20U,  20U,    12U, CAPTRANS_OUTPUT_CUE_Align_End},    2U, TEST_START_TIME, TEST_END_TIME},
};

static CAPTRANS_OUTPUT_ATTRIBUTE_RegionInternal f_test_ENCODE_TTML_regions[NUM_TEST_REGIONS] =
{
/*      style handle    region_id                       width   height  lines   AnchorX AnchorY ViewportAnchorX viewportAnchorY scroll                                  language            hard_of_heaing  aspect_width    aspect_height   utf8_image   */
    {{  1U,             (const uint8_t *)"Default",     100U,   500U,   50U,    0U,     0U,     0U,             0U,             CAPTRANS_OUTPUT_REGION_Scroll_Unset,    SYSTEMLANG_NONE,    false,          1U,             1U},            SMPTE_logo16},
    {{  3U,             (const uint8_t *)"Non-default", 80U,    300U,   30U,    0U,     100U,   0U,             100U,           CAPTRANS_OUTPUT_REGION_Scroll_Unset,    SYSTEMLANG_NONE,    false,          1U,             1U},            SMPTE_logo16},
};

#define CAPTRANS_TTML_OUTPUT_FILE       "./encode_ttml_output.xml"
#define CAPTRANS_TTML_REFERENCE_FILE     "/NDS/test_encode_ttml_reference.xml"

/*****************************************************************************/
/**                                                                         **/
/**                              Static Variables                           **/
/**                                                                         **/
/*****************************************************************************/

static CAPTRANS_DECODER_Handle f_test_decode_handle;
static CAPTRANS_CONTROL_Handle f_control_handle = CAPTRANS_HANDLE_INVALID;

static const uint8_t** f_expectedSpans = NULL;
static uint32_t  f_expectedSpansSeen = 0U;

#define MAX_CUES 0x100U
//static CAPTRANS_OUTPUT_CueHandle f_seenCueHandles[MAX_CUES];
//static uint32_t f_seenCueHandleCount = 0U;

/*****************************************************************************/
/**                                                                         **/
/**                          Function Prototypes                            **/
/**                                                                         **/
/*****************************************************************************/

static SYSTEM_STATUS test_ENCODER_TTML_SendDataCB(CAPTRANS_HTTP_Handle handle, const CAPTRANS_UTILS_ChunkList* chunk_list);
//static SYSTEM_STATUS test_ENCODER_TTML_PostCue_func(CAPTRANS_CONTROL_Handle control_handle, CAPTRANS_OUTPUT_CueHandle cue_handle);
//static void CAPTRANS_ENCODE_TTML_TEST_Cleanup(void);


/*****************************************************************************/
/**                                                                         **/
/**                         Test Helper Functions                           **/
/**                                                                         **/
/*****************************************************************************/

static SYSTEM_STATUS test_ENCODER_TTML_SendDataCB(CAPTRANS_HTTP_Handle handle, const CAPTRANS_UTILS_ChunkList* chunk_list)
{
    ssize_t ret;
    ClockValue pts;
    int fd = -1;
    int rv = -1;
    struct stat st;

    DIAG_DECLARE_FUNCTION("test_ENCODER_TTML_SendDataCB");
    DIAG_LOG_FN_ENTRY(CAPTRANS_TEST_LogID);

    (void)usleep(CAPTRANS_TEST_TENTH_OF_A_SECOND);

    /* Remove and re-create test output file */
    (void)unlink(CAPTRANS_TTML_OUTPUT_FILE);
    fd = open(CAPTRANS_TTML_OUTPUT_FILE, O_CREAT | O_RDWR, S_IRUSR | S_IWUSR | S_IRGRP | S_IWGRP);

    if (-1 != fd)
    {
        ret = write(fd, chunk_list->chunk_data, (size_t)chunk_list->chunk_length);
        CAPTRANS_TEST_CU_ASSERT_EQUAL_INT((int)ret, (int)chunk_list->chunk_length);

        (void)close(fd);
        fd = -1;
    }
    else
    {
        CAPTRANS_TEST_CU_FAIL("Unable to open ttml output file");
    }

    /* Read in expected result file from disk and compare to this */
    rv = stat(CAPTRANS_TTML_REFERENCE_FILE, &st);

    if (0 == rv)
    {
        char * fileBuffer = MEMMAN_API_AllocStaticP(p_captrans_test_mem_pool_handle, (uint32_t)st.st_size);
        ssize_t readBytes = 0;

        fd = open(CAPTRANS_TTML_REFERENCE_FILE, O_RDONLY);

        if (NULL != fileBuffer)
        {
            if (-1 != fd)
            {
                readBytes = read(fd, fileBuffer, (size_t)st.st_size);

                if ((readBytes != st.st_size))
                {
                    CAPTRANS_TEST_CU_FAIL("Failed to read full file from disk");
                }
                else
                {
                    if ((uint32_t)readBytes != chunk_list->chunk_length)
                    {
                        DIAG_LOG_ERROR(CAPTRANS_TEST_LogID, ("Length %u does not match expected length %u", chunk_list->chunk_length, (uint32_t)readBytes));
                        CAPTRANS_TEST_CU_FAIL("Length does not match expected length");
                    }
                    else
                    {
                        rv = memcmp(chunk_list->chunk_data, fileBuffer, readBytes);
                        CAPTRANS_TEST_CU_ASSERT_EQUAL_INT(rv, 0);
                    }
                }
                (void)close(fd);
            }
            else
            {
                CAPTRANS_TEST_CU_FAIL("Failed to open /NDS/test_encode_ttml_reference.xml");
            }

        }
        else
        {
            CAPTRANS_TEST_CU_FAIL("Failed to allocate memory for file buffer");
        }
    }

    ret = write(STDOUT_FILENO, "\r\n\r\n", (size_t)4);
    CAPTRANS_TEST_CU_ASSERT_EQUAL_INT((int)ret, 4);

    ret = write(STDOUT_FILENO, chunk_list->chunk_data, (size_t)chunk_list->chunk_length);
    CAPTRANS_TEST_CU_ASSERT_EQUAL_INT((int)ret, (int)chunk_list->chunk_length);

    ret = write(STDOUT_FILENO, "\r\n\r\n", (size_t)4);
    CAPTRANS_TEST_CU_ASSERT_EQUAL_INT((int)ret, 4);

    (void)usleep(CAPTRANS_TEST_TENTH_OF_A_SECOND);

    pts.high = 0U;
    pts.low = 0U;

 //   (void)CAPTRANS_DECODE_TTML_DecodeData(f_test_decode_handle, pts, chunk_list->chunk_data, chunk_list->chunk_length, CAPTRANS_INPUT_FLAG_DATA_COMPLETE);

    DIAG_LOG_FN_EXIT(CAPTRANS_TEST_LogID, CAPTRANS_STATUS_OK);
    return CAPTRANS_STATUS_OK;
}

#if 0
static SYSTEM_STATUS test_ENCODER_TTML_PostCue_func(CAPTRANS_CONTROL_Handle control_handle, CAPTRANS_OUTPUT_CueHandle cue_handle)
{
    uint32_t num_spans;
    CAPTRANS_OUTPUT_Span* spans;
    uint32_t s;
    bool pass = true;

    DIAG_DECLARE_FUNCTION("test_ENCODER_TTML_PostCue_func");
    DIAG_LOG_FN_ENTRY(CAPTRANS_TEST_LogID);

    /* Ignore cue flush calls */
    if(cue_handle != CAPTRANS_HANDLE_INVALID)
    {
        (void)CAPTRANS_OUTPUT_getNumSpans(cue_handle, &num_spans);
        spans = (CAPTRANS_OUTPUT_Span*)MEMMAN_API_AllocStaticP(p_captrans_test_mem_pool_handle,num_spans*sizeof(CAPTRANS_OUTPUT_Span));

        (void)CAPTRANS_OUTPUT_getSpan(cue_handle, num_spans, spans);
        for(s = 0U; s < num_spans; s++)
        {
            DIAG_LOG_INFO(CAPTRANS_TEST_LogID, ("Add Span: CueHandle %u, StyleHandle %u \"%s\"", cue_handle, spans[s].style_handle, spans[s].utf8_text));

            if(f_expectedSpans == NULL)
            {
                pass = false;
            }
            else if(f_expectedSpans[f_expectedSpansSeen] == NULL)
            {
                pass = false;
            }
            else
            {
                DIAG_LOG_INFO(CAPTRANS_TEST_LogID, ("Expecting Span: \"%s\"", (const char*)f_expectedSpans[f_expectedSpansSeen]));

                if(strncmp((const char*)f_expectedSpans[f_expectedSpansSeen], (const char*)spans[s].utf8_text, 64U) != 0)
                {
                    pass = false;
                }
                else
                {
                    f_expectedSpansSeen++;
                }
                CAPTRANS_TEST_CU_ASSERT_TRUE(pass);
            }
        }

        (void)MEMMAN_API_FreeStaticP(p_captrans_test_mem_pool_handle, spans);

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


static void CAPTRANS_ENCODE_TTML_TEST_Cleanup(void)
{
    uint32_t s;
    for(s = 0U; s < f_seenCueHandleCount; s++)
    {
        (void)CAPTRANS_OUTPUT_removeCue(f_seenCueHandles[s]);
    }
    f_seenCueHandleCount = 0U;
}
#endif
/*****************************************************************************/
/**                                                                         **/
/**                             Test Harness                                **/
/**                                                                         **/
/*****************************************************************************/


/**
 * @brief CAPTRANS_ENCODER_TTML_TEST_Simple
 */
void CAPTRANS_ENCODER_TTML_TEST_Simple(void)
{
    SYSTEM_STATUS status;
    CAPTRANS_ENCODER_Handle encode_job_handle;
    CAPTRANS_OUTPUT_FontHandle font_handles[NUM_TEST_FONTS];
    CAPTRANS_OUTPUT_ATTRIBUTE_Font font;
    CAPTRANS_OUTPUT_StyleHandle style_handles[NUM_TEST_STYLES];
    CAPTRANS_OUTPUT_ATTRIBUTE_Style style;
    CAPTRANS_OUTPUT_RegionHandle region_handles[NUM_TEST_REGIONS];
    CAPTRANS_OUTPUT_ATTRIBUTE_Region region;
    CAPTRANS_OUTPUT_CueHandle cue_handles[NUM_TEST_CUES];
    CAPTRANS_OUTPUT_ATTRIBUTE_Cue cue;
    CAPTRANS_OUTPUT_Span span;
    uint32_t i;
    uint32_t s;
    CAPTRANS_OUTPUT_Handle output_handle;
    CAPTRANS_CONTROL_Handle senddata_handle = CAPTRANS_HANDLE_INVALID;
    CAPTRANS_UTILS_ChunkList chunk_list;
    CAPTRANS_OUTPUT_Handle test_output_handle;
    static const char *expectedSpans[] = {
        "Through humor.",
        "You can't have everything. Where would you put it?",
        "He who waits on God never waits too long",
        "Love the art in yourself, not yourself in the art",
        "I wasn't kissing her, I was whispering in her mouth.",
        "I'd rather have my heart broken, than break one",
        NULL};

    DIAG_DECLARE_FUNCTION("CAPTRANS_ENCODER_TTML_TEST_Simple");
    DIAG_LOG_FN_ENTRY(CAPTRANS_TEST_LogID);

    f_expectedSpans = (const uint8_t**)expectedSpans;
    f_expectedSpansSeen = 0U;

    status = CAPTRANS_OUTPUT_Init(&output_handle);
    CAPTRANS_TEST_CU_ASSERT_STATUS(status, CAPTRANS_STATUS_OK);

    for(i = 0U; i < NUM_TEST_FONTS; i++)
    {
        memcpy(&font, &f_test_ENCODE_TTML_fonts[i], sizeof(font));
        (void)CAPTRANS_OUTPUT_addFont(output_handle, &font_handles[i]);
        (void)CAPTRANS_OUTPUT_setFontAttributes(font_handles[i], &font);
    }
    /* create handles first so we can reference parent safely */
    for(i = 0U; i < NUM_TEST_STYLES; i++)
    {
        (void)CAPTRANS_OUTPUT_addStyle(output_handle, &style_handles[i]);
    }
    for(i = 0U; i < NUM_TEST_STYLES; i++)
    {
        memcpy(&style, &f_test_ENCODE_TTML_styles[i], sizeof(style));
        if(style.font_handle == CAPTRANS_HANDLE_INVALID)
        {
            style.font_handle = CAPTRANS_HANDLE_INVALID;
        }
        else
        {
            style.font_handle = font_handles[style.font_handle-1U];
        }
        if(style.parent_style_handle == CAPTRANS_HANDLE_INVALID)
        {
            style.parent_style_handle = CAPTRANS_HANDLE_INVALID;
        }
        else
        {
            style.parent_style_handle = style_handles[style.parent_style_handle-1U];
        }
        (void)CAPTRANS_OUTPUT_setStyleAttributes(style_handles[i], &style);
    }
    for(i = 0U; i < NUM_TEST_REGIONS; i++)
    {
        memcpy(&region, &f_test_ENCODE_TTML_regions[i].attribute, sizeof(region));
        if(region.style_handle == CAPTRANS_HANDLE_INVALID)
        {
            region.style_handle = CAPTRANS_HANDLE_INVALID;
        }
        else
        {
            region.style_handle = style_handles[region.style_handle-1U];
        }
        (void)CAPTRANS_OUTPUT_addRegion(output_handle, &region_handles[i]);
        (void)CAPTRANS_OUTPUT_setRegionAttributes(region_handles[i], &region);

        if(f_test_ENCODE_TTML_regions[i].utf8_image != NULL)
        {
            CAPTRANS_UTILS_ChunkListInit(&chunk_list, 0x1000U, p_captrans_test_mem_pool_handle);
            (void)CAPTRANS_UTILS_ChunkListWriteBytes(&chunk_list, (const uint8_t*)f_test_ENCODE_TTML_regions[i].utf8_image, (uint32_t)strlen((const char*)f_test_ENCODE_TTML_regions[i].utf8_image));
            (void)CAPTRANS_OUTPUT_setRegionImageFromChunkList(region_handles[i], &chunk_list);
            CAPTRANS_UTILS_ChunkListFreeChunks(&chunk_list);
        }
    }

    for(i = 0U; i < NUM_TEST_CUES; i++)
    {
        memcpy(&cue, &f_test_ENCODE_TTML_cues[i].attribute, sizeof(cue));
        (void)CAPTRANS_OUTPUT_addCue(output_handle, &f_test_ENCODE_TTML_cues[i].attribute, &cue_handles[i]);
        (void)CAPTRANS_OUTPUT_setCueStartTime(cue_handles[i], &f_test_ENCODE_TTML_cues[i].start_time);
        (void)CAPTRANS_OUTPUT_setCueEndTime(cue_handles[i], &f_test_ENCODE_TTML_cues[i].end_time);
        if(f_test_ENCODE_TTML_cues[i].region_handle == CAPTRANS_HANDLE_INVALID)
        {
            (void)CAPTRANS_OUTPUT_setCueInRegion(cue_handles[i], CAPTRANS_HANDLE_INVALID);
        }
        else
        {
            (void)CAPTRANS_OUTPUT_setCueInRegion(cue_handles[i], region_handles[f_test_ENCODE_TTML_cues[i].region_handle-1U]);
        }
        for(s = 0U; s < NUM_TEST_SPANS_IN_EACH_CUE; s++)
        {
            memcpy(&span, &f_test_ENCODE_TTML_spans[(NUM_TEST_SPANS_IN_EACH_CUE*i) + s], sizeof(span));
            if(span.style_handle == CAPTRANS_HANDLE_INVALID)
            {
                span.style_handle = CAPTRANS_HANDLE_INVALID;
            }
            else
            {
                span.style_handle = style_handles[span.style_handle-1U];
            }
            (void)CAPTRANS_OUTPUT_addSpan(cue_handles[i], &span);
        }
    }
    (void)CAPTRANS_OUTPUT_setDefaultRegion(output_handle, region_handles[0U]);

    status = CAPTRANS_ENCODE_TTML_New(&encode_job_handle);
    CAPTRANS_TEST_CU_ASSERT_STATUS(CAPTRANS_STATUS_OK, status);


    status = CAPTRANS_ENCODE_TTML_Init(encode_job_handle,
                                         output_handle,
                                         senddata_handle,
                                         test_ENCODER_TTML_SendDataCB,
                                         CAPTRANS_INPUT_DATA_TYPE_DVB_SUBTITLES);
    CAPTRANS_TEST_CU_ASSERT_STATUS(CAPTRANS_STATUS_OK, status);

    /* init test decoder */
    status = CAPTRANS_OUTPUT_Init(&test_output_handle);
    CAPTRANS_TEST_CU_ASSERT_STATUS(status, CAPTRANS_STATUS_OK);

    /* send the cue */
    status = CAPTRANS_ENCODE_TTML_EncodeCue(encode_job_handle, cue_handles, NUM_TEST_CUES);
    CAPTRANS_TEST_CU_ASSERT_EQUAL_INT(1, SYSTEM_STATUS_IS_OK(status));

    (void)CAPTRANS_OUTPUT_Term(test_output_handle);

    status = CAPTRANS_ENCODE_TTML_Term(encode_job_handle);
    CAPTRANS_TEST_CU_ASSERT_STATUS(CAPTRANS_STATUS_OK, status);

    status = CAPTRANS_ENCODE_TTML_Delete(encode_job_handle);
    CAPTRANS_TEST_CU_ASSERT_STATUS(CAPTRANS_STATUS_OK, status);

    (void)CAPTRANS_OUTPUT_setDefaultRegion(output_handle, CAPTRANS_HANDLE_INVALID);
    for(i = 0U; i < NUM_TEST_FONTS; i++)
    {
        (void)CAPTRANS_OUTPUT_removeFont(font_handles[i]);
    }
    for(i = 0U; i < NUM_TEST_STYLES; i++)
    {
        (void)CAPTRANS_OUTPUT_removeStyle(style_handles[i]);
    }
    for(i = 0U; i < NUM_TEST_REGIONS; i++)
    {
        (void)CAPTRANS_OUTPUT_removeRegion(region_handles[i]);
    }

    for(i = 0U; i < NUM_TEST_CUES; i++)
    {
        (void)CAPTRANS_OUTPUT_removeCue(cue_handles[i]);
    }
    (void)CAPTRANS_OUTPUT_Term(output_handle);

    DIAG_LOG_FN_EXIT(CAPTRANS_TEST_LogID, status);
}



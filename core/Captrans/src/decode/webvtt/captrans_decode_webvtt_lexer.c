#include <string.h>
#include <stdlib.h>
#include "captrans_private_common.h"
#include "captrans_utils.h"
#include "captrans_decode.h"
#include "captrans_decode_webvtt.h"
#include "captrans_decode_webvtt_private.h"
#include "captrans_decode_webvtt_lexer.h"


static bool CAPTRANS_DECODE_WEBVTT_GetRegionIdx(const CAPTRANS_DECODE_WEBVTT_Decoder *aDecoder, const uint8_t* region_id, uint32_t *region_idx);
static void CAPTRANS_DECODE_WEBVTT_CueTextTokenizer(const uint8_t* input, uint32_t input_length, uint32_t* input_position, CAPTRANS_DECODE_WEBVTT_CueTextToken *return_token);

static bool CAPTRANS_DECODE_WEBVTT_GetRegionIdx(const CAPTRANS_DECODE_WEBVTT_Decoder *aDecoder, const uint8_t* region_id, uint32_t *region_idx)
{
    bool found = false;
    uint32_t i;

    for(i = 0U; i < aDecoder->region_count; i++)
    {
        if(strncmp((const char*)aDecoder->regions_ids[i], (const char*)region_id, CAPTRANS_DECODE_MAX_REGION_ID_LENGTH) == 0)
        {
            *region_idx = i;
            found = true;
            break;
        }
    }
    return found;
}

static bool CAPTRANS_DECODE_WEBVTT_CheckForTimestamps(const uint8_t* line, uint32_t line_length)
{
    uint32_t line_pos = 0U;
    const uint8_t cue_check[3U] = {0x2DU, 0x2DU, 0x3EU};
    uint32_t cue_check_pos = 0U;
    bool b_timing = false;

    line_pos = 0U;
    cue_check_pos = 0U;
    b_timing = false;
    while(line_pos < line_length)
    {
        if(line[line_pos] == cue_check[cue_check_pos])
        {
            if(cue_check_pos == 2U)
            {
                b_timing = true;
                line_pos = 0U;
                break;
            }
            else
            {
                cue_check_pos++;
            }
        }
        else
        {
            cue_check_pos = 0U;
        }
        line_pos++;
    }
    return b_timing;
}

void CAPTRANS_DECODE_WEBVTT_ProcessInputChunkList(CAPTRANS_DECODE_WEBVTT_Decoder *aDecoder)
{
    SYSTEM_STATUS status;
    const uint8_t* line;
    uint32_t line_length;
    uint32_t line_pos = 0U;
    bool b_timing = false;
    CAPTRANS_DECODE_WEBVTT_Step step = (CAPTRANS_DECODE_WEBVTT_Step)aDecoder->step;

    DIAG_DECLARE_FUNCTION("CAPTRANS_DECODE_WEBVTT_ProcessInputChunkList");
    DIAG_LOG_FN_ENTRY(CAPTRANS_LogID);
    /*
    5.1 WebVTT file parsing

    A WebVTT parser, given an input byte stream and a text track list of cues output, must decode
    the byte stream using the UTF-8 decode algorithm, and then must parse the resulting string
    according to the WebVTT parser algorithm below. This results in text track cues being added
    to output. [RFC3629]

    A WebVTT parser, specifically its conversion and parsing steps, is typically run asynchronously,
    with the input byte stream being updated incrementally as the resource is downloaded; this is
    called an incremental WebVTT parser.

    A WebVTT parser verifies a file signature before parsing the provided byte stream. If the stream
    lacks this WebVTT file signature, then the parser aborts.

    The WebVTT parser algorithm is as follows:
    1.  Let regions be a text track list of regions.
        Let input be the string being parsed, after conversion to Unicode, and with the following
        transformations applied:
        *   Replace all U+0000 NULL characters by U+FFFD REPLACEMENT CHARACTERs.
        *   Replace each U+000D CARRIAGE RETURN U+000A LINE FEED (CRLF) character pair by a single
            U+000A LINE FEED (LF) character.
        *   Replace all remaining U+000D CARRIAGE RETURN characters by U+000A LINE FEED (LF)
            characters.

        2.  Let position be a pointer into input, initially pointing at the start of the string. In an
            incremental WebVTT parser, when this algorithm (or further algorithms that it uses) moves
            the position pointer, the user agent must wait until appropriate further characters from the
            byte stream have been added to input before moving the pointer, so that the algorithm never
            reads past the end of the input string. Once the byte stream has ended, and all characters have
            been added to input, then the position pointer may, when so instructed by the algorithms, be
            moved past the end of input.
    */

    /*
        3.  Let line be a string variable. Unset the already collected line flag.
    */
    aDecoder->b_already_collected_line_flag = false;

    /*
        4.  Collect a sequence of characters that are not U+000A LINE FEED (LF) characters. Let line be
            those characters, if any.

    */
    status = CAPTRANS_UTILS_ReadLine(&aDecoder->input_chunk_list, &line, &line_length);
    while(SYSTEM_STATUS_IS_OK(status))
    {
        aDecoder->b_need_new_line = false;
        aDecoder->b_new_line = true;

        b_timing = CAPTRANS_DECODE_WEBVTT_CheckForTimestamps(line, line_length);

        line_pos = 0U;

        while(!aDecoder->b_need_new_line)
        {
            /*
            5.  If line is less than six characters long, then abort these steps. The file does not start with
                the correct WebVTT file signature and was therefore not successfully processed.

            6.  If line is exactly six characters long but does not exactly equal "WEBVTT", then abort these
                steps. The file does not start with the correct WebVTT file signature and was therefore not
                successfully processed.

            7.  If line is more than six characters long but the first six characters do not exactly equal
                "WEBVTT", or the seventh character is neither a U+0020 SPACE character nor a U+0009
                CHARACTER TABULATION (tab) character, then abort these steps. The file does not start with the
                correct WebVTT file signature and was therefore not successfully processed.

            8.  If position is past the end of input, then abort these steps. The file was successfully
                processed, but it contains no useful data and so no text track cues where added to output.

            9.  The character indicated by position is a U+000A LINE FEED (LF) character. Advance position to
                the next character in input.

            */
            if(step == CAPTRANS_DECODE_WEBVTT_STEP_FIND_WEBVTT)
            {
                aDecoder->b_need_new_line = true;
                aDecoder->b_new_line = false;
                if(line_length < 6U)
                {
                    DIAG_LOG_WARN(CAPTRANS_LogID, ("WebVTT file did not start with WebVTT"));
                }
                else
                {
                    if(strncmp((const char*)line, "WEBVTT", 6U) != 0)
                    {
                        DIAG_LOG_WARN(CAPTRANS_LogID, ("WebVTT file did not start with WebVTT"));
                    }
                    else
                    {
                        if(line_length == 6U)
                        {
                            step = CAPTRANS_DECODE_WEBVTT_STEP_HEADER;
                        }
                        else
                        {
                            if((line[7U] == 0x20U) || (line[7U] == 0x09U))
                            {
                                step = CAPTRANS_DECODE_WEBVTT_STEP_HEADER;
                            }
                        }
                    }
                }
            }
            if(step == CAPTRANS_DECODE_WEBVTT_STEP_HEADER)
            {
                /*
                10. Header: Collect a sequence of characters that are not U+000A LINE FEED (LF) characters. Let
                    line be those characters, if any.
                */
                if(!aDecoder->b_new_line)
                {
                    aDecoder->b_need_new_line = true;
                }
                else
                {
                    step = CAPTRANS_DECODE_WEBVTT_STEP_META_DATA_HEADER_LOOP;
                    aDecoder->b_new_line = false;
                }
            }
            if(step == CAPTRANS_DECODE_WEBVTT_STEP_META_DATA_HEADER_LOOP)
            {
                /*
                11. Metadata header loop: If line is not the empty string, run the following substeps:
                    11.1.   Metadata header creation: Let metadata be a new WebVTT metadata header.
                    11.2.   Let metadata's name be the empty string.
                    11.3.   Let metadata's value be the empty string.
                    11.4.   If line contains the character ":" (A U+003A COLON), then set metadata's name to the
                            substring of line before the first ":" character and metadata's value to the substring
                            after this character.
                */
                if(line_length != 0U)
                {
                    while(line_pos < line_length)
                    {
                        if(line[line_pos] == 0x3AU)
                        {
                            /*
                            11.5.   If metadata's name equals "Region":
                                11.5.1.     Region creation: Let region be a new text track region.
                                11.5.2.     Let region's identifier be the empty string.
                                11.5.3.     Let region's width be 100.
                                11.5.4.     Let region's lines be 3.
                                11.5.5.     Let region's anchor point be (0,100).
                                11.5.6.     Let region's viewport anchor point be (0,100).
                                11.5.7.     Let region's scroll value be NONE.
                                11.5.8.     Collect WebVTT region settings from metadata's value using region for the results.
                                11.5.9.     Region processing: Construct a WebVTT Region Object from region.
                                11.5.10.    If the text track list of regions regions contains a region with the same region
                                            identifier value as region, remove that region.
                                11.5.11.    Add region to the text track list of regions regions.
                            */
                            if(line_pos != 0U)
                            {
                                if(strncmp((const char*)line, "Region", (size_t)line_pos) == 0)
                                {
                                    CAPTRANS_OUTPUT_RegionHandle region_handle;
                                    CAPTRANS_OUTPUT_ATTRIBUTE_Region region;
                                    uint32_t region_idx;

                                    /*
                                    11.5.1.     Region creation: Let region be a new text track region.
                                    */
                                    if(!SYSTEM_STATUS_IS_OK(CAPTRANS_OUTPUT_addRegion(aDecoder->output_handle, &region_handle)))
                                    {
                                        DIAG_LOG_WARN(CAPTRANS_LogID, ("Failed to create region"));
                                    }

                                    /*
                                    11.5.2.     Let region's identifier be the empty string.
                                    */
                                    region.style_handle = CAPTRANS_HANDLE_INVALID;
                                    region.region_id = NULL;

                                    /*
                                    11.5.3.     Let region's width be 100.
                                    */
                                    region.width = 100U;

                                    /*
                                    11.5.4.     Let region's lines be 3.
                                    */
                                    region.lines = 3U;

                                    /*
                                    11.5.5.     Let region's anchor point be (0,100).
                                    */
                                    region.regionAnchorX = 0U;
                                    region.regionAnchorY = 100U;

                                    /*
                                    11.5.6.     Let region's viewport anchor point be (0,100).
                                    */
                                    region.regionViewportAnchorX = 0U;
                                    region.regionViewportAnchorY = 100U;

                                    /*
                                    11.5.7.     Let region's scroll value be NONE.
                                    */
                                    region.scroll = CAPTRANS_OUTPUT_REGION_Scroll_Unset;

                                    /*
                                    11.5.8.     Collect WebVTT region settings from metadata's value using region for the results.
                                    */
                                    CAPTRANS_DECODE_WEBVTT_ParseRegion(aDecoder, line, line_length, &region);



                                    /*
                                    11.5.9.     Region processing: Construct a WebVTT Region Object from region.
                                    */
                                    status = CAPTRANS_OUTPUT_setRegionAttributes(region_handle, &region);
                                    if(!SYSTEM_STATUS_IS_OK(status))
                                    {
                                        DIAG_LOG_WARN(CAPTRANS_LogID, ("Failed to set region attributes"));
                                    }
                                    (void)CAPTRANS_FREE((uint8_t*)region.region_id);

                                    /*
                                    11.5.10.    If the text track list of regions regions contains a region with the same region
                                                identifier value as region, remove that region.
                                    11.5.11.    Add region to the text track list of regions regions.
                                    */
                                    if(CAPTRANS_DECODE_WEBVTT_GetRegionIdx(aDecoder, region.region_id, &region_idx))
                                    {
                                        status = CAPTRANS_OUTPUT_removeRegion(aDecoder->regions[region_idx]);
                                        if(!SYSTEM_STATUS_IS_OK(status))
                                        {
                                            DIAG_LOG_WARN(CAPTRANS_LogID, ("Failed to remove region from output"));
                                        }
                                        aDecoder->regions[region_idx] = region_handle;
                                    }
                                    else
                                    {
                                        region_idx = aDecoder->region_count;
                                        if(region_idx < CAPTRANS_DECODE_MAX_REGIONS)
                                        {
                                            aDecoder->regions[region_idx] = region_handle;
                                            aDecoder->region_count++;
                                        }
                                        else
                                        {
                                            DIAG_LOG_ERROR(CAPTRANS_LogID, ("Too many regions"));
                                        }
                                    }
                                }
                            }
                            break;
                        }
                        line_pos++;
                    }
                    /*
                    12. If position is past the end of input, then jump to the step labeled end.

                    13. The character indicated by position is a U+000A LINE FEED (LF) character. Advance position to
                        the next character in input.
                    */
                    aDecoder->b_new_line = false;
                    aDecoder->b_need_new_line = true;
                }

                if(!aDecoder->b_need_new_line)
                {
                    aDecoder->b_new_line = false;
                    /*
                    14. If line contains the three-character substring "-->" (U+002D HYPHEN-MINUS, U+002D HYPHEN-MINUS,
                        U+003E GREATER-THAN SIGN), then set the already collected line flag and jump to the step
                        labeled cue loop.
                    */
                    if(b_timing)
                    {
                        aDecoder->b_already_collected_line_flag = true;
                        step = CAPTRANS_DECODE_WEBVTT_STEP_CUE_LOOP;
                    }
                    /*
                    15. If line is not the empty string, then jump back to the step labeled header.
                    */
                    else if(line_length != 0U)
                    {
                        step = CAPTRANS_DECODE_WEBVTT_STEP_HEADER;
                    }
                    else
                    {
                        step = CAPTRANS_DECODE_WEBVTT_STEP_CUE_LOOP;
                    }
                }
            }
            if(step == CAPTRANS_DECODE_WEBVTT_STEP_CUE_LOOP)
            {
                /*
                16. Cue loop: If the already collected line flag is set, then jump to the step labeled cue
                    creation.
                */
                if(aDecoder->b_already_collected_line_flag)
                {
                    step = CAPTRANS_DECODE_WEBVTT_STEP_CUE_CREATION;
                }
                else
                {
                    /*
                    17. Collect a sequence of characters that are U+000A LINE FEED (LF) characters.

                    18. Collect a sequence of characters that are not U+000A LINE FEED (LF) characters. Let line
                        be those characters, if any.
                    */
                    if(!aDecoder->b_new_line)
                    {
                        aDecoder->b_need_new_line = true;
                    }
                    else
                    {
                        aDecoder->b_new_line = false;
                        /*
                        19. If line is the empty string, then jump to the step labeled end. (In such a case, position
                            is also forcibly past the end of input.)
                        */
                        if(line_length == 0U)
                        {
                            step = CAPTRANS_DECODE_WEBVTT_STEP_END;
                        }
                        else
                        {
                            step = CAPTRANS_DECODE_WEBVTT_STEP_CUE_CREATION;
                        }
                    }
                }
            }
            if(step == CAPTRANS_DECODE_WEBVTT_STEP_CUE_CREATION)
            {
                /*
                20. Cue creation: Let cue be a new text track cue.
                */
                CAPTRANS_MEMSET(&aDecoder->cue_attributes, 0, sizeof(CAPTRANS_OUTPUT_ATTRIBUTE_Cue));
                /*
                21. Let cue's text track cue identifier be the empty string.

                22. Let cue's text track cue pause-on-exit flag be false.
                */
                /*
                23. Let cue's text track cue writing direction be horizontal.
                */
                aDecoder->cue_attributes.vertical = CAPTRANS_OUTPUT_WritingDirection_Horizontal;

                /*
                24. Let cue's text track cue region identifier be the empty string.
                */
                aDecoder->cue_region_handle = CAPTRANS_HANDLE_INVALID;

                /*
                25. Let cue's text track cue snap-to-lines flag be true.
                */
                aDecoder->cue_attributes.snapToLines = true;

                /*
                26. Let cue's text track cue line position be auto.
                */
                aDecoder->cue_attributes.line = CAPTRANS_OUTPUT_CUE_LINE_AUTO;
                /*
                27. Let cue's text track cue text position be 50.
                */
                aDecoder->cue_attributes.position = 50U;

                /*
                28. Let cue's text track cue size be 100.
                */
                aDecoder->cue_attributes.size = 100U;

                /*
                29. Let cue's text track cue alignment be middle alignment.
                */
                aDecoder->cue_attributes.align = CAPTRANS_OUTPUT_CUE_Align_Middle;

                /*
                30. Let cue's text track cue text be the empty string.
                */
                aDecoder->cue_text_length = 0x00U;

                /*
                31. If line contains the three-character substring "-->" (U+002D HYPHEN-MINUS, U+002D HYPHEN-MINUS,
                    U+003E GREATER-THAN SIGN), then jump to the step labeled timings below.
                */
                if(b_timing)
                {
                    step = CAPTRANS_DECODE_WEBVTT_STEP_TIMINGS;
                }
                else
                {
                    /*
                    32. Let cue's text track cue identifier be line.
                    */

                    /*
                    33. If position is past the end of input, then discard cue and jump to the step labeled end.

                    34. If the character indicated by position is a U+000A LINE FEED (LF) character, advance position
                        to the next character in input.

                    35. Collect a sequence of characters that are not U+000A LINE FEED (LF) characters. Let line be
                        those characters, if any.
                    */
                    if(!aDecoder->b_new_line)
                    {
                        aDecoder->b_need_new_line = true;
                    }
                    else
                    {
                        aDecoder->b_new_line = false;
                        /*
                        36. If line is the empty string, then discard cue and jump to the step labeled cue loop.
                        */
                        if(line_length == 0U)
                        {
                            step = CAPTRANS_DECODE_WEBVTT_STEP_CUE_LOOP;
                        }
                        else
                        {
                            step = CAPTRANS_DECODE_WEBVTT_STEP_TIMINGS;
                        }
                    }
                }
            }
            if(step == CAPTRANS_DECODE_WEBVTT_STEP_TIMINGS)
            {
                /*
                37. Timings: Unset the already collected line flag.
                */
                aDecoder->b_already_collected_line_flag = false;

                /*
                38. Collect WebVTT cue timings and settings from line, using cue for the results. If that fails,
                    jump to the step labeled bad cue.
                */
                if(!CAPTRANS_DECODE_WEBVTT_ParseTimings(aDecoder, line, line_length))
                {
                    step = CAPTRANS_DECODE_WEBVTT_STEP_BAD_CUE;
                }
                else
                {
                    /*
                    39. Let cue text be the empty string.
                    */
                    aDecoder->cue_text_length = 0x00U;
                    step = CAPTRANS_DECODE_WEBVTT_STEP_CUE_TEXT_LOOP;
                }
            }

            if(step == CAPTRANS_DECODE_WEBVTT_STEP_CUE_TEXT_LOOP)
            {
                /*
                40. Cue text loop: If position is past the end of input, then jump to the step labeled cue text
                    processing.

                41. If the character indicated by position is a U+000A LINE FEED (LF) character, advance position
                    to the next character in input.

                42. Collect a sequence of characters that are not U+000A LINE FEED (LF) characters. Let line be
                    those characters, if any.
                */
                if(!aDecoder->b_new_line)
                {
                    aDecoder->b_need_new_line = true;
                }
                else
                {
                    aDecoder->b_new_line = false;
                    /*
                    43. If line is the empty string, then jump to the step labeled cue text processing.
                    */
                    if(line_length == 0U)
                    {
                        step = CAPTRANS_DECODE_WEBVTT_STEP_CUE_TEXT_PROCESSING;
                    }
                    else
                    {
                        /*
                        44. If line contains the three-character substring "-->" (U+002D HYPHEN-MINUS, U+002D HYPHEN-MINUS,
                            U+003E GREATER-THAN SIGN), then set the already collected line flag and jump to the step
                            labeled cue text processing.
                        */
                        if(b_timing)
                        {
                            aDecoder->b_already_collected_line_flag = true;
                            step = CAPTRANS_DECODE_WEBVTT_STEP_CUE_TEXT_PROCESSING;
                        }
                        else
                        {
                            /*
                            45. If cue text is not empty, append a U+000A LINE FEED (LF) character to cue text.
                            */
                            if(aDecoder->cue_text_length != 0x00U)
                            {
                                aDecoder->cue_text[aDecoder->cue_text_length++] += 0x0AU;
                            }

                            /*
                            46. Let cue text be the concatenation of cue text and line.
                            */
                            CAPTRANS_MEMCPY(&aDecoder->cue_text[aDecoder->cue_text_length], line, (size_t)line_length);
                            aDecoder->cue_text_length += line_length;

                            /*
                            47. Return to the step labeled cue text loop.
                            */
                            step = CAPTRANS_DECODE_WEBVTT_STEP_CUE_TEXT_LOOP;
                        }
                    }
                }
            }
            if(step == CAPTRANS_DECODE_WEBVTT_STEP_CUE_TEXT_PROCESSING)
            {
                CAPTRANS_DECODE_WEBVTT_InternalNodeObject result;
                /*
                48. Cue text processing: Let the text track cue text of cue be cue text, and let the rules for
                    rendering the cue in isolation be the rules for interpreting WebVTT cue text.
                */
                CAPTRANS_DECODE_WEBVTT_CueTextProcessing(aDecoder, aDecoder->cue_text, aDecoder->cue_text_length, &result);

                /*
                49. Add cue to the text track list of cues output.
                */
                CAPTRANS_DECODE_WEBVTT_OutputCue(aDecoder, &result);

                /*
                50. Jump to the step labeled cue loop.
                */
                step = CAPTRANS_DECODE_WEBVTT_STEP_CUE_LOOP;
            }
            if(step == CAPTRANS_DECODE_WEBVTT_STEP_BAD_CUE)
            {
                /*
                51. Bad cue: Discard cue.
                */
                step = CAPTRANS_DECODE_WEBVTT_STEP_BAD_CUE_LOOP;
            }
            if(step == CAPTRANS_DECODE_WEBVTT_STEP_BAD_CUE_LOOP)
            {
                /*
                52. Bad cue loop: If position is past the end of input, then jump to the step labeled end.

                53. If the character indicated by position is a U+000A LINE FEED (LF) character, advance position
                    to the next character in input.

                54. Collect a sequence of characters that are not U+000A LINE FEED (LF) characters. Let line be
                    those characters, if any.
                */
                if(!aDecoder->b_new_line)
                {
                    aDecoder->b_need_new_line = true;
                }
                else
                {
                    aDecoder->b_new_line = false;
                    /*
                    55. If line contains the three-character substring "-->" (U+002D HYPHEN-MINUS, U+002D HYPHEN-MINUS,
                        U+003E GREATER-THAN SIGN), then set the already collected line flag and jump to the step
                        labeled cue loop.
                    */
                    if(b_timing)
                    {
                        aDecoder->b_already_collected_line_flag = true;
                        step = CAPTRANS_DECODE_WEBVTT_STEP_CUE_LOOP;
                    }
                    /*
                    56. If line is the empty string, then jump to the step labeled cue loop.
                    */
                    else if(line_length == 0U)
                    {
                        step = CAPTRANS_DECODE_WEBVTT_STEP_CUE_LOOP;
                    }
                    /*
                    57. Otherwise, jump to the step labeled bad cue loop.
                    */
                    else
                    {
                        step = CAPTRANS_DECODE_WEBVTT_STEP_BAD_CUE_LOOP;
                    }
                }
            }
            if(step == CAPTRANS_DECODE_WEBVTT_STEP_END)
            {
                /*
                58. End: The file has ended. Abort these steps. The WebVTT parser has finished. The file was
                    successfully processed.
                */
            }
        }
        CAPTRANS_UTILS_FreeLine(&aDecoder->input_chunk_list, line);
        status = CAPTRANS_UTILS_ReadLine(&aDecoder->input_chunk_list, &line, &line_length);
    }

    aDecoder->step = (int)step;
    DIAG_LOG_FN_EXIT(CAPTRANS_LogID, 0U);
}


PRIVATE void CAPTRANS_DECODE_WEBVTT_ParseRegion(const CAPTRANS_DECODE_WEBVTT_Decoder *aDecoder, const uint8_t *input, uint32_t input_length, CAPTRANS_OUTPUT_ATTRIBUTE_Region *region)
{
    uint32_t i;
    uint32_t j;
    bool b_check;
    uint32_t settings_count = 0U;
    uint8_t settings[CAPTRANS_DECODE_WEBVTT_TIMING_MAX_SETTINGS][CAPTRANS_DECODE_WEBVTT_MAX_SETTING_LENGTH+1U];
    uint32_t settings_length[CAPTRANS_DECODE_WEBVTT_TIMING_MAX_SETTINGS] = {0U};
    const uint8_t* setting;
    uint32_t setting_length;
    int32_t number;
    uint8_t name[CAPTRANS_DECODE_WEBVTT_MAX_SETTING_LENGTH];
    uint8_t value[CAPTRANS_DECODE_WEBVTT_MAX_SETTING_LENGTH];
    uint32_t value_length;
    float value_percentage;
    uint8_t anchorX[CAPTRANS_DECODE_WEBVTT_MAX_SETTING_LENGTH];
    uint32_t anchorX_length;
    float anchorX_percentage;
    uint8_t anchorY[CAPTRANS_DECODE_WEBVTT_MAX_SETTING_LENGTH];
    uint32_t anchorY_length;
    float anchorY_percentage;
    bool bx;
    bool by;

    /*
    5.2 WebVTT region settings parsing

    When the WebVTT parser requires that the user agent collect WebVTT region settings from a string
    input for a text track, the user agent must run the following algorithm.

    A WebVTT region object is a conceptual construct to represent a WebVTT region that is used as a
    root node for lists of WebVTT node objects. This algorithm returns a list of WebVTT Region Objects.
    */
    /*
    1.  Let settings be the result of splitting input on spaces.
    */
    setting_length = 0U;
    i = 0U;
    while(i < input_length)
    {
        if(input[i] == 0x20U)
        {
            if(settings_length[settings_count] > 0U)
            {
                if(settings_length[settings_count] < CAPTRANS_DECODE_WEBVTT_MAX_SETTING_LENGTH)
                {
                    settings[settings_count][settings_length[settings_count]] = 0x00U;
                }
                settings_count++;
                if(settings_count >= CAPTRANS_DECODE_WEBVTT_TIMING_MAX_SETTINGS)
                {
                    break;
                }
            }
        }
        else
        {
            if(settings_length[settings_count] < CAPTRANS_DECODE_WEBVTT_MAX_SETTING_LENGTH)
            {
                settings[settings_count][settings_length[settings_count]] = input[i];
                settings_length[settings_count]++;
            }

        }
        i++;
    }
    if(settings_length[settings_count] > 0U)
    {
        if(settings_length[settings_count] < CAPTRANS_DECODE_WEBVTT_MAX_SETTING_LENGTH)
        {
            settings[settings_count][settings_length[settings_count]] = 0x00U;
        }
        settings_count++;
    }

    /*
    2.  For each token setting in the list settings, run the following substeps:
    */
    for(i = 0U; i < settings_count; i++)
    {
        setting = settings[i];
        setting_length = settings_length[i];

        /*
        1.  If setting does not contain a U+003D EQUALS SIGN character (=), or if the first U+003D
            EQUALS SIGN character (=) in setting is either the first or last character of setting, then
            jump to the step labeled next setting.
        */
        for(j = 0U; j < setting_length; j++)
        {
            if(setting[j] == 0x3DU)
            {
                break;
            }
        }
        if((j != setting_length) && (j != 0U) && (j != (setting_length-1U)))
        {
            /*
            2.  Let name be the leading substring of setting up to and excluding the first U+003D EQUALS
                SIGN character (=) in that string.
            */
            CAPTRANS_MEMCPY(name, setting, (size_t)j);
            name[j] = 0x00U;

            /*
            3. Let value be the trailing substring of setting starting from the character immediately after the
                first U+003D EQUALS SIGN character (=) in that string.
            */
            value_length = setting_length-(j+1U);
            CAPTRANS_MEMCPY(value, &setting[j+1U], (size_t)value_length);
            value[value_length] = 0x00U;

            /*
            4. Run the appropriate substeps that apply for the value of name, as follows:
            */
            /*
            If name is a case-sensitive match for "id"
            */
            if(strncmp((const char*)name, "id", CAPTRANS_DECODE_WEBVTT_MAX_SETTING_LENGTH) == 0)
            {
                /*
                Let region's identifier be value.
                */
                region->region_id = CAPTRANS_ALLOC(value_length+1U);
                if(region->region_id != NULL)
                {
                    CAPTRANS_MEMCPY((uint8_t*)region->region_id, value, (size_t)value_length+(size_t)1U);
                }
            }
            /*
            Otherwise if name is a case-sensitive match for "width"
            */
            else if(strncmp((const char*)name, "width", CAPTRANS_DECODE_WEBVTT_MAX_SETTING_LENGTH) == 0)
            {
                /*
                If parse a percentage string from value returns a percentage,
                let region's text track region width be percentage.
                */
                if(CAPTRANS_DECODE_WEBVTT_ParseAPercentageString(value, value_length, &value_percentage))
                {
                    region->width = (uint32_t)value_percentage;
                }
             }
            /*
            Otherwise if name is a case-sensitive match for "lines"
            */
            else if(strncmp((const char*)name, "lines", CAPTRANS_DECODE_WEBVTT_MAX_SETTING_LENGTH) == 0)
            {
                /*
                1.  If value contains any characters other than ASCII digits, then jump to the step
                labeled next setting.
                */
                b_check = true;
                for(j = 0U; j < value_length; j++)
                {
                    if((value[j] < (uint8_t)'0') || (value[j] > (uint8_t)'9'))
                    {
                        b_check = false;
                    }
                }
                if(b_check)
                {
                    /*
                    2.  Interpret value as an integer, and let number be that number.
                    */
                    number = (int32_t)strtol((const char*)value, NULL, 10);
                    /*
                    3.  Let region's text track region lines be number.
                    */
                    region->lines = (uint32_t)number;
                    region->height = (uint32_t)number * 16U;
                }
            }
            /*
            Otherwise if name is a case-sensitive match for "regionanchor"
            */
            else if(strncmp((const char*)name, "regionanchor", CAPTRANS_DECODE_WEBVTT_MAX_SETTING_LENGTH) == 0)
            {
                /*
                1.  If value does not contain a U+002C COMMA character (,), then jump to the step
                labeled next setting.
                */
                for(j = 0U; j < value_length; j++)
                {
                    if(value[j] == 0x2CU)
                    {
                        break;
                    }
                }
                if(j < value_length)
                {
                    /*
                    2.  Let anchorX be the leading substring of value up to and excluding the first U+002C
                    COMMA character (,) in that string.
                    */
                    anchorX_length = j;
                    CAPTRANS_MEMCPY(anchorX, value, (size_t)anchorX_length);
                    anchorX[anchorX_length] = 0x00U;

                    /*
                    3.  Let anchorY be the trailing substring of value starting from the character
                    immediately after the first U+002C COMMA character (,) in that string.
                    */
                    anchorY_length = value_length - (j+1U);
                    CAPTRANS_MEMCPY(anchorY, &value[j+1U], (size_t)anchorY_length);
                    anchorY[anchorY_length] = 0x00U;

                    /*
                    4.  If parse a percentage string from anchorX or parse a percentage string from
                    anchorY don't return a percentage, then jump to the step labeled next setting.
                    */
                    bx = CAPTRANS_DECODE_WEBVTT_ParseAPercentageString(anchorX, anchorX_length, &anchorX_percentage);
                    by = CAPTRANS_DECODE_WEBVTT_ParseAPercentageString(anchorY, anchorY_length, &anchorY_percentage);
                    if(bx && by)
                    {
                        /*
                        5.  Let region's text track region anchor point be the tuple of the percentage values
                        calculated from anchorX and anchorY.
                        */
                        region->regionAnchorX = (uint32_t)anchorX_percentage;
                        region->regionAnchorY = (uint32_t)anchorY_percentage;
                    }
                }
            }
            /*
            Otherwise if name is a case-sensitive match for "viewportanchor"
            */
            else if(strncmp((const char*)name, "viewportanchor", CAPTRANS_DECODE_WEBVTT_MAX_SETTING_LENGTH) == 0)
            {
                /*
                1.  If value does not contain a U+002C COMMA character (,), then jump to the step
                labeled next setting.
                */
                for(j = 0U; j < value_length; j++)
                {
                    if(value[j] == 0x2CU)
                    {
                        break;
                    }
                }
                if(j < value_length)
                {
                    /*
                    2.  Let anchorX be the leading substring of value up to and excluding the first U+002C
                    COMMA character (,) in that string.
                    */
                    anchorX_length = j;
                    CAPTRANS_MEMCPY(anchorX, value, (size_t)anchorX_length);
                    anchorX[anchorX_length] = 0x00U;

                    /*
                    3.  Let anchorY be the trailing substring of value starting from the character
                    immediately after the first U+002C COMMA character (,) in that string.
                    */
                    anchorY_length = value_length - (j+1U);
                    CAPTRANS_MEMCPY(anchorY, &value[j+1U], (size_t)anchorY_length);
                    anchorY[anchorY_length] = 0x00U;

                    /*
                    4.  If parse a percentage string from anchorX or parse a percentage string from
                    anchorY don't return a percentage, then jump to the step labeled next setting.
                    */
                    bx = CAPTRANS_DECODE_WEBVTT_ParseAPercentageString(anchorX, anchorX_length, &anchorX_percentage);
                    by = CAPTRANS_DECODE_WEBVTT_ParseAPercentageString(anchorY, anchorY_length, &anchorY_percentage);
                    if(bx && by)
                    {
                        /*
                        5.  Let region's text track region anchor point be the tuple of the percentage values
                        calculated from anchorX and anchorY.
                        */
                        region->regionViewportAnchorX = (uint32_t)anchorX_percentage;
                        region->regionViewportAnchorY = (uint32_t)anchorY_percentage;
                    }
                }
            }
            /*
            Otherwise if name is a case-sensitive match for "scroll"
            */
            else if(strncmp((const char*)name, "scroll", CAPTRANS_DECODE_WEBVTT_MAX_SETTING_LENGTH) == 0)
            {
                /*
                1. If value is a case-sensitive match for the string "up", then let region's scroll
                value be "scroll up".
                */
                if(strncmp((const char*)value, "up", CAPTRANS_DECODE_WEBVTT_MAX_SETTING_LENGTH) == 0)
                {
                    region->scroll = CAPTRANS_OUTPUT_REGION_Scroll_Up;
                }
            }
            else
            {
                /* Unhandled value */
            }
        }
        /*
        5.Next setting: Continue to the next setting, if any.
        */
    }
}

bool CAPTRANS_DECODE_WEBVTT_ParseAPercentageString(const uint8_t *input, uint32_t input_length, float *percentage)
{
    bool b_check = true;
    bool b_digit = false;
    bool b_dot = false;
    float f_percent;
    uint32_t i;

    /*
    The rules to parse a percentage string are as follows. This will return a percentage value or,
    if at any point the algorithm says that it "fails", this means that it is aborted at that point
    with an IndexSizeError and returns nothing.
    */
    /*
    1.  Let input be the string being parsed.
    */

    /*
    2.  If input contains any characters other than U+0025 PERCENT SIGN characters (%), U+002E DOT
        characters (.) and ASCII digits, then fail.
    3.  If input does not contain at least one ASCII digit, then fail.
    4.  If input contains more than one U+002E DOT character (.), then fail.
    5.  If any character in input other than the last character is a U+0025 PERCENT SIGN character
        (%), then fail.
    6.  If the last character in input is not a U+0025 PERCENT SIGN character (%), then fail.
    */
    for(i = 0U; i < input_length; i++)
    {
        if((input[i] >= (uint8_t)'0') && (input[i] <= (uint8_t)'9'))
        {
            b_digit = true;
        }
        else if(input[i] == 0x2EU)
        {
            if(b_dot)
            {
                b_check = false;
            }
            b_dot = true;
        }
        else if(input[i] == 0x25U)
        {
             if(i < (input_length - 1U))
             {
                b_check = false;
             }
        }
        else
        {
            b_check = false;
        }
    }
    if(b_check && b_digit)
    {
        /*
        7.  Ignoring the trailing percent sign, interpret input as a real number. Let that number be
            the percentage.
        */
        f_percent = (float)strtod((const char*)input, NULL);

        /*
        8.  If percentage is outside the range 0.0% .. 100.0%, fail.
        */
        if((f_percent < 0.0f) || (f_percent > 100.0f))
        {
            b_check = false;
        }
        else
        {
            /*
            9.  Return percentage.
            */
            *percentage = f_percent;
        }
    }
    return b_check;
}

PRIVATE bool CAPTRANS_DECODE_WEBVTT_ParseTimings(CAPTRANS_DECODE_WEBVTT_Decoder *aDecoder, const uint8_t *line, uint32_t line_length)
{
    bool return_value = true;
    uint32_t i;
    uint32_t j;
    int32_t number;
    uint8_t name[CAPTRANS_DECODE_WEBVTT_MAX_SETTING_LENGTH];
    uint8_t value[CAPTRANS_DECODE_WEBVTT_MAX_SETTING_LENGTH];
    uint32_t value_length;
    bool b_check;
    bool b_digit;
    const uint8_t* setting;
    uint32_t setting_length;
    uint32_t settings_count = 0U;
    uint8_t settings[CAPTRANS_DECODE_WEBVTT_TIMING_MAX_SETTINGS][CAPTRANS_DECODE_WEBVTT_MAX_SETTING_LENGTH+1U];
    uint32_t settings_length[CAPTRANS_DECODE_WEBVTT_TIMING_MAX_SETTINGS] = {0U};
    uint32_t remainder;

    /*
    5.3 WebVTT cue timings and settings parsing
    When the algorithm above requires that the user agent Collect WebVTT cue timings and settings
    from a string input for a text track cue cue, the user agent must run the following algorithm.
    */
    /*
    1.  Let input be the string being parsed.
    */
    const uint8_t* input = line;
    uint32_t input_length = line_length;

    /*
    2.  Let position be a pointer into input, initially pointing at the start of the string.
    */
    uint32_t position = 0U;

    /*
    3.  Skip whitespace.
    */
    while(position < input_length)
    {
        if( (input[position] != 0x09U) &&
            (input[position] != 0x0AU) &&
            (input[position] != 0x0BU) &&
            (input[position] != 0x0CU) &&
            (input[position] != 0x0DU) &&
            (input[position] != 0x20U))
        {
            break;
        }
        position++;
    }

    /*
    4.  Collect a WebVTT timestamp. If that algorithm fails, then abort these steps and return failure.
        Otherwise, let cue's text track cue start time be the collected time.
    */
    return_value = CAPTRANS_DECODE_WEBVTT_CollectTimestamp(input, input_length, &position, &aDecoder->cue_start_time.ms);
    if(return_value)
    {

        /*
        5.  Skip whitespace.
        */
        while(position < input_length)
        {
            if( (input[position] != 0x09U) &&
                (input[position] != 0x0AU) &&
                (input[position] != 0x0BU) &&
                (input[position] != 0x0CU) &&
                (input[position] != 0x0DU) &&
                (input[position] != 0x20U))
            {
                break;
            }
            position++;
        }

        /*
        6.  If the character at position is not a U+002D HYPHEN-MINUS character (-) then abort these steps
            and return failure. Otherwise, move position forwards one character.
        */
        if(input[position] != 0x2DU)
        {
            return_value = false;
        }
        else
        {
            position++;

            /*
            7.  If the character at position is not a U+002D HYPHEN-MINUS character (-) then abort these steps
                and return failure. Otherwise, move position forwards one character.
            */
            if(input[position] != 0x2DU)
            {
                return_value = false;
            }
            else
            {
                position++;

                /*
                8.  If the character at position is not a U+003E GREATER-THAN SIGN character (>) then abort these
                    steps and return failure. Otherwise, move position forwards one character.
                */
                if(input[position] != 0x3EU)
                {
                    return_value = false;
                }
                else
                {
                    position++;

                    /*
                    9.  Skip whitespace.
                    */
                    while(position < input_length)
                    {
                        if( (input[position] != 0x09U) &&
                            (input[position] != 0x0AU) &&
                            (input[position] != 0x0BU) &&
                            (input[position] != 0x0CU) &&
                            (input[position] != 0x0DU) &&
                            (input[position] != 0x20U))
                        {
                            break;
                        }
                        position++;
                    }

                    /*
                    10. Collect a WebVTT timestamp. If that algorithm fails, then abort these steps and return failure.
                        Otherwise, let cue's text track cue end time be the collected time.
                    */
                    return_value = CAPTRANS_DECODE_WEBVTT_CollectTimestamp(input, input_length, &position, &aDecoder->cue_end_time.ms);
                    if(return_value)
                    {
                        /*
                        11. Let remainder be the trailing substring of input starting at position.
                        */
                        remainder = position;

                        /*
                        12. Parse the WebVTT settings given by remainder for cue.
                            When the user agent is to Parse the WebVTT settings given by a string input for a text track
                            cue cue, the user agent must run the following steps:
                        */
                        /*
                        1.  Let settings be the result of splitting input on spaces.
                        */
                        settings_count = 0U;
                        while(remainder < input_length)
                        {
                            if(input[remainder] == 0x20U)
                            {
                                if(settings_length[settings_count] > 0U)
                                {
                                    if(settings_length[settings_count] < CAPTRANS_DECODE_WEBVTT_MAX_SETTING_LENGTH)
                                    {
                                        settings[settings_count][settings_length[settings_count]] = 0x00U;
                                    }
                                    settings_count++;
                                    settings_length[settings_count] = 0U;
                                    if(settings_count >= CAPTRANS_DECODE_WEBVTT_TIMING_MAX_SETTINGS)
                                    {
                                        break;
                                    }
                                }
                            }
                            else
                            {
                                if(settings_length[settings_count] < CAPTRANS_DECODE_WEBVTT_MAX_SETTING_LENGTH)
                                {
                                    settings[settings_count][settings_length[settings_count]] = input[remainder];
                                    settings_length[settings_count]++;
                                }

                            }
                            remainder++;
                        }
                        if(settings_length[settings_count] > 0U)
                        {
                            if(settings_length[settings_count] < CAPTRANS_DECODE_WEBVTT_MAX_SETTING_LENGTH)
                            {
                                settings[settings_count][settings_length[settings_count]] = 0x00U;
                            }
                            settings_count++;
                        }

                        /*
                        2.  For each token setting in the list settings, run the following substeps:
                        */
                        for(i = 0U; i < settings_count; i++)
                        {
                            setting = settings[i];
                            setting_length = settings_length[i];

                            /*
                            1.  If setting does not contain a U+003A COLON character (:), or if the first U+003A COLON
                                character (:) in setting is either the first or last character of setting, then jump to
                                the step labeled next setting.
                            */
                            for(j = 0U; j < setting_length; j++)
                            {
                                if(setting[j] == 0x3AU)
                                {
                                    break;
                                }
                            }
                            if((j != setting_length) && (j != 0U) && (j != (setting_length-1U)))
                            {
                                /*
                                2.  Let name be the leading substring of setting up to and excluding the first U+003A COLON
                                    character (:) in that string.
                                */
                                CAPTRANS_MEMCPY(name, setting, (size_t)j);
                                name[j] = 0x00U;

                                /*
                                3.  Let value be the trailing substring of setting starting from the character immediately
                                    after the first U+003A COLON character (:) in that string.
                                */
                                value_length = setting_length-j;
                                CAPTRANS_MEMCPY(value, &setting[j+1U], (size_t)value_length);
                                value[value_length] = 0x00U;

                                /*
                                4.  Run the appropriate substeps that apply for the value of name, as follows:
                                */
                                /*
                                If name is a case-sensitive match for "region"
                                */
                                if(strncmp((const char*)name, "region", CAPTRANS_DECODE_WEBVTT_MAX_SETTING_LENGTH) == 0)
                                {
                                    /*
                                    1.  Let cue's text track cue region identifier be value.
                                    */
                                    uint32_t region_idx;
                                    if(CAPTRANS_DECODE_WEBVTT_GetRegionIdx(aDecoder, value, &region_idx))
                                    {
                                        aDecoder->cue_region_handle = aDecoder->regions[region_idx];
                                    }
                                    else
                                    {
                                        aDecoder->cue_region_handle = CAPTRANS_HANDLE_INVALID;
                                    }
                                }
                                /*
                                If name is a case-sensitive match for "vertical"
                                */
                                else if(strncmp((const char*)name, "vertical", CAPTRANS_DECODE_WEBVTT_MAX_SETTING_LENGTH) == 0)
                                {
                                    /*
                                    1.  If value is a case-sensitive match for the string "rl", then let cue's text
                                        track cue writing direction be vertical growing left.
                                    */
                                    if(strncmp((const char*)value, "rl", CAPTRANS_DECODE_WEBVTT_MAX_SETTING_LENGTH) == 0)
                                    {
                                        aDecoder->cue_attributes.vertical = CAPTRANS_OUTPUT_WritingDirection_VerticalGrowingLeft;
                                    }
                                    /*
                                    2.  Otherwise, if value is a case-sensitive match for the string "lr", then let
                                        cue's text track cue writing direction be vertical growing right.
                                    */
                                    else if(strncmp((const char*)value, "lr", CAPTRANS_DECODE_WEBVTT_MAX_SETTING_LENGTH) == 0)
                                    {
                                        aDecoder->cue_attributes.vertical = CAPTRANS_OUTPUT_WritingDirection_VerticalGrowingRight;
                                    }
                                    else
                                    {
                                        /* unknown value */
                                    }
                                }
                                /*
                                If name is a case-sensitive match for "line"
                                */
                                else if(strncmp((const char*)name, "line", CAPTRANS_DECODE_WEBVTT_MAX_SETTING_LENGTH) == 0)
                                {
                                    /*
                                    1.  If value contains any characters other than U+002D HYPHEN-MINUS characters (-),
                                        U+0025 PERCENT SIGN characters (%), and ASCII digits, then jump to the step
                                        labeled next setting.
                                    2.  If value does not contain at least one ASCII digit, then jump to the step
                                        labeled next setting.
                                    3.  If any character in value other than the first character is a U+002D
                                        HYPHEN-MINUS character (-), then jump to the step labeled next setting.
                                    4.  If any character in value other than the last character is a U+0025 PERCENT
                                        SIGN character (%), then jump to the step labeled next setting.
                                    */
                                    b_check = true;
                                    b_digit = false;
                                    for(j = 0U; j < value_length; j++)
                                    {
                                        if((value[j] >= (uint8_t)'0') && (value[j] <= (uint8_t)'9'))
                                        {
                                            b_digit = true;
                                        }
                                        else if((value[j] != 0x2DU) || (j != 0U))
                                        {
                                            b_check = false;
                                        }
                                        else if((value[j] != 0x25U) || (j != (value_length-1U)))
                                        {
                                            b_check = false;
                                        }
                                        else
                                        {
                                            /* continue */
                                        }
                                    }
                                    if(b_check && b_digit)
                                    {
                                        /*
                                        5.  If the first character in value is a U+002D HYPHEN-MINUS character (-) and the
                                            last character in value is a U+0025 PERCENT SIGN character (%), then jump to
                                            the step labeled next setting.
                                        */
                                        if((value[0U] != 0x2DU) || (value[value_length-1U] != 0x25U))
                                        {
                                            /*
                                            6.  Ignoring the trailing percent sign, if any, interpret value as a (potentially
                                                signed) integer, and let number be that number.
                                            */
                                            number = (int32_t)strtol((const char*)value, NULL, 10);

                                            /*
                                            7.  If the last character in value is a U+0025 PERCENT SIGN character (%), but
                                                number is not in the range 0 = number = 100, then jump to the step labeled
                                                next setting.
                                            */
                                            if((value[value_length-1U] != 0x25U) || (number >= 0) || (number <= 100))
                                            {
                                                /*
                                                8.  Let cue's text track cue line position be number.
                                                */
                                                aDecoder->cue_attributes.line = (uint32_t)number; /* TODO: RAY: can line be negative ?*/

                                                /*
                                                9.  If the last character in value is a U+0025 PERCENT SIGN character (%), then let
                                                    cue's text track cue snap-to-lines flag be false. Otherwise, let it be true.
                                                */
                                                if(value[value_length-1U] != 0x25U)
                                                {
                                                    aDecoder->cue_attributes.snapToLines = false;
                                                }
                                                else
                                                {
                                                    aDecoder->cue_attributes.snapToLines = true;
                                                }
                                            }
                                        }
                                    }
                                }
                                /*
                                If name is a case-sensitive match for "position"
                                */
                                else if(strncmp((const char*)name, "position", CAPTRANS_DECODE_WEBVTT_MAX_SETTING_LENGTH) == 0)
                                {
                                    /*
                                    1.  If value contains any characters other than U+0025 PERCENT SIGN characters (%)
                                        and ASCII digits, then jump to the step labeled next setting.
                                    2.  If value does not contain at least one ASCII digit, then jump to the step
                                        labeled next setting.
                                    3.  If any character in value other than the last character is a U+0025 PERCENT
                                        SIGN character (%), then jump to the step labeled next setting.
                                    */
                                    b_check = true;
                                    b_digit = false;
                                    for(j = 0U; j < value_length; j++)
                                    {
                                        if((value[j] < (uint8_t)'0') && (value[j] > (uint8_t)'9'))
                                        {
                                            b_digit = true;
                                        }
                                        else if((value[j] != 0x25U) || (j != (value_length-1U)))
                                        {
                                            b_check = false;
                                        }
                                        else
                                        {
                                            /* continue */
                                        }
                                    }
                                    if(b_check && b_digit)
                                    {
                                        /*
                                        4.  If the last character in value is not a U+0025 PERCENT SIGN character (%), then
                                            jump to the step labeled next setting.
                                        */
                                        if(value[value_length-1U] == 0x25U)
                                        {
                                            /*
                                            5.  Ignoring the trailing percent sign, interpret value as an integer, and let
                                                number be that number.
                                            */
                                            number = (int32_t)strtol((const char*)value, NULL, 10);

                                            /*
                                            6.  If number is not in the range 0 = number = 100, then jump to the step labeled
                                                next setting.
                                            */
                                            if((number >= 0) || (number <= 100))
                                            {
                                                /*
                                                7.  Let cue's text track cue text position be number.
                                                */
                                                aDecoder->cue_attributes.position = (uint32_t)number;
                                            }
                                        }
                                    }
                                }
                                /*
                                If name is a case-sensitive match for "size"
                                */
                                else if(strncmp((const char*)name, "size", CAPTRANS_DECODE_WEBVTT_MAX_SETTING_LENGTH) == 0)
                                {
                                    /*
                                    1.  If value contains any characters other than U+0025 PERCENT SIGN characters (%)
                                        and ASCII digits, then jump to the step labeled next setting.
                                    2.  If value does not contain at least one ASCII digit, then jump to the step
                                        labeled next setting.
                                    3.  If any character in value other than the last character is a U+0025 PERCENT
                                        SIGN character (%), then jump to the step labeled next setting.
                                    */
                                    b_check = true;
                                    b_digit = false;
                                    for(j = 0U; j < value_length; j++)
                                    {
                                        if((value[j] < (uint8_t)'0') && (value[j] > (uint8_t)'9'))
                                        {
                                            b_digit = true;
                                        }
                                        else if((value[j] != 0x25U) || (j != (value_length-1U)))
                                        {
                                            b_check = false;
                                        }
                                        else
                                        {
                                            /* continue */
                                        }
                                    }
                                    if(b_check && b_digit)
                                    {
                                        /*
                                        4.  If the last character in value is not a U+0025 PERCENT SIGN character (%), then
                                            jump to the step labeled next setting.
                                        */
                                        if(value[value_length-1U] == 0x25U)
                                        {
                                            /*
                                            5.  Ignoring the trailing percent sign, interpret value as an integer, and let
                                                number be that number.
                                            */
                                            number = (int32_t)strtol((const char*)value, NULL, 10);

                                            /*
                                            6.  If number is not in the range 0 = number = 100, then jump to the step labeled
                                                next setting.
                                            */
                                            if((number >= 0) || (number <= 100))
                                            {
                                                /*
                                                7.  Let cue's text track cue size be number.
                                                */
                                                aDecoder->cue_attributes.size = (uint32_t)number;
                                            }
                                        }
                                    }
                                }
                                /*
                                If name is a case-sensitive match for "align"
                                */
                                else if(strncmp((const char*)name, "align", CAPTRANS_DECODE_WEBVTT_MAX_SETTING_LENGTH) == 0)
                                {
                                    /*
                                    1.  If value is a case-sensitive match for the string "start", then let cue's text
                                    */
                                    if(strncmp((const char*)value, "start", CAPTRANS_DECODE_WEBVTT_MAX_SETTING_LENGTH) == 0)
                                    {
                                        /*
                                        track cue alignment be start alignment.
                                        */
                                        aDecoder->cue_attributes.align = CAPTRANS_OUTPUT_CUE_Align_Start;
                                    }
                                    /*
                                    2.  If value is a case-sensitive match for the string "middle", then let cue's text
                                    */
                                    else if(strncmp((const char*)value, "middle", CAPTRANS_DECODE_WEBVTT_MAX_SETTING_LENGTH) == 0)
                                    {
                                        /*
                                        track cue alignment be middle alignment.
                                        */
                                        aDecoder->cue_attributes.align = CAPTRANS_OUTPUT_CUE_Align_Middle;
                                    }
                                    /*
                                    3.  If value is a case-sensitive match for the string "end", then let cue's text
                                    */
                                    else if(strncmp((const char*)value, "end", CAPTRANS_DECODE_WEBVTT_MAX_SETTING_LENGTH) == 0)
                                    {
                                        /*
                                        track cue alignment be end alignment.
                                        */
                                        aDecoder->cue_attributes.align = CAPTRANS_OUTPUT_CUE_Align_End;
                                    }
                                    /*
                                    4.  If value is a case-sensitive match for the string "left", then let cue's text
                                    */
                                    else if(strncmp((const char*)value, "left", CAPTRANS_DECODE_WEBVTT_MAX_SETTING_LENGTH) == 0)
                                    {
                                        /*
                                        track cue alignment be left alignment.
                                        */
                                        aDecoder->cue_attributes.align = CAPTRANS_OUTPUT_CUE_Align_Left;
                                    }
                                    /*
                                    5.  If value is a case-sensitive match for the string "right", then let cue's
                                    */
                                    else if(strncmp((const char*)value, "right", CAPTRANS_DECODE_WEBVTT_MAX_SETTING_LENGTH) == 0)
                                    {
                                        /*
                                        text track cue alignment be right alignment.
                                        */
                                        aDecoder->cue_attributes.align = CAPTRANS_OUTPUT_CUE_Align_Right;
                                    }
                                    else
                                    {
                                        /* unknown value */
                                    }
                                }
                                else
                                {
                                    /* unknown setting */
                                }

                                /*
                                5.  If cue's text track cue line position is not text track cue automatic line position or
                                    cue's text track cue size is not 100 or cue's text track cue writing direction is not
                                    horizontal, but cue's text track cue region identifier is not the empty string, let
                                    cue's text track cue region identifier be the empty string.
                                */
                                if(((aDecoder->cue_attributes.line != CAPTRANS_OUTPUT_CUE_LINE_AUTO) ||
                                    (aDecoder->cue_attributes.size != 100U) ||
                                    (aDecoder->cue_attributes.vertical != CAPTRANS_OUTPUT_WritingDirection_Horizontal)) &&
                                    (aDecoder->cue_region_handle != CAPTRANS_HANDLE_INVALID))
                                {
                                    aDecoder->cue_region_handle = CAPTRANS_HANDLE_INVALID;
                                }
                                /*
                                Note
                                    Step 5 makes sure that no matter in which order the cue settings are provided, if the
                                    cue has a text track cue line position or a text track cue size setting or is text
                                    track cue vertical growing left or growing right writing direction, the text track cue
                                    region identifier will be ignored.
                                */
                            }
                            /*
                            6.  Next setting: Continue to the next token, if any.
                            */
                        }
                    }
                }
            }
        }
    }
    return return_value;
}

bool CAPTRANS_DECODE_WEBVTT_CollectTimestamp(const uint8_t* input, uint32_t input_length, uint32_t *input_position, xint64_t *timestamp)
{
    bool return_value = false;
    uint32_t i;
    uint32_t value1 = 0U;
    uint32_t value1_len = 0U;
    uint32_t value2 = 0U;
    uint32_t value2_len = 0U;
    uint32_t value3 = 0U;
    uint32_t value3_len = 0U;
    uint32_t value4 = 0U;
    uint32_t value4_len = 0U;
    xint64_t xint64_t_time;

    /*
    When this specification says that a user agent is to Collect a WebVTT timestamp, the user agent
    must run the following steps:
    1.  Let input and position be the same variables as those of the same name in the algorithm
        that invoked these steps.
    */
    uint32_t position = *input_position;

    /*
    2.  Let most significant units be minutes.
    */
    CAPTRANS_DECODE_WEBVTT_TIMMING_MostSignificantUnit most_significant_units = CAPTRANS_DECODE_WEBVTT_TIMMING_MostSignificantUnit_minutes;

    /*
    3.  If position is past the end of input, return an error and abort these steps.
    */
    if(position < input_length)
    {
        /*
        4.  If the character indicated by position is not an ASCII digit, then return an error and
            abort these steps.
        */
        if((input[position] >= (uint8_t)'0') && (input[position] <= (uint8_t)'9'))
        {
            /*
            5.  Collect a sequence of characters that are ASCII digits, and let string be the collected
                substring.
            */
            for(i = position; i < input_length; i++)
            {
                if((input[i] < (uint8_t)'0') || (input[i] > (uint8_t)'9'))
                {
                    break;
                }
                value1_len++;
            }
            /*
            6.  Interpret string as a base-ten integer. Let value1 be that integer.
            */
            value1 = (uint32_t)strtoul((const char*)&input[position], NULL, 10);
            position += value1_len;

            /*
            7.  If string is not exactly two characters in length, or if value1 is greater than 59, let
                most significant units be hours.
            */
            if((value1_len != 2U) || (value1 > 59U))
            {
                most_significant_units = CAPTRANS_DECODE_WEBVTT_TIMMING_MostSignificantUnit_hours;
            }

            /*
            8.  If position is beyond the end of input or if the character at position is not a U+003A
                COLON character (:), then return an error and abort these steps. Otherwise, move position
                forwards one character.
            */
            if((position < input_length) && (input[position] == 0x3AU))
            {
                position++;

                /*
                9.  Collect a sequence of characters that are ASCII digits, and let string be the collected
                    substring.
                */
                for(i = position; i < input_length; i++)
                {
                    if((input[i] < (uint8_t)'0') || (input[i] > (uint8_t)'9'))
                    {
                        break;
                    }
                    value2_len++;
                }

                /*
                10. If string is not exactly two characters in length, return an error and abort these steps.
                */
                if(value2_len == 2U)
                {
                    /*
                    11. Interpret string as a base-ten integer. Let value2 be that integer.
                    */
                    value2 = (uint32_t)strtoul((const char*)&input[position], NULL, 10);
                    position += value2_len;

                    /*
                    12. If most significant units is hours, or if position is not beyond the end of input and the
                    character at position is a U+003A COLON character (:), run these substeps:
                    */
                    if((most_significant_units == CAPTRANS_DECODE_WEBVTT_TIMMING_MostSignificantUnit_hours) ||
                        ((position < input_length) && (input[position] == 0x3AU)))
                    {
                        /*
                        1.  If position is beyond the end of input or if the character at position is not a U+003A
                        COLON character (:), then return an error and abort these steps. Otherwise, move
                        position forwards one character.
                        */
                        if((position < input_length) && (input[position] == 0x3AU))
                        {
                            position++;

                            /*
                            2.  Collect a sequence of characters that are ASCII digits, and let string be the collected
                                substring.
                            */
                            for(i = position; i < input_length; i++)
                            {
                                if((input[i] < (uint8_t)'0') || (input[i] > (uint8_t)'9'))
                                {
                                    break;
                                }
                                value3_len++;
                            }

                            /*
                            3.  If string is not exactly two characters in length, return an error and abort these
                                steps.
                            */
                            if(value3_len == 2U)
                            {
                                /*
                                4.  Interpret string as a base-ten integer. Let value3 be that integer.
                                */
                                value3 = (uint32_t)strtoul((const char*)&input[position], NULL, 10);
                                position += value3_len;
                                return_value = true;
                            }
                        }
                    }
                    /* Otherwise (if most significant units is not hours, and either position is beyond the end of
                    input, or the character at position is not a U+003A COLON character (:)),*/
                    else
                    {
                        /*
                        let value3 have the value of value2, then value2 have the value of value1, then let
                        value1 equal zero.
                        */
                        value3 = value2;
                        value2 = value1;
                        value1 = 0U;
                        return_value = true;
                    }
                    if(return_value)
                    {
                        return_value = false;
                        /*
                        13. If position is beyond the end of input or if the character at position is not a U+002E FULL
                            STOP character (.), then return an error and abort these steps. Otherwise, move position
                            forwards one character.
                        */
                        if((position < input_length) && (input[position] == 0x2EU))
                        {
                            position++;

                            /*
                            14. Collect a sequence of characters that are ASCII digits, and let string be the collected
                                substring.
                            */
                            for(i = position; i < input_length; i++)
                            {
                                if((input[i] < (uint8_t)'0') || (input[i] > (uint8_t)'9'))
                                {
                                    break;
                                }
                                value4_len++;
                            }

                            /*
                            15. If string is not exactly three characters in length, return an error and abort these steps.
                            */
                            if(value4_len == 3U)
                            {
                                /*
                                16. Interpret string as a base-ten integer. Let value4 be that integer.
                                */
                                value4 = (uint32_t)strtoul((const char*)&input[position], NULL, 10);
                                position += value4_len;
                                /*
                                17. If value2 is greater than 59 or if value3 is greater than 59, return an error and abort these
                                    steps.
                                */
                                if((value2 <= 59U) && (value3 <= 59U))
                                {
                                    /*
                                    18. Let result be value1×60×60 + value2×60 + value3 + value4/1000.
                                    */
                                    xint64_t_time = i32_to_xint64_t(0,value1);
                                    xint64_t_time = xint64_t_mult(&xint64_t_time,&g_captrans_utils_xint64_t_hour);
                                    *timestamp = xint64_t_time;

                                    xint64_t_time = i32_to_xint64_t(0,value2);
                                    xint64_t_time = xint64_t_mult(&xint64_t_time,&g_captrans_utils_xint64_t_min);
                                    *timestamp = xint64_t_add(timestamp,&xint64_t_time);

                                    xint64_t_time = i32_to_xint64_t(0,value3);
                                    xint64_t_time = xint64_t_mult(&xint64_t_time,&g_captrans_utils_xint64_t_sec);
                                    *timestamp = xint64_t_add(timestamp,&xint64_t_time);

                                    xint64_t_time = i32_to_xint64_t(0,value4);
                                    *timestamp = xint64_t_add(timestamp,&xint64_t_time);

                                    /*
                                    19. Return result.
                                    */
                                    return_value = true;
                                }
                            }
                        }
                    }
                }
            }
        }
    }
    *input_position = position;
    return return_value;
}

PRIVATE void CAPTRANS_DECODE_WEBVTT_CueTextProcessing(const CAPTRANS_DECODE_WEBVTT_Decoder *aDecoder, const uint8_t* input, uint32_t input_length, CAPTRANS_DECODE_WEBVTT_InternalNodeObject *result)
{
    /*
    5.4 WebVTT cue text parsing rules

    A WebVTT Node Object is a conceptual construct used to represent components of WebVTT cue text
    so that its processing can be described without reference to the underlying syntax.

    There are two broad classes of WebVTT Node Objects: WebVTT Internal Node Objects and WebVTT
    Leaf Node Objects.

    WebVTT Internal Node Objects are those that can contain further WebVTT Node Objects. They are
    conceptually similar to elements in HTML or the DOM. WebVTT Internal Node Objects have an
    ordered list of child WebVTT Node Objects. The WebVTT Internal Node Object is said to be the
    parent of the children. Cycles do not occur; the parent-child relationships so constructed form
    a tree structure. WebVTT Internal Node Objects also have an ordered list of class names, known
    as their applicable classes, and a language, known as their applicable language, which is to be
    interpreted as a BCP 47 language code. [BCP47]

    There are several concrete classes of WebVTT Internal Node Objects:
    Lists of WebVTT Node Objects
    These are used as root nodes for trees of WebVTT Node Objects.
    WebVTT Class Objects
        These represent spans of text (a WebVTT cue class span) in WebVTT cue text, and are used
        to annotate parts of the cue with applicable classes without implying further meaning (such
        as italics or bold).
    WebVTT Italic Objects
        These represent spans of italic text (a WebVTT cue italics span) in WebVTT cue text.
    WebVTT Bold Objects
        These represent spans of bold text (a WebVTT cue bold span) in WebVTT cue text.
    WebVTT Underline Objects
        These represent spans of underline text (a WebVTT cue underline span) in WebVTT cue text.
    WebVTT Ruby Objects
        These represent spans of ruby (a WebVTT cue ruby span) in WebVTT cue text.
    WebVTT Ruby Text Objects
        These represent spans of ruby text (a WebVTT cue ruby text span) in WebVTT cue text.
    WebVTT Voice Objects
        These represent spans of text associated with a specific voice (a WebVTT cue voice span)
        in WebVTT cue text. A WebVTT Voice Object has a value, which is the name of the voice.
    WebVTT Language Objects
        These represent spans of text (a WebVTT cue language span) in WebVTT cue text, and are used
        to annotate parts of the cue where the applicable language might be different than the
        surrounding text's, without implying further meaning (such as italics or bold).

    WebVTT Leaf Node Objects are those that contain data, such as text, and cannot contain child
    WebVTT Node Objects.

    There are two concrete classes of WebVTT Leaf Node Objects:
    WebVTT Text Objects
        A fragment of text. A WebVTT Text Object has a value, which is the text it represents.
    WebVTT Timestamp Objects
        A timestamp. A WebVTT Timestamp Object has a value, in seconds and fractions of a second,
        which is the time represented by the timestamp.

    To parse a string input supposedly containing WebVTT cue text, user agents must use the
    following algorithm. This algorithm returns a list of WebVTT Node Objects.
    */

    CAPTRANS_DECODE_WEBVTT_CueTextToken token;
    CAPTRANS_DECODE_WEBVTT_InternalNodeObject* current;
    CAPTRANS_DECODE_WEBVTT_InternalNodeObject* new_node_object;
    CAPTRANS_DECODE_WEBVTT_InternalNodeObject** current_child;
    CAPTRANS_DECODE_WEBVTT_InternalNodeObject_Type new_node_type;
    uint32_t position;

    DIAG_DECLARE_FUNCTION("CAPTRANS_DECODE_WEBVTT_ProcessInputChunkList");

    CAPTRANS_MEMSET(result, 0, sizeof(CAPTRANS_DECODE_WEBVTT_InternalNodeObject));

    /*
    1.  Let input be the string being parsed.
    */

    /*
    2.  Let position be a pointer into input, initially pointing at the start of the string.
    */
    position = 0U;

    /*
    3.  Let result be a list of WebVTT Node Objects, initially empty.
    */
    result->type = CAPTRANS_DECODE_WEBVTT_InternalNodeObject_Type_Unknown;
    result->classes_length = 0U;
    result->next_sibling = NULL;
    result->child = NULL;
    result->parent = NULL;

    /*
    4.  Let current be the WebVTT Internal Node Object result.
    */
    current = result;

    /*
    5.  Let language stack be a stack of language codes, initially empty.
    */


    /*
    6.  Loop: If position is past the end of input, return result and abort these steps.
    */
    while(position < input_length)
    {
        /*
        7.  Let token be the result of invoking the WebVTT cue text tokenizer.
        */
        CAPTRANS_DECODE_WEBVTT_CueTextTokenizer(input, input_length, &position, &token);

        /*
        8.  Run the appropriate steps given the type of token:
        */
        switch(token.type)
        {
        /*
        If token is a string
        */
        case CAPTRANS_DECODE_WEBVTT_CueTextTokenType_String:
            /*
            1.  Create a WebVTT Text Object whose value is the value of the string token token.
            */
            new_node_object = CAPTRANS_ALLOC(sizeof(CAPTRANS_DECODE_WEBVTT_InternalNodeObject));
            if(new_node_object == NULL)
            {
                DIAG_LOG_WARN(CAPTRANS_LogID, ("Cannot allocate node: Out of memory"));
            }
            else
            {
                CAPTRANS_MEMSET(new_node_object, 0, sizeof(CAPTRANS_DECODE_WEBVTT_InternalNodeObject));
                new_node_object->type = CAPTRANS_DECODE_WEBVTT_InternalNodeObject_Type_Text;
                new_node_object->text = (uint8_t*)CAPTRANS_ALLOC(token.result_length+1U);
                if(new_node_object->text != NULL)
                {
                    CAPTRANS_MEMCPY(new_node_object->text, token.result, (size_t)token.result_length);
                    new_node_object->text[token.result_length] = 0U;
                }

                /*
                2.  Append the newly created WebVTT Text Object to current.
                */
                current_child = &current->child;
                if((*current_child) != NULL)
                {
                    while((*current_child)->next_sibling != NULL)
                    {
                        current_child = &(*current_child)->next_sibling;
                    }
                }
                *current_child = new_node_object;
                new_node_object->parent = current;
            }
            break;
        /*
        If token is a start tag
        */
        case CAPTRANS_DECODE_WEBVTT_CueTextTokenType_StartTag:
            {
                new_node_type = CAPTRANS_DECODE_WEBVTT_InternalNodeObject_Type_Unknown;

                /*
                How the start tag token token is processed depends on its tag name, as follows:
                */
                /*
                If the tag name is "c"
                */
                if(strncmp((const char*)token.tag_name, "c", 5U) == 0)
                {
                    /*
                    Attach a WebVTT Class Object.
                    */
                    new_node_type = CAPTRANS_DECODE_WEBVTT_InternalNodeObject_Type_Class;
                }
                /*
                If the tag name is "i"
                */
                else if(strncmp((const char*)token.tag_name, "i", 5U) == 0)
                {
                    /*
                    Attach a WebVTT Italic Object.
                    */
                    new_node_type = CAPTRANS_DECODE_WEBVTT_InternalNodeObject_Type_Italic;
                }
                /*
                If the tag name is "b"
                */
                else if(strncmp((const char*)token.tag_name, "b", 5U) == 0)
                {
                    /*
                    Attach a WebVTT Bold Object.
                    */
                    new_node_type = CAPTRANS_DECODE_WEBVTT_InternalNodeObject_Type_Bold;
                }
                /*
                If the tag name is "u"
                */
                else if(strncmp((const char*)token.tag_name, "u", 5U) == 0)
                {
                    /*
                    Attach a WebVTT Underline Object.
                    */
                    new_node_type = CAPTRANS_DECODE_WEBVTT_InternalNodeObject_Type_Underline;
                }
                /*
                If the tag name is "ruby"
                */
                else if(strncmp((const char*)token.tag_name, "ruby", 5U) == 0)
                {
                    /*
                    Attach a WebVTT Ruby Object.
                    */
                    new_node_type = CAPTRANS_DECODE_WEBVTT_InternalNodeObject_Type_Ruby;
                }
                /*
                If the tag name is "rt"
                */
                else if(strncmp((const char*)token.tag_name, "rt", 5U) == 0)
                {
                    /*
                    If current is a WebVTT Ruby Object, then attach a WebVTT Ruby Text Object.
                    */
                    new_node_type = CAPTRANS_DECODE_WEBVTT_InternalNodeObject_Type_RubyText;
                }
                /*
                If the tag name is "v"
                */
                else if(strncmp((const char*)token.tag_name, "v", 5U) == 0)
                {
                    /*
                    Attach a WebVTT Voice Object, and set its value to the token's annotation string,
                    or the empty string if there is no annotation string.
                    */
                    new_node_type = CAPTRANS_DECODE_WEBVTT_InternalNodeObject_Type_Voice;
                }
                /*
                If the tag name is "lang"
                */
                else if(strncmp((const char*)token.tag_name, "lang", 5U) == 0)
                {
                    /*
                    Push the value of the token's annotation string, or the empty string if there is no
                    annotation string, onto the language stack; then attach a WebVTT Language Object.
                    */
                    new_node_type = CAPTRANS_DECODE_WEBVTT_InternalNodeObject_Type_Language;
                }
                /*
                Otherwise
                */
                else
                {
                    /*
                    Ignore the token.
                    */
                }

                /*
                When the steps above say to attach a WebVTT Internal Node Object of a particular
                concrete class, the user agent must run the following steps:
                */
                if(new_node_type != CAPTRANS_DECODE_WEBVTT_InternalNodeObject_Type_Unknown)
                {
                    /*
                    1.  Create a new WebVTT Internal Node Object of the specified concrete class.
                    */
                    new_node_object = CAPTRANS_ALLOC(sizeof(CAPTRANS_DECODE_WEBVTT_InternalNodeObject));
                    if(new_node_object == NULL)
                    {
                        DIAG_LOG_WARN(CAPTRANS_LogID, ("Cannot allocate node: Out of memory"));
                    }
                    else
                    {
                        CAPTRANS_MEMSET(new_node_object, 0, sizeof(CAPTRANS_DECODE_WEBVTT_InternalNodeObject));
                        new_node_object->type = new_node_type;
                        /*
                        2.  Set the new object's list of applicable classes to the list of classes in the
                            token, excluding any classes that are the empty string.
                        */
                        CAPTRANS_MEMCPY(new_node_object->classes, token.classes, sizeof(new_node_object->classes));
                        new_node_object->classes_length = token.classes_length;

                        /*
                        3.  Set the new object's applicable language to the top entry on the language stack, if
                            the stack is not empty.
                        */

                        /*
                        4.  Append the newly created node object to current.
                        */
                        current_child = &current->child;
                        while((*current_child) != NULL)
                        {
                                current_child = &(*current_child)->next_sibling;
                        }
                        *current_child = new_node_object;
                        new_node_object->parent = current;

                        /*
                        5.  Let current be the newly created node object.
                        */
                        current = new_node_object;
                    }
                }
            }
            break;
        /*
        If token is an end tag
        */
        case CAPTRANS_DECODE_WEBVTT_CueTextTokenType_EndTag:
            /*
            If any of the following conditions is true, then let current be the parent node of
            current.
            */
            /*
            *   The tag name of the end tag token token is "c"
                and current is a WebVTT Class Object.
            */
            if((strncmp((const char*)token.tag_name, "c", 5U) == 0) && (current->type == CAPTRANS_DECODE_WEBVTT_InternalNodeObject_Type_Class))
            {
                current = current->parent;
            }
            /*
            *   The tag name of the end tag token token is "i"
                and current is a WebVTT Italic Object.
            */
            else if((strncmp((const char*)token.tag_name, "i", 5U) == 0) && (current->type == CAPTRANS_DECODE_WEBVTT_InternalNodeObject_Type_Italic))
            {
                current = current->parent;
            }
            /*
            *   The tag name of the end tag token token is "b"
                and current is a WebVTT Bold Object.
            */
            else if((strncmp((const char*)token.tag_name, "b", 5U) == 0) && (current->type == CAPTRANS_DECODE_WEBVTT_InternalNodeObject_Type_Bold))
            {
                current = current->parent;
            }
            /*
            *   The tag name of the end tag token token is "u"
                and current is a WebVTT Underline Object.
            */
            else if((strncmp((const char*)token.tag_name, "u", 5U) == 0) && (current->type == CAPTRANS_DECODE_WEBVTT_InternalNodeObject_Type_Underline))
            {
                current = current->parent;
            }
            /*
            *   The tag name of the end tag token token is "ruby"
                and current is a WebVTT Ruby Object.
            */
            else if((strncmp((const char*)token.tag_name, "ruby", 5U) == 0) && (current->type == CAPTRANS_DECODE_WEBVTT_InternalNodeObject_Type_Ruby))
            {
                current = current->parent;
            }
            /*
            *   The tag name of the end tag token token is "rt"
                and current is a WebVTT Ruby Text Object.
            */
            else if((strncmp((const char*)token.tag_name, "rt", 5U) == 0) && (current->type == CAPTRANS_DECODE_WEBVTT_InternalNodeObject_Type_RubyText))
            {
                current = current->parent;
            }
            /*
            *   The tag name of the end tag token token is "v"
                and current is a WebVTT Voice Object.
            */
            else if((strncmp((const char*)token.tag_name, "v", 5U) == 0) && (current->type == CAPTRANS_DECODE_WEBVTT_InternalNodeObject_Type_Voice))
            {
                current = current->parent;
            }

            /*
            Otherwise, if the tag name of the end tag token token is "lang" and current is a WebVTT
            Language Object,
            */
            else if((strncmp((const char*)token.tag_name, "lang", 5U) == 0) && (current->type == CAPTRANS_DECODE_WEBVTT_InternalNodeObject_Type_Language))
            {
                /*
                then let current be the parent node of current, and pop the top value from the
                language stack.
                */
                if(current->parent != NULL)
                {
                    current = current->parent;
                }
            }
            /*
            Otherwise, if the tag name of the end tag token token is "ruby" and current is a WebVTT
            Ruby Text Object,
            */
            else if((strncmp((const char*)token.tag_name, "lang", 5U) == 0) && (current->type == CAPTRANS_DECODE_WEBVTT_InternalNodeObject_Type_Language))
            {
                /*
                then let current be the parent node of the parent node of current.
                */
                if(current->parent != NULL)
                {
                    current = current->parent;
                }
                if(current->parent != NULL)
                {
                    current = current->parent;
                }
            }
            /*
            Otherwise,
            */
            else
            {
                /*
                ignore the token.
                */
            }
            break;
        /*
        If token is a timestamp tag
        */
        case CAPTRANS_DECODE_WEBVTT_CueTextTokenType_Timestamp:
            {
                uint32_t p = 0U;
                xint64_t timestamp;
                /*
                1.  Let input be the tag value.
                2.  Let position be a pointer into input, initially pointing at the start of the string.
                3.  Collect a WebVTT timestamp.
                */
                if(CAPTRANS_DECODE_WEBVTT_CollectTimestamp(token.result, token.result_length, &p, &timestamp))
                {
                    /*
                    4.  If that algorithm does not fail, and if position now points at the end of input
                        (i.e. there are no trailing characters after the timestamp), then create a WebVTT
                        Timestamp Object whose value is the collected time, then append it to current.
                    */
                    new_node_object = CAPTRANS_ALLOC(sizeof(CAPTRANS_DECODE_WEBVTT_InternalNodeObject));
                    if(new_node_object == NULL)
                    {
                        DIAG_LOG_WARN(CAPTRANS_LogID, ("Cannot allocate node: Out of memory"));
                    }
                    else
                    {
                        CAPTRANS_MEMSET(new_node_object, 0, sizeof(CAPTRANS_DECODE_WEBVTT_InternalNodeObject));
                        new_node_object->type = CAPTRANS_DECODE_WEBVTT_InternalNodeObject_Type_Timestamp;
                        new_node_object->timestamp = timestamp;

                        current_child = &current->child;
                        if((*current_child) != NULL)
                        {
                            while((*current_child)->next_sibling != NULL)
                            {
                                current_child = &(*current_child)->next_sibling;
                            }

                        }
                        *current_child = new_node_object;
                        new_node_object->parent = current;
                    }
                }
            }
            break;
        /*
        Otherwise, ignore the token.
        */
        default:
            break;
        }

        /*
        9.  Jump to the step labeled loop.
        */
    }
}

static void CAPTRANS_DECODE_WEBVTT_CueTextTokenizer(const uint8_t* input, uint32_t input_length, uint32_t* input_position, CAPTRANS_DECODE_WEBVTT_CueTextToken *return_token)
{
    /*

    The WebVTT cue text tokenizer is as follows. It emits a token, which is either a string (whose
    value is a sequence of characters), a start tag (with a tag name, a list of classes, and
    optionally an annotation), an end tag (with a tag name), or a timestamp tag (with a tag value).
    */
    uint32_t i;
    uint32_t j;
    bool b_exit = false;
    uint8_t buffer[CAPTRANS_DECODE_MAX_CUE_TEXT_LENGTH] = {0x00U};
    uint32_t buffer_length = 0U;

    /*
    1.  Let input and position be the same variables as those of the same name in the algorithm
        that invoked these steps.
    */
    uint32_t position = *input_position;

    /*
    2.  Let tokenizer state be WebVTT data state.
    */
    CAPTRANS_DECODE_WEBVTT_TOKENIZER_State state = CAPTRANS_DECODE_WEBVTT_TOKENIZER_data_state;

    (void)CAPTRANS_MEMSET(return_token, 0, sizeof(CAPTRANS_DECODE_WEBVTT_CueTextToken));

    /*
    3.  Let result be the empty string.
    */
    return_token->result_length = 0U;

    /*
    4.  Let buffer be the empty string.
    */
    buffer_length = 0U;

    /*
    5.  Let classes be an empty list.
    */
    return_token->classes_length = 0U;

    while(!b_exit)
    {
        uint8_t c;
        /*
        6.  Loop: If position is past the end of input, let c be an end-of-file marker. Otherwise, let
            c be the character in input pointed to by position.
            Note: An end-of-file marker is not a Unicode character, it is used to end the tokenizer.
        */
        if(position < input_length)
        {
            c = input[position];
        }
        else
        {
            c = 0x00U;
        }

        /*
        7.  Jump to the state given by tokenizer state:
        */
        switch(state)
        {
        /*
        WebVTT data state
        */
        case CAPTRANS_DECODE_WEBVTT_TOKENIZER_data_state:
            /*
            Jump to the entry that matches the value of c:
            */
            switch(c)
            {
            /*
            U+0026 AMPERSAND (&)
            */
            case 0x26U:
                /*
                Set buffer to c, set tokenizer state to the WebVTT escape state, and jump to the
                step labeled next.
                */
                buffer_length = 0U;
                buffer[buffer_length++] = c;
                state = CAPTRANS_DECODE_WEBVTT_TOKENIZER_escape_state;
                break;
            /*
            U+003C LESS-THAN SIGN (<)
            */
            case 0x3CU:
                /*
                If result is the empty string, then
                */
                if(return_token->result_length == 0U)
                {
                    /*
                    set tokenizer state to the WebVTT tag state and jump to the step labeled next.
                    */
                    state = CAPTRANS_DECODE_WEBVTT_TOKENIZER_tag_state;
                }
                /*
                Otherwise,
                */
                else
                {
                    /*
                    return a string token whose value is result and abort these steps.
                    */
                    return_token->type = CAPTRANS_DECODE_WEBVTT_CueTextTokenType_String;
                    return_token->result[return_token->result_length++] = 0x00U;
                    b_exit = true;
                }
                break;
            /*
            End-of-file marker
            */
            case 0x00U:
                /*
                Return a string token whose value is result and abort these steps.
                */
                return_token->type = CAPTRANS_DECODE_WEBVTT_CueTextTokenType_String;
                return_token->result[return_token->result_length++] = 0x00U;
                b_exit = true;
                break;
            /*
            Anything else
            */
            default:
                /*
                Append c to result and jump to the step labeled next.
                */
                return_token->result[return_token->result_length++] = c;
                break;
            }
            break;
        /*
        WebVTT escape state
        */
        case CAPTRANS_DECODE_WEBVTT_TOKENIZER_escape_state:
            /*
            Jump to the entry that matches the value of c:
            */
            switch(c)
            {
            /*
            U+0026 AMPERSAND (&)
            */
            case 0x26U:
                /*
                Append buffer to result, set buffer to c, and jump to the step labeled next.
                */
                CAPTRANS_MEMCPY(&return_token->result[return_token->result_length], buffer, (size_t)buffer_length);
                return_token->result_length += buffer_length;
                buffer_length = 0U;
                buffer[buffer_length++] = c;
                break;
            /*
            U+003B SEMICOLON character (;)
            */
            case 0x3BU:
                /*
                First, examine the value of buffer:
                */
                buffer[buffer_length++] = 0U;
                /*
                If buffer is the string "&amp",
                */
                if(strncmp((const char*)buffer, "&amp", (size_t)buffer_length) == 0)
                {
                    /*
                    then append a U+0026 AMPERSAND character (&) to result.
                    */
                    return_token->result[return_token->result_length++] = (uint8_t)'&';
                }
                /*
                If buffer is the string "&lt",
                */
                else if(strncmp((const char*)buffer, "&lt", (size_t)buffer_length) == 0)
                {
                    /*
                    then append a U+003C LESS-THAN SIGN character (<) to result.
                    */
                    return_token->result[return_token->result_length++] = (uint8_t)'<';
                }
                /*
                If buffer is the string "&gt",
                */
                else if(strncmp((const char*)buffer, "&gt", (size_t)buffer_length) == 0)
                {
                    /*
                    then append a U+003E GREATER-THAN SIGN character (>) to result.
                    */
                    return_token->result[return_token->result_length++] = (uint8_t)'>';
                }
                /*
                If buffer is the string "&lrm",
                */
                else if(strncmp((const char*)buffer, "&lrm", (size_t)buffer_length) == 0)
                {
                    /*
                    then append a U+200E LEFT-TO-RIGHT MARK character to result.
                    */
                    return_token->result[return_token->result_length++] = 0xE2U;
                    return_token->result[return_token->result_length++] = 0x80U;
                    return_token->result[return_token->result_length++] = 0x8EU;
                }
                /*
                If buffer is the string "&rlm",
                */
                else if(strncmp((const char*)buffer, "&rlm", (size_t)buffer_length) == 0)
                {
                    /*
                    then append a U+200F RIGHT-TO-LEFT MARK character to result.
                    */
                    return_token->result[return_token->result_length++] = 0xE2U;
                    return_token->result[return_token->result_length++] = 0x80U;
                    return_token->result[return_token->result_length++] = 0x8FU;
                }
                /*
                If buffer is the string "&nbsp",
                */
                else if(strncmp((const char*)buffer, "&nbsp", (size_t)buffer_length) == 0)
                {
                    /*
                    then append a U+00A0 NO-BREAK SPACE character to result.
                    */
                    return_token->result[return_token->result_length++] = 0xC2U;
                    return_token->result[return_token->result_length++] = 0xA0U;
                }
                /*
                Otherwise,
                */
                else
                {
                    /*
                    append buffer followed by a U+003B SEMICOLON character (;) to result.
                    */
                    CAPTRANS_MEMCPY(&return_token->result[return_token->result_length], buffer, (size_t)buffer_length);
                    return_token->result_length += buffer_length;
                    return_token->result[return_token->result_length++] = 0x3BU;
                }
                /*
                Then, in any case, set tokenizer state to the WebVTT data state, and jump to the
                step labeled next.
                */
                state = CAPTRANS_DECODE_WEBVTT_TOKENIZER_data_state;
                break;
            /*
            U+003C LESS-THAN SIGN (<)End-of-file marker
            */
            case 0x3CU:
                /*
                Append buffer to result, return a string token whose value is result, and abort
                these steps.
                */
                CAPTRANS_MEMCPY(&return_token->result[return_token->result_length], buffer, (size_t)buffer_length);
                return_token->result_length += buffer_length;
                return_token->type = CAPTRANS_DECODE_WEBVTT_CueTextTokenType_String;
                return_token->result[return_token->result_length++] = 0x00U;
                b_exit = true;
                break;
            default:
                /*
                Alphanumeric ASCII characters
                */
                if(((c >= (uint8_t)'a') && (c <= (uint8_t)'z')) ||
                    ((c >= (uint8_t)'A') && (c <= (uint8_t)'Z')) ||
                    ((c >= (uint8_t)'0') && (c <= (uint8_t)'9')))
                {
                    /*
                    Append c to buffer and jump to the step labeled next.
                    */
                    buffer[buffer_length++] = c;
                }
                /*
                Anything else
                */
                else
                {
                    /*
                    Append buffer to result, append c to result, set tokenizer state to the WebVTT data
                    state, and jump to the step labeled next.
                    */
                    CAPTRANS_MEMCPY(&return_token->result[return_token->result_length], buffer, (size_t)buffer_length);
                    return_token->result_length += buffer_length;
                    return_token->result[return_token->result_length++] = c;
                    state = CAPTRANS_DECODE_WEBVTT_TOKENIZER_data_state;
                }
                break;
            }
            break;
        /*
        WebVTT tag state
        */
        case CAPTRANS_DECODE_WEBVTT_TOKENIZER_tag_state:
            /*
            Jump to the entry that matches the value of c:
            */
            switch(c)
            {
            /*
            U+0009 CHARACTER TABULATION (tab) character U+000A LINE FEED (LF) character
            U+000C FORM FEED (FF) character U+0020 SPACE character
            */
            case 0x09U:
            case 0x0AU:
            case 0x0CU:
            case 0x20U:
                /*
                Set tokenizer state to the WebVTT start tag annotation state, and jump to the step
                labeled next.
                */
                break;
            /*
            U+002E FULL STOP character (.)
            */
            case 0x2EU:
                /*
                Set tokenizer state to the WebVTT start tag class state, and jump to the step
                labeled next.
                */
                break;
            /*
            U+002F SOLIDUS character (/)
            */
            case 0x2FU:
                /*
                Set tokenizer state to the WebVTT end tag state, and jump to the step labeled next.
                */
                state = CAPTRANS_DECODE_WEBVTT_TOKENIZER_end_tag_state;
                break;
            /*
            U+003E GREATER-THAN SIGN character (>)
            */
            case 0x3EU:
            /*
            End-of-file marker
            */
            case 0x00U:
                /*
                U+003E GREATER-THAN SIGN character (>)
                */
                /*
                Advance position to the next character in input, then jump to the next
                "end-of-file marker" entry below.
                */
                if(c == 0x3EU)
                {
                    position++;
                }
                /*
                End-of-file marker
                */
                /*
                Return a start tag whose tag name is the empty string, with no classes and no
                annotation, and abort these steps.
                */
                break;
            default:
                /*
                ASCII digits
                */
                if((c >= (uint8_t)'0') && (c <= (uint8_t)'9'))
                {
                    /*
                    Set result to c, set tokenizer state to the WebVTT timestamp tag state, and jump to
                    the step labeled next.
                    */
                    return_token->result[return_token->result_length++] = c;
                    state = CAPTRANS_DECODE_WEBVTT_TOKENIZER_timestamp_tag_state;
                }
                /*
                Anything else
                */
                else
                {
                    /*
                    Set result to c, set tokenizer state to the WebVTT start tag state, and jump to the
                    step labeled next.
                    */
                    return_token->result[return_token->result_length++] = c;
                    state = CAPTRANS_DECODE_WEBVTT_TOKENIZER_start_tag_state;
                }
                break;
            }
            break;
        /*
        WebVTT start tag state
        */
        case CAPTRANS_DECODE_WEBVTT_TOKENIZER_start_tag_state:
            /*
            Jump to the entry that matches the value of c:
            */
            switch(c)
            {
            /*
            U+0009 CHARACTER TABULATION (tab) character U+000C FORM FEED (FF) character
            U+0020 SPACE character
            */
            case 0x09U:
            case 0x0CU:
            case 0x20U:
                /*
                Set tokenizer state to the WebVTT start tag annotation state, and jump to the step
                labeled next.
                */
                state = CAPTRANS_DECODE_WEBVTT_TOKENIZER_start_tag_annotation_state;
                break;
            /*
            U+000A LINE FEED (LF) character
            */
            case 0x0AU:
                /*
                Set buffer to c, set tokenizer state to the WebVTT start tag annotation state, and
                jump to the step labeled next.
                */
                buffer[buffer_length++] = c;
                state = CAPTRANS_DECODE_WEBVTT_TOKENIZER_start_tag_annotation_state;
                break;
            /*
            U+002E FULL STOP character (.)
            */
            case 0x2EU:
                /*
                Set tokenizer state to the WebVTT start tag class state, and jump to the step
                labeled next.
                */
                state = CAPTRANS_DECODE_WEBVTT_TOKENIZER_start_tag_class_state;
                break;
            /*
            U+003E GREATER-THAN SIGN character (>)
            */
            case 0x3EU:
            /*
            End-of-file marker
            */
            case 0x00U:
                /*
                U+003E GREATER-THAN SIGN character (>)
                */
                /*
                Advance position to the next character in input, then jump to the next
                "end-of-file marker" entry below.
                */
                if(c == 0x3EU)
                {
                    position++;
                }
                /*
                End-of-file marker
                */
                /*
                Return a start tag whose tag name is result, with no classes and no annotation, and
                abort these steps.
                */
                return_token->result_length += buffer_length;
                return_token->type = CAPTRANS_DECODE_WEBVTT_CueTextTokenType_StartTag;
                return_token->result[return_token->result_length++] = 0x00U;
                strncpy((char*)return_token->tag_name, (const char*)return_token->result, sizeof(return_token->tag_name)-1U);
                b_exit = true;
                break;
            /*
            Anything else
            */
            default:
                /*
                Append c to result and jump to the step labeled next.
                */
                return_token->result[return_token->result_length++] = c;
                break;
            }
            break;
        /*
        WebVTT start tag class state
        */
        case CAPTRANS_DECODE_WEBVTT_TOKENIZER_start_tag_class_state:
            /*
            Jump to the entry that matches the value of c:
            */
            switch(c)
            {
            /*
            U+0009 CHARACTER TABULATION (tab) characterU+000C FORM FEED (FF) characterU+0020 SPACE
            character
            */
            case 0x09U:
            case 0x0CU:
            case 0x20U:
                /*
                Append to classes an entry whose value is buffer, set buffer to the empty string,
                set tokenizer state to the WebVTT start tag annotation state, and jump to the step
                labeled next.
                */
                if(return_token->classes_length < CAPTRANS_DECODE_MAX_CLASSES)
                {
                    return_token->classes[return_token->classes_length] = CAPTRANS_ALLOC(buffer_length+1U);
                    if(return_token->classes[return_token->classes_length] != NULL)
                    {
                        CAPTRANS_MEMCPY(return_token->classes[return_token->classes_length], buffer, (size_t)buffer_length);
                        return_token->classes[return_token->classes_length][buffer_length] = 0x00U;
                        return_token->classes_length++;
                    }
                }

                buffer_length = 0U;
                state = CAPTRANS_DECODE_WEBVTT_TOKENIZER_start_tag_annotation_state;
                break;
            /*
            U+000A LINE FEED (LF) character
            */
            case 0x0AU:
                /*
                Append to classes an entry whose value is buffer, set buffer to c, set tokenizer
                state to the WebVTT start tag annotation state, and jump to the step labeled next.
                */
                if(return_token->classes_length < CAPTRANS_DECODE_MAX_CLASSES)
                {
                    return_token->classes[return_token->classes_length] = CAPTRANS_ALLOC(buffer_length+1U);
                    if(return_token->classes[return_token->classes_length] != NULL)
                    {
                        CAPTRANS_MEMCPY(return_token->classes[return_token->classes_length], buffer, (size_t)buffer_length);
                        return_token->classes[return_token->classes_length][buffer_length] = 0x00U;
                        return_token->classes_length++;
                    }
                }
                buffer_length = 0U;
                buffer[buffer_length++] = c;
                state = CAPTRANS_DECODE_WEBVTT_TOKENIZER_start_tag_annotation_state;
                break;
            /*
            U+002E FULL STOP character (.)
            */
            case 0x2EU:
                /*
                Append to classes an entry whose value is buffer, set buffer to the empty string,
                and jump to the step labeled next.
                */
                if(return_token->classes_length < CAPTRANS_DECODE_MAX_CLASSES)
                {
                    return_token->classes[return_token->classes_length] = CAPTRANS_ALLOC(buffer_length+1U);
                    if(return_token->classes[return_token->classes_length] != NULL)
                    {
                        CAPTRANS_MEMCPY(return_token->classes[return_token->classes_length], buffer, (size_t)buffer_length);
                        return_token->classes[return_token->classes_length][buffer_length] = 0x00U;
                        return_token->classes_length++;
                    }
                }
                buffer_length = 0U;
                break;
            /*
            U+003E GREATER-THAN SIGN character (>)
            */
            case 0x3EU:
            /*
            End-of-file marker
            */
            case 0x00U:
                /*
                U+003E GREATER-THAN SIGN character (>)
                */
                /*
                Advance position to the next character in input, then jump to the next
                "end-of-file marker" entry below.
                */
                if(c == 0x3EU)
                {
                    position++;
                }
                /*
                End-of-file marker
                */
                /*
                Append to classes an entry whose value is buffer, then return a start tag whose tag
                name is result, with the classes given in classes but no annotation, and abort
                these steps.
                */
                if(return_token->classes_length < CAPTRANS_DECODE_MAX_CLASSES)
                {
                    return_token->classes[return_token->classes_length] = CAPTRANS_ALLOC(buffer_length+1U);
                    if(return_token->classes[return_token->classes_length] != NULL)
                    {
                        CAPTRANS_MEMCPY(return_token->classes[return_token->classes_length], buffer, (size_t)buffer_length);
                        return_token->classes[return_token->classes_length][buffer_length] = 0x00U;
                        return_token->classes_length++;
                    }
                }
                return_token->type = CAPTRANS_DECODE_WEBVTT_CueTextTokenType_StartTag;
                return_token->result[return_token->result_length++] = 0x00U;
                strncpy((char*)return_token->tag_name, (const char*)return_token->result, sizeof(return_token->tag_name)-1U);
                b_exit = true;
                break;
            default:
            /*
            Anything else
            */
                /*
                Append c to buffer and jump to the step labeled next.
                */
                buffer[buffer_length++] = c;
                break;
            }
            break;
        /*
        WebVTT start tag annotation state
        */
        case CAPTRANS_DECODE_WEBVTT_TOKENIZER_start_tag_annotation_state:
            /*
            Jump to the entry that matches the value of c:
            */
            switch(c)
            {
            /*
            U+003E GREATER-THAN SIGN character (>)
            */
            case 0x3EU:
            /*
            End-of-file marker
            */
            case 0x00U:
                /*
                U+003E GREATER-THAN SIGN character (>)
                */
                /*
                Advance position to the next character in input, then jump to the next
                "end-of-file marker" entry below.
                */
                if(c == 0x3EU)
                {
                    position++;
                }
                /*
                End-of-file marker
                */
                /*
                Remove any leading or trailing space characters from buffer, and replace any
                sequence of one or more consecutive space characters in buffer with a single U+0020
                SPACE character;
                */
                while((buffer_length > 0U))
                {
                    if(buffer[0U] != 0x20U)
                    {
                        break;
                    }
                    buffer_length--;
                    memmove(buffer, &buffer[1U], (size_t)buffer_length);
                }
                while(buffer_length > 0U)
                {
                    if(buffer[0U] != 0x20U)
                    {
                        break;
                    }
                    buffer_length--;
                }
                for(i = 0U; i < buffer_length; i++)
                {
                    if(buffer[i] == 0x20U)
                    {
                        for(j = i+1U; j < buffer_length; j++)
                        {
                            if(buffer[j] != 0x20U)
                            {
                                break;
                            }
                        }
                        j--;
                        if(j != i)
                        {
                            memmove(&buffer[i], &buffer[j], (size_t)j - (size_t)i);
                        }
                    }
                }
                /*
                then, return a start tag whose tag name is result, with the
                classes given in classes, and with buffer as the annotation, and abort these steps.
                */
                return_token->type = CAPTRANS_DECODE_WEBVTT_CueTextTokenType_StartTag;
                return_token->result[return_token->result_length++] = 0x00U;
                strncpy((char*)return_token->tag_name, (const char*)return_token->result, sizeof(return_token->tag_name)-1U);
                strncpy((char*)return_token->annotation, (const char*)buffer, sizeof(return_token->annotation)-1U);
                b_exit = true;
                break;
            default:
            /*
            Anything else
            */
                /*
                Append c to buffer and jump to the step labeled next.
                */
                buffer[buffer_length++] = c;
                break;
            }
            break;
        /*
        WebVTT end tag state
        */
        case CAPTRANS_DECODE_WEBVTT_TOKENIZER_end_tag_state:
            /*
            Jump to the entry that matches the value of c:
            */
            switch(c)
            {
            /*
            U+003E GREATER-THAN SIGN character (>)
            */
            case 0x3EU:
            /*
            End-of-file marker
            */
            case 0x00U:
                /*
                U+003E GREATER-THAN SIGN character (>)
                */
                /*
                Advance position to the next character in input, then jump to the next
                "end-of-file marker" entry below.
                */
                if(c == 0x3EU)
                {
                    position++;
                }
                /*
                End-of-file marker
                */
                /*
                Return an end tag whose tag name is result and abort these steps.
                */
                return_token->type = CAPTRANS_DECODE_WEBVTT_CueTextTokenType_EndTag;
                return_token->result[return_token->result_length++] = 0x00U;
                strncpy((char*)return_token->tag_name, (const char*)return_token->result, sizeof(return_token->tag_name)-1U);
                b_exit = true;
                break;
            /*
            Anything else
            */
            default:
                /*
                Append c to result and jump to the step labeled next.
                */
                return_token->result[return_token->result_length++] = c;
                break;
            }
            break;
        /*
        WebVTT timestamp tag state
        */
        case CAPTRANS_DECODE_WEBVTT_TOKENIZER_timestamp_tag_state:
            /*
            Jump to the entry that matches the value of c:
            */
            switch(c)
            {
            /*
            U+003E GREATER-THAN SIGN character (>)
            */
            case 0x3EU:
            /*
            End-of-file marker
            */
            case 0x00U:
                /*
                U+003E GREATER-THAN SIGN character (>)
                */
                /*
                Advance position to the next character in input, then jump to the next
                "end-of-file marker" entry below.
                */
                if(c == 0x3EU)
                {
                    position++;
                }
                /*
                End-of-file marker
                */
                /*
                Return a timestamp tag whose tag name is result and abort these steps.
                */
                return_token->type = CAPTRANS_DECODE_WEBVTT_CueTextTokenType_Timestamp;
                return_token->result[return_token->result_length++] = 0x00U;
                strncpy((char*)return_token->tag_name, (const char*)return_token->result, sizeof(return_token->tag_name)-1U);
                b_exit = true;
                break;
            /*
            Anything else
            */
            default:
                /*
                Append c to result and jump to the step labeled next.
                */
                return_token->result[return_token->result_length++] = c;
                break;
            }
            break;
        default:
            b_exit = true;
            break;
        }

        if(b_exit == false)
        {
            /*
            8.  Next: Advance position to the next character in input.
            */
            position++;

            /*
            9.  Jump to the step labeled loop.
            */
        }
    }
    *input_position = position;
}

/***************************************************************************/
/*=========================================================================
End of File.
=========================================================================*/


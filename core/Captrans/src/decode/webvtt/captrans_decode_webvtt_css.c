#include <string.h>
#include <stdlib.h>
#include "captrans_private_common.h"
#include "captrans_utils.h"
#include "captrans_decode.h"
#include "captrans_decode_webvtt.h"
#include "captrans_decode_webvtt_private.h"
#include "captrans_decode_webvtt_css.h"

PRIVATE void CAPTRANS_DECODE_WEBVTT_ParseStyle(CAPTRANS_DECODE_WEBVTT_Decoder *aDecoder, const uint8_t *input, uint32_t input_length)
{
    SYSTEM_STATUS status;
    CAPTRANS_DECODE_WEBVTT_CSS_SELECTIONS selections;
    CAPTRANS_DECODE_WEBVTT_CSS_SELECTION* selection;
    CAPTRANS_DECODE_WEBVTT_CSS_DECLARATION* declaration;
    uint32_t match_len;
    uint32_t i;
    uint32_t j;
    float fa;
    CAPTRANS_OUTPUT_ATTRIBUTE_Style style;
    CAPTRANS_OUTPUT_StyleHandle style_handle;
    CAPTRANS_OUTPUT_ATTRIBUTE_Font font;
    CAPTRANS_OUTPUT_FontHandle font_handle;

    DIAG_DECLARE_FUNCTION("CAPTRANS_DECODE_WEBVTT_ParseStyle");
    DIAG_LOG_FN_ENTRY(CAPTRANS_LogID);

    CAPTRANS_MEMSET(&selections, 0, sizeof(CAPTRANS_DECODE_WEBVTT_CSS_SELECTIONS));

    if(CAPTRANS_DECODE_WEBVTT_CSSTokenizer_Match_stylesheet(&selections, input, input_length, 0U, &match_len))
    {
        for(i = 0U; i < selections.selection_count; i++)
        {
            selection = &selections.selection[i];
            CAPTRANS_MEMSET(&style, 0, sizeof(CAPTRANS_OUTPUT_ATTRIBUTE_Style));
            CAPTRANS_MEMSET(&font, 0, sizeof(CAPTRANS_OUTPUT_ATTRIBUTE_Font));

            for(j = 0U; j < selection->declaration_count; j++)
            {
                declaration = &selection->declaration[j];
                if((declaration->property) && (declaration->value))
                {
                    /*
                    The following properties apply to the '::cue' pseudo-element with no argument; other properties set on the pseudo-element must be ignored:

                    'color'
                    'opacity'
                    'visibility'
                    'text-decoration'
                    'text-outline'
                    'text-shadow'
                    the properties corresponding to the 'background' shorthand
                    the properties corresponding to the 'outline' shorthand
                    the properties corresponding to the 'font' shorthand, including 'line-height'
                    'white-space'
                    */
                    if(strncmp((const char*)declaration->property, "color", 6U) == 0)
                    {
                        CAPTRANS_DECODE_WEBVTT_ParseCSSColor(declaration->value, &style.colour);
                    }
                    else if(strncmp((const char*)declaration->property, "opacity", 8U) == 0)
                    {
                        fa = (float)strtod((const char*)declaration->value, NULL);
                        fa *= 255.0f;
                        style.colour.alpha = (uint8_t)(fa);
                    }
                    else if(strncmp((const char*)declaration->property, "visibility", 11U) == 0)
                    {
                        if(strncmp((const char*)declaration->value, "visible", 8U) == 0)
                        {
                            style.visibility = CAPTRANS_OUTPUT_STYLE_Visibility_Visible;
                        }
                        else if(strncmp((const char*)declaration->value, "hidden", 8U) == 0)
                        {
                            style.visibility = CAPTRANS_OUTPUT_STYLE_Visibility_Hidden;
                        }
                        else if(strncmp((const char*)declaration->value, "inherit", 8U) == 0)
                        {
                            style.visibility = CAPTRANS_OUTPUT_STYLE_Visibility_Inherit;
                        }
                        else
                        {
                            /* Unknown value */
                        }
                    }
                    else if(strncmp((const char*)declaration->property, "text-decoration", 16U) == 0)
                    {
                        if(strncmp((const char*)declaration->value, "none", 8U) == 0)
                        {
                            style.textDecoration = CAPTRANS_OUTPUT_STYLE_TextDecoration_UnDef;
                        }
                        else if(strncmp((const char*)declaration->value, "underline", 8U) == 0)
                        {
                            style.textDecoration = CAPTRANS_OUTPUT_STYLE_TextDecoration_Underline;
                        }
                        else if(strncmp((const char*)declaration->value, "overline", 8U) == 0)
                        {
                            style.textDecoration = CAPTRANS_OUTPUT_STYLE_TextDecoration_Overline;
                        }
                        else if(strncmp((const char*)declaration->value, "line-through", 8U) == 0)
                        {
                            style.textDecoration = CAPTRANS_OUTPUT_STYLE_TextDecoration_LineThrough;
                        }
                        else if(strncmp((const char*)declaration->value, "blink", 8U) == 0)
                        {
                            style.textDecoration = CAPTRANS_OUTPUT_STYLE_TextDecoration_Blink;
                        }
                        else if(strncmp((const char*)declaration->value, "inherit", 8U) == 0)
                        {
                            style.textDecoration = CAPTRANS_OUTPUT_STYLE_TextDecoration_Inherit;
                        }
                        else
                        {
                            /* Unknown value */
                        }
                    }
                    else if(strncmp((const char*)declaration->property, "text-outline", 13U) == 0)
                    {
                        /* TODO: RST: text-outline */
                    }
                    else if(strncmp((const char*)declaration->property, "text-shadow", 12U) == 0)
                    {
                        /* TODO: RST: text-shadow */
                    }
                    else if(strncmp((const char*)declaration->property, "background", 11U) == 0)
                    {
                        CAPTRANS_DECODE_WEBVTT_ParseCSSColor(declaration->value, &style.background);
                    }
                    else if(strncmp((const char*)declaration->property, "background-color", 17U) == 0)
                    {
                        CAPTRANS_DECODE_WEBVTT_ParseCSSColor(declaration->value, &style.background);
                    }
                    else if(strncmp((const char*)declaration->property, "font", 5U) == 0)
                    {
                        uint8_t p = 0U;
                        /*font-style font-variant font-weight font-size/line-height font-family */
                        if(strncmp((const char*)&declaration->value[p], "normal", 6U) == 0)
                        {
                            font.font_style = CAPTRANS_OUTPUT_STYLE_FONT_STYLE_Normal;
                        }
                        else if(strncmp((const char*)&declaration->value[p], "italic", 6U) == 0)
                        {
                            font.font_style = CAPTRANS_OUTPUT_STYLE_FONT_STYLE_Inherit;
                        }
                        else if(strncmp((const char*)&declaration->value[p], "oblique", 7U) == 0)
                        {
                            font.font_style = CAPTRANS_OUTPUT_STYLE_FONT_STYLE_Oblique;
                        }
                        else if(strncmp((const char*)&declaration->value[p], "inherit", 7U) == 0)
                        {
                            font.font_style = CAPTRANS_OUTPUT_STYLE_FONT_STYLE_Inherit;
                        }
                        else
                        {
                            /* Unknown font style */
                        }

                        while((declaration->value[p] != 0x00U) && (declaration->value[p] != (uint8_t)' ') && (declaration->value[p] != (uint8_t)'\t'))
                        {
                            p++;
                        }
                        while((declaration->value[p] != 0x00U) && ((declaration->value[p] == (uint8_t)' ') || (declaration->value[p] == (uint8_t)'\t')))
                        {
                            p++;
                        }

                        /* TODO: RST: finish combined font CSS */

                    }
                    else if(strncmp((const char*)declaration->property, "font-family", 11U) == 0)
                    {
                        font.family = declaration->value;
                    }
                    else if(strncmp((const char*)declaration->property, "font-size", 9U) == 0)
                    {
                        if(strncmp((const char*)declaration->value, "xx-small", 8U) == 0)
                        {
                            font.size = (720U*4U*5U*5U*5U)/(75U*6U*6U*6U);
                        }
                        else if(strncmp((const char*)declaration->value, "x-small", 7U) == 0)
                        {
                            font.size = (720U*4U*5U*5U)/(75U*6U*6U);
                        }
                        else if(strncmp((const char*)declaration->value, "small", 5U) == 0)
                        {
                            font.size = (720U*4U*5U)/(75U*6U);
                        }
                        else if(strncmp((const char*)declaration->value, "medium", 6U) == 0)
                        {
                            font.size = (720U*4U)/75U;
                        }
                        else if(strncmp((const char*)declaration->value, "large", 5U) == 0)
                        {
                            font.size = (720U*4U*6U)/(75U*5U);
                        }
                        else if(strncmp((const char*)declaration->value, "x-large", 7U) == 0)
                        {
                            font.size = (720U*4U*6U*6U)/(75U*5U*5U);
                        }
                        else if(strncmp((const char*)declaration->value, "xx-large", 8U) == 0)
                        {
                            font.size = (720U*4U*6U*6U*6U)/(75U*5U*5U*5U);
                        }
                        else if(strncmp((const char*)declaration->value, "smaller", 7U) == 0)
                        {
                            font.size = (720U*4U*6U)/(75U*5U);
                        }
                        else if(strncmp((const char*)declaration->value, "larger", 6U) == 0)
                        {
                            font.size = (720U*4U*6U)/(75U*5U);
                        }
                        else
                        {
                            float f_size;
                            char *units;
                            f_size = (float)strtod((const char*)declaration->value, &units);
                            if((units[0] == 'i') && (units[1] == 'n'))
                            {
                                /* default is 96 dpi so 1px = 1/96 in */
                                f_size /= 96.0f;
                                font.size = (uint32_t)f_size;
                            }
                            else if((units[0] == 'c') && (units[1] == 'm'))
                            {
                                /* default is 96 dpi so 1px = 0.00026 cm */
                                f_size *= 0.00026f;
                                font.size = (uint32_t)f_size;
                            }
                            else if((units[0] == 'm') && (units[1] == 'm'))
                            {
                                /* default is 96 dpi so 1px = 0.26 mm */
                                f_size *= 0.26f;
                                font.size = (uint32_t)f_size;
                            }
                            else if((units[0] == 'p') && (units[1] == 't'))
                            {
                                /* 1pt = 1/72 in = 4/3 px */
                                f_size = (f_size * 4.0f)/3.0f;
                                font.size = (uint32_t)f_size;
                            }
                            else if((units[0] == 'p') && (units[1] == 'c'))
                            {
                                /* 1pc = 12 pt = 16 px */
                                f_size *= 16.0f;
                                font.size = (uint32_t)f_size;
                            }
                            else if((units[0] == 'p') && (units[1] == 'x'))
                            {
                                font.size = (uint32_t)f_size;
                            }
                            else
                            {
                                /* Unknwon font size */
                            }
                        }
                    }
                    else if(strncmp((const char*)declaration->property, "font-style", 5U) == 0)
                    {
                        /*font-style font-variant font-weight font-size/line-height font-family */
                        if(strncmp((const char*)declaration->value, "normal", 6U) == 0)
                        {
                            font.font_style = CAPTRANS_OUTPUT_STYLE_FONT_STYLE_Normal;
                        }
                        else if(strncmp((const char*)declaration->value, "italic", 6U) == 0)
                        {
                            font.font_style = CAPTRANS_OUTPUT_STYLE_FONT_STYLE_Inherit;
                        }
                        else if(strncmp((const char*)declaration->value, "oblique", 7U) == 0)
                        {
                            font.font_style = CAPTRANS_OUTPUT_STYLE_FONT_STYLE_Oblique;
                        }
                        else if(strncmp((const char*)declaration->value, "inherit", 7U) == 0)
                        {
                            font.font_style = CAPTRANS_OUTPUT_STYLE_FONT_STYLE_Inherit;
                        }
                        else
                        {
                            /* Unknown font style */
                        }
                    }
                    else if(strncmp((const char*)declaration->property, "font-weight", 5U) == 0)
                    {
                        if(strncmp((const char*)declaration->value, "normal", 6U) == 0)
                        {
                            font.bold = false;
                        }
                        else if(strncmp((const char*)declaration->value, "bold", 6U) == 0)
                        {
                            font.bold = true;
                        }
                        else if(strncmp((const char*)declaration->value, "bolder", 6U) == 0)
                        {
                            font.bold = true;
                        }
                        else if(strncmp((const char*)declaration->value, "lighter", 6U) == 0)
                        {
                            font.bold = false;
                        }
                        else if(strncmp((const char*)declaration->value, "inherit", 6U) == 0)
                        {
                            font.bold = false;
                        }
                        else
                        {
                            uint32_t weight;
                            weight = (uint32_t)strtoul((const char*)declaration->value, NULL, 10);
                            if(weight >= 550U)
                            {
                                font.bold = true;
                            }
                            else
                            {
                                font.bold = false;
                            }
                        }
                    }
                    else
                    {
                        /* We are not handling this style */
                    }
                }

            }
            status = CAPTRANS_OUTPUT_addFont(aDecoder->output_handle, &font_handle);
            if(!SYSTEM_STATUS_IS_OK(status))
            {
                DIAG_LOG_WARN(CAPTRANS_LogID, ("Failed add font to output"));
            }
            status = CAPTRANS_OUTPUT_setFontAttributes(font_handle, &font);
            if(!SYSTEM_STATUS_IS_OK(status))
            {
                DIAG_LOG_WARN(CAPTRANS_LogID, ("Failed to set font attributes"));
            }

            style.font_handle = font_handle;
            status = CAPTRANS_OUTPUT_addStyle(aDecoder->output_handle, &style_handle);
            if(!SYSTEM_STATUS_IS_OK(status))
            {
                DIAG_LOG_WARN(CAPTRANS_LogID, ("Failed to add style to output"));
            }
            status = CAPTRANS_OUTPUT_setStyleAttributes(style_handle, &style);
            if(!SYSTEM_STATUS_IS_OK(status))
            {
                DIAG_LOG_WARN(CAPTRANS_LogID, ("Failed to set style attributes"));
            }

            for(j = 0U; j < selection->selector_count; j++)
            {
                /* TODO: RST: currently only single explicit class selector supported */
                if(selection->selector[j][0U] == (uint8_t)'c')
                {
                    strncpy((char*)aDecoder->class_selector[aDecoder->class_selector_count].name, (const char*)selection->selector[j], CAPTRANS_DECODE_WEBVTT_MAX_SELECTOR_LENGTH-1U);
                    aDecoder->class_selector[aDecoder->class_selector_count].style_handle = style_handle;
                    aDecoder->class_selector_count++;
                }
            }
        }
    }

    DIAG_LOG_FN_EXIT(CAPTRANS_LogID, 0U);
}

/*    ident       '-'?{nmstart}{nmchar}*  */
PRIVATE bool CAPTRANS_DECODE_WEBVTT_CSSTokenizer_Match_ident(const uint8_t* input, uint32_t input_length, uint32_t p, uint32_t *match_len)
{
    bool rv = false;
    uint32_t i = p;
    uint32_t ml;

    *match_len = 0U;
    if(p < input_length)
    {
        if(input[p] == (uint8_t)'-')
        {
            i++;
        }
    }
    rv = CAPTRANS_DECODE_WEBVTT_CSSTokenizer_Match_nmstart(input, input_length, i, &ml);
    if(rv)
    {
        i += ml;
        while(CAPTRANS_DECODE_WEBVTT_CSSTokenizer_Match_nmchar(input, input_length, i, &ml))
        {
            i += ml;
        }
        *match_len = (i - p);
    }
    return rv;
}

/*    name        nmchar+  */
PRIVATE bool CAPTRANS_DECODE_WEBVTT_CSSTokenizer_Match_name(const uint8_t* input, uint32_t input_length, uint32_t p, uint32_t *match_len)
{
    bool rv = false;
    uint32_t ml;
    uint32_t ml2;

    *match_len = 0U;
    rv = CAPTRANS_DECODE_WEBVTT_CSSTokenizer_Match_nmchar(input, input_length, p, &ml);
    if(rv)
    {
        while(CAPTRANS_DECODE_WEBVTT_CSSTokenizer_Match_nmchar(input, input_length, p+ml, &ml2))
        {
            ml += ml2;
        }
        *match_len = ml;
    }
    return rv;
}

/*    nmstart     [a-zA-Z]|'_'|{nonascii}|{escape}  */
PRIVATE bool CAPTRANS_DECODE_WEBVTT_CSSTokenizer_Match_nmstart(const uint8_t* input, uint32_t input_length, uint32_t p, uint32_t *match_len)
{
    bool rv = false;
    bool rv1 = false;
    bool rv2 = false;
    bool rv3 = false;
    uint32_t match1 = 0U;
    uint32_t match2 = 0U;
    uint32_t match3 = 0U;

    if(p < input_length)
    {
        if(((input[p] >= (uint8_t)'a') && (input[p] <= (uint8_t)'z')) ||
            ((input[p] >= (uint8_t)'A') && (input[p] <= (uint8_t)'Z')) ||
            (input[p] == (uint8_t)'_'))
        {
            match1 = 1U;
            rv1 = true;
        }
    }
    rv2 = CAPTRANS_DECODE_WEBVTT_CSSTokenizer_Match_nonascii(input, input_length, p, match_len);
    rv3 = CAPTRANS_DECODE_WEBVTT_CSSTokenizer_Match_escape(input, input_length, p, match_len);

    *match_len = 0U;
    if(rv1)
    {
        if(match1 > *match_len)
        {
            match1 = *match_len;
        }
    }
    if(rv2)
    {
        if(match2 > *match_len)
        {
            match2 = *match_len;
        }
    }
    if(rv3)
    {
        if(match3 > *match_len)
        {
            match3 = *match_len;
        }
    }
    rv = rv1 || rv2 || rv3;
    return rv;
}

/*    nonascii    [#x80-#xD7FF#xE000-#xFFFD#x10000-#x10FFFF] */
PRIVATE bool CAPTRANS_DECODE_WEBVTT_CSSTokenizer_Match_nonascii(const uint8_t* input, uint32_t input_length, uint32_t p, uint32_t *match_len)
{
    bool rv = false;

    *match_len = 0U;
    if((p < input_length) && (input[p] >= 0x80U))
    {
        *match_len = 1U;
        /* 2 bytes code */
        if((input[p] & 0xE0U) == 0xC0U)
        {
            *match_len = 2U;
        }
        /* 3 bytes code */
        else if((input[p] & 0xF0U) == 0xE0U)
        {
            *match_len = 3U;
        }
        /* 4 bytes code */
        else if((input[p] & 0xF8U) == 0xF0U)
        {
            *match_len = 4U;
        }
        /* 5 bytes code */
        else if((input[p] & 0xFCU) == 0xF8U)
        {
            *match_len = 5U;
        }
        /* 6 bytes code */
        else if((input[p] & 0xFEU) == 0xFCU)
        {
            *match_len = 6U;
        }
        else
        {
            /* Invalid UTF 8 */
        }
        rv = true;
    }
    return rv;
}

/*    unicode     '\' [0-9a-fA-F]{1,6} wc?   */
PRIVATE bool CAPTRANS_DECODE_WEBVTT_CSSTokenizer_Match_unicode(const uint8_t* input, uint32_t input_length, uint32_t p, uint32_t *match_len)
{
    bool rv = false;
    uint32_t ml;
    uint32_t ml2;

    *match_len = 0U;

    if(input_length > (p+2U))
    {
        if(input[p] == (uint8_t)'\\')
        {
            ml = 1U;
            if(((p+ml) < input_length) &&
                (((input[p+ml] >= (uint8_t)'0') && (input[p+ml] <= (uint8_t)'9')) ||
                 ((input[p+ml] >= (uint8_t)'a') && (input[p+ml] <= (uint8_t)'f')) ||
                 ((input[p+ml] >= (uint8_t)'A') && (input[p+ml] <= (uint8_t)'F'))))
            {
                ml++;
                rv = true;
                while(ml < 7U)
                {
                    if(((p+ml) < input_length) &&
                        (((input[p+ml] >= (uint8_t)'0') && (input[p+ml] <= (uint8_t)'9')) ||
                         ((input[p+ml] >= (uint8_t)'a') && (input[p+ml] <= (uint8_t)'f')) ||
                         ((input[p+ml] >= (uint8_t)'A') && (input[p+ml] <= (uint8_t)'F'))))
                    {
                        break;
                    }
                    ml++;
                }
                if((p+ml) < input_length)
                {
                    if(CAPTRANS_DECODE_WEBVTT_CSSTokenizer_Match_wc(input, input_length, p+ml, &ml2))
                    {
                        ml += ml2;
                    }
                }
                *match_len = ml;
            }
        }
    }
    return rv;
}

/*    escape      unicode | '\' [#x20-#x7E#x80-#xD7FF#xE000-#xFFFD#x10000-#x10FFFF]  */
PRIVATE bool CAPTRANS_DECODE_WEBVTT_CSSTokenizer_Match_escape(const uint8_t* input, uint32_t input_length, uint32_t p, uint32_t *match_len)
{
    bool rv = false;
    uint32_t ml = 0U;
    uint32_t ml2 = 0U;

    *match_len = 0U;

    rv = CAPTRANS_DECODE_WEBVTT_CSSTokenizer_Match_unicode(input, input_length, p, match_len);
    if(!rv)
    {
        if((p + 1U) < input_length)
        {
            if(input[p] == (uint8_t)'\\')
            {
                ml = 1U;
                if((input[p+ml] >= 0x20U) && (input[p+ml] <= 0x7EU))
                {
                    ml++;
                    *match_len = ml;
                    rv = true;
                }
                else if(input[p+1U] >= 0x80U)
                {
                    if(CAPTRANS_DECODE_WEBVTT_CSSTokenizer_Match_nonascii(input, input_length, p+ml, &ml2))
                    {
                        ml += ml2;
                        *match_len = ml;
                        rv = true;
                    }
                }
                else
                {
                    rv = false;
                }
            }
        }
    }
    return rv;
}

/*    nmchar      [a-zA-Z0-9] | '-' | '_' | nonascii | escape   */
PRIVATE bool CAPTRANS_DECODE_WEBVTT_CSSTokenizer_Match_nmchar(const uint8_t* input, uint32_t input_length, uint32_t p, uint32_t *match_len)
{
    bool rv = false;
    bool rv1 = false;
    bool rv2 = false;
    bool rv3 = false;
    uint32_t match1 = 0U;
    uint32_t match2 = 0U;
    uint32_t match3 = 0U;

    if(p < input_length)
    {
        if(((input[p] >= (uint8_t)'a') && (input[p] <= (uint8_t)'z')) ||
            ((input[p] >= (uint8_t)'A') && (input[p] <= (uint8_t)'Z')) ||
            ((input[p] >= (uint8_t)'0') && (input[p] <= (uint8_t)'9')) ||
            (input[p] == (uint8_t)'-') ||
            (input[p] == (uint8_t)'_'))
        {
            match1 = 1U;
            rv1 = true;
        }
    }
    rv2 = CAPTRANS_DECODE_WEBVTT_CSSTokenizer_Match_nonascii(input, input_length, p, match_len);
    rv3 = CAPTRANS_DECODE_WEBVTT_CSSTokenizer_Match_escape(input, input_length, p, match_len);

    *match_len = 0U;
    if(rv1)
    {
        if(match1 > *match_len)
        {
            match1 = *match_len;
        }
    }
    if(rv2)
    {
        if(match2 > *match_len)
        {
            match2 = *match_len;
        }
    }
    if(rv3)
    {
        if(match3 > *match_len)
        {
            match3 = *match_len;
        }
    }
    rv = rv1 || rv2 || rv3;
    return rv;
}

/*    num     [0-9]+ | [0-9]* '.' [0-9]+  */
PRIVATE bool CAPTRANS_DECODE_WEBVTT_CSSTokenizer_Match_num(const uint8_t* input, uint32_t input_length, uint32_t p, uint32_t *match_len)
{
    bool rv = false;
    bool dot_seen = false;
    uint32_t i = 0U;

    *match_len = 0U;
    if(p < input_length)
    {
        if((p+1U) < input_length)
        {
            if((input[p] == (uint8_t)'.') && ((input[p+1U] >= (uint8_t)'0') && (input[p+1U] <= (uint8_t)'9')))
            {
                rv = true;
                dot_seen = true;
                i++;
            }
        }
        if((input[p] >= (uint8_t)'0') && (input[p] <= (uint8_t)'9'))
        {
            rv = true;
        }

        if(rv)
        {
            while(i < input_length)
            {
                if((((input[i] < (uint8_t)'0') || (input[i] > (uint8_t)'9')) &&
                    (input[i] != (uint8_t)'.')) ||
                    ((input[i] == (uint8_t)'.') && dot_seen))
                {
                    break;
                }
                if(input[i] != (uint8_t)'.')
                {
                    dot_seen = true;
                }
                i++;
            }
            *match_len = p - i;
        }
    }
    return rv;
}

/*    string      {string1}|{string2}  */
PRIVATE bool CAPTRANS_DECODE_WEBVTT_CSSTokenizer_Match_string(const uint8_t* input, uint32_t input_length, uint32_t p, uint32_t *match_len)
{
    bool rv = false;
    bool b_exit = false;
    uint32_t ml;

    *match_len = 0U;
    if((p + 1U) < input_length)
    {
        if((input[p] == (uint8_t)'\"') || (input[p] == (uint8_t)'\''))
        {
            ml = 1U;
            while((!b_exit) && ((p+ml) < input_length))
            {
                if(input[p+ml] == input[p])
                {
                    rv = true;
                    *match_len = ml;
                    break;
                }
                if((input[p+ml] != (uint8_t)'\t') && (input[p+ml] != (uint8_t)' ') && (input[p+ml] != (uint8_t)'!') && (input[p+ml] != (uint8_t)'#')
                     && (input[p+ml] != (uint8_t)'$') && (input[p+ml] != (uint8_t)'%') && (input[p+ml] != (uint8_t)'&') && (input[p+ml] != (uint8_t)'(')
                      && (input[p+ml] != (uint8_t)'-') && (input[p+ml] != (uint8_t)'~'))
                {
                    b_exit = true;
                }
                else if(!CAPTRANS_DECODE_WEBVTT_CSSTokenizer_Match_nl(input, input_length, p+ml, &ml))
                {
                    b_exit = true;
                }
                else if((input[p+ml] != (uint8_t)'\"') && (input[p+ml] != (uint8_t)'\''))
                {
                    b_exit = true;
                }
                else if(!CAPTRANS_DECODE_WEBVTT_CSSTokenizer_Match_nonascii(input, input_length, p+ml, &ml))
                {
                    b_exit = true;
                }
                else if(!CAPTRANS_DECODE_WEBVTT_CSSTokenizer_Match_escape(input, input_length, p+ml, &ml))
                {
                    b_exit = true;
                }
                else
                {
                    /* valid string character */
                }
                ml++;
            }
        }
    }
    return rv;
}

/*    url     [#x9#x21#x23-#x26#x27-#x7E] | nonascii | escape   */
PRIVATE bool CAPTRANS_DECODE_WEBVTT_CSSTokenizer_Match_urlchar(const uint8_t* input, uint32_t input_length, uint32_t p, uint32_t *match_len)
{
    bool rv = false;
    bool trv = false;
    bool rv1 = false;
    bool rv2 = false;
    bool rv3 = false;
    uint32_t ml = 0U;
    uint32_t ml1 = 0U;
    uint32_t ml2 = 0U;
    uint32_t ml3 = 0U;
    uint32_t i = p;

    *match_len = 0U;

    do
    {
        if(i < input_length)
        {
            if((input[i] == 0x09U) || (input[i] == 0x21U) || ((input[i] >= 0x23U) && (input[i] <= 0x27U)) ||
                (input[i] == 0x7EU))
            {
                rv1 = true;
                ml1 = 1U;
            }
        }
        rv2 = CAPTRANS_DECODE_WEBVTT_CSSTokenizer_Match_nonascii(input,input_length,i,&ml2);
        rv3 = CAPTRANS_DECODE_WEBVTT_CSSTokenizer_Match_escape(input,input_length,i,&ml3);

        if(rv1)
        {
            if(ml1 > ml)
            {
                ml = ml1;
                trv = true;
            }
        }
        if(rv2)
        {
            if(ml2 > ml)
            {
                ml = ml2;
                trv = true;
            }
        }
        if(rv3)
        {
            if(ml3 > ml)
            {
                ml = ml3;
                trv = true;
            }
        }
        if(trv)
        {
            *match_len += ml;
            rv = true;
        }
    }while(trv);

    return rv;
}

/*    nl      #xA | #xD #xA | #xD | #xC  */
PRIVATE bool CAPTRANS_DECODE_WEBVTT_CSSTokenizer_Match_nl(const uint8_t* input, uint32_t input_length, uint32_t p, uint32_t *match_len)
{
    bool rv = false;

    *match_len = 0U;

    if(p < input_length)
    {
        if((input[p] == 0x0AU) || (input[p] == 0x0DU) || (input[p] == 0x0CU))
        {
            rv = true;
            *match_len = 1U;
        }
    }
    if((p+1U) < input_length)
    {
        if((input[p] == 0x0DU) && (input[p+1U] == 0x0AU))
        {
            rv = true;
            *match_len = 2U;
        }
    }
    return rv;
}

/*    w       wc*  */
PRIVATE bool CAPTRANS_DECODE_WEBVTT_CSSTokenizer_Match_w(const uint8_t* input, uint32_t input_length, uint32_t p, uint32_t *match_len)
{
    bool rv = false;
    uint32_t ml;

    *match_len = 0U;

    while(CAPTRANS_DECODE_WEBVTT_CSSTokenizer_Match_wc(input, input_length, p, &ml))
    {
        *match_len += ml;
        rv = true;
    }
    return rv;
}

/*    wc       #x9 | #xA | #xC | #xD | #x20  */
PRIVATE bool CAPTRANS_DECODE_WEBVTT_CSSTokenizer_Match_wc(const uint8_t* input, uint32_t input_length, uint32_t p, uint32_t *match_len)
{
    bool rv = false;

    *match_len = 0U;
    if(p < input_length)
    {
        if((input[p] == 0x09U) || (input[p] == 0x0AU) || (input[p] == 0x0CU) || (input[p] == 0x0DU) || (input[p] == 0x20U))
        {
            rv = true;
            *match_len = 1U;
        }
    }
    return rv;
}

/* stylesheet  : [ CDO | CDC | S | statement ]*; */
PRIVATE bool CAPTRANS_DECODE_WEBVTT_CSSTokenizer_Match_stylesheet(CAPTRANS_DECODE_WEBVTT_CSS_SELECTIONS* selections, const uint8_t* input, uint32_t input_length, uint32_t p, uint32_t *match_len)
{
    bool rv = false;
    CAPTRANS_DECODE_WEBVTT_CSS_TOKENIZER_Type token;
    uint32_t ml2;

    *match_len = 0U;

    token = CAPTRANS_DECODE_WEBVTT_CSSTokenizer(input,input_length,p,&ml2);
    switch(token)
    {
    case CAPTRANS_DECODE_WEBVTT_CSS_TOKENIZER_TYPE_CDO:
    case CAPTRANS_DECODE_WEBVTT_CSS_TOKENIZER_TYPE_CDC:
    case CAPTRANS_DECODE_WEBVTT_CSS_TOKENIZER_TYPE_S:
        *match_len = ml2;
        rv = true;
        break;
    default:
        rv = CAPTRANS_DECODE_WEBVTT_CSSTokenizer_Match_statement(selections, input, input_length, p, match_len);
        break;
    }
    return rv;
}

/* statement   : ruleset | at-rule;  */
PRIVATE bool CAPTRANS_DECODE_WEBVTT_CSSTokenizer_Match_statement(CAPTRANS_DECODE_WEBVTT_CSS_SELECTIONS* selections, const uint8_t* input, uint32_t input_length, uint32_t p, uint32_t *match_len)
{
    bool rv = false;
    CAPTRANS_DECODE_WEBVTT_CSS_TOKENIZER_Type token;
    uint32_t ml2;
    CAPTRANS_DECODE_WEBVTT_CSS_SELECTION* selection = NULL;

    *match_len = 0U;

    token = CAPTRANS_DECODE_WEBVTT_CSSTokenizer(input,input_length,p,&ml2);
    if(token != CAPTRANS_DECODE_WEBVTT_CSS_TOKENIZER_TYPE_ATKEYWORD)
    {
        if(selections)
        {
            selection = &selections->selection[selections->selection_count];
            if(CAPTRANS_DECODE_WEBVTT_CSSTokenizer_Match_ruleset(selection, input,input_length,p,match_len))
            {
                selections->selection_count++;
                rv = true;
            }
        }
    }
    else
    {
        rv = CAPTRANS_DECODE_WEBVTT_CSSTokenizer_Match_at_rule(input,input_length,p,match_len);
    }
    return rv;
}

/* at-rule     : ATKEYWORD S* any* [ block | ';' S* ];  */
PRIVATE bool CAPTRANS_DECODE_WEBVTT_CSSTokenizer_Match_at_rule(const uint8_t* input, uint32_t input_length, uint32_t p, uint32_t *match_len)
{
    bool rv = false;
    CAPTRANS_DECODE_WEBVTT_CSS_TOKENIZER_Type token;
    uint32_t ml = 0U;
    uint32_t ml2 = 0U;
    *match_len = 0U;

    token = CAPTRANS_DECODE_WEBVTT_CSSTokenizer(input,input_length,p+ml,&ml2);
    if(token == CAPTRANS_DECODE_WEBVTT_CSS_TOKENIZER_TYPE_ATKEYWORD)
    {
        ml += ml2;
        token = CAPTRANS_DECODE_WEBVTT_CSSTokenizer(input,input_length,p+ml,&ml2);
        while(token == CAPTRANS_DECODE_WEBVTT_CSS_TOKENIZER_TYPE_S)
        {
            ml += ml2;
            token = CAPTRANS_DECODE_WEBVTT_CSSTokenizer(input,input_length,p+ml,&ml2);
        }
        while(CAPTRANS_DECODE_WEBVTT_CSSTokenizer_Match_at_rule(input, input_length, p+ml, &ml2))
        {
            ml += ml2;
        }
        if((p+ml) < input_length)
        {
            if(input[p+ml] != (uint8_t)';')
            {
                if(CAPTRANS_DECODE_WEBVTT_CSSTokenizer_Match_at_rule(input, input_length, p+ml, &ml2))
                {
                    ml += ml2;
                    rv = true;
                }
            }
            else
            {
                ml++;
                token = CAPTRANS_DECODE_WEBVTT_CSSTokenizer(input,input_length,p+ml,&ml2);
                while(token == CAPTRANS_DECODE_WEBVTT_CSS_TOKENIZER_TYPE_S)
                {
                    ml += ml2;
                    token = CAPTRANS_DECODE_WEBVTT_CSSTokenizer(input,input_length,p+ml,&ml2);
                }
                rv = true;
            }
            if(rv)
            {
                ml++;
                *match_len = ml;
                rv = true;
            }
        }
    }
    return rv;
}

/* block       : '{' S* [ any | block | ATKEYWORD S* | ';' S* ]* '}' S*;  */
PRIVATE bool CAPTRANS_DECODE_WEBVTT_CSSTokenizer_Match_block(const uint8_t* input, uint32_t input_length, uint32_t p, uint32_t *match_len)
{
    bool rv = false;
    CAPTRANS_DECODE_WEBVTT_CSS_TOKENIZER_Type token;
    uint32_t ml = 0U;
    uint32_t ml2 = 0U;
    *match_len = 0U;

    if(p < input_length)
    {
        if(input[p] == (uint8_t)'{')
        {
            ml++;
            token = CAPTRANS_DECODE_WEBVTT_CSSTokenizer(input,input_length,p+ml,&ml2);
            while(token == CAPTRANS_DECODE_WEBVTT_CSS_TOKENIZER_TYPE_S)
            {
                ml += ml2;
                token = CAPTRANS_DECODE_WEBVTT_CSSTokenizer(input,input_length,p+ml,&ml2);
            }
            rv = true;
            while(rv && ((p+ml) < input_length))
            {
                if(input[p+ml] == (uint8_t)';')
                {
                    ml ++;
                    break;
                }
                token = CAPTRANS_DECODE_WEBVTT_CSSTokenizer(input,input_length,p+ml,&ml2);
                if((input[p] != (uint8_t)'{') && (token != CAPTRANS_DECODE_WEBVTT_CSS_TOKENIZER_TYPE_ATKEYWORD) && (input[p] != (uint8_t)';'))
                {
                    rv = CAPTRANS_DECODE_WEBVTT_CSSTokenizer_Match_any(input,input_length,p+ml,&ml2);
                    if(rv)
                    {
                        ml += ml2;
                    }
                }
                else if(input[p] != (uint8_t)'{')
                {
                    rv = CAPTRANS_DECODE_WEBVTT_CSSTokenizer_Match_block(input,input_length,p+ml,&ml2);
                    if(rv)
                    {
                        ml += ml2;
                    }
                }
                else if(token == CAPTRANS_DECODE_WEBVTT_CSS_TOKENIZER_TYPE_ATKEYWORD)
                {
                    ml += ml2;
                    token = CAPTRANS_DECODE_WEBVTT_CSSTokenizer(input,input_length,p+ml,&ml2);
                    while(token == CAPTRANS_DECODE_WEBVTT_CSS_TOKENIZER_TYPE_S)
                    {
                        ml += ml2;
                        token = CAPTRANS_DECODE_WEBVTT_CSSTokenizer(input,input_length,p+ml,&ml2);
                    }
                }
                else if(input[p] != (uint8_t)';')
                {
                    token = CAPTRANS_DECODE_WEBVTT_CSSTokenizer(input,input_length,p+ml,&ml2);
                    while(token == CAPTRANS_DECODE_WEBVTT_CSS_TOKENIZER_TYPE_S)
                    {
                        ml += ml2;
                        token = CAPTRANS_DECODE_WEBVTT_CSSTokenizer(input,input_length,p+ml,&ml2);
                    }
                }
                else
                {
                    rv = false;
                }
            }
            if(rv)
            {
                token = CAPTRANS_DECODE_WEBVTT_CSSTokenizer(input,input_length,p+ml,&ml2);
                while(token == CAPTRANS_DECODE_WEBVTT_CSS_TOKENIZER_TYPE_S)
                {
                    ml += ml2;
                    token = CAPTRANS_DECODE_WEBVTT_CSSTokenizer(input,input_length,p+ml,&ml2);
                }
                ml++;
                *match_len = ml;
                rv = true;
            }
        }
    }
    return rv;
}

/* ruleset     : selector? '{' S* declaration? [ ';' S* declaration? ]* '}' S*;  */
PRIVATE bool CAPTRANS_DECODE_WEBVTT_CSSTokenizer_Match_ruleset(CAPTRANS_DECODE_WEBVTT_CSS_SELECTION* selection, const uint8_t* input, uint32_t input_length, uint32_t p, uint32_t *match_len)
{
    bool rv = false;
    CAPTRANS_DECODE_WEBVTT_CSS_TOKENIZER_Type token;
    uint32_t ml = 0U;
    uint32_t ml2 = 0U;
    CAPTRANS_DECODE_WEBVTT_CSS_DECLARATION *declaration;


    *match_len = 0U;

    if(CAPTRANS_DECODE_WEBVTT_CSSTokenizer_Match_selector(selection, input, input_length, p, &ml2))
    {
        ml += ml2;
    }
    if((p+ml) < input_length)
    {
        if(input[p+ml] == (uint8_t)'{')
        {
            ml++;
            token = CAPTRANS_DECODE_WEBVTT_CSSTokenizer(input,input_length,p+ml,&ml2);
            while(token == CAPTRANS_DECODE_WEBVTT_CSS_TOKENIZER_TYPE_S)
            {
                ml += ml2;
                token = CAPTRANS_DECODE_WEBVTT_CSSTokenizer(input,input_length,p+ml,&ml2);
            }
            if(selection)
            {
                declaration = &selection->declaration[selection->declaration_count];
            }
            else
            {
                declaration = NULL;
            }
            if(CAPTRANS_DECODE_WEBVTT_CSSTokenizer_Match_declaration(declaration, input, input_length, p, &ml2))
            {
                if(selection)
                {
                    selection->declaration_count++;
                }
                ml += ml2;
            }
            while((p+ml) < input_length)
            {
                if(input[p+ml] == (uint8_t)';')
                {
                    ml++;
                }
                else
                {
                    if(input[p+ml] == (uint8_t)'}')
                    {
                        rv = true;
                        ml++;
                    }
                    break;
                }
                token = CAPTRANS_DECODE_WEBVTT_CSSTokenizer(input,input_length,p+ml,&ml2);
                while(token == CAPTRANS_DECODE_WEBVTT_CSS_TOKENIZER_TYPE_S)
                {
                    ml += ml2;
                    token = CAPTRANS_DECODE_WEBVTT_CSSTokenizer(input,input_length,p+ml,&ml2);
                }
                if(selection)
                {
                    declaration = &selection->declaration[selection->declaration_count];
                }
                else
                {
                    declaration = NULL;
                }
                if(CAPTRANS_DECODE_WEBVTT_CSSTokenizer_Match_declaration(declaration, input, input_length, p, &ml2))
                {
                    if(selection)
                    {
                        selection->declaration_count++;
                    }
                    ml += ml2;
                }
            }
            if(rv)
            {
                token = CAPTRANS_DECODE_WEBVTT_CSSTokenizer(input,input_length,p+ml,&ml2);
                while(token == CAPTRANS_DECODE_WEBVTT_CSS_TOKENIZER_TYPE_S)
                {
                    ml += ml2;
                    token = CAPTRANS_DECODE_WEBVTT_CSSTokenizer(input,input_length,p+ml,&ml2);
                }
                ml++;
                rv = true;
                *match_len = ml;
            }
        }
    }
    return rv;
}

/* selector    : any+;  */
PRIVATE bool CAPTRANS_DECODE_WEBVTT_CSSTokenizer_Match_selector(CAPTRANS_DECODE_WEBVTT_CSS_SELECTION* selection, const uint8_t* input, uint32_t input_length, uint32_t p, uint32_t *match_len)
{
    bool rv = false;
    uint32_t ml = 0U;
    uint32_t ml2 = 0U;

    *match_len = 0U;
    while(CAPTRANS_DECODE_WEBVTT_CSSTokenizer_Match_any(input, input_length, p, &ml2))
    {
        if(selection)
        {
            selection->selector[selection->selector_count] = (uint8_t*)CAPTRANS_ALLOC(ml2+1U);
            if(selection->selector[selection->selector_count])
            {
                strncpy((char*)selection->selector[selection->selector_count], (const char*)&input[p+ml], (size_t)ml2);
                selection->selector[selection->selector_count][ml2] = 0x00U;
                selection->selector_count++;
            }
        }
        p += ml2;
        ml += ml2;
        rv = true;
    }
    if(rv)
    {
        *match_len = ml;
    }
    return rv;
}

/* declaration : property ':' S* value;  */
PRIVATE bool CAPTRANS_DECODE_WEBVTT_CSSTokenizer_Match_declaration(CAPTRANS_DECODE_WEBVTT_CSS_DECLARATION *declaration, const uint8_t* input, uint32_t input_length, uint32_t p, uint32_t *match_len)
{
    bool rv = false;
    uint32_t ml = 0U;
    uint32_t ml2 = 0U;
    CAPTRANS_DECODE_WEBVTT_CSS_TOKENIZER_Type token;

    *match_len = 0U;
    if(CAPTRANS_DECODE_WEBVTT_CSSTokenizer_Match_property(input, input_length, p, &ml2))
    {
        if(declaration)
        {
            declaration->property = (uint8_t*)CAPTRANS_ALLOC(ml2+1U);
            if(declaration->property)
            {
                (void)strncpy((char*)declaration->property, (const char*)&input[p+ml], (size_t)ml2);
                declaration->property[ml2] = 0x00U;
            }
        }

        ml += ml2;
        if((p+ml)<input_length)
        {
            if(input[input_length] == (uint8_t)':')
            {
                token = CAPTRANS_DECODE_WEBVTT_CSSTokenizer(input,input_length,p+ml,&ml2);
                while(token == CAPTRANS_DECODE_WEBVTT_CSS_TOKENIZER_TYPE_S)
                {
                    ml += ml2;
                    token = CAPTRANS_DECODE_WEBVTT_CSSTokenizer(input,input_length,p+ml,&ml2);
                }
                if(CAPTRANS_DECODE_WEBVTT_CSSTokenizer_Match_value(input, input_length, p, &ml2))
                {
                    ml += ml2;
                    rv = true;

                    if(declaration)
                    {
                        declaration->value_length = ml2+1U;
                        declaration->value = (uint8_t*)CAPTRANS_ALLOC(declaration->value_length);
                        if(declaration->value)
                        {
                            (void)strncpy((char*)declaration->value, (const char*)&input[p+ml], (size_t)ml2);
                            declaration->value[ml2] = 0x00U;
                        }
                    }
                }
            }
        }
    }
    return rv;
}

/* property    : IDENT S*;  */
PRIVATE bool CAPTRANS_DECODE_WEBVTT_CSSTokenizer_Match_property(const uint8_t* input, uint32_t input_length, uint32_t p, uint32_t *match_len)
{
    CAPTRANS_DECODE_WEBVTT_CSS_TOKENIZER_Type token;
    bool rv = false;
    uint32_t ml = 0U;
    uint32_t ml2 = 0U;

    *match_len = 0U;
    token = CAPTRANS_DECODE_WEBVTT_CSSTokenizer(input,input_length,p+ml,&ml2);
    if(token == CAPTRANS_DECODE_WEBVTT_CSS_TOKENIZER_TYPE_IDENT)
    {
        token = CAPTRANS_DECODE_WEBVTT_CSSTokenizer(input,input_length,p+ml,&ml2);
        while(token == CAPTRANS_DECODE_WEBVTT_CSS_TOKENIZER_TYPE_S)
        {
            ml += ml2;
            token = CAPTRANS_DECODE_WEBVTT_CSSTokenizer(input,input_length,p+ml,&ml2);
        }
        rv = true;
        *match_len = ml;
    }
    return rv;
}

/* value       : [ any | block | ATKEYWORD S* ]+;  */
PRIVATE bool CAPTRANS_DECODE_WEBVTT_CSSTokenizer_Match_value(const uint8_t* input, uint32_t input_length, uint32_t p, uint32_t *match_len)
{
    CAPTRANS_DECODE_WEBVTT_CSS_TOKENIZER_Type token;
    bool rv = false;
    uint32_t ml = 0U;
    uint32_t ml2 = 0U;

    *match_len = 0U;
    if(p < input_length)
    {
        token = CAPTRANS_DECODE_WEBVTT_CSSTokenizer(input,input_length,p+ml,&ml2);
        if((input[p] != (uint8_t)'{') && (token != CAPTRANS_DECODE_WEBVTT_CSS_TOKENIZER_TYPE_ATKEYWORD))
        {
            if(CAPTRANS_DECODE_WEBVTT_CSSTokenizer_Match_any(input, input_length, p, &ml2))
            {
                ml += ml2;
                rv = true;
            }
        }
        else if(input[p] != (uint8_t)'{')
        {
            if(CAPTRANS_DECODE_WEBVTT_CSSTokenizer_Match_block(input, input_length, p, &ml2))
            {
                ml += ml2;
                rv = true;
            }
        }
        else
        {
            rv = true;
            token = CAPTRANS_DECODE_WEBVTT_CSSTokenizer(input,input_length,p+ml,&ml2);
            while(token == CAPTRANS_DECODE_WEBVTT_CSS_TOKENIZER_TYPE_S)
            {
                ml += ml2;
                token = CAPTRANS_DECODE_WEBVTT_CSSTokenizer(input,input_length,p+ml,&ml2);
            }
        }
    }
    return rv;
}

/* any         : [ IDENT | NUMBER | PERCENTAGE | DIMENSION | STRING
                | DELIM | URI | HASH | UNICODE-RANGE | INCLUDES
                | FUNCTION S* any* ')' | DASHMATCH | '(' S* any* ')'
                | '[' S* any* ']' ] S*;  */
PRIVATE bool CAPTRANS_DECODE_WEBVTT_CSSTokenizer_Match_any(const uint8_t* input, uint32_t input_length, uint32_t p, uint32_t *match_len)
{
    bool rv = true;
    uint32_t ml = 0U;
    uint32_t ml2 = 0U;
    CAPTRANS_DECODE_WEBVTT_CSS_TOKENIZER_Type token;

    *match_len = 0U;

    while(rv)
    {
        rv = false;
        token = CAPTRANS_DECODE_WEBVTT_CSSTokenizer(input,input_length,p+ml,&ml2);
        switch(token)
        {
        case CAPTRANS_DECODE_WEBVTT_CSS_TOKENIZER_TYPE_IDENT:
            ml += ml2;
            break;
        case CAPTRANS_DECODE_WEBVTT_CSS_TOKENIZER_TYPE_NUMBER:
            ml += ml2;
            break;
        case CAPTRANS_DECODE_WEBVTT_CSS_TOKENIZER_TYPE_PERCENTAGE:
            ml += ml2;
            break;
        case CAPTRANS_DECODE_WEBVTT_CSS_TOKENIZER_TYPE_DIMENSION:
            ml += ml2;
            break;
        case CAPTRANS_DECODE_WEBVTT_CSS_TOKENIZER_TYPE_STRING:
            ml += ml2;
            break;
        case CAPTRANS_DECODE_WEBVTT_CSS_TOKENIZER_TYPE_CHAR:
            switch(input[ml])
            {
                case (uint8_t)'(':
                    ml += ml2;
                    token = CAPTRANS_DECODE_WEBVTT_CSSTokenizer(input,input_length,p+ml,&ml2);
                    while(token == CAPTRANS_DECODE_WEBVTT_CSS_TOKENIZER_TYPE_S)
                    {
                        ml += ml2;
                        token = CAPTRANS_DECODE_WEBVTT_CSSTokenizer(input,input_length,p+ml,&ml2);
                    }
                    while(CAPTRANS_DECODE_WEBVTT_CSSTokenizer_Match_any(input,input_length,p+ml,&ml2))
                    {
                        ml += ml2;
                    }
                    token = CAPTRANS_DECODE_WEBVTT_CSSTokenizer(input,input_length,p+ml,&ml2);
                    if(token == CAPTRANS_DECODE_WEBVTT_CSS_TOKENIZER_TYPE_CHAR)
                    {
                        if(input[ml] == (uint8_t)')')
                        {
                            rv = true;
                        }
                    }
                    break;
                case (uint8_t)'[':
                    ml += ml2;
                    token = CAPTRANS_DECODE_WEBVTT_CSSTokenizer(input,input_length,p+ml,&ml2);
                    while(token == CAPTRANS_DECODE_WEBVTT_CSS_TOKENIZER_TYPE_S)
                    {
                        ml += ml2;
                        token = CAPTRANS_DECODE_WEBVTT_CSSTokenizer(input,input_length,p+ml,&ml2);
                    }
                    while(CAPTRANS_DECODE_WEBVTT_CSSTokenizer_Match_any(input,input_length,p+ml,&ml2))
                    {
                        ml += ml2;
                    }
                    token = CAPTRANS_DECODE_WEBVTT_CSSTokenizer(input,input_length,p+ml,&ml2);
                    if(token == CAPTRANS_DECODE_WEBVTT_CSS_TOKENIZER_TYPE_CHAR)
                    {
                        if(input[ml] == (uint8_t)']')
                        {
                            rv = true;
                        }
                    }
                    break;
                default:
                    ml += ml2;
                    break;
            }
            break;
        case CAPTRANS_DECODE_WEBVTT_CSS_TOKENIZER_TYPE_URI:
            ml += ml2;
            break;
        case CAPTRANS_DECODE_WEBVTT_CSS_TOKENIZER_TYPE_HASH:
            ml += ml2;
            break;
        case CAPTRANS_DECODE_WEBVTT_CSS_TOKENIZER_TYPE_UNICODE_RANGE:
            ml += ml2;
            break;
        case CAPTRANS_DECODE_WEBVTT_CSS_TOKENIZER_TYPE_INCLUDES:
            ml += ml2;
            break;
        case CAPTRANS_DECODE_WEBVTT_CSS_TOKENIZER_TYPE_FUNCTION:
            ml += ml2;
            break;
        case CAPTRANS_DECODE_WEBVTT_CSS_TOKENIZER_TYPE_DASHMATCH:
            ml += ml2;
            break;
        default:
            break;
        }
    }

    if(rv)
    {
        *match_len = ml;
    }
    return rv;
}

CAPTRANS_DECODE_WEBVTT_CSS_TOKENIZER_Type CAPTRANS_DECODE_WEBVTT_CSSTokenizer(const uint8_t* input, uint32_t input_length, uint32_t position, uint32_t *token_length)
{
    /*
    Taken from CSS3 module: 4.2. Tokenization
    */
    /*
    ident ::= '-'? nmstart nmchar*
    name ::= nmchar+
    nmstart ::= [a-zA-Z] | '_' | nonascii | escape
    nonascii ::= [#x80-#xD7FF#xE000-#xFFFD#x10000-#x10FFFF]
    unicode ::= '\' [0-9a-fA-F]{1,6} wc?
    escape ::= unicode | '\' [#x20-#x7E#x80-#xD7FF#xE000-#xFFFD#x10000-#x10FFFF]
    nmchar ::= [a-zA-Z0-9] | '-' | '_' | nonascii | escape
    num ::= [0-9]+ | [0-9]* '.' [0-9]+
    string ::= '"' (stringchar | "'")* '"' | "'" (stringchar | '"')* "'"
    stringchar ::= urlchar | #x20 | '\' nl
    urlchar ::= [#x9#x21#x23-#x26#x27-#x7E] | nonascii | escape
    nl ::= #xA | #xD #xA | #xD | #xC
    w ::= wc*
    wc ::= #x9 | #xA | #xC | #xD | #x20

    %%

    IDENT ::= ident
    ATKEYWORD ::= '@' ident
    STRING ::= string
    HASH ::= '#' name
    NUMBER ::= num
    PERCENTAGE ::= num '%'
    DIMENSION ::= num ident
    URI ::= "url(" w (string | urlchar* ) w ")"
    UNICODE-RANGE ::= "U+" [0-9A-F?]{1,6} ('-' [0-9A-F]{1,6})?
    CDO ::= "<!--"
    CDC ::= "-->"
    S ::= wc+
    COMMENT ::= "/¤" [^*]* '*'+ ([^/] [^*]* '*'+)* "/"
    FUNCTION ::= ident '('
    INCLUDES ::= "~="
    DASHMATCH ::= "|="
    PREFIXMATCH ::= "^="
    SUFFIXMATCH ::= "$="
    SUBSTRINGMATCH ::= "*="
    CHAR ::= any other character not matched by the above rules, except for " or '
    BOM ::= #xFEFF
    */

    uint32_t ml;
    uint32_t ml2;
    uint32_t i;
    uint32_t best_match = 0U;
    CAPTRANS_DECODE_WEBVTT_CSS_TOKENIZER_Type best_match_type = CAPTRANS_DECODE_WEBVTT_CSS_TOKENIZER_TYPE_ERROR;

    /* IDENT ::= ident */
    if(CAPTRANS_DECODE_WEBVTT_CSSTokenizer_Match_ident(input, input_length, position, &ml))
    {
        if(ml > best_match)
        {
            best_match = ml;
            best_match_type = CAPTRANS_DECODE_WEBVTT_CSS_TOKENIZER_TYPE_IDENT;
        }
    }

    /* ATKEYWORD ::= '@' ident */
    if((position < input_length) && (input[position] == (uint8_t)'@'))
    {
        ml = 1U;
        if(CAPTRANS_DECODE_WEBVTT_CSSTokenizer_Match_name(input, input_length, position+ml, &ml2))
        {
            ml += ml2;
            if(ml > best_match)
            {
                best_match = ml;
                best_match_type = CAPTRANS_DECODE_WEBVTT_CSS_TOKENIZER_TYPE_ATKEYWORD;
            }
        }
    }

    /* STRING ::= string */
    if(CAPTRANS_DECODE_WEBVTT_CSSTokenizer_Match_string(input, input_length, position, &ml))
    {
        if(ml > best_match)
        {
            best_match = ml;
            best_match_type = CAPTRANS_DECODE_WEBVTT_CSS_TOKENIZER_TYPE_STRING;
        }
    }

    /* HASH ::= '#' name */
    if((position < input_length) && (input[position] == (uint8_t)'#'))
    {
        ml = 1U;
        if(CAPTRANS_DECODE_WEBVTT_CSSTokenizer_Match_name(input, input_length, position+ml, &ml2))
        {
            ml += ml2;
            if(ml > best_match)
            {
                best_match = ml;
                best_match_type = CAPTRANS_DECODE_WEBVTT_CSS_TOKENIZER_TYPE_HASH;
            }
        }
    }

    if(CAPTRANS_DECODE_WEBVTT_CSSTokenizer_Match_num(input, input_length, position, &ml))
    {
        /* PERCENTAGE ::= num '%' */
        if(((position+ml) < input_length) && (input[position+ml] == (uint8_t)'%'))
        {
            ml++;
            if(ml > best_match)
            {
                best_match = ml;
                best_match_type = CAPTRANS_DECODE_WEBVTT_CSS_TOKENIZER_TYPE_PERCENTAGE;
            }
        }
        /* DIMENSION ::= num ident */
        else if(CAPTRANS_DECODE_WEBVTT_CSSTokenizer_Match_ident(input, input_length, position, &ml2))
        {
            ml += ml2;
            if(ml > best_match)
            {
                best_match = ml;
                best_match_type = CAPTRANS_DECODE_WEBVTT_CSS_TOKENIZER_TYPE_DIMENSION;
            }
        }
        /* NUMBER ::= num */
        else if(ml > best_match)
        {
            best_match = ml;
            best_match_type = CAPTRANS_DECODE_WEBVTT_CSS_TOKENIZER_TYPE_NUMBER;
        }
        else
        {
            /* no match */
        }
    }

    /* URI ::= "url(" w (string | urlchar* ) w ")" */
    if((position + 3U) < input_length)
    {
        if(strncmp((const char*)&input[position], "url(", 4U) == 0)
        {
            ml = 4U;
            if(CAPTRANS_DECODE_WEBVTT_CSSTokenizer_Match_w(input, input_length, position+ml, &ml2))
            {
                ml += ml2;
                if(CAPTRANS_DECODE_WEBVTT_CSSTokenizer_Match_string(input, input_length, position+ml, &ml2))
                {
                    ml += ml2;
                    if(CAPTRANS_DECODE_WEBVTT_CSSTokenizer_Match_w(input, input_length, position+ml, &ml2))
                    {
                        ml += ml2;
                        if(((position + ml) < input_length) && (input[position + ml]))
                        {
                            if(input[position+ml] == (uint8_t)')')
                            {
                                ml++;
                                if(ml > best_match)
                                {
                                    best_match = ml;
                                    best_match_type = CAPTRANS_DECODE_WEBVTT_CSS_TOKENIZER_TYPE_URI;
                                }
                            }
                        }
                    }
                }
                if(CAPTRANS_DECODE_WEBVTT_CSSTokenizer_Match_urlchar(input, input_length, position+ml, &ml2))
                {
                    ml += ml2;
                    if(CAPTRANS_DECODE_WEBVTT_CSSTokenizer_Match_w(input, input_length, position+ml, &ml2))
                    {
                        ml += ml2;
                        if(((position + ml) < input_length) && (input[position + ml] == (uint8_t)')'))
                        {
                            ml++;
                            if(ml > best_match)
                            {
                                best_match = ml;
                                best_match_type = CAPTRANS_DECODE_WEBVTT_CSS_TOKENIZER_TYPE_URI;
                            }
                        }
                    }
                }
            }
        }
    }

    /* UNICODE-RANGE ::= "U+" [0-9A-F?]{1,6} ('-' [0-9A-F]{1,6})? */
    if(((position + 1U) < input_length) && (input[position] == (uint8_t)'U') && (input[position+1U] == (uint8_t)'+'))
    {
        ml = 2U;
        i = 0U;
        if(((position + ml) < input_length) &&
            (((input[position+ml] >= (uint8_t)'0') && (input[position+ml] <= (uint8_t)'9')) ||
             ((input[position+ml] >= (uint8_t)'A') && (input[position+ml] <= (uint8_t)'F')) ||
             (input[position+ml] >= (uint8_t)'?'))
            )
        {
            ml++;
            i++;
            while(i <= 6U)
            {
                if(((position + ml) < input_length) &&
                    (((input[position+ml] >= (uint8_t)'0') && (input[position+ml] <= (uint8_t)'9')) ||
                     ((input[position+ml] >= (uint8_t)'A') && (input[position+ml] <= (uint8_t)'F')) ||
                     (input[position+ml] >= (uint8_t)'?'))
                    )
                {
                    ml++;
                }
                else
                {
                    break;
                }
            }
            if(((position + ml) < input_length) && (input[position+ml] == (uint8_t)'-'))
            {
                ml ++;
                i = 0U;
                if(((position + ml) < input_length) &&
                    (((input[position+ml] >= (uint8_t)'0') && (input[position+ml] <= (uint8_t)'9')) ||
                     ((input[position+ml] >= (uint8_t)'A') && (input[position+ml] <= (uint8_t)'F')) ||
                     (input[position+ml] >= (uint8_t)'?'))
                    )
                {
                    ml++;
                    i++;
                    while(i <= 6U)
                    {
                        if(((position + ml) < input_length) &&
                            (((input[position+ml] >= (uint8_t)'0') && (input[position+ml] <= (uint8_t)'9')) ||
                             ((input[position+ml] >= (uint8_t)'A') && (input[position+ml] <= (uint8_t)'F')) ||
                             (input[position+ml] >= (uint8_t)'?'))
                            )
                        {
                            ml++;
                            i++;
                        }
                        else
                        {
                            break;
                        }
                    }
                    if(best_match < ml)
                    {
                        best_match = ml;
                        best_match_type = CAPTRANS_DECODE_WEBVTT_CSS_TOKENIZER_TYPE_UNICODE_RANGE;
                    }
                }
            }
        }
    }

    /* CDO ::= "<!--"    */
    if((position + 3U) < input_length)
    {
        if(strncmp((const char*)&input[position], "<!--", 4U) == 0)
        {
            ml = 4U;
            if(ml > best_match)
            {
                best_match = ml;
                best_match_type = CAPTRANS_DECODE_WEBVTT_CSS_TOKENIZER_TYPE_CDO;
            }
        }
    }

    /* CDC ::= "-->"    */
    if((position + 2U) < input_length)
    {
        if(strncmp((const char*)&input[position], "-->", 3U) == 0)
        {
            ml = 3U;
            if(ml > best_match)
            {
                best_match = ml;
                best_match_type = CAPTRANS_DECODE_WEBVTT_CSS_TOKENIZER_TYPE_CDC;
            }
        }
    }

    /* S ::= wc+   */
    if(CAPTRANS_DECODE_WEBVTT_CSSTokenizer_Match_wc(input, input_length, position, &ml))
    {
        while(CAPTRANS_DECODE_WEBVTT_CSSTokenizer_Match_wc(input, input_length, position+ml, &ml2))
        {
            ml += ml2;
        }
        if(ml > best_match)
        {
            best_match = ml;
            best_match_type = CAPTRANS_DECODE_WEBVTT_CSS_TOKENIZER_TYPE_S;
        }
    }

    /* COMMENT ::= "/¤" [^*]* '*'+ ([^/] [^*]* '*'+)* "/"    */
    if((position + 3U) < input_length)
    {
        if(strncmp((const char*)&input[position], "/*", 2U) == 0)
        {
            ml = 2U;
            while((position + ml + 1U) < input_length)
            {
                if(strncmp((const char*)&input[position+ml], "*/", 2U) == 0)
                {
                    ml+= 2U;
                    break;
                }
                ml++;
            }
            if(strncmp((const char*)&input[position+ml], "*/", 2U) == 0)
            {
                if(ml > best_match)
                {
                    best_match = ml;
                    best_match_type = CAPTRANS_DECODE_WEBVTT_CSS_TOKENIZER_TYPE_COMMENT;
                }
            }
        }
    }

    /* FUNCTION ::= ident '(' */
    if(CAPTRANS_DECODE_WEBVTT_CSSTokenizer_Match_ident(input, input_length, position, &ml))
    {
        if(((position + ml) < input_length) && (input[position + ml] == (uint8_t)'('))
        {
            ml ++;
            if(ml > best_match)
            {
                best_match = ml;
                best_match_type = CAPTRANS_DECODE_WEBVTT_CSS_TOKENIZER_TYPE_FUNCTION;
            }
        }
    }

    /* INCLUDES ::= "~="   */
    if((position + 2U) < input_length)
    {
        if(strncmp((const char*)&input[position], "~=", 2U) == 0)
        {
            ml = 2U;
            if(ml > best_match)
            {
                best_match = ml;
                best_match_type = CAPTRANS_DECODE_WEBVTT_CSS_TOKENIZER_TYPE_INCLUDES;
            }
        }

        /* DASHMATCH ::= "|="  */
        if(strncmp((const char*)&input[position], "|=", 2U) == 0)
        {
            ml = 2U;
            if(ml > best_match)
            {
                best_match = ml;
                best_match_type = CAPTRANS_DECODE_WEBVTT_CSS_TOKENIZER_TYPE_DASHMATCH;
            }
        }

        /* PREFIXMATCH ::= "|="  */
        if(strncmp((const char*)&input[position], "^=", 2U) == 0)
        {
            ml = 2U;
            if(ml > best_match)
            {
                best_match = ml;
                best_match_type = CAPTRANS_DECODE_WEBVTT_CSS_TOKENIZER_TYPE_PREFIXMATCH;
            }
        }

        /* SUFFIXMATCH ::= "$="  */
        if(strncmp((const char*)&input[position], "$=", 2U) == 0)
        {
            ml = 2U;
            if(ml > best_match)
            {
                best_match = ml;
                best_match_type = CAPTRANS_DECODE_WEBVTT_CSS_TOKENIZER_TYPE_SUFFIXMATCH;
            }
        }

        /* SUBSTRINGMATCH ::= "*="  */
        if(strncmp((const char*)&input[position], "*=", 2U) == 0)
        {
            ml = 2U;
            if(ml > best_match)
            {
                best_match = ml;
                best_match_type = CAPTRANS_DECODE_WEBVTT_CSS_TOKENIZER_TYPE_SUBSTRINGMATCH;
            }
        }
    }

    /* CHAR ::= any other character not matched by the above rules, except for " or ' */
    if((position < input_length) && (input[position] != (uint8_t)'\"') && (input[position] != (uint8_t)'\''))
    {
        ml = 1U;
        if(ml > best_match)
        {
            best_match = ml;
            best_match_type = CAPTRANS_DECODE_WEBVTT_CSS_TOKENIZER_TYPE_CHAR;
        }
    }

    /* BOM ::= #xFEFF */
    if(((position+1U) < input_length) && (input[position] != 0xFEU) && (input[position] != 0xFFU))
    {
        ml = 2U;
        if(ml > best_match)
        {
            best_match = ml;
            best_match_type = CAPTRANS_DECODE_WEBVTT_CSS_TOKENIZER_TYPE_BOM;
        }
    }

    *token_length = ml;
    return best_match_type;
}

/***************************************************************************/
/*=========================================================================
End of File.
=========================================================================*/


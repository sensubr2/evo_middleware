#include <stdlib.h>
#include "captrans_output.h"
#include "captrans_decode.h"
#include "captrans_decode_webvtt_private.h"
#include "captrans_decode_webvtt_css.h"

#define MAX_COLOUR_STRING 21U

typedef struct
{
    const char* color_str;
    uint8_t red;
    uint8_t green;
    uint8_t blue;
    uint8_t alpha;
}CAPTRANS_DECODE_WEBVTT_CSS_PREDEFINED_COLOUR;

static CAPTRANS_DECODE_WEBVTT_CSS_PREDEFINED_COLOUR f_captrans_decode_webvtt_predefined_colour[142U] =
{
    {"AliceBlue",            0xF0U, 0xF8U, 0xFFU, 0xFFU},
    {"AntiqueWhite",         0xFAU, 0xEBU, 0xD7U, 0xFFU},
    {"Aqua",                 0x00U, 0xFFU, 0xFFU, 0xFFU},
    {"Aquamarine",           0x7FU, 0xFFU, 0xD4U, 0xFFU},
    {"Azure",                0xF0U, 0xFFU, 0xFFU, 0xFFU},
    {"Beige",                0xF5U, 0xF5U, 0xDCU, 0xFFU},
    {"Bisque",               0xFFU, 0xE4U, 0xC4U, 0xFFU},
    {"Black",                0x00U, 0x00U, 0x00U, 0xFFU},
    {"BlanchedAlmond",       0xFFU, 0xEBU, 0xCDU, 0xFFU},
    {"Blue",                 0x00U, 0x00U, 0xFFU, 0xFFU},
    {"BlueViolet",           0x8AU, 0x2BU, 0xE2U, 0xFFU},
    {"Brown",                0xA5U, 0x2AU, 0x2AU, 0xFFU},
    {"BurlyWood",            0xDEU, 0xB8U, 0x87U, 0xFFU},
    {"CadetBlue",            0x5FU, 0x9EU, 0xA0U, 0xFFU},
    {"Chartreuse",           0x7FU, 0xFFU, 0x00U, 0xFFU},
    {"Chocolate",            0xD2U, 0x69U, 0x1EU, 0xFFU},
    {"Coral",                0xFFU, 0x70U, 0x50U, 0xFFU},
    {"CornflowerBlue",       0x64U, 0x95U, 0xEDU, 0xFFU},
    {"Cornsilk",             0xFFU, 0xF8U, 0xDCU, 0xFFU},
    {"Crimson",              0xDCU, 0x14U, 0x3CU, 0xFFU},
    {"Cyan",                 0x00U, 0xFFU, 0xFFU, 0xFFU},
    {"DarkBlue",             0x00U, 0x00U, 0x8BU, 0xFFU},
    {"DarkCyan",             0x00U, 0x8BU, 0x8BU, 0xFFU},
    {"DarkGoldenRod",        0xB8U, 0x86U, 0x0BU, 0xFFU},
    {"DarkGray",             0xA9U, 0xA9U, 0xA9U, 0xFFU},
    {"DarkGreen",            0x00U, 0x64U, 0x00U, 0xFFU},
    {"DarkKhaki",            0xBDU, 0xB7U, 0x6BU, 0xFFU},
    {"DarkMagenta",          0x8BU, 0x00U, 0x8BU, 0xFFU},
    {"DarkOliveGreen",       0x55U, 0x6BU, 0x2FU, 0xFFU},
    {"DarkOrange",           0xFFU, 0x8CU, 0x00U, 0xFFU},
    {"DarkOrchid",           0x99U, 0x32U, 0xCCU, 0xFFU},
    {"DarkRed",              0x8BU, 0x00U, 0x00U, 0xFFU},
    {"DarkSalmon",           0xE9U, 0x96U, 0x7AU, 0xFFU},
    {"DarkSeaGreen",         0x8FU, 0xBCU, 0x8FU, 0xFFU},
    {"DarkSlateBlue",        0x48U, 0x3DU, 0x8BU, 0xFFU},
    {"DarkSlateGray",        0x2FU, 0x4FU, 0x4FU, 0xFFU},
    {"DarkTurquoise",        0x00U, 0xCEU, 0xD1U, 0xFFU},
    {"DarkViolet",           0x94U, 0x00U, 0xD3U, 0xFFU},
    {"DeepPink",             0xFFU, 0x14U, 0x93U, 0xFFU},
    {"DeepSkyBlue",          0x00U, 0xBFU, 0xFFU, 0xFFU},
    {"DimGray",              0x69U, 0x69U, 0x69U, 0xFFU},
    {"DodgerBlue",           0x1EU, 0x90U, 0xFFU, 0xFFU},
    {"FireBrick",            0xB2U, 0x22U, 0x22U, 0xFFU},
    {"FloralWhite",          0xFFU, 0xFAU, 0xF0U, 0xFFU},
    {"ForestGreen",          0x22U, 0x8BU, 0x22U, 0xFFU},
    {"Fuchsia",              0xFFU, 0x00U, 0xFFU, 0xFFU},
    {"Gainsboro",            0xDCU, 0xDCU, 0xDCU, 0xFFU},
    {"GhostWhite",           0xF8U, 0xF8U, 0xFFU, 0xFFU},
    {"Gold",                 0xFFU, 0xD7U, 0x00U, 0xFFU},
    {"GoldenRod",            0xDAU, 0xA5U, 0x20U, 0xFFU},
    {"Gray",                 0x80U, 0x80U, 0x80U, 0xFFU},
    {"Green",                0x00U, 0x80U, 0x00U, 0xFFU},
    {"GreenYellow",          0xADU, 0xFFU, 0x2FU, 0xFFU},
    {"HoneyDew",             0xF0U, 0xFFU, 0xF0U, 0xFFU},
    {"HotPink",              0xFFU, 0x69U, 0xB4U, 0xFFU},
    {"IndianRed",            0xCDU, 0x5CU, 0x5CU, 0xFFU},
    {"Indigo",               0x4BU, 0x00U, 0x82U, 0xFFU},
    {"Ivory",                0xFFU, 0xFFU, 0xF0U, 0xFFU},
    {"Khaki",                0xF0U, 0xE6U, 0x8CU, 0xFFU},
    {"Lavender",             0xE6U, 0xE6U, 0xFAU, 0xFFU},
    {"LavenderBlush",        0xFFU, 0xF0U, 0xF5U, 0xFFU},
    {"LawnGreen",            0x7CU, 0xFCU, 0x00U, 0xFFU},
    {"LemonChiffon",         0xFFU, 0xFAU, 0xCDU, 0xFFU},
    {"LightBlue",            0xADU, 0xD8U, 0xE6U, 0xFFU},
    {"LightCoral",           0xF0U, 0x80U, 0x80U, 0xFFU},
    {"LightCyan",            0xE0U, 0xFFU, 0xFFU, 0xFFU},
    {"LightGoldenRodYellow", 0xFAU, 0xFAU, 0xD2U, 0xFFU},
    {"LightGray",            0xD3U, 0xD3U, 0xD3U, 0xFFU},
    {"LightGreen",           0x90U, 0xEEU, 0x90U, 0xFFU},
    {"LightPink",            0xFFU, 0xB6U, 0xC1U, 0xFFU},
    {"LightSalmon",          0xFFU, 0xA0U, 0x7AU, 0xFFU},
    {"LightSeaGreen",        0x20U, 0xB2U, 0xAAU, 0xFFU},
    {"LightSkyBlue",         0x87U, 0xCEU, 0xFAU, 0xFFU},
    {"LightSlateGray",       0x77U, 0x88U, 0x99U, 0xFFU},
    {"LightSteelBlue",       0xB0U, 0xC4U, 0xDEU, 0xFFU},
    {"LightYellow",          0xFFU, 0xFFU, 0xE0U, 0xFFU},
    {"Lime",                 0x00U, 0xFFU, 0x00U, 0xFFU},
    {"LimeGreen",            0x32U, 0xCDU, 0x32U, 0xFFU},
    {"Linen",                0xFAU, 0xF0U, 0xE6U, 0xFFU},
    {"Magenta",              0xFFU, 0x00U, 0xFFU, 0xFFU},
    {"Maroon",               0x80U, 0x00U, 0x00U, 0xFFU},
    {"MediumAquaMarine",     0x66U, 0xCDU, 0xAAU, 0xFFU},
    {"MediumBlue",           0x00U, 0x00U, 0xCDU, 0xFFU},
    {"MediumOrchid",         0xBAU, 0x55U, 0xD3U, 0xFFU},
    {"MediumPurple",         0x93U, 0x70U, 0xDBU, 0xFFU},
    {"MediumSeaGreen",       0x3CU, 0xB3U, 0x71U, 0xFFU},
    {"MediumSlateBlue",      0x7BU, 0x68U, 0xEEU, 0xFFU},
    {"MediumSpringGreen",    0x00U, 0xFAU, 0x9AU, 0xFFU},
    {"MediumTurquoise",      0x48U, 0xD1U, 0xCCU, 0xFFU},
    {"MediumVioletRed",      0xC7U, 0x15U, 0x85U, 0xFFU},
    {"MidnightBlue",         0x19U, 0x19U, 0x70U, 0xFFU},
    {"MintCream",            0xF5U, 0xFFU, 0xFAU, 0xFFU},
    {"MistyRose",            0xFFU, 0xE4U, 0xE1U, 0xFFU},
    {"Moccasin",             0xFFU, 0xE4U, 0xB5U, 0xFFU},
    {"NavajoWhite",          0xFFU, 0xDEU, 0xADU, 0xFFU},
    {"Navy",                 0x00U, 0x00U, 0x80U, 0xFFU},
    {"OldLace",              0xFDU, 0xF5U, 0xE6U, 0xFFU},
    {"Olive",                0x80U, 0x80U, 0x00U, 0xFFU},
    {"OliveDrab",            0x6BU, 0x8EU, 0x23U, 0xFFU},
    {"Orange",               0xFFU, 0xA5U, 0x00U, 0xFFU},
    {"OrangeRed",            0xFFU, 0x45U, 0x00U, 0xFFU},
    {"Orchid",               0xDAU, 0x70U, 0xD6U, 0xFFU},
    {"PaleGoldenRod",        0xEEU, 0xE8U, 0xAAU, 0xFFU},
    {"PaleGreen",            0x98U, 0xFBU, 0x98U, 0xFFU},
    {"PaleTurquoise",        0xAFU, 0xEEU, 0xEEU, 0xFFU},
    {"PaleVioletRed",        0xDBU, 0x70U, 0x93U, 0xFFU},
    {"PapayaWhip",           0xFFU, 0xEFU, 0xD5U, 0xFFU},
    {"PeachPuff",            0xFFU, 0xDAU, 0xB9U, 0xFFU},
    {"Peru",                 0xCDU, 0x85U, 0x3FU, 0xFFU},
    {"Pink",                 0xFFU, 0xC0U, 0xCBU, 0xFFU},
    {"Plum",                 0xDDU, 0xA0U, 0xDDU, 0xFFU},
    {"PowderBlue",           0xB0U, 0xE0U, 0xE6U, 0xFFU},
    {"Purple",               0x80U, 0x00U, 0x80U, 0xFFU},
    {"Red",                  0xFFU, 0x00U, 0x00U, 0xFFU},
    {"RosyBrown",            0xBCU, 0x8FU, 0x8FU, 0xFFU},
    {"RoyalBlue",            0x41U, 0x69U, 0xE1U, 0xFFU},
    {"SaddleBrown",          0x8BU, 0x45U, 0x13U, 0xFFU},
    {"Salmon",               0xFAU, 0x80U, 0x72U, 0xFFU},
    {"SandyBrown",           0xF4U, 0xA4U, 0x60U, 0xFFU},
    {"SeaGreen",             0x2EU, 0x8BU, 0x57U, 0xFFU},
    {"SeaShell",             0xFFU, 0xF5U, 0xEEU, 0xFFU},
    {"Sienna",               0xA0U, 0x52U, 0x2DU, 0xFFU},
    {"Silver",               0xC0U, 0xC0U, 0xC0U, 0xFFU},
    {"SkyBlue",              0x87U, 0xCEU, 0xEBU, 0xFFU},
    {"SlateBlue",            0x6AU, 0x5AU, 0xCDU, 0xFFU},
    {"SlateGray",            0x70U, 0x80U, 0x90U, 0xFFU},
    {"Snow",                 0xFFU, 0xFAU, 0xFAU, 0xFFU},
    {"SpringGreen",          0x00U, 0xFFU, 0x7FU, 0xFFU},
    {"SteelBlue",            0x46U, 0x82U, 0xB4U, 0xFFU},
    {"Tan",                  0xD2U, 0xB4U, 0x8CU, 0xFFU},
    {"Teal",                 0x00U, 0x80U, 0x80U, 0xFFU},
    {"Thistle",              0xD8U, 0xBFU, 0xD8U, 0xFFU},
    {"Tomato",               0xFFU, 0x63U, 0x47U, 0xFFU},
    {"Turquoise",            0x40U, 0xE0U, 0xD0U, 0xFFU},
    {"Violet",               0xEEU, 0x82U, 0xEEU, 0xFFU},
    {"Wheat",                0xF5U, 0xDEU, 0xB3U, 0xFFU},
    {"White",                0xFFU, 0xFFU, 0xFFU, 0xFFU},
    {"WhiteSmoke",           0xF5U, 0xF5U, 0xF5U, 0xFFU},
    {"Yellow",               0xFFU, 0xFFU, 0x00U, 0xFFU},
    {"YellowGreen",          0x9AU, 0xCDU, 0x32U, 0xFFU},
    {NULL,                   0x00U, 0x00U, 0x00U, 0xFFU}
};

void CAPTRANS_DECODE_WEBVTT_ParseCSSColor(const uint8_t *color_str, CAPTRANS_OUTPUT_STYLE_Colour* colour)
{
    uint32_t r = 0U;
    uint32_t g = 0U;
    uint32_t b = 0U;
    uint32_t a = 0xFFU;
    float fa;
    char* pos;

    /* Hexidecimal */
    if(color_str[0U] == (uint8_t)'#')
    {
        pos = (char*)&color_str[1U];
        r = (uint32_t)strtoul(pos, &pos, 16);
        g = (uint32_t)strtoul(pos, &pos, 16);
        b = (uint32_t)strtoul(pos, &pos, 16);
    }
    /* RGB */
    else if(strncmp((const char*)color_str, "rgb(", 4U) == 0)
    {
        pos = (char*)&color_str[4];
        r = (uint32_t)strtoul(pos, &pos, 10);
        if(pos[0] == '%')
        {
            r = (r*255U)/100U;
            pos++;
        }
        g = (uint32_t)strtoul(pos, &pos, 10);
        if(pos[0] == '%')
        {
            g = (r*255U)/100U;
            pos++;
        }
        b = (uint32_t)strtoul(pos, &pos, 10);
        if(pos[0] == '%')
        {
            b = (r*255U)/100U;
            pos++;
        }
    }
    /* RGBA */
    else if(strncmp((const char*)color_str, "rgba(", 4U) == 0)
    {
        pos = (char*)&color_str[4];
        r = (uint32_t)strtoul(pos, &pos, 10);
        if(pos[0] == '%')
        {
            r = (r*255U)/100U;
            pos++;
        }
        g = (uint32_t)strtoul(pos, &pos, 10);
        if(pos[0] == '%')
        {
            g = (r*255U)/100U;
            pos++;
        }
        b = (uint32_t)strtoul(pos, &pos, 10);
        if(pos[0] == '%')
        {
            b = (r*255U)/100U;
            pos++;
        }
        fa = (float)strtod(pos, NULL);
        fa *= 255.0f;
        a = (uint32_t)fa;
    }
    else
    {
        if((color_str[0] >= (uint8_t)'A') && (color_str[0] <= (uint8_t)'Z'))
        {
            uint8_t idx = 0U;
            while(f_captrans_decode_webvtt_predefined_colour[idx].color_str != NULL)
            {
                if(strncmp(f_captrans_decode_webvtt_predefined_colour[idx].color_str, (const char*)color_str, MAX_COLOUR_STRING) == 0)
                {
                    r = f_captrans_decode_webvtt_predefined_colour[idx].red;
                    g = f_captrans_decode_webvtt_predefined_colour[idx].green;
                    b = f_captrans_decode_webvtt_predefined_colour[idx].blue;
                    a = f_captrans_decode_webvtt_predefined_colour[idx].alpha;
                    break;
                }
            }
        }
    }
    colour->red = (uint8_t)r;
    colour->green = (uint8_t)g;
    colour->blue = (uint8_t)b;
    colour->alpha = (uint8_t)a;
}

/***************************************************************************/
/*=========================================================================
End of File.
=========================================================================*/





#ifndef HARFBUZZFONTENGINE_H
#define HARFBUZZFONTENGINE_H


typedef enum
{
    DV3_ENGLISH,
    DV3_TAMIL,
    DV3_DEVANAGIRI,
    DV3_TELUGU,
    DV3_ARABIC,
    DV3_HEBREW,
    DV3_BENGALI,
    DV3_GUJARATHI,
    DV3_GURMUKHI,
    DV3_KANNADA,
    DV3_MALAYALAM,
    DV3_CHINESE,
    DV3_MAX_LANG_SUPPORT
}Davinci3Script;

typedef struct tagSchimaFont
{
    FT_Face face;
    hb_font_t *hbFont;
}SchimaFont;

hb_direction_t getDirectionFromScript(int32_t script);
int32_t getFontIDForScript(FontTag tag,int32_t scriptID);



#endif


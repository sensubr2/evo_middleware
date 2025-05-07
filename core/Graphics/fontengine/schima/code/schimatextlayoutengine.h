/* ***************************************************************************
 *  Copyright ( c ) 2010 :   N D S   L t d
 *  
 *  P R O P R I E T A R Y     &    C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in NDS Ltd.without
 *  whose prior written permission its contents must not be published, adapted 
 *  or reproduced in any form or disclosed or issued to any third party.

 *****************************************************************************
 * Project Name    :       Graphics
 * File Name       :       schimatextlayoutengine.h
 * Author          :       Sindhura
 * Creation Date   :       10/04/2014
 *
 * Description     :       This file includes all function prototypes and structuresof 
 *                         Schima
 *
 ************************************************************************** */
#ifndef SCHIMA_TEXT_LAYOUT_ENGINE_H_INCLUDED
#define SCHIMA_TEXT_LAYOUT_ENGINE_H_INCLUDED


typedef struct tagGlyphInfo
{
    Glyph *glyph;
    int32_t glyphIndex;
    int32_t xAdvance;
    int32_t yAdvance;
    int32_t xLeading;
    int32_t yLeading;
}GlyphInfo;

typedef struct tagGlyphIndexData
{
	int32_t glyphCount;
	int32_t fontId;
	GlyphInfo *glyphInfo;
}GlyphIndexData;
typedef struct tagTextItem
{
    uint16_t *string; /*input string*/
    int32_t startIndex;/*start index in the string for item*/
    int32_t itemLen; /*string length*/
    int32_t script; /*script associated to item*/
    int16_t itemWidth; /*string width present in the item*/
    GlyphIndexData glyphIndexData;/*This is updated while shaping the text*/
    struct tagTextItem *next;
}TextItem;

#define IS_CONTROL_CODE(x) (x==0x000A || x==0x000D)
/* beIN-IVP RightToLeft Markers (RLM) is encoded in DASH subs.
 * schima font engine as of yet doesn't support full bidi support
 * Untill such time replace such characters with space.
 * */
/* For SkyMexico junk characters are displayed due to control code characters 0x0016 -> Synchronous Idle (SYN)
 * and 0x000B -> Vertical Tab (VTAB) ,so ignoring these control chars for schima font engine.
 * */
#define IS_IGNORABLE_CONTROL_CODE(x) (x== 0x0016 || x==0x000B || x==0x00A0 || x==0X200E|| x==0X200F|| x==0X061C|| x==0X202A|| x==0X202D|| x==0X202B|| x==0X202E|| x==0X202C|| x==0X2066|| x==0X2067|| x==0X2068|| x==0X2069)

 int32_t Schima_DrawText(DavinciCanvas *canvas,uint16_t *string, int32_t x, int32_t y,int32_t *dirtyWidth,int32_t *dirtyHeight,int32_t *underlinePosition);
 int32_t Schima_DrawTextFitwidth(DavinciCanvas *canvas,uint16_t *string,uint16_t *suffix, int32_t x, int32_t y,int32_t fit_width,int32_t *dirtyWidth,int32_t *dirtyHeight,int32_t *underlinePosition);
 int32_t Schima_GetStringMetrics(DavinciFont *font,uint16_t *string,uint32_t textColor,uint32_t textBackColor,int32_t *resultWidth,int32_t *resultHeight);
 int32_t Schima_GetStringWidth(DavinciFont *font,uint16_t *string ,int32_t *resultWidth);
 void Schima_AllocScracthBuffer(uint32_t scratchSize);
 void Schima_ScratchDestroy(void);
#endif


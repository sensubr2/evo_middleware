/* PANORAMAFONT_USED */
/*
 * PANORAMA font Integration Layer
 *
 * This layer is implemented with intension
 * 1 > to give C program layer for CPP panorama APIs
 * 2 > to hide core data types inside panorama engine
 * 3 > to hide panorama datatypes inside core layer
 */

#ifndef _PANOFONTIF_H_
#define _PANOFONTIF_H_

#include "panormif.h"
#include "apigui32.h"


STATUS PANORAMA_RegisterFont(CORE_FONT *font);
STATUS PANORAMA_UnregisterFont(CORE_FONT *font);
int PANORAMA_RenderText ( /*const*/ UBYTE string[],
								const FONT_FORMAT *font,
								BITMAP *text_bitmap,USHORT fitWidth, UBYTE suffix[], GlyphMetrics *glyphMetrics);
int PANORAMA_RenderText_TrueColor (UBYTE string[],
                                                                const FONT_FORMAT_TRUECOLOUR *font,
                                                                BITMAP *text_bitmap,USHORT fitWidth, UBYTE suffix[], GlyphMetrics *glyphMetrics);
void PANORAMA_SetAntialiasingMode(ULONG core_mode);
void PANORAMA_MapFontToScript(UBYTE fontId,int scriptID);
int     PANORAMA_SetFontInfo (int font_id, ULONG lang_id, UBYTE char_set, USHORT fontSize,  UBYTE foreColor,
                                                    UBYTE backColor, UBYTE font_style, UBYTE justification, UBYTE line_spacing);
void PANORAMA_SetDefaultScriptFont(UBYTE fontId);
void PANORAMA_LoadFontEngine( void );
int PANORAMA_GetMaxAscent(int font_id, int fontSize);
int PANORAMA_GetMaxDescent(int font_id, int fontSize);
int PANORAMA_GetStringMetrics(UBYTE string[], const FONT_FORMAT *font, BITMAP *text_bitmap, USHORT fitWidth, UBYTE suffix[], GlyphMetrics *glyphMetrics);
int PANORAMA_GetStringMetrics_TrueColor(UBYTE string[], const FONT_FORMAT_TRUECOLOUR *font, BITMAP *text_bitmap, USHORT fitWidth, UBYTE suffix[], GlyphMetrics *glyphMetrics);
void PANORAMA_SetHinting(HINTING_MODE hintingMode);
void PANORAMA_ClearMapFontToScriptList(void);
int PANORAMA_GetScriptID(LANGUAGE_ID langID);
void PANORAMA_SetAutoKerning(void);
void PANORAMA_RegisterPreprocessedData(int fontId, void *preData);
int PANORAMA_GetKerning (int font_id, USHORT left, USHORT right);
int PANORAMA_RenderChar(USHORT unicodeChar, const FONT_FORMAT *font, BITMAP *text_bitmap, GlyphMetrics *glyphMetrics);
int PANORAMA_GetCharMetrics( USHORT unicodeChar, const FONT_FORMAT *font, BITMAP *text_bitmap, GlyphMetrics *glyphMetrics);
int PANORAMA_SetUnicodeRange(DavinciFontUnicodeRangeInfo unicodeRangeInfo);

#endif /* _PANOFONTIF_H_ */



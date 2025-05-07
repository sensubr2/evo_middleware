/* ***************************************************************************

      Q U I C K S I L V E R   ( c ) 2 0 0 3   N D S   L t d

  Project:            DaVinci III
  Component:        Internal Font Engine Interface
  CVS Module        newdavinci

  $Id: FontEngine.h,v 1.2 2004/12/15 12:33:18 steve Exp $

*************************************************************************** */

#ifndef __daVinciFM_FontEngine_h__
#define __daVinciFM_FontEngine_h__

/**
  * Font Engine interface
  */
typedef int32_t(*FONTENGINE_PROC_CAN_RENDER_FONT)(void *fontData, uint32_t fontDataLen);
typedef int32_t(*FONTENGINE_PROC_REGISTER_FONT)( uint16_t *fontName, uint16_t *fontFamily,
                                                 void *fontData, uint32_t fontDataLen,
                                                 int32_t isFlashFileData, FontTag *rTag,
                                                 GlyphEncoding *rEncoding, uint32_t *pointSize);
typedef int32_t(*FONTENGINE_PROC_UNREGISTER_FONT)( FontTag tag );
typedef int32_t(*FONTENGINE_PROC_PREPROCESS)(void *tag);
typedef int32_t(*FONTENGINE_PROC_GET_GLYPH)( FontTag tag, uint16_t character, FontFormatProperties *fontFormatProperties, ULONG textColor, ULONG textBackColor,
                                             Glyph *rGlyph);
typedef int32_t(*FONTENGINE_PROC_GET_STRING_GLYPH)( FontTag tag, uint16_t *string, FontFormatProperties *fontFormatProperties, uint32_t fitWidth,
							uint16_t *suffix, ULONG textColor, ULONG textBackColor, Glyph *rGlyph );
typedef int32_t(*FONTENGINE_PROC_RELEASE_GLYPH)( FontTag tag, Glyph *rGlyph );
typedef int32_t(*FONTENGINE_PROC_SHUTDOWN)(void);
typedef int32_t(*FONTENGINE_PROC_GET_STRING_METRICS)( FontTag tag, uint16_t *string,
                                                        FontFormatProperties *fontFormatProperties, ULONG textColor, ULONG textBackColor, Glyph *rGlyph );
typedef int32_t(*FONTENGINE_PROC_GET_FONT_METRICS)( FontTag tag, uint32_t pointSize, FontMetrics *fontMetrics);
typedef int32_t(*FONTENGINE_PROC_GET_KERNING)(FontTag tag, int16_t left, int16_t right);
typedef int32_t(*FONTENGINE_PROC_MAP_FONT_TO_SCRIPTS)(FontTag tag, DavinciFontScript* scriptList);
typedef int32_t(*FONTENGINE_PROC_CLEAR_FONT_SCRIPT_MAPS)(void);
typedef int32_t(*FONTENGINE_PROC_GET_SCRIPT_ID)(FontTag tag);
typedef int32_t(*FONTENGINE_PROC_GET_MAXASCENTDECENT)( FontTag tag, uint16_t pointSize, uint32_t *maxAscent , uint32_t *maxDecent );
typedef int32_t(*FONTENGINE_PROC_SET_FONTPROPERTIES)( FontTag tag, FontFormatProperties *fontFormatProperties );
typedef int32_t(*FONTENGINE_PROC_GET_GLYPHINDEXES)(FontTag tag,TextItemTag itemlist,int32_t pointsize);
typedef int32_t(*FONTENGINE_PROC_GET_FONTID)( FontTag tag,int32_t *fontId);
typedef int32_t(*FONTENGINE_PROC_SET_UNICODERANGE)(FontTag tag, DavinciFontUnicodeRangeInfo unicodeRangeInfo);



typedef struct tagDavinciFontEngineInterface
{
    FONTENGINE_PROC_CAN_RENDER_FONT pfCanRenderFont;
    FONTENGINE_PROC_REGISTER_FONT pfRegisterFont;
    FONTENGINE_PROC_UNREGISTER_FONT pfUnregisterFont;
    FONTENGINE_PROC_PREPROCESS pfPreprocess;
    FONTENGINE_PROC_GET_GLYPH pfGetGlyph;
    FONTENGINE_PROC_RELEASE_GLYPH pfReleaseGlyph;
    FONTENGINE_PROC_SHUTDOWN pfShutDown;
    FONTENGINE_PROC_GET_KERNING pfGetKerning;
    FONTENGINE_PROC_GET_STRING_GLYPH pfGetStringGlyph;
    FONTENGINE_PROC_GET_STRING_METRICS pfGetStringMetrics;
    FONTENGINE_PROC_GET_FONT_METRICS pfGetFontMetrics;
    FONTENGINE_PROC_MAP_FONT_TO_SCRIPTS pfMapFontToScripts;
    FONTENGINE_PROC_CLEAR_FONT_SCRIPT_MAPS pfClearFontScriptMaps;
    FONTENGINE_PROC_GET_SCRIPT_ID pfDefGetScriptID;
    FONTENGINE_PROC_GET_MAXASCENTDECENT pfGetMaxAscentAndDecent;  
    FONTENGINE_PROC_SET_FONTPROPERTIES pfSetFontProperties;
    FONTENGINE_PROC_GET_GLYPHINDEXES pfGetGlyphIndexes;
    FONTENGINE_PROC_GET_FONTID pfGetFontId;
    FONTENGINE_PROC_SET_UNICODERANGE pfSetUnicodeRangeFont;
} DavinciFontEngineInterface;

typedef struct
{
    TAG fontTag;
    ULONG textColor;
    ULONG textBackColor;
    UBYTE render_mode;
}FONT_PREPROCESSING_DATA;
typedef int32_t(*FONTENGINE_PROC_INITIALISE)(    FontManagerMemoryInterface *memoryInterface,
                                                DavinciFontEngineInterface *fontEngineInterface);

/* ************************************************************************ */

#endif /* __daVinciFM_FontEngine_h__ */



/* ***************************************************************************
File Name  :      harfbuzzfontengine.c
Description:      HarfBuzz font engine support for daVinci
Component  :      Graphics
Date       :      21 Febraury 2012

****************************************************************************/

#include "ft2build.h"
#include FT_FREETYPE_H
#include FT_GLYPH_H
#include FT_IMAGE_H
#include FT_TYPES_H
#include FT_STROKER_H
#include FT_SYNTHESIS_H
#include FT_TRUETYPE_TABLES_H

#include "type.h"
#include "davinciapi.h"

#include "apitype.h"
#include "apigui.h"

#include "davinciconfig.h"
#include "davincifm.h"
#include "davinciheap.h"
#include "fontengine.h"
#include "corefont.h"
#include "hb-ft.h"
#include "schimatextlayoutengine.h"
#include "harfbuzzfontengine.h"
#ifdef SCHIMA_ENABLE_CACHE_SHAPE_ITEM
#include "shapeCache.h"
#endif
#include <string.h>
#include <stdlib.h>

#define FT_LOAD_FLAGS (FT_LOAD_NO_HINTING | FT_LOAD_RENDER)
#define SCHIMA_SCRATCH_SIZE (30*1024)

#define CHAR_XLEADING_MIN -5

static SchimaFont  schimaFont[GRAPHICS_MAX_NUMBER_OF_SCALABLE_FONTS];
static FT_Library  f_library;
static hb_buffer_t *buffer;

static int8_t scriptFontArray[DV3_MAX_LANG_SUPPORT] = {0x7F};

static void updateDV3ScriptFontMapArray(int languageId,int fontId);
static int32_t harfBuzz_mapFontToScripts(FontTag tag,DavinciFontScript* scriptList);
static int32_t harfBuzz_canRenderFont( void *fontData, uint32_t fontDataLen);
static int32_t harfBuzz_registerFont( uint16_t *fontName, uint16_t *fontFamily,
									void *fontData, uint32_t fontDataLen,
									int32_t isFlashFileData, FontTag *rTag,
									GlyphEncoding *rEncoding, uint32_t *pointSize );     
static int32_t harfBuzz_getGlyph( FontTag tag, uint16_t character, FontFormatProperties *fontFormatProperties,
								ULONG textColor, ULONG textBackColor,
								Glyph *rGlyph );         
static int32_t harfBuzz_shutDown( void );
static int32_t harfBuzz_releaseGlyph( FontTag tag, Glyph *rGlyph );
static int32_t harfBuzz_unRegisterFont( FontTag tag );

static int32_t harfBuzz_getGlyphIndexes(FontTag tag,TextItemTag item,int32_t pointsize);

static int32_t harfBuzz_getScriptID(FontTag tag);
static int32_t  harfBuzz_getfontId(FontTag tag,int *fontID);
static int32_t harfBuzz_clearFontScriptMaps(void);
static int32_t shapeitem(FT_Face face,hb_font_t *hbFont, hb_script_t script, uint16_t *str,int32_t strLen,hb_direction_t direction,GlyphInfo **outGlyphInfo,int32_t *outGlyphCount);
static int32_t harfBuzz_getFontMetrics(FontTag tag, uint32_t pointSize, FontMetrics *fontMetrics);
static int32_t harfBuzz_getKerning(FontTag tag, int16_t left, int16_t right);


int32_t schimaComplexScript_initialise(FontManagerMemoryInterface *memoryInterface,
							DavinciFontEngineInterface *fontEngineInterface)
{
    int32_t errCode = ERR_DAVINCI_FAILED;
  
    fontEngineInterface->pfCanRenderFont = harfBuzz_canRenderFont;
    fontEngineInterface->pfRegisterFont = harfBuzz_registerFont;
    fontEngineInterface->pfShutDown = harfBuzz_shutDown;
    fontEngineInterface->pfGetGlyph = harfBuzz_getGlyph;
    fontEngineInterface->pfReleaseGlyph = harfBuzz_releaseGlyph;
    fontEngineInterface->pfGetKerning = harfBuzz_getKerning;
    fontEngineInterface->pfUnregisterFont = harfBuzz_unRegisterFont;
    fontEngineInterface->pfGetStringGlyph = NULL;
    fontEngineInterface->pfGetStringMetrics = NULL;
    fontEngineInterface->pfGetFontMetrics = harfBuzz_getFontMetrics;
    fontEngineInterface->pfMapFontToScripts = harfBuzz_mapFontToScripts;
    fontEngineInterface->pfClearFontScriptMaps = harfBuzz_clearFontScriptMaps;
    fontEngineInterface->pfDefGetScriptID = harfBuzz_getScriptID;
    fontEngineInterface->pfPreprocess = NULL;
    fontEngineInterface->pfSetFontProperties  = NULL;
    fontEngineInterface->pfGetGlyphIndexes = harfBuzz_getGlyphIndexes;
    fontEngineInterface->pfGetFontId = harfBuzz_getfontId;
    errCode = FT_Init_FreeType( &f_library );	/*Initialize a new FreeType library object. The set of modules that are registered by this function is determined at build time*/
    buffer =  hb_buffer_create ();
    /*This memory is used to create item linked list*/
    Schima_AllocScracthBuffer(SCHIMA_SCRATCH_SIZE);
    DBG((CVR_API, MOD_FON, "<< schimaComplexScript_initialise errCode=%d\n",errCode));
    return errCode ;
}

static hb_script_t ConvertCoreLangaugeIdToHarfBuzzScript( ULONG core_lang_id )
{
	hb_script_t script_id = HB_SCRIPT_UNKNOWN;

	switch(core_lang_id)
	{
		case ASSAMESE:
			script_id = HB_SCRIPT_BENGALI;
			break;
		case BENGALI:
			script_id = HB_SCRIPT_BENGALI;
			break;
		case MANIPURI:
			script_id = HB_SCRIPT_BENGALI;
			break;
		case HINDI:
			script_id = HB_SCRIPT_DEVANAGARI;
			break;
		case KASHMIRI:
			script_id = HB_SCRIPT_DEVANAGARI;
			break;
		case KONKANI:
			script_id = HB_SCRIPT_DEVANAGARI;
			break;
		case MARATHI:
			script_id = HB_SCRIPT_DEVANAGARI;
			break;
		case NEPALI:
			script_id = HB_SCRIPT_DEVANAGARI;
			break;
		case SANSKRIT:
			script_id = HB_SCRIPT_DEVANAGARI;
			break;
		case SINDHI:
			script_id = HB_SCRIPT_DEVANAGARI;
			break;
		case GUJARATI:
			script_id = HB_SCRIPT_GUJARATI;
			break;
		case GURMUKHI:
			script_id = HB_SCRIPT_GURMUKHI;
			break;
		case KANNADA:
			script_id = HB_SCRIPT_KANNADA;
			break;
		case MALAYALAM_OLD:
			script_id = HB_SCRIPT_MALAYALAM;
			break;
		case MALAYALAM_NEW:
			script_id = HB_SCRIPT_MALAYALAM;
			break;
		case ORIYA:
			script_id = HB_SCRIPT_ORIYA;
			break;
		case TAMIL:
			script_id = HB_SCRIPT_TAMIL;
			break;
		case TELUGU:
			script_id = HB_SCRIPT_TELUGU;
			break;
		case ARABIC:
			script_id = HB_SCRIPT_ARABIC;
			break;
		case ENGLISH:
			script_id = HB_SCRIPT_LATIN;
			break;
		case HEBREW:
			script_id = HB_SCRIPT_HEBREW;
			break;
		case RUSSIAN:
			script_id = HB_SCRIPT_CYRILLIC;
			break;
            
		case CHINESE:
			script_id = HB_SCRIPT_HAN;
			break;
 		default:
			script_id = HB_SCRIPT_UNKNOWN;
			break;
	}

	return script_id;
}

static int32_t convertHarfbuzzScriptToDv3Script(int32_t script)
{
	int32_t dv3Script=0;
	switch(script)
	{
        case HB_SCRIPT_TELUGU:
            dv3Script = DV3_TELUGU;
            break;
        case HB_SCRIPT_TAMIL:
            dv3Script = DV3_TAMIL;
            break;
        case HB_SCRIPT_DEVANAGARI:
            dv3Script = DV3_DEVANAGIRI;
            break;
        case HB_SCRIPT_ARABIC:
            dv3Script = DV3_ARABIC;
            break;
        case HB_SCRIPT_HEBREW:
            dv3Script = DV3_HEBREW;
            break;
        case HB_SCRIPT_BENGALI:
        	dv3Script = DV3_BENGALI;
        	break;
        case HB_SCRIPT_GUJARATI:
        	dv3Script = DV3_GUJARATHI;
        	break;
        case HB_SCRIPT_GURMUKHI:
        	dv3Script = DV3_GURMUKHI;
        	break;
        case HB_SCRIPT_KANNADA:
        	dv3Script = DV3_KANNADA;
        	break;
        case HB_SCRIPT_MALAYALAM:
        	dv3Script = DV3_MALAYALAM;
        	break;
        case HB_SCRIPT_HAN:
        	dv3Script = DV3_CHINESE;
        	break;
        default:
            dv3Script = DV3_ENGLISH;
            break;
	}
	return dv3Script;
}
static int32_t harfBuzz_getScriptID(FontTag tag)
{
    schimafont_data *sfd = (schimafont_data *) tag;
    SCHIMA_FONT *schima_font = sfd->font;  
    return ConvertCoreLangaugeIdToHarfBuzzScript(schima_font->language_id);
}

static int32_t harfBuzz_mapFontToScripts(FontTag tag,DavinciFontScript* scriptList)
{
    schimafont_data *sfd = (schimafont_data *) tag;
    SCHIMA_FONT *schima_font = sfd->font;
    int32_t *scripIDList = scriptList->scriptIDList;
    uint32_t listSize = scriptList->listSize;
    while(listSize)
    {
        updateDV3ScriptFontMapArray(scripIDList[listSize-1],schima_font->font_id);
        DBG((CVR_FRQ, MOD_FON, "harfBuzz_mapFontToScripts scriptid=%d  fontid=%d \n",scripIDList[listSize-1],schima_font->font_id));
        --listSize;
    }
    return ERR_DAVINCI_OK;
}
hb_direction_t getDirectionFromScript(int32_t script)
{
	if(script == HB_SCRIPT_HEBREW || script == HB_SCRIPT_ARABIC)
	{
		return HB_DIRECTION_RTL;
	}
	else
	{
		return HB_DIRECTION_LTR;
	}
}

static int32_t  harfBuzz_getfontId(FontTag tag,int *fontID)
{
   schimafont_data *sfd = (schimafont_data *) tag;
   SCHIMA_FONT *schima_font = sfd->font;
    *fontID = schima_font->font_id;
    DBG((CVR_FRQ, MOD_FON, "harfBuzz_getfontId  fontid=%d \n",*fontID));
    return ERR_DAVINCI_OK;
}
int32_t getFontIDForScript(FontTag tag,int32_t scriptID)
{
    int32_t dv3Script = 0,defScriptId=0;
    schimafont_data *sfd = (schimafont_data *) tag;
    SCHIMA_FONT *schima_font = sfd->font;
    int32_t fontID = 0;
    defScriptId = ConvertCoreLangaugeIdToHarfBuzzScript(schima_font->language_id );
    updateDV3ScriptFontMapArray(defScriptId,schima_font->font_id);
    dv3Script=convertHarfbuzzScriptToDv3Script(scriptID);
    /*if we don't find the font for the current script, use the font which is set by Application.*/
    if(scriptFontArray[dv3Script] == 0x7F)
    {
        fontID = schima_font->font_id;
    }
    else
    {
        fontID = scriptFontArray[dv3Script];
    }
    return fontID;

}

int32_t harfBuzz_getGlyphIndexes(FontTag tag,TextItemTag inItem,int32_t pointsize)
{
    uint16_t *subString = NULL;
    hb_direction_t direction=HB_DIRECTION_LTR;
    hb_font_t *hbFont = NULL;
	FT_Face face = 0;
    int32_t ret = ERR_DAVINCI_OK;
    TextItem *item = (TextItem *)inItem;
    GlyphIndexData *outGlyphdata = NULL;

    if(item == NULL)
    {
        ret = ERR_DAVINCI_BADPARAM;
        DBG((CVR_ERR, MOD_FON, "item is null "));
        return ret;
    }
    outGlyphdata = &(item->glyphIndexData);

    outGlyphdata->fontId = getFontIDForScript(tag,item->script);
    hbFont = schimaFont[outGlyphdata->fontId].hbFont;
	face = schimaFont[outGlyphdata->fontId].face;
    direction = getDirectionFromScript(item->script);
    subString = item->string;
    subString = (subString+item->startIndex);
    ret |= FT_Set_Char_Size(face,    /* handle to face object           */
    		                0,       /* char_width in 1/64th of points  */
    							  pointsize *64,   /* char_height in 1/64th of points */
    							  72,     /* horizontal device resolution    */
    							  72 );   /* vertical device resolution      */
            
    /*do shaping for complex scripts*/
    if((item->script != HB_SCRIPT_LATIN) && (item->script != HB_SCRIPT_HAN))
    {
        if(item->itemLen !=0)
        {
#ifdef SCHIMA_ENABLE_CACHE_SHAPE_ITEM
            if(Schima_FindItemInShapeCache(pointsize,item)!= ERR_DAVINCI_OK)
            {
                ret = shapeitem(face, hbFont,item->script, subString,item->itemLen,direction,&outGlyphdata->glyphInfo,&outGlyphdata->glyphCount); 
                Schima_AddToShapeCache(item,pointsize);
            }
#else
             ret = shapeitem(face, hbFont,item->script, subString,item->itemLen,direction,&outGlyphdata->glyphInfo,&outGlyphdata->glyphCount); 
#endif
        }
        if(ret != ERR_DAVINCI_OK)
        {
            DBG((CVR_ERR, MOD_FON, "shapeitem failed  ret=%d ",ret));
            return ret;
        }
        
    }
    else
    {
        int32_t index = 0;
        outGlyphdata->glyphCount = item->itemLen;
        if(outGlyphdata->glyphInfo != NULL)
        {
            for(; index < item->itemLen; index++)
            {
                outGlyphdata->glyphInfo[index].glyphIndex = FT_Get_Char_Index( face, subString[index]);
                outGlyphdata->glyphInfo[index].glyph = NULL;
            }	
        }
        else
        {
            ret = ERR_DAVINCI_NOMEM;
            DBG((CVR_ERR, MOD_FON, "outGlyphdata->glyphInfo allocation failed  ret=%d ",ret));
        }
    }

    return ret;
}

static int32_t shapeitem(FT_Face face,hb_font_t *hbFont, hb_script_t script, uint16_t *str,int32_t strLen,hb_direction_t direction,GlyphInfo **outGlyphInfo,int32_t *outGlyphCount)
{
    int32_t len=0;
    hb_glyph_info_t *glyphs;
    hb_glyph_position_t *positions;
    int32_t index = 0,ret = ERR_DAVINCI_OK;

    hb_buffer_set_direction (buffer, direction);
    hb_buffer_set_script(buffer, script);
    hb_buffer_add_utf16(buffer, str, strLen, 0, strLen);
    hb_font_set_scale (hbFont,
        ((uint64_t) face->size->metrics.x_scale * (uint64_t) face->units_per_EM) >> 16,
        ((uint64_t) face->size->metrics.y_scale * (uint64_t) face->units_per_EM) >> 16);
    hb_font_set_ppem (hbFont,
        face->size->metrics.x_ppem,
        face->size->metrics.y_ppem);
    hb_shape (hbFont, buffer, NULL, 0);

    len = hb_buffer_get_length (buffer);
    glyphs = hb_buffer_get_glyph_infos (buffer, NULL);
    positions = hb_buffer_get_glyph_positions (buffer, NULL);
    if((strLen+3) < len)
    {
        /*ToDo:need to check this case*/
        /*some single unicode can split in to two unicodes depends on the context. so allocating extra 5 text items memory*/
        DBG((CVR_ERR, MOD_FON, "glyph indexes are morethan the string length len=%d strLen=%d",len,strLen));
        len = strLen+3;
    }
    *outGlyphCount = len;
    if(*outGlyphInfo != NULL)
    {
        for(; index<len; index++)
        {
            DBG((CVR_FRQ, MOD_FON, "shapeitem: glyphindex=%d xadvance=%d ",glyphs[index].codepoint,(positions[index].x_advance/64)));
            (*outGlyphInfo)[index].glyphIndex = glyphs[index].codepoint;
            (*outGlyphInfo)[index].xAdvance = (positions[index].x_advance/64);
            (*outGlyphInfo)[index].yAdvance = (positions[index].y_advance/64);
            (*outGlyphInfo)[index].xLeading = (positions[index].x_offset/64);
            (*outGlyphInfo)[index].yLeading = (positions[index].y_offset/64);
            (*outGlyphInfo)[index].glyph = NULL;
        }
    }
    else
    {
        ret = ERR_DAVINCI_NOMEM;
        DBG((CVR_ERR, MOD_FON, "GlyphInfo allocation failed  ret=%d ",ret));
    }
    hb_buffer_clear_contents(buffer);
    return ret;
}

static int32_t harfBuzz_canRenderFont( void *fontData, uint32_t fontDataLen)
{
    int32_t ret = ERR_DAVINCI_FAILED;
    if (fontDataLen == sizeof(schimafont_data))
    {
         schimafont_data *sfd = (schimafont_data *)fontData;
   
         if ((memcmp(sfd->magic, SCHIMA_MAGIC, sizeof(sfd->magic)) == 0) && (sfd->fonttype == TYPE_SCHIMA_COMPLEX_FONT))
         {
         
             ret = ERR_DAVINCI_OK;
         }
    }
    return ret;
}

void updateDV3ScriptFontMapArray(int32_t scriptID,int32_t fontId)
{
	switch(scriptID)
	{
		case HB_SCRIPT_LATIN:
			scriptFontArray[DV3_ENGLISH]=fontId;
			break;
		case HB_SCRIPT_TAMIL:
			scriptFontArray[DV3_TAMIL]=fontId;
			break;
		case HB_SCRIPT_DEVANAGARI:
			scriptFontArray[DV3_DEVANAGIRI]=fontId;
			break;
		case HB_SCRIPT_TELUGU:
			scriptFontArray[DV3_TELUGU]=fontId;
			break;
		case HB_SCRIPT_ARABIC:
			scriptFontArray[DV3_ARABIC]=fontId;
			break;
		case HB_SCRIPT_HEBREW:
			scriptFontArray[DV3_HEBREW]=fontId;
			break;
			case HB_SCRIPT_BENGALI:
			scriptFontArray[DV3_BENGALI]=fontId;
			break;
		case HB_SCRIPT_GUJARATI:
			scriptFontArray[DV3_GUJARATHI]=fontId;
			break;
		case HB_SCRIPT_GURMUKHI:
			scriptFontArray[DV3_GURMUKHI]=fontId;
			break;
		case HB_SCRIPT_KANNADA:
			scriptFontArray[DV3_KANNADA]=fontId;
			break;
		case HB_SCRIPT_MALAYALAM:
			scriptFontArray[DV3_MALAYALAM]=fontId;
			break;
		case HB_SCRIPT_HAN:
			scriptFontArray[DV3_CHINESE]=fontId;
			break;
		default:
			scriptFontArray[DV3_ENGLISH]=fontId;
			break;

	}
}
static int32_t harfBuzz_registerFont( uint16_t *fontName, uint16_t *fontFamily,
									void *fontData, uint32_t fontDataLen,
									int32_t isFlashFileData, FontTag *rTag,
									GlyphEncoding *rEncoding, uint32_t *pointSize )
{
    int32_t errCode = ERR_DAVINCI_OK,defScriptId = 0;
    static int32_t fontId =0;
    schimafont_data *sfd = (schimafont_data *)fontData;
    SCHIMA_FONT *schima_font = sfd->font;
    DBG((CVR_API, MOD_FON, "Entering harfBuzz_registerFont function\n"));
    schima_font->font_id = fontId;
    errCode = FT_New_Memory_Face(f_library,(FT_Byte*)schima_font->font,schima_font->font_size, 0, &schimaFont[fontId].face);	/*To open a face from a font which has been loaded into memory*/

    schimaFont[fontId].hbFont = hb_ft_font_create (schimaFont[fontId].face,NULL);
    defScriptId = ConvertCoreLangaugeIdToHarfBuzzScript(schima_font->language_id );
    /*prepare the font script map list.*/
    updateDV3ScriptFontMapArray(defScriptId,schima_font->font_id);
    fontId++;
    *rTag = (FontTag)sfd;
    *rEncoding = GLYPH_WEIGHT_8;
    *pointSize = 0;
    if(errCode)
    {
        DBG((CVR_ERR, MOD_FON, " FreeType Engine Failed to open font face, error code-%d\n", errCode));
    }
    DBG((CVR_API, MOD_FON, "Exiting harfBuzz_registerFont function\n"));
    return errCode;

}

static int32_t getTrueColorGlyph(Glyph *rGlyph, Glyph *borderedGlyph, FontFormatProperties *fontFormatProperties, uint32_t textColor, uint32_t textBackColor)
{
    int32_t errCode = ERR_DAVINCI_OK;
    uint32_t borderColor = fontFormatProperties->edgeEffect.boarderColor1;
    int32_t dX = 0;
    int32_t dY = 0;
    register uint32_t *baseARGB_border = NULL;
    register uint32_t *ptr32 = NULL;
    register int32_t x;
    register int32_t y;

    register uint32_t bufCol;
    int32_t height, width;

    register int32_t normalGlyphWidth, widerGlyphWidth, normalGlyphHeight, widerGlyphHeight, rowBytesNormalGlyph;
    register uint8_t *baseGrey = NULL;
    register uint32_t result, alpha;
    uint32_t R = (textColor >> 16) & 0xFF;
    uint32_t G = (textColor >> 8) & 0xFF;
    uint32_t B = textColor & 0xFF;

    normalGlyphHeight         = rGlyph->pixelHeight;
    normalGlyphWidth          = rGlyph->pixelWidth;
    rowBytesNormalGlyph       = rGlyph->bytesPerScanline;

    widerGlyphWidth = borderedGlyph->pixelWidth;
    widerGlyphHeight = borderedGlyph->pixelHeight;

#if 0
    dX = (widerGlyphWidth - normalGlyphWidth)/2;
    dY = (widerGlyphHeight - normalGlyphHeight)/2;

    if((widerGlyphHeight - normalGlyphHeight) > (2 * fontFormatProperties->edgeEffect.boarderThickness_x))
    {
        /* Height of some bordered Glyphs are more than (2 * fontFormatProperties->edgeEffect.boarderThickness_x).
        Eg: Assume that height of normal Glyph is 29, with border thickness 1, generally the new height will be 29+2=31.
        but for certail characters we are observing the height as 32. In such cases, dY should be increamented by 1 for
        perfect blending of normal Glyph to the wider Glyph.  */
        dY = dY +1;
    }
#endif
    dX = rGlyph->xLeading - borderedGlyph->xLeading;
    dY = borderedGlyph->yAscent - rGlyph->yAscent;
    if(dX < 0)
    {
        dX = fontFormatProperties->edgeEffect.boarderThickness_x;
    }
    if(dY < 0)
    {
        dY = fontFormatProperties->edgeEffect.boarderThickness_x;
    }

    baseARGB_border = (uint32_t *)borderedGlyph->bitmapData;

    if(NULL != baseARGB_border)
    {
        /* APPLYING/BLENDING TEXT COLOR TO THE WIDER GLYPH */
        baseGrey = (uint8_t *)rGlyph->bitmapData;
        ptr32   = &baseARGB_border[(0 + dY) * widerGlyphWidth + 0 + dX ];

        for ( y =  0; ((y < normalGlyphHeight) && (y < widerGlyphHeight)); y++ )
        {
            for ( x = 0; ((x < normalGlyphWidth) && (x < widerGlyphWidth)); x++ )
            {
                alpha = baseGrey[x];
                if ( alpha != 0 )
                {
                    uint8_t new_alpha, newR,newG,newB;

                    result  = *ptr32;
                    new_alpha = ((result >> 24) & 0xFF);
                    newR = ((result >> 16) & 0xFF);
                    newG = ((result >> 8) & 0xFF);
                    newB = result & 0xFF;

                    newR = newR + ((alpha* (R - newR))/255);
                    newG = newG + ((alpha* (G - newG))/255);
                    newB = newB + ((alpha* (B - newB))/255);

                    if((new_alpha + alpha) > 255)
                    {
                        new_alpha = 255;
                    }
                    else
                    {
                        new_alpha = new_alpha + alpha;
                    }
                    result = (new_alpha << 24) | (newR << 16) | (newG << 8) | (newB);
                    *ptr32 = result;
                }
                ptr32++;

            }
            baseGrey += rowBytesNormalGlyph;
            ptr32 += widerGlyphWidth - normalGlyphWidth;
        }
        /* END: APPLYING/BLENDING TEXT COLOR TO THE WIDER GLYPH */
    }

    return errCode;
}

static int32_t createBorderedGlyph(FT_Face face, uint16_t character,  Glyph *rGlyph, FontFormatProperties *fontFormatProperties, uint32_t textColor, uint32_t textBackColor)
{
    int32_t errCode = ERR_DAVINCI_OK;
    FT_Glyph glyph;
    FT_Stroker stroker;
    FT_BitmapGlyph bitmapGlyph;
    uint32_t borderColor = fontFormatProperties->edgeEffect.boarderColor1;
    register int32_t N;
    register uint32_t *baseARGB = NULL;
    register int32_t finalHeight, finalRowBytes;
    register uint32_t result;
    Glyph BorderedGlyph = {0};
    int i = 0;

    rGlyph->bitmapData          =   NULL;
    rGlyph->pixelWidth = 0;
    rGlyph->pixelHeight = 0;
    rGlyph->bytesPerScanline = 0;
    rGlyph->encoding = 0;

    errCode |= FT_Load_Glyph(face,(FT_UInt) character, (FT_LOAD_NO_HINTING | FT_LOAD_NO_BITMAP));
    if(errCode)
    {
        DBG((CVR_ERR, MOD_FON, " <<createBorderedGlyph>> FreeType Engine Failed in FT_Load_Glyph(): error code-%d\n", errCode));
        return ERR_DAVINCI_FAILED;
    }

    errCode = FT_Stroker_New(f_library, &stroker);
    if(errCode)
    {
        DBG((CVR_ERR, MOD_FON, " <<createBorderedGlyph>> FreeType Engine Failed in FT_Stroker_New(): error code-%d\n", errCode));
        return ERR_DAVINCI_FAILED;
    }

    FT_Stroker_Set(stroker, fontFormatProperties->edgeEffect.boarderThickness_x * 64, FT_STROKER_LINECAP_ROUND, FT_STROKER_LINEJOIN_ROUND, 0);

    errCode = FT_Get_Glyph(face->glyph, &glyph);
    if(errCode == 0)
    {
        errCode = FT_Glyph_StrokeBorder(&glyph, stroker, FALSE, TRUE);//Outside border
        if(errCode)
        {
            DBG((CVR_ERR, MOD_FON, "<<createBorderedGlyph>> FT_Glyph_StrokeBorder() failed: error code-%d\n", errCode));
            return ERR_DAVINCI_FAILED;
        }

        errCode = FT_Glyph_To_Bitmap(&glyph, FT_RENDER_MODE_NORMAL, 0, TRUE);
        if(errCode)
        {
            DBG((CVR_ERR, MOD_FON, "<<createBorderedGlyph>> FT_Glyph_To_Bitmap() failed: error code-%d\n", errCode));
            return ERR_DAVINCI_FAILED;
        }

        bitmapGlyph = (FT_BitmapGlyph)(glyph);

        BorderedGlyph.yLeading            =    0;
        BorderedGlyph.yTrailing           =    ((face->size->metrics.height) >> 6)- (bitmapGlyph->top) +((bitmapGlyph->bitmap.rows) - (bitmapGlyph->top));
        BorderedGlyph.yAscent             =    bitmapGlyph->top;
        BorderedGlyph.yDescent            =    (((bitmapGlyph->bitmap.rows)) - BorderedGlyph.yAscent);
        BorderedGlyph.xLeading            =    bitmapGlyph->left;
        BorderedGlyph.xAdvance            =    ((face->glyph->metrics.horiAdvance >> 6) + (fontFormatProperties->edgeEffect.boarderThickness_x * 2));
        BorderedGlyph.pixelWidth          =    bitmapGlyph->bitmap.width;
        BorderedGlyph.pixelHeight         =    bitmapGlyph->bitmap.rows;
        BorderedGlyph.bytesPerScanline    =    bitmapGlyph->bitmap.pitch;
        BorderedGlyph.bitmapData          =   (uint8_t *)(bitmapGlyph->bitmap.buffer);

        finalRowBytes = BorderedGlyph.bytesPerScanline;
        finalHeight = BorderedGlyph.pixelHeight;

        N = finalRowBytes * finalHeight;

        if ( N != 0 )
        {
            /* Allocate Memory for bordered Glyph */
            baseARGB = (uint32_t *) malloc(N * sizeof( uint32_t));
            if(NULL != baseARGB)
            {
                for ( i = 0; i < N; i++ ) {
                    baseARGB[i] = 0;
                }

                /* APPLY BORDER COLOR TO WIDER GLYPH */
                {
                    uint8_t r=0, g=0, b=0, alphaModified = 0, rModified = 0, gModified = 0, bModified = 0;
                    register int32_t i = 0;
                    register uint8_t orig_alpha = 0;
                    orig_alpha = borderColor >> 24;
                    r = borderColor >> 16; /* Auto ending is used */
                    g = borderColor >> 8;
                    b = borderColor;
                    for (i = 0; i< (int32_t)N; i++)
                    {
                        alphaModified = ((orig_alpha * BorderedGlyph.bitmapData[i]) / 255) ;
                        if(orig_alpha)
                        {
                            rModified = ((r * alphaModified) / orig_alpha);
                            gModified = (( g * alphaModified) / orig_alpha);
                            bModified = ((b * alphaModified) / orig_alpha);
                        }
                        baseARGB[i] = (alphaModified << 24) | (rModified << 16) | (gModified << 8) | (bModified);
                    }
                }
                /* END: APPLY BORDER COLOR TO WIDER GLYPH */

                BorderedGlyph.bitmapData = (uint8_t *)baseARGB;
            }
            else
            {
                DBG((CVR_ERR, MOD_FON, "<<createBorderedGlyph>> ERROR!!!  NO MEM for baseARGB !!!!!\n"));

                FT_Stroker_Done(stroker);
                FT_Done_Glyph(glyph);

                return ERR_DAVINCI_FAILED;
            }

        }
        else
        {
            /* For space char Gyph size will be zero. */
             DBG((CVR_API, MOD_FON, "<< createBorderedGlyph>> : Glyph size is 0 \n"));
        }

        FT_Stroker_Done(stroker);
        FT_Done_Glyph(glyph);

        /* Get the normal Glyph */
        errCode = FT_Load_Glyph(face,(FT_UInt) character, FT_LOAD_FLAGS);
        if(errCode)
        {
            DBG((CVR_ERR, MOD_FON, "<<createBorderedGlyph>> FT_Load_Glyph() failed: error code-%d\n", errCode));
            return ERR_DAVINCI_FAILED;
        }

        rGlyph->yLeading            =    0;
        rGlyph->yTrailing           =    ((face->size->metrics.height) >> 6)- (face->glyph->bitmap_top) +((face->glyph->bitmap.rows) - (face->glyph->bitmap_top));
        rGlyph->yAscent             =    (face->glyph->bitmap_top);
        rGlyph->yDescent            =    (((face->glyph->bitmap.rows)) - rGlyph->yAscent);
        rGlyph->xLeading            =   face->glyph->bitmap_left;
        rGlyph->xAdvance            =    (face->glyph->metrics.horiAdvance >> 6);
        rGlyph->pixelWidth          =    face->glyph->bitmap.width;
        rGlyph->pixelHeight         =    face->glyph->bitmap.rows;
        rGlyph->bytesPerScanline    =    face->glyph->bitmap.pitch;
        rGlyph->bitmapData          =   (uint8_t *)(face->glyph->bitmap.buffer);

        /* Now blend the normal Glyph into Wider Glyph */
        if(N > 0)
        {
            getTrueColorGlyph(rGlyph, &BorderedGlyph, fontFormatProperties, (uint32_t)textColor, (uint32_t) textBackColor);
        }

        rGlyph->character           =    character;
        rGlyph->style               =    fontFormatProperties->style;
        rGlyph->pointSize           =    fontFormatProperties->pointSize;
        rGlyph->textColor = (uint32_t)textColor;
        rGlyph->textBackColor = (uint32_t)textBackColor;

        rGlyph->encoding = GLYPH_WEIGHT_32;
        rGlyph->edgeEffect.type     = fontFormatProperties->edgeEffect.type;
        rGlyph->edgeEffect.boarderColor1         =    fontFormatProperties->edgeEffect.boarderColor1;
        rGlyph->edgeEffect.boarderColor2         =    fontFormatProperties->edgeEffect.boarderColor2;
        rGlyph->edgeEffect.boarderThickness_x         =    fontFormatProperties->edgeEffect.boarderThickness_x;
        rGlyph->edgeEffect.boarderThickness_y         =    fontFormatProperties->edgeEffect.boarderThickness_y;

        rGlyph->yTrailing           =    BorderedGlyph.yTrailing;
        rGlyph->yDescent            =    BorderedGlyph.yDescent;

        /* Note: For characters other than MATHRAS, outlined Glyph's metrics should be as below:
        final yAscent should be same as that of BorderedGlyph.yAscent
        xAdvance should be rGlyph->xAdvance + (BorderedGlyph.pixelWidth - rGlyph->pixelWidth) except for space char. For space char, it should be BorderedGlyph.xAdvance
        xLeading should be same as that of the normal characters xLeading.
        */
        if(rGlyph->xLeading < CHAR_XLEADING_MIN) //MATRA CHAR
        {
            int xLeadingDiff = BorderedGlyph.xLeading - rGlyph->xLeading;
            rGlyph->xLeading = BorderedGlyph.xLeading + xLeadingDiff;//making xLeading value of MATRA char more towards -ve

            /* Keep the xAdvance of mathras same as that of Normal Glyph since adjustment is done for xLeading */
            rGlyph->yAscent =  BorderedGlyph.yAscent + ((BorderedGlyph.yAscent - rGlyph->yAscent) * 2);

            DBG((CVR_API, MOD_FON, "<< createBorderedGlyph>> : FOUND A MATRA : xLeadingDiff = %d, Final xLeading = %d, yAscent = %d \n", xLeadingDiff, rGlyph->xLeading, rGlyph->yAscent));
        }
        else
        {
            /* NOt a MATHRA CHAR, No xLeading adjustment is needed. let rGlyph->xLeading be the same as that of the normal Glyph. */

            rGlyph->yAscent             =    BorderedGlyph.yAscent;

            if((rGlyph->pixelWidth > 0) && (BorderedGlyph.pixelWidth > 0))
            {
                rGlyph->xAdvance            =    rGlyph->xAdvance + (BorderedGlyph.pixelWidth - rGlyph->pixelWidth) - 1 ;
            }
            else
            {
                rGlyph->xAdvance            =    BorderedGlyph.xAdvance;
            }
        }

        rGlyph->pixelWidth          =    BorderedGlyph.pixelWidth;
        rGlyph->pixelHeight         =    BorderedGlyph.pixelHeight;
        rGlyph->bytesPerScanline    =    BorderedGlyph.bytesPerScanline;
        if(N > 0)
        {
            rGlyph->bitmapData          =   (uint8_t *)baseARGB;
        }
        else
        {
            rGlyph->bitmapData          =   NULL;
        }
    }
    else
    {
        DBG((CVR_ERR, MOD_FON, "<<createBorderedGlyph>> FT_Get_Glyph() failed: error code-%d\n", errCode));
    }

    return errCode;
}

static int32_t harfBuzz_getGlyph( FontTag tag, uint16_t character, FontFormatProperties *fontFormatProperties,
                                ULONG textColor, ULONG textBackColor,
                                Glyph *rGlyph )
{
    int32_t errCode = ERR_DAVINCI_OK; 	
    int32_t defScriptId=0;
    schimafont_data *sfd = (schimafont_data *)tag;
    FT_Face     face = 0;
    SCHIMA_FONT *schima_font = sfd->font;

    defScriptId = ConvertCoreLangaugeIdToHarfBuzzScript( schima_font->language_id );
    updateDV3ScriptFontMapArray(defScriptId,schima_font->font_id);	

    face = schimaFont[fontFormatProperties->fontId].face;
    
    errCode |= FT_Set_Char_Size(face,    /* handle to face object           */
                        		0,       /* char_width in 1/64th of points  */
							  fontFormatProperties->pointSize *64,   /* char_height in 1/64th of points */
							  72,     /* horizontal device resolution    */
							  72 );   /* vertical device resolution      */

    if(fontFormatProperties->edgeEffect.type != BORDER)
    {
        errCode |= FT_Load_Glyph(face,(FT_UInt) character, FT_LOAD_FLAGS);	

        if(errCode != 0)
        {
    	    DBG((CVR_ERR, MOD_FON, " FreeType Engine Failed to return proper Glyph with error code-%d\n", errCode));
            return errCode;
        }

	rGlyph->character           =    character;
	rGlyph->encoding            =    GLYPH_WEIGHT_8;
	rGlyph->style               =    fontFormatProperties->style;
	rGlyph->pointSize           =    fontFormatProperties->pointSize;
	rGlyph->yLeading            =    0; 
	rGlyph->yTrailing           =    ((face->size->metrics.height) >> 6)- (face->glyph->bitmap_top) +((face->glyph->bitmap.rows) - (face->glyph->bitmap_top));
	rGlyph->yAscent             =    (face->glyph->bitmap_top);
	rGlyph->yDescent            =    (((face->glyph->bitmap.rows)) - rGlyph->yAscent);	
	rGlyph->xLeading            =   face->glyph->bitmap_left;
	rGlyph->xAdvance            =    (face->glyph->metrics.horiAdvance >> 6);	         
	rGlyph->pixelWidth          =    face->glyph->bitmap.width;
	rGlyph->pixelHeight         =    face->glyph->bitmap.rows;
	rGlyph->bytesPerScanline    =    face->glyph->bitmap.pitch;
	rGlyph->bitmapData          =   (uint8_t *)(face->glyph->bitmap.buffer); 

    }
    else
    {
        errCode = createBorderedGlyph(face, character, rGlyph, fontFormatProperties, (uint32_t)textColor, (uint32_t) textBackColor);
    }

    DBG((CVR_API, MOD_FON, "Exiting harfBuzz_getGlyph function errCode =%d",errCode));
    return errCode;
}

static int32_t harfBuzz_unRegisterFont( FontTag tag )
{
    int32_t ret = ERR_DAVINCI_OK,defScriptId=0;
    schimafont_data *sfd = (schimafont_data *)tag;
    SCHIMA_FONT* schima_font = sfd->font;
    defScriptId = ConvertCoreLangaugeIdToHarfBuzzScript( schima_font->language_id );
    updateDV3ScriptFontMapArray(defScriptId,0x7F);
    hb_font_destroy (schimaFont[schima_font->font_id].hbFont);	
    ret = FT_Done_Face( schimaFont[schima_font->font_id].face);
    if(ret != ERR_DAVINCI_OK)
    {
        DBG((CVR_ERR, MOD_FON, " harfBuzz_unRegisterFont: FreeType Engine Failed to destroy the ftface, error code-%d\n", ret));
        ret = ERR_DAVINCI_FAILED;
    }
    return ret;
}
    

static int32_t harfBuzz_shutDown( void )
{
    hb_buffer_destroy (buffer);
    Schima_ScratchDestroy();
    return ( ERR_DAVINCI_OK );
}

static int32_t harfBuzz_releaseGlyph( FontTag tag, Glyph *rGlyph )
{
	return ERR_DAVINCI_OK;	
}
static int32_t harfBuzz_clearFontScriptMaps(void)
{
    memset(scriptFontArray, 0x7F, DV3_MAX_LANG_SUPPORT);
    return ERR_DAVINCI_OK;
}

static int32_t harfBuzz_getFontMetrics(FontTag tag, uint32_t pointSize, FontMetrics *fontMetrics)
{
    int errCode = ERR_DAVINCI_OK;
    int32_t dv3Script = 0;
    uint32_t defScriptId=0; 
    schimafont_data *sfd = (schimafont_data *)tag;
    FT_Face     face = 0;
    SCHIMA_FONT *schima_font = sfd->font;
    defScriptId = ConvertCoreLangaugeIdToHarfBuzzScript( schima_font->language_id );
    updateDV3ScriptFontMapArray(defScriptId,schima_font->font_id);
    dv3Script=convertHarfbuzzScriptToDv3Script(defScriptId);

    if(scriptFontArray[dv3Script] != 0x7F)
    {
        face = schimaFont[scriptFontArray[dv3Script]].face;
    }
    else
    {
        face = schimaFont[DV3_ENGLISH].face;
    }
    
	errCode = FT_Set_Char_Size(face,    /* handle to face object           */
		0,       /* char_width in 1/64th of points  */
							  pointSize *64,   /* char_height in 1/64th of points */
							  72,     /* horizontal device resolution    */
							  72 );   /* vertical device resolution      */


	errCode = FT_Load_Char(face, 32, FT_LOAD_FLAGS);
	
    if(errCode != 0)
    {
    	DBG((CVR_ERR, MOD_FON, " FreeType Engine Failed to return proper Glyph with error code-%d\n", errCode));
    	return errCode;
    }

	fontMetrics->maxAscent         =     face->size->metrics.ascender >> 6;
	fontMetrics->maxDescent        =    ((-face->size->metrics.descender) >> 6);
	
	DBG((CVR_API, MOD_FON, "<< harfBuzz_getFontMetrics fontMetrics->maxAscent =%d fontMetrics->maxDescent=%d errCode =%d",fontMetrics->maxAscent,fontMetrics->maxDescent,errCode));
    return errCode;
}

static int32_t harfBuzz_getKerning(FontTag tag, int16_t left, int16_t right)
{
    FT_Bool       use_kerning;
    FT_UInt       glyph_index_left;
    FT_UInt       glyph_index_right;
    FT_Vector  delta;
    schimafont_data *sfd = (schimafont_data *)tag;
    FT_Face     face = 0;
    int32_t defScriptId=0;
    SCHIMA_FONT *schima_font = sfd->font;
    DBG((CVR_API, MOD_FON, "Entering harfBuzz_getKerning function\n"));
    defScriptId = ConvertCoreLangaugeIdToHarfBuzzScript( schima_font->language_id );
    updateDV3ScriptFontMapArray(defScriptId,schima_font->font_id);	
    if(scriptFontArray[DV3_ENGLISH] == 0x7F)
    {
        face = schimaFont[schima_font->font_id].face;
    }
    else
    {
        face = schimaFont[scriptFontArray[DV3_ENGLISH]].face;
    }

	use_kerning = FT_HAS_KERNING( face );

	if ( use_kerning && left && right )
	{
		FT_Get_Kerning( face, left, right,
					  FT_KERNING_DEFAULT, &delta );		/*Return the kerning vector between two glyphs of a same face*/
		return (delta.x>>6);
	}
	DBG((CVR_API, MOD_FON, "Exiting harfBuzz_getKerning function\n"));
	return 0;     /*Return the horizontal kerning distance which is stored in delta (in 26.6 format)*/
}




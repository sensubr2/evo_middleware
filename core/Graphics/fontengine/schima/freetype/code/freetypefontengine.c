
/* ***************************************************************************
File Name  :      freetype.c
Description:      Freetype font engine support for daVinci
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

#define FT_LOAD_FLAGS (FT_LOAD_NO_HINTING | FT_LOAD_RENDER)


static FT_Face     f_face[GRAPHICS_MAX_NUMBER_OF_SCALABLE_FONTS];
static FT_Library  f_library;

static int32_t freeType_canRenderFont( void *fontData, uint32_t fontDataLen);
static int32_t freeType_registerFont( uint16_t *fontName, uint16_t *fontFamily,
									void *fontData, uint32_t fontDataLen,
									int32_t isFlashFileData, FontTag *rTag,
									GlyphEncoding *rEncoding, uint32_t *pointSize );     
static int32_t freeType_getGlyph( FontTag tag, uint16_t character, FontFormatProperties *fontFormatProperties,
								ULONG textColor, ULONG textBackColor,
								Glyph *rGlyph );         
static int32_t freeType_shutDown( void );
static int32_t freeType_releaseGlyph( FontTag tag, Glyph *rGlyph );
static int32_t freeType_getKerning(FontTag tag, int16_t left, int16_t right);
static int32_t freeType_unRegisterFont( FontTag tag );
void *freeType_realloc( void *ptr, size_t newSize );
void freeType_free( void *ptr );
void *freeType_malloc( size_t size );


int32_t schimaSimpleScript_initialise(FontManagerMemoryInterface *memoryInterface,
							DavinciFontEngineInterface *fontEngineInterface)
{
    int32_t errCode = ERR_DAVINCI_OK;

    fontEngineInterface->pfCanRenderFont = freeType_canRenderFont;
    fontEngineInterface->pfRegisterFont = freeType_registerFont;
    fontEngineInterface->pfShutDown = freeType_shutDown;
    fontEngineInterface->pfGetGlyph = freeType_getGlyph;
    fontEngineInterface->pfReleaseGlyph = freeType_releaseGlyph;
    fontEngineInterface->pfGetKerning = freeType_getKerning;
    fontEngineInterface->pfUnregisterFont = freeType_unRegisterFont;
    fontEngineInterface->pfGetStringGlyph = NULL;
    fontEngineInterface->pfGetStringMetrics = NULL;
    fontEngineInterface->pfGetFontMetrics = NULL;
    fontEngineInterface->pfMapFontToScripts = NULL;
    fontEngineInterface->pfClearFontScriptMaps = NULL;
    fontEngineInterface->pfDefGetScriptID = NULL;
    fontEngineInterface->pfPreprocess = NULL;
    fontEngineInterface->pfSetFontProperties  = NULL;
    fontEngineInterface->pfGetGlyphIndexes = NULL;
    fontEngineInterface->pfGetFontId = NULL;
    errCode = FT_Init_FreeType( &f_library );	/*Initialize a new FreeType library object. The set of modules that are registered by this function is determined at build time*/
    if(errCode)
    {
        DBG((CVR_ERR, MOD_FON, "Freetype initialization is failed errCode=%d ",errCode));
        errCode = ERR_DAVINCI_FAILED;
    }
    else
    {
        errCode = ERR_DAVINCI_OK;
    }
    return errCode;
}


static int32_t freeType_canRenderFont( void *fontData, uint32_t fontDataLen)
{
     int32_t ret = ERR_DAVINCI_FAILED;
     if (fontDataLen == sizeof(schimafont_data))
     {
         schimafont_data *sfd = (schimafont_data *)fontData;
         if ((memcmp(sfd->magic, SCHIMA_MAGIC, sizeof(sfd->magic)) == 0)&& (sfd->fonttype == TYPE_SCHIMA_SIMPLE_FONT))
         {
             ret = ERR_DAVINCI_OK;
         }
     }
     return ret;
}


static int32_t freeType_registerFont( uint16_t *fontName, uint16_t *fontFamily,
									void *fontData, uint32_t fontDataLen,
									int32_t isFlashFileData, FontTag *rTag,
									GlyphEncoding *rEncoding, uint32_t *pointSize )
{
    int32_t ret = ERR_DAVINCI_FAILED;
    static int fontId =0;
    schimafont_data *sfd = (schimafont_data *)fontData;
    SCHIMA_FONT *schima_font = sfd->font;

    DBG((CVR_API, MOD_FON, ">> freeType_registerFont function"));
    schima_font->font_id = fontId;
    ret = FT_New_Memory_Face(f_library,(FT_Byte*)schima_font->font,schima_font->font_size, 0, &f_face[fontId]);	/*To open a face from a font which has been loaded into memory*/
    fontId++;
    *rTag = (FontTag)sfd;
    *rEncoding = GLYPH_WEIGHT_8;
    *pointSize = 0;
    if(ret)
    {
        DBG((CVR_ERR, MOD_FON, " FreeType Engine Failed to open font face, error code-%d", ret));
    }
    DBG((CVR_API, MOD_FON, "<< freeType_registerFont function"));
    return ret;

}

static int32_t freeType_getGlyph( FontTag tag, uint16_t character, FontFormatProperties *fontFormatProperties,
                                ULONG textColor, ULONG textBackColor,
                                Glyph *rGlyph )
	{
		uint32_t pixelAscent=0,pixelSize=0,pixelDescent=0;
		int32_t ret  =  ERR_DAVINCI_FAILED; 
 	    schimafont_data *sfd = (schimafont_data *)tag;
        SCHIMA_FONT * schima_font = sfd->font;
 	    FT_Face     face = 0;
 
        face = f_face[schima_font->font_id];
		ret = FT_Set_Char_Size(face,    /* handle to face object           */
			0,       /* char_width in 1/64th of points  */
								  fontFormatProperties->pointSize *64,   /* char_height in 1/64th of points */
								  72,     /* horizontal device resolution    */
								  72 );   /* vertical device resolution      */

		
		ret = FT_Load_Char(face, character, FT_LOAD_FLAGS);	/* render normal glyphs*/     
	

        if(ret != 0)
        {
        	DBG((CVR_ERR, MOD_FON, " FreeType Engine Failed to return proper Glyph with error code-%d\n", ret));
        	return ret;
        }

		rGlyph->character           =    character;
		rGlyph->encoding            =    GLYPH_WEIGHT_8;
		rGlyph->style               =    fontFormatProperties->style;
		rGlyph->pointSize           =    fontFormatProperties->pointSize;
		rGlyph->yLeading            =    0; 
		rGlyph->yTrailing           =    ((face->size->metrics.height) >> 6)- (face->glyph->bitmap_top) +((face->glyph->bitmap.rows) - (face->glyph->bitmap_top));

        if (character == 32 )
        {	
            rGlyph->yAscent         =     face->size->metrics.ascender >> 6;
            rGlyph->yDescent        =    ((-face->size->metrics.descender) >> 6);
        }
        else
        {
        	rGlyph->yAscent         =    (face->glyph->bitmap_top);
        	rGlyph->yDescent        =    (((face->glyph->bitmap.rows)) - rGlyph->yAscent);       	
        }

        rGlyph->xLeading            =    face->glyph->bitmap_left; 
        rGlyph->xAdvance            =    (face->glyph->metrics.horiAdvance >> 6);                 
        rGlyph->pixelWidth          =    face->glyph->bitmap.width;
        rGlyph->pixelHeight         =    face->glyph->bitmap.rows;
        rGlyph->bytesPerScanline    =    face->glyph->bitmap.pitch;
        rGlyph->bitmapData          =   (uint8_t *)(face->glyph->bitmap.buffer); 

		DBG((CVR_API, MOD_FON, "<< FreeType getglyph ret = %d",ret));
		return ret;
	}


static int32_t freeType_getKerning(FontTag tag, int16_t left, int16_t right)
{
    FT_Bool       use_kerning = 0;
    FT_UInt       glyph_index_left =0;
    FT_UInt       glyph_index_right=0;
    FT_Vector  delta;
    schimafont_data *sfd = (schimafont_data *)tag;
    SCHIMA_FONT *schima_font = sfd->font;
    FT_Face     face = 0;
    int32_t xKern = 0;
    
    DBG((CVR_API, MOD_FON, ">> freeType_getKerning "));
    face = f_face[schima_font->font_id];

    use_kerning = FT_HAS_KERNING( face );
    glyph_index_left = FT_Get_Char_Index( face, left );     /*Get the glyph index of left character*/
    glyph_index_right = FT_Get_Char_Index( face, right );		/*Get the glyph index of right character*/
    
    if ( use_kerning && glyph_index_left && glyph_index_right )
    {
    	FT_Get_Kerning( face, glyph_index_left, glyph_index_right,
    				  FT_KERNING_DEFAULT, &delta );		/*Return the kerning vector between two glyphs of a same face*/
        
    	xKern =  (delta.x>>6);  /*Return the horizontal kerning distance which is stored in delta (in 26.6 format)*/
    }
    DBG((CVR_FRQ, MOD_FON, "freeType_getKerning: xKern=%d ",xKern));
    DBG((CVR_API, MOD_FON, "<< freeType_getKerning "));
    return xKern;   
}

static int32_t freeType_unRegisterFont( FontTag tag )
{
	int32_t ret = ERR_DAVINCI_FAILED;
    schimafont_data *sfd = (schimafont_data *)tag;
    SCHIMA_FONT *schima_font = sfd->font;
    ret = FT_Done_Face( f_face[schima_font->font_id] );
	if(ret)
	{
		DBG((CVR_ERR, MOD_FON, " FreeType Engine Failed to destroy the face object, error code-%d\n", ret));
		return ret;
	}
	else
		ret = ERR_DAVINCI_OK;
	return ret;
}
    

static int32_t freeType_shutDown( void )
{
    int32_t ret = ERR_DAVINCI_OK;
    ret=FT_Done_FreeType( f_library );	/*Destroy a given FreeType library object and all of its children, including resources, drivers, faces, sizes, etc.*/
	return ret;
}

static int32_t freeType_releaseGlyph( FontTag tag, Glyph *rGlyph )
{		
	return ERR_DAVINCI_OK;	
}




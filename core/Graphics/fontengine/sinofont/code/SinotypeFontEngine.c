/* ***************************************************************************

Q U I C K S I L V E R   ( c ) 2 0 0 3   N D S   L t d

Project:        DaVinci III
Component:      Sinotype font engine support for daVinci
CVS Module      newdavinci

$Id$

*************************************************************************** */
#ifdef SINOTYPEFONT_USED
#include <string.h>
#include "type.h"
#include "apitype.h"
#include "apiscrmn.h"
#include "apigui.h"

#include "davinciconfig.h"
#include "davinciapi.h"
#include "davincifm.h"
#include "davinciheap.h"
#include "fontengine.h"
#include "corefont.h"
#include "DV3_sinfntif.h"
#include "sinofont.h"
#include "hditype.h"
#include "davinci2d.h"


extern int32_t cdi_getosdformat(uint32_t  *osdformat);
extern int32_t Sinotype_getGlyph(void * font_data,  FontEngineInterfaceGlyph *glyph);
extern int32_t Sinotype_getGlyph(void * font_data,  FontEngineInterfaceGlyph *glyph);
extern void *St_GetFontStates( UBYTE *lpfontbuf);
extern Bool St_DestoryFontStates(void *lpst_font_states);

/************************************************************************/
/*  SinoFont Engine shut down                                           */
/************************************************************************/
static int32_t sinotypeFontEngine_shutDown( void )
{
    /* do nothing */
    return ( ERR_DAVINCI_OK );
}

/************************************************************************/
/*  Whether Sinofont engine registered.                                 */
/************************************************************************/
static int32_t sinotypeFontEngine_canRenderFont(void *fontData, uint32_t fontDataLen)
{
    int32_t ret = 1;

    if (fontDataLen == sizeof(sinotypefont_data))
    {
        sinotypefont_data *sfd = (sinotypefont_data *)fontData;

        if (memcmp(sfd->magic, SINOTYPE_MAGIC, sizeof(sfd->magic)) == 0)
        {
            ret = 0;
        }
    }
    return ret;
}
/************************************************************************/
/* Register the SinoType font data structure                            */
/************************************************************************/
static int32_t sinotypeFontEngine_registerFont( uint16_t *fontName, uint16_t *fontFamily,
                                      void *fontData, uint32_t fontDataLen,
                                      int32_t isFlashFileData, FontTag *rTag, 
                                      GlyphEncoding *rEncoding,
                                      uint32_t *pointSize)
{
    CORE_FONT corefont;
    sinotypefont_data *sfd = (sinotypefont_data *)fontData;

    corefont.char_set = sfd->charset;
    corefont.font_type = sfd->fonttype;
    corefont.font_ptr.sino_type_font = sfd->font;
    
	corefont.font_ptr.sino_type_font->sino_type = RegisterSinofont(&corefont);

    /* Register the font with Sinotype Font Engine */
    if(corefont.font_ptr.sino_type_font->sino_type == NULL)
    {
		return ERR_DAVINCI_FAILED;
	}
	

    /* To store the pointer to "sinotypefont_data" structure in Font structure maintained by DV3, 
    pass the pointer back to the caller */
    *rTag = (FontTag) sfd;
    *pointSize = sfd->pointsize;
    *rEncoding = GLYPH_WEIGHT_8;

    return ERR_DAVINCI_OK;
}

/************************************************************************/
/* Free/unregister SinoType Font dataStructure                          */
/************************************************************************/
static int32_t sinotypeFontEngine_unRegisterFont( FontTag tag )
{
    CORE_FONT corefont;
    sinotypefont_data *sfd = (sinotypefont_data *)tag;

    corefont.char_set = sfd->charset;
    corefont.font_type = sfd->fonttype;
    corefont.font_ptr.sino_type_font = sfd->font;

    /* UnRegister the font from Sinotype Font Engine */
    if(UnregisterSinofont(&corefont) == NOT_OK)
	{
		return ERR_DAVINCI_FAILED;
	}
    return ERR_DAVINCI_OK;
}
/************************************************************************/
/*  Pre process data as per the render mode and the palette             */
/************************************************************************/
static int32_t sinotypeFontEngine_preProcess(void *data)
{
	FONT_PREPROCESSING_DATA *pd = (FONT_PREPROCESSING_DATA*)data;
	ULONG textColor = pd->textColor; 
	ULONG textBackColor = pd->textBackColor;
    SINOTYPE_FONT *stp = (SINOTYPE_FONT*)(((sinotypefont_data *)pd->fontTag)->font);
	UBYTE render_mode = stp->render_mode = pd->render_mode;
	OSDYUVCOLOUR palette[256];
	OSDRGBCOLOUR rgb;
	int i;
	uint32_t current_osd_format;

	uint8_t *salpha= NULL, *sred= NULL, *sgreen= NULL, *sblue= NULL; 

    /*
        TODO: JANAKI: DO NOT DO ANYTHING FOR TRUE COLOR SYSTEM
    */
   cdi_getosdformat(&current_osd_format);
    if(current_osd_format != DAVINCI_PIXEL_FORMAT_CLUT8)
        return OK;
#if 0    
/* Needed if TrueCOlor is passed through data */
        if(textColor > 0xff || textBackColor > 0xff) /* Fixme: Do it only for TrueColor Platform */
        {
            /* Get the indices */
            textColor =  daVinci2D_DriverHook_getGlobalPaletteIndexForColor(textColor); 
            textBackColor = daVinci2D_DriverHook_getGlobalPaletteIndexForColor(textBackColor);
        }
#endif        
	/* Get the system palette components */
	daVinci2D_DriverHook_getSystemPalettePointers(&salpha, &sred, 
	                                              &sgreen, &sblue);
	for(i = 0; i < 256; i++)
	{
		rgb.r = sred[i];
		rgb.g = sgreen[i];
		rgb.b = sblue[i];
		APIRgb2Yuv(&rgb, &palette[i]);
		palette[i].transp = salpha[i];
	}

	St_AutoMatch ((UBYTE)textColor, (UBYTE)textBackColor, 0, palette, ANTILEVEL, 256, render_mode );

	return OK;
}

/************************************************************************/
/*   Get the font bit map data from Sion font engine     when Graphics platform is TRUE COLOR      */
/************************************************************************/
static int32_t sinotypefont_render(FontTag font,
								   int32_t pointSize, 
								   uint16_t character, 
								   ULONG textColor,
								   ULONG textBackColor,
								   Glyph *rGlyph)
{
	void *scratch = NULL;
    UBYTE  tmpWord[2];
	sinotypefont_data *sfd = (sinotypefont_data *)font;
	SINOTYPE_FONT *stp     = (SINOTYPE_FONT*)sfd->font;
	LONG usefd             = ST_FLAG_ANTIBLINKING;
	void* fontStates	   = NULL;
	
	FontEngineInterfaceGlyph glyph= {0};

    tmpWord [ 0 ] = (UBYTE)(character & 0xFF);
    tmpWord [ 1 ] = (UBYTE)(character >> 8);
	

    daVinciHEAP_getScratchSpace(&scratch, NULL);
    rGlyph->bitmapData = scratch;
    if(rGlyph->bitmapData == NULL) 
	{
        return ERR_DAVINCI_NOMEM;
    }

    /* Clear the bitmap */

#if 0	
    /* TODO: See if we can avoid this */
    memset(rGlyph->bitmapData, 0, rGlyph->pixelHeight * rGlyph->bytesPerScanline);
#endif

    if (stp->render_mode == (SINO_RENDER_MODE_TRANSPARENT | SINO_RENDER_OPTION_STROKE))
    {
        usefd = ST_FLAG_ANTIBLINKING | ST_FLAG_STROKE_1;
    }

	/* fontstates=St_GetFontStates(pfontbuf); This is done during registration */

	glyph.character=character;
	glyph.pixelSizeW=pointSize;
	glyph.pixelSizeH=pointSize;
	glyph.asciiID=HALFFHID; 
	glyph.cacheChar=IS_BUF_WORD;
	glyph.charEffect=ST_FLAG_ANTIBLINKING;
	
	/* Allocates memory block for bitmap */
	glyph.bitmapData=(unsigned char*)scratch;

#if 0
	/* Use this if the header of the fontfile is trimmed during registration - This is to be done */
	Sinotype_getGlyph(void * font_data,FontEngineInterfaceGlyph * glyph)((void*)stp->sino_type,&glyph);
#else
	/*If we don't trim the header during registration, we have to do it here. Please note, this is costly. */

    fontStates = St_GetFontStates((UBYTE *)stp->sino_type);

    if ( fontStates == NULL )
    {
        return ERR_DAVINCI_NOMEM;
    }
    else
    {
        Sinotype_getGlyph( fontStates,&glyph);
        St_DestoryFontStates(fontStates);
    }

#endif

    /* Initialize the font glyph for Sino font */
	rGlyph->pixelWidth	= glyph.pixelRectW;
	rGlyph->pixelHeight = glyph.pixelRectH;
	rGlyph->bytesPerScanline = glyph.pixelSizeW;
	rGlyph->xLeading = glyph.xLeading;
	rGlyph->yLeading = glyph.yLeading;
	rGlyph->yAscent  = glyph.yAscent;
	rGlyph->yDescent = glyph.yDescent;
	rGlyph->yTrailing = glyph.yTrailing;
	rGlyph->xAdvance  = glyph.xAdvance;
	rGlyph->antialiasingMode = GLYPH_ANTIALIASING_NONE;
	/*
		note: 
		the width of bitmap is glyph.pixelSizeW, the height of bitmap is glyph.pixelSizeH, 
		but only needs to draw the rectangle area (glyph.pixelRectW, glyph.pixelRectH) in bitmap,
		Now, glyph.pixelRectH equal glyph.pixelSizeH for all characters, but glyph.pixelRectW is less than glyph.pixelSizeW for many English characters. Pls refer the attached image.
	*/

	return ERR_DAVINCI_OK;
}


/************************************************************************/
/*   Get the font bit map data from Sion font engine     when Graphics platform is 8BPP      */
/************************************************************************/
static int32_t sinotypefont_render_palette_mode(FontTag font,
									   int32_t pointSize, 
									   uint16_t character, 
									   ULONG textColor,
									   ULONG textBackColor,
									   Glyph *rGlyph)
	{
		void *scratch = NULL;
		UBYTE  tmpWord[2];
		sinotypefont_data *sfd = (sinotypefont_data *)font;
		SINOTYPE_FONT *stp	   = (SINOTYPE_FONT*)sfd->font;
		LONG usefd			   = ST_FLAG_ANTIBLINKING;
		int fontSizeW		   = pointSize;
		int fontSizeH		   = pointSize;
		void * fontStates	   = NULL;	

    tmpWord [ 0 ] = (UBYTE)(character & 0xFF);
    tmpWord [ 1 ] = (UBYTE)(character >> 8);

    /* Initialize the font glyph for Sino font */

    rGlyph->pixelWidth  = fontSizeW;
    rGlyph->pixelHeight = fontSizeH;
    rGlyph->bytesPerScanline = rGlyph->pixelWidth;
    rGlyph->xLeading = 0;
    rGlyph->yLeading = 0;
    rGlyph->yAscent  = rGlyph->pixelHeight;
    rGlyph->yDescent = 0;
    rGlyph->yTrailing = 0;
    rGlyph->xLeading  = 0;
    rGlyph->xAdvance  = fontSizeW;
    rGlyph->antialiasingMode = GLYPH_ANTIALIASING_SINOTYPE;
    
    daVinciHEAP_getScratchSpace(&scratch, NULL);
    rGlyph->bitmapData = scratch;
    if(rGlyph->bitmapData == NULL) 
    {
        return ERR_DAVINCI_NOMEM;
    }

    memset(rGlyph->bitmapData, 0, rGlyph->pixelHeight * rGlyph->bytesPerScanline);

    if (stp->render_mode == (SINO_RENDER_MODE_TRANSPARENT | SINO_RENDER_OPTION_STROKE))
    {
        usefd = ST_FLAG_ANTIBLINKING | ST_FLAG_STROKE_1;
    }


#if 0		
	St_Maindraw (&fontSizeW, &fontSizeH, tmpWord, WORD_CODE_MODE, HALFFHID, 
							(void*)stp->sino_type,
                            rGlyph->bitmapData, 
							ANTILEVEL, 
							MODE, 
							textBackColor, 
							textColor, 
							GOUBIAN_COL, 
							IS_BUF_WORD, 
							usefd, 
							ZOOM_PARAMETERS, 
							256 );
#else
        fontStates = St_GetFontStates((UBYTE *)stp->sino_type);
        if ( fontStates == NULL )
        {
            return ERR_DAVINCI_NOMEM;
        }
        else
        {
            /*If we don't trim the header during registration, we have to do it here. Please note, this is costly. */
            St_Maindraw (&fontSizeW, &fontSizeH, tmpWord, WORD_CODE_MODE, HALFFHID, 
                                    fontStates/* Trim the header of the font file */,
                                    rGlyph->bitmapData, 
                                    ANTILEVEL, 
                                    MODE, 
                                    textBackColor, 
                                    textColor, 
                                    GOUBIAN_COL, 
                                    IS_BUF_WORD, 
                                    usefd, 
                                    ZOOM_PARAMETERS, 
                                    256 );

            St_DestoryFontStates(fontStates);
        }

#endif

		rGlyph->pixelWidth = fontSizeW;
		rGlyph->xAdvance  = fontSizeW;
	   
		return ERR_DAVINCI_OK;
	}

/************************************************************************/
/*   Get the font Glyph                                                                    */
/************************************************************************/
static int32_t sinotypeFontEngine_getGlyph( FontTag tag, uint16_t character,
                                  FontFormatProperties *fontFormatProperties,
								  ULONG textColor, ULONG textBackColor,											 
                                  Glyph *rGlyph )
{
    int32_t ret = ERR_DAVINCI_NOFONT;
    sinotypefont_data *sfd = (sinotypefont_data *) tag;
	uint32_t  current_osd_format;

    if((fontFormatProperties == NULL) || (rGlyph == NULL))
        return ERR_DAVINCI_BADPARAM;
    if(sfd != NULL)
    {
		cdi_getosdformat(&current_osd_format);
		if(current_osd_format == DAVINCI_PIXEL_FORMAT_CLUT8)
         	ret = sinotypefont_render_palette_mode((FontTag) sfd, (int32_t) fontFormatProperties->pointSize, character, textColor, textBackColor, rGlyph);
		else
         	ret = sinotypefont_render((FontTag) sfd, (int32_t) fontFormatProperties->pointSize, character, textColor, textBackColor, rGlyph);

         if(ret == ERR_DAVINCI_OK) 
		 {
            rGlyph->font = tag;
            rGlyph->character = character;
            rGlyph->encoding =  GLYPH_WEIGHT_8;
            rGlyph->style = fontFormatProperties->style;
            rGlyph->pointSize = fontFormatProperties->pointSize;
            rGlyph->font_type = TYPE_SINOTYPE_FONT;
            rGlyph->textColor = textColor;
            rGlyph->textBackColor = textBackColor;
         }
    }

    return ret;
}
/************************************************************************/
/* Release glyph                                                                     */
/************************************************************************/
static int32_t sinotypeFontEngine_releaseGlyph( FontTag tag, Glyph *g )
{
    return ( ERR_DAVINCI_OK );
}

static int32_t sinotypeFontEngine_getStringMetrics( FontTag tag, uint16_t *string,
					                                  FontFormatProperties *fontFormatProperties,
					                                  ULONG textColor, ULONG textBackColor,
					                                 Glyph *rGlyph)
{
    int32_t ret = ERR_DAVINCI_NOFONT;
    sinotypefont_data *pfd = (sinotypefont_data *) tag;
	FONT_FORMAT font_format;
	CORE_FONT corefont;
    FONT_FORMAT *font = &font_format;
	USHORT stringWidth = 0 , stringHeight = 0 ;
    uint32_t pointSize = fontFormatProperties->pointSize;
    FontStyleFlags style = fontFormatProperties->style;

    corefont.char_set = pfd->charset;
    corefont.font_type = pfd->fonttype;
    corefont.font_ptr.sino_type_font = pfd->font;
    font->core_font = &corefont;
    font->point_size = pointSize;
    font->fg_colour = 0xFF ; /*textColor;*/
    font->bg_colour = 0x00 ;/*textBackColor;*/
    font->font_style = 0x00; /* 0x01=Normal, 0x02=Bold, 0x04=Italic, 0x08=Underline */
    font->justification = 0x00; /* Left */
    font->line_spacing = pointSize;
    if(pfd != NULL)
    {
        /*TODO: UvarajaP: Need to fill proper metrics for all glyph params*/
        ret = StringWidthSinoFont(&stringWidth, &stringHeight, string, &font_format);
        rGlyph->xAdvance = stringWidth ; 
        rGlyph->pixelWidth = stringWidth;
        rGlyph->pixelHeight = stringHeight;
        rGlyph->bytesPerScanline = 0;
        rGlyph->yLeading = 0;
        rGlyph->yAscent = 0;
        rGlyph->yDescent = 0;
        rGlyph->yTrailing = 0;
        rGlyph->xLeading = 0;
        rGlyph->bitmapData = NULL;
        rGlyph->character = string[0];        
        rGlyph->style = style;
        rGlyph->pointSize = pointSize;
        return ERR_DAVINCI_OK;
    }
    return ret;
}
/**
 * Initialise the font engine.
 *
 * @param   memoryInterface instance of the font memory manager interface
 * @return  Some status codes, yet to be defined.
 */
int32_t sinotypeFontEngine_initialise(FontManagerMemoryInterface *memoryInterface,
                            DavinciFontEngineInterface *fontEngineInterface)
{
    fontEngineInterface->pfCanRenderFont  = sinotypeFontEngine_canRenderFont;
    fontEngineInterface->pfRegisterFont   = sinotypeFontEngine_registerFont;
    fontEngineInterface->pfUnregisterFont = sinotypeFontEngine_unRegisterFont;
    fontEngineInterface->pfPreprocess = sinotypeFontEngine_preProcess;
    fontEngineInterface->pfGetGlyph   = sinotypeFontEngine_getGlyph;
    fontEngineInterface->pfReleaseGlyph = sinotypeFontEngine_releaseGlyph;
    fontEngineInterface->pfShutDown     = sinotypeFontEngine_shutDown;
    fontEngineInterface->pfGetKerning = NULL;
    fontEngineInterface->pfGetStringGlyph = NULL;
    fontEngineInterface->pfGetStringMetrics = sinotypeFontEngine_getStringMetrics;
    fontEngineInterface->pfGetFontMetrics = NULL;
    fontEngineInterface->pfMapFontToScripts = NULL;
    fontEngineInterface->pfClearFontScriptMaps = NULL;
    fontEngineInterface->pfDefGetScriptID = NULL;
	fontEngineInterface->pfGetMaxAscentAndDecent = NULL;
    fontEngineInterface->pfSetFontProperties  = NULL;
    fontEngineInterface->pfGetGlyphIndexes = NULL;
    fontEngineInterface->pfGetFontId = NULL;
    fontEngineInterface->pfSetUnicodeRangeFont = NULL;
    return ( ERR_DAVINCI_OK );
}
#endif /* SINOTYPEFONT_USED */



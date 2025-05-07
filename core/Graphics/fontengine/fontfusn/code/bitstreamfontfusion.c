/* ***************************************************************************

      Q U I C K S I L V E R   ( c ) 2 0 0 3   N D S   L t d

  Project:			DaVinci III
  Component:		Bitstream FontFusion Font support for daVinci
  CVS Module		newdavinci

  $Id: BitstreamFontFusion.c,v 1.1 2004/12/29 15:03:14 steve Exp $

*************************************************************************** */
#ifdef FONTFUSION_USED
#include <stdlib.h>

#include "type.h"
#include "apitype.h"

#include "davinciconfig.h"
#include "fontengineconfig.h"
#include "apigui.h"
#include "davinciapi.h"
#include "davinciheap.h"

#ifdef WIN32
/* To force compiler to include fontfusion header file */
#include "../../fontfusn/3rdparty/include/t2k.h"
#else
#include "t2k.h"
#endif
#include "t2kextra.h"
#include "davincifm.h"
#include "fontengine.h"

/* ============================================= */

#define MAX_FFS_FONTS			(10) 

#ifdef GRAPHICS_UNKNOWN_CHARACTER
#define CHAR_MISSING GRAPHICS_UNKNOWN_CHARACTER
#else
#define CHAR_MISSING            ' '         /* Character to display when no glyph found */
#endif


/* 3,1 Picks Microsoft Unicode character mapping. */
#define PLATFORM_ID				(3)
#define PLATFORM_SPECIFIC_ID	(1)


static int32_t bitstreamFontFusion_canRenderFont( void *fontData, uint32_t fontDataLen);
static int32_t bitstreamFontFusion_registerFont( uint16_t *fontName, uint16_t *fontFamily,
												 void *fontData, uint32_t fontDataLen,
												 int32_t isFlashFileData, FontTag *rTag,
												 GlyphEncoding *rEncoding, uint32_t *pointSize );
static int32_t bitstreamFontFusion_unRegisterFont( FontTag tag );
static int32_t bitstreamFontFusion_getGlyph( FontTag tag, uint16_t character, FontFormatProperties *fontFormatProperties,
											 ULONG textColor, ULONG textBackColor,
											 Glyph *rGlyph );

static int32_t bitstreamFontFusion_releaseGlyph( FontTag tag, Glyph *rGlyph );
static int32_t bitstreamFontFusion_shutDown( void );
static int32_t bitstreamFontFusion_getKerning(FontTag tag, int16_t left, int16_t right);

extern uint8_t fontFusionAntiAliasEffort;
void *bitstreamFontFusion_realloc( void *ptr, size_t newSize );
void bitstreamFontFusion_free( void *ptr );
void *bitstreamFontFusion_malloc( size_t size );
int32_t bitstreamFontFusion_initialise(FontManagerMemoryInterface *memoryInterface, 
									   DavinciFontEngineInterface *fontEngineInterface);
static int32_t 
    bitstreamFontFusion_getMaxAscenderAndDecender(FontTag tag, uint16_t pointSize,
                                                        uint32_t *maxAscender, uint32_t *maxDecender);
static int32_t bitstreamFontFusion_setFontProperties(FontTag tag, FontFormatProperties *fontFormatProperties);


/* ============================================= */

/* TODO - dynamic list of registered Bitstream fonts */
static InputStream  *f_InputStream[MAX_FFS_FONTS] = {NULL};
static tsiMemObject *f_tsiMemObject[MAX_FFS_FONTS] = {NULL};
static sfntClass    *f_sfntClass[MAX_FFS_FONTS] = {NULL};
static T2K          *f_scaler[MAX_FFS_FONTS] = {NULL};

static uint16_t		f_numRegisteredFonts = 0;

static FontManagerMemoryInterface *bitstreamFontEngineMemoryInterface = NULL;

/* ============================================= */

int32_t bitstreamFontFusion_initialise(FontManagerMemoryInterface *memoryInterface,
									   DavinciFontEngineInterface *fontEngineInterface)
{
    bitstreamFontEngineMemoryInterface = memoryInterface;

    fontEngineInterface->pfCanRenderFont = bitstreamFontFusion_canRenderFont;
    fontEngineInterface->pfRegisterFont = bitstreamFontFusion_registerFont;
    fontEngineInterface->pfUnregisterFont = bitstreamFontFusion_unRegisterFont;
    fontEngineInterface->pfPreprocess = NULL;
    fontEngineInterface->pfGetGlyph = bitstreamFontFusion_getGlyph;
    fontEngineInterface->pfReleaseGlyph = bitstreamFontFusion_releaseGlyph;
    fontEngineInterface->pfShutDown = bitstreamFontFusion_shutDown;
    fontEngineInterface->pfGetKerning = bitstreamFontFusion_getKerning;
    fontEngineInterface->pfGetStringGlyph = NULL;
    fontEngineInterface->pfGetStringMetrics = NULL;
    fontEngineInterface->pfGetFontMetrics = NULL;
    fontEngineInterface->pfMapFontToScripts = NULL;
    fontEngineInterface->pfClearFontScriptMaps = NULL;
    fontEngineInterface->pfDefGetScriptID = NULL;
    fontEngineInterface->pfGetMaxAscentAndDecent = bitstreamFontFusion_getMaxAscenderAndDecender;
    fontEngineInterface->pfSetFontProperties = bitstreamFontFusion_setFontProperties;
	fontEngineInterface->pfGetGlyphIndexes = NULL;
    fontEngineInterface->pfGetFontId = NULL;
    fontEngineInterface->pfSetUnicodeRangeFont = NULL;
    return ( ERR_DAVINCI_OK );
}

static int32_t bitstreamFontFusion_shutDown( void )
{
	bitstreamFontEngineMemoryInterface = NULL;

	return ( ERR_DAVINCI_OK );
}

static int32_t bitstreamFontFusion_canRenderFont(void *fontData, uint32_t fontDataLen) 
{
    int32_t ret = ERR_DAVINCI_FAILED;
    tsiMemObject *tmo;
    InputStream *is = NULL;
    int err;

    tmo = tsi_NewMemhandler(&err);

    if(err == 0)
    {
        is = New_InputStream3(tmo, (unsigned char *)fontData, fontDataLen, &err);
    }

    if(err == 0)
    {
        /* check to see if FontFusion knows the font-type */
        if(FF_FontTypeFromStream(is, &err) != FONT_TYPE_UNKNOWN)
        {
            ret = ERR_DAVINCI_OK;
        }
        Delete_InputStream(is, &err);
    }

    if(tmo != NULL)
    {
        tsi_DeleteMemhandler(tmo);
    }

	return ret;
}


/** in this instance a tag is not the same as later, it's a subtag :-) */
static int32_t bitstreamFontFusion_registerFont( uint16_t *fontName, uint16_t *fontFamily,
										void *fontData, uint32_t fontDataLen,
										int32_t isFlashFileData, FontTag *rTag,
										GlyphEncoding *rEncoding, uint32_t *pointSize )
{
	int32_t ret = ERR_DAVINCI_FAILED;
	short fontType = FONT_TYPE_TT_OR_T2K;

	/* double check that we can indeed render this particular font (just in case...) */
	if (bitstreamFontFusion_canRenderFont(fontData, fontDataLen) == 0)
	{
		int errCode;
		uint16_t font_index=MAX_FFS_FONTS;

		if (f_numRegisteredFonts < MAX_FFS_FONTS)
		{
			if (f_numRegisteredFonts!=0)
			{
				uint16_t count;
            
				for(count=0; count<=f_numRegisteredFonts; count++)
				{
					if ((f_InputStream[count] == NULL)
						&& (f_tsiMemObject[count] == NULL)
						&& (f_sfntClass[count] == NULL)
						&& (f_scaler[count] == NULL))
					{
						font_index = count;
						break; /* out of the for loop */
					}
				}
			}
			else
			{
				font_index = 0;
			}

			if (font_index != MAX_FFS_FONTS)
			{
				f_tsiMemObject[font_index]  = tsi_NewMemhandler( &errCode );

				if (f_tsiMemObject[font_index])
				{
					f_InputStream[font_index] = New_InputStream3(   f_tsiMemObject[font_index], 
																	(unsigned char *)fontData, 
																	fontDataLen, 
																	&errCode);

					if (f_InputStream[font_index])
					{

						f_sfntClass[font_index] = New_sfntClass(    f_tsiMemObject[font_index], 
																	fontType, 
																	f_InputStream[font_index], 
																	NULL,
																	&errCode);
						if (f_sfntClass[font_index])
						{
							f_scaler[font_index] = NewT2K(f_sfntClass[font_index]->mem, f_sfntClass[font_index], &errCode);

							if (f_scaler[font_index])
							{
                                Set_PlatformID( f_scaler[font_index], 3 ); /* Balaguru - Set the Platform id & Platform specific Id for FFS */
                                Set_PlatformSpecificID( f_scaler[font_index], 1 );   
								*rTag = (FontTag)font_index;
								*rEncoding = GLYPH_MASK_8;/* Balaguru - Modified from "GLYPH_WEIGHT_8" as the rendering happens correctly when set to "GLYPH_MASK_8"  */
								*pointSize = 0; /* scaleable font */
								f_numRegisteredFonts++;

								ret = ERR_DAVINCI_OK;
							}
						}
					}
				}
			}
		}
	}

	return ( ret );
}

/** in this instance a tag is not the same as later, it's a subtag :-) */
static int32_t bitstreamFontFusion_unRegisterFont( FontTag tag )
{
	int32_t ret = ERR_DAVINCI_FAILED;

    int errCode;

    uint16_t font_index = (uint16_t)tag;

    if (f_numRegisteredFonts && (font_index < MAX_FFS_FONTS) && (font_index < f_numRegisteredFonts))
    {
        if (f_scaler[font_index])
        {
            DeleteT2K(f_scaler[font_index], &errCode);
            f_scaler[font_index] = NULL;
        }
        if (f_sfntClass[font_index])
        {
            Delete_sfntClass(f_sfntClass[font_index], &errCode);
            f_sfntClass[font_index] = NULL;
        }
        if (f_InputStream[font_index])
        {
            Delete_InputStream(f_InputStream[font_index], &errCode);
            f_InputStream[font_index] = NULL;
        }
        if (f_tsiMemObject[font_index])
        {
            tsi_DeleteMemhandler(f_tsiMemObject[font_index]);
            f_tsiMemObject[font_index] = NULL;
        }
        
        f_numRegisteredFonts--;

		ret = ERR_DAVINCI_OK;
    }
    
	return ( ret );
}

/* ============================================= */
static int32_t bitstreamFontFusion_getGlyph( FontTag tag, uint16_t character, FontFormatProperties *fontFormatProperties,
                                             ULONG textColor, ULONG textBackColor,
                                             Glyph *rGlyph )
{
    int errCode; 
    int32_t ret = ERR_DAVINCI_NOFONT;
    /* TODO - experiment with quality and other flags */
    uint8_t bitmapType = fontFusionAntiAliasEffort;
    uint16_t font_index = (uint16_t)tag;
    uint16_t t2KCmdIn = 0;
    T2K_TVFilterParams tvParam;
    T2K_BoldFilterParams paramsBold = {0};
    T2K_UnderLineFilterParams paramUnderLine = {0};
    uint32_t pointSize = 0;
    FontStyleFlags style = 0;
    TextEdgeEffectProperties edgeEffect;

    if((fontFormatProperties == NULL) || (rGlyph == NULL))
        return ERR_DAVINCI_BADPARAM;

    pointSize = fontFormatProperties->pointSize;
    style = fontFormatProperties->style;
    edgeEffect = fontFormatProperties->edgeEffect;

    if(edgeEffect.type)
        FF_SetBitRange255(f_scaler[font_index], 0);
    else
        FF_SetBitRange255(f_scaler[font_index], 1);

    t2KCmdIn = T2K_SCAN_CONVERT | T2K_NAT_GRID_FIT; /* Use hinting for small (pointsize 12 or less) font size  */

#ifdef GRAPHICS_FONT_HINTING_AUTO
    /* Do not use hinting for bigger point sizes */
    if(pointSize > GRAPHICS_FONT_HINTING_LIMIT) /* Increase the value of GRAPHICS_FONT_HINTING_LIMIT, if you want to get hinting for bigger fonts */
    {
        t2KCmdIn = T2K_SCAN_CONVERT;
    }
#endif    
    
    T2K_RenderGlyph(f_scaler[font_index], character, 0, 0, bitmapType, t2KCmdIn, &errCode );

    if (f_scaler[font_index]->glyphIndex == 0)
    {
        /* ... otherwise, draw a CHAR_MISSING character */
        T2K_RenderGlyph(f_scaler[font_index], CHAR_MISSING, 0, 0, bitmapType, t2KCmdIn, &errCode );
    }
    /***************Apply styles to Glyph**************/
    if(style & FONTSTYLE_UNDERLINE)
    {
        paramUnderLine.isUnderline = 1; /*1 means underline, 0 means strike through*/
        paramUnderLine.greyScaleLevel = 50;
        T2K_CreateUnderlineCharacter(f_scaler[font_index],&paramUnderLine);
    }
    if(style & FONTSTYLE_STRIKE)
    {
        paramUnderLine.isUnderline = 0; /* 0 means strike through*/
        paramUnderLine.greyScaleLevel = 50;
        T2K_CreateUnderlineCharacter(f_scaler[font_index],&paramUnderLine);
    }
    if(style & FONTSTYLE_BOLD)
    {
        paramsBold.dX = 1;
        paramsBold.greyScaleLevel = 3;    
        T2K_CreateBoldCharacter(f_scaler[font_index], &paramsBold);
    }
    /****************************************************/
    if (f_scaler[font_index]->glyphIndex != 0)
    {
        rGlyph->encoding = GLYPH_WEIGHT_8;/* Balaguru - Modified from "GLYPH_WEIGHT_8" as the rendering happens correctly when set to "GLYPH_MASK_8"  */    
        if(edgeEffect.type)
        {
            tvParam.greyScaleLevel = 5;  /* greyScaleLevel used */
            tvParam.selector = edgeEffect.type; /* FCC style : 0 none, 1 raised, 2 depressed,3 uniform(outline), 4 drop-shadow-left,5 drop-shadow-right */
            tvParam.Blue = textColor & 0xFF; /* R,G,B, is the color of the character.(All values should be between 0 and 255) */
            tvParam.Green = textColor >> 8 & 0xFF;
            tvParam.Red = textColor >> 16 & 0xFF;
            tvParam.borderB = edgeEffect.boarderColor1 & 0xFF; /* borderR, borderG, borderB is the color of the border.(All values should be between 0 and 255) */
            tvParam.borderG = edgeEffect.boarderColor1 >> 8 & 0xFF;;
            tvParam.borderR = edgeEffect.boarderColor1 >> 16 & 0xFF;;
            tvParam.dX = edgeEffect.boarderThickness_x; /* dX, dY is the thickness of the border. (Should be 1 or 2)*/
            tvParam.dY = edgeEffect.boarderThickness_y;
            tvParam.sunnyBorderR = edgeEffect.boarderColor2 >> 16 & 0xFF;; /* this is the sunny side of the border. Only used for raised and depressed styles (All values should be between 0 and 255)*/
            tvParam.sunnyBorderG = edgeEffect.boarderColor2 >> 8 & 0xFF;
            tvParam.sunnyBorderB = edgeEffect.boarderColor2 & 0xFF;
            T2K_TV_Effects(f_scaler[font_index], &tvParam);
            rGlyph->encoding = GLYPH_WEIGHT_32;
        }
    
        rGlyph->character           =    character;
        rGlyph->style               =    style;
        rGlyph->edgeEffect          =    edgeEffect;
        rGlyph->pointSize           =    pointSize;
        rGlyph->yLeading            =    0;
        rGlyph->yTrailing           =    (f_scaler[font_index]->yLineGap >> 16);
        rGlyph->font_type = TYPE_FFS_FONT;
        rGlyph->yAscent         =    (f_scaler[font_index]->fTop26Dot6 >> 6);
        rGlyph->yDescent        =    -1 * (f_scaler[font_index]->height - rGlyph->yAscent);
        rGlyph->xLeading            =    (f_scaler[font_index]->fLeft26Dot6 >> 6);
        rGlyph->xAdvance            =    (f_scaler[font_index]->xAdvanceWidth16Dot16 >> 16);
        rGlyph->pixelWidth          =    f_scaler[font_index]->width;
        rGlyph->pixelHeight         =    f_scaler[font_index]->height;
        rGlyph->bytesPerScanline    =    f_scaler[font_index]->rowBytes;
        rGlyph->bitmapData          =    f_scaler[font_index]->baseAddr;
        if(rGlyph->encoding == GLYPH_WEIGHT_32)
        {
            rGlyph->bitmapData  = (uint8_t*)f_scaler[font_index]->baseARGB;
        }
        else
        {
            rGlyph->bitmapData  = (uint8_t*)f_scaler[font_index]->baseAddr;
        }

        ret = ERR_DAVINCI_OK;
    }

    return ret;
}

static int32_t bitstreamFontFusion_getKerning(FontTag tag, int16_t left,
                                              int16_t right)
{
    int32_t xkern = 0;
    uint16_t font_index = (uint16_t)tag;
    T2K *scaler = f_scaler[font_index];
    T2K_KernPair *kp;
    int num;

    kp = T2K_FindKernPairs(scaler, (uint16_t *)&right, 1, (uint16_t)left, &num);
    if(kp != NULL)
    {
        F16Dot16 x, y;
        T2K_TransformXFunits(scaler, kp->xKern, &x, &y);
        tsi_DeAllocMem(scaler->mem, kp);
        xkern = x >> 16;
    }

    return xkern;
}

static int32_t bitstreamFontFusion_setFontProperties(FontTag tag, FontFormatProperties *fontFormatProperties)
{
    uint16_t font_index = (uint16_t)tag;
    T2K *scaler = f_scaler[font_index];
    T2K_TRANS_MATRIX trans;
    int32_t errCode = 0,ret = ERR_DAVINCI_BADPARAM; 
    uint16_t  italicAngle = FONT_DEFAULT_ITALIC_TILT_ANGLE, angleInRadiance = 0;

     /*TODO - if "glyph encoding none", don't render bitmap (T2K switch for this)*/
    trans.t00 = ONE16Dot16 * fontFormatProperties->pointSize;
    trans.t01 = 0;
    trans.t10 = 0;
    trans.t11 = ONE16Dot16 * fontFormatProperties->pointSize;

    if(fontFormatProperties->style & FONTSTYLE_ITALIC)
    {
        angleInRadiance = (PI_SCALED * italicAngle)/ 180;
        trans.t01 = ONE16Dot16 * fontFormatProperties->pointSize* angleInRadiance / SCALE_FACTOR ;
    }
    /* Set the transformation */
    T2K_NewTransformation( scaler, TRUE, 72, 72, &trans, TRUE, &errCode );
    ret = (errCode == 0 ? ERR_DAVINCI_OK : ERR_DAVINCI_FAILED);
    return ret;
}

static int32_t bitstreamFontFusion_releaseGlyph( FontTag tag, Glyph *g )
{
	int32_t ret = ERR_DAVINCI_NOFONT;
	uint16_t font_index = (uint16_t)tag;
    int errCode = 0; 

	/* TODO: check font index validity? */

	if (font_index < f_numRegisteredFonts)
	{
		T2K_PurgeMemory( f_scaler[font_index], 1, &errCode );
		ret = (errCode == 0 ? ERR_DAVINCI_OK : ERR_DAVINCI_FAILED);
	}

	return ( ret );
}

void *bitstreamFontFusion_malloc( size_t size )
{
	if (bitstreamFontEngineMemoryInterface)
		return ( bitstreamFontEngineMemoryInterface->pfAllocateStatic(size) );
	else
		return NULL;
}
void bitstreamFontFusion_free( void *ptr )
{
	if (bitstreamFontEngineMemoryInterface)
		bitstreamFontEngineMemoryInterface->pfFreeStatic(ptr);
}
void *bitstreamFontFusion_realloc( void *ptr, size_t newSize )
{
	if (bitstreamFontEngineMemoryInterface)
		return ( bitstreamFontEngineMemoryInterface->pfReAllocateStatic(ptr, newSize) );
	else
		return NULL;
}

static int32_t bitstreamFontFusion_getMaxAscenderAndDecender(FontTag tag, uint16_t pointSize, uint32_t *maxAscender, uint32_t *maxDecender)
{
    int errCode = 0;
    int32_t ret = ERR_DAVINCI_BADPARAM;
    uint16_t font_index = (uint16_t)tag;
    T2K_TRANS_MATRIX trans;
    if((maxDecender != NULL) && (maxDecender != NULL))
    {
        trans.t00 = ONE16Dot16 * pointSize;
        trans.t01 = 0;
        trans.t10 = 0;
        trans.t11 = ONE16Dot16 * pointSize;
        T2K_NewTransformation( f_scaler[font_index], TRUE, 72, 72, &trans, TRUE, &errCode );
        if (errCode == 0)
        {
            *maxAscender = (f_scaler[font_index]->yAscender >> 16);
            *maxDecender = -1 * (f_scaler[font_index]->yDescender >> 16);
        }
        ret = (errCode == 0 ? ERR_DAVINCI_OK : ERR_DAVINCI_FAILED);
    }
    return ret;
}
#endif

/* #ifdef FONTFUSION_USED */

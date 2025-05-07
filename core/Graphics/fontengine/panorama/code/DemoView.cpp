


#include "type.h"
#include "apitype.h"
#include "apigui.h"
#include "api_dvci.h"
/* KBR - panorama engine configuration */
#include "pano_cfg.h"

#include "LLManager.h"
#include "otfcolor.h"
#include "glyphobj.h"
#include "panormif.h"
#include "LLMRunIter.h"


/* The max unicode string length, 1K  */
#define MAX_UNICODE_LENGTH (1024)

#define UNICODE_SPACE_CHAR_INDEX (32)
/************************************************************************/



#define 	PLAIN_MASK			(0x01)	/* 0000 000x */
#define 	BOLD_MASK			(0x02)	/* 0000 00x0 */
#define 	ITALIC_MASK			(0x04)	/* 0000 0x00 */
#define 	UNDERLINE_MASK		(0x08)	/* 0000 x000 */
USHORT 		g_fb_color;

/************************************************************************/

LLManager *ffManager;

USHORT g_string_width = 0;
USHORT g_string_height = 0;

UBYTE g_font_style = 0x00; /* default initial value */


LLM_MEM_BUF_TYPE *buffer;

UBYTE debug_str[100];

#if WIN32
extern "C" {
 ULONG unicodeOffsetArray[];}     /*Array to be registered with setOffsetArrayForCallback */
#else
extern uint32 unicodeOffsetArray[];
#endif

static bool chk_Emphasis = FALSE;                   /* Flag for Emphasis toggling */
#ifndef ENABLE_TINY_PROFILE
static int convertHintingTable[] = {LLMNoGridFit,LLMNativeGridFit,LLMAutoGridFit,LLMYAlign};
#endif
/*******************************************************************************
 *
 *  Function Name : ConvertCoreAliasingToPanoramaAliasing
 *  Description   : Select panorama aliasing mode for the given core alias mode
 *
 *
 *  Parameters    : ULONG core_mode - mode is defined in graphics layer
 *  Changes       :
 *  Returns       : panorama alias mode.
 *
 ******************************************************************************/

static LLMAlias ConvertCoreAliasingToPanoramaAliasing( ULONG core_mode)
{
	LLMAlias mode = LLMNoAntialias;
	switch(core_mode)
	{
		case GLYPH_WEIGHT_8:
			mode = LLMGrayScaleAlias;
			break;
		case GLYPH_WEIGHT_32:
			mode = LLMGrayScaleAlias;
			break;
		case GLYPH_MASK_8:
			mode = LLMNoAntialias;
			break;
		default :
			mode = LLMNoAntialias;
			break;
	}
	return mode;
}
/*******************************************************************************
 *
 *  Function Name : ConvertCoreLangaugeIdToPanoramaScript
 *  Description   : Select panorama script id for the given language index
 *                  Now, Indian langauages are only added here.
 *
 *  Parameters    : ULONG core_lang_id - language id defined in core layer
 *  Changes       :
 *  Returns       : panorama script id.
 *
 ******************************************************************************/
static LLMScriptName ConvertCoreLangaugeIdToPanoramaScript( ULONG core_lang_id )
{
	LLMScriptName script_id = LLM_SCR_DEFAULT;

	/*
	 * WATCHOUT!
	 * Currently no idea whether all the font header itself gives the
     * unique language or not. If yes, we can parse & use it to select
     * corresponding script name in panorama engine.
	 */

	switch(core_lang_id)
	{
		case ASSAMESE:
			script_id = LLM_SCR_BENGALI;
			break;
		case BENGALI:
			script_id = LLM_SCR_BENGALI;
			break;
		case MANIPURI:
			script_id = LLM_SCR_BENGALI;
			break;
		case HINDI:
			script_id = LLM_SCR_DEVANAGARI;
			break;
		case KASHMIRI:
			script_id = LLM_SCR_DEVANAGARI;
			break;
		case KONKANI:
			script_id = LLM_SCR_DEVANAGARI;
			break;
		case MARATHI:
			script_id = LLM_SCR_DEVANAGARI;
			break;
		case NEPALI:
			script_id = LLM_SCR_DEVANAGARI;
			break;
		case SANSKRIT:
			script_id = LLM_SCR_DEVANAGARI;
			break;
		case SINDHI:
			script_id = LLM_SCR_DEVANAGARI;
			break;
		case GUJARATI:
			script_id = LLM_SCR_GUJARATI;
			break;
		case GURMUKHI:
			script_id = LLM_SCR_GURMUKHI;
			break;
		case KANNADA:
			script_id = LLM_SCR_KANNADA;
			break;
		case MALAYALAM_OLD:
			script_id = LLM_SCR_MALAYALAM;
			break;
		case MALAYALAM_NEW:
			script_id = LLM_SCR_MALAYALAM;
			break;
		case ORIYA:
			script_id = LLM_SCR_ORIYA;
			break;
		case TAMIL:
			script_id = LLM_SCR_TAMIL;
			break;
		case TELUGU:
			script_id = LLM_SCR_TELUGU;
			break;
		case ARABIC:
			script_id = LLM_SCR_ARABIC;
			break;
		case ENGLISH:
			script_id = LLM_SCR_LATIN;
			break;
		case HEBREW:
			script_id = LLM_SCR_HEBREW;
			break;
		case RUSSIAN:
			script_id = LLM_SCR_CYRILLIC;
			break;	
		case CHINESE:
			script_id = LLM_SCR_CJK;
			break; 
		case THAI:
			script_id = LLM_SCR_THAI;
			break;
 		default:
			script_id = LLM_SCR_DEFAULT;
			/* KBR - need to add debug */
			break;
	}

	return script_id;
}

/********************************************************************************/
int  PANORAMA_CPP_LoadFontEngine (void )
{
	ffManager = new  LLManager();
#ifndef ENABLE_TINY_PROFILE
	ffManager->setIndentValue(LLMRightIndent,0);
	ffManager->setStyle(LLMFontOverlined, 0);
	ffManager->setStyle(LLMFontOutlined, 0);
	ffManager->setStyle(LLMFontStrikethrough, 0);
#endif
	ffManager->setOrigin(0,0);

	return 0;
}

/********************************************************************************/

void PANORAMA_CPP_UnloadFontEngine (void )
{
	/* delete the engine finally  */
	delete ffManager;

	ffManager = 0; /* i.e., NULL */
}

/********************************************************************************/

/*
 * Register & select the given Font with Index
 */
int PANORAMA_CPP_SetFont ( int font_id,		 /* The font ID at which the font should be set */
					   const UBYTE *pChar,	 /* byte array, having the font in binary form */
					   ULONG font_size)	 	/* The length of font byte array */
{
	ffManager->setFont(pChar,font_size, font_id);
	ffManager->selectFont(font_id);
	return 0;
}

/********************************************************************************/

/*
 * delete the Font & it's resource for given font Index
 */
int PANORAMA_CPP_RemoveFont ( USHORT ui16Index) /* The font ID to be deleted */
{
	ffManager->removeFont(ui16Index);

	return 0;
}

/*
 * Create & load memory buffer to panorama font engine
 * for given width/height
 */
int PANORAMA_CPP_LoadBuffer(UBYTE *string,
								USHORT width,
								USHORT height)
{
	USHORT static previous_width = 0;
	if  ((ffManager != NULL) && (string != NULL))
	{
		g_string_width = width;
		g_string_height = height;

		ffManager->setRenderingArea((LLM_MEM_BUF_TYPE*)string, width,height);

		return 0;
	}
	else
		return 1;
}

/********************************************************************************/

/*
 * unload memory buffer that registered to panorama font engine
 */
int PANORAMA_CPP_UnloadBuffer(void)
{
#if 0 /* handled outside */
	if (buffer)
	{
		free ( buffer);
		buffer = NULL;
	}
#endif
	return 0;
}

/********************************************************************************/

/*
 *
 */
int PANORAMA_CPP_SetFontInfo (int font_id,
							ULONG lang_id,
							UBYTE char_set,
							USHORT fontSize,
							UBYTE foreColor,
							UBYTE backColor,
							UBYTE font_style,
							UBYTE justification,
							UBYTE line_spacing)
{
	LLMScriptName t_script = LLM_SCR_NONE;
#ifndef ENABLE_TINY_PROFILE
	if (font_style & 0x01)
	{
		ffManager->setStyle(LLMFontPlain, (font_style & 0x01)?1:0); /* FONT_STYLE_NORMAL */
	}
	else if (font_style & 0x02)
	{
		ffManager->setStyle(LLMFontPlain, (font_style & 0x01)?1:0); /* FONT_STYLE_NORMAL */
	}
	else if (font_style & 0x04)
	{
		ffManager->setStyle(LLMFontItalic, (font_style & 0x04)?1:0); /* FONT_STYLE_ITALIC */
	}
	else if (font_style & 0x08)
	{
		ffManager->setStyle(LLMFontUnderlined, (font_style & 0x08)?1:0); /* FONT_STYLE_UNDERLINE */
	}


	ffManager->setTextWrapping((int)line_spacing);
    ffManager->setForeGroundColor(foreColor, foreColor, foreColor);
	ffManager->setBackGroundColor(backColor, backColor, backColor);
#endif

	/* set foreground color */

#if 0
	if(!g_fb_color){
	ffManager->setForeGroundColor(foreColor, foreColor, foreColor);

		/* set background color */
	ffManager->setBackGroundColor(backColor, backColor, backColor);
	g_fb_color = 1;
	}
#endif



	ffManager->setSize(fontSize);

	switch(char_set)
	{
		case 0x11: /*CHARSET_UNICODE*/
			ffManager->setInputFormat(LLMInputFormatUnicode);
			break;

		case 0x00: /*CHARSET_ANSI*/
#ifndef ENABLE_TINY_PROFILE
			ffManager->setInputFormat(LLMInputFormatASCII);
#endif
			break;
	}
	
	ffManager->setDefaultScriptFont(font_id);
	t_script = ConvertCoreLangaugeIdToPanoramaScript(lang_id);
	
	/*known issue, always default script will be set, even in case of MapFont-ScriptList funtionality.*/
	ffManager->mapFontToScript( font_id, t_script);

	return 0; /* OK */
}

int PANORAMA_CPP_SetFontInfo_TrueColor (int font_id,
                                                        ULONG lang_id,
                                                        UBYTE char_set,
                                                        USHORT fontSize,
                                                        ULONG foreColor,
                                                        ULONG backColor,
                                                        ULONG font_style,
                                                        UBYTE justification,
                                                        UBYTE line_spacing,
                                                        ULONG borderColor1,
                                                        ULONG borderColor2,
                                                        UBYTE borderThickness_x,
                                                        UBYTE borderThickness_y)
{
        LLMScriptName t_script = LLM_SCR_NONE;
        UBYTE text_r = 0, text_g = 0, text_b = 0, text_a = 0, text_ap = 0;
        UBYTE back_r = 0, back_g = 0, back_b = 0;

#ifndef ENABLE_TINY_PROFILE
        if (font_style == 0x0)
        {
                ffManager->setStyle(LLMFontPlain, 1); /* FONT_STYLE_NORMAL */
        }
        else if (font_style & 0x01)
        {
                ffManager->setStyle(LLMFontPlain, (font_style & 0x01)?1:0); /* FONT_STYLE_NORMAL */
        }
        else if (font_style & 0x02)
        {
                ffManager->setStyle(LLMFontPlain, (font_style & 0x01)?1:0); /* FONT_STYLE_NORMAL */
        }
        else if (font_style & 0x04)
        {
                ffManager->setStyle(LLMFontItalic, (font_style & 0x04)?1:0); /* FONT_STYLE_ITALIC */
        }
        else if (font_style & 0x08)
        {
                ffManager->setStyle(LLMFontUnderlined, (font_style & 0x08)?1:0); /* FONT_STYLE_UNDERLINE */
        }
        else if (font_style & 0x00000400) /* FONT_STYLE_BORDERED = 0x00000400*/
        {
            ffManager->setStyle(LLMFontBordered, (font_style & 0x00000400)?1:0); /* FONT_STYLE_BORDERED */
            ffManager->setBorderWidth(borderThickness_x);
            ffManager->setOutlineColor( ((borderColor1 >> 16) & 0xFF ), ((borderColor1 >> 8) & 0xFF ), (borderColor1 & 0xFF));
        }

        ffManager->setTextWrapping((int)line_spacing);

        text_r = foreColor >> 16 & 0xFF;
        text_g = foreColor >> 8 & 0xFF;
        text_b = foreColor & 0xFF;
        text_a = foreColor >> 24 & 0xFF;
        text_ap = (text_a * 100)/255;

        back_r = backColor >> 16 & 0xFF;
        back_g = backColor >> 8 & 0xFF;
        back_b = backColor & 0xFF;

        /* alpha has to be in terms of percentage.(0% - 100%). 0% => apha 0, 100% => alpha 255 */
        /* Note 1: text alpha itself will be considered for border as well. */
        /* Note 2: setAlphaFactor() support is available only in panorama V7. */
#ifdef PANORAMAV7FONT_USED
        ffManager->setAlphaFactor( text_ap );
#endif

        ffManager->setForeGroundColor( text_r, text_g, text_b );

        ffManager->setBackGroundColor( back_r, back_g, back_b );
#endif

        ffManager->setSize(fontSize);

        switch(char_set)
        {
                case 0x11: /*CHARSET_UNICODE*/
                        ffManager->setInputFormat(LLMInputFormatUnicode);
                        break;

                case 0x00: /*CHARSET_ANSI*/
#ifndef ENABLE_TINY_PROFILE
                        ffManager->setInputFormat(LLMInputFormatASCII);
#endif
                        break;
        }

        ffManager->setDefaultScriptFont(font_id);
        t_script = ConvertCoreLangaugeIdToPanoramaScript(lang_id);

        /*known issue, always default script will be set, even in case of MapFont-ScriptList funtionality.*/
        ffManager->mapFontToScript( font_id, t_script);

        return 0; /* OK */
}

/*
 * calculate string metrics for given unicode string
 * Also it set the same in engine for further rendering
 */
int PANORAMA_CPP_GetStringMetrics(UBYTE *string, 
								USHORT fitWidth, UBYTE *suffix, GlyphMetrics *strMetrics)
{
	/*
	 * Assumed that allready
	 * 1 > font engine loaded
	 * 2 > font loaded
	 * 3 > basic font info set already
	 */
	LLMStringMetrics sMetrics = { 0 };
	UBYTE SuffixStr[SUFFIX_STR_LENGTH] = {0}; /*suffix is 3 unicode character(3 * 2 = 6) + null character (2 byte) + safe short byte*/
	/* for safety, set max. before laying out */
	/* but, it is blind setting */
	ffManager->setLogicalWidth(600);

	/*
	 * WARNING: panorama "measureString" only for unicode string.
	 * For English, need to check it
	 */

	
	if(fitWidth != 0)
	{
		UBYTE suffixLength = 0;
		if (suffix != NULL)
		{
			int suffixIndex = 0, suffixStrIndex = 0;
			while(!(suffix[suffixIndex]== 0 && suffix[suffixIndex+1]== 0))
			{
				SuffixStr[suffixStrIndex] = suffix[suffixIndex];
				SuffixStr[suffixStrIndex + 1] = suffix[suffixIndex + 1];
				suffixStrIndex += 2;
				suffixIndex += 2;
				if(suffixIndex > 5) /*as panorama uses only 3 unicode character for suffix*/
				{
					break;
				}
			}
			suffixLength = suffixIndex/2;
		}
#ifndef ENABLE_TINY_PROFILE
		ffManager->setLLMTerminationArray((LLMUnicode *) SuffixStr, suffixLength);
#else
		ffManager->setLLMTerminationStyle(0x002e, 3);
#endif /* ENABLE_TINY_PROFILE */
		ffManager->setMaximumLines(1);
		sMetrics.maxWidth = fitWidth;
	}
	/* find string width */
	 g_string_width = ffManager->measureString((UBYTE*)string, -1, &sMetrics);

	/* string height */
    g_string_height = sMetrics.fHeight ; /* To Remove the Underlining Problem */
	strMetrics->advanceWidth = sMetrics.aw;
	strMetrics->height = sMetrics.fHeight;
	strMetrics->ascent = sMetrics.fAscent;
	strMetrics->descent = sMetrics.fHeight - sMetrics.fAscent;
	strMetrics->leftSideBearing = sMetrics.lsb;
	strMetrics->width = sMetrics.width;


	ffManager->setLogicalWidth(g_string_width);
	return 0; /* OK */
}



/********************************************************************************/

int PANORAMA_CPP_GetCurrentStringWidth(void)
{
	return 	g_string_width;
}

/********************************************************************************/

int PANORAMA_CPP_GetCurrentStringHeight(void)
{
	return 	g_string_height;
}

/********************************************************************************/
/*
 * Render the already loaded string on given buffer
 */
int PANORAMA_CPP_RenderText ( void )
{

	/* render the string */

	ffManager->renderString();

	return 0;
}

/********************************************************************************/



/*******************************************************************************/
/* temp layer fro uncode string covnertion									   */
/* EPG will take care of this functionality										   */
/*******************************************************************************/
static int getHexIndex (char charValue)
{
	int i = 0;

	if ( charValue >= '0' && charValue <= '9' ) {
		i = charValue - '0';
	} else if ( charValue >= 'A' && charValue <= 'Z' ) {
		i = 10 + charValue - 'A';
	} else if ( charValue >= 'a' && charValue <= 'z' ) {
		i = 10 + charValue - 'a';
	} else {
		i = -1;
	}

	return i;
}

static unsigned int getHexValue (char * string, USHORT * unicode, unsigned int * index)
{
	int i,n;
	int tmpIndex = *index;
	USHORT hexValue=0;


	while ((string[tmpIndex] == ' ') && (string[tmpIndex] != 0))
		tmpIndex++;


	for (i=0; i<4; i++)
	{

		n = getHexIndex(string[tmpIndex++]);
		if(n < 0)
		{
			*index = tmpIndex;
			*unicode = 0;

			return 0;
		}
		else if (n >= 16)
		{

			n -= 6;
		}
		else
		{
			hexValue = (uint16)((hexValue << 4) | n);
		}
	}


	while ((string[tmpIndex] == ' ') && (string[tmpIndex] != 0) )
	{
		tmpIndex++;
	}

	*unicode = hexValue;
	*index = tmpIndex;

	return 1;

}

void PANORAMA_UTIL_ConvertRawUnicodeString(UBYTE * ui8charBufer, USHORT unicodeString[], USHORT length)
{
	register unsigned int  index;


	char * charBuffer =(char *) ui8charBufer;

	int error = 0;

	unsigned int charIndex = 0;

	for(index = 0; (charIndex < length) && (index < MAX_UNICODE_LENGTH); index ++)
	{

		error =getHexValue(charBuffer, &unicodeString[index], &charIndex);

	}

	unicodeString[index] = 0;
}
/**************************************************************************************/


void PANORAMA_Reg_Emphasis(uint16 arr_length ,void *emphasis_col)
{
#ifndef ENABLE_TINY_PROFILE
	ffManager->registerNewRunCallback(&unicodeCallback, emphasis_col);        /* Registering the function for Unicode Callback feature */
	ffManager->setOffsetArrayForCallback(unicodeOffsetArray, arr_length);     /* Registering the Array for Unicode Callback feature */

	chk_Emphasis = FALSE;                                                     /* Resetting the chk_Emphasis flag for each line */
#endif/* Resetting the chk_Emphasis flag for each line */
}
#ifndef ENABLE_TINY_PROFILE
void unicodeCallback(LLManager * ffManager, uint32 offset, void * args)
{
	FONT_EMPHASIS *emph_col_set  = (FONT_EMPHASIS *)args;

		if(chk_Emphasis == FALSE)  /* if Emphasis is OFF, emphasis colour is applied and set chk_Emphasis flag to TRUE */
			{
			ffManager->setBackGroundColor(emph_col_set->emphasis_bg,emph_col_set->emphasis_bg,emph_col_set->emphasis_bg);
			ffManager->setForeGroundColor(emph_col_set->emphasis_fg,emph_col_set->emphasis_fg,emph_col_set->emphasis_fg);

			chk_Emphasis = TRUE;
			}
		else if(chk_Emphasis == TRUE)  /* if Emphasis is ON, font colour is applied and set chk_Emphasis flag to FALSE */
			{
			ffManager->setBackGroundColor(emph_col_set->bg_colour,emph_col_set->bg_colour,emph_col_set->bg_colour);
			ffManager->setForeGroundColor(emph_col_set->fg_colour,emph_col_set->fg_colour,emph_col_set->fg_colour);

			chk_Emphasis = FALSE;
			}
}
#endif

/*******************************************************************************
 *
 *  Function Name : PANORAMA_CPP_SetAntialiasingMode
 *  Description   : it sets aliasing mode in panorama font engine depends
 *                  on the input alias mode.
 *
 *  Parameters    : ULONG core_mode - aliasing mode defined in graphics layer
 *
 *  Returns       : void
 *
 ******************************************************************************/
void PANORAMA_CPP_SetAntialiasingMode(ULONG core_mode)
{
	LLMAlias mode = LLMNoAntialias;
	mode = ConvertCoreAliasingToPanoramaAliasing(core_mode);
	ffManager->setAntialiasMode(mode);
}

/*******************************************************************************
 *
 *  Function Name : PANORAMA_CPP_MapFontToScript
 *  Description   : it maps fonts to scripts.so that it can do dynamic
 *                  font selection automatically.
 *
 *  Parameters    : font_id - font id defined in font file.
 *                  lang_id - language id defined in font file
 *  Returns       : void
 *
 ******************************************************************************/
void PANORAMA_CPP_MapFontToScript(int font_id,int scriptID)
{
	ffManager->mapFontToScript(font_id, (LLMScriptName)scriptID);
}

/*******************************************************************************
 *
 *  Function Name : PANORAMA_CPP_SetDefaultScriptFont
 *  Description   : it set font to default script.
 *
 *
 *  Parameters    : font_id - font id defined in font file.
 *
 *  Returns       :void
 *
 ******************************************************************************/
void PANORAMA_CPP_SetDefaultScriptFont(int font_id)
{
	ffManager->setDefaultScriptFont(font_id);
}


int PANORAMA_CPP_GetMaxAscent(int font_id, int fontSize)
{
    return ffManager->getMaxGlyphAscent();
}

int PANORAMA_CPP_GetMaxDescent(int font_id, int fontSize)
{
    return ffManager->getMaxGlyphDescent();
}

void PANORAMA_CPP_SetHinting(HINTING_MODE hintingMode)
{
#ifndef ENABLE_TINY_PROFILE
#if (defined (ENABLE_DESKTOP_PROFILE)) ||  (!defined (PANORAMAV7FONT_USED))//let panorama V5 to use setGridFit() function
	if ((hintingMode >= HINTING_DISABLE) && (hintingMode <= HINTING_YALIGN))
	{
		ffManager->setGridFit((LLMGridFitEnum)convertHintingTable[hintingMode]);
	}
#endif
#endif
}

void PANORAMA_CPP_SetAutoKerning(void)
{

#ifdef GRAPHICS_SET_AUTO_KERNING
	ffManager->setAutoKerning(TRUE);
#endif

}

void PANORAMA_CPP_ClearMapFontToScript(int font_id)
{
	ffManager->clearMapFontToScript(font_id);
}

int PANORAMA_CPP_GetScriptID(LANGUAGE_ID langID)
{
	int scriptID = LLM_SCR_DEFAULT;
	scriptID = ConvertCoreLangaugeIdToPanoramaScript(langID);
	return scriptID;
}

void PANORAMA_CPP_RegisterPreprocessedData(int font_id,void *Predata)
{
	PROCESSED_FONT_DATA *data = (PROCESSED_FONT_DATA *)Predata;
	int count = 0;
	for(count=0; count < data->no_of_preprocessedData; count++)
	{
#ifdef ENABLE_OTF_PREPROCESSING
		if(data->processed_data[count].type == PREPROCESS_TYPE_OTF)
		{
			ffManager->setOTFCoverage((LLMCoverageRange *)data->processed_data[count].data, font_id);
		}
#endif
	}
}

void PANORAMA_CPP_SetUnicodeRange(void* unicodeRangeArr, int rangeArrLen)
{
#ifdef ENABLE_LLM_UNICODE_RANGE	
	ffManager->setUnicodeRangeFont((LLMUnicodeRange *)unicodeRangeArr, rangeArrLen);
#endif
}

#ifndef ENABLE_TINY_PROFILE

void PANORAMA_CPP_GetKerning (int font_id, USHORT left, USHORT right, int *xKern, int *yKern)
{
	int pairCnt = 0;
	T2K_KernPair *kp = NULL;

	if ((xKern != NULL) && (yKern != NULL))
	{
		*xKern = 0;
		*yKern = 0;
		
		kp = (T2K_KernPair *)ffManager->getKernPairs(&right, 1, left, &pairCnt);

	    if(kp != NULL)
	    {
	    		
	        F16Dot16 x = 0, y = 0;
	        LLM_TransformXFunits(ffManager, kp->xKern, &x, &y);

	        *xKern = x >> 16;
			*yKern = y >> 16;
	    }
	}	
}

#if (defined (ENABLE_DESKTOP_PROFILE)) ||  (!defined (PANORAMAV7FONT_USED))//let panorama V5 to use below functions
void PANORAMA_CPP_RenderChar (USHORT charToRender)
{
	ffManager->renderChar(0, 0, charToRender, 0);

}

int PANORAMA_CPP_GetCharMetrics(USHORT unicodeChar, GlyphMetrics *strMetrics)
{
    /*
     * Assumed that allready
     * 1 > font engine loaded
     * 2 > font loaded
     * 3 > basic font info set already
     */
    LLMGlyphMetrics  sMetrics = { 0 };
    /* for safety, set max. before laying out */
    /* but, it is blind setting */
    ffManager->setLogicalWidth(600);

    ffManager->layoutChar(unicodeChar, &sMetrics, 0);

    /*
     * For space character valid metrics is only adv.Width.
     * However for NDS Middleware Space character serves 
     * as the reference character for calculating the height.
     * So caculating the data from the font file.
     */
    if(unicodeChar == UNICODE_SPACE_CHAR_INDEX)
    {
        strMetrics->ascent = ffManager->getMaxGlyphAscent();
        strMetrics->descent = ffManager->getMaxGlyphDescent();
        strMetrics->height = strMetrics->ascent + strMetrics->descent;
    }
    else
    {
        strMetrics->height = sMetrics.height;
        strMetrics->ascent = sMetrics.ascent;
        strMetrics->descent = sMetrics.height - sMetrics.ascent;
    }
    strMetrics->advanceWidth = sMetrics.advanceWidth;
    strMetrics->leftSideBearing = sMetrics.leftSideBearing;
    strMetrics->width = sMetrics.advanceWidth;

    ffManager->setLogicalWidth(sMetrics.advanceWidth);
    return 0; /* OK */
}
#endif

#endif


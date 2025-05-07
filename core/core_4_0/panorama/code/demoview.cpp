
#if 1 /* KBR */

typedef unsigned char UBYTE;
typedef unsigned short USHORT;

typedef unsigned short int  USHORT;     /* Unsigned 16 bit quantity  */
typedef   signed short int   SHORT;     /* Signed   16 bit quantity  */
typedef unsigned long  int  ULONG;      /* Unsigned 32 bit quantity  */

#endif


/* KBR - panorama engine configuration */
#include "pano_cfg.h"

#include "llmanager.h"
#include "otfcolor.h"
#include "glyphobj.h"
#include "panormif.h"
#include "llmruniter.h"


/* The max unicode string length, 1K  */
#define MAX_UNICODE_LENGTH (1024)



/************************************************************************/

typedef enum
{
	/* 0x00 */	ASSAMESE = 0,
	/* 0x01 */	BENGALI,
	/* 0x02 */	MANIPURI,
	/* 0x03 */	HINDI,
	/* 0x04 */	KASHMIRI,
	/* 0x05 */	KONKANI,
	/* 0x06 */	MARATHI,
	/* 0x07 */	NEPALI,
	/* 0x08 */	SANSKRIT,
	/* 0x09 */	SINDHI,
	/* 0x0A */	GUJARATI,
	/* 0x0B */	GURMUKHI,
	/* 0x0C */	KANNADA,
	/* 0x0D */	MALAYALAM_OLD,
	/* 0x0E */	MALAYALAM_NEW,
	/* 0x0F */	ORIYA,
	/* 0x10 */	TAMIL,
	/* 0x11 */	TELUGU,
	/* 0x12 */	ENGLISH

} LANGUAGE_ID;

#define 	PLAIN_MASK			(0x01)	/* 0000 000x */
#define 	BOLD_MASK			(0x02)	/* 0000 00x0 */
#define 	ITALIC_MASK			(0x04)	/* 0000 0x00 */
#define 	UNDERLINE_MASK		(0x08)	/* 0000 x000 */
USHORT 		g_fb_color;

/************************************************************************/

LLManager *ffManager;
LLMRunIter *runIter = NULL;

USHORT g_string_width = 0;
USHORT g_string_height = 0;

UBYTE g_font_style = 0x00; /* default initial value */

LLMScriptName g_script = LLM_SCR_NONE;

LLM_MEM_BUF_TYPE *buffer;

UBYTE debug_str[100];

ULONG unicodeOffsetArray[MAX_EMPHASIS_SUPPORT];    /* Array to be registered with setOffsetArrayForCallback */

static bool chk_Emphasis = FALSE;                   /* Flag for Emphasis toggling */

/*******************************************************************************
 *
 *  Function Name : CovertCoreLangaugeIdToPanoramaScript
 *  Description   : Select panorama script id for the given language index
 *                  Now, Indian langauages are only added here.
 *
 *  Parameters    : ULONG core_lang_id - language id defined in core layer
 *  Changes       :
 *  Returns       : panorama script id.
 *
 ******************************************************************************/
static LLMScriptName CovertCoreLangaugeIdToPanoramaScript( ULONG core_lang_id )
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

	ffManager->setIndentValue(LLMRightIndent,0);
	ffManager->setStyle(LLMFontOverlined, 0);
	ffManager->setStyle(LLMFontOutlined, 0);
	ffManager->setStyle(LLMFontStrikethrough, 0);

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


	/* set foreground color */

#if 0
	if(!g_fb_color){
	ffManager->setForeGroundColor(foreColor, foreColor, foreColor);

		/* set background color */
	ffManager->setBackGroundColor(backColor, backColor, backColor);
	g_fb_color = 1;
	}
#endif

	ffManager->setForeGroundColor(foreColor, foreColor, foreColor);
	ffManager->setBackGroundColor(backColor, backColor, backColor);

	ffManager->setSize(fontSize);

	switch(char_set)
	{
		case 0x11: /*CHARSET_UNICODE*/
			ffManager->setInputFormat(LLMInputFormatUnicode);
			break;

		case 0x00: /*CHARSET_ANSI*/
			ffManager->setInputFormat(LLMInputFormatASCII);
			break;
	}



	t_script = LLM_SCR_DEVANAGARI;
	if (t_script != g_script)
	{
		ffManager->mapFontToScript( font_id, t_script);
		/* update the backup for next checking */
		g_script = t_script;
	}


	return 0; /* OK */
}

/********************************************************************************/

/*
 * calculate string width for given unicode charecter
 * Also it set the same in engine for further rendering
 */
int PANORAMA_CPP_UpdateStringWidth(UBYTE *string,
								USHORT *width,
								USHORT *height)
{
	/*
	 * Assumed that allready
	 * 1 > font engine loaded
	 * 2 > font loaded
	 * 3 > basic font info set already
	 */


	/* for safety, set max. before laying out */
	/* but, it is blind setting */
	ffManager->setLogicalWidth(600);

	/* Bitstreaqm advices that measurestring will internally call layout string.
	 * so, here we no need to make a another call
	 */
#if 0
	/* load string */
	ffManager->layoutString(0, 0,(UBYTE*)string);
#endif

	/*
	 * WARNING: panorama "measureString" only for unicode string.
	 * For English, need to check it
	 */

	/* find string width */

	*width = g_string_width = ffManager->measureString((UBYTE*)string, -1);

    uint32 uniOffset;
    runIter = ffManager->getRunIter(0,0,0,&uniOffset,runIter,0);
	/* string height */
	*height = g_string_height = ffManager->getMaxGlyphHeight();

	*height = *height + 1; /* To Remove the Underlining Problem */

	/* buffer w == string w */
	ffManager->setLogicalWidth(g_string_width);



	return 0; /* OK */
}

/********************************************************************************/
/*
 * calculate (unicode) char width for given unicode charecter
 */

int PANORAMA_CPP_GetCharWidth(UBYTE *uni_char,
								UBYTE *width,
								UBYTE *height)
{
	LLMGlyphMetrics metrics = {0};
	LLMSyllableMetrics syllableInfo;
	/* Jatinder- Layout call is not required here */
	runIter->getCurSyllableMetrics(&syllableInfo);
	*width = syllableInfo.width;
	*height = syllableInfo.height;
	runIter->getNextSyllable();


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
	ffManager->registerNewRunCallback(&unicodeCallback, emphasis_col);        /* Registering the function for Unicode Callback feature */
	ffManager->setOffsetArrayForCallback(unicodeOffsetArray, arr_length);     /* Registering the Array for Unicode Callback feature */

	chk_Emphasis = FALSE;                                                     /* Resetting the chk_Emphasis flag for each line */
}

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


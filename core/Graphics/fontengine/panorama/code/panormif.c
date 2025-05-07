
/*
 * PANORAMA font Integration Layer
 *
 * This layer is implemented with intension
 * 1 > to give C program layer for CPP panorama APIs
 * 2 > to hide core data types inside panorama engine
 * 3 > to hide panorama datatypes inside core layer
 */

 /* Changes done in Panorama Code */
 /*
	CQ178000 - Renamed ReadByte() to Panorama_Readbyte. (Pfrread.c, Pfrread.h)
	CQ174460 - In renderLayoutLine(), clearArea() uses the complete area (LLmanager.cpp)
		   Added font style support in PANORAMA_CPP_SetFontInfo(). (Demoview.cpp)
 */

#include "type.h"
#include "apitype.h"
#include "apigui.h"
#include "ucos.h"
#include "davinciapi.h"
#include "panofontif.h"
#include "davinciheap.h"
#include "string.h"
#include "pano_cfg.h"

/* Max. no of font that can be registered in panorama engine */
/* This validation is just as per given demo!! */

/* no. of font files registered so for; max only 5 */
static BYTE fontIDList[GRAPHICS_MAX_NUMBER_OF_SCALABLE_FONTS] = {0x7F};
static signed char fontIndex = -1;


/****************************************************************************/

/* Function prototypes  */
extern void *GUIMalloc(size_t size);
extern void GUIFree(void *memblock);

ULONG  unicodeOffsetArray[MAX_EMPHASIS_SUPPORT];

static void initialiseFontIdList(void);

/*******************************************************************************
 *
 *  Function Name : ConVert8bppTo4Bpp
 *  Description   : To Convert 8BPP BITMAP to 4BPP BITMAP
 *                 : with font shadowing as specified within an FFS_EXT font.
 *  Parameters    : src 	source bitmap structure to be covnerted
 *                : dest 	destination bitmap structure to be
 *                :
 *  Returns       : Nothing.
 *
 ******************************************************************************/
static void Convert8bppTo4Bpp ( BITMAP *src, BITMAP *dest)
{
	ULONG h, w, curs=0, curt=0;

	UBYTE *p_src, *p_dest;

	dest->compression = BMP_CMPR_NONE;
	dest->height =src->height;
	dest->width = src->width;
	dest->bits_per_pixel = src->bits_per_pixel;
	dest->data = (UBYTE*)GUIMalloc ((size_t)(dest->height * dest->width));

	/* since data filed is const, we are using pointer to change thier content */
	p_dest = (UBYTE*)(dest->data);
	p_src = (UBYTE*)(src->data);

	for(h=0;h<dest->height;h++)
	{
		for (w=0;w<dest->width;w+=2 )
		{
			p_dest [curt]= (p_src[curs]<<4)|(p_src[curs+1]);
			curs+=2; ++curt;
		}
	}
}

/*******************************************************************************
 *
 *  Function Name : PANORAMA_RegisterFont
 *  Description   :
 *                :
 *  Parameters    :
 *                :
 *                :
 *  Returns       :
 *
 ******************************************************************************/

STATUS PANORAMA_RegisterFont(CORE_FONT *font)
{
	STATUS status = NOT_OK;
	BYTE cnt = 0;


	/* check for duplicate font id */
	if (fontIndex < GRAPHICS_MAX_NUMBER_OF_SCALABLE_FONTS)
	{

		for(cnt =0; cnt < GRAPHICS_MAX_NUMBER_OF_SCALABLE_FONTS; cnt++ )
		{
			if(fontIDList[cnt] == 0x7F)
			{
				fontIDList[cnt] = cnt ;
			      font->font_ptr.pano_font->font_id = cnt;
				break;
			}
		}
		/* load font file */
		PANORAMA_CPP_SetFont ( font->font_ptr.pano_font->font_id,
							font->font_ptr.pano_font->font,
							font->font_ptr.pano_font->font_size);

		++fontIndex; /* keep registered font count */

		status = OK;
		/* add debug; inform user */
	}

	return status;
}

/*******************************************************************************
 *
 *  Function Name : PANORAMA_UnregisterFont
 *  Description   :
 *                :
 *  Parameters    :
 *                :
 *                :
 *  Returns       :
 *
 ******************************************************************************/


STATUS PANORAMA_UnregisterFont(CORE_FONT *font)
{
	/* still some font is there to unregister */
	if ( fontIndex != -1)
	{
		PANORAMA_CPP_RemoveFont(font->font_ptr.pano_font->font_id);
		fontIDList[font->font_ptr.pano_font->font_id] = 0x7F;

		--fontIndex; /* keep registered font count */
	}

	return OK;
}
int PANORAMA_GetStringMetrics( UBYTE string[], const FONT_FORMAT *font, BITMAP *text_bitmap, USHORT fitWidth, UBYTE suffix[], GlyphMetrics *glyphMetrics)
{
    STATUS status = 0;
    USHORT width=0;
    /*last 2 bytes for null character*/
    static UBYTE UnicodeStr[UNICODE_STR_BUFFER_LENGTH + 2] = {0};
    FONT_EMPHASIS emphasis_col = {0};
    USHORT no_of_Emp_indx=0;

    if ( text_bitmap->bits_per_pixel == BPP2 || text_bitmap->bits_per_pixel == BPP1)
    {
        return 1; /* NOT_OK */
    }

    text_bitmap->compression = BMP_CMPR_NONE;
    /*last 2 bytes for null character*/
    memset(UnicodeStr, 0, UNICODE_STR_BUFFER_LENGTH + 2);
    memset(unicodeOffsetArray, 0, MAX_EMPHASIS_SUPPORT);


    PANORAMA_CPP_SetFontInfo (font->core_font->font_ptr.pano_font->font_id,
                                                                            font->core_font->font_ptr.pano_font->language_id,
                                                                            font->core_font->char_set,
                                                                            font->point_size,
                                                                            font->fg_colour,
                                                                            font->bg_colour,
                                                                            font->font_style,
                                                                            font->justification,
                                                                            font->line_spacing);

    /* revert the unicode char for endian problem */
    {
        int cnt = 0;
        int	offset_arr_index=0,UnicodeStr_index=0;

        while(!(string[cnt]== 0 && string[cnt+1]== 0) && (cnt < UNICODE_STR_BUFFER_LENGTH))
        {
            /* Checking for the Special Character i.e.	DVB_EMPHASIS_ON_DB and DVB_EMPHASIS_OFF_DB */
            /* if it is a special character.. skip it */
            if ((string[cnt]== (UBYTE)((DVB_EMPHASIS_ON_DB & 0xFF00) >> 8)) && ((string[cnt+1]== (UBYTE)((DVB_EMPHASIS_ON_DB & 0x00FF))) || (string[cnt+1]== (UBYTE)((DVB_EMPHASIS_OFF_DB & 0x00FF)))))
            {
                if(offset_arr_index  < MAX_EMPHASIS_SUPPORT)
                {
                    unicodeOffsetArray[offset_arr_index] = UnicodeStr_index/2;
                    no_of_Emp_indx = ++offset_arr_index;
                }
            }
            else
            {
                /* Do not do the endianness conversion for MHDK */
                UnicodeStr[UnicodeStr_index] = string[cnt];
                UnicodeStr[UnicodeStr_index+1] = string[cnt + 1];
                UnicodeStr_index += 2;
            }
            cnt += 2;

        }
    }

    emphasis_col.fg_colour = font->fg_colour;
    emphasis_col.bg_colour = font->bg_colour;
    emphasis_col.emphasis_fg = font->emphasis_fg;
    emphasis_col.emphasis_bg = font->emphasis_bg;

    /**Register the call back array and function for Emphasis **/
    /** Passing the number of elements in Registered array(i.e unicodeOffsetArray) and the colour info structure**/
    PANORAMA_Reg_Emphasis( no_of_Emp_indx ,(void *)&emphasis_col);

    PANORAMA_CPP_GetStringMetrics (UnicodeStr, fitWidth,suffix, glyphMetrics);

    /* For BPP4, width is made even */
    if ( text_bitmap->bits_per_pixel == BPP4)
    {
        if ( width % 2 == 1 )
        {
            width-= 1;
        }
    }

    return status;
}

int PANORAMA_GetStringMetrics_TrueColor( UBYTE string[], const FONT_FORMAT_TRUECOLOUR *font, BITMAP *text_bitmap, USHORT fitWidth, UBYTE suffix[], GlyphMetrics *glyphMetrics)
{
    STATUS status = 0;
    USHORT width=0;
    /*last 2 bytes for null character*/
    static UBYTE UnicodeStr[UNICODE_STR_BUFFER_LENGTH + 2] = {0};
    FONT_EMPHASIS emphasis_col = {0};
    USHORT no_of_Emp_indx=0;

    if ( text_bitmap->bits_per_pixel == BPP2 || text_bitmap->bits_per_pixel == BPP1)
    {
        return 1; /* NOT_OK */
    }

    text_bitmap->compression = BMP_CMPR_NONE;
    /*last 2 bytes for null character*/
    memset(UnicodeStr, 0, UNICODE_STR_BUFFER_LENGTH + 2);
    memset(unicodeOffsetArray, 0, MAX_EMPHASIS_SUPPORT);

    PANORAMA_CPP_SetFontInfo_TrueColor (font->core_font->font_ptr.pano_font->font_id,
                                                                            font->core_font->font_ptr.pano_font->language_id,
                                                                            font->core_font->char_set,
                                                                            font->point_size,
                                                                            font->fg_colour,
                                                                            font->bg_colour,
                                                                            font->font_style,
                                                                            font->justification,
                                                                            font->line_spacing,
                                                                            font->edgeEffect.boarderColor1,
                                                                            font->edgeEffect.boarderColor2,
                                                                            font->edgeEffect.boarderThickness_x,
                                                                            font->edgeEffect.boarderThickness_y);


    /* revert the unicode char for endian problem */
    {
        int cnt = 0;
        int     offset_arr_index=0,UnicodeStr_index=0;

        while(!(string[cnt]== 0 && string[cnt+1]== 0) && (cnt < UNICODE_STR_BUFFER_LENGTH))
        {
            /* Checking for the Special Character i.e.  DVB_EMPHASIS_ON_DB and DVB_EMPHASIS_OFF_DB */
            /* if it is a special character.. skip it */
            if ((string[cnt]== (UBYTE)((DVB_EMPHASIS_ON_DB & 0xFF00) >> 8)) && ((string[cnt+1]== (UBYTE)((DVB_EMPHASIS_ON_DB & 0x00FF))) || (string[cnt+1]== (UBYTE)((DVB_EMPHASIS_OFF_DB & 0x00FF)))))
            {
                if(offset_arr_index  < MAX_EMPHASIS_SUPPORT)
                {
                    unicodeOffsetArray[offset_arr_index] = UnicodeStr_index/2;
                    no_of_Emp_indx = ++offset_arr_index;
                }
            }
            else
            {
                /* Do not do the endianness conversion for MHDK */
                UnicodeStr[UnicodeStr_index] = string[cnt];
                UnicodeStr[UnicodeStr_index+1] = string[cnt + 1];
                UnicodeStr_index += 2;
            }
            cnt += 2;

        }
    }

    emphasis_col.fg_colour = font->fg_colour;
    emphasis_col.bg_colour = font->bg_colour;
    emphasis_col.emphasis_fg = font->emphasis_fg;
    emphasis_col.emphasis_bg = font->emphasis_bg;

    /**Register the call back array and function for Emphasis **/
    /** Passing the number of elements in Registered array(i.e unicodeOffsetArray) and the colour info structure**/
    PANORAMA_Reg_Emphasis( no_of_Emp_indx ,(void *)&emphasis_col);

    PANORAMA_CPP_GetStringMetrics (UnicodeStr, fitWidth,suffix, glyphMetrics);

    /* For BPP4, width is made even */
    if ( text_bitmap->bits_per_pixel == BPP4)
    {
        if ( width % 2 == 1 )
        {
            width-= 1;
        }
    }

    return status;
}

/*******************************************************************************
 *
 *  Function Name : PANORAMA_RenderText
 *  Description   :
 *                :
 *  Parameters    :
 *                :
 *                :
 *  Returns       :
 *
 ******************************************************************************/
int PANORAMA_RenderText(UBYTE string[], const FONT_FORMAT *font, BITMAP *text_bitmap, USHORT fitWidth,
                        UBYTE suffix[], GlyphMetrics *glyphMetrics)
{
	STATUS status = 0;
	 void *scratch = NULL;
	 int scratchSize = 0;

	daVinciHEAP_getScratchSpace(&scratch, &scratchSize);
	 if(scratch == NULL)
	 {
	        return ERR_DAVINCI_NOMEM;
	 }
	 memset(scratch, 0, scratchSize);
	 text_bitmap->bits_per_pixel = BPP8 ;
	 text_bitmap->data = scratch;

    status = PANORAMA_GetStringMetrics((UBYTE*)string, font, text_bitmap, fitWidth, (UBYTE*)suffix, glyphMetrics);

	  /* For BPP4, width is made even */
	if ( text_bitmap->bits_per_pixel == BPP4)
	{
        if(glyphMetrics->advanceWidth % 2 == 1)
	    {
            glyphMetrics->advanceWidth -= 1;
	    }
	}
		text_bitmap->width = glyphMetrics->width;
		text_bitmap->height = glyphMetrics->height;
		if  ((text_bitmap->width * text_bitmap->height) > scratchSize)
		{
		   return ERR_DAVINCI_NOMEM;    /* Bitmap greater than scratch space. */
		}
		PANORAMA_CPP_LoadBuffer((UBYTE*)text_bitmap->data, glyphMetrics->width, glyphMetrics->height);
		PANORAMA_CPP_RenderText ( );
		if ( text_bitmap->bits_per_pixel == BPP4 )
		{
			BITMAP	dest, temp;

			Convert8bppTo4Bpp (text_bitmap, &dest);

			/* update orginal buffer */
			temp 		= *text_bitmap;
			*text_bitmap	= dest;

			/* free the buffer created for covnertion */
			GUIFree((void*)temp.data);
		}

		status = ERR_DAVINCI_OK; /* OK */

	return status;
}

int PANORAMA_RenderText_TrueColor(UBYTE string[], const FONT_FORMAT_TRUECOLOUR *font, BITMAP *text_bitmap, USHORT fitWidth,
                        UBYTE suffix[], GlyphMetrics *glyphMetrics)
{
    STATUS status = 0;
    void *scratch = NULL;
    int scratchSize = 0;

    daVinciHEAP_getScratchSpace(&scratch, &scratchSize);
    if(scratch == NULL)
    {
        return ERR_DAVINCI_NOMEM;
    }
    memset(scratch, 0, scratchSize);

    text_bitmap->bits_per_pixel = BPP32 ;
    text_bitmap->data = scratch;

    status = PANORAMA_GetStringMetrics_TrueColor((UBYTE*)string, font, text_bitmap, fitWidth, (UBYTE*)suffix, glyphMetrics);

    text_bitmap->width = glyphMetrics->width;
    text_bitmap->height = glyphMetrics->height;
    if  ((text_bitmap->width * text_bitmap->height * 4) > scratchSize)//text_bitmap->width * text_bitmap->height * 4 to be checked
    {
        return ERR_DAVINCI_NOMEM;    /* Bitmap greater than scratch space. */
    }

    PANORAMA_CPP_LoadBuffer((UBYTE*)text_bitmap->data, glyphMetrics->width, glyphMetrics->height);
    PANORAMA_CPP_RenderText ( );

    status = ERR_DAVINCI_OK; /* OK */

    return status;
}

void PANORAMA_SetAntialiasingMode(ULONG core_mode)
{
    PANORAMA_CPP_SetAntialiasingMode(core_mode);
}

void PANORAMA_MapFontToScript(UBYTE fontId,int scriptID)
{
    PANORAMA_CPP_MapFontToScript(fontId,scriptID);
}

void PANORAMA_SetDefaultScriptFont(UBYTE fontId)
{
    PANORAMA_CPP_SetDefaultScriptFont(fontId);
}
void PANORAMA_LoadFontEngine( void )
{
    PANORAMA_CPP_LoadFontEngine( );
    initialiseFontIdList();
}
/****************************************************************************/

int     PANORAMA_SetFontInfo (int font_id, ULONG lang_id, UBYTE char_set, USHORT fontSize,  UBYTE foreColor,
                                                    UBYTE backColor, UBYTE font_style, UBYTE justification, UBYTE line_spacing)
{
    /* TODO: This function is called only from panoramaFontEngine_getFontMetrics(). border thickness is not taken care in this flow right now. If required in future, Enhance this function to call PANORAMA_CPP_SetFontInfo_TrueColor() to set the border params as well. OR implement new panoramaFontEngine_getFontMetricsTrueColor() function similar to panoramaFontEngine_getStringMetricsTrueColor*/
    return PANORAMA_CPP_SetFontInfo (font_id, lang_id, char_set, fontSize, foreColor, backColor, font_style, justification, line_spacing );
}

int PANORAMA_GetMaxAscent(int font_id, int fontSize)
{
    return PANORAMA_CPP_GetMaxAscent(font_id, fontSize);
}

int PANORAMA_GetMaxDescent(int font_id, int fontSize)
{
    return PANORAMA_CPP_GetMaxDescent(font_id, fontSize);
}

void PANORAMA_SetHinting(HINTING_MODE hintingMode)
{
    PANORAMA_CPP_SetHinting(hintingMode);
}

static void initialiseFontIdList(void)
{
	memset(fontIDList, 0x7F, GRAPHICS_MAX_NUMBER_OF_SCALABLE_FONTS);
}
void PANORAMA_ClearMapFontToScriptList(void)
{
    BYTE cnt = 0;
    for(cnt = 0; cnt < GRAPHICS_MAX_NUMBER_OF_SCALABLE_FONTS; cnt++)
    {
        if(fontIDList[cnt] != 0x7F)
        {
            PANORAMA_CPP_ClearMapFontToScript(fontIDList[cnt]);
        }
    }
}

int PANORAMA_GetScriptID(LANGUAGE_ID languageId)
{
   return PANORAMA_CPP_GetScriptID(languageId);
}

void PANORAMA_SetAutoKerning(void)
{
    PANORAMA_CPP_SetAutoKerning();
}

void PANORAMA_RegisterPreprocessedData(int font_id,void *preData)
{
    PANORAMA_CPP_RegisterPreprocessedData(font_id,preData);
}

int PANORAMA_SetUnicodeRange(DavinciFontUnicodeRangeInfo unicodeRangeInfo)
{
    STATUS status = 0;
    PANORAMA_CPP_SetUnicodeRange( unicodeRangeInfo.unicodeRangeArray, unicodeRangeInfo.rangeArraySize);
    status = ERR_DAVINCI_OK;
    return status;
}

#ifndef ENABLE_TINY_PROFILE
int PANORAMA_GetKerning (int font_id, USHORT left, USHORT right)
{
	int32_t xKern = 0;
	int32_t yKern = 0;
	
	PANORAMA_CPP_GetKerning(font_id, left, right, &xKern, &yKern);

	return xKern;
}

#if (defined (ENABLE_DESKTOP_PROFILE)) ||  (!defined (PANORAMAV7FONT_USED))
int PANORAMA_RenderChar(USHORT unicodeChar, const FONT_FORMAT *font, BITMAP *text_bitmap, GlyphMetrics *glyphMetrics)
{
    STATUS status = 0;
    void *scratch = NULL;
    int scratchSize = 0;

    daVinciHEAP_getScratchSpace(&scratch, &scratchSize);
    if(scratch == NULL)
    {
        return ERR_DAVINCI_NOMEM;
    }
    
    memset(scratch, 0, scratchSize);
    text_bitmap->bits_per_pixel = BPP8 ;
    text_bitmap->data = scratch;

    status = PANORAMA_GetCharMetrics(unicodeChar, font, text_bitmap, glyphMetrics);

	text_bitmap->width = glyphMetrics->width;
	text_bitmap->height = glyphMetrics->height;

    if  ((text_bitmap->width * text_bitmap->height) > scratchSize)
    {
        return ERR_DAVINCI_NOMEM;    /* Bitmap greater than scratch space. */
    }
    
    PANORAMA_CPP_LoadBuffer((UBYTE*)text_bitmap->data, glyphMetrics->width, glyphMetrics->height);
    PANORAMA_CPP_RenderChar(unicodeChar);

	return ERR_DAVINCI_OK;
}

int PANORAMA_GetCharMetrics( USHORT unicodeChar, const FONT_FORMAT *font, BITMAP *text_bitmap, GlyphMetrics *glyphMetrics)
{
    STATUS status = 0;

    text_bitmap->compression = BMP_CMPR_NONE;

    /* TODO: border thickness is not taken care in this flow since panoramafont_render_char() function itself is not used today. Call PANORAMA_CPP_SetFontInfo_TrueColor() for bordered character, if required in future. */
    PANORAMA_CPP_SetFontInfo (font->core_font->font_ptr.pano_font->font_id,
                                font->core_font->font_ptr.pano_font->language_id,
                                font->core_font->char_set,
                                font->point_size,
                                font->fg_colour,
                                font->bg_colour,
                                font->font_style,
                                font->justification,
                                font->line_spacing);

    PANORAMA_CPP_GetCharMetrics (unicodeChar, glyphMetrics);

    return status;
}
#endif

#endif

/****************************************************************************/



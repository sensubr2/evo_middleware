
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
#include "panormif.h"
#include "ucos.h"

/* Max. no of font that can be registered in panorama engine */
/* This validation is just as per given demo!! */
#define MAX_PANORAMA_FONT (5)

/* no. of font files registered so for; max only 5 */
static signed char font_index = -1;


/****************************************************************************/

/* Function prototypes  */
extern void *GUIMalloc(size_t size);
extern void GUIFree(void *memblock);



extern ULONG unicodeOffsetArray[];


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
	STATUS status;

	/* avoid loading engine multiple times */

	if (font_index == -1)
	{
		/* load font engine */
		PANORAMA_CPP_LoadFontEngine ( );
	}

	/* check for duplicate font id */
	if (font_index < MAX_PANORAMA_FONT)
	{


		/* load font file */
		PANORAMA_CPP_SetFont ( font->font_ptr.pano_font->font_id,
							font->font_ptr.pano_font->font,
							font->font_ptr.pano_font->font_size);

		++font_index; /* keep registered font count */

		status = 0; /*OK*/
	}
	else
	{
		/* add debug; inform user */
		status = 1; /* NOT_OK*/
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
	if ( font_index != -1)
	{
		PANORAMA_CPP_RemoveFont(font->font_ptr.pano_font->font_id);

		--font_index; /* keep registered font count */
	}

	/* if all fonts all removed, delete engine itself */
	if ( font_index == -1)
	{
		PANORAMA_CPP_UnloadFontEngine();
	}

	return 0; /* OK */
}

/*******************************************************************************
 *
 *  Function Name : PANORAMA_GetStringWidth
 *  Description   :
 *                :
 *  Parameters    :
 *                :
 *                :
 *  Returns       :
 *
 ******************************************************************************/


STATUS PANORAMA_GetStringWidth(UBYTE *string,
						const FONT_FORMAT *format,
						USHORT *width )
{
	USHORT height; /* not used */
	UBYTE temp;

	USHORT i = 0;

	PANORAMA_CPP_SetFontInfo (format->core_font->font_ptr.pano_font->font_id,
							format->core_font->font_ptr.pano_font->language_id,
							format->core_font->char_set,
							format->point_size,
							format->fg_colour,
							format->bg_colour,
							format->font_style,
							format->justification,
							format->line_spacing);
	while(!(string[i]== 0 && string[i+1]== 0))
		{
			temp = string[i];
			string[i] = string[i+1];
			string[i+1] = temp;
			i += 2;
	    }

	/* let to estimate string width */
	PANORAMA_CPP_UpdateStringWidth((UBYTE*)string, width, &height);

	return 0; /* OK */
}

/*******************************************************************************
 *
 *  Function Name : PANORAMA_GetCharWidth
 *  Description   :
 *                :
 *  Parameters    :
 *                :
 *                :
 *  Returns       :
 *
 ******************************************************************************/


STATUS PANORAMA_GetCharWidth(const UBYTE *uni_char,
						const FONT_FORMAT *format,
						UBYTE *width )
{
	UBYTE height; /* not used */

	PANORAMA_CPP_GetCharWidth((UBYTE*)uni_char, width, &height);

#if 0
#ifdef DEBUG_STRINGS_TO_RS232

	CoreDebug("Getchar: ");
	ptr_test = uni_char;
	while(*ptr_test++){
		CoreDebug("%c",*ptr_test);


	}

	CoreDebug("GetcharWidth: %d",
			*width
			);
#endif
#endif

	return 0; /* OK */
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


int PANORAMA_RenderText ( /*const*/ UBYTE string[],
								const FONT_FORMAT *font,
								BITMAP *text_bitmap )
{
	STATUS status;
	USHORT width;
	USHORT height;
	UBYTE UnicodeStr[UNICODE_STR_LENGTH];
	FONT_EMPHASIS emphasis_col = {0};
	USHORT no_of_Emp_indx=0;

   	if ( text_bitmap->bits_per_pixel == BPP2 || text_bitmap->bits_per_pixel == BPP1)
   	{
   		return 1; /* NOT_OK */
   	}

    text_bitmap->compression = BMP_CMPR_NONE;

	memset(UnicodeStr, 0, UNICODE_STR_LENGTH);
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
		int index = 0;
		int	offset_arr_index=0,UnicodeStr_index=0;
		UBYTE temp;

		while(!(string[index]== 0 && string[index+1]== 0))
		{
			/* Checking for the Special Character i.e.	DVB_EMPHASIS_ON_DB and DVB_EMPHASIS_OFF_DB */
			/* if it is a special character.. skip it */
		if ((string[index]== (UBYTE)((DVB_EMPHASIS_ON_DB & 0xFF00) >> 8)) && ((string[index+1]== (UBYTE)((DVB_EMPHASIS_ON_DB & 0x00FF))) || (string[index+1]== (UBYTE)((DVB_EMPHASIS_OFF_DB & 0x00FF)))))
			{
				unicodeOffsetArray[offset_arr_index] = UnicodeStr_index/2;
				no_of_Emp_indx = ++offset_arr_index;
			}
			/* Not a Special Character */
			/* revert for endian problem */
		else
			{
			UnicodeStr[UnicodeStr_index] = string[index+1];
			UnicodeStr[UnicodeStr_index+1] = string[index];
			UnicodeStr_index += 2;
			}
		index += 2;
		}
	}

	emphasis_col.fg_colour 		= font->fg_colour;
	emphasis_col.bg_colour 		= font->bg_colour;
	emphasis_col.emphasis_fg	= font->emphasis_fg;
	emphasis_col.emphasis_bg	= font->emphasis_bg;

	/**Register the call back array and function for Emphasis **/
	/** Passing the number of elements in Registered array(i.e unicodeOffsetArray) and the colour info structure**/
	PANORAMA_Reg_Emphasis( no_of_Emp_indx ,(void *)&emphasis_col);

	PANORAMA_CPP_UpdateStringWidth(UnicodeStr, &width, &height);

	/* For BPP4, width is made even */
	if ( text_bitmap->bits_per_pixel == BPP4)
	{
		if ( width % 2 == 1 )
		{
			width -= 1;
		}
	}



	text_bitmap->data = NULL;
	text_bitmap->data = GUIMalloc((size_t)width * (size_t)height);
	text_bitmap->width = width;
	text_bitmap->height = height;



 	if (text_bitmap->data)
	{


		PANORAMA_CPP_LoadBuffer((UBYTE*)text_bitmap->data, width, height);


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

		status = 0; /* OK */
	}
	else
	{
		status = 1; /* NOT_OK */
	}

	return status;
}


/****************************************************************************/



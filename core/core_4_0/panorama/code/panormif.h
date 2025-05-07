
#ifndef __PANORAMA_INTERFACE_H__

	#define __PANORAMA_INTERFACE_H__

#ifdef __cplusplus
extern "C" {            /* Assume C declarations for C++ */
#endif  /* __cplusplus */

 /* Function prototypes */


/*
 * i/f to be called one time
 */

int  PANORAMA_CPP_LoadFontEngine (void );
void PANORAMA_CPP_UnloadFontEngine (void );

/*
 * i/f to be called call once for each font
 */
int PANORAMA_CPP_SetFont ( int font_id,		 /* The font ID at which the font should be set */
					   const UBYTE *pChar,	 /* byte array, having the font in binary form */
					   ULONG font_size);	 /* The length of font byte array */

int PANORAMA_CPP_RemoveFont ( USHORT ui16Index);


/*
 * i/f to be called for each string drawing
 */
int PANORAMA_CPP_SetFontInfo (int font_id,
							ULONG lang_id,
							UBYTE char_set,
							USHORT fontSize,
							UBYTE foreColor,
							UBYTE backColor,
							UBYTE font_style,
							UBYTE justification,
							UBYTE line_spacing);


/*********** For Emphasis Support *****************/


/* * Structure used to pass the colour info to unicodeCallback * */
typedef struct
{
    UBYTE bg_colour;
    UBYTE fg_colour;
    UBYTE emphasis_bg;
    UBYTE emphasis_fg;
} FONT_EMPHASIS;

#define UNICODE_STR_LENGTH  (1024)			

#define MAX_EMPHASIS_SUPPORT  (100)

/** Function used to Register the call back array and function for Emphasis **/
void PANORAMA_Reg_Emphasis(USHORT arr_length ,void *emphasis_col);


/***********************************************/

int PANORAMA_CPP_RenderText (void);

int PANORAMA_CPP_LoadBuffer(UBYTE *string,
								USHORT width,
								USHORT height);

int PANORAMA_CPP_UnloadBuffer(void);

int PANORAMA_CPP_UpdateStringWidth(UBYTE *string, USHORT *width, USHORT *height);
int PANORAMA_CPP_GetCharWidth(UBYTE *uni_char, UBYTE *width, UBYTE *height);


/* internal - used in demo code only */
int PANORAMA_CPP_GetCurrentStringHeight(void);
int PANORAMA_CPP_GetCurrentStringWidth(void);

/*************************************************************/
/* temp. i/f for EPG */
void PANORAMA_UTIL_ConvertRawUnicodeString(UBYTE * ui8charBufer,
									  USHORT unicodeString[],
									  USHORT length);
/*************************************************************/

#ifdef __cplusplus
}
#endif

#endif /* __PANORAMA_INTERFACE_H__ */

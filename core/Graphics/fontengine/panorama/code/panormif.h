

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
                                                        UBYTE borderThickness_y);

/* * Structure used to pass the colour info to unicodeCallback * */
typedef struct
{
    UBYTE bg_colour;
    UBYTE fg_colour;
    UBYTE emphasis_bg;
    UBYTE emphasis_fg;
} FONT_EMPHASIS;

typedef struct tagDavinciGlyphMetrics
{
	/**
	 * Width of the character.
	 */
	USHORT width;

	/**
	 * Height of the character.
	 */
	USHORT height;

	/**
	 * Advancewidth of the character.
	 */
	USHORT advanceWidth;

	/**
	 * Leftside-Bearing of the char. Can be Negative too.
	 */
	SHORT leftSideBearing;

	/**
	 * Ascent of a character.
	 */
	USHORT ascent;

	/**
	 * Descent of a character. Can be negative too.
	 */
	SHORT descent;

}GlyphMetrics;

typedef enum
{
    HINTING_DISABLE,
    HINTING_ENABLE,
    HINTING_AUTO,
    HINTING_YALIGN
}HINTING_MODE;

#ifdef CUSTOM_MAX_STRING_BUFFER_SIZE
#define UNICODE_STR_BUFFER_LENGTH  CUSTOM_MAX_STRING_BUFFER_SIZE
#else
#define UNICODE_STR_BUFFER_LENGTH 4095
#endif 
#define SUFFIX_STR_LENGTH  (8)
#define MAX_EMPHASIS_SUPPORT  100

/** Function used to Register the call back array and function for Emphasis **/
void PANORAMA_Reg_Emphasis(USHORT arr_length ,void *emphasis_col);


/***********************************************/

int PANORAMA_CPP_RenderText (void);

int PANORAMA_CPP_LoadBuffer(UBYTE *string,
								USHORT width,
								USHORT height);

int PANORAMA_CPP_UnloadBuffer(void);
int PANORAMA_CPP_GetStringMetrics(UBYTE *string, USHORT fitWidth,UBYTE *suffix, GlyphMetrics *strMetrics);
/* internal - used in demo code only */
int PANORAMA_CPP_GetCurrentStringHeight(void);
int PANORAMA_CPP_GetCurrentStringWidth(void);
void PANORAMA_CPP_SetAntialiasingMode(ULONG core_mode);
void PANORAMA_CPP_MapFontToScript(int font_id,int scriptID);
void PANORAMA_CPP_SetDefaultScriptFont(int font_id);

int PANORAMA_CPP_GetMaxAscent(int font_id, int fontSize);
int PANORAMA_CPP_GetMaxDescent(int font_id, int fontSize);
void PANORAMA_CPP_SetHinting(HINTING_MODE hintingMode);
void PANORAMA_CPP_ClearMapFontToScript(int font_id);
int PANORAMA_CPP_GetScriptID(LANGUAGE_ID langID);
void PANORAMA_CPP_SetAutoKerning(void);

void PANORAMA_CPP_RegisterPreprocessedData(int font_id,void *preData);

void PANORAMA_CPP_GetKerning (int font_id, USHORT left, USHORT right, int *xKern, int *yKern);

void PANORAMA_CPP_RenderChar (USHORT charToRender);

int PANORAMA_CPP_GetCharMetrics(USHORT unicodeChar, GlyphMetrics *strMetrics);

void PANORAMA_CPP_SetUnicodeRange(void* unicodeRangeArr, int rangeArrLen);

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

/* PANORAMAFONT_USED */


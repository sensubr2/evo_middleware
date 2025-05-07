/*****************************************************************************
*
*  Project Name        :    
*  Task/Module Name :    
*  File Name           :    bz_font_api.c
*  Author              :    
*  Originated          :
*
*  Description         :
*                      :
*
******************************************************************************
*
*  Modification History
*  --------------------
*  Issue    Author   Date     Time     Comment
*
*  $Revision:   1.0  $$Author:   balagurur  $$Date:   Feb 23 2007 13:10:40  $
*
******************************************************************************/
#ifdef BORAZONEFONT_USED
#include "bzfontif.h"

int bz_load_font(CORE_FONT *font)
{
	return load_font(font);
}

int bz_get_string_width(int font_index, unsigned char *unicode_string){
	int string_width;
	unsigned char* str_ptr;
	unsigned short i = 0, charcode;
	Font_Char_Metrics	*bz_pfont_data;

	string_width=0;
	str_ptr=unicode_string;

	while( (str_ptr[i] != 0x00) || (str_ptr[i+1] != 0x00) )
	{
		charcode= ( ( str_ptr [ i ] << 8)|(str_ptr [ i + 1 ] ));

		if(font_index==BZ_TV_DOTUM20_FONT_INDEX)bz_pfont_data=(Font_Char_Metrics *)GetFontMetrics(20,charcode);
		else if(font_index==BZ_TV_DOTUM24_FONT_INDEX)bz_pfont_data=(Font_Char_Metrics *)GetFontMetrics(24,charcode);
		else return string_width;

		if(bz_pfont_data!=0){
			string_width += bz_pfont_data->advance;
		}
		i += 2;
	}

	return string_width;
}

Font_Char_Metrics *bz_get_font_data(int font_index, unsigned short unicode){
	if(font_index==BZ_TV_DOTUM20_FONT_INDEX) return (Font_Char_Metrics *)GetFontMetrics(20,unicode);
	else if(font_index==BZ_TV_DOTUM24_FONT_INDEX) return (Font_Char_Metrics *)GetFontMetrics(24,unicode);
	else return 0;
}

int bz_unload_font(CORE_FONT *font)
{
	return unload_font(font);
}

#endif	/*BORAZONEFONT_USED*/


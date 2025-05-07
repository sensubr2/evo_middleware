/*****************************************************************************
*
*  Project Name        :    
*  Task/Module Name :    
*  File Name           :    bz_font_api.h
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
*  $Revision:   1.0  $$Author:   balagurur  $$Date:   Feb 27 2007 14:47:52  $
*
******************************************************************************/

#ifndef __BZ_FONT_API__
#define __BZ_FONT_API__
#ifdef BORAZONEFONT_USED

#include <string.h>
#include <stdlib.h>

#include "type.h"
#include "apitype.h"
#include "apigui.h"

typedef struct{
	char		advance;
	char		width;
	char		height;
	unsigned char* data;
}Font_Char_Metrics;

#define BZ_TV_DOTUM20_FONT_INDEX	0
#define BZ_TV_DOTUM24_FONT_INDEX	1

int bz_load_font(CORE_FONT *font);
int bz_unload_font(CORE_FONT *font);
int bz_get_string_width(int font_index, unsigned char *unicode_string);
Font_Char_Metrics *bz_get_font_data(int font_index, unsigned short unicode);

#ifndef NULL
#define NULL    0
#endif /* NULL */
#endif /*BORAZONEFONT_USED*/

#endif	/*__BZ_FONT_API__*/

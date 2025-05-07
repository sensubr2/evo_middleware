/*****************************************************************************
*
*  Project Name        :    
*  Task/Module Name :    
*  File Name           :    borafont.h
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
*  $Revision:   1.0  $$Author:   balagurur  $$Date:   Feb 23 2007 13:10:52  $
*
******************************************************************************/
#ifndef __BORAFONT__
#define __BORAFONT__

#ifdef BORAZONEFONT_USED

#include <string.h>
#include <stdlib.h>

#include "type.h"
#include "apitype.h"
#include "apigui.h"

#include "bzfontif.h"

typedef struct{
	unsigned char cho_code;
	unsigned char jung_code;
	unsigned char jong_code;
}JAMO_DATA_TYPE;

typedef struct{
	unsigned short cho_font_num;
	unsigned short jung_font_num;
	unsigned short jong_font_num;
}FONT_NUM_TYPE;

#define ENGLISH_20_DATA_SIZE	7620
#define ENGLISH_20_TABLE_SIZE	127
#define ENGLISH_24_DATA_SIZE	9144
#define ENGLISH_24_TABLE_SIZE	127
#define	JAMO_DATA_SIZE			3060
#define WANSUNG_20_DATA_SIZE	141000
#define WANSUNG_20_TABLE_SIZE	2350
#define WANSUNG_24_DATA_SIZE	169200
#define WANSUNG_24_TABLE_SIZE	2350
#define JOHAP_20_DATA_SIZE		54180
#define JOHAP_24_DATA_SIZE		65016

int load_font(CORE_FONT *font);
int unload_font(CORE_FONT *font);

#endif	/*BORAZONEFONT_USED*/

#endif	/*__BORAFONT__*/


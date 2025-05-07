/*****************************************************************************
*
*  Project Name        :    
*  Task/Module Name :    
*  File Name           :    hc_table.h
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
#ifndef __HC_TABLE__
#define __HC_TABLE__
#ifdef BORAZONEFONT_USED

#define BORA_FONT_SINGLE_CHO_NUMBER		14
#define BORA_FONT_DOUBLE_CHO_NUMBER		5

#define BORA_FONT_SINGLE_JONG_NUMBER	14
#define BORA_FONT_DOUBLE_JONG_NUMBER	13

extern unsigned char cho_sung_group_table[];

extern unsigned char jung_sung_group_table[];

extern unsigned char jong_sung_group_table[];

extern unsigned char jung_sung_group_number_table[];

extern unsigned char cho_sung_group_index_number_table[];

extern unsigned char jung_sung_group_index_number_table[];

extern unsigned char jong_sung_group_index_number_table[];

extern unsigned short font_page_index_table[];

extern unsigned char jung_sung_width_group_table[];
extern unsigned char width_table_20[];
extern unsigned char width_table_24[];
#endif /*BORAZONEFONT_USED*/

#endif	/*__HC_TABLE__*/


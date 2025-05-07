/*****************************************************************************
*
*  Project Name        :    
*  Task/Module Name :    
*  File Name           :    borafont.c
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
*  $Revision:   1.1  $$Author:   prakashk  $$Date:   Oct 16 2006 13:40:30  $
*
******************************************************************************/
#ifndef __UNICODE__
#define __UNICODE__
#ifdef BORAZONEFONT_USED

#include "borafont.h"

extern unsigned short table_2350_index[];
extern unsigned short table_2350[];

JAMO_DATA_TYPE Unicode2Jamo(unsigned short unicode);

unsigned int Get_Wansung_Index(unsigned short unicode);
#endif /*BORAZONEFONT_USED*/

#endif	/*__UNICODE__*/

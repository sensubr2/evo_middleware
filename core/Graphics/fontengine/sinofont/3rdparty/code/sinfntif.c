/*****************************************************************************
*  Copyright (c) 1995  : NDS Limited
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in DigiMedia Vision Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :    CORE 3.1
*  Task/Module Name    :    
*  File Name           :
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
*  $Revision:   1.0  $$Author:   prakashk  $$Date:   Jan 25 2007 11:47:08  $
*
******************************************************************************/

#ifdef  SINOTYPEFONT_USED
#include <string.h>
#include <stdlib.h>

#include "type.h"
#include "apitype.h"
#include "apigui.h"
#include "DV3_sinfntif.h"

#ifndef Bool
#define Bool int
#endif

extern void *St_GetFontStates(UBYTE *font);
extern void St_GetCharWidth(LONG *fontsizew,LONG *fontsizeh,UBYTE *testword,LONG wordcodemode,LONG halffhid,
                 void *font_states);
extern Bool St_DestoryFontStates(void *lpst_font_states);

void    *RegisterSinofont ( CORE_FONT *font )
{
    UBYTE   *fileptr;

    fileptr = (UBYTE *) font->font_ptr.sino_type_font->sino_type;

  /*  St_GetFontStates (fileptr); */ /* TODO: This call needs to be made only once, during registration */
	return  (void *)fileptr;
}

LONG    UnregisterSinofont ( CORE_FONT *font )
{
    if ( St_DestoryFontStates ((void *)font->font_ptr.sino_type_font->sino_type) )
        return OK;
    else
        return NOT_OK;
}

LONG  StringWidthSinoFont(USHORT *FontWidth, USHORT *FontHeight, const USHORT *string, const FONT_FORMAT *font_format)
{
    LONG fontsizew, fontsizeh, numchars;
    UBYTE   tmpword [2]; 
    void* fontStates	   = NULL;

    numchars = *FontWidth = *FontHeight = 0;

    fontStates = St_GetFontStates((UBYTE *)(((SINOTYPE_FONT*)(font_format->core_font->font_ptr.sino_type_font))->sino_type));
    while (*string != 0)
    {
        fontsizew =fontsizeh = font_format->point_size;

        tmpword[0] = (UBYTE)((*string) & 0xFF);
        tmpword[1] = (UBYTE)((*string) >> 8);		
		
        St_GetCharWidth (&fontsizew, &fontsizeh, tmpword, WORD_CODE_MODE, HALFFHID, fontStates);

        *FontWidth = (USHORT)(*FontWidth + fontsizew);

        string++;
        numchars++;
    }
     *FontHeight = (USHORT)(*FontHeight + fontsizeh);
    St_DestoryFontStates(fontStates);
    return numchars;
}

UBYTE   CharWidthSinofont ( const UBYTE *ch, const FONT_FORMAT *font_format )
{
    LONG fontsizew, fontsizeh;
    UBYTE  tmpWord[2];
    fontsizew = fontsizeh = font_format->point_size;

    tmpWord [ 0 ] = ch [ 1 ];
    tmpWord [ 1 ] = ch [ 0 ];

    St_GetCharWidth (&fontsizew, &fontsizeh, tmpWord, WORD_CODE_MODE, HALFFHID, (void *)font_format->core_font->font_ptr.sino_type_font->sino_type);

    return (UBYTE)(fontsizew);
}






#endif  /*SINOTYPEFONT_USED*/


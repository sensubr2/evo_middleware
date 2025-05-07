/*****************************************************************************
*  Copyright (c) 1995 - 2005  : NDS Limited
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this code and related documentation is vested in NDS Limited 
*  and may not be used except in accordance with the terms of the licence that you 
*  have entered into with NDS Limited. 
*  Use of this material without an express licence from NDS Limited shall be an  
*  infringement of copyright and any other intellectual property rights that may
*  be incorporated with this material.
******************************************************************************
*
*  Project Name        :    Closed Captioning
*  Task/Module Name    :    CC Font Manager
*  File Name           :    ccfont.h
*  Author              :    Luc Kennedy-Lamb
*  Creation Date       :    Mon 11 April 2005
*
*  Description         :    Closed Captioning Font Management
*                      :    
*
******************************************************************************
*
*  Modification History
*  --------------------
*
*  $Revision:   1.7  $$Author:   parryr  $$Date:   Feb 06 2007 10:05:42  $
*
******************************************************************************/

#ifndef CC_FONT_H_INCLUDED
#define CC_FONT_H_INCLUDED

#ifdef __cplusplus
extern "C" {
#endif

/****************************************************************************
 *
 *  Function Name : ccFontSetFonts
 *  Description   : Sets the fonts that closed captions must use for display.
 *                  The structure passed contains (7 style * 3 sizes) = 21
 *                  individual font defintions.
 *                  
 *  Arguments In  : default_font        The default font style 
 *                  font1               Font style 1
 *                  font2               Font style 2
 *                  font3               Font style 3
 *                  font4               Font style 4
 *                  font5               Font style 5
 *                  font6               Font style 6
 *                  font7               Font style 7
 *                   
 *  Modifies      : Internal list of CC font mappings.
 *
 *  Returns       : OK      Fonts accepted.
 *                  ERROR   One or more fonts were not accepted or missing.
 *    
 ******************************************************************************/
 /* ULive01713769 : The function is modified to hold the whole configuration values set from engine */
extern STATUS ccFontSetFonts(CLIENT_FONT_EX *default_font, CLIENT_FONT_EX *font1,
                              CLIENT_FONT_EX *font2, CLIENT_FONT_EX *font3,
                              CLIENT_FONT_EX *font4, CLIENT_FONT_EX *font5,
                              CLIENT_FONT_EX *font6, CLIENT_FONT_EX *font7);

CC_FONT_CFG *CCGetFont(USHORT font_style, USHORT pen_size);

void ccFontGetMaxCharDimensions(USHORT font_style, USHORT pen_size, USHORT *width, USHORT *height);

STATUS ccFontSetMaxCharDimensions(void);


#ifdef __cplusplus
};
#endif

#endif /* CC_FONT_H_INCLUDED */

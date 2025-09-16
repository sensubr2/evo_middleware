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
*  Task/Module Name    :    CC Font Interface
*  File Name           :    ccfis.h
*  Author              :    Luc Kennedy-Lamb
*  Creation Date       :    Tue 21 June 2005
*
*  Description         :    Closed Captioning Font Interface for Core GUI.
*                      :    
*
******************************************************************************
*
*  Modification History
*  --------------------
*
*  $Revision:   1.0  $$Author:   kennedyl  $$Date:   Jun 21 2005 18:06:00  $
*
******************************************************************************/

#ifndef CCFIF_H_INCLUDED
#define CCFIF_H_INCLUDED

#ifdef CLOSED_CAPTIONS_USED

#ifdef __cplusplus
extern "C" {
#endif

/****************************************************************************
 *
 *  Function Name : RegisterFontCC()
 *  Description   : Registers a font for use with the CC font engine.
 *
 *  Arguments In  : font    Pointer to the CORE_FONT to register.
 *                   
 *  Modifies      : List of registered fonts.
 *  Returns       : OK      Registered OK.
 *                  ERROR   An error ocurred during registration.
 *    
 ******************************************************************************/
extern STATUS RegisterFontCC(CORE_FONT *font);


/****************************************************************************
 *
 *  Function Name : UnregisterFontCC()
 *  Description   : Unregisters a font from the CC font engine, previously
 *                  registered through a call to RegisterFontCC().
 *
 *  Arguments In  : font    Pointer to the CORE_FONT.
 *                   
 *  Modifies      : 
 *  Returns       : OK      Unregistered OK.
 *                  ERROR   An error ocurred during unregistration.
 *    
 ******************************************************************************/
extern STATUS UnregisterFontCC(CORE_FONT *font);


/****************************************************************************
 *
 *  Function Name : DrawTextLineCC()
 *  Description   : Draws a line of text into a target bitmap.
 *
 *  Arguments In  : string
 *                  font_format
 *                  text_bitmap
 *                   
 *  Modifies      : The text_bitmap buffer is allocated and drawn into.
 *  Returns       : OK      Drawn OK.
 *                  ERROR   An error ocurred.
 *    
 ******************************************************************************/
extern STATUS DrawTextLineCC(const UBYTE string[], 
                             const FONT_FORMAT *font_format, 
                             BITMAP *text_bitmap);


/****************************************************************************
 *
 *  Function Name : StringWidthCC()
 *  Description   : Calculates and returns the pixel width of the specified
 *                  string in the specified font format.
 *
 *  Arguments In  : string          Text string buffer.
 *                  font_format     Pointer to a FONT_FORMAT structure.
 *                   
 *  Modifies      : 
 *  Returns       : Pixel width of the text string.
 *    
 ******************************************************************************/
extern USHORT StringWidthCC(const UBYTE *string, 
                            const FONT_FORMAT *font_format);


/****************************************************************************
 *
 *  Function Name : CharWidthCC()
 *  Description   : Calculates and returns the pixel width of the
 *                  specified character in the specified font format.
 *
 *  Arguments In  : ch              Pointer to a character code.
 *                  font_format     Pointer to a FONT_FORMAT structure.
 *                   
 *  Modifies      : 
 *  Returns       : Pixel width of the character.
 *    
 ******************************************************************************/
extern UBYTE CharWidthCC(const UBYTE *ch, const FONT_FORMAT *font_format);


#ifdef __cplusplus
} /* extern "C" */
#endif

#endif /* CLOSED_CAPTIONS_USED */

#endif /* CCFIF_H_INCLUDED */

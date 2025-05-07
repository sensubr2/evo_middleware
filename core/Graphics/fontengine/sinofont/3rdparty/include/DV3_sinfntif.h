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
*  $Revision:   1.0  $$Author:   prakashk  $$Date:   Jan 25 2007 11:51:12  $
*
******************************************************************************/

#ifndef __SIN_FNT_IF__
#define __SIN_FNT_IF__

#ifdef  SINOTYPEFONT_USED
#define WORD_CODE_MODE  2
#define HALFFHID            1
#define ANTILEVEL           16
#define MODE                -1
#define GOUBIAN_COL     -1
#define IS_BUF_WORD     0
#define USE_FD              1
#define ZOOM_PARAMETERS 0

extern void    *RegisterSinofont ( CORE_FONT *font );
extern LONG    UnregisterSinofont ( CORE_FONT *font );
extern LONG  StringWidthSinoFont(USHORT *FontWidth, USHORT *FontHeight, const USHORT *string, const FONT_FORMAT *font_format);
extern UBYTE   CharWidthSinofont ( const UBYTE *ch, const FONT_FORMAT *font_format );

#endif  /*SINOTYPEFONT_USED*/

#endif  /*__SIN_FNT_IF__*/

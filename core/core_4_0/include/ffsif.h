/*****************************************************************************
*  Copyright (c) 1999  : NDS
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in DigiMedia Vision Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :     Core 2.5
*  Task/Module Name    :     Font Fusion interface
*  File Name           :
*  Author              :     James Wilson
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
*  $Revision:   1.4  $$Author:   Couls  $$Date:   07 Mar 2002 10:13:26  $
*
******************************************************************************/

#ifdef FONTFUSION_USED

typedef STATUS (*FFS_BMAPDRAWFN)(TAG area,  USHORT x, USHORT y,  const BITMAP *bm, enum SF scale);

extern void InitialiseFontFusion(void);
extern STATUS RegisterFontFFS(CORE_FONT *font);
extern STATUS UnregisterFontFFS(CORE_FONT *font);
extern void SetFFSFontParams(const FONT_FORMAT *font_format);
extern STATUS DrawTextLineFFS(const UBYTE string[], const FONT_FORMAT *font_format, BITMAP *text_bitmap);
extern USHORT StringWidthFFS(const UBYTE *string, const FONT_FORMAT *font_format);
extern UBYTE CharWidthFFS(const UBYTE *ch, const FONT_FORMAT *font_format);
#endif /* FONTFUSION_USED */

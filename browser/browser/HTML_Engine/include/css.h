/*****************************************************************************
*  Copyright (c) 1997-2000  : NDS Ltd.
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  NDS Browser
*  Task/Module Name    :  CSS1 (Cascading Style Sheets) handler header file
*  File Name           :  css.h
*  Author              :  Steve Taylor
*
*  Description         :
*                      :
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.10.1.0  $$Author:   sujayb  $$Date:   Feb 09 2007 11:06:12  $
*
******************************************************************************/

#ifndef _CSS_H
#define _CSS_H

#include "apigui32.h"

typedef enum _horizontal_alignment{
   HA_UNDEFINED = 0,
   HA_IGNORE,        /* Do not include this item in any aligment calculations */
   HA_LEFT,
   HA_CENTER,
   HA_RIGHT
/*   HA_JUSTIFY */
} HORIZONTAL_ALIGNMENT;

extern STATUS SetupHtmlStyleStack(void);
extern void FreeHtmlStyleStack(void);
extern void ResetHtmlStyleStack(void);

/*extern void SetTextColours(UBYTE text_colour, UBYTE link_colour, UBYTE alink_colour, UBYTE bg_colour);
extern void GetTextColours(UBYTE *text_colour, UBYTE *link_colour, UBYTE *alink_colour, UBYTE *bg_colour);
*/

extern void SetTextColours(ULONG text_colour, ULONG link_colour, ULONG alink_colour, ULONG bg_colour);
extern void GetTextColours(ULONG *text_colour, ULONG *link_colour, ULONG *alink_colour, ULONG *bg_colour);


/*extern void RegisterTextColours(UBYTE textColour, UBYTE linkColour, UBYTE alinkColour, UBYTE bgColour);*/
extern void RegisterTextColours(ULONG textColour, ULONG linkColour, ULONG alinkColour, ULONG bgColour);

/*extern void RegisterFontSizeColour(UBYTE *szFontFaceName, UBYTE pointSize, UBYTE size, BYTE sizeIncrement, UBYTE textColour);*/
extern void RegisterFontSizeColour(UBYTE *szFontFaceName, UBYTE pointSize, UBYTE size, BYTE sizeIncrement, ULONG textColour, UBYTE RenderMode);

extern void RegisterAlignment(HORIZONTAL_ALIGNMENT alignment);
extern void SetHtmlStyle(HTML_TAG html_tag, UBYTE *szClassName, UBYTE *szInlineStyle);

extern void PrevHtmlStyle(void);
extern HTML_TAG GetCurrentHtmlTag(void);

/*extern void GetCurrentTextPointSizeAndColour(UBYTE *pointsize, UBYTE *text_colour);*/
extern void GetCurrentTextPointSizeAndColour(UBYTE *pointsize, ULONG *text_colour);

extern FONT_FORMAT_TRUECOLOUR *GetCurrentFontFormat(void);
extern void RemoveAllFontFormats(void);

extern USHORT GetCurrentLineSpacing(void);
extern void SetCurrentLineSpacing(USHORT new_line_spacing);

extern OSDOBJFORMAT_TRUECOLOUR *GetCurrentObjectFormat(void);
extern void RemoveAllObjectFormats(void);

#ifdef CSS_SUPPORTED
extern STATUS TriggerCSS(FRAME *frame, struct content_obj_t *css_obj);
extern void StoreCssRef(UBYTE *szHref, UBYTE *szMedia);
extern STATUS ProcessCssRefs(FRAME *frame);
extern void FreeCssRefList(void);
extern void InitCssStyleIndex(void);
extern void FreeCssStyleInfo(void);
#endif /* CSS_SUPPORTED */

#endif /* _CSS_H */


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
*  Task/Module Name    :  HTML tag handler interface
*  File Name           :  htmltag.h
*  Author              :  Steve Taylor
*
*  Description         :
*                      :
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.16  $$Author:   avinashp  $$Date:   17 Nov 2006 16:29:26  $
*
******************************************************************************/

#ifndef _HTMLTAG_H
#define _HTMLTAG_H

typedef enum {
    TT_STRING, 
    TT_IMAGE, 
    TT_HRULE, 
    TT_VIDEO, 
    TT_IFRAMEIMAGE, 
    TT_MARQUEE, 
    TT_SPACER,
    TT_TABLE,
    TT_TEXTAREA
} TAG_TYPE;

/* IMPORTANT: PLEASE DO NOT ASSIGN VALUES TO THESE ENUMERATIONS.
   THE LAST ENUMERATED ENTRY "LAST_HTML_TAG_ENUM" MUST ALWAYS
   REMAIN AT THE END OF THIS LIST */
typedef enum {
    HTML_TAG_HTML,
    HTML_TAG_HEAD,
    HTML_TAG_BODY,
    HTML_TAG_BASE,
    HTML_TAG_FRAMESET,
    HTML_TAG_FRAME,
    HTML_TAG_NOFRAMES,
    HTML_TAG_TITLE,
    HTML_TAG_ANCHOR,
    HTML_TAG_SGMLCOMMENT,
    HTML_TAG_H1,
    HTML_TAG_H2,
    HTML_TAG_H3,
    HTML_TAG_H4,
    HTML_TAG_H5,
    HTML_TAG_H6,
    HTML_TAG_HR,
    HTML_TAG_IMG,
    HTML_TAG_PARAGRAPH,
    HTML_TAG_BR,
    HTML_TAG_STRONG,
    HTML_TAG_EMPHASIS,
    HTML_TAG_BOLD,
    HTML_TAG_ITALIC,
    HTML_TAG_TELETYPE,
    HTML_TAG_FONT,
    HTML_TAG_SCRIPT,
    HTML_TAG_NOSCRIPT,
    HTML_TAG_FORM,
    HTML_TAG_SELECT,
    HTML_TAG_INPUT,
    HTML_TAG_OPTION,
    HTML_TAG_TEXTAREA,
#ifdef SCALE_FORM_ELEMENTS_SUPPORTED
    HTML_TAG_SCALE,
#endif
    HTML_TAG_CENTER,
    HTML_TAG_TABLE,
    HTML_TAG_COLGROUP,
    HTML_TAG_COL,
    HTML_TAG_CAPTION,
    HTML_TAG_TBODY,
    HTML_TAG_TABLEROW,
    HTML_TAG_TABLEHEADER,
    HTML_TAG_TABLEDATA,
    HTML_TAG_BIG,
    HTML_TAG_SMALL,
    HTML_TAG_UNORDEREDLIST,
    HTML_TAG_DIR,
    HTML_TAG_MENU,
    HTML_TAG_ORDEREDLIST,
    HTML_TAG_LISTITEM,
    HTML_TAG_DEFINITIONLIST,
    HTML_TAG_DEFINITIONDESC,
    HTML_TAG_DEFINITIONTERM,
    HTML_TAG_DIV,
    HTML_TAG_SPAN,
    HTML_TAG_PREFORMATTED,
    HTML_TAG_META,
    HTML_TAG_LINK,
    HTML_TAG_DOCTYPE,
    HTML_TAG_MARQUEE,
    HTML_TAG_SPACER,
    HTML_TAG_COMMENT,
    HTML_TAG_OBJECT,
	HTML_TAG_DEFINITION,
	HTML_TAG_CODE,
	HTML_TAG_SAMPLE,
	HTML_TAG_KEYBOARD,
	HTML_TAG_VARIABLE,
	HTML_TAG_CITATION,
	HTML_TAG_ABBREVIATION,
	HTML_TAG_BLOCKQUOTATION,
	HTML_TAG_QUOTATION,
	HTML_TAG_SUBSCRIPT,
	HTML_TAG_SUPERSCRIPT,
	HTML_TAG_THEAD,
	HTML_TAG_TFOOT,
	HTML_TAG_LABEL,
	HTML_TAG_DELETE,
	HTML_TAG_INSERT,
    INVALID_HTML_TAG,
	LAST_HTML_TAG_ENUM  /* PLEASE DO NOT REMOVE FROM THE END */
} HTML_TAG;

typedef struct html_tag_hndl
{
    STATUS (*StartTagHandler)(struct frame_t *);
    STATUS (*EndTagHandler)(struct frame_t *);
} HTML_TAG_HNDL;

typedef struct tag_html_tag_id_handler
{
    const char *szHtmlTag;
    HTML_TAG html_tag;
    HTML_TAG_HNDL html_tag_handler;
} HTML_TAG_ID_HANDLER;

extern BOOLEAN g_bAnchorOn;
extern BOOLEAN g_bInBody;
extern BOOLEAN g_bDrawListPrefix;

extern const HTML_TAG_ID_HANDLER *GetHTMLTagHandler(UBYTE *szHtmlTagString);
extern void StringToUpper(UBYTE *string);
extern UBYTE *GetListPrefixString(void);

#ifdef CSS_SUPPORTED
extern HTML_TAG GetHTMLTag(UBYTE *szHtmlTagString);
#endif /* CSS_SUPPORTED */

/*To Fix CQ#80301*/
#ifdef REPORT_WARNINGS
extern UBYTE *GetHTMLTagString(HTML_TAG tagId);
#endif

#endif /* _HTMLTAG_H */


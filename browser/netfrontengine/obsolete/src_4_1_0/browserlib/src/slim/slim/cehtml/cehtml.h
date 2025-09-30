/*
	cehtml.h
	Copyright(c) 2009-2010 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#ifndef CEA_CEHTML_H
#define CEA_CEHTML_H

SLIM_BEGIN_C_LINKAGE

/* 3rd party notifiycation subscribeToNotifications */
#define 	SLIM_BRCOMMAND_3PN_QUERY_SUBSCRIPTION 	SLIM_BRCOMMAND_USER + 1

struct TBrowserCommand_3PN_Subscription_ {
	TURLString fURL;
	TString fName;
	TString fType;
	slim_int fPeriod;
	slim_bool fResult;
	TDOMBind *fBind;
	TScriptEngine fEngine;
};
typedef struct TBrowserCommand_3PN_Subscription_ TBrowserCommand_3PN_Subscription;

/* Util */
#ifdef SLIM_CONFIG_CEA_2014_A_IGNORE_CONTENT_TYPE
/* Ugh!: The warning, "condision is constant",  may occur in some compilers... 
 * e.g.
 * if (CEHTMLUtil_IsCEHTMLContent(content, outline)) { ... 
 */
#define CEHTMLUtil_IsCEHTMLContent(in_content, in_outline) (slim_true)
#else 
slim_bool CEHTMLUtil_IsCEHTMLContent(TContent in_content, TPageOutline *in_outline);
#endif 
slim_bool CEHTMLUtil_PluginSetFocus(slim_opaque in_instance);

/* Initialize */
void TBrowser_CEHTML_Initialize(TBrowser *self);

/* CEHTMLInfo */
TToken* TCEHTMLInfo_GetItemTokenProc(TxxMLInfo *in_info, TxxMLItem *in_item, slim_split_ss *out_name);

/* CEHTMLParser */
slim_int TCEHTMLParser_HandleStartTag(TTextHTMLParser *self, TxxMLToken *in_token);
slim_int TCEHTMLParser_HandleEndTag(TTextHTMLParser *self, TxxMLToken *in_token);

/* CEHTML PageMaker */
slim_int TCEHTMLPageMaker_FormatOpenElement(THTMLPageMaker *self, slim_pix in_pix, THTMLBox *in_box);
slim_int TCEHTMLPageMaker_FormatCloseElement(THTMLPageMaker *self, slim_pix in_pix, THTMLBox *in_box);

SLIM_END_C_LINKAGE

#endif /* CEA_CEHTML_H */

/*
	slim_pmaker_html_resolve.c
	Copyright(c) 1996-2011 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#include <slim/libwww.h>

#define THTMLPageMaker_Style_BASEFONT slim_nil
#define THTMLPageMaker_Style_IMG slim_nil
#define THTMLPageMaker_Style_CANVAS slim_nil

SLIM_PRIVATE SLIM_ROM HTMLPageMaker_InitStyleProc cSlim_HTMLMaker_InitDefaultStyleProc[SLIM_TOKEN_HTEL_TOKENS] = {
	THTMLPageMaker_Style_A,
	THTMLPageMaker_Style_ABBR,
	THTMLPageMaker_Style_ACRONYM,
	THTMLPageMaker_Style_ADDRESS,
	THTMLPageMaker_Style_APPLET,
	THTMLPageMaker_Style_AREA,
	THTMLPageMaker_Style_ARTICLE,
	THTMLPageMaker_Style_ASIDE,
	THTMLPageMaker_Style_B,
	THTMLPageMaker_Style_BASE,
	THTMLPageMaker_Style_BASEFONT,
	THTMLPageMaker_Style_BDO,
	THTMLPageMaker_Style_BGSOUND,
	THTMLPageMaker_Style_BIG,
	THTMLPageMaker_Style_BLINK,
	THTMLPageMaker_Style_BLOCKQUOTE,
	THTMLPageMaker_Style_BODY,
	THTMLPageMaker_Style_BR,
	THTMLPageMaker_Style_BUTTON,
	THTMLPageMaker_Style_CAPTION,
	THTMLPageMaker_Style_ImplicitCaption,
	THTMLPageMaker_Style_CENTER,
	THTMLPageMaker_Style_CITE,
	THTMLPageMaker_Style_CODE,
	THTMLPageMaker_Style_COL,
	THTMLPageMaker_Style_COLGROUP,
	THTMLPageMaker_Style_DD,
	THTMLPageMaker_Style_DEL,
	THTMLPageMaker_Style_DFN,
	THTMLPageMaker_Style_List,
	THTMLPageMaker_Style_DIV,
	THTMLPageMaker_Style_DL,
	THTMLPageMaker_Style_DT,
	THTMLPageMaker_Style_EM,
	THTMLPageMaker_Style_EMBED,
	THTMLPageMaker_Style_FIELDSET,
	THTMLPageMaker_Style_FIGCAPTION,
	THTMLPageMaker_Style_FIGURE,
	THTMLPageMaker_Style_FONT,
	THTMLPageMaker_Style_FOOTER,
	THTMLPageMaker_Style_FORM,
	THTMLPageMaker_Style__END_FORM,
	THTMLPageMaker_Style_FRAME,
	THTMLPageMaker_Style_FRAMESET,
	THTMLPageMaker_Style_H1,
	THTMLPageMaker_Style_H2,
	THTMLPageMaker_Style_H3,
	THTMLPageMaker_Style_H4,
	THTMLPageMaker_Style_H5,
	THTMLPageMaker_Style_H6,
	THTMLPageMaker_Style_HEAD,
	THTMLPageMaker_Style_HEADER,
	THTMLPageMaker_Style_HGROUP,
	THTMLPageMaker_Style_HR,
	THTMLPageMaker_Style_HTML,
	THTMLPageMaker_Style_I,
	THTMLPageMaker_Style_IFRAME,
	slim_nil,
	THTMLPageMaker_Style_IMG,
	THTMLPageMaker_Style_INPUT,
	THTMLPageMaker_Style_INS,
	THTMLPageMaker_Style_ISINDEX,
	THTMLPageMaker_Style_KBD,
	THTMLPageMaker_Style_LABEL,
	THTMLPageMaker_Style_LEGEND,
	THTMLPageMaker_Style_LI,
	THTMLPageMaker_Style_LINK,
	THTMLPageMaker_Style_MAP,
	THTMLPageMaker_Style_MARK,
	THTMLPageMaker_Style_MARQUEE,
	THTMLPageMaker_Style_List,
	THTMLPageMaker_Style_META,
	THTMLPageMaker_Style_NAV,
	THTMLPageMaker_Style_NOBR,
	THTMLPageMaker_Style_NOEMBED,
	THTMLPageMaker_Style_NOFRAMES,
	THTMLPageMaker_Style_NOSCRIPT,
	THTMLPageMaker_Style_OBJECT,
	THTMLPageMaker_Style_List,
	THTMLPageMaker_Style_OPTGROUP,
	THTMLPageMaker_Style_OPTION,
	THTMLPageMaker_Style_OUTPUT,
	THTMLPageMaker_Style_P,
	THTMLPageMaker_Style_PARAM,
	THTMLPageMaker_Style_PLAINTEXT,
	THTMLPageMaker_Style_PRE,
	THTMLPageMaker_Style_PROGRESS,
	THTMLPageMaker_Style_Q,
	THTMLPageMaker_Style_S,
	THTMLPageMaker_Style_SAMP,
	THTMLPageMaker_Style_SCRIPT,
	THTMLPageMaker_Style_SECTION,
	THTMLPageMaker_Style_SELECT,
	THTMLPageMaker_Style_SMALL,
	THTMLPageMaker_Style_SPAN,
	THTMLPageMaker_Style_STRIKE,
	THTMLPageMaker_Style_STRONG,
	THTMLPageMaker_Style_STYLE,
	THTMLPageMaker_Style_SUB,
	THTMLPageMaker_Style_SUP,
	THTMLPageMaker_Style_TABLE,
	THTMLPageMaker_Style_TBODY,
	THTMLPageMaker_Style_TD,
	THTMLPageMaker_Style_ImplicitCaption,
	THTMLPageMaker_Style_TEXTAREA,
	THTMLPageMaker_Style_TFOOT,
	THTMLPageMaker_Style_TH,
	THTMLPageMaker_Style_THEAD,
	THTMLPageMaker_Style_TIME,
	THTMLPageMaker_Style_TITLE,
	THTMLPageMaker_Style_TR,
	THTMLPageMaker_Style_ImplicitCaption,
	THTMLPageMaker_Style_TT,
	THTMLPageMaker_Style_U,
	THTMLPageMaker_Style_List,
	THTMLPageMaker_Style_VAR,
	THTMLPageMaker_Style_WBR,
	THTMLPageMaker_Style_XML,
	THTMLPageMaker_Style_XMP,
	THTMLPageMaker_Style_DATALIST,
#ifdef SLIM_CONFIG_USE_CANVAS
	THTMLPageMaker_Style_CANVAS,
#endif /* SLIM_CONFIG_USE_CANVAS */
#ifdef SLIM_CONFIG_USE_MEDIA
	THTMLPageMaker_Style_AUDIO,
	THTMLPageMaker_Style_SOURCE,
	THTMLPageMaker_Style_VIDEO,
#endif /* SLIM_CONFIG_USE_CANVAS */
};


SLIM_PRIVATE SLIM_ROM HTMLPageMaker_InitStyleProc cSlim_HTMLMaker_InitAttrStyleProc[SLIM_TOKEN_HTEL_TOKENS] = {
	slim_nil,							/* A */
	slim_nil,							/* ABBR */
	slim_nil,							/* ACRONYM */
	slim_nil,							/* ADDRESS */
	THTMLPageMaker_AttrStyle_APPLET,	/* APPLET */
	slim_nil,							/* AREA */
	slim_nil,							/* ARTICLE */
	slim_nil,							/* ASIDE */
	slim_nil,							/* B */
	slim_nil,							/* BASE */
	THTMLPageMaker_AttrStyle_BASEFONT,	/* BASEFONT */
	slim_nil,							/* BDO */
	slim_nil,							/* BGSOUND */
	slim_nil,							/* BIG */
	slim_nil,							/* BLINK */
	slim_nil,							/* BLOCKQUOTE */
	THTMLPageMaker_AttrStyle_BODY,		/* BODY */
	THTMLPageMaker_AttrStyle_BR,		/* BR */
	THTMLPageMaker_AttrStyle_BUTTON,	/* BUTTON */
	THTMLPageMaker_AttrStyle_CAPTION,	/* CAPTION */
	slim_nil,							/* X-CAPTION */
	slim_nil,							/* CENTER */
	slim_nil,							/* CITE */
	slim_nil,							/* CODE */
	THTMLPageMaker_AttrStyle_COL,		/* COL */
	THTMLPageMaker_AttrStyle_COLGROUP,	/* COLGROUP */
	slim_nil,							/* DD */
	slim_nil,							/* DEL */
	slim_nil,							/* DFN */
	THTMLPageMaker_AttrStyle_List,		/* DIR */
	THTMLPageMaker_AttrStyle_DIV,		/* DIV */
	slim_nil,							/* DL */
	slim_nil,							/* DT */
	slim_nil,							/* EM */
	THTMLPageMaker_AttrStyle_EMBED,		/* EMBED */
	slim_nil,							/* FIELDSET */
	slim_nil,							/* FIGCAPTION */
	slim_nil,							/* FIGURE */
	THTMLPageMaker_AttrStyle_FONT,		/* FONT */
	slim_nil,							/* FOOTER */
	slim_nil,							/* FORM */
	slim_nil,							/* END-FORM */
	slim_nil,							/* FRAME */
	slim_nil,							/* FRAMESET */
	THTMLPageMaker_AttrStyle_Hx,		/* H1 */
	THTMLPageMaker_AttrStyle_Hx,		/* H2 */
	THTMLPageMaker_AttrStyle_Hx,		/* H3 */
	THTMLPageMaker_AttrStyle_Hx,		/* H4 */
	THTMLPageMaker_AttrStyle_Hx,		/* H5 */
	THTMLPageMaker_AttrStyle_Hx,		/* H6 */
	slim_nil,							/* HEAD */
	slim_nil,							/* HEADER */
	slim_nil,							/* HGROUP */
	THTMLPageMaker_AttrStyle_HR,		/* HR */
	slim_nil,							/* HTML */
	slim_nil,							/* I */
	THTMLPageMaker_AttrStyle_IFRAME,	/* IFRAME */
	slim_nil,							/* IMAGE */
	THTMLPageMaker_AttrStyle_IMG,		/* IMG */
	THTMLPageMaker_AttrStyle_INPUT,		/* INPUT */
	slim_nil,							/* INS */
	slim_nil,							/* ISINDEX */
	slim_nil,							/* KBD */
	slim_nil,							/* LABEL */
	slim_nil,							/* LEGEND */
	THTMLPageMaker_AttrStyle_LI,		/* LI */
	slim_nil,							/* LINK */
	slim_nil,							/* MAP */
	slim_nil,							/* MARK */
	THTMLPageMaker_AttrStyle_MARQUEE,	/* MARQUEE */
	THTMLPageMaker_AttrStyle_List,		/* MENU */
	slim_nil,							/* META */
	slim_nil,							/* NAV */
	slim_nil,							/* NOBR */
	slim_nil,							/* NOEMBED */
	THTMLPageMaker_AttrStyle_NOFRAMES,	/* NOFRAMES */
	slim_nil,							/* NOSCRIPT */
	THTMLPageMaker_AttrStyle_OBJECT,	/* OBJECT */
	THTMLPageMaker_AttrStyle_List,		/* OL */
	slim_nil,							/* OPTGROUP */
	slim_nil,							/* OPTION */
	slim_nil,							/* OUTPUT */
	THTMLPageMaker_AttrStyle_P,			/* P */
	slim_nil,							/* PARAM */
	slim_nil,							/* PLAINTEXT */
	slim_nil,							/* PRE */
	slim_nil,							/* PROGRESS */
	slim_nil,							/* Q */
	slim_nil,							/* S */
	slim_nil,							/* SAMP */
	slim_nil,							/* SCRIPT */
	slim_nil,							/* SECTION */
	slim_nil,							/* SELECT */
	slim_nil,							/* SMALL */
	slim_nil,							/* SPAN */
	slim_nil,							/* STRIKE */
	slim_nil,							/* STRONG */
	slim_nil,							/* STYLE */
	slim_nil,							/* SUB */
	slim_nil,							/* SUP */
	THTMLPageMaker_AttrStyle_TABLE,		/* TABLE */
	THTMLPageMaker_AttrStyle_TBODY,		/* TBODY */
	THTMLPageMaker_AttrStyle_TD,		/* TD */
	slim_nil,							/* X-TD */
	slim_nil,							/* TEXTAREA */
	THTMLPageMaker_AttrStyle_TBODY,		/* TFOOT */
	THTMLPageMaker_AttrStyle_TD,		/* TH */
	THTMLPageMaker_AttrStyle_TBODY,		/* THEAD */
	slim_nil,							/* TIME */
	slim_nil,							/* TITLE */
	THTMLPageMaker_AttrStyle_TR,		/* TR */
	slim_nil,							/* X-TR */
	slim_nil,							/* TT */
	slim_nil,							/* U */
	THTMLPageMaker_AttrStyle_List,		/* UL */
	slim_nil,							/* VAR */
	slim_nil,							/* WBR */
	slim_nil,							/* XML */
	slim_nil,							/* XMP */
	slim_nil,							/* DATALIST */
#ifdef SLIM_CONFIG_USE_CANVAS
	THTMLPageMaker_AttrStyle_CANVAS,	/* CANVAS */
#endif /* SLIM_CONFIG_USE_CANVAS */
#ifdef SLIM_CONFIG_USE_MEDIA
	THTMLPageMaker_AttrStyle_AUDIO,		/* AUDIO */
	slim_nil,							/* SOURCE */
	THTMLPageMaker_AttrStyle_VIDEO,		/* VIDEO */
#endif /* SLIM_CONFIG_USE_CANVAS */
};

void
HTMLPageMaker_SetInitStyleProcTable(THTMLPageMakerClass *in_class)
{
	in_class->fInitElementStyleProcTable = (HTMLPageMaker_InitStyleProc *)cSlim_HTMLMaker_InitDefaultStyleProc;
	in_class->fInitElementStyleProcTableSize = SLIM_ARRAYSIZE(cSlim_HTMLMaker_InitDefaultStyleProc);
	in_class->fInitAttrStyleProcTable = (HTMLPageMaker_InitStyleProc *)cSlim_HTMLMaker_InitAttrStyleProc;
	in_class->fInitAttrStyleProcTableSize = SLIM_ARRAYSIZE(cSlim_HTMLMaker_InitAttrStyleProc);
}

/*
	slim_dom2_attr_resolve.c
	Copyright(c) 1996-2009 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#include <slim/libwww.h>
#include <slim/www/dom.h>
#include <slim/private/www/dom2bind.h>

#ifdef SLIM_CONFIG_LOOM
#ifdef SLIM_CONFIG_DOM

typedef slim_bool (*TDOM2AttrProc)(TScriptEngine, TDOMBind*, TDOMObj, slim_int, struct TDOM2AttrInfo_ *, TDOMValue*, slim_bool);

SLIM_PRIVATE SLIM_ROM TDOM2AttrProc cSlim_DOM2Attr_Proc[SLIM_TOKEN_DOM2A_TOKENS] =
{
	DOM2_RWAttr_DOMString_style,	/* azimuth */
	DOM2_RWAttr_DOMString_style,	/* background */
	DOM2_RWAttr_DOMString_style,	/* backgroundAttachment */
	DOM2_RWAttr_DOMString_style,	/* backgroundColor */
	DOM2_RWAttr_DOMString_style,	/* backgroundImage */
	DOM2_RWAttr_DOMString_style,	/* backgroundPosition */
	DOM2_RWAttr_DOMString_style,	/* backgroundRepeat */
	DOM2_RWAttr_DOMString_style,	/* border */
	DOM2_RWAttr_DOMString_style,	/* borderBottom */
	DOM2_RWAttr_DOMString_style,	/* borderBottomColor */
	DOM2_RWAttr_DOMString_style,	/* borderBottomStyle */
	DOM2_RWAttr_DOMString_style,	/* borderBottomWidth */
	DOM2_RWAttr_DOMString_style,	/* borderCollapse */
	DOM2_RWAttr_DOMString_style,	/* borderColor */
	DOM2_RWAttr_DOMString_style,	/* borderLeft */
	DOM2_RWAttr_DOMString_style,	/* borderLeftColor */
	DOM2_RWAttr_DOMString_style,	/* borderLeftStyle */
	DOM2_RWAttr_DOMString_style,	/* borderLeftWidth */
	DOM2_RWAttr_DOMString_style,	/* borderRight */
	DOM2_RWAttr_DOMString_style,	/* borderRightColor */
	DOM2_RWAttr_DOMString_style,	/* borderRightStyle */
	DOM2_RWAttr_DOMString_style,	/* borderRightWidth */
	DOM2_RWAttr_DOMString_style,	/* borderSpacing */
	DOM2_RWAttr_DOMString_style,	/* borderStyle */
	DOM2_RWAttr_DOMString_style,	/* borderTop */
	DOM2_RWAttr_DOMString_style,	/* borderTopColor */
	DOM2_RWAttr_DOMString_style,	/* borderTopStyle */
	DOM2_RWAttr_DOMString_style,	/* borderTopWidth */
	DOM2_RWAttr_DOMString_style,	/* borderWidth */
	DOM2_RWAttr_DOMString_style,	/* bottom */
	DOM2_RWAttr_DOMString_style,	/* captionSide */
	DOM2_RWAttr_DOMString_style,	/* clear */
	DOM2_RWAttr_DOMString_style,	/* clip */
	DOM2_RWAttr_DOMString_style,	/* color */
	DOM2_RWAttr_DOMString_style,	/* content */
	DOM2_RWAttr_DOMString_style,	/* counterIncrement */
	DOM2_RWAttr_DOMString_style,	/* counterReset */
	DOM2_RWAttr_DOMString_style,	/* cssFloat */
	DOM2_RWAttr_DOMString_style,	/* cssText */
	DOM2_RWAttr_DOMString_style,	/* cue */
	DOM2_RWAttr_DOMString_style,	/* cueAfter */
	DOM2_RWAttr_DOMString_style,	/* cueBefore */
	DOM2_RWAttr_DOMString_style,	/* cursor */
	DOM2_RWAttr_DOMString_style,	/* direction */
	DOM2_RWAttr_boolean,	/* disabled */
	DOM2_RWAttr_DOMString_style,	/* display */
	DOM2_RWAttr_DOMString_style,	/* elevation */
	DOM2_RWAttr_DOMString_style,	/* emptyCells */
	DOM2_RWAttr_DOMString_style,	/* font */
	DOM2_RWAttr_DOMString_style,	/* fontFamily */
	DOM2_RWAttr_DOMString_style,	/* fontSize */
	DOM2_RWAttr_DOMString_style,	/* fontSizeAdjust */
	DOM2_RWAttr_DOMString_style,	/* fontStretch */
	DOM2_RWAttr_DOMString_style,	/* fontStyle */
	DOM2_RWAttr_DOMString_style,	/* fontVariant */
	DOM2_RWAttr_DOMString_style,	/* fontWeight */
	DOM2_RWAttr_DOMString_style,	/* height */
	DOM2_ROAttr_DOMString,	/* href */
	DOM2_RWAttr_DOMString_style,	/* left */
	DOM2_ROAttr_unsignedlong,	/* length */
	DOM2_RWAttr_DOMString_style,	/* letterSpacing */
	DOM2_RWAttr_DOMString_style,	/* lineHeight */
	DOM2_RWAttr_DOMString_style,	/* listStyle */
	DOM2_RWAttr_DOMString_style,	/* listStyleImage */
	DOM2_RWAttr_DOMString_style,	/* listStylePosition */
	DOM2_RWAttr_DOMString_style,	/* listStyleType */
	DOM2_RWAttr_DOMString_style,	/* margin */
	DOM2_RWAttr_DOMString_style,	/* marginBottom */
	DOM2_RWAttr_DOMString_style,	/* marginLeft */
	DOM2_RWAttr_DOMString_style,	/* marginRight */
	DOM2_RWAttr_DOMString_style,	/* marginTop */
	DOM2_RWAttr_DOMString_style,	/* markerOffset */
	DOM2_RWAttr_DOMString_style,	/* marks */
	DOM2_RWAttr_DOMString_style,	/* maxHeight */
	DOM2_RWAttr_DOMString_style,	/* maxWidth */
	DOM2_ROAttr_SimpleObj,	/* media */
	DOM2_RWAttr_DOMString,	/* mediaText */
	DOM2_RWAttr_DOMString_style,	/* minHeight */
	DOM2_RWAttr_DOMString_style,	/* minWidth */
	DOM2_RWAttr_DOMString_style,	/* opacity */
	DOM2_RWAttr_DOMString_style,	/* orphans */
	DOM2_RWAttr_DOMString_style,	/* outline */
	DOM2_RWAttr_DOMString_style,	/* outlineColor */
	DOM2_RWAttr_DOMString_style,	/* outlineStyle */
	DOM2_RWAttr_DOMString_style,	/* outlineWidth */
	DOM2_RWAttr_DOMString_style,	/* overflow */
	DOM2_RWAttr_DOMString_style,	/* overflowX */
	DOM2_RWAttr_DOMString_style,	/* overflowY */
	DOM2_ROAttr_Node,	/* ownerNode */
	DOM2_RWAttr_DOMString_style,	/* padding */
	DOM2_RWAttr_DOMString_style,	/* paddingBottom */
	DOM2_RWAttr_DOMString_style,	/* paddingLeft */
	DOM2_RWAttr_DOMString_style,	/* paddingRight */
	DOM2_RWAttr_DOMString_style,	/* paddingTop */
	DOM2_RWAttr_DOMString_style,	/* page */
	DOM2_RWAttr_DOMString_style,	/* pageBreakAfter */
	DOM2_RWAttr_DOMString_style,	/* pageBreakBefore */
	DOM2_RWAttr_DOMString_style,	/* pageBreakInside */
	DOM2_ROAttr_SimpleObj,	/* parentStyleSheet */
	DOM2_RWAttr_DOMString_style,	/* pause */
	DOM2_RWAttr_DOMString_style,	/* pauseAfter */
	DOM2_RWAttr_DOMString_style,	/* pauseBefore */
	DOM2_RWAttr_DOMString_style,	/* pitch */
	DOM2_RWAttr_DOMString_style,	/* pitchRange */
	DOM2_RWAttr_DOMString_style,	/* playDuring */
	DOM2_RWAttr_DOMString_style,	/* position */
	DOM2_RWAttr_DOMString_style,	/* quotes */
	DOM2_RWAttr_DOMString_style,	/* richness */
	DOM2_RWAttr_DOMString_style,	/* right */
	DOM2_RWAttr_DOMString_style,	/* size */
	DOM2_RWAttr_DOMString_style,	/* speak */
	DOM2_RWAttr_DOMString_style,	/* speakHeader */
	DOM2_RWAttr_DOMString_style,	/* speakNumeral */
	DOM2_RWAttr_DOMString_style,	/* speakPunctuation */
	DOM2_RWAttr_DOMString_style,	/* speechRate */
	DOM2_RWAttr_DOMString_style,	/* stress */
	DOM2_RWAttr_DOMString_style,	/* styleFloat */
	DOM2_RWAttr_DOMString_style,	/* tableLayout */
	DOM2_RWAttr_DOMString_style,	/* textAlign */
	DOM2_RWAttr_DOMString_style,	/* textDecoration */
	DOM2_RWAttr_DOMString_style,	/* textIndent */
	DOM2_RWAttr_DOMString_style,	/* textShadow */
	DOM2_RWAttr_DOMString_style,	/* textTransform */
	DOM2_ROAttr_DOMString,	/* title */
	DOM2_RWAttr_DOMString_style,	/* top */
	DOM2_ROAttr_DOMString,	/* type */
	DOM2_RWAttr_DOMString_style,	/* unicodeBidi */
	DOM2_RWAttr_DOMString_style,	/* verticalAlign */
	DOM2_RWAttr_DOMString_style,	/* visibility */
	DOM2_RWAttr_DOMString_style,	/* voiceFamily */
	DOM2_RWAttr_DOMString_style,	/* volume */
	DOM2_RWAttr_DOMString_style,	/* whiteSpace */
	DOM2_RWAttr_DOMString_style,	/* widows */
	DOM2_RWAttr_DOMString_style,	/* width */
	DOM2_RWAttr_DOMString_style,	/* wordSpacing */
	DOM2_RWAttr_DOMString_style,	/* zIndex */
};

void
TDOMModuleEntry_SetDOM2AttrProcTable(TDOMModuleEntry *self)
{
	self->fAttrProcTable = (TDOMAttrProc *)cSlim_DOM2Attr_Proc;
}

#endif /* SLIM_CONFIG_DOM */
#endif /* SLIM_CONFIG_LOOM */


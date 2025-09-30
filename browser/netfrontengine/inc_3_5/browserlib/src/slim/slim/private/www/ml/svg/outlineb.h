/*
	outlineb.h
	Copyright(c) 1996-2006 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/
#ifndef SLIM_WWW_OUTLINEB_H
#define SLIM_WWW_OUTLINEB_H

#include <slim/libcore.h>
#include <slim/libxml.h>
#include <slim/private/www/ml/svg/markupc.h>

SLIM_BEGIN_C_LINKAGE

#ifdef SLIM_CONFIG_USE_SVG

/* dummy */
extern SLIM_ROM TxxMLElementInfo cSlim_ElementInfo_Unknown;
extern SLIM_ROM TxxMLAttrInfo cSlim_AttrInfo_Unknown;

/* TXMLOutlineBuildCookie */

typedef struct TXMLOutlineBuildCookie_ TXMLOutlineBuildCookie;
typedef	TMarkupInfo *(*XMLOutlineBuilder_FindMarkupInfoProc) (TXMLOutlineBuildCookie *self, slim_split_ss *in_namespaceURI);

struct TXMLOutlineBuildCookie_ {
	/* Set by XMLOutlineBuilder */
	slim_pix  fCurrentElement;
	slim_bool fOnCData;
	/* Set by User */
	TPageOutline *fPageOutline;
	XMLOutlineBuilder_FindMarkupInfoProc fFindMarkupInfoProc;
	slim_bool fDoesIgnoreUnknowns;
	TXMLReader *fXMLReader;
};

#define XMLOutlineBuilder_FindMarkupInfo(cookie, url_ss) ((cookie)->fFindMarkupInfoProc((cookie), (url_ss)))

slim_int XMLOutlineBuilder_HandleStartDocument(TXMLContentHandler *self);
slim_int XMLOutlineBuilder_HandleEndDocument(TXMLContentHandler *self);
slim_int XMLOutlineBuilder_HandleStartElement(TXMLContentHandler *self, slim_split_ss *in_namespaceURI, slim_split_ss *in_localname, slim_split_ss *in_qname, TXMLAttributes *in_attr);
slim_int XMLOutlineBuilder_HandleEndElement(TXMLContentHandler *self, slim_split_ss *in_namespaceURI, slim_split_ss *in_localname, slim_split_ss *in_qname);
slim_int XMLOutlineBuilder_HandleCharacters(TXMLContentHandler *self, slim_char *in_str, slim_int in_off, slim_int in_len);
slim_int XMLOutlineBuilder_HandleIgnorableWhitespace(TXMLContentHandler *self, slim_char *in_str, slim_int in_off, slim_int in_len);

void XMLOutlineBuilder_Initialize(TXMLContentHandlerClass *in_content_handler_class, TXMLLexicalHandlerClass *in_lexical_handler_class);
void XMLOutlineBuilder_Finalize(TXMLContentHandlerClass *in_content_handler_class, TXMLLexicalHandlerClass *in_lexical_handler_class);
void XMLOutlineBuilder_InitHandler(TXMLContentHandler *in_content_handler, TXMLContentHandlerClass *in_content_handler_class,
							TXMLLexicalHandler *in_lexical_handler, TXMLLexicalHandlerClass *in_lexical_handler_class,
							TXMLOutlineBuildCookie *olb_cookie);
void XMLOutlineBuilder_TidyHandler(TXMLContentHandler *in_content_handler, TXMLLexicalHandler *in_lexical_handler);

#endif /* SLIM_CONFIG_USE_SVG */

SLIM_END_C_LINKAGE

#endif/*SLIM_WWW_OUTLINEB_H*/

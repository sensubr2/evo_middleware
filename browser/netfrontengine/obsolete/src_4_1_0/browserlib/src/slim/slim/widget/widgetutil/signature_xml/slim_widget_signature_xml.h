/*
	wsgtxml.h
	Copyright(c) 2008-2010 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#ifndef SLIM_WSGTXML_H
#define SLIM_WSGTXML_H

#include <slim/slim.h>

SLIM_BEGIN_C_LINKAGE

/* Debug Symbols */

#ifdef SLIM_CONFIG_DEBUG

/*
 * Define the following symbol if you want to use WidgetSignatureXMLParser_TEST() in order to do unit
 * test for the signature.xml parser when you modify the signature.xml parser.
 */
#ifdef SLIM_CONFIG_USE_WIDGET_XML_SIGNATURE
#define SLIM_CONFIG_DEBUG_WIDGET_SIGNATURE_XML_PARSER_TEST
#endif /* SLIM_CONFIG_USE_WIDGET_XML_SIGNATURE */

#endif /* SLIM_CONFIG_DEBUG */

#ifdef SLIM_CONFIG_USE_WIDGET_XML_SIGNATURE
/* TWidgetSignatureXMLParserClass */

struct TWidgetSignatureXMLParserClass_ {
	TXMLTokenizerClass fTokenizerClass;
	TTextXMLReaderClass fReaderClass;
	TXMLContentHandlerClass fContentHandlerClass;
};
typedef struct TWidgetSignatureXMLParserClass_ TWidgetSignatureXMLParserClass;
#endif /* SLIM_CONFIG_USE_WIDGET_XML_SIGNATURE */

#ifdef SLIM_CONFIG_USE_BONDI_SECURITY
/*
 * TWidgetSignatureCNInfo contains information about signature.xml of a widget content.
 */
struct TWidgetSignatureCNInfo_ {
	TString fKeyCN;
	TString fKeyRootCN;
};
typedef struct TWidgetSignatureCNInfo_ TWidgetSignatureCNInfo;

SLIM_API void TWidgetSignatureCNInfo_Initialize(TWidgetSignatureCNInfo *self);
SLIM_API void TWidgetSignatureCNInfo_Finalize(TWidgetSignatureCNInfo *self);
#endif /* SLIM_CONFIG_USE_BONDI_SECURITY */

#ifdef SLIM_CONFIG_DEBUG
#ifdef SLIM_CONFIG_DEBUG_WIDGET_SIGNATURE_XML_PARSER_TEST
SLIM_API void WidgetSignatureXMLParser_TEST(void);
#endif /* SLIM_CONFIG_DEBUG_WIDGET_SIGNATURE_XML_PARSER_TEST */
#endif /* SLIM_CONFIG_DEBUG */

SLIM_END_C_LINKAGE

#endif /* SLIM_WSGTXML_H */

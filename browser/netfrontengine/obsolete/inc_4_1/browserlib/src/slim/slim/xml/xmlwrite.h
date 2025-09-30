/*
	xmlwrite.h
	Copyright(c) 1996-2006 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#ifndef SLIM_XML_XMLWRITE_H
#define SLIM_XML_XMLWRITE_H

#include <slim/libcore.h>

SLIM_BEGIN_C_LINKAGE

/**
 * output interface for TXMLWriter.
 * TXMLWStringOutput supports output as string
 */
typedef struct iTXMLWStringOutput_ **TXMLWStringOutput;

/**
 * wrapper to TXMLWStringOutput_WriteSS()
 * @see TXMLWStringOutput_WriteSS()
 */
#define TXMLWStringOutput_WriteCS(self, s) TXMLWStringOutput_WriteSS((self), (s), slim_strlen(s))

/**
 * TXMLWriter instance
 */
typedef struct iTXMLWriter_ **TXMLWriter;

/**
 * TXMLWriter destructor
 */
#define TXMLWriter_StartElementCS(self, ns, s) TXMLWriter_StartElementSS((self), (ns), ((ns) ? slim_strlen(ns) : 0), (s), slim_strlen(s))
#define TXMLWriter_AddAttributeCS(self, ns, name, val) TXMLWriter_AddAttributeSS((self), (ns), ((ns) ? slim_strlen(ns) : 0), (name), slim_strlen(name), (val), slim_strlen(val))
#define TXMLWriter_AddAttributeCSInt(self, uri, name, val) TXMLWriter_AddAttributeSSInt((self), (uri), ((uri) ? slim_strlen(uri) : 0), (name), slim_strlen(name), (val))
#define TXMLWriter_AddNamespaceCS(self, uri, prefix) TXMLWriter_AddNamespaceSS((self), (uri), ((uri) ? slim_strlen(uri) : 0), (prefix), (prefix) ? slim_strlen(prefix) : 0)
#define TXMLWriter_AddTextCS(self, s) TXMLWriter_AddTextSS((self), (s), slim_strlen(s))
#define TXMLWriter_AddCDataCS(self, s) TXMLWriter_AddCDataSS((self), (s), slim_strlen(s))

#if 0 /* not implemented yet : will we use anyway ? */

SLIM_API slim_pix TXMLWriter_NewElementSS(TXMLWriter self, slim_pix in_ns, slim_chr* in_s, slim_int in_len);
SLIM_API slim_pix TXMLWriter_NewAttributeSS(TXMLWriter self, slim_pix in_ns, slim_chr* in_s, slim_int in_len);
SLIM_API slim_int TXMLWriter_UnsetDefaultNamespace(TXMLWriter self, slim_opaque in_tbd);
#endif

#if 0 /* not supported */
SLIM_API slim_int TXMLWriter_CommentSS(TXMLWriter self, slim_char* in_s, slim_int in_len);
SLIM_API slim_int TXMLWriter_PI(TXMLWriter self, slim_char* in_s, slim_int in_len);
SLIM_API slim_int TXMLWriter_AddChar(TXMLWriter self, slim_int in_c);
#endif

#define SLIM_XMLWRITER_NS_EMPTY_T SLIM_T("")

SLIM_END_C_LINKAGE

#endif/*SLIM_WWW_SVG_H*/


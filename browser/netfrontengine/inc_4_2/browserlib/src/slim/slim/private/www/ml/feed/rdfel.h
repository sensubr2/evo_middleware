/*
	rdfel.h
	Copyright(c) 1996-2007 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

/* DO NOT EDIT! This file is generated automagically. */

#ifndef SLIM_TOKEN_RDFEL_H
#define SLIM_TOKEN_RDFEL_H

#include <slim/basis/base.h>
#include <slim/basis/token.h>
#include <slim/private/www/ml/feed/rdfelid.h>

SLIM_BEGIN_C_LINKAGE

#include <slim/libwww.h>
#include <slim/www/ml/feed/rdf.h>


#define SLIM_TKOFF_BASE_RDFEL0	(0)
#define SLIM_TKNAM_BASE_RDFEL0	((slim_char *)cSlim_TokenName_RDFEL)
#define SLIM_TKOFF_RDFEL_Alt	(SLIM_TKOFF_BASE_RDFEL0 + 0)
#define SLIM_TKNAM_RDFEL_Alt	(SLIM_TKNAM_BASE_RDFEL0 + 0)
#define SLIM_TKLEN_RDFEL_Alt	(3)
#define SLIM_TOKEN_RDFEL_Alt	(RDFElementInfo_GetItem(SLIM_TKID_RDFEL_Alt))
#define SLIM_TKOFF_RDFEL_Bag	(SLIM_TKOFF_BASE_RDFEL0 + 4)
#define SLIM_TKNAM_RDFEL_Bag	(SLIM_TKNAM_BASE_RDFEL0 + 4)
#define SLIM_TKLEN_RDFEL_Bag	(3)
#define SLIM_TOKEN_RDFEL_Bag	(RDFElementInfo_GetItem(SLIM_TKID_RDFEL_Bag))
#define SLIM_TKOFF_RDFEL_Description	(SLIM_TKOFF_BASE_RDFEL0 + 8)
#define SLIM_TKNAM_RDFEL_Description	(SLIM_TKNAM_BASE_RDFEL0 + 8)
#define SLIM_TKLEN_RDFEL_Description	(11)
#define SLIM_TOKEN_RDFEL_Description	(RDFElementInfo_GetItem(SLIM_TKID_RDFEL_Description))
#define SLIM_TKOFF_RDFEL_ID	(SLIM_TKOFF_BASE_RDFEL0 + 20)
#define SLIM_TKNAM_RDFEL_ID	(SLIM_TKNAM_BASE_RDFEL0 + 20)
#define SLIM_TKLEN_RDFEL_ID	(2)
#define SLIM_TOKEN_RDFEL_ID	(RDFElementInfo_GetItem(SLIM_TKID_RDFEL_ID))
#define SLIM_TKOFF_RDFEL_List	(SLIM_TKOFF_BASE_RDFEL0 + 23)
#define SLIM_TKNAM_RDFEL_List	(SLIM_TKNAM_BASE_RDFEL0 + 23)
#define SLIM_TKLEN_RDFEL_List	(4)
#define SLIM_TOKEN_RDFEL_List	(RDFElementInfo_GetItem(SLIM_TKID_RDFEL_List))
#define SLIM_TKOFF_RDFEL_Property	(SLIM_TKOFF_BASE_RDFEL0 + 28)
#define SLIM_TKNAM_RDFEL_Property	(SLIM_TKNAM_BASE_RDFEL0 + 28)
#define SLIM_TKLEN_RDFEL_Property	(8)
#define SLIM_TOKEN_RDFEL_Property	(RDFElementInfo_GetItem(SLIM_TKID_RDFEL_Property))
#define SLIM_TKOFF_RDFEL_RDF	(SLIM_TKOFF_BASE_RDFEL0 + 37)
#define SLIM_TKNAM_RDFEL_RDF	(SLIM_TKNAM_BASE_RDFEL0 + 37)
#define SLIM_TKLEN_RDFEL_RDF	(3)
#define SLIM_TOKEN_RDFEL_RDF	(RDFElementInfo_GetItem(SLIM_TKID_RDFEL_RDF))
#define SLIM_TKOFF_RDFEL_Seq	(SLIM_TKOFF_BASE_RDFEL0 + 41)
#define SLIM_TKNAM_RDFEL_Seq	(SLIM_TKNAM_BASE_RDFEL0 + 41)
#define SLIM_TKLEN_RDFEL_Seq	(3)
#define SLIM_TOKEN_RDFEL_Seq	(RDFElementInfo_GetItem(SLIM_TKID_RDFEL_Seq))
#define SLIM_TKOFF_RDFEL_Statement	(SLIM_TKOFF_BASE_RDFEL0 + 45)
#define SLIM_TKNAM_RDFEL_Statement	(SLIM_TKNAM_BASE_RDFEL0 + 45)
#define SLIM_TKLEN_RDFEL_Statement	(9)
#define SLIM_TOKEN_RDFEL_Statement	(RDFElementInfo_GetItem(SLIM_TKID_RDFEL_Statement))
#define SLIM_TKOFF_RDFEL_XMLLiteral	(SLIM_TKOFF_BASE_RDFEL0 + 55)
#define SLIM_TKNAM_RDFEL_XMLLiteral	(SLIM_TKNAM_BASE_RDFEL0 + 55)
#define SLIM_TKLEN_RDFEL_XMLLiteral	(10)
#define SLIM_TOKEN_RDFEL_XMLLiteral	(RDFElementInfo_GetItem(SLIM_TKID_RDFEL_XMLLiteral))
#define SLIM_TKOFF_RDFEL_about	(SLIM_TKOFF_BASE_RDFEL0 + 66)
#define SLIM_TKNAM_RDFEL_about	(SLIM_TKNAM_BASE_RDFEL0 + 66)
#define SLIM_TKLEN_RDFEL_about	(5)
#define SLIM_TOKEN_RDFEL_about	(RDFElementInfo_GetItem(SLIM_TKID_RDFEL_about))
#define SLIM_TKOFF_RDFEL_aboutEach	(SLIM_TKOFF_BASE_RDFEL0 + 72)
#define SLIM_TKNAM_RDFEL_aboutEach	(SLIM_TKNAM_BASE_RDFEL0 + 72)
#define SLIM_TKLEN_RDFEL_aboutEach	(9)
#define SLIM_TOKEN_RDFEL_aboutEach	(RDFElementInfo_GetItem(SLIM_TKID_RDFEL_aboutEach))
#define SLIM_TKOFF_RDFEL_aboutEachPrefix	(SLIM_TKOFF_BASE_RDFEL0 + 82)
#define SLIM_TKNAM_RDFEL_aboutEachPrefix	(SLIM_TKNAM_BASE_RDFEL0 + 82)
#define SLIM_TKLEN_RDFEL_aboutEachPrefix	(15)
#define SLIM_TOKEN_RDFEL_aboutEachPrefix	(RDFElementInfo_GetItem(SLIM_TKID_RDFEL_aboutEachPrefix))
#define SLIM_TKOFF_RDFEL_bagID	(SLIM_TKOFF_BASE_RDFEL0 + 98)
#define SLIM_TKNAM_RDFEL_bagID	(SLIM_TKNAM_BASE_RDFEL0 + 98)
#define SLIM_TKLEN_RDFEL_bagID	(5)
#define SLIM_TOKEN_RDFEL_bagID	(RDFElementInfo_GetItem(SLIM_TKID_RDFEL_bagID))
#define SLIM_TKOFF_RDFEL_dataType	(SLIM_TKOFF_BASE_RDFEL0 + 104)
#define SLIM_TKNAM_RDFEL_dataType	(SLIM_TKNAM_BASE_RDFEL0 + 104)
#define SLIM_TKLEN_RDFEL_dataType	(8)
#define SLIM_TOKEN_RDFEL_dataType	(RDFElementInfo_GetItem(SLIM_TKID_RDFEL_dataType))
#define SLIM_TKOFF_RDFEL_first	(SLIM_TKOFF_BASE_RDFEL0 + 113)
#define SLIM_TKNAM_RDFEL_first	(SLIM_TKNAM_BASE_RDFEL0 + 113)
#define SLIM_TKLEN_RDFEL_first	(5)
#define SLIM_TOKEN_RDFEL_first	(RDFElementInfo_GetItem(SLIM_TKID_RDFEL_first))
#define SLIM_TKOFF_RDFEL_li	(SLIM_TKOFF_BASE_RDFEL0 + 119)
#define SLIM_TKNAM_RDFEL_li	(SLIM_TKNAM_BASE_RDFEL0 + 119)
#define SLIM_TKLEN_RDFEL_li	(2)
#define SLIM_TOKEN_RDFEL_li	(RDFElementInfo_GetItem(SLIM_TKID_RDFEL_li))
#define SLIM_TKOFF_RDFEL_nil	(SLIM_TKOFF_BASE_RDFEL0 + 122)
#define SLIM_TKNAM_RDFEL_nil	(SLIM_TKNAM_BASE_RDFEL0 + 122)
#define SLIM_TKLEN_RDFEL_nil	(3)
#define SLIM_TOKEN_RDFEL_nil	(RDFElementInfo_GetItem(SLIM_TKID_RDFEL_nil))
#define SLIM_TKOFF_RDFEL_nodeID	(SLIM_TKOFF_BASE_RDFEL0 + 126)
#define SLIM_TKNAM_RDFEL_nodeID	(SLIM_TKNAM_BASE_RDFEL0 + 126)
#define SLIM_TKLEN_RDFEL_nodeID	(6)
#define SLIM_TOKEN_RDFEL_nodeID	(RDFElementInfo_GetItem(SLIM_TKID_RDFEL_nodeID))
#define SLIM_TKOFF_RDFEL_object	(SLIM_TKOFF_BASE_RDFEL0 + 133)
#define SLIM_TKNAM_RDFEL_object	(SLIM_TKNAM_BASE_RDFEL0 + 133)
#define SLIM_TKLEN_RDFEL_object	(6)
#define SLIM_TOKEN_RDFEL_object	(RDFElementInfo_GetItem(SLIM_TKID_RDFEL_object))
#define SLIM_TKOFF_RDFEL_parseType	(SLIM_TKOFF_BASE_RDFEL0 + 140)
#define SLIM_TKNAM_RDFEL_parseType	(SLIM_TKNAM_BASE_RDFEL0 + 140)
#define SLIM_TKLEN_RDFEL_parseType	(9)
#define SLIM_TOKEN_RDFEL_parseType	(RDFElementInfo_GetItem(SLIM_TKID_RDFEL_parseType))
#define SLIM_TKOFF_RDFEL_predicate	(SLIM_TKOFF_BASE_RDFEL0 + 150)
#define SLIM_TKNAM_RDFEL_predicate	(SLIM_TKNAM_BASE_RDFEL0 + 150)
#define SLIM_TKLEN_RDFEL_predicate	(9)
#define SLIM_TOKEN_RDFEL_predicate	(RDFElementInfo_GetItem(SLIM_TKID_RDFEL_predicate))
#define SLIM_TKOFF_RDFEL_resource	(SLIM_TKOFF_BASE_RDFEL0 + 160)
#define SLIM_TKNAM_RDFEL_resource	(SLIM_TKNAM_BASE_RDFEL0 + 160)
#define SLIM_TKLEN_RDFEL_resource	(8)
#define SLIM_TOKEN_RDFEL_resource	(RDFElementInfo_GetItem(SLIM_TKID_RDFEL_resource))
#define SLIM_TKOFF_RDFEL_rest	(SLIM_TKOFF_BASE_RDFEL0 + 169)
#define SLIM_TKNAM_RDFEL_rest	(SLIM_TKNAM_BASE_RDFEL0 + 169)
#define SLIM_TKLEN_RDFEL_rest	(4)
#define SLIM_TOKEN_RDFEL_rest	(RDFElementInfo_GetItem(SLIM_TKID_RDFEL_rest))
#define SLIM_TKOFF_RDFEL_subject	(SLIM_TKOFF_BASE_RDFEL0 + 174)
#define SLIM_TKNAM_RDFEL_subject	(SLIM_TKNAM_BASE_RDFEL0 + 174)
#define SLIM_TKLEN_RDFEL_subject	(7)
#define SLIM_TOKEN_RDFEL_subject	(RDFElementInfo_GetItem(SLIM_TKID_RDFEL_subject))
#define SLIM_TKOFF_RDFEL_value	(SLIM_TKOFF_BASE_RDFEL0 + 182)
#define SLIM_TKNAM_RDFEL_value	(SLIM_TKNAM_BASE_RDFEL0 + 182)
#define SLIM_TKLEN_RDFEL_value	(5)
#define SLIM_TOKEN_RDFEL_value	(RDFElementInfo_GetItem(SLIM_TKID_RDFEL_value))
#define SLIM_TKOFF_BASE_RDFEL1	(SLIM_TKOFF_BASE_RDFEL0 + 188)
#define SLIM_TKNAM_BASE_RDFEL1	(SLIM_TKNAM_BASE_RDFEL0 + SLIM_TKOFF_BASE_RDFEL1)
#define SLIM_TKLEN_TOTAL_RDFEL	SLIM_TKOFF_BASE_RDFEL1

extern SLIM_ROM slim_char cSlim_TokenName_RDFEL[SLIM_TKLEN_TOTAL_RDFEL];

extern SLIM_ROM TRDFElementInfo cSlim_Token_RDFEL[SLIM_TOKEN_RDFEL_TOKENS];
#define RDFElementInfo_GetItem(id)		((TRDFElementInfo *)&cSlim_Token_RDFEL[(id)])
#define RDFElementInfo_GetItemName(id)	((slim_char *)cSlim_TokenName_RDFEL + ((TToken *)&cSlim_Token_RDFEL[(id)])->fOffset)
#define RDFElementInfo_GetItemNameLen(id)	(((TToken *)&cSlim_Token_RDFEL[(id)])->fLength)

TRDFElementInfo *RDFElementInfo_CaseFindSS(slim_char *in_s, slim_int in_slen);

SLIM_END_C_LINKAGE
#endif

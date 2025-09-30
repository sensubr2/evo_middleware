/*
	flmnsuri.h
	Copyright(c) 2007 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

/* $Header: $ */

/* DO NOT EDIT! This file is generated automagically. */

#ifndef SLIM_TOKEN_FLMNSURI_H
#define SLIM_TOKEN_FLMNSURI_H

#include <slim/basis/base.h>
#include <slim/basis/token.h>
#include <slim/package/fl3/flmnsuriid.h>

SLIM_BEGIN_C_LINKAGE


#include <slim/package/fl3/flmetadata.h>

struct TFLMNSURIInfo_ {
	TToken fBase;
	slim_int fFLMSchemaID;
};
typedef struct TFLMNSURIInfo_ TFLMNSURIInfo;

#define TFLMNSURIInfo_FLMSchemaID(self) ((self)->fFLMSchemaID)

#define SLIM_TOKEN_FLMNSURI_UNKNOWN	((TFLMNSURIInfo *)&cSlim_Token_FLMNSURI_UNKNOWN)
extern SLIM_ROM TFLMNSURIInfo cSlim_Token_FLMNSURI_UNKNOWN;

#define SLIM_TKOFF_BASE_FLMNSURI0	(0)
#define SLIM_TKNAM_BASE_FLMNSURI0	((slim_char *)cSlim_TokenName_FLMNSURI)
#define SLIM_TKOFF_FLMNSURI_http___www_w3_org_1999_02_22_rdf_syntax_ns_	(SLIM_TKOFF_BASE_FLMNSURI0 + 0)
#define SLIM_TKNAM_FLMNSURI_http___www_w3_org_1999_02_22_rdf_syntax_ns_	(SLIM_TKNAM_BASE_FLMNSURI0 + 0)
#define SLIM_TKLEN_FLMNSURI_http___www_w3_org_1999_02_22_rdf_syntax_ns_	(43)
#define SLIM_TOKEN_FLMNSURI_http___www_w3_org_1999_02_22_rdf_syntax_ns_	(FLMNSURIInfo_GetItem(SLIM_TKID_FLMNSURI_http___www_w3_org_1999_02_22_rdf_syntax_ns_))
#define SLIM_TKOFF_FLMNSURI_http___purl_org_dc_elements_1_1_	(SLIM_TKOFF_BASE_FLMNSURI0 + 44)
#define SLIM_TKNAM_FLMNSURI_http___purl_org_dc_elements_1_1_	(SLIM_TKNAM_BASE_FLMNSURI0 + 44)
#define SLIM_TKLEN_FLMNSURI_http___purl_org_dc_elements_1_1_	(32)
#define SLIM_TOKEN_FLMNSURI_http___purl_org_dc_elements_1_1_	(FLMNSURIInfo_GetItem(SLIM_TKID_FLMNSURI_http___purl_org_dc_elements_1_1_))
#define SLIM_TKOFF_FLMNSURI_http___ns_adobe_com_swf_1_0_	(SLIM_TKOFF_BASE_FLMNSURI0 + 77)
#define SLIM_TKNAM_FLMNSURI_http___ns_adobe_com_swf_1_0_	(SLIM_TKNAM_BASE_FLMNSURI0 + 77)
#define SLIM_TKLEN_FLMNSURI_http___ns_adobe_com_swf_1_0_	(28)
#define SLIM_TOKEN_FLMNSURI_http___ns_adobe_com_swf_1_0_	(FLMNSURIInfo_GetItem(SLIM_TKID_FLMNSURI_http___ns_adobe_com_swf_1_0_))
#define SLIM_TKOFF_FLMNSURI_http___ns_adobe_com_xap_1_0_mm_	(SLIM_TKOFF_BASE_FLMNSURI0 + 106)
#define SLIM_TKNAM_FLMNSURI_http___ns_adobe_com_xap_1_0_mm_	(SLIM_TKNAM_BASE_FLMNSURI0 + 106)
#define SLIM_TKLEN_FLMNSURI_http___ns_adobe_com_xap_1_0_mm_	(31)
#define SLIM_TOKEN_FLMNSURI_http___ns_adobe_com_xap_1_0_mm_	(FLMNSURIInfo_GetItem(SLIM_TKID_FLMNSURI_http___ns_adobe_com_xap_1_0_mm_))
#define SLIM_TKOFF_FLMNSURI_http___ns_adobe_com_xmp_1_0_DynamicMedia_	(SLIM_TKOFF_BASE_FLMNSURI0 + 138)
#define SLIM_TKNAM_FLMNSURI_http___ns_adobe_com_xmp_1_0_DynamicMedia_	(SLIM_TKNAM_BASE_FLMNSURI0 + 138)
#define SLIM_TKLEN_FLMNSURI_http___ns_adobe_com_xmp_1_0_DynamicMedia_	(41)
#define SLIM_TOKEN_FLMNSURI_http___ns_adobe_com_xmp_1_0_DynamicMedia_	(FLMNSURIInfo_GetItem(SLIM_TKID_FLMNSURI_http___ns_adobe_com_xmp_1_0_DynamicMedia_))
#define SLIM_TKOFF_FLMNSURI_http___www_w3_org_1999_xlink	(SLIM_TKOFF_BASE_FLMNSURI0 + 180)
#define SLIM_TKNAM_FLMNSURI_http___www_w3_org_1999_xlink	(SLIM_TKNAM_BASE_FLMNSURI0 + 180)
#define SLIM_TKLEN_FLMNSURI_http___www_w3_org_1999_xlink	(28)
#define SLIM_TOKEN_FLMNSURI_http___www_w3_org_1999_xlink	(FLMNSURIInfo_GetItem(SLIM_TKID_FLMNSURI_http___www_w3_org_1999_xlink))
#define SLIM_TKOFF_BASE_FLMNSURI1	(SLIM_TKOFF_BASE_FLMNSURI0 + 209)
#define SLIM_TKNAM_BASE_FLMNSURI1	(SLIM_TKNAM_BASE_FLMNSURI0 + SLIM_TKOFF_BASE_FLMNSURI1)
#define SLIM_TKLEN_TOTAL_FLMNSURI	SLIM_TKOFF_BASE_FLMNSURI1

extern SLIM_ROM slim_char cSlim_TokenName_FLMNSURI[SLIM_TKLEN_TOTAL_FLMNSURI];

extern SLIM_ROM TFLMNSURIInfo cSlim_Token_FLMNSURI[SLIM_TOKEN_FLMNSURI_TOKENS];
#define FLMNSURIInfo_GetItem(id)		((TFLMNSURIInfo *)&cSlim_Token_FLMNSURI[(id)])
#define FLMNSURIInfo_GetItemName(id)	((slim_char *)cSlim_TokenName_FLMNSURI + ((TToken *)&cSlim_Token_FLMNSURI[(id)])->fOffset)
#define FLMNSURIInfo_GetItemNameLen(id)	(((TToken *)&cSlim_Token_FLMNSURI[(id)])->fLength)

TFLMNSURIInfo *FLMNSURIInfo_CaseFindSS(slim_char *in_s, slim_int in_slen);

SLIM_END_C_LINKAGE
#endif

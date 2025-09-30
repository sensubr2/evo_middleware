/*
	atomat.h
	Copyright(c) 1996-2007 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

/* DO NOT EDIT! This file is generated automagically. */

#ifndef SLIM_TOKEN_ATOMAT_H
#define SLIM_TOKEN_ATOMAT_H

#include <slim/basis/base.h>
#include <slim/basis/token.h>
#include <slim/private/www/ml/feed/atomatid.h>

SLIM_BEGIN_C_LINKAGE

#include <slim/libwww.h>
#include <slim/www/ml/feed/atom.h>


#define SLIM_TKOFF_BASE_ATOMAT0	(0)
#define SLIM_TKNAM_BASE_ATOMAT0	((slim_char *)cSlim_TokenName_ATOMAT)
#define SLIM_TKOFF_ATOMAT_href	(SLIM_TKOFF_BASE_ATOMAT0 + 0)
#define SLIM_TKNAM_ATOMAT_href	(SLIM_TKNAM_BASE_ATOMAT0 + 0)
#define SLIM_TKLEN_ATOMAT_href	(4)
#define SLIM_TOKEN_ATOMAT_href	(AtomAttrInfo_GetItem(SLIM_TKID_ATOMAT_href))
#define SLIM_TKOFF_ATOMAT_hreflang	(SLIM_TKOFF_BASE_ATOMAT0 + 5)
#define SLIM_TKNAM_ATOMAT_hreflang	(SLIM_TKNAM_BASE_ATOMAT0 + 5)
#define SLIM_TKLEN_ATOMAT_hreflang	(8)
#define SLIM_TOKEN_ATOMAT_hreflang	(AtomAttrInfo_GetItem(SLIM_TKID_ATOMAT_hreflang))
#define SLIM_TKOFF_ATOMAT_label	(SLIM_TKOFF_BASE_ATOMAT0 + 14)
#define SLIM_TKNAM_ATOMAT_label	(SLIM_TKNAM_BASE_ATOMAT0 + 14)
#define SLIM_TKLEN_ATOMAT_label	(5)
#define SLIM_TOKEN_ATOMAT_label	(AtomAttrInfo_GetItem(SLIM_TKID_ATOMAT_label))
#define SLIM_TKOFF_ATOMAT_length	(SLIM_TKOFF_BASE_ATOMAT0 + 20)
#define SLIM_TKNAM_ATOMAT_length	(SLIM_TKNAM_BASE_ATOMAT0 + 20)
#define SLIM_TKLEN_ATOMAT_length	(6)
#define SLIM_TOKEN_ATOMAT_length	(AtomAttrInfo_GetItem(SLIM_TKID_ATOMAT_length))
#define SLIM_TKOFF_ATOMAT_mode	(SLIM_TKOFF_BASE_ATOMAT0 + 27)
#define SLIM_TKNAM_ATOMAT_mode	(SLIM_TKNAM_BASE_ATOMAT0 + 27)
#define SLIM_TKLEN_ATOMAT_mode	(4)
#define SLIM_TOKEN_ATOMAT_mode	(AtomAttrInfo_GetItem(SLIM_TKID_ATOMAT_mode))
#define SLIM_TKOFF_ATOMAT_rel	(SLIM_TKOFF_BASE_ATOMAT0 + 32)
#define SLIM_TKNAM_ATOMAT_rel	(SLIM_TKNAM_BASE_ATOMAT0 + 32)
#define SLIM_TKLEN_ATOMAT_rel	(3)
#define SLIM_TOKEN_ATOMAT_rel	(AtomAttrInfo_GetItem(SLIM_TKID_ATOMAT_rel))
#define SLIM_TKOFF_ATOMAT_scheme	(SLIM_TKOFF_BASE_ATOMAT0 + 36)
#define SLIM_TKNAM_ATOMAT_scheme	(SLIM_TKNAM_BASE_ATOMAT0 + 36)
#define SLIM_TKLEN_ATOMAT_scheme	(6)
#define SLIM_TOKEN_ATOMAT_scheme	(AtomAttrInfo_GetItem(SLIM_TKID_ATOMAT_scheme))
#define SLIM_TKOFF_ATOMAT_src	(SLIM_TKOFF_BASE_ATOMAT0 + 43)
#define SLIM_TKNAM_ATOMAT_src	(SLIM_TKNAM_BASE_ATOMAT0 + 43)
#define SLIM_TKLEN_ATOMAT_src	(3)
#define SLIM_TOKEN_ATOMAT_src	(AtomAttrInfo_GetItem(SLIM_TKID_ATOMAT_src))
#define SLIM_TKOFF_ATOMAT_term	(SLIM_TKOFF_BASE_ATOMAT0 + 47)
#define SLIM_TKNAM_ATOMAT_term	(SLIM_TKNAM_BASE_ATOMAT0 + 47)
#define SLIM_TKLEN_ATOMAT_term	(4)
#define SLIM_TOKEN_ATOMAT_term	(AtomAttrInfo_GetItem(SLIM_TKID_ATOMAT_term))
#define SLIM_TKOFF_ATOMAT_title	(SLIM_TKOFF_BASE_ATOMAT0 + 52)
#define SLIM_TKNAM_ATOMAT_title	(SLIM_TKNAM_BASE_ATOMAT0 + 52)
#define SLIM_TKLEN_ATOMAT_title	(5)
#define SLIM_TOKEN_ATOMAT_title	(AtomAttrInfo_GetItem(SLIM_TKID_ATOMAT_title))
#define SLIM_TKOFF_ATOMAT_type	(SLIM_TKOFF_BASE_ATOMAT0 + 58)
#define SLIM_TKNAM_ATOMAT_type	(SLIM_TKNAM_BASE_ATOMAT0 + 58)
#define SLIM_TKLEN_ATOMAT_type	(4)
#define SLIM_TOKEN_ATOMAT_type	(AtomAttrInfo_GetItem(SLIM_TKID_ATOMAT_type))
#define SLIM_TKOFF_ATOMAT_uri	(SLIM_TKOFF_BASE_ATOMAT0 + 63)
#define SLIM_TKNAM_ATOMAT_uri	(SLIM_TKNAM_BASE_ATOMAT0 + 63)
#define SLIM_TKLEN_ATOMAT_uri	(3)
#define SLIM_TOKEN_ATOMAT_uri	(AtomAttrInfo_GetItem(SLIM_TKID_ATOMAT_uri))
#define SLIM_TKOFF_ATOMAT_url	(SLIM_TKOFF_BASE_ATOMAT0 + 67)
#define SLIM_TKNAM_ATOMAT_url	(SLIM_TKNAM_BASE_ATOMAT0 + 67)
#define SLIM_TKLEN_ATOMAT_url	(3)
#define SLIM_TOKEN_ATOMAT_url	(AtomAttrInfo_GetItem(SLIM_TKID_ATOMAT_url))
#define SLIM_TKOFF_ATOMAT_version	(SLIM_TKOFF_BASE_ATOMAT0 + 71)
#define SLIM_TKNAM_ATOMAT_version	(SLIM_TKNAM_BASE_ATOMAT0 + 71)
#define SLIM_TKLEN_ATOMAT_version	(7)
#define SLIM_TOKEN_ATOMAT_version	(AtomAttrInfo_GetItem(SLIM_TKID_ATOMAT_version))
#define SLIM_TKOFF_BASE_ATOMAT1	(SLIM_TKOFF_BASE_ATOMAT0 + 79)
#define SLIM_TKNAM_BASE_ATOMAT1	(SLIM_TKNAM_BASE_ATOMAT0 + SLIM_TKOFF_BASE_ATOMAT1)
#define SLIM_TKLEN_TOTAL_ATOMAT	SLIM_TKOFF_BASE_ATOMAT1

extern SLIM_ROM slim_char cSlim_TokenName_ATOMAT[SLIM_TKLEN_TOTAL_ATOMAT];

extern SLIM_ROM TAtomAttrInfo cSlim_Token_ATOMAT[SLIM_TOKEN_ATOMAT_TOKENS];
#define AtomAttrInfo_GetItem(id)		((TAtomAttrInfo *)&cSlim_Token_ATOMAT[(id)])
#define AtomAttrInfo_GetItemName(id)	((slim_char *)cSlim_TokenName_ATOMAT + ((TToken *)&cSlim_Token_ATOMAT[(id)])->fOffset)
#define AtomAttrInfo_GetItemNameLen(id)	(((TToken *)&cSlim_Token_ATOMAT[(id)])->fLength)

TAtomAttrInfo *AtomAttrInfo_CaseFindSS(slim_char *in_s, slim_int in_slen);

SLIM_END_C_LINKAGE
#endif

/*
	atomel.h
	Copyright(c) 1996-2007 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

/* DO NOT EDIT! This file is generated automagically. */

#ifndef SLIM_TOKEN_ATOMEL_H
#define SLIM_TOKEN_ATOMEL_H

#include <slim/basis/base.h>
#include <slim/basis/token.h>
#include <slim/private/www/ml/feed/atomelid.h>

SLIM_BEGIN_C_LINKAGE

#include <slim/libwww.h>
#include <slim/www/ml/feed/atom.h>


#define SLIM_TKOFF_BASE_ATOMEL0	(0)
#define SLIM_TKNAM_BASE_ATOMEL0	((slim_char *)cSlim_TokenName_ATOMEL)
#define SLIM_TKOFF_ATOMEL_author	(SLIM_TKOFF_BASE_ATOMEL0 + 0)
#define SLIM_TKNAM_ATOMEL_author	(SLIM_TKNAM_BASE_ATOMEL0 + 0)
#define SLIM_TKLEN_ATOMEL_author	(6)
#define SLIM_TOKEN_ATOMEL_author	(AtomElementInfo_GetItem(SLIM_TKID_ATOMEL_author))
#define SLIM_TKOFF_ATOMEL_category	(SLIM_TKOFF_BASE_ATOMEL0 + 7)
#define SLIM_TKNAM_ATOMEL_category	(SLIM_TKNAM_BASE_ATOMEL0 + 7)
#define SLIM_TKLEN_ATOMEL_category	(8)
#define SLIM_TOKEN_ATOMEL_category	(AtomElementInfo_GetItem(SLIM_TKID_ATOMEL_category))
#define SLIM_TKOFF_ATOMEL_content	(SLIM_TKOFF_BASE_ATOMEL0 + 16)
#define SLIM_TKNAM_ATOMEL_content	(SLIM_TKNAM_BASE_ATOMEL0 + 16)
#define SLIM_TKLEN_ATOMEL_content	(7)
#define SLIM_TOKEN_ATOMEL_content	(AtomElementInfo_GetItem(SLIM_TKID_ATOMEL_content))
#define SLIM_TKOFF_ATOMEL_contributor	(SLIM_TKOFF_BASE_ATOMEL0 + 24)
#define SLIM_TKNAM_ATOMEL_contributor	(SLIM_TKNAM_BASE_ATOMEL0 + 24)
#define SLIM_TKLEN_ATOMEL_contributor	(11)
#define SLIM_TOKEN_ATOMEL_contributor	(AtomElementInfo_GetItem(SLIM_TKID_ATOMEL_contributor))
#define SLIM_TKOFF_ATOMEL_copyright	(SLIM_TKOFF_BASE_ATOMEL0 + 36)
#define SLIM_TKNAM_ATOMEL_copyright	(SLIM_TKNAM_BASE_ATOMEL0 + 36)
#define SLIM_TKLEN_ATOMEL_copyright	(9)
#define SLIM_TOKEN_ATOMEL_copyright	(AtomElementInfo_GetItem(SLIM_TKID_ATOMEL_copyright))
#define SLIM_TKOFF_ATOMEL_created	(SLIM_TKOFF_BASE_ATOMEL0 + 46)
#define SLIM_TKNAM_ATOMEL_created	(SLIM_TKNAM_BASE_ATOMEL0 + 46)
#define SLIM_TKLEN_ATOMEL_created	(7)
#define SLIM_TOKEN_ATOMEL_created	(AtomElementInfo_GetItem(SLIM_TKID_ATOMEL_created))
#define SLIM_TKOFF_ATOMEL_email	(SLIM_TKOFF_BASE_ATOMEL0 + 54)
#define SLIM_TKNAM_ATOMEL_email	(SLIM_TKNAM_BASE_ATOMEL0 + 54)
#define SLIM_TKLEN_ATOMEL_email	(5)
#define SLIM_TOKEN_ATOMEL_email	(AtomElementInfo_GetItem(SLIM_TKID_ATOMEL_email))
#define SLIM_TKOFF_ATOMEL_entry	(SLIM_TKOFF_BASE_ATOMEL0 + 60)
#define SLIM_TKNAM_ATOMEL_entry	(SLIM_TKNAM_BASE_ATOMEL0 + 60)
#define SLIM_TKLEN_ATOMEL_entry	(5)
#define SLIM_TOKEN_ATOMEL_entry	(AtomElementInfo_GetItem(SLIM_TKID_ATOMEL_entry))
#define SLIM_TKOFF_ATOMEL_feed	(SLIM_TKOFF_BASE_ATOMEL0 + 66)
#define SLIM_TKNAM_ATOMEL_feed	(SLIM_TKNAM_BASE_ATOMEL0 + 66)
#define SLIM_TKLEN_ATOMEL_feed	(4)
#define SLIM_TOKEN_ATOMEL_feed	(AtomElementInfo_GetItem(SLIM_TKID_ATOMEL_feed))
#define SLIM_TKOFF_ATOMEL_generator	(SLIM_TKOFF_BASE_ATOMEL0 + 71)
#define SLIM_TKNAM_ATOMEL_generator	(SLIM_TKNAM_BASE_ATOMEL0 + 71)
#define SLIM_TKLEN_ATOMEL_generator	(9)
#define SLIM_TOKEN_ATOMEL_generator	(AtomElementInfo_GetItem(SLIM_TKID_ATOMEL_generator))
#define SLIM_TKOFF_ATOMEL_icon	(SLIM_TKOFF_BASE_ATOMEL0 + 81)
#define SLIM_TKNAM_ATOMEL_icon	(SLIM_TKNAM_BASE_ATOMEL0 + 81)
#define SLIM_TKLEN_ATOMEL_icon	(4)
#define SLIM_TOKEN_ATOMEL_icon	(AtomElementInfo_GetItem(SLIM_TKID_ATOMEL_icon))
#define SLIM_TKOFF_ATOMEL_id	(SLIM_TKOFF_BASE_ATOMEL0 + 86)
#define SLIM_TKNAM_ATOMEL_id	(SLIM_TKNAM_BASE_ATOMEL0 + 86)
#define SLIM_TKLEN_ATOMEL_id	(2)
#define SLIM_TOKEN_ATOMEL_id	(AtomElementInfo_GetItem(SLIM_TKID_ATOMEL_id))
#define SLIM_TKOFF_ATOMEL_info	(SLIM_TKOFF_BASE_ATOMEL0 + 89)
#define SLIM_TKNAM_ATOMEL_info	(SLIM_TKNAM_BASE_ATOMEL0 + 89)
#define SLIM_TKLEN_ATOMEL_info	(4)
#define SLIM_TOKEN_ATOMEL_info	(AtomElementInfo_GetItem(SLIM_TKID_ATOMEL_info))
#define SLIM_TKOFF_ATOMEL_issued	(SLIM_TKOFF_BASE_ATOMEL0 + 94)
#define SLIM_TKNAM_ATOMEL_issued	(SLIM_TKNAM_BASE_ATOMEL0 + 94)
#define SLIM_TKLEN_ATOMEL_issued	(6)
#define SLIM_TOKEN_ATOMEL_issued	(AtomElementInfo_GetItem(SLIM_TKID_ATOMEL_issued))
#define SLIM_TKOFF_ATOMEL_link	(SLIM_TKOFF_BASE_ATOMEL0 + 101)
#define SLIM_TKNAM_ATOMEL_link	(SLIM_TKNAM_BASE_ATOMEL0 + 101)
#define SLIM_TKLEN_ATOMEL_link	(4)
#define SLIM_TOKEN_ATOMEL_link	(AtomElementInfo_GetItem(SLIM_TKID_ATOMEL_link))
#define SLIM_TKOFF_ATOMEL_logo	(SLIM_TKOFF_BASE_ATOMEL0 + 106)
#define SLIM_TKNAM_ATOMEL_logo	(SLIM_TKNAM_BASE_ATOMEL0 + 106)
#define SLIM_TKLEN_ATOMEL_logo	(4)
#define SLIM_TOKEN_ATOMEL_logo	(AtomElementInfo_GetItem(SLIM_TKID_ATOMEL_logo))
#define SLIM_TKOFF_ATOMEL_modified	(SLIM_TKOFF_BASE_ATOMEL0 + 111)
#define SLIM_TKNAM_ATOMEL_modified	(SLIM_TKNAM_BASE_ATOMEL0 + 111)
#define SLIM_TKLEN_ATOMEL_modified	(8)
#define SLIM_TOKEN_ATOMEL_modified	(AtomElementInfo_GetItem(SLIM_TKID_ATOMEL_modified))
#define SLIM_TKOFF_ATOMEL_name	(SLIM_TKOFF_BASE_ATOMEL0 + 120)
#define SLIM_TKNAM_ATOMEL_name	(SLIM_TKNAM_BASE_ATOMEL0 + 120)
#define SLIM_TKLEN_ATOMEL_name	(4)
#define SLIM_TOKEN_ATOMEL_name	(AtomElementInfo_GetItem(SLIM_TKID_ATOMEL_name))
#define SLIM_TKOFF_ATOMEL_published	(SLIM_TKOFF_BASE_ATOMEL0 + 125)
#define SLIM_TKNAM_ATOMEL_published	(SLIM_TKNAM_BASE_ATOMEL0 + 125)
#define SLIM_TKLEN_ATOMEL_published	(9)
#define SLIM_TOKEN_ATOMEL_published	(AtomElementInfo_GetItem(SLIM_TKID_ATOMEL_published))
#define SLIM_TKOFF_ATOMEL_rights	(SLIM_TKOFF_BASE_ATOMEL0 + 135)
#define SLIM_TKNAM_ATOMEL_rights	(SLIM_TKNAM_BASE_ATOMEL0 + 135)
#define SLIM_TKLEN_ATOMEL_rights	(6)
#define SLIM_TOKEN_ATOMEL_rights	(AtomElementInfo_GetItem(SLIM_TKID_ATOMEL_rights))
#define SLIM_TKOFF_ATOMEL_source	(SLIM_TKOFF_BASE_ATOMEL0 + 142)
#define SLIM_TKNAM_ATOMEL_source	(SLIM_TKNAM_BASE_ATOMEL0 + 142)
#define SLIM_TKLEN_ATOMEL_source	(6)
#define SLIM_TOKEN_ATOMEL_source	(AtomElementInfo_GetItem(SLIM_TKID_ATOMEL_source))
#define SLIM_TKOFF_ATOMEL_subtitle	(SLIM_TKOFF_BASE_ATOMEL0 + 149)
#define SLIM_TKNAM_ATOMEL_subtitle	(SLIM_TKNAM_BASE_ATOMEL0 + 149)
#define SLIM_TKLEN_ATOMEL_subtitle	(8)
#define SLIM_TOKEN_ATOMEL_subtitle	(AtomElementInfo_GetItem(SLIM_TKID_ATOMEL_subtitle))
#define SLIM_TKOFF_ATOMEL_summary	(SLIM_TKOFF_BASE_ATOMEL0 + 158)
#define SLIM_TKNAM_ATOMEL_summary	(SLIM_TKNAM_BASE_ATOMEL0 + 158)
#define SLIM_TKLEN_ATOMEL_summary	(7)
#define SLIM_TOKEN_ATOMEL_summary	(AtomElementInfo_GetItem(SLIM_TKID_ATOMEL_summary))
#define SLIM_TKOFF_ATOMEL_tagline	(SLIM_TKOFF_BASE_ATOMEL0 + 166)
#define SLIM_TKNAM_ATOMEL_tagline	(SLIM_TKNAM_BASE_ATOMEL0 + 166)
#define SLIM_TKLEN_ATOMEL_tagline	(7)
#define SLIM_TOKEN_ATOMEL_tagline	(AtomElementInfo_GetItem(SLIM_TKID_ATOMEL_tagline))
#define SLIM_TKOFF_ATOMEL_title	(SLIM_TKOFF_BASE_ATOMEL0 + 174)
#define SLIM_TKNAM_ATOMEL_title	(SLIM_TKNAM_BASE_ATOMEL0 + 174)
#define SLIM_TKLEN_ATOMEL_title	(5)
#define SLIM_TOKEN_ATOMEL_title	(AtomElementInfo_GetItem(SLIM_TKID_ATOMEL_title))
#define SLIM_TKOFF_ATOMEL_updated	(SLIM_TKOFF_BASE_ATOMEL0 + 180)
#define SLIM_TKNAM_ATOMEL_updated	(SLIM_TKNAM_BASE_ATOMEL0 + 180)
#define SLIM_TKLEN_ATOMEL_updated	(7)
#define SLIM_TOKEN_ATOMEL_updated	(AtomElementInfo_GetItem(SLIM_TKID_ATOMEL_updated))
#define SLIM_TKOFF_ATOMEL_uri	(SLIM_TKOFF_BASE_ATOMEL0 + 188)
#define SLIM_TKNAM_ATOMEL_uri	(SLIM_TKNAM_BASE_ATOMEL0 + 188)
#define SLIM_TKLEN_ATOMEL_uri	(3)
#define SLIM_TOKEN_ATOMEL_uri	(AtomElementInfo_GetItem(SLIM_TKID_ATOMEL_uri))
#define SLIM_TKOFF_ATOMEL_url	(SLIM_TKOFF_BASE_ATOMEL0 + 192)
#define SLIM_TKNAM_ATOMEL_url	(SLIM_TKNAM_BASE_ATOMEL0 + 192)
#define SLIM_TKLEN_ATOMEL_url	(3)
#define SLIM_TOKEN_ATOMEL_url	(AtomElementInfo_GetItem(SLIM_TKID_ATOMEL_url))
#define SLIM_TKOFF_BASE_ATOMEL1	(SLIM_TKOFF_BASE_ATOMEL0 + 196)
#define SLIM_TKNAM_BASE_ATOMEL1	(SLIM_TKNAM_BASE_ATOMEL0 + SLIM_TKOFF_BASE_ATOMEL1)
#define SLIM_TKLEN_TOTAL_ATOMEL	SLIM_TKOFF_BASE_ATOMEL1

extern SLIM_ROM slim_char cSlim_TokenName_ATOMEL[SLIM_TKLEN_TOTAL_ATOMEL];

extern SLIM_ROM TAtomElementInfo cSlim_Token_ATOMEL[SLIM_TOKEN_ATOMEL_TOKENS];
#define AtomElementInfo_GetItem(id)		((TAtomElementInfo *)&cSlim_Token_ATOMEL[(id)])
#define AtomElementInfo_GetItemName(id)	((slim_char *)cSlim_TokenName_ATOMEL + ((TToken *)&cSlim_Token_ATOMEL[(id)])->fOffset)
#define AtomElementInfo_GetItemNameLen(id)	(((TToken *)&cSlim_Token_ATOMEL[(id)])->fLength)

TAtomElementInfo *AtomElementInfo_CaseFindSS(slim_char *in_s, slim_int in_slen);

SLIM_END_C_LINKAGE
#endif

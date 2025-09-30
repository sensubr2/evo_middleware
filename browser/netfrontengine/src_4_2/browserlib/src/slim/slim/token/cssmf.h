/*
	cssmf.h
	Copyright(c) 1996-2011 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

/* DO NOT EDIT! This file is generated automatically. */

#ifndef SLIM_TOKEN_CSSMF_H
#define SLIM_TOKEN_CSSMF_H

#include <slim/basis/base.h>
#include <slim/basis/token.h>
#include <slim/token/cssmfid.h>

SLIM_BEGIN_C_LINKAGE

struct TCSSMediaFeatureInfo_ {
	TToken fBase;	/* must be the first field */
	slim_int fMediaGroups;
	slim_byte fValueType;
	slim_byte fRestrictions;
};
typedef struct TCSSMediaFeatureInfo_ TCSSMediaFeatureInfo;

#define SLIM_TKOFF_BASE_CSSMF0	(0)
#define SLIM_TKNAM_BASE_CSSMF0	((slim_char *)cSlim_TokenName_CSSMF)
#define SLIM_TKOFF_CSSMF_width	(SLIM_TKOFF_BASE_CSSMF0 + 0)
#define SLIM_TKNAM_CSSMF_width	(SLIM_TKNAM_BASE_CSSMF0 + 0)
#define SLIM_TKLEN_CSSMF_width	(5)
#define SLIM_TOKEN_CSSMF_width	(CSSMediaFeatureInfo_GetItem(SLIM_TKID_CSSMF_width))
#define SLIM_TKOFF_CSSMF_min_width	(SLIM_TKOFF_BASE_CSSMF0 + 6)
#define SLIM_TKNAM_CSSMF_min_width	(SLIM_TKNAM_BASE_CSSMF0 + 6)
#define SLIM_TKLEN_CSSMF_min_width	(9)
#define SLIM_TOKEN_CSSMF_min_width	(CSSMediaFeatureInfo_GetItem(SLIM_TKID_CSSMF_min_width))
#define SLIM_TKOFF_CSSMF_max_width	(SLIM_TKOFF_BASE_CSSMF0 + 16)
#define SLIM_TKNAM_CSSMF_max_width	(SLIM_TKNAM_BASE_CSSMF0 + 16)
#define SLIM_TKLEN_CSSMF_max_width	(9)
#define SLIM_TOKEN_CSSMF_max_width	(CSSMediaFeatureInfo_GetItem(SLIM_TKID_CSSMF_max_width))
#define SLIM_TKOFF_CSSMF_height	(SLIM_TKOFF_BASE_CSSMF0 + 26)
#define SLIM_TKNAM_CSSMF_height	(SLIM_TKNAM_BASE_CSSMF0 + 26)
#define SLIM_TKLEN_CSSMF_height	(6)
#define SLIM_TOKEN_CSSMF_height	(CSSMediaFeatureInfo_GetItem(SLIM_TKID_CSSMF_height))
#define SLIM_TKOFF_CSSMF_min_height	(SLIM_TKOFF_BASE_CSSMF0 + 33)
#define SLIM_TKNAM_CSSMF_min_height	(SLIM_TKNAM_BASE_CSSMF0 + 33)
#define SLIM_TKLEN_CSSMF_min_height	(10)
#define SLIM_TOKEN_CSSMF_min_height	(CSSMediaFeatureInfo_GetItem(SLIM_TKID_CSSMF_min_height))
#define SLIM_TKOFF_CSSMF_max_height	(SLIM_TKOFF_BASE_CSSMF0 + 44)
#define SLIM_TKNAM_CSSMF_max_height	(SLIM_TKNAM_BASE_CSSMF0 + 44)
#define SLIM_TKLEN_CSSMF_max_height	(10)
#define SLIM_TOKEN_CSSMF_max_height	(CSSMediaFeatureInfo_GetItem(SLIM_TKID_CSSMF_max_height))
#define SLIM_TKOFF_CSSMF_device_width	(SLIM_TKOFF_BASE_CSSMF0 + 55)
#define SLIM_TKNAM_CSSMF_device_width	(SLIM_TKNAM_BASE_CSSMF0 + 55)
#define SLIM_TKLEN_CSSMF_device_width	(12)
#define SLIM_TOKEN_CSSMF_device_width	(CSSMediaFeatureInfo_GetItem(SLIM_TKID_CSSMF_device_width))
#define SLIM_TKOFF_CSSMF_min_device_width	(SLIM_TKOFF_BASE_CSSMF0 + 68)
#define SLIM_TKNAM_CSSMF_min_device_width	(SLIM_TKNAM_BASE_CSSMF0 + 68)
#define SLIM_TKLEN_CSSMF_min_device_width	(16)
#define SLIM_TOKEN_CSSMF_min_device_width	(CSSMediaFeatureInfo_GetItem(SLIM_TKID_CSSMF_min_device_width))
#define SLIM_TKOFF_CSSMF_max_device_width	(SLIM_TKOFF_BASE_CSSMF0 + 85)
#define SLIM_TKNAM_CSSMF_max_device_width	(SLIM_TKNAM_BASE_CSSMF0 + 85)
#define SLIM_TKLEN_CSSMF_max_device_width	(16)
#define SLIM_TOKEN_CSSMF_max_device_width	(CSSMediaFeatureInfo_GetItem(SLIM_TKID_CSSMF_max_device_width))
#define SLIM_TKOFF_CSSMF_device_height	(SLIM_TKOFF_BASE_CSSMF0 + 102)
#define SLIM_TKNAM_CSSMF_device_height	(SLIM_TKNAM_BASE_CSSMF0 + 102)
#define SLIM_TKLEN_CSSMF_device_height	(13)
#define SLIM_TOKEN_CSSMF_device_height	(CSSMediaFeatureInfo_GetItem(SLIM_TKID_CSSMF_device_height))
#define SLIM_TKOFF_CSSMF_min_device_height	(SLIM_TKOFF_BASE_CSSMF0 + 116)
#define SLIM_TKNAM_CSSMF_min_device_height	(SLIM_TKNAM_BASE_CSSMF0 + 116)
#define SLIM_TKLEN_CSSMF_min_device_height	(17)
#define SLIM_TOKEN_CSSMF_min_device_height	(CSSMediaFeatureInfo_GetItem(SLIM_TKID_CSSMF_min_device_height))
#define SLIM_TKOFF_CSSMF_max_device_height	(SLIM_TKOFF_BASE_CSSMF0 + 134)
#define SLIM_TKNAM_CSSMF_max_device_height	(SLIM_TKNAM_BASE_CSSMF0 + 134)
#define SLIM_TKLEN_CSSMF_max_device_height	(17)
#define SLIM_TOKEN_CSSMF_max_device_height	(CSSMediaFeatureInfo_GetItem(SLIM_TKID_CSSMF_max_device_height))
#define SLIM_TKOFF_CSSMF_orientation	(SLIM_TKOFF_BASE_CSSMF0 + 152)
#define SLIM_TKNAM_CSSMF_orientation	(SLIM_TKNAM_BASE_CSSMF0 + 152)
#define SLIM_TKLEN_CSSMF_orientation	(11)
#define SLIM_TOKEN_CSSMF_orientation	(CSSMediaFeatureInfo_GetItem(SLIM_TKID_CSSMF_orientation))
#define SLIM_TKOFF_CSSMF_aspect_ratio	(SLIM_TKOFF_BASE_CSSMF0 + 164)
#define SLIM_TKNAM_CSSMF_aspect_ratio	(SLIM_TKNAM_BASE_CSSMF0 + 164)
#define SLIM_TKLEN_CSSMF_aspect_ratio	(12)
#define SLIM_TOKEN_CSSMF_aspect_ratio	(CSSMediaFeatureInfo_GetItem(SLIM_TKID_CSSMF_aspect_ratio))
#define SLIM_TKOFF_CSSMF_min_aspect_ratio	(SLIM_TKOFF_BASE_CSSMF0 + 177)
#define SLIM_TKNAM_CSSMF_min_aspect_ratio	(SLIM_TKNAM_BASE_CSSMF0 + 177)
#define SLIM_TKLEN_CSSMF_min_aspect_ratio	(16)
#define SLIM_TOKEN_CSSMF_min_aspect_ratio	(CSSMediaFeatureInfo_GetItem(SLIM_TKID_CSSMF_min_aspect_ratio))
#define SLIM_TKOFF_CSSMF_max_aspect_ratio	(SLIM_TKOFF_BASE_CSSMF0 + 194)
#define SLIM_TKNAM_CSSMF_max_aspect_ratio	(SLIM_TKNAM_BASE_CSSMF0 + 194)
#define SLIM_TKLEN_CSSMF_max_aspect_ratio	(16)
#define SLIM_TOKEN_CSSMF_max_aspect_ratio	(CSSMediaFeatureInfo_GetItem(SLIM_TKID_CSSMF_max_aspect_ratio))
#define SLIM_TKOFF_CSSMF_device_aspect_ratio	(SLIM_TKOFF_BASE_CSSMF0 + 211)
#define SLIM_TKNAM_CSSMF_device_aspect_ratio	(SLIM_TKNAM_BASE_CSSMF0 + 211)
#define SLIM_TKLEN_CSSMF_device_aspect_ratio	(19)
#define SLIM_TOKEN_CSSMF_device_aspect_ratio	(CSSMediaFeatureInfo_GetItem(SLIM_TKID_CSSMF_device_aspect_ratio))
#define SLIM_TKOFF_CSSMF_min_device_aspect_ratio	(SLIM_TKOFF_BASE_CSSMF0 + 231)
#define SLIM_TKNAM_CSSMF_min_device_aspect_ratio	(SLIM_TKNAM_BASE_CSSMF0 + 231)
#define SLIM_TKLEN_CSSMF_min_device_aspect_ratio	(23)
#define SLIM_TOKEN_CSSMF_min_device_aspect_ratio	(CSSMediaFeatureInfo_GetItem(SLIM_TKID_CSSMF_min_device_aspect_ratio))
#define SLIM_TKOFF_CSSMF_max_device_aspect_ratio	(SLIM_TKOFF_BASE_CSSMF0 + 255)
#define SLIM_TKNAM_CSSMF_max_device_aspect_ratio	(SLIM_TKNAM_BASE_CSSMF0 + 255)
#define SLIM_TKLEN_CSSMF_max_device_aspect_ratio	(23)
#define SLIM_TOKEN_CSSMF_max_device_aspect_ratio	(CSSMediaFeatureInfo_GetItem(SLIM_TKID_CSSMF_max_device_aspect_ratio))
#define SLIM_TKOFF_CSSMF_color	(SLIM_TKOFF_BASE_CSSMF0 + 279)
#define SLIM_TKNAM_CSSMF_color	(SLIM_TKNAM_BASE_CSSMF0 + 279)
#define SLIM_TKLEN_CSSMF_color	(5)
#define SLIM_TOKEN_CSSMF_color	(CSSMediaFeatureInfo_GetItem(SLIM_TKID_CSSMF_color))
#define SLIM_TKOFF_CSSMF_min_color	(SLIM_TKOFF_BASE_CSSMF0 + 285)
#define SLIM_TKNAM_CSSMF_min_color	(SLIM_TKNAM_BASE_CSSMF0 + 285)
#define SLIM_TKLEN_CSSMF_min_color	(9)
#define SLIM_TOKEN_CSSMF_min_color	(CSSMediaFeatureInfo_GetItem(SLIM_TKID_CSSMF_min_color))
#define SLIM_TKOFF_CSSMF_max_color	(SLIM_TKOFF_BASE_CSSMF0 + 295)
#define SLIM_TKNAM_CSSMF_max_color	(SLIM_TKNAM_BASE_CSSMF0 + 295)
#define SLIM_TKLEN_CSSMF_max_color	(9)
#define SLIM_TOKEN_CSSMF_max_color	(CSSMediaFeatureInfo_GetItem(SLIM_TKID_CSSMF_max_color))
#define SLIM_TKOFF_CSSMF_color_index	(SLIM_TKOFF_BASE_CSSMF0 + 305)
#define SLIM_TKNAM_CSSMF_color_index	(SLIM_TKNAM_BASE_CSSMF0 + 305)
#define SLIM_TKLEN_CSSMF_color_index	(11)
#define SLIM_TOKEN_CSSMF_color_index	(CSSMediaFeatureInfo_GetItem(SLIM_TKID_CSSMF_color_index))
#define SLIM_TKOFF_CSSMF_min_color_index	(SLIM_TKOFF_BASE_CSSMF0 + 317)
#define SLIM_TKNAM_CSSMF_min_color_index	(SLIM_TKNAM_BASE_CSSMF0 + 317)
#define SLIM_TKLEN_CSSMF_min_color_index	(15)
#define SLIM_TOKEN_CSSMF_min_color_index	(CSSMediaFeatureInfo_GetItem(SLIM_TKID_CSSMF_min_color_index))
#define SLIM_TKOFF_CSSMF_max_color_index	(SLIM_TKOFF_BASE_CSSMF0 + 333)
#define SLIM_TKNAM_CSSMF_max_color_index	(SLIM_TKNAM_BASE_CSSMF0 + 333)
#define SLIM_TKLEN_CSSMF_max_color_index	(15)
#define SLIM_TOKEN_CSSMF_max_color_index	(CSSMediaFeatureInfo_GetItem(SLIM_TKID_CSSMF_max_color_index))
#define SLIM_TKOFF_CSSMF_monochrome	(SLIM_TKOFF_BASE_CSSMF0 + 349)
#define SLIM_TKNAM_CSSMF_monochrome	(SLIM_TKNAM_BASE_CSSMF0 + 349)
#define SLIM_TKLEN_CSSMF_monochrome	(10)
#define SLIM_TOKEN_CSSMF_monochrome	(CSSMediaFeatureInfo_GetItem(SLIM_TKID_CSSMF_monochrome))
#define SLIM_TKOFF_CSSMF_min_monochrome	(SLIM_TKOFF_BASE_CSSMF0 + 360)
#define SLIM_TKNAM_CSSMF_min_monochrome	(SLIM_TKNAM_BASE_CSSMF0 + 360)
#define SLIM_TKLEN_CSSMF_min_monochrome	(14)
#define SLIM_TOKEN_CSSMF_min_monochrome	(CSSMediaFeatureInfo_GetItem(SLIM_TKID_CSSMF_min_monochrome))
#define SLIM_TKOFF_CSSMF_max_monochrome	(SLIM_TKOFF_BASE_CSSMF0 + 375)
#define SLIM_TKNAM_CSSMF_max_monochrome	(SLIM_TKNAM_BASE_CSSMF0 + 375)
#define SLIM_TKLEN_CSSMF_max_monochrome	(14)
#define SLIM_TOKEN_CSSMF_max_monochrome	(CSSMediaFeatureInfo_GetItem(SLIM_TKID_CSSMF_max_monochrome))
#define SLIM_TKOFF_CSSMF_resolution	(SLIM_TKOFF_BASE_CSSMF0 + 390)
#define SLIM_TKNAM_CSSMF_resolution	(SLIM_TKNAM_BASE_CSSMF0 + 390)
#define SLIM_TKLEN_CSSMF_resolution	(10)
#define SLIM_TOKEN_CSSMF_resolution	(CSSMediaFeatureInfo_GetItem(SLIM_TKID_CSSMF_resolution))
#define SLIM_TKOFF_CSSMF_min_resolution	(SLIM_TKOFF_BASE_CSSMF0 + 401)
#define SLIM_TKNAM_CSSMF_min_resolution	(SLIM_TKNAM_BASE_CSSMF0 + 401)
#define SLIM_TKLEN_CSSMF_min_resolution	(14)
#define SLIM_TOKEN_CSSMF_min_resolution	(CSSMediaFeatureInfo_GetItem(SLIM_TKID_CSSMF_min_resolution))
#define SLIM_TKOFF_CSSMF_max_resolution	(SLIM_TKOFF_BASE_CSSMF0 + 416)
#define SLIM_TKNAM_CSSMF_max_resolution	(SLIM_TKNAM_BASE_CSSMF0 + 416)
#define SLIM_TKLEN_CSSMF_max_resolution	(14)
#define SLIM_TOKEN_CSSMF_max_resolution	(CSSMediaFeatureInfo_GetItem(SLIM_TKID_CSSMF_max_resolution))
#define SLIM_TKOFF_CSSMF_scan	(SLIM_TKOFF_BASE_CSSMF0 + 431)
#define SLIM_TKNAM_CSSMF_scan	(SLIM_TKNAM_BASE_CSSMF0 + 431)
#define SLIM_TKLEN_CSSMF_scan	(4)
#define SLIM_TOKEN_CSSMF_scan	(CSSMediaFeatureInfo_GetItem(SLIM_TKID_CSSMF_scan))
#define SLIM_TKOFF_CSSMF_grid	(SLIM_TKOFF_BASE_CSSMF0 + 436)
#define SLIM_TKNAM_CSSMF_grid	(SLIM_TKNAM_BASE_CSSMF0 + 436)
#define SLIM_TKLEN_CSSMF_grid	(4)
#define SLIM_TOKEN_CSSMF_grid	(CSSMediaFeatureInfo_GetItem(SLIM_TKID_CSSMF_grid))
#define SLIM_TKOFF_BASE_CSSMF1	(SLIM_TKOFF_BASE_CSSMF0 + 441)
#define SLIM_TKNAM_BASE_CSSMF1	(SLIM_TKNAM_BASE_CSSMF0 + SLIM_TKOFF_BASE_CSSMF1)
#define SLIM_TKLEN_TOTAL_CSSMF	SLIM_TKOFF_BASE_CSSMF1

extern SLIM_ROM slim_char cSlim_TokenName_CSSMF[SLIM_TKLEN_TOTAL_CSSMF];

extern SLIM_ROM TCSSMediaFeatureInfo cSlim_Token_CSSMF[SLIM_TOKEN_CSSMF_TOKENS];
#define CSSMediaFeatureInfo_GetItem(id)		((TCSSMediaFeatureInfo *)&cSlim_Token_CSSMF[(id)])
#define CSSMediaFeatureInfo_GetItemName(id)	((slim_char *)cSlim_TokenName_CSSMF + ((TToken *)&cSlim_Token_CSSMF[(id)])->fOffset)
#define CSSMediaFeatureInfo_GetItemNameLen(id)	(((TToken *)&cSlim_Token_CSSMF[(id)])->fLength)

TCSSMediaFeatureInfo *CSSMediaFeatureInfo_FindSS(slim_char *in_s, slim_int in_slen);

SLIM_END_C_LINKAGE
#endif

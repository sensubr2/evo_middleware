/*
	wvmval.h
	Copyright(c) 1996-2010 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

/* DO NOT EDIT! This file is generated automagically. */

#ifndef SLIM_TOKEN_WVMVAL_H
#define SLIM_TOKEN_WVMVAL_H

#include <slim/basis/base.h>
#include <slim/basis/token.h>
#include <slim/private/widget/widgetutil/config_xml/wvmvalid.h>

SLIM_BEGIN_C_LINKAGE

struct TWidgetConfigXMLViewmodesValueInfo_ {
	TToken fBase;	/* must be the first field */
};
typedef struct TWidgetConfigXMLViewmodesValueInfo_ TWidgetConfigXMLViewmodesValueInfo;

#define SLIM_TKOFF_BASE_WVMVAL0	(0)
#define SLIM_TKNAM_BASE_WVMVAL0	((slim_char *)cSlim_TokenName_WVMVAL)
#define SLIM_TKOFF_WVMVAL_floating	(SLIM_TKOFF_BASE_WVMVAL0 + 0)
#define SLIM_TKNAM_WVMVAL_floating	(SLIM_TKNAM_BASE_WVMVAL0 + 0)
#define SLIM_TKLEN_WVMVAL_floating	(8)
#define SLIM_TOKEN_WVMVAL_floating	(WidgetConfigXMLViewmodesValueInfo_GetItem(SLIM_TKID_WVMVAL_floating))
#define SLIM_TKOFF_WVMVAL_all	(SLIM_TKOFF_BASE_WVMVAL0 + 9)
#define SLIM_TKNAM_WVMVAL_all	(SLIM_TKNAM_BASE_WVMVAL0 + 9)
#define SLIM_TKLEN_WVMVAL_all	(3)
#define SLIM_TOKEN_WVMVAL_all	(WidgetConfigXMLViewmodesValueInfo_GetItem(SLIM_TKID_WVMVAL_all))
#define SLIM_TKOFF_WVMVAL_application	(SLIM_TKOFF_BASE_WVMVAL0 + 13)
#define SLIM_TKNAM_WVMVAL_application	(SLIM_TKNAM_BASE_WVMVAL0 + 13)
#define SLIM_TKLEN_WVMVAL_application	(11)
#define SLIM_TOKEN_WVMVAL_application	(WidgetConfigXMLViewmodesValueInfo_GetItem(SLIM_TKID_WVMVAL_application))
#define SLIM_TKOFF_WVMVAL_fullscreen	(SLIM_TKOFF_BASE_WVMVAL0 + 25)
#define SLIM_TKNAM_WVMVAL_fullscreen	(SLIM_TKNAM_BASE_WVMVAL0 + 25)
#define SLIM_TKLEN_WVMVAL_fullscreen	(10)
#define SLIM_TOKEN_WVMVAL_fullscreen	(WidgetConfigXMLViewmodesValueInfo_GetItem(SLIM_TKID_WVMVAL_fullscreen))
#define SLIM_TKOFF_WVMVAL_mini	(SLIM_TKOFF_BASE_WVMVAL0 + 36)
#define SLIM_TKNAM_WVMVAL_mini	(SLIM_TKNAM_BASE_WVMVAL0 + 36)
#define SLIM_TKLEN_WVMVAL_mini	(4)
#define SLIM_TOKEN_WVMVAL_mini	(WidgetConfigXMLViewmodesValueInfo_GetItem(SLIM_TKID_WVMVAL_mini))
#define SLIM_TKOFF_WVMVAL_docked	(SLIM_TKOFF_BASE_WVMVAL0 + 41)
#define SLIM_TKNAM_WVMVAL_docked	(SLIM_TKNAM_BASE_WVMVAL0 + 41)
#define SLIM_TKLEN_WVMVAL_docked	(6)
#define SLIM_TOKEN_WVMVAL_docked	(WidgetConfigXMLViewmodesValueInfo_GetItem(SLIM_TKID_WVMVAL_docked))
#define SLIM_TKOFF_BASE_WVMVAL1	(SLIM_TKOFF_BASE_WVMVAL0 + 48)
#define SLIM_TKNAM_BASE_WVMVAL1	(SLIM_TKNAM_BASE_WVMVAL0 + SLIM_TKOFF_BASE_WVMVAL1)
#define SLIM_TKLEN_TOTAL_WVMVAL	SLIM_TKOFF_BASE_WVMVAL1

extern SLIM_ROM slim_char cSlim_TokenName_WVMVAL[SLIM_TKLEN_TOTAL_WVMVAL];

extern SLIM_ROM TWidgetConfigXMLViewmodesValueInfo cSlim_Token_WVMVAL[SLIM_TOKEN_WVMVAL_TOKENS];
#define WidgetConfigXMLViewmodesValueInfo_GetItem(id)		((TWidgetConfigXMLViewmodesValueInfo *)&cSlim_Token_WVMVAL[(id)])
#define WidgetConfigXMLViewmodesValueInfo_GetItemName(id)	((slim_char *)cSlim_TokenName_WVMVAL + ((TToken *)&cSlim_Token_WVMVAL[(id)])->fOffset)
#define WidgetConfigXMLViewmodesValueInfo_GetItemNameLen(id)	(((TToken *)&cSlim_Token_WVMVAL[(id)])->fLength)

TWidgetConfigXMLViewmodesValueInfo *WidgetConfigXMLViewmodesValueInfo_CaseFindSS(slim_char *in_s, slim_int in_slen);

SLIM_END_C_LINKAGE
#endif

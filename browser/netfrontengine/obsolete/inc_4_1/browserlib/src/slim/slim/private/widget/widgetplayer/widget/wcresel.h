/*
	wcresel.h
	Copyright(c) 1996-2010 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

/* DO NOT EDIT! This file is generated automagically. */

#ifndef SLIM_TOKEN_WCRESEL_H
#define SLIM_TOKEN_WCRESEL_H

#include <slim/basis/base.h>
#include <slim/basis/token.h>
#include <slim/private/widget/widgetplayer/widget/wcreselid.h>

SLIM_BEGIN_C_LINKAGE

struct TWContentResXMLElementInfo_ {
	TToken fBase;	/* must be the first field */
};
typedef struct TWContentResXMLElementInfo_ TWContentResXMLElementInfo;

#define SLIM_TKOFF_BASE_WCRESEL0	(0)
#define SLIM_TKNAM_BASE_WCRESEL0	((slim_char *)cSlim_TokenName_WCRESEL)
#define SLIM_TKOFF_WCRESEL_nfw	(SLIM_TKOFF_BASE_WCRESEL0 + 0)
#define SLIM_TKNAM_WCRESEL_nfw	(SLIM_TKNAM_BASE_WCRESEL0 + 0)
#define SLIM_TKLEN_WCRESEL_nfw	(3)
#define SLIM_TOKEN_WCRESEL_nfw	(WContentResXMLElementInfo_GetItem(SLIM_TKID_WCRESEL_nfw))
#define SLIM_TKOFF_WCRESEL_widget	(SLIM_TKOFF_BASE_WCRESEL0 + 4)
#define SLIM_TKNAM_WCRESEL_widget	(SLIM_TKNAM_BASE_WCRESEL0 + 4)
#define SLIM_TKLEN_WCRESEL_widget	(6)
#define SLIM_TOKEN_WCRESEL_widget	(WContentResXMLElementInfo_GetItem(SLIM_TKID_WCRESEL_widget))
#define SLIM_TKOFF_WCRESEL_update	(SLIM_TKOFF_BASE_WCRESEL0 + 11)
#define SLIM_TKNAM_WCRESEL_update	(SLIM_TKNAM_BASE_WCRESEL0 + 11)
#define SLIM_TKLEN_WCRESEL_update	(6)
#define SLIM_TOKEN_WCRESEL_update	(WContentResXMLElementInfo_GetItem(SLIM_TKID_WCRESEL_update))
#define SLIM_TKOFF_WCRESEL_blacklisted	(SLIM_TKOFF_BASE_WCRESEL0 + 18)
#define SLIM_TKNAM_WCRESEL_blacklisted	(SLIM_TKNAM_BASE_WCRESEL0 + 18)
#define SLIM_TKLEN_WCRESEL_blacklisted	(11)
#define SLIM_TOKEN_WCRESEL_blacklisted	(WContentResXMLElementInfo_GetItem(SLIM_TKID_WCRESEL_blacklisted))
#define SLIM_TKOFF_WCRESEL_falsified	(SLIM_TKOFF_BASE_WCRESEL0 + 30)
#define SLIM_TKNAM_WCRESEL_falsified	(SLIM_TKNAM_BASE_WCRESEL0 + 30)
#define SLIM_TKLEN_WCRESEL_falsified	(9)
#define SLIM_TOKEN_WCRESEL_falsified	(WContentResXMLElementInfo_GetItem(SLIM_TKID_WCRESEL_falsified))
#define SLIM_TKOFF_BASE_WCRESEL1	(SLIM_TKOFF_BASE_WCRESEL0 + 40)
#define SLIM_TKNAM_BASE_WCRESEL1	(SLIM_TKNAM_BASE_WCRESEL0 + SLIM_TKOFF_BASE_WCRESEL1)
#define SLIM_TKLEN_TOTAL_WCRESEL	SLIM_TKOFF_BASE_WCRESEL1

extern SLIM_ROM slim_char cSlim_TokenName_WCRESEL[SLIM_TKLEN_TOTAL_WCRESEL];

extern SLIM_ROM TWContentResXMLElementInfo cSlim_Token_WCRESEL[SLIM_TOKEN_WCRESEL_TOKENS];
#define WContentResXMLElementInfo_GetItem(id)		((TWContentResXMLElementInfo *)&cSlim_Token_WCRESEL[(id)])
#define WContentResXMLElementInfo_GetItemName(id)	((slim_char *)cSlim_TokenName_WCRESEL + ((TToken *)&cSlim_Token_WCRESEL[(id)])->fOffset)
#define WContentResXMLElementInfo_GetItemNameLen(id)	(((TToken *)&cSlim_Token_WCRESEL[(id)])->fLength)

TWContentResXMLElementInfo *WContentResXMLElementInfo_CaseFindSS(slim_char *in_s, slim_int in_slen);

SLIM_END_C_LINKAGE
#endif

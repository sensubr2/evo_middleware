/*
	dom0const.h
	Copyright(c) 1996-2012 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

/* DO NOT EDIT! This file is generated automatically. */

#ifndef SLIM_TOKEN_DOM0CONST_H
#define SLIM_TOKEN_DOM0CONST_H

#include <slim/basis/base.h>
#include <slim/basis/token.h>
#include <slim/private/token/dom0constid.h>
#ifdef SLIM_CONFIG_LOOM
#include <sii/base.h>
#endif /* SLIM_CONFIG_LOOM */

#ifdef SLIM_CONFIG_USE_HBBTV_ERRATA

SLIM_BEGIN_C_LINKAGE

#ifdef SLIM_CONFIG_DOM

#ifdef SLIM_CONFIG_LOOM
#include <slim/www/loom_dom.h>
#else /* start !SLIM_CONFIG_LOOM */
#include <slim/www/dom.h>
#endif /* end !SLIM_CONFIG_LOOM */
#include <slim/private/token/dom0m.h>

#define SLIM_DOM0_C_PositionError_POSITION_UNAVAILABLE 2
#define SLIM_DOM0_C_PositionError_TIMEOUT 3
#define SLIM_DOM0_C_PositionError_PERMISSION_DENIED 1

struct TDOM0ConstInfo_ {
    TToken fBase;	/* must be the first field */
    slim_int fType;
    slim_int fValue;
};
typedef struct TDOM0ConstInfo_ TDOM0ConstInfo;
struct TDOM0ConstInterfaceInfo_ {
    slim_int fIFType;
    slim_char *fName;
    slim_int fLen;
};
typedef struct TDOM0ConstInterfaceInfo_ TDOM0ConstInterfaceInfo;
extern SLIM_ROM TDOMConstInterfaceInfo gSlim_DOMConstInterfaceTable[1];

#define SLIM_TKOFF_BASE_DOM0Const0	(0)
#ifdef SLIM_CONFIG_LOOM
#define SLIM_TKNAM_BASE_DOM0Const0	((sii_wchar *)cSlim_TokenName_DOM0Const)
#else /* start !SLIM_CONFIG_LOOM */
#define SLIM_TKNAM_BASE_DOM0Const0	((slim_char *)cSlim_TokenName_DOM0Const)
#endif /* end !SLIM_CONFIG_LOOM */
#define SLIM_TKOFF_DOM0Const_POSITION_UNAVAILABLE	(SLIM_TKOFF_BASE_DOM0Const0 + 0)
#define SLIM_TKNAM_DOM0Const_POSITION_UNAVAILABLE	(SLIM_TKNAM_BASE_DOM0Const0 + 0)
#define SLIM_TKLEN_DOM0Const_POSITION_UNAVAILABLE	(20)
#define SLIM_TOKEN_DOM0Const_POSITION_UNAVAILABLE	(DOM0ConstInfo_GetItem(SLIM_TKID_DOM0Const_POSITION_UNAVAILABLE))
#define SLIM_TKOFF_DOM0Const_TIMEOUT	(SLIM_TKOFF_BASE_DOM0Const0 + 21)
#define SLIM_TKNAM_DOM0Const_TIMEOUT	(SLIM_TKNAM_BASE_DOM0Const0 + 21)
#define SLIM_TKLEN_DOM0Const_TIMEOUT	(7)
#define SLIM_TOKEN_DOM0Const_TIMEOUT	(DOM0ConstInfo_GetItem(SLIM_TKID_DOM0Const_TIMEOUT))
#define SLIM_TKOFF_DOM0Const_PERMISSION_DENIED	(SLIM_TKOFF_BASE_DOM0Const0 + 29)
#define SLIM_TKNAM_DOM0Const_PERMISSION_DENIED	(SLIM_TKNAM_BASE_DOM0Const0 + 29)
#define SLIM_TKLEN_DOM0Const_PERMISSION_DENIED	(17)
#define SLIM_TOKEN_DOM0Const_PERMISSION_DENIED	(DOM0ConstInfo_GetItem(SLIM_TKID_DOM0Const_PERMISSION_DENIED))
#define SLIM_TKOFF_BASE_DOM0Const1	(SLIM_TKOFF_BASE_DOM0Const0 + 47)
#define SLIM_TKNAM_BASE_DOM0Const1	(SLIM_TKNAM_BASE_DOM0Const0 + SLIM_TKOFF_BASE_DOM0Const1)
#define SLIM_TKLEN_TOTAL_DOM0Const	SLIM_TKOFF_BASE_DOM0Const1

#ifdef SLIM_CONFIG_LOOM
extern SLIM_ROM sii_wchar cSlim_TokenName_DOM0Const[SLIM_TKLEN_TOTAL_DOM0Const];
extern SLIM_ROM slim_char cSlim_OriginalTokenName_DOM0Const[SLIM_TKLEN_TOTAL_DOM0Const];

extern SLIM_ROM TDOM0ConstInfo cSlim_Token_DOM0Const[SLIM_TOKEN_DOM0Const_TOKENS];
#define DOM0ConstInfo_GetItem(id)		((TDOM0ConstInfo *)&cSlim_Token_DOM0Const[(id)])
#define DOM0ConstInfo_GetItemName(id)	((sii_wchar *)cSlim_TokenName_DOM0Const + ((TToken *)&cSlim_Token_DOM0Const[(id)])->fOffset)
#define DOM0ConstInfo_GetItemNameLen(id)	(((TToken *)&cSlim_Token_DOM0Const[(id)])->fLength)
#define DOM0ConstInfo_GetAsciiItemName(id)	((slim_char *)cSlim_OriginalTokenName_DOM0Const + ((TToken *)&cSlim_Token_DOM0Const[(id)])->fOffset)

TDOM0ConstInfo *DOM0ConstInfo_CaseFindSS(sii_wchar *in_s, slim_int in_slen);
TDOM0ConstInfo *DOM0ConstInfo_CaseFindAsciiSS(slim_char *in_s, slim_int in_slen);
#else /* start !SLIM_CONFIG_LOOM */
extern SLIM_ROM slim_char cSlim_TokenName_DOM0Const[SLIM_TKLEN_TOTAL_DOM0Const];

extern SLIM_ROM TDOM0ConstInfo cSlim_Token_DOM0Const[SLIM_TOKEN_DOM0Const_TOKENS];
#define DOM0ConstInfo_GetItem(id)		((TDOM0ConstInfo *)&cSlim_Token_DOM0Const[(id)])
#define DOM0ConstInfo_GetItemName(id)	((slim_char *)cSlim_TokenName_DOM0Const + ((TToken *)&cSlim_Token_DOM0Const[(id)])->fOffset)
#define DOM0ConstInfo_GetItemNameLen(id)	(((TToken *)&cSlim_Token_DOM0Const[(id)])->fLength)

TDOM0ConstInfo *DOM0ConstInfo_CaseFindSS(slim_char *in_s, slim_int in_slen);
#endif /* end !SLIM_CONFIG_LOOM */

#endif /* SLIM_CONFIG_DOM */

SLIM_END_C_LINKAGE


#else
SLIM_BEGIN_C_LINKAGE

	#ifdef SLIM_CONFIG_DOM
#ifdef SLIM_CONFIG_LOOM
#include <slim/www/loom_dom.h>
#else /* start !SLIM_CONFIG_LOOM */
#include <slim/www/dom.h>
#endif /* end !SLIM_CONFIG_LOOM */
#include <slim/private/token/dom0m.h>

#define SLIM_DOM0_C_PositionError_POSITION_UNAVAILABLE 2
#define SLIM_DOM0_C_PositionError_TIMEOUT 3
#define SLIM_DOM0_C_PositionError_PERMISSION_DENIED 1

struct TDOM0ConstInfo_ {
    TToken fBase;	/* must be the first field */
    slim_int fType;
    slim_int fValue;
};
typedef struct TDOM0ConstInfo_ TDOM0ConstInfo;
struct TDOM0ConstInterfaceInfo_ {
    slim_int fIFType;
    slim_char *fName;
    slim_int fLen;
};
typedef struct TDOM0ConstInterfaceInfo_ TDOM0ConstInterfaceInfo;
extern SLIM_ROM TDOMConstInterfaceInfo gSlim_DOMConstInterfaceTable[1];

#define SLIM_TKOFF_BASE_DOM0Const0	(0)
#ifdef SLIM_CONFIG_LOOM
	#define SLIM_TKNAM_BASE_DOM0Const0	((sii_wchar *)cSlim_TokenName_DOM0Const)
	#else /* start !SLIM_CONFIG_LOOM */
	#define SLIM_TKNAM_BASE_DOM0Const0	((slim_char *)cSlim_TokenName_DOM0Const)
	#endif /* end !SLIM_CONFIG_LOOM */
#define SLIM_TKOFF_DOM0Const_POSITION_UNAVAILABLE	(SLIM_TKOFF_BASE_DOM0Const0 + 0)
#define SLIM_TKNAM_DOM0Const_POSITION_UNAVAILABLE	(SLIM_TKNAM_BASE_DOM0Const0 + 0)
#define SLIM_TKLEN_DOM0Const_POSITION_UNAVAILABLE	(20)
#define SLIM_TOKEN_DOM0Const_POSITION_UNAVAILABLE	(DOM0ConstInfo_GetItem(SLIM_TKID_DOM0Const_POSITION_UNAVAILABLE))
#define SLIM_TKOFF_DOM0Const_TIMEOUT	(SLIM_TKOFF_BASE_DOM0Const0 + 21)
#define SLIM_TKNAM_DOM0Const_TIMEOUT	(SLIM_TKNAM_BASE_DOM0Const0 + 21)
#define SLIM_TKLEN_DOM0Const_TIMEOUT	(7)
#define SLIM_TOKEN_DOM0Const_TIMEOUT	(DOM0ConstInfo_GetItem(SLIM_TKID_DOM0Const_TIMEOUT))
#define SLIM_TKOFF_DOM0Const_PERMISSION_DENIED	(SLIM_TKOFF_BASE_DOM0Const0 + 29)
#define SLIM_TKNAM_DOM0Const_PERMISSION_DENIED	(SLIM_TKNAM_BASE_DOM0Const0 + 29)
#define SLIM_TKLEN_DOM0Const_PERMISSION_DENIED	(17)
#define SLIM_TOKEN_DOM0Const_PERMISSION_DENIED	(DOM0ConstInfo_GetItem(SLIM_TKID_DOM0Const_PERMISSION_DENIED))
#define SLIM_TKOFF_BASE_DOM0Const1	(SLIM_TKOFF_BASE_DOM0Const0 + 47)
#define SLIM_TKNAM_BASE_DOM0Const1	(SLIM_TKNAM_BASE_DOM0Const0 + SLIM_TKOFF_BASE_DOM0Const1)
#define SLIM_TKLEN_TOTAL_DOM0Const	SLIM_TKOFF_BASE_DOM0Const1

#ifdef SLIM_CONFIG_LOOM	/* LOOM */
extern SLIM_ROM sii_wchar cSlim_TokenName_DOM0Const[SLIM_TKLEN_TOTAL_DOM0Const];
extern SLIM_ROM TDOM0ConstInfo cSlim_Token_DOM0Const[SLIM_TOKEN_DOM0Const_TOKENS];
#define DOM0ConstInfo_GetItem(id)		((TDOM0ConstInfo *)&cSlim_Token_DOM0Const[(id)])
#define DOM0ConstInfo_GetItemName(id)	((sii_wchar *)cSlim_TokenName_DOM0Const + ((TToken *)&cSlim_Token_DOM0Const[(id)])->fOffset)
#define DOM0ConstInfo_GetItemNameLen(id)	(((TToken *)&cSlim_Token_DOM0Const[(id)])->fLength)
TDOM0ConstInfo *DOM0ConstInfo_CaseFindSS(sii_wchar *in_s, slim_int in_slen);
TDOM0ConstInfo *DOM0ConstInfo_CaseFindAsciiSS(slim_char *in_s, slim_int in_slen);

#else /* SLIM_CONFIG_LOOM */
extern SLIM_ROM slim_char cSlim_TokenName_DOM0Const[SLIM_TKLEN_TOTAL_DOM0Const];
extern SLIM_ROM TDOM0ConstInfo cSlim_Token_DOM0Const[SLIM_TOKEN_DOM0Const_TOKENS];
#define DOM0ConstInfo_GetItem(id)		((TDOM0ConstInfo *)&cSlim_Token_DOM0Const[(id)])
#define DOM0ConstInfo_GetItemName(id)	((slim_char *)cSlim_TokenName_DOM0Const + ((TToken *)&cSlim_Token_DOM0Const[(id)])->fOffset)
#define DOM0ConstInfo_GetItemNameLen(id)	(((TToken *)&cSlim_Token_DOM0Const[(id)])->fLength)


TDOM0ConstInfo *DOM0ConstInfo_CaseFindSS(slim_char *in_s, slim_int in_slen);
#endif /* SLIM_CONFIG_LOOM */

#endif /* SLIM_CONFIG_DOM */

SLIM_END_C_LINKAGE
#endif
#endif
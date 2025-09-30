/*
	dom0const.h
	Copyright(c) 1996-2011 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

/* DO NOT EDIT! This file is generated automagically by browserlib\src\slim\util\perl\token.pl */

#ifndef SLIM_TOKEN_DOM0CONST_H
#define SLIM_TOKEN_DOM0CONST_H

#include <slim/basis/base.h>
#include <slim/basis/token.h>
#include <slim/private/token/dom0constid.h>

SLIM_BEGIN_C_LINKAGE

#include <slim/www/dom.h>
#include <slim/private/token/dom0m.h>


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
extern SLIM_ROM TDOMConstInterfaceInfo gSlim_DOMConstInterfaceTable[0];


#ifdef SLIM_CONFIG_LOOM	/* LOOM */
#define SLIM_TKNAM_BASE_DOM0Const0	((sii_wchar *)cSlim_TokenName_DOM0Const)
#else /* SLIM_CONFIG_LOOM */
#define SLIM_TKNAM_BASE_DOM0Const0	((slim_char *)cSlim_TokenName_DOM0Const)
#endif /* SLIM_CONFIG_LOOM */

#define SLIM_TKOFF_BASE_DOM0Const0	(0)
#define SLIM_TKLEN_TOTAL_DOM0Const	SLIM_TKOFF_BASE_DOM0Const0

extern SLIM_ROM slim_char cSlim_TokenName_DOM0Const[SLIM_TKLEN_TOTAL_DOM0Const];

extern SLIM_ROM TDOM0ConstInfo cSlim_Token_DOM0Const[SLIM_TOKEN_DOM0Const_TOKENS];
#define DOM0ConstInfo_GetItem(id)		((TDOM0ConstInfo *)&cSlim_Token_DOM0Const[(id)])
#define DOM0ConstInfo_GetItemName(id)	((slim_char *)cSlim_TokenName_DOM0Const + ((TToken *)&cSlim_Token_DOM0Const[(id)])->fOffset)
#define DOM0ConstInfo_GetItemNameLen(id)	(((TToken *)&cSlim_Token_DOM0Const[(id)])->fLength)

TDOM0ConstInfo *DOM0ConstInfo_CaseFindSS(slim_char *in_s, slim_int in_slen);

SLIM_END_C_LINKAGE
#endif

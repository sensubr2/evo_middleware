/*
	ucnfrslv.h
	Copyright(c) 1996-2006 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#ifndef SLIM_UCS_CONFIG_RESOLVE_H
#define SLIM_UCS_CONFIG_RESOLVE_H

#include <slim/libcore.h>

SLIM_BEGIN_C_LINKAGE

/* TUCSConvCharInfo */
#define UCSConvCharInfo_Init() ((void)0)
extern SLIM_ROM TUCSConvCharInfo cSlim_UCSConvCharInfo[];
extern SLIM_ROM TUCSConvCharInfo cSlim_UCSConvCharInfo_UNKNOWN;
#define UCSConvCharInfo_Find(id) ((TUCSConvCharInfo *)((id) < 0 || SLIM_TOKEN_CHSET_TOKENS <= id ? &cSlim_UCSConvCharInfo_UNKNOWN : &cSlim_UCSConvCharInfo[(id)]))

SLIM_END_C_LINKAGE
#endif

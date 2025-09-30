/*
	slim_token_dom0const0.c
	Copyright(c) 1996-2011 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

/* DO NOT EDIT! This file is generated automagically by browserlib\src\slim\util\perl\token.pl */

#include <slim/libcore.h>
#ifdef SLIM_CONFIG_LOOM	/* LOOM */
#include <sii/base.h>
#include <slim/private/jsglue/wchar_token.h>
#endif /* SLIM_CONFIG_LOOM */
#include <slim/private/token/dom0const.h>

SLIM_ROM TDOM0ConstInterfaceInfo gSlim_DOM0ConstInterfaceTable[] = {
};

#ifdef SLIM_CONFIG_LOOM	/* LOOM */
SLIM_ROM sii_wchar cSlim_TokenName_DOM0Const[] = {
#else /* SLIM_CONFIG_LOOM */
SLIM_ROM slim_char cSlim_TokenName_DOM0Const[] = {
#endif /* SLIM_CONFIG_LOOM */
};

SLIM_ROM TDOM0ConstInfo cSlim_Token_DOM0Const[] = {
};

SLIM_PRIVATE slim_short SLIM_ROM cSlim_TokenHashTable_DOM0Const[] = {
	SLIM_TOKEN_NONEXT,
	SLIM_TOKEN_NONEXT,
	SLIM_TOKEN_NONEXT,
	SLIM_TOKEN_NONEXT,
	SLIM_TOKEN_NONEXT,
	SLIM_TOKEN_NONEXT,
	SLIM_TOKEN_NONEXT,
	SLIM_TOKEN_NONEXT,
	SLIM_TOKEN_NONEXT,
	SLIM_TOKEN_NONEXT,
	SLIM_TOKEN_NONEXT,
	SLIM_TOKEN_NONEXT,
	SLIM_TOKEN_NONEXT,
	SLIM_TOKEN_NONEXT,
	SLIM_TOKEN_NONEXT,
	SLIM_TOKEN_NONEXT,
	SLIM_TOKEN_NONEXT,
	SLIM_TOKEN_NONEXT,
	SLIM_TOKEN_NONEXT,
	SLIM_TOKEN_NONEXT,
	SLIM_TOKEN_NONEXT,
	SLIM_TOKEN_NONEXT,
	SLIM_TOKEN_NONEXT,
	SLIM_TOKEN_NONEXT,
	SLIM_TOKEN_NONEXT,
	SLIM_TOKEN_NONEXT,
	SLIM_TOKEN_NONEXT,
	SLIM_TOKEN_NONEXT,
	SLIM_TOKEN_NONEXT,
	SLIM_TOKEN_NONEXT,
	SLIM_TOKEN_NONEXT,
	SLIM_TOKEN_NONEXT,
	SLIM_TOKEN_NONEXT,
	SLIM_TOKEN_NONEXT,
	SLIM_TOKEN_NONEXT,
	SLIM_TOKEN_NONEXT,
	SLIM_TOKEN_NONEXT,
	SLIM_TOKEN_NONEXT,
	SLIM_TOKEN_NONEXT,
	SLIM_TOKEN_NONEXT,
	SLIM_TOKEN_NONEXT,
	SLIM_TOKEN_NONEXT,
	SLIM_TOKEN_NONEXT,
	SLIM_TOKEN_NONEXT,
	SLIM_TOKEN_NONEXT,
	SLIM_TOKEN_NONEXT,
	SLIM_TOKEN_NONEXT,
	SLIM_TOKEN_NONEXT,
	SLIM_TOKEN_NONEXT,
	SLIM_TOKEN_NONEXT,
	SLIM_TOKEN_NONEXT,
	SLIM_TOKEN_NONEXT,
	SLIM_TOKEN_NONEXT,
	SLIM_TOKEN_NONEXT,
	SLIM_TOKEN_NONEXT,
	SLIM_TOKEN_NONEXT,
	SLIM_TOKEN_NONEXT,
	SLIM_TOKEN_NONEXT,
	SLIM_TOKEN_NONEXT,
	SLIM_TOKEN_NONEXT,
	SLIM_TOKEN_NONEXT,
	SLIM_TOKEN_NONEXT,
	SLIM_TOKEN_NONEXT,
	SLIM_TOKEN_NONEXT,
	SLIM_TOKEN_NONEXT,
	SLIM_TOKEN_NONEXT,
	SLIM_TOKEN_NONEXT,
	SLIM_TOKEN_NONEXT,
	SLIM_TOKEN_NONEXT,
	SLIM_TOKEN_NONEXT,
	SLIM_TOKEN_NONEXT,
	SLIM_TOKEN_NONEXT,
	SLIM_TOKEN_NONEXT,
	SLIM_TOKEN_NONEXT,
	SLIM_TOKEN_NONEXT,
	SLIM_TOKEN_NONEXT,
	SLIM_TOKEN_NONEXT,
	SLIM_TOKEN_NONEXT,
	SLIM_TOKEN_NONEXT,
};

SLIM_PRIVATE SLIM_ROM TTokenDict cSlim_TokenDict_DOM0Const = {
	sizeof(TDOM0ConstInfo), 79, 0
};

#ifdef SLIM_CONFIG_LOOM	/* LOOM */
TDOM0ConstInfo *
DOM0ConstInfo_CaseFindSS(sii_wchar *in_s, slim_int in_slen)
{
	return TTokenDict_CaseFind_UC_SS((TTokenDict *)&cSlim_TokenDict_DOM0Const,
		(sii_wchar *)cSlim_TokenName_DOM0Const, (slim_byte *)cSlim_Token_DOM0Const,
		(slim_short *)cSlim_TokenHashTable_DOM0Const, in_s, in_slen);
}
#else /* SLIM_CONFIG_LOOM */
TDOM0ConstInfo *
DOM0ConstInfo_CaseFindSS(slim_char *in_s, slim_int in_slen)
{
	return TTokenDict_CaseFindSS((TTokenDict *)&cSlim_TokenDict_DOM0Const,
		(slim_char *)cSlim_TokenName_DOM0Const, (slim_byte *)cSlim_Token_DOM0Const,
		(slim_short *)cSlim_TokenHashTable_DOM0Const, in_s, in_slen);
}
#endif /* SLIM_CONFIG_LOOM */

/*
	wchar_token.h
	Copyright(c) 2009 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#include <slim/libcore.h>

#ifdef SLIM_CONFIG_LOOM

#include <sii/base.h>

SLIM_BEGIN_C_LINKAGE

void * TTokenDict_CaseFind_UC_SS(TTokenDict *self, sii_wchar *in_name, slim_byte *in_table, slim_short *in_table_index, sii_wchar *in_s, slim_int in_slen);

SLIM_END_C_LINKAGE

#endif /* SLIM_CONFIG_LOOM */

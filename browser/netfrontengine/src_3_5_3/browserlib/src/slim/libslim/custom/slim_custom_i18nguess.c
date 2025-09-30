/*
	slim_custom_i18nguess.c
	Copyright(c) 1996-2006 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#include <slim/libcore.h>
#include <libslim/custom/i18ncust.h>
#include <libslim/custom/i18ncrsl.h>

SLIM_API slim_int
slimI18NGuessCustom(slim_int in_langset, slim_byte *in_s, slim_int in_len, slim_bool in_eof, slim_int *out_score)
{
	I18NGuessCharSetProc proc;

	*out_score = 0;	
	if(in_langset < 0 || SLIM_I18N_LANGSETS <= in_langset)
		return SLIM_CHARSET_UNKNOWN;
	proc = Custom_FindI18NGuessCharSetProc(in_langset);
	return (proc) ? (*proc)(in_s, in_len, in_eof, out_score) : SLIM_CHARSET_UNKNOWN;
}

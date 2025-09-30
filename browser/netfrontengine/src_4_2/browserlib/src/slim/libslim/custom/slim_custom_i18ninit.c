/*
	slim_custom_i18ninit.c
	Copyright(c) 1996-2006 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#include <libslim/custom/i18ncust.h>
#include <libslim/custom/i18ncrsl.h>
#include <libslim/custom/ucsconf.h>
#include <libslim/custom/ucnfrslv.h>

SLIM_API slim_bool
slimI18NInitCustom(void)
{
	I18NConvGuessProc_Init();
	UCSConvCharInfo_Init();
	return slim_true;
}

SLIM_API void
slimI18NTidyCustom(void)
{
	;
}

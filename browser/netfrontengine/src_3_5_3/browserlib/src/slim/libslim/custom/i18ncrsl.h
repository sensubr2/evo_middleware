/*
	i18ncrsl.h
	Copyright(c) 1996-2006 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#ifndef I18NCUSTOM_RESOLVE_H
#define I18NCUSTOM_RESOLVE_H

#include <slim/libcore.h>

SLIM_BEGIN_C_LINKAGE

/* TI18NConvGuessProc */
#define I18NConvGuessProc_Init() ((void)0)
extern SLIM_ROM TI18NConvGuessProc cSlim_I18NConvGuessProc[SLIM_I18N_LANGSETS];
#define Custom_FindI18NConvertEncodingProc(langset) ((langset) < 0 || SLIM_I18N_LANGSETS <= (langset) ? slim_nil : cSlim_I18NConvGuessProc[(langset)].fConvertProc)
#define Custom_FindI18NGuessCharSetProc(langset) ((langset) < 0 || SLIM_I18N_LANGSETS <= (langset) ? slim_nil : cSlim_I18NConvGuessProc[(langset)].fGuessProc)

SLIM_END_C_LINKAGE
#endif

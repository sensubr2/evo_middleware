/*****************************************************************************
 *
 *  pvotlayo.h - OpenType layout.
 *
 *  Copyright (C) 2002, 2013 Monotype Imaging Inc. All rights reserved.
 *
 *  Confidential Information of Monotype Imaging Inc.
 *
 ****************************************************************************/

#ifndef PVOTLAYO_H
#define PVOTLAYO_H

#include "otfont.h"
#include "otlayout.h"
#include "tstag.h"

TS_BEGIN_HEADER

/******************************************************************************
 *
 *  Creates a new TsOtLayout object.
 *
 *  Parameters:
 *      font            - [in] font identification object / font handle
 *      scriptTag       - [in] OT tag with name of script used from font
 *      langSysTag      - [in] OT tag with name of language system used
 *
 *  Return value:
 *      TsOtLayout * or NULL if error or NULL if no valid layout tables
 *          exist for font/script/language system combination provided.
 *
 *  Notes:
 *      Intended to be used and visible only to TsOtLayoutManager.
 *      This method will attempt to read OT Layout tables from the OT
 *      font identified by the argument of type TsUID.  If the font
 *      contains layout information for the given script name and language
 *      system designation, the return result will be a valid
 *      TsOtLayout reference.  If the font does not contain layout
 *      information for the script and language system combination,
 *      then the return is NULL.
 *
 *      If "script" does not explicitly exist in the OT layout tables,
 *      then a script with name "DFLT" is searched for.  If this "DFLT"
 *      script is also non-existent, then the return will be NULL.
 *
 *      If "langSys" does not explicitly exist as an option for the selected
 *      script, then the OT script table-defined "default language system"
 *      is used.  If the script does not define a "default language system",
 *      then the return will be NULL.
 *
 *  <GROUP layout>
 */
TsOtLayout *
TsOtLayout_new(TsMemMgr *memMgr, TS_CONST TsOtFont *font, TsTag scriptTag, TsTag langSysTag);

/******************************************************************************
 *
 *  TsOtLayout destructor.
 *
 *  Parameters:
 *      l           - [in] this
 *
 *  Return value:
 *      void
 *
 *  Notes:
 *      Intended to be used and visible only to TsOtLayoutManager.
 *      Deletes/frees the memory used by the provided object.  The destructor.
 *
 *  <GROUP layout>
 */
void
TsOtLayout_delete(TsOtLayout *l);

TS_END_HEADER

#endif /* PVOTLAYO_H */

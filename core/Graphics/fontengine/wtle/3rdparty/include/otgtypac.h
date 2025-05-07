/*****************************************************************************
 *
 *  otgtypac.h - OpenType layout Glyph TYPographical table access.
 *
 *  Copyright (C) 2002, 2013, 2015, 2017 Monotype Imaging Inc. All rights reserved.
 *
 *  Confidential Information of Monotype Imaging Inc.
 *
 ****************************************************************************/

#ifndef OTGTYPAC_H
#define OTGTYPAC_H

#include "otgdef.h"
#include "otgtyp.h"
#include "ottypes.h"

TS_BEGIN_HEADER

struct TsOtGTYPAccess_;

/******************************************************************************
 *
 *  Summary:
 *      Object manages access to OT layout GSUB and GPOS data.
 *
 *  Description:
 *      Intended to be used and visible only to TsOtLayout object.
 *      The TsOtGTYPAccess Object and its methods manage the data
 *      associated with GPOS and GSUB tables from an OpenType font.
 *      Provides top-level access to tables for manipulation of glyph
 *      IDs as defined by OpenType font-defined rules.  This may access the
 *      OT GDEF table, as well, via a TsOtGDEFHeader object if one is
 *      defined and the operations require it.  The TsOtGTYPAccess object
 *      is constructed and maintained as an OpenType script/language system
 *      pair-specific access class.
 *
 *  <GROUP opentype>
 */
typedef struct TsOtGTYPAccess_ TsOtGTYPAccess;

/******************************************************************************
 *
 *  Create a new TsOtGTYPAccess object.
 *
 *  Parameters:
 *      TsOtGTYPHeader *    - [in] pointer to GTYP (GSUB/GPOS) header object
 *      TsMemMgr *memMgr    - [in] pointer to a memory manager object or NULL
 *      TsOtTag scriptTag   - [in] OT tag with name of script used from font
 *      TsOtTag langSysTag  - [in] OT tag with name of language system used
 *      TsOtGDEFHeader *    - [in] pointer to GDEF header object or NULL
 *
 *  Return value:
 *      TsOtGTYPAccess * or NULL if error.
 *
 *  <GROUP opentype>
 */
TsOtGTYPAccess *
TsOtGTYPAccess_new(TsOtHeader(TsOtGTYPHeader) *, TsMemMgr *memMgr, TsOtTag scriptTag,
                   TsOtTag langSysTag, TsOtTable(TsOtGDEFHeader) *);

/******************************************************************************
 *
 *  Applies GPOS or GSUB table-defined rules to Glyph IDs as passed in via the
 *  TsWordBlock pointer argument.  May alter the pointed to TsWordBlock and
 *  its associated length, depending on substitutions to be applied, etc.
 *  The X and Y positions may also be set from GPOS information.
 *  Intended to be used by TsOtLayout.
 *
 *  Parameters:
 *      TsOtGTYPAccess *    - [in] this
 *      TsWordBlock *       - [in/out] input/output glyph array and positions
 *      TsOtScaledFont      - [in] scaled font used in word block
 *
 *  Return value:
 *      TsResult value appropriately, zero (0) on success.  TsWordBlock
 *      pointed to by passed in parameter may be altered such that there are
 *      new glyph IDs and/or X and/or Y positions for each glyph.
 *
 *  <GROUP opentype>
 */
TsResult
TsOtGTYPAccess_apply(TS_CONST TsOtGTYPAccess *, TsOtWordBlock *, TsOtScaledFont);

/******************************************************************************
 *
 *  Destructor.  Delete/free all memory used by object and object itself.
 *
 *  Parameters:
 *      TsOtGTYPAccess *    - [in] this
 *
 *  Return value:
 *      void
 *
 *  <GROUP opentype>
 */
void
TsOtGTYPAccess_delete(TsOtGTYPAccess * TsOtOptArg(TS_CONST TsOtFont *font));

/******************************************************************************
 *
 *  Gets script of TsOtGTYPAccess object.
 *
 *  Parameters:
 *      acc - [in] pointer to TsOtGTYPAccess object
 *
 *  Return value:
 *      TsTag - script of TsOtGTYPAccess object
 *
 *  <GROUP opentype>
 */
TsTag 
TsOtGTYPAccess_getScript(TS_CONST TsOtGTYPAccess *acc);

#ifdef TS_OT_DUMP

/******************************************************************************
 *
 *  Dump/print all information known by object.
 *
 *  Parameters:
 *      TsOtGTYPAccess *    - [in] this
 *
 *  Return value:
 *      void
 *
 *  <GROUP opentype>
 */
void
TsOtGTYPAccess_dump(TsOtGTYPAccess *);

#endif /* TS_OT_DUMP */

TS_END_HEADER

#endif /* OTGTYPAC_H */

/*****************************************************************************
 *
 *  otgtyp.h - OpenType layout Glyph TYPographical table header declaration.
 *
 *  Copyright (C) 2002, 2013, 2017 Monotype Imaging Inc. All rights reserved.
 *
 *  Confidential Information of Monotype Imaging Inc.
 *
 ****************************************************************************/

#ifndef OTGTYP_H
#define OTGTYP_H

#include "otcommon.h"
#include "ottypes.h"

TS_BEGIN_HEADER

struct TsOtGTYPHeader_;

#ifndef OT_MALLOC_TABLE_MODEL

struct TsOtGTYPBase_
{
    TsMemMgr *memMgr;
    TsUInt8 *base;
    TsOtSubTableDesc *map;
};

typedef struct TsOtGTYPBase_ TsOtGTYPBase;

#endif

/******************************************************************************
 *
 *  Summary:
 *      Represents the commonalities in OT layout GSUB and GPOS table headers.
 *      In actuality, everything is common except the subtable descriptions
 *      which are passed in to the constructor via the GSUB and GPOS-specific
 *      constructors.
 *
 *  Description:
 *      As described by OpenType layout specification.
 *
 *  <GROUP opentype>
 *
 */
typedef struct TsOtGTYPHeader_ TsOtGTYPHeader;

/******************************************************************************
 *
 *  Creates a new TsOtGTYPHeader object.
 *
 *  Parameters:
 *      TsUInt8 *           - [in] pointer to buffer of raw OT GSUB/GPOS table data.
 *      TsMemMgr *          - [in] pointer to a memory manager object or NULL
 *      TsOtSubTableDescMap - [in] array of GSUB/GPOS-specific subtable descriptions.
 *
 *  Return value:
 *      TsOtGTYPHeader * or NULL if error.
 *
 *  <GROUP opentype>
 */
TsOtHeader(TsOtGTYPHeader) *
TsOtGTYPHeader_new(TsOtGTYPTable *, TsMemMgr *, TS_CONST TsOtSubTableDescMap, int mapLen);

/******************************************************************************
 *
 *  Find the TsOtScript object reference associated with the script tag.
 *
 *  Parameters:
 *      TsOtGTYPHeader *    - [in] this
 *      TsOtTag             - [in] tag indicating script to find
 *
 *  Return value:
 *      TsOtScript * on success, NULL on error.
 *
 *  <GROUP opentype>
 */
TsOtTable(TsOtScript) *
TsOtGTYPHeader_findScript(TsOtTableRef(TsOtGTYPHeader), TsOtTag *);

/******************************************************************************
 *
 *  Return the TsOtScript object reference of the first script in the table.
 *
 *  Parameters:
 *      TsOtGTYPHeader *    - [in] this
 *
 *  Return value:
 *      TsOtScript * on success, NULL on error.
 *
 *  <GROUP opentype>
 */
TsOtTable(TsOtScript) *
TsOtGTYPHeader_firstScript(TsOtTableRef(TsOtGTYPHeader));

TsOtTable(TsOtFeatureList) *
TsOtGTYPHeader_getFeatureList(TsOtTableRef(TsOtGTYPHeader));

/******************************************************************************
 *
 *  Get the TsOtFeatureRecord object reference at provided index (TsUInt16).
 *
 *  Parameters:
 *      TsOtGTYPHeader *    - [in] this
 *      TsUInt16            - [in] index of feature record to return
 *
 *  Return value:
 *      TsOtFeatureRecord * on success, NULL on error (index invalid).
 *
 *  <GROUP opentype>
 */
TsOtTable(TsOtFeatureRecord) *
TsOtGTYPHeader_getFeatureRecord(TsOtTableRef(TsOtGTYPHeader), TsUInt16);

/******************************************************************************
 *
 *  Return the TsOtLookupList object reference assigned to table.
 *
 *  Parameters:
 *      TsOtGTYPHeader *    - [in] this
 *
 *  Return value:
 *      TsOtLookupList * on success, NULL on error (if one not defined).
 *
 *  <GROUP opentype>
 */
TsOtTable(TsOtLookupList) *
TsOtGTYPHeader_getLookupList(TsOtTableRef(TsOtGTYPHeader));

/******************************************************************************
 *
 *  Delete/free all memory associated with object, and delete object itself.
 *
 *  Parameters:
 *      TsOtGTYPHeader *    - [in] this
 *
 *  Return value:
 *      void
 *
 *  <GROUP opentype>
 */
void
TsOtGTYPHeader_delete(TsOtHeaderRef(TsOtGTYPHeader));

#ifdef TS_OT_DUMP

/******************************************************************************
 *
 *  Dump/print all data known to the TsOtGTYPHeader object.
 *
 *  Parameters:
 *      TsOtGTYPHeader *    - [in] this
 *
 *  Return value:
 *      void
 *
 *  <GROUP opentype>
 */
void
TsOtGTYPHeader_dump(TsOtTableRef(TsOtGTYPHeader)
                    TsOtOptArg(TS_CONST TsOtSubTableDescMap m));

#endif /* TS_OT_DUMP */

TS_END_HEADER

#endif /* OTGTYP_H */

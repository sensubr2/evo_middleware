/*****************************************************************************
 *
 *  otlkumgr.h - OpenType Lookup manager declaration.
 *
 *  Copyright (C) 2002, 2013 Monotype Imaging Inc. All rights reserved.
 *
 *  Confidential Information of Monotype Imaging Inc.
 *
 ****************************************************************************/

#ifndef OTLKUMGR_H
#define OTLKUMGR_H

#include "otcommon.h"

TS_BEGIN_HEADER

/******************************************************************************
 *
 *  Constant TsOtTag declarations and initializations for sentinel feature
 *  designations that flag either an error condition or a required feature.
 *
 *  <GROUP opentype>
 */
#define TsTag_NONE TsMakeTag(' ',' ',' ',' ') /* Error/no feature defined */
#define TsTag_REQD TsMakeTag('R','E','Q','D') /* Required feature */

struct TsOtLookupManager_;

/******************************************************************************
 *
 *  Summary:
 *      Manages the sorted order of feature lookups.
 *
 *  Description:
 *      This object implements the management of feature lookups, maintaining
 *      the lookups in sorted order per the lookup list index for proper
 *      processing as described by the OpenType layout specification.
 *
 *  <GROUP opentype>
 *
 */
typedef struct TsOtLookupManager_ TsOtLookupManager;

/******************************************************************************
 *
 *  Creates a new TsOtLookupManager object.
 *
 *  Parameters:
 *      memMgr   - [in] pointer to a memory manager object or NULL
 *
 *  Return value:
 *      TsOtLookupManager * or NULL if error.
 *
 *  <GROUP opentype>
 */
TsOtLookupManager *
TsOtLookupManager_new(TsMemMgr *memMgr);

/******************************************************************************
 *
 *  Inserts a feature tag and a lookup list index into object.
 *
 *  Parameters:
 *      TsOtLookupManager * - [in] this
 *      TsUInt16            - [in] index of lookup in the lookup list
 *      TsOtTag             - [in] feature tag that designated this lookup
 *
 *  Return value:
 *      TsResult appropriately, zero (0) on success.
 *
 *  <GROUP opentype>
 */
TsResult
TsOtLookupManager_insert(TsOtLookupManager *, TsUInt16, TsOtTag);

/******************************************************************************
 *
 *  Clear TsOtLookupManager object to contain zero (0) lookups.
 *
 *  Parameters:
 *      TsOtLookupManager * - [in] this
 *
 *  Return value:
 *      void
 *
 *  <GROUP opentype>
 */
void
TsOtLookupManager_clear(TsOtLookupManager *);

/******************************************************************************
 *
 *  Get number of lookups stored/managed in TsOtLookupManager object.
 *
 *  Parameters:
 *      TsOtLookupManager * - [in] this
 *
 *  Return value:
 *      TsLength value indicating number of lookups stored/managed in object.
 *
 *  <GROUP opentype>
 */
TsLength
TsOtLookupManager_count(TS_CONST TsOtLookupManager *);

/******************************************************************************
 *
 *  Get the lookup list index associated with the n-th lookup in sorted order.
 *
 *  Parameters:
 *      TsOtLookupManager * - [in] this
 *      TsUInt16            - [in] index into TsOtLookupManager sorted array.
 *
 *  Return value:
 *      TsUInt16 index of lookup in lookup list.  Index will be 0xFFFF on
 *      error, that is, the index passed in is out of range.  Range of
 *      passed in index parameter is 0 <= n < TsOtLookupManager_count().
 *
 *  <GROUP opentype>
 */
TsUInt16
TsOtLookupManager_lookup(TS_CONST TsOtLookupManager *, TsUInt16);

/******************************************************************************
 *
 *  Get the feature tag associated with the n-th lookup in sorted order.
 *
 *  Parameters:
 *      TsOtLookupManager * - [in] this
 *      TsUInt16            - [in] index into TsOtLookupManager sorted array.
 *
 *  Return value:
 *      TsOtTag feature tag of lookup.  Tag will be TsTag_NONE on
 *      error, that is, the index passed in is out of range.  Range of
 *      passed in index parameter is 0 <= n < TsOtLookupManager_count().
 *
 *  <GROUP opentype>
 */
TsOtTag
TsOtLookupManager_feature(TS_CONST TsOtLookupManager *, TsUInt16);

/******************************************************************************
 *
 *  Delete/free all memory used by object and free object itself.
 *
 *  Parameters:
 *      TsOtLookupManager * - [in] this
 *
 *  Return value:
 *      void
 *
 *  <GROUP opentype>
 */
void
TsOtLookupManager_delete(TsOtLookupManager *);

TS_END_HEADER

#endif /* OTLKUMGR_H */

/*****************************************************************************
 *
 *  otgpos.h - Opentype layout GPOS table header declarations.
 *
 *  Copyright (C) 2002, 2015 Monotype Imaging Inc. All rights reserved.
 *
 *  Confidential Information of Monotype Imaging Inc.
 *
 ****************************************************************************/

#ifndef OTGPOS_H
#define OTGPOS_H

#include "otgtyp.h"

TS_BEGIN_HEADER

/******************************************************************************
 *
 *  Summary:
 *      Represents the OT layout GPOS table header.
 *
 *  Description:
 *      As described by OpenType layout specification.
 *      Derived from/identical to TsOtGTYPHeader.
 *
 *  <GROUP opentype>
 *
 */
typedef TsOtGTYPHeader TsOtGPOSHeader;

/******************************************************************************
 *
 *  Creates a new TsOtGPOSHeader object.
 *
 *  Parameters:
 *      TsUInt8 *           - [in] pointer to buffer of raw OT GPOS table data.
 *      TsMemMgr *          - [in] pointer to a memory manager object or NULL
 *
 *  Return value:
 *      TsOtGPOSHeader * or NULL if error.
 *
 *  <GROUP opentype>
 */
TsOtHeader(TsOtGPOSHeader) *
TsOtGPOSHeader_new(TsOtGPOSTable *, TsMemMgr *);

TS_END_HEADER

#endif /* OTGPOS_H */

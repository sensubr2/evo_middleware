/*****************************************************************************
 *
 *  otgsub.h - OpenType layout GSUB table header declarations.
 *
 *  Copyright (C) 2002 Monotype Imaging Inc. All rights reserved.
 *
 *  Confidential Information of Monotype Imaging Inc.
 *
 ****************************************************************************/

#ifndef OTGSUB_H
#define OTGSUB_H

#include "otgtyp.h"

TS_BEGIN_HEADER

/******************************************************************************
 *
 *  Summary:
 *      Represents the OT layout GSUB table header.
 *
 *  Description:
 *      As described by OpenType layout specification.
 *      Derived from/identical to TsOtGTYPHeader.
 *
 *  <GROUP opentype>
 *
 */
typedef TsOtGTYPHeader TsOtGSUBHeader;

/******************************************************************************
 *
 *  Creates a new TsOtGSUBHeader object.
 *
 *  Parameters:
 *      TsUInt8 *           - [in] pointer to buffer of raw OT GSUB table data.
 *      TsMemMgr *          - [in] pointer to a memory manager object or NULL
 *
 *  Return value:
 *      TsOtGSUBHeader * or NULL if error.
 *
 *  <GROUP opentype>
 */
TsOtHeader(TsOtGSUBHeader) *
TsOtGSUBHeader_new(TsOtGSUBTable *, TsMemMgr *);

TS_END_HEADER

#endif /* OTGSUB_H */

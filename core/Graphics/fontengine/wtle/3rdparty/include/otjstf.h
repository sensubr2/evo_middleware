/*****************************************************************************
 *
 *  otjstf.h - Declares the interface to OT JSTF layout table header.
 *
 *  Copyright (C) 2002 Monotype Imaging Inc. All rights reserved.
 *
 *  Monotype Imaging Confidential.
 *
 ****************************************************************************/

#ifndef OTJSTF_H
#define OTJSTF_H

#include "ottypes.h"

TS_BEGIN_HEADER

struct TsOtJstfHeader_;

/******************************************************************************
 *
 *  Summary:
 *      Represents the OT layout JSTF table header.
 *
 *  Description:
 *      As described by OpenType layout specification.
 *
 *  <GROUP opentype>
 *
 */
typedef struct TsOtJstfHeader_ TsOtJstfHeader;

/******************************************************************************
 *
 *  Creates a new TsOtJstfHeader object.
 *
 *  Parameters:
 *      TsUInt8 *           - [in] pointer to buffer of raw OT JSTF table data.
 *
 *  Return value:
 *      TsOtJstfHeader * or NULL if error.
 *
 *  <GROUP opentype>
 */
TsOtJstfHeader *
TsOtJstfHeader_new(TsUInt8 *);

#ifdef TS_OT_DUMP

/******************************************************************************
 *
 *  Dump/print all data known to the TsOtJstfHeader object.
 *
 *  Parameters:
 *      TsOtJstfHeader *    - [in] this
 *
 *  Return value:
 *      void
 *
 *  <GROUP opentype>
 */
void
TsOtJstfHeader_dump(TsOtJstfHeader *);

#endif /* TS_OT_DUMP */

TS_END_HEADER

#endif /* OTJSTF_H */

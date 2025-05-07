/*****************************************************************************
 *
 *  otbase.h - Declares the interface to OT BASE layout table header.
 *
 *  Copyright (C) 2002 Monotype Imaging Inc. All rights reserved.
 *
 *  Monotype Imaging Confidential.
 *
 ****************************************************************************/

#ifndef OTBASE_H
#define OTBASE_H

#include "ottypes.h"

TS_BEGIN_HEADER

struct TsOtBaseHeader_;

/******************************************************************************
 *
 *  Summary:
 *      Represents the OT layout BASE table header.
 *
 *  Description:
 *      As described by OpenType layout specification.
 *
 *  <GROUP opentype>
 *
 */
typedef struct TsOtBaseHeader_ TsOtBaseHeader;

/******************************************************************************
 *
 *  Creates a new TsOtBaseHeader object.
 *
 *  Parameters:
 *      TsUInt8 *           - [in] pointer to buffer of raw OT BASE table data.
 *
 *  Return value:
 *      TsOtBaseHeader * or NULL if error.
 *
 *  <GROUP opentype>
 */
TsOtBaseHeader *
TsOtBaseHeader_new(TsUInt8 *);

#ifdef TS_OT_DUMP

/******************************************************************************
 *
 *  Dump/print all data known to the TsOtBaseHeader object.
 *
 *  Parameters:
 *      TsOtBaseHeader *    - [in] this
 *
 *  Return value:
 *      void
 *
 *  <GROUP opentype>
 */
void
TsOtBaseHeader_dump(TsOtBaseHeader *);

#endif /* TS_OT_DUMP */

TS_END_HEADER

#endif /* OTBASE_H */

/*****************************************************************************
 *
 *  tsdlpdat.h  - Derived layout properties data.
 *
 *  Copyright (C) 2008, 2013 Monotype Imaging Inc. All rights reserved.
 *
 *  Confidential Information of Monotype Imaging Inc.
 *
 ****************************************************************************/

#ifndef TSDLPDAT_H
#define TSDLPDAT_H

#include "tsconfig.h"

TS_BEGIN_HEADER

#define TS_DLP_INDEX_MASK  0xFFE0
#define TS_DLP_INDEX_SHIFT 5
#define TS_DLP_OFFSET_MASK 0x001F

extern TS_CONST TsUInt16 tsDLPTrieIndex[];
extern TS_CONST TsUInt16 tsDLPTrieData[];

TS_END_HEADER

#endif /* TSDLPDAT_H */


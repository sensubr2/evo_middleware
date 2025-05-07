/*****************************************************************************
 *
 *  tsnfcdat.h
 *
 *  Copyright (C) 2005-2013 Monotype Imaging Inc. All rights reserved.
 *
 *  Confidential Information of Monotype Imaging Inc.
 *
 ****************************************************************************/

#ifndef TSNFCDAT_H
#define TSNFCDAT_H

#include "tsconfig.h"

#ifndef TS_NO_NORMALIZATION

TS_BEGIN_HEADER

typedef TsUInt8 CompositionMetaIndexType;


typedef struct CompositionIndexType_
{
    TsUInt32 decompChar1Min;
    TsUInt32 decompChar1Max;
    TsUInt32 decompChar2Min;
    TsUInt32 decompChar2Max;
    TsUInt16 index;
    TsUInt16 length;
} CompositionIndexType;


typedef struct CompositionDataType_
{
    TsUInt8  decompChar1;
    TsUInt8  decompChar2;
    TsUInt32 compositeChar;
} CompositionDataType;


extern TS_CONST CompositionDataType       compositionData[];
extern TS_CONST CompositionIndexType      compositionIndex[];
extern TS_CONST CompositionMetaIndexType  compositionMetaIndex[];

extern TS_CONST TsUInt16                  jamoTable[];

#define SENTINEL_VALUE   0xFF
#define BLOCK_FULL_VALUE 0xFE
#define NUM_COMPATIBILITY_JAMO_SUPPORTED 94


TS_END_HEADER

#endif /* TS_NO_NORMALIZATION */

#endif /* TSNFCDAT_H */


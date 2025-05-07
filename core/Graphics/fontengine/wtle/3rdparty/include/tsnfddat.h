/*****************************************************************************
 *
 *  tsnfddat.h
 *
 *  Copyright (C) 2005-2013, 2017 Monotype Imaging Inc. All rights reserved.
 *
 *  Confidential Information of Monotype Imaging Inc.
 *
 ****************************************************************************/

#ifndef TSNFDDAT_H
#define TSNFDDAT_H

#include "tsport.h"
#include "tsconfig.h"

#ifndef TS_NO_NORMALIZATION

TS_BEGIN_HEADER


#define TS_NUM_DECOMPOSITION_GROUPS 208


typedef struct DecompositionIndexType_ {
    TsUInt32 start;
    TsUInt16 length;
    TsUInt16 tableNumAndIndex;
} DecompositionIndexType;


typedef struct DecompositionDataType0_ {
    TsUInt16 decompChar1;
    TsUInt16 decompChar2;
} DecompositionDataType0;


typedef struct DecompositionDataType1_ {
    TsUInt16 decompChar1;
} DecompositionDataType1;


typedef struct DecompositionDataType2_ {
    TsUInt32 decompChar1;
    TsUInt32 decompChar2;
} DecompositionDataType2;


typedef struct DecompositionDataType3_ {
    TsUInt32 decompChar1;
} DecompositionDataType3;


extern TS_CONST DecompositionIndexType     decompositionIndex[];

extern TS_CONST DecompositionDataType0     decompositionData0[];
extern TS_CONST DecompositionDataType1     decompositionData1[];
extern TS_CONST DecompositionDataType2     decompositionData2[];
extern TS_CONST DecompositionDataType3     decompositionData3[];


TS_END_HEADER

#endif /* TS_NO_NORMALIZATION */

#endif /* TSNFDDAT_H */

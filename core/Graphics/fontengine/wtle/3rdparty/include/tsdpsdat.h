/****************************************************************************
 *
 *  tsdpsdat.h - Diacritics Position System (DPS) data header file
 *
 *  Copyright (C) 2009, 2013, 2017 Monotype Imaging Inc. All rights reserved.
 *
 *  This is a private file used for accessing DPS data.
 *  It was generated using the Python script DPS_Trie.py.
 *  Unicode Version = Unicode 9.0.0
 *  Repertoire = All Unicode characters
 *  Generated on Fri 25 Nov 2016 @ 19:05:18
 *
 *  Index array  =  764 entries,  1528 bytes
 *  LUT array    =  616 entries,   616 bytes
 *  Data array  =   15 entries,    60 bytes
 *
 *  Total Bytes =  2204
 *
 *  Confidential Information of Monotype Imaging Inc.
 *
 ****************************************************************************/

#ifndef TSDPSDAT_H
#define TSDPSDAT_H

TS_BEGIN_HEADER


#define TS_DPS_DATA_TRIPLE_INDEX

#define TS_DPS_DATA_INDEX_MASK_A   0x001ff000
#define TS_DPS_DATA_INDEX_MASK_B   0x00000f80
#define TS_DPS_DATA_INDEX_MASK_C   0x00000078
#define TS_DPS_DATA_INDEX_MASK_D   0x00000007

#define TS_DPS_DATA_INDEX_SHIFT_A      12
#define TS_DPS_DATA_INDEX_SHIFT_B      7
#define TS_DPS_DATA_INDEX_SHIFT_C      3
#define TS_DPS_DATA_INDEX_SHIFT_D      0

#define TS_MARK_ORIENTATION_MASK        0x0000001f

#define TS_MARK_ORIENTATION_SHIFT       0x00000000

extern TS_CONST TsUInt16 tsDPSDataIndex[];
extern TS_CONST TsUInt16 tsDPSDataLut[];
extern TS_CONST TsUInt32 tsDPSDataArray[];

TS_END_HEADER

#endif /* TSDPSDAT_H */


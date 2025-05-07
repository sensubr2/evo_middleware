/****************************************************************************
 *
 *  tsbiddat90.h - Bidi-related character properties data header file
 *                  as per Unicode 9.0 Specfication.
 *
 *  Copyright (C) 2017 Monotype Imaging Inc. All rights reserved.
 *
 *  This is a private file used for accessing Unicode character properties.
 *  It was generated using the Python script GeneralPropertiesTrie.py.
 *  and properties data available at http://www.unicode.org/Public/UNIDATA/
 *  Unicode Version = Unicode 9.0.0
 *  Repertoire = All Unicode characters
 *  Generated on Tue 20 Sep 2016 @ 16:50:09
 *
 *  Index array  = 1895 entries,  3790 bytes
 *  LUT array    = 3947 entries,  3947 bytes
 *  Props array  =   73 entries,   146 bytes
 *
 *  Total Bytes =  8029
 *
 *  Confidential Information of Monotype Imaging Inc.
 *
 ****************************************************************************/

#ifndef TSBIDDAT_H
#define TSBIDDAT_H

#include "tsconfig.h"
#include "tstypes.h"

#ifndef TS_NO_BIDIRECTIONAL
#ifdef TS_NO_BIDIRECTIONAL_6_2

TS_BEGIN_HEADER


#define TS_BIDI_TRIPLE_INDEX

#define TS_BIDI_INDEX_MASK_A   0x001fe000
#define TS_BIDI_INDEX_MASK_B   0x00001f00
#define TS_BIDI_INDEX_MASK_C   0x000000f0
#define TS_BIDI_INDEX_MASK_D   0x0000000f

#define TS_BIDI_INDEX_SHIFT_A      13
#define TS_BIDI_INDEX_SHIFT_B      8
#define TS_BIDI_INDEX_SHIFT_C      4
#define TS_BIDI_INDEX_SHIFT_D      0

#define TS_BIDI_CLASS_MASK     0x0000001f
#define TS_JOINING_TYPE_MASK   0x000000e0
#define TS_CHAR_MIRROR_MASK    0x00000100
#define TS_BIDI_BRACKET_MASK   0x00000600

#define TS_BIDI_CLASS_SHIFT        0
#define TS_JOINING_TYPE_SHIFT      5
#define TS_BIDI_BRACKET_SHIFT      9

extern TS_CONST TsUInt16 tsBidiIndex[];
extern TS_CONST TsUInt8 tsBidiLut[];
extern TS_CONST TsUInt16 tsBidiProps[];
extern TS_CONST TsInt16 tsMirroringOffset[];

TS_END_HEADER

#endif /* TS_NO_BIDIRECTIONAL_6_2*/
#endif /* TS_NO_BIDIRECTIONAL */

#endif /* TSBIDDAT_H */


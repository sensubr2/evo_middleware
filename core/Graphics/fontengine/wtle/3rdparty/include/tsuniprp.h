/****************************************************************************
 *
 *  tsuniprp.h - Unicode general character properties data header file
 *
 *  Copyright (C) 2005-2013, 2017 Monotype Imaging Inc. All rights reserved.
 *
 *  This is a private file used for accessing general Unicode character properties.
 *  It was generated using the Python script GeneralPropertiesTrie.py.
 *  and properties data available at http://www.unicode.org/Public/UNIDATA/
 *  Unicode Version = Unicode 9.0.0
 *  Repertoire = All Unicode characters
 *  Generated on Tue 30 Aug 2016 @ 14:20:46
 *
 *  Index array  = 4792 entries,  9584 bytes
 *  LUT array    = 6146 entries,  6146 bytes
 *  Props array  =  252 entries,  1008 bytes
 *
 *  Total Bytes = 16738
 *
 *  Confidential Information of Monotype Imaging Inc.
 *
 ****************************************************************************/

#ifndef TSUNIPRP_H
#define TSUNIPRP_H

TS_BEGIN_HEADER


#define TS_GENERAL_PROPS_TRIPLE_INDEX

#define TS_GENERAL_PROPS_INDEX_MASK_A   0x001ff000
#define TS_GENERAL_PROPS_INDEX_MASK_B   0x00000f80
#define TS_GENERAL_PROPS_INDEX_MASK_C   0x00000078
#define TS_GENERAL_PROPS_INDEX_MASK_D   0x00000007

#define TS_GENERAL_PROPS_INDEX_SHIFT_A      12
#define TS_GENERAL_PROPS_INDEX_SHIFT_B      7
#define TS_GENERAL_PROPS_INDEX_SHIFT_C      3
#define TS_GENERAL_PROPS_INDEX_SHIFT_D      0

#define TS_GENERAL_CATEGORY_MASK        0x0000001f
#define TS_LINE_BREAK_MASK              0x000007e0
#define TS_WORD_BREAK_MASK              0x0000f800
#define TS_GRAPHEME_BREAK_MASK          0x001f0000
#define TS_COMBINING_CLASS_MASK         0x07e00000
#define TS_COMBINING_LETTERS_MASK       0x08000000
#define TS_COMPOSITION_EXCLUSION_MASK   0x10000000

#define TS_GENERAL_CATEGORY_SHIFT       0x00000000
#define TS_LINE_BREAK_SHIFT             0x00000005
#define TS_WORD_BREAK_SHIFT             0x0000000b
#define TS_GRAPHEME_BREAK_SHIFT         0x00000010
#define TS_COMBINING_CLASS_SHIFT        0x00000015

extern TS_CONST TsUInt16 tsGeneralPropsIndex[];
extern TS_CONST TsUInt16 tsGeneralPropsLut[];
extern TS_CONST TsUInt32 tsGeneralPropsArray[];

TS_END_HEADER

#endif /* TSUNIPRP_H */


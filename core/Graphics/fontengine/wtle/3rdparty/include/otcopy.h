/*****************************************************************************
 *
 *  otcopy.h - OpenType layout utility declarations.
 *
 *  Copyright (C) 2002 Monotype Imaging Inc. All rights reserved.
 *
 *  Confidential Information of Monotype Imaging Inc.
 *
 ****************************************************************************/

#ifndef OTCOPY_H
#define OTCOPY_H

#include "tsport.h"

TS_BEGIN_HEADER


/******************************************************************************
 *
 *  OpenType table buffer data to type converter macros.
 *
 *  Description:
 *      Macros to convert raw bytes in an OpenType table data buffer to
 *      specific types as declared by the OpenType table specification.
 *      Three exist:
 *          TS_COPYT    converts four sequential bytes to a TsTag
 *          TS_COPYL    converts four sequential bytes to a TsUInt32
 *          TS_COPYW    converts two sequential bytes to a TsUInt16
 *      All three macros increment the passed in byte pointer argument
 *      by the number of converted bytes, 4, 4, and 2, respectively.
 *
 *  Parameters:
 *      b               - [in] byte pointer to data - will be incremented
 *
 *  Notes:
 *      Be careful with these macros in "if", "else", "for", and "while"
 *      statements.  You need to surround these macros in a block.  There
 *      are actually two statements in each macro.
 *
 *  <GROUP opentype>
 */
/*
#define TS_COPYT(b)    (TsTag)(((b)[0] << 24) | ((b)[1] << 16) | ((b)[2] <<  8) |  (b)[3]); (b) += 4
*/
#define TS_MAKET(d)    (TsTag)(((TsUInt32)(d)[0] << 24) | ((TsUInt32)(d)[1] << 16) | ((TsUInt32)(d)[2] <<  8) |  (d)[3])
#define TS_COPYT(d, b) (d)[0] = (b)[0]; (d)[1] = (b)[1]; (d)[2] = (b)[2]; (d)[3] = (b)[3]; (b) += 4
#define TS_COPYL(b) (((TsUInt32)(b)[0] << 24) | ((TsUInt32)(b)[1] << 16) | ((TsUInt32)(b)[2] <<  8) |  (b)[3]); (b) += 4
#define TS_COPYW(b) (((b)[0] <<  8) |  (b)[1]); (b) += 2

#define TS_GETW(b)  (((b)[0] <<  8) |  (b)[1])


TS_END_HEADER

#endif /* OTCOPY_H */

/*****************************************************************************
 *
 *  ottypes.h - Defines the basic types as described by the OpenType specification.
 *
 *  Copyright (C) 2002 Monotype Imaging Inc. All rights reserved.
 *
 *  Confidential Information of Monotype Imaging Inc.
 *
 ****************************************************************************/

#ifndef OTTYPES_H
#define OTTYPES_H

#include "tstag.h"
#include "tstypes.h"

TS_BEGIN_HEADER

/* Only uncomment this if you need to use TS_OT_DUMP for debugging, but then comment it out when you're done -- it adds code size and stack size to debug builds. */
/*
#ifndef TS_NDEBUG
#define TS_OT_DUMP
#endif
*/

/*lint -esym(773,TsOtTableRef) */ /* This macro is used in parameter lists and thus should not be parenthesized. */
/*lint -esym(773,TsOtHeaderRef)*/ /* This macro is used in parameter lists and thus should not be parenthesized. */

/*****************************************************************************
 *
 *  Represents the four byte OpenType-defined "Tag" data type.
 *
 *  <GROUP opentype>
 */
typedef TsTag TsOtTag;          /* four bytes */

/*****************************************************************************
 *
 *  Represents the two byte OpenType-defined "GlyphID" data type.
 *
 *  <GROUP opentype>
 */
typedef TsUInt16 TsOtGlyphID;   /* two bytes */

/*****************************************************************************
 *
 *  Represents the two byte OpenType-defined "Offset" data type.
 *
 *  <GROUP opentype>
 */
typedef TsUInt16 TsOtOffset;    /* two bytes */


/*****************************************************************************
 *
 *  This type, when pointed to, represents the block of raw OpenType GDEF
 *  table data as referenced by or read from the font.
 *
 *  <GROUP opentype>
 */
typedef TsByte TsOtGDEFTable;

/*****************************************************************************
 *
 *  This type, when pointed to, represents the block of raw OpenType GSUB
 *  or GPOS table data as referenced by or read from the font.
 *
 *  <GROUP opentype>
 */
typedef TsByte TsOtGTYPTable;


/*****************************************************************************
 *
 *  This type, when pointed to, represents the block of raw OpenType GSUB
 *  table data as referenced by or read from the font.  Identical to
 *  TsOtGTYPTable.
 *
 *  <GROUP opentype>
 */
typedef TsOtGTYPTable TsOtGSUBTable;

/*****************************************************************************
 *
 *  This type, when pointed to, represents the block of raw OpenType GPOS
 *  table data as referenced by or read from the font.  Identical to
 *  TsOtGTYPTable.
 *
 *  <GROUP opentype>
 */
typedef TsOtGTYPTable TsOtGPOSTable;

#define TsOtTypedef(TYPE)   typedef struct TYPE ## _ TYPE

/*****************************************************************************
 *
 *  Macro used in OpenType-specific structure declarations which actually
 *  represents a so-declared structure member as a pointer to a single
 *  object or an array of objects, yet the OpenType specification (and
 *  file format) define the "member" as an offset (or array of offsets)
 *  to the object's (or objects') data.
 *
 *  <GROUP opentype>
 */
#ifdef OT_MALLOC_TABLE_MODEL

#define TsOtOptArg(arg)

#define TsOtTable(TYPE)     TYPE
#define TsOtHeader(TYPE)    TYPE

#define TsOtBTableRef(TYPE) TsOtTable(TYPE) *h
#define TsOtTableRef(TYPE)  TsOtTable(TYPE) *h
#define TsOtHeaderRef(TYPE) TsOtHeader(TYPE) *h

#define TsOtOffsetM(type)   void **     /* Map, array of poss. NULL pointers */
#define TsOtOffsetP(type)   type *      /* Plural, pointer to array of */
#define TsOtOffsetS(type)   type        /* Singular, single embedded */
#define TsOtOffsetV(type)   type *      /* Variable, single, may be NULL */

#define TsOtOffsetVNULL     NULL

#define TsOtOffsetMVal(VAR, IND)  ((VAR)[(IND)])
#define TsOtOffsetMRef(VAR, IND)  ((VAR)[(IND)])
#define TsOtOffsetPRef(VAR, IND) &((VAR)[(IND)]) /* used with indexed array element */
#define TsOtOffsetSRef(VAR) &(VAR)
#define TsOtOffsetVRef(VAR)  (VAR)

#define TsOtArrayOf(type)   type *

#define TsOtArrayOfVal(VAR, IND, SIZE)  ((VAR)[(IND)])
#define TsOtArrayOfRef(VAR, IND, SIZE) &((VAR)[(IND)])
#define TsOtObjectARef(VAR) &(VAR)

#define TsOtUnusedBeginParam

#else

#define TsOtSizeOf(theClass) theClass ## _OTLsize

#define TsOtGlyphID_OTLsize 2
#define TsUInt16_OTLsize 2
#define TsOtOffset_OTLsize 2

#define TsOtOptArg(arg)     , arg

#define TsOtTable(TYPE)     TsByte
#define TsOtHeader(TYPE)    TsOtGTYPBase

#define TsOtBTableRef(TYPE) TsOtTable(TYPE) *b, TsUInt8 *begin
#define TsOtTableRef(TYPE)  TsOtTable(TYPE) *b
#define TsOtHeaderRef(TYPE) TsOtHeader(TYPE) *b

#define TsOtOffsetM(type)   TsByte *
#define TsOtOffsetP(type)   TsByte *
#define TsOtOffsetS(type)   TsOtOffset          /* must remain this way */
#define TsOtOffsetV(type)   TsOtOffset          /* must remain this way */

#define TsOtOffsetVNULL     0

#define TsOtOffsetMVal(VAR, IND) (TS_GETW((VAR) + ((IND) * (TsOtSizeOf(TsOtOffset)))))
#define TsOtOffsetMRef(VAR, IND) (begin + TS_GETW((VAR) + ((IND) * (TsOtSizeOf(TsOtOffset)))))
#define TsOtOffsetPRef(VAR, IND) (begin + TS_GETW((VAR) + ((IND) * (TsOtSizeOf(TsOtOffset)))))
#define TsOtOffsetSRef(VAR) (begin + (VAR))
#define TsOtOffsetVRef(VAR) (begin + (VAR))

#define TsOtArrayOf(type)   TsByte *

#define TsOtArrayOfVal(VAR, IND, SIZE) TS_GETW((VAR) + ((IND) * (SIZE)))
#define TsOtArrayOfRef(VAR, IND, SIZE) ((VAR) + ((IND) * (SIZE)))
#define TsOtObjectARef(VAR) &(VAR)

#define TsOtUnusedBeginParam TS_UNUSED_PARAMETER(begin)
#endif

TS_END_HEADER

#endif /* OTTYPES_H */

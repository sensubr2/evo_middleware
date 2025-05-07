/*****************************************************************************
 *
 *  otutil.h - OpenType layout utility declarations.
 *
 *  Copyright (C) 2002, 2015 Monotype Imaging Inc. All rights reserved.
 *
 *  Confidential Information of Monotype Imaging Inc.
 *
 ****************************************************************************/

#ifndef OTUTIL_H
#define OTUTIL_H

#if !defined(TS_NDEBUG) && !defined(TS_OT_DEBUG)
/* #define TS_OT_DEBUG */   /* define this to get OT tracing */
#endif

#include "otcopy.h"
#include "ottypes.h"

TS_BEGIN_HEADER

/*****************************************************************************
 *
 *  Convenience macros used to print OpenType diagnostic messages.
 *
 *  Parameters:
 *      x           - [in] printf-like, parenthesis surround message format
 *
 *  <GROUP opentype>
 */
#define TS_OT_SEVERE(x) TS_PRINTF_DEBUG(x)
#define TS_OT_ERROR(x)  TS_PRINTF_DEBUG(x)
#define TS_OT_PRINT(x)  TS_PRINTF_DEBUG(x)

#if defined(TS_OT_DEBUG) || defined(TS_OT_DEBUG_VERBOSE)
#define TS_OT_TRACE(x)  TS_PRINTF_DEBUG(x)
#else
#define TS_OT_TRACE(x)
#endif

/*****************************************************************************
 *
 *  Convenience macros used to print specific types of OpenType diagnostic
 *  messages.
 *
 *  Description:
 *      These macros are defined using the above-described severity-specific
 *      message macros.  One allows printing a OpenType layout table version
 *      value in a consistent manner, the second is a "not implemented"
 *      message formater, and the third is used to indicate an error with
 *      layout table format problems.
 *
 *  Parameters:
 *      x           - [in]  for TS_OT_PRINT_VERSION: the TsFixed version
 *                          for TS_OT_NOT_IMPLEMENTED: the function name
 *                          for TS_OT_MALFORMED_TABLE: the function name
 *      y           - [in]  for TS_OT_MALFORMED_TABLE: a specific error string
 *
 *  <GROUP opentype>
 */
#define TS_OT_PRINT_VERSION(x) \
    TS_OT_PRINT(("version = %#8.8lx\n", (x)))

#define TS_OT_NOT_IMPLEMENTED(x) \
    TS_OT_PRINT(("%s NOT Implemented!\n", (x)))

#define TS_OT_MALFORMED_TABLE(x, y) \
    TS_OT_ERROR(("%s: table format error: %s!\n", (x), (y)))



/*****************************************************************************
 *
 *  Rounds a fixed point 26.6 number and converts to an integer.
 *
 *  Description:
 *      Rounds a fixed point 26.6 number to a signed integer using the
 *      Asymmetric Round-Half-Up algorithm.  For more information about
 *      rounding, see http://www.diycalculator.com/popup-m-round.shtml.
 *      This macro is used on gpos points. iType rounds points in a similar
 *      manner.
 *
 *  Parameters:
 *      n           - [in] 26.6 fixed point number
 *
 *  Return value:
 *      long integer value
 *
 *  Notes:
 *      Definition intended to be safe for all implementations given the
 *      ANSI/ISO C standard that refers to shift operators (<< and >>)
 *      being undefined or implementation defined when the left argument of
 *      the operator has signed integral type and has negative value.
 *
 *      This "function" is implemented as a macro and it evaluates its
 *      argument more than once so the argument should never be an
 *      expression with side effects.
 *
 *  <GROUP opentype>
 */

#define TS_OT_FIXED26_6_ASYMMETRIC_ROUND_HALF_UP(n) ( ((n) < (TsFixed26_6)0)    \
                ? -(TsInt32)((TsUInt32)(-(n) + (TsFixed26_6)31) >> 6)           \
                :  (TsInt32)((TsUInt32)( (n) + (TsFixed26_6)32) >> 6) )

/******************************************************************************
 *
 *  Convenience macro for the first statement in an OpenType table constructor
 *  or _new() function.
 *
 *  Description:
 *      Use this macro at the beginning of an OpenType table _new() function
 *      to initialize common variables, allocate the object, and return
 *      NULL if the TsMemMgr_malloc() call fails.
 *
 *  Parameters:
 *      theClass        - [in] the class or object name being constructed
 *
 *  <GROUP opentype>
 */
#ifdef OT_MALLOC_TABLE_MODEL

#ifdef TS_MEM_TRACING
#define TsOtBeginNewPre(theClass)               \
    TsUInt8 *begin;                             \
    theClass *h;                                \
    begin = b;                                  \
    TsMemMgr_setString(NULL, #theClass "_init");\
    h = TsMemMgr_malloc(NULL,sizeof(theClass)); \
    TsMemMgr_clearString(NULL);                 \
    if (h == NULL) return(NULL)
#else
#define TsOtBeginNewPre(theClass)               \
    TsUInt8 *begin;                             \
    theClass *h;                                \
    begin = b;                                  \
    h = TsMemMgr_malloc(NULL,sizeof(theClass)); \
    if (h == NULL) return(NULL)
#endif

#define TsOtBeginNew(theClass)          \
    TsOtBeginNewPre(theClass);          \
    b = theClass ## _init(h, begin, b)

#define TsOtBeginNew1(theClass, arg)    \
    TsOtBeginNewPre(theClass);          \
    b = theClass ## _init(h, begin, b, arg)

#define TsOtBeginNew2(theClass, arg1, arg2)    \
    TsOtBeginNewPre(theClass);                 \
    b = theClass ## _init(h, begin, b, arg1, arg2)

#define TsOtInitialize(theClass)

#define TsOtBeInitialize(theClass)

#define TsOtInitialize1(theClass, arg)

#define TsOtBeInitialize1(theClass, arg)

#define TsOtInitialize2(theClass, arg1, arg2)

#define TsOtBeInitialize2(theClass, arg1, arg2)

#define TsOtInitialize3(theClass, arg1, arg2, arg3)

#define TsOtCheckInitVoid

#define TsOtCheckInitPtr

#else

/*lint -esym(715, begin) */
/*lint -esym(550, begin) */

#define TsOtInitializePre(theClass)     \
    theClass hobject, *h;               \
    h = &hobject

#define TsOtBeInitializePre(theClass)   \
    TsUInt8 *begin;                     \
    theClass hobject, *h;               \
    begin = b;                          \
    h = &hobject

#define TsOtInitialize(theClass)        \
    TsOtInitializePre(theClass);        \
    b = theClass ## _init(h, b, b);     \
    TS_UNUSED_PARAMETER(b)

#define TsOtBeInitialize(theClass)      \
    TsOtBeInitializePre(theClass);      \
    b = theClass ## _init(h, b, b);     \
    TS_UNUSED_PARAMETER(b)

#define TsOtInitialize1(theClass, arg)   \
    TsOtInitializePre(theClass);         \
    b = theClass ## _init(h, b, b, arg); \
    TS_UNUSED_PARAMETER(b)

#define TsOtBeInitialize1(theClass, arg)  \
    TsOtBeInitializePre(theClass);        \
    b = theClass ## _init(h, b, b, arg);  \
    TS_UNUSED_PARAMETER(b)

#define TsOtInitialize2(theClass, arg1, arg2)   \
    TsOtInitializePre(theClass);                \
    b = theClass ## _init(h, b, b, arg1, arg2); \
    TS_UNUSED_PARAMETER(b)

#define TsOtBeInitialize2(theClass, arg1, arg2) \
    TsOtBeInitializePre(theClass);              \
    b = theClass ## _init(h, b, b, arg1, arg2); \
    TS_UNUSED_PARAMETER(b)

#define TsOtInitialize3(theClass, arg1, arg2, arg3)   \
    TsOtInitializePre(theClass);                      \
    b = theClass ## _init(h, b, b, arg1, arg2, arg3); \
    TS_UNUSED_PARAMETER(b)

#define TsOtCheckInitVoid if(begin == NULL) return;
#define TsOtCheckInitPtr if(begin == NULL) return NULL;

#endif

/* ========================================================================= */

/******************************************************************************
 *
 *  Four convenience macros for initializing arrays of OpenType tables.
 *
 *  Description:
 *      Use these macros to allocate and initialize OpenType table arrays.
 *      Each macro takes a differing number of arguments, each extra argument
 *      intended for the class initialization function provided. Forms
 *      are defined that take zero (0), one (1), two (2), or three (3)
 *      object initializer-specific arguments.
 *
 *  Parameters:
 *      theClass        - [in] the class or object name being constructed
 *      begin           - [in] the byte offset to the parent raw OT data
 *      b               - [in] the byte offset to the raw OT data of the first
 *                              object in the array -- will be altered
 *      len             - [in] the length of the array
 *      arg{1,2,3}      - [in] arguments passed to the object initializer
 *
 *  Return value:
 *      void * pointer to the newly constructed and initialized array
 *
 *  <GROUP opentype>
 */
#ifdef OT_MALLOC_TABLE_MODEL

#define TsOtNewArray(theClass, begin, b, len) \
    TsOtArray_new(/*(TsOtInitFunc)*/theClass ## _init, begin, &b, sizeof(theClass), len)

#define TsOtNewArray1(theClass, begin, b, len, arg) \
    TsOtArray1_new(/*(TsOtInitFunc1)*/theClass ## _init, begin, &b, sizeof(theClass), len, arg)

#define TsOtBNewArray1(theClass, begin, b, len, size, arg) \
    TsOtArray1_new(/*(TsOtInitFunc1)*/theClass ## _init, begin, &b, sizeof(theClass), len, arg)

#define TsOtNewArray2(theClass, begin, b, len, arg1, arg2) \
    TsOtArray2_new(/*(TsOtInitFunc2)*/theClass ## _init, begin, &b, sizeof(theClass), len, arg1, arg2)

#define TsOtBNewArray2(theClass, begin, b, len, size, arg1, arg2) \
    TsOtArray2_new(/*(TsOtInitFunc2)*/theClass ## _init, begin, &b, sizeof(theClass), len, arg1, arg2)

#define TsOtNewArray3(theClass, begin, b, len, arg1, arg2, arg3) \
    TsOtArray3_new(/*(TsOtInitFunc3)*/theClass ## _init, begin, &b, sizeof(theClass), len, arg1, arg2, arg3)

#define TsOtBNewArray3(theClass, begin, b, len, size, arg1, arg2, arg3) \
    TsOtArray3_new(/*(TsOtInitFunc3)*/theClass ## _init, begin, &b, sizeof(theClass), len, arg1, arg2, arg3)

#else

#define TsOtNewArray(theClass, begin, b, len) \
    b; b += (len * TsOtSizeOf(theClass)) ; TS_UNUSED_PARAMETER(begin)

#define TsOtNewArray1(theClass, begin, b, len, arg) \
    b; b += (len * TsOtSizeOf(theClass)) ; TS_UNUSED_PARAMETER(begin)

#define TsOtBNewArray1(theClass, begin, b, len, size, arg) \
    b; b += (len * size) ; TS_UNUSED_PARAMETER(begin)

#define TsOtNewArray2(theClass, begin, b, len, arg1, arg2) \
    b; b += (len * TsOtSizeOf(theClass)) ; TS_UNUSED_PARAMETER(begin)

#define TsOtBNewArray2(theClass, begin, b, len, size, arg1, arg2) \
    b; b += (len * size) ; TS_UNUSED_PARAMETER(begin)

#define TsOtNewArray3(theClass, begin, b, len, arg1, arg2, arg3) \
    b; b += (len * TsOtSizeOf(theClass)) ; TS_UNUSED_PARAMETER(begin)

#define TsOtBNewArray3(theClass, begin, b, len, size, arg1, arg2, arg3) \
    b; b += (len * size) ; TS_UNUSED_PARAMETER(begin)

#endif

/* ========================================================================= */

/******************************************************************************
 *
 *  Four convenience macros for initializing arrays of OpenType tables from
 *  array of offsets provided in the raw data.
 *
 *  Description:
 *      Use these macros to allocate and initialize OpenType table arrays
 *      that are stored in the raw OT data via offsets.
 *      Each macro takes a differing number of arguments.  The first macro,
 *      TsOtNewOffsetArrayI, is actually a special case of the second marco,
 *      TsOtNewOffsetArray, that explicitly specifies the object initializer
 *      function and the object size.  The second, third and fourth macro's
 *      extra arguments are intended for the class initialization function
 *      provided. These forms are defined that take zero (0), one (1), or
 *      two (2) object initializer-specific arguments.
 *
 *  Parameters:
 *      theClass        - [in] the class or object name being constructed
 *      begin           - [in] the byte offset to the parent raw OT data
 *      b               - [in] the byte offset to the raw OT data of the first
 *                              object in the array -- will be altered
 *      len             - [in] the length of the array
 *      arg{1,2}        - [in] arguments passed to the object initializer
 *
 *  Return value:
 *      void * pointer to the newly constructed and initialized array
 *
 *  <GROUP opentype>
 */
#ifdef OT_MALLOC_TABLE_MODEL

#define TsOtOffsetObject(theClass, theObject, begin, b) \
    theClass ## _init(&theObject, begin + b, begin + b)

#define TsOtOffsetObject1(theClass, theObject, begin, b, arg) \
    theClass ## _init(&theObject, begin + b, begin + b, arg)

#define TsOtNewOffsetObject(theClass, begin, b) \
    (b!=0) ? theClass ## _new(begin + b) : NULL

#define TsOtNewOffsetArrayI(classInit, classSize, begin, b, len) \
    TsOtOffsetArray_new(/*(TsOtInitFunc)*/classInit, begin, &b, classSize, len)

#define TsOtNewOffsetArray(theClass, begin, b, len) \
    TsOtOffsetArray_new(/*(TsOtInitFunc)*/theClass ## _init, begin, &b, sizeof(theClass), len)

#define TsOtNewOffsetArray1(theClass, begin, b, len, arg) \
    TsOtOffsetArray1_new(/*(TsOtInitFunc1)*/theClass ## _init, begin, &b, sizeof(theClass), len, arg)

#define TsOtNewOffsetArray2(theClass, begin, b, len, arg1, arg2) \
    TsOtOffsetArray2_new(/*(TsOtInitFunc2)*/theClass ## _init, begin, &b, sizeof(theClass), len, arg1, arg2)

#else

#define TsOtOffsetObject(theClass, theObject, begin, b) \
    (theObject = b) ; TS_UNUSED_PARAMETER(begin)

#define TsOtOffsetObject1(theClass, theObject, begin, b, arg) \
    (theObject = b) ; TS_UNUSED_PARAMETER(begin)

#define TsOtNewOffsetObject(theClass, begin, b) \
    b ; TS_UNUSED_PARAMETER(begin)

#define TsOtNewOffsetArrayI(classInit, classSize, begin, b, len) \
    b; b += (len * TsOtSizeOf(TsOtOffset)) ; TS_UNUSED_PARAMETER(begin)

#define TsOtNewOffsetArray(theClass, begin, b, len) \
    b; b += (len * TsOtSizeOf(TsOtOffset)) ; TS_UNUSED_PARAMETER(begin)

#define TsOtNewOffsetArray1(theClass, begin, b, len, arg) \
    b; b += (len * TsOtSizeOf(TsOtOffset)) ; \
    TS_UNUSED_PARAMETER(begin); TS_UNUSED_PARAMETER(arg)

#define TsOtNewOffsetArray2(theClass, begin, b, len, arg1, arg2) \
    b; b += (len * TsOtSizeOf(TsOtOffset)) ; TS_UNUSED_PARAMETER(begin)

#endif

/* ========================================================================= */

/******************************************************************************
 *
 *  Two convenience macros for deleting/freeing OT arrays.
 *
 *  Description:
 *      Use these macros to clean up and deallocate OpenType table arrays.
 *      The form whose name ends in "I" is a specific form of the other,
 *      taking an explicit object "done" function name, and object size.
 *
 *  Parameters:
 *      pointer         - [in] pointer to the array
 *      theClass        - [in] the class or object name being constructed
 *      len             - [in] the length of the array
 *
 *  Return value:
 *      void
 *
 *  <GROUP opentype>
 */
#ifdef OT_MALLOC_TABLE_MODEL

#define TsOtDeleteArray(pointer, theClass, len) \
    TsOtArray_delete(pointer, /*(TsOtDoneFunc)*/theClass ## _done, sizeof(theClass), len)

#define TsOtDeleteArray1(pointer, theClass, len, arg) \
    TsOtArray1_delete(pointer, /*(TsOtDoneFunc1)*/theClass ## _done, sizeof(theClass), len, arg)

#define TsOtDeleteArray2(pointer, theClass, len, arg1, arg2) \
    TsOtArray2_delete(pointer, /*(TsOtDoneFunc2)*/theClass ## _done, sizeof(theClass), len, arg1, arg2)

#define TsOtDeleteArray3(pointer, theClass, len, arg1, arg2, arg3) \
    TsOtArray3_delete(pointer, /*(TsOtDoneFunc3)*/theClass ## _done, sizeof(theClass), len, arg1, arg2, arg3)

#define TsOtDeleteArrayI(pointer, classDone, classSize, len) \
    TsOtArray_delete(pointer, /*(TsOtDoneFunc)*/classDone, classSize, len)

#define TsOtDeleteVector(pointer, theClass, len) \
    TsOtVector_delete(pointer, /*(TsOtDoneFunc)*/theClass ## _done, len)

#endif

/* ========================================================================= */

/******************************************************************************
 *
 *  A convenience macro for initializing an array of pointers to OpenType
 *  tables from an array of possibly NULL offsets provided in the raw data.
 *
 *  Description:
 *      Use this macros to allocate and initialize an array of pointers to
 *      OpenType tables that are stored in the raw OT data via possibly
 *      NULL offsets.
 *
 *  Parameters:
 *      theClass        - [in] the class or object name being constructed
 *      begin           - [in] the byte offset to the parent raw OT data
 *      b               - [in] the byte offset to the raw OT data of the first
 *                              object in the array -- will be altered
 *      len             - [in] the length of the array
 *
 *  Return value:
 *      void ** pointer to the newly constructed and initialized array
 *
 *  <GROUP opentype>
 */
#ifdef OT_MALLOC_TABLE_MODEL

#define TsOtNewOffsetVector(theClass, begin, b, len) \
    TsOtOffsetVector_new(/*(TsOtInitFunc)*/theClass ## _init, begin, &b, sizeof(theClass), len)

#else

#define TsOtNewOffsetVector(theClass, begin, b, len) \
    b; b += (len * TsOtSizeOf(TsOtOffset)); TS_UNUSED_PARAMETER(begin)

#endif

/* ========================================================================= */

/******************************************************************************
 *
 *  Initializer used by above array construction macros for TsUint16 type.
 *
 *  Parameters:
 *      TsUInt16 *      - [in] pointer to this, object to be initialized
 *      TsUInt8 *       - [in] pointer to parent object raw data
 *      TsUInt8 *       - [in] pointer to raw data for object
 *
 *  Return value:
 *      TsUInt8 * pointer to data immediately following raw data for object
 *
 *  <GROUP opentype>
 */
TsUInt8 *
TsUInt16_init(TsUInt16 *, TsUInt8 *, TsUInt8 *);

/******************************************************************************
 *
 *  Clean-up function used by above array desctructor macros for TsUint16 type.
 *
 *  Parameters:
 *      TsUInt16 *      - [in] pointer to this
 *
 *  Return value:
 *      void
 *
 *  <GROUP opentype>
 */
#ifdef OT_MALLOC_TABLE_MODEL
void
TsUInt16_done(TsUInt16 *);
#endif

/******************************************************************************
 *
 *  Initializer used by above array construction macros for TsOtGlyphID type.
 *
 *  Parameters:
 *      TsOtGlyphID *   - [in] pointer to this, object to be initialized
 *      TsUInt8 *       - [in] pointer to parent object raw data
 *      TsUInt8 *       - [in] pointer to raw data for object
 *
 *  Return value:
 *      TsUInt8 * pointer to data immediately following raw data for object
 *
 *  <GROUP opentype>
 */
TsUInt8 *
TsOtGlyphID_init(TsOtGlyphID *, TsUInt8 *, TsUInt8 *);

#ifdef OT_MALLOC_TABLE_MODEL
void
TsOtGlyphID_done(TsOtGlyphID *);
#endif

/******************************************************************************
 *
 *  Typedefs for various forms of initializers used by above array constructors.
 *
 *  Parameters:
 *      void *        - [in] generic pointer to this, object to be initialized
 *      TsUInt8 *       - [in] pointer to parent object raw data
 *      TsUInt8 *       - [in] pointer to raw data for object
 *      void *        - [in] argument(s) to be passed on to object init function
 *
 *  Return value:
 *      TsUInt8 * pointer to data immediately following raw data for object
 *
 *  <GROUP opentype>
 */
typedef TsUInt8 *(*TsOtInitFunc)(void *, TsUInt8 *, TsUInt8 *);
typedef TsUInt8 *(*TsOtInitFunc1)(void *, TsUInt8 *, TsUInt8 *, void *);
typedef TsUInt8 *(*TsOtInitFunc2)(void *, TsUInt8 *, TsUInt8 *, void *, void *);
typedef TsUInt8 *(*TsOtInitFunc3)(void *, TsUInt8 *, TsUInt8 *, void *, void *, void *);

/******************************************************************************
 *
 *  Typedefs for "done" function used by above array destructors.
 *
 *  Parameters:
 *      void *        - [in] generic pointer to this, object to be cleaned up
 *
 *  Return value:
 *      void
 *
 *  <GROUP opentype>
 */
#ifdef OT_MALLOC_TABLE_MODEL
typedef void (*TsOtDoneFunc)(void *);
typedef void (*TsOtDoneFunc1)(void *, void *);
typedef void (*TsOtDoneFunc2)(void *, void *, void *);
typedef void (*TsOtDoneFunc3)(void *, void *, void *, void *);
#endif

/******************************************************************************
 *
 *  Following _new and _delete function declarations are the declarations
 *  of the actual functions that are called for the array constructor
 *  and destructor macros defined above.  Please refer to documentation
 *  for the macros.
 *
 *  <GROUP opentype>
 */
#ifdef OT_MALLOC_TABLE_MODEL
void *
TsOtArray_new(TsOtInitFunc, TsUInt8 *, TsUInt8 **, TsSize, TsLength);

void *
TsOtArray1_new(TsOtInitFunc1, TsUInt8 *, TsUInt8 **, TsSize, TsLength, void *);

void *
TsOtArray2_new(TsOtInitFunc2, TsUInt8 *, TsUInt8 **, TsSize, TsLength, void *, void *);

void *
TsOtArray3_new(TsOtInitFunc3, TsUInt8 *, TsUInt8 **, TsSize, TsLength, void *, void *, void *);

void *
TsOtOffsetArray_new(TsOtInitFunc, TsUInt8 *, TsUInt8 **, TsSize, TsLength);

void *
TsOtOffsetArray1_new(TsOtInitFunc1, TsUInt8 *, TsUInt8 **, TsSize, TsLength, void *);

void *
TsOtOffsetArray2_new(TsOtInitFunc2, TsUInt8 *, TsUInt8 **, TsSize, TsLength, void *, void *);

void
TsOtArray_delete(void *, TsOtDoneFunc, TsSize, TsLength);

void
TsOtArray1_delete(void *, TsOtDoneFunc1, TsSize, TsLength, void *);

void
TsOtArray2_delete(void *, TsOtDoneFunc2, TsSize, TsLength, void *, void *);

void
TsOtArray3_delete(void *, TsOtDoneFunc3, TsSize, TsLength, void *, void *, void *);

void **
TsOtOffsetVector_new(TsOtInitFunc, TsUInt8 *, TsUInt8 **, TsSize, TsLength);

void
TsOtVector_delete(void **, TsOtDoneFunc, TsLength);
#endif

TS_END_HEADER

#endif /* OTUTIL_H */

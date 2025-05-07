/*****************************************************************************
 *
 *  otcommon.h - OpenType small common table format declarations.
 *
 *  Copyright (C) 2002, 2013 Monotype Imaging Inc. All rights reserved.
 *
 *  Monotype Imaging Confidential.
 *
 ****************************************************************************/

#ifndef OTCOMMON_H
#define OTCOMMON_H

#include "otutil.h"
#include "otwbiter.h"

TS_BEGIN_HEADER

struct TsOtLangSys_;


/******************************************************************************
 *
 *  Summary:
 *      Represents the OT layout language system table.
 *
 *  Description:
 *      As described by OpenType layout specification.
 *
 *  <GROUP opentype>
 *
 */
TsOtTypedef(TsOtLangSys);

/******************************************************************************
 *
 *  Index used in OpenType LangSys table to indicate no required feature.
 *
 *  <GROUP opentype>
 */
#define TsOt_noReqFeatureIndex 0xFFFF

/******************************************************************************
 *
 *  Return index to required feature.
 *
 *  Parameters:
 *      TsOtLangSys *       - [in] this
 *
 *  Return value:
 *      TsUInt16 index into feature list for required feature or, if no
 *      required feature, the constant TsOt_noReqFeatureIndex.
 *
 *  <GROUP opentype>
 */
TsUInt16
TsOtLangSys_reqFeatureIndex(TsOtTableRef(TsOtLangSys));

/******************************************************************************
 *
 *  Return number of features defined in language system.
 *
 *  Parameters:
 *      TsOtLangSys *       - [in] this
 *
 *  Return value:
 *      TsUInt16 number of features.
 *
 *  <GROUP opentype>
 */
TsUInt16
TsOtLangSys_featureCount(TsOtTableRef(TsOtLangSys));

/******************************************************************************
 *
 *  Return index to feature in feature list at given position in LangSys array
 *  of feature indices.
 *
 *  Parameters:
 *      TsOtLangSys *       - [in] this
 *      TsUInt16            - [in] index in array of feature indices
 *
 *  Return value:
 *      TsUInt16 index into feature list for feature included in language
 *      system array of feature indices at given index, or, if passed in
 *      index is invalid, the constant TsOt_noReqFeatureIndex is returned.
 *      (Say WHAT ??!!) (See OpenType specification :-)
 *
 *  <GROUP opentype>
 */
TsUInt16
TsOtLangSys_featureIndex(TsOtTableRef(TsOtLangSys), TsUInt16);

struct TsOtScript_;

/******************************************************************************
 *
 *  Summary:
 *      Represents the OT layout script table.
 *
 *  Description:
 *      As described by OpenType layout specification.
 *
 *  <GROUP opentype>
 *
 */
TsOtTypedef(TsOtScript);

/******************************************************************************
 *
 *  Find the language system object in script that matches given TsOtTag.
 *
 *  Parameters:
 *      TsOtScript *        - [in] this
 *      TsOtTag             - [in] language system tag to find
 *
 *  Return value:
 *      TsOtLangSys * of object associated with TsOtTag parameter.  If the
 *      language system tag is found explicitly, then return the language
 *      system object of the script's default language system.  If there is
 *      no default language system, return NULL.
 *
 *  <GROUP opentype>
 */
TsOtTable(TsOtLangSys) *
TsOtScript_findLangSys(TsOtTableRef(TsOtScript), TsOtTag);

/******************************************************************************
 *
 *  Get the first language system specified in the script's list.
 *
 *  Parameters:
 *      TsOtScript *        - [in] this
 *
 *  Return value:
 *      TsOtLangSys * of first object listed in script language system array.
 *      May be NULL if the script defines zero (0) specific scripts.
 *
 *  Notes:
 *      This function is to be used as a last resort when the
 *      previously-described TsOtScript_findLangSys() function returns NULL.
 *
 *  <GROUP opentype>
 */
TsOtTable(TsOtLangSys) *
TsOtScript_firstLangSys(TsOtTableRef(TsOtScript));

struct TsOtScriptRecord_;

TsOtTypedef(TsOtScriptRecord);

struct TsOtScriptList_
{
    TsUInt16 scriptCount;
    TsOtArrayOf(TsOtScriptRecord) scriptRecord;
};

/******************************************************************************
 *
 *  Summary:
 *      Represents the OT layout script list table.
 *
 *  Description:
 *      As described by OpenType layout specification.
 *
 *  <GROUP opentype>
 *
 */
TsOtTypedef(TsOtScriptList);

/******************************************************************************
 *
 *  Creates a new TsOtScriptList object.
 *
 *  Parameters:
 *      TsUInt8 *           - [in] pointer to buffer of raw OT table data.
 *
 *  Return value:
 *      TsOtScriptList * or NULL if error.
 *
 *  <GROUP opentype>
 */
#ifdef OT_MALLOC_TABLE_MODEL
TsOtScriptList *
TsOtScriptList_new(TsUInt8 *);
#endif

TsUInt8 *
TsOtScriptList_init(TsOtScriptList *h, TsUInt8 *begin, TsUInt8 *b);

/******************************************************************************
 *
 *  Delete/free all memory used by object, and free object itself.
 *
 *  Parameters:
 *      TsOtScriptList *    - [in] this
 *
 *  Return value:
 *      void
 *
 *  <GROUP opentype>
 */
#ifdef OT_MALLOC_TABLE_MODEL
void
TsOtScriptList_done(TsOtScriptList *h);

void
TsOtScriptList_delete(TsOtScriptList *);
#endif

/******************************************************************************
 *
 *  Find script object associated with given TsOtTag script name.
 *
 *  Parameters:
 *      TsOtScriptList *    - [in] this
 *      TsOtTag             - [in] script tag to find
 *
 *  Return value:
 *      TsOtScript * object pointer of script with TsOtTag tag, or NULL if
 *      not found.
 *
 *  <GROUP opentype>
 */
TsOtTable(TsOtScript) *
TsOtScriptList_find(TsOtTableRef(TsOtScriptList), TsOtTag);

/******************************************************************************
 *
 *  Get first script object specified in the script list.
 *
 *  Parameters:
 *      TsOtScriptList *    - [in] this
 *
 *  Return value:
 *      TsOtScript * of first object listed in script list.  May be NULL if
 *      zero (0) scripts are defined in the list.
 *
 *  Notes:
 *      This function is to be used as a last resort when the
 *      previously-described TsOtScriptList_find() function returns NULL.
 *
 *  <GROUP opentype>
 */
TsOtTable(TsOtScript) *
TsOtScriptList_first(TsOtTableRef(TsOtScriptList));

struct TsOtFeature_;

/******************************************************************************
 *
 *  Summary:
 *      Represents the OT layout feature table.
 *
 *  Description:
 *      As described by OpenType layout specification.
 *
 *  <GROUP opentype>
 *
 */
TsOtTypedef(TsOtFeature);

/******************************************************************************
 *
 *  Return number of lookups defined for feature.
 *
 *  Parameters:
 *      TsOtFeature *       - [in] this
 *
 *  Return value:
 *      TsUInt16 value indicating number of lookups associated with feature.
 *
 *  <GROUP opentype>
 */
TsUInt16
TsOtFeature_lookupCount(TsOtTableRef(TsOtFeature));

/******************************************************************************
 *
 *  Return index into lookup list of lookup at given index into feature lookups.
 *
 *  Parameters:
 *      TsOtFeature *       - [in] this
 *      TsUInt16            - [in] index of lookup in feature lookup array
 *
 *  Return value:
 *      TsUInt16 value indicating index of lookup in table lookup list.
 *      Will return value 0xFFFF if provided index is not valid index into
 *      array of feature lookups.
 *
 *  <GROUP opentype>
 */
TsUInt16
TsOtFeature_lookupListIndex(TsOtTableRef(TsOtFeature), TsUInt16);

struct TsOtFeatureRecord_;

/******************************************************************************
 *
 *  Summary:
 *      Represents the OT layout feature record table.
 *
 *  Description:
 *      As described by OpenType layout specification.
 *
 *  <GROUP opentype>
 *
 */
TsOtTypedef(TsOtFeatureRecord);

/******************************************************************************
 *
 *  Return feature tag of feature record.
 *
 *  Parameters:
 *      TsOtFeatureRecord *     - [in] this
 *
 *  Return value:
 *      TsOtTag feature tag.
 *
 *  <GROUP opentype>
 */
TsOtTag
TsOtFeatureRecord_tag(TsOtTableRef(TsOtFeatureRecord));

/******************************************************************************
 *
 *  Return feature object associated with feature record.
 *
 *  Parameters:
 *      TsOtFeatureRecord *     - [in] this
 *
 *  Return value:
 *      TsOtFeature * feature object pointer.
 *
 *  <GROUP opentype>
 */
TsOtTable(TsOtFeature) *
TsOtFeatureRecord_feature(TsOtBTableRef(TsOtFeatureRecord));

struct TsOtFeatureList_
{
    TsUInt16 featureCount;
    TsOtArrayOf(TsOtFeatureRecord) featureRecord;
};

/******************************************************************************
 *
 *  Summary:
 *      Represents the OT layout feature list table.
 *
 *  Description:
 *      As described by OpenType layout specification.
 *
 *  <GROUP opentype>
 *
 */
TsOtTypedef(TsOtFeatureList);

/******************************************************************************
 *
 *  Creates a new TsOtFeatureList object.
 *
 *  Parameters:
 *      TsUInt8 *           - [in] pointer to buffer of raw OT table data.
 *
 *  Return value:
 *      TsOtFeatureList * or NULL if error.
 *
 *  <GROUP opentype>
 */
#ifdef OT_MALLOC_TABLE_MODEL
TsOtFeatureList *
TsOtFeatureList_new(TsUInt8 *);
#endif

TsUInt8 *
TsOtFeatureList_init(TsOtFeatureList *h, TsUInt8 *begin, TsUInt8 *b);

/******************************************************************************
 *
 *  Delete/free all memory used by object, and free object itself.
 *
 *  Parameters:
 *      TsOtFeatureList *       - [in] this
 *
 *  Return value:
 *      void
 *
 *  <GROUP opentype>
 */
#ifdef OT_MALLOC_TABLE_MODEL
void
TsOtFeatureList_done(TsOtFeatureList *h);

void
TsOtFeatureList_delete(TsOtFeatureList *);
#endif

/******************************************************************************
 *
 *  Return feature record at provided index into feature list array.
 *
 *  Parameters:
 *      TsOtFeatureList *       - [in] this
 *      TsUInt16                - [in] index into feature list array.
 *
 *  Return value:
 *      TsFeatureRecord * object pointer of record at given index.  Will return
 *      NULL if provided index is out of range.
 *
 *  <GROUP opentype>
 */
TsOtTable(TsOtFeatureRecord) *
TsOtFeatureList_getRecord(TsOtTableRef(TsOtFeatureList), TsUInt16);

struct TsOtLookup_;

/******************************************************************************
 *
 *  Summary:
 *      Represents the OT layout lookup table.
 *
 *  Description:
 *      As described by OpenType layout specification.
 *
 *  <GROUP opentype>
 *
 */
TsOtTypedef(TsOtLookup);

/******************************************************************************
 *
 *  Summary:
 *      Enumerator values of lookup flags as defined by OT lookup table.
 *
 *  Description:
 *      As described by OpenType layout specification.
 *
 *  <GROUP opentype>
 *
 */
enum TsOtLookupFlag
{
    TsOtLF_RIGHTTOLEFT        = 0x0001,
    TsOtLF_IGNOREBASEGLYPHS   = 0x0002,
    TsOtLF_IGNORELIGATURES    = 0x0004,
    TsOtLF_IGNOREMARKS        = 0x0008,
    TsOtLF_IGNOREGLYPHMASK    = 0x000E,
    TsOtLF_RESERVED           = 0x00F0,
    TsOtLF_MARKATTACHMENTTYPE = 0xFF00
};

/******************************************************************************
 *
 *  Number of bits to shift lookup flag value to the right to get single byte
 *  value of specified mark attachment type.
 *
 *  <GROUP opentype>
 *
 */
#define TsOtLF_MARKATTACHMENTSHIFT 8

/******************************************************************************
 *
 *  Return lookup flags defined by TsOtLookup object.
 *
 *  Parameters:
 *      TsOtLookup *        - [in] this
 *
 *  Return value:
 *      TsUInt16 value of defined flags.
 *
 *  <GROUP opentype>
 */
TsUInt16
TsOtLookup_flags(TS_CONST TsOtTableRef(TsOtLookup));

/******************************************************************************
 *
 *  Return lookup type defined by TsOtLookup object.
 *
 *  Parameters:
 *      TsOtLookup *        - [in] this
 *
 *  Return value:
 *      TsUInt16 value of defined flags.
 *
 *  <GROUP opentype>
 */
TsUInt16
TsOtLookup_type(TS_CONST TsOtTableRef(TsOtLookup));

struct TsOtLookupList_
{
    TsUInt16 lookupCount;
    TsOtOffsetP(TsOtLookup) lookup;
};

/******************************************************************************
 *
 *  Summary:
 *      Represents the OT layout lookup list table.
 *
 *  Description:
 *      As described by OpenType layout specification.
 *
 *  <GROUP opentype>
 *
 */
TsOtTypedef(TsOtLookupList);

/******************************************************************************
 *
 *  Enumeration type for return value from lookup subtable apply functions.
 *  Values indicate that a glyph ID either was located within the coverage
 *  table defined by the lookup subtable (whether or not an actual
 *  substitution or positioning was completed), or their was no match of the
 *  glyph ID within the lookup subtable's coverage table.
 *
 *  <GROUP opentype>
 */
typedef enum
{
    TsOtSTR_LOCATED,
    TsOtSTR_NOMATCH
} TsOtSubTableResult;

typedef TsOtSubTableResult (*TsOtApplyFunc)(void *, TsOtWordBlockIter *, TsOtTable(TsOtLookupList) *);

#ifdef TS_OT_DUMP
typedef void (*TsOtDumpFunc)(void *);
#endif

/******************************************************************************
 *
 *  Summary:
 *      Subtable description providing object size and related methods.
 *
 *  Description:
 *      A subtable description object used to define the object size and
 *      set of declared methods related to a specific lookup subtable type
 *      defined by the GSUB and GPOS layout table specifications.
 *
 *      This contains:
 *          the lookup subtable object size
 *          a pointer to an initialization function for the object
 *          a pointer to a function to apply the lookup to a TsWordBlock
 *          possibly, a pointer to a dump/print function for the lookup object
 *          a pointer to a function that cleans up the object when done
 *
 *      Each function takes as a first argument, this, a pointer to the object.
 *      The initialization function takes a second and third argument, both
 *          TsUInt8 pointers, the second a pointer into the buffer where
 *          the parent object begins, and the third a pointer to the raw OT
 *          lookup subtable data buffer.
 *      The initialization function returns a TsUInt8 pointer to the raw OT
 *          data immediately following the lookup subtable data buffer.
 *      The apply function takes a TsOtWordBlockIter pointer as a second
 *          argument, and the current GSUB or GPOS TsOtLookupList table
 *          pointer.
 *      The apply function returns a TsOtSubTableResult enumeration value.
 *      Both the possible dump function and the done function take only the
 *          "this" pointer and have void return values.
 *
 *  <GROUP opentype>
 *
 */
typedef struct
{
#ifdef OT_MALLOC_TABLE_MODEL
    TsSize classSize;
#endif
    TsOtInitFunc initFunc;
    TsOtApplyFunc applyFunc;
#ifdef TS_OT_DUMP
    TsOtDumpFunc dumpFunc;
#endif /* TS_OT_DUMP */
#ifdef OT_MALLOC_TABLE_MODEL
    TsOtDoneFunc doneFunc;
#endif
} TsOtSubTableDesc;

#ifdef TS_OT_DUMP

/******************************************************************************
 *
 *  Macro to forward declare proper methods for TsOtSubTableDesc object.
 *  This form does contain a dump function.
 *
 *  Parameters:
 *      theClass            - [in] the class/object name of the subtable
 *
 *  <GROUP opentype>
 */
#ifdef OT_MALLOC_TABLE_MODEL
#define TsOtSubTableDescDecl(theClass)                                      \
    static TsUInt8 *theClass ## _init(theClass *, TsUInt8 *, TsUInt8 *);    \
    static TsOtSubTableResult theClass ## _apply(theClass *, TsOtWordBlockIter *, TsOtLookupList *); \
    static void theClass ## _dump(theClass *);                            \
    static void theClass ## _done(theClass *)
#else
#define TsOtSubTableDescDecl(theClass)                                      \
    static TsUInt8 *theClass ## _init(theClass *, TsUInt8 *, TsUInt8 *);    \
    static TsOtSubTableResult theClass ## _apply(TsByte *, TsOtWordBlockIter *, TsOtTable(TsOtLookupList) *); \
    static void theClass ## _dump(TsByte *)
#endif

/******************************************************************************
 *
 *  Macro to initialize a static TsOtSubTableDesc object.
 *  This form does contain a dump function.
 *
 *  Parameters:
 *      theClass            - [in] the class/object name of the subtable
 *
 *  <GROUP opentype>
 */
#ifdef OT_MALLOC_TABLE_MODEL

#define TsOtSubTableDescInit(p,theClass) \
        p->classSize=sizeof(theClass); \
        p->initFunc=(TsOtInitFunc)theClass ## _init; \
        p->applyFunc=(TsOtApplyFunc)theClass ## _apply; \
        p->dumpFunc=(TsOtDumpFunc)theClass ## _dump; \
        p->doneFunc=(TsOtDoneFunc)theClass ## _done;

#define TsOtSubTableDescInitNull(p) \
        p->classSize=0; \
        p->initFunc=NULL; \
        p->applyFunc=NULL; \
        p->dumpFunc=NULL; \
        p->doneFunc=NULL;

#else /* OT_MALLOC_TABLE_MODEL */

#define TsOtSubTableDescInit(p,theClass) \
        p->initFunc=(TsOtInitFunc)theClass ## _init; \
        p->applyFunc=(TsOtApplyFunc)theClass ## _apply; \
        p->dumpFunc=(TsOtDumpFunc)theClass ## _dump;

#define TsOtSubTableDescInitNull(p) \
        p->initFunc=NULL; \
        p->applyFunc=NULL; \
        p->dumpFunc=NULL;

#endif /* OT_MALLOC_TABLE_MODEL */

#else /* TS_OT_DUMP */

/******************************************************************************
 *
 *  Macro to forward declare proper methods for TsOtSubTableDesc object.
 *  This form does not contain a dump function.
 *
 *  Parameters:
 *      theClass            - [in] the class/object name of the subtable
 *
 *  <GROUP opentype>
 */
#ifdef OT_MALLOC_TABLE_MODEL
#define TsOtSubTableDescDecl(theClass)                                      \
    static TsUInt8 *theClass ## _init(theClass *, TsUInt8 *, TsUInt8 *);    \
    static TsOtSubTableResult theClass ## _apply(theClass *, TsOtWordBlockIter *, TsOtLookupList *); \
    static void theClass ## _done(theClass *)
#else
#define TsOtSubTableDescDecl(theClass)                                      \
    static TsUInt8 *theClass ## _init(theClass *, TsUInt8 *, TsUInt8 *);    \
    static TsOtSubTableResult theClass ## _apply(TsByte *, TsOtWordBlockIter *, TsOtTable(TsOtLookupList) *)
#endif

/******************************************************************************
 *
 *  Macro to initialize a static TsOtSubTableDesc object.
 *  This form does not contain a dump function.
 *
 *  Parameters:
 *      theClass            - [in] the class/object name of the subtable
 *
 *  <GROUP opentype>
 */
#ifdef OT_MALLOC_TABLE_MODEL

#define TsOtSubTableDescInit(p,theClass) \
        p->classSize=sizeof(theClass); \
        p->initFunc=(TsOtInitFunc)theClass ## _init; \
        p->applyFunc=(TsOtApplyFunc)theClass ## _apply; \
        p->doneFunc=(TsOtDoneFunc)theClass ## _done;

#define TsOtSubTableDescInitNull(p) \
        p->classSize=0; \
        p->initFunc=NULL; \
        p->applyFunc=NULL; \
        p->doneFunc=NULL;

#else /* OT_MALLOC_TABLE_MODEL */

#define TsOtSubTableDescInit(p,theClass) \
        p->initFunc=(TsOtInitFunc)theClass ## _init; \
        p->applyFunc=(TsOtApplyFunc)theClass ## _apply;

#define TsOtSubTableDescInitNull(p) \
        p->initFunc=NULL; \
        p->applyFunc=NULL;

#endif /* OT_MALLOC_TABLE_MODEL */

#endif /* TS_OT_DUMP */

/******************************************************************************
 *
 *  Summary:
 *      Map or ordered array of TsOtSubTableDesc objects.
 *
 *  Description:
 *      An ordered array of subtable description (TsOtSubTableDesc) objects
 *      used to define the set of declared methods used for each lookup type
 *      supported by each of the GSUB and GPOS layout tables.
 *
 *  <GROUP opentype>
 *
 */
typedef TsOtSubTableDesc TsOtSubTableDescMap[];

/******************************************************************************
 *
 *  Applies the lookup rules to Glyph IDs as passed in via the
 *  TsOtWordBlockIter pointer argument.  May alter the TsWordBlock that
 *  the iterator references and/or its associated length, depending on
 *  substitutions to be applied, etc.  The X and Y positions may also be
 *  set from lookups of GPOS features.
 *
 *  Parameters:
 *      TsOtLookup *        - [in] this
 *      TsOtWordBlockIter * - [in/out] iterator of TsWordBlock glyph ID array
 *      TsOtLookupList *    - [in] current GSUB or GPOS TsOtLookupList table
 *
 *  Return value:
 *      TsResult value appropriately, zero (0) on success.  TsWordBlock
 *      referenced by passed in iterator may be altered such that there are
 *      new glyph IDs and/or X and/or Y positions for each glyph.
 *
 *  <GROUP opentype>
 */
TsResult
TsOtLookup_apply(TsOtTableRef(TsOtLookup), TsOtWordBlockIter *, TsOtTable(TsOtLookupList) * TsOtOptArg(TS_CONST TsOtSubTableDescMap m));

/******************************************************************************
 *
 *  Creates a new TsOtLookupList object.
 *
 *  Parameters:
 *      TsUInt8 *           - [in] pointer to buffer of raw OT table data.
 *
 *  Return value:
 *      TsOtLookupList * or NULL if error.
 *
 *  <GROUP opentype>
 */
#ifdef OT_MALLOC_TABLE_MODEL
TsOtLookupList *
TsOtLookupList_new(TsUInt8 *, TS_CONST TsOtSubTableDescMap);
#endif

TsUInt8 *
TsOtLookupList_init(TsOtLookupList *h, TsUInt8 *begin, TsUInt8 *b,
                    TS_CONST TsOtSubTableDescMap m);

/******************************************************************************
 *
 *  Delete/free all memory used by object, and free object itself.
 *
 *  Parameters:
 *      TsOtLookupList *    - [in] this
 *
 *  Return value:
 *      void
 *
 *  <GROUP opentype>
 */
#ifdef OT_MALLOC_TABLE_MODEL
void
TsOtLookupList_done(TsOtLookupList *h);

void
TsOtLookupList_delete(TsOtLookupList *);
#endif

/******************************************************************************
 *
 *  Return lookup object from lookup list at given array index.
 *
 *  Parameters:
 *      TsOtLookupList *    - [in] this
 *      TsUInt16            - [in] index of lookup in lookup list
 *
 *  Return value:
 *      TsOtLookup * object pointer of indexed lookup.  Will return NULL
 *      if provided index is out of range.
 *
 *  <GROUP opentype>
 */
TsOtTable(TsOtLookup) *
TsOtLookupList_get(TsOtTableRef(TsOtLookupList), TsUInt16);

struct TsOtDeviceTable_
{
    TsUInt16 startSize;
    TsUInt16 endSize;
    TsUInt16 deltaFormat;
    TsOtArrayOf(TsUInt16) deltaValue;
};

/******************************************************************************
 *
 *  Summary:
 *      Represents the OT layout device table.
 *
 *  Description:
 *      As described by OpenType layout specification.
 *
 *  <GROUP opentype>
 *
 */
TsOtTypedef(TsOtDeviceTable);

/******************************************************************************
 *
 *  Creates a new TsOtDeviceTable object.
 *
 *  Parameters:
 *      TsUInt8 *           - [in] pointer to buffer of raw OT table data.
 *
 *  Return value:
 *      TsOtDeviceTable * or NULL if error.
 *
 *  <GROUP opentype>
 */
#ifdef OT_MALLOC_TABLE_MODEL
TsOtDeviceTable *
TsOtDeviceTable_new(TsUInt8 *);
#endif

TsUInt8 *
TsOtDeviceTable_init(TsOtDeviceTable *h, TsUInt8 *begin, TsUInt8 *b);

#ifdef OT_MALLOC_TABLE_MODEL
void
TsOtDeviceTable_done(TsOtDeviceTable *h);

void
TsOtDeviceTable_delete(TsOtDeviceTable *);
#endif

/******************************************************************************
 *
 *  Return adjustment specified for given pixels per em parameter.
 *
 *  Parameters:
 *      TsOtDeviceTable *   - [in] this
 *      TsUInt16            - [in] pixels per em of current font rendering
 *
 *  Return value:
 *      TsInt16 integral value of pixels of adjustment necessary.
 *
 *  <GROUP opentype>
 */
TsInt16
TsOtDeviceTable_get(TsOtTableRef(TsOtDeviceTable), TsUInt16);

#ifdef TS_OT_DUMP

/******************************************************************************
 *
 *  Dump/print all information known to object.
 *
 *  Parameters:
 *      TsOtScriptList *        - [in] this
 *
 *  Return value:
 *      void
 *
 *  <GROUP opentype>
 */
void
TsOtScriptList_dump(TsOtTableRef(TsOtScriptList));

/******************************************************************************
 *
 *  Dump/print all information known to object.
 *
 *  Parameters:
 *      TsOtFeatureList *        - [in] this
 *
 *  Return value:
 *      void
 *
 *  <GROUP opentype>
 */
void
TsOtFeatureList_dump(TsOtTableRef(TsOtFeatureList));

/******************************************************************************
 *
 *  Dump/print all information known to object.
 *
 *  Parameters:
 *      TsOtLookupList *        - [in] this
 *
 *  Return value:
 *      void
 *
 *  <GROUP opentype>
 */
void
TsOtLookupList_dump(TsOtTableRef(TsOtLookupList)
                    TsOtOptArg(TS_CONST TsOtSubTableDescMap m));

/******************************************************************************
 *
 *  Dump/print all information known to object.
 *
 *  Parameters:
 *      TsOtDeviceTable *        - [in] this
 *
 *  Return value:
 *      void
 *
 *  <GROUP opentype>
 */
void
TsOtDeviceTable_dump(TsOtTableRef(TsOtDeviceTable));

#endif /* TS_OT_DUMP */

#ifdef TS_OT_DEBUG

void
print_tabs(TsUInt16 count);

#endif /* TS_OT_DEBUG */

TS_END_HEADER

#endif /* OTCOMMON_H */

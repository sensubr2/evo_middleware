/*****************************************************************************
 *
 *  tsfallbacklist.h - Interface to font fallback list class.
 *
 *  Copyright (C) 2013 Monotype Imaging Inc. All rights reserved.
 *
 *  Confidential Information of Monotype Imaging Inc.
 *
 ****************************************************************************/

#ifndef TSFALLBACKLIST_H
#define TSFALLBACKLIST_H

#include "tsmem.h"
#include "tsdynarr.h"
#include "tsfont.h"

TS_BEGIN_HEADER

struct TsFallbackList_;

/******************************************************************************
 *
 *  The font fallback list object.
 *
 *  Description:
 *      This class manages a list of TsFallbackList objects.
 *
 *  <GROUP fontfallbacklist>
 */
typedef struct TsFallbackList_ TsFallbackList;

/*****************************************************************************
 *
 *  Structure for passing TsFallbackList message data.
 *
 *  <GROUP fontfallbacklist>
 */
typedef struct TsFallbackMessageData_
{
    TsIndex index;      /* index of change */
    TsLength length;    /* new length of font fallback list.*/
} TsFallbackMessageData;


/******************************************************************************
 *
 *  Creates and initializes a new TsFallbackList object.
 *
 *  Parameters:
 *      memMgr  - [in] pointer to a memory manager object or NULL
 *
 *  Return value:
 *      Pointer to new font fallback list object or NULL if error.
 *
 *  <GROUP fontfallbacklist>
 */
TS_EXPORT(TsFallbackList *)
TsFallbackList_new(TsMemMgr *memMgr);


/******************************************************************************
 *
 *  Deletes a TsFallbackList object.
 *
 *  Parameters:
 *      fallbackList          - [in] this
 *
 *  Return value:
 *      void
 *
 *  <GROUP fontfallbacklist>
 */
TS_EXPORT(void)
TsFallbackList_delete(TsFallbackList *fallbackList);


/*****************************************************************************
 *
 *  Increments the reference counter of the TsFallbackList object and
 *  returns the pointer to the same object.
 *
 *  Description:
 *      This function ensures proper reference counting so that the copy
 *      can be safely assigned.  Each call to this function must be matched
 *      with a subsequent call to TsFallbackList_releaseHandle.
 *
 *  Parameters:
 *      fallbackList          - [in] this
 *
 *  Return value:
 *      Pointer to font fallback list object.
 *
 *  <GROUP fontfallbacklist>
 */
TS_EXPORT(TsFallbackList *)
TsFallbackList_copyHandle(TsFallbackList *fallbackList);


/*****************************************************************************
 *
 *  Decrements the reference counter of the TsFallbackList object.
 *
 *  Description:
 *      This function reverses the action of TsFallbackList_copyHandle.
 *
 *  Parameters:
 *      fallbackList          - [in] this
 *
 *  Return value:
 *      void
 *
 *  <GROUP fontfallbacklist>
 */
TS_EXPORT(void)
TsFallbackList_releaseHandle(TsFallbackList *fallbackList);


/*****************************************************************************
 *
 *  Register an observer with the fallback list object.
 *
 *  Parameters:
 *      fallbackList         - [in] this
 *      observer        - [in] pointer to object that is observing the 
 *                             fallback list
 *      callback        - [in] callback function that is called when there is
 *                             a change in the fallback list
 *
 *  Return value:
 *      TsResult        - TS_OK if the function completes successfully;
 *                        TS_ERR_ARGUMENT_IS_NULL_PTR if a NULL pointer is
 *                        passed in.
 *
 *  <GROUP fontfallbacklist>
 */
TS_EXPORT(TsResult)
TsFallbackList_registerObserver(TsFallbackList * fallbackList, void *observer, TsEventCallback callback);


/*****************************************************************************
 *
 *  Unregister an observer with the fallback list object.
 *
 *  Parameters:
 *      fallbackList         - [in] this
 *      observer        - [in] pointer to object that is observing the 
 *                             fallback list
 *
 *  Return value:
 *      TsResult        - TS_OK if the function completes successfully;
 *                        TS_ERR_ARGUMENT_IS_NULL_PTR if a NULL pointer is
 *                        passed in;
 *                        TS_ERR_ARGUMENT_OUT_OF_RANGE if matching observer
 *                        is not found.
 *
 *  <GROUP fontfallbacklist>
 */
TS_EXPORT(TsResult)
TsFallbackList_unregisterObserver(TsFallbackList * fallbackList, TS_CONST void *observer);


/*****************************************************************************
 *
 *  Adds the font at given index to font fallback list.
 *
 *  Parameters:
 *      fallbackList          - [in] this
 *      index            - [in] index at which to set the font in fallback list
 *      font             - [in] font to set in fallback list
 *
 *  Return value:
 *      TsResult         - TS_OK if the function completes successfully;
 *                         TS_ERR_ARGUMENT_IS_NULL_PTR if a NULL pointer is
 *                         passed in;
 *                         TS_ERR_FALLBACKLIST_DUPLICATE_FONT if the font passed is
 *                         already in the font list;
 *                         TS_ERR_ARGUMENT_OUT_OF_RANGE if index passed is greater
 *                         than the total number of fonts in the list;
 *  <GROUP fontfallbacklist>
 */
TS_EXPORT(TsResult)
TsFallbackList_addFont(TsFallbackList *fallbackList, TsInt32 index, TsFont *value);


/*****************************************************************************
 *
 *  Get a pointer to a TsFont object at given index from the fallback font list.
 *
 *  Parameters:
 *      fallbackList     - [in] this
 *       index       - [in] index at which to get the font from fallback list
 *
 *  Return value:
 *      Pointer to TsFont object or NULL if error.
 *
 *  Notes:
 *      This function increments the reference count on the returned TsFont
 *      object; so TsFont_releaseHandle must be called once you are
 *      done using it.
 *
 *  <GROUP fontfallbacklist>
 */
TS_EXPORT(TsFont*) 
TsFallbackList_getFont(TS_CONST TsFallbackList *fallbackList, TsInt32 index);


/******************************************************************************
 *
 *  Removes pointer to TsFont at given index from the fallback font list.
 *
 *  Parameters:
 *      fallbackList     - [in] this
 *       index       - [in] index of the font to be removed from fallback list
 *
 *  Return value:
 *      TsResult         - TS_OK if the function completes successfully;
 *                         TS_ERR_ARGUMENT_IS_NULL_PTR if a NULL pointer is
 *                         passed in;
 *                         TS_ERR_FALLBACKLIST_FONT_NOT_FOUND if font not found at
 *                         specified index.
 *
 *  Notes:
 *       Calls TsFont_releaseHandle on removed font.
 *
 *  <GROUP fontfallbacklist>
 */
TS_EXPORT(TsResult)
TsFallbackList_removeFont(TsFallbackList *fallbackList, TsInt32 index);


/******************************************************************************
 *
 *  Removes all TsFont pointers from the fallback list.
 *
 *  Description:
 *      Remove all of the fonts in the fallback list.
 *      Calls TsFont_releaseHandle on each font.
 *
 *  Parameters:
 *      fallbackList          - [in] this
 *
 *  Return value:
 *      TsResult         - TS_OK if the function completes successfully;
 *                         TS_ERR_ARGUMENT_IS_NULL_PTR if a NULL pointer is
 *                         passed in.
 *
 *  <GROUP fontfallbacklist>
 */
TS_EXPORT(TsResult)
TsFallbackList_removeAll(TsFallbackList *fallbackList);


/******************************************************************************
 *
 * Gets the number of fonts in the fallback list.
 *
 *  Parameters:
 *      fallbackList          - [in] this
 *
 *  Return value:
 *      TsInt32
 *
 *  <GROUP fontfallbacklist>
 */
TS_EXPORT(TsInt32)
TsFallbackList_getCount(TS_CONST TsFallbackList *fallbackList);


/******************************************************************************
 *
 * Finds an appropriate font for the given character and its variant selector.
 *
 *  Parameters:
 *      fallbackList          - [in] this
 *      charID                - [in] character to be mapped
 *      varSelector           - [in] variant selector
 *      language              - [in] language for which character is to be mapped (only for use with CFR fonts)
 *      glyphID               - [out] glyphID for the character from returned font.
 *
 *  Return value:
 *      TsFont *      Appropriate font for the given character.
 *
 *  <GROUP fontfallbacklist>
 */
TS_EXPORT(TsFont*)
TsFallbackList_mapCharVariant(TS_CONST TsFallbackList *fallbackList, TsInt32 charID, TsInt32 varSelector, TsTag language, TsInt32 *glyphID);


/******************************************************************************
 *
 * Finds an appropriate font for the given character.
 *
 *  Parameters:
 *      fallbackList          - [in] this
 *      charID                - [in] character to be mapped 
 *      language              - [in] language for which character is to be mapped (only for use with CFR fonts)
 *      glyphID               - [out] glyphID for the character from returned font.
 *
 *  Return value:
 *      TsFont *      Appropriate font for the given character.
 *
 *  <GROUP fontfallbacklist>
 */
TS_EXPORT(TsFont*)
TsFallbackList_mapChar(TS_CONST TsFallbackList *fallbackList, TsInt32 charID, TsTag language, TsInt32 *glyphID);


/******************************************************************************
 *
 * Finds an appropriate font for given characters from the fallback list. This 
 * will look for a font in which maximum number of characters are present.
 *
 *  Parameters:
 *      fallbackList          - [in] this
 *      charIDs               - [in] Array of characters to be mapped.
 *      language              - [in] language for which characters are to be mapped (only for use with CFR fonts)
 *      numChars              - [in] Number of characters to be mapped.
 *      glyphIDs              - [out] Array of glyphIDs for given characters.
 *      maxNumMatched         - [out] Maximum Number of characters mapped using fallback list
 *
 *  Return value:
 *      TsFont *      Appropriate font for the given characters.
 *
 *  Notes:
 *      The memory for glyphIDs array should be allocated prior passing it in this API. The glyphIDs array
 *      length should be equal to numChars.
 *
 *  <GROUP fontfallbacklist>
 */
TS_EXPORT(TsFont*)
TsFallbackList_mapChars(TS_CONST TsFallbackList *fallbackList, TsInt32 *charIDs, TsTag language, TsInt32 numChars, TsInt32 *glyphIDs, TsInt32 *maxNumMatched);

TS_END_HEADER

#endif /* TSFALLBACKLIST_H */

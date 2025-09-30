//
// Copyright (c) 2014 Conviva. All rights reserved.
// CCL - Conviva Client Library
//

#ifndef CCLDICT_H
#define CCLDICT_H

#include <stdint.h>

#include "ccl_dictionary.h"

/// Cast void pointer to integer
#define CCL_POINTER_TO_NUMBER(s) (int32_t)(*(int32_t*)(s))

/// Cast integer to void pointer
#define CCL_NUMBER_TO_POINTER(s) ((void*)(intptr_t)(s))

#define NUMBER_ARRAY_TERMINATOR    (int) -2147483647 /* minimum of 32-bit integer */

/// Different types of values supported by the dictionary
typedef enum {

    /// NULL
    CCL_DICT_TYPE_NULL       = 0,

    /// string of char, 8bit
    CCL_DICT_TYPE_STRING     = 1<<0,

    /// integer, 32bit
    CCL_DICT_TYPE_NUMBER     = 1<<1,

    /// floating point, 32bit
    CCL_DICT_TYPE_REAL       = 1<<2,

    /// true for 1, false for 0
    CCL_DICT_TYPE_BOOL       = 1<<3,

    /// any object
    CCL_DICT_TYPE_OBJECT     = 1<<4,

    /// dictionary itself
    CCL_DICT_TYPE_DICTIONARY = 1<<5,

    /// array of above
    CCL_DICT_TYPE_ARRAY      = 1<<6

} ccl_dict_type_t;

/// @brief Key-value pair dictionary entry
typedef struct {

    /// Key of the key-value pair
    char       *key;

    /// Value of the key-value pair
    void       *value;

    /// Type of the key-value pair
    int         type;

} ccl_entry_t;

/// @brief Returns a list of cclPair with the size of the list.
/// The returned list must be freed.
extern ccl_entry_t **ccl_dictionary_entries(ccl_dictionary_t *dictionary, int *size);

extern ccl_dictionary_t *ccl_dictionary_from_json(const char *json);

extern char *ccl_dictionary_to_json(ccl_dictionary_t *dic);

extern int ccl_dictionary_size(ccl_dictionary_t *table);

extern void ccl_dictionary_remove(ccl_dictionary_t *dictionary, const char *key);

extern ccl_dictionary_t *ccl_dictionary_duplicate(ccl_dictionary_t *dictionary);

extern int ccl_dictionary_tput(ccl_dictionary_t *dictionary, const char* key, void *value, int type);

extern void *ccl_dictionary_tget(ccl_dictionary_t *dictionary, const char* key);

/**
 * Merge two dictionary to new one.
 * - Overwrite newDict's value to old Dictionary if different.
 * - Add newDict's key,pair (element) not available in oldDict.
 * - "merged", output variable indicates the return dictinary instance has change or update with compare to "oldDict".
 * - Return new merged Dictionary instance, should be freed by caller.
 */
extern ccl_dictionary_t *ccl_dictionary_merge(ccl_dictionary_t *oldDict, ccl_dictionary_t *newDict, int *merged);

extern ccl_dictionary_t *ccl_dictionary_merge_ext(ccl_dictionary_t *oldDict, ccl_dictionary_t *newDict,
                                                  ccl_dictionary_t *oldDelta, ccl_dictionary_t *newDelta, int *merged);

#endif /* CCLDICT_H */

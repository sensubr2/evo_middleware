//
// Copyright (c) 2014 Conviva. All rights reserved.
// CCL - Conviva Client Library
//

/// @file ccl_dictionary.h
/// @author Ali Lakhia <lakhia@conviva.com>
/// @author Alban Nicolas <anicolas@conviva.com>
/// @date July 2014

/// @defgroup ccl_dictionary ccl_dictionary
/// @{
/// @brief Implementation of a string-to-string dictionary.

#ifndef CCLDICTIONARY_H
#define CCLDICTIONARY_H

typedef struct ccl_dictionary ccl_dictionary_t;

/// @brief Creates a new ccl_dictionary_t.
/// @return A ccl_dictionary_t, or NULL on failure.
extern ccl_dictionary_t *ccl_dictionary_create (void);

/// @brief Destroys an existing ccl_dictionary_t.
/// @param dictionary ccl_dictionary_t to destroy.
extern void ccl_dictionary_destroy (ccl_dictionary_t *dictionary);

/// @brief Adds a key/value pair to an existing ccl_dictionary_t.
/// @param dictionary ccl_dictionary_t to add a new key/value pair to.
/// @param key Key of the new pair.
/// @param value String value of the new pair.
/// @return CCL_SUCCESS or CCL_ERROR
extern int ccl_dictionary_put (ccl_dictionary_t *dictionary, const char* key, const char *value);

/// @brief Gets the value for a specific key within an existing ccl_dictionary_t.
/// @param dictionary ccl_dictionary_t to fetch the value from.
/// @param key Key for the pair.
/// @return The string value for the key. NULL if not found.
/// @warning Returned strings must not be freed by the caller.
extern const char *ccl_dictionary_get (ccl_dictionary_t *dictionary, const char* key);

#endif /* CCLDICTIONARY_H */

/// @}

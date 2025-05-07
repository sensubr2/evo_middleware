/*
Copyright (c) NDS Limited 2006

P R O P R I E T A R Y & C O N F I D E N T I A L

The copyright of this code and related documentation together with
any other associated intellectual property rights are vested in
NDS Limited and may not be used except in accordance with the terms
of the licence that you have entered into with NDS Limited.
Use of this material without an express licence from NDS Limited
shall be an infringement of copyright and any other intellectual
property rights that may be incorporated with this material.
*/
#ifndef SYSTEMLANG_H_
#define SYSTEMLANG_H_

#include <stdint.h>
#include <stdbool.h>

#include "system_common.h"

#ifdef __cplusplus
extern "C" {
#endif

/**
 * @if STANDALONE_ICD
 * @mainpage SYSTEMLANG ICD Main Page
 *
 * @par System Infrastructure Components
 * @par
 * The SYSTEMLANG library is used to manipulate ISO 639-2 language codes to a
 * simple numbers.
 *
 * - @ref SYSTEMLANG
 * @endif
 */

/******************************************************************************/

/******************************************************************************/

/**
 * @defgroup SYSTEMLANG SYSTEMLANG
 *
 * The SYSTEMLANG library is used to manipulate ISO 639-2 language codes as
 * simple numbers.  This simplifies the comparision and storage of the codes.
 *
 * @{
 */

/** @brief Minimum size of buffer into which the function SYSTEMLANG_name()
           writes the language name as a string.

    @note The use of this constant is deprecated
*/
#define SYSTEMLANG_MIN_STRING_BUFFER_SIZE       (20)

/** @brief Minimum size of buffer into which the function SYSTEMLANG_Serialize()
           writes the language value. */
#define SYSTEMLANG_MIN_SERIALIZE_BUFFER_SIZE    (2)

/** @brief Size of byte representation of SYSTEMLANG_ISO639. */
#define SYSTEMLANG_BYTES_IN_ISO639_CODE         (3u)

/* Structure definitions */

/** @brief Stores a language definition as a 3-character language code.
*/
typedef uint16_t SYSTEMLANG_ISO639;

/** @brief Structure to hold character representation of #SYSTEMLANG_ISO639 numbers.
*/
typedef struct systemlang_iso639_code
{
    uint8_t code[SYSTEMLANG_BYTES_IN_ISO639_CODE];        
    /*!< @brief Three bytes to represent the ISO 639 characters. Array Size: #SYSTEMLANG_BYTES_IN_ISO639_CODE */
}SYSTEMLANG_ISO639_CODE;

/* Produces a language constant from the three characters of the ISO639-2 code */
/* Example: SYSTEMLANG_TO_NUMBER('e', 'n', 'g') for English */
#define SYSTEMLANG_TO_NUMBER(x, y, z) (((uint16_t)x - (uint16_t)'a') + \
                                        (uint16_t)((uint16_t)(((uint16_t)y - (uint16_t)'a')) << 5) + \
                                        (uint16_t)((uint16_t)(((uint16_t)z - (uint16_t)'a')) << 10))

/** Indicates "No language" */
#define SYSTEMLANG_NONE                         (0xFFFEu)
/** Indicates "Any language" */
#define SYSTEMLANG_ANY                          (0xFFFFu)

/* Forward declaration of the different languages */
/* Keep the following lists in alphabetical order */
extern const SYSTEMLANG_ISO639 SYSTEMLANG_ISO639_any;           /**< @note The use of this constant is deprecated */
extern const SYSTEMLANG_ISO639 SYSTEMLANG_ISO639_none;          /**< @note The use of this constant is deprecated */

extern const SYSTEMLANG_ISO639 SYSTEMLANG_ISO639_english;       /**< @note The use of this constant is deprecated */
extern const SYSTEMLANG_ISO639 SYSTEMLANG_ISO639_french;        /**< @note The use of this constant is deprecated */
extern const SYSTEMLANG_ISO639 SYSTEMLANG_ISO639_german;        /**< @note The use of this constant is deprecated */
extern const SYSTEMLANG_ISO639 SYSTEMLANG_ISO639_hebrew;        /**< @note The use of this constant is deprecated */
extern const SYSTEMLANG_ISO639 SYSTEMLANG_ISO639_korean;        /**< @note The use of this constant is deprecated */
extern const SYSTEMLANG_ISO639 SYSTEMLANG_ISO639_portuguese;    /**< @note The use of this constant is deprecated */
extern const SYSTEMLANG_ISO639 SYSTEMLANG_ISO639_russian;       /**< @note The use of this constant is deprecated */
extern const SYSTEMLANG_ISO639 SYSTEMLANG_ISO639_spanish;       /**< @note The use of this constant is deprecated */

/** @brief Set the language to pick up any language */
#define SYSTEMLANG_ISO639_ANY           (&SYSTEMLANG_ISO639_any)        /**< @note The use of this constant is deprecated */
/** @brief Set the language so no language will be found */
#define SYSTEMLANG_ISO639_NONE          (&SYSTEMLANG_ISO639_none)       /**< @note The use of this constant is deprecated */
/** @brief Set the language to English */
#define SYSTEMLANG_ISO639_ENGLISH       (&SYSTEMLANG_ISO639_english)    /**< @note The use of this constant is deprecated */
/** @brief Set the language to French */
#define SYSTEMLANG_ISO639_FRENCH        (&SYSTEMLANG_ISO639_french)     /**< @note The use of this constant is deprecated */
/** @brief Set the language to German */
#define SYSTEMLANG_ISO639_GERMAN        (&SYSTEMLANG_ISO639_german)     /**< @note The use of this constant is deprecated */
/** @brief Set the language to Hebrew */
#define SYSTEMLANG_ISO639_HEBREW        (&SYSTEMLANG_ISO639_hebrew)     /**< @note The use of this constant is deprecated */
/** @brief Set the language to Korean */
#define SYSTEMLANG_ISO639_KOREAN        (&SYSTEMLANG_ISO639_korean)     /**< @note The use of this constant is deprecated */
/** @brief Set the language to Portuguese */
#define SYSTEMLANG_ISO639_PORTUGUESE    (&SYSTEMLANG_ISO639_portuguese) /**< @note The use of this constant is deprecated */
/** @brief Set the language to Russian */
#define SYSTEMLANG_ISO639_RUSSIAN       (&SYSTEMLANG_ISO639_russian)    /**< @note The use of this constant is deprecated */
/** @brief Set the language to Spanish */
#define SYSTEMLANG_ISO639_SPANISH       (&SYSTEMLANG_ISO639_spanish)    /**< @note The use of this constant is deprecated */

#define SYSTEMLANG_STATUS_OK                (SYSTEM_MAKE_COMPONENT_STATUS(SYSTEMLANG_COMP_ID, SYSTEMLANG_COMP_ID, SEVERITY_NONE,      0))   /**< @brief Status OK (No error). */
#define SYSTEMLANG_STATUS_INVALIDPARAM      (SYSTEM_MAKE_COMPONENT_STATUS(SYSTEMLANG_COMP_ID, SYSTEMLANG_COMP_ID, SEVERITY_SEVERE,    1))   /**< @brief Invalid parameter error. */

/* Method definitions */

/**
 @brief Set a SYSTEMLANG_ISO639 structure to a language.

 This method sets the language to one of the SYSTEMLANG_ISO639_xxx definitions.

 @param[in] src - The language to set - one of the SYSTEMLANG_ISO639_xxx definitions.
 @param[out] dest - The language structure to be set.

 @retval #SYSTEMLANG_STATUS_INVALIDPARAM if either of the pointers are NULL.
 @retval #SYSTEMLANG_STATUS_OK on success.

 @note This method is deprecated
*/
SYSTEM_STATUS SYSTEMLANG_Set(SYSTEMLANG_ISO639 *dest, const SYSTEMLANG_ISO639 *src);


/**
 @brief Tests if two languages match.

 This method compares two language structures.

 @param[in] language1 - Language structure to compare.
 @param[in] language2 - Language structure to compare.
 @param[out] result - If the two language structures are identical, returns true.
                      Otherwise returns false.
 @retval #SYSTEMLANG_STATUS_INVALIDPARAM if either of the pointers are NULL.
 @retval #SYSTEMLANG_STATUS_OK on success.

 @note This method is deprecated
 */
SYSTEM_STATUS SYSTEMLANG_Compare(const SYSTEMLANG_ISO639 *language1,
                                 const SYSTEMLANG_ISO639 *language2,
                                 bool *result);


/**
 @brief Stores the ISO 639-2 language in a buffer and returns the number of bytes written.

 This function writes the ISO639-2 language to a buffer. This data should be read out
 using the #SYSTEMLANG_DeSerialize() function. Byte order is automatically
 adjusted depending on the platform so that de-serialised data is correct, even
 if it was serialised on a different platform that uses a different byte order.<br>
 The buffer must be at least #SYSTEMLANG_MIN_SERIALIZE_BUFFER_SIZE bytes.

 @param[in] language - The ISO 639-2 language to be serialized.
 @param[out] buffer - A pointer to the buffer where the ISO 639-2 serialized
                     data will be written.
                     {SIZEPARAM(size) SIZECONST(SYSTEMLANG_MIN_SERIALIZE_BUFFER_SIZE)}
 @param[in,out] size - (in) The size of the buffer, (out) The number of bytes
                     that were written to the buffer.

 @retval #SYSTEMLANG_STATUS_INVALIDPARAM if either of the pointers are NULL.
 @retval #SYSTEMLANG_STATUS_OK on success.

 @note This method is deprecated
 */
SYSTEM_STATUS SYSTEMLANG_Serialize(const SYSTEMLANG_ISO639 *language,
                                   uint8_t *buffer,
                                   int *size);

/**
 @brief Reads the ISO 639-2 language from a buffer and returns the number of bytes read.

 This function reads the ISO 639-2 language from a buffer, that was previously written
 using the #SYSTEMLANG_Serialize() function. Byte order is automatically
 adjusted depending on the platform so that de-serialised data is correct, even
 if it was serialised on a different platform that uses a different byte order.

 @param[in] buffer - A pointer to the buffer where the system language will be read from.
 @param[out] language - The ISO639-2 system language read from the buffer.
                      {SIZEPARAM(size) SIZECONST(SYSTEMLANG_MIN_SERIALIZE_BUFFER_SIZE)}
 @param[in,out] size - The number of bytes that were read from the buffer.
 @retval #SYSTEMLANG_STATUS_INVALIDPARAM if either of the pointers are NULL.
 @retval #SYSTEMLANG_STATUS_OK on success.

 @note This method is deprecated
 */
SYSTEM_STATUS SYSTEMLANG_DeSerialize(uint8_t *buffer,
                                     SYSTEMLANG_ISO639 *language,
                                     int *size);


/* Debug functions */

/**
 @brief Return the name of the language code as a string.

 This method is for debugging purposes only. It will return the name of the
 language in English. <br>
 i.e. 'rus' will return a pointer to the string 'Russian'

 @param[in] language - The language structure you would like to know the name of.
 @param[out] name - Used to return a pointer to the resolved language string

 @return #SYSTEMLANG_STATUS_INVALIDPARAM if either of the pointers are NULL.
 @retval #SYSTEMLANG_STATUS_OK on success.

 @note This method is deprecated and shall set 'name' to an empty string.
 */
SYSTEM_STATUS SYSTEMLANG_DebugName(const SYSTEMLANG_ISO639 *language, char **name);

/**
 @brief gets the size of a serialized SYSTEMLANG_ISO639

 This method gets the serialized size of a SYSTEMLANG_ISO639 type.

 @param[in] language - The language to determine the serialized size of.
 @param[out] size - Pointer to a variable to hold the returned size

 @return #SYSTEMLANG_STATUS_INVALIDPARAM if either of the pointers are NULL.
 @retval #SYSTEMLANG_STATUS_OK on success.

 @note This method is deprecated
 */
SYSTEM_STATUS SYSTEMLANG_GetSerializedSize(const SYSTEMLANG_ISO639 *language, int *size);

/**
 @brief Convert a 3 byte array to a language code.

 This method converts the ISO639-2 3-byte representation to the internal integer
 representation.

 @param[in] iso639 - Address of a 3-byte array to be converted (case insensitive).
 @param[out] language - The converted value.

 @retval #SYSTEMLANG_STATUS_OK if langage code converted correctly
 @retval #SYSTEMLANG_STATUS_INVALIDPARAM if any of the input characters is not in the range 'a'-'z'.
 */
SYSTEM_STATUS SYSTEMLANG_MapIso639(const uint8_t *iso639, SYSTEMLANG_ISO639 *language);

/**
 @brief Convert a language code to a three character array.

 This method converts a SYSTEMLANG code to a three byte array representing a ISO639-2 3-byte code.

 The constants SYSTEMLANG_NONE and SYSTEMLANG_ANY will be converted to "   " and "***" respectively.

 @param[in] language - The value to convert.
 @param[out] iso639 - Address of a 3-byte array to store the converted value.

 @retval #SYSTEMLANG_STATUS_OK if language code converted correctly.
 @retval #SYSTEMLANG_STATUS_INVALIDPARAM if any of the input values were invalid.
*/
SYSTEM_STATUS SYSTEMLANG_GetIso639Code(SYSTEMLANG_ISO639 language, SYSTEMLANG_ISO639_CODE *iso639);

/* @} */

/******************************************************************************/

#ifdef __cplusplus
}
#endif

#endif /* SYSTEMLANG_H_ */



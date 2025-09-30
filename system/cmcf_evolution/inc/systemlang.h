/*****************************************************************************
* Copyright (c) 2010  : NDS
*
* P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
* The copyright of this code and related documentation together with
* any other associated intellectual property rights are vested in
* NDS Limited and may not be used except in accordance with the terms
* of the license that you have entered into with NDS Limited.
* Use of this material without an express license from NDS Limited
* shall be an infringement of copyright and any other intellectual
* property rights that may be incorporated with this material.
******************************************************************************
*
*  Project Name        : SystemString
*  Task/Module Name    : CMCF
*  File Name           : systemlang.h
*  Author              : Sairam G
*  Originated          : 19/11/2012
*
*  Description         : System lang interface functions & defines
*
******************************************************************************/

#ifndef SYSTEMLANG_H_
#define SYSTEMLANG_H_

#include <stdint.h>
#include <stdbool.h>

#include "system_common.h"

#ifdef __cplusplus
extern "C" {
#endif

/**
 * @defgroup SYSTEMLANG SYSTEMLANG
 *
 * The SYSTEMLANG library is used to manipulate ISO 639-2 language codes as
 * simple numbers.  This simplifies the comparision and storage of the codes.
 *
 * @{
 */

/******************************************************************************
###############################################################################
#                        Defines of SystemLng   .                             #
###############################################################################
******************************************************************************/

/*! \ingroup SystemLang_Defines
* @{
*/

/** @brief Size of byte representation of SYSTEMLANG_ISO639. */

#define SYSTEMLANG_BYTES_IN_ISO639_1_CODE	(2u)/*!< @brief Size of byte representation of SYSTEMLANG_ISO639_1. */

#define SYSTEMLANG_BYTES_IN_ISO639_CODE         (3U)

/* Produces a language constant from the three characters of the ISO639-2 code */
/* Example: SYSTEMLANG_TO_NUMBER('e', 'n', 'g') for English */
#define SYSTEMLANG_TO_NUMBER(x, y, z) (((uint16_t)x - (uint16_t)'a') + \
                                        (uint16_t)((uint16_t)(((uint16_t)y - (uint16_t)'a')) << 5) + \
                                        (uint16_t)((uint16_t)(((uint16_t)z - (uint16_t)'a')) << 10))

/** Indicates "No language" */
#define SYSTEMLANG_NONE                     (0xFFFEU)
/** Indicates "Any language" */
#define SYSTEMLANG_ANY                      (0xFFFFU)

#define SYSTEMLANG_STATUS_OK                (SYSTEM_MAKE_COMPONENT_STATUS(SYSTEMLANG_COMP_ID, SYSTEMLANG_COMP_ID, SEVERITY_NONE,      0))   /**< @brief Status OK (No error). */
#define SYSTEMLANG_STATUS_INVALIDPARAM      (SYSTEM_MAKE_COMPONENT_STATUS(SYSTEMLANG_COMP_ID, SYSTEMLANG_COMP_ID, SEVERITY_SEVERE,    1))   /**< @brief Invalid parameter error. */
#define SYSTEMLANG_STATUS_ERROR_NOT_FOUND   (SYSTEM_MAKE_COMPONENT_STATUS(SYSTEMLANG_COMP_ID, SYSTEMLANG_COMP_ID, SEVERITY_SEVERE,    2))   /**< @brief Invalid parameter error. */


/** @brief Minimum size of buffer into which the function SYSTEMLANG_Serialize()
           writes the language value. */
#define SYSTEMLANG_MIN_SERIALIZE_BUFFER_SIZE    (2)


/*! @} */

/******************************************************************************
###############################################################################
#                                   Typedefs.                                 #
###############################################################################
******************************************************************************/

/*! \ingroup SystemLang_typedefs
* @{
*/

/* Language Mapping Table */
typedef struct systemlang_multilingual_mapping_table
{
    char* lang1;
    char* lang2;
}SYSTEMLANG_MULTILINGUAL_MAPPING_TABLE;

typedef uint16_t SYSTEMLANG_ISO639;

/** @brief Structure to hold character representation of #SYSTEMLANG_ISO639 numbers.
*/
typedef struct systemlang_iso639_code
{
    uint8_t code[SYSTEMLANG_BYTES_IN_ISO639_CODE];
    /*!< @brief Three bytes to represent the ISO 639 characters. Array Size: #SYSTEMLANG_BYTES_IN_ISO639_CODE */
}SYSTEMLANG_ISO639_CODE;

/*!< @brief  Format to be selected to get the required character array representation.*/

typedef enum systemlang_alpha_format
{
    SYSTEMLANG_ALPHA_FORMAT_UNDEF= 0,		/**< Undefined. */
    SYSTEMLANG_ALPHA_FORMAT_ALPHA_2,       /**< Alpha 2 representation. */
    SYSTEMLANG_ALPHA_FORMAT_ALPHA_3,       /**< Alpha 3 representation. */
    SYSTEMLANG_ALPHA_FORMAT_LAST_VALUE     /**< Last Value. */
}SYSTEMLANG_ALPHA_FORMAT;

/*! @} */

/******************************************************************************
###############################################################################
#                                   SystemLang Language Defines               #
###############################################################################
******************************************************************************/

/*! \ingroup SystemLang_Defines
 * @{
 */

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

/*! @} */

/******************************************************************************
###############################################################################
#                               Function prototypes.                          #
###############################################################################
******************************************************************************/

/*! \ingroup SystemLang_functions
 * @{
 */

/******************************************************************************
 *  Function Name : SYSTEMLANG_MapIso639
 *****************************************************************************/
 /*!
 *  \brief         This function Convert a 3 byte array to a language code
 *                 This method converts the ISO639-2 3-byte representation to
 *                      the internal integer representation
 *
 *  \param[in]     iso639 - Address of a 3-byte array to be converted (case insensitive).
 *  \param[out]    language - The converted value.
 *
 *  \return        Returns the status of the request as SYSTEM_STATUS.
 *                 posssible values are
 *                  SYSTEMLANG_STATUS_OK if langage code converted correctly
 *                  SYSTEMLANG_STATUS_INVALIDPARAM if any of the input characters
 *                      is not in the range 'a'-'z'.
 *
 *****************************************************************************/
SYSTEM_STATUS SYSTEMLANG_MapIso639(const uint8_t *iso639, SYSTEMLANG_ISO639 *language);

/******************************************************************************
 *  Function Name : SYSTEMLANG_GetIso639Code
 *****************************************************************************/
 /*!
 *  \brief         This function converts a SYSTEMLANG code to a three byte
 *                  array representing a ISO639-2 3-byte code.
 *                 The constants SYSTEMLANG_NONE and SYSTEMLANG_ANY will be
 *                  converted to "   " and "***" respectively.
 *
 *  \param[in]     language - The value to convert.
 *  \param[out]    iso639 - Address of a 3-byte array to store the converted
 *                      value.
 *
 *  \return        Returns the status of the request as SYSTEM_STATUS.
 *                 posssible values are
 *                  SYSTEMLANG_STATUS_OK success
 *                  SYSTEMLANG_STATUS_INVALIDPARAM if any of the input values
 *                      are invalid.
 *
 *****************************************************************************/
SYSTEM_STATUS SYSTEMLANG_GetIso639Code(SYSTEMLANG_ISO639 language, SYSTEMLANG_ISO639_CODE *iso639);

/******************************************************************************
 *  Function Name : SYSTEMLANG_Set
 *****************************************************************************/
/*!
 * 
 *\brief 			This method sets the language to one of the SYSTEMLANG_ISO639_xxx 
 *					definitions.
 * 
 *\param[in] 		src - The language to set - one of the SYSTEMLANG_ISO639_xxx definitions.
 *\param[out] 		dest - The language structure to be set.
 *
 *\return 			Returns the status of the request as SYSTEM_STATUS.
 *                  posssible values are
 *				    #SYSTEMLANG_STATUS_INVALIDPARAM if either of the pointers are NULL.
 *        			#SYSTEMLANG_STATUS_OK on success.
 *
 *******************************************************************************/
SYSTEM_STATUS SYSTEMLANG_Set(SYSTEMLANG_ISO639 *dest, const SYSTEMLANG_ISO639 *src);


SYSTEM_STATUS SYSTEMLANG_GetIso639Representation(SYSTEMLANG_ISO639 language, SYSTEMLANG_ALPHA_FORMAT format, SYSTEMLANG_ISO639_CODE *iso639);

SYSTEM_STATUS SYSTEMLANG_Compare(const SYSTEMLANG_ISO639 *language1,
                                 const SYSTEMLANG_ISO639 *language2,
                                 bool *result);

SYSTEM_STATUS SYSTEMLANG_Serialize(const SYSTEMLANG_ISO639 *language,
                                   uint8_t *buffer,
                                   int *size);

SYSTEM_STATUS SYSTEMLANG_DeSerialize(uint8_t *buffer,
                                     SYSTEMLANG_ISO639 *language,
                                     int *size);

SYSTEM_STATUS SYSTEMLANG_GetSerializedSize(const SYSTEMLANG_ISO639 *language, int *size);

SYSTEM_STATUS SYSTEMLANG_ConvertIso639CodeFormat(SYSTEMLANG_ALPHA_FORMAT in_format, 
                                                SYSTEMLANG_ALPHA_FORMAT out_format, 
                                                SYSTEMLANG_ISO639_CODE *in_iso639, 
                                                SYSTEMLANG_ISO639_CODE *out_iso639);



#ifdef __cplusplus
}
#endif

#endif /* SYSTEMLANG_H_ */



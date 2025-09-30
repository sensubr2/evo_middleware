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
*  File Name           : systemstring.h
*  Author              : Sairam G
*  Originated          : 15/10/2012
*
*  Description         : System string API interface functions prototypes and
*                           defines
*
******************************************************************************/


#ifndef SYSTEMSTRING_H_
#define SYSTEMSTRING_H_

#include <stdint.h>
#include <stdbool.h>

#include <system_common.h>
#include <systemlang.h>

/* Add C Linkage if compiling with a C++ compiler */
#ifdef __cplusplus
extern "C" {
#endif

/*! \file systemstring.h
 *  \brief  Interface header file for SystemString module. It provides all the
 *          exposed data structures and interfaces from SystemString.
 */

/******************************************************************************
###############################################################################
#                        Defines of SystemString.                             #
###############################################################################
******************************************************************************/

/** \brief Interface id for systemstring module */
#define SYSTEMSTRING_IF_ID     (1)

/** \brief maximum character length */
#define SYSTEMSTRING_MAX_CHAR_LENGTH   3U

/** \brief Short name of the SPC component */
#define SYSTEMSTRING_NAME        "SYSTEMSTRING"

/** \brief Version of the SPC component */
#define SYSTEMSTRING_VERSION     "1.0.0"

/** \brief Poll prefex */
#define SYSTEMSTRING_POOL_PREFIX   "SYSTEMSTRING"

/*
 Success or failure values for exit status of SYSTEMSTRING methods.
*/
#define SYSTEMSTRING_STATUS_OK                (SYSTEM_MAKE_COMPONENT_STATUS(SYSTEMSTRING_COMP_ID, SYSTEMSTRING_IF_ID, SEVERITY_NONE,    0))
/*!< \brief Success status for SYSTEMSTRING. */
#define SYSTEMSTRING_STATUS_FAILED            (SYSTEM_MAKE_COMPONENT_STATUS(SYSTEMSTRING_COMP_ID, SYSTEMSTRING_IF_ID, SEVERITY_SEVERE,  1))
/*!< \brief Failure status for SYSTEMSTRING. */
#define SYSTEMSTRING_STATUS_NO_MEMORY         (SYSTEM_MAKE_COMPONENT_STATUS(SYSTEMSTRING_COMP_ID, SYSTEMSTRING_IF_ID, SEVERITY_SEVERE,  2))
/*!< \brief No more memory available. */
#define SYSTEMSTRING_STATUS_NOT_CLONABLE      (SYSTEM_MAKE_COMPONENT_STATUS(SYSTEMSTRING_COMP_ID, SYSTEMSTRING_IF_ID, SEVERITY_SEVERE,  3))
/*!< \brief String was created with clonable attribute set to false. */
#define SYSTEMSTRING_STATUS_INVALID_PARAMETER (SYSTEM_MAKE_COMPONENT_STATUS(SYSTEMSTRING_COMP_ID, SYSTEMSTRING_IF_ID, SEVERITY_SEVERE,  4))
/*!< \brief Invalid parameter. */
#define SYSTEMSTRING_STATUS_BUFFER_TOO_SMALL  (SYSTEM_MAKE_COMPONENT_STATUS(SYSTEMSTRING_COMP_ID, SYSTEMSTRING_IF_ID, SEVERITY_SEVERE,  5))
/*!< \brief Buffer too small. */
#define SYSTEMSTRING_STATUS_NULL_POINTER      (SYSTEM_MAKE_COMPONENT_STATUS(SYSTEMSTRING_COMP_ID, SYSTEMSTRING_IF_ID, SEVERITY_SEVERE,  6))
/*!< \brief Null pointer. */
#define SYSTEMSTRING_STATUS_CONFIG_FILE_ERROR (SYSTEM_MAKE_COMPONENT_STATUS(SYSTEMSTRING_COMP_ID, SYSTEMSTRING_IF_ID, SEVERITY_SEVERE,  7))
/*!< \brief Cannot read config file. */
#define SYSTEMSTRING_STATUS_NOT_IMPLEMENTED   (SYSTEM_MAKE_COMPONENT_STATUS(SYSTEMSTRING_COMP_ID, SYSTEMSTRING_IF_ID, SEVERITY_SEVERE,  9))
/*!< \brief Not Implemented. */
#define SYSTEMSTRING_STATUS_ENCODING_NOT_SUPPORTED (SYSTEM_MAKE_COMPONENT_STATUS(SYSTEMSTRING_COMP_ID,SYSTEMSTRING_IF_ID,SEVERITY_SEVERE, 10))
/*!< \brief Encoding not supported.*/
#define SYSTEMSTRING_STATUS_INVALID_SEQ (SYSTEM_MAKE_COMPONENT_STATUS(SYSTEMSTRING_COMP_ID,SYSTEMSTRING_IF_ID,SEVERITY_SEVERE, 11))
/*!< \brief Invalid code sequence*/
#define SYSTEMSTRING_STATUS_ENCODING_UNKNOWN (SYSTEM_MAKE_COMPONENT_STATUS(SYSTEMSTRING_COMP_ID,SYSTEMSTRING_IF_ID,SEVERITY_SEVERE, 12))
/*!< \brief Unknown encoding coding */
#define SYSTEMSTRING_NULL_HANDLE ((SYSTEMSTRING_Handle) NULL)
/** \brief NULL value for SYSTEMSTRING_Handle. */

/*! @} */

/******************************************************************************
###############################################################################
#                               Enumerations Section.                         #
###############################################################################
******************************************************************************/

/*! \ingroup SystemString_enums
 * @{
 */

/**   \brief Encodings for system strings.

      This is the encoding of byte arrays supplied to or extracted from
      a string object. The internal representation of the string in the object
      itself is an implementation issue.
*/
typedef enum SYSTEMSTRING_EncodingTag
{
    SYSTEMSTRING_ENCODING_UNDEF = 0,
    SYSTEMSTRING_ENCODING_DVB,          /*!< \brief DVB string encoding. No SYSTEMSTRING will EVER have this type of encoding type, its only for creation purpose */
    SYSTEMSTRING_ENCODING_UTF8,         /*!< \brief UTF-8 string encoding. */
    SYSTEMSTRING_ENCODING_UTF16,        /*!< \brief UTF-16 string encoding. */
    SYSTEMSTRING_ENCODING_ISO_6937_DVB, /*!< \brief DVB superset of Latin alphabet.*/
    SYSTEMSTRING_ENCODING_ISO_8859_1,   /*!< \brief Latin Western European string encoding. */
    SYSTEMSTRING_ENCODING_ISO_8859_2,   /*!< \brief Latin East European string encoding.*/
    SYSTEMSTRING_ENCODING_ISO_8859_3,   /*!< \brief Latin South European string encoding.*/
    SYSTEMSTRING_ENCODING_ISO_8859_4,   /*!< \brief Latin North and North-East European string encoding.*/
    SYSTEMSTRING_ENCODING_ISO_8859_5,   /*!< \brief Latin/Cyrillic string encoding.*/
    SYSTEMSTRING_ENCODING_ISO_8859_6,   /*!< \brief Latin/Arabic string encoding. */
    SYSTEMSTRING_ENCODING_ISO_8859_7,   /*!< \brief Latin/Greek European string encoding.*/
    SYSTEMSTRING_ENCODING_ISO_8859_8,   /*!< \brief Latin/Hebrew European string encoding.*/
    SYSTEMSTRING_ENCODING_ISO_8859_9,   /*!< \brief Western European & Turkish string encoding. */
    SYSTEMSTRING_ENCODING_ISO_8859_10,  /*!< \brief North European string encoding.*/
    SYSTEMSTRING_ENCODING_ISO_8859_11,  /*!< \brief Thai string encoding.*/
    SYSTEMSTRING_ENCODING_ISO_8859_12,  /*!< \brief Indian string encoding.*/
    SYSTEMSTRING_ENCODING_ISO_8859_13,  /*!< \brief Baltic string encoding.*/
    SYSTEMSTRING_ENCODING_ISO_8859_14,  /*!< \brief Cetlic string encoding. */
    SYSTEMSTRING_ENCODING_ISO_8859_15,  /*!< \brief West European string encoding.*/
    SYSTEMSTRING_ENCODING_ISO_10646_1,  /*!< \brief Basic multilingual plane string encoding. */
    SYSTEMSTRING_ENCODING_BIG5_10646_1, /*!< \brief Traditional chinese encoding. */
    SYSTEMSTRING_ENCODING_UTF8_10646_1, /*!< \brief Basic multilingual plane encoding. */
    SYSTEMSTRING_ENCODING_KSC5601_1987, /*!< \brief Korean string encoding.*/
    SYSTEMSTRING_ENCODING_GB_2312_1980, /*!< \brief Simplified chinese character string encoding.*/
    SYSTEMSTRING_ENCODING_BASE64,       /*!< \brief Base64 encoding.*/
    SYSTEMSTRING_ENCODING_ASCII,        /*!< \brief ASCII or Raw encoding.*/
    SYSTEMSTRING_ENCODING_UNCHANGED,    /*!< \brief Keep original string encoding. ONLY to be used with SYSTEMSTRING_GetBytes method*/
    SYSTEMSTRING_ENCODING_UTF16_BE,     /*!< \brief UTF-16 big endian string encoding.*/
    SYSTEMSTRING_ENCODING_UTF16_LE,     /*!< \brief UTF-16 little endian string encoding.*/
    SYSTEMSTRING_ENCODING_BINARY,
    SYSTEMSTRING_ENCODING_LastValue
} SYSTEMSTRING_Encoding;

/**   \brief SYSTEMSTRING objects compare result.

      This is the defferenet values for the result of comparison of
      two SYSTEMSTRING objects.
*/
typedef enum SYSTEMSTRING_CompareResultTag
{
    SYSTEMSTRING_COMPARE_RESULT_UNDEF = 0,
    SYSTEMSTRING_COMPARE_RESULT_EQUAL,      /*!< \brief Both the SYSTEMSTRING objects compared are equal. */
    SYSTEMSTRING_COMPARE_RESULT_GREATER,  /*!< \brief the second SYSTEMSTRING object is greater than the first one */
    SYSTEMSTRING_COMPARE_RESULT_LESSER,     /*!< \brief the second SYSTEMSTRING object is lesser than the first one. */
    SYSTEMSTRING_COMPARE_RESULT_LAST_VALUE
}SYSTEMSTRING_CompareResult;

/*! @} */

/******************************************************************************
###############################################################################
#                                   Typedefs.                                 #
###############################################################################
******************************************************************************/

/*! \ingroup SystemString_typedefs
* @{
*/
/** \brief Handle to SYSTEMSTRING objects. */
typedef  void* SYSTEMSTRING_Handle;

/*! @} */

/******************************************************************************
###############################################################################
#                                 Data Structures.                            #
###############################################################################
******************************************************************************/

/*! \ingroup SystemString_structs
  * @{
  */

/**   \brief SYSTEMSTRING character.*/
typedef struct SYSTEMSTRING_CharacterTag
{
    uint8_t size;
    uint8_t bytes[SYSTEMSTRING_MAX_CHAR_LENGTH];
}SYSTEMSTRING_Character;
/*! @} */

/******************************************************************************
###############################################################################
#                               Function prototypes.                          #
###############################################################################
******************************************************************************/

/*! \ingroup SystemString_functions
 * @{
 */

/******************************************************************************
 *  Function Name : SYSTEMSTRING_Init
 *****************************************************************************/
 /*!
 *  \brief         This function registers diag and creates system string pool
 *                  for the very first time. the counter is incremented from the
 *                  next time initialization.
 *
 *  \return        Returns the status of the request as SYSTEM_STATUS.
 *                 posssible values are
 *                     SYSTEMSTRING_STATUS_OK - successful.
 *                     SYSTEMSTRING_STATUS_CONFIG_FILE_ERROR - reading config
 *                                              parameter failed.
 *                     SYSTEMSTRING_STATUS_FAILED - failure in initializing Diag
 *                                              memory pool
 *
 *****************************************************************************/
SYSTEM_STATUS SYSTEMSTRING_Init(void);

/******************************************************************************
 *  Function Name : SYSTEMSTRING_Term
 *****************************************************************************/
 /*!
 *  \brief         This function terminates system string pool & Diag for the
 *                  last termination otherwise the counter is reduced
 *
 *  \return        Returns the status of the request as SYSTEM_STATUS.
 *                 posssible values are
 *                     SYSTEMSTRING_STATUS_OK - successful.
 *                     SYSTEMSTRING_STATUS_FAILED - failure in destroying Diag/
 *                                              memory pool
 *
 *****************************************************************************/
SYSTEM_STATUS SYSTEMSTRING_Term(void);

/******************************************************************************
 *  Function Name : SYSTEMSTRING_Create
 *****************************************************************************/
 /*!
 *  \brief         This function
 *                 Create a string object from a byte representation of the
 *                  string in a given encoding.
 *
 *                  If the incoming string comes with a SYSTEMSTRING_ENCODING_DVB
 *                  encoding, then this method will automatically convert it to
 *                  the appropriate encoding. Caller shall then call
 *                  SYSTEMSTRING_GetEncoding method to retrieve the actual
 *                  encoding. SYSTEMSTRING_ENCODING_UNCHANGED encoding type is
 *                  not supported.
 *
 *  \param[in]     encoded_string - The encoded string that should be stored in
 *                                 system string
 *  \param[in]     byte_length - The length of the encoded string passed
 *  \param[in]     encoding - The encoding of the string passed
 *  \param[in]     language - The language of the string passed
 *  \param[in]     clonable - Flag indicates Whether the string is clonable or not.
 *                      Note: this is dummy, by default all strings are clonable
 *  \param[out]    handle -Unique handle that will be returned after storing the encoded string
 *
 *  \return        Returns the status of the request as SYSTEM_STATUS.
 *                 posssible values are
 *                  SYSTEMSTRING_STATUS_OK   - if successful.
 *                  SYSTEMSTRING_STATUS_NULL_POINTER - if handle is null pointer.
 *                  SYSTEMSTRING_STATUS_INVALID_PARAMETER - if encoding,bytelength,
 *                      encodedstring is invalid.
 *                  SYSTEMSTRING_STATUS_NO_MEMORY if memory - allocation for string fails.
 *                  SYSTEMSTRING_STATUS_ENCODING_UNKNOWN - if encoding is unknown.
 *                  SYSTEMSTRING_STATUS_ENCODING_NOT_SUPPORTED    - if encoding is
 *                       not supported.
 *
 *  \pre           System string should be intialized
 *
 *  \post          System string will be created and an unique handle will be returned
 *****************************************************************************/
SYSTEM_STATUS SYSTEMSTRING_Create(const uint8_t         *encodedString,
                                  uint8_t               byteLength,
                                  SYSTEMSTRING_Encoding encoding,
                                  SYSTEMLANG_ISO639     language,
                                  bool                  clonable,
                                  SYSTEMSTRING_Handle   *handle);

/******************************************************************************
 *  Function Name : SYSTEMSTRING_CreateLong
 *****************************************************************************/
 /*!
 *  \brief         This function
 *                 Create a string object from a byte representation of the
 *                  string in a given encoding.
 *
 *                  If the incoming string comes with a SYSTEMSTRING_ENCODING_DVB
 *                  encoding, then this method will automatically convert it to
 *                  the appropriate encoding. Caller shall then call
 *                  SYSTEMSTRING_GetEncoding method to retrieve the actual
 *                  encoding. SYSTEMSTRING_ENCODING_UNCHANGED encoding type is
 *                  not supported.
 *
 *  \param[in]     encoded_string - The encoded string that should be stored in
 *                                 system string
 *  \param[in]     byte_length - The length of the encoded string passed
 *  \param[in]     encoding - The encoding of the string passed
 *  \param[in]     language - The language of the string passed
 *  \param[in]     clonable - Flag indicates Whether the string is clonable or not.
 *                      Note: this is dummy, by default all strings are clonable
 *  \param[out]    handle -Unique handle that will be returned after storing the encoded string
 *
 *  \return        Returns the status of the request as SYSTEM_STATUS.
 *                 posssible values are
 *                  SYSTEMSTRING_STATUS_OK   - if successful.
 *                  SYSTEMSTRING_STATUS_NULL_POINTER - if handle is null pointer.
 *                  SYSTEMSTRING_STATUS_INVALID_PARAMETER - if encoding,bytelength,
 *                      encodedstring is invalid.
 *                  SYSTEMSTRING_STATUS_NO_MEMORY if memory - allocation for string fails.
 *                  SYSTEMSTRING_STATUS_ENCODING_UNKNOWN - if encoding is unknown.
 *                  SYSTEMSTRING_STATUS_ENCODING_NOT_SUPPORTED    - if encoding is
*                       not supported.
 *
 *  \pre           System string should be intialized
 *
 *  \post          System string will be created and an unique handle will be returned
 *****************************************************************************/
SYSTEM_STATUS SYSTEMSTRING_CreateLong(const uint8_t         *encodedString,
                                      uint16_t               byteLength,
                                      SYSTEMSTRING_Encoding encoding,
                                      SYSTEMLANG_ISO639     language,
                                      bool                  clonable,
                                      SYSTEMSTRING_Handle   *handle);

/******************************************************************************
 *  Function Name : SYSTEMSTRING_Clone
 *****************************************************************************/
 /*!
 *  \brief         Creates an identical copy of a string. The clone is not affected if the
 *                  string it has been cloned from is subsequently destroyed, and must be
 *                  itself destroyed when no longer required.
 *                  An example of use is to preserve a string obtained from an object,
 *                  after the object itself is destroyed.
 *
 *  \param[in]     handle - The Handle of the system string
 *  \param[out]    cloned_string_handle - The handle of the created string clone
 *
 *  \return        Returns the status of the request as SYSTEM_STATUS.
 *                 posssible values are
 *                  SYSTEMSTRING_STATUS_OK if successful.
 *                  SYSTEMSTRING_STATUS_NULL_POINTER if handle is null pointer.
 *                  SYSTEMSTRING_STATUS_NO_MEMORY if memory allocation for
 *                      string fails.
 *
 *****************************************************************************/
SYSTEM_STATUS SYSTEMSTRING_Clone(SYSTEMSTRING_Handle handle,
                                 SYSTEMSTRING_Handle *clonedString);

/******************************************************************************
 *  Function Name : SYSTEMSTRING_Destroy
 *****************************************************************************/
 /*!
 *  \brief         This function Destroys the system string handle
 *
 *  \param[in]     handle - The System String handle
 *
 *  \return        Returns the status of the request as SYSTEM_STATUS.
 *                 posssible values are
 *                      SYSTEMSTRING_STATUS_OK if successful.
 *                      SYSTEMSTRING_STATUS_NULL_POINTER if handle is null.
 *                      SYSTEMSTRING_STATUS_FAILED if Destroy fails.
 *
 *****************************************************************************/
SYSTEM_STATUS SYSTEMSTRING_Destroy(SYSTEMSTRING_Handle handle);

/******************************************************************************
 *  Function Name : SYSTEMSTRING_GetByteLength
 *****************************************************************************/
 /*!
 *  \brief         This function retrieves the length of the string.
 *                    The conversion schemes supported here are:
 *                 SYSTEMSTRING_ENCODING_UTF8           Convert the string to UTF8.
 *                 SYSTEMSTRING_ENCODING_UTF16          Convert the string to UTF16.
 *                 SYSTEMSTRING_ENCODING_UNCHANGED      Keep original string encoding.
 *                 SYSTEMSTRING_ENCODING_ISO_6937_DVB  Convert the string to ISO 6937 DVB
 *                 SYSTEMSTRING_ENCODING_BINARY         Convert the string to Binary
 *                 SYSTEMSTRING_ENCODING_ASCII          Convert the string to ASCII
 *                 SYSTEMSTRING_ENCODING_BASE64         Convert the string to Base64
 *                 SYSTEMSTRING_ENCODING_ISO_8859_1     Convert the string to ISO 8859 1
 *                 SYSTEMSTRING_ENCODING_ISO_8859_4     Convert the string to ISO 8859 4
 *                 SYSTEMSTRING_ENCODING_ISO_8859_5     Convert the string to ISO 8859 5
 *                 SYSTEMSTRING_ENCODING_ISO_8859_6     Convert the string to ISO 8859 6
 *                 SYSTEMSTRING_ENCODING_ISO_8859_8     Convert the string to ISO 8859 8
 *                 SYSTEMSTRING_ENCODING_ISO_8859_9     Convert the string to ISO 8859 9
 *                 Any Other encoding value will return SYSTEMSTRING_INVALID_PARAMETER.
 *
 *  \param[in]     handle - The Handle of the system string
 *  \param[in]     encoding - The encoding of the system string
 *  \param[out]    byte_length - length of the system string
 *
 *  \return        Returns the status of the request as SYSTEM_STATUS.
 *                 posssible values are
 *                  SYSTEMSTRING_STATUS_OK if successful.
 *                  SYSTEMSTRING_STATUS_NULL_POINTER if handle is null pointer.
*                   SYSTEMSTRING_STATUS_INVALID_PARAMETER if encoding,bytelength,
 *                      encodedstring is invalid.
 *                  SYSTEMSTRING_STATUS_ENCODING_NOT_SUPPORTED    - if encoding is
 *                       not supported.
 *                  SYSTEMSTRING_STATUS_FAILED retrieval get byte count failed
 *
 *****************************************************************************/
SYSTEM_STATUS SYSTEMSTRING_GetByteLength(SYSTEMSTRING_Handle   handle,
                                         SYSTEMSTRING_Encoding encoding,
                                         uint32_t              *byteLength);

/******************************************************************************
 *  Function Name : SYSTEMSTRING_GetCharacterLength
 *****************************************************************************/
 /*!
 *  \brief         This is to Get the number of characters in the string.
 *
 *  \param[in]     handle - The Handle of the system string
 *  \param[out]    character_length - The number of characters in the string
 *
 *  \return        Returns the status of the request as SYSTEM_STATUS.
 *                 posssible values are
 *                  SYSTEMSTRING_STATUS_OK if successful.
 *                  SYSTEMSTRING_STATUS_NULL_POINTER if first_handle or second_handle
 *                      or result is null.
 *
 *****************************************************************************/
SYSTEM_STATUS SYSTEMSTRING_GetCharacterLength(SYSTEMSTRING_Handle handle,
                                              uint32_t            *charLength);

/******************************************************************************
 *  Function Name : SYSTEMSTRING_GetPrefixLength
 *****************************************************************************/
 /*!
 *  \brief         This function retrieves the prefix length of the encoded System String
 *
 *  \param[in]     handle - The System String handle
 *  \param[out]    prefix_length - Length of the prefix of the encoded system string
 *
 *  \return        Returns the status of the request as SYSTEM_STATUS.
 *                 posssible values are
 *                      SYSTEMSTRING_STATUS_OK if successful.
 *                      SYSTEMSTRING_STATUS_NULL_POINTER if handle is null.
 *
 *****************************************************************************/
SYSTEM_STATUS SYSTEMSTRING_GetPrefixLength(SYSTEMSTRING_Handle handle,uint8_t *prefix_length);

/******************************************************************************
 *  Function Name : SYSTEMSTRING_GetEncoding
 *****************************************************************************/
 /*!
 *  \brief         This function retrieves the encoding of te System String handle
 *
 *  \param[in]     handle - The System String handle
 *  \param[out]    encoding - Encoding of the System String
 *
 *  \return        Returns the status of the request as SYSTEM_STATUS.
 *                 posssible values are
 *                      SYSTEMSTRING_STATUS_OK if successful.
 *                      SYSTEMSTRING_STATUS_NULL_POINTER if handle is null.
 *
 *****************************************************************************/
SYSTEM_STATUS SYSTEMSTRING_GetEncoding(SYSTEMSTRING_Handle   handle,
                                       SYSTEMSTRING_Encoding *encoding);

/******************************************************************************
*  Function Name : SYSTEMSTRING_GetLanguage
*****************************************************************************/
/*!
*  \brief         This function retrieves the language of the System String
*
*  \param[in]     handle - The System String handle
*  \param[out]    encoding - Encoding of the System String
*
*  \return        Returns the status of the request as SYSTEM_STATUS.
*                 posssible values are
*                      SYSTEMSTRING_STATUS_OK if successful.
*                      SYSTEMSTRING_STATUS_NULL_POINTER if handle is null.
*
*****************************************************************************/
SYSTEM_STATUS SYSTEMSTRING_GetLanguage(SYSTEMSTRING_Handle handle,
                                       SYSTEMLANG_ISO639   *language);

/******************************************************************************
 *  Function Name : SYSTEMSTRING_IsClonable
 *****************************************************************************/
 /*!
 *  \brief         This is to enquire whether a system string is clonable or not.
 *                  By Default all system strings are clonable.
 *                  This Interface is realized as all CMC components already
 *                  using it.
 *
 *  \param[in]     handle - The Handle of the system string
 *  \param[out]    clonable - whether a system string is clonable or not
 *
 *  \return        Returns the status of the request as SYSTEM_STATUS.
 *                 posssible values are
 *                  SYSTEMSTRING_STATUS_OK if successful.
 *                  SYSTEMSTRING_STATUS_NULL_POINTER if first_handle or second_handle
 *                      or result is null.
 *
 *****************************************************************************/
SYSTEM_STATUS SYSTEMSTRING_IsClonable(SYSTEMSTRING_Handle handle,
                                      bool                *clonable);

/******************************************************************************
 *  Function Name : SYSTEMSTRING_GetBytes
 *****************************************************************************/
 /*!
 *  \brief         This function retrieves the length of the string.
 *                    The conversion schemes supported here are:
 *                 SYSTEMSTRING_ENCODING_UTF8           Convert the string to UTF8.
 *                 SYSTEMSTRING_ENCODING_UTF16          Convert the string to UTF16.
 *                 SYSTEMSTRING_ENCODING_UNCHANGED      Keep original string encoding.
 *                 SYSTEMSTRING_ENCODING_ISO_6937_DVB  Convert the string to ISO 6937 DVB
 *                 SYSTEMSTRING_ENCODING_BINARY         Convert the string to Binary
 *                 SYSTEMSTRING_ENCODING_ASCII          Convert the string to ASCII
 *                 SYSTEMSTRING_ENCODING_BASE64         Convert the string to Base64
 *                 SYSTEMSTRING_ENCODING_ISO_8859_1     Convert the string to ISO 8859 1
 *                 SYSTEMSTRING_ENCODING_ISO_8859_4     Convert the string to ISO 8859 4
 *                 SYSTEMSTRING_ENCODING_ISO_8859_5     Convert the string to ISO 8859 5
 *                 SYSTEMSTRING_ENCODING_ISO_8859_6     Convert the string to ISO 8859 6
 *                 SYSTEMSTRING_ENCODING_ISO_8859_8     Convert the string to ISO 8859 8
 *                 SYSTEMSTRING_ENCODING_ISO_8859_9     Convert the string to ISO 8859 9
 *                 Any Other encoding value will return SYSTEMSTRING_INVALID_PARAMETER.
 *
 *  \param[in]     handle - The handle of the string. {HANDLE}
 *  \param[in]     encoding - The encoding of the byte representation.
 *  \param[in]     buffer_size - The length in bytes of the buffer where the byte
 *                  representation is returned.
 *                  If the buffer is too small for the string, the returned string is
 *                  truncated to fit at a character boundary.
 *  \param[out]    string_length - The actual length in bytes of the returned byte
 *                  representation.
 *  \param[out]    buffer - The buffer where the byte representation of the string string is
 *                  returned.
 *
 *  \return        Returns the status of the request as SYSTEM_STATUS.
 *                 posssible values are
 *                  SYSTEMSTRING_STATUS_OK if successful.
 *                  SYSTEMSTRING_STATUS_NULL_POINTER if handle is null pointer.
*                   SYSTEMSTRING_STATUS_INVALID_PARAMETER if encoding,bytelength,
 *                      encodedstring is invalid.
 *                  SYSTEMSTRING_STATUS_ENCODING_NOT_SUPPORTED    - if encoding is
 *                       not supported.
 *                  SYSTEMSTRING_STATUS_FAILED retrieval get byte count failed
 *
 *****************************************************************************/
SYSTEM_STATUS SYSTEMSTRING_GetBytes(SYSTEMSTRING_Handle handle,
                                    SYSTEMSTRING_Encoding encoding,
                                    uint32_t              maxLength,
                                    uint32_t              *actualLength,
                                    uint8_t               *buffer);

/******************************************************************************
 *  Function Name : SYSTEMSTRING_CharacterCompare
 *****************************************************************************/
 /*!
 *  \brief         Creates an identical copy of a string. The clone is not affected if the
 *                  string it has been cloned from is subsequently destroyed, and must be
 *                  itself destroyed when no longer required.
 *                  An example of use is to preserve a string obtained from an object,
 *                  after the object itself is destroyed.
 *
 *  \param[in]     first_character - The first character
 *  \param[in]     second_character The second character
 *  \param[in]     encoding The encoding of the string
 *  \param[in]     language The language of the string
 *  \param[out]    result It will tell whether first character  is greater, less or equal.

 *  \return        Returns the status of the request as SYSTEM_STATUS.
 *                 posssible values are
 *                  SYSTEMSTRING_STATUS_OK if successful.
 *                  SYSTEMSTRING_STATUS_NULL_POINTER if handle is null pointer.
 *                  SYSTEMSTRING_STATUS_NO_MEMORY if memory allocation for
 *                      string fails.
 *
 *****************************************************************************/
SYSTEM_STATUS SYSTEMSTRING_CharacterCompare( SYSTEMSTRING_Character char1,
                                     SYSTEMSTRING_Character char2,
                                     SYSTEMSTRING_Encoding encoding,
                                     SYSTEMLANG_ISO639  language,
                                     int *result) ;

/******************************************************************************
 *  Function Name : SYSTEMSTRING_GetCharacterAt
 *****************************************************************************/
 /*!
 *  \brief         This is to Get the character at the given index in the
 *                  systemstring.
 *
 *  \param[in]     handle - The Handle of the system string
 *  \param[in]     position - index at which the character is requested for
 *  \param[out]    character - character at the index
 *
 *  \return        Returns the status of the request as SYSTEM_STATUS.
 *                 posssible values are
 *                  SYSTEMSTRING_STATUS_OK if successful.
 *                  SYSTEMSTRING_STATUS_NULL_POINTER if first_handle or
 *                      second_handle or result is null.
 *                  SYSTEMSTRING_STATUS_FAILED - failure if character position
 *                      is not in length of string
 *
 *****************************************************************************/
SYSTEM_STATUS SYSTEMSTRING_GetCharacterAt(SYSTEMSTRING_Handle handle, uint32_t position, SYSTEMSTRING_Character *character);

/******************************************************************************
 *  Function Name : SYSTEMSTRING_Compare
 *****************************************************************************/
 /*!
 *  \brief         Tests if first SYSTEMSTRING object is greater, less or equal
 *
 *  param[in]      first_handle - The handle of the first string.
 *  param[in]      second_handle - The handle of the second string.
 *  param[in]      language - The language of the string. [unused right now]
 *  param[out]     result - It will tell whether first SYSTEMSTRING object is greater, less or equal.
 *
 *  \return        Returns the status of the request as SYSTEM_STATUS.
 *                 posssible values are
 *                  SYSTEMSTRING_STATUS_OK if successful.
 *                  SYSTEMSTRING_STATUS_NULL_POINTER if first_handle or second_handle
 *                      or result is null.
 *                  SYSTEMSTRING_STATUS_FAILED if encoding is not equal
 *
 *****************************************************************************/
SYSTEM_STATUS SYSTEMSTRING_Compare(SYSTEMSTRING_Handle handle1,  SYSTEMSTRING_Handle handle2,
                             SYSTEMLANG_ISO639 language, SYSTEMSTRING_CompareResult *result);

SYSTEM_STATUS SYSTEMSTRING_GetVersionString(char *pStaticVersionString);


SYSTEM_STATUS SYSTEMSTRING_Serialize(SYSTEMSTRING_Handle  handle,
                                     uint8_t             *buffer,
                                     uint32_t            *bufferLength);

SYSTEM_STATUS SYSTEMSTRING_DeSerialize(SYSTEMSTRING_Handle *handle,
                                       const uint8_t       *buffer,
                                       uint32_t            *bufferLength);

SYSTEM_STATUS SYSTEMSTRING_GetSerializedSize(SYSTEMSTRING_Handle  handle,
                                             uint32_t            *size);

SYSTEM_STATUS SYSTEMSTRING_Equals(SYSTEMSTRING_Handle    handle1,
                                  SYSTEMSTRING_Handle    handle2,
                                  bool                  *equals);

/*! @} */

/* Debug versions for memory allocation debug */
#ifdef SYSTEMSTRING_ALLOC_DEBUG


SYSTEM_STATUS SYSTEMSTRING_CreateDebug(const uint8_t         *encodedString,
                                       uint8_t               byteLength,
                                       SYSTEMSTRING_Encoding encoding,
                                       SYSTEMLANG_ISO639     language,
                                       bool                  clonable,
                                       SYSTEMSTRING_Handle   *handle,
                                       const char            *client,
                                       const char            *file,
                                       int32_t               line);


SYSTEM_STATUS SYSTEMSTRING_CreateLongDebug( const uint8_t         *encodedString,
                                            uint16_t              byteLength,
                                            SYSTEMSTRING_Encoding encoding,
                                            SYSTEMLANG_ISO639     language,
                                            bool                  clonable,
                                            SYSTEMSTRING_Handle   *handle,
                                            const char            *client,
                                            const char            *file,
                                            int32_t               line);

SYSTEM_STATUS SYSTEMSTRING_CloneDebug(SYSTEMSTRING_Handle handle,
                                      SYSTEMSTRING_Handle *clonedString,
                                      const char *client,
                                      const char *file,
                                      int32_t line);


SYSTEM_STATUS SYSTEMSTRING_DeSerializeDebug(SYSTEMSTRING_Handle *handle,
                                            const uint8_t *buffer,
                                            uint32_t *bufferLength,
                                            const char *client,
                                            const char *file,
                                            int32_t line);


SYSTEM_STATUS SYSTEMSTRING_DestroyDebug(SYSTEMSTRING_Handle handle,
                                            const char *client,
                                            const char *file,
                                            int32_t line);

#define SYSTEMSTRING_CreateLong(STR, LEN, ENC, LNG, CLN, HDL) SYSTEMSTRING_CreateLongDebug((STR), (LEN), (ENC), (LNG), (CLN), (HDL), (const char *) 0, __FILE__, __LINE__)
#define SYSTEMSTRING_Create(STR, LEN, ENC, LNG, CLN, HDL)     SYSTEMSTRING_CreateDebug((STR), (LEN), (ENC), (LNG), (CLN), (HDL), (const char *) 0, __FILE__, __LINE__)
#define SYSTEMSTRING_Clone(HDL, CLN)                          SYSTEMSTRING_CloneDebug((HDL), (CLN), (const char *) 0, __FILE__, __LINE__)
#define SYSTEMSTRING_DeSerialize(HDL, BUF, LEN)               SYSTEMSTRING_DeSerializeDebug((HDL), (BUF), (LEN), (const char *) 0, __FILE__, __LINE__)
#define SYSTEMSTRING_Destroy(HDL)                             SYSTEMSTRING_DestroyDebug((HDL), (const char *) 0, __FILE__, __LINE__)

#endif /* SYSTEMSTRING_ALLOC_DEBUG */

/**
  * \}
  */

#ifdef __cplusplus
} /* closing brace for extern "C" */
#endif
/**
* \}
*/
/**
* \}
*/

#endif         /* SYSTEMSTRING_H_ */


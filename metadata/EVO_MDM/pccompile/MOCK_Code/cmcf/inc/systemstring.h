/*
 Copyright (c) NDS Limited 2005-2008
 
    P R O P R I E T A R Y  & C O N F I D E N T I A L
 
    The copyright of this code and related documentation together with
    any other associated intellectual property rights are vested in
    NDS Limited and may not be used except in accordance with the terms
    of the licence that you have entered into with NDS Limited.
    Use of this material without an express licence from NDS Limited
    shall be an infringement of copyright and any other intellectual
    property rights that may be incorporated with this material.
*/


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

/**
@if STANDALONE_ICD
@mainpage SYSTEMSTRING ICD Main Page
@par System Components
    @ref SYSTEMSTRING
@endif
 */

/** 
 * @defgroup SYSTEMSTRING   SYSTEMSTRING: SYSTEMSTRING API Functions
 */

/** 
    @addtogroup SYSTEMSTRING
 
    @par Overview
    A library to handle strings as objects and to convert to/from different
    string encodings.
    @par
    The SYSTEMSTRING class represents a string.
    @par
    Once a string is created, it is immutable.

    @par Usage
    Ensure that you call SYSTEMSTRING_Init() before any of the other methods in this interface.

 * @{
 */
/** \defgroup SYSTEMSTRING_API SYSTEMSTRING_API

  */

/** \addtogroup SYSTEMSTRING_API
  * \{
  */

/** \brief Interface id for systemstring module */
#define SYSTEMSTRING_IF_ID     (1)

/*maximum character length*/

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
/*!< @brief Success status for SYSTEMSTRING. */
#define SYSTEMSTRING_STATUS_FAILED            (SYSTEM_MAKE_COMPONENT_STATUS(SYSTEMSTRING_COMP_ID, SYSTEMSTRING_IF_ID, SEVERITY_SEVERE,  1))
/*!< @brief Failure status for SYSTEMSTRING. */
#define SYSTEMSTRING_STATUS_NO_MEMORY         (SYSTEM_MAKE_COMPONENT_STATUS(SYSTEMSTRING_COMP_ID, SYSTEMSTRING_IF_ID, SEVERITY_SEVERE,  2))
/*!< @brief No more memory available. */
#define SYSTEMSTRING_STATUS_NOT_CLONABLE      (SYSTEM_MAKE_COMPONENT_STATUS(SYSTEMSTRING_COMP_ID, SYSTEMSTRING_IF_ID, SEVERITY_SEVERE,  3))
/*!< @brief String was created with clonable attribute set to false. */
#define SYSTEMSTRING_STATUS_INVALID_PARAMETER (SYSTEM_MAKE_COMPONENT_STATUS(SYSTEMSTRING_COMP_ID, SYSTEMSTRING_IF_ID, SEVERITY_SEVERE,  4))
/*!< @brief Invalid parameter. */
#define SYSTEMSTRING_STATUS_BUFFER_TOO_SMALL  (SYSTEM_MAKE_COMPONENT_STATUS(SYSTEMSTRING_COMP_ID, SYSTEMSTRING_IF_ID, SEVERITY_SEVERE,  5))
/*!< @brief Buffer too small. */
#define SYSTEMSTRING_STATUS_NULL_POINTER      (SYSTEM_MAKE_COMPONENT_STATUS(SYSTEMSTRING_COMP_ID, SYSTEMSTRING_IF_ID, SEVERITY_SEVERE,  6))
/*!< @brief Null pointer. */
#define SYSTEMSTRING_STATUS_CONFIG_FILE_ERROR (SYSTEM_MAKE_COMPONENT_STATUS(SYSTEMSTRING_COMP_ID, SYSTEMSTRING_IF_ID, SEVERITY_SEVERE,  7))
/*!< @brief Cannot read config file. */
#define SYSTEMSTRING_STATUS_NOT_IMPLEMENTED   (SYSTEM_MAKE_COMPONENT_STATUS(SYSTEMSTRING_COMP_ID, SYSTEMSTRING_IF_ID, SEVERITY_SEVERE,  9))
/*!< @brief Not Implemented. */
#define SYSTEMSTRING_STATUS_ENCODING_NOT_SUPPORTED (SYSTEM_MAKE_COMPONENT_STATUS(SYSTEMSTRING_COMP_ID,SYSTEMSTRING_IF_ID,SEVERITY_SEVERE, 10))
/*!< @brief Encoding not supported.*/
#define SYSTEMSTRING_STATUS_INVALID_SEQ (SYSTEM_MAKE_COMPONENT_STATUS(SYSTEMSTRING_COMP_ID,SYSTEMSTRING_IF_ID,SEVERITY_SEVERE, 11))
/*!< @brief Invalid code sequence*/
#define SYSTEMSTRING_STATUS_ENCODING_UNKNOWN (SYSTEM_MAKE_COMPONENT_STATUS(SYSTEMSTRING_COMP_ID,SYSTEMSTRING_IF_ID,SEVERITY_SEVERE, 12))
/*!< @brief Unknown encoding coding */


/** @brief Handle to SYSTEMSTRING objects. */
typedef  void* SYSTEMSTRING_Handle;

/** @brief NULL value for SYSTEMSTRING_Handle. */
#define SYSTEMSTRING_NULL_HANDLE ((SYSTEMSTRING_Handle) NULL)

/**   @brief Encodings for system strings.

      This is the encoding of byte arrays supplied to or extracted from
      a string object. The internal representation of the string in the object
      itself is an implementation issue.
*/
typedef enum SYSTEMSTRING_EncodingTag
{ 
	SYSTEMSTRING_ENCODING_UNDEF = 0,          
	SYSTEMSTRING_ENCODING_DVB,			/*!< @brief DVB string encoding. No SYSTEMSTRING will EVER have this type of encoding type, its only for creation purpose */
	SYSTEMSTRING_ENCODING_UTF8,         /*!< @brief UTF-8 string encoding. */
	SYSTEMSTRING_ENCODING_UTF16,        /*!< @brief UTF-16 string encoding. */
	SYSTEMSTRING_ENCODING_ISO_6937_DVB, /*!< @brief DVB superset of Latin alphabet.*/
	SYSTEMSTRING_ENCODING_ISO_8859_1,   /*!< @brief Latin Western European string encoding. */
	SYSTEMSTRING_ENCODING_ISO_8859_2,	/*!< @brief Latin East European string encoding.*/
	SYSTEMSTRING_ENCODING_ISO_8859_3,	/*!< @brief Latin South European string encoding.*/
	SYSTEMSTRING_ENCODING_ISO_8859_4,	/*!< @brief Latin North and North-East European string encoding.*/
	SYSTEMSTRING_ENCODING_ISO_8859_5,	/*!< @brief Latin/Cyrillic string encoding.*/
	SYSTEMSTRING_ENCODING_ISO_8859_6,   /*!< @brief Latin/Arabic string encoding. */
	SYSTEMSTRING_ENCODING_ISO_8859_7,	/*!< @brief Latin/Greek European string encoding.*/
	SYSTEMSTRING_ENCODING_ISO_8859_8,	/*!< @brief Latin/Hebrew European string encoding.*/
	SYSTEMSTRING_ENCODING_ISO_8859_9,   /*!< @brief Western European & Turkish string encoding. */
	SYSTEMSTRING_ENCODING_ISO_8859_10,	/*!< @brief North European string encoding.*/
	SYSTEMSTRING_ENCODING_ISO_8859_11,	/*!< @brief Thai string encoding.*/
	SYSTEMSTRING_ENCODING_ISO_8859_12,	/*!< @brief Indian string encoding.*/
	SYSTEMSTRING_ENCODING_ISO_8859_13,	/*!< @brief Baltic string encoding.*/
	SYSTEMSTRING_ENCODING_ISO_8859_14,  /*!< @brief Cetlic string encoding. */
	SYSTEMSTRING_ENCODING_ISO_8859_15,	/*!< @brief West European string encoding.*/
	SYSTEMSTRING_ENCODING_ISO_10646_1,  /*!< @brief Basic multilingual plane string encoding. */
	SYSTEMSTRING_ENCODING_BIG5_10646_1, /*!< @brief Traditional chinese encoding. */
	SYSTEMSTRING_ENCODING_UTF8_10646_1, /*!< @brief Basic multilingual plane encoding. */
	SYSTEMSTRING_ENCODING_KSC5601_1987,	/*!< @brief Korean string encoding.*/
	SYSTEMSTRING_ENCODING_GB_2312_1980,	/*!< @brief Simplified chinese character string encoding.*/
	SYSTEMSTRING_ENCODING_BASE64,       /*!< @brief Base64 encoding.*/
	SYSTEMSTRING_ENCODING_ASCII,        /*!< @brief ASCII or Raw encoding.*/
	SYSTEMSTRING_ENCODING_UNCHANGED,    /*!< @brief Keep original string encoding. ONLY to be used with SYSTEMSTRING_GetBytes method*/
	SYSTEMSTRING_ENCODING_UTF16_BE, 	/*!< @brief UTF-16 big endian string encoding.*/
	SYSTEMSTRING_ENCODING_UTF16_LE, 	/*!< @brief UTF-16 little endian string encoding.*/
	SYSTEMSTRING_ENCODING_LastValue             
} SYSTEMSTRING_Encoding;

/**   @brief SYSTEMSTRING objects compare result.

      This is the defferenet values for the result of comparison of
      two SYSTEMSTRING objects.
*/
typedef enum SYSTEMSTRING_CompareResultTag
{
    SYSTEMSTRING_COMPARE_RESULT_UNDEF = 0,
    SYSTEMSTRING_COMPARE_RESULT_EQUAL,      /*!< @brief Both the SYSTEMSTRING objects compared are equal. */
    SYSTEMSTRING_COMPARE_RESULT_GREATER,  /*!< @brief the second SYSTEMSTRING object is greater than the first one */
    SYSTEMSTRING_COMPARE_RESULT_LESSER,     /*!< @brief the second SYSTEMSTRING object is lesser than the first one. */
    SYSTEMSTRING_COMPARE_RESULT_LAST_VALUE
}SYSTEMSTRING_CompareResult;
/**   @brief SYSTEMSTRING character.
*/

typedef struct SYSTEMSTRING_CharacterTag
{
    uint8_t size;
    uint8_t bytes[SYSTEMSTRING_MAX_CHAR_LENGTH];
}SYSTEMSTRING_Character;


/** @cond PUBLIC_API */ 
/**   @brief Initialize the SYSTEMSTRING library.
      @retval #SYSTEMSTRING_STATUS_OK if successful, otherwise a failure code.

      Initialize SYSTEMSTRING library. This function must be called before
      using the SYSTEMSTRING interface functions.
*/
SYSTEM_STATUS SYSTEMSTRING_Init(void);

/**   @brief Terminate the SYSTEMSTRING library
      @retval #SYSTEMSTRING_STATUS_OK if successful, otherwise a failure code.

      Terminate the SYSTEMSTRING library.
*/
SYSTEM_STATUS SYSTEMSTRING_Term(void);


/**   @brief Create a string.
      @param[in] encodedString The byte representation of the string. {SIZENULL SIZECONST(256)}
      @param[in] byteLength The byte length of the byte representation.
      @param[in] encoding The encoding of the byte representation.
      @param[in] language The language of the byte representation.
      @param[in] clonable Flag indicating if the string can be cloned.
      @param[out] handle The handle of the newly created string. {HANDLE}
      @retval #SYSTEMSTRING_STATUS_OK if successful.
      @retval #SYSTEMSTRING_STATUS_NULL_POINTER if handle is null pointer.
      @retval #SYSTEMSTRING_STATUS_INVALID_PARAMETER if encoding,bytelength,
      encodedstring is invalid.
      @retval #SYSTEMSTRING_STATUS_NO_MEMORY if memory allocation for string fails.  
	  @retval #SYSTEMSTRING_STATUS_ENCODING_UNKNOWN if encoding is unknown.
	  @retval #SYSTEMSTRING_STATUS_ENCODING_NOT_SUPPORTED if encoding is not supported.

      Create a string object from a byte representation of the string
      in a given encoding.
      Control codes will be removed and respective indexes will be stored.

	  If the incoming string comes with a SYSTEMSTRING_ENCODING_DVB encoding, 
	  then this method will automatically convert it to the appropriate encoding. 			 
	  Caller shall then call SYSTEMSTRING_GetEncoding method to retrieve the actual encoding.
	  SYSTEMSTRING_ENCODING_UNCHANGED encoding type is not supported.
*/

SYSTEM_STATUS SYSTEMSTRING_Create(const uint8_t         *encodedString,
		                          uint8_t               byteLength,
		                          SYSTEMSTRING_Encoding encoding,
		                          SYSTEMLANG_ISO639     language,
		                          bool                  clonable,
                                  SYSTEMSTRING_Handle   *handle);
/**   @brief Create a long string.
      @param[in] encodedString The byte representation of the string. {SIZENULL SIZECONST(65536)}
      @param[in] byteLength The byte length of the byte representation.
      @param[in] encoding The encoding of the byte representation.
      @param[in] language The language of the byte representation.
      @param[in] clonable Flag indicating if the string can be cloned.
      @param[out] handle The handle of the newly created string. {HANDLE}
      @retval #SYSTEMSTRING_STATUS_OK if successful.
      @retval #SYSTEMSTRING_STATUS_NULL_POINTER if handle is null pointer.
      @retval #SYSTEMSTRING_STATUS_INVALID_PARAMETER if encoding,bytelength,
      encodedstring is invalid.
      @retval #SYSTEMSTRING_STATUS_NO_MEMORY if memory allocation for string fails.
	  @retval #SYSTEMSTRING_STATUS_ENCODING_UNKNOWN if encoding is unknown.
	  @retval #SYSTEMSTRING_STATUS_ENCODING_NOT_SUPPORTED if encoding is not supported.

      Create a long string object from a byte representation of the string
      in a given encoding.
      Control codes will be removed and respective indexes will be stored.
	  If the incoming string comes with a SYSTEMSTRING_ENCODING_DVB encoding, 
	  then this method will automatically convert it to the appropriate encoding. 			 
	  Caller shall then call SYSTEMSTRING_GetEncoding method to retrieve the actual encoding.
	  SYSTEMSTRING_ENCODING_UNCHANGED encoding type is not supported.

*/
SYSTEM_STATUS SYSTEMSTRING_CreateLong(const uint8_t         *encodedString,
		                              uint16_t               byteLength,
		                              SYSTEMSTRING_Encoding encoding,
		                              SYSTEMLANG_ISO639     language,
		                              bool                  clonable,
                                      SYSTEMSTRING_Handle   *handle);


/**   @brief Clone a string.
      @param[in] handle The handle of the string. {HANDLE}
      @param[out] clonedString The handle of the created string clone. {HANDLE}
      @retval #SYSTEMSTRING_STATUS_OK if successful.
      @retval #SYSTEMSTRING_STATUS_NULL_POINTER if handle is null pointer.
      @retval #SYSTEMSTRING_STATUS_INVALID_PARAMETER if encoding,bytelength,
      encodedstring is invalid.
      @retval #SYSTEMSTRING_STATUS_NO_MEMORY if memory allocation for string fails.

      Creates an identical copy of a string. The clone is not affected if the
      string it has been cloned from is subsequently destroyed, and must be
      itself destroyed when no longer required.
      An example of use is to preserve a string obtained from an object,
      after the object itself is destroyed.
*/
SYSTEM_STATUS SYSTEMSTRING_Clone(SYSTEMSTRING_Handle handle, 
                                 SYSTEMSTRING_Handle *clonedString);


/**   @brief Copy a SYSTEMSTRING from a buffer where it was transmitted or stored.
      @param[out] handle The handle of the string. {HANDLE}
      @param[in] buffer The buffer to recover the SYSTEMSTRING from.
                        {SIZEPARAM(bufferLength) SIZECONST(256)}
      @param[in,out] bufferLength The length of the buffer (in) and
                     the number of bytes read from the buffer (out).
      @retval #SYSTEMSTRING_STATUS_OK if successful.
      @retval #SYSTEMSTRING_STATUS_NULL_POINTER if handle is null.

      Copy a SYSTEMSTRING from a buffer where it was transmitted or stored.
*/
SYSTEM_STATUS SYSTEMSTRING_DeSerialize(SYSTEMSTRING_Handle *handle,
                                       const uint8_t *buffer,
                                       uint32_t *bufferLength);




/**   @brief Destroy a string.
      @param[in] handle The handle of the string. {HANDLE}
      @retval #SYSTEMSTRING_STATUS_OK if successful.
      @retval #SYSTEMSTRING_STATUS_NULL_POINTER if handle is null.
      @retval #SYSTEMSTRING_STATUS_FAILED if Destroy fails.

      Release the resources used by the string and invalidate its handle.
*/
SYSTEM_STATUS SYSTEMSTRING_Destroy(SYSTEMSTRING_Handle handle);


/**   @brief Get the size excluding null terminator in bytes of an encoding of the string.
      @param[in] handle The handle of the string. {HANDLE}
      @param[in] encoding The encoding of the byte representation.
      @param[out] byteLength The length of the byte representation in the given
                  encoding, excluding null terminator.
      @retval #SYSTEMSTRING_STATUS_OK if successful.
      @retval #SYSTEMSTRING_STATUS_NULL_POINTER if handle is null.
      @retval #SYSTEMSTRING_STATUS_NOT_IMPLEMENTED if requested encoding is not
      implemented.
	  @retval #SYSTEMSTRING_STATUS_INVALID_SEQ if string contains some ivalid sequence.

      Get the size excluding null terminator in bytes of an encoding of the string.
	  DVB control codes will not be reported.

	  In case original encoding is SYSTEMSTRING_ENCODING_ISO_6937_DVB and 
	  SYSTEMSTRING_ENCODING_UNCHANGED is required, then diacritics characters will 
	  count since they are coded as independent characters in this encoding.

      The conversion schemes supported here are:
	#SYSTEMSTRING_ENCODING_UTF8 		  Convert the string to UTF8.
	#SYSTEMSTRING_ENCODING_UTF16		  Convert the string to UTF16.
	#SYSTEMSTRING_ENCODING_UNCHANGED	  Keep original string encoding. 
	#SYSTEMSTRING_ENCODING_ISO_6937_DVB  Convert the string to ISO 6937 DVB
	#SYSTEMSTRING_ENCODING_ISO_8859_4	  Convert the string to ISO 8859 4
	#SYSTEMSTRING_ENCODING_ISO_8859_5	  Convert the string to ISO 8859 5
	#SYSTEMSTRING_ENCODING_ISO_8859_6	  Convert the string to ISO 8859 6
	#SYSTEMSTRING_ENCODING_ISO_8859_8	  Convert the string to ISO 8859 8
	#SYSTEMSTRING_ENCODING_ISO_8859_9	  Convert the string to ISO 8859 9
	  Any Other encoding value will return SYSTEMSTRING_INVALID_PARAMETER.
*/
SYSTEM_STATUS SYSTEMSTRING_GetByteLength(SYSTEMSTRING_Handle   handle,
					                     SYSTEMSTRING_Encoding encoding, 
                                         uint32_t              *byteLength);

/**   @brief Get the number of characters in the string.
      @param[in] handle The handle of the string. {HANDLE}
      @param[out] charLength The number of characters in the string.
      @retval #SYSTEMSTRING_STATUS_OK if successful.
      @retval #SYSTEMSTRING_STATUS_NULL_POINTER if handle is null.
      @retval #SYSTEMSTRING_STATUS_NOT_IMPLEMENTED if requested encoding is not
      implemented.
	  @retval #SYSTEMSTRING_STATUS_INVALID_SEQ if string contains some ivalid sequence.

      Get the number of characters in the string.
      If the string contains diacritics characters, they will not count as a 
      character on their own but will rather be combined with their respective
      successors.
      DVB control codes will not be reported either.
*/
SYSTEM_STATUS SYSTEMSTRING_GetCharacterLength(SYSTEMSTRING_Handle handle, 
                                              uint32_t            *charLength);

/**   @brief Get the encoding format of the string.
      @param[in] handle The handle of the string. {HANDLE}
      @param[out] encoding The encoding format of the string.
      @retval #SYSTEMSTRING_STATUS_OK if successful.
      @retval #SYSTEMSTRING_STATUS_NULL_POINTER if handle is null.

      Get the encoding format of the string.         
*/
SYSTEM_STATUS SYSTEMSTRING_GetEncoding(SYSTEMSTRING_Handle   handle, 
                                       SYSTEMSTRING_Encoding *encoding);

/**   @brief Get the language of the string.
      @param[in] handle The handle of the string. {HANDLE}
      @param[out] language The language of the string.
      @retval #SYSTEMSTRING_STATUS_OK if successful.
      @retval #SYSTEMSTRING_STATUS_NULL_POINTER if handle is null.

      Get the language of the string.
*/
SYSTEM_STATUS SYSTEMSTRING_GetLanguage(SYSTEMSTRING_Handle handle, 
                                       SYSTEMLANG_ISO639   *language);

/**   @brief Get the clonable attribute of the string.
      @param[in] handle The handle of the string. {HANDLE}
      @param[out] clonable The clonable attribute of the string.
      @retval #SYSTEMSTRING_STATUS_OK if successful.
      @retval #SYSTEMSTRING_STATUS_NULL_POINTER if handle is null.

      Get the clonable attribute of the string.
*/
SYSTEM_STATUS SYSTEMSTRING_IsClonable(SYSTEMSTRING_Handle handle, 
                                      bool                *clonable);

/**   @brief Get a byte representation of the string in a given encoding,without null terminator.
      @param[in] handle The handle of the string. {HANDLE}
      @param[in] encoding The encoding of the byte representation.
      @param[in] maxLength The length in bytes of the buffer where the byte representation is returned.
                 If the buffer is too small for the string, the returned string is
                 truncated to fit at a character boundary.
      @param[out] actualLength The actual length in bytes of the returned byte representation,
                 null terminator will not be included.
      @param[out] buffer The buffer where the byte representation of the string string is returned.
                   {SIZEPARAM(actualLength) SIZECONST(256)}
      @retval #SYSTEMSTRING_STATUS_OK if successful.
      @retval #SYSTEMSTRING_STATUS_NULL_POINTER if handle is null.
      @retval #SYSTEMSTRING_STATUS_NOT_IMPLEMENTED if requested encoding is not
      implemented.
	  @retval #SYSTEMSTRING_STATUS_INVALID_SEQ if string contains some ivalid sequence.

      Get a byte representation of the string in a given encoding,without null terminator.

	  DVB control codes will be stripped.
      In case original encoding is SYSTEMSTRING_ENCODING_ISO_6937_DVB and 
	  SYSTEMSTRING_ENCODING_UNCHANGED is required, then diacritics characters will
	  be reported since they are coded as single characters in this encoding,otherwise 
	  they will be combined with their respective successors.


      The conversion schemes supported here are:
	  #SYSTEMSTRING_ENCODING_UTF8		Convert the string to UTF8.
	  #SYSTEMSTRING_ENCODING_UTF16		Convert the string to UTF16.
	  #SYSTEMSTRING_ENCODING_UNCHANGED	Keep original string encoding. 
	  #SYSTEMSTRING_ENCODING_ISO_6937_DVB	Convert the string to ISO 6937 DVB
	  #SYSTEMSTRING_ENCODING_ISO_8859_4		Convert the string to ISO 8859 4
	  #SYSTEMSTRING_ENCODING_ISO_8859_5		Convert the string to ISO 8859 5
	  #SYSTEMSTRING_ENCODING_ISO_8859_6		Convert the string to ISO 8859 6
	  #SYSTEMSTRING_ENCODING_ISO_8859_8		Convert the string to ISO 8859 8
	  #SYSTEMSTRING_ENCODING_ISO_8859_9		Convert the string to ISO 8859 9
	  Any Other encoding value will return SYSTEMSTRING_INVALID_PARAMETER.
*/ 
 

SYSTEM_STATUS SYSTEMSTRING_GetBytes(SYSTEMSTRING_Handle handle,
				                    SYSTEMSTRING_Encoding encoding, 
                                    uint32_t              maxLength,
				                    uint32_t              *actualLength, 
                                    uint8_t               *buffer);
                         
/**   @brief Test if first character is greater than, less than or equal to, the second character.
      @param[in] char1 The first character
      @param[in] char2 The second character
      @param[in] encoding The encoding of the string 
      @param[in] language The language of the string 
      @param[out] result It will tell whether first character  is greater, less or equal.
      @retval #SYSTEMSTRING_STATUS_OK if successful.
      @retval #SYSTEMSTRING_STATUS_NULL_POINTER if the pointer is null.
      @retval #SYSTEMSTRING_STATUS_INVALID_PARAMETER if the parameters passed are invalid.
      @retval #SYSTEMSTRING_STATUS_FAILED if Compare fails.

      Test if second SYSTEMSTRING object is greater, less or equal.
*/

SYSTEM_STATUS SYSTEMSTRING_CharacterCompare( SYSTEMSTRING_Character char1,
		                             SYSTEMSTRING_Character char2,
		                             SYSTEMSTRING_Encoding encoding,
		                             SYSTEMLANG_ISO639  language,
		                             int *result) ;

 
/**   @brief Get the character at the given index in the systemstring.
       @param[in] handle The handle of the string. {HANDLE}
       @param[in] index index at which the character is requested for 
       @param[out] character character at the index
       @retval #SYSTEMSTRING_STATUS_OK if successful.
       @retval #SYSTEMSTRING_STATUS_NULL_POINTER if handle is null.
       @retval #SYSTEMSTRING_STATUS_FAILED if the call fails.
 */
 
SYSTEM_STATUS SYSTEMSTRING_GetCharacterAt(SYSTEMSTRING_Handle handle, uint32_t position, SYSTEMSTRING_Character *character);

/**   @brief Get the buffer length needed for a serialization.
      @param[in] handle The handle of the string. {HANDLE}
      @param[out] size size of buffer needed.
      @retval #SYSTEMSTRING_STATUS_OK if successful.
      @retval #SYSTEMSTRING_STATUS_NULL_POINTER if handle is null.

      Get the buffer length needed for a serialization.
*/
SYSTEM_STATUS SYSTEMSTRING_GetSerializedSize(SYSTEMSTRING_Handle handle,
                                             uint32_t *size);

/**   @brief Copy a SYSTEMSTRING to a buffer for transmission or storage.
      @param[in] handle The handle of the string. {HANDLE}
      @param[in] buffer The buffer to store the SYSTEMSTRING in.
                        {SIZEPARAM(bufferLength) SIZECONST(256)}
      @param[in,out] bufferLength The length of the buffer (in) and
                     the number of bytes written to the buffer (out).
      @retval #SYSTEMSTRING_STATUS_OK if successful.
      @retval #SYSTEMSTRING_STATUS_NULL_POINTER if handle is null.

      Copy a SYSTEMSTRING to a buffer for transmission or storage.
*/
SYSTEM_STATUS SYSTEMSTRING_Serialize(SYSTEMSTRING_Handle handle,
                                     uint8_t *buffer,
                                     uint32_t *bufferLength);


/**   @brief Test if two SYSTEMSTRING objects are equal.
      @param[in] handle1 The handle of the first string. {HANDLE}
      @param[in] handle2 The handle of the second string. {HANDLE}
      @param[out] equals true if strings are equal, false otherwise.
      @retval #SYSTEMSTRING_STATUS_OK if successful.
      @retval #SYSTEMSTRING_STATUS_NULL_POINTER if handle1 and handle2 is null.

      Test if two SYSTEMSTRING objects are equal.
*/
SYSTEM_STATUS SYSTEMSTRING_Equals(SYSTEMSTRING_Handle handle1,SYSTEMSTRING_Handle handle2, bool *equals);

/**   @brief Test if first SYSTEMSTRING object is greater, less or equal.
      @param[in] handle1 The handle of the first string. {HANDLE}
      @param[in] handle2 The handle of the second string. {HANDLE}
      @param[in] language The language of the string
      @param[out] result It will tell whether first SYSTEMSTRING object is greater, less or equal.
      @retval #SYSTEMSTRING_STATUS_OK if successful.
      @retval #SYSTEMSTRING_STATUS_NULL_POINTER if handle1 handle2 or result is null.
      @retval #SYSTEMSTRING_STATUS_FAILED if Compare fails.

      Test if second SYSTEMSTRING object is greater, less or equal.
*/
SYSTEM_STATUS SYSTEMSTRING_Compare(SYSTEMSTRING_Handle handle1,  SYSTEMSTRING_Handle handle2,
                             SYSTEMLANG_ISO639 language, SYSTEMSTRING_CompareResult *result);

/**   @brief Get the count of emphasized parts in the given string.
      @param[in]   handle The handle of the string to parse.
      @param[out] count The number of emphasized sub strings in the string, might be zero.
      @retval #SYSTEMSTRING_STATUS_OK if successful, otherwise a failure code.
	  @retval #SYSTEMSTRING_STATUS_INVALID_PARAMETER if parameters are wrong.
	  @retval #SYSTEMSTRING_STATUS_NULL_POINTER if handle is null pointer.


      Get the number of sub strings that are placed between the emphasis characters within the string
*/
SYSTEM_STATUS SYSTEMSTRING_GetEmphasizedStringsCount(SYSTEMSTRING_Handle handle, uint8_t *count);

/**   @brief Get the size in bytes of an encoding of the emphasized string.
      @param[in]  handle The handle of the string. 
      @param[in]  emph_index Position of the sub string within the string. Must be 
				  between O and (EmphasizedStringsNumber-1)
      @param[in]  encoding The encoding of the desired byte representation.
      @param[out] byteLength The length of the byte representation in the given
                  encoding, including the terminator.

      @retval #SYSTEMSTRING_STATUS_OK if successful, otherwise a failure code.
	  @retval #SYSTEMSTRING_STATUS_INVALID_PARAMETER if parameters are wrong.
	  @retval #SYSTEMSTRING_STATUS_NULL_POINTER if handle is null pointer.
	  @retval #SYSTEMSTRING_STATUS_NO_MEMORY if memeory allocation for string fails.
	  @retval #SYSTEMSTRING_STATUS_INVALID_SEQ if string contains some ivalid sequence.

      Get the size in bytes of an encoding of the sub string.
      DVB control codes will not be reported.
      In case original encoding is SYSTEMSTRING_ENCODING_ISO_6937_DVB and 
      SYSTEMSTRING_ENCODING_UNCHANGED is required, then diacritics characters will
      count since they are coded as independent characters in this encoding.
	  
      Only three conversion schemes are supported here, namely:
	  #SYSTEMSTRING_ENCODING_UTF8		Byte length of the string coded as UTF8
	  #SYSTEMSTRING_ENCODING_UTF16		Byte length of the string coded as UTF16
	  #SYSTEMSTRING_ENCODING_UNCHANGED	Byte length of the string in its original 		   encoding
      Any Other encoding value will return SYSTEMSTRING_INVALID_PARAMETER.
*/
SYSTEM_STATUS SYSTEMSTRING_GetEmphasizedByteLengthAt(SYSTEMSTRING_Handle handle,
						                             uint8_t emph_index,
													 SYSTEMSTRING_Encoding encoding,
				                   					 uint32_t *byteLength);


/**   @brief Get the emphasized part located at the given position.
      @see SYSTEMSTRING_GetemphasizedStringsNumber
      @param[in]  handle The handle of the string to parse. 
      @param[in]  emph_index Position of the sub string within the string. Must be 
		  between O and (EmphasizedStringsNumber-1)
      @param[in]  encoding The encoding of the byte representation.
      @param[in]  maxLength The length in bytes of the buffer where the byte 
	  representation is returned. If the buffer is too small for the string, 
	  the returned string is truncated to fit at a character boundary.
      @param[out] actualLength The actual length in bytes of the returned byte representation,
				  including the terminator.
      @param[out] buffer The buffer where the byte representation of the string is returned.
      @retval #SYSTEMSTRING_STATUS_OK if successful, otherwise a failure code.
	  @retval #SYSTEMSTRING_STATUS_INVALID_PARAMETER if parameters are wrong.
	  @retval #SYSTEMSTRING_STATUS_NULL_POINTER if handle is null pointer.
	  @retval #SYSTEMSTRING_STATUS_NO_MEMORY if memeory allocation for string fails.
	  @retval #SYSTEMSTRING_STATUS_INVALID_SEQ if string contains some ivalid sequence.

      Get a byte representation of the sub string in a given encoding.
      DVB control codes will be stripped.

      In case original encoding is SYSTEMSTRING_ENCODING_ISO_6937_DVB and 
      SYSTEMSTRING_ENCODING_UNCHANGED is required, then diacritcs characters will 
	  be reported since they are coded as single characters in this encoding,
	  otherwise they will be combined with their respective successors.

	  Only three conversion schemes are supported here, namely:
	  #SYSTEMSTRING_ENCODING_UTF8		Convert the string to UTF8.
	  #SYSTEMSTRING_ENCODING_UTF16		Convert the string to UTF16.
	  #SYSTEMSTRING_ENCODING_UNCHANGED	Keep container string encoding. 
	  Any Other encoding value will return SYSTEMSTRING_INVALID_PARAMETER.
*/
SYSTEM_STATUS SYSTEMSTRING_GetEmphasizedBytesAt(
						 SYSTEMSTRING_Handle handle,
						 uint8_t emph_index,
						 SYSTEMSTRING_Encoding encoding,
						 uint32_t maxLength,
						 uint32_t *actualLength,
						 uint8_t             	*buffer);

/** @endcond */ 

/** @cond PRIVATE_API */  
/**  @brief Returns component version string
  *  @param[out] pStaticVersionString null terminated version string 
  *  
  *	 @retval #SYSTEMSTRING_STATUS_OK if success
  *
  *  Retrieves the standard component's version string, whose length cannot 
  *  exceed COMPONENT_MAX_VERSION_STRING_LENGTH
  */
SYSTEM_STATUS SYSTEMSTRING_GetVersionString(char *pStaticVersionString);

/**   @brief converts the string (of a given handle) to upper case and provides the handle for the same.
        @param[in]  handle The handle of the string.
        @param[out] uppercaseString The handle of the string converted to uppercase

        @retval #SYSTEMSTRING_STATUS_OK if successful, otherwise a failure code.
        @retval #SYSTEMSTRING_STATUS_NULL_POINTER if handle is null pointer.
        @retval #SYSTEMSTRING_STATUS_NO_MEMORY if memeory allocation for string fails.
        @retval #SYSTEMSTRING_STATUS_INVALID_PARAMETER if encoding of the given string is wrong.
        @retval #SYSTEMSTRING_STATUS_FAILED if any other failures.

        In case the encoding is in SYSTEMSTRING_ENCODING_UTF8 it will convert the string into uppercase.
        Currently only one encoding is supported.
        Any Other encoding value will return SYSTEMSTRING_INVALID_PARAMETER.
*/

SYSTEM_STATUS SYSTEMSTRING_ConvertToUpper(SYSTEMSTRING_Handle handle,
                                        SYSTEMSTRING_Handle *uppercaseString);

/** @endcond */  


/* Debug versions for memory allocation debug */

/* @} */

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

#endif	       /* SYSTEMSTRING_H_ */
  

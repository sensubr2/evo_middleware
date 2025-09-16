/*
    Copyright (c) NDS Limited 2006
 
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

#include "system_common.h"
#include "systemlang.h"

/**
 * @mainpage SYSTEMSTRING Library
 *
 * A library to handle strings as objects and to convert to/from different
 * string encodings.
 *
 * @author David Rhodes
 * @version 1.1.0
 * @date 04/27/2006
 *
 * @file systemstring.h
 * @brief System-wide String Library
 *
 */


/** 
 * @defgroup SYSTEMSTRING SYSTEMSTRING
 * 
 * The SYSTEMSTRING class represents a string.
 * Once a string is created, it is immutable.
 * 
 * @{
 */

#define SYSTEMSTRING_IF_ID     (1)

/**
 Success or failure values for exit status of SYSTEMSTRING methods.
*/
#define SYSTEMSTRING_STATUS_OK     (SYSTEM_MAKE_COMPONENT_STATUS(SYSTEMSTRING_COMP_ID, SYSTEMSTRING_IF_ID, SEVERITY_NONE,    0))
/*!< @brief Success status for SYSTEMSTRING */
#define SYSTEMSTRING_STATUS_FAILED (SYSTEM_MAKE_COMPONENT_STATUS(SYSTEMSTRING_COMP_ID, SYSTEMSTRING_IF_ID, SEVERITY_SEVERE,  1))
/*!< @brief Failure status for SYSTEMSTRING */
#define SYSTEMSTRING_STATUS_NO_MEMORY (SYSTEM_MAKE_COMPONENT_STATUS(SYSTEMSTRING_COMP_ID, SYSTEMSTRING_IF_ID, SEVERITY_SEVERE,  2))
/*!< @brief No more memory available */
#define SYSTEMSTRING_STATUS_NOT_CLONABLE (SYSTEM_MAKE_COMPONENT_STATUS(SYSTEMSTRING_COMP_ID, SYSTEMSTRING_IF_ID, SEVERITY_SEVERE,  3))
/*!< @brief String was created with clonable attribute set to false */
#define SYSTEMSTRING_STATUS_INVALID_PARAMETER (SYSTEM_MAKE_COMPONENT_STATUS(SYSTEMSTRING_COMP_ID, SYSTEMSTRING_IF_ID, SEVERITY_SEVERE,  4))
/*!< @brief Buffer too small */
#define SYSTEMSTRING_STATUS_BUFFER_TOO_SMALL  (SYSTEM_MAKE_COMPONENT_STATUS(SYSTEMSTRING_COMP_ID, SYSTEMSTRING_IF_ID, SEVERITY_SEVERE,  5))
/*!< @brief Buffer too small */
#define SYSTEMSTRING_STATUS_NOT_IMPLEMENTED   (SYSTEM_MAKE_COMPONENT_STATUS(SYSTEMSTRING_COMP_ID, SYSTEMSTRING_IF_ID, SEVERITY_SEVERE,  9))
/*!< @brief Invalid parameter */

/**   @brief Handle to SYSTEMSTRING objects. */
typedef uint32_t SYSTEMSTRING_Handle;

/**   @brief Encodings for system strings.

      This is the encoding of byte arrays supplied to or extracted from
      a string object. The internal representation of the string in the object
      itself is an implementation issue.
*/
typedef enum SYSTEMSTRING_EncodingTag
{ SYSTEMSTRING_ENCODING_UNDEF = 0,            /*!< @brief Undefined */
	SYSTEMSTRING_ENCODING_DVB,                /*!< @brief DVB string encoding */
	SYSTEMSTRING_ENCODING_UTF8,               /*!< @brief UTF-8 string encoding */
	SYSTEMSTRING_ENCODING_UTF16,              /*!< @brief UTF-16 string encoding */
	SYSTEMSTRING_ENCODING_ISO_8859_1,         /*!< @brief Latin1 Western European string encoding */
	SYSTEMSTRING_ENCODING_ISO_8859_6,         /*!< @brief Latin/Arabic string encoding */
	SYSTEMSTRING_ENCODING_LastValue           /*!< @brief last value */
} SYSTEMSTRING_Encoding;

/**   @brief Create a string
      @param[in] encodedString The byte representation of the string
      @param[in] byteLength The byte length of the byte representation
      @param[in] encoding The encoding of the byte representation
      @param[in] language The language of the byte representation
      @param[in] clonable Flag indicating if the string can be cloned
      @param[out] handle The handle of the newly created string
      @return SYSTEMSTRING_STATUS_OK if successful, otherwise a failure code
      
      Create a string object from a byte representation of the string
      in a given encoding.
*/
SYSTEM_STATUS SYSTEMSTRING_Create(uint8_t *encodedString/* \XRPC IN */,
				  uint8_t byteLength,
				  SYSTEMSTRING_Encoding encoding,
				  SYSTEMLANG_ISO639 language,
				  bool clonable, SYSTEMSTRING_Handle *handle/* \XRPC OUT */);

/**   @brief Destroy a string
      @param[in] handle The handle of the string
      @return SYSTEMSTRING_STATUS_OK if successful, otherwise a failure code

      Release the resources used by the string and invalidate its handle.
*/
SYSTEM_STATUS SYSTEMSTRING_Destroy(SYSTEMSTRING_Handle handle);

/**   @brief Clone a string
      @param[in] handle The handle of the string
      @param[out] clone The handle of the created string clone
      @return SYSTEMSTRING_STATUS_OK if successful, otherwise a failure code

      Creates an identical copy of a string. The clone is not affected if the
      string it has been cloned from is subsequently destroyed, and must be
      itself destroyed when no longer required.
      An example of use is to preserve a string obtained from an object,
      after the object itself is destroyed.
*/
SYSTEM_STATUS SYSTEMSTRING_Clone(SYSTEMSTRING_Handle handle, SYSTEMSTRING_Handle *clone/* \XRPC OUT */);

/**   @brief Get the size in bytes of an encoding of the string
      @param[in] handle The handle of the string
      @param[in] encoding The encoding of the byte representation
      @param[out] byteLength The length of the byte representation in the given
                  encoding, including the terminator.
      @return  SYSTEMSTRING_STATUS_OK if successful, otherwise a failure code

      Get the size in bytes of an encoding of the string
*/
SYSTEM_STATUS SYSTEMSTRING_GetByteLength(SYSTEMSTRING_Handle handle,
					 SYSTEMSTRING_Encoding encoding, uint32_t *byteLength/* \XRPC OUT */);

/**   @brief Get the number of characters in the string
      @param[in] handle The handle of the string
      @param[out] charLength The number of characters in the string
      @return SYSTEMSTRING_STATUS_OK if successful, otherwise a failure code

      Get the number of characters in the string.
*/
SYSTEM_STATUS SYSTEMSTRING_GetCharacterLength(SYSTEMSTRING_Handle handle, uint32_t *charLength/* \XRPC OUT */);

/**   @brief Get the encoding format of the string
      @param[in] handle The handle of the string
      @param[out] encoding The encoding format of the string
      @return SYSTEMSTRING_STATUS_OK if successful, otherwise a failure code

      Get the encoding format of the string.
*/
SYSTEM_STATUS SYSTEMSTRING_GetEncoding(SYSTEMSTRING_Handle handle, SYSTEMSTRING_Encoding *encoding/* \XRPC OUT */);

/**   @brief Get the language of the string
      @param[in] handle The handle of the string
      @param[out] language The language of the string
      @return SYSTEMSTRING_STATUS_OK if successful, otherwise a failure code

      Get the language of the string.
*/
SYSTEM_STATUS SYSTEMSTRING_GetLanguage(SYSTEMSTRING_Handle handle, SYSTEMLANG_ISO639 *language/* \XRPC OUT */);

/**   @brief Get the clonable attribute of the string
      @param[in] handle The handle of the string
      @param[out] clonable The clonable attribute of the string
      @return SYSTEMSTRING_STATUS_OK if successful, otherwise a failure code

      Get the clonable attribute of the string.
*/
SYSTEM_STATUS SYSTEMSTRING_IsClonable(SYSTEMSTRING_Handle handle, bool *clonable/* \XRPC OUT */);

/**   @brief Get a byte representation of the string in a given encoding
      @param[in] handle The handle of the string
      @param[in] encoding The encoding of the byte representation
      @param[in] maxLength The length in bytes of the buffer where the byte representation is returned
                 If the buffer is too small for the string, the returned string is
                 truncated to fit at a character boundary
      @param[out] actualLength The actual length in bytes of the returned byte representation,
                  including the terminator
      @param[out] buffer The buffer where the byte representation of the string string is returned
      @return SYSTEMSTRING_STATUS_OK if successful, otherwise a failure code.

      Get a byte representation of the string in a given encoding.
*/
SYSTEM_STATUS SYSTEMSTRING_GetBytes(SYSTEMSTRING_Handle handle,
				    SYSTEMSTRING_Encoding encoding, uint32_t maxLength,
				    uint32_t *actualLength/* \XRPC OUT */, uint8_t *buffer/* \XRPC SIZECONST(1024)*/);

/**   @brief Copy a SYSTEMSTRING to a buffer for transmission or storage
      @param[in] handle The handle of the string
      @param[in] buffer The buffer to store the SYSTEMSTRING in
      @param[in out] bufferLength The length of the buffer (in) and
                     the number of bytes written to the buffer (out)
      @return SYSTEMSTRING_STATUS_OK if successful, otherwise a failure code.

      Copy a SYSTEMSTRING to a buffer for transmission or storage.
*/
SYSTEM_STATUS SYSTEMSTRING_Serialize(SYSTEMSTRING_Handle handle,
                                     uint8_t *buffer/* \XRPC OUT SIZECONST(1024) */,
                                     uint32_t *bufferLength /* \XRPC IN OUT */);

/**   @brief Copy a SYSTEMSTRING from a buffer where it was transmitted or stored
      @param[out] handle The handle of the string
      @param[in] buffer The buffer to recover the SYSTEMSTRING from
      @param[in out] bufferLength The length of the buffer (in) and
                     the number of bytes read from the buffer (out)
      @return SYSTEMSTRING_STATUS_OK if successful, otherwise a failure code.

      Copy a SYSTEMSTRING from a buffer where it was transmitted or stored.
*/
SYSTEM_STATUS SYSTEMSTRING_DeSerialize(SYSTEMSTRING_Handle *handle/* \XRPC OUT */,
                                       uint8_t *buffer/* \XRPC IN SIZECONST(1024) */,
                                       uint32_t *bufferLength/* \XRPC IN OUT */);

/* @} */

#endif	       /* SYSTEMSTRING_H_ */
  

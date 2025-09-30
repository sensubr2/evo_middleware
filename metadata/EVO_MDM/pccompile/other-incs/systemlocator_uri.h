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

* Project Name  :   Darwin 
* Module Name   :   SYSTEMLOCATOR   
* Filename      :   systemlocator_uri.h
* Author        :   N. Garbett 
* Creation Date :   7th June 2006
* Description:  :   This file contains the functional prototypes and
                    definitions necessary to support the 
                    system locator private URI interfaces


    Change History
    
    Date        Author      Description
    07/06/06    N. Garbett  Initial File 

*************************************************************************/

/** \addtogroup SYSTEMLOCATOR
  * \{
  */
  /** \defgroup SYSTEMLOCATOR_URI
    *
    */
  
  /**
    * \addtogroup SYSTEMLOCATOR_URI
    * \{
    */

#ifndef SYSLOC_URI_H
#define SYSLOC_URI_H

#ifdef __cplusplus
extern "C" {
#endif


/** @brief  Number of chars used to represent a % encoded string */
#define  PERCENT_ENCODED_CHAR_SIZE 3U


/** @brief Enumerated type defining if the possible types of URI being processed by the system
  */
typedef enum {
    NDS_URI = 0,
    FILE_URI,
    GENERIC_URI,
    DVBSI_URI,
    VODSERVICE_URI,
    VODASSET_URI,
    ILLEGAL_URI,
    LAST_URI_TYPE
} SYSTEMLOCATOR_URI_Type;



/** 
    Allocate local block of scratch pad memory for use by the URI functions.
    Max size that an encoded string can take is Max Locator size * 3 + terminator
   
 @return SYSTEMLOCATOR_STATUS_OK if successful, otherwise a failure code.    
*/
SYSTEM_STATUS SYSTEMLOCATOR_initUriMem(void);

/**
    De-allocate local block of scratch pad memory used by the URI functions.

 @return SYSTEMLOCATOR_STATUS_OK if successful, otherwise a failure code.
*/
SYSTEM_STATUS SYSTEMLOCATOR_termUriMem(void);


/** Create a new locator from an external File URI representation 

 @param[in] external_representation - string that containes the URI NDS external representation
 @param[out] handle - a pointer to a location where the the newly created locators
                      handle is wrtitten
 @return SYSTEMLOCATOR_STATUS_OK if successful, otherwise a failure code.
*/

SYSTEM_STATUS SYSTEMLOCATOR_CreateLocatorFromFileURI(const uint8_t *external_representation, 
                                                  SYSTEMLOCATOR_Handle* handle);

/** Create a new locator from an external Generic URI  representation 

 @param[in] external_representation - string that containes the URI NDS external representation
 @param[out] handle - a pointer to a location where the the newly created locators
                      handle is wrtitten
 @param[in] ObjectType - Type of locator to create, this can be any locator type that stores
                         the uri in the SYSTEMLOCATOR_PROPID_S_URI field.
 @return SYSTEMLOCATOR_STATUS_OK if successful, otherwise a failure code.
*/

SYSTEM_STATUS SYSTEMLOCATOR_CreateLocatorFromGenericURI(const uint8_t *external_representation, 
                                                  SYSTEMLOCATOR_Handle* handle,
                                                  SYSTEMLOCATOR_Type ObjectType);


/** Create a new locator from an external DVB SI URI  representation 

 @param[in] external_representation - string that containes the URI NDS external representation
 @param[out] handle - a pointer to a location where the the newly created locators
                      handle is wrtitten
 @return SYSTEMLOCATOR_STATUS_OK if successful, otherwise a failure code.
*/

SYSTEM_STATUS SYSTEMLOCATOR_CreateLocatorFromDvbsiURI(const uint8_t *external_representation, 
                                                  SYSTEMLOCATOR_Handle* handle);



/** Create a new locator from an NDS "locator" URI representation 

 @param[in] external_representation - string that containes the URI NDS external representation
 @param[out] handle - a pointer to a location where the the newly created locators
                      handle is wrtitten
 @return SYSTEMLOCATOR_STATUS_OK if successful, otherwise a failure code.
*/

SYSTEM_STATUS SYSTEMLOCATOR_CreateLocatorFromLocatorUri(const char *external_representation, 
                                                 SYSTEMLOCATOR_Handle *handle);
    

/**
 Determine which type of URI has been received.

 @param[in] external_representation - A null terminated ASCII string containing
                                      the external representation of the locator.
 @return The type of URI received.
*/
SYSTEMLOCATOR_URI_Type SYSTEMLOCATOR_getTypeOfURI(const uint8_t *external_representation);


/** Takes a string from a URI and inserts it into the appropriate locator
   
 @param[in] * inputStringPtr - pointer to URI data string to be decoded and written
 @param[in] propertyId - propertyId into which the string must be written 
 @param[in] *locatorPtr - Pointer to the locator which is being modifiedlength of input string being written 
 @param[in] inputStringLength - length of string pointed at by inputStringPtr
 @return SYSTEMLOCATOR_STATUS_OK else returns an error condition
*/
SYSTEM_STATUS SYSTEMLOCATOR_writeUriToLocator(const uint8_t * const inputStringPtr, SYSTEMLOCATOR_Propid propertyId, uint8_t * locatorPtr, uint16_t inputStringLength);

/**  
    Copy the the specified string into the designated buffer, converting any 
    percent encoded characters to ASCII. Decoded string is null terminated so 
    buffer must be one bigger than input buffer
    
 @param[in] stringPtr - pointer to the start of the string to be processed
 @param[in] stringLength - length of the string to be processed
 @param[out] outputBufferPtr - pointer to output buffer where the decoded string is written
 @param[in] OutputBufferLength - length of the output buffer
 @return SYSTEMLOCATOR_STATUS_OK if successful, otherwise a failure code.
  */

SYSTEM_STATUS SYSTEMLOCATOR_DecodeURIString(const uint8_t* stringPtr,
                                            uint32_t stringLength,
                                            uint8_t* outputBufferPtr,
                                            uint32_t outputBufferLength);


/** Return the external representation size of the buffer 

 @param[in] locatorPtr - pointer to the internal buffer
 @param[out] size - size of the external representation
 @return SYSTEMLOCATOR_STATUS_OK if successful, otherwise a failure code.
*/

SYSTEM_STATUS SYSTEMLOCATOR_GetUriSize(const uint8_t* const locatorPtr,
                                                          uint32_t* size);



/**  
    Work how out big a buffer i srequired to store the specified string taking into account any 
    URI reserved characters which need storing in % encoded format 
    
 @param[in] stringPtr - pointer to the start of the string to be processed
 @param[in] stringLength - length of the string to be processed
 @param[out] encodedStringLengthPtr - Length of the buffer required to hold the encoded string is written through this
 @return SYSTEMLOCATOR_STATUS_OK if successful, otherwise a failure code.
  */

SYSTEM_STATUS SYSTEMLOCATOR_GetURIEncodedStringSize(const uint8_t* const stringPtr,
                                                       uint32_t stringLength,
                                                       uint32_t* encodedStringLengthPtr);



/** Return the URI representation of the specified locator 

 @param[in] locatorPtr - pointer to the internal buffer
 @param[in] max_size - maximum size of the buffer
 @param[out] external_representation - pointer to the string that represent the external representation

 @return SYSTEMLOCATOR_STATUS_OK if successful, otherwise a failure code.
*/

SYSTEM_STATUS SYSTEMLOCATOR_CreateUriFromLocator(const uint8_t* const locatorPtr,
                                                      uint32_t max_size,
                                                      uint8_t *external_representation);



/**  
    Copy the the specified string into the designated buffer, converting any 
    URI reserved characters into percent encoded form.  
    Output buffer is checked against output string to ensure that output string does not write outside of buffer.
    
 @param[in] stringPtr - pointer to the start of the string to be processed
 @param[in] stringLength - length of the string to be processed
 @param[out] encodedoutputBufferPtr - pointer to output buffer where the decoded string is written
 @param[in,out] encodedBufferLength - length of the output buffer. On return, this is the length of the encoded data.
 @return pointer to end of buffer if successful else return NULL.
  */

uint8_t* SYSTEMLOCATOR_EncodeStringAsURI(const uint8_t* const stringPtr,
                                                       uint32_t stringLength,
                                                       uint8_t* encodedBufferPtr,
                                                       uint32_t *encodedBufferLength);



#ifdef __cplusplus
}
#endif
/** 
  * \}
  */
/** 
  * \}
  */

#endif /* End URI header */


/******************************************************************************
*   Copyright (c) NDS Limited 2009
* 
*   P R O P R I E T A R Y & C O N F I D E N T I A L
*  
*   The copyright of this code and related documentation together with
*   any other associated intellectual property rights are vested in
*   NDS Limited and may not be used except in accordance with the terms
*   of the licence that you have entered into with NDS Limited.
*   Use of this material without an express licence from NDS Limited
*   shall be an infringement of copyright and any other intellectual
*   property rights that may be incorporated with this material.
*******************************************************************************
*
* Project Name  :   Darwin 
* Module Name   :   SYSTEMLOCATOR   
*/

/** \addtogroup SYSTEMLOCATOR
  * \{
  */
  /** \defgroup SYTEMLOCATOR_INTERNAL
     *
     */
   
   /**
     * \addtogroup SYTEMLOCATOR_INTERNAL
     * \{
     */

#ifdef __cplusplus
extern "C" {
#endif

#ifndef _SYSLOC_INTERNAL_H_
#define _SYSLOC_INTERNAL_H_

#include "systemlocator.h"
#include "systemutil_handle.h"
#include "memman_api.h"
#include "diag_log.h"


/*****************************************************************************************/
/******************** LOCATOR DEFINITION **************************************************/
/*****************************************************************************************/

/* The internal structure of the locator buffer is:

    |<----------------------------------------- MAX OBJ SIZE ------------------------------------------>|
 byte    0       1        2        3     4     5    ...         ...                LAST byte
    ----------------------------------------------------------------------------------------------------
    |  Ver.  | Prot. | Obj Type |     |     |     |     |                   | Reserved byte for checksum|
    ----------------------------------------------------------------------------------------------------
    |<--------- Header -------->|<----- Descriptor ---->|<- Variable data ->|<------------------------->| */


/** @brief Maximum number of supported protocols and objects
  */
#define SYSTEMLOCATOR_MAX_NUM_PROTOCOL SYSTEMLOCATOR_MAX_NUM_PROTOCOLS
#define SYSTEMLOCATOR_MAX_NUM_OBJECTS  (SYSTEMLOCATOR_TYPE_MAX_NUM_OBJ_TYPES + 3U) /* object 7 missing 
                                                                                      object 15 missing 
                                                                                      object 19 missing,
                                                                                       so add 3 in to make array righth size */
  
 /** @brief Hex base for string conversions.
  */
#define HEX 16

 /** @brief URI scheme preamble
  */
#define SYSTEMLOCATOR_NDS_URI_PREAMBLE       "locator:"
#define SYSTEMLOCATOR_FILE_URI_PREAMBLE      "file://"
#define SYSTEMLOCATOR_DVB_URI_PREAMBLE       "dvb://"
#define SYSTEMLOCATOR_VODSERVICE_URI_PREAMBLE "vodservice://"
#define SYSTEMLOCATOR_VODASSET_URI_PREAMBLE  "vod://"

/** @brief URI scheme preamble Length
  */
#define SIZEOF_SYSTEMLOCATOR_NDS_URI_PREAMBLE       (strlen(SYSTEMLOCATOR_NDS_URI_PREAMBLE))
#define SIZEOF_SYSTEMLOCATOR_FILE_URI_PREAMBLE      (strlen(SYSTEMLOCATOR_FILE_URI_PREAMBLE))
#define SIZEOF_SYSTEMLOCATOR_DVB_URI_PREAMBLE       (strlen(SYSTEMLOCATOR_DVB_URI_PREAMBLE))
#define SIZEOF_SYSTEMLOCATOR_VODSERVICE_URI_PREAMBLE       (strlen(SYSTEMLOCATOR_VODSERVICE_URI_PREAMBLE))
#define SIZEOF_SYSTEMLOCATOR_VODASSET_URI_PREAMBLE  (strlen(SYSTEMLOCATOR_VODASSET_URI_PREAMBLE))

/**@brief Mutex macro definitions
 */
extern SYSTEMUTIL_THR_Mutex_t SYSTEMLOCATOR_criticalSessionMutex;
extern bool            SYSTEMLOCATOR_initialised;

#define SYSTEMLOCATOR_ENTERING_CRITICAL_SESSION()   do{\
                                                        (void)SYSTEMUTIL_THR_MutexLock(&SYSTEMLOCATOR_criticalSessionMutex);\
                                                    }\
                                                    while(0)

#define SYSTEMLOCATOR_LEAVING_CRITICAL_SESSION()    do{\
                                                        (void)SYSTEMUTIL_THR_MutexUnlock(&SYSTEMLOCATOR_criticalSessionMutex);\
                                                    }\
                                                    while(0)
/**@brief Memory pool definitions
 */
extern MEMMAN_API_MemoryPoolHandle* SYSTEMLOCATOR_memoryPool;

/**@brief Memory macro definitions
 */
#define SYSTEMLOCATOR_MEM_OBJECT_OF(handle)     (void *)(handle)
#define SYSTEMLOCATOR_MEM_ALLOC(size)           MEMMAN_API_AllocStaticP(SYSTEMLOCATOR_memoryPool, (uint32_t)size)
#define SYSTEMLOCATOR_MEM_FREE(handle)          MEMMAN_API_FreeStaticP(SYSTEMLOCATOR_memoryPool, (void *)handle)
#define SYSTEMLOCATOR_MEM_LOCK(handle)          do\
                                                {\
                                                    /* No Action */\
                                                }\
                                                while(0)
#define SYSTEMLOCATOR_MEM_UNLOCK(handle)        do\
                                                {\
                                                    /* No Action */\
                                                }\
                                                while(0)
#define SYSTEMLOCATOR_MEM_ALLOC_STATIC(size)    MEMMAN_API_AllocStaticP(SYSTEMLOCATOR_memoryPool, size)
#define SYSTEMLOCATOR_MEM_FREE_STATIC(handle)   (SYSTEM_STATUS) MEMMAN_API_FreeStaticP(SYSTEMLOCATOR_memoryPool, (void *)handle)

/** define macro to produce version string from component name, date, version */
#define SYSTEM_CREATE_VERSION_STRING(compName, date, version, pCompVersionString) \
            {if (pCompVersionString != NULL) { sprintf(pCompVersionString, "%s:%s:%s", compName, date, version); } } \
            /*!< Builds the component's standard version string given the component name, last modification date and version number */

#define SYSTEMLOCATOR_ARG_COULD_BE_CONST(a)    (a = a)


/**@brief Diagnostic macro definitions 
 */
extern DIAG_LOG_uiSegmentId_t SYSTEMLOCATOR_diagSegId;

/**@brief Locator definitions 
 */
#define SYSTEMLOCATOR_VERSION           1U           /* define the SYSTEMLOCATOR VERSION */
#define SYSTEMLOCATOR_HEADER_LENGTH     1U           /* define the length of the fixed header put in front of the buffer in the memory */
        

/**@brief Locator header definitions
 */
#define SYSTEMLOCATOR_INT_TYPE_OFFSET   0U
 
 
/**@brief Size of scratchpad memory used to encode and decode URI's 
 */
#define ENCODE_DECODE_SCRATCHPAD_MEM_SIZE   ((SYSTEMLOCATOR_MAX_SIZE_ANY *3U)+ 2U)
 
/**@brief Maximum size that an ASCII percent decode can take
 */
#define MAX_VALID_ASCII_CHAR 0xFFU

extern SYSTEMUTIL_HDL_ClientID_t   g_SYSTEMLOCATOR_client_id;
extern SYSTEMUTIL_CTX_Context      g_SYSTEMLOCATOR_ctxContext;

 /** @brief Enumerated type defining if a URI should be encoded or not
  */
typedef enum {
    ENCODED,
    NOT_ENCODED
} SYSTEMLOCATOR_encodedType;
  
typedef uint8_t SYSTEMLOCATOR_INT_TYPE;
#define SYSTEMLOCATOR_INT_TYPE_INVALID (0xFFU)

 
 /** @brief Structure type defining the system locator URI properties  
  */
typedef struct
{
    uint8_t *                   locatorPtr;             /* Pointer to locator being converted */
    uint32_t                    bufferSpaceLeft;        /* Space left in output buffer where URI is being written */
    SYSTEMLOCATOR_INT_TYPE      intType;
    SYSTEMLOCATOR_encodedType   encode;                 /* % encode strings written to URI  */
    bool                        insertColonSeperator;   /* Insert colon seperator between fields ( true / false ) */
} SYSTEMLOCATOR_uriDescriptor;


/* Types for field mapping */
typedef struct systemlocator_contents_s
{
    SYSTEMLOCATOR_Propid propertyId;
    uint32_t             propertySize;
} SYSTEMLOCATOR_CONTENTS;

typedef struct systemlocator_mapping_s
{
    SYSTEMLOCATOR_Type       type;
    SYSTEMLOCATOR_Protocol   protocol;
    uint32_t                 version;
    const SYSTEMLOCATOR_CONTENTS * contents;
} SYSTEMLOCATOR_MAPPING;

extern SYSTEMLOCATOR_MAPPING systemlocator_map_table[];


/**
 * Get the internal type index for a locator
 * 
 * @param[in] locator_ptr - A pointer to the locator to query
 *
 * @retval The internal type ID
 */
SYSTEMLOCATOR_INT_TYPE SYSTEMLOCATOR_getInternalType(const uint8_t * const locator_ptr);

/**
 * Get the internal type for a given protocol and type
 * 
 * @param[in] proto - The protocol to query
 * @param[in] type  - The type to query
 *
 * @retval The internal type ID
 */
SYSTEMLOCATOR_INT_TYPE SYSTEMLOCATOR_getInternalTypeFromProtocolAndType(SYSTEMLOCATOR_Protocol proto, 
                                                                        SYSTEMLOCATOR_Type type);

SYSTEM_STATUS SYSTEMLOCATOR_getPropertyOffset(SYSTEMLOCATOR_INT_TYPE int_type, SYSTEMLOCATOR_Propid propertyId, uint32_t * offset);

SYSTEM_STATUS SYSTEMLOCATOR_getPropertySize(SYSTEMLOCATOR_INT_TYPE int_type, SYSTEMLOCATOR_Propid propertyId, uint32_t * size);

SYSTEM_STATUS SYSTEMLOCATOR_getPropertyPointer(const uint8_t * locatorPtr, SYSTEMLOCATOR_Propid propertyId, uint8_t **  ptr);

uint32_t SYSTEMLOCATOR_getLocatorSize(SYSTEMLOCATOR_INT_TYPE internal_type);

SYSTEM_STATUS SYSTEMLOCATOR_CreateNewLocator(SYSTEMLOCATOR_INT_TYPE intType,
                                             SYSTEMLOCATOR_Handle *handlePtr);

SYSTEM_STATUS SYSTEMLOCATOR_getLocatorProtocolAndType(const uint8_t* const locatorPtr, 
                                                                     SYSTEMLOCATOR_Protocol* protocol, 
                                                                     SYSTEMLOCATOR_Type* objectType);
/**  
    Writes an Integer into a locator pointed at by locatorPtr
    
    This is a NON-BLOCKING method.
    
 @param[in] locatorPtr pointer to locator from which the integer is to be written
 @param[in] propertyId of the integer to be writenread in the locator
 @param[in] value integer to be written
 @return SYSTEMLOCATOR_STATUS_OK if successful, otherwise a failure code.
  */
SYSTEM_STATUS SYSTEMLOCATOR_writeInteger(uint8_t * locatorPtr, SYSTEMLOCATOR_Propid propertyId, uint32_t value);

/**  
    Returns value of an Integer in a locator pointed at by locatorPtr
    
    This is a NON-BLOCKING method.
    
 @param[in] locatorPtr - pointer to locator from which the integer is to be read
 @param[in] propertyId - of the integer to be writenread in the locator
 @param[out] dataPtr - pointer to location where integer read is to be written
 @return SYSTEMLOCATOR_STATUS_OK if successful, otherwise a failure code.
  */
SYSTEM_STATUS SYSTEMLOCATOR_readInteger(const uint8_t* locatorPtr, SYSTEMLOCATOR_Propid propertyId, uint32_t* dataPtr);


/** Writes the variable data specified by the variableDataPtr and writes it into the specified locator

    This is a NON-BLOCKING method.

 @param[in] *locatorPtr - Pointer to the locator which is being modified
 @param[in] propertyId  - property identifier
 @param[in] * varDataPtr - pointer to data to be written 
 @param[in] varDataLen - Length of the Variable data to write
 @param[in / out] locatorDescriptorPtr - Pointer to a structure containing information about the descriptor.
 @return SYSTEMLOCATOR_STATUS_OK if data will fit - else returns SYSTEMLOCATOR_STATUS_BUFFER_TOO_SMALL
*/
SYSTEM_STATUS SYSTEMLOCATOR_WriteVariableData(uint8_t * locatorPtr,
                                              SYSTEMLOCATOR_Propid propertyId,
                                              const uint8_t * const varDataPtr,
                                              uint16_t varDataLength);

/** Reads the variable data in the locator and puts it into outputBufferPtr with 
    a  null terminator at the end. The output string is limited to maxSize by 
    truncating the string read. This is not considered to be an error.
    
    This is a NON-BLOCKING method.
    
 @param[in] *locatorPtr - Pointer to the locator which is being Read
 @param[in] propertyId  - property identifier
 @param[in,out] dataSize - The maximum size to copy. On exit, this is the amount of data copied.
 @param[out] outputBufferPtrPtr - a pointer to a pointer to the output buffer 
                                    into which the variable data is written
                                    A pointer to the next byte after the 
                                    variable data is returned if successful 
                                    else a null pointer is written back 
                                    
 @return SYSTEMLOCATOR_STATUS_OK if successful, otherwise a failure code.
*/
SYSTEM_STATUS SYSTEMLOCATOR_ReadVariableData(const uint8_t *locatorPtr, 
                                             SYSTEMLOCATOR_Propid propertyId, 
                                             uint32_t * dataSize,
                                             uint8_t ** outputBufferPtrPtr);

/** This function copies the properties from one locator ( the source) to 
    another ( the destination). Only properties common to both locator types
    will be copied.
    
    This is a NON-BLOCKING method.
    
 @param[in] *sourceLocatorPtr Pointer to the locator which is being Cloned.
 @param[in] *destinationLocatorPtr  Pointer to the locator to which the 
                                      properties are copied.
                                     
 @return SYSTEMLOCATOR_STATUS_OK if successful, otherwise a failure code.
*/
SYSTEM_STATUS SYSTEMLOCATOR_CloneLocatorProperties(const uint8_t * srcPtr, uint8_t * dstPtr);

/** Checks if the properties common to both locators are the same.  
    Properties that are NOT common to both locators will be ignored.
    
    This is a NON-BLOCKING method.

 @param[in] handle_1  Pointer to the first locator to be compared.
 @param[in] handle_2  Pointer to the second locator to be compared.
 @param[out] *match_ptr Write true through this pointer if the common properties are the same or false if they are not. 
 
 @return SYSTEMLOCATOR_STATUS_OK if successful, otherwise a failure code.
*/
SYSTEM_STATUS SYSTEMLOCATOR_CompareLocatorProperties(const uint8_t * locator1Ptr,
                                                     const uint8_t * locator2Ptr,
                                                     bool *matchPtr);
/** 
  * \}
  */
/** 
  * \}
  */

#endif

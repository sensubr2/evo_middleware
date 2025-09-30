/*
    Copyright (c) NDS Limited 2005

    P R O P R I E T A R Y  & C O N F I D E N T I A L

    The copyright of this code and related documentation together with
    any other associated intellectual property rights are vested in
    NDS Limited and may not be used except in accordance with the terms
    of the licence that you have entered into with NDS Limited.
    Use of this material without an express licence from NDS Limited
    shall be an infringement of copyright and any other intellectual
    property rights that may be incorporated with this material.
*/

/**
 * @brief System Object internal header
 *
 */

#ifndef SYSTEMOBJECT_PRIVATE_H_
#define SYSTEMOBJECT_PRIVATE_H_

#include <stdlib.h>
#include <pthread.h>
#include <string.h>

#include "systemobject.h"
#include "diag_log.h"
#include "diag_config.h"
#include "memman_api.h"





#ifndef SO_TEST_USE_MOCK_SYSTEM_LIBRARIES
#include "systemconfig.h"
#else
#include "systemconfig_common.h"
SYSTEM_STATUS SO_SYSTEMCONFIG_OpenFile              (const char *filename, SYSTEMCONFIG_HANDLE *handle);
SYSTEM_STATUS SO_SYSTEMCONFIG_CloseFile             (SYSTEMCONFIG_HANDLE handle);
SYSTEM_STATUS SO_SYSTEMCONFIG_GetIntegerValue       (SYSTEMCONFIG_HANDLE handle, const char *section, const char *keyword, uint32_t *value);
SYSTEM_STATUS SO_SYSTEMCONFIG_GetStringValue        (SYSTEMCONFIG_HANDLE handle, const char *section, const char *keyword, uint32_t *buffer_len, char *buffer);

SYSTEM_STATUS SO_MEMMAN_API_Init                    (void);
SYSTEM_STATUS SO_MEMMAN_API_Term                    (void);
MEMMAN_API_Handle *SO_MEMMAN_API_AllocP             (MEMMAN_API_MemoryPoolHandle *pool, uint32_t size, int32_t gcollect);
SYSTEM_STATUS SO_MEMMAN_API_FreeP                   (MEMMAN_API_MemoryPoolHandle *pool, MEMMAN_API_Handle *handle);
int32_t SO_MEMMAN_API_LockP                         (MEMMAN_API_MemoryPoolHandle *pool, MEMMAN_API_Handle *handle, int32_t lockIt);
int32_t SO_MEMMAN_API_HandleBlockIsValidP           (MEMMAN_API_MemoryPoolHandle *pool, MEMMAN_API_Handle *handle);
SYSTEM_STATUS SO_MEMMAN_API_MemoryPoolCreateP       (MEMMAN_API_MemoryPoolHandle **pool, char *name, uint32_t flags, void *baseAddr, uint32_t initialSize, uint32_t chunkSize, uint32_t maxSize);
MEMMAN_API_Allocator *SO_MEMMAN_API_CreateAllocatorP(MEMMAN_API_MemoryPoolHandle *pool, uint32_t elemSize, uint32_t elemNumber, uint32_t numberIncrement);
SYSTEM_STATUS SO_MEMMAN_API_SetHandleAllocatorP     (MEMMAN_API_MemoryPoolHandle *pool, MEMMAN_API_Allocator *handleAllocator);
SYSTEM_STATUS SO_MEMMAN_API_DestroyAllocatorP       (MEMMAN_API_MemoryPoolHandle *pool, MEMMAN_API_Allocator *theAllocator);
SYSTEM_STATUS SO_MEMMAN_API_MemoryPoolDestroyP      (MEMMAN_API_MemoryPoolHandle *pool);
uint32_t SO_MEMMAN_API_GetMemorySizeP               (MEMMAN_API_MemoryPoolHandle *pool, MEMMAN_API_MemInfo infoType);

SYSTEM_STATUS SO_SYSTEMLOCATOR_Init                 (void);
SYSTEM_STATUS SO_SYSTEMLOCATOR_Delete               (SYSTEMLOCATOR_Handle handle);
SYSTEM_STATUS SO_SYSTEMLOCATOR_Serialize            (const SYSTEMLOCATOR_Handle handle, uint8_t* const buffer, uint32_t* const size);
SYSTEM_STATUS SO_SYSTEMLOCATOR_DeSerialize          (const uint8_t* const serializedBuffer, SYSTEMLOCATOR_Handle* const handle, uint32_t* const bytesReadPtr);
SYSTEM_STATUS SO_SYSTEMLOCATOR_GetSerializedSize    (const SYSTEMLOCATOR_Handle handle, uint32_t* const size);
SYSTEM_STATUS SO_SYSTEMLOCATOR_Term                 (void);

SYSTEM_STATUS SO_SYSTEMSTRING_Init                  (void);
SYSTEM_STATUS SO_SYSTEMSTRING_Term                  (void);
SYSTEM_STATUS SO_SYSTEMSTRING_Destroy               (SYSTEMSTRING_Handle handle);
SYSTEM_STATUS SO_SYSTEMSTRING_GetSerializedSize     (SYSTEMSTRING_Handle handle, uint32_t *size);
SYSTEM_STATUS SO_SYSTEMSTRING_Serialize             (SYSTEMSTRING_Handle handle, uint8_t *buffer, uint32_t *bufferLength);
SYSTEM_STATUS SO_SYSTEMSTRING_DeSerialize           (SYSTEMSTRING_Handle *handle, uint8_t *buffer, uint32_t *bufferLength);

SYSTEM_STATUS SO_DIAG_LOG_Init                      (void);
SYSTEM_STATUS SO_DIAG_LOG_Term                      (void);
SYSTEM_STATUS SO_DIAG_LOG_RegisterTraceSegment      (const char * pSegmentName, uint32_t uiSegmentLength, DIAG_CMN_tRPCTable_t * ptRPCTable, DIAG_LOG_uiSegmentId_t * puiSegmentId);
SYSTEM_STATUS SO_DIAG_LOG_UnregisterTraceSegment    (DIAG_LOG_uiSegmentId_t uiSegmentId);
SYSTEM_STATUS SO_DIAG_LOG_SetTraceSettings          (DIAG_LOG_uiSegmentId_t uiSegmentId, uint32_t uiTraceBitPattern);

int SO_pthread_mutex_lock                           (pthread_mutex_t *mutex);
int SO_pthread_mutex_unlock                         (pthread_mutex_t *mutex);

SYSTEM_STATUS SO_SYSTEMUTIL_Term(void);
SYSTEM_STATUS SO_SYSTEMUTIL_DestroyClient(SYSTEMUTIL_HDL_ClientID_t client_id);
SYSTEM_STATUS SO_SYSTEMUTIL_CTX_ContextDestroy(SYSTEMUTIL_CTX_Context ctxContext);
SYSTEM_STATUS SO_SYSTEMUTIL_CTX_ContextCreate(SYSTEMUTIL_CTX_Context *context_id,
											   SYSTEMUTIL_CTX_AllocMemFunc alloc_MemFunc,
                                               SYSTEMUTIL_CTX_FreeMemFunc free_MemFunc,
                                               SYSTEMUTIL_CTX_PrintMsgFunc printMsg_Func,
                                               SYSTEMUTIL_CTX_PrintErrFunc printErr_Func);
SYSTEM_STATUS SO_SYSTEMUTIL_THR_CreateMemoryPool(MEMMAN_API_MemoryPoolHandle ** pool,
                                              const char *configFileName,
                                              const char *poolNamePrefix, bool appendProcessName);
SYSTEM_STATUS SO_SYSTEMUTIL_THR_Init(void);
SYSTEM_STATUS SO_SYSTEMUTIL_HDL_Init(void);
SYSTEM_STATUS SO_SYSTEMUTIL_HDL_CreateClient(SYSTEMUTIL_HDL_ClientID_t * client_id,
                                          SYSTEMUTIL_CTX_Context ctx);





#define SYSTEMCONFIG_OpenFile                       SO_SYSTEMCONFIG_OpenFile
#define SYSTEMCONFIG_CloseFile                      SO_SYSTEMCONFIG_CloseFile
#define SYSTEMCONFIG_GetIntegerValue                SO_SYSTEMCONFIG_GetIntegerValue
#define SYSTEMCONFIG_GetStringValue                 SO_SYSTEMCONFIG_GetStringValue

#define MEMMAN_API_Init                             SO_MEMMAN_API_Init
#define MEMMAN_API_Term                             SO_MEMMAN_API_Term
#define MEMMAN_API_AllocP                           SO_MEMMAN_API_AllocP
#define MEMMAN_API_FreeP                            SO_MEMMAN_API_FreeP
#define MEMMAN_API_LockP                            SO_MEMMAN_API_LockP
#define MEMMAN_API_HandleBlockIsValidP              SO_MEMMAN_API_HandleBlockIsValidP
#define MEMMAN_API_MemoryPoolCreateP                SO_MEMMAN_API_MemoryPoolCreateP
#define MEMMAN_API_CreateAllocatorP                 SO_MEMMAN_API_CreateAllocatorP
#define MEMMAN_API_SetHandleAllocatorP              SO_MEMMAN_API_SetHandleAllocatorP
#define MEMMAN_API_DestroyAllocatorP                SO_MEMMAN_API_DestroyAllocatorP
#define MEMMAN_API_MemoryPoolDestroyP               SO_MEMMAN_API_MemoryPoolDestroyP
#define MEMMAN_API_GetMemorySizeP                   SO_MEMMAN_API_GetMemorySizeP

#define SYSTEMLOCATOR_Init                          SO_SYSTEMLOCATOR_Init
#define SYSTEMLOCATOR_Term                          SO_SYSTEMLOCATOR_Term
#define SYSTEMLOCATOR_Delete                        SO_SYSTEMLOCATOR_Delete
#define SYSTEMLOCATOR_Serialize                     SO_SYSTEMLOCATOR_Serialize
#define SYSTEMLOCATOR_DeSerialize                   SO_SYSTEMLOCATOR_DeSerialize
#define SYSTEMLOCATOR_GetSerializedSize             SO_SYSTEMLOCATOR_GetSerializedSize

#define SYSTEMSTRING_Init                           SO_SYSTEMSTRING_Init
#define SYSTEMSTRING_Term                           SO_SYSTEMSTRING_Term
#define SYSTEMSTRING_Destroy                        SO_SYSTEMSTRING_Destroy
#define SYSTEMSTRING_GetSerializedSize              SO_SYSTEMSTRING_GetSerializedSize
#define SYSTEMSTRING_Serialize                      SO_SYSTEMSTRING_Serialize
#define SYSTEMSTRING_DeSerialize                    SO_SYSTEMSTRING_DeSerialize

#define __DIAG_LOG_Init                             SO_DIAG_LOG_Init
#define __DIAG_LOG_Term                             SO_DIAG_LOG_Term
#define __DIAG_LOG_RegisterTraceSegment             SO_DIAG_LOG_RegisterTraceSegment
#define __DIAG_LOG_UnregisterTraceSegment           SO_DIAG_LOG_UnregisterTraceSegment
#define __DIAG_LOG_SetTraceSettings                 SO_DIAG_LOG_SetTraceSettings

#define pthread_mutex_lock                          SO_pthread_mutex_lock
#define pthread_mutex_unlock                        SO_pthread_mutex_unlock

#define SYSTEMUTIL_HDL_Term                         SO_SYSTEMUTIL_Term
#define SYSTEMUTIL_HDL_DestroyClient                SO_SYSTEMUTIL_DestroyClient
#define SYSTEMUTIL_CTX_ContextDestroy               SO_SYSTEMUTIL_CTX_ContextDestroy
#define SYSTEMUTIL_CTX_ContextCreate                SO_SYSTEMUTIL_CTX_ContextCreate
#define SYSTEMUTIL_THR_CreateMemoryPool             SO_SYSTEMUTIL_THR_CreateMemoryPool
#define SYSTEMUTIL_THR_Init                         SO_SYSTEMUTIL_THR_Init
#define SYSTEMUTIL_HDL_Init                         SO_SYSTEMUTIL_HDL_Init
#define SYSTEMUTIL_HDL_CreateClient                 SO_SYSTEMUTIL_HDL_CreateClient



#endif

#define USE_MEMMAN_STATIC

#ifdef USE_MALLOC

#define SO_MALLOC(x)                malloc(x)
#define SO_FREE(x)                  if (x != NULL) { free(x); }
#define SO_LOCK(x)                  x
#define SO_UNLOCK(x)                if (x != NULL) {} /* mem unlock */

#define SO_HANDLE_IS_VALID(p_handle)  ((((SO_NODE*)p_handle) != NULL) && (((SO_NODE*)p_handle)->object_size != 0))

typedef void*                       SO_MEM_TAG;

#elif defined(USE_MEMMAN_STATIC)

#define SO_MALLOC(num_bytes)        MEMMAN_API_AllocStaticP(f_SO_MemPoolHandle, num_bytes);
#define SO_FREE(p_handle)           if (p_handle != NULL) { MEMMAN_API_FreeStaticP(f_SO_MemPoolHandle, p_handle); }
#define SO_LOCK(p_handle)           p_handle
#define SO_UNLOCK(p_handle)         if (p_handle != NULL) {} /* mem unlock */

#define SO_HANDLE_IS_VALID(p_handle)  ((((SO_NODE*)p_handle) != NULL) && (((SO_NODE*)p_handle)->object_size != 0))



//TBD Pooja
#define SO_GENERIC_HANDLE_IS_VALID(mempool,p_handle)  (((SO_MEM_TAG*)p_handle) != NULL)
#define SO_GENERIC_LOCK(mempool,p_handle)           p_handle

#define SO_GENERIC_UNLOCK(mempool,p_handle)

#define SO_GENERIC_MALLOC(mempool,num_bytes)        MEMMAN_API_AllocStaticP(f_SO_MemPoolHandle, num_bytes);
#define SO_GENERIC_FREE(mempool,p_handle)           if (p_handle != NULL) { MEMMAN_API_FreeStaticP(f_SO_MemPoolHandle, p_handle); }


typedef MEMMAN_API_Handle**                       SO_MEM_TAG;

#else /* Use MemMan moveable memory */

#define SO_MALLOC(num_bytes)        MEMMAN_API_AllocP(f_SO_MemPoolHandle, (num_bytes), 0)
#define SO_FREE(p_handle)           do { if ((p_handle) != NULL) { (void)MEMMAN_API_FreeP(f_SO_MemPoolHandle, (p_handle)); } } while (0)
#define SO_LOCK(p_handle)           ((MEMMAN_API_LockP(f_SO_MemPoolHandle, (p_handle), MEMMAN_API_LOCKED) != -1) ? MEMMAN_API_OBJECT_OF(p_handle) : NULL)
#define SO_UNLOCK(p_handle)         do {if ((p_handle) != NULL) { (void)MEMMAN_API_LockP(f_SO_MemPoolHandle, (p_handle), MEMMAN_API_UNLOCKED); } } while (0)

#define SOC_MALLOC(num_bytes)        MEMMAN_API_AllocP(f_SOC_MemPoolHandle, (num_bytes), 0)
#define SOC_FREE(p_handle)           do { if ((p_handle) != NULL) { (void)MEMMAN_API_FreeP(f_SOC_MemPoolHandle, (p_handle)); } } while (0)
#define SOC_LOCK(p_handle)           ((MEMMAN_API_LockP(f_SOC_MemPoolHandle, (p_handle), MEMMAN_API_LOCKED) != -1) ? MEMMAN_API_OBJECT_OF(p_handle) : NULL)
#define SOC_UNLOCK(p_handle)         do {if ((p_handle) != NULL) { (void)MEMMAN_API_LockP(f_SOC_MemPoolHandle, (p_handle), MEMMAN_API_UNLOCKED); } } while (0)

/* Check if the handle is valid */
#define SO_HANDLE_IS_VALID(p_handle)  (MEMMAN_API_HandleBlockIsValidP(f_SO_MemPoolHandle, (MEMMAN_API_Handle*)(p_handle)) == MEMMAN_API_TRUE)

/* Check if the handle is valid (Client handle) */
#define SOC_HANDLE_IS_VALID(p_handle)  (MEMMAN_API_HandleBlockIsValidP(f_SOC_MemPoolHandle, (MEMMAN_API_Handle*)(p_handle)) == MEMMAN_API_TRUE)

#define SO_GENERIC_HANDLE_IS_VALID(mempool,p_handle)  (MEMMAN_API_HandleBlockIsValidP((MEMMAN_API_MemoryPoolHandle*)(mempool), (MEMMAN_API_Handle*)(p_handle)) == MEMMAN_API_TRUE)

#define SO_GENERIC_MALLOC(mempool,num_bytes)        MEMMAN_API_AllocP((MEMMAN_API_MemoryPoolHandle*)(mempool), (num_bytes), 0)
#define SO_GENERIC_FREE(mempool,p_handle)           do { if ((p_handle) != NULL) { (void)MEMMAN_API_FreeP((MEMMAN_API_MemoryPoolHandle*)(mempool), (p_handle)); } } while (0)
#define SO_GENERIC_LOCK(mempool,p_handle)           ((MEMMAN_API_LockP((MEMMAN_API_MemoryPoolHandle*)(mempool), (p_handle), MEMMAN_API_LOCKED) != -1) ? MEMMAN_API_OBJECT_OF((p_handle)) : NULL)
#define SO_GENERIC_UNLOCK(mempool,p_handle)         do {if ((p_handle) != NULL) { (void)MEMMAN_API_LockP((MEMMAN_API_MemoryPoolHandle*)(mempool), (p_handle), MEMMAN_API_UNLOCKED); } } while (0)

typedef MEMMAN_API_Handle*          SO_MEM_TAG;

#endif

#define SO_MAX_NUM_CLONES       ((uint8_t)0xFF)
#define SO_MAX_NUM_CHILDREN     (0xFFFFFFFF)
#define SO_MAX_NUM_PARENTS      (0xFFFFFFFF)


/* Some rules:
   An 'independant' reference to an object means that the object has been cloned or created
   but not added as a child to another object. Once an object is made a child of
   another object, after being created, then it is deleted as part of
   the parent. However, if a 'child' object is cloned but not added to another
   parent object then its cloned reference must be deleted from the API. In this
   case deleting the parent will not fully delete the child, the object will only be fully deleted
   when both the cloned reference has been deleted via the API and the parent
   deleted too. Got that? Nice.
*/


/*****************************************************************************

    NOTE : Property type IDs are constructed as follows :

     <-32 BITS--------------------------------------------->
    +------+------+------+------+------+------+------+------+
    | 7654 | 3210 | 7654 | 3210 | 7654 | 3210 | 7654 | 3210 |
    |                           |      |                    |
    |         OBJECT TYPE       | PROP.|     PROPERTY ID    |
    |                           | TYPE |                    |
    +------+------+------+------+------+------+------+------+

 *****************************************************************************/


/* Bit masks to mask off bits of the IDs */
#define SYSTEM_OBJECT_TYPE_BITMASK                      ((uint32_t)0xFFFF0000)        /* Mask to extract just the object type */
#define SYSTEM_OBJECT_PROPERTY_TYPE_BITMASK             ((uint32_t)0x0000F000)        /* Mask to extract just the property type */
#define SYSTEM_OBJECT_PROPERTY_ID_BITMASK               ((uint32_t)0x00000FFF)        /* Mask to extract just the property id */

/* Macro to extract property id */
#define SYSTEM_OBJECT_GET_PROPERTY_ID(id)     ((id) & SYSTEM_OBJECT_PROPERTY_ID_BITMASK)
#define SYSTEM_OBJECT_GET_PROPERTY_TYPE(id)   (((id) & SYSTEM_OBJECT_PROPERTY_TYPE_BITMASK) >> PROPERTY_TYPE_SHIFT)
#define SYSTEM_OBJECT_GET_OBJECT_TYPE(id)     (((id) & SYSTEM_OBJECT_TYPE_BITMASK) >> OBJECT_TYPE_SHIFT)

#define SYSTEM_OBJECT_CHECK_TYPES_OK(id, object_type, property_type)     ((SYSTEM_OBJECT_GET_OBJECT_TYPE(id) == (object_type)) && \
                                                                          (SYSTEM_OBJECT_GET_PROPERTY_TYPE(id) == (property_type)))

/******************************************************************************
 *
 *                  System Object Serialised Header Size
 *
 *****************************************************************************/

/*
 * Header size - (  object->type,
 *                  object->num_children) * uint32_t = (2 * unit32_t)
 */
#define SYSTEMOBJECT_SERIALISED_HEADER_SIZE    ((uint32_t)(sizeof(uint32_t) * 2U))

#define SYSTEMOBJECT_INT_SIZE    4U
#define SYSTEMOBJECT_SHORT_SIZE  2U

#define SYSTEMOBJECT_BYTE_SIZE   1U



#endif


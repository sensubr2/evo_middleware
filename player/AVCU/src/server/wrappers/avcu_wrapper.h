/*
  Copyright (c) NDS Limited 2010

  P R O P R I E T A R Y  & C O N F I D E N T I A L

  The copyright of this code and related documentation together with
  any other associated intellectual property rights are vested in
  NDS Limited and may not be used except in accordance with the terms
  of the license that you have entered into with NDS Limited.
  Use of this material without an express license from NDS Limited
  shall be an infringement of copyright and any other intellectual
  property rights that may be incorporated with this material.
*/


#ifndef AVCU_WRAPPER
#define AVCU_WRAPPER

#include <stdint.h>
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>



/* systemcommon */
typedef uint32_t SYSTEM_STATUS;

/** @brief Trace segment identifier type */
typedef uint32_t DIAG_LOG_uiSegmentId_t;

#define SEVERITY_NONE    ((uint32_t)(0x0))   /*!< @brief No severity return status - for use with #SYSTEM_MAKE_COMPONENT_STATUS and #SYSTEM_STATUS_GET_SEVERITY */
#define SEVERITY_WARNING ((uint32_t)(0x1))   /*!< @brief Warning return status - for use with #SYSTEM_MAKE_COMPONENT_STATUS and #SYSTEM_STATUS_GET_SEVERITY */
#define SEVERITY_SEVERE  ((uint32_t)(0x2))   /*!< @brief Severe return status - for use with #SYSTEM_MAKE_COMPONENT_STATUS and #SYSTEM_STATUS_GET_SEVERITY */
#define SEVERITY_FATAL   ((uint32_t)(0x3))   /*!< @brief Fatal return status - for use with #SYSTEM_MAKE_COMPONENT_STATUS and #SYSTEM_STATUS_GET_SEVERITY */


/* 32-bit status code -> component_ID:10 ; reserved:4 ; severity:2 ; if:4 ; status:12 */
#define SYSTEM_MAKE_COMPONENT_STATUS(COMP_COMP_ID, COMP_IF_ID, SEVERITY, STATUS) \
            ((uint32_t)(((COMP_COMP_ID & (uint32_t)0x3FF) << 22) | ((SEVERITY & (uint32_t)0x3) << 16) \
            | (((uint32_t)COMP_IF_ID & (uint32_t)0xF) << 12) | (((uint32_t)STATUS & (uint32_t)0xFFF))))
            /*!< @brief Builds a status code, given the component ID, interface ID, severity level and status ID. */

#define SYSTEM_STATUS_IS_OK(status) \
            ((((uint32_t)(status)) & 0x30000U) == 0U)
            /*!< @brief Returns true if and only if severity == SEVERITY_NONE */

#define CREATE_VERSION_STRING(name, date, ver, p_buffer)	sprintf(p_buffer, "%s, %s, %s", name, date, ver)


/* MEMMAN */

SYSTEM_STATUS MEMMAN_API_Init(void);

SYSTEM_STATUS MEMMAN_API_Term(void);


/**    @brief Handle on a memory pool.     */
typedef struct MEMMAN_API_MemoryPoolHandleTag MEMMAN_API_MemoryPoolHandle;

/**    @brief Handle on a fixed-size element allocator.     */
typedef struct MEMMAN_API_AllocatorTag MEMMAN_API_Allocator;

#define MEMMAN_API_MEMORY_POOL_NO_CHUNK (0U)          /*!< @brief used to create a non-expandable memory pool */

#define MEMMAN_API_STATUS_OK                 (0U)

SYSTEM_STATUS MEMMAN_API_MemoryPoolCreateP(MEMMAN_API_MemoryPoolHandle **pool,
                                           char *name, uint32_t flags, void *baseAddr,
                                           uint32_t initialSize, uint32_t chunkSize,
                                           uint32_t maxSize);

void *MEMMAN_API_AllocStaticP(MEMMAN_API_MemoryPoolHandle *pool, uint32_t size);


void *MEMMAN_API_ReallocStaticP(MEMMAN_API_MemoryPoolHandle *pool, void *ptr, uint32_t askedSize);

SYSTEM_STATUS MEMMAN_API_FreeStaticP(MEMMAN_API_MemoryPoolHandle *pool, void *ptr);



/* SYSTEMCONFIG */

/** @brief File handle type */
typedef FILE* SYSTEMCONFIG_HANDLE;
#define SYSTEMCONFIG_HANDLE_INVALID (NULL)


SYSTEM_STATUS SYSTEMCONFIG_OpenFile(const char *filename,
                                    SYSTEMCONFIG_HANDLE *handle);

SYSTEM_STATUS SYSTEMCONFIG_GetStringValue(  SYSTEMCONFIG_HANDLE handle,
                                            const char *section,
                                            const char *keyword,
                                            uint32_t *buffer_len,
                                            char *buffer);

SYSTEM_STATUS SYSTEMCONFIG_GetIntegerValue( SYSTEMCONFIG_HANDLE handle,
                                            const char *section,
                                            const char *keyword,
                                            uint32_t *value);

SYSTEM_STATUS SYSTEMCONFIG_CloseFile(SYSTEMCONFIG_HANDLE handle);




/* DIAG */

SYSTEM_STATUS DIAG_LOG_Init(void);
SYSTEM_STATUS DIAG_LOG_RegisterTraceSegment(const char * pSegmentName, uint32_t uiSegmentLength, void * ptRPCTable, uint32_t * SegmentId);


# define DIAG_DECLARE_FUNCTION(fcn)	((void) (0))

#define DIAG_LOG_ERROR(x, str) {printf str; printf("\n");}(void)0
#define DIAG_LOG_INFO( x, str) {printf str; printf("\n");}(void)0
#define DIAG_LOG_WARN( x, str) {printf str; printf("\n");}(void)0
#define DIAG_LOG_FATAL(x, str) {printf str; printf("\n");}(void)0
#define DIAG_LOG_MIL(  x, str) {printf str; printf("\n");}(void)0

/* SYSTEMUTIL */

#ifdef AVCU_STANDALONE
#define SYSTEMUTIL_SYNC_Sem_t sem_t
#define SYSTEMUTIL_SYNC_Cond_t pthread_cond_t
#endif

SYSTEM_STATUS SYSTEMUTIL_THR_Init(void);
SYSTEM_STATUS SYSTEMUTIL_THR_SetProcessName(const char *name, uint32_t length);


#endif



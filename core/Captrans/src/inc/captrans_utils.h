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

#ifndef CAPTRANS_UTILS_H_
#define CAPTRANS_UTILS_H_

#include <stdbool.h>
#include <clocksync.h>
#include "systemutil_thread.h"
#include "systemutil_dlist.h"
#include "systemutil_handle.h"
#include "systemutil_ctx.h"

#include "captrans_private_common.h"

extern SYSTEMUTIL_HDL_ClientID_t g_captrans_utils_hdl_client_id;
extern SYSTEMUTIL_CTX_Context g_captrans_utils_ctx;

#ifdef CAPTRANS_TEST
extern MEMMAN_API_MemoryPoolHandle*        p_captrans_test_mem_pool_handle;
#endif
#define CAPTRANS_UTILS_BUFFER_MAX_NUMBER_OF_MANAGED_BUFFERS 10U /**< maximum number of buffers that can be managed */

  /* EVO_PORT START */
#define CAPTRANS_PLAY_SESSION_ID "playSessionID"
#define CAPTRANS_PLAY_SESSION_ID_VALUE_INDEX  14
#define CAPTRANS_PLAY_SESSION_HANDLE_ILLEGAL 0xffffffffu
#define CAPTRANS_MIME_TYPE_TTML "ttml"

/**
 * EOK macro if not already defined */
#ifndef EOK
#define EOK   0
#endif

SYSTEMUTIL_DLIST_List_t f_captrans_jobList;
/* EVO_PORT END */

/**
 * @brief Control structure for CAPTRANSs circular buffer
 */
typedef struct
{
    uint8_t *base;          /*!< @brief Base memory address of the circular buffer */
    uint32_t read_pos;      /*!< @brief Current buffer read position as an offset from base */
    uint32_t write_pos;     /*!< @brief Current buffer write position as an offset from base */
    uint32_t size;          /*!< @brief Size of the circular buffer in bytes */
} CAPTRANS_UTILS_CIRCULAR_BUFFER;


/* Byte Buffer. */
typedef struct CAPTRANS_UTILS_ByteBufferData_tag
{
    /* Pointer to memory, marking beginning and end of the buffer. */
    uint8_t *pubBufferStartPtr;
    uint8_t *pubBufferEndPtr;

    /* Size of buffer. */
    uint32_t ulTotalBufferSize;
    uint32_t ulUsableBufferSize;
    uint32_t ulReserveBufferSize;

    /* Buffer data stats. */
    uint32_t ulBufferBytesUsed;
    uint32_t ulBufferBytesFree;

    /* Peek, Read and Write offsets of the  buffer. */
    uint32_t ulWriteOffset;
    uint32_t ulReadOffset;
    uint32_t ulPeekOffset;

    /* bytes peeked to or poked from buffer. */
    uint32_t ulBytesAlreadyPeeked;

    /* Flag to tell whether this buffer is in use or not. */
    bool bInUse;
}CAPTRANS_UTILS_Buffer;

typedef struct PRV_CCByteBuffers_tag
{
    CAPTRANS_UTILS_Buffer atBufferData[CAPTRANS_UTILS_BUFFER_MAX_NUMBER_OF_MANAGED_BUFFERS];
    uint32_t                   ulNumberBuffersRegistered;
} CAPTRANS_UTILS_Buffers;

typedef struct CAPTRANS_UTILS_ChunkList_tag
{
    struct CAPTRANS_UTILS_ChunkList_tag* previous;
    struct CAPTRANS_UTILS_ChunkList_tag* next;
    uint32_t chunk_max_size;
    uint32_t chunk_length;
    uint8_t* chunk_data;
    MEMMAN_API_MemoryPoolHandle* chunk_pool;
    uint32_t read_pos;
    uint8_t last_crlf;
}CAPTRANS_UTILS_ChunkList;

typedef struct CAPTRANS_UTILS_ChunkListBase64Context_tag
{
    uint8_t base64Buf[80];
    uint16_t base64Buf_pos;
}CAPTRANS_UTILS_ChunkListBase64Context;

typedef uint8_t CAPTRANS_UTILS_ClutEntry[4];

/*===========================================================================*/
/**  @brief Creates utility context.
  *
  *  @return CAPTRANS_STATUS_OK if successful
  *  @return CAPTRANS_STATUS_NOT_OK otherwise
  *
  *  @pre  None
  */
/*===========================================================================*/
SYSTEM_STATUS CAPTRANS_UTILS_Init(void);

/*===========================================================================*/
/**  @brief Destroys the utils context.
  *
  *  @return CAPTRANS_STATUS_OK if successful
  *  @return CAPTRANS_STATUS_NOT_OK otherwise
  *
  *  @pre  None
  */
/*===========================================================================*/
SYSTEM_STATUS CAPTRANS_UTILS_Term(void);

/*===========================================================================*/
/**  @brief Maps a CAPTRANS status to an MPM_ESDECODE status. Unrecognised
  *  statuses are mapped as MPM_ESDECODE_STATUS_NOT_OK
  *
  *  @param[in]  c_status - the CAPTRANS_STATUS value
  *  @param[out] m_status - the MPM_ESDECODE_STATUS value
  */
/*===========================================================================*/
void CAPTRANS_UTILS_MapCaptransStatusToMpm(SYSTEM_STATUS c_status,
                                                  SYSTEM_STATUS *m_status);

/** brief CAPTRANS_UTILS_OddParityError
 *  return true if odd-parity error, else return false
 */
bool CAPTRANS_UTILS_OddParityError(uint8_t data);

/** brief CAPTRANS_UTILS_hamm8_4
 *  hamming 8/4 correction for 4 bit number
 *  Sets error to true on error
 *  Caller should set error to false before calling
 */
uint8_t CAPTRANS_UTILS_hamm8_4(const uint8_t *p, bool *error);

/** brief CAPTRANS_UTILS_hamm16_8
 *  2x(hamming 8/4 correction) for BCD 8 bit number
 *  Sets error to true on error
 *  Caller should set error to false before calling
 */
uint8_t CAPTRANS_UTILS_hamm16_8(const uint8_t *p, bool *error);

/** brief CAPTRANS_UTILS_hamm24_18_18
 *  hamming 24/18 correction for 18 bit number
 *  Sets error to true on error
 *  Caller should set error to false before calling
 */
uint32_t CAPTRANS_UTILS_hamm24_18(const uint8_t *p, bool *error);

/*===========================================================================*/
/**  @brief Calls the standard SYSTEMUTIL routines to create threads for CAPTRANS
  *   @param[in] thread        thread identifier
  *   @param[in] thread_name   thread name
  *   @param[in] start_routine thread routine
  *   @param[in] *arg          Arguments to be passed to thread routine
  *   @param[in] detatch_state Initial state of the thread
  *
  *   @return returns #CAPTRANS_STATUS_OK or #CAPTRANS_STATUS_NOT_OK
  */
/*===========================================================================*/

SYSTEM_STATUS CAPTRANS_UTILS_ThreadCreate(SYSTEMUTIL_THR_Thread_t  *thread,
                                          const char *             thread_name,
                                          void *(*start_routine)(void* args),
                                          void                     *arg,
                                          uint32_t                 detatch_state);


/*===========================================================================*/
/**  @brief A utility to perform a sem_timedwait on the given semaphore.
  *
  *  @param[in]  sem_to_wait - pointer to semaphore to be waited for.
  *  @param[in]  max_wait - max time to wait in seconds.
  *
  *  @return CAPTRANS_STATUS_OK upon successful completion,
  *  @return CAPTRANS_STATUS_NOT_OK on any error.
  */
/*===========================================================================*/
SYSTEM_STATUS CAPTRANS_UTILS_SemTimedWait(sem_t *sem_to_wait, int max_wait);

/*===========================================================================*/
/**  @brief A routine to copy the specified number of bytes from the given
  *  source index of the given circular buffer. The bytes are written linearly
  *  to the dest_addr. No checking is done to see if the source index is valid
  *  and the buffer read/write pointers are not altered in any way.
  *
  *  @param[in] buffer - the buffer from which the bytes are to be copied.
  *  @param[in] source_index - the start index in the buffer from which the
  *             bytes are to be read.
  *  @param[in] dest_addr - the address to which the bytes are to be copied.
  *  @param[in] num_bytes - how many bytes are to be copied.
  */
/*===========================================================================*/
void CAPTRANS_UTILS_CopyCircBytesToLinear(             const CAPTRANS_UTILS_CIRCULAR_BUFFER *buffer,
                                                uint32_t source_index,
                                                uint8_t *dest_addr,
                                                uint32_t num_bytes);

/*===========================================================================*/
/**  @brief A routine to calculate the index of the point in the supplied
  *  buffer which is at "offset" bytes beyond the supplied start_index.
  *
  *  @param[in] buffer - the buffer to be used fo the calculation.
  *  @param[in] start_index - the index to be used as the base point.
  *  @param[in] offset - the offset from the start_index for which the output
  *             index is to be calculated.
  *
  *  @return The index at the given offset from the supplied start_index.
  */
/*===========================================================================*/
uint32_t CAPTRANS_UTILS_CalculateBufferOffsetIndex(    const CAPTRANS_UTILS_CIRCULAR_BUFFER *buffer,
                                                uint32_t start_index,
                                                uint32_t offset);

/*===========================================================================*/
/**  @brief A utility to calculate the number of free bytes in the supplied
  *  buffer. Note that 1 byte is always subtracted from the result to prevent
  *  any calling functions from filling a buffer to the point that the write
  *  pointer == the read pointer. In a CAPTRANS_UTILS_CIRCULAR_BUFFER that situation
  *  is intended to be interpreted as an empty buffer.
  *
  *  @param[in] buffer - the buffer to be used fo the calculation
  *
  *  @return The number of free bytes
  */
/*===========================================================================*/
uint32_t CAPTRANS_UTILS_CalculateBufferFreeSpace(      const CAPTRANS_UTILS_CIRCULAR_BUFFER *buffer);


CAPTRANS_STATUS CAPTRANS_UTILS_BufferCreate(uint32_t ulBufferSize, uint32_t ulReserveSize, uint8_t *pubData, CAPTRANS_UTILS_Buffer* *ptBufferData);
CAPTRANS_STATUS CAPTRANS_UTILS_BufferDestroy(CAPTRANS_UTILS_Buffer* ptBufferData);
CAPTRANS_STATUS CAPTRANS_UTILS_BufferClear(CAPTRANS_UTILS_Buffer* ptBufferData);
CAPTRANS_STATUS CAPTRANS_UTILS_BufferResetPeekPtr(CAPTRANS_UTILS_Buffer* ptBufferData);
CAPTRANS_STATUS CAPTRANS_UTILS_BufferPeekReadByte(CAPTRANS_UTILS_Buffer* ptBufferData, uint8_t **ppubDataBytePtr);
CAPTRANS_STATUS CAPTRANS_UTILS_BufferRead(CAPTRANS_UTILS_Buffer* ptBufferData, uint32_t ulBytesToRead, uint8_t **ppubDataPtr);
CAPTRANS_STATUS CAPTRANS_UTILS_BufferWrite(CAPTRANS_UTILS_Buffer* ptBufferData, uint32_t ulBytesToWrite, const uint8_t *pubDataToWrite);
uint32_t CAPTRANS_UTILS_BufferGetNumberOfBytesUsed(const CAPTRANS_UTILS_Buffer* ptBufferData);
uint32_t CAPTRANS_UTILS_BufferGetNumberOfBytesFree(const CAPTRANS_UTILS_Buffer* ptBufferData);


void CAPTRANS_UTILS_ChunkListInit(CAPTRANS_UTILS_ChunkList* chunk_list, uint32_t chunk_max_size, MEMMAN_API_MemoryPoolHandle *chunk_pool);
void CAPTRANS_UTILS_ChunkListFreeChunks(CAPTRANS_UTILS_ChunkList* chunk_list);
SYSTEM_STATUS CAPTRANS_UTILS_ChunkListWriteBytes(CAPTRANS_UTILS_ChunkList* chunk_list, const uint8_t* data, uint32_t data_len);
void CAPTRANS_UTILS_ChunkListAppend(CAPTRANS_UTILS_ChunkList* chunk_list_a, CAPTRANS_UTILS_ChunkList* chunk_list_b);
void CAPTRANS_UTILS_InitBase64(CAPTRANS_UTILS_ChunkListBase64Context *base64Ctx);
SYSTEM_STATUS CAPTRANS_UTILS_ChunkListWriteBase64(CAPTRANS_UTILS_ChunkList* chunk_list, const uint8_t *data, uint32_t data_len, CAPTRANS_UTILS_ChunkListBase64Context *base64Ctx);
SYSTEM_STATUS CAPTRANS_UTILS_FlushBase64(CAPTRANS_UTILS_ChunkList* chunk_list, CAPTRANS_UTILS_ChunkListBase64Context *base64Ctx);

SYSTEM_STATUS CAPTRANS_UTILS_PNGEncodeBase64(CAPTRANS_UTILS_ChunkList* chunkList, const uint8_t* bmpdata, const CAPTRANS_UTILS_ClutEntry* bmpclut, uint16_t clut_count, uint16_t w, uint16_t h);
void CAPTRANS_UTILS_FreeChunk(CAPTRANS_UTILS_ChunkList* chunk_list, CAPTRANS_UTILS_ChunkList* chunk);
SYSTEM_STATUS CAPTRANS_UTILS_ReadLine(CAPTRANS_UTILS_ChunkList* chunk_list, const uint8_t** data, uint32_t* data_length);
void CAPTRANS_UTILS_FreeLine(const CAPTRANS_UTILS_ChunkList* chunk_list, const uint8_t* data);

/*===========================================================================*/
/**  @brief A utility to convert of PTS or STC value in ClockValue form to a
  *  32 bit unsigned integer.
  *
  *  @param[in]  val - a PTS or STC value in ClockValue form.
  *
  *  @return The value represented in milliseconds.
  */
/*===========================================================================*/
uint32_t CAPTRANS_UTILS_ConvertPtsToMilliSeconds(ClockValue val);

/*===========================================================================*/
/**  @brief A utility to validate ClockValues then calculate the difference in
  *  milliseconds between a PTS value and an STC value. The result is an integer
  *  which is positive if the PTS is greater than the STC.
  *
  *  @param[in]  pts - ClockValue structure containing the PTS.
  *  @param[in]  stc - ClockValue structure containing the STC.
  *  @return The difference in milliseconds.
  */
/*===========================================================================*/
int32_t CAPTRANS_UTILS_GetMilliSecondsUntilPts(ClockValue pts, ClockValue stc);

/*===========================================================================*/
/**  @brief A utility to validate ClockValues then calculate the difference in
  *  milliseconds between an STC value and a PTS value. The result is an integer
  *  which is positive if the STC is greater than the PTS (ie. latency).
  *  This is direct inverse of CAPTRANS_UTILS_GetMilliSecondsUntilPts
  *
  *  @param[in]  pts - ClockValue structure containing the PTS.
  *  @param[in]  stc - ClockValue structure containing the STC.
  *  @param[out] i_diff_ms - the latency in milliseconds.
  */
/*===========================================================================*/
int32_t CAPTRANS_UTILS_GetPtsMilliSecondsLatency(ClockValue pts, ClockValue stc);

/*===========================================================================*/
/**  @brief A utility to compare ClockValues within half ClockValue range.
  *  The result is an integer
  *     -1 if cv1 < cv2.
  *      0 if cv1 == cv2
  *      1 if cv1 > cv2.
  *
  *  @param[in]  cv1 - ClockValue structure containing the PTS.
  *  @param[in]  cv2 - ClockValue structure containing the STC.
  */
/*===========================================================================*/
int CAPTRANS_UTILS_ClockValueCmp(ClockValue cv1, ClockValue cv2);

/* EVO_PORT START */
/*===========================================================================*/
/**  Converts the string to integer.
  *
  *  @param[in]  char* string
  *  @param[out] int32_t* number
  */
/*===========================================================================*/
SYSTEM_STATUS CAPTRANS_UTILS_Atoi(char* string, int32_t* number);

/*===========================================================================*/
/**  @brief Add the job data into given list.
  *
  *  @param[in]  SYSTEMUTIL_DLIST_List_t list of job nodes.
  *  @param[in]  void *p_object_data     object data to be added.
  */
/*===========================================================================*/
SYSTEM_STATUS CAPTRANS_UTILS_AddDataInList(SYSTEMUTIL_DLIST_List_t list,void *p_object_data);
/* EVO_PORT END */


extern xint64_t g_captrans_utils_xint64_t_hour;
extern xint64_t g_captrans_utils_xint64_t_min;
extern xint64_t g_captrans_utils_xint64_t_sec;

extern xint64_t g_captrans_utils_xint64_t_STC_max;
extern xint64_t g_captrans_utils_xint64_t_STC_half_max;

/** @brief convert cint64_t number to string */
const char* xint64_t_to_string(const xint64_t* num, char* buffer, size_t buffer_length);

#ifdef CAPTRANS_DEBUG_MEMORY

#define CAPTRANS_ALLOC(size)                    CAPTRANS_UTILS_AllocStaticP(p_captrans_mem_pool_handle, (uint32_t)(size))
#define CAPTRANS_FREE(ptr)                      CAPTRANS_UTILS_FreeStaticP(p_captrans_mem_pool_handle, (void *)(ptr))
#define CAPTRANS_ALLOC_POOL(pool, size)         CAPTRANS_UTILS_AllocStaticP((pool), (uint32_t)(size))
#define CAPTRANS_FREE_POOL(pool, ptr)           CAPTRANS_UTILS_FreeStaticP((pool), (void *)(ptr))
#define CAPTRANS_MEMSET(s, c, n)                CAPTRANS_UTILS_memset((s), (c), (n))
#define CAPTRANS_MEMCPY(dest, src, n)           CAPTRANS_UTILS_memcpy((dest), (src), (n))

/**
 * @brief Debug version of memset to allow tracking of overruns.
 *
 * @param[in] s - Pointer to start of memory region to set.
 * @param[in] c - Value to set memory to.
 * @param[in] n - Number of bytes to be set.
 */
void * CAPTRANS_UTILS_memset(void * s, int c, size_t n);

/**
 * @brief Debug version of memcpy to allow tracking of overruns.
 *
 * @param[in] dest - Pointer to start of memory region to copy to.
 * @param[in] src  - Pointer to the start of memory region to copy from.
 * @param[in] n - Number of bytes to copy.
 */
void * CAPTRANS_UTILS_memcpy(void *dest, void *src, size_t n);

/**
 * @brief Debug version of MEMMAN_API_AllocStaticP used for memory debugging.
 *
 * @param[in] pool memory pool handle. Ignored by debug function
 * @param[in] size block size in bytes.
 *
 * @retval pointer - a pointer to the newly allocated block.
 * @retval NULL if the block could not be allocated.
 *
 * @note This function bypasses memman and calls alloc directly - it can be used to diagnose
 *       memory corruption in CAPTRANS.
*/
void * CAPTRANS_UTILS_AllocStaticP(MEMMAN_API_MemoryPoolHandle * hdl, uint32_t size);

/**
 * @brief Debug version of MEMMAN_API_FreeStaticP used for memory debugging..
 *
 * @param[in] pool memory pool handle. Ignored by debug function
 * @param[in] ptr pointer to the block.
 *
 * @retval #MEMMAN_API_STATUS_OK if the block was successfully freed.
 * @retval #MEMMAN_API_STATUS_INVALID_PARAMETER if freeing ptr fails
 *
 * @note This function bypasses memman and calls free directly - it can be used to diagnose
 *       memory corruption in CAPTRANS.
*/
SYSTEM_STATUS CAPTRANS_UTILS_FreeStaticP(MEMMAN_API_MemoryPoolHandle * hdl, void *ptr);

#elif defined (CAPTRANS_TEST)

#define CAPTRANS_ALLOC(size)  MEMMAN_API_AllocStaticP(p_captrans_test_mem_pool_handle, (uint32_t)(size))
#define CAPTRANS_FREE(ptr)    MEMMAN_API_FreeStaticP(p_captrans_test_mem_pool_handle, (void *)(ptr))
#define CAPTRANS_MEMSET(s, c, n)                memset((s), (c), (n))
#define CAPTRANS_MEMCPY(dest, src, n)          memcpy((dest), (src), (n))
#define CAPTRANS_ALLOC_POOL(pool, size)         MEMMAN_API_AllocStaticP((pool), (uint32_t)(size))
#define CAPTRANS_FREE_POOL(pool, ptr)           MEMMAN_API_FreeStaticP((pool), (void *)(ptr))
#else

#define CAPTRANS_ALLOC(size)  MEMMAN_API_AllocStaticP(p_captrans_mem_pool_handle, (uint32_t)(size))
#define CAPTRANS_FREE(ptr)    MEMMAN_API_FreeStaticP(p_captrans_mem_pool_handle, (void *)(ptr))
#define CAPTRANS_ALLOC_POOL(pool, size)         MEMMAN_API_AllocStaticP((pool), (uint32_t)(size))
#define CAPTRANS_FREE_POOL(pool, ptr)           MEMMAN_API_FreeStaticP((pool), (void *)(ptr))
#define CAPTRANS_MEMSET(s, c, n)                memset((s), (c), (n))
#define CAPTRANS_MEMCPY(dest, src, n)           memcpy((dest), (src), (n))

#endif /* CAPTRANS_DEBUG_MEMORY */

/*=========================================================================
End of File.
=========================================================================*/

#endif


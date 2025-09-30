#ifndef  MEMMAN_API_H_
#define  MEMMAN_API_H_

#include "system_common.h"

/**
  * \mainpage  CMC-F For Evolution
  * This document explains the various interfaces, constants & various
  * structures & enumerations used to implement CMC Framework in
  * compliance with the Evolution Middleware. The various modules that
  * will be supported in this component are explained herewith.
  *
  *
  *
  *
  *
  *
  * <div align="center">
  * <table border="1" cellpadding="5" cellspacing="2" width="100%" style="align:center">
  * <tr style="background-color:yellow"><th> Version Number </th><th> Change History</th> <th>Modified By</th> <th>Date of Modification</th><th> Change Description</th> </tr>
  * <tr>
  * <td rowspan="1" width="10%" style="text-align:center"> 1.6
  * </td>
  * <td> &nbsp;&nbsp;&nbsp;<b>DIAGLOG</b>\n
  *      &nbsp;&nbsp;&nbsp;<b>DBENGINE</b>\n
  * </td>
  * <td style="text-align:center" width="10%">
  * Akash R
  * </td>
  * <td style="text-align:center" width="15%">
  * 21-Jun-2012
  * </td>
  * <td>
  * Added #DIAG_LOG_ValidTrace(), #DIAG_LOG_FormatAndLogTraceBuffer(),
  * #DIAG_LOG_GetExpandedTraceBufferIdx(), #DBENGINE_API_Init(), #DBENGINE_API_Terminate()
  * for Panorama-Remote Debugging-feature.
  * </td>
  * </tr>
  * <tr>
  * <td rowspan="1" width="10%" style="text-align:center"> 1.5
  * </td>
  * <td> &nbsp;&nbsp;&nbsp;<b>SYSTEMITC</b>\n
  * </td>
  * <td style="text-align:center" width="10%">
  * Prathima K
  * </td>
  * <td style="text-align:center" width="15%">
  * 2-Mar-2012
  * </td>
  * <td>
  * Added interface SYSTEMITC_API_GetFileDescriptor required by RNC component.
  * </td>
  * </tr>
  * <tr>
  * <td rowspan="1" width="10%" style="text-align:center"> 1.4
  * </td>
  * <td> &nbsp;&nbsp;&nbsp;<b>SYSTEMUTIL</b>\n
  *                  &nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;Thread </b>\n
  *                  &nbsp;&nbsp;&nbsp;<b>SYSTEMTIME</b>\n
  * </td>
  * <td style="text-align:center" width="10%">
  * Madhusudhan N
  * </td>
  * <td style="text-align:center" width="15%">
  * 29-Feb-2012
  * </td>
  * <td>
  * New Interfaces which are used by the UMS component are added as a part of
  * Companion Device Support
  * </td>
  * </tr>
  * <tr>
  * <td rowspan="1" width="10%" style="text-align:center"> 1.3
  * </td>
  * <td> &nbsp;&nbsp;&nbsp;<b>HTTP_API</b>\n
  *                  &nbsp;&nbsp;&nbsp;<b>HTTP_API_ASYNC</b>\n
  *                  &nbsp;&nbsp;&nbsp;<b>HTTP_SOAP_API</b>\n
  * </td>
  * <td style="text-align:center" width="10%">
  * Prathima K
  * </td>
  * <td style="text-align:center" width="15%">
  * 16-Feb-2012
  * </td>
  * <td>
  * Added HTTP APIs, AYNC APIs, SOAP APIs needed by Panorama Agent to support
  * Panorama Feature for Evolution.
  * </td>
  * </tr>
  * <tr>
  * <td rowspan="1" width="10%" style="text-align:center"> 1.2
  * </td>
  * <td> &nbsp;&nbsp;&nbsp;<b>DBENGINE</b>\n
  * </td>
  * <td style="text-align:center" width="10%">
  * Vasundhara K
  * </td>
  * <td style="text-align:center" width="15%">
  * 14-Feb-2012
  * </td>
  * <td>
  * Currently during search the like function registered calls pattern compare
  * function which uses sqlite3ReadUtf8() during comparison of data. Whenever the
  * input ASCII character value is greater than 128 it results in undesirable results.
  * As a solution to this we are registering a new like function with our comparison
  * function through SQLITE create function. This implementation requires additional
  * interfaces for below SQLITE functions: sqlite3_value_text sqlite3_result_int
  * sqlite3_create_function
  * </td>
  * </tr>
  * <tr>
  * <td rowspan="1" width="10%" style="text-align:center"> 1.1
  * </td>
  * <td> &nbsp;&nbsp;&nbsp;<b>MEMMAN </b>\n
  *                  &nbsp;&nbsp;&nbsp;<b>DIAGLOG </b>\n
  *                  &nbsp;&nbsp;&nbsp;<b>SYSTEMALARM</b>\n
  *                  &nbsp;&nbsp;&nbsp;<b>SYSTEMUTIL </b>\n
  *                  &nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;XML </b>\n
  *                  &nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;Hash MD5 </b>\n
  *                  &nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;Thread </b>\n
  * </td>
  * <td style="text-align:center" width="10%">
  * T. Keerthi Kumar
  * </td>
  * <td style="text-align:center" width="15%">
  * 28-Dec-2011
  * </td>
  * <td>
  * Added support of New Milestone Info Log messaging interface
  * Added support for memory handling interfaces (like #MEMMAN_API_CallocStaticP(), #MEMMAN_API_GetMemorySize() and others
  * Added support to cancel/destroy system alarm after handling or Callback processing.
  * Added support for new thread interfaces (like #SYSTEMUTIL_THR_InitThreadParam, #SYSTEMUTIL_THR_SetStackSize,
  * #SYSTEMUTIL_THR_Self, #SYSTEMUTIL_THR_MutexTrylock, #SYSTEMUTIL_THR_CondTimedWait) Updated Mutex and
  * Conditional variable and Thread handling interfaces for UCOS Extension.
  * Added interfaces to support XML data processing functionality
  * Added interfaces to support for Hash MD5 functionality
  * </td>
  * </tr>
  * <tr>
  * <td rowspan="1" width="10%" style="text-align:center"> 1.0
  * </td>
  * <td> &nbsp;&nbsp;&nbsp;<b>DBENGINE </b>\n
  *                  &nbsp;&nbsp;&nbsp;<b>DIAGLOG </b>\n
  *                  &nbsp;&nbsp;&nbsp;<b>MEMMAN </b>\n
  *                  &nbsp;&nbsp;&nbsp;<b>SYSTEMALARM</b>\n
  *                  &nbsp;&nbsp;&nbsp;<b>SYSTEMCONFIG </b>\n
  *                  &nbsp;&nbsp;&nbsp;<b>SYSTEMITC </b>\n
  *                  &nbsp;&nbsp;&nbsp;<b>SYSTEMLANG </b>\n
  *                  &nbsp;&nbsp;&nbsp;<b>SYSTEMLOCATOR </b>\n
  *                  &nbsp;&nbsp;&nbsp;<b>SYSTEMSTRING </b>\n
  *                  &nbsp;&nbsp;&nbsp;<b>SYSTEMTIME </b>\n
  *                  &nbsp;&nbsp;&nbsp;<b>SYSTEMUTIL </b>\n
  *                  &nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;Common </b>\n
  *                  &nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;Context </b>\n
  *                  &nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;NSA </b>\n
  *                  &nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;Thread </b>\n
  *                  &nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;Dlist </b>\n
  *                  &nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;Handle </b>\n
  *                  &nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;Hash </b>\n
  *                  &nbsp;&nbsp;&nbsp;<b>ZLIB </b>\n
  * </td>
  * <td style="text-align:center" width="10%">
  * Akash R
  * </td>
  * <td style="text-align:center" width="15%">
  * 8-Feb-2011
  * </td>
  * <td>
  * Initial
  * </td>
  * </tr>
  * <tr>
  * <td> </td>
  * </tr>
  * </table> </div>
  *
  */

/** \defgroup MEMMAN MEMMAN

  */

/** \addtogroup MEMMAN
  * \{
  */
#if 0
 * <table>
 *  <tr><th> Version Number </th><th> Change Set  </th></tr>
 *  <tr><td rowspan="8"> 1.0        </td><td> Memory Management </td></tr>
 *                                <tr><td>Section Filter Management </td></tr>
 *                                <tr><td>System Utils - Thread, Double Link List, Context </td></tr>
 *                                <tr><td>System Time </td></tr>
 *                                <tr><td>System Alarm </td></tr>
 *                                <tr><td>System Language </td></tr>
 *                                <tr><td>System String </td></tr>
 *                                <tr><td>Inter Thread Context   </td></tr>
 *  </table>

#endif

/*!< \brief memman api id */
#define MEMMAN_API_ID (2)

/* Success or failure status of MEMMAN_API methods */
/*!< \brief Success status for MEMMAN_API */
#define MEMMAN_API_STATUS_OK                 SYSTEM_MAKE_COMPONENT_STATUS(MEMMAN_COMP_ID, MEMMAN_API_ID, SEVERITY_NONE,   0)
/*!< \brief Failure status for MEMMAN_API */
#define MEMMAN_API_STATUS_FAILURE            SYSTEM_MAKE_COMPONENT_STATUS(MEMMAN_COMP_ID, MEMMAN_API_ID, SEVERITY_SEVERE, 1)
/*!< \brief not initialized */
#define MEMMAN_API_STATUS_UNINITIALIZED      SYSTEM_MAKE_COMPONENT_STATUS(MEMMAN_COMP_ID, MEMMAN_API_ID, SEVERITY_SEVERE, 2)
/*!< \brief invalid parameter */
#define MEMMAN_API_STATUS_INVALID_PARAMETER  SYSTEM_MAKE_COMPONENT_STATUS(MEMMAN_COMP_ID, MEMMAN_API_ID, SEVERITY_SEVERE, 3)
/*!< \brief null pointer */
#define MEMMAN_API_STATUS_NULL_POINTER       SYSTEM_MAKE_COMPONENT_STATUS(MEMMAN_COMP_ID, MEMMAN_API_ID, SEVERITY_SEVERE, 4)
/*!< \brief no more system memory */
#define MEMMAN_API_STATUS_NO_MORE_MEMORY     SYSTEM_MAKE_COMPONENT_STATUS(MEMMAN_COMP_ID, MEMMAN_API_ID, SEVERITY_SEVERE, 5)
/*!< \brief shared pool */
#define MEMMAN_API_STATUS_POOL_EXISTS        SYSTEM_MAKE_COMPONENT_STATUS(MEMMAN_COMP_ID, MEMMAN_API_ID, SEVERITY_NONE, 6)
/*!< \brief operation impossible, pool still being shared */
#define MEMMAN_API_STATUS_POOL_STILL_SHARED  SYSTEM_MAKE_COMPONENT_STATUS(MEMMAN_COMP_ID, MEMMAN_API_ID, SEVERITY_NONE, 7)
/*!< \brief argument is not an allocator element */
#define MEMMAN_API_STATUS_NOT_ALLOCATOR_ELEM SYSTEM_MAKE_COMPONENT_STATUS(MEMMAN_COMP_ID, MEMMAN_API_ID, SEVERITY_SEVERE, 8)
/*!< \brief bad alignment */
#define MEMMAN_API_STATUS_BAD_ALIGNMENT      SYSTEM_MAKE_COMPONENT_STATUS(MEMMAN_COMP_ID, MEMMAN_API_ID, SEVERITY_SEVERE, 9)
/*!< \brief block is already free */
#define MEMMAN_API_STATUS_ALREADY_FREE       SYSTEM_MAKE_COMPONENT_STATUS(MEMMAN_COMP_ID, MEMMAN_API_ID, SEVERITY_SEVERE, 10)

/*!< \brief indicate that a memory block is not locked */
#define MEMMAN_API_UNLOCKED             (0)
/*!< \brief indicate that a memory block is locked */
#define MEMMAN_API_LOCKED               (1)
/*!< \brief indicate that a memory block lock or unlock failed */
#define MEMMAN_API_LOCK_ERR             (-1)


/*!< \brief boolean false value for MEMMAN_API */
#define MEMMAN_API_FALSE                (0)
/*!< \brief boolean true value for MEMMAN_API */
#define MEMMAN_API_TRUE                 (1)

/*!< \brief maximum length for pool names */
#define MEMMAN_API_MAX_POOL_NAME_LEN 32U

/*!< \brief maximum number of pools */
#ifndef CMCF_MEMMAN_MAX_NUM_POOL
#define MEMMAN_API_NB_POOL_MAX 40
#else
#define MEMMAN_API_NB_POOL_MAX CMCF_MEMMAN_MAX_NUM_POOL
#endif

/*!< \brief used to create a non-expandable memory pool */
#define MEMMAN_API_MEMORY_POOL_NO_CHUNK (0U)
/*!< \brief used to create a expandable memory pool that has no limit */
#define MEMMAN_API_MEMORY_POOL_NO_LIMIT (0xFFFFFFFFU)

/** \addtogroup MEMMAN_API_MEMORY_INFO
  * \{
  */
#define MEMMAN_API_MEMSTATUS_STATUS           (0x00000001U)
/*!< \brief only check status, no display */
#define MEMMAN_API_MEMSTATUS_USED_HANDLE      (0x00000002U)
/*!< \brief display used handle information */
#define MEMMAN_API_MEMSTATUS_FREE_HANDLE      (0x00000004U)
/*!< \brief display free handle information */
#define MEMMAN_API_MEMSTATUS_FREE_BLOCK       (0x00000008U)
/*!< \brief display free block information */
#define MEMMAN_API_MEMSTATUS_FREE_BLOCK_LIST  (0x00000020U)
/*!< \brief display free block list */
#define MEMMAN_API_MEMSTATUS_FREE_BLOCK_COUNT (0x00000040U)
/*!< \brief display free block count */
#define MEMMAN_API_MEMSTATUS_USED_MOVEABLE    (0x00000080U)
/*!< \brief display moveable block information */
#define MEMMAN_API_MEMSTATUS_USED_STATIC      (0x00000100U)
/*!< \brief display used static block information */
#define MEMMAN_API_MEMSTATUS_POOL_SIZE        (0x00000200U)
/*!< \brief display pool size information */

#define MEMMAN_API_MEMSTATUS_USED   (MEMMAN_API_MEMSTATUS_USED_HANDLE | \
                                     MEMMAN_API_MEMSTATUS_USED_MOVEABLE | \
                                     MEMMAN_API_MEMSTATUS_USED_STATIC)
/*!< \brief all used blocks */
#define MEMMAN_API_MEMSTATUS_FREE   (MEMMAN_API_MEMSTATUS_FREE_HANDLE | \
                                     MEMMAN_API_MEMSTATUS_FREE_BLOCK)
/*!< \brief all free blocks */
#define MEMMAN_API_MEMSTATUS_BLOCKS (MEMMAN_API_MEMSTATUS_FREE_BLOCK | \
                                     MEMMAN_API_MEMSTATUS_USED_MOVEABLE | \
                                     MEMMAN_API_MEMSTATUS_USED_STATIC)
/*!< \brief all blocks */
#define MEMMAN_API_MEMSTATUS_LISTS  (MEMMAN_API_MEMSTATUS_FREE_BLOCK_LIST | \
                                     MEMMAN_API_MEMSTATUS_FREE_BLOCK_COUNT)
/*!< \brief block lists */
#define MEMMAN_API_MEMSTATUS_ALL    (MEMMAN_API_MEMSTATUS_POOL_SIZE | \
                                     MEMMAN_API_MEMSTATUS_USED | \
                                     MEMMAN_API_MEMSTATUS_FREE | \
                                     MEMMAN_API_MEMSTATUS_LISTS)

/*!< \brief Memory consumption overhead */
#define MEMMAN_API_BYTE_OVERHEAD(NB_SIMULTANEOUS_BLOCKS) ((NB_SIMULTANEOUS_BLOCKS) * MEMMAN_API_GetMemorySize(MEMMAN_API_MemInfoBlockHeaderSize))

/*!< \brief This API is mapped to 2 param API in EVOLUTION */
#define MEMMAN_API_AllocStaticAlignP(a,b,c) MEMMAN_API_AllocStaticP(a,b)

/*!< \brief all information */

/** \addtogroup MEMMAN_API_MEMORY_INFO
  * \{
  */

/*!< \brief for the use of MEMMAN_API_GetMemorySize(). */
typedef enum MEMMAN_API_MemInfoTag {
    MEMMAN_API_MemInfoUNDEF = 0,
    MEMMAN_API_MemInfoPoolFreeSize,
    /*!< \brief available free size in block pool. */
    MEMMAN_API_MemInfoPoolTotalSize,
    /*!< \brief available total size in block pool. */
    MEMMAN_API_MemInfoBlockHeaderSize,
    /*!< \brief size of block header. */
    MEMMAN_API_MemInfoMaxAllocatedSize,
    /*!< \brief Maximum size allocated. */
    MEMMAN_API_MemInfoHighWaterMark,
    /*!< @brief Maximum size allocated. */
    MEMMAN_API_MemInfoLastValue
} MEMMAN_API_MemInfo;

/**
 * \brief Handle on a moveable memory block. The object must always be
 *       referred to by macro #MEMMAN_API_OBJECT_OF(HANDLE).
 *
 * \warning Moveable blocks must always be referred to by using macro
 *        #MEMMAN_API_OBJECT_OF(handle), and not directly by their address.
 */
typedef struct
{
    void *object;
} MEMMAN_API_Handle;

/*!< \brief  Points to the data zone relative to the handle */
#define   MEMMAN_API_OBJECT_OF(HANDLE)     (HANDLE)->object

/*!< \brief Handle on a memory pool. */
typedef struct MEMMAN_API_MemoryPoolHandleTag MEMMAN_API_MemoryPoolHandle;

/*!< \brief memory allocator. */
typedef struct MEMMAN_API_AllocatorTag MEMMAN_API_Allocator;


/*===========================================================================*/
/**
 * \brief Create an additional memory pool.
 * \param[out] pool handle on the newly created memory pool.
 * \param[in] name memory pool name.
 * \param[in] baseAddr memory pool base address.
 * \param[in] maxSize maximum size of the memory pool.
 *
 * \retval #MEMMAN_API_STATUS_OK if successful.
 * \retval #MEMMAN_API_STATUS_POOL_EXISTS pool already created, sharing it.
 * \retval #MEMMAN_API_STATUS_INVALID_PARAMETER invalid input.
 * \retval #MEMMAN_API_STATUS_FAILURE internal error.
 * \retval #MEMMAN_API_STATUS_NO_MORE_MEMORY not enough memory.
 *
 * \pre MEMMAN_API_Init() must have been called beforehand.
 *
 * \warning Spaces within pool name are substituted with underscores ('_').
 *
 * Create an additional memory pool, independent of the default memory
 * pool.
 * If a pool already exists with the same name, a new pool is not created,
 * and the handle of the existing pool is returned, along with a
 * #MEMMAN_API_STATUS_POOL_EXISTS status.\n
 * The memory pool is created with size  up to \e maxSize.
 * If \e baseAddr is not a null pointer, the space needed for the memory
 * pool is considered to be created by the calling function, and the memory
 * pool is created at \e baseAddr.\n
 * If \e baseAddr is a null pointer, the space needed for the memory pool is
 * allocated by the Memory Manager.\n
 * \n\n Note that some space within the memory pool will be reserved to store
 * internal data, and thus will not be available.
 *
 */
/*===========================================================================*/
SYSTEM_STATUS  MEMMAN_API_MemoryPoolCreateFixedSizeP(
                            MEMMAN_API_MemoryPoolHandle **pool,
                            char *name,
                            void *baseAddr,
                            size_t maxSize);
/*!< \brief This API is mapped to fixed size API in EVOLUTION */
#define MEMMAN_API_MemoryPoolCreateP(_a, _b, _c, _d, _e, _f, _g)\
            MEMMAN_API_MemoryPoolCreateFixedSizeP(_a, _b, _d, _e)

/*===========================================================================*/
/**
 * \brief Destroy a memory pool.
 * \param[in] pool handle on the memory pool.
 *
 * \retval #MEMMAN_API_STATUS_OK is successful.
 * \retval #MEMMAN_API_STATUS_NULL_POINTER \e pool is a null pointer.
 * \retval #MEMMAN_API_STATUS_POOL_STILL_SHARED the pool is still being shared.
 * \retval #MEMMAN_API_STATUS_FAILURE internal error.
 *
 * Destroy a memory pool. The blocks from this memory pool needn't
 * necessarily be freed before destroying the memory pool.
 * If the pool is shared between several components, it is not effectively
 * destroyed until all client components have called
 * MEMMAN_API_MemoryPoolDestroyP(), and #MEMMAN_API_STATUS_POOL_STILL_SHARED
 * is returned.
 */
/*===========================================================================*/
SYSTEM_STATUS MEMMAN_API_MemoryPoolDestroyP(
                        MEMMAN_API_MemoryPoolHandle *pool);

/*===========================================================================*/
/**
 * \brief Allocate a static block, in non-default memory pool.
 *
 * \param[in] pool memory pool handle.
 * \param[in] size block size in bytes.
 *
 * \retval void* start address for newly allocated block.
 *         NULL if the block could not be allocated.
 *
 */
/*===========================================================================*/
void* MEMMAN_API_AllocStaticP(
                            MEMMAN_API_MemoryPoolHandle *pool,
                            uint32_t size );
/*===========================================================================*/
/**
 * \brief Change the size of a static block, in non-default memory pool.
 *
 * \param[in] pool memory pool handle.
 * \param[in] ptr pointer to the block.
 * \param[in] askedSize new size requested.
 *
 * \retval pointer a pointer to the new block.
 * \retval NULL if there is not enough space to satisfy the request.
 *
 */
/*===========================================================================*/
void* MEMMAN_API_ReallocStaticP(
                               MEMMAN_API_MemoryPoolHandle *pool,
                               void *old_ptr, uint32_t askedSize);
/*===========================================================================*/
/**
 * \brief Allocate a static block and initialize to zero/nul.
 *
 * \param[in] pool      memory pool handle.
 * \param[in] nbelem    array of elements : array size
 * \param[in] size      size of each array element
 *
 * \retval void* start address for newly allocated block.
 *         NULL if the block could not be allocated.
 *
 */
/*===========================================================================*/
void* MEMMAN_API_CallocStaticP(
                              MEMMAN_API_MemoryPoolHandle * pool,
                              uint32_t nbelem, uint32_t size);
/*===========================================================================*/
/**
 * \brief Free a static block, in non-default memory pool.
 *
 * \param[in] pool memory pool handle.
 * \param[in] ptr start address of request block given while call
 *  MEMMAN_API_AllocStaticP.
 *
 * \retval #MEMMAN_API_STATUS_OK if block was successfully freed.
 * \retval #MEMMAN_API_STATUS_NULL_POINTER \e pool or \e handle is null
 *
 */
/*===========================================================================*/
SYSTEM_STATUS MEMMAN_API_FreeStaticP(
                        MEMMAN_API_MemoryPoolHandle *pool,
                        void* ptr);

/*===========================================================================*/
/**
 *    \brief Get memory size information, in non-default memory pool.
 *    \param[in] pool memory pool handle.
 *    \param[in] infoType type of the information requested:
 *               - #MEMMAN_API_MemInfoPoolTotalSize: total size of memory pool;
 *               - #MEMMAN_API_MemInfoHighWaterMark: total size of memory pool;
 *               - #MEMMAN_API_MemInfoPoolFreeSize: available free size in memory pool;
 *               - #MEMMAN_API_MemInfoBlockHeaderSize: size of a block header;
 *               - #MEMMAN_API_MemInfoMaxAllocatedSize: maximum size allocated.
 *
 *    \retval size a memory size in bytes.
 *
 *    Get memory size information.
 */
/*===========================================================================*/

uint32_t MEMMAN_API_GetMemorySizeP(MEMMAN_API_MemoryPoolHandle *pool,
                                   MEMMAN_API_MemInfo infoType);

/*===========================================================================*/
/**
 *    \brief Get the name of a memory pool.
 *    \param[in] pool memory pool handle.
 *    \param[out] dst destination buffer. The buffer length must be
 *                    MEMMAN_API_MAX_POOL_NAME_LEN.
 *
 *    \retval #MEMMAN_API_STATUS_OK if successful.
 *
 *    \retval #MEMMAN_API_STATUS_NULL_POINTER if \e pool is null
 *                                    (disabled when compiled with MEMMAN_TRUSTED_CLIENT).
 *
 *    \warning Spaces within pool name are substituted with underscores ('_').
 *
 *    Get the name of a memory pool.
 */
/*===========================================================================*/
SYSTEM_STATUS MEMMAN_API_MemoryPoolGetNameP(MEMMAN_API_MemoryPoolHandle *pool,
                                            char *dst);

/**   @brief Create a new fixed-size element allocator, in non-default memory pool.
      @param[in] pool memory pool handle.
      @param[in] elemSize element size.
      @param[in] elemNumber number of elements.
      @param[in] numberIncrement number of elements added each time the frame is extended.

      @retval allocator a pointer to the newly created allocator.
      @retval NULL if the allocator could not be created.

      Create a new fixed-size element allocator. An initial frame of size
      (@e elemNumber * @e elemSize) is created. This frame is expandable: when
      there are no more free elements, the frame is extended of
      @e numberIncrement elements.
      If numberIncrement = 0, no additional frame is ever created, and the allocator
      is not expandable.
      \n
*/
MEMMAN_API_Allocator *MEMMAN_API_CreateAllocatorP(MEMMAN_API_MemoryPoolHandle *pool,
                                                  uint32_t elemSize, uint32_t elemNumber,
                                                  uint32_t numberIncrement);

/**   @brief Destroy an allocator, in non-default memory pool.
      @param[in] pool memory pool handle.
      @param[in] theAllocator pointer to the allocator which is to be destroyed.

      @retval #MEMMAN_API_STATUS_OK if the allocator was successfully destroyed.
      @retval #MEMMAN_API_STATUS_FAILURE internal error.

      @retval #MEMMAN_API_STATUS_NULL_POINTER @e theAllocator is a null pointer
                                             (disabled when compiled with MEMMAN_TRUSTED_CLIENT).

      Destroy an allocator. The elements need not necessarily be freed before
      destroying the allocator.
*/
SYSTEM_STATUS MEMMAN_API_DestroyAllocatorP(MEMMAN_API_MemoryPoolHandle *pool,
                           MEMMAN_API_Allocator *theAllocator);


/**   @brief Allocate an element from a fixed-size element allocator, in non-default memory pool.
      @param[in] pool memory pool handle.
      @param[in] theAllocator pointer to the allocator from which the element
                 is to be allocated.

      @retval element a pointer to the newly allocated element.
      @retval NULL if the element could not be allocated.

      Allocate an element from a fixed-size element allocator. The size of the
      allocated element is the size given at allocator creation. If the
      allocator has no more free elements, then it is extended (for more
      details, refer to MEMMAN_API_CreateAllocator()) .
*/
void *MEMMAN_API_AllocElementP(MEMMAN_API_MemoryPoolHandle *pool,
               MEMMAN_API_Allocator *theAllocator);


/**   @brief Free an element from a given allocator, in non-default memory pool.
      @param[in] pool memory pool handle.
      @param[in] theAllocator pointer to the allocator from which the element
                 is to be freed.
      @param[in] theElement the element which is to be freed.

      @retval #MEMMAN_API_STATUS_OK if the element was successfully freed.
      @retval #MEMMAN_API_STATUS_INVALID_PARAMETER trying to free an element from the handle allocator.
      @retval #MEMMAN_API_STATUS_NOT_ALLOCATOR_ELEM if the element does not belong
                  to the specified allocator.

      @retval #MEMMAN_API_STATUS_BAD_ALIGNMENT if the element is badly aligned
                                              (disabled when compiled with MEMMAN_TRUSTED_CLIENT).
      @retval #MEMMAN_API_STATUS_ALREADY_FREE if the element is already free
                                              (disabled when compiled with MEMMAN_TRUSTED_CLIENT).

      Free an element from a given allocator. If the element is the only
      non-free element of its frame, and the frame is not the first empty frame,
      then the frame is also freed and the size of the allocator is reduced.
*/
SYSTEM_STATUS MEMMAN_API_FreeElementP(MEMMAN_API_MemoryPoolHandle *pool,
                      MEMMAN_API_Allocator *theAllocator, void *theElement);


void *MEMMAN_API_MapShared(const char *file, uint32_t size);

SYSTEM_STATUS MEMMAN_API_UnmapShared(void *ptr);

#ifdef ENABLE_MEMMAN_POOL_PROFILING
/**   @brief Print the status of given non-default memory pool.

      @param[in] pool memory pool handle.

      @retval #MEMMAN_API_STATUS_OK if successful.
      @retval #MEMMAN_API_STATUS_NULL_POINTER if pool handle is null.

      When clients request this API, it prints the below details of given memory pool.
        1. Pool Name
        2. Total Size of the Pool
        3. Free Size of the Pool
        4. Current usage size of the Pool

      Sample Logs: This API prints memory details in below format
        |===================================================================|
        |POOL_NAME                 TOTAL_SIZE    FREE_SIZE     USAGE_SIZE   |
        |===================================================================|
        |CMCF_POOL                 23564288      10607508      12956780     |
         -------------------------------------------------------------------
*/
SYSTEM_STATUS MEMMAN_API_PrintPoolStatus(MEMMAN_API_MemoryPoolHandle *pool);

/**   @brief Print the status of all created memory pools in CMCF Heap.

      @param[in] void

      @retval void

      Clients of CMCF MEMMAN HEAP shall request MEMMAN_API_MemoryPoolCreateP()API to create memory pool.
      It internally requests MEMMAN_API_MemoryPoolCreateFixedSizeP()-->MEMMAN_INT_MemoryPoolCreateFixedSizeP()
      function to create the Pool.On successful creation of memory pool, the handle will be stored in
      pool_list_head list.
      When clients request this API, it prints the below details of all created clients memory pool.
        1. Pool Name
        2. Total Size of the Pool
        3. Free Size of the Pool
        4. Current usage size of the Pool

      Sample Logs: This API prints memory details in below format
        |======================================================================|
        |#  POOL_NAME                 TOTAL_SIZE    FREE_SIZE     USAGE_SIZE   |
        |======================================================================|
        |1  CMCF_POOL                 23564288      10607508      12956780     |
        |----------------------------------------------------------------------|
        |2  IPCUTIL_MEMORY_POOL       524288        524288        0            |
        |----------------------------------------------------------------------|
        |3  ipc_tl                    10240         5348          4892         |
        |----------------------------------------------------------------------|
*/
void MEMMAN_API_PrintAllPoolStatus(void);
#endif /*ENABLE_MEMMAN_POOL_PROFILING*/

/**
  * \}
   */

/**
  * \}
  */

#endif  /* MEMMAN_API_H_ */


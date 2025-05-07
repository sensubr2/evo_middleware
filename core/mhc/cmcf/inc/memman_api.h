#ifndef  MEMMAN_API_H_
#define  MEMMAN_API_H_

#include "system_common.h"

/** \defgroup MEMMAN MEMMAN

  */

/** \addtogroup MEMMAN
  * \{
  */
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
#define MEMMAN_API_NB_POOL_MAX 20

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
#define   MEMMAN_API_OBJECT_OF(HANDLE)     (void *)HANDLE;

/*!< \brief Handle on a memory pool. */
typedef struct MEMMAN_API_MemoryPoolHandleTag MEMMAN_API_MemoryPoolHandle;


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
SYSTEM_STATUS MEMMAN_API_MemoryPoolCreateFixedSizeP(
                        MEMMAN_API_MemoryPoolHandle **  pool,
                        char *                          name,
                        void *                          baseAddr,
                        uint32_t                        maxSize );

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
 * \brief Allocate a moveable block, in non-default memory pool.
 *
 * \param[in] pool memory pool handle.
 * \param[in] size block size in bytes.
 *
 * \retval handle a handle on the newly allocated block.
 *         NULL if the block could not be allocated.
 *
 */
/*===========================================================================*/
void * MEMMAN_API_AllocStaticP(
                            MEMMAN_API_MemoryPoolHandle *pool,
                            uint32_t size );


/*===========================================================================*/
/**
 * \brief Free a moveable block, in non-default memory pool.
 *
 * \param[in] pool memory pool handle.
 * \param[in] handle handle on the block.
 *
 * \retval #MEMMAN_API_STATUS_OK if block was successfully freed.
 * \retval #MEMMAN_API_STATUS_NULL_POINTER \e pool or \e handle is null
 *
 */
/*===========================================================================*/
SYSTEM_STATUS MEMMAN_API_FreeStaticP(
                        MEMMAN_API_MemoryPoolHandle *pool,
                        void * handle);

/** \}
   */
#endif  /* MEMMAN_API_H_ */


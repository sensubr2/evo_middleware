 /**
 * @verbatim
 *
 * Copyright (c) NDS Limited 2005-2008
 *
 * P R O P R I E T A R Y  & C O N F I D E N T I A L
 *
 * The copyright of this code and related documentation together with
 * any other associated intellectual property rights are vested in
 * NDS Limited and may not be used except in accordance with the terms
 * of the licence that you have entered into with NDS Limited.
 * Use of this material without an express licence from NDS Limited
 * shall be an infringement of copyright and any other intellectual
 * property rights that may be incorporated with this material.
 *
 * Copyright (c) 1997 Kaz Kylheku <kaz@ashi.footprints.net>
 *
 * The original work has been modified
 *
 * @endverbatim
 *
 * @brief	A hash table implementation.
 */

#ifndef   _SYSTEMUTIL_HASH_H_
#define   _SYSTEMUTIL_HASH_H_

/******************************************************************************/
/***************************** I N C L U D E S ********************************/
/******************************************************************************/


/* Standard definitions */
#include <limits.h>
#include <stdint.h>
#include <stdbool.h>

/* System wide declarations & definitions */
#include "system_common.h"

/* SYSTEMUTIL components declarations & definitions*/
#include "systemutil_common.h"

/******************************************************************************/
/***************************** D E F I N I T I O N S **************************/
/******************************************************************************/

#ifdef __cplusplus
extern  "C"
{
#endif

/**

   @addtogroup SYSTEMUTIL_HASH

   This library provides a means to manage collections of elements, called hashes, that are not
   ordered. Each element in the collection has a unique key, which is used for searching and inserting. The
   intent is that the implementation is based on extendible hashing, and the interface allows for user-defined
   hashing functions. The number of elements that can be stored in a hash is limited; maximum number of
   entries in a hash is known as its capacity.

   Like arrays, hash tables provide constant-time O(1) lookup on average, regardless of the number
   of items in the table. However, the very rare worst-case lookup time can be as bad as O(n).

   @image html hash.png

   @par Example Code
   @par
   In this example the node is dynamically allocated by SYSTEMUTIL
   through the allocation of the context provided (gContext). For details on
   contexts, refer to SYSTEMUTIL_CTX_ContextCreate().
   @code

   SYSTEM_STATUS status;
   SYSTEMUTIL_CTX_Context gContext; // created by calling SYSTEMUTIL_CTX_ContextCreate()
   SYSTEMUTIL_HASH_Table_t htable;
   SYSTEMUTIL_HASH_Node_t hnode;
   void *data;                      // pointer to client-specific data
   void *key;                       // pointer to the corresponding key

   // Initialise the library
   status = SYSTEMUTIL_HASH_Init();
   // Check that status is ok

   // Create the hash table
   status = SYSTEMUTIL_HASH_Create(&htable,
                                   gContext,
                                   TABLE_SIZE, // arbitrary value
                                   NULL,       // use default comparison function
                                   NULL);      // use default hash function
   // Check that status is ok

   // Create a node and assign it a pointer to some specific data
   status = SYSTEMUTIL_HASH_NodeCreate(&hnode, gContext, data);
   // Check that status is ok

   // and insert it into the hash table
   status = SYSTEMUTIL_HASH_Insert(htable, hnode, key);
   // Check that status is ok

   // Use the hash table

   // Now remove the node from the hash table
   status = SYSTEMUTIL_HASH_Remove(htable, hnode);
   // Check that status is ok

   // Destroy the node
   status = SYSTEMUTIL_HASH_NodeDestroy(hnode);
   // Check that status is ok

   // And finally destroy the hash table
   status = SYSTEMUTIL_HASH_Destroy(htable);
   // Check that status is ok

   // Terminate the library
   status = SYSTEMUTIL_HASH_Term();
   // Check that status is ok

   @endcode

   @par
   In this example the node is client-supplied. For maximum efficiency when
   allocating a significant number of nodes, it is recommended to allocate the
   nodes through a MEMMAN fixed-size element allocator.
   @code

   SYSTEM_STATUS status;
   SYSTEMUTIL_CTX_Context gContext;         // created by calling SYSTEMUTIL_CTX_ContextCreate()
   SYSTEMUTIL_HASH_Table_t htable;
   SYSTEMUTIL_HASH_Node_t hnode;
   MEMMAN_API_MemoryPoolHandle *poolHandle; // memory pool of the client component
   MEMMAN_API_Allocator *ptAllocator;
   void *data;                              // pointer to client-specific data
   void *key;                               // pointer to the corresponding key

   // Initialise the library
   status = SYSTEMUTIL_HASH_Init();
   // Check that status is ok

   // Create the hash table
   status = SYSTEMUTIL_HASH_Create(&htable,
                                   gContext,
                                   TABLE_SIZE, // arbitrary value
                                   NULL,       // use default comparison function
                                   NULL);      // use default hash function
   // Check that status is ok

   // Create a MEMMAN fixed size allocator dedicated to node allocation
   ptAllocator = MEMMAN_API_CreateAllocatorP(poolHandle,
                                             sizeof(struct SYSTEMUTIL_HASH_NodeTag),
                                             128,   // arbitrary value
                                             32);   // arbitrary value
   // Check that ptAllocator is not null

   // Allocate a node
   hnode = MEMMAN_API_AllocElementP(poolHandle, ptAllocator);
   // Check that hnode is not null

   // Initialize the node, assign it a pointer to some specific data
   status = SYSTEMUTIL_HASH_NodeInit(hnode, gContext, data);
   // Check that status is ok

   // and insert it into the hash table
   status = SYSTEMUTIL_HASH_Insert(htable, hnode, key);
   // Check that status is ok

   // Use the hash table

   // Now remove the node from the hash table
   status = SYSTEMUTIL_HASH_Remove(htable, hnode);
   // Check that status is ok

   // Cleanup the node
   status = SYSTEMUTIL_HASH_NodeCleanup(hnode);
   // Check that status is ok

   // Free the node memory
   status = MEMMAN_API_FreeElementP(poolHandle, ptAllocator, hnode);
   // Check that status is ok

   // And finally destroy the hash table
   status = SYSTEMUTIL_HASH_Destroy(htable);
   // Check that status is ok

   // Terminate the library
   status = SYSTEMUTIL_HASH_Term();
   // Check that status is ok

   @endcode

   @{
 */

/**
 * @brief Number of nodes in a hash.
 */
    typedef uint32_t SYSTEMUTIL_HASH_Count_t;

/**
 * @brief Maximum number of nodes in a hash
 */
#define SYSTEMUTIL_HASHCOUNT_T_MAX   ((SYSTEMUTIL_HASH_Count_t) ULONG_MAX)

/**
 * @brief Hash table illegal value
 */
#define SYSTEMUTIL_HASH_TABLE_ILLEGAL_VALUE ((SYSTEMUTIL_HASH_Table_t) (NULL))

/**
 * @brief Hash node illegal value
 */
#define SYSTEMUTIL_HASH_NODE_ILLEGAL_VALUE ((SYSTEMUTIL_HASH_Node_t) (NULL))

/**
 * @brief Hashing function output value
 */
    typedef uint32_t SYSTEMUTIL_HASH_HashValue_t;

/**
 * @brief Maximum hash value
 */
#define SYSTEMUTIL_HASHVAL_T_MAX     ((SYSTEMUTIL_HASH_HashValue_t) ULONG_MAX)

/**
 * @brief Comparison function pointer type
 *
 * @retval integer less than 0 if dataLeft is less that dataRight.
 * @retval integer equal to 0 if dataLeft is equal to dataRight.
 * @retval integer greater than 0 if dataLeft is greater that dataRight.
 *
 */
    typedef int32_t(*SYSTEMUTIL_HASH_CompareFunc_t) (const void *keyLeft, const void *keyRight);

/**
 * @brief Hashing function pointer type
 *
 * The hashing function performs some computation on a key and produces an
 * integral value of type SYSTEMUTIL_HASH_HashValue_t based on that key. For best results, the
 * function should have a good randomness properties in *all* significant bits
 * over the set of keys that are being inserted into a given hash table. In
 * particular, the least significant bits of SYSTEMUTIL_HASH_HashValue_t are most significant to
 * the hash module. Only as the hash table expands are most significant bits
 * examined. Thus a function that has good distribution in its lower bits but
 * not upper is preferable to one that has poor distribution in the lower bits
 * but not the upper ones.
 */
    typedef SYSTEMUTIL_HASH_HashValue_t(*SYSTEMUTIL_HASH_KeyComputationFunc_t) (const void * key);

/**
 * @brief Hash node type
 */
    typedef struct SYSTEMUTIL_HASH_NodeTag *SYSTEMUTIL_HASH_Node_t;

/**
 * @brief Hash table type
 */
    typedef struct SYSTEMUTIL_HASH_TableTag *SYSTEMUTIL_HASH_Table_t;

/**
 * @brief Hash scanner structure, used for traversals of the data structure
 */
    typedef struct SYSTEMUTIL_HASH_TableScanTag SYSTEMUTIL_HASH_TableScan_t;

#include "systemutil_hash_private.h"

/******************************************************************************/
/**************************** I N T E R F A C E S *****************************/
/******************************************************************************/

/**
 * @brief	Initialize internal resources of SYSTEMUTIL_HASH library.
 *
 * @retval #SYSTEMUTIL_STATUS_OK			action successfully performed.
 */
    extern SYSTEM_STATUS SYSTEMUTIL_HASH_Init(void);

/**
 * @brief	Finalize internal resources of SYSTEMUTIL_HASH library.
 *
 * @pre		The library must have been initialized with SYSTEMUTIL_HASH_Init().
 *
 * @retval #SYSTEMUTIL_STATUS_OK			action successfully performed.
 */
    extern SYSTEM_STATUS SYSTEMUTIL_HASH_Term(void);

/**
 * @brief  Instantiate and initialize a hash table.
 *
 * @param[out]  hash            pointer to a pointer on an allocated hash table object.
 * @param[in]	ctx		pointer to a SYSTEMUTIL context created by calling SYSTEMUTIL_CTX_ContextCreate() function.
 * @param[in]   maxcount	the capacity of the hash which is initially empty. If SYSTEMUTIL_HASHCOUNT_T_MAX, then the table is 'unbounded'.
 * @param[in]   compare_fn	pointer to a comparaison function, if NULL a default comparison function is assigned by the implementation.
 * @param[in]   key_compute_fn	pointer to a hashing function, if NULL a default hashing function is assigned by the implementation.
 *
 * @note	The hash table is dynamically allocated. The table is extendible in that it will automatically
 * 		grow as its load factor increases beyond a certain threshold.
 *
 * @retval #SYSTEMUTIL_STATUS_OK			action successfully performed.
 * @retval #SYSTEMUTIL_STATUS_NULL_POINTER		at least one of the input parameters is a NULL pointer.
 * @retval #SYSTEMUTIL_STATUS_INVALID_OBJECT	the SYSTEMUTIL context is not valid
 * 							(not created by SYSTEMUTIL_CTX_ContextCreate() function).
 * @retval #SYSTEMUTIL_STATUS_INVALID_PARAMETER	'maxcount' is less than 2.
 * @retval #SYSTEMUTIL_STATUS_NO_MEMORY		no more memory to create a new 'hash' instance.
 */
    extern  SYSTEM_STATUS
        SYSTEMUTIL_HASH_Create(SYSTEMUTIL_HASH_Table_t * hash,
                               SYSTEMUTIL_CTX_Context  ctx,
                               SYSTEMUTIL_HASH_Count_t maxcount,
                               SYSTEMUTIL_HASH_CompareFunc_t compare_fn,
                               SYSTEMUTIL_HASH_KeyComputationFunc_t key_compute_fn);

/**
 * @brief  Destroy a hash table.
 *
 * @param[in]   hash	pointer to the hash table to destroy.
 *
 * @retval #SYSTEMUTIL_STATUS_OK			action successfully performed.
 * @retval #SYSTEMUTIL_STATUS_NULL_POINTER		at least one of the input parameters is a NULL pointer.
 */
    extern SYSTEM_STATUS SYSTEMUTIL_HASH_Destroy(SYSTEMUTIL_HASH_Table_t hash);

/**
 * @brief  Add a new node to the hash table.
 *
 * @param[in]   hash	pointer to a hash table.
 * @param[in]   hnode	pointer to the hash node to add.
 * @param[in]   key	pointer to a key.
 *
 * @note	The same key can not be inserted into a table twice.
 *
 *
 * @retval #SYSTEMUTIL_STATUS_OK			action successfully performed.
 * @retval #SYSTEMUTIL_STATUS_FULL			the hash table is full.
 * @retval #SYSTEMUTIL_STATUS_ALREADY_DONE		node already in a hash table.
 * @retval #SYSTEMUTIL_STATUS_FAILED		an inserted node already has the same key.
 * @retval #SYSTEMUTIL_STATUS_NULL_POINTER		at least one of the input parameters is a NULL pointer.
 * @retval #SYSTEMUTIL_STATUS_INVALID_OBJECT	the 'hash' instance is not valid
 * 							(not created by SYSTEMUTIL_HASH_Create() function).
 * @retval #SYSTEMUTIL_STATUS_INVALID_OBJECT	the 'hnode' instance(s) is not valid
 * 							(not created by SYSTEMUTIL_HASH_NodeCreate() function).
 */
    extern  SYSTEM_STATUS
        SYSTEMUTIL_HASH_Insert(SYSTEMUTIL_HASH_Table_t hash,
                               SYSTEMUTIL_HASH_Node_t hnode, const void *key);

/**
 * @brief  Find a node in the hash table and return a pointer to it.
 *
 * @param[in]     hash	pointer to a hash table.
 * @param[in]     key	pointer to a key.
 *
 * @retval	hnode	pointer to the node found in the hash table.
 * @retval	NULL	at least one input parameter is a NULL pointer.
 * @retval 	NULL	the 'hash' instance has node been created by SYSTEMUTIL_HASH_NodeCreate() call.
 */
    extern SYSTEMUTIL_HASH_Node_t SYSTEMUTIL_HASH_Lookup(SYSTEMUTIL_HASH_Table_t hash,
                                                         const void *key);

/**
 * @brief  Remove a node from a given hash table.
 *
 * @param[in]     hash	pointer to a hash table.
 * @param[in]     hnode	pointer to the hash node to remove.
 *
 * @retval #SYSTEMUTIL_STATUS_OK			action successfully performed.
 * @retval #SYSTEMUTIL_STATUS_NULL_POINTER		at least one of the input parameters is a NULL pointer.
 * @retval #SYSTEMUTIL_STATUS_FAILED		node is not into the hash table.
 * @retval #SYSTEMUTIL_STATUS_INVALID_OBJECT	the 'hash' instance is not valid
 * 							(not created by SYSTEMUTIL_HASH_Create() function).
 * @retval #SYSTEMUTIL_STATUS_INVALID_OBJECT	the 'hnode' instance(s) is not valid
 * 							(not created by SYSTEMUTIL_HASH_NodeCreate() function).
 */
    extern  SYSTEM_STATUS
        SYSTEMUTIL_HASH_Remove(SYSTEMUTIL_HASH_Table_t hash, SYSTEMUTIL_HASH_Node_t hnode);

/**
 * @brief  Replace the data element associated with the hash node.
 *
 * @param[in]  hnode	pointer to a hash node.
 * @param[in]  data	pointer to the user data object.
 *
 * @retval #SYSTEMUTIL_STATUS_OK			action successfully performed.
 * @retval #SYSTEMUTIL_STATUS_NULL_POINTER		at least one of the input parameters is a NULL pointer.
 * @retval #SYSTEMUTIL_STATUS_INVALID_OBJECT	the 'hnode' instance(s) is not valid
 * 							(not created by SYSTEMUTIL_HASH_NodeCreate() function).
 */
    extern SYSTEM_STATUS SYSTEMUTIL_HASH_NodePut(SYSTEMUTIL_HASH_Node_t hnode, void *data);

/**
 * @brief  Retrieve the data value associated with a given hash node.
 *
 * @param[in]   hnode	pointer to a hash node.
 *
 * @retval	data	pointer to data object associated to the given node.
 * @retval	NULL	at least one input parameter is a NULL pointer.
 * @retval 	NULL	the 'hnode' instance has node been created by SYSTEMUTIL_HASH_NodeCreate() call.
 */
    extern void *SYSTEMUTIL_HASH_NodeGet(SYSTEMUTIL_HASH_Node_t hnode);

/**
 * @brief Retrieve the key value associated with a given node.
 *
 * @param[in]   hnode	pointer to a hash node.
 *
 * @retval	key	pointer to data object associtaed to the give node.
 * @retval	NULL	at least one input parameter is a NULL pointer.
 * @retval 	NULL	the 'hnode' instance has node been created by SYSTEMUTIL_HASH_NodeCreate() call.
 */
    extern const void *SYSTEMUTIL_HASH_NodeGetKey(SYSTEMUTIL_HASH_Node_t hnode);

/**
 * @brief Get the number of nodes stored in the hash table.
 *
 * @param[in]   hash	pointer to a hash table.
 * @param[out]	count	pointer to store the number of nodes in the hash table.
 *
 * @retval #SYSTEMUTIL_STATUS_OK			action successfully performed.
 * @retval #SYSTEMUTIL_STATUS_NULL_POINTER		at least one of the input parameters is a NULL pointer.
 * @retval #SYSTEMUTIL_STATUS_INVALID_OBJECT	the 'hash' instance is not valid
 * 							(not created by SYSTEMUTIL_HASH_Create() function).
 */
    extern SYSTEM_STATUS SYSTEMUTIL_HASH_Count(SYSTEMUTIL_HASH_Table_t hash,
                                               SYSTEMUTIL_HASH_Count_t * count);

/**
 * @brief Get the hash table size.
 *
 * @param[in]   hash	pointer to a hash table.
 * @param[out]  hsize	pointer to store the hash table size value.
 *
 * @retval #SYSTEMUTIL_STATUS_OK			action successfully performed.
 * @retval #SYSTEMUTIL_STATUS_NULL_POINTER		at least one of the input parameters is a NULL pointer.
 * @retval #SYSTEMUTIL_STATUS_INVALID_OBJECT	the 'hash' instance is not valid
 * 							(not created by SYSTEMUTIL_HASH_Create() function).
 */
    extern SYSTEM_STATUS SYSTEMUTIL_HASH_Size(SYSTEMUTIL_HASH_Table_t hash,
                                              SYSTEMUTIL_HASH_Count_t * hsize);

/**
 * @brief  Check if the hash table is full.
 *
 * @param[in]   hash	pointer to a hash table.
 * @param[out]  isfull	pointer to store the result.
 *
 * @retval #SYSTEMUTIL_STATUS_OK			action successfully performed.
 * @retval #SYSTEMUTIL_STATUS_NULL_POINTER		at least one of the input parameters is a NULL pointer.
 * @retval #SYSTEMUTIL_STATUS_INVALID_OBJECT	the 'hash' instance is not valid
 * 							(not created by SYSTEMUTIL_HASH_Create() function).
 */
    extern SYSTEM_STATUS SYSTEMUTIL_HASH_IsFull(SYSTEMUTIL_HASH_Table_t hash, bool * isfull);

/**
 * @brief Check if the hash table is empty.
 *
 * @param[in]   hash      pointer to a hash table.
 * @param[out]  isempty            pointer to store the result.
 *
 * @retval #SYSTEMUTIL_STATUS_OK			action successfully performed.
 * @retval #SYSTEMUTIL_STATUS_NULL_POINTER		at least one of the input parameters is a NULL pointer.
 * @retval #SYSTEMUTIL_STATUS_INVALID_OBJECT	the 'hash' instance is not valid
 * 							(not created by SYSTEMUTIL_HASH_Create() function).
 */
    extern SYSTEM_STATUS SYSTEMUTIL_HASH_IsEmpty(SYSTEMUTIL_HASH_Table_t hash, bool * isempty);

/**
 * @brief Initialize a hash table scanner iterator.
 *
 * @param[in]  scan	pointer to a hash table scanner object.
 * @param[in]  hash     pointer to a hash table.
 *
 * @retval #SYSTEMUTIL_STATUS_OK			action successfully performed.
 * @retval #SYSTEMUTIL_STATUS_NULL_POINTER		at least one of the input parameters is a NULL pointer.
 * @retval #SYSTEMUTIL_STATUS_INVALID_OBJECT	the 'hash' instance is not valid
 * 							(not created by SYSTEMUTIL_HASH_Create() function).
 */
    extern  SYSTEM_STATUS
        SYSTEMUTIL_HASH_ScannerBegin(SYSTEMUTIL_HASH_TableScan_t * scan,
                                     SYSTEMUTIL_HASH_Table_t hash);

/**
 * @brief Retrieve the next node from the hash table.
 *
 * @param[in]   scan	pointer to a hash table scanner object.
 *
 * @retval	node	pointer to next node from the hash table.
 * @retval	NULL	at least one input parameter is a NULL pointer.
 */
    extern SYSTEMUTIL_HASH_Node_t SYSTEMUTIL_HASH_ScannerNext(SYSTEMUTIL_HASH_TableScan_t * scan);

/**
 * @brief  Delete a node that has been most recently obtained by SYSTEMUTIL_HASH_ScannerNext
 *         without destroying the validity of the iterator from which the node was obtained.
 *
 * @param[in]  hash         pointer to a hash table.
 * @param[in]  hnode        pointer to the obtained node.
 *
 * @retval #SYSTEMUTIL_STATUS_OK			action successfully performed.
 * @retval #SYSTEMUTIL_STATUS_NULL_POINTER		at least one of the input parameters is a NULL pointer.
 * @retval #SYSTEMUTIL_STATUS_INVALID_OBJECT	the 'hash' instance is not valid
 * 							(not created by SYSTEMUTIL_HASH_Create() function).
 * @retval #SYSTEMUTIL_STATUS_INVALID_OBJECT	the 'hnode' instance(s) is not valid
 * 							(not created by SYSTEMUTIL_HASH_NodeCreate() function).
 */
    extern SYSTEM_STATUS SYSTEMUTIL_HASH_ScannerRemove(SYSTEMUTIL_HASH_Table_t hash,
                                                       SYSTEMUTIL_HASH_Node_t hnode);

/**
 * @brief Create a hash table node dynamically and assign it the given data.
 *
 * @param[out]  hnode	pointer to a pointer on an allocated node object.
 * @param[in]	ctx	pointer to a SYSTEMUTIL context created by calling SYSTEMUTIL_CTX_ContextCreate() function.
 * @param[in]   data	data to store in the node created.
 *
 * @retval #SYSTEMUTIL_STATUS_OK			action successfully performed.
 * @retval #SYSTEMUTIL_STATUS_NULL_POINTER		at least one of the input parameters is a NULL pointer.
 * @retval #SYSTEMUTIL_STATUS_INVALID_OBJECT	the 'hash' instance is not valid
 * 							(not created by SYSTEMUTIL_HASH_Create() function).
 * @retval #SYSTEMUTIL_STATUS_INVALID_OBJECT	the 'hnode' instance(s) is not valid
 * 							(not created by SYSTEMUTIL_HASH_NodeCreate() function).
 * @retval #SYSTEMUTIL_STATUS_NO_MEMORY		no more memory to create a new 'hnode' instance.
 */
    extern SYSTEM_STATUS SYSTEMUTIL_HASH_NodeCreate(SYSTEMUTIL_HASH_Node_t * hnode,
                                                    SYSTEMUTIL_CTX_Context  ctx, void *data);

/**
 * @brief  Destroy a hash node
 *
 * @param[in]  hnode   pointer to a hash node
 *
 * @retval #SYSTEMUTIL_STATUS_OK			action successfully performed.
 * @retval #SYSTEMUTIL_STATUS_NULL_POINTER		at least one of the input parameters is a NULL pointer.
 * @retval #SYSTEMUTIL_STATUS_INVALID_OBJECT	the 'hnode' instance(s) is not valid
 * 							(not created by SYSTEMUTIL_HASH_NodeCreate() function).
 */
    extern SYSTEM_STATUS SYSTEMUTIL_HASH_NodeDestroy(SYSTEMUTIL_HASH_Node_t hnode);



/**
 * @brief Initialise a client-supplied hash table node and assign it the given data.
 *
 * @param[out]  hnode	pointer to a pointer to the client-supplied node object
 * @param[in]	ctx	pointer to a SYSTEMUTIL context created by calling SYSTEMUTIL_CTX_ContextCreate() function
 * @param[in]   data	data to store in the node
 *
 * @retval #SYSTEMUTIL_STATUS_OK			action successfully performed
 * @retval #SYSTEMUTIL_STATUS_NULL_POINTER		at least one of input parameter is a NULL pointer
 * @retval #SYSTEMUTIL_STATUS_INVALID_OBJECT	the SYSTEMUTIL context is not valid
 * 							(not created by SYSTEMUTIL_CTX_ContextCreate() function)
 *
 * @warning Before freeing the node memory the client must call SYSTEMUTIL_HASH_NodeCleanup().
 *
 */
    extern SYSTEM_STATUS SYSTEMUTIL_HASH_NodeInit(SYSTEMUTIL_HASH_Node_t hnode,
                                                  SYSTEMUTIL_CTX_Context ctx, void *data);

/**
 * @brief  Cleanup a hash node previously initialised by SYSTEMUTIL_HASH_NodeInit().
 *
 * @param[in]  hnode   pointer to the hash node
 *
 * @retval #SYSTEMUTIL_STATUS_OK			action successfully performed
 * @retval #SYSTEMUTIL_STATUS_NULL_POINTER		at least one of input parameter is a NULL pointer
 * @retval #SYSTEMUTIL_STATUS_INVALID_OBJECT	the 'hnode' instance(s) is not valid
 * 							(not initialised by SYSTEMUTIL_HASH_NodeInit() function)
 */
    extern SYSTEM_STATUS SYSTEMUTIL_HASH_NodeCleanup(SYSTEMUTIL_HASH_Node_t hnode);

/**
 * @brief   Remove all the nodes of the hash table and destroy or clean them up at once.
 *
 * @param[in]     hash hash table
 *
 * @retval #SYSTEMUTIL_STATUS_OK               action successfully performed
 * @retval #SYSTEMUTIL_STATUS_NULL_POINTER     NULL pointer
 * @retval #SYSTEMUTIL_STATUS_INVALID_OBJECT	the 'hash' instance is not valid
 * 							(not created by SYSTEMUTIL_HASH_Create() function).
 *
 * Every node in the hash table is removed from the hash table and is then subject to the SYSTEMUTIL_HASH_NodeDestroy()
 * or SYSTEMUTIL_HASH_NodeCleanup() function.
 */
    extern SYSTEM_STATUS SYSTEMUTIL_HASH_RemoveAndDestroyNodes(SYSTEMUTIL_HASH_Table_t hash);

    /**
     * @}
     */
#ifdef __cplusplus
}
#endif

#endif /*_SYSTEMUTIL_HASH_H_*/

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
 * @endverbatim
 *
 */

#ifndef   _SYSTEMUTIL_HASH_PRIVATE_H_
#define   _SYSTEMUTIL_HASH_PRIVATE_H_

/******************************************************************************/
/***************************** I N C L U D E S ********************************/
/******************************************************************************/


#include <pthread.h>

#include "systemutil_thread.h"
#include "systemutil_ctx.h"

/******************************************************************************/
/***************************** D E F I N I T I O N S **************************/
/******************************************************************************/

#ifdef __cplusplus
extern  "C"
{
#endif

#define _SYSTEMUTIL_HASH_Node_t SYSTEMUTIL_HASH_NodeTag
#define _SYSTEMUTIL_HASH_Table_t SYSTEMUTIL_HASH_TableTag
#define _SYSTEMUTIL_HASH_TableScan_t SYSTEMUTIL_HASH_TableScanTag

#if defined(DEBUG) || defined(RELEASE_DBG)
#define USE_SYSTEMUTIL_MTX
#else
#undef USE_SYSTEMUTIL_MTX
#endif

#if defined(USE_SYSTEMUTIL_MTX)
#define SYSTEMUTIL_HASH_P_Mutex_t  SYSTEMUTIL_THR_Mutex_t
#else
#define SYSTEMUTIL_HASH_P_Mutex_t  pthread_mutex_t
#endif

/**
 * @brief Hash chain node structure.
 */
    struct _SYSTEMUTIL_HASH_Node_t
    {
        uint32_t magic;

        SYSTEMUTIL_HASH_Node_t HashNodeNext;    /* !< @brief This is a pointer to the next * * node
                                                 * in the chain. In the last node of * * * a *
                                                 * chain, this pointer is null. */
        const void *HashKey;           /* !< @brief The key is a pointer to some user supplied data
                                        * that contains a unique identifier for each hash node in
                                        * a given table. The interpretation of the data is up to
                                        * the user. When creating or initializing a hash table, *
                                        * the user must supply a pointer to a function for
                                        * comparing two keys, and a pointer to a function for
                                        * hashing a key into a numeric value. */
        void   *HashData;              /* !< @brief The value is a user-supplied pointer to void
                                        * which may refer to any data object. It is not interpreted
                                        * * * * * * in any way by the hashing module. */
        SYSTEMUTIL_HASH_HashValue_t HashVal;    /* !< @brief The hashed key is stored in each node
                                                 * so that * * we don't have to rehash each key
                                                 * when the table must * * grow or shrink. */
        SYSTEMUTIL_CTX_Context ptContext;
    };

/**
 * @brief The hash table control structure. It keeps track of information
 * about a hash table, as well as the hash table itself.
 */
    struct _SYSTEMUTIL_HASH_Table_t
    {
        uint32_t magic;

        SYSTEMUTIL_HASH_Node_t *HashTable;      /* !< @brief Pointer to the hash table * * proper.
                                                 * The * table is an array of * * pointers to hash
                                                 * nodes (of type * * SYSTEMUTIL_HASH_Node_t). If
                                                 * the table * * is empty, every element of this
                                                 * table is * * * a null pointer. A non-null entry
                                                 * * points * to the first element of a chain * of
                                                 * nodes. */
        SYSTEMUTIL_HASH_Count_t NbChainPointers;        /* !< @brief This member keeps track of the
                                                         * size of the hash table - that is, the
                                                         * number of chain pointers. */
        SYSTEMUTIL_HASH_Count_t HashNodeCount;  /* !< @brief The count member maintains the number
                                                 * * of elements that are presently in the hash *
                                                 * table. */
        SYSTEMUTIL_HASH_Count_t HashNodeMaxCount;       /* !< @brief The maximum count is the
                                                         * greatest * number of nodes that can
                                                         * populate this table. * If the table
                                                         * contains this many nodes, no more * can
                                                         * be inserted, and the hash_isfull() *
                                                         * function returns true. */
        SYSTEMUTIL_HASH_Count_t HighMark;       /* !< @brief The high mark is a population
                                                 * threshold, * measured as a number of nodes,
                                                 * which, if exceeded, will * trigger a table
                                                 * expansion. Only dynamic hash tables are *
                                                 * subject to this expansion. */
        SYSTEMUTIL_HASH_Count_t LowMark;        /* !< @brief The low mark is a minimum population
                                                 * threshold, measured as a number of nodes. If the
                                                 * * * table population drops below this value, a
                                                 * table shrinkage will occur. Only dynamic tables
                                                 * are subject to this reduction.  No table will
                                                 * shrink beneath a certain absolute minimum number
                                                 * of nodes. */
        SYSTEMUTIL_HASH_CompareFunc_t HashCompare;      /* !< @brief This is the a pointer to the *
                                                         * hash * * * table's comparison function.
                                                         * * The function is set once at
                                                         * initialization or * creation time. */
        SYSTEMUTIL_HASH_KeyComputationFunc_t HashKeyComputation;        /* !< @brief Pointer to the
                                                                         * table's hashing
                                                                         * function, set once at
                                                                         * creation or
                                                                         * initialization time. */
        SYSTEMUTIL_HASH_HashValue_t HashMask;   /* !< @brief The current hash table mask. If the
                                                 * size of the * hash table is 2^N, this value has
                                                 * its low N bits set to * 1, and the others clear.
                                                 * It is used to select bits from * the result of
                                                 * the hashing function to compute an index * into
                                                 * the table. */
        int32_t HashDynamic;           /* !< @brief A flag which indicates whether the table is to
                                        * * be dynamically resized. It is set to 1 in dynamically *
                                        * * * * allocated tables, 0 in tables that are statically *
                                        * allocated. */
        SYSTEMUTIL_CTX_Context ptContext;

        SYSTEMUTIL_HASH_P_Mutex_t HashTableMutex;
    };

/**
 * @struct	_SYSTEMUTIL_HASH_TableScan_t
 *
 * Hash scanner structure, used for traversals of the data structure.
 */

    struct _SYSTEMUTIL_HASH_TableScan_t
    {
        SYSTEMUTIL_HASH_Table_t HashTable;      /* !< @brief Pointer to the hash table that * is *
                                                 * * being traversed. */
        SYSTEMUTIL_HASH_HashValue_t HashChainRef;       /* !< @brief Reference to the current chain
                                                         * in the * table being traversed (the
                                                         * chain that contains * the next node that
                                                         * shall be retrieved). */
        SYSTEMUTIL_HASH_Node_t HashNodeNext;    /* !< @brief Pointer to the node that will * be * *
                                                 * retrieved by the subsequent call * to * *
                                                 * hash_scan_next(). */

    };
#ifdef __cplusplus
}
#endif

#endif /*_SYSTEMUTIL_HASH_PRIVATE_H_*/

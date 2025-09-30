/**
 * @file	systemutil_hash.c
 *
 * @verbatim
 *
 * Copyright (c) NDS Limited 2005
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
 * @project		$project $
 * @component		$component $
 * @interface		$filename$
 * @identifier		$id   $
 * @creation		$date $
 * @author		$author $
 * @version		$revision $
 * @modification	$author:$$date:$$modtime:$
 *
 */

/*
 * Copyright (C) 1997 Kaz Kylheku <kaz@ashi.footprints.net>
 *
 * The original work has been modified.
 *
 */

/******************************************************************************/
/******************************************************************************/
/******************************************************************************/

#include <stdlib.h>
#include <stddef.h>
#include <pthread.h>
#include <string.h>
#include <assert.h>



#include "system_common.h"
#include "diag_log.h"

#ifdef ENABLE_MEMORY_CHECKER
#include "mem_check.h"
#endif

#include "memman_api.h"
#include "mem_defs.h"
#include "memman.h"
#include "systemutil_common.h"
#include "systemutil_ctx.h"
#include "systemutil_thread.h"
#include "systemitc_common.h"
#include "systemitc_internal.h"
#include "systemitc_api.h"


#include "systemutil_hash.h"
//#include "systemutil_thread.h"
#include "systemutil_err_private.h"
#include "systemutil_ctx_private.h"

/******************************************************************************/
/******************************************************************************/
/******************************************************************************/

E_DEF_MODULE("systemutil_hash.c");

/******************************************************************************/
/******************************************************************************/
/******************************************************************************/

#define SYSTEMUTIL_HASH_INIT_BITS	    6
#define SYSTEMUTIL_HASH_INIT_SIZE	    (1U << (SYSTEMUTIL_HASH_INIT_BITS)) /* must be power of two */
#define SYSTEMUTIL_HASH_INIT_MASK	    ((SYSTEMUTIL_HASH_INIT_SIZE) - 1)

#define   next      HashNodeNext
#define   key       HashKey
#define   data      HashData
#define   hkey      HashVal

#define   ptable    HashTable
#define   nchains   NbChainPointers
#define   nodecount HashNodeCount
#define   maxcount  HashNodeMaxCount
#define   highmark  HighMark
#define   lowmark   LowMark
#define   compare   HashCompare
#define   function  HashKeyComputation
#define   allocnode HashNodeAlloc
#define   freenode  HashNodeFree
#define   mask      HashMask
#define   dynamic   HashDynamic

#define   table     HashTable
#define   chain     HashChainRef

#define ctx ptContext
#define mtx HashTableMutex

/******************************************************************************/
/******************************************************************************/
/******************************************************************************/

#define HASH_MAGIC             (0xE00B83FFU)
#define HASHNODE_MAGIC_INVALID (0x417A4572U)
#define HASHNODE_MAGIC_DYNAMIC (0x51734466U)
#define HASHNODE_MAGIC_STATIC  (0x57784376U)

#define IS_HASHNODE_STATIC(node) ((node)->magic == HASHNODE_MAGIC_STATIC)
#define IS_HASHNODE_DYNAMIC(node) ((node)->magic == HASHNODE_MAGIC_DYNAMIC)
#define IS_HASHNODE(node) (IS_HASHNODE_DYNAMIC(node) || IS_HASHNODE_STATIC(node))

#define __PROTECTED__           /* Declare function using locks */
#define __UNPROTECTED__         /* Declare function not using locks */

/******************************************************************************/

#define SYSTEMUTIL_HASH_P_Root(D)			((D)->nilnode.left)
#define SYSTEMUTIL_HASH_P_Nil(D)			(&(D)->nilnode)

#define SYSTEMUTIL_HASH_DEPTH_MAX 			(64)

#if defined(DEBUG) || defined(RELEASE_DBG)
#define USE_SYSTEMUTIL_MTX
#else
#undef USE_SYSTEMUTIL_MTX
#endif

#if defined(USE_SYSTEMUTIL_MTX)
#define SYSTEMUTIL_HASH_P_MutexInit(T, attr, ctx)   do { if((NULL != (T))) { SYSTEMUTIL_THR_MutexInit(&((SYSTEMUTIL_HASH_Table_t ) (T))->mtx, (attr), (ctx)); }} while(0)
#define SYSTEMUTIL_HASH_P_MutexLock(T)              do { if((NULL != (T)) && (HASH_MAGIC == (T)->magic) && !is_locked) { SYSTEM_STATUS __status = SYSTEMUTIL_THR_MutexLock(&((SYSTEMUTIL_HASH_Table_t ) (T))->mtx); if(SYSTEM_STATUS_IS_OK(__status)) { is_locked = true; } }} while(0)
#define SYSTEMUTIL_HASH_P_MutexTrylock(T)           do { if((NULL != (T)) && (HASH_MAGIC == (T)->magic)) { SYSTEM_STATUS __status = SYSTEMUTIL_THR_MutexTrylock(&((SYSTEMUTIL_HASH_Table_t ) (T))->mtx); if(SYSTEM_STATUS_IS_OK(__status)) { is_locked = true; } }} while(0)
#define SYSTEMUTIL_HASH_P_MutexUnlock(T)            do { if((NULL != (T)) && (HASH_MAGIC == (T)->magic) && is_locked) { SYSTEM_STATUS __status = SYSTEMUTIL_THR_MutexUnlock(&((SYSTEMUTIL_HASH_Table_t ) (T))->mtx); if(SYSTEM_STATUS_IS_OK(__status)) { is_locked = false; } }} while(0)
#define SYSTEMUTIL_HASH_P_MutexDestroy(T)           do { if((NULL != (T)) && (HASH_MAGIC == (T)->magic)) { SYSTEM_STATUS __status = SYSTEMUTIL_THR_MutexDestroy(&((SYSTEMUTIL_HASH_Table_t ) (T))->mtx); __status = __status; /* MISRA */}} while(0)
#else
#define SYSTEMUTIL_HASH_P_MutexInit(T, attr, ctx)   do { if((NULL != (T))) { ((0 == pthread_mutex_init(&((SYSTEMUTIL_HASH_Table_t ) (T))->mtx, (attr))) ? SYSTEMUTIL_STATUS_OK : SYSTEMUTIL_STATUS_FAILED); }} while(0)
#define SYSTEMUTIL_HASH_P_MutexLock(T)              do { if((NULL != (T)) && (HASH_MAGIC == (T)->magic) && !is_locked) { SYSTEM_STATUS __status = ((0 == pthread_mutex_lock(&((SYSTEMUTIL_HASH_Table_t ) (T))->mtx)) ? SYSTEMUTIL_STATUS_OK : SYSTEMUTIL_STATUS_FAILED); if(SYSTEM_STATUS_IS_OK(__status)) { is_locked = true; } }} while(0)
#define SYSTEMUTIL_HASH_P_MutexTrylock(T)           do { if((NULL != (T)) && (HASH_MAGIC == (T)->magic)) { SYSTEM_STATUS __status = ((0 == pthread_mutex_trylock(&((SYSTEMUTIL_HASH_Table_t ) (T))->mtx)) ? SYSTEMUTIL_STATUS_OK : SYSTEMUTIL_STATUS_FAILED); if(SYSTEM_STATUS_IS_OK(__status)) { is_locked = true; } }} while(0)
#define SYSTEMUTIL_HASH_P_MutexUnlock(T)            do { if((NULL != (T)) && (HASH_MAGIC == (T)->magic) && is_locked) { SYSTEM_STATUS __status = ((0 == pthread_mutex_unlock(&((SYSTEMUTIL_HASH_Table_t ) (T))->mtx)) ? SYSTEMUTIL_STATUS_OK : SYSTEMUTIL_STATUS_FAILED); if(SYSTEM_STATUS_IS_OK(__status)) { is_locked = false; } }} while(0)
#define SYSTEMUTIL_HASH_P_MutexDestroy(T)           do { if((NULL != (T)) && (HASH_MAGIC == (T)->magic)) { ((0 == pthread_mutex_destroy(&((SYSTEMUTIL_HASH_Table_t ) (T))->mtx)) ? SYSTEMUTIL_STATUS_OK : SYSTEMUTIL_STATUS_FAILED); }} while(0)
#endif

/******************************************************************************/
/******************************************************************************/
/******************************************************************************/

static int32_t giHashValBit = 0;

extern SYSTEMUTIL_THR_Mutex_t goInitMutex;
static uint32_t guiInitCounter = 0;

/******************************************************************************/
/**************************** Private Methods *********************************/
/******************************************************************************/

__UNPROTECTED__ static SYSTEMUTIL_HASH_HashValue_t
SYSTEMUTIL_HASH_P_DefaultKeyComputationMethod(const void *);
__UNPROTECTED__ static int32_t SYSTEMUTIL_HASH_P_DefaultCompareMethod(const void *, const void *);
__UNPROTECTED__ static void SYSTEMUTIL_HASH_P_ComputeBits(void);
__UNPROTECTED__ static bool SYSTEMUTIL_HASH_P_IsPowerOfTwo(SYSTEMUTIL_HASH_HashValue_t);
__UNPROTECTED__ static void SYSTEMUTIL_HASH_P_ClearTable(SYSTEMUTIL_HASH_Table_t);
__UNPROTECTED__ static SYSTEM_STATUS SYSTEMUTIL_HASH_P_GrowTable(SYSTEMUTIL_HASH_Table_t);
__UNPROTECTED__ static SYSTEM_STATUS SYSTEMUTIL_HASH_P_ShrinkTable(SYSTEMUTIL_HASH_Table_t);
__UNPROTECTED__ static bool SYSTEMUTIL_HASH_P_Verify(SYSTEMUTIL_HASH_Table_t);
__UNPROTECTED__ static SYSTEMUTIL_HASH_Node_t SYSTEMUTIL_HASH_P_Lookup(SYSTEMUTIL_HASH_Table_t hash,
                                                                       const void *);

/******************************************************************************/

/*
 * Compute the number of bits in the SYSTEMUTIL_HASH_HashValue_t type.  We know that SYSTEMUTIL_HASH_HashValue_t
 * is an uint32_tegral type. Thus the highest value it can hold is a
 * Mersenne number (power of two, less one). We initialize a SYSTEMUTIL_HASH_HashValue_t
 * object with this value and then shift bits out one by one while counting.
 * Notes:
 */

__UNPROTECTED__ void SYSTEMUTIL_HASH_P_ComputeBits(void)
{
    SYSTEMUTIL_HASH_HashValue_t val = SYSTEMUTIL_HASHVAL_T_MAX; /* SYSTEMUTIL_HASHCOUNT_T_MAX is a
                                                                 * * * Mersenne number - one that
                                                                 * is * * one less than a power of
                                                                 * two. * * This means that its
                                                                 * binary * * representation
                                                                 * consists of all * * * * * one
                                                                 * bits, and hence * ``val'' is *
                                                                 * initialized to all * one bits. */
    int32_t bits = 0;

    while (val)                 /* While bits remain in val, we increment the bit count and shift
                                 * it to the right, replacing the topmost bit by zero. */

    {
        bits++;
        val >>= 1;
    }

    giHashValBit = bits;
}

/******************************************************************************/

/*
 * Verify whether the given argument is a power of two.
 */

__UNPROTECTED__ bool SYSTEMUTIL_HASH_P_IsPowerOfTwo(SYSTEMUTIL_HASH_HashValue_t x)
{
    return ((((uint32_t) x) & (((uint32_t) x) - 1U)) == 0);     /* cf.
                                                                 * "http://aggregate.ee.engr.uky.edu/MAGIC/#Is%20Power%20of%202"
                                                                 */
}

/******************************************************************************/

/*
 * Initialize the table of pointers to null.
 */

__UNPROTECTED__ void SYSTEMUTIL_HASH_P_ClearTable(SYSTEMUTIL_HASH_Table_t hash)
{
    SYSTEMUTIL_HASH_HashValue_t i;

    for (i = 0; i < hash->nchains; i++)
    {
        hash->ptable[i] = NULL;
    }
}

/******************************************************************************/

/*
 * Double the size of a dynamic table. This works as follows. Each chain splits
 * into two adjacent chains.  The shift amount increases by one, exposing an
 * additional bit of each hashed key. For each node in the original chain, the
 * value of this newly exposed bit will decide which of the two new chains will
 * receive the node: if the bit is 1, the chain with the higher index will have
 * the node, otherwise the lower chain will receive the node. In this manner,
 * the hash table will continue to function exactly as before without having to
 * rehash any of the keys.
 */
__UNPROTECTED__ SYSTEM_STATUS SYSTEMUTIL_HASH_P_GrowTable(SYSTEMUTIL_HASH_Table_t hash)
{
    SYSTEM_STATUS status = SYSTEMUTIL_STATUS_OK;
    SYSTEMUTIL_HASH_Node_t *newtable = NULL;

    E_ENTER("HASH_P_GrowTable");

    /* The new number of chains is twice the old number of chains. */
    SYSTEMUTIL_CTX_MALLOC(status, newtable, (SYSTEMUTIL_HASH_Node_t *), hash->ctx, (sizeof(*newtable) * (hash->nchains) * 2));
    SYSTEMUTIL_FAIL_IF((newtable == NULL), SYSTEMUTIL_STATUS_NO_MEMORY);

    memcpy(newtable, hash->ptable, sizeof(*newtable) * (hash->nchains));

    SYSTEMUTIL_CTX_FREE(status, hash->ctx, hash->ptable);

    if (newtable)
    {                           /* If the reallocation was successful, we perform the rest of the
                                 * growth * algorithm, otherwise we do nothing. */

        SYSTEMUTIL_HASH_HashValue_t mask = (hash->mask << 1) | 1;       /* The new mask is one bit
                                                                         * wider * than the
                                                                         * previous, revealing a *
                                                                         * new bit in all hashed
                                                                         * keys. */

        SYSTEMUTIL_HASH_HashValue_t exposed_bit = mask ^ hash->mask;    /* The exposed_bit variable
                                                                         * holds a mask with which
                                                                         * each hashed key can be
                                                                         * AND-ed to test the value
                                                                         * of its newly exposed
                                                                         * bit.
                                                                         */
        SYSTEMUTIL_HASH_HashValue_t chain;

        SYSTEMUTIL_FAIL_IF((mask == hash->mask), SYSTEMUTIL_STATUS_FAILED);

        for (chain = 0; chain < hash->nchains; chain++) /* Now loop over each chain in the table
                                                         * and sort its nodes into * two * chains
                                                         * based on the value of each node's newly
                                                         * exposed hash bit. */
        {
            SYSTEMUTIL_HASH_Node_t low_chain = NULL, high_chain = NULL, hptr, next;

            for (hptr = newtable[chain]; hptr != NULL; hptr = next)
            {
                next = hptr->next;

                if (hptr->hkey & exposed_bit)
                {
                    hptr->next = high_chain;
                    high_chain = hptr;
                }
                else
                {
                    hptr->next = low_chain;
                    low_chain = hptr;
                }
            }

            newtable[chain] = low_chain;        /* The low chain replaces the current chain.  The
                                                 * high chain goes into the corresponding sister
                                                 * chain in the upper half of the table. */
            newtable[chain + hash->nchains] = high_chain;
        }

        hash->ptable = newtable;        /* We have finished dealing with the chains and nodes. We
                                         * now update the various bookeeping fields of the hash
                                         * structure. */
        hash->mask = mask;
        hash->nchains *= 2;
        hash->lowmark *= 2;
        hash->highmark *= 2;
    }

    assert(SYSTEMUTIL_HASH_P_Verify(hash));

  E_EXIT:
    if (!SYSTEM_STATUS_IS_OK(status))
    {
        if (hash != NULL)
        {
            SYSTEMUTIL_FAILURE_LOG(hash->ctx, status);
            if (newtable != NULL)
            {
                hash->ctx->freeFn(newtable);
            }
        }
    }

    return status;
}

/******************************************************************************/

/*
 * Cut a table size in half. This is done by folding together adjacent chains
 * and populating the lower half of the table with these chains. The chains are
 * simply spliced together. Once this is done, the whole table is reallocated
 * to a smaller object.
 * Notes:
 */
__UNPROTECTED__ SYSTEM_STATUS SYSTEMUTIL_HASH_P_ShrinkTable(SYSTEMUTIL_HASH_Table_t hash)
{
    SYSTEM_STATUS status = SYSTEMUTIL_STATUS_OK;
    SYSTEMUTIL_HASH_HashValue_t chain, nchains;
    SYSTEMUTIL_HASH_Node_t *newtable = NULL, low_tail, low_chain, high_chain;

    E_ENTER("HASH_P_ShrinkTable");

    SYSTEMUTIL_FAIL_IF_NOT(hash->nchains >= 2, SYSTEMUTIL_STATUS_FAILED);       /* It is illegal to
                                                                                 * have a hash
                                                                                 * table with one
                                                                                 * slot. This would
                                                                                 * mean that
                                                                                 * hash->shift is
                                                                                 * equal to
                                                                                 * giHashValBit,
                                                                                 * an illegal
                                                                                 * shift value.
                                                                                 * Also, other
                                                                                 * things could go
                                                                                 * * wrong, such as
                                                                                 * hash->lowmark
                                                                                 * becoming zero. */
    nchains = hash->nchains / 2;

    for (chain = 0; chain < nchains; chain++)
    {
        low_chain = hash->ptable[chain];        /* Looping over each pair of sister chains, the
                                                 * low_chain is set to * point to the head node of
                                                 * the chain in the lower half of the table, * and
                                                 * high_chain points to the head node of the sister
                                                 * * * in the upper half. */

        high_chain = hash->ptable[chain + nchains];

        /* The intent here is to compute a pointer to the last node of the lower chain into the
         * low_tail variable. If this chain is empty, low_tail ends up with a null value. */
        for (low_tail = low_chain; low_tail && low_tail->next; low_tail = low_tail->next);

        if (low_chain != 0)     /* If the lower chain is not empty, we simply tack the upper chain
                                 * onto it. If the upper chain is a null pointer, nothing happens. */
        {
            low_tail->next = high_chain;
        }
        else if (high_chain != 0)       /* Otherwise if the lower chain is empty but the upper one
                                         * is not, If the low chain is empty, but the high chain is
                                         * * * not, then the high chainis simply transferred to the
                                         * lower half of the table. */
        {
            hash->ptable[chain] = high_chain;
        }
        else
        {
            /* Otherwise if both chains are empty, there is nothing to do. */
            SYSTEMUTIL_FAIL_IF_NOT(hash->ptable[chain] == NULL, SYSTEMUTIL_STATUS_FAILED);
        }
    }
    /* All the chain pointers are in the lower half of the table now, so we reallocate it to a
     * smaller object. This, of course, invalidates all pointer-to-pointers which reference into
     * the table from the first node of each chain. */
    SYSTEMUTIL_CTX_MALLOC(status, newtable, (SYSTEMUTIL_HASH_Node_t *), hash->ctx, sizeof(*newtable) * nchains);
    SYSTEMUTIL_FAIL_IF((newtable == NULL), SYSTEMUTIL_STATUS_NO_MEMORY);

    memcpy(newtable, hash->ptable, sizeof(*hash->ptable) * nchains);

    SYSTEMUTIL_CTX_FREE(status, hash->ctx, hash->ptable);

    if (newtable)               /* Though it's unlikely, the reallocation may fail. In this case we
                                 * pretend that the table _was_ reallocated to a smaller object. */
    {
        hash->ptable = newtable;
    }

    hash->mask >>= 1;           /* Finally, update the various table parameters to reflect the new
                                 * size. */
    hash->nchains = nchains;
    hash->lowmark /= 2;
    hash->highmark /= 2;

    assert(SYSTEMUTIL_HASH_P_Verify(hash));

  E_EXIT:
    if (!SYSTEM_STATUS_IS_OK(status))
    {
        if (hash != NULL)
        {
            SYSTEMUTIL_FAILURE_LOG(hash->ctx, status);
            if (newtable != NULL)
            {
                hash->ctx->freeFn(newtable);
            }
        }
    }

    return status;
}

/******************************************************************************/

/*
 * Verify whether the given object is a valid hash table. This means
 */

__UNPROTECTED__ bool SYSTEMUTIL_HASH_P_Verify(SYSTEMUTIL_HASH_Table_t hash)
{
    SYSTEMUTIL_HASH_Count_t count = 0;
    SYSTEMUTIL_HASH_HashValue_t chain;
    SYSTEMUTIL_HASH_Node_t hptr = NULL;

    if (hash->dynamic)
    {                           /* If the hash table is dynamic, verify whether the high and * low
                                 * expansion/shrinkage thresholds are powers of two. */
        if (hash->lowmark >= hash->highmark)
        {
            return false;
        }
        if (!SYSTEMUTIL_HASH_P_IsPowerOfTwo(hash->highmark))
        {
            return false;
        }
        if (!SYSTEMUTIL_HASH_P_IsPowerOfTwo(hash->lowmark))
        {
            return false;
        }
    }

    for (chain = 0; chain < hash->nchains; chain++)
    {                           /* Count all nodes in the table, and test each hash value * to see
                                 * whether it is correct for the node's chain. */
        for (hptr = hash->ptable[chain]; hptr != 0; hptr = hptr->next)
        {
            if ((hptr->hkey & hash->mask) != chain)
            {
                return false;
            }
            count++;
        }
    }

    if (count != hash->nodecount)
    {
        return false;
    }

    return true;
}

/******************************************************************************/

/*
 * Find a node in the hash table and return a pointer to it.
 */

__UNPROTECTED__ SYSTEMUTIL_HASH_Node_t SYSTEMUTIL_HASH_P_Lookup(SYSTEMUTIL_HASH_Table_t hash,
                                                                const void *key)
{
    SYSTEMUTIL_HASH_HashValue_t hkey, chain;
    SYSTEMUTIL_HASH_Node_t nptr = NULL;

    hkey = hash->function(key); /* We hash the key and keep the entire hash value. As an
                                 * optimization, when we descend down the chain, we can compare
                                 * hash values first and only if * hash values match do we perform
                                 * a full key comparison. */

    chain = hkey & hash->mask;  /* To locate the chain from among 2^N chains, we look at the lower
                                 * N bits of the hash value by anding them with the current mask. */

    for (nptr = hash->ptable[chain]; nptr; nptr = nptr->next)
    {                           /* Looping through the chain, we compare the stored hash value
                                 * inside each node against our computed hash. If they match, then
                                 * we do a full comparison between the unhashed keys. If these
                                 * match, we have located the entry. */
        if (nptr->hkey == hkey && hash->compare(nptr->key, key) == 0 )
        {
            break;
        }
    }

    return nptr;
}

/******************************************************************************/

__UNPROTECTED__ SYSTEMUTIL_HASH_HashValue_t SYSTEMUTIL_HASH_P_DefaultKeyComputationMethod(const void
                                                                                          *key)
{
    static uint32_t randbox[] = {
        0x49848f1bU, 0xe6255dbaU, 0x36da5bdcU, 0x47bf94e9U,
        0x8cbcce22U, 0x559fc06aU, 0xd268f536U, 0xe10af79aU,
        0xc1af4d69U, 0x1d2917b5U, 0xec4c304dU, 0x9ee5016cU,
        0x69232f74U, 0xfead7bb3U, 0xe9089ab6U, 0xf012f6aeU,
    };

    const uint8_t *str = key;
    uint32_t acc = 0;

    while (*str)
    {
        acc ^= randbox[(*str + acc) & 0xf];
        acc = (acc << 1) | (acc >> 31);
        acc &= 0xffffffffU;
        acc ^= randbox[((*str++ >> 4) + acc) & 0xf];
        acc = (acc << 2) | (acc >> 30);
        acc &= 0xffffffffU;
    }

    return ((SYSTEMUTIL_HASH_HashValue_t) acc);
}

/******************************************************************************/

__UNPROTECTED__ int32_t SYSTEMUTIL_HASH_P_DefaultCompareMethod(const void *key1, const void *key2)
{
    return strcmp(key1, key2);
}

/******************************************************************************/
/**************************** Public Methods **********************************/
/******************************************************************************/

/*
 * Initialize internal ressources of SYSTEMUTIL_HASH library
 */
__PROTECTED__ SYSTEM_STATUS SYSTEMUTIL_HASH_Init(void)
{
    SYSTEM_STATUS status = SYSTEMUTIL_STATUS_OK;

    /* ULive01131650 */
    SYSTEMUTIL_THR_MutexLock(&goInitMutex);

    guiInitCounter++;

    SYSTEMUTIL_THR_MutexUnlock(&goInitMutex);

    return status;
}

/******************************************************************************/

/*
 * Finalize internal ressources of SYSTEMUTIL_HASH library
 */
__PROTECTED__ SYSTEM_STATUS SYSTEMUTIL_HASH_Term(void)
{
    SYSTEM_STATUS status = SYSTEMUTIL_STATUS_OK;

    SYSTEMUTIL_THR_MutexLock(&goInitMutex);

    if (0 != guiInitCounter)
        guiInitCounter--;

    SYSTEMUTIL_THR_MutexUnlock(&goInitMutex);

    return status;
}

/******************************************************************************/

/*
 * Create a dynamic hash table. Both the hash table structure and the table
 * itself are dynamically allocated. Furthermore, the table is extendible in
 * that it will automatically grow as its load factor increases beyond a
 * certain threshold.
 */

__PROTECTED__ SYSTEM_STATUS
SYSTEMUTIL_HASH_Create(SYSTEMUTIL_HASH_Table_t * _hash,
                       SYSTEMUTIL_CTX_Context ctx,
                       SYSTEMUTIL_HASH_Count_t maxcount,
                       SYSTEMUTIL_HASH_CompareFunc_t compfun,
                       SYSTEMUTIL_HASH_KeyComputationFunc_t hashfun)
{
    SYSTEMUTIL_HASH_Table_t hash = NULL;
    SYSTEM_STATUS status = SYSTEMUTIL_STATUS_OK;

    E_ENTER("HASH_Create");

    assert(guiInitCounter != 0);

    SYSTEMUTIL_FAIL_IF((_hash == NULL), SYSTEMUTIL_STATUS_NULL_POINTER);
    SYSTEMUTIL_FAIL_IF((ctx == NULL), SYSTEMUTIL_STATUS_NULL_POINTER);
    SYSTEMUTIL_FAIL_IF_NOT(SYSTEMUTIL_CTX_IS_VALID(ctx), SYSTEMUTIL_STATUS_INVALID_OBJECT);
    SYSTEMUTIL_FAIL_IF((maxcount < 2), SYSTEMUTIL_STATUS_INVALID_PARAMETER);

    /* Allocate a hash table control structure. */
    SYSTEMUTIL_CTX_MALLOC(status, hash, (SYSTEMUTIL_HASH_Table_t), ctx, sizeof *hash);
    SYSTEMUTIL_FAIL_IF((hash == NULL), SYSTEMUTIL_STATUS_NO_MEMORY);

    /* If a hash table control structure is successfully allocated, we proceed to initialize it.
     * Otherwise we return a null pointer. */
    SYSTEMUTIL_HASH_P_MutexInit(hash, NULL, ctx);

    if (giHashValBit == 0)      /* If the number of bits in the SYSTEMUTIL_HASH_HashValue_t * type
                                 * has not been computed yet, we do so here, because this is likely
                                 * * * * to be the first function that the user calls. */
    {
        SYSTEMUTIL_HASH_P_ComputeBits();
    }

    /* We try to allocate the table of hash chains.  */
    SYSTEMUTIL_CTX_MALLOC(status, hash->ptable, (SYSTEMUTIL_HASH_Node_t *), ctx, (size_t) (sizeof(*hash->ptable) * SYSTEMUTIL_HASH_INIT_SIZE));
    SYSTEMUTIL_FAIL_IF((hash->ptable == NULL), SYSTEMUTIL_STATUS_NO_MEMORY);

    if (hash)                   /* If we were able to allocate the hash chain table, we can finish
                                 * initializing the hash structure and the table. Otherwise, we
                                 * must backtrack by freeing the hash structure. */
    {
        hash->magic = HASH_MAGIC;
        hash->ctx = ctx;
        hash->nchains = SYSTEMUTIL_HASH_INIT_SIZE;      /* SYSTEMUTIL_HASH_INIT_SIZE should be a
                                                         * power of two. The high and low marks are
                                                         * * * always set to be twice the table
                                                         * size and half the table size
                                                         * respectively. When the number of nodes
                                                         * in the table grows beyond the high size
                                                         * (beyond load factor 2), it will double
                                                         * in size to cut the load factor down to
                                                         * about about 1. If the table shrinks down
                                                         * to or beneath load factor 0.5, it will
                                                         * shrink, bringing the load up to about 1.
                                                         * However, the table will never shrink
                                                         * beneath SYSTEMUTIL_HASH_INIT_SIZE even if
                                                         * it's emptied. */
        hash->highmark = SYSTEMUTIL_HASH_INIT_SIZE * 2;
        hash->lowmark = SYSTEMUTIL_HASH_INIT_SIZE / 2;
        hash->nodecount = 0;
        hash->maxcount = maxcount;
        hash->compare = compfun ? compfun : SYSTEMUTIL_HASH_P_DefaultCompareMethod;
        hash->function = hashfun ? hashfun : SYSTEMUTIL_HASH_P_DefaultKeyComputationMethod;
        hash->mask = SYSTEMUTIL_HASH_INIT_MASK;
        hash->dynamic = 1;      /* This indicates that the table is dynamically allocated and
                                 * dynamically resized on the fly. A table that has this value set
                                 * to zero is assumed to be statically allocated and will not be
                                 * resized. */

        SYSTEMUTIL_HASH_P_ClearTable(hash);     /* The table of chains must be properly reset to
                                                 * all null pointers. */

        assert(SYSTEMUTIL_HASH_P_Verify(hash));
    }

    *_hash = hash;

  E_EXIT:
    if (!SYSTEM_STATUS_IS_OK(status))
    {
        if (ctx != NULL && status != SYSTEMUTIL_STATUS_INVALID_OBJECT)
        {
            SYSTEMUTIL_FAILURE_LOG(ctx, status);
            if (hash != NULL)
            {
                if (hash->ptable != NULL)
                {
                    ctx->freeFn(hash->ptable);
                    hash->ptable = NULL;
                }
                ctx->freeFn(hash);
                hash = NULL;
            }
        }

    }

    return status;
}

/******************************************************************************/

/*
 * Free a dynamic hash table structure.
 */

__PROTECTED__ SYSTEM_STATUS SYSTEMUTIL_HASH_Destroy(SYSTEMUTIL_HASH_Table_t hash)
{
    SYSTEM_STATUS status = SYSTEMUTIL_STATUS_OK;
    SYSTEMUTIL_CTX_Context ctx = NULL;
    bool    is_locked = false;
    bool    empty = false;

    E_ENTER("HASH_Destroy");

    SYSTEMUTIL_FAIL_IF((hash == NULL), SYSTEMUTIL_STATUS_NULL_POINTER);
    SYSTEMUTIL_FAIL_IF_NOT((hash->magic == HASH_MAGIC), SYSTEMUTIL_STATUS_INVALID_OBJECT);

    SYSTEMUTIL_FAIL_IF_NOT(giHashValBit != 0, SYSTEMUTIL_STATUS_FAILED);
    SYSTEMUTIL_FAIL_IF_NOT(SYSTEM_STATUS_IS_OK(SYSTEMUTIL_HASH_IsEmpty(hash, &empty)) &&
                           empty, SYSTEMUTIL_STATUS_NOT_EMPTY);

    SYSTEMUTIL_HASH_P_MutexLock(hash);

    ctx = hash->ctx;

    SYSTEMUTIL_CTX_FREE(status, ctx, hash->ptable);

    SYSTEMUTIL_HASH_P_MutexUnlock(hash);

    /* Hope that no thread will modify the hash table during its destruction */
    SYSTEMUTIL_HASH_P_MutexDestroy(hash);

    SYSTEMUTIL_CTX_FREE(status, ctx, hash);

  E_EXIT:
    if (!SYSTEM_STATUS_IS_OK(status))
    {
        if (ctx != NULL)
        {
            SYSTEMUTIL_FAILURE_LOG(ctx, status);
        }
    }

    return status;
}

/******************************************************************************/

/*
 * Reset the hash scanner so that the next element retrieved by
 * SYSTEMUTIL_HASH_ScannerNext() shall be the first element on the first non-empty chain.
 */

__PROTECTED__ SYSTEM_STATUS SYSTEMUTIL_HASH_ScannerBegin(SYSTEMUTIL_HASH_TableScan_t * scan,
                                                         SYSTEMUTIL_HASH_Table_t hash)
{
    SYSTEM_STATUS status = SYSTEMUTIL_STATUS_OK;
    SYSTEMUTIL_HASH_HashValue_t nchains;
    SYSTEMUTIL_HASH_HashValue_t chain;
    bool    is_locked = false;

    E_ENTER("HASH_ScannerBegin");

    SYSTEMUTIL_FAIL_IF((scan == NULL), SYSTEMUTIL_STATUS_NULL_POINTER);

    SYSTEMUTIL_FAIL_IF((hash == NULL), SYSTEMUTIL_STATUS_NULL_POINTER);
    SYSTEMUTIL_FAIL_IF_NOT((hash->magic == HASH_MAGIC), SYSTEMUTIL_STATUS_INVALID_OBJECT);

    SYSTEMUTIL_HASH_P_MutexLock(hash);

    nchains = hash->nchains;
    scan->table = hash;

    for (chain = 0; chain < nchains && hash->ptable[chain] == 0; chain++);      /* Locate the first
                                                                                 * non empty chain. */

    if (chain < nchains)        /* If an empty chain is found, remember which one it is and set the
                                 * next pointer to refer to its first element. */
    {
        scan->chain = chain;
        scan->next = hash->ptable[chain];
    }
    else                        /* Otherwise if a chain is not found, set the next pointer to NULL
                                 * * * so that SYSTEMUTIL_HASH_ScannerNext() shall indicate
                                 * failure. */
    {
        scan->next = NULL;
    }

  E_EXIT:
    if (!SYSTEM_STATUS_IS_OK(status))
    {
        if (hash != NULL)
        {
            SYSTEMUTIL_FAILURE_LOG(hash->ctx, status);
        }
    }

    SYSTEMUTIL_HASH_P_MutexUnlock(hash);

    return status;
}

/******************************************************************************/

/*
 * Retrieve the next node from the hash table, and update the pointer
 * for the next invocation of SYSTEMUTIL_HASH_ScannerNext().
 */

__PROTECTED__ SYSTEMUTIL_HASH_Node_t SYSTEMUTIL_HASH_ScannerNext(SYSTEMUTIL_HASH_TableScan_t * scan)
{
    SYSTEM_STATUS status = SYSTEMUTIL_STATUS_OK;
    SYSTEMUTIL_HASH_Node_t next = NULL; /* Remember the next pointer in a temporary value * so that
                                         * it can be * returned. */
    SYSTEMUTIL_HASH_Table_t hash = NULL;
    SYSTEMUTIL_HASH_HashValue_t chain;
    SYSTEMUTIL_HASH_HashValue_t nchains;
    bool    is_locked = false;

    E_ENTER("HASH_ScannerNext");

    SYSTEMUTIL_FAIL_IF((scan == NULL), SYSTEMUTIL_STATUS_NULL_POINTER);

    SYSTEMUTIL_FAIL_IF((scan->table == NULL), SYSTEMUTIL_STATUS_INVALID_OBJECT);
    SYSTEMUTIL_FAIL_IF_NOT((scan->table->magic == HASH_MAGIC), SYSTEMUTIL_STATUS_INVALID_OBJECT);

    hash = scan->table;

    SYSTEMUTIL_HASH_P_MutexLock(hash);

    /* This assertion essentially checks whether the module has been properly initialized. The
     * first point of interaction with the module should be either SYSTEMUTIL_HASH_Create(), both
     * of which set giHashValBit to a non zero value. */
    SYSTEMUTIL_FAIL_IF_NOT(giHashValBit != 0, SYSTEMUTIL_STATUS_FAILED);

    next = scan->next;
    chain = scan->chain + 1;
    nchains = hash->nchains;

    if (next)                   /* If the next pointer we are returning is not NULL, then the user
                                 * is allowed to call SYSTEMUTIL_HASH_ScannerNext() again. We
                                 * prepare the new next pointer for that call right now. That way
                                 * the user is allowed to delete the node we are about to return, *
                                 * since we will no longer be needing it to locate the next node. */
    {
        if (next->next)         /* If there is a next node in the chain (next->next), then that
                                 * becomes the new next node, otherwise ... */
        {
            scan->next = next->next;
        }
        else
        {
            while (chain < nchains && hash->ptable[chain] == 0)
            {
                chain++;        /* We have exhausted the current chain, and must locate the next
                                 * subsequent non-empty chain in the table. */
            }
            if (chain < nchains)        /* If a non-empty chain is found, the first element of that
                                         * chain becomes the new next node. Otherwise there is no
                                         * new next node and we set the pointer to NULL so that
                                         * the next time SYSTEMUTIL_HASH_ScannerNext() is called, a
                                         * null pointer shall be immediately returned. */
            {
                scan->chain = chain;
                scan->next = hash->ptable[chain];
            }
            else
            {
                scan->next = NULL;
            }
        }
    }

  E_EXIT:
    if (!SYSTEM_STATUS_IS_OK(status))
    {
        if (scan != NULL && scan->table != NULL)
        {
            SYSTEMUTIL_FAILURE_LOG(scan->table->ctx, status);
        }
    }

    SYSTEMUTIL_HASH_P_MutexUnlock(hash);

    return next;
}

/******************************************************************************/

/*
 * Insert a node into the hash table.
 */

__PROTECTED__ SYSTEM_STATUS SYSTEMUTIL_HASH_Insert(SYSTEMUTIL_HASH_Table_t hash,
                                                   SYSTEMUTIL_HASH_Node_t node, const void *key)
{
    SYSTEM_STATUS status = SYSTEMUTIL_STATUS_OK;
    SYSTEMUTIL_HASH_HashValue_t hkey, chain;
    bool    is_locked = false;

    E_ENTER("HASH_Insert");

    SYSTEMUTIL_FAIL_IF((hash == NULL), SYSTEMUTIL_STATUS_NULL_POINTER);
    SYSTEMUTIL_FAIL_IF_NOT((hash->magic == HASH_MAGIC), SYSTEMUTIL_STATUS_INVALID_OBJECT);

    SYSTEMUTIL_FAIL_IF((node == NULL), SYSTEMUTIL_STATUS_NULL_POINTER);
    SYSTEMUTIL_FAIL_IF_NOT(IS_HASHNODE(node), SYSTEMUTIL_STATUS_INVALID_OBJECT);

    SYSTEMUTIL_FAIL_IF_NOT(node->next == NULL, SYSTEMUTIL_STATUS_ALREADY_DONE);

    /*
     * CQ345138 : the key value is the responsability of the client - can be NULL.
     *
     * SYSTEMUTIL_FAIL_IF((key == NULL), SYSTEMUTIL_STATUS_NULL_POINTER);
     */

    SYSTEMUTIL_HASH_P_MutexLock(hash);

    SYSTEMUTIL_FAIL_IF(giHashValBit == 0, SYSTEMUTIL_STATUS_FAILED);

    /* It's illegal to insert more than the maximum number of nodes. The client should verify that
     * the hash table is not full before attempting an insertion. */
    SYSTEMUTIL_FAIL_IF_NOT(hash->nodecount < hash->maxcount, SYSTEMUTIL_STATUS_FULL);

    /* The same key may not be inserted into a table twice. */
    SYSTEMUTIL_FAIL_IF(SYSTEMUTIL_HASH_P_Lookup(hash, key) != NULL, SYSTEMUTIL_STATUS_FAILED);

    if (hash->dynamic && hash->nodecount >= hash->highmark)
    {
        /* If the table is dynamic and the load factor is already at >= 2, grow the table. */
        SYSTEMUTIL_FAIL_IF_NOT(SYSTEM_STATUS_IS_OK(SYSTEMUTIL_HASH_P_GrowTable(hash)),
                               SYSTEMUTIL_STATUS_FAILED);
    }

    hkey = hash->function(key);

    chain = hkey & hash->mask;  /* We take the bottom N bits of the hash value to derive the chain
                                 * index, where N is the base 2 logarithm of the size of the hash
                                 * table. */

    node->key = key;
    node->hkey = hkey;
    node->next = hash->ptable[chain];
    hash->ptable[chain] = node;
    hash->nodecount++;

    assert(SYSTEMUTIL_HASH_P_Verify(hash));

  E_EXIT:
    if (!SYSTEM_STATUS_IS_OK(status))
    {
        if (hash != NULL)
        {
            SYSTEMUTIL_FAILURE_LOG(hash->ctx, status);
        }
    }

    SYSTEMUTIL_HASH_P_MutexUnlock(hash);

    return status;
}

/******************************************************************************/

/*
 * Find a node in the hash table and return a pointer to it.
 */

__PROTECTED__ SYSTEMUTIL_HASH_Node_t SYSTEMUTIL_HASH_Lookup(SYSTEMUTIL_HASH_Table_t hash,
                                                            const void *key)
{
    SYSTEM_STATUS status = SYSTEMUTIL_STATUS_OK;
    SYSTEMUTIL_HASH_Node_t node = NULL;
    bool    is_locked = false;

    E_ENTER("HASH_Lookup");

    SYSTEMUTIL_FAIL_IF((hash == NULL), SYSTEMUTIL_STATUS_NULL_POINTER);
    SYSTEMUTIL_FAIL_IF_NOT((hash->magic == HASH_MAGIC), SYSTEMUTIL_STATUS_INVALID_OBJECT);

    /*
     * CQ345138 : the key value is the responsability of the client - can be NULL.
     *
     * SYSTEMUTIL_FAIL_IF((key == NULL), SYSTEMUTIL_STATUS_NULL_POINTER);
     */

    SYSTEMUTIL_HASH_P_MutexLock(hash);

    node = SYSTEMUTIL_HASH_P_Lookup(hash, key);

  E_EXIT:
    if (!SYSTEM_STATUS_IS_OK(status))
    {
        if (hash != NULL)
        {
            SYSTEMUTIL_FAILURE_LOG(hash->ctx, status);
        }
    }

    SYSTEMUTIL_HASH_P_MutexUnlock(hash);

    return node;
}

/******************************************************************************/

/*
 * Delete the given node from the hash table.  Since the chains
 * are singly linked, we must locate the start of the node's chain
 * and traverse.
 */

__PROTECTED__ SYSTEM_STATUS SYSTEMUTIL_HASH_Remove(SYSTEMUTIL_HASH_Table_t hash,
                                                   SYSTEMUTIL_HASH_Node_t node)
{
    SYSTEMUTIL_HASH_HashValue_t chain;
    SYSTEMUTIL_HASH_Node_t hptr;
    SYSTEM_STATUS status = SYSTEMUTIL_STATUS_OK;
    bool    is_locked = false;

    E_ENTER("HASH_Remove");

    SYSTEMUTIL_FAIL_IF((hash == NULL), SYSTEMUTIL_STATUS_NULL_POINTER);
    SYSTEMUTIL_FAIL_IF_NOT((hash->magic == HASH_MAGIC), SYSTEMUTIL_STATUS_INVALID_OBJECT);

    SYSTEMUTIL_FAIL_IF((node == NULL), SYSTEMUTIL_STATUS_NULL_POINTER);
    SYSTEMUTIL_FAIL_IF_NOT(IS_HASHNODE(node), SYSTEMUTIL_STATUS_INVALID_OBJECT);

    SYSTEMUTIL_HASH_P_MutexLock(hash);

    /* The node must belong to this hash table, and its key must not have been tampered with. */
    SYSTEMUTIL_FAIL_IF((SYSTEMUTIL_HASH_P_Lookup(hash, node->key) == NULL),
                       SYSTEMUTIL_STATUS_FAILED);

    SYSTEMUTIL_FAIL_IF((giHashValBit == 0), SYSTEMUTIL_STATUS_FAILED);

    if (hash->dynamic && hash->nodecount <= hash->lowmark &&
        hash->nodecount > SYSTEMUTIL_HASH_INIT_SIZE)
    {
        /* If this deletion will take the node count below * the low mark, we shrink the table now.
         */
        SYSTEMUTIL_FAIL_IF_NOT(SYSTEM_STATUS_IS_OK(SYSTEMUTIL_HASH_P_ShrinkTable(hash)),
                               SYSTEMUTIL_STATUS_FAILED);
    }

    chain = node->hkey & hash->mask;    /* Determine which chain the node belongs to, and fetch the
                                         * pointer to the first node in this chain. */
    hptr = hash->ptable[chain];

    if (hptr == node)
    {                           /* If the node being deleted is the first node in the chain, then *
                                 * simply update the chain head pointer. */
        hash->ptable[chain] = node->next;
    }
    else
    {
        while (hptr->next != node)
        {                       /* Otherwise advance to the node's predecessor, and splice out * by
                                 * updating the predecessor's next pointer. */
            SYSTEMUTIL_FAIL_IF((hptr == 0), SYSTEMUTIL_STATUS_FAILED);
            hptr = hptr->next;
        }
        SYSTEMUTIL_FAIL_IF_NOT((hptr->next == node), SYSTEMUTIL_STATUS_FAILED);
        hptr->next = node->next;
    }

    hash->nodecount--;

    assert(SYSTEMUTIL_HASH_P_Verify(hash));

    node->next = NULL;          /* Indicate that the node is no longer in a hash table. */

  E_EXIT:
    if (!SYSTEM_STATUS_IS_OK(status))
    {
        if (hash != NULL)
        {
            SYSTEMUTIL_FAILURE_LOG(hash->ctx, status);
        }
    }

    SYSTEMUTIL_HASH_P_MutexUnlock(hash);

    return status;
}

/******************************************************************************/

/*
 *  Exactly like SYSTEMUTIL_HASH_Remove, except does not trigger table shrinkage. This is to be
 *  used from within a hash table scan operation. See notes for SYSTEMUTIL_HASH_Remove.
 */

__PROTECTED__ SYSTEM_STATUS SYSTEMUTIL_HASH_ScannerRemove(SYSTEMUTIL_HASH_Table_t hash,
                                                          SYSTEMUTIL_HASH_Node_t node)
{
    SYSTEMUTIL_HASH_HashValue_t chain;
    SYSTEMUTIL_HASH_Node_t hptr;
    SYSTEM_STATUS status = SYSTEMUTIL_STATUS_OK;
    bool    is_locked = false;

    E_ENTER("HASH_ScannerRemove");

    SYSTEMUTIL_FAIL_IF((hash == NULL), SYSTEMUTIL_STATUS_NULL_POINTER);
    SYSTEMUTIL_FAIL_IF_NOT((hash->magic == HASH_MAGIC), SYSTEMUTIL_STATUS_INVALID_OBJECT);

    SYSTEMUTIL_FAIL_IF((node == NULL), SYSTEMUTIL_STATUS_NULL_POINTER);
    SYSTEMUTIL_FAIL_IF_NOT(IS_HASHNODE(node), SYSTEMUTIL_STATUS_INVALID_OBJECT);

    SYSTEMUTIL_HASH_P_MutexLock(hash);

    hptr = SYSTEMUTIL_HASH_P_Lookup(hash, node->key);
    SYSTEMUTIL_FAIL_IF_NOT((hptr == node), SYSTEMUTIL_STATUS_FAILED);

    SYSTEMUTIL_FAIL_IF_NOT(giHashValBit != 0, SYSTEMUTIL_STATUS_FAILED);

    chain = node->hkey & hash->mask;
    hptr = hash->ptable[chain];

    if (hptr == node)
    {
        hash->ptable[chain] = node->next;
    }
    else
    {
        while (hptr->next != node)
        {
            hptr = hptr->next;
        }
        hptr->next = node->next;
    }

    hash->nodecount--;

    assert(SYSTEMUTIL_HASH_P_Verify(hash));

    node->next = NULL;

  E_EXIT:
    if (!SYSTEM_STATUS_IS_OK(status))
    {
        if (hash != NULL)
        {
            SYSTEMUTIL_FAILURE_LOG(hash->ctx, status);
        }
    }

    SYSTEMUTIL_HASH_P_MutexUnlock(hash);

    return status;
}

/******************************************************************************/

/*
 * Test whether the hash table is full and return 1 if this is true,
 * 0 if it is false.
 */

__PROTECTED__ SYSTEM_STATUS SYSTEMUTIL_HASH_IsFull(SYSTEMUTIL_HASH_Table_t hash, bool * isfull)
{
    SYSTEM_STATUS status = SYSTEMUTIL_STATUS_OK;
    bool    is_locked = false;

    E_ENTER("HASH_IsFull");

    SYSTEMUTIL_FAIL_IF((hash == NULL), SYSTEMUTIL_STATUS_NULL_POINTER);
    SYSTEMUTIL_FAIL_IF_NOT((hash->magic == HASH_MAGIC), SYSTEMUTIL_STATUS_INVALID_OBJECT);
    SYSTEMUTIL_FAIL_IF((isfull == NULL), SYSTEMUTIL_STATUS_NULL_POINTER);

    SYSTEMUTIL_HASH_P_MutexLock(hash);

    *isfull = (hash->nodecount == hash->maxcount);

  E_EXIT:
    if (!SYSTEM_STATUS_IS_OK(status))
    {
        if (hash != NULL)
        {
            SYSTEMUTIL_FAILURE_LOG(hash->ctx, status);
        }
    }

    SYSTEMUTIL_HASH_P_MutexUnlock(hash);

    return status;
}

/******************************************************************************/

/*
 * Test whether the hash table is empty and return 1 if this is true,
 * 0 if it is false.
 */

__PROTECTED__ SYSTEM_STATUS SYSTEMUTIL_HASH_IsEmpty(SYSTEMUTIL_HASH_Table_t hash, bool * isempty)
{
    SYSTEM_STATUS status = SYSTEMUTIL_STATUS_OK;
    bool    is_locked = false;

    E_ENTER("HASH_IsEmpty");

    SYSTEMUTIL_FAIL_IF((hash == NULL), SYSTEMUTIL_STATUS_NULL_POINTER);
    SYSTEMUTIL_FAIL_IF_NOT((hash->magic == HASH_MAGIC), SYSTEMUTIL_STATUS_INVALID_OBJECT);
    SYSTEMUTIL_FAIL_IF((isempty == NULL), SYSTEMUTIL_STATUS_NULL_POINTER);

    SYSTEMUTIL_HASH_P_MutexLock(hash);

    *isempty = (hash->nodecount == 0);

  E_EXIT:
    if (!SYSTEM_STATUS_IS_OK(status))
    {
        if (hash != NULL)
        {
            SYSTEMUTIL_FAILURE_LOG(hash->ctx, status);
        }
    }

    SYSTEMUTIL_HASH_P_MutexUnlock(hash);

    return status;
}

/******************************************************************************/

/*
 * Create a hash table node dynamically and assign it the given data.
 */

__UNPROTECTED__ SYSTEM_STATUS SYSTEMUTIL_HASH_NodeCreate(SYSTEMUTIL_HASH_Node_t * _hnode,
                                                         SYSTEMUTIL_CTX_Context ctx, void *data)
{
    SYSTEM_STATUS status = SYSTEMUTIL_STATUS_OK;
    SYSTEMUTIL_HASH_Node_t node = NULL;

    E_ENTER("HASH_NodeCreate");

    assert(guiInitCounter != 0);

    SYSTEMUTIL_FAIL_IF((ctx == NULL), SYSTEMUTIL_STATUS_NULL_POINTER);
    SYSTEMUTIL_FAIL_IF_NOT(SYSTEMUTIL_CTX_IS_VALID(ctx), SYSTEMUTIL_STATUS_INVALID_OBJECT);
    SYSTEMUTIL_FAIL_IF((_hnode == NULL), SYSTEMUTIL_STATUS_NULL_POINTER);

    *_hnode = NULL;

    SYSTEMUTIL_CTX_MALLOC(status, node, (SYSTEMUTIL_HASH_Node_t), ctx, sizeof(*node));
    SYSTEMUTIL_FAIL_IF((node == NULL), SYSTEMUTIL_STATUS_NO_MEMORY);


    if (node)
    {
        node->magic = HASHNODE_MAGIC_DYNAMIC;
        node->ctx = ctx;
        node->data = data;
        node->next = NULL;
    }

    *_hnode = node;

  E_EXIT:
    if (!SYSTEM_STATUS_IS_OK(status))
    {
        if (ctx != NULL && status != SYSTEMUTIL_STATUS_INVALID_OBJECT)
        {
            SYSTEMUTIL_FAILURE_LOG(ctx, status);
        }
    }

    return status;
}

/******************************************************************************/

/*
 * Destroy a dynamically allocated node.
 */

__PROTECTED__ SYSTEM_STATUS SYSTEMUTIL_HASH_NodeDestroy(SYSTEMUTIL_HASH_Node_t hnode)
{
    SYSTEM_STATUS status = SYSTEMUTIL_STATUS_OK;
    SYSTEMUTIL_CTX_Context ctx = NULL;

    E_ENTER("HASH_NodeDestroy");

    SYSTEMUTIL_FAIL_IF((hnode == NULL), SYSTEMUTIL_STATUS_NULL_POINTER);
    SYSTEMUTIL_FAIL_IF_NOT(IS_HASHNODE_DYNAMIC(hnode), SYSTEMUTIL_STATUS_INVALID_OBJECT);

    /* Store node context */
    ctx = hnode->ctx;

    SYSTEMUTIL_FAIL_IF_NOT(SYSTEMUTIL_CTX_IS_VALID(ctx), SYSTEMUTIL_STATUS_INVALID_OBJECT);

    hnode->magic = HASHNODE_MAGIC_INVALID;

    SYSTEMUTIL_CTX_FREE(status, ctx, hnode);

  E_EXIT:
    if (!SYSTEM_STATUS_IS_OK(status))
    {
        if (hnode != NULL)
        {
            SYSTEMUTIL_FAILURE_LOG(hnode->ctx, status);
        }
    }

    return status;
}

/******************************************************************************/

/*
 * Remove all the nodes of the hash table and destroy or clean them up at once.
 */

__PROTECTED__ SYSTEM_STATUS SYSTEMUTIL_HASH_RemoveAndDestroyNodes(SYSTEMUTIL_HASH_Table_t hash)
{
    SYSTEMUTIL_HASH_HashValue_t chain;
    SYSTEMUTIL_HASH_Node_t hnode, hnext;
    SYSTEMUTIL_CTX_Context ctx = NULL;
    bool    is_locked = false;

    SYSTEM_STATUS status = SYSTEMUTIL_STATUS_OK;

    E_ENTER("HASH_RemoveAndDestroyNodes");

    SYSTEMUTIL_FAIL_IF((hash == NULL), SYSTEMUTIL_STATUS_NULL_POINTER);
    SYSTEMUTIL_FAIL_IF_NOT((hash->magic == HASH_MAGIC), SYSTEMUTIL_STATUS_INVALID_OBJECT);

    SYSTEMUTIL_HASH_P_MutexLock(hash);

    for (chain = 0; chain < hash->nchains; chain++)
    {
        hnode = hash->ptable[chain];
        hash->ptable[chain] = NULL;

        while (hnode != NULL)
        {
            hnext = hnode->next;

            /* If node is dynamic, free it */
            if (IS_HASHNODE_DYNAMIC(hnode))
            {
                ctx = hnode->ctx;
                hnode->magic = HASHNODE_MAGIC_INVALID;
                SYSTEMUTIL_FAIL_IF_NOT(SYSTEMUTIL_CTX_IS_VALID(ctx),
                                       SYSTEMUTIL_STATUS_INVALID_OBJECT);
                SYSTEMUTIL_CTX_FREE(status, ctx, hnode);
            }
            else
            {
                /* Reset magic */
                hnode->magic = HASHNODE_MAGIC_INVALID;
            }

            hnode = hnext;
        }
    }

    hash->nodecount = 0;

  E_EXIT:
    if (!SYSTEM_STATUS_IS_OK(status))
    {
        if (hash != NULL)
        {
            SYSTEMUTIL_FAILURE_LOG(hash->ctx, status);
        }
    }

    SYSTEMUTIL_HASH_P_MutexUnlock(hash);

    return status;
}

/******************************************************************************/

/*
 * Initialise a client-provided hash table node dynamically and assign it the given data.
 */

__UNPROTECTED__ SYSTEM_STATUS SYSTEMUTIL_HASH_NodeInit(SYSTEMUTIL_HASH_Node_t _hnode,
                                                       SYSTEMUTIL_CTX_Context ctx, void *data)
{
    SYSTEM_STATUS status = SYSTEMUTIL_STATUS_OK;

    E_ENTER("HASH_Nodeinit");

    assert(guiInitCounter != 0);

    SYSTEMUTIL_FAIL_IF((_hnode == NULL), SYSTEMUTIL_STATUS_NULL_POINTER);
    SYSTEMUTIL_FAIL_IF((ctx == NULL), SYSTEMUTIL_STATUS_NULL_POINTER);
    SYSTEMUTIL_FAIL_IF_NOT(SYSTEMUTIL_CTX_IS_VALID(ctx), SYSTEMUTIL_STATUS_INVALID_OBJECT);

    _hnode->magic = HASHNODE_MAGIC_STATIC;
    _hnode->ctx = ctx;
    _hnode->data = data;
    _hnode->next = NULL;

  E_EXIT:
    if (!SYSTEM_STATUS_IS_OK(status))
    {
        if (ctx != NULL && status != SYSTEMUTIL_STATUS_INVALID_OBJECT)
        {
            SYSTEMUTIL_FAILURE_LOG(ctx, status);
        }
    }

    return status;
}

/******************************************************************************/

/*
 * Cleanup a client-supplied static node.
 */

__PROTECTED__ SYSTEM_STATUS SYSTEMUTIL_HASH_NodeCleanup(SYSTEMUTIL_HASH_Node_t hnode)
{
    SYSTEM_STATUS status = SYSTEMUTIL_STATUS_OK;

    E_ENTER("HASH_NodeCleanup");

    SYSTEMUTIL_FAIL_IF((hnode == NULL), SYSTEMUTIL_STATUS_NULL_POINTER);
    SYSTEMUTIL_FAIL_IF_NOT(IS_HASHNODE_STATIC(hnode), SYSTEMUTIL_STATUS_INVALID_OBJECT);

    SYSTEMUTIL_FAIL_IF_NOT(SYSTEMUTIL_CTX_IS_VALID(hnode->ctx), SYSTEMUTIL_STATUS_INVALID_OBJECT);

    hnode->magic = HASHNODE_MAGIC_INVALID;

  E_EXIT:
    if (!SYSTEM_STATUS_IS_OK(status))
    {
        if (hnode != NULL)
        {
            SYSTEMUTIL_FAILURE_LOG(hnode->ctx, status);
        }
    }

    return status;
}

/******************************************************************************/

__PROTECTED__ SYSTEM_STATUS SYSTEMUTIL_HASH_NodePut(SYSTEMUTIL_HASH_Node_t node, void *data)
{
    SYSTEM_STATUS status = SYSTEMUTIL_STATUS_OK;

    E_ENTER("HASH_NodePut");

    SYSTEMUTIL_FAIL_IF((node == NULL), SYSTEMUTIL_STATUS_NULL_POINTER);
    SYSTEMUTIL_FAIL_IF_NOT(IS_HASHNODE(node), SYSTEMUTIL_STATUS_INVALID_OBJECT);

    node->data = data;

  E_EXIT:
    if (!SYSTEM_STATUS_IS_OK(status))
    {
        if (node != NULL)
        {
            SYSTEMUTIL_FAILURE_LOG(node->ctx, status);
        }
    }

    return status;
}

/******************************************************************************/

__PROTECTED__ void *SYSTEMUTIL_HASH_NodeGet(SYSTEMUTIL_HASH_Node_t node)
{
    SYSTEM_STATUS status = SYSTEMUTIL_STATUS_OK;
    void   *data = NULL;

    E_ENTER("HASH_NodeGet");

    SYSTEMUTIL_FAIL_IF((node == NULL), SYSTEMUTIL_STATUS_NULL_POINTER);
    SYSTEMUTIL_FAIL_IF_NOT(IS_HASHNODE(node), SYSTEMUTIL_STATUS_INVALID_OBJECT);

    data = node->data;

  E_EXIT:
    if (!SYSTEM_STATUS_IS_OK(status))
    {
        if (node != NULL)
        {
            SYSTEMUTIL_FAILURE_LOG(node->ctx, status);
        }
    }

    return data;
}

/******************************************************************************/

__PROTECTED__ const void *SYSTEMUTIL_HASH_NodeGetKey(SYSTEMUTIL_HASH_Node_t node)
{
    SYSTEM_STATUS status = SYSTEMUTIL_STATUS_OK;
    const void *key = NULL;

    E_ENTER("HASH_NodeGetKey");

    SYSTEMUTIL_FAIL_IF((node == NULL), SYSTEMUTIL_STATUS_NULL_POINTER);
    SYSTEMUTIL_FAIL_IF_NOT(IS_HASHNODE(node), SYSTEMUTIL_STATUS_INVALID_OBJECT);

    key = node->key;

  E_EXIT:
    if (!SYSTEM_STATUS_IS_OK(status))
    {
        if (node != NULL)
        {
            SYSTEMUTIL_FAILURE_LOG(node->ctx, status);
        }
    }

    return key;
}

/******************************************************************************/

__PROTECTED__ SYSTEM_STATUS SYSTEMUTIL_HASH_Count(SYSTEMUTIL_HASH_Table_t hash,
                                                  SYSTEMUTIL_HASH_Count_t * count)
{
    SYSTEM_STATUS status = SYSTEMUTIL_STATUS_OK;
    bool    is_locked = false;

    E_ENTER("HASH_Count");

    SYSTEMUTIL_FAIL_IF((hash == NULL), SYSTEMUTIL_STATUS_NULL_POINTER);
    SYSTEMUTIL_FAIL_IF_NOT((hash->magic == HASH_MAGIC), SYSTEMUTIL_STATUS_INVALID_OBJECT);

    SYSTEMUTIL_FAIL_IF((count == NULL), SYSTEMUTIL_STATUS_NULL_POINTER);

    SYSTEMUTIL_HASH_P_MutexLock(hash);

    *count = hash->nodecount;

  E_EXIT:
    if (!SYSTEM_STATUS_IS_OK(status))
    {
        if (hash != NULL)
        {
            SYSTEMUTIL_FAILURE_LOG(hash->ctx, status);
        }
    }

    SYSTEMUTIL_HASH_P_MutexUnlock(hash);

    return status;
}

/******************************************************************************/

__PROTECTED__ SYSTEM_STATUS SYSTEMUTIL_HASH_Size(SYSTEMUTIL_HASH_Table_t hash,
                                                 SYSTEMUTIL_HASH_Count_t * hsize)
{
    SYSTEM_STATUS status = SYSTEMUTIL_STATUS_OK;
    bool    is_locked = false;

    E_ENTER("HASH_Size");

    SYSTEMUTIL_FAIL_IF((hash == NULL), SYSTEMUTIL_STATUS_NULL_POINTER);
    SYSTEMUTIL_FAIL_IF_NOT((hash->magic == HASH_MAGIC), SYSTEMUTIL_STATUS_INVALID_OBJECT);

    SYSTEMUTIL_FAIL_IF((hsize == NULL), SYSTEMUTIL_STATUS_NULL_POINTER);

    SYSTEMUTIL_HASH_P_MutexLock(hash);

    *hsize = hash->nchains;

  E_EXIT:
    if (!SYSTEM_STATUS_IS_OK(status))
    {
        if (hash != NULL)
        {
            SYSTEMUTIL_FAILURE_LOG(hash->ctx, status);
        }
    }

    SYSTEMUTIL_HASH_P_MutexUnlock(hash);

    return status;
}

/**
 * @file        systemutil_handle.c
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
 * @project             $project $
 * @component           $component $
 * @interface           $filename$
 * @identifier          $id   $
 * @creation            $date $
 * @author              $author $
 * @version             $revision $
 * @modification        $author:$$date:$$modtime:$
 *
 * @brief   Thread wrapper API    
 */

/* ANSI includes */
#include <pthread.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <string.h>
#include <fcntl.h>
#include "stdbool.h"

#include "systemutil_handle.h"
#include "systemutil_thread.h"
#include "systemutil_ctx.h"
#include "systemutil_ctx_private.h"

/*****************************************************************************/

/* 2^6 = 64 block addresses */
#define NB_BITS_MAJOR       6

/* 2^8 = 256 addresses */
#define NB_BITS_MINOR       8

/* 2^6 = 64 clients */
#define NB_BITS_CLIENT      6

/******************************************************************************/
/* The rest follows... */

/* Counter size */
#define NB_BITS_CNT           (32-(NB_BITS_MAJOR+NB_BITS_MINOR+NB_BITS_CLIENT))

/* Maximum values */
#define MAJOR_MAX             ((uint32_t) ((uint32_t)1U << (NB_BITS_MAJOR)))
#define MINOR_MAX             ((uint32_t) (((uint32_t)1U << (NB_BITS_MINOR)) - 1U))
#define CNT_MAX               ((uint32_t) ((uint32_t)1U << (NB_BITS_CNT)))
#define CLIENT_MAX            ((uint32_t) ((uint32_t)1U << (NB_BITS_CLIENT)))

/* Handle = [ counter | client | major | minor ] */

#define GET_COUNTER(handle)         ((uint32_t)((uint32_t)(handle) >> (NB_BITS_MAJOR+NB_BITS_MINOR+NB_BITS_CLIENT)) & \
                                     (((uint32_t)((uint32_t)1U << (NB_BITS_CNT))) - 1U))

#define GET_CLIENT_ID(handle)       ((uint32_t)((uint32_t)(handle) >> (NB_BITS_MAJOR+NB_BITS_MINOR)) & \
                                     (((uint32_t)((uint32_t)1U << (NB_BITS_CLIENT))) - 1U))

#define GET_MAJOR(handle)           ((uint32_t)((uint32_t)(handle) >> NB_BITS_MINOR) & \
                                     (((uint32_t)((uint32_t)1U << (NB_BITS_MAJOR))) - 1U))

#define GET_MINOR(handle)           ((handle) & (((uint32_t)((uint32_t)1U << NB_BITS_MINOR)) - 1U))

#define SET_COUNTER(handle,cnt)     (handle = (((handle) & \
                                                (uint32_t)~(uint32_t)( \
                    (((uint32_t)((uint32_t)1U << (NB_BITS_CNT))) - 1U) << (NB_BITS_MAJOR+NB_BITS_MINOR+NB_BITS_CLIENT) \
                                                                     )) \
                                               | \
                     (uint32_t)((uint32_t)cnt << (NB_BITS_MAJOR+NB_BITS_MINOR+NB_BITS_CLIENT))))

#define SET_CLIENT_ID(handle,id)    (handle = (((handle) & \
                                                (uint32_t)~(uint32_t)( \
                    (((uint32_t)((uint32_t)1U << (NB_BITS_CLIENT))) - 1U) << (NB_BITS_MAJOR+NB_BITS_MINOR) \
                                                                     )) \
                                               | \
                     ((uint32_t)((uint32_t)id << (NB_BITS_MAJOR+NB_BITS_MINOR)))))

#define SET_MAJOR(handle,maj)       (handle = (((handle) & \
                                                (uint32_t)~(uint32_t)( \
                    ((((uint32_t)((uint32_t)1U << (NB_BITS_MAJOR))) - 1U) << (NB_BITS_MINOR)) \
                                                                     )) \
                                               | \
                     ((uint32_t)((uint32_t)maj << (NB_BITS_MINOR)))))

#define SET_MINOR(handle,min)       (handle = (((handle) & \
                                                (uint32_t)~(uint32_t)( \
                    ((((uint32_t)((uint32_t)1 << NB_BITS_MINOR)) - 1U)))) \
                                               |  (min)))


#define API_LOCK()                  (void) SYSTEMUTIL_THR_MutexLock(&f_api_lock)
#define API_UNLOCK()                (void) SYSTEMUTIL_THR_MutexUnlock(&f_api_lock)
#define NOT_LOCKED                  (0xFFFFFFFFU)

/*****************************************************************************/

/* Basic handle structure */
typedef struct
{
    SYSTEMUTIL_HDL_Handle_t id;
    void   *object;
    uint32_t locked_by;
    bool to_destroy;
} handle_object_t;

/* Major block containing MINOR_MAX structures of handle_object_t */
typedef struct
{
    uint8_t major;                     /* Major number for the whole block */
    uint32_t firstFree;                /* First free entry in addresses */
    uint8_t nbfree;                    /* Number of free slots in the block */
    handle_object_t handles[MINOR_MAX];
} major_block_t;

/* Client block containing MAJOR_MAX major_block_t */
typedef struct
{
    SYSTEMUTIL_CTX_Context ctx;
    major_block_t *major_table[MAJOR_MAX];      /* Array of blocks of object addresses */
    major_block_t *spare_major_table;  /* On free (i.e. available) major block */
} client_block_t;

/*----------------------------------------------------------------------------*/

static SYSTEMUTIL_THR_Mutex_t f_api_lock = SYSTEMUTIL_THR_MUTEX_INITIALIZER;
static SYSTEMUTIL_THR_Cond_t f_cond_var = SYSTEMUTIL_THR_COND_INITIALIZER;
static uint32_t g_init_counter = 0U;

/* Global array containig all client structures */
static client_block_t *g_client_block_array[CLIENT_MAX];

/*----------------------------------------------------------------------------*/

static handle_object_t *GetHandleObject(SYSTEMUTIL_HDL_Handle_t handle)
{
    uint32_t major = GET_MAJOR(handle);
    uint32_t minor = GET_MINOR(handle);
    uint32_t client_id = GET_CLIENT_ID(handle);

    major_block_t *major_block;
    handle_object_t *handle_object;

    if (NULL == g_client_block_array[client_id])
    {
        return NULL;
    }

    major_block = g_client_block_array[client_id]->major_table[major];

    if (major_block == NULL)
    {
        return NULL;
    }

    /* Get handle object */
    handle_object = &(major_block->handles[minor]);

    /* Check that we are referring the right handle */
    if ((NULL != handle_object) && (handle_object->id != handle))
    {
        return NULL;
    }

    return handle_object;
}

/*~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~*/

static major_block_t *SYSTEMUTIL_HDL_P_AllocateMajorBlock(SYSTEM_STATUS * aStatus,
                                                          client_block_t * client_block)
{
    major_block_t *major_block = NULL;
    major_block_t **major_table = NULL;
    register uint32_t major, minor_index;

    *aStatus = SYSTEMUTIL_STATUS_OK;

    major_table = &client_block->major_table[0];

    /* Try to find a free entry in the array of block address */
    for (major = 0U; major < MAJOR_MAX; major++)
    {
        if (*(major_table + major) == NULL)
        {
            break;
        }
    }

    /* No more entry... */
    if (major == MAJOR_MAX)
    {
        *aStatus = SYSTEMUTIL_STATUS_FULL;
    }
    else
    {
        /* If we have one spare block, take it */
        if (client_block->spare_major_table != NULL)
        {
            major_block = client_block->spare_major_table;
            client_block->spare_major_table = NULL;
        }
        else
        {
            /* Otherwise, allocate one */
            major_block =
                (major_block_t *) SYSTEMUTIL_CTX_MALLOC_WRAPPER(client_block->ctx,
                                                               sizeof(major_block_t));
        }

        if (major_block == NULL)
        {
            *aStatus = SYSTEMUTIL_STATUS_NO_MEMORY;
        }
        else
        {
            /* Initialize the new block */
            memset(major_block, 0, sizeof(major_block_t));

            major_block->major = (uint8_t) major;
            major_block->nbfree = (uint8_t) MINOR_MAX;
            major_block->firstFree = 0U;

            for (minor_index = 0U; minor_index < MINOR_MAX; minor_index++)
            {
                major_block->handles[minor_index].object =
                    (handle_object_t *) ((uint32_t) (minor_index + 1U));
                major_block->handles[minor_index].id = SYSTEMUTIL_INVALID_HANDLE;
            }

            *(major_table + major) = major_block;
        }
    }
    return major_block;
}

/*----------------------------------------------------------------------------*/

static void SYSTEMUTIL_HDL_P_FreeMajorBlock(major_block_t * major_block,
                                            client_block_t * client_block)
{
    uint32_t major = major_block->major;
    major_block_t **major_table = &client_block->major_table[0];

    /* Keep one spare block */
    if (client_block->spare_major_table == NULL)
    {
        client_block->spare_major_table = major_block;
    }
    else
    {
        SYSTEMUTIL_CTX_FREE_WRAPPER(client_block->ctx, (void *) major_block);
    }

    *(major_table + major) = NULL;

    return;
}

/*****************************************************************************/
/*** F U N C T I O N S *******************************************************/
/*****************************************************************************/

/**
 * @brief Init
 */
SYSTEM_STATUS SYSTEMUTIL_HDL_Init()
{
    /*SYSTEMUTIL Thread Mutex initialization done here*/
	SYSTEM_STATUS status = SYSTEMUTIL_STATUS_OK;
	if(f_api_lock.os_event == 0)
    {
        status = SYSTEMUTIL_THR_MutexInit(&f_api_lock, NULL, NULL); 
    }
	API_LOCK();

    if (0U == g_init_counter)
    {
        uint32_t i;

        for (i = 0U; i < CLIENT_MAX; i++)
        {
            g_client_block_array[i] = NULL;
        }
    }

    g_init_counter++;

    API_UNLOCK();

    return SYSTEMUTIL_STATUS_OK;
}

/*~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~*/

/**
 * @brief Term
 */
SYSTEM_STATUS SYSTEMUTIL_HDL_Term()
{
    API_LOCK();

    if (g_init_counter > 0U)
    {
        g_init_counter--;
    }

    API_UNLOCK();

    return SYSTEMUTIL_STATUS_OK;
}

/*~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~*/

SYSTEM_STATUS SYSTEMUTIL_HDL_CreateClient(SYSTEMUTIL_HDL_ClientID_t * client_id,
                                          SYSTEMUTIL_CTX_Context ctx)
{
    uint32_t free_id, maj;
    client_block_t *new_client_block = NULL;

    if (NULL == client_id)
    {
        return SYSTEMUTIL_STATUS_NULL_POINTER;
    }

    if (!SYSTEMUTIL_CTX_IS_VALID(ctx))
    {
        return SYSTEMUTIL_STATUS_INVALID_PARAMETER;
    }

    API_LOCK();

    /* Find a free client entry */
    for (free_id = 0U; free_id < CLIENT_MAX; free_id++)
    {
        if (NULL == g_client_block_array[free_id])
        {
            break;
        }
    }

    /* Test limit */
    if (free_id == CLIENT_MAX)
    {
        API_UNLOCK();
        return SYSTEMUTIL_STATUS_FULL;
    }

    /* Allocate the strucutre */
    if (NULL == (g_client_block_array[free_id] = (client_block_t *) SYSTEMUTIL_CTX_MALLOC_WRAPPER(ctx, sizeof(client_block_t))))
    {
        API_UNLOCK();
        return SYSTEMUTIL_STATUS_NO_MEMORY;
    }

    new_client_block = g_client_block_array[free_id];

    /* Initialize new client structure */
    for (maj = 0U; maj < MAJOR_MAX; maj++)
    {
        new_client_block->major_table[maj] = NULL;
    }

    new_client_block->spare_major_table = NULL;
    new_client_block->ctx = ctx;

    *client_id = free_id;

    API_UNLOCK();
    return SYSTEMUTIL_STATUS_OK;
}

/*~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~*/

SYSTEM_STATUS SYSTEMUTIL_HDL_DestroyClient(SYSTEMUTIL_HDL_ClientID_t client_id)
{
	client_block_t *client;
    register uint32_t maj;

    if (client_id >= CLIENT_MAX)
    {
        return SYSTEMUTIL_STATUS_INVALID_PARAMETER;
    }

    API_LOCK();

    client = g_client_block_array[client_id];

    if (NULL == client)
    {
	API_UNLOCK();
        return SYSTEMUTIL_STATUS_INVALID_PARAMETER;
    }

    /* Free all majors table */
    for (maj = 0U; maj < MAJOR_MAX; maj++)
    {
        if (NULL != client->major_table[maj])
        {
            /* Free major table */
            SYSTEMUTIL_CTX_FREE_WRAPPER(client->ctx, client->major_table[maj]);
            client->major_table[maj] = NULL;
        }
    }

    /* Free spare block */
    if (NULL != client->spare_major_table)
    {
        SYSTEMUTIL_CTX_FREE_WRAPPER(client->ctx, client->spare_major_table);
        client->spare_major_table = NULL;
    }

    /* Free client structure */
    SYSTEMUTIL_CTX_FREE_WRAPPER(client->ctx, client);
    g_client_block_array[client_id] = NULL;
	
	API_UNLOCK();

    return SYSTEMUTIL_STATUS_OK;
}

/*~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~*/

SYSTEM_STATUS SYSTEMUTIL_HDL_Create(SYSTEMUTIL_HDL_ClientID_t client_id, void *object,
                                    SYSTEMUTIL_HDL_Handle_t * handle)
{
    static uint32_t handle_counter = 0U;
    SYSTEM_STATUS status;

    major_block_t *major_block = NULL;
    client_block_t *client_block = NULL;
    major_block_t **major_table = NULL;

    SYSTEMUTIL_HDL_Handle_t new_handle = 0U;
    uint32_t major, minor;

    if (client_id >= CLIENT_MAX)
    {
          return SYSTEMUTIL_STATUS_INVALID_PARAMETER;
    }

    API_LOCK();

    /* Test if client exists */
    if (NULL == (client_block = g_client_block_array[client_id]))
    {
        API_UNLOCK();
        return SYSTEMUTIL_STATUS_INVALID_PARAMETER;
    }

    /* Array of pointers to major_block_t */
    major_table = &g_client_block_array[client_id]->major_table[0];

    /* Look for an major block that has a free entry available */
    for (major = 0U; major < MAJOR_MAX; major++)
    {
        if ((*(major_table + major) != NULL) && ((*(major_table + major))->nbfree != 0U))
        {
            major_block = *(major_table + major);
            break;
        }
    }

    if (major_block == NULL)
    {
        /* No existing major block found. Try to create another one */
        major_block = SYSTEMUTIL_HDL_P_AllocateMajorBlock(&status, client_block);
        if (major_block == NULL)
        {
            API_UNLOCK();
            return status; 
        }
    }

    /* OK, we found some available Ids... */
    major = major_block->major;
    minor = major_block->firstFree;

    /* Note: if it is the last entry, nbfree will be set to 0, and firstFree to MINOR_MAX */
    major_block->nbfree--;
    if (major_block->nbfree == 0U)
    {
        major_block->firstFree = (uint32_t) MINOR_MAX;
    }
    else
    {
        /* Last free entry was in major_block->handles[minor].address */
        major_block->firstFree = ((uint32_t) (major_block->handles[minor].object));
    }

    /* Set user object */
    major_block->handles[minor].object = object;

    ++handle_counter;

    /* Create handle */
    SET_COUNTER(new_handle, handle_counter);
    SET_CLIENT_ID(new_handle, client_id);
    SET_MAJOR(new_handle, major);
    SET_MINOR(new_handle, minor);

    /* Just to make sure that new_handle is valid */
    /* If the handle == SYSTEMUTIL_INVALID_HANDLE, increment counter */
    /* and recreate a new valid handle */
    /* This case only occurs if all handles are allocated and counter = b'1111...' */
    if (new_handle == SYSTEMUTIL_INVALID_HANDLE)
    {
        ++handle_counter;
        SET_COUNTER(new_handle, handle_counter);
    }

    major_block->handles[minor].id = new_handle;
    major_block->handles[minor].locked_by = NOT_LOCKED;
    major_block->handles[minor].to_destroy = false;

    *handle = new_handle;

    API_UNLOCK();
    
    return SYSTEMUTIL_STATUS_OK;
}

/*~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~*/

SYSTEM_STATUS SYSTEMUTIL_HDL_Destroy(SYSTEMUTIL_HDL_Handle_t handle)
{
    uint32_t major = GET_MAJOR(handle);
    uint32_t minor = GET_MINOR(handle);
    uint32_t client_id = GET_CLIENT_ID(handle);

    handle_object_t *handle_object = NULL;
    major_block_t *major_block;

    API_LOCK();

    if (NULL == (handle_object = GetHandleObject(handle)))
    {
        API_UNLOCK();
        return SYSTEMUTIL_STATUS_INVALID_PARAMETER;
    }

    major_block = g_client_block_array[client_id]->major_table[major];

    handle_object->to_destroy = true;

    while (NOT_LOCKED != major_block->handles[minor].locked_by)
    {
        if (SYSTEMUTIL_STATUS_OK != SYSTEMUTIL_THR_CondWait(&f_cond_var, &f_api_lock))
        {
            API_UNLOCK();
            return SYSTEMUTIL_STATUS_FAILED;
        }

        /* Do a sanity check */
        if (NULL == (handle_object = GetHandleObject(handle)))
        {
            API_UNLOCK();
            return SYSTEMUTIL_STATUS_INVALID_PARAMETER;
        }

        major_block = g_client_block_array[client_id]->major_table[major];
    }

    /* If it is the first free entry, firstFree will be invalid */
    handle_object->id = SYSTEMUTIL_INVALID_HANDLE;
    handle_object->object = (handle_object_t *) ((uint32_t) major_block->firstFree);
    major_block->firstFree = minor;
    major_block->nbfree++;

    /* If it was the last entry used in the major block, free that major block */
    if (major_block->nbfree == ((uint8_t) MINOR_MAX))
    {
        SYSTEMUTIL_HDL_P_FreeMajorBlock(major_block, g_client_block_array[client_id]);
    }

    (void) SYSTEMUTIL_THR_CondBroadcast(&f_cond_var);

    API_UNLOCK();

    return SYSTEMUTIL_STATUS_OK;
}

/*~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~*/

SYSTEM_STATUS SYSTEMUTIL_HDL_IsValidHandle(SYSTEMUTIL_HDL_Handle_t handle, bool * valid)
{
    API_LOCK();

    if (NULL != GetHandleObject(handle))
    {
        *valid = true;
    }
    else
    {
        *valid = false;
    }

    API_UNLOCK();

    return SYSTEMUTIL_STATUS_OK;
}

/*~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~*/

SYSTEM_STATUS SYSTEMUTIL_HDL_GetObject(SYSTEMUTIL_HDL_Handle_t handle, void **object)
{
    handle_object_t *handle_object = NULL;

    if (NULL == object)
    {
        return SYSTEMUTIL_STATUS_NULL_POINTER;
    }

    API_LOCK();

    *object = NULL;

    if (NULL == (handle_object = GetHandleObject(handle)))
    {
        API_UNLOCK();
        return SYSTEMUTIL_STATUS_INVALID_PARAMETER;
    }

    *object = handle_object->object;

    API_UNLOCK();

    return SYSTEMUTIL_STATUS_OK;
}

/*~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~*/

SYSTEM_STATUS SYSTEMUTIL_HDL_LockHandle(SYSTEMUTIL_HDL_Handle_t handle, void **object)
{
    handle_object_t *handle_object = NULL;

    if (NULL == object)
    {
        return SYSTEMUTIL_STATUS_NULL_POINTER;
    }

    *object = NULL;

    API_LOCK();

    if (NULL == (handle_object = GetHandleObject(handle)))
    {
        API_UNLOCK();
        return SYSTEMUTIL_STATUS_INVALID_PARAMETER;
    }

    while ((NOT_LOCKED != handle_object->locked_by) && (!handle_object->to_destroy))
    {
        if (SYSTEMUTIL_STATUS_OK != SYSTEMUTIL_THR_CondWait(&f_cond_var, &f_api_lock))
        {
            API_UNLOCK();
            return SYSTEMUTIL_STATUS_FAILED;
        }
        else if (NULL == (handle_object = GetHandleObject(handle)))
        {
            API_UNLOCK();
            return SYSTEMUTIL_STATUS_INVALID_PARAMETER;
        }
        else
        {
            /* MISRA */
        }
    }

    if (handle_object->to_destroy)
    {
        API_UNLOCK();
        return SYSTEMUTIL_STATUS_INVALID_PARAMETER;
    }
    else
    {
        handle_object->locked_by = SYSTEMUTIL_THR_GetTid();
        *object = handle_object->object;
    }

    API_UNLOCK();

    return SYSTEMUTIL_STATUS_OK;
}

/*~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~*/

SYSTEM_STATUS SYSTEMUTIL_HDL_TryLockHandle(SYSTEMUTIL_HDL_Handle_t handle, void **object)
{
    SYSTEM_STATUS status = SYSTEMUTIL_STATUS_FAILED;
    handle_object_t *handle_object = NULL;

    if (NULL == object)
    {
        status = SYSTEMUTIL_STATUS_NULL_POINTER;
    }
    else
    {
        API_LOCK();

        *object = NULL;

        if (NULL == (handle_object = GetHandleObject(handle)))
        {
            status = SYSTEMUTIL_STATUS_INVALID_PARAMETER;
        }
        else if (handle_object->to_destroy)
        {
            status = SYSTEMUTIL_STATUS_INVALID_PARAMETER;
        }
        else if (NOT_LOCKED != handle_object->locked_by)
        {
            status = SYSTEMUTIL_STATUS_BUSY;
        }
        else
        {
            handle_object->locked_by = SYSTEMUTIL_THR_GetTid();
            *object = handle_object->object;
            status = SYSTEMUTIL_STATUS_OK;
        }

        API_UNLOCK();
    }

    return status;
}

/*~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~*/

SYSTEM_STATUS SYSTEMUTIL_HDL_UnlockHandle(SYSTEMUTIL_HDL_Handle_t handle)
{
    SYSTEM_STATUS status = SYSTEMUTIL_STATUS_FAILED;
    handle_object_t *handle_object = NULL;

    API_LOCK();

    if (NULL == (handle_object = GetHandleObject(handle)))
    {
        status = SYSTEMUTIL_STATUS_INVALID_PARAMETER;
    }
    else if (SYSTEMUTIL_THR_GetTid() != handle_object->locked_by)
    {
        status = SYSTEMUTIL_STATUS_INVALID_PARAMETER;
    }
    else
    {
        handle_object->locked_by = NOT_LOCKED;
        (void) SYSTEMUTIL_THR_CondBroadcast(&f_cond_var);
        status = SYSTEMUTIL_STATUS_OK;
    }

    API_UNLOCK();

    return status;
}

/*~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~*/

SYSTEM_STATUS SYSTEMUTIL_HDL_IteratorInit(SYSTEMUTIL_HDL_ClientID_t client_id,
                                          SYSTEMUTIL_HDL_Iterator_t * handle_iterator)
{
    register uint32_t maj, min;
    client_block_t *client;

    if (client_id >= CLIENT_MAX)
    {
        return SYSTEMUTIL_STATUS_INVALID_PARAMETER;
    }

    if (NULL == handle_iterator)
    {
        return SYSTEMUTIL_STATUS_NULL_POINTER;
    }

    API_LOCK();

    client = g_client_block_array[client_id];

    if (NULL == client)
    {
        API_UNLOCK();
        return SYSTEMUTIL_STATUS_INVALID_PARAMETER;
    }

    *handle_iterator = SYSTEMUTIL_INVALID_HANDLE;

    /* Search for a valid handle in all major tables */
    for (maj = 0U; maj < MAJOR_MAX; maj++)
    {
        if (NULL != client->major_table[maj])
        {
            /* Search in minor tables */
            for (min = 0U; min < MINOR_MAX; min++)
            {
                if (SYSTEMUTIL_INVALID_HANDLE != client->major_table[maj]->handles[min].id)
                {
                    *handle_iterator = client->major_table[maj]->handles[min].id;
                    API_UNLOCK();
                    return SYSTEMUTIL_STATUS_OK;
                }
            }
        }
    }

    API_UNLOCK();

    return SYSTEMUTIL_STATUS_OK;
}

/*~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~*/

SYSTEM_STATUS SYSTEMUTIL_HDL_IteratorNext(SYSTEMUTIL_HDL_Iterator_t * handle_iterator,
                                          SYSTEMUTIL_HDL_Handle_t * handle)
{
    register uint32_t maj, min;
    client_block_t *client;

    if ((NULL == handle_iterator) || (NULL == handle))
    {
        return SYSTEMUTIL_STATUS_NULL_POINTER;
    }

    /* Check if handle list not already empty */
    if (*handle_iterator == SYSTEMUTIL_INVALID_HANDLE)
    {
        return SYSTEMUTIL_STATUS_EMPTY;
    }

    API_LOCK();

    /* Check that iterator is valid */
    if (NULL == GetHandleObject(*handle_iterator))
    {
        API_UNLOCK();
        return SYSTEMUTIL_STATUS_INVALID_PARAMETER;
    }

    *handle = *handle_iterator;
    *handle_iterator = SYSTEMUTIL_INVALID_HANDLE;

    client = g_client_block_array[GET_CLIENT_ID(*handle)];

    /* Search for the next valid handle in all major tables */
    for (maj = GET_MAJOR(*handle); maj < MAJOR_MAX; maj++)
    {
        if (NULL != client->major_table[maj])
        {
            /* Search in minor tables */
            for (min = GET_MINOR(*handle) + 1U; min < MINOR_MAX; min++)
            {
                if (SYSTEMUTIL_INVALID_HANDLE != client->major_table[maj]->handles[min].id)
                {
                    *handle_iterator = client->major_table[maj]->handles[min].id;
                    API_UNLOCK();
                    return SYSTEMUTIL_STATUS_OK;
                }
            }
        }
    }

    API_UNLOCK();

    return SYSTEMUTIL_STATUS_OK;
}

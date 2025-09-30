/**
 ******************************************************************
 *
 * Copyright (c) NDS Limited 2010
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
 ******************************************************************
 */

#include <semaphore.h>

#include <systemitc_api.h>

#include <ncm_client_mem.h>
#include <ncm.h>
#include <ncm_msg.h>
#include <ncm_itc.h>


struct ncm_msg_st {
    sem_t               sem;
    ncm_itc_t           *fifo;  /* fifo used as a buffer for desynchronize receipt and processing */
    ncm_ipc_msg_t       data;
};


SYSTEM_STATUS ncm_msg_create(
    ncm_msg_t       **msg)
{
    SYSTEM_STATUS l_st;
    NCM_LOG_FN_ENTRY("ncm_msg_create");

    *msg = NCM_CLIENT_ALLOC(sizeof(ncm_msg_t));
    if (!*msg)
    {
        l_st = NCM_STATUS_FAILURE;
    }
    else
    {
#ifdef NCM_DEBUG_MEMORY
        NCM_LOG_INFO(("Allocated a message of %uo at address %#x.",
                sizeof(ncm_msg_t), *msg));
#endif

        if ( sem_init( &((*msg)->sem), 0, 0U ) )
        {
            NCM_CLIENT_FREE(*msg);
            *msg = NULL;
            l_st = NCM_STATUS_FAILURE;
        }
        else
        {
            l_st = NCM_STATUS_OK;

            /* local ITC reception buffer creation */
            l_st = ncm_itc_create((&(*msg)->fifo),G_NCM_CLIENT_MemoryPool);
        }
 

    }
    NCM_LOG_FN_EXIT(l_st);
    return l_st;
}

ncm_ipc_msg_t * ncm_msg_get(
    ncm_msg_t       *msg )
{
    
  
    return &msg->data;
 

}

ncm_itc_t * ncm_msg_fifo(
    ncm_msg_t       *msg )
{
    
    return msg->fifo;
 
}

ncm_ipc_msg_t * ncm_msg_read(
    ncm_msg_t       *msg )
{

    SYSTEM_STATUS l_st;

    /* read data from fifo */
  
    l_st = ncm_itc_receive_less_than_size(msg->fifo,
                                          ( ncm_itc_msg_t *)&msg->data,
                                          sizeof(ncm_ipc_msg_t),
                                          SYSTEMITC_API_PEND_FOREVER);
 
    if (!SYSTEM_STATUS_IS_OK(l_st))
    {
        return NULL;
    }
    else
    {
        return &msg->data;
    }

}



SYSTEM_STATUS ncm_msg_post(
    ncm_msg_t       *msg )
{
    SYSTEM_STATUS l_st = NCM_STATUS_OK;

    if ( sem_post(&msg->sem) )
    {
        l_st = NCM_STATUS_FAILURE;
    }

    return l_st;
}


SYSTEM_STATUS ncm_msg_wait(
    ncm_msg_t       *msg )
{
    SYSTEM_STATUS l_st = NCM_STATUS_OK;

    if ( sem_wait(&msg->sem) )
    {
        l_st =  NCM_STATUS_FAILURE;
    }
 
    return l_st;
}


SYSTEM_STATUS ncm_msg_destroy(
    ncm_msg_t       *msg )
{
    SYSTEM_STATUS l_st = NCM_STATUS_FAILURE;
    NCM_LOG_FN_ENTRY("ncm_msg_destroy");

    if (sem_destroy(&msg->sem) >= 0)
    {
        /* local ITC reception buffer removal */
        l_st = ncm_itc_destroy(msg->fifo,G_NCM_CLIENT_MemoryPool);
#ifdef DEBUG
        memset(msg, 0, sizeof(*msg));
#endif
        NCM_CLIENT_FREE(msg);
#ifdef DEBUG
        msg = NULL;
#endif

    }
    
    NCM_LOG_FN_EXIT(l_st);
    return l_st;
}


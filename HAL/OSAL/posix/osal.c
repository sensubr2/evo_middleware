/*****************************************************************************
*  Copyright (c) 2019       : SYNAMEDIA
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in SYNAMEDIA Limited without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        : OS Abstraction Layer
*  Task/Module Name    : OSAL
*  File Name           : osal.c
*  Author              : Vimaladhithan Krishnan/Remya Ramachandran
*  Originated          : 12-Apr-2019
*
*  Description         : This file provides as abstraction layer interface
*                        
*
******************************************************************************/

#include <stdio.h>
#include <stdint.h>
#include <pthread.h>
#include "osal.h"
#include <stdlib.h>

typedef struct osal_mutex_t
{
    pthread_mutex_t st_mutex;
    uint32_t align;
}osal_mutex_t;


/******************************************************************************
 *  Function Name : OSAL_CreateMutex
 *****************************************************************************/
 /*!
 *  \brief          This interface creates a OS Abstraction Layer Mutex
 *                  
 *                  
 *
 *  \param[IN]      None
 *
 *  \param[OUT]     pmutex - pointer to mutex created by the interface.
 *
 *  \return         OSAL_STATUS_OK - Upon success.
 *                  OSAL_STATUS_INVALID_PARAM - if pmutex is NULL
 *                  OSAL_STATUS_ERROR - Otherwise.
 *
 *  \pre            
 *
 *  \post           
 *
 *****************************************************************************/

OSAL_STATUS OSAL_CreateMutex(OSAL_MUTEX* pp_mutex, OSAL_MUTEX_ATTRIB* p_mutex_attrib)
{
    pthread_mutexattr_t attr;
    osal_mutex_t* local_mutex = (osal_mutex_t*)0;

    if(pp_mutex == NULL)
    {
        return OSAL_STATUS_ERROR;
    }

    if(pthread_mutexattr_init(&attr) != 0)
    {
        return OSAL_STATUS_ERROR;
    }

    if(pthread_mutexattr_settype(&attr, PTHREAD_MUTEX_RECURSIVE) != 0)
    {
        return OSAL_STATUS_ERROR;
    }

    local_mutex = (osal_mutex_t*)malloc(sizeof(osal_mutex_t));

    if(local_mutex == NULL)
    {
        return OSAL_STATUS_ERROR;
    }

    if(pthread_mutex_init(&local_mutex->st_mutex, &attr) != 0)
    {
	*pp_mutex = (OSAL_MUTEX)NULL;
        free(local_mutex);
        return OSAL_STATUS_ERROR;
    }

    *pp_mutex = (OSAL_MUTEX)local_mutex;
    return OSAL_STATUS_OK;
}


/******************************************************************************
 *  Function Name : OSAL_DestroyMutex
 *****************************************************************************/
 /*!
 *  \brief          This interface destroys a mutex created through 
 *                  OS Abstraction Layer.
 *                  
 *
 *  \param[IN]      pmutex - pointer to mutex that has to be destroyed.
 *
 *  \param[OUT]     None
 *
 *  \return         OSAL_STATUS_OK - Upon success.
 *                  OSAL_STATUS_INVALID_PARAM - if pmutex is NULL
 *                  OSAL_STATUS_ERROR - Otherwise.
 *
 *  \pre            
 *
 *  \post           
 *
 *****************************************************************************/
OSAL_STATUS OSAL_DestroyMutex(OSAL_MUTEX p_mutex)
{
    osal_mutex_t* p_local_mutex = (osal_mutex_t*)p_mutex;

    if(p_local_mutex == NULL)
    {
        return OSAL_STATUS_INVALID_PARAM;
    }

    pthread_mutex_destroy(&p_local_mutex->st_mutex);

    free(p_local_mutex);
    
    return OSAL_STATUS_OK;
}

/******************************************************************************
 *  Function Name : OSAL_LockMutex
 *****************************************************************************/
 /*!
 *  \brief          This interface will block the caller until the Mutex lock
 *                  is achieved.
 *                  
 *
 *  \param[IN]      pmutex - pointer to mutex to be locked
 *
 *  \param[OUT]     None
 *
 *  \return         OSAL_STATUS_OK - Upon success.
 *                  OSAL_STATUS_INVALID_PARAM - if pmutex is NULL
 *                  OSAL_STATUS_ERROR - Otherwise.
 *
 *  \pre            
 *
 *  \post           
 *
 *****************************************************************************/
OSAL_STATUS OSAL_LockMutex(OSAL_MUTEX p_mutex)
{
    osal_mutex_t* local_mutex = (osal_mutex_t*)p_mutex;

    if(local_mutex == NULL)
    {
        return OSAL_STATUS_INVALID_PARAM;
    }

    if(pthread_mutex_lock(&local_mutex->st_mutex) != 0)
    {
        return OSAL_STATUS_ERROR;
    }

    return OSAL_STATUS_OK;
}


/******************************************************************************
 *  Function Name : OSAL_UnlockMutex
 *****************************************************************************/
 /*!
 *  \brief          This interface is used to unlock the Mutex
 *                  
 *                  
 *
 *  \param[IN]      pmutex - pointer to mutex to be unlocked
 *
 *  \param[OUT]     None
 *
 *  \return         OSAL_STATUS_OK - Upon success.
 *                  OSAL_STATUS_INVALID_PARAM - if pmutex is NULL
 *                  OSAL_STATUS_ERROR - Otherwise.
 *
 *  \pre            
 *
 *  \post           
 *
 *****************************************************************************/
OSAL_STATUS OSAL_UnlockMutex(OSAL_MUTEX p_mutex)
{
    osal_mutex_t* local_mutex = (osal_mutex_t*)p_mutex;

    if(local_mutex == NULL)
    {
        return OSAL_STATUS_INVALID_PARAM;
    }

    if(pthread_mutex_unlock(&local_mutex->st_mutex) != 0)
    {
        return OSAL_STATUS_ERROR;
    }

    return OSAL_STATUS_OK;
}

/******************************************************************************
 *  Function Name : OSAL_LockMutexDebug
 *****************************************************************************/
 /*!
 *  \brief          This is the debug interface to lock the Mutex
 *                  
 *                  
 *
 *  \param[IN]      p_mutex - pointer to mutex to be locked
 *  \param[IN]      pc_file_name - file from where the mutex is locked
 *  \param[IN]      pc_function_name - function in which the mutex lock is called
 *  \param[IN]      u32_line_no - code line number for debug.
 *
 *  \param[OUT]     None
 *
 *  \return         OSAL_STATUS_OK - Upon success.
 *                  OSAL_STATUS_INVALID_PARAM - if pmutex is NULL
 *                  OSAL_STATUS_ERROR - Otherwise.
 *
 *  \pre            
 *
 *  \post           
 *
 *****************************************************************************/
OSAL_STATUS OSAL_LockMutexDebug(OSAL_MUTEX p_mutex, const char* pc_file_name, const char * pc_function_name, uint32_t u32_line_no)
{
	printf("LOCK: [%s]...[%s]...[%d]\n", pc_file_name, pc_function_name, u32_line_no);
	return OSAL_LockMutex(p_mutex);
}

/******************************************************************************
 *  Function Name : OSAL_UnLockMutexDebug
 *****************************************************************************/
 /*!
 *  \brief          This is the debug interface to unlock the Mutex
 *                  
 *                  
 *
 *  \param[IN]      p_mutex - pointer to mutex to be unlocked
 *  \param[IN]      pc_file_name - file from where the mutex is unlocked
 *  \param[IN]      pc_function_name - function in which the mutex unlock is called
 *  \param[IN]      u32_line_no - code line number for debug.
 *
 *  \param[OUT]     None
 *
 *  \return         OSAL_STATUS_OK - Upon success.
 *                  OSAL_STATUS_INVALID_PARAM - if pmutex is NULL
 *                  OSAL_STATUS_ERROR - Otherwise.
 *
 *  \pre            
 *
 *  \post           
 *
 *****************************************************************************/
OSAL_STATUS OSAL_UnLockMutexDebug(OSAL_MUTEX p_mutex, const char* pc_file_name, const char * pc_function_name, uint32_t u32_line_no)
{
	printf("UNLOCK: [%s]...[%s]...[%d]\n", pc_file_name, pc_function_name, u32_line_no);
	return OSAL_UnlockMutex(p_mutex);
}

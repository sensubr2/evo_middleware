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
*  File Name           : osal.h
*  Author              : Vimaladhithan Krishnan/Remya Ramachandran
*  Originated          : 12-Apr-2019
*
*  Description         : This file provides as abstraction layer interface
*                        
*
******************************************************************************/
#ifndef OSAL_H_
#define OSAL_H_

#include <stdint.h>

#define OSAL_STATUS_OK              0UL
#define OSAL_STATUS_ERROR           1UL
#define OSAL_STATUS_INVALID_PARAM   2UL


typedef uint32_t OSAL_STATUS;
typedef uintptr_t OSAL_MUTEX;

typedef struct _osal_mutex_attrib_
{
    /*This structure will be populated as per future need. As of now no attributes required*/
}OSAL_MUTEX_ATTRIB;

/*****************************************************************************
 * FUNCTION PROTOTYPES
******************************************************************************/
OSAL_STATUS OSAL_LockMutex(OSAL_MUTEX p_mutex);
OSAL_STATUS OSAL_UnlockMutex(OSAL_MUTEX p_mutex);
OSAL_STATUS OSAL_LockMutexDebug(OSAL_MUTEX p_mutex, const char* pc_file_name, const char * pc_function_name, uint32_t u32_line_no);
OSAL_STATUS OSAL_UnLockMutexDebug(OSAL_MUTEX p_mutex, const char* pc_file_name, const char * pc_function_name, uint32_t u32_line_no);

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
 *                  OSAL_STATUS_ERROR - Otherwise.
 *
 *  \pre            
 *
 *  \post           
 *
 *****************************************************************************/

OSAL_STATUS OSAL_CreateMutex(OSAL_MUTEX* p_mutex, OSAL_MUTEX_ATTRIB* p_mutex_attrib);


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
 *                  OSAL_STATUS_ERROR - Otherwise.
 *
 *  \pre            
 *
 *  \post           
 *
 *****************************************************************************/

OSAL_STATUS OSAL_DestroyMutex(OSAL_MUTEX p_mutex);


/******************************************************************************
 *  Macro Name : OSAL_LOCK_MUTEX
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
 *                  OSAL_STATUS_ERROR - Otherwise.
 *
 *  \pre            Service Provider is initialized.
 *
 *  \post           Service Provider is uninitialized.
 *
 *****************************************************************************/

#ifdef OSAL_MUTEX_DEBUG
#define OSAL_LOCK_MUTEX(__X__) OSAL_LockMutexDebug(__X__, __FILE__, __FUNCTION__,__LINE__)
#else
#define OSAL_LOCK_MUTEX(__X__) OSAL_LockMutex(__X__)
#endif

/******************************************************************************
 *  Macro Name : OSAL_UNLOCK_MUTEX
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
 *                  OSAL_STATUS_ERROR - Otherwise.
 *
 *  \pre            
 *
 *  \post           
 *
 *****************************************************************************/

#ifdef OSAL_MUTEX_DEBUG
#define OSAL_UNLOCK_MUTEX(__X__) OSAL_UnLockMutexDebug(__X__, __FILE__, __FUNCTION__,__LINE__)
#else
#define OSAL_UNLOCK_MUTEX(__X__) OSAL_UnlockMutex(__X__)
#endif

#endif /*OSAL_H_*/

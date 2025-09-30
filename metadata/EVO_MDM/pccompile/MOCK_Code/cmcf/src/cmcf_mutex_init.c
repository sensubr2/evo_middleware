/*****************************************************************************
*  Copyright (c) 2011  : NDS Limited
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Limited without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name           : Evolution
*  Task/Module Name       : CMC-F
*  File Name              : cmcf_mutex_init.c
*  Author                 : Madhusudhan Nagaraju
*  Originated             : 3/8/2012
*
*  Description            : This file has the interface used to initialise all
*                           mutexes used within the induvidual modules of CMC-F
******************************************************************************/

#include "systemutil_thread.h"
#include "cmcf_mutex_init.h"

/* Mutex used in SYSTEMSTRING component */
SYSTEMUTIL_THR_Mutex_t systemstring_init_mutex = SYSTEMUTIL_THR_MUTEX_INITIALIZER;
/* Mutex used in SYSTEMUTIL HANDLE component */
SYSTEMUTIL_THR_Mutex_t f_api_lock = SYSTEMUTIL_THR_MUTEX_INITIALIZER;
/* Mutex used in SYSTEMUTIL DLIST component */
SYSTEMUTIL_THR_Mutex_t dlist_init_mutex = SYSTEMUTIL_THR_MUTEX_INITIALIZER;
/* Mutex used in SYSTEMUTIL HASH component */
SYSTEMUTIL_THR_Mutex_t goInitMutex = SYSTEMUTIL_THR_MUTEX_INITIALIZER;
/* Mutex used in SYSTEMUTIL XML component */
SYSTEMUTIL_THR_Mutex_t xml_init_mutex = SYSTEMUTIL_THR_MUTEX_INITIALIZER;
/* Mutex used in SYSTEMLOCATOR component */
SYSTEMUTIL_THR_Mutex_t SYSTEMLOCATOR_criticalSessionMutex = SYSTEMUTIL_THR_MUTEX_INITIALIZER;

/* Mutex used in SYSTEM_ITC component */
SYSTEMUTIL_THR_Mutex_t systemitc_mutex = SYSTEMUTIL_THR_MUTEX_INITIALIZER;
/* Mutex used in SYSTEM_ITC component to protect write buffer */
SYSTEMUTIL_THR_Mutex_t systemitc_write_buffer_lock = SYSTEMUTIL_THR_MUTEX_INITIALIZER;
/* CQ 1280947 - Mutex used in MEMMAN component  */
SYSTEMUTIL_THR_Mutex_t memman_mutex = SYSTEMUTIL_THR_MUTEX_INITIALIZER;


/*===========================================================================*/
/**
 * \brief This initialises all the mutexes used within the individual CMCF components
 * \param : None
 *
 * \retval :None
 */
/*===========================================================================*/
void CMCF_Mutex_Init(void)
{
    (void)SYSTEMUTIL_THR_MutexInit(&systemstring_init_mutex, NULL, NULL);
    (void)SYSTEMUTIL_THR_MutexInit(&f_api_lock, NULL, NULL);
    (void)SYSTEMUTIL_THR_MutexInit(&dlist_init_mutex, NULL, NULL);
    (void)SYSTEMUTIL_THR_MutexInit(&goInitMutex, NULL, NULL);
    (void)SYSTEMUTIL_THR_MutexInit(&xml_init_mutex, NULL, NULL);
    (void)SYSTEMUTIL_THR_MutexInit(&SYSTEMLOCATOR_criticalSessionMutex, NULL, NULL);
    (void)SYSTEMUTIL_THR_MutexInit(&systemitc_mutex, NULL, NULL);
    (void)SYSTEMUTIL_THR_MutexInit(&systemitc_write_buffer_lock, NULL, NULL);
    (void)SYSTEMUTIL_THR_MutexInit(&memman_mutex, NULL, NULL);/* CQ 1280947 */

    return;
}


/******************************************************************************
 *
 *  Copyright (c) 2012  : NDS
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in NDS Limited. without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.

******************************************************************************

 *! \file search_init.c
 *  \brief The Client Engine Search Component Initalisation file
 *
 *  This module is responsible for the initalisation of Search common module
 *
 *  \author SatishA
 ******************************************************************************/

 /* System common headers */
#include "type.h"

/* project include files */
#include "systemconfig.h"
#include "systemutil_common.h"
#include "systemutil_thread.h"

#include "searchinit.h"

#if (defined _DEBUG  || defined WIN32)
#define SEARCHINIT_DBG(params)
#else
#define SEARCHINIT_DBG(params)
#endif

SYSTEMUTIL_THR_Mutex_t f_search_mutex;

static void CreateSearchMutex(void);

/*******************************************************************************
 *
 *  Function Name : SEARCH_Initalise
 *  Description   : Method for initalization of Seach Component Called during the start up
 *
 *  Parameters    : IN: None
 *  Changes       :
 *  Returns       : None
 *
 ******************************************************************************/
void SEARCH_Initalise(void)
{
    /* Init internall modules*/

    /* Init system util */

    /* Create Mutext */
     CreateSearchMutex();
}

/*******************************************************************************
 *
 *  Function Name : SEARCH_UnLockMutext
 *  Description   : Method for unlock Lockmutex
 *
 *  Parameters    : IN: None
 *  Changes       :
 *  Returns       : None
 *
******************************************************************************/
void SEARCH_LockMutex(void)
{
    SYSTEM_STATUS status = SYSTEMUTIL_STATUS_FAILED;

    status = SYSTEMUTIL_THR_MutexLock(&f_search_mutex);
    if (status != SYSTEMUTIL_STATUS_OK)
    {
        SEARCHINIT_DBG(("SEARCH_LockMutex : Error while locking Mutex. STATUS %d", status));
    }
    SEARCHINIT_DBG(("In SEARCH_LockMutex status : %d", status));
}


/*******************************************************************************
 *
 *  Function Name : SEARCH_UnLockMutext
 *  Description   : Method for unlock mutex
 *
 *  Parameters    : IN: None
 *  Changes       :
 *  Returns       : None
 *
******************************************************************************/
void SEARCH_UnLockMutex(void)
{
    SYSTEM_STATUS status = SYSTEMUTIL_STATUS_FAILED;

    status = SYSTEMUTIL_THR_MutexUnlock(&f_search_mutex);
    if (status != SYSTEMUTIL_STATUS_OK)
    {
        SEARCHINIT_DBG(("SEARCH_UnLockMutex : Error while unlocking Mutex. STATUS %d", status));
    }
    SEARCHINIT_DBG(("In SEARCH_UnLockMutex status : %d", status));
}

/*******************************************************************************
 *
 *  Function Name : CreateSearchMutex
 *  Description   : Method for create mutex
 *
 *  Parameters    : IN: None
 *  Changes       :
 *  Returns       : None
 *
 ******************************************************************************/
static void CreateSearchMutex(void)
{
    SYSTEM_STATUS status = SYSTEMUTIL_STATUS_FAILED;

    SYSTEMUTIL_THR_Init();
    status = SYSTEMUTIL_THR_MutexInit(&f_search_mutex, NULL, NULL);
    if (status != SYSTEMUTIL_STATUS_OK)
    {
        SEARCHINIT_DBG(("CreateSearchMutex : Error while initializing Mutex. STATUS %d", status));
    }
    SEARCHINIT_DBG(("In CreateSearchMutex status : %d, %d", status, SYSTEMUTIL_STATUS_OK));
}


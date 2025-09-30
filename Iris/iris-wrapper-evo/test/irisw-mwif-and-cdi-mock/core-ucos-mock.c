/*****************************************************************************
*  Copyright (c) 2023  : SYNAMEDIA
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in SYNAMEDIA Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name     : IRIS-IMPL
*  Task/Module Name : test
*  File Name        : core-ucos-mock.c
*  Author           : Pravin Chenthilkumar
*  Originated       :
*
*  Description      : Mock Implementation of CORE RTC functions used by
*                     IRIS-IMPL-TEST
*
******************************************************************************/

/* ========================================================================= */
/*                                INCLUDE FILES                              */
/* ========================================================================= */
/* standard C library includes */
#include <sys/time.h>       /* For 'struct timezone' and 'struct timeval' in ucos.h */
#include <semaphore.h>      /* For sem_* */
#include <stdlib.h>         /* For malloc, free */
#include <stdbool.h>        /* For true, false */

/* HDI includes */

/* API includes */

/* Interfaces being mocked */
#include "ucos.h"

#include "iris-impl-test-log.h"

/* ========================================================================= */
/*                            TYPEDEFS AND MACROS                            */
/* ========================================================================= */


/* ========================================================================= */
/*                       GLOBAL AND STATIC VARIABLES                         */
/* ========================================================================= */


/* ========================================================================= */
/*                       LOCAL FUNCTIONS PROTOTYPES                          */
/* ========================================================================= */


/* ========================================================================= */
/*                   IRIS-IMPL GLOBAL API FUNCTIONS                       */
/* ========================================================================= */

/*============================================================================*/
OS_EVENT *OSSemCreate(USHORT value)
{
    OS_EVENT* p_os_event = (OS_EVENT*) malloc(sizeof(OS_EVENT));
    sem_t* p_sem = (sem_t*) malloc(sizeof(sem_t));

    (void) sem_init(p_sem, false, value);

    p_os_event->OSEventPtr = p_sem;

    return p_os_event;
}

/*============================================================================*/
OS_STATUS OSSemDestroy(OS_EVENT *pEvent)
{
    sem_t* p_sem = (sem_t*) pEvent->OSEventPtr;

    (void) sem_destroy(p_sem);

    free(p_sem);
    free(pEvent);

    return OK;
}

/*============================================================================*/
OS_STATUS OSSemPost(OS_EVENT *pevent)
{
    sem_t* p_sem = (sem_t*) pevent->OSEventPtr;

    (void) sem_post(p_sem);

    return OK;
}

/*============================================================================*/
void OSSemPend(OS_EVENT *pevent, USHORT timeout, UBYTE *err)
{
    sem_t* p_sem = (sem_t*) pevent->OSEventPtr;

    (void) sem_wait(p_sem);
    *err = OS_NO_ERR;
}


/* ========================================================================= */
/*                         MOCK CONTROL FUNCTIONS                            */
/* ========================================================================= */


/* ========================================================================= */
/*                            LOCAL FUNCTIONS                                */
/* ========================================================================= */


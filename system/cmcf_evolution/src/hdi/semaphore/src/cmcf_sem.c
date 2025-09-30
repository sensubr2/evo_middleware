/*****************************************************************************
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
******************************************************************************
*
* Project Name     : MH Core
* Task/Module Name : Common Middleware Components Framework.
* File Name        : cmcf_sem.c
* Author           : SriLakshmiKanthi.S
* Originated       :
*
* Description      :
*
******************************************************************************/
#include "system_common.h"
#include "ucos.h"
#include "semaphore_hdi.h"

/* Initialize semaphore object SEM to VALUE.  If PSHARED then share it
   with other processes.  */
int sem_init (sem_t *__sem, int __pshared, unsigned int __value)
{
    (void)__pshared;

    *__sem = (sem_t)OSSemCreate(__value);
    return (SYSTEM_STATUS_OK);
}

/* Free resources associated with semaphore object SEM.  */
int sem_destroy (sem_t *__sem)
{
    (void)__sem;

    return (SYSTEM_STATUS_OK);
}

/* Wait for SEM being posted.  */
int sem_wait (sem_t *__sem)
{
    uint8_t err;
    OSSemPend((OS_EVENT *)*__sem, 0, &err);
    return ((int)err);
}

/* Post SEM.  */
int sem_post (sem_t *__sem)
{
    OSSemPost((OS_EVENT *)*__sem);
    return (SYSTEM_STATUS_OK);
}


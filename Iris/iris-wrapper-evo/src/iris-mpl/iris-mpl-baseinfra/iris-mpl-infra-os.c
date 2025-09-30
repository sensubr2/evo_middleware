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
*  Project Name        : IRIS-MPL
*  Task/Module Name    : IRIS-MPL-INFRA-OS
*  File Name           : iris-mpl-infra-os.c
*  Author              : Pravin Chenthilkumar
*  Originated          :
*
*  Description         : Implementation of IRIS-MPL-INFRA-OS MPL layer.
*
******************************************************************************/

/* ========================================================================= */
/*                                INCLUDE FILES                              */
/* ========================================================================= */
/* standard C library and POSIX includes */
#include <pthread.h>

#include "iris-mpl-os.h"

/* ========================================================================= */
/*                         IRIS-SDK MPL API FUNCTIONS                        */
/* ========================================================================= */

/*============================================================================*/
IRIS_MPL_STATUS IRIS_MPL_OS_GetPThreadSchedParams(
                                _in_  E_IRIS_MPL_OS_THREAD_PRIORITY iris_os_prio,
                                _out_ int* p_pthread_sched_policy,
                                _out_ int* p_pthread_priority)
{
    IRIS_MPL_STATUS status = IRIS_MPL_STATUS_OK;

    switch (iris_os_prio)
    {
        case E_IRIS_MPL_OS_THREAD_PRIORITY_MIN:
            /* using 5 as this is the priority used for ASDM thread on platforms
             * where SCD acquisition causes EPG performance issues */
            *p_pthread_priority = 5;
            *p_pthread_sched_policy = SCHED_RR;
            break;

        case E_IRIS_MPL_OS_THREAD_PRIORITY_NORMAL:
            /* using reasonably low 48 (in EVOLUTION) so that IRIS threads have
             * very less chance of impacting other EVOLUTION threads */
            *p_pthread_priority = 48;
            *p_pthread_sched_policy = SCHED_RR;
            break;

        case E_IRIS_MPL_OS_THREAD_PRIORITY_MAX:
            /* using 94 which is the same priority used for DAI-PLAYER threads */
            *p_pthread_priority = 94;
            *p_pthread_sched_policy = SCHED_RR;
            break;

        default:
            status = IRIS_MPL_STATUS_INVALID_PARAM;
            break;
    }

    return status;
}


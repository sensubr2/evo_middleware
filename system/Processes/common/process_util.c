/*****************************************************************************
*  Copyright (c) 2001  : NDS Ltd
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        : IB 
*  Task/Module Name    :
*  File Name           :  process_util.c
*  Author              :  arun aradhya
*  Originated          :
*
*  Description         : Common Process utils
*
*                      :
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.0  $$Author:     $$Date:   Oct 13 2016 16:26:10  $
*
******************************************************************************/

/*****************************************************************************
 Includes
 ****************************************************************************/
#include <stdint.h>
#include <unistd.h>
#include <sched.h>
#include "type.h"

/*****************************************************************************
 Defines
 ****************************************************************************/
#define NUM_OF_CPU_CORES 2

/*****************************************************************************
 Local Function prototype
 ****************************************************************************/
void StartUp_SetCpuAffinity(void);

/*******************************************************************************
 *  Function Name : StartUp_SetCpuAffinity
 *  Description   : Set the CPU affinity to process.
 *  Parameters    : no
 *  Changes       :
 *  Returns       : void
 *
 ******************************************************************************/
void StartUp_SetCpuAffinity()
{
#ifdef SMP_AFFINITY_MODEL_SUPPORTED
    uint32_t  cpu_count=0;
    uint32_t  num_cpus = 0;
    cpu_set_t set;

    /* fetch number of cpu core from system*/
    num_cpus = sysconf(_SC_NPROCESSORS_ONLN);
    if (num_cpus == 0)
    {
        /* if sysconf fails, set NUM_OF_CPU_CORES as 2 */
        num_cpus = NUM_OF_CPU_CORES;
    }

    CPU_ZERO(&set);
    for (cpu_count=0; cpu_count< num_cpus; cpu_count++)
    {
        CPU_SET(cpu_count, &set);
    }
    sched_setaffinity(0, sizeof(set), &set);
#endif
    return;
}



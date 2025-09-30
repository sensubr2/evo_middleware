/*****************************************************************************
*  Copyright (c) 2019  : SYNAMEDIA
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in SYNAMEDIA Limited without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Task/Module Name    :  cmcf_evaluation
*  File Name           :  time probe.c
*  Author              :  Abiyuth George
*  Originated          :  26/40/2020
*
*  Description         :  This is responsible to provide time probe for all the requested functionalities
*                      :
******************************************************************************/

/******************************************************************************/
/*** I N C L U D E S **********************************************************/
/******************************************************************************/
#include "type.h"
#include "time_probe.h"

/******************************************************************************/
/*** MACROS********************************************************************/
/******************************************************************************/
#define TIME_PROBE_MEMORY_TETS_WAIT_TIMEOUT 3/*secs*/
#define TIME_PROBE_ONE_MB (1024*1024)

/******************************************************************************/
/*** GLOBAL VARIABLES**********************************************************/
/******************************************************************************/
TIME_PROBE g_time_probe_data[TIME_PROBE_MAX] = {0};

/*===========================================================================*/
/**
 * \brief TIME_PROBE_Memory_Test
 *
 * \param[in] uint32_t. no_of_MB_to_be_allocate - Number of MB to be allocate
 *
 * \return None
 *
 */
/*===========================================================================*/
void TIME_PROBE_Memory_Test(uint32_t no_of_MB_to_be_allocate)
{
    uint32_t *p = NULL;
    uint32_t i=0;
    TIME_PROBE_FFLUSH
    printf("Number of MB to be allocate MB:%d\n",no_of_MB_to_be_allocate);
    TIME_PROBE_FFLUSH

    for(i=0;i< no_of_MB_to_be_allocate;i++)
    {
        p = malloc(TIME_PROBE_ONE_MB);
        if(p != NULL)
        {
            memset(p,0,TIME_PROBE_ONE_MB);
            TIME_PROBE_FFLUSH
            printf("Memory allocated Iteration: %d\n",i+1);
            TIME_PROBE_FFLUSH
        }
        else
        {
            TIME_PROBE_FFLUSH
            printf("Memory allocation failed\n");
            TIME_PROBE_FFLUSH
            break;
        }
        sleep(TIME_PROBE_MEMORY_TETS_WAIT_TIMEOUT);
    }
    return 0;
}
/*===========================================================================*/
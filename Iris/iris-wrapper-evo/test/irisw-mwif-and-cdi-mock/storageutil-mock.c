/*****************************************************************************
*  Copyright (c) 2021  : SYNAMEDIA
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in SYNAMEDIA Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        : dai-sdk
*  Task/Module Name    : dai-sdk-mpl-evolution/test
*  File Name           : dai-mw-storageutil-mock.c
*  Author              :
*  Originated          :
*  Description         : EVO MW Persistance Storage releated Mock interface.
*
******************************************************************************/

/* ======================================================================== */
/*                            INCLUDES                                      */
/* ======================================================================== */

#ifdef FEATURE_EPGE_NVRAM_TLV_FORMAT
/* General Includes */
#include "type.h"
#include "device.h"
#include "xtvtypes.h"

/* XTV Includes */
#include "x37_ctlg.h"

/* API Includes */
#include "apitype.h"
#include "apisvm.h"
#include "api_ffs.h"

/* Storage Includes */
#include "nvcfg.h"
#include "memcfg.h"
#include "psclite_nvram.h"
#include "storage_api.h"
#include "storageutil-mock.h"

/* ========================================================================= */
/*                            TYPEDEFS AND MACROS                            */
/* ========================================================================= */

/* ========================================================================= */
/*                       GLOBAL AND STATIC VARIABLES                         */
/* ========================================================================= */

/*@brief dai info structure*/
static NVRAM_DAI_INFO f_dai_test_mock_dai_info = {0};
static int f_is_ps_test_running = 0;

/* ========================================================================= */
/*                       LOCAL FUNCTIONS PROTOTYPES                          */
/* ========================================================================= */

/* ========================================================================= */
/*                      GLOBAL INTERFACE FUNCTIONS                           */
/* ========================================================================= */

/******************************************************************************
 *  Function Name : STORAGE_API_PutDAIInfo
 *****************************************************************************/
STATUS STORAGE_API_PutDAIInfo(_in_ NVRAM_DAI_INFO* dai_info)
{
    STATUS status = ERROR;

    if(dai_info != NULL)
    {
        /*Clone the received dai info structure data*/
        f_dai_test_mock_dai_info = *dai_info;
        status = OK;
    }
    else
    {
        status = ILLEGAL_PARAMETER;
    }

    return status;
}

/******************************************************************************
 *  Function Name : STORAGE_API_GetDAIInfo
 *****************************************************************************/
STATUS STORAGE_API_GetDAIInfo(_out_ NVRAM_DAI_INFO* dai_info)
{
    STATUS status = ERROR;

    if (0 == f_is_ps_test_running)
    {
        /* Consider as IRIS enabled all time */
        f_dai_test_mock_dai_info.last_daily_cap_timeout_time = 100;
    }

    if(dai_info == NULL)
    {
        status = ILLEGAL_PARAMETER;
    }
    else
    {
        /*Assign the stored Dai info structure*/
        *dai_info = f_dai_test_mock_dai_info;
        status = OK;
    }

    return status;
}

#endif /*FEATURE_EPGE_NVRAM_TLV_FORMAT*/

/******************************************************************************
 *  Function Name : STORAGE_API_GetDAIInfo
 *****************************************************************************/
void STORAGE_UTIL_MOCK_PersistentStorageTestRunning (int is_ps_running)
{
    f_is_ps_test_running = is_ps_running;
}


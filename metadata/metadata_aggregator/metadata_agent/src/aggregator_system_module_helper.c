/*
   Copyright (c) NDS Limited Now part of Cisco: 2013

   P R O P R I E T A R Y & C O N F I D E N T I A L

   The copyright of this code and related documentation together with
   any other associated intellectual property rights are vested in
   NDS Limited and may not be used except in accordance with the terms
   of the licence that you have entered into with NDS Limited.
   Use of this material without an express licence from NDS Limited
   shall be an infringement of copyright and any other intellectual
   property rights that may be incorporated with this material.
 */

/*lint -e19 -e612 -e49 -e601 -e10 -e652 -e129 -e101 -e132 -e830 -e72 -e760 -e726*/

#include "aggregator_system_module_helper.h"
#include "aggregator_debug.h"

/*lint +e19 +e612 +e49 +e601 +e10 +e652 +e129 +e101 +e132 +e830 +e72 +e760 +e726*/

MAG_STATUS Mag_InitSystemModules(void)
{
    MAG_STATUS ret_status = MAG_STATUS_ERR;
    SYSTEM_STATUS sys_status;
    MAG_STATUS mag_ret_status;
    MEMORY_HELPER_CONFIGURATION memory_helper_config;

    MAG_DECLARE_FN();

    do
    {
        sys_status = MEMMAN_API_Init();
        if(MEMMAN_API_STATUS_OK != sys_status)
        {
            break;
        }

        mag_ret_status = GetMemoryConfigurationFromConfigFile(&memory_helper_config);

        if(mag_ret_status != MAG_STATUS_OK)
        {
            MEMMAN_API_Term();
            break;
        }

        mag_ret_status = InitAggregatorMemoryHelper(&memory_helper_config);

        if(mag_ret_status != MAG_STATUS_OK)
        {
            MEMMAN_API_Term();
            break;
        }

        mag_ret_status = initAggregatorContextHelper();

        if(mag_ret_status != MAG_STATUS_OK)
        {
            DeInitAggregatorMemoryHelper();
            MEMMAN_API_Term();
            break;
        }

        sys_status = SYSTEMUTIL_DLIST_Init();
        if(SYSTEMUTIL_STATUS_OK != sys_status)
        {
            termAggregatorContextHelper();
            DeInitAggregatorMemoryHelper();
            MEMMAN_API_Term();
            break;
        }

        /*Intialise systemstring*/
        sys_status = SYSTEMSTRING_Init();
        if(SYSTEMSTRING_STATUS_OK != sys_status)
        {
           SYSTEMUTIL_DLIST_Term();
           termAggregatorContextHelper();
           DeInitAggregatorMemoryHelper();
           MEMMAN_API_Term();
           break;
        }

        ret_status = MAG_STATUS_OK;

    } while (0);

    MAG_FN_EXIT(ret_status);
    return ret_status;
}


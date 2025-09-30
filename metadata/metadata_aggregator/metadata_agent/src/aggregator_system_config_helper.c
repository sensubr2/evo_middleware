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
#include <string.h>
#include "aggregator_system_config_helper.h"

/*
TODO :- read this configurations from a file instead of hardcoding
*/
MAG_STATUS GetMemoryConfigurationFromConfigFile(MEMORY_HELPER_CONFIGURATION *memory_helper_config)
{
    MAG_STATUS ret_status = MAG_STATUS_OK;
    strcpy((char *)memory_helper_config->pool_name,"Aggregator_pool");
    memory_helper_config->pool_size = 200*1024; /* 200 KB of memory for aggregator*/

    return ret_status;
}


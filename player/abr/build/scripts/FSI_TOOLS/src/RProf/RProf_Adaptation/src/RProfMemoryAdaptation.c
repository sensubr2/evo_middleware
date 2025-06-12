/*
 * Copyright (c) NDS Technologies All rights Reserved.
 *
 * All Rights Reserved. No part of this software and its documentation may
 * be used, copied, modified, distributed or transmitted, in any form or
 * by any means, without the prior written permission of NDS Technologies.
 *
 *     @author Cedric Souchon
 *
 *     @date 27/04/2012
 */

#include "RProf.h"

#ifdef RPROF_CONFIG_ENABLE

#include "RProfMemoryAdaptation.h"
#include "RProfTypes.h"
#include "RProfTools.h"

#include "user_agent_local.h"

#define FIELDS_NB   9
#define SUBKEYS_NB  2

static rprof_memory_field_t MemFields[FIELDS_NB] = {
    { RPROF_MEM_PROCESS_ID,         RPROF_CSTRING_TYPE, RPROF_MEM_PROCESS_NAME        },
    { RPROF_MEM_POOL_ID,            RPROF_CSTRING_TYPE, RPROF_MEM_POOL_NAME           },
    { RPROF_MEM_STATUS_ID,          RPROF_INT_TYPE,     RPROF_MEM_STATUS_NAME         },
    { RPROF_MEM_SIZE_ID,            RPROF_INT_TYPE,     RPROF_MEM_SIZE_NAME           },
    { RPROF_MEM_USED_ID,            RPROF_INT_TYPE,     RPROF_MEM_USED_NAME           },
    { RPROF_MEM_PEAK_ID,            RPROF_INT_TYPE,     RPROF_MEM_PEAK_NAME           },
    { RPROF_MEM_HIGH_WATERMARK_ID,  RPROF_INT_TYPE,     RPROF_MEM_HIGH_WATERMARK_NAME },
    { RPROF_MEM_FREE_FRAGMENTS_ID,  RPROF_INT_TYPE,     RPROF_MEM_FREE_FRAGMENTS_NAME },
    { RPROF_MEM_BIGGEST_BLOCK_ID,   RPROF_INT_TYPE,     RPROF_MEM_BIGGEST_BLOCK_NAME  }
};

static int MemKey[SUBKEYS_NB] = {
        RPROF_MEM_PROCESS_ID,
        RPROF_MEM_POOL_ID
    };

struct UACallbackData
{
    RProfMemoryCBK rprofCallback;
    void *context;
};


static void UACallback( FSI_UA_CMD_Priv_PoolsUsageClientAnswer *clientAnswer, void *data )
{
    struct UACallbackData *uaData = (struct UACallbackData *)data;

    if ( uaData->rprofCallback )
    {
        if ( clientAnswer )
        {
            void *rprofData[FIELDS_NB];
            void **rprofDataPtr = rprofData;
            int poolUsedMem = clientAnswer->size - clientAnswer->free;

            *(rprofDataPtr++) = clientAnswer->processName;
            *(rprofDataPtr++) = clientAnswer->poolName;
            *(rprofDataPtr++) = &(clientAnswer->status);
            *(rprofDataPtr++) = &(clientAnswer->size);
            *(rprofDataPtr++) = &poolUsedMem;
            *(rprofDataPtr++) = &(clientAnswer->peak);
            *(rprofDataPtr++) = &(clientAnswer->highWatermark);
            *(rprofDataPtr++) = &(clientAnswer->fragments);
            *(rprofDataPtr++) = &(clientAnswer->biggestBlock);

            (uaData->rprofCallback)( rprofData, uaData->context );
        }
        else
        {
            RPROF_PRINT_DEBUG( "RProfMemoryAdaptation: Calling RProf callback for end of stats.\n" );
            (uaData->rprofCallback)( NULL, uaData->context );
        }
    }
}


rprof_status getAdaptationMemory( RProfMemoryCBK cbk, void *context )
{
    struct UACallbackData cbData = { cbk, context };
    FSI_UA_CommandContext uaCommand;

    // Fill the User Agent command structure.
    uaCommand.command = FSI_UA_CMD_POOLS_USAGE;
    uaCommand.output  = FSI_UA_CMD_OUTPUT_RPROF;
    uaCommand.index   = 0;
    uaCommand.status  = FSI_TEST_OK;
    uaCommand.cmdData = NULL;

    uaCommand.outputParams.rprof.ctxt     = &cbData;
    uaCommand.outputParams.rprof.callback = UACallback;

    RPROF_PRINT_DEBUG( "RProfMemoryAdaptation: Sending User Agent Memory Usage command...\n" );
    FSI_UA_ServerProcessCommand( &uaCommand );
    RPROF_PRINT_DEBUG( "RProfMemoryAdaptation: Return from User Agent Memory Usage command.\n" );

    return RPROF_STATUS_OK;
}

rprof_memory_field_t * getAdaptationMemoryFields( int *nbFields )
{
    *nbFields = FIELDS_NB;
    return MemFields;
}

int * getAdaptationMemoryKey( int *nbSubkeys )
{
    *nbSubkeys = SUBKEYS_NB;
    return MemKey;
}


#endif

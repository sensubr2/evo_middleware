#include <string.h>
#include "pan_params.h"

#define MAKE_PARAM(name, args...) {(name), #name},

static struct MW_DS_PARAM_DATA gen_params[] = {
 
    CREATE_PAN_PARAMS
};

#undef MAKE_PARAM


struct MW_DS_PARAM_DATA_TABLE mwDsParamDataTable = {
    .rows = gen_params,
    .numRows = sizeof(gen_params)/sizeof(gen_params[0])
};

struct SAMPLER_DATA_TABLE samplerDataTable = {
    .rows = gen_samplers,
    .numRows = sizeof(gen_samplers)/sizeof(gen_samplers[0])
};

/****************************************************************************
function that gets sampler id and returns sampler name
******************************************************************************/
const char* MW_GetSamplerName(PANDB_Sampler samplerId)
{
    int i;
    PANOS_DECLARE_FUNCTION("MW_GetSamplerName");

    for (i = 0U ; i < samplerDataTable.numRows ; i++)
    {
        if (samplerId == samplerDataTable.rows[i].sampler)
        {
            return samplerDataTable.rows[i].name;
        }
    }

    PANOS_LOG_ERROR("Invalid SAMPLER id %u",samplerId);
    return NULL;
}



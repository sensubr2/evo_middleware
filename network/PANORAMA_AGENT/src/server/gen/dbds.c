/*
   Copyright (c) NDS Limited 2013

   P R O P R I E T A R Y & C O N F I D E N T I A L

   The copyright of this code and related documentation together with
   any other associated intellectual property rights are vested in
   NDS Limited and may not be used except in accordance with the terms
   of the licence that you have entered into with NDS Limited.
   Use of this material without an express licence from NDS Limited
   shall be an infringement of copyright and any other intellectual
   property rights that may be incorporated with this material.
   */
/*
	pan_db based data source
*/

#include "pan_common.h"
#include "dcf.h"
#include "dbds.h"

#include "pan_params.h"
#include "libpan.h"
#include "pan_db.h"

#include "pan_mt.h"
#include "pan_conf.h"
#include "pan_utils.h"

#define PAN_PARAM_ITSELF            0x3FU
#define IS_ATTRIBUTE_PARAM(param)   (!(param & 0xFFF00))

/************************************************************************/
/* DB data source														*/
/************************************************************************/

static PAN_STAT DBDS_GetParamVal(PAN_DataSource self, PAN_PARAM param, const PAN_PARAM_IVECTOR_t iVec, PAN_PARAM_VAL *val);
static PAN_STAT DBDS_SetParamVal(PAN_DataSource self, PAN_PARAM param, const PAN_PARAM_IVECTOR_t iVec, const PAN_PARAM_VAL* pParamVal);
static PAN_STAT DBDS_getNextParamIndex(PAN_DataSource self, PAN_PARAM param, const PAN_PARAM_IVECTOR_t iVec, uint32_t dimension, uint32_t *pIndex);
static PAN_STAT DBDS_enableValChangeNotification(PAN_DataSource self, PAN_PARAM param, const PAN_PARAM_IVECTOR_t iVec);
static void DBDS_disableValChangeNotification(PAN_DataSource self, PAN_PARAM param, const PAN_PARAM_IVECTOR_t iVec);

struct PAN_DataSource_Tag dbDs = {
	.getParamVal=DBDS_GetParamVal,
	.setParamVal=DBDS_SetParamVal,
	.getNextIndex=DBDS_getNextParamIndex,
	.enableValChangeNotification=DBDS_enableValChangeNotification,
	.disableValChangeNotification=DBDS_disableValChangeNotification
};

/************************************************************************/
/* Helper functions														*/
/************************************************************************/

static uint32_t getLogIndex(PAN_PARAM param, const PAN_PARAM_IVECTOR_t from, PAN_PARAM_IVECTOR_t nogLogIndexes);
static PANDB_SamplerAttrib getSettableAttribFromParam(PAN_PARAM param);
static bool isHDDDim0(PAN_PARAM param,PANDB_Sampler samplerId, uint32_t dim);

/************************************************************************/
/* Implementation														*/
/************************************************************************/

SYSTEM_STATUS DBDS_Init(void)
{
	SYSTEM_STATUS stat = PAN_STATUS_OK;
	PANOS_DECLARE_FUNCTION("DBDS_Init");
	return stat;

}

void DBDS_Term(void)
{
	PANOS_DECLARE_FUNCTION("DBDS_Term");
}

static PAN_STAT DBDS_GetParamVal(PAN_DataSource self, PAN_PARAM param, const PAN_PARAM_IVECTOR_t iVec, PAN_PARAM_VAL *val)
{
	SYSTEM_STATUS stat = PAN_STATUS_OK;
	PANDB_Sampler sampler = PARAM_2_DS_ID(param);
	PAN_PARAM_IVECTOR_t iVec2 = PAN_PARAM_IVECTOR_INITIALIZER;
	uint32_t logIndex = getLogIndex(param, iVec, iVec2);
    PANDB_SamplerAttrib     attrib = param & PAN_PARAM_ITSELF;

	PANOS_DECLARE_FUNCTION("DBDS_GetParamVal");
    PANOS_LOG_FN_ENTRY();

    PANOS_LOG_PARAMS("param: 0x%08X logIndex: %d attrib: 0x%08X", param, logIndex, attrib);

	if (attrib == PANDB_ATTRIB_TimeStamp)
	{
		PAN_ABSTRACT_DATA aData;

		aData = PANDB_GetHistoryTimeStamp(sampler, logIndex);

		E_SET_WARN(PAN_DATATYPE_null != aData.dt ,stat,PAN_STATUS_FAILURE);

		*val=aData.ds;

        PANOS_LOG_INFO("sampler: %d param: 0x%08X value: %d", sampler, param, val->uint32);
	}
	else if(IS_ATTRIBUTE_PARAM(param)) /* for other attribs & counters */
	{
		val->uint32 = PANDB_GetSamplerAttrib(sampler, attrib);

        PANOS_LOG_INFO("sampler: %d param: 0x%08X value: %d", sampler, param, val->uint32);
	}
	else /* this is sampled param */
	{
		PAN_ABSTRACT_DATA aData;
        PAN_ABSTRACT_DATA aData_PDL_download;
        char * temp_string = NULL;
        char * avtpValue = NULL;

		aData = PANDB_GetHistoryData(sampler, logIndex, param, iVec);
        PANOS_LOG_INFO("sampler: %d param: 0x%08X aData.dt: %d", sampler, param, aData.dt);
		if (PAN_DATATYPE_string==aData.dt)
		{
			strncpy_safe(val->string.buf, aData.ds.string.buf, PAN_PARAM_MAX_STRLEN);
			PAN_UTIL_aData_free(&aData);
		}
		else if (PAN_PARAM_S_PDL_AVDI_DATA == param)
		{
			PANOS_LOG_ERROR("HACK TO BE RESOLVE :: 'PAN_PARAM_S_PDL_AVDI_DATA' parameter is hardcoded on special request from project.");
            
            aData_PDL_download = PANDB_GetHistoryData(sampler, logIndex, PAN_PARAM_S_PDL_DOWNLOAD_DATA, iVec);
            if ((PAN_DATATYPE_string==aData_PDL_download.dt) &&
                    (temp_string = strstr(aData_PDL_download.ds.string.buf, ",t=")) != NULL)
		    {
                temp_string+=3;
                avtpValue = strtok(temp_string, (const char *)",");
                if(avtpValue != NULL)
                {
                    snprintf(val->string.buf, PAN_PARAM_MAX_STRLEN, "avbr=0, uri=, mxtp=0, mntp=0, tgbr=0, avtp=%s", avtpValue);
                }
                else
                {
                    snprintf(val->string.buf, PAN_PARAM_MAX_STRLEN, "avbr=0, uri=, mxtp=0, mntp=0, tgbr=0, avtp=%s", temp_string);
                }
            }
            else
            {
    			strncpy_safe(
    				val->string.buf, 
    				"avbr=0, uri=, mxtp=0, mntp=0, tgbr=0, avtp=0", 
    				PAN_PARAM_MAX_STRLEN);
            }
		}
		else
		{
			E_SET_WARN(PAN_DATATYPE_null != aData.dt ,stat,PAN_STATUS_FAILURE);
			*val=aData.ds;

            PANOS_LOG_ERROR("ERROR sampler: %d param: 0x%08X", sampler, param);
		}
	}

E_EXIT:
    PANOS_LOG_FN_EXIT(stat);
	return stat;
}

static PAN_STAT DBDS_SetParamVal(PAN_DataSource self, PAN_PARAM param, const PAN_PARAM_IVECTOR_t iVec, const PAN_PARAM_VAL* pParamVal)
{
	SYSTEM_STATUS stat = PAN_STATUS_FAILURE;
	PANDB_Sampler sampler = PARAM_2_DS_ID(param);
	PANDB_SamplerAttrib attrib = getSettableAttribFromParam(param);

	PANOS_DECLARE_FUNCTION("DBDS_SetParamVal");
    PANOS_LOG_FN_ENTRY();

    PANOS_LOG_PARAMS("param: 0x%08X attrib: 0x%08X", param, attrib);

	E_CND(PANDB_ATTRIB_NULL!=attrib); /* can set only attribute! */

	PANDB_SetSamplerAttrib(sampler, attrib, pParamVal->uint32, true);

	stat = PAN_STATUS_OK;

E_EXIT:
    PANOS_LOG_FN_EXIT(stat);
	return stat;
}

static PAN_STAT DBDS_getNextParamIndex(PAN_DataSource self, PAN_PARAM param,
    const PAN_PARAM_IVECTOR_t iVec, uint32_t dimension, uint32_t *pIndex)
{
	uint32_t            minSampleID = 0;
    uint32_t            count = 0;
	SYSTEM_STATUS stat=PAN_STATUS_OK;
	PANDB_Sampler sampler = PARAM_2_DS_ID(param);
    PAN_PARAM_IVECTOR_t iVec2 = PAN_PARAM_IVECTOR_INITIALIZER;
	uint32_t            logIndex = getLogIndex(param, iVec, iVec2);

	PANOS_DECLARE_FUNCTION("DBDS_getNextParamIndex");
    PANOS_LOG_FN_ENTRY();

    PANOS_LOG_PARAMS("param: 0x%08X logIndex: %d *pIndex: %d dimension: %d",
        param, logIndex, *pIndex, dimension);

	/* Important note: we assume that the samples ID are continuous */
	PANDB_GetSampleIdRange(sampler, &minSampleID, &count);

	if(isHDDDim0(param,sampler,dimension))
	{
		if (*pIndex==0)
		{
			*pIndex = 1;
		}
		else
		{
			*pIndex = 0;
		}
	}
	else
	{
		if (*pIndex==0)
		{
			*pIndex = minSampleID;
		}
		else if ((*pIndex)>=count+minSampleID-1)
		{
			*pIndex = 0;
		}
		else
		{
			(*pIndex)=(*pIndex)+1;
		}
	}

    PANOS_LOG_INFO("param: 0x%08X logIndex: %d count: %d minSampleID: %d *pIndex: %d",
        param, logIndex, count, minSampleID, *pIndex);

    PANOS_LOG_FN_EXIT(stat);
	return stat;
}

static PAN_STAT DBDS_enableValChangeNotification(PAN_DataSource self, PAN_PARAM param, const PAN_PARAM_IVECTOR_t iVec)
{
	SYSTEM_STATUS stat = PAN_STATUS_OK;

	PANOS_DECLARE_FUNCTION("DBDS_enableValChangeNotification");
    PANOS_LOG_FN_ENTRY();

    PANOS_LOG_PARAMS("param: 0x%08X", param);

    PANOS_LOG_FN_EXIT(stat);
	return stat;
}

static void DBDS_disableValChangeNotification(PAN_DataSource self, PAN_PARAM param, const PAN_PARAM_IVECTOR_t iVec)
{
	PANOS_DECLARE_FUNCTION("DBDS_disableValChangeNotification");

    PANOS_LOG_FN_ENTRY();

    PANOS_LOG_PARAMS("param: 0x%08X", param);
}

static uint32_t getLogIndex(PAN_PARAM param, const PAN_PARAM_IVECTOR_t from, PAN_PARAM_IVECTOR_t nogLogIndexes)
{
	if(PARAM_2_DS_ID(param)==PAN_GROUP_SAMPLER_HDD)
	{
		return from[1];
	}
	return from[0];
}

static PANDB_SamplerAttrib getSettableAttribFromParam(PAN_PARAM param)
{
	PANDB_SamplerAttrib rv=PANDB_ATTRIB_NULL;

	PANOS_DECLARE_FUNCTION("getSettableAttribFromParam");
	if (param & PANDB_ReadWrite)
	{
		rv=(param & PAN_PARAM_ITSELF);
	}
	else
	{
		PANOS_LOG_ERROR("param %s is not a settable sampler attribute!", DCF_GetParamName(param));
	}

	return rv;
}

static bool isHDDDim0(PAN_PARAM param,PANDB_Sampler samplerId, uint32_t dim)
{
	return (PARAM_2_DS_ID(param)==PAN_GROUP_SAMPLER_HDD && dim==0) ? true : false;
}


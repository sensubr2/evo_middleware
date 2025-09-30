/*
  Copyright (c) NDS Limited 2011

  P R O P R I E T A R Y & C O N F I D E N T I A L

  The copyright of this code and related documentation together with
  any other associated intellectual property rights are vested in
  NDS Limited and may not be used except in accordance with the terms
  of the licence that you have entered into with NDS Limited.
  Use of this material without an express licence from NDS Limited
  shall be an infringement of copyright and any other intellectual
  property rights that may be incorporated with this material.
*/


#include "pan_common.h"
#include "pan_conf.h"
#include "pan_mt.h"
#include "pan_db.h"

#include "dcf.h"

#include <string.h>
#include <stdlib.h>
#include <unistd.h>

#include "dbengine_api.h"
#include "systemtime.h"

#define MAX_SQL_STMT_LEN 512U
#define aDATA_STR_LEN 256U
#define MAX_PULL_SAMPLERS 30U
static DBENGINE_API_DbContext* samplerDbContext;

static SYSTEM_STATUS PANDB_CreateSampleTables(void);
static int PANDB_Cb_GetOneIntVal(void *userdata, int nValues, char **values, char **columns);
static int PANDB_Cb_GetTwoIntVals(void *userdata, int nValues, char **values, char **columns);
static int PANDB_Cb_GetParamVal(void *userdata, int nValues, char **values, char **columns);
static int PANDB_Cb_IntegrityCheck(void *userdata, int nValues, char **values, char **columns);
static char* getIndexes(PAN_PARAM param, const PAN_PARAM_IVECTOR_t indexes, bool condition);
static void PANDB_DeleteExpiredVals(PANDB_Sampler sampler);
static char* PANDB_toDBString(const PAN_ABSTRACT_DATA* aData);
static void PANDB_fromDBString(PAN_ABSTRACT_DATA* aData, const char * str);
static const char * PANDB_GetAttribName(PANDB_SamplerAttrib attrib);
static void PANDB_RefreshSamplerInterval(PANDB_Sampler sampler, uint32_t interval);
static void PANDB_PopulateSampler(void * data);
static void PANDB_CacheInterval(void * data);
static void PANDB_FlushDBCache(void);
static unsigned int PANDB_GetSamplerIndex(PANDB_Sampler sampler);
static void PANDB_CallPopulateSampler(uint32_t idx);
static void SYSTEMTIME_DB_CB(SYSTEMTIME_TIMEDATE systemtime, uint32_t user_tag);
static const char * getSamplerName (PANDB_Sampler sampler);

static char sqlStmt[MAX_SQL_STMT_LEN + 1U];
static bool gotTime=false;
static bool inited=false;
static PANDB_SamplerNameGetter samplerNameGetter = NULL;
static PANOS_SEM_t sem_samp;

#define SAMPLER_CACHE_SIZE 4096 /* oyanai */
static struct {
	uint8_t buf[SAMPLER_CACHE_SIZE];
	size_t used;
} samplerCache;

#define SAMPLER_CACHE_INTERVAL (24 * 60 * 60 * 100) /* 10 times a day */
static PAN_MT_DELAYED_CALL_H cacheFlushHandle;

#define PARAM_CACHE_SIZE 30
typedef enum { IN_DB, NEED_DB, MEM_ONLY } PANDB_CACHESTATE;
static struct {
	PANDB_SampledParam sampledParam;
	PANDB_CACHESTATE cacheState;
} paramCache[PARAM_CACHE_SIZE];
static bool paramCacheNeedFlush;

typedef struct SamplerPollHandle_tag {
	PANDB_Sampler sampler;
	PANDB_Periodic_CB func;
	PAN_MT_DELAYED_CALL_H handle;
	uint32_t interval;
} SamplerPollHandle;

static SamplerPollHandle pullSamplerHandles[MAX_PULL_SAMPLERS];


static int init_count;
/*
 * Init
 */
SYSTEM_STATUS PANDB_Init(void)
{
	SYSTEM_STATUS stat = PAN_STAT_OK;
	char dbFile[256];
    char * dbFile_without_fsid = NULL;
	int i;
	DBENGINE_API_Stmt *pStmt;

	PANOS_DECLARE_FUNCTION("PANDB_Init");
	PANOS_LOG_FN_ENTRY();

	if (init_count++ != 0)
	{
		PANOS_LOG_INFO("Not first Init (%d)", init_count);
		goto E_EXIT;
	}

	PANOS_LOG_INFO("First call to Init");

	/* init DB Engine */
	stat = DBENGINE_API_Init();
	E(stat);

	/* open sampler DB */
	snprintf(dbFile, sizeof(dbFile), "%s/pan.db",
		 PAN_CONF_ATTR_Get(PANMW_ATTR_CODE_S_FILES__SAMPLER_STORAGE_DIR)->ds.string.buf);
	stat = DBENGINE_API_Open(dbFile, &samplerDbContext);
	E(stat);

    PANOS_LOG_INFO("PAN DB path: %s opened status: 0x%08X\n", dbFile, stat);

    PANOS_SEM_Create(&sem_samp, PAN_UTIL_GetSemName(), 1U);

    stat = DBENGINE_API_Exec(samplerDbContext, "PRAGMA INTEGRITY_CHECK=0", PANDB_Cb_IntegrityCheck, NULL, NULL);
    if (!SYSTEM_STATUS_IS_OK(stat))
    {
        PANOS_LOG_INFO("Error : Panorama database  corruption\n");
        (void)DBENGINE_API_Close(samplerDbContext);

        dbFile_without_fsid = strstr(dbFile , "://") + strlen("://");
        PANOS_LOG_INFO("Error: Removing corrupted PAN-DB %s \n",dbFile_without_fsid);
        unlink(dbFile_without_fsid);

        PANOS_LOG_INFO("Recreating the PAN-DB\n");
        stat = DBENGINE_API_Open(dbFile, &samplerDbContext);
        E(stat);
    }

    stat = DBENGINE_API_Exec(samplerDbContext, "PRAGMA journal_mode=OFF ; PRAGMA synchronous=OFF", NULL, NULL, NULL);
	E(stat);

	/* create sampler DB tables */
	stat = PANDB_CreateSampleTables();
	E(stat);


	memset(paramCache, 0, sizeof(paramCache));
	memset(&samplerCache, 0, sizeof(samplerCache));

	paramCacheNeedFlush = false;

	DBENGINE_API_Prepare(samplerDbContext, "SELECT PARAM_TYPE, VALUE, PARAM "
					 					   "FROM PARAM_CACHE ", -1, &pStmt, NULL);
	i = 0;
	while ((DBENGINE_API_STATUS_DONE!=DBENGINE_API_Step(pStmt)) && (i < sizeof(paramCache)/sizeof(paramCache[0])))
	{
		int paramType;
		char *val;
		char *param;
		DBENGINE_API_ColumnInt(pStmt, 0, &paramType);
		DBENGINE_API_ColumnText(pStmt, 1, &val);
		DBENGINE_API_ColumnText(pStmt, 2, &param);
		paramCache[i].cacheState = IN_DB;
		paramCache[i].sampledParam.val.dt = paramType;
		getPanParamFromDCFTable(param, &(paramCache[i].sampledParam.param));
		PANDB_fromDBString(&(paramCache[i].sampledParam.val), val);
                (void)DBENGINE_API_Free(val);
                val=NULL;
                (void)DBENGINE_API_Free(param);
                param=NULL;
		PANOS_LOG_INFO("CACHE %s = %s", param, val);
		i++;
	}

    PANOS_LOG_ASSERT(i < sizeof(paramCache)/sizeof(paramCache[0]));
	DBENGINE_API_Finalize(pStmt);

	PAN_MT_DelayedCallByRef(PANDB_CacheInterval, NULL, SAMPLER_CACHE_INTERVAL, &cacheFlushHandle);

	inited = true; /* needed for gotTime */
	stat = SYSTEMTIME_Init();
    E(stat);

	stat = SYSTEMTIME_RegisterTimeListener(SYSTEMTIME_DB_CB, 0U);
    E(stat);

E_EXIT:
	return IS_OK(stat) ? PAN_STATUS_OK : PAN_STATUS_FAILURE;
}

/*
 * Term
 */
void PANDB_Term(void)
{
	SYSTEM_STATUS   stat;
	unsigned int i, j;

	PANOS_DECLARE_FUNCTION("PANDB_Term");
	PANOS_LOG_FN_ENTRY();

	if (init_count==0)
	{
		PANOS_LOG_ERROR("Term called more times than Init");
		return;
	}
	init_count--;
	if (init_count!=0)
	{
		PANOS_LOG_INFO("Decrement init count to %d", init_count);
		return;
	}
	PANOS_LOG_INFO("Time to actually term");

	for(j=0; j<PARAM_CACHE_SIZE; j++)
	{
		if (paramCache[j].sampledParam.param != PAN_PARAM_NULL)
		{
			PAN_UTIL_aData_free(&(paramCache[j].sampledParam.val));
		}
	}

	PANDB_CacheInterval(NULL);
	PANOS_SEM_Destroy(&sem_samp);
	PAN_MT_DelayedCallCancel(cacheFlushHandle);
	cacheFlushHandle=PAN_MT_DELAYED_CALL_NULL;

	inited = false;
	gotTime = false;
	(void) SYSTEMTIME_UnregisterTimeListener(SYSTEMTIME_DB_CB);
	(void) SYSTEMTIME_Term();

	for (i = 0U; i<MAX_PULL_SAMPLERS; i++)
	{
		pullSamplerHandles[i].sampler=0U;
		if (PAN_MT_DELAYED_CALL_NULL!=pullSamplerHandles[i].handle)
		{
			PAN_MT_DelayedCallCancel(pullSamplerHandles[i].handle);
			pullSamplerHandles[i].handle=PAN_MT_DELAYED_CALL_NULL;
		}
	}
	/* close DB */
	stat = DBENGINE_API_Close(samplerDbContext);
	samplerDbContext = NULL;

	/* term DB Engine */
	stat = DBENGINE_API_Terminate();
}

void PANMW_M2P_CacheParam(const PANDB_SampledParam *data, bool persistentCache)
{
	PANOS_DECLARE_FUNCTION("PANMW_M2P_CacheParam");
	uint32_t i=0;
	PANOS_LOG_FN_ENTRY();

	PANOS_SEM_Wait(&sem_samp);
	PANOS_LOG_ASSERT(data->val.dt == DCF_GetParamType(data->param, true));
	E_CND(g_init_flag);
	while (i<PARAM_CACHE_SIZE)
	{
            if ((paramCache[i].sampledParam.param == data->param) ||
                (paramCache[i].sampledParam.param == PAN_PARAM_NULL))
            {
                break;
            }
            i++;
	}
 	E_CND(i<PARAM_CACHE_SIZE);
        if (paramCache[i].sampledParam.param != PAN_PARAM_NULL)
        {
            	PAN_UTIL_aData_free(&paramCache[i].sampledParam.val);
        }
	paramCache[i].sampledParam.param=data->param;
	if (!persistentCache)
	{
		paramCache[i].cacheState = MEM_ONLY;
	}
	else if (PAN_UTIL_aData_cmp(&paramCache[i].sampledParam.val, &(data->val)) && persistentCache)
	{
		paramCache[i].cacheState = NEED_DB;
		paramCacheNeedFlush = true;
	}
	else
	{
            PANOS_LOG_INFO("Cache param %s - equal values, no need to store", DCF_GetParamName(data->param));
	}
	PAN_UTIL_aData_cpy(&paramCache[i].sampledParam.val, &(data->val));
	PAN_NotifyValChanged(data->param, data->indexes, &data->val);
E_EXIT:
	PANOS_SEM_Post(&sem_samp);
	return;
}

/*
 * Create 1 sample on the given sampler, with the given history values
 */
SYSTEM_STATUS PANDB_PutHistoryData(PANDB_Sampler sampler, time_t cur_time, PANDB_SampledParam* data, uint32_t n_items)
{
	uint32_t            i;
	const char *        samplerName;
	SYSTEM_STATUS       stat = PAN_STATUS_OK;
	DBENGINE_API_Stmt * pStmt;
	uint32_t            attribTimeDepth, attribMaxItems;

	PANOS_DECLARE_FUNCTION("PANDB_PutData");
	PANOS_LOG_FN_ENTRY();

	attribTimeDepth = PANDB_GetSamplerAttrib(sampler, PANDB_ATTRIB_TimeDepth);
	attribMaxItems = PANDB_GetSamplerAttrib(sampler, PANDB_ATTRIB_MaxItems);
    PANOS_LOG_INFO("Inside PutHistoryData: timedepth = %d, maxItems = %d n_items = %d",
        attribTimeDepth, attribMaxItems, n_items);

	if (attribTimeDepth != 0U && attribMaxItems != 0U)
	{
		uint32_t    idx;

		samplerName = getSamplerName(sampler);
		idx = PANDB_GetSamplerAttrib(sampler, PANDB_ATTRIB_NextIndex);

		snprintf(sqlStmt, MAX_SQL_STMT_LEN,  "INSERT INTO SAMPLES (SAMPLER,ID,TIMESTAMP) "
		    "VALUES (\"%s\",%u,%lu);",
		    samplerName, idx, (unsigned long int)cur_time);
		PANOS_LOG_INFO("sqlStmt = %s", sqlStmt);

		stat = DBENGINE_API_Exec(samplerDbContext, sqlStmt, NULL, NULL, NULL);
		E(stat);

        /* Sampler inserted, now update next and last indexes */
		PANDB_SetSamplerAttrib(sampler, PANDB_ATTRIB_NextIndex, idx + 1, true);
        PANDB_SetSamplerAttrib(sampler, PANDB_ATTRIB_LastIndex, idx, true);

		for (i = 0; i < n_items; i++)
		{
			const char * dbString = PANDB_toDBString(&(data[i].val));

			snprintf(sqlStmt, MAX_SQL_STMT_LEN, "INSERT INTO HISTORY_DATA (SAMPLEID, PARAM, PARAM_TYPE, PARAM_INDEX, VALUE) "
			    "VALUES ((SELECT MAX (ROWID) FROM SAMPLES), \"%s\", %d, %s, ?);",
				DCF_GetParamName(data[i].param), data[i].val.dt, getIndexes(data[i].param, data[i].indexes, false));

            PANOS_LOG_INFO("sqlStmt = %s, ? = %s", sqlStmt, dbString);

			stat = DBENGINE_API_Prepare(samplerDbContext, sqlStmt, -1, &pStmt, NULL);
			stat |= DBENGINE_API_BindText(pStmt, 1, dbString, strlen(dbString));
			stat |= DBENGINE_API_Step(pStmt);
			stat |= DBENGINE_API_Finalize(pStmt);
			E(stat);
		}
		PANDB_DeleteExpiredVals(sampler);
	}
	else
	{
		PANOS_LOG_WARN("Didn't put history data - sampler=%d, n_items=%d, attTimeDepth=%d, attMaxItems=%d gotTime=%s"
			,sampler, n_items, attribTimeDepth, attribMaxItems, (gotTime)?"True":"False");
	}

E_EXIT:
	return stat;
}


static void PANDB_DeleteExpiredVals(PANDB_Sampler sampler)
{
	PANOS_DECLARE_FUNCTION("PANDB_DeleteExpiredVals");
	PANOS_LOG_FN_ENTRY();

	if (gotTime)
	{
		snprintf(sqlStmt, MAX_SQL_STMT_LEN, "DELETE FROM SAMPLES "
					 "WHERE SAMPLER=\"%s\" "
					 "AND (TIMESTAMP<%u OR ID<=(SELECT MAX(ID) FROM SAMPLES WHERE SAMPLER=\"%s\")-%u OR ID<=%u)",
					 getSamplerName(sampler),
					 (uint32_t)PANOS_TIME_GetTime()-PANDB_GetSamplerAttrib(sampler, PANDB_ATTRIB_TimeDepth), getSamplerName(sampler),
					 PANDB_GetSamplerAttrib(sampler, PANDB_ATTRIB_MaxItems),
					 PANDB_GetSamplerAttrib(sampler, PANDB_ATTRIB_LastRead));
		PANOS_LOG_INFO("sqlStmt = %s", sqlStmt);
		DBENGINE_API_Exec(samplerDbContext, sqlStmt, NULL, NULL, NULL);
	}
}

/*
 * Obtain the range of sample indexes on the sampler
 */
void PANDB_GetSampleIdRange(PANDB_Sampler sampler, uint32_t* minSampleID, uint32_t* count)
{
	int res[2];
        SYSTEM_STATUS stat = PAN_STATUS_OK;
	PANOS_DECLARE_FUNCTION("PANDB_GetSampleIdRange");

	PANDB_CacheInterval(NULL);

	if (gotTime)
	{
		const char * samplerName=getSamplerName(sampler);
		snprintf(sqlStmt, MAX_SQL_STMT_LEN, "SELECT coalesce(MIN(ID),0), coalesce(COUNT(ID),0) "
				"FROM SAMPLES "
				"WHERE SAMPLER=\"%s\" AND (TIMESTAMP>%u AND ID>(SELECT MAX(ID) FROM SAMPLES WHERE SAMPLER=\"%s\")-%u AND ID>%u)",
				samplerName, (uint32_t)PANOS_TIME_GetTime()-PANDB_GetSamplerAttrib(sampler, PANDB_ATTRIB_TimeDepth), samplerName,
					 PANDB_GetSamplerAttrib(sampler, PANDB_ATTRIB_MaxItems),
					 PANDB_GetSamplerAttrib(sampler, PANDB_ATTRIB_LastRead));
	}
	else
	{
		snprintf(sqlStmt, MAX_SQL_STMT_LEN, "SELECT coalesce(MIN(ID),0), coalesce(COUNT(ID),0) FROM SAMPLES WHERE SAMPLER=\"%s\"", getSamplerName(sampler));
	}

	PANOS_LOG_INFO("sqlStmt = %s", sqlStmt);
	stat = DBENGINE_API_Exec(samplerDbContext, sqlStmt, PANDB_Cb_GetTwoIntVals, res, NULL);
	if (!IS_OK(stat))
	{
		*minSampleID = 0;
		*count = 0;
	}
	else
	{
		*minSampleID = res[0];
		*count = res[1];
	}
	PANOS_LOG_INFO("GetSampleId Min=%u, Count=%u", *minSampleID, *count);
}

PAN_ABSTRACT_DATA PANDB_GetCachedParam(PAN_PARAM param, const PAN_PARAM_IVECTOR_t indexes)
{
	uint32_t i;
	PAN_ABSTRACT_DATA ret = { .dt = PAN_DATATYPE_null, .ds.uint32 = (uint32_t) param }; /* allow PANDB_Cb_GetParamVal to know the parameter */

	for (i=0u; i < sizeof(paramCache)/sizeof(paramCache[0]); i++)
	{
		if (paramCache[i].sampledParam.param==param)
		{
			if (paramCache[i].cacheState == NEED_DB)
			{
				PANDB_CacheInterval(NULL);
			}
			PAN_UTIL_aData_cpy(&ret, &paramCache[i].sampledParam.val);
		}
	}
	return ret;
}

PAN_ABSTRACT_DATA PANDB_GetHistoryData(PANDB_Sampler sampler, uint32_t idx, PAN_PARAM param, const PAN_PARAM_IVECTOR_t indexes)
{
	SYSTEM_STATUS stat;
	PAN_ABSTRACT_DATA ret = { .dt = PAN_DATATYPE_null, .ds.uint32 = (uint32_t) param }; /* allow PANDB_Cb_GetParamVal to know the parameter */
	PANOS_DECLARE_FUNCTION("PANDB_GetHistoryData");
    snprintf(sqlStmt, MAX_SQL_STMT_LEN, "SELECT PARAM_TYPE, VALUE "
						 "FROM SAMPLES, HISTORY_DATA "
						 "WHERE SAMPLES.ROWID=HISTORY_DATA.SAMPLEID AND SAMPLES.SAMPLER=\"%s\" AND SAMPLES.ID=%d "
						 "AND PARAM=\"%s\" AND PARAM_INDEX %s",
						 getSamplerName(sampler), idx, DCF_GetParamName(param), getIndexes(param, indexes, true));
	PANOS_LOG_INFO("sqlStmt = %s", sqlStmt);
	stat = DBENGINE_API_Exec(samplerDbContext, sqlStmt, PANDB_Cb_GetParamVal, &ret, NULL);
	return ret;
}

PAN_ABSTRACT_DATA PANDB_GetHistoryTimeStamp(PANDB_Sampler sampler, uint32_t idx)
{
	SYSTEM_STATUS stat;
	PAN_ABSTRACT_DATA ret = { .dt = PAN_DATATYPE_null, .ds.uint32 = (uint32_t) 0 };
	PANOS_DECLARE_FUNCTION("PANDB_GetHistoryTimeStamp");
    snprintf(sqlStmt, MAX_SQL_STMT_LEN, "SELECT %d, TIMESTAMP "
						 "FROM SAMPLES "
						 "WHERE SAMPLER=\"%s\" AND ID=%d", PAN_DATATYPE_dateTime, getSamplerName(sampler), idx);
	PANOS_LOG_INFO("sqlStmt = %s", sqlStmt);
	stat = DBENGINE_API_Exec(samplerDbContext, sqlStmt, PANDB_Cb_GetParamVal, &ret, NULL);
	return ret;
}

static SYSTEM_STATUS PANDB_CreateSampleTables(void)
{
	SYSTEM_STATUS   inStat;
	SYSTEM_STATUS   outStat = PAN_STATUS_OK;

	PANOS_DECLARE_FUNCTION("PANDB_CreateSampleTables");
	PANDB_BeginTransaction();

	inStat = DBENGINE_API_Exec(
		samplerDbContext,
		"CREATE TABLE IF NOT EXISTS SAMPLES ("
		" SAMPLER TEXT NOT NULL,"
		" ID INTEGER NOT NULL,"
		" TIMESTAMP INTEGER NOT NULL,"
		" PRIMARY KEY (SAMPLER, ID)); ",
		NULL, NULL, NULL);

	inStat |= DBENGINE_API_Exec(
		samplerDbContext,
		"CREATE TABLE IF NOT EXISTS HISTORY_DATA ("
		" SAMPLEID INTEGER NOT NULL,"
		" PARAM TEXT NOT NULL, "
		" PARAM_TYPE INTEGER NOT NULL, "
		" PARAM_INDEX INTEGER, "
		" VALUE TEXT NOT NULL, "
		" PRIMARY KEY (SAMPLEID, PARAM, PARAM_INDEX));",
		NULL, NULL, NULL);

	inStat |= DBENGINE_API_Exec(
		samplerDbContext,
		"CREATE TABLE IF NOT EXISTS PARAM_CACHE ("
		" PARAM TEXT NOT NULL, "
		" PARAM_TYPE INTEGER NOT NULL, "
		" PARAM_INDEX INTEGER, "
		" VALUE TEXT NOT NULL, "
		" PRIMARY KEY (PARAM, PARAM_INDEX));",
		NULL, NULL, NULL);

	inStat |= DBENGINE_API_Exec(
		samplerDbContext,
		"CREATE TABLE IF NOT EXISTS SAMPLER_ATTRIBS ("
		" SAMPLERID TEXT, "
		" ATTRIBID TEXT,"
		" VALUE INTEGER, "
		" PRIMARY KEY (SAMPLERID, ATTRIBID));",
		NULL, NULL, NULL);

	inStat |= DBENGINE_API_Exec(
		samplerDbContext,
		"CREATE TRIGGER IF NOT EXISTS dataFromSample AFTER DELETE ON SAMPLES "
		" FOR EACH ROW BEGIN DELETE FROM HISTORY_DATA WHERE SAMPLEID=OLD.ROWID; END",
		NULL, NULL, NULL);

	E_SET(IS_OK(inStat), outStat, PAN_STATUS_FAILURE);

E_EXIT :
	PANDB_EndTransaction(outStat);
	return outStat;
}

static int PANDB_Cb_GetOneIntVal(void *userdata, int nValues, char **values, char **columns)
{
	uint32_t *ret = (uint32_t*)userdata;

	PANOS_DECLARE_FUNCTION("PANDB_Cb_GetOneIntVal");

	if ((nValues > 0) && (values[0] != NULL) )
	{
		*ret = (uint32_t)strtol(values[0], NULL, 10);
	}

	return 0;
}

static int PANDB_Cb_GetTwoIntVals(void *userdata, int nValues, char **values, char **columns)
{
	int *ret = (int*)userdata;

	PANOS_DECLARE_FUNCTION("PANDB_Cb_GetTwoIntVals");

	if ((nValues > 1) && (values[0] != NULL) && (values[1] != NULL) )
	{
		ret[0] = (uint32_t)strtol(values[0], NULL, 10);
		ret[1] = (uint32_t)strtol(values[1], NULL, 10);
	}

	return 0;
}

static int PANDB_Cb_GetParamVal(void *userdata, int nValues, char **values, char **columns)
{
	PAN_ABSTRACT_DATA *ret = (PAN_ABSTRACT_DATA*)userdata;

	PANOS_DECLARE_FUNCTION("PANDB_Cb_GetParamVal");

	if ((nValues > 1) && (values[0] != NULL) && (values[1] != NULL) )
	{
		ret->dt = (PAN_DATATYPE_t)strtol(values[0], NULL, 10);
		PANOS_LOG_INFO("DataType=%d, Value=%s", ret->dt, values[1]);
		PANDB_fromDBString(ret, values[1]);
	}

	return 0;
}

static int PANDB_Cb_IntegrityCheck(void *userdata, int nValues, char **values, char **columns)
{
	int rv = 0;
	if(nValues > 1)
	{
		rv = -1;
	}
	return rv;
}

static unsigned int PANDB_GetSamplerIndex(PANDB_Sampler sampler)
{
	unsigned int i = 0;
	PANOS_DECLARE_FUNCTION("PANDB_GetSamplerIndex");
	while (i<MAX_PULL_SAMPLERS && pullSamplerHandles[i].sampler!=sampler)
	{
		i++;
	}
	if (i == MAX_PULL_SAMPLERS)
	{
		for (i = 0U; pullSamplerHandles[i].sampler!=0U; i++)
		{
	  E_CND(i<(MAX_PULL_SAMPLERS-1));
		}
		pullSamplerHandles[i].sampler=sampler;
		pullSamplerHandles[i].handle=PAN_MT_DELAYED_CALL_NULL;
		pullSamplerHandles[i].func=NULL;
		pullSamplerHandles[i].interval=PANDB_GetSamplerAttrib(sampler, PANDB_ATTRIB_Interval);
	}
E_EXIT:
	return i;
}

static void PANDB_CallPopulateSampler(uint32_t idx)
{
	if (PAN_MT_DELAYED_CALL_NULL!=pullSamplerHandles[idx].handle)
	{
		PAN_MT_DelayedCallCancel(pullSamplerHandles[idx].handle);
		pullSamplerHandles[idx].handle=PAN_MT_DELAYED_CALL_NULL;
	}
	PAN_MT_DelayedCallByRef(PANDB_PopulateSampler, &pullSamplerHandles[idx], 0U, &pullSamplerHandles[idx].handle);
}

void PANDB_RegisterPeriodic(PANDB_Sampler sampler, PANDB_Periodic_CB func)
{
	unsigned int i = 0;
	i = PANDB_GetSamplerIndex(sampler);
	if (i!=MAX_PULL_SAMPLERS)
	{
            pullSamplerHandles[i].func=func;
	    PANDB_CallPopulateSampler(i);
	}
}

void PANDB_UnregisterPeriodic(PANDB_Sampler sampler)
{
	unsigned int i = 0;
	i = PANDB_GetSamplerIndex(sampler);
	if (i!=MAX_PULL_SAMPLERS)
	{
		pullSamplerHandles[i].func=NULL;
	}
}

static void PANDB_RefreshSamplerInterval(PANDB_Sampler sampler, uint32_t interval)
{
	unsigned int i = 0;

	i = PANDB_GetSamplerIndex(sampler);
	if (i != MAX_PULL_SAMPLERS)
	{
		pullSamplerHandles[i].interval = interval;
		PANDB_CallPopulateSampler(i);
	}
}

bool IN_MT(void);

static void PANDB_CacheInterval(void * data)
{
	PANOS_DECLARE_FUNCTION("PANDB_CacheInterval");

	PANOS_SEM_Wait(&sem_samp);
	if (IN_MT())
	{
		PAN_MT_DelayedCallCancel(cacheFlushHandle);
	}

    PANOS_LOG_INFO("cache interval trigger, flushing DB now");
	PANDB_FlushDBCache();

	if (IN_MT())
	{
		PAN_MT_DelayedCallByRef(PANDB_CacheInterval, NULL, SAMPLER_CACHE_INTERVAL, &cacheFlushHandle);
	}
	PANOS_SEM_Post(&sem_samp);
}

static void PANDB_PopulateSampler(void * data)
{
	SamplerPollHandle *handle = (SamplerPollHandle*)data;
	if (0U!=handle->interval)
	{
		PAN_MT_DelayedCallByRef(PANDB_PopulateSampler, data, handle->interval * 1000U, &(handle->handle));

                if (NULL!=handle->func)
                {
                    handle->func(handle->sampler);
                }
        }
}

static char* getIndexes(PAN_PARAM param, const PAN_PARAM_IVECTOR_t indexes, bool condition)
{
	int numIndexes = DCF_GetParamNumInstanceIndexes(param);
	static char indexStr[20];

	PANOS_DECLARE_FUNCTION("getIndexes");

	if (numIndexes==0)
	{
		return condition ? "=0" : "0";
	}
	else if (numIndexes==1)
	{
            snprintf(indexStr, 19, "%s %d", condition ? "=":"", indexes[0]);
            return indexStr;
	}
	else
	{
        PANOS_LOG_ERROR("return 'ERROR'");
		return "ERROR";
	}
}

static char* PANDB_toDBString(const PAN_ABSTRACT_DATA* aData)
{
	static char rv[aDATA_STR_LEN];

	PANOS_DECLARE_FUNCTION("PANDB_toDBString");

	switch(aData->dt)
	{
	case PAN_DATATYPE_int32:
		(void) snprintf(rv, aDATA_STR_LEN, "%d", (int32_t) (aData->ds.int32) );
		break;
	case PAN_DATATYPE_uint32:
		(void) snprintf(rv, aDATA_STR_LEN, "%u", aData->ds.uint32);
		break;
	case PAN_DATATYPE_boolean:
		(void) snprintf(rv, aDATA_STR_LEN, "%s", (aData->ds.boolean ? "true" : "false"));
		break;
	case PAN_DATATYPE_string:
	case PAN_DATATYPE_hexbinary:
		(void) snprintf(rv, aDATA_STR_LEN, "%s", aData->ds.string.buf);
		break;
	case PAN_DATATYPE_dateTime:
		(void) snprintf(rv, aDATA_STR_LEN, "%lu", (unsigned long) aData->ds.dateTime);
		break;
	case PAN_DATATYPE_panEnum:
		(void) snprintf(rv, aDATA_STR_LEN, "%s", DCF_Enum2Str(aData->ds.panEnum));
		break;

	default:
		PANOS_LOG_ERROR("Unknown data type %d", aData->dt);
		break;
	}
	return rv;
}

static void PANDB_fromDBString(PAN_ABSTRACT_DATA* aData, const char * str)
{

	PANOS_DECLARE_FUNCTION("PANDB_fromDBString");
	switch(aData->dt)
	{
	case PAN_DATATYPE_int32:
		aData->ds.int32 = str ? (int32_t)strtoul(str, NULL, 10) : 0;
		break;
	case PAN_DATATYPE_uint32:
		aData->ds.uint32 = str ? (uint32_t)strtoul(str, NULL, 10) : 0U;
		break;
	case PAN_DATATYPE_boolean:
		aData->ds.boolean = str ? strcmp(str, "false") : false;
		break;
	case PAN_DATATYPE_string:
	case PAN_DATATYPE_hexbinary:
		aData->ds.string.buf = PANOS_StrDup(str);
		break;
	case PAN_DATATYPE_dateTime:
		aData->ds.dateTime = str ? (time_t)strtoul(str, NULL, 10) : 0;
		break;
	case PAN_DATATYPE_panEnum:
		{
			PAN_PARAM param = (PAN_PARAM)aData->ds.uint32;
			aData->ds.panEnum = DCF_Str2Enum(param, str);
		}
		break;
	default:
		PANOS_LOG_ERROR("Unknown data type %d", aData->dt);
		break;
	}
}

static void PANDB_FlushDBCache(void)
{
	uint8_t *pRead = samplerCache.buf;
	DBENGINE_API_Stmt *pStmt;
	uint32_t i;
        uint32_t bufRead = 0;
	PANOS_DECLARE_FUNCTION("PANDB_FlushDBCache");
	if (samplerCache.used==0 && !paramCacheNeedFlush)
	{
		return;
	}
	PANDB_BeginTransaction();
	SYSTEM_STATUS stat = PAN_STAT_OK;
	while(bufRead<samplerCache.used)
	{
		time_t cur_time;
		PANDB_Sampler sampler;
		uint32_t n_items;
		memcpy(&sampler, pRead, sizeof(sampler));
		pRead+=sizeof(sampler);
                bufRead+=sizeof(sampler);
		memcpy(&n_items, pRead, sizeof(n_items));
		pRead+=sizeof(n_items);
		bufRead+=sizeof(n_items);
		memcpy(&cur_time, pRead, sizeof(cur_time));
		pRead+=sizeof(cur_time);
		bufRead+=sizeof(cur_time);
		PANOS_LOG_INFO("flushing from sampler cache sampler %u with %u items", sampler, n_items);
		if (n_items > 0)
		{
			PANDB_SampledParam params[n_items];
			for (i = 0; i < n_items; i++)
			{
				memcpy(&(params[i]), pRead, sizeof(PANDB_SampledParam));
				pRead += sizeof(PANDB_SampledParam);
                                bufRead += sizeof(PANDB_SampledParam);
				PANOS_LOG_INFO("%u) %x ", i, params[i].param);
				if(params[i].val.dt == PAN_DATATYPE_string || params[i].val.dt == PAN_DATATYPE_hexbinary)
				{
					params[i].val.ds.string.buf = (char*)pRead;
					pRead += strlen(params[i].val.ds.string.buf)+1;
					bufRead += strlen(params[i].val.ds.string.buf)+1;
					PANOS_LOG_INFO("   %s", params[i].val.ds.string.buf);
				}
			}
			stat = PANDB_PutHistoryData(sampler, cur_time, params, n_items);
		}
		else
		{
			stat = PANDB_PutHistoryData(sampler, cur_time, NULL, 0);
		}
		E(stat);
	}

	DBENGINE_API_Prepare(samplerDbContext, "INSERT OR REPLACE INTO "
					 "PARAM_CACHE (PARAM, PARAM_TYPE, PARAM_INDEX, VALUE) "
					 "VALUES (?, ?, ?, ?);"
					 , -1, &pStmt, NULL);
	for (i=0u; i < sizeof(paramCache)/sizeof(paramCache[0]); i++)
	{
		if (paramCache[i].cacheState == NEED_DB)
		{
			const char * paramName;
			const char * dbString;
			dbString = PANDB_toDBString(&(paramCache[i].sampledParam.val));
			paramName = DCF_GetParamName(paramCache[i].sampledParam.param);
			DBENGINE_API_BindText(pStmt, 1, paramName, strlen(paramName));
			DBENGINE_API_BindInt(pStmt, 2, paramCache[i].sampledParam.val.dt);
			DBENGINE_API_BindInt(pStmt, 3, 0);
			DBENGINE_API_BindText(pStmt, 4, dbString, strlen(dbString));
			DBENGINE_API_Step(pStmt);
			DBENGINE_API_Reset(pStmt);
			PANOS_LOG_INFO("CACHE %s = %s", paramName, dbString);
			paramCache[i].cacheState = IN_DB;
		}
	}
	paramCacheNeedFlush=false;
	DBENGINE_API_Finalize(pStmt);
E_EXIT:
	PANDB_EndTransaction(stat);
	memset(samplerCache.buf, 0, sizeof(samplerCache.buf));
	samplerCache.used=0;
}

void PANMW_M2P_PutHistoryData(PANDB_Sampler sampler, const PANDB_SampledParam* data, uint32_t n_items)
{
	int i;
	uint8_t *pWrite;
	size_t len;
	time_t cur_time;
	PANOS_DECLARE_FUNCTION("PANMW_M2P_PutHistoryData");
	PANOS_SEM_Wait(&sem_samp);

	E_CND(gotTime);
	cur_time=PANOS_TIME_GetTime();
	len = sizeof(sampler) + sizeof(n_items) + sizeof(cur_time) + n_items * sizeof(PANDB_SampledParam);
	for (i = 0; i < n_items; i++)
	{
		if(data[i].val.dt == PAN_DATATYPE_string || data[i].val.dt == PAN_DATATYPE_hexbinary)
		{
			E_CND(data[i].val.ds.string.buf!=NULL);
			len += strlen(data[i].val.ds.string.buf) + 1;
		}
	}
	PANOS_LOG_ASSERT(len<SAMPLER_CACHE_SIZE);
	if (len + samplerCache.used > SAMPLER_CACHE_SIZE)
	{
		PANDB_FlushDBCache();
	}
	pWrite = &(samplerCache.buf[samplerCache.used]);
	samplerCache.used+=len;
	PANOS_LOG_INFO("will sampler cache sampler %u with %u items", sampler, n_items);
	memcpy(pWrite, &sampler, sizeof(sampler));
	pWrite+=sizeof(sampler);
	memcpy(pWrite, &n_items, sizeof(n_items));
	pWrite+=sizeof(n_items);
	memcpy(pWrite, &cur_time, sizeof(cur_time));
	pWrite+=sizeof(cur_time);
	for (i = 0; i < n_items; i++)
	{
		PANOS_LOG_INFO("%u) %x ", i, data[i].param);
		memcpy(pWrite, &(data[i]), sizeof(PANDB_SampledParam));
		pWrite += sizeof(PANDB_SampledParam);
		if(data[i].val.dt == PAN_DATATYPE_string || data[i].val.dt == PAN_DATATYPE_hexbinary)
		{
			PANOS_LOG_INFO("   %s", data[i].val.ds.string.buf);
			len = strlen(data[i].val.ds.string.buf);
			memcpy(pWrite, data[i].val.ds.string.buf, len);
			pWrite += len;
			*pWrite = 0;
			pWrite++;
		}
	}
E_EXIT:
	PANOS_SEM_Post(&sem_samp);
	return;
}

void PANDB_BeginTransaction(void)
{
	DBENGINE_API_Exec(samplerDbContext, "BEGIN EXCLUSIVE TRANSACTION", NULL, NULL, NULL);
}

void PANDB_EndTransaction(SYSTEM_STATUS stat)
{
	if (IS_OK(stat))
	{
		DBENGINE_API_Exec(samplerDbContext, "COMMIT TRANSACTION", NULL, NULL, NULL);
	}
	else
	{
		DBENGINE_API_Exec(samplerDbContext, "ROLLBACK TRANSACTION", NULL, NULL, NULL);
	}
}

void PANDB_SetSamplerAttrib(PANDB_Sampler sampler, PANDB_SamplerAttrib attrib, uint32_t value, bool overwrite)
{
	PANOS_DECLARE_FUNCTION("PANDB_SetSamplerAttrib");

	snprintf(
        sqlStmt,
        MAX_SQL_STMT_LEN,
        "INSERT OR %s INTO SAMPLER_ATTRIBS (SAMPLERID, ATTRIBID, VALUE) VALUES (\"%s\",\"%s\",%u);",
        (true == overwrite) ? "REPLACE" : "IGNORE",
        getSamplerName(sampler),
        PANDB_GetAttribName(attrib),
        value);
	PANOS_LOG_INFO("sqlStmt = %s", sqlStmt);

	DBENGINE_API_Exec(samplerDbContext, sqlStmt, NULL, NULL, NULL);
	if (PANDB_ATTRIB_Interval == attrib)
	{
		PANDB_RefreshSamplerInterval(sampler, value);
	}
}

uint32_t PANDB_GetSamplerAttrib(PANDB_Sampler sampler, PANDB_SamplerAttrib attrib)
{
	uint32_t min;
    uint32_t count;

	PANOS_DECLARE_FUNCTION("PANDB_GetSamplerAttrib");
	switch(attrib)
	{
		case PANDB_ATTRIB_Interval:
		case PANDB_ATTRIB_TimeDepth:
		case PANDB_ATTRIB_MaxItems:
		case PANDB_ATTRIB_LastRead:
		case PANDB_ATTRIB_NextIndex:
        case PANDB_ATTRIB_LastIndex:
		{
			uint32_t ret = (attrib == PANDB_ATTRIB_NextIndex) ? 1 : 0;

            if (PANDB_ATTRIB_LastIndex == attrib)
            {
                /* Flush the cache */
                PANDB_CacheInterval(NULL);
            }

			snprintf(sqlStmt, MAX_SQL_STMT_LEN, "SELECT VALUE FROM SAMPLER_ATTRIBS WHERE SAMPLERID=\"%s\" AND ATTRIBID=\"%s\";",
							  getSamplerName(sampler), PANDB_GetAttribName(attrib));
			PANOS_LOG_INFO("sqlStmt = %s", sqlStmt);
			DBENGINE_API_Exec(samplerDbContext, sqlStmt, PANDB_Cb_GetOneIntVal, &ret, NULL);

            return ret;
		}

		case PANDB_ATTRIB_NumItems:
			PANDB_GetSampleIdRange(sampler, &min, &count);
			return count;

		default: return 0U;
	}
}

static const char * PANDB_GetAttribName(PANDB_SamplerAttrib attrib)
{
	switch(attrib)
	{
		case PANDB_ATTRIB_Interval: return "PANDB_ATTRIB_Interval"; break;
		case PANDB_ATTRIB_MaxItems: return "PANDB_ATTRIB_MaxItems"; break;
		case PANDB_ATTRIB_TimeDepth: return "PANDB_ATTRIB_TimeDepth"; break;
		case PANDB_ATTRIB_LastIndex: return "PANDB_ATTRIB_LastIndex"; break;
		case PANDB_ATTRIB_NumItems: return "PANDB_ATTRIB_NumItems"; break;
		case PANDB_ATTRIB_LastRead: return "PANDB_ATTRIB_LastRead"; break;
		case PANDB_ATTRIB_NextIndex: return "PANDB_ATTRIB_NextIndex"; break;
		default: return NULL; break;
	}
}

static void SYSTEMTIME_DB_CB(SYSTEMTIME_TIMEDATE systemtime, uint32_t user_tag)
{
	PANOS_DECLARE_FUNCTION("SYSTEMTIME_DB_CB");
	if (inited)
	{
		gotTime = true;
        PANOS_LOG_INFO("Got time! gotTime: %d", gotTime);
	}
}
#define MAX_SIZE_DEF_NAME 12
static const char * getSamplerName (PANDB_Sampler sampler)
{
	static char defName[MAX_SIZE_DEF_NAME];
	const char *rv = NULL;

    PANOS_DECLARE_FUNCTION("getSamplerName");

	if (samplerNameGetter)
	{
		rv = (*samplerNameGetter)(sampler);
	}
	if (rv == NULL)
	{
		rv = defName;
		snprintf(defName, MAX_SIZE_DEF_NAME, "%d",sampler);
        PANOS_LOG_WARN("WARNING: providing default value for sampler: [%s]",
            defName);
	}
	return rv;
}

void PANDB_SetSamplerNameGetter(PANDB_SamplerNameGetter samplerNamer)
{
	samplerNameGetter=samplerNamer;
}


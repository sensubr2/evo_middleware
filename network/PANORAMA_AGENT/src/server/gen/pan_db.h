#ifndef PANDB_H_
#define PANDB_H_
#include "panmw_common.h"

typedef uint32_t PANDB_Sampler;

typedef uint32_t PANDB_SamplerAttrib;

#define PANDB_ReadWrite		  (0x0020U)
#define PANDB_ReadOnlyAttrib(x)  (x)
#define PANDB_ReadWriteAttrib(x) ((x) | PANDB_ReadWrite)

#define PANDB_ATTRIB_NULL	   (0x0U)
#define PANDB_ATTRIB_Interval   PANDB_ReadWriteAttrib(0x1U)
#define PANDB_ATTRIB_MaxItems   PANDB_ReadWriteAttrib(0x2U)
#define PANDB_ATTRIB_TimeDepth  PANDB_ReadWriteAttrib(0x3U)
#define PANDB_ATTRIB_LastIndex  PANDB_ReadOnlyAttrib(0x4U)
#define PANDB_ATTRIB_NumItems   PANDB_ReadOnlyAttrib(0x5U)
#define PANDB_ATTRIB_LastRead	PANDB_ReadWriteAttrib(0x6U)
#define PANDB_ATTRIB_NextIndex	PANDB_ReadWriteAttrib(0x7U)
#define PANDB_ATTRIB_TimeStamp	PANDB_ReadOnlyAttrib(0x8U)

typedef struct PANDB_SampledParam_tag {
	PAN_PARAM param;
	PAN_PARAM_IVECTOR_t indexes;
	PAN_ABSTRACT_DATA val;
} PANDB_SampledParam;

/*
 * To get the timestamp of the sample from PANDB_GetHistoryData
 */


/*
 * To get a notification about a sampler that needs to be populated.
 */
typedef void (*PANDB_Periodic_CB)(PANDB_Sampler sampler);


/*
 * Init
 */
SYSTEM_STATUS PANDB_Init(void);

/*
 * Term
 */
void PANDB_Term(void);

/*
 * Create 1 sample on the given sampler, with the given history values
 */
SYSTEM_STATUS PANDB_PutHistoryData(PANDB_Sampler sampler, time_t cur_time, PANDB_SampledParam* data, uint32_t n_items);

/*
 * Store the parameter value in the cache
 */
void PANMW_M2P_CacheParam(const PANDB_SampledParam *data, bool PersistandCache);

/*
 * Obtain the range of sample indexes on the sampler
 */
void PANDB_GetSampleIdRange(PANDB_Sampler sampler, uint32_t* minSampleID, uint32_t* count);

void PANDB_BeginTransaction(void);

void PANDB_EndTransaction(SYSTEM_STATUS sysStat);

/*
 * Get a parameter value (data). The caller must call PAN_UTIL_aData_free.
 */
PAN_ABSTRACT_DATA PANDB_GetHistoryData(PANDB_Sampler sampler, uint32_t index, PAN_PARAM param, const PAN_PARAM_IVECTOR_t indexes);

/*
 * Get a parameter value's timestamp. The caller must call PAN_UTIL_aData_free.
 */
PAN_ABSTRACT_DATA PANDB_GetHistoryTimeStamp(PANDB_Sampler sampler, uint32_t index);

/*
 * Get the value of a cached parameter
 */
PAN_ABSTRACT_DATA PANDB_GetCachedParam(PAN_PARAM param, const PAN_PARAM_IVECTOR_t indexes);

/*
 * Set/Get Sampler Attribute
 */
void PANDB_SetSamplerAttrib(PANDB_Sampler sampler, PANDB_SamplerAttrib attrib, uint32_t value, bool overwrite);
uint32_t PANDB_GetSamplerAttrib(PANDB_Sampler sampler, PANDB_SamplerAttrib attrib);

/*
 * Register as populater of periodic sample
 */
void PANDB_RegisterPeriodic(PANDB_Sampler sampler, PANDB_Periodic_CB func);

/*
 * Unregister as populater of periodic sample
 */
void PANDB_UnregisterPeriodic(PANDB_Sampler sampler);

/*
 * To call HistoryData_PutData from outside panorama main thread
 */
void PANMW_M2P_PutHistoryData(PANDB_Sampler sampler, const PANDB_SampledParam* data, uint32_t n_items);

/* 
 * Allow changing the way pandb change PANDB_Sampler into strings, as required by MW/PROJ.
 * Should be called before PANDB_Init
 */
typedef const char * (*PANDB_SamplerNameGetter)(PANDB_Sampler sampler);
void PANDB_SetSamplerNameGetter(PANDB_SamplerNameGetter samplerNamer);

const char * MW_GetSamplerName(PANDB_Sampler sampler);

#endif 


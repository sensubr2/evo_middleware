/*
Copyright (c) NDS Limited 2009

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
Data Collection Framework API
*/

#ifndef _SAMPLER_H_
#define _SAMPLER_H_

/* for timespec def */
#include <time.h>

#include "dcf.h"

/* Sampler object reference */
typedef uint32_t SAMPLER_h;
#define SAMPLER_NULL_h ((SAMPLER_h)0U)

typedef struct SAMPLER_PARAM_TUPLE_Tag{
	PAN_PARAM param;
	PAN_PARAM_IVECTOR_t iVec;
}SAMPLER_PARAM_TUPLE;

/** @brief list of aggregate functions */
typedef enum SAMPLER_AGG_FUNC_Tag{
	SAMPLER_AGG_FUNC_UNDEF = 0,
	SAMPLER_AGG_FUNC_MIN,
	SAMPLER_AGG_FUNC_MAX,
	SAMPLER_AGG_FUNC_AVG,
	SAMPLER_AGG_FUNC_COUNT,
	SAMPLER_AGG_FUNC_LAST
}SAMPLER_AGG_FUNC;

#define SAMPLER_FLAGS_NONE (0U)
#define SAMPLER_FLAGS_ERASE_OLD_SAMPLES 1U
typedef uint32_t SAMPLER_FLAGS;

#define WILDCARD_INSTANCE_INDEX (-1)

#define SAMPLER_PUSH_ONLY (0U)
#define SAMPLER_NO_EXPIRATION (0U)

/** @brief Initialize module
	@retval PAN_STAT_OK on success
	@retval other on error
*/
SYSTEM_STATUS SAMPLER_Init(void);

/** @brief Terminate module
*/
void SAMPLER_Term(void);

/** @brief Create new Sampler object for sampling every time-interval
	@param[in] name - sampler name
	@param[in] schema - list of parameters which will be the schema of the new sampler. This pointer
		must be available as long the Sampler lives. The list is terminated by an entry where the
		param ID is PAN_PARAM_NULL.
	@param[in] capacity - maximum number of rows in this Sampler, Samplers behave in cyclical manner
		so if this number is reached the oldest line is overridden.
	@param[in] pollInterval - number of seconds between two samples (SAMPLER_PUSH_ONLY for sampler that work based on notifications and not polliing)
	@param[in] sampleExpiration - number of seconds each sample is considered relevant (SAMPLER_NO_EXPIRATION for unlimited)
	@return new Sampler handle or NULL if error
*/
SAMPLER_h SAMPLER_New(const char* name, const SAMPLER_PARAM_TUPLE *schema, uint32_t capacity, uint32_t pollInterval, uint32_t sampleExpiration, SAMPLER_FLAGS flags);

/** @brief Extracts value of a single parameter
	@param[in] param - parameter ID
	@param[in] iVec - indexes used to locate the parameter (if applicable)
	@param[out] pParamVal - returned value object
	@retval PAN_STAT_OK on success
	@retval other on error

	If the expected value is a string, the provided buffer should be at least PAN_PARAM_MAX_STRLEN
	bytes long.
*/
SYSTEM_STATUS SAMPLER_GetParamVal(PAN_PARAM param, const PAN_PARAM_IVECTOR_t iVec, PAN_PARAM_VAL* pParamVal);
/** @brief Destroys a Sampler object
	@param[in] sampler - sampler to destroy
*/
void SAMPLER_Delete(SAMPLER_h sampler);

/** @brief returns the current size of the sampler
	@param[in] sampler - sampler object
	@retval sampler size
*/
uint32_t SAMPLER_GetSize(SAMPLER_h sampler);

/** @brief create & returns a list of param IDs that can be extracted through DCF. Each ID represents the
		parameter with the corresponding index in the schema. These parameters are naturally indexed
		and the index represents the row number in the sampler
		(in the range 1 up to the result of SAMPLER_GetSize()).
	@param[in] sampler - sampler object
	@retval sampler virtual params
*/
PAN_PARAM* SAMPLER_GetVirtualParams(SAMPLER_h sampler);

/** @brief wipes the data in given sampler - sampling will proceed normally
	@param[in] sampler - sampler object
*/
void SAMPLER_Wipe(SAMPLER_h sampler);

/** @brief returns a param ID that can be extracted through DCF. This ID represents the
		timestamp of samples in the sampler
	@param[in] sampler - sampler object
	@retval sampler timestamp param
*/
PAN_PARAM SAMPLER_GetTimestampParam(SAMPLER_h sampler);

/** @brief creates an aggregate function over certain parameter
	@param[in] param - virtual param ID provided by active sampler
	@param[in] func - aggregate function
	@param[in] accumulate - if true, the aggregate function will also take into account values
		that have been overwritten by new samples.
	@retval virtual param ID that represent the aggregate value or PAN_PARAM_NULL if error

	@note the created parameter is destroyed with the sampler
*/
PAN_PARAM SAMPLER_NewAggregateParam(PAN_PARAM param, SAMPLER_AGG_FUNC func, bool accumulate);

SYSTEM_STATUS SAMPLER_SetInterval(uint32_t interval, time_t loggingEndDate, SAMPLER_h handle);


#endif /* #ifndef _SAMPLER_H_ */

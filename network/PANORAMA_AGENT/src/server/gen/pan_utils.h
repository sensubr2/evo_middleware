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

#ifndef _PAN_UTILS_
#define _PAN_UTILS_
/*****************************************************************************\
  Include files
\*****************************************************************************/
#include "panmw.h"
#include "pan_common.h"

/*****************************************************************************\
  Definitions
\*****************************************************************************/
/* pan internal modules */
#define MODULE_INVALID		(0x00U)
#define MODULE_DCF			(0x01U)
#define MODULE_PAN_CMD		(0x02U)

#define PAN_PARAM_LOC_MAX_IDX (4U)

typedef struct PAN_PARAM_LOC_Tag{
	PAN_PARAM param;
	PAN_PARAM_IVECTOR_t indexes;
}PAN_PARAM_LOC;

extern const PAN_PARAM_LOC* _panParamLocInit;
#define PAN_PARAM_LOC_INITIALIZER (*_panParamLocInit)

typedef struct PAN_URL_FIELD_Tag{
    const char* ptr;
    uint32_t len;
}PAN_URL_FIELD;

typedef struct PAN_URL_INDEX_Tag{
    PAN_URL_FIELD protocol; /* AKA scheme */
    PAN_URL_FIELD username; 
    PAN_URL_FIELD password; 
    PAN_URL_FIELD host;
    PAN_URL_FIELD port;
    /* to be added upon demand: resource, query, fragment */
} PAN_URL_INDEX;

/*****************************************************************************\
  Functions prototypes
\*****************************************************************************/
/** @brief  Generate a name to use for in PANOS_SEM_Create() 
	@retval a pointer that contains the generated name. Do not free the returned pointer.
*/
char * PAN_UTIL_GetSemName(void);

/** @brief Generates request handle from module id
	@retval new PANMW_REQ_H on success
	@retval PANMW_REQ_H_ILLEGAL on error
*/
PANMW_REQ_H PAN_UTIL_GenerateReqH(uint32_t module_id);

/** @brief retrieves module id from reqH
	@retval module on success
	@retval MODULE_INVALID on error
*/
uint32_t PAN_UTIL_GetModuleFromReqH(PANMW_REQ_H ReqH);

/** @brief returns string representation of PANMW status values
	@param[in] status - status
	@retval matching string
*/
const char* PAN_UTIL_PanmwStat2Str(PANMW_STAT status);

/** Initializes a ParamLoc object */
void PAN_UTIL_InitParamLoc(PAN_PARAM_LOC *pParamLoc, PAN_PARAM param, const PAN_PARAM_IVECTOR_t iVec);

/** Comparator for Param Locator objects
	@retval zero - objects are equal
	@retval non-zero - objects are different

	Both objects are assumed to be initialized using PAN_PARAM_LOC_INITIALIZER
*/
int PAN_UTIL_CompareParamLoc(const PAN_PARAM_LOC *pParamLocL, const PAN_PARAM_LOC *pParamLocR);

/* Helpers for PAN_ABSTRACT_DATA AKA aData */

#define PAN_UTIL_aDATA_INITIALIZER {0}

/*  Compare two aData objects. Objects MUST have been created using PAN_UTIL_aData */
int PAN_UTIL_aData_cmp(const PAN_ABSTRACT_DATA *o1, const PAN_ABSTRACT_DATA *o2);

/* Clone aData object. Strings are 'strdup'ed */
void PAN_UTIL_aData_cpy(PAN_ABSTRACT_DATA *to, const PAN_ABSTRACT_DATA *from);

/* Free aData object. Only relevant for strings but safe to call on any type */
void PAN_UTIL_aData_free(PAN_ABSTRACT_DATA *aData);

int32_t PAN_UTIL_GetSignedLongFromString ( const void* stringValue);
/* returns string representation of given aData */
const char* PAN_UTIL_aData_toString(const PAN_ABSTRACT_DATA *aData);

SYSTEM_STATUS PAN_UTILS_CheckMemoryPool(void* pool, unsigned int segment, int is_expect_all_free);

/* Adds ms to timespec (used for timers) */
void PAN_UTILS_AddMsecs(struct timespec *timeout, uint32_t msec);

/* Calc time diff */
int32_t PAN_UTILS_GetTimeDiff(struct timespec time1,struct timespec time2);

/** @brief Parses a given URL and fills the provided index object
    @param[in] url - url string
    @param[in] len - length of url buffer in bytes
    @param[out] pUrlIndex - index object, missing fields are set to NULL
    @retval PAN_STATUS_OK on success
    @retval other on error

    url is expected to be stripped of white-spaces of any kind ' \t\n' etc.
*/
SYSTEM_STATUS PAN_URL_MkIndex(const char* url, uint32_t len, PAN_URL_INDEX *pUrlIndex);

typedef struct PAN_TaggedData_tag {
	const char * tag;
	PAN_ABSTRACT_DATA val;
} PAN_TaggedData;

SYSTEM_STATUS PAN_UTILS_MakeCSV(char* str, size_t size, const PAN_TaggedData* data, size_t num_items);
void panParamString2Hex(char* out16, const void* in256, uint32_t len);

/*copies string into string using strncpy and checks for terminating '\0'*/
void strncpy_s(char target[], const char* source, int maxLength);
void movePtr(char** bufPtr, int* sizeLeft);
void writeBuf(char** bufPtr, const char* source, int *bufLen);
char* param2str(PAN_PARAM param, const int32_t vector[], uint32_t dimension);
void writeChar(char** bufPtr, char source, int *bufLen);

typedef struct num2str_tag {
	uint32_t key;
	const char * value;
} num2str_t;

typedef struct lookup_tag {
	num2str_t* table;
	uint32_t len;
} lookup_t;

/** @brief Search in the lookup table object, to get the value of a key
    @param[in] lookupObject - the lookup table object, created by PAN_LOOKUP_Create
    @param[in] key - the key to find it's string value
	@retval the string value
*/
const char* PAN_LOOKUP_Get(lookup_t lookupObject, uint32_t key);

/** @brief Search in the lookup table object, to get the key of a value. Will return the first key
	with this value, even if there are more than one.
    @param[in] lookupObject - the lookup table object, created by PAN_LOOKUP_Create
	@param[in] value - the string value to find it's key
    @param[in] defaultKey - in case key not found, return this key instead
	@retval the key
*/
uint32_t PAN_LOOKUP_GetKey(lookup_t lookupObject, const char* value, uint32_t defaultKey);

#endif /* #ifndef _PAN_UTILS_ */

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

#ifndef _DCF_H_
#define _DCF_H_

#include "panmw.h"
#include "pan_common.h"
#include "libpan.h"

/********************************************************************************/
/*  Data Sources & Parameters													*/
/********************************************************************************/

typedef struct PAN_PARAM_METADATA_TAG{
	PAN_PARAM param;
	const char* name;
	PAN_DATATYPE_t paramType;
	int32_t numInstanceIndexes;
} PAN_PARAM_METADATA;

extern PAN_DataSource* dsArray;
extern uint32_t numDataSources;
extern PAN_PARAM_METADATA*** paramsMD;
#define DCF_PARAM_GROUP_MASK   (0xffU)
#define DCF_PARAM_ID_MASK   (0xffffffU)
#define PARAM_2_DS_ID(p) (((p)>>PAN_PARAM_GROUP_ID_OFFSET)&DCF_PARAM_GROUP_MASK)
#define PARAM_2_PARAM_MD(param) (paramsMD[PARAM_2_DS_ID(param)][(param) & DCF_PARAM_ID_MASK])
#define PARAM_2_DS(p) dsArray[PARAM_2_DS_ID(p)]


/********************************************************************************/
/*  Public																		*/
/********************************************************************************/

/** @brief Initializer for DCF module, only used by gen initialiser
	@retval PAN_STATUS_OK on success
	@retval other on error
*/
SYSTEM_STATUS DCF_Init(void);

/** @brief Terminator for DCF module
	@retval PAN_STATUS_OK on success
	@retval other on error
*/
void DCF_Term(void);

/** @brief Disable pulling of parameters from MW for threshold and aggregate parameters
		explicit DCF_GetParamVal are still available
	@retval PAN_STAT_OK on success
	@retval other on error

	@note this is the default case and DCF_EnableAutoPulling needs to be called explicitly
	in order to initiate auto-parameter pulling.
*/
SYSTEM_STATUS DCF_DisableAutoPulling(void);

/** @brief Enable pulling of parameters from MW for threshold and aggregate parameters
	@retval PAN_STAT_OK on success
	@retval other on error

	@note there is no ref-count between this and its the corresponding DCF_DisableAutoPulling()
	once this function is called auto-pulling is activated.
*/
SYSTEM_STATUS DCF_EnableAutoPulling(void);

/** @brief Extracts value of a single parameter
	@param[in] param - parameter ID
	@param[in] iVec - indexes used to locate the parameter (if applicable)
	@param[out] pParamVal - returned value object
	@retval PAN_STAT_OK on success
	@retval other on error

	If the expected value is a string, the provided buffer should be at least PAN_PARAM_MAX_STRLEN
	bytes long.
*/
SYSTEM_STATUS DCF_GetParamVal(PAN_PARAM param, const PAN_PARAM_IVECTOR_t iVec, PAN_PARAM_VAL* pParamVal);

/** @brief Start SetParamVal transaction
	@retval PAN_STAT_OK on success
	@retval other on error
*/
SYSTEM_STATUS DCF_BeginSetSession(void);

/** @brief Sets the value of a single parameter
	@param[in] param - parameter ID
	@param[in] iVec - indexes used to locate the parameter (if applicable)
	@param[in] pParamVal - value to set
	@retval PAN_STAT_OK on success
	@retval other on error
*/
SYSTEM_STATUS DCF_SetParamVal(PAN_PARAM param, const PAN_PARAM_IVECTOR_t iVec, const PAN_PARAM_VAL* pParamVal);

/** @brief End SetParamVal transaction with a rollback
	@param[out] errorMessage - informative error message in case of failure (during SetParamVal), NULL / "" when all OK
*/
void DCF_RollbackSetSession(const char** errorMessage);

/** @brief End SetParamVal transaction with a commit
	@param[out] errorMessage - informative error message in case of failure (during SetParamVal or commiting), NULL / "" when all OK
	@retval PAN_STAT_OK on success
	@retval other on error
*/
SYSTEM_STATUS DCF_CommitSetSession(const char** errorMessage);

/** @brief turns the type for a given param
	@param[in] param - param ID
	@retval PAN_DATATYPE_null for unknown parameters
	@retval valid PAN_DATATYPE_t on success
*/
PAN_DATATYPE_t DCF_GetParamType(PAN_PARAM param, bool primitiveType);

/** @brief Returns the parameter's name
	@param[in] param - param ID
	@retval parameter name
*/
const char* DCF_GetParamName(PAN_PARAM param);

/** @brief Returns the number of instance indexes for a given param
	@param[in] param - param ID
	@retval -1 for unknown parameters
	@retval num of instance indexes on success
*/
int32_t DCF_GetParamNumInstanceIndexes(PAN_PARAM param);

/** @brief Returns number of instances of given parameter
	@param[in] param - param ID
	@param[in] dimension - the dimension on which to report the number of instances. For instance
			 assume a parameter: PAN_PARAM_I_ROW_i_COL_i_VAL, dimension '0' refers to the left most index -
			 the number of rows - and dimension '1' refers to the number of columns - the next index
			 in the parameter's name.
	@param[out] pNumInstances - number of instances, if the returned value is N then it is assumed that
			 for any call throughout this file, any index in the range [1,N] is valid
	@retval parameter name
*/
SYSTEM_STATUS DCF_GetNextParamIndex(PAN_PARAM param, const PAN_PARAM_IVECTOR_t iVec, int32_t dimension, uint32_t *idx);
SYSTEM_STATUS DCF_GetParamIndexRange(PAN_PARAM param, int32_t dimension, uint32_t *pFirstIndex, uint32_t *pNumInstances);

/** @brief Returns the string representation of the specified parameter
	@param[in] param - param ID
	@param[in] pVal - pointer to value
	@retval string representation of val
*/
char* DCF_Val2Str(PAN_PARAM param, const PAN_PARAM_VAL *pVal);

/** @brief Returns the string representation of the specified enum
	@param[in] panEnum - Enum ID
	@retval string representation of panEnum
*/
const char* DCF_Enum2Str(PAN_ENUM panEnum);


/** @brief Returns the enum of the specified enum value (string) of a parameter
	@param[in] str - the value of the parameter
	@param[in] panEnum - Enum ID
	@retval the enum ID of that value, or PAN_ENUM_NULL if not found
*/
PAN_ENUM DCF_Str2Enum(PAN_PARAM param, const char* str);

/** @brief For enum (_E_) parameters, returns the first enum index for a given param
	for non enum (e.g. _S_,_U_,_I_,_D_) return PAN_ENUM_NULL
	@param[in] param - param ID
	@retval PAN_ENUM_NULL for unknown parameters/params that are not enums
	@retval The first PAN_ENUM of that parameter
*/
PAN_ENUM DCF_Param2Enum(PAN_PARAM param);





/*  TRAPS
	Traps are objects that meant to specify events that are based on the values of certain parameters.
	Such events can be:
		- Threshold constraint - DCF client can specify threshold and be notified when the constraint
	is violated
	- Value change - DCF client can listen on the changes in the value of certain parameter
	For the moment only the "threshold constraint" option is supported.

	When a trap is invoked a client's CB is called providing a TRAP_EVENT object. This object
	is meant to provide specific data relevant for the trap.
*/

typedef uint32_t DCF_TRAP_h;
#define DCF_TRAP_NULL ((DCF_TRAP_h)0U)

typedef uint32_t DCF_TRAP_EVENT_h;
#define DCF_TRAP_EVENT_NULL ((DCF_TRAP_EVENT_h)0U)

typedef enum DCF_TRAP_EVENT_TYPE_tag{
	DCF_TRAP_EVENT_TYPE_UNDEF = 0,
	DCF_TRAP_EVENT_TYPE_THRESHOLD,
	DCF_TRAP_EVENT_TYPE_VAL_CHANGE,
	DCF_TRAP_EVENT_TYPE_LAST
} DCF_TRAP_EVENT_t;

/** @brief Trap callback functions prototype
	@param[in] trapH - handle of the trap
	@param[in] eventH - handle of the trap event object. The handle is valid only within this call and
	discarded immediately after it returns
*/
typedef void (*DCF_TRAP_CB)(DCF_TRAP_h trapH, DCF_TRAP_EVENT_h eventH);

/** @brief Create new trap object
	@param[in] cb - callback func to be called when trap invokes
	@param[out] pTrapH - new trap handle
	@retval PAN_STAT_OK on success
	@retval other on failure
*/
SYSTEM_STATUS DCF_TRAP_New(DCF_TRAP_CB cb, DCF_TRAP_h *pTrapH);

/** @brief Deletes and discards a trap object
	@param[in] trapH - trap to delete
*/
void DCF_TRAP_Delete(DCF_TRAP_h trapH);

/** @brief Add threshold constraint to a trap
	@param[in] trapH - trap object
	@param[in] param - parameter to register constraint on
	@param[in] iVec - indexes to locate the parameter
	@param[in] relation - the required relation
	@param[in] pVal - value to check on
	@retval PAN_STAT_OK on success
	@retval other on failure

	@note that more than one threshold may be registered for a given parameter in the same trap,
	this may be used in order to verify the value of a certain parameter is within a certain range
	with upper and lower limits
*/
SYSTEM_STATUS DCF_TRAP_AddThresholdConstraint(DCF_TRAP_h trapH, PAN_PARAM param, const PAN_PARAM_IVECTOR_t iVec,
						  PANMW_RELATION relation, const PAN_PARAM_VAL* pVal);

/** @brief Removes a threshold constraint from a trap
	@param[in] trapH - trap object
	@param[in] param - parameter the threshold relates to
	@param[in] iVec - indexes to locate the parameter

	@note Since one or more threshold constraint can be registered in the same trap on the same parameter
	all threshold constraints on the specified parameter will be removed.
*/
void DCF_TRAP_RemoveThresholdConstraint(DCF_TRAP_h trapH, PAN_PARAM param, const PAN_PARAM_IVECTOR_t iVec);


/** @brief Add value change listener attached to given trap
	@param[in] trapH - trap object
	@param[in] param - parameter
	@param[in] iVec - indexes to locate the parameter
	@retval PAN_STAT_OK on success
	@retval other on failure
*/
SYSTEM_STATUS DCF_TRAP_AddValChangeListener(DCF_TRAP_h trapH, PAN_PARAM param, const PAN_PARAM_IVECTOR_t iVec);


/** @brief Remove value change listener from given trap
	@param[in] trapH - trap object
	@param[in] param - parameter
	@param[in] iVec - indexes to locate the parameter
*/
void DCF_TRAP_RemoveValChangeListener(DCF_TRAP_h trapH, PAN_PARAM param, const PAN_PARAM_IVECTOR_t iVec);


/** @brief returns the type of given event
	@param[in] eventH - event handle
	@return event type or DCF_TRAP_EVENT_TYPE_UNDEF if error
*/
DCF_TRAP_EVENT_t DCF_TRAP_EVENT_GetType(DCF_TRAP_EVENT_h eventH);


/** @brief returns the param the event relates to
	@param[in] eventH - handle of the trap event object
	@retval param ID
*/
PAN_PARAM DCF_TRAP_EVENT_GetParam(DCF_TRAP_EVENT_h eventH);


/** @brief If the event is 'value change' returns the new param value
	@param[in] eventH - handle of the trap event object
	@retval the param value object or NULL if error
*/
const PAN_PARAM_VAL* DCF_TRAP_EVENT_GetParamVal(DCF_TRAP_EVENT_h eventH);

/** @brief function for reporting request has failed
		This func can be called from within the context that called
		PANMW_P2M_GetParam/PANMW_P2M_SetParam or asynchronously from other context

	@param[in] reqH: the request handle
	@param[in] reason: the failure reason
*/
void MW_Failure_Response(PANMW_REQ_H reqH, PANMW_STAT status);

/** @brief translate PAN_GROUP_t to String

	@param[in] groupId: the PAN_GROUP_t
	@retval textual name of the group
*/
const char * DCF_groupId2Name(PAN_GROUP_t groupId);

/************************************************************************/
/*
	Data Sources
	This section refers to data sources that serve DCF
*/
/************************************************************************/
/* essentially a data source is an interface of a singleton object */

/************************************************************************/
/* MW DS Configuration Tables											*/
/************************************************************************/




/* table that aggregates metadata for MW parameters */
extern struct PAN_PARAM_METADATA_TABLE{
	PAN_PARAM_METADATA *rows;
	uint32_t numRows;
} g_panParamMetadataTable;

struct DCF_ENUM_VALUE_DATA{
	PAN_ENUM pan_enum;
	PAN_PARAM param;
	const char* value;
};

extern struct DCF_ENUM_VALUE_DATA_TABLE{
	struct DCF_ENUM_VALUE_DATA *rows;
	uint32_t numRows;
} dcfEnumValueDataTable;

struct DCF_PARAM_2_ENUM_DATA{
	PAN_PARAM param; /* note: params are not sorted! */
	PAN_ENUM pan_enum; /* the 1st enum value of that param, as PAN_ENUM are sorted */
};

extern struct DCF_PARAM_2_ENUM_DATA_TABLE{
	struct DCF_PARAM_2_ENUM_DATA *rows;
	uint32_t numRows;
} dcfParam2EnumTable;


/*get pan param from dcf table*/
SYSTEM_STATUS getPanParamFromDCFTable(const char* str, PAN_PARAM* param); 

#endif /* _DCF_H_ */

/*****************************************************************************\
  Copyright (C) 2004  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  \Implementation details: dispatches the configuration calls to the relevant
  objects. No much brain here.


\*****************************************************************************/


/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */
#include <string.h>

/* project include files */
#include "xdebug_ng.h"
#include "configurator_wrapper.h"
#include "configurator_internal.h"
#include "rcm_common.h"

/*****************************************************************************\
  \Definitions
\*****************************************************************************/
XDEBUG_DEFINE_FILE("configurator_wrapper.c", RCM)

/** @brief This struct holds the entire set of functions that are implemented
by the project-specific configurators. 
The functions are kept in a struct to facilitate reset functionality that resets
the entire set of functions registered in the wrapper */
typedef struct _CFG_FUNCTIONS
{
	CFG_IS_CONF_TYPE_VALID is_conf_type_valid; /*!< @see CFG_IS_CONF_TYPE_VALID */
	CFG_IS_CONF_STRATEGY_VALID is_conf_strategy_valid; /*!< @see CFG_IS_CONF_STRATEGY_VALID */
	CFG_IS_CONF_PROGRAM_ID_VALID is_conf_program_id_valid; /*!< @see CFG_IS_CONF_PROGRAM_ID_VALID */
	CFG_IS_CONF_LIVE_SOURCE_VALID is_conf_live_source_valid; /*!< @see CFG_IS_CONF_LIVE_SOURCE_VALID */
	CFG_IS_CONF_LIVE_DEST_VALID is_conf_live_dest_valid; /*!< @see CFG_IS_CONF_LIVE_DEST_VALID */
	CFG_IS_CONF_LIVE_STRATEGY_VALID is_conf_live_strategy_valid; /*!< @see CFG_IS_CONF_LIVE_STRATEGY_VALID */
	CFG_IS_CONF_LIVE_PRIORITY_VALID is_conf_live_priority_valid; /*!< @see CFG_IS_CONF_LIVE_PRIORITY_VALID */
	CFG_IS_CONF_LIVE_TUNER_VALID is_conf_live_tuner_valid; /*!< @see CFG_IS_CONF_LIVE_TUNER_VALID */
	CFG_IS_CONF_QUOTA_ID_VALID is_conf_quota_id_valid; /*!< @see CFG_IS_CONF_QUOTA_ID_VALID */
	CFG_IS_CONF_INFO_COMPLETE is_conf_info_complete; /*!< @see CFG_IS_CONF_INFO_COMPLETE */
	
} CFG_FUNCTIONS;


/** @brief validates that the given virtual function has been set, i.e. not NULL.
Assert if function is invalid, and return an error for non-debug versions */
#define CFG_WRAPPER_VALIDATE_VIRTUAL_FUNCTION(stat, func) \
	if(!func){ \
	XDEBUG_ASSERT_ZERO("function not defined"); \
	XERR_RAISE(stat, X_ERROR);}

/** @brief Validate function call before calling the function */
#define CFG_WRAPPER_CALL_VIRTUAL_FUNCTION(stat, func)	\
	CFG_WRAPPER_VALIDATE_VIRTUAL_FUNCTION(stat, func) \
	stat = func

/** @brief validates that the given virtual function has NOT been set, i.e. it is NULL.
Assert if function is valid, and return an error for non-debug versions */
#define CFG_WRAPPER_VALIDATE_NON_EXISTANT_VIRTUAL_FUNCTION(stat, func) \
	if(func){ \
	XDEBUG_ASSERT_ZERO("function already defined"); \
	XERR_RAISE(stat, X_ERROR);}

/** @brief Validate function call before setting the function in the function_table */
#define CFG_WRAPPER_SET_VIRTUAL_FUNCTION(stat, func, func_to_set)	\
	CFG_WRAPPER_VALIDATE_NON_EXISTANT_VIRTUAL_FUNCTION(stat, func) \
	func = func_to_set;

/*****************************************************************************\
  \Constants
\*****************************************************************************/

/*****************************************************************************\
  \Variables
\*****************************************************************************/

/** @brief The wrapped configurator functions */
static CFG_FUNCTIONS function_table;

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/

/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/

PUBFUNC XSTATUS CFG_WRP_Init(void)
{
	memset(&function_table, 0, sizeof(function_table));
	return X_OK;	
}

PUBFUNC XSTATUS CFG_WRP_Term(void)
{
	memset(&function_table, 0, sizeof(function_table));
	return X_OK;	
}

PUBFUNC XSTATUS CFG_WRP_IsConfTypeValid(_in_		XRCM_CONFLICT_TYPE	conflict_type,
										_in_		CONFLICT_INFO	*p_info)
{
	XDEBUG_DEFINE_FUNC(CFG_WRP_IsConfTypeValid)
	XSTATUS stat = X_OK;

	CFG_WRAPPER_CALL_VIRTUAL_FUNCTION(stat, function_table.is_conf_type_valid)(conflict_type, p_info);

	XDEBUG_EXIT_POINT;
	return stat;
}

PUBFUNC XSTATUS CFG_WRP_IsConfStrategyValid(_in_		XRCM_STRATEGY_VAL	strategy,
											_in_		CONFLICT_INFO	*p_info)
{
	XDEBUG_DEFINE_FUNC(CFG_WRP_IsConfStrategyValid)
	XSTATUS stat = X_OK;

	CFG_WRAPPER_CALL_VIRTUAL_FUNCTION(stat, function_table.is_conf_strategy_valid)(strategy, p_info);

	XDEBUG_EXIT_POINT;
	return stat;
}


PUBFUNC XSTATUS CFG_WRP_IsConfProgramIdValid(_in_	XPROGRAM_ID			program_id,
											 _in_		CONFLICT_INFO	*p_info)
{
	XDEBUG_DEFINE_FUNC(CFG_WRP_IsConfProgramIdValid)
	XSTATUS stat = X_OK;

	CFG_WRAPPER_CALL_VIRTUAL_FUNCTION(stat, function_table.is_conf_program_id_valid)(program_id, p_info);

	XDEBUG_EXIT_POINT;
	return stat;
}


PUBFUNC XSTATUS CFG_WRP_IsConfLiveSourceValid(_in_	XLOCATOR			*p_source,
											  _in_	CONFLICT_INFO	*p_info)
{
	XDEBUG_DEFINE_FUNC(CFG_WRP_IsConfLiveSourceValid)
	XSTATUS stat = X_OK;

	CFG_WRAPPER_CALL_VIRTUAL_FUNCTION(stat, function_table.is_conf_live_source_valid)(p_source, p_info);

	XDEBUG_EXIT_POINT;
	return stat;
}


PUBFUNC XSTATUS CFG_WRP_IsConfLiveDestValid(_in_		XLOCATOR			*p_dest,
										_in_		CONFLICT_INFO	*p_info)
{
	XDEBUG_DEFINE_FUNC(CFG_WRP_IsConfLiveDestValid)
	XSTATUS stat = X_OK;

	CFG_WRAPPER_CALL_VIRTUAL_FUNCTION(stat, function_table.is_conf_live_dest_valid)(p_dest, p_info);

	XDEBUG_EXIT_POINT;
	return stat;
}


PUBFUNC XSTATUS CFG_WRP_IsConfLiveStrategyValid(_in_		XULONG				live_strategy,
												_in_		CONFLICT_INFO	*p_info)
{
	XDEBUG_DEFINE_FUNC(CFG_WRP_IsConfLiveStrategyValid)
	XSTATUS stat = X_OK;

	CFG_WRAPPER_CALL_VIRTUAL_FUNCTION(stat, function_table.is_conf_live_strategy_valid)(live_strategy, p_info);

	XDEBUG_EXIT_POINT;
	return stat;
}


PUBFUNC XSTATUS CFG_WRP_IsConfLivePriorityValid(_in_		E_JOB_PRIORITY	priority,
												_in_		CONFLICT_INFO	*p_info)
{
	XDEBUG_DEFINE_FUNC(CFG_WRP_IsConfLivePriorityValid)
	XSTATUS stat = X_OK;

	CFG_WRAPPER_CALL_VIRTUAL_FUNCTION(stat, function_table.is_conf_live_priority_valid)(priority, p_info);

	XDEBUG_EXIT_POINT;
	return stat;
}


PUBFUNC XSTATUS CFG_WRP_IsConfLiveTunerValid(_in_		int					specific_physical_tuner,
											 _in_		CONFLICT_INFO	*p_info)
{
	XDEBUG_DEFINE_FUNC(CFG_WRP_IsConfLiveTunerValid)
	XSTATUS stat = X_OK;

	CFG_WRAPPER_CALL_VIRTUAL_FUNCTION(stat, function_table.is_conf_live_tuner_valid)(specific_physical_tuner, p_info);

	XDEBUG_EXIT_POINT;
	return stat;
}


PUBFUNC XSTATUS CFG_WRP_IsConfQuotaIdValid(_in_		XQUOTA_ID			quota_id,
										   _in_		CONFLICT_INFO	*p_info)
{
	XDEBUG_DEFINE_FUNC(CFG_WRP_IsConfQuotaIdValid)
	XSTATUS stat = X_OK;

	CFG_WRAPPER_CALL_VIRTUAL_FUNCTION(stat, function_table.is_conf_quota_id_valid)(quota_id, p_info);

	XDEBUG_EXIT_POINT;
	return stat;
}


PUBFUNC XSTATUS CFG_WRP_IsConfInfoComplete(_in_		CONFLICT_INFO	*p_info)
{
	XDEBUG_DEFINE_FUNC(CFG_WRP_IsConfInfoComplete)
	XSTATUS stat = X_OK;

	CFG_WRAPPER_CALL_VIRTUAL_FUNCTION(stat, function_table.is_conf_info_complete)(p_info);

	XDEBUG_EXIT_POINT;
	return stat;
}


/*****************************************************************************/
/* Setting wrapped functions section										 */
/*****************************************************************************/

PUBFUNC XSTATUS CFG_WRP_SetIsConfTypeValid(_in_ CFG_IS_CONF_TYPE_VALID func)
{
	XDEBUG_DEFINE_FUNC(CFG_WRP_SetIsConfTypeValid)
	XSTATUS stat = X_OK;

	CFG_WRAPPER_SET_VIRTUAL_FUNCTION(stat, function_table.is_conf_type_valid, func);

	XDEBUG_EXIT_POINT;
	return stat;
}

PUBFUNC XSTATUS CFG_WRP_SetIsConfStrategyValid(_in_ CFG_IS_CONF_STRATEGY_VALID func)
{
	XDEBUG_DEFINE_FUNC(CFG_WRP_SetIsConfStrategyValid)
	XSTATUS stat = X_OK;

	CFG_WRAPPER_SET_VIRTUAL_FUNCTION(stat, function_table.is_conf_strategy_valid, func);

	XDEBUG_EXIT_POINT;
	return stat;
}

PUBFUNC XSTATUS CFG_WRP_SetIsConfProgramIdValid(_in_ CFG_IS_CONF_PROGRAM_ID_VALID func)
{
	XDEBUG_DEFINE_FUNC(CFG_WRP_SetIsConfProgramIdValid)
	XSTATUS stat = X_OK;

	CFG_WRAPPER_SET_VIRTUAL_FUNCTION(stat, function_table.is_conf_program_id_valid, func);

	XDEBUG_EXIT_POINT;
	return stat;
}

PUBFUNC XSTATUS CFG_WRP_SetIsConfLiveSourceValid(_in_ CFG_IS_CONF_LIVE_SOURCE_VALID func)
{
	XDEBUG_DEFINE_FUNC(CFG_WRP_SetIsConfLiveSourceValid)
	XSTATUS stat = X_OK;

	CFG_WRAPPER_SET_VIRTUAL_FUNCTION(stat, function_table.is_conf_live_source_valid, func);

	XDEBUG_EXIT_POINT;
	return stat;
}

PUBFUNC XSTATUS CFG_WRP_SetIsConfLiveDestValid(_in_ CFG_IS_CONF_LIVE_DEST_VALID func)
{
	XDEBUG_DEFINE_FUNC(CFG_WRP_SetIsConfLiveDestValid)
	XSTATUS stat = X_OK;

	CFG_WRAPPER_SET_VIRTUAL_FUNCTION(stat, function_table.is_conf_live_dest_valid, func);

	XDEBUG_EXIT_POINT;
	return stat;
}

PUBFUNC XSTATUS CFG_WRP_SetIsConfLiveStrategyValid(_in_ CFG_IS_CONF_LIVE_STRATEGY_VALID func)
{
	XDEBUG_DEFINE_FUNC(CFG_WRP_SetIsConfLiveStrategyValid)
	XSTATUS stat = X_OK;

	CFG_WRAPPER_SET_VIRTUAL_FUNCTION(stat, function_table.is_conf_live_strategy_valid, func);

	XDEBUG_EXIT_POINT;
	return stat;
}

PUBFUNC XSTATUS CFG_WRP_SetIsConfLivePriorityValid(_in_ CFG_IS_CONF_LIVE_PRIORITY_VALID func)
{
	XDEBUG_DEFINE_FUNC(CFG_WRP_SetIsConfLivePriorityValid)
	XSTATUS stat = X_OK;

	CFG_WRAPPER_SET_VIRTUAL_FUNCTION(stat, function_table.is_conf_live_priority_valid, func);

	XDEBUG_EXIT_POINT;
	return stat;
}

PUBFUNC XSTATUS CFG_WRP_SetIsConfLiveTunerValid(_in_ CFG_IS_CONF_LIVE_TUNER_VALID func)
{
	XDEBUG_DEFINE_FUNC(CFG_WRP_SetIsConfLiveTunerValid)
	XSTATUS stat = X_OK;

	CFG_WRAPPER_SET_VIRTUAL_FUNCTION(stat, function_table.is_conf_live_tuner_valid, func);

	XDEBUG_EXIT_POINT;
	return stat;
}

PUBFUNC XSTATUS CFG_WRP_SetIsConfQuotaIdValid(_in_ CFG_IS_CONF_QUOTA_ID_VALID func)
{
	XDEBUG_DEFINE_FUNC(CFG_WRP_SetIsConfQuotaIdValid)
	XSTATUS stat = X_OK;

	CFG_WRAPPER_SET_VIRTUAL_FUNCTION(stat, function_table.is_conf_quota_id_valid, func);

	XDEBUG_EXIT_POINT;
	return stat;
}

PUBFUNC XSTATUS CFG_WRP_SetIsConfInfoComplete(_in_	CFG_IS_CONF_INFO_COMPLETE func)
{
	XDEBUG_DEFINE_FUNC(CFG_WRP_SetIsConfInfoComplete)
	XSTATUS stat = X_OK;

	CFG_WRAPPER_SET_VIRTUAL_FUNCTION(stat, function_table.is_conf_info_complete, func);

	XDEBUG_EXIT_POINT;
	return stat;
}


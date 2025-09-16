/*****************************************************************************\
  Copyright (C) 2004  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  \Implementation details: This file defines the RCM configurator interface.
  Configurators are project specific entities that allow customizing FW and
  generic plugin functionality with project specific behavior.

  The file presents API for setting and getting a set of FW customization functions
  that are expected to be implemented by project-specific configurators. The entire
  set of functions is expected to be implemented entirely.

\*****************************************************************************/

#ifndef _FW_CONFIGURATOR_FUNCS_H_
#define _FW_CONFIGURATOR_FUNCS_H_

/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */


/* project include files */
#include "xtv1_037.h"
#include "rcm.h"
#include "rcm_proj_defs.h"

/*****************************************************************************\
  \Definitions
\*****************************************************************************/

/*===========================================================================*/
typedef XSTATUS (*CFG_IS_CONF_TYPE_VALID)(_in_		XRCM_CONFLICT_TYPE	conflict_type,
										  _in_		CONFLICT_INFO	*p_info);
/*!<
  \Description: Returns X_OK conflict type is valid for p_info, XRCM_ERR_INVALID_PARAMS otherwise.
				See precondition for XRCM_SetConflictType for validity.
  \Parameters:
      \- conflict_type : conflict type to set
	  \- p_info : Conflict info accumulated up to this point
  \Returns: X_OK or XRCM_ERR_INVALID_PARAMS
\*===========================================================================*/

/*===========================================================================*/
typedef XSTATUS (*CFG_IS_CONF_STRATEGY_VALID)(_in_		XRCM_STRATEGY_VAL	strategy,
											  _in_		CONFLICT_INFO	*p_info);
/*!<
  \Description: Returns X_OK if strategy is valid for p_info, XRCM_ERR_INVALID_PARAMS otherwise.
				See precondition for XRCM_SetConflictStrategy for validity.
  \Parameters:
      \- strategy : conflict strategy to set
	  \- p_info : Conflict info accumulated up to this point
  \Returns: X_OK or XRCM_ERR_INVALID_PARAMS
\*===========================================================================*/

/*===========================================================================*/
typedef XSTATUS (*CFG_IS_CONF_PROGRAM_ID_VALID)(_in_	XPROGRAM_ID			program_id,
											_in_		CONFLICT_INFO	*p_info);
/*!<
  \Description: Returns X_OK if it is valid to set program_id for p_info, XRCM_ERR_INVALID_PARAMS otherwise.
				See precondition for XRCM_SetProgramId for validity.
  \Parameters:
      \- program_id : program_id to set
	  \- p_info : Conflict info accumulated up to this point
  \Returns: X_OK or XRCM_ERR_INVALID_PARAMS
\*===========================================================================*/

/*===========================================================================*/
typedef XSTATUS (*CFG_IS_CONF_LIVE_SOURCE_VALID)(_in_	XLOCATOR			*p_source,
											 _in_	CONFLICT_INFO	*p_info);
/*!<
  \Description: Returns X_OK if it is valid to set source xlocator for p_info, XRCM_ERR_INVALID_PARAMS otherwise.
				See precondition for XRCM_SetLiveSource for validity.
  \Parameters:
      \- p_source : source xlocator to set
	  \- p_info : Conflict info accumulated up to this point
  \Returns: X_OK or XRCM_ERR_INVALID_PARAMS
\*===========================================================================*/

/*===========================================================================*/
typedef XSTATUS (*CFG_IS_CONF_LIVE_DEST_VALID)(_in_		XLOCATOR			*p_dest,
										   _in_		CONFLICT_INFO	*p_info);
/*!<
  \Description: Returns X_OK if it is valid to set destination xlocator for p_info, XRCM_ERR_INVALID_PARAMS otherwise.
				See precondition for XRCM_SetLiveDestination for validity.
  \Parameters:
      \- p_dest : destination xlocator to set
	  \- p_info : Conflict info accumulated up to this point
  \Returns: X_OK or XRCM_ERR_INVALID_PARAMS
\*===========================================================================*/

/*===========================================================================*/
typedef XSTATUS (*CFG_IS_CONF_LIVE_STRATEGY_VALID)(_in_		XULONG				live_strategy,
											   _in_		CONFLICT_INFO	*p_info);
/*!<
  \Description: Returns X_OK if it is valid to set a live strategy for p_info, XRCM_ERR_INVALID_PARAMS otherwise.
				See precondition for XRCM_SetLiveStrategy for validity.
  \Parameters:
      \- live_strategy : Live strategy to set
	  \- p_info : Conflict info accumulated up to this point
  \Returns: X_OK or XRCM_ERR_INVALID_PARAMS
\*===========================================================================*/

/*===========================================================================*/
typedef XSTATUS (*CFG_IS_CONF_LIVE_PRIORITY_VALID)(_in_	E_JOB_PRIORITY	priority,
											  _in_		CONFLICT_INFO	*p_info);
/*!<
  \Description: Returns X_OK if it is valid to set a live priority for p_info, XRCM_ERR_INVALID_PARAMS otherwise.
				See precondition for XRCM_SetLivePriority for validity.
  \Parameters:
      \- priority : Live priority to set
	  \- p_info : Conflict info accumulated up to this point
  \Returns: X_OK or XRCM_ERR_INVALID_PARAMS
\*===========================================================================*/

/*===========================================================================*/
typedef XSTATUS (*CFG_IS_CONF_LIVE_TUNER_VALID)(_in_		int					specific_physical_tuner,
											_in_		CONFLICT_INFO	*p_info);
/*!<
  \Description: Returns X_OK if it is valid to set a specific tuner for p_info, XRCM_ERR_INVALID_PARAMS otherwise.
				See precondition for XRCM_SetSpecificTuner for validity.
  \Parameters:
      \- specific_physical_tuner : Specific tuner to set
	  \- p_info : Conflict info accumulated up to this point
  \Returns: X_OK or XRCM_ERR_INVALID_PARAMS
\*===========================================================================*/

/*===========================================================================*/
typedef XSTATUS (*CFG_IS_CONF_QUOTA_ID_VALID)(_in_		XQUOTA_ID			quota_id,
										  _in_		CONFLICT_INFO	*p_info);
/*!<
  \Description: Returns X_OK if it is valid to set a target quota for p_info, XRCM_ERR_INVALID_PARAMS otherwise.
				See precondition for XRCM_SetTargetQuota for validity.
  \Parameters:
      \- quota_id : Quota ID to set
	  \- p_info : Conflict info accumulated up to this point
  \Returns: X_OK or XRCM_ERR_INVALID_PARAMS
\*===========================================================================*/

/*===========================================================================*/
typedef XSTATUS (*CFG_IS_CONF_QUOTA_PART_HANDLE_VALID)(_in_		XQUOTA_PART_HANDLE quota_part_handle,
										  _in_		CONFLICT_INFO	*p_info);
/*!<
  \Description: Returns X_OK if it is valid to set a target quota part handle for p_info, XRCM_ERR_INVALID_PARAMS otherwise.
				See precondition for XRCM_SetTargetPartHandle for validity.
  \Parameters:
      \- quota_part_handle : Quota PART HANDLE to set
	  \- p_info : Conflict info accumulated up to this point
  \Returns: X_OK or XRCM_ERR_INVALID_PARAMS
\*===========================================================================*/

/*===========================================================================*/

typedef XSTATUS (*CFG_IS_CONF_INFO_COMPLETE)(_in_		CONFLICT_INFO	*p_info);
/*!<
  \Description: Returns X_OK if conflict info is complete, i.e. all necessary parameters 
				have been set according to conflict type, see also definition of
				XRCM_CONFLICT_TYPE. Returns XRCM_ERR_INVALID_PARAMS if some parameters
				were not defined.
  \Parameters:
	  \- p_info : Conflict info to check
  \Returns: X_OK or XRCM_ERR_INVALID_PARAMS
\*===========================================================================*/

/*===========================================================================*/
typedef XSTATUS (*CFG_GET_MEM_BUFFER)(_out_ void	**p_buffer,
									  _out_ int		*p_size);
/*!<
	\Description: Returns a memory buffer for RCM Memory Allocator use
	\Parameters:
		\- p_buffer - reference to memory buffer
		\- p_size - buffer size in bytes
	\Returns: X_OK if successful or other value if error
\*===========================================================================*/

typedef struct _FW_CONFIG_FUNCS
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
    CFG_IS_CONF_QUOTA_PART_HANDLE_VALID is_conf_quota_part_handle_valid;/*!< @see CFG_IS_CONF_QUOTA_PART_HANDLE_VALID*/
	CFG_IS_CONF_INFO_COMPLETE is_conf_info_complete; /*!< @see CFG_IS_CONF_INFO_COMPLETE */
	CFG_GET_MEM_BUFFER get_mem_buffer; /*!< @see CFG_GET_MEM_BUFFER */

} FW_CONFIG_FUNCS;

/* Enumeration of runtime profile flags that can be indicated whether they are
active or not by the configurator. Flags in this enum are used by FW, plug-ins 
may define their own extension for this enum. */
typedef enum _FW_CONFIG_FLAG{
	/* dummy first value */
	E_FW_CONFIG_FLAG_UNDEF = 0,

	/* Profile supports monitoring whether a conflict is expected to effect a
	job in the future */
	E_FW_CONFIG_FLAG_JOB_MONITORING,

	/* Dummy last value */
	E_FW_CONFIG_FLAG_LAST

} FW_CONFIG_FLAG;

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/


/*===========================================================================*/
PUBFUNC XSTATUS FW_CFG_FUNCS_Get(_out_ FW_CONFIG_FUNCS **p_funcs_addr);
/*!<
  \Description: Returns the set of functions previously set by the configurator.
				All of the functions in the returned set are non-null.
  \Parameters: 
	  \- p_funcs_addr : Address of a pointer which will be set to the returned function set
  \Returns: X_OK or X_ERROR if the set of functions wasn't registered yet.
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS FW_CFG_FUNCS_Set(_in_ FW_CONFIG_FUNCS *p_funcs);
/*!<
  \Description: Registers a set of functions. Intended to be used by project-specific configurators.
				All registered functions must be non-null.
  \Parameters: 
	  \- p_funcs : Pointer to the function set to register.
  \Returns: X_OK or other XSTATUS values if some error occurred
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XBOOL FW_CFG_FUNCS_GetConfigFlagState(_in_ int flag);
/*!<
	\Description: Returns the value of given config flag
	\Parameters: 
		\- flag : Flag to read, those flags can be included in FW_CONFIG_FLAG
			enum or the extension defined by the plug-ins.
	\Returns: The state of the flag, XTRUE or XFALSE
\*===========================================================================*/


#endif /* _FW_CONFIGURATOR_FUNCS_H_ */

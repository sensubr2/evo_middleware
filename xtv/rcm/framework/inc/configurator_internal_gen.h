/*****************************************************************************\
  Copyright (C) 2004  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  \Implementation details: This file defines the RCM configurator interface.
  Configurators are project specific entitites that allow tweaking FW and
  generic plugin functionality with project specific behavior.

  Configurators are expected to implement the set of function typedefs in the 
  Definitions section. If it does not implement a function that is later called 
  it will cause an assert.

  The functions themselves are called through wrappers defined in configurator_wrapper.h
  and never directly.

  This file also presents API for registering prototyped functions with the wrapper.

\*****************************************************************************/

#ifndef _CONFIGURATOR_INTERNAL_H_
#define _CONFIGURATOR_INTERNAL_H_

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
  \Description: See CFG_WRP_IsConfTypeValid
\*===========================================================================*/

/*===========================================================================*/
typedef XSTATUS (*CFG_IS_CONF_STRATEGY_VALID)(_in_		XRCM_STRATEGY_VAL	strategy,
											  _in_		CONFLICT_INFO	*p_info);
/*!<
  \Description: See CFG_WRP_IsConfStrategyValid
\*===========================================================================*/

/*===========================================================================*/
typedef XSTATUS (*CFG_IS_CONF_PROGRAM_ID_VALID)(_in_	XPROGRAM_ID			program_id,
											_in_		CONFLICT_INFO	*p_info);
/*!<
  \Description: See CFG_WRP_IsConfProgramIdValid
\*===========================================================================*/

/*===========================================================================*/
typedef XSTATUS (*CFG_IS_CONF_LIVE_SOURCE_VALID)(_in_	XLOCATOR			*p_source,
											 _in_	CONFLICT_INFO	*p_info);
/*!<
  \Description: See CFG_WRP_IsConfLiveSourceValid
\*===========================================================================*/

/*===========================================================================*/
typedef XSTATUS (*CFG_IS_CONF_LIVE_DEST_VALID)(_in_		XLOCATOR			*p_dest,
										   _in_		CONFLICT_INFO	*p_info);
/*!<
  \Description: See CFG_WRP_IsConfLiveDestValid
\*===========================================================================*/

/*===========================================================================*/
typedef XSTATUS (*CFG_IS_CONF_LIVE_STRATEGY_VALID)(_in_		XULONG				live_strategy,
											   _in_		CONFLICT_INFO	*p_info);
/*!<
  \Description: See CFG_WRP_IsConfLiveStrategyValid
\*===========================================================================*/

/*===========================================================================*/
typedef XSTATUS (*CFG_IS_CONF_LIVE_PRIORITY_VALID)(_in_		E_JOB_PRIORITY		priority,
											  _in_		CONFLICT_INFO	*p_info);
/*!<
  \Description: See CFG_WRP_IsConfLivePriorityValid
\*===========================================================================*/

/*===========================================================================*/
typedef XSTATUS (*CFG_IS_CONF_LIVE_TUNER_VALID)(_in_		int					specific_physical_tuner,
											_in_		CONFLICT_INFO	*p_info);
/*!<
  \Description: See CFG_WRP_IsConfLiveTunerValid
\*===========================================================================*/

/*===========================================================================*/
typedef XSTATUS (*CFG_IS_CONF_QUOTA_ID_VALID)(_in_		XQUOTA_ID			quota_id,
										  _in_		CONFLICT_INFO	*p_info);
/*!<
  \Description: See CFG_WRP_IsConfQuotaIdValid
\*===========================================================================*/

/*===========================================================================*/
typedef XSTATUS (*CFG_IS_CONF_INFO_COMPLETE)(_in_		CONFLICT_INFO	*p_info);
/*!<
  \Description: See CFG_WRP_IsConfInfoComplete
\*===========================================================================*/

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/

/*===========================================================================*/
PUBFUNC XSTATUS CFG_WRP_Init(void);
/*!<
  \Description: Performs project specific initializations, e.g. registering 
				configurator functions that are used by FW and plugins.
  \Parameters: void
  \Returns: X_OK or other XSTATUS values if some error occurred
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS CFG_WRP_Term(void);
/*!<
  \Description: Terminates the configurator (TBD what this exactly means).
  \Parameters: void
  \Returns: X_OK or other XSTATUS values if some error occurred
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS CFG_WRP_SetIsConfTypeValid(_in_ CFG_IS_CONF_TYPE_VALID func);
/*!<
  \Description: Registers func with the configurator wrapper layer.
  It is considered an error to overwrite this function.
  \Parameters:
	  \- func : function to register
  \Returns: X_OK or other XSTATUS values if some error occurred
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS CFG_WRP_SetIsConfStrategyValid(_in_ CFG_IS_CONF_STRATEGY_VALID func);
/*!<
  \Description: Registers func with the configurator wrapper layer.
  It is considered an error to overwrite this function.
  \Parameters:
	  \- func : function to register
  \Returns: X_OK or other XSTATUS values if some error occurred
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS CFG_WRP_SetIsConfProgramIdValid(_in_ CFG_IS_CONF_PROGRAM_ID_VALID func);
/*!<
  \Description: Registers func with the configurator wrapper layer.
  It is considered an error to overwrite this function.
  \Parameters:
	  \- func : function to register
  \Returns: X_OK or other XSTATUS values if some error occurred
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS CFG_WRP_SetIsConfLiveSourceValid(_in_ CFG_IS_CONF_LIVE_SOURCE_VALID func);
/*!<
  \Description: Registers func with the configurator wrapper layer.
  It is considered an error to overwrite this function.
  \Parameters:
	  \- func : function to register
  \Returns: X_OK or other XSTATUS values if some error occurred
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS CFG_WRP_SetIsConfLiveDestValid(_in_ CFG_IS_CONF_LIVE_DEST_VALID func);
/*!<
  \Description: Registers func with the configurator wrapper layer.
  It is considered an error to overwrite this function.
  \Parameters:
	  \- func : function to register
  \Returns: X_OK or other XSTATUS values if some error occurred
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS CFG_WRP_SetIsConfLiveStrategyValid(_in_ CFG_IS_CONF_LIVE_STRATEGY_VALID func);
/*!<
  \Description: Registers func with the configurator wrapper layer.
  It is considered an error to overwrite this function.
  \Parameters:
	  \- func : function to register
  \Returns: X_OK or other XSTATUS values if some error occurred
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS CFG_WRP_SetIsConfLivePriorityValid(_in_ CFG_IS_CONF_LIVE_PRIORITY_VALID func);
/*!<
  \Description: Registers func with the configurator wrapper layer.
  It is considered an error to overwrite this function.
  \Parameters:
	  \- func : function to register
  \Returns: X_OK or other XSTATUS values if some error occurred
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS CFG_WRP_SetIsConfLiveTunerValid(_in_ CFG_IS_CONF_LIVE_TUNER_VALID func);
/*!<
  \Description: Registers func with the configurator wrapper layer.
  It is considered an error to overwrite this function.
  \Parameters:
	  \- func : function to register
  \Returns: X_OK or other XSTATUS values if some error occurred
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS CFG_WRP_SetIsConfQuotaIdValid(_in_ CFG_IS_CONF_QUOTA_ID_VALID func);
/*!<
  \Description: Registers func with the configurator wrapper layer.
  It is considered an error to overwrite this function.
  \Parameters:
	  \- func : function to register
  \Returns: X_OK or other XSTATUS values if some error occurred
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS CFG_WRP_SetIsConfInfoComplete(_in_	CFG_IS_CONF_INFO_COMPLETE func);
/*!<
  \Description: Registers func with the configurator wrapper layer.
  It is considered an error to overwrite this function.
  \Parameters:
	  \- func : function to register
  \Returns: X_OK or other XSTATUS values if some error occurred
\*===========================================================================*/

#endif /* _CONFIGURATOR_INTERNAL_H_ */

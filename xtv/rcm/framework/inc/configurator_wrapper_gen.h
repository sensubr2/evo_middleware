/*****************************************************************************\
  Copyright (C) 2004  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  \Implementation details: This file defines an interface that wraps the configurator
  functionality defined in configurator.h
  A wrapper layer was defined to allow setting and re-setting functionality by 
  the project specific configurators and to validate that a function is registered
  before calling it.

\*****************************************************************************/

#ifndef _CONFIGURATOR_WRAPPER_H_
#define _CONFIGURATOR_WRAPPER_H_

/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */


/* project include files */
#include "configurator.h"
#include "rcm_common.h"

/*****************************************************************************\
  \Definitions
\*****************************************************************************/

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/

/*===========================================================================*/
PUBFUNC XSTATUS CFG_WRP_IsConfTypeValid(_in_		XRCM_CONFLICT_TYPE	conflict_type,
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
PUBFUNC XSTATUS CFG_WRP_IsConfStrategyValid(_in_		XRCM_STRATEGY_VAL	strategy,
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
PUBFUNC XSTATUS CFG_WRP_IsConfProgramIdValid(_in_	XPROGRAM_ID			program_id,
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
PUBFUNC XSTATUS CFG_WRP_IsConfLiveSourceValid(_in_	XLOCATOR			*p_source,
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
PUBFUNC XSTATUS CFG_WRP_IsConfLiveDestValid(_in_		XLOCATOR			*p_dest,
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
PUBFUNC XSTATUS CFG_WRP_IsConfLiveStrategyValid(_in_		XULONG				live_strategy,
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
PUBFUNC XSTATUS CFG_WRP_IsConfLivePriorityValid(_in_	E_JOB_PRIORITY	priority,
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
PUBFUNC XSTATUS CFG_WRP_IsConfLiveTunerValid(_in_		int					specific_physical_tuner,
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
PUBFUNC XSTATUS CFG_WRP_IsConfQuotaIdValid(_in_		XQUOTA_ID			quota_id,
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
PUBFUNC XSTATUS CFG_WRP_IsConfInfoComplete(_in_		CONFLICT_INFO	*p_info);
/*!<
  \Description: Returns X_OK if conflict info is complete, i.e. all necessary parameters 
				have been set according to conflict type, see also definition of
				XRCM_CONFLICT_TYPE. Returns XRCM_ERR_INVALID_PARAMS if some parameters
				were not defined.
  \Parameters:
	  \- p_info : Conflict info to check
  \Returns: X_OK or XRCM_ERR_INVALID_PARAMS
\*===========================================================================*/

#endif /* _CONFIGURATOR_WRAPPER_H_ */

/*****************************************************************************\
  Copyright (C) 2004  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  \Implementation details: This file defines the RCM configurator interface.
  Configurators are project specific entitites that allow customizing FW and
  generic plugin functionality with project specific behavior.

  The file presents API for setting and getting a set of FW customization functions
  that are expected to be implemented by project-specific configurators. The entire
  set of functions is expected to be implemented entirely.

\*****************************************************************************/

#ifndef _PLG_CONFIGURATOR_FUNCS_H_
#define _PLG_CONFIGURATOR_FUNCS_H_

/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */


/* project include files */
#include "xtv1_037.h"
#include "rcm.h"
#include "rcm_proj_defs.h"
#include "disk_resource_instance.h"
#include "disk_imm_conf.h"
#include "rcm_common.h"
#include "obc_views.h"
#include "fw_configurator_funcs.h"

/*****************************************************************************\
  \Definitions
\*****************************************************************************/

/*===========================================================================*/
typedef XSTATUS (*CFG_GET_DISK_ASSIGNMENT_STRATEGY)(
					_in_		XRCM_JOB_HANDLE				job_handle, 
					_in_		RCM_USE_TYPE				use_type,
					_out_		DISK_ASSIGNMENT_STRATEGY	*p_assignment_strategy);
/*!<
  \Description: Returns the DISK_ASSIGNMENT_STRATEGY for the given job and use type.
				See definition of DISK_ASSIGNMENT_STRATEGY for more details.
  \Parameters:
	  \- job_handle : Job which requires the given use type
	  \- use_type : Disk use type required by job
	  \- p_assignment_strategy : See description
  \Returns: X_OK or XRCM_ERR_INVALID_PARAMS
\*===========================================================================*/

/*===========================================================================*/
typedef XSTATUS (*CFG_GET_DISK_IMMEDIATE_RESOLUTION_STRATEGY)(
					_out_		E_DISK_IMM_RESOLUTION_STRATEGY	*p_resolution_strategy);
/*!<
  \Description: Returns E_DISK_IMM_RESOLUTION_STRATEGY for the given job handle.
				See definition of DISK_ASSIGNMENT_STRATEGY for more details.
  \Parameters:
	  \- p_resolution_strategy : See description
  \Returns: X_OK or other XSTATUS values in case of error
\*===========================================================================*/

/*===========================================================================*/
typedef XSTATUS (*CFG_GET_LOCATOR_STATUS)(_in_	XLOCATOR		*locator,
										 _out_	LOCATOR_STATUS	*p_locator_status);
/*!<
  \Description: Returns ther locator status. See LOCATOR_STATUS definition.
  \Parameters:
	  \- locator : the locator to check
	  \- locator_status: 
  \Returns: X_OK or other XSTATUS values in case of error
\*===========================================================================*/

/*===========================================================================*/
typedef XBOOL (*CFG_IS_VIEW_TYPE_RELEVANT)(_in_	RCM_VIEW_ID	view_id);
/*!<
  \Description: Indicates whether the view with the specified ID is relevant to
				the run-time profile.
  \Parameters:
      \- view_id : ID of view type
  \Returns: XTRUE if view is relevant and XFALSE otherwise.
\*===========================================================================*/

/*===========================================================================*/
typedef XSTATUS (*CFG_GET_OBC_DESCRIPTION_TABLE)(_out_ OBC_DESCRIPTION	**p_table_ref,
												 _out_ XULONG			*p_table_size);
/*!<
  \Description: Returns the OBC description table relevant for current run-time
				profile.
  \Parameters:
      \- p_table_ref : reference to OBC description table
	  \- p_table_size : the number of rows in the table 
  \Returns: X_OK if successful or other XSTATUS value if error.
\*===========================================================================*/

typedef struct _PLG_CONFIG_FUNCS
{

	CFG_GET_DISK_ASSIGNMENT_STRATEGY get_disk_assignment_strategy; /*!< @see CFG_GET_DISK_ASSIGNMENT_STRATEGY */
	CFG_GET_DISK_IMMEDIATE_RESOLUTION_STRATEGY get_disk_immediate_resolution_strategy; /*!< @see CFG_GET_DISK_IMMEDIATE_RESOLUTION_STRATEGY */
	CFG_GET_LOCATOR_STATUS get_locator_status; /*!< @see CFG_GET_LOCATOR_STATUS */
	CFG_IS_VIEW_TYPE_RELEVANT is_view_type_relevant; /*!< @see CFG_IS_VIEW_TYPE_RELEVANT */
	CFG_GET_OBC_DESCRIPTION_TABLE get_obc_description_table; /*!< @see CFG_GET_OBC_DESCRIPTION_TABLE */

} PLG_CONFIG_FUNCS;

/* plug-ins extension for runtime profile flags */
typedef enum _PLG_CONFIG_FLAG{
	/* dummy first value */
	E_PLG_CONFIG_FLAG_UNDEF = E_FW_CONFIG_FLAG_LAST,

	/* Run-time profile supports FG/BG recording jobs */
	E_PLG_CONFIG_FLAG_FG_BG_SUPPORT,

	/* Run-time profile supports a single EPG instance */
	E_PLG_CONFIG_FLAG_SINGLE_EPG,

	/* Run-time profile that promises the safety of live jobs using business
	rules. For instance, 3-BG constraint results that in system with 4 tuners 
	there are always two available tuners for live jobs */
	E_PLG_CONFIG_FLAG_PROMISED_LIVE_SAFETY,

	/* Run-time profile that supports third tuner for push recording (Astro) */ 
	E_PLG_CONFIG_FLAG_3RD_TUNER_FOR_PUSH,

	E_PLG_CONFIG_FLAG_TBR_SHARING,

	/* requirements for URCM */
	E_PLG_CONFIG_FLAG_UNIFIED_RCM,

	/* Dummy last vlaue */
	E_PLG_CONFIG_FLAG_LAST

} PLG_CONFIG_FLAG;

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/


/*===========================================================================*/
PUBFUNC XSTATUS PLG_CFG_FUNCS_Get(_out_ PLG_CONFIG_FUNCS **p_funcs_addr);
/*!<
  \Description: Returns the set of functions previously set by the configurator.
				All of the functions in the returned set are non-null.
  \Parameters: 
	  \- p_funcs_addr : Address of a pointer which will be set to the returned function set
  \Returns: X_OK or X_ERROR if the set of functions wasn't registered yet.
\*===========================================================================*/

#endif /* _PLG_CONFIGURATOR_FUNCS_H_ */

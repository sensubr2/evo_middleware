/*****************************************************************************\
  Copyright (C) 2004  : NDS Ltd.
  
  P R O P R I E T A R Y        C O N F I D E N T I A L
  
  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.
  
  ===========================================================================
  \Purpose: An interface for Conflict Factories.
  Conflict Factory is a pure virtual class, implemented by the 
  specific Conflict Factories.

  The Conflict Factory provides functionality for creating and destroying 
  Conflict objects, and determines whether or not given Conflict information is
  relevant to the conflict types it manages.
  
\*****************************************************************************/


#ifndef _CONFLICT_FACTORY_H_
#define _CONFLICT_FACTORY_H_

/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */


/* project include files */
#include "rcm.h"
#include "rcm_common.h"
#include "conflict_private.h"
#include "array_list.h"

/*****************************************************************************\
  \Definitions
\*****************************************************************************/
#define CF_NAME_LENGTH	(20)
/*===========================================================================*/
typedef XSTATUS (*IS_NEW_CONF_REQUIRED) (
	_in_	CONFLICT_FACTORY		*p_conf_factory,
	_in_	EXTENDED_CONFLICT_INFO	*p_info,
	_out_	XBOOL					*p_is_new_conf_required);
/*!<
	\Description: Tells whether a new conflict is need to be built considering
	given info.
	\Parameters: 
		\- p_conflict_factory :
		\- p_info : Conflict information
		\- p_is_new_conf_required : result
\Returns: X_OK or XERROR
\*===========================================================================*/

/* The prototype for a conflict factory. Contains the set of virtual functions
each factory should implement */
struct _CONFLICT_FACTORY
{
	/* a virtual function */ 
	IS_NEW_CONF_REQUIRED	is_new_conf_required;

	/* container for conflicts */
	ARRAY_LIST				*p_conflicts_al;

	/* conflict virtual table for all conflicts of this factory */
	CONFLICT_VIRTUAL_TABLE	conflict_vt;

	/* factory name */
	XCHAR					name[CF_NAME_LENGTH];
};


/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/


/*===========================================================================*/
PUBFUNC XSTATUS CF_GetConflict (
		_in_		CONFLICT_FACTORY		*p_conf_factory,
		_in_		CONFLICT_INFO		*p_info,
		_in_		XCLIENT_ID				client,
		_out_		XRCM_CONFLICT_HANDLE	*p_conflict_handle);
/*!<
  \Description: Implements the GetConflict call from 37. Returns a conflict
  object if the provided info is relevant and a conflict situation exists.
  \Parameters: 
	  \- p_conf_factory : The conflict factory that is asked to return 
						  a conflict handle.
      \- p_info : Information regarding the reason for which a conflict 
				  is created.
	  \- client : The client that opened the conflict.
      \- p_conflict_handle : The conflict handle of the 
  \Returns: X_OK or XERROR
\*===========================================================================*/


/*===========================================================================*/
PUBFUNC XSTATUS CF_Notify(
		_in_		CONFLICT_FACTORY			*p_conf_factory,
		_in_		EXTENDED_CONFLICT_INFO		*p_info);
/*!<
  \Description: Notify the factory with given info. This is called after all
  opened conflicts registered with CM API are updated. So The factory needs to
  check if its conflicts are still open and whether to create new ones.
  \Parameters: 
	  \- p_conf_factory : 
      \- p_info :
  \Returns: X_OK or XERROR
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS CF_ConflictUnregistered(
	_in_ CONFLICT_FACTORY	*p_conf_factory,
	_in_ CONFLICT			*p_conflict);
/*!<
	\Description: : Notifies the conflict factory that one of its conflicts 
	was unregistered from CM_API. This may indicate that the conflict is closed
	and can be destroyed.
	\Parameters: 
	\- p_conf_factory : The conflict factory that is asked to release 
	a conflict handle.
	\- p_info :
	\Returns: X_OK or XERROR
\*===========================================================================*/


#endif /* _CONFLICT_FACTORY_H_ */

/*****************************************************************************\
Copyright (C) 2004  : NDS Ltd.

P R O P R I E T A R Y        C O N F I D E N T I A L

The copyright of this document is vested in NDS Ltd. without whose prior
written permission its contents must not be published,adapted
or reproduced in any form or disclosed or issued to any third party.

===========================================================================
\Purpose: The purpose of this module is to manage RCM contexts.
		  Each context has its own OBC and related views, contexts differ 
		  from each other in job properties values and resources allocation.
		  RCM Context can be the real RCM or a simulation environment.	
		  Contexts form a stack. The real context is the stack root
		  and each new context is opened from current context. Previous context
		  becomes the active one upon closing the current context. 
		  Contexts manager client can ask to change the current context
		  explicitly to the current context parent or child.

\*****************************************************************************/

#ifndef _CONTEXTS_MANAGER_H_
#define _CONTEXTS_MANAGER_H_

/*****************************************************************************\
\Include files
\*****************************************************************************/

/* system include files */

/* project include files */
#include "rcm.h"
#include "rcm_common.h"
#include "observed_container.h"


/*****************************************************************************\
\Definitions
\*****************************************************************************/
/* Reference point type of a cloned job */
typedef enum {
	E_CTX_REF_POINT_CLEAN,	/* start resource assignment from clean */
	E_CTX_REF_POINT_CURRENT /* copy resource assignment from last context */
} CONTEXT_REF_POINT;


/* Contexts switch mode */
typedef enum {
	E_CTX_ACTIVATION_MODE_NORMAL,	 /* current context is activated */
	E_CTX_ACTIVATION_MODE_INTER_CTX  /* during switch between contexts */
} CONTEXT_ACTIVATION_MODE;



/*****************************************************************************\
\Functions prototypes
\*****************************************************************************/

/*===========================================================================*/
PUBFUNC XSTATUS RCM_CONTEXT_Init(void);
/*!<
	\Description: Called on boot to init contexts data, including creation of
				  all obcs and views. 
				  Opens the default context(the 'real' context).
	\Parameters: None
	\Returns: Success or failure
\*===========================================================================*/


/*===========================================================================*/
PUBFUNC XSTATUS RCM_CONTEXT_Open(
						_in_	int									jobs_num,
						_in_	OBC_READ_ITERATOR					itr,
						_in_	RCM_RESOURCE_USES_ASSIGNMENT_SET 	*p_resources,
						_in_	RCM_CLIENT_HANDLE					client,
						_in_	CONTEXT_REF_POINT					ref_point);
/*!<
	\Description: Opens a new contexts and activates it as the active context.
	\Parameters:
		\ jobs_num: number of jobs in the OBC of the new context
		\ itr:	Iterator to the jobs in the current context which are also 
				relevant for the new context. NOT closed by contexts managed.
		\ p_resources: N\A yet
		\ client: The client to be notified about RCM required instructions.
		\ ref_point: the type of the resource reference point for the new client
					 whether on context reset should be cleaned or set to the
					 previous context allocation.
	\Returns: Success or failure
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS RCM_CONTEXT_Close(void);
/*!<
	\Description: Closes the current context and activates the previous context
				  in the stack.
	\Parameters: None
	\Returns: Success or failure
\*===========================================================================*/


/*===========================================================================*/
PUBFUNC XSTATUS RCM_CONTEXT_SwitchToParent(void);
/*!<
	\Description: Sets the current context parent as the activate context.
	\Parameters: None
	\Returns:	 Success or failure
\*===========================================================================*/


/*===========================================================================*/
PUBFUNC XSTATUS RCM_CONTEXT_SwitchToChild(void);
/*!<
	\Description: Sets the current context child as the activate context. 
				(must be called after RCM_CONTEXT_SwitchToParent in order to 
				restore contexts original status.
	\Parameters: None
	\Returns:	 Success or failure
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS RCM_CONTEXT_ResetCurrentContext(void);
/*!<
	\Description: Resets the current context to its initial reference point.
				  Jobs propeties are restored to the values of the previous 
				  context.Resources allocation is either cleaned (if refefernce
				  point type is E_CTX_REF_POINT_CLEAN) or restored to the 
				  allocation of previous context (if E_CTX_REF_POINT_CURRENT)
	\Parameters: None
	\Returns:	 Success or failure
\*===========================================================================*/


/*===========================================================================*/
PUBFUNC XSTATUS RCM_CONTEXT_ResetJob(_in_ 	XRCM_JOB_HANDLE	job);
/*!<
	\Description: Resets the status of a sepcific job in the current context
				  to its initial reference point.
	\Parameters: 
	\Returns:	 Success or failure (if called for the default context etc.)
\*===========================================================================*/


/*===========================================================================*/
PUBFUNC XSTATUS RCM_CONTEXT_GetResources(
				_out_	RCM_RESOURCE_USES_ASSIGNMENT_SET	**p_resources_addr);

/*!<
	\Description: 
	\Parameters: 
	\Returns:
\*===========================================================================*/


/*===========================================================================*/
PUBFUNC XSTATUS RCM_CONTEXT_GetCurrentOBC(_out_ OBC *p_obc);
/*!<
	\Description: returns reference to the current OBC.
	\Parameters: 
		\- p_obc: the current OBC reference
	\Returns:
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS RCM_CONTEXT_IsRCMOnDefaultContext(void);
/*!<
	\Description: Returns if RCM is running on default context.
	\Parameters: None		
	\Returns: XTRUE - If RCM is on default context, XFALSE otherwise
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS RCM_CONTEXT_GetOBCbyIndex(_in_  int obcIdx,
										  _out_ OBC *p_obc);
/*!<
	\Description: returns OBC reference of the requested OBC index.
	\Parameters: 
		\- obcIdx: index of an OBC
		\- p_obc: reference to the OBC
	\Returns:	 Success or failure
\*===========================================================================*/


#endif /* _CONTEXTS_MANAGER_H*/

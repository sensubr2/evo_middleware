/*****************************************************************************\
Copyright (C) 2004  : NDS Ltd.

P R O P R I E T A R Y        C O N F I D E N T I A L

The copyright of this document is vested in NDS Ltd. without whose prior
written permission its contents must not be published,adapted
or reproduced in any form or disclosed or issued to any third party.

===========================================================================
\Purpose: This module purpose is to provide references to OBC Views instances.
The module accesses obc_views module in order to retrieve the description 
of the views and then builds mapping of the views identifiers and their 
instances. 

In the Views Manager context there are two kinds of views:
Shared Views: Views that are multipled for each OBC, and activated upon init 
			  for the default OBC. 
Private Views: Views that are built but not activated. Can have concurrent
			   instances in the current OBC only.

\*****************************************************************************/

#ifndef _VIEWS_MANAGER_H_
#define _VIEWS_MANAGER_H_

/*****************************************************************************\
\Include files
\*****************************************************************************/

/* system include files */

/* project include files */
#include "rcm_common.h"

/*****************************************************************************\
\Definitions
\*****************************************************************************/
typedef XUSHORT VIEW_REFERENCE_FLAGS;

typedef struct _VIEW_REFERENCE{
	OBC_VIEW	view;
	VIEW_REFERENCE_FLAGS	inner_data;
}VIEW_REFERENCE;

/*****************************************************************************\
\Functions prototypes
\*****************************************************************************/

/*===========================================================================*/
PUBFUNC XSTATUS VIEWS_MANAGER_CreateViews(void);
/*!<
	\Description: Initializes the views manager with the given OBC and views
	table. Creates all views and enables the shared views.
	\Parameters: 
		\- p_views_list: list of view's descriptions. The list size is of the 
		size of the views ids list.
	\Returns:
\*===========================================================================*/


/*===========================================================================*/
PUBFUNC XSTATUS VIEWS_MANAGER_GetViewReference(
	_in_	RCM_VIEW_ID		id,
	_out_	VIEW_REFERENCE	**p_view_ref_addr);
/*!<
	\Description: points the given pointer so it will refer to a view refernce
	of the given type. If no free instances exist it is considered error.
	\Parameters: 
		\- id:
		\- p_view_ref_addr:
	\Returns: X_OK or XERROR. If error address is null.
\*===========================================================================*/


/*===========================================================================*/
PUBFUNC XSTATUS VIEWS_MANAGER_ReleaseViewReference(
	_in_ VIEW_REFERENCE	*p_view_ref);
/*!<
	\Description: release the given reference.
	\Parameters: 
		\- p_view_ref:
	\Returns:
\*===========================================================================*/


/*===========================================================================*/
PUBFUNC XSTATUS VIEWS_MANAGER_GetViewsChainContents(
	_in_	int					chain_size,
	_in_	RCM_VIEW_ID			*views_ids_list,
	_in_	void				**views_data_list,
	_in_	XBOOL				tail_size_only,
	_in_	int					handles_max_size,
	_out_	OBC_OBJECT_HANDLE	*p_handles_list,
	_out_	int					*p_handles_size,
	_out_	int					*p_tail_size);
/*!<
	\Description: service add-in of the views manager. Builds views chain out
	of the given views ids and the appropriate provided data. The chain is a
	set of views that the parent of the first is a shared view, then each
	view is the parent of its following view. As result the function returns up
	to the first handles_max_size items from the last view in the chain and the 
	size of the last view for comparison. It is also enables to get only the
	size of the view and save the handles copying. In such a case no buffer is 
	needed for the handles.
	The first view in the chain must be a shared view, it can also be the 
	default view. It is also possible to have chain which contains only one 
	view in such a case the view must be shared.
	\Parameters: 
		\- chain_size		: the size of views_ids_list and views_data_list.
		\- views_ids_list	: ids of views.
		\- views_data_list	: data for enabling views.
		\- tail_size_only	: if XTRUE only p_tail_size is valid.
		\- handles_max_size	: max number of returned handles.
		\- p_handles_list	: buffer for handles.
		\- p_handles_size	: actual number of returned handles.
		\- p_tail_size		: size of the tail view for comparison.
	\Returns: X_OK or X_ERROR if any error occured.
\*===========================================================================*/


/*===========================================================================*/
PUBFUNC XSTATUS VIEWS_MANAGER_SetCurrentOBC (_in_ int obcIdx);
/*!<
	\Description: Sets the index of the current active OBC
	\Parameters: 
		\- obcIdx: current OBC index
	\Returns:
\*===========================================================================*/


#endif

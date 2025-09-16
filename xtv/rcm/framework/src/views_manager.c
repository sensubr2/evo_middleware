/*****************************************************************************\
Copyright (C) 2004  : NDS Ltd.

P R O P R I E T A R Y        C O N F I D E N T I A L

The copyright of this document is vested in NDS Ltd. without whose prior
written permission its contents must not be published,adapted
or reproduced in any form or disclosed or issued to any third party.

===========================================================================
\Implementation details: This module is responsible for creating all OBCs
						 and views of RCM environment, and for activating
						 the relevant ones when requested.

===========================================================================
VSS file:    $Workfile: $    $Revision: $
VSS last change:    $Author: $    $Date: $    $Modtime: $

\*****************************************************************************/

/*****************************************************************************\
\Include files
\*****************************************************************************/
/* system include files */


/* project include files */
#include "xdebug_ng.h"
#include "rcm_common.h"
#include "obc_views.h"
#include "views_manager.h"
#include "contexts_manager.h"

/*****************************************************************************\
\Definitions
\*****************************************************************************/

XDEBUG_DEFINE_FILE("views_manager.c", RCM)

typedef enum _F_VIEW_REFERENCE_FLAG{
	F_VIEW_REFERENCE_FLAG_NONE		= 0,
	F_VIEW_REFERENCE_FLAG_USED		= 0x1,
	F_VIEW_REFERENCE_FLAG_SHARED	= 0x2,
	F_VIEW_REFERENCE_FLAG_ENABLING	= 0x4,
	F_VIEW_REFERENCE_FLAG_ENABLED	= 0x8
}F_VIEW_REFERENCE_FLAG;

#define VIEWS_MANAGER_ILLEGAL_IDX	(-10)

#define MIN(a,b)	(((a)<(b)) ? (a) : (b))

/* an array of views instances */
typedef struct _SHARED_VIEWS_REFS_LIST{
	VIEW_REFERENCE references[VIEWS_MANAGER_MAX_SHARED_VIEWS];
} SHARED_VIEWS_REFS_LIST;

/*****************************************************************************\
	\Private Functions Declarations
\*****************************************************************************/

PRVFUNC XSTATUS EnableSharedView(_in_ RCM_VIEW_ID view_id);

/*****************************************************************************\
	\Variables
\*****************************************************************************/

/* buffer of instances of private views.
   Each view type can have more than one instance starting from
   first_instances[E_RCM_VIEW_ID_X]. The number of used instances for this
   view type is retrieved by view_instances_num in the view description  */

static VIEW_REFERENCE	private_views_list[RCM_MAX_VIEWS_INSTANCES];

/* shared views are created for each OBC.
   This two dimensional array keeps the shared views of each OBC */

static SHARED_VIEWS_REFS_LIST	shared_views_matrix[RCM_MAX_OBCS];

/* first_instances points to the first instance of each view type
	for private view - points into private_views_list
	for shared view - points into the first row of shared_views_table,
					  to access other OBCs instances add OBC offset */

static int first_instances[E_RCM_VIEW_ID_LAST];

/* needed to access to current OBC view instances in the shared views table */
static int	currentOBCIndex = -1;

/* tables for init */
static OBC obc_refs[RCM_MAX_OBCS];
static int num_contexts = -1;


/*****************************************************************************\
\Public Functions Bodies
\*****************************************************************************/


/*===========================================================================*/
PUBFUNC XSTATUS VIEWS_MANAGER_CreateViews(void)
{
	XDEBUG_DEFINE_FUNC(Init)

	XSTATUS					stat = X_OK;
	OBC_DESCRIPTION			*p_obc_desc = XNULL;
	VIEW_DESCRIPTION		*p_view_desc = XNULL;
	RCM_VIEW_ID				view_id;
	VIEW_REFERENCE			*p_view_ref;
	int						shared_lastUsedInstance = 0;
	int						private_lastUsedInstance = 0;
	int						view_size;
	int						instance_idx;
	int						num_instances;
	int						i;
	int						obc_sizes[RCM_MAX_OBCS];

	/* inner data structures init */
	for(i = 0 ; i < E_RCM_VIEW_ID_LAST ; ++i)
	{
		first_instances[i] = VIEWS_MANAGER_ILLEGAL_IDX;
	}

	stat = OBC_VIEWS_GetNumberOfOBCs(&num_contexts);
	XERR_OK_AB(stat);

	for(i = 0 ; i < num_contexts ; ++i)
	{
		stat = RCM_CONTEXT_GetOBCbyIndex (i, &obc_refs[i]);
		XERR_OK_AB(stat);

		stat = OBC_VIEWS_GetOBCDescription(i, &p_obc_desc);
		XERR_OK_AB(stat);

		obc_sizes[i] = p_obc_desc->max_items;
	}

	/* init the default view */
    private_views_list[E_RCM_DEFAULT_VIEW_ID].view = XNULL;
	private_views_list[E_RCM_DEFAULT_VIEW_ID].inner_data
											  = F_VIEW_REFERENCE_FLAG_NONE;
	private_views_list[E_RCM_DEFAULT_VIEW_ID].inner_data
											  |= F_VIEW_REFERENCE_FLAG_ENABLED;

	/* although default view has only one reference set it in first_instances
   	array for common code to all views */
	first_instances[E_RCM_DEFAULT_VIEW_ID] = private_lastUsedInstance;

	++private_lastUsedInstance;

	/* build the views */
	for ( view_id = (RCM_VIEW_ID)(E_RCM_DEFAULT_VIEW_ID + 1);
		  view_id < E_RCM_VIEW_ID_LAST;
		  view_id++ )
	{
		stat = OBC_VIEWS_GetViewDescription(view_id, &p_view_desc);
		XERR_OK_AB(stat);

		/* Some of the cells in views descriptions table may be null and it is O.K.*/
		if( p_view_desc == XNULL)
		{
			first_instances[view_id] = VIEWS_MANAGER_ILLEGAL_IDX;
			continue;
		}

		if(p_view_desc->is_shared)
		{
			num_instances = num_contexts;
		}
		else
		{
			num_instances = p_view_desc->view_instances_num;
		}

		/* loop for each instance/context */
		for(instance_idx = 0 ; instance_idx < num_instances ; ++instance_idx)
		{
			if(p_view_desc->is_shared)
			{
				XDEBUG_ASSERT(
					shared_lastUsedInstance < VIEWS_MANAGER_MAX_SHARED_VIEWS);
				p_view_ref = &shared_views_matrix[instance_idx].
					references[shared_lastUsedInstance];

				view_size =
					MIN(obc_sizes[instance_idx], p_view_desc->max_items);

				p_view_ref->inner_data = F_VIEW_REFERENCE_FLAG_SHARED;

				if(instance_idx == 0)
				{
					first_instances[view_id] = shared_lastUsedInstance;
				}
			}
			else
			{
				XDEBUG_ASSERT(
					private_lastUsedInstance < RCM_MAX_VIEWS_INSTANCES);
				p_view_ref = &private_views_list[private_lastUsedInstance];

				p_view_ref->inner_data = F_VIEW_REFERENCE_FLAG_NONE;

				view_size = p_view_desc->max_items;

				if(instance_idx == 0)
				{
					first_instances[view_id] = private_lastUsedInstance;
				}

                /* moving entry point after each instance */
				++private_lastUsedInstance;
			}

			/* creating the view */
			stat = OBC_CreateView(
				view_size,
				p_view_desc->max_iterators,
				p_view_desc->filter_func,
				p_view_desc->compare_func,
				p_view_desc->obc_view_type,
				p_view_desc->obc_view_profile,
				p_view_desc->data_size,
				((p_view_desc->is_shared)? XFALSE : XTRUE) /* if shared prevent disable */,
				&p_view_ref->view);
			XERR_OK_AB(stat);
		}/* end loop for each instance/context */

		if(p_view_desc->is_shared)
		{
			/* moving entry point for each shared view */
			++shared_lastUsedInstance;
		}
	}

	for ( view_id = (RCM_VIEW_ID)(E_RCM_DEFAULT_VIEW_ID + 1);
		view_id < E_RCM_VIEW_ID_LAST ;
		view_id++)
	{
		stat = OBC_VIEWS_GetViewDescription(view_id, &p_view_desc);
		XERR_OK_AB(stat);

		/* Some of the cells in views descriptions table may be null and
		it is O.K.*/
		if( p_view_desc == XNULL)
		{
			continue;
		}

		/* if this view is shared but not enabled yet, enable it */
		if(p_view_desc->is_shared)
		{
			stat = EnableSharedView(view_id);
			XERR_OK_AB(stat);
		}
	}


	XDEBUG_EXIT_POINT;

	return stat;
}


/*===========================================================================*/
PUBFUNC XSTATUS VIEWS_MANAGER_GetViewReference(
	_in_   RCM_VIEW_ID		id,
	_out_  VIEW_REFERENCE	**p_view_ref_addr)
{
	XDEBUG_DEFINE_FUNC(VIEWS_MANAGER_GetViewReference)

	XSTATUS				stat = X_OK;
	VIEW_DESCRIPTION	*p_description = XNULL;
	VIEW_REFERENCE		*p_ref;
	int					i;   /* general index */

	XDEBUG_ASSERT(p_view_ref_addr);
	XDEBUG_ASSERT(id >= 0);
	XDEBUG_ASSERT(id < E_RCM_VIEW_ID_LAST);

	/* safe init */
	*p_view_ref_addr = XNULL;

	/* there is no limitation to number of references to default view */
	if ( id == E_RCM_DEFAULT_VIEW_ID )
	{
		*p_view_ref_addr = &private_views_list[first_instances[id]];
		return X_OK;
	}

	stat = OBC_VIEWS_GetViewDescription(id, &p_description);
	XERR_OK_AB(stat);

	if(!p_description)
	{
		XDEBUG_ASSERT_ZERO("view id not defined for project");
		XERR_RAISE(stat, X_ERROR);
	}

	XDEBUG_ASSERT(first_instances[id] >= 0);

	if(p_description->is_shared)
	{
		XDEBUG_ASSERT(currentOBCIndex >= 0);

		p_ref = &shared_views_matrix[currentOBCIndex].
			references[first_instances[id]];
	}
	else
	{
		p_ref = &private_views_list[first_instances[id]];

		for (i = 0; i < p_description->view_instances_num; i++)
		{
			if((p_ref->inner_data & F_VIEW_REFERENCE_FLAG_USED) == 0)
			{
				(p_ref->inner_data) |= F_VIEW_REFERENCE_FLAG_USED;
				break;
			}

			/* move p_ref to next instance */
			++p_ref;
		}

		if(i == p_description->view_instances_num )
		{
			/* no free instance was found */
            XDEBUG_LOW_REPORT_1(0u, "id %d", id);
            XDEBUG_ASSERT_ZERO("instance not available");
			XERR_RAISE(stat, X_ERROR); /* for nondebug version */
		}
	}

	*p_view_ref_addr = p_ref;

	XDEBUG_EXIT_POINT;

	if(stat != X_OK)
	{
		*p_view_ref_addr = XNULL;
	}

	return stat;
}

/*===========================================================================*/
PUBFUNC XSTATUS VIEWS_MANAGER_ReleaseViewReference(
						_in_ VIEW_REFERENCE	*p_view_ref)
{
	/* XDEBUG_DEFINE_FUNC(VIEWS_MANAGER_ReleaseViewReference) */

	/* turning off used bit */
	p_view_ref->inner_data &= ~F_VIEW_REFERENCE_FLAG_USED;
	return X_OK;
}

/*===========================================================================*/
PUBFUNC XSTATUS VIEWS_MANAGER_GetViewsChainContents(
	_in_	int					chain_size,
	_in_	RCM_VIEW_ID			*views_ids_list,
	_in_	void				**views_data_list,
	_in_	XBOOL				tail_size_only,
	_in_	int					handles_max_size,
	_out_	OBC_OBJECT_HANDLE	*p_handles_list,
	_out_	int					*p_handles_size,
	_out_	int					*p_tail_size)
{
	XDEBUG_DEFINE_FUNC(VIEWS_MANAGER_GetViewsChainContents)

	/* status values for exception handling */
	XSTATUS stat = X_OK;

	XSTATUS	ref_stat[MAX_VIEWS_CHAIN_LENGTH];
	XSTATUS	enable_stat[MAX_VIEWS_CHAIN_LENGTH];
	XSTATUS itr_stat = X_ERROR;

	/* OBC references */
	OBC					obc;
	VIEW_REFERENCE		*references[MAX_VIEWS_CHAIN_LENGTH];
	OBC_READ_ITERATOR	itr = XNULL;
	OBC_VIEW			parent_view;

	/* general variables */
	int		i;
	XBOOL	is_dirty;

	XDEBUG_ASSERT(chain_size <= MAX_VIEWS_CHAIN_LENGTH);

	/* result values init */
	if(p_handles_size)
	{
		/* in tail size only mode this is null */
		*p_handles_size = 0;
	}
	*p_tail_size	= 0;

	/* init of status tables */
	for(i = 0 ; i < chain_size ; ++i)
	{
		ref_stat[i] = X_ERROR;
		enable_stat[i] = X_ERROR;
	}

	/* get OBC reference */
	stat = RCM_CONTEXT_GetOBCbyIndex(currentOBCIndex, &obc);
	XERR_OK_AB(stat);

	/* activate views chain */
	for(i = 0 ;  i < chain_size ; ++i)
	{
		/* ensuring id validity */
		XERR_AB(views_ids_list[i] >= 0 &&
			views_ids_list[i] < E_RCM_VIEW_ID_LAST);

		/* get view's reference */
		ref_stat[i] = VIEWS_MANAGER_GetViewReference(
			views_ids_list[i], &(references[i]) );
		stat = ref_stat[i];
		XERR_OK_AB(stat);

		/* for the first view skip the enable process */
		if(i == 0)
		{
			/* ensure first view is shared or the default view */
			XDEBUG_ASSERT( (views_ids_list[i] == E_RCM_DEFAULT_VIEW_ID) ||
				( references[i]->inner_data & F_VIEW_REFERENCE_FLAG_SHARED) );
			continue;
		}

		/* set view's parent */
		parent_view = references[i-1]->view;

		/* enable the view */
		enable_stat[i] = OBC_View_Enable(references[i]->view, obc,
										 parent_view, views_data_list[i]);
		stat = enable_stat[i];
		XERR_OK_AB(stat);
	}

	/* change i back to the last view index */
	--i;

	/* open iterator over the last view */
	itr_stat = OBC_View_GetIterator(obc, references[i]->view, &itr);
	XERR_OK_AB(stat = itr_stat);

	stat = OBC_Iterator_GetSize(itr, p_tail_size);
	XERR_OK_AB(stat);

	if(!tail_size_only)
	{
		/* read handles into result buffer */
		stat = OBC_Iterator_GetNext(itr, handles_max_size, p_handles_list,
			p_handles_size, &is_dirty);
		XERR_OK_AB(stat);
	}

	XDEBUG_EXIT_POINT;

	/* close iterator */
	if(itr_stat == X_OK)
	{
		OBC_View_ReleaseIterator(itr);
	}

	/* disable views and release references from last to first */
	for(i = chain_size - 1 ; i >= 0 ; --i)
	{
		if(enable_stat[i] == X_OK)
		{
			OBC_View_Disable(references[i]->view);
		}

		if(ref_stat[i] == X_OK)
		{
			VIEWS_MANAGER_ReleaseViewReference(references[i]);
		}
	}
	return stat;
}


/*===========================================================================*/
PUBFUNC XSTATUS VIEWS_MANAGER_SetCurrentOBC (_in_ int obcIdx )
{
	currentOBCIndex = obcIdx;
	return X_OK;
}



/*****************************************************************************\
\Private Functions Bodies
\*****************************************************************************/

/*****************************************************************************/
PRVFUNC XSTATUS EnableSharedView(_in_ RCM_VIEW_ID view_id)
{
	XDEBUG_DEFINE_FUNC(EnableSharedView)

	XSTATUS				stat = X_OK;
	RCM_VIEW_ID			parent_id;
	VIEW_DESCRIPTION	*p_view_desc;
	VIEW_REFERENCE		*p_parent_view_ref;
	VIEW_REFERENCE		*p_view_ref;
	int					context_idx;

	if(view_id == E_RCM_DEFAULT_VIEW_ID)
	{
		return stat;
	}

	p_view_ref = &shared_views_matrix[0].
		references[first_instances[view_id]];

	if(p_view_ref->inner_data &
		(F_VIEW_REFERENCE_FLAG_ENABLING|F_VIEW_REFERENCE_FLAG_ENABLED))
	{
		return stat;
	}

	/* mark that this view is enabling process setting the view ref in
	0 context */
	p_view_ref->inner_data |= F_VIEW_REFERENCE_FLAG_ENABLING;

	/* find the view's parent */
	stat = OBC_VIEWS_GetViewDescription(view_id, &p_view_desc);
	XERR_OK_AB(stat);

	if(!p_view_desc)
	{
		return stat;
	}

	parent_id = p_view_desc->parent_id;

	if(parent_id != E_RCM_DEFAULT_VIEW_ID)
	{
		p_parent_view_ref = &shared_views_matrix[0].
			references[first_instances[parent_id]];

		/* if the parent is in enabling process there is a cycle in the shared
		views graph, deserves an assert */
		XDEBUG_ASSERT(!(p_parent_view_ref->inner_data &
			F_VIEW_REFERENCE_FLAG_ENABLING));

		/* if the parent is not enabled yet, now is the time */
		if(!(p_parent_view_ref->inner_data & F_VIEW_REFERENCE_FLAG_ENABLED))
		{
			/* recursive call */
			stat = EnableSharedView(parent_id);
			XERR_OK_AB(stat);
		}
	}

	for(context_idx = 0 ; context_idx < num_contexts ; ++context_idx)
	{
		p_view_ref = &shared_views_matrix[context_idx].
			references[first_instances[view_id]];

		p_parent_view_ref = &private_views_list[0];
		if(parent_id != E_RCM_DEFAULT_VIEW_ID)
		{
			p_parent_view_ref = &shared_views_matrix[context_idx].
				references[first_instances[parent_id]];
		}

		/* enable the view */
		stat = OBC_View_Enable(
			p_view_ref->view,
			obc_refs[context_idx],
			p_parent_view_ref->view,
			p_view_desc->default_data);
		XERR_OK_AB(stat);

		XDEBUG_LOW_REPORT_2(0u, "enabled view id %d in context %d",
			view_id, context_idx);

		/* toggle off enabling process flag */
		p_view_ref->inner_data &= ~F_VIEW_REFERENCE_FLAG_ENABLING;

		/* toggle on enabled flag */
		p_view_ref->inner_data |= F_VIEW_REFERENCE_FLAG_ENABLED;
	}

	XDEBUG_EXIT_POINT;

	return stat;
}

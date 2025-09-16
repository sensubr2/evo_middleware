/*****************************************************************************\
  Copyright (C) 2004  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  \Implementation details: This file contains observed container views, i.e.
  subsets of jobs according to filter and optional comparator functions.
  See all_OBCviews for the views created in this file.
  See observed_container.h for more details about views.


  ===========================================================================
  VSS file:    $Workfile: $    $Revision: $
  VSS last change:    $Author: $    $Date: $    $Modtime: $

\*****************************************************************************/


/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */
#include <stdlib.h> /* for qsort */
#ifdef ENABLE_LP64_SUPPORT
#include <stdint.h>
#endif
/* project include files */
#include "xdebug_ng.h"
#include "obc_views.h"
#include "job.h" /* for pois */
#include "watcher.h"
#include "tdate.h" /* for current time */

/*****************************************************************************\
  \Definitions
\*****************************************************************************/
XDEBUG_DEFINE_FILE("fw_obc_views.c", RCM)

#define INFINITE_TIME	((XULONG)0xffffffff)

/*****************************************************************************\
  \Constants
\*****************************************************************************/

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/
PRVFUNC	XBOOL WatcherFilter(
								_in_        OBC_OBJECT          obj,
                                _in_        void                *p_data);

PRVFUNC XSTATUS SortPOIs(_in_out_  POI		**p_poi_list,
						 _in_	   int		list_len);

PRVFUNC int ComparePOI (_in_ const void *element1,
                        _in_ const void *element2);

PRVFUNC int WatcherComparator(
							  _in_ const OBC_OBJECT		lhs_obj,
							  _in_ const OBC_OBJECT		rhs_obj,
							  _in_ void					*p_data);
PRVFUNC	XSTATUS	GetMinimalRelevantPoi(
						_in_	POI_SET			*p_poi_set,
						_in_	XULONG			current_time,
						_out_	POI				*p_poi);
/*****************************************************************************\
  \Variables
\*****************************************************************************/

/* Next 2 lines is only for warning removal 'unused variable'*/
extern char		*p_rcm_un_used_var;
extern XULONG	rcm_un_used_var;

/* map between view IDs and view descriptions. The view ID is the index in
the array and the value is a pointer to the description */
static VIEW_DESCRIPTION *view_ids_map[E_RCM_VIEW_ID_LAST];

/* points to either FW or project OBC description */
static OBC_DESCRIPTION *obc_map[RCM_MAX_OBCS];
static int	obcs_num;

/* All views required for queries on jobs.
   Note that Parent views must be declared before their descendants */

static VIEW_DESCRIPTION fw_views_table[] = {
	{
	    E_RCM_VIEW_JOBS_FOR_WATCHER,     	/* Global ID of this view */
		1,									/* max items */
		1,									/* max concurrent open iterators */
		WatcherFilter,						/* filter function */
		WatcherComparator,					/* Comparator */
		E_OBC_VIEW_TYPE_DYNAMIC,			/* View type */
        E_OBC_VIEW_PROFILE_LEAST_N,		/* View profile */
		sizeof(WATCHER_VIEW_DATA),			/* Data size */
		1,									/* view instances num */
		XFALSE,								/* shared */
		XNULL,								/* Default data */
		E_RCM_DEFAULT_VIEW_ID				/* parent view */
	}
};

static int fw_views_table_size =  sizeof(fw_views_table)/sizeof(fw_views_table[0]);

static OBC_DESCRIPTION *fw_obc_table = XNULL;
static int fw_obc_table_size = 0;

static int initializer = 0;

/*****************************************************************************\
  \Public Functions bodies
\*****************************************************************************/

/*===========================================================================*/
PUBFUNC XSTATUS	OBC_VIEWS_SetSpecificOBCs(
	_in_ OBC_DESCRIPTION	*p_obcsDesc,
										  _in_ int				proj_obcs_size)
{
	XDEBUG_DEFINE_FUNC(OBC_VIEWS_SetSpecificViews)

	/* index for iterating over views tables */
	int		obc_idx;

	/* ensuring size restrictions */
	XDEBUG_ASSERT(proj_obcs_size + obcs_num <= RCM_MAX_OBCS);

	/* iteration over specific views table */
	for(obc_idx = 0 ; obc_idx < proj_obcs_size ; obc_idx++)
	{
		XDEBUG_ASSERT(obcs_num < RCM_MAX_OBCS);
		XDEBUG_ASSERT(obc_map[obcs_num] == XNULL);

		obc_map[obcs_num] = &p_obcsDesc[obc_idx];

		++obcs_num;
	}
	
	return X_OK;
}

/*===========================================================================*/
PUBFUNC XSTATUS	OBC_VIEWS_SetSpecificViews(
	_in_ VIEW_DESCRIPTION	*p_viewsDesc,
										   _in_ int				proj_views_size)
{
	XDEBUG_DEFINE_FUNC(OBC_VIEWS_SetSpecificViews)

	/* index for iterating over views tables */
	int		view_idx;

	/* ensuring size restrictions */
	XDEBUG_ASSERT((proj_views_size + fw_views_table_size) <= E_RCM_VIEW_ID_LAST);

	/* iteration over specific views table */
	for(view_idx = 0 ; view_idx < proj_views_size ; view_idx++)
	{
		XDEBUG_ASSERT(p_viewsDesc[view_idx].id >= 0);
		XDEBUG_ASSERT(p_viewsDesc[view_idx].id < E_RCM_VIEW_ID_LAST);
		XDEBUG_ASSERT(view_ids_map[p_viewsDesc[view_idx].id] == XNULL);
		
		view_ids_map[p_viewsDesc[view_idx].id] = &p_viewsDesc[view_idx];
	}
	
	return X_OK;

}

/*===========================================================================*/
PUBFUNC XSTATUS	OBC_VIEWS_Init(void)
{
	XDEBUG_DEFINE_FUNC(OBC_VIEWS_Init)

	/* index for iterating over views tables */
	int	view_idx;
	int obc_idx;

	/* Reset the static global variables.*/
	obcs_num = 0;
	fw_obc_table_size = 0;
	initializer = 0;

	/* init of views mapping table */
	for(view_idx = 0 ; view_idx < E_RCM_VIEW_ID_LAST ; ++view_idx)
	{
		view_ids_map[view_idx] = XNULL;
	}

	/* setting fw views mappings */
	for(view_idx = 0 ; view_idx < fw_views_table_size ; view_idx++)
	{
		XDEBUG_ASSERT(fw_views_table[view_idx].id >= 0);
		XDEBUG_ASSERT(fw_views_table[view_idx].id < E_RCM_VIEW_ID_LAST);
		XDEBUG_ASSERT(view_ids_map[fw_views_table[view_idx].id] == XNULL);

		view_ids_map[fw_views_table[view_idx].id] = &fw_views_table[view_idx];
	}

	/* init of obcs mapping table */
	for(obc_idx = 0 ; obc_idx < RCM_MAX_OBCS ; obc_idx++)
	{
		obc_map[obc_idx] = XNULL;
}
	
	/* iteration over FW views table */
	for(obc_idx = 0 ; obc_idx < fw_obc_table_size ; obc_idx++)
	{
		XDEBUG_ASSERT(obcs_num < RCM_MAX_OBCS);
		XDEBUG_ASSERT(obc_map[obcs_num] == XNULL);

		obc_map[obcs_num] = &fw_obc_table[obc_idx];
		
		++obcs_num;
}

	initializer = 1;

	return X_OK;
}


/*===========================================================================*/
PUBFUNC XSTATUS	OBC_VIEWS_GetNumberOfOBCs(_out_	int	*p_obcNumber)
{
	/* XDEBUG_DEFINE_FUNC(OBC_VIEWS_GetNumberOfOBCs) */

	*p_obcNumber = obcs_num;
	return X_OK;
}

/*===========================================================================*/
PUBFUNC XSTATUS	OBC_VIEWS_GetViewDescription(
	_in_	RCM_VIEW_ID			view_id,
	_out_	VIEW_DESCRIPTION	**p_view_description_addr)
{
	XDEBUG_DEFINE_FUNC(OBC_VIEWS_GetViewDescription)

	XSTATUS stat = X_OK;
	
	/* ensuring initialization and null values*/
	if (!(initializer && p_view_description_addr))
	{
		XERR_RAISE(stat, X_ERROR);
	}

    if(view_id < 0 || view_id >= E_RCM_VIEW_ID_LAST)
	{
		XERR_RAISE(stat, X_ERROR);
	}

	*p_view_description_addr = view_ids_map[view_id];

	if(!view_ids_map[view_id])
	{
		XDEBUG_WARNING_1(0u, "view handle %d has no defined view" , view_id);
	}

	XDEBUG_EXIT_POINT;

	if(stat != X_OK)
	{
		*p_view_description_addr = XNULL;
	}

	return stat;
}


/*===========================================================================*/
PUBFUNC XSTATUS	OBC_VIEWS_GetOBCDescription(
	_in_	int					obcIndex,
	_out_	OBC_DESCRIPTION		**p_obc_description)
{
	XDEBUG_DEFINE_FUNC(OBC_VIEWS_GetOBCDescription)

	XSTATUS stat = X_OK;
	

    if( obcIndex < 0 || obcIndex >= obcs_num )
	{
		XDEBUG_ASSERT_ZERO("illegal obc index");
		XERR_RAISE(stat, X_ERROR);
	}

	*p_obc_description = obc_map[obcIndex];

	if( *p_obc_description == XNULL )
	{
		XDEBUG_ASSERT_ZERO("illegal obc description ");
		XERR_RAISE(stat, X_ERROR);
	}

	XDEBUG_EXIT_POINT;

	if(stat != X_OK)
	{
		p_obc_description = XNULL;
	}

	return stat;

}

/*---------------------------------------------------------------------------*/
PRVFUNC	XBOOL WatcherFilter(
								_in_        OBC_OBJECT          obj,
                                _in_        void                *p_data)
/*!<
  \Description: Returns true for jobs that have pois.
  \Parameters: 
      \- obj : 
      \- p_data : 
  \Returns: 
\*---------------------------------------------------------------------------*/
{
	
	XDEBUG_DEFINE_FUNC(WatcherFilter)
	
	XSTATUS						stat = X_OK;
	XBOOL						result = XFALSE;
	RCM_JOB						*p_job = (RCM_JOB*)obj;
	POI_SET						pois_set;
	int							i;
	XTIME						current_time;

	static POI					pois_arr[MAX_POIS_IN_LIST];

	ENTER_NON_ENTRANT;

	/* Next line is only for warning removal 'unused variable'*/
	p_rcm_un_used_var = (char*)p_data;

	pois_set.pois_list = pois_arr;
	pois_set.pois_list_size = MAX_POIS_IN_LIST;
	
	stat = JOB_GetPOI(p_job, E_POI_SET_TYPE_STANDARD, &pois_set);
	XERR_OK_AB(stat);
	/* There are no pois for the job*/
	if(pois_set.actual_pois_num == 0)
	{
		EXIT_NON_ENTRANT;

		return XFALSE;
	}
	/* Get current time */
	stat = TDATE_GetCurrent(&current_time);
	XERR_OK_AB(stat);

	for ( i = 0; i < pois_set.actual_pois_num; ++i )
	{
		/* Check if at least one of the pois of the jobs is relevant, according
		to the given data.*/
		if ( pois_set.pois_list[i].time >= current_time.time + FF_TIME_PERIOD )
		{
			result = XTRUE;
			break;
		}
	}
	
	XDEBUG_EXIT_POINT;

	EXIT_NON_ENTRANT;

	return result;

}

/*---------------------------------------------------------------------------*/
PRVFUNC int WatcherComparator(
							  _in_ const OBC_OBJECT		lhs_obj,
							  _in_ const OBC_OBJECT		rhs_obj,
							  _in_ void					*p_data)
/*!<
  \Description: 
  \Parameters: 
      \- lhs_obj : 
      \- rhs_obj : 
      \- p_data : 
  \Returns: 
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(WatcherComparator)

	XSTATUS stat = X_OK;

	/* Casting OBC objects to RCM jobs */
	RCM_JOB						*p_lhs_job = (RCM_JOB*)lhs_obj;
	RCM_JOB						*p_rhs_job = (RCM_JOB*)rhs_obj;
	int							result = 0;
	static POI							l_poi_list[MAX_POIS_IN_LIST];
	POI_SET						l_poi_set;
	static POI							r_poi_list[MAX_POIS_IN_LIST];
	POI_SET						r_poi_set;
	POI							l_poi;
	POI							r_poi;
	XTIME						current_time;
	
	ENTER_NON_ENTRANT;

	/* Next line is only for warning removal 'unused variable'*/
	p_rcm_un_used_var = (char*)p_data;

	/* if one of the jobs is null*/
	if ( (p_lhs_job) && (!p_rhs_job) )
	{
		EXIT_NON_ENTRANT;

		return 1;
	}
	if( (!p_lhs_job) && (p_rhs_job))
	{
		EXIT_NON_ENTRANT;

		return -1;
	}
	if( (!p_lhs_job) && (!p_rhs_job))
	{
		EXIT_NON_ENTRANT;

		return 0;
	}
	
	l_poi_set.pois_list = l_poi_list;
	l_poi_set.pois_list_size = MAX_POIS_IN_LIST;
	r_poi_set.pois_list = r_poi_list;
	r_poi_set.pois_list_size = MAX_POIS_IN_LIST;
	stat = JOB_GetPOI(p_lhs_job, E_POI_SET_TYPE_STANDARD, &l_poi_set);
	XERR_OK_AB(stat);
	stat = SortPOIs(&l_poi_set.pois_list, l_poi_set.actual_pois_num);
	XERR_OK_AB(stat);
	
	stat = JOB_GetPOI(p_rhs_job, E_POI_SET_TYPE_STANDARD, &r_poi_set);
	XERR_OK_AB(stat);
	stat = SortPOIs(&r_poi_set.pois_list, r_poi_set.actual_pois_num);
	XERR_OK_AB(stat);
	/* get current time*/
	stat = TDATE_GetCurrent(&current_time);
	XERR_OK_AB(stat);
	
	stat = GetMinimalRelevantPoi(&l_poi_set, current_time.time, &l_poi);
	XERR_OK_AB(stat);
	
	stat = GetMinimalRelevantPoi(&r_poi_set, current_time.time, &r_poi);
	XERR_OK_AB(stat);
	
	if ( l_poi.time < r_poi.time )
	{
		result = -1;
	}
	else if(l_poi.time > r_poi.time)
	{
		result = 1;
	}
	else
	{
#ifdef ENABLE_LP64_SUPPORT
		result = (intptr_t)lhs_obj - (uintptr_t)rhs_obj;
#else
		result = (int)lhs_obj - (int)rhs_obj;
#endif
	}

	XDEBUG_EXIT_POINT;

	EXIT_NON_ENTRANT;

	/* if the times are equal return s */
	return	result;
}

/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS SortPOIs(_in_out_  POI		**p_poi_list,
						 _in_	   int		list_len)
/*!<
  \Description: 
  \Parameters: 
      \- p_poi_list : 
      \- list_len : 
  \Returns: 
\*---------------------------------------------------------------------------*/
{
	/* XDEBUG_DEFINE_FUNC(SortPOIs) */
	
	XSTATUS  stat = X_OK;

	/* sort first by time than by POI type */
    qsort (*p_poi_list, list_len, sizeof(POI), ComparePOI);

	return stat;
}

/*---------------------------------------------------------------------------*/
PRVFUNC int ComparePOI (_in_ const void *element1,
                        _in_ const void *element2)
/*!<
  \Description: 
  \Parameters: 
      \- element1 : 
      \- element2 : 
  \Returns: 
\*---------------------------------------------------------------------------*/
{
	const POI   *p_poi1 = (POI *)element1;
    const POI   *p_poi2 = (POI *)element2;

	if(p_poi1->time > p_poi2->time)
	{
		return 1;
	}

	if(p_poi1->time < p_poi2->time)
	{
		return -1;
	}

	return 0;
}

/*---------------------------------------------------------------------------*/
PRVFUNC	XSTATUS	GetMinimalRelevantPoi(
						_in_	POI_SET			*p_poi_set,
						_in_	XULONG			current_time,
						_out_	POI				*p_poi)
/*!<
  \Description: 
  \Parameters: 
      \- p_poi_set : 
	  \- current_time :
      \- p_poi : 
  \Returns: 
\*---------------------------------------------------------------------------*/
{
	/* XDEBUG_DEFINE_FUNC(GetMinimalRelevantPoi) */
	
	XSTATUS  stat = X_OK;
	int		 i = 0;

	/* safe init */
	p_poi->time = INFINITE_TIME;

	for ( i = 0; i < p_poi_set->actual_pois_num; ++i )
	{
		if (p_poi_set->pois_list[i].time >= current_time + FF_TIME_PERIOD)
		{
			*p_poi = p_poi_set->pois_list[i];
			return X_OK;
		}
	}
	
	return stat;
}

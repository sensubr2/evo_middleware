/*****************************************************************************\
  Copyright (C) 2004  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  \Implementation details:


\*****************************************************************************/


/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */
#include <string.h> /* for memcpy */

/* project include files */
#include "xdebug_ng.h"
#include "conflict_query.h"
#include "rcm_common.h"
#include "array_list.h"
#include "rcm_proj_defs.h"
#include "observed_container.h"

/*****************************************************************************\
  \Definitions
\*****************************************************************************/

XDEBUG_DEFINE_FILE("conflict_query.c", RCM)

typedef struct _QUERY
{
    XRCM_QUERY_TYPE         type;

	/* The subsets of jobs this query refers to */
    QUERY_SET               query_sets[MAX_QUERY_SETS];

	/* The session in which this query was created */
	SESSION					*p_session;

	/* Number of actual sets */
	int						actual_query_sets;

	/* Index of set that the set iterator is currently pointing at. */
	int						current_set_index;

	QUERY_FILTER            filterFunc;
    XUCHAR                  filterData[QUERY_FILTER_BUFF_SIZE];
	int						data_size;

} QUERY;

/* typedef for reading OBC iterator for any direction for the use of next/prev
jobs functions */
typedef XSTATUS (* ReadFromITR)(
	_in_	OBC_READ_ITERATOR	itr,
	_in_	int					num_next,
	_out_	OBC_OBJECT_HANDLE	*p_handles,
	_out_	int					*p_num_returned,
	_out_	XBOOL				*p_is_dirty);

/*****************************************************************************\
  \Constants
\*****************************************************************************/

/*****************************************************************************\
  \Variables
\*****************************************************************************/

/* Next 2 lines is only for warning removal 'unused variable'*/
extern char		*p_rcm_un_used_var;
extern XULONG	rcm_un_used_var;

/* Queries container */
static ARRAY_LIST queries;
AL_PRE_INIT_MACRO(QUERY, MAX_TOTAL_CONFLICT_QUERIES, queries_buffer)

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/
PRVFUNC XSTATUS QUERY_GetItrJobs (
        _in_        QUERY               *p_query,
		_in_		XBOOL				is_next,
		_in_out_	XRCM_JOB_SET		*p_jobs_set);

PRVFUNC XSTATUS QUERY_GetItrFilteredJobs (
        _in_        QUERY               *p_query,
		_in_		XBOOL				is_next,
        _in_out_    XRCM_JOB_SET        *p_jobs_set);

PRVFUNC XSTATUS QUERY_GetListJobs (
        _in_        QUERY               *p_query,
		_in_		XBOOL				is_next,
        _in_out_    XRCM_JOB_SET        *p_jobs_set);

/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/

PUBFUNC void QUERY_Init(void)
{
	/* init queries container */
	AL_INIT_MACRO(queries, QUERY, MAX_TOTAL_CONFLICT_QUERIES, queries_buffer);
}


PUBFUNC XSTATUS	QUERY_Create (
		_in_			SESSION					*p_session,
		_in_			XRCM_QUERY_TYPE			type,
		_in_			XBOOL					consider_resolution,
		_out_			XRCM_QUERY_HANDLE		*p_query_handle)
{
	XDEBUG_DEFINE_FUNC(QUERY_Create)

	XSTATUS stat;
	QUERY query; /* The query created as a result of the call to this func */

	/* Next line is only for warning removal 'unused variable'*/
	rcm_un_used_var = (XULONG)consider_resolution;

	/* Considering resolutions is not applicable in DualTV */
	XDEBUG_ASSERT(consider_resolution == XFALSE);

    query.type = type;
	/* Associate query with the session it is created in */
	query.p_session = p_session;
	/* indices initializations */
	query.current_set_index = 0;
	/* This query doesn't have any sets yet */
	query.actual_query_sets = 0;
	/* init the filter and data size */
	query.filterFunc = XNULL;
	query.data_size = 0;

	/* Add created query to the queries container */
	stat = AL_AddElem(&queries, &query, p_query_handle);
	XDEBUG_LOW_REPORT_1(0u, "Added query to queries container. Got handle %d\n", *p_query_handle);
	XERR_GO (stat == X_OK);

	XDEBUG_EXIT_POINT;
	XDEBUG_HIGH_REPORT_1(0u, "%s", ((stat == X_OK)? "succeeded" : "failed") );
	return stat;
}


PUBFUNC XSTATUS	QUERY_Destroy (
		_in_		XRCM_QUERY_HANDLE	query_handle)
{
	XDEBUG_DEFINE_FUNC(QUERY_Destroy)
	XSTATUS stat;

	QUERY *p_query; /* Query that matches given handle */

	XDEBUG_LOW_REPORT_1(0u, "query handle %d\n", query_handle);

	/* Retrieve query object from handle */
	stat = AL_GET_ELEM(&queries, query_handle, &p_query);
	XERR_GO (stat == X_OK);

	/* Remove query from container */
	stat = AL_RemoveElem(&queries, query_handle);
	XERR_GO (stat == X_OK);

	XDEBUG_EXIT_POINT;
    XDEBUG_HIGH_REPORT_1(0u, "%s", ((stat == X_OK)? "succeeded" : "failed") );
	return stat;
}


/*===========================================================================*/
PUBFUNC XSTATUS QUERY_SetData (
        _in_           XRCM_QUERY_HANDLE  query_handle,
        _in_           QUERY_INIT_DATA    *p_query_data)
{
    XDEBUG_DEFINE_FUNC(QUERY_SetData)

    XSTATUS         stat = X_OK;
    QUERY            *p_query;

	/* Retrieve query object from handle */
    stat = AL_GET_ELEM(&queries, query_handle, &p_query);
    XERR_AB (stat == X_OK);

    /* set is either iterator or jobs list, no support yet for multiple sets */
    p_query->query_sets[0].type = p_query_data->set.type;

    switch ( p_query->query_sets[0].type) {
        case E_QUERY_SET_TYPE_ITR :
            p_query->query_sets[0].src.itr = p_query_data->set.src.itr;
            break;
        case E_QUERY_SET_TYPE_LIST :
            p_query->query_sets[0].src.p_list = p_query_data->set.src.p_list;
            p_query->query_sets[0].list_pos = 0;
            break;
        default:
            break;
    }

    p_query->actual_query_sets = 1;
    p_query->filterFunc = p_query_data->filterFunc;

	p_query->data_size = 0;
    /* check there is enough space for the filter data */
	if(p_query_data->data_size > 0)
	{
		XERR_AB(sizeof(p_query->filterData) >= (unsigned)p_query_data->data_size);
		XERR_AB(p_query_data->p_data != XNULL);
		memcpy (&p_query->filterData, p_query_data->p_data, p_query_data->data_size);
		p_query->data_size = p_query_data->data_size;
	}

	XDEBUG_EXIT_POINT;

	return stat;
}

/*===========================================================================*/
PUBFUNC XSTATUS QUERY_GetData (
        _in_           XRCM_QUERY_HANDLE       query_handle,
        _out_          QUERY_INIT_DATA         *p_query_data)
{
    XDEBUG_DEFINE_FUNC(QUERY_GetData)

    XSTATUS  stat = X_OK;
    QUERY    *p_query;

    /* Retrieve query object from handle */
    stat = AL_GET_ELEM(&queries, query_handle, &p_query);
    XERR_GO (stat == X_OK);

    if ( p_query->actual_query_sets == 0) {
        /* no data was set */
        p_query_data->set.type = E_QUERY_SET_TYPE_UNDEF;
        p_query_data->filterFunc = XNULL;
        p_query_data->p_data = XNULL;
        p_query_data->data_size = 0;
        return X_OK;
    }

    /* check Query type  */
    switch ( p_query->query_sets[0].type) {
        case E_QUERY_SET_TYPE_ITR :
            p_query_data->set.src.itr = p_query->query_sets[0].src.itr;
            break;
        case E_QUERY_SET_TYPE_LIST :
            p_query_data->set.src.p_list = p_query->query_sets[0].src.p_list;
            break;
        default:
            break;
    }

    p_query_data->set.type = p_query->query_sets[0].type;
    p_query_data->filterFunc = p_query->filterFunc;
    p_query_data->p_data = p_query->filterData;
    p_query_data->data_size = p_query->data_size;

    XDEBUG_EXIT_POINT;
	return stat;
}

PUBFUNC XSTATUS QUERY_GetNextJobs (
		_in_		XRCM_QUERY_HANDLE	query_handle,
		_in_out_	XRCM_JOB_SET		*p_jobs_set)
{
    XDEBUG_DEFINE_FUNC(QUERY_GetNextJobs)

    XSTATUS  stat = X_OK;
    QUERY    *p_query;
#if XDEBUG_CONFIG_COMPILE_LEVEL > XDEBUG_LEVEL_NONE
	int			i = 0;
	char		buffer[200];
	char		single_job[20];
#endif

	stat = AL_GET_ELEM(&queries, query_handle, &p_query);
	XERR_GO (stat == X_OK);

    switch ( p_query->query_sets[0].type) {

        case E_QUERY_SET_TYPE_ITR :
            if ( p_query->filterFunc == XNULL ) {
                stat = QUERY_GetItrJobs(p_query, XTRUE, p_jobs_set);
            }
            else {
                stat = QUERY_GetItrFilteredJobs(p_query, XTRUE, p_jobs_set);
            }
            break;

        case E_QUERY_SET_TYPE_LIST :
            stat = QUERY_GetListJobs(p_query, XTRUE, p_jobs_set);
            break;

        default:
            p_jobs_set->actual_num_jobs = 0;
            p_jobs_set->is_all = XTRUE;
            break;
    }

#if XDEBUG_CONFIG_COMPILE_LEVEL > XDEBUG_LEVEL_NONE
	XDEBUG_LOW_REPORT_1(0u, "num_jobs=%d jobs are:", p_jobs_set->actual_num_jobs);
    buffer[0] = '\0';

	for ( i = 0; i < p_jobs_set->actual_num_jobs; ++i )
	{
		if((i%5) == 0)
		{
			buffer[0] = '\0';
		}

		sprintf(single_job, "0x%lx ", p_jobs_set->p_jobs[i]);
		strcat(buffer, single_job);

		if((i%5) == 4)
		{
			
#ifdef XDEBUG_CONFIG_DIRECT_PRINTF
			printf("0000 ^00000000 !LO	-%-4s <F:%s P:%s L:%d >%s\n", _XDEBUG_FILE_COMP_NAME.compName, _XDEBUG_FILE_COMP_NAME.fileName, _XDEBUG_FUNC_NAME.funcName, __LINE__, buffer);
#else
			XDEBUG_LOW_REPORT_0(0u, buffer);
#endif
		}
	}

	if(buffer[0] != '\0')
	{
#ifdef XDEBUG_CONFIG_DIRECT_PRINTF
		printf("0000 ^00000000 !LO	-%-4s <F:%s P:%s L:%d >%s\n", _XDEBUG_FILE_COMP_NAME.compName, _XDEBUG_FILE_COMP_NAME.fileName, _XDEBUG_FUNC_NAME.funcName, __LINE__, buffer);
#else
		XDEBUG_LOW_REPORT_0(0u, buffer);
#endif


	}

#endif
	XDEBUG_EXIT_POINT;
    return stat;
}

PUBFUNC XSTATUS QUERY_GetPrevJobs (
		_in_		XRCM_QUERY_HANDLE	query_handle,
		_in_out_	XRCM_JOB_SET		*p_jobs_set)
{
    XDEBUG_DEFINE_FUNC(QUERY_GetPrevJobs)

    XSTATUS  stat = X_OK;
    QUERY    *p_query;

	stat = AL_GET_ELEM(&queries, query_handle, &p_query);
	XERR_GO (stat == X_OK);

    switch ( p_query->query_sets[0].type) {

        case E_QUERY_SET_TYPE_ITR :
            if ( p_query->filterFunc == XNULL ) {
                stat = QUERY_GetItrJobs(p_query, XFALSE /* is_next */, p_jobs_set);
            }
            else {
                stat = QUERY_GetItrFilteredJobs(p_query, XFALSE /* is_next */, p_jobs_set);
            }
            break;

        case E_QUERY_SET_TYPE_LIST :
            stat = QUERY_GetListJobs(p_query, XFALSE /* is_next */, p_jobs_set);
            break;

        default:
            p_jobs_set->actual_num_jobs = 0;
            p_jobs_set->is_all = XTRUE;
            break;
    }

	XDEBUG_EXIT_POINT;
    return stat;
}

PUBFUNC XSTATUS QUERY_GetNumJobs (
		_in_		XRCM_QUERY_HANDLE	query_handle,
		_in_		int					set_index,
		_out_		int					*p_num_jobs)
{
	XDEBUG_DEFINE_FUNC(QUERY_GetNumJobs)

    XSTATUS  stat = X_OK;
    QUERY    *p_query = XNULL;

    OBC_READ_ITERATOR	itr = XNULL;

	/* Next line is only for warning removal 'unused variable'*/
	 rcm_un_used_var = (XULONG)set_index;

	XDEBUG_ASSERT ( (query_handle != XRCM_QUERY_HANDLE_ILLEGAL) &&
		            (set_index >=0) );

	/* Safe init */
	*p_num_jobs = 0;

	stat = AL_GET_ELEM(&queries, query_handle, &p_query);
	XERR_OK_AB(stat);

    switch ( p_query->query_sets[0].type) {

        case E_QUERY_SET_TYPE_ITR :
            itr = p_query->query_sets[p_query->current_set_index].src.itr;
            stat = OBC_Iterator_GetSize(itr, p_num_jobs);
            XERR_OK_AB(stat);
            break;

        case E_QUERY_SET_TYPE_LIST :
            *p_num_jobs = p_query->query_sets[p_query->current_set_index].src.p_list->size;
            break;

        default:
            *p_num_jobs = 0;
            break;
    }

	XDEBUG_EXIT_POINT;
	return stat;
}

/*****************************************************************************/
/* Private functions implementation */
/*****************************************************************************/

/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS QUERY_GetItrJobs (
        _in_        QUERY               *p_query,
		_in_		XBOOL				is_next,
		_in_out_	XRCM_JOB_SET		*p_jobs_set)
/*!<
  \Description: Get the Next or Previous N jobs. Next/Previous decided by
				is_next.
  \Parameters:
      \- p_query : The query from which next jobs are retrieved.
      \- is_next : If true then get the NEXT N jobs, otherwise get the
				   PREVIOUS N jobs.
      \- p_jobs_set : Returned jobs
  \Returns: X_OK or X_ERROR
\*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC(QUERY_GetItrJobs)
	XSTATUS				stat;
    OBC_READ_ITERATOR	itr;
	XBOOL				itr_dirty;

    itr = p_query->query_sets[p_query->current_set_index].src.itr;
    p_jobs_set->actual_num_jobs = 0;
    p_jobs_set->is_all = XTRUE;

	if (is_next)
	{
        /* Get the *N E X T* N jobs into given buffer */
        stat = OBC_Iterator_GetNext(itr, p_jobs_set->max_jobs,
			p_jobs_set->p_jobs, &p_jobs_set->actual_num_jobs, &itr_dirty);
        XERR_AB(stat == X_OK);

		/* find out if there are more elements in this iterator */
		stat = OBC_Iterator_HasNext(itr, &p_jobs_set->is_all);
		XERR_OK_AB(stat);
		/* invert is_all value */
		p_jobs_set->is_all = (p_jobs_set->is_all) ? XFALSE : XTRUE;
	}
	else
	{
        /* Get the *P R E V I O U S* N jobs into given buffer */
		stat = OBC_Iterator_GetPrev(itr, p_jobs_set->max_jobs,
			p_jobs_set->p_jobs, &p_jobs_set->actual_num_jobs, &itr_dirty);
		XERR_AB(stat == X_OK);

		/* find out if there are more elements in this iterator */
		stat = OBC_Iterator_HasPrev(itr, &p_jobs_set->is_all);
		XERR_OK_AB(stat);
		/* invert is_all value */
		p_jobs_set->is_all = (p_jobs_set->is_all) ? XFALSE : XTRUE;
	}

	XDEBUG_EXIT_POINT;

    XDEBUG_HIGH_REPORT_1(0u, "%s", ((stat == X_OK)? "succeeded" : "failed") );

	return stat;
}


/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS QUERY_GetItrFilteredJobs (
        _in_        QUERY               *p_query,
		_in_		XBOOL				is_next,
		_in_out_	XRCM_JOB_SET		*p_jobs_set)
/*!<
  \Description: Get the Next or Previous N jobs and filters out jobs which are
				not relevant. Next/Previous decided by is_next.
  \Parameters:
      \- p_query : The query from which next jobs are retrieved.
      \- is_next : If true then get the NEXT N jobs, otherwise get the
				   PREVIOUS N jobs.
      \- p_jobs_set : Returned jobs
  \Returns: X_OK or X_ERROR
\*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC(QUERY_GetItrFilteredJobs)

	XSTATUS				stat = X_OK;
    XRCM_JOB_HANDLE		tempJob = XRCM_JOB_HANDLE_ILLEGAL;
 	ReadFromITR			move_forward = XNULL;
	ReadFromITR			move_backwards = XNULL;
	OBC_READ_ITERATOR	itr = XNULL;
	int					num_returned = 1;
	XBOOL				itr_dirty = XFALSE;
	int					restoration_steps = 0;

    itr = p_query->query_sets[p_query->current_set_index].src.itr;
	p_jobs_set->actual_num_jobs = 0;
	p_jobs_set->is_all = XTRUE;

    /* set the reading direction */
    if ( is_next )
	{
        move_forward	= OBC_Iterator_GetNext;
		move_backwards	= OBC_Iterator_GetPrev;
    }
    else
	{
		move_forward	= OBC_Iterator_GetPrev;
		move_backwards	= OBC_Iterator_GetNext;
    }

    /* continue while there are still jobs and until reaching the maximum
	allocated size. First entrance happens because num_returned is init to 1 */
    while ( (num_returned > 0) &&
		(p_jobs_set->actual_num_jobs < p_jobs_set->max_jobs) )
	{
        stat = move_forward(itr, 1, &tempJob, &num_returned, &itr_dirty);
		XERR_OK_AB(stat);

		/* if an item returned and it passes the filter add it to the list */
		if(num_returned > 0 &&
			p_query->filterFunc(tempJob, (void*)&p_query->filterData))
		{
			p_jobs_set->p_jobs[p_jobs_set->actual_num_jobs] = tempJob;
			p_jobs_set->actual_num_jobs++;
		}
	}

	/* Decide if there are more elements in the iterator that pass the
	filter. If the iteration was stopped because there are no more elements
	in the iterators this is skipped */
	if(num_returned > 0)
	{
		p_jobs_set->is_all = XTRUE;

		while (num_returned > 0)
		{
			stat = move_forward(itr, 1, &tempJob, &num_returned, &itr_dirty);
			XERR_OK_AB(stat);

			/* count the steps forward in order to restore the iterator if
			needed */
			++restoration_steps;

			/* if there is one more element check if it passes the filter */
			if(num_returned > 0 &&
				p_query->filterFunc(tempJob, (void*)&p_query->filterData))
			{
				/* mark there are more elements to return */
                p_jobs_set->is_all = XFALSE;
			}
		}

		/* restore the iterator to the position of iteration end */
				for( ; restoration_steps > 0 ; --restoration_steps)
				{
					stat = move_backwards(
						itr, 1, &tempJob, &num_returned, &itr_dirty);
					XERR_OK_AB(stat);
				}

	}

	XDEBUG_EXIT_POINT;

	XDEBUG_HIGH_REPORT_1(0u, "%s", ((stat == X_OK)? "succeeded" : "failed") );

	return stat;
}


/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS QUERY_GetListJobs (
        _in_        QUERY               *p_query,
		_in_		XBOOL				is_next,
		_in_out_	XRCM_JOB_SET		*p_jobs_set)
{
    XDEBUG_DEFINE_FUNC(QUERY_GetListJobs)
    QUERY_SET       *p_set;
    int             min_limit;
    int             max_limit;
    XRCM_JOB_HANDLE job_handle;

    /* shortcut to the set */
    p_set = &p_query->query_sets[p_query->current_set_index];

    if (is_next) {
        /* forward */
        min_limit = 0;
        max_limit = p_set->src.p_list->size-1;
    }
    else {
        /* backward */
        min_limit = 1;
        max_limit = p_set->src.p_list->size;
    }

    p_jobs_set->actual_num_jobs = 0;
    p_jobs_set->is_all = XTRUE;

    while ( (p_set->list_pos >= min_limit) &&
            (p_set->list_pos <= max_limit) &&
            (p_jobs_set->actual_num_jobs < p_jobs_set->max_jobs))
    {
        if ( !is_next ) {
            p_set->list_pos--;  /* backward */
        }

        job_handle = p_set->src.p_list->handles_arr[p_set->list_pos];

        if ( p_query->filterFunc == XNULL ) {
            p_jobs_set->p_jobs[p_jobs_set->actual_num_jobs] = job_handle;
            p_jobs_set->actual_num_jobs++;
        }
        else {
            if (p_query->filterFunc(job_handle, (void*)&p_query->filterData) )
            {
                p_jobs_set->p_jobs[p_jobs_set->actual_num_jobs] = job_handle;
                p_jobs_set->actual_num_jobs++;
            }
        }

        if ( is_next ) {
            p_set->list_pos++; /* forward */
        }
    }

    /* if reached full given buffer check if there are more */
    if ( (p_jobs_set->actual_num_jobs == p_jobs_set->max_jobs) &&
         (  (is_next && p_set->list_pos <= max_limit) ||
            (!is_next && p_set->list_pos >= min_limit)))
    {
        p_jobs_set->is_all = XFALSE;
    }

	return X_OK;
}


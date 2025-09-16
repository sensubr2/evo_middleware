/*****************************************************************************\
  Copyright (C) 2004  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  \Purpose: Used in a session context to query the jobs collection for
  determining the jobs that participate in the session's conflict.

\*****************************************************************************/


#ifndef _CONFLICT_QUERY_H_
#define _CONFLICT_QUERY_H_

/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */


/* project include files */
#include "jobs_api.h"
#include "views_manager.h"

/*****************************************************************************\
  \Constants
\*****************************************************************************/


/*****************************************************************************\
  \Definitions
\*****************************************************************************/
/* filter function to filter query jobs */
typedef XBOOL (*QUERY_FILTER)(
	_in_  XRCM_JOB_HANDLE   p_jobHandle,
	_in_  void              *p_data);

typedef enum _QUERY_SET_TYPE {

    E_QUERY_SET_TYPE_UNDEF = 0,
    E_QUERY_SET_TYPE_ITR,
    E_QUERY_SET_TYPE_LIST,
    E_QUERY_SET_TYPE_LAST
} QUERY_SET_TYPE;


typedef struct _QUERY_SET {

    QUERY_SET_TYPE       type;
    union {
        /* query set is either iterator or a list of job handles */
        OBC_READ_ITERATOR     itr;
        RCM_JOB_HANDLE_SET    *p_list;
    } src;
    int                 list_pos; /* relevant only for E_QUERY_SET_TYPE_LIST */
} QUERY_SET;

/* query initialization data */
struct _QUERY_INIT_DATA {

    /* query rely on either iterator or list of job handles */
    QUERY_SET           set;
    QUERY_FILTER        filterFunc;
    void                *p_data;
    int                 data_size;
};

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/

/*===========================================================================*/
PUBFUNC void QUERY_Init(void);
/*!<
  \Description: Initialize the queries container
  \Parameters:
      \- void :
  \Returns:
\*===========================================================================*/


/*===========================================================================*/
PUBFUNC XSTATUS	QUERY_Create (
		_in_			SESSION					*p_session,
		_in_			XRCM_QUERY_TYPE			type,
		_in_			XBOOL					consider_resolution,
		_out_			XRCM_QUERY_HANDLE		*p_query_handle);
/*!<
  \Description: Create a query according to query type and return a pointer
  to it.
  \Parameters:
      \- p_session : The session for which this query is created.
      \- type :	The query type.
	  \- consider_resolution : take the current resolution into consideration.
      \- p_query_handle : Handle to the returned query.
  \Returns: X_OK or XERROR
\*===========================================================================*/


/*===========================================================================*/
PUBFUNC XSTATUS	QUERY_Destroy (
		_in_			XRCM_QUERY_HANDLE		query_handle);
/*!<
  \Description: Remove query from queries list.
  \Parameters:
      \- p_query_handle : Handle of the query to destroy.
  \Returns: X_OK or X_ERROR
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS QUERY_SetData (
        _in_	XRCM_QUERY_HANDLE  query_handle,
        _in_    QUERY_INIT_DATA    *p_query_data);
/*!<
  \Description: Set query data. Currently only Iterator query is supported.
  \Parameters:
      \- query_handle : Handle of the query which data is set.
      \- p_query_data : The data to set.
  \Returns: X_OK or X_ERROR
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS QUERY_GetData (
        _in_           XRCM_QUERY_HANDLE       query_handle,
        _out_          QUERY_INIT_DATA         *p_query_data);
/*!<
  \Description: Get the current query data. Currently only Iterator query is supported.
  \Parameters:
      \- query_handle : Handle of the query to be set.
      \- p_query_data : The returned data.
  \Returns: X_OK or X_ERROR
\*===========================================================================*/


/*===========================================================================*/
PUBFUNC XSTATUS QUERY_GetNextSets (
		_in_			XRCM_QUERY_HANDLE		query_handle,
		_in_			int						max_sets,
		_out_			XRCM_JOB_SET			jobs[],
		_out_			int						*p_num_sets);
/*!<
  \Description: See XRCM_QUERY_GetNextSets() in xtv1_037.h
\*===========================================================================*/


/*===========================================================================*/
PUBFUNC XSTATUS QUERY_GetPrevSets (
		_in_			XRCM_QUERY_HANDLE		query_handle,
		_in_			int						max_sets,
		_out_			XRCM_JOB_SET			jobs[],
		_out_			int						*p_num_sets);
/*!<
  \Description: See XRCMQUERY_GetPrevSets() in xtv1_037.h
\*===========================================================================*/


/*===========================================================================*/
PUBFUNC XSTATUS QUERY_GetNextJobs (
		_in_			XRCM_QUERY_HANDLE		query_handle,
		_in_out_		XRCM_JOB_SET			*p_jobs_set);
/*!<
  \Description: See XRCMQUERY_GetNextJobs() in xtv1_037.h
\*===========================================================================*/


/*===========================================================================*/
PUBFUNC XSTATUS QUERY_GetPrevJobs (
		_in_			XRCM_QUERY_HANDLE		query_handle,
		_in_out_		XRCM_JOB_SET			*p_jobs_set);
/*!<
  \Description: See XRCM_QUERY_GetPrevJobs() in xtv1_037.h
\*===========================================================================*/


/*===========================================================================*/
PUBFUNC	XSTATUS QUERY_GetNumSets (
		_in_			XRCM_QUERY_HANDLE		query_handle,
		_out_			int						*p_num_sets);
/*!<
  \Description: See XRCM_QUERY_GetNumSets() in xtv1_037.h
\*===========================================================================*/


/*===========================================================================*/
PUBFUNC XSTATUS QUERY_GetNumJobs (
		_in_			XRCM_QUERY_HANDLE		query_handle,
		_in_			int						set_index,
		_out_			int						*p_num_jobs);
/*!<
  \Description: See XRCM_QUERY_GetNumJobs() in xtv1_037.h
\*===========================================================================*/


/*===========================================================================*/
PUBFUNC XSTATUS QUERY_IteratorCommonInit (
                        _in_    CONFLICT            *p_conflict,
                        _in_    XRCM_QUERY_TYPE     queryType,
                        _out_   XRCM_QUERY_HANDLE   queryHandle);
/*!<
  \Description: Common query initialization.
                Temporary imlemantation for the init virtual function.
  \Parameters:
      \- p_conflict : Handle of the conflict used query to be set.
      \- queryType : The data to set.
      \- queryHandle : The handle of the query to be set.
  \Returns: X_OK or X_ERROR
\*===========================================================================*/


/*===========================================================================*/
PUBFUNC XSTATUS QUERY_IteratorCommonTerm (
                        _in_  CONFLICT            *p_conflict,
                        _out_ XRCM_QUERY_HANDLE   queryHandle);
/*!<
  \Description: Common query termination.
                Temporary imlemantation for the terminate virtual function.
  \Parameters:
      \- p_conflict : Handle of the confnot used query to be set.
      \- queryHandle : The handle of the query to be terminated.
  \Returns: X_OK or X_ERROR
\*===========================================================================*/

#endif /* _CONFLICT_QUERY_H_ */

/*****************************************************************************\
  Copyright (C) 2005  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  \Purpose: Defines an Immediate Tuner Conflict, and builds and supplies API
  for it's construction.
  In addition, the relevant conflict information for Tuner Immediate Conflicts
  is defined here.

\*****************************************************************************/

#ifndef _TUNER_BOOK_CONF_H_
#define _TUNER_BOOK_CONF_H_


/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* project include files */
#include "rcm.h"
#include "jobs_api.h" /* temp!! until jobs query API will be replaced with view manager */
#include "conflict_private.h"
#include "rcm_proj_defs.h"
#include "conflict_policy.h"

/*****************************************************************************\
  \Definitions
\*****************************************************************************/

/* booking conflict time section: list of jobs which overlap in this specific time section */
typedef struct _CONF_TIME_SECTION {

    XRCM_JOB_HANDLE   jobs[MAX_JOBS_OVERLAP_LEVELS];
    int               jobsNum;

} CONF_TIME_SECTION;


/* Time Section Table - list of all time sections lists in the current conflict */
typedef struct _TIME_SECTION_TABLE {

    CONF_TIME_SECTION    clashSections[MAX_JOBS_IN_BOOK_CONFLICT];
    int                  sectionNum;

} TIME_SECTION_TABLE;


/* Buffer of resolution buffers to be supplied to the conflict sessions.
 * The resolution buffer is the session's "drawing board" where jobs can be
 * cancelled and restored as part of a conflict resolution */
typedef struct _TUNER_BOOK_RESOLUTION_BUFFER {

	XBOOL							is_occupied;
    SESSION_RESOLUTION_INSTRUCTION   buffer[MAX_JOBS_IN_BOOK_CONFLICT]; /* TBD: */

} TUNER_BOOK_RESOLUTION_BUFFER;


/* The tuner booking conflict object */
typedef struct _TUNER_BOOK_CONFLICT {

	/* Interface */
    CONFLICT                        abstract_conflict;

	/* Private data */
    XULONG                          internal_handle;        /* Array List handle */
    XRCM_JOB_HANDLE                 initiating_job;          /* The job which triggered the conflict */
    BOOK_CONF_TIME_SCALE            time_scale;              /* The conflict time scale */
    OBC								obc_ref;				/* reference to obc */
	VIEW_REFERENCE			        *p_base_view;           /* reference to the base view */
    VIEW_REFERENCE					*p_time_view;           /* reference to the time based view */
    XBOOL                           isConflictRelevant;     /* To be removed when isRelevant API added !! */
    XBOOL                           isConflictExist;        /* Whether there is a conflict */
    BOOK_CONF_REFRESH_MODE          refreshMode;            /* before commit-full refresh, afterwards-retest mode */
    PROP_USE_HANDLE					jobDataHandle;          /* Handle to data set in job property */
    XULONG                          obcListenerId;          /* Id for the listener over the default view */
    TIME_SECTION_TABLE              *p_timeSectionTable;           /* Time sections table of the conflict */

    TUNER_BOOK_RESOLUTION_BUFFER    resolutions_buffer[MAX_CONF_SESSIONS]; /* resolutions buffer */

	/* This client that triggered the conflict creation */
	XCLIENT_ID						initiating_client;

	/* Field for caching initiating job's query */
	XRCM_QUERY_HANDLE				initiating_query_id;

	/* stores the frontend type of the initiating job*/
	XFRONTEND_TYPE					initiatingJob_frontendType;
	
	/* The job which triggered the conflict */
	XBOOL					  is_temp_job_created; 			

} TUNER_BOOK_CONFLICT;

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/

/*===========================================================================*/
PUBFUNC XSTATUS TUNER_BOOK_CONF_Init(_in_	int max_conf_obj,
									 _out_	CONFLICT_VIRTUAL_TABLE *p_tunerBookVT);
/*!<
  \Description: Initialize the tuner booking conflict module
  \Parameters:
		\- max_conf_obj : the effective limitation on the number of concurrent
			open conflicts. This may be smaller than MAX_TUNER_BOOK_CONFLICTS,
			the conflict object needs to allocate memory for time section tables
			according to given value and not the constant.
      \- p_tunerBookVT : implementation of conflict VT by tuner book conflict
  \Returns: X_OK or X_ERROR
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS TUNER_BOOK_CONF_Construct (_in_ TUNER_BOOK_CONFLICT  *this,
                                           _in_ XRCM_JOB_HANDLE      jobHandle,
										   _in_ XCLIENT_ID			 client);
/*!<
  \Description: Constructs a new Tuner booking Conflict object.
  \Parameters:
      \- this : Pointer to the conflict which is constructed.
      \- jobHandle :  The event which triggered the booking conflict.
	  \- client : The client that opened the Conflict.
  \Returns: X_OK or X_ERROR
\*===========================================================================*/


/*===========================================================================*/
PUBFUNC XSTATUS TUNER_BOOK_CONF_Destruct (_in_ TUNER_BOOK_CONFLICT  *this);
/*!<
  \Description: Destruct the tuner booking conflict object.
  \Parameters:
      \- this : Pointer to the conflict which is destructed.
  \Returns: X_OK or X_ERROR
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS TUNER_BOOK_CONF_IsValid (_in_    CONFLICT  *p_conflict,
                                         _out_   XBOOL     *p_is_valid);
/*!<
  \Description: Check if tuner conflict exists for this booking conflict.
  \Parameters:
      \- p_conflict : Conflict data for checking whether conflict exists.
      \- p_is_valid : XTRUE true if conflict situation exists, XFALSE otherwise.
  \Returns: X_OK or X_ERROR
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XBOOL TUNER_BOOK_Filter(_in_        OBC_OBJECT          obj,
                                _in_        void                *p_data);

/*!<
  \Description:
  \Parameters:
  \Returns: X_OK or X_ERROR
\*===========================================================================*/

#endif /* _TUNER_BOOK_CONF_H_ */


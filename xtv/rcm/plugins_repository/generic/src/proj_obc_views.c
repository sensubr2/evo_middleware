/*****************************************************************************\
  Copyright (C) 2004  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
\Implementation details: This file contains a table of views relevant for
the project only. This table is exported to the FW specific views module.

  ===========================================================================
  VSS file:    $Workfile: $    $Revision: $
  VSS last change:    $Author: $    $Date: $    $Modtime: $

\*****************************************************************************/
#include "xdebug_ng.h"
#include "rcm_common.h"
#include "rcm.h"
#include "job.h"
#include "observed_container.h"
#include "resource_uses.h"
#include "obc_views.h"
#include "rcm_proj_defs.h"
#include "conflict_policy.h"
#include "recording_job.h"
#include "recording_private.h"
#include "views_manager.h"
#include "resource_uses.h"
#include "tuner_imm_conf.h"
#include "live_job.h"
#include "tdate.h"
#include "rcm.h"
#include "plg_configurator_funcs.h"
#include "rcm_proj_defs.h"
#include "cdl_private.h"
#include "rcm_proj_funcs.h"
#ifdef XTVSER_FEATURE_SIDELOADING_SUPPORT
#include "transcode_job_private.h"
#endif
#ifdef XTVSER_FEATURE_STREAMING_SUPPORT
#include "cont_str_private.h"
#endif
#include "ric.h"
#include "streaming_job.h"
/* For E_INTERNAL_REC_RECORDED */
#include "x37_pvr.h" /* for XPVR_GetProgramInfo */
#include "pvr.h" /* for XPVR_GetPlaybackDestination */
#include "xinfo.h"
#include "ctlg.h"


/*****************************************************************************\
  \Definitions
\*****************************************************************************/
XDEBUG_DEFINE_FILE ("proj_obc_views.c", RCM)

#define MAX_USE_HOLDERS_VIEWS	(3)



/*****************************************************************************\
  \Constants
\*****************************************************************************/

/*****************************************************************************\
  \Variables
\*****************************************************************************/

/* Next 2 lines is only for warning removal 'unused variable'*/
extern char		*p_rcm_un_used_var;
extern XULONG	rcm_un_used_var;

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/
/*===========================================================================*/
PRVFUNC int FindStateInList(
	_in_ RCM_USE_ASSIGNMENT_STATE	states_list[],
	_in_ int						list_size,
	_in_ RCM_USE_ASSIGNMENT_STATE	state);
/*===========================================================================*/

/*===========================================================================*/
PRVFUNC XBOOL RESOURCE_USE_HOLDERS_Filter(
                                _in_ OBC_OBJECT      obj,
                                _in_ void            *p_data);
/*===========================================================================*/

/*===========================================================================*/
PRVFUNC XBOOL RESOURCE_USE_RELEASERS_Filter(
                                _in_ OBC_OBJECT      obj,
                                _in_ void            *p_data);
/*===========================================================================*/

/*===========================================================================*/
PRVFUNC XBOOL RESOURCE_USE_GeneralFilter(
	_in_ RCM_JOB						*p_job,
	_in_ RCM_RESOURCE_USES_ASSIGNMENT	*p_use_assignment,
	_in_ RCM_USE_ASSIGNMENT_STATE		states_list[],
	_in_ int							states_list_size);
/*===========================================================================*/

PRVFUNC XBOOL BY_PROG_ID_Filter(OBC_OBJECT obj, void* data);

PUBFUNC XBOOL RM_AssociateWithResource_Filter(OBC_OBJECT obj, void* data);

PRVFUNC XBOOL RM_WaitForResource_Filter(OBC_OBJECT obj, void* data);

PRVFUNC XBOOL LP_REC_TO_DELETE_Filter(
                                    _in_        OBC_OBJECT          obj,
                                    _in_        void                *p_data);
PRVFUNC XBOOL ACTIVE_REC_Filter(
                                    _in_        OBC_OBJECT          obj,
                                    _in_        void                *p_data);
PRVFUNC XBOOL LP_REC_TO_STOP_Filter(
                                    _in_        OBC_OBJECT          obj,
                                    _in_        void                *p_data);
PRVFUNC int LP_REC_TO_STOP_Comparator(
                                    _in_ const OBC_OBJECT     lhs_obj,
                                    _in_ const OBC_OBJECT     rhs_obj,
                                    _in_ void*                p_data);
PRVFUNC int LP_REC_TO_DELETE_Comparator(
                                  _in_ const OBC_OBJECT     lhs_obj,
                                  _in_ const OBC_OBJECT     rhs_obj,
                                  _in_ void*                p_data);
PRVFUNC XBOOL ACTIVE_BG_Filter(
                                 _in_        OBC_OBJECT          obj,
                                 _in_        void                *p_data);
PRVFUNC XSTATUS IsPlayingOnOtherEPG(
					_in_		RCM_JOB				*p_job,
					_in_		XCLIENT_ID			epg_client_id,
					_out_		XBOOL				*p_is_playing_on_other_epg);

PRVFUNC int TUNER_BOOK_ByPriority_Comparator(
                                _in_        const OBC_OBJECT          lhs_obj,
                                _in_        const OBC_OBJECT          rhs_obj,
                                _in_        void                      *data);
PRVFUNC int TUNER_BOOK_ByTime_Comparator(
                                _in_        const OBC_OBJECT          lhs_obj,
                                _in_        const OBC_OBJECT          rhs_obj,
                                _in_        void                      *p_data);
PRVFUNC XBOOL REMINDER_BOOK_Filter(
                                _in_        OBC_OBJECT          obj,
                                _in_        void                *p_data);
PRVFUNC XBOOL TEMP_REC_Filter(
                                _in_        OBC_OBJECT          obj,
                                _in_        void                *p_data);
PRVFUNC	XBOOL TunerImmConfParticipatingJobsFilter(
								_in_        OBC_OBJECT          obj,
                                _in_        void                *p_data);

#if defined (XTVSER_FEATURE_SIDELOADING_SUPPORT) || defined (XTVSER_FEATURE_STREAMING_SUPPORT)
PRVFUNC	XBOOL DecoderConfParticipatingJobsFilter(
								_in_        OBC_OBJECT          obj,
                                _in_        void                *p_data);
#endif
PRVFUNC XBOOL TunerImmRecJobsFilter(
								_in_        OBC_OBJECT          obj,
                                _in_        void                *p_data);
PRVFUNC	XBOOL TunerImmConfFilter(
								_in_        OBC_OBJECT          obj,
                                _in_        void                *p_data);
PRVFUNC int TunerImmConfComparator(
							  _in_ const OBC_OBJECT		lhs_obj,
							  _in_ const OBC_OBJECT		rhs_obj,
							  _in_ void					*p_data);
PRVFUNC XBOOL ResImmConfFilter(
                            _in_        OBC_OBJECT          obj,
                            _in_        void                *p_data);
PRVFUNC int ResImmConfComparator(
                            _in_ const OBC_OBJECT       lhs_obj,
                            _in_ const OBC_OBJECT       rhs_obj,
                            _in_ void                   *p_data);

PRVFUNC	XBOOL RelevantJobsToFF(
								_in_        OBC_OBJECT          obj,
                                _in_        void                *p_data);

PRVFUNC	XBOOL LiveFilter(
								_in_        OBC_OBJECT          obj,
								_in_        void                *p_data);
PRVFUNC XBOOL LP_PVOD_REC_Filter(
                                _in_        OBC_OBJECT          obj,
                                _in_        void                *p_data);
PRVFUNC XBOOL LP_ACTIVE_PVOD_REC_Filter(
								 _in_        OBC_OBJECT          obj,
								 _in_        void                *p_data);
PRVFUNC int LP_PVOD_REC_Comparator(
							  _in_ const OBC_OBJECT		lhs_obj,
							  _in_ const OBC_OBJECT		rhs_obj,
                              _in_ void                 *p_data);
/*===========================================================================*/
PUBFUNC XBOOL TUNER_BOOK_Filter(_in_        OBC_OBJECT          obj,
								_in_        void                *p_data);


/*****************************************************************************\
	\Project Views Table
\*****************************************************************************/
/* projects with specific views should be defined here */
static VIEW_DESCRIPTION proj_views_table[] = {

	/* resource use holders view */
	{
		E_RESOURCE_USE_HOLDERS_VIEW_ID,
		MAX_JOBS_HOLDING_RESOURCE_USE /* number of items */,
		1 /* num of iterators */,
		RESOURCE_USE_HOLDERS_Filter /* view's filter */,
		XNULL /* view's comparator */,
		E_OBC_VIEW_TYPE_DYNAMIC /* view's type */,
		E_OBC_VIEW_PROFILE_STANDARD /* view's profile */,
		sizeof(RCM_RESOURCE_USES_ASSIGNMENT) /* view's data size */,
		MAX_USE_HOLDERS_VIEWS /* number of view instances */,
		XFALSE,						/* not shared view */
		XNULL,						/* default data */
		E_RCM_DEFAULT_VIEW_ID		/* parent view (?? for shared view)*/
	},
	/* resource use releasers view */
	{
		E_RESOURCE_USE_RELEASERS_VIEW_ID,
		MAX_JOBS_HOLDING_RESOURCE_USE /* number of items */,
		1 /* num of iterators */,
		RESOURCE_USE_RELEASERS_Filter /* view's filter */,
		XNULL /* view's comparator */,
		E_OBC_VIEW_TYPE_DYNAMIC /* view's type */,
		E_OBC_VIEW_PROFILE_STANDARD /* view's profile */,
		sizeof(RCM_RESOURCE_USES_ASSIGNMENT) /* view's data size */,
		MAX_USE_HOLDERS_VIEWS /* number of view instances */,
		XFALSE, /* not shared view */
		XNULL,						/* default data */
		E_RCM_DEFAULT_VIEW_ID		/* parent view (?? for shared view)*/
	},
    /* search program by prog id */
    {
		E_RCM_VIEW_REC_BY_PROG_ID,			/* view id */
		1,									/* max items */
		1,									/* max concurrent open iterators */
        BY_PROG_ID_Filter,                  /* filter function */
		XNULL,								/* comparator function */
		E_OBC_VIEW_TYPE_SNAPSHOT,			/* View type */
		E_OBC_VIEW_PROFILE_SINGLE_ITEM,		/* View profile */
		sizeof(JOB_SEARCH_DATA),		/* Data size */
		1,									/* view instances num */
		XFALSE,								/* shared*/
		XNULL,								/* default data */
		E_RCM_DEFAULT_VIEW_ID				/* parent view */
    },
		/* view over 'logically holding tuners' jobs (holding or pending) */
	{
        E_RCM_VIEW_LOGICALLY_HOLDING_RESOURCE_ID,/* Global ID of this view */
		MAX_JOBS_LOGICALLY_HOLDING_RESOURCE,/* max items */
		1,									/* max concurrent open iterators */
        RM_AssociateWithResource_Filter  ,  /* filter function */
		XNULL,								/* Comparator */
		E_OBC_VIEW_TYPE_SNAPSHOT,			/* View type */
        E_OBC_VIEW_PROFILE_STANDARD,        /* View profile */
		sizeof(RCM_ASSOCIATE_WITH_RESOURCE_DATA),/* Data size */
		1,									/* view instances num */
		XFALSE,								/* shared */
		XNULL,								/* Default data */
		E_RCM_DEFAULT_VIEW_ID				/* parent view */
	},
	/* view over jobs that are releasing tuners */
	{
		E_RCM_VIEW_RELEASING_RESOURCE_ID, 	/* Global ID of this view */
		MAX_JOBS_RELEASING_RESOURCE,		/* max items */
		1,									/* max concurrent open iterators */
        RM_AssociateWithResource_Filter,    /* filter function */
		XNULL,								/* Comparator */
		E_OBC_VIEW_TYPE_SNAPSHOT,			/* View type */
        E_OBC_VIEW_PROFILE_STANDARD,        /* View profile */
		sizeof(RCM_ASSOCIATE_WITH_RESOURCE_DATA),	/* Data size */
		1,                                  /* view instances num */
		XFALSE,								/* shared */
		XNULL,								/* Default data */
		E_RCM_DEFAULT_VIEW_ID				/* parent view */
	},
	/* view over waiting jobs per resource (resource type set as data)*/
	{
        E_RCM_VIEW_WAITING_FOR_RESOURCE_ID,	/* Global ID of this view */
		MAX_WAITING_JOBS,					/* max items */
		1,									/* max concurrent open iterators */
        RM_WaitForResource_Filter,          /* filter function */
		XNULL,								/* Comparator */
		E_OBC_VIEW_TYPE_SNAPSHOT,			/* View type */
        E_OBC_VIEW_PROFILE_STANDARD,        /* View profile */
		sizeof(RCM_ASSOCIATE_WITH_RESOURCE_DATA),/* Data size */
		1,                                  /* view instances num */
		XFALSE,								/* shared */
		XNULL,								/* Default data */
		E_RCM_DEFAULT_VIEW_ID				/* parent view */
	},
	/* Lowest priority stored recording view */
	{
        E_RCM_VIEW_LP_RECORDING_TO_DELETE_ID,/* Global ID of this view */
		MAX_DISK_IMM_QUERY_SIZE,			/* max items */
		MAX_CLIENT_INSTANCES,				/* max concurrent open iterators */
		LP_REC_TO_DELETE_Filter,			/* filter function */
		LP_REC_TO_DELETE_Comparator,		/* Comparator */
		E_OBC_VIEW_TYPE_SNAPSHOT,			/* View type */
		E_OBC_VIEW_PROFILE_LEAST_N,			/* View profile */
        sizeof(QUOTA_FILTER_DATA),       /* Data size */
#ifdef FEATURE_ENABLE_16_TUNERS
                20,                                  /* view instances num */ /* Increased the size from 10 to 20 since the tuner instance got increased to 16 */
#else
		10,                                  /* view instances num */
#endif
		XFALSE,								/* Enable on creation */
		XNULL,								/* Default data */
		E_RCM_DEFAULT_VIEW_ID				/* parent view */
	},
	/* Active recordings view */
	/**** Note that currently there concurrent iteration over the view is
	not performed anywhere in the code, so there a single iterator is
	declared. If a need for asynchronous iteration arises (i.e. not a one-shot
	use and dispose scheme) then the number of concurrent iterators should be
	changed. ****/
	{
        E_RCM_VIEW_ACTIVE_RECORDINGS_ID,	/* Global ID of this view */
		MAX_ACTIVE_RECORDINGS,				/* max items */
		/* Support for SHARING_WITH_LIVE tuner immediate query + synchronous use */
		MAX_CLIENT_INSTANCES + 1,			/* max concurrent open iterators */
		ACTIVE_REC_Filter,					/* filter function */
		LP_REC_TO_STOP_Comparator,			/* Comparator */
		E_OBC_VIEW_TYPE_DYNAMIC,			/* View type */
        E_OBC_VIEW_PROFILE_STANDARD,        /* View profile */
		0,									/* Data size */
		1,									/* view instances num */
		XTRUE,								/* shared */
		XNULL,								/* Default data */
		E_RCM_DEFAULT_VIEW_ID				/* parent view */
	},

	/* Active BGs view */
	{
        E_RCM_VIEW_ACTIVE_BG_ID,			/* Global ID of this view */
		MAX_JOBS_ACTIVE_BG,					/* max items */
		MAX_CLIENT_INSTANCES,				/* max concurrent open iterators */
		ACTIVE_BG_Filter,					/* filter function */
		XNULL,								/* Comparator */
		E_OBC_VIEW_TYPE_DYNAMIC,			/* View type */
		E_OBC_VIEW_PROFILE_STANDARD,        /* View profile */
		0,									/* Data size */
		1,									/* view instances num */
		XTRUE,								/* shared */
		XNULL,								/* Default data */
		E_RCM_DEFAULT_VIEW_ID				/* parent view */
	},

	/* LP Active recording view */
	{
		E_RCM_VIEW_LP_RECORDING_TO_STOP_ID,	/* Global ID of this view */
		4,									/* max items */
		1,									/* max concurrent open iterators */
		LP_REC_TO_STOP_Filter,				/* filter function */
        LP_REC_TO_STOP_Comparator,           /* Comparator */
		E_OBC_VIEW_TYPE_SNAPSHOT,			/* View type */
		E_OBC_VIEW_PROFILE_LEAST_N,			/* View profile */
        sizeof(QUOTA_FILTER_DATA),      /* Data size */
#ifdef FEATURE_ENABLE_16_TUNERS
                20,                                  /* view instances num */ /* Increased the size from 10 to 20 since the tuner instance got increased to 16 */
#else
		10,                                  /* view instances num */
#endif
		XFALSE,								/* Enable on creation */
		XNULL,								/* Default data */
		E_RCM_DEFAULT_VIEW_ID				/* parent view */
	},
    /* Tuner Booking conflict view */
	{
		E_RCM_VIEW_TUNER_BOOK_CONF_ID,      /* Global ID of this view */
		MAX_JOBS_IN_BOOK_CONFLICT,          /* max items */
        MAX_TUNER_BOOK_RESOLVE_QUERIES,     /* max concurrent open iterators */
        TUNER_BOOK_Filter,                  /* filter function */
        TUNER_BOOK_ByPriority_Comparator,   /* Comparator */
		E_OBC_VIEW_TYPE_SNAPSHOT,			/* View type */
        E_OBC_VIEW_PROFILE_LEAST_N,        /* View profile */
        sizeof(BOOK_CONF_BUILD_DATA),       /* Data size */
		/* For supporting RESOLVED notifications for booking conflicts
		in the MOR project - add a view reference for each client instance.
		The algorithm for checking if a conflict exists is based on this view,
		and cannot use an existing ref because they might all be in use and
		rebuilding the conflict might corrupt data that was already queried by the EPG. */
		MAX_TUNER_BOOK_CONFLICTS + MAX_CLIENT_INSTANCES, /* view instances num */
		XFALSE,								/* Enable on creation */
		XNULL,								/* Default data */
		E_RCM_DEFAULT_VIEW_ID				/* parent view */
    },
    /* Child view of the Tuner Booking conflict view, sorted by time */
	{
        E_RCM_VIEW_TUNER_BOOK_CONF_BY_TIME_ID,  /* Global ID of this view */
		MAX_JOBS_IN_BOOK_CONFLICT,          /* max items */
        1,                                  /* max concurrent open iterators */
        XNULL,                              /* filter function */
        TUNER_BOOK_ByTime_Comparator,       /* Comparator */
		E_OBC_VIEW_TYPE_SNAPSHOT,			/* View type */
        E_OBC_VIEW_PROFILE_LEAST_N,        /* View profile */
		0,                                  /* Data size */
		/* See comment for number of view instances for the E_RCM_VIEW_TUNER_BOOK_CONF_ID
		view. The check-only algorithm for tuner booking conflicts
		needs to sort the participating jobs by time, so this view's number
		if instances is increased as well. */
		MAX_TUNER_BOOK_CONFLICTS + MAX_CLIENT_INSTANCES, /* view instances num */
		XFALSE,								/* Enable on creation */
		XNULL,								/* Default data */
		E_RCM_DEFAULT_VIEW_ID				/* parent view */
	},

    /* Reminder Booking conflict view */
	{
		E_RCM_VIEW_REMINDER_BOOK_CONF_ID,	/* Global ID of this view */
		MAX_JOBS_IN_REMINDER_CONFLICT,		/* max items */
        MAX_TUNER_BOOK_RESOLVE_QUERIES + 1,	/* max concurrent open iterators (Plus one --> For committing and testing resolutions) */
        REMINDER_BOOK_Filter,				/* filter function */
        TUNER_BOOK_ByTime_Comparator,       /* Comparator */
		E_OBC_VIEW_TYPE_SNAPSHOT,			/* View type */
		E_OBC_VIEW_PROFILE_STANDARD,		/* View profile */
        sizeof(REMINDER_CONF_BUILD_DATA),	/* Data size */
		/* For supporting XRCM_TestResolution() and XRCM_IsResolved().
		Add one view reference. Checking whether
		the conflict is resolved cannot use the conflict's view ref because
		it is a snapshot view, and it cannot be disabled/enabled because it might
		have open iterators. One reference is enough (like with the iterator,
		because the operations mentioned above are done in closed context. */
        MAX_REMINDER_BOOK_CONFLICTS + 1, /* view instances num */
		XFALSE,								/* Enable on creation */
		XNULL,								/* Default data */
		E_RCM_DEFAULT_VIEW_ID				/* parent view */
    },

	/* Temp recordings view - see filter function */
	{
        E_RCM_VIEW_TEMP_RECORDINGS_ID,		/* Global ID of this view */
		MAX_ACTIVE_RECORDINGS,				/* max items */
		1,									/* max concurrent open iterators */
		TEMP_REC_Filter,					/* filter function */
		XNULL,								/* Comparator */
		E_OBC_VIEW_TYPE_DYNAMIC,			/* View type */
        E_OBC_VIEW_PROFILE_STANDARD,        /* View profile */
		0,									/* Data size */
		1,									/* view instances num */
		XTRUE,								/* shared */
		XNULL,								/* Default data */
		E_RCM_DEFAULT_VIEW_ID				/* parent view */
	},
	/* View over the jobs that are participating in tuner immediate conflict.*/
	{
        E_RCM_VIEW_PARTICPATING_JOBS_IN_IMM_TUNER_CONFLICT_VIEW_ID,	/* Global ID of this view */
		MAX_PARTICIPATING_JOBS_IN_IMM_TUNER_CONFLICT,/* max items */
		1,									/* max concurrent open iterators */
		TunerImmConfParticipatingJobsFilter,/* filter function */
		XNULL,								/* Comparator */
		E_OBC_VIEW_TYPE_SNAPSHOT,			/* View type */
        E_OBC_VIEW_PROFILE_STANDARD,		/* View profile */
		sizeof(XBOOL),						/* Data size */
		1,									/* view instances num */
		XFALSE,								/* shared */
		XNULL,								/* Default data */
		E_RCM_DEFAULT_VIEW_ID				/* parent view */
	},

	/* View over affecting or dependent jobs (depending on data) of
	tuner immediate conflict. The view is sorted according to XT-T314 section 6,
	considering both primary and secondary priorities. */
	{
        E_RCM_VIEW_TIC_JOBS_VIEW_ID,		/* Global ID of this view */
		MAX_TIC_JOBS_IN_VIEW,				/* max items */
		3,									/* max concurrent open iterators */
		TunerImmConfFilter,					/* filter function */
		TunerImmConfComparator,				/* Comparator */
		E_OBC_VIEW_TYPE_SNAPSHOT,			/* View type */
        E_OBC_VIEW_PROFILE_STANDARD,		/* View profile */
		sizeof(TUNER_IMM_CONF_VIEW_DATA),	/* Data size */
		2,									/* view instances num */
		XFALSE,								/* shared */
		XNULL,								/* Default data */
		E_RCM_DEFAULT_VIEW_ID				/* parent view */
	},
	/* View over the relevant jobs for FF algorithm. */
	{
        E_RCM_VIEW_RELEVANT_JOBS_FOR_FF_ALGORITHM_VIEW_ID,	/* Global ID of this view */
		MAX_JOBS_IN_FF,						/* max items */
		2,									/* max concurrent open iterators */ /* this has been increased from 1 to 2 as two iterators are used concurrently in case of tbr sharing with live to detect conflicts */
		RelevantJobsToFF,					/* filter function */
		XNULL,								/* Comparator */
		E_OBC_VIEW_TYPE_SNAPSHOT,			/* View type */
        E_OBC_VIEW_PROFILE_STANDARD,		/* View profile */
		sizeof(FF_VIEW_DATA),				/* Data size */
		1,									/* view instances num */
		XFALSE,								/* shared */
		XNULL,								/* Default data */
		E_RCM_DEFAULT_VIEW_ID				/* parent view */
	},

	/* View over the live jobs. */
	{
        E_RCM_VIEW_LIVE_JOBS_VIEW_ID,		/* Global ID of this view */
		MAX_LIVE_JOBS,						/* max items */
		1,									/* max concurrent open iterators */
		LiveFilter,							/* filter function */
		XNULL,								/* Comparator */
		E_OBC_VIEW_TYPE_DYNAMIC,			/* View type */
        E_OBC_VIEW_PROFILE_STANDARD,		/* View profile */
		sizeof(RCM_JOB_TYPE),				/* Data size */
		1,									/* view instances num */
		XTRUE,								/* shared */
		XNULL,								/* Default data */
		E_RCM_DEFAULT_VIEW_ID				/* parent view */
	},
        /* View over all recording on the network quota */
	{
        E_RCM_VIEW_LP_NETWORK_PVOD_ID,      /* Global ID of this view */
        MAX_NETWORK_RECORDINGS,             /* max items */
		1,									/* max concurrent open iterators */
        LP_PVOD_REC_Filter,                 /* filter function */
        LP_PVOD_REC_Comparator,             /* Comparator */
		E_OBC_VIEW_TYPE_SNAPSHOT,			/* View type */
        E_OBC_VIEW_PROFILE_LEAST_N,			/* View profile */
        sizeof(QUOTA_FILTER_DATA),          /* Data size */
		1,									/* view instances num */
        XFALSE,                             /* shared */
		XNULL,								/* Default data */
		E_RCM_DEFAULT_VIEW_ID				/* parent view */
    },
	/* View over all active recording on the network quota */
	{
		E_RCM_VIEW_ACTIVE_PVOD_ID,      /* Global ID of this view */
		1,								/* max items */
		1,									/* max concurrent open iterators */
		LP_ACTIVE_PVOD_REC_Filter,          /* filter function */
		XNULL,								/* Comparator */
		E_OBC_VIEW_TYPE_SNAPSHOT,			/* View type */
		E_OBC_VIEW_PROFILE_SINGLE_ITEM,		/* View profile */
		0,                                  /* Data size */
		1,									/* view instances num */
		XFALSE,                             /* shared */
		XNULL,								/* Default data */
		E_RCM_DEFAULT_VIEW_ID				/* parent view */
	},
        /* View over all stored recording on certain quota */
	{
        E_RCM_VIEW_LP_QUOTA_STORED_ID,      /* Global ID of this view */
        MAX_QUOTA_LP_VIEW_SIZE,             /* max items */
        1,                                  /* max concurrent open iterators */
        LP_REC_TO_DELETE_Filter,            /* filter function */
        LP_REC_TO_DELETE_Comparator,        /* Comparator */
        E_OBC_VIEW_TYPE_SNAPSHOT,           /* View type */
        E_OBC_VIEW_PROFILE_LEAST_N,         /* View profile */
        sizeof(QUOTA_FILTER_DATA),       /* Data size */
        MAX_CLIENT_INSTANCES,               /* view instances num */
        XFALSE,                             /* shared */
		XNULL,								/* Default data */
		E_RCM_DEFAULT_VIEW_ID				/* parent view */
    },
    /* View over the jobs that are participating in immediate recording conflict.*/
	{
        E_RCM_VIEW_JOBS_IN_IMM_REC_CONFLICT_ID, /* Global ID of this view */
		MAX_PARTICIPATING_JOBS_IN_IMM_TUNER_CONFLICT,/* max items */
		1,									/* max concurrent open iterators */
        TunerImmRecJobsFilter,              /* filter function */
		XNULL,								/* Comparator */
		E_OBC_VIEW_TYPE_SNAPSHOT,			/* View type */
        E_OBC_VIEW_PROFILE_STANDARD,		/* View profile */
        sizeof(XRCM_JOB_HANDLE),            /* Data size */
		1,									/* view instances num */
		XFALSE,								/* shared */
		XNULL,								/* Default data */
		E_RCM_DEFAULT_VIEW_ID				/* parent view */
	},
#if defined (XTVSER_FEATURE_SIDELOADING_SUPPORT) || defined (XTVSER_FEATURE_STREAMING_SUPPORT)
    /* View over the jobs that are participating in decoder conflict.*/
    {
        E_RCM_VIEW_PARTICPATING_JOBS_IN_DECODER_CONFLICT_VIEW_ID, /* Global ID of this view */
        MAX_PARTICIPATING_JOBS_IN_IMM_DECODER_CONFLICT,/* max items */
        1,                                  /* max concurrent open iterators */
        DecoderConfParticipatingJobsFilter,/* filter function */
        XNULL,                              /* Comparator */
        E_OBC_VIEW_TYPE_SNAPSHOT,           /* View type */
        E_OBC_VIEW_PROFILE_STANDARD,        /* View profile */
        sizeof(XBOOL),                      /* Data size */
        1,                                  /* view instances num */
        XFALSE,                             /* shared */
        XNULL,                              /* Default data */
        E_RCM_DEFAULT_VIEW_ID               /* parent view */
    },
#endif
    {
        E_RCM_VIEW_ID_PARTICPATING_JOBS_IN_RIC, /* Global ID of this view */
        MAX_PARTICIPATING_JOBS_IN_IMM_CONFLICT,   /* max items */
        1,                                        /* max concurrent open iterators */
        RIC_ParticipatingJobFilter,  /* filter function */
        XNULL,                                    /* Comparator */
        E_OBC_VIEW_TYPE_SNAPSHOT,                 /* View type */
        E_OBC_VIEW_PROFILE_STANDARD,              /* View profile */
        sizeof(RCM_RESOURCE_TYPE),                /* Data size */
        1,                                        /* view instances num */
        XFALSE,                                   /* shared */
        0,                                    /* Default data */
        E_RCM_DEFAULT_VIEW_ID                     /* parent view */
     },

    /* View over affecting or dependent jobs (depending on data) of
    tuner immediate conflict */
    {
        E_RCM_VIEW_RIC_JOBS_VIEW_ID,        /* Global ID of this view */
        MAX_RIC_JOBS_IN_VIEW,               /* max items */
        3,                                  /* max concurrent open iterators */
        ResImmConfFilter,               /* filter function */
        ResImmConfComparator,           /* Comparator */
        E_OBC_VIEW_TYPE_SNAPSHOT,           /* View type */
        E_OBC_VIEW_PROFILE_STANDARD,        /* View profile */
        sizeof(RIC_VIEW_DATA),  /* Data size */
        2,                                  /* view instances num */
        XFALSE,                             /* shared */
        XNULL,                              /* Default data */
        E_RCM_DEFAULT_VIEW_ID               /* parent view */
    }
};

int proj_views_table_size = sizeof(proj_views_table)/sizeof(proj_views_table[0]);
/*****************************************************************************\
  \Public Functions bodies
\*****************************************************************************/
/*===========================================================================*/
PUBFUNC XSTATUS PROJ_ObcViewsConfig (void)
{
	XDEBUG_DEFINE_FUNC(PROJ_ObcViewsConfig)

	XSTATUS				stat = X_OK;
	OBC_DESCRIPTION		*p_obc_table;
	XULONG				obc_table_size;
	PLG_CONFIG_FUNCS	*p_config_funcs;
	int					i;
	int	view_table_size = sizeof(proj_views_table)/sizeof(proj_views_table[0]);
	static int table_actual_size = -1;

	stat = PLG_CFG_FUNCS_Get(&p_config_funcs);
	XERR_OK_AB(stat);

	stat = p_config_funcs->get_obc_description_table(&p_obc_table,
		&obc_table_size);
	XERR_OK_AB(stat);

	stat = OBC_VIEWS_SetSpecificOBCs(p_obc_table, (int)obc_table_size);
	XERR_OK_AB(stat);

	/* the procedure of wiping out non-relevant must be done only once and not
	per each init (the table is read only). Therefore the static variable
	table_actual_size is init to -1 to indicate it was
	not initialized. After its initialization no further modifications are made
	to the table */

	if(table_actual_size == -1)
	{
		/* removing from view table views that are not relevant for the current
		run-time profile */
		i = 0;

		while(i < view_table_size)
		{
			if(XTRUE==p_config_funcs->is_view_type_relevant(proj_views_table[i].id))
			{
				++i;
			}
			else
			{
				/* copying the view description in last row to current position and
				trimming the size of the table */
				--view_table_size;
				proj_views_table[i] = proj_views_table[view_table_size];
			}
		}

		table_actual_size = view_table_size;
	}

	stat = OBC_VIEWS_SetSpecificViews(proj_views_table, table_actual_size);
	XERR_OK_AB(stat);

	XDEBUG_EXIT_POINT;

	return stat;
}



/*****************************************************************************\
	\Private functions Bodies
\*****************************************************************************/

/*===========================================================================*/
PRVFUNC XBOOL RESOURCE_USE_GeneralFilter(
	_in_ RCM_JOB						*p_job,
	_in_ RCM_RESOURCE_USES_ASSIGNMENT	*p_use_assignment,
	_in_ RCM_USE_ASSIGNMENT_STATE		states_list[],
	_in_ int							states_list_size)
{
	XDEBUG_DEFINE_FUNC(RESOURCE_USE_GeneralFilter)

	XSTATUS stat = X_OK;
	RCM_RESOURCE_USES_ASSIGNMENT_SET job_assignment;
	/* resource uses set browsing variables */
	RCM_RESOURCE_USES_ASSIGNMENT	*p_resource;
	RCM_USE_ASSIGNMENT				*p_use;
	/* return value */
	XBOOL result = XFALSE;

	stat = JOB_GetCurrentAssignment(p_job, &job_assignment);
	XERR_OK_AB(stat);

	stat = RESOURCES_SET_FindResource(
		&job_assignment, &p_use_assignment->resource_identifier, &p_resource);
	XERR_OK_AB(stat);

	/* check for use only if resource was found */
	if(p_resource)
	{
		stat = RESOURCE_FindUse(p_resource,
			p_use_assignment->use_assignments[0].resource_use.use_type, &p_use);
		XERR_OK_AB(stat);

		/* check status only if use found */
		if(p_use)
		{
			if(FindStateInList(states_list, states_list_size, p_use->state) >= 0)
			{
				result = XTRUE;
			}
		}
	}

	XDEBUG_EXIT_POINT;

	return result;
}

/*===========================================================================*/
PRVFUNC int FindStateInList(
	_in_ RCM_USE_ASSIGNMENT_STATE	states_list[],
	_in_ int						list_size,
	_in_ RCM_USE_ASSIGNMENT_STATE	state)
{
	/* XDEBUG_DEFINE_FUNC(FindStateInList) */

	for(--list_size ; list_size >= 0 ; --list_size)
	{
		if(state == states_list[list_size])
		{
			break;
		}
	}

	return list_size;
}

/*===========================================================================*/
PRVFUNC XBOOL RESOURCE_USE_HOLDERS_Filter(
                                _in_ OBC_OBJECT      obj,
                                _in_ void            *p_data)
{
	/* XDEBUG_DEFINE_FUNC(RESOURCE_USE_HOLDERS_Filter) */

	RCM_USE_ASSIGNMENT_STATE states[] = {
		E_RCM_USE_ASSIGNMENT_STATE_ASSIGNED, E_RCM_USE_ASSIGNMENT_STATE_PENDING
	};

    RCM_JOB                         *p_job = (RCM_JOB *)obj;
    RCM_RESOURCE_USES_ASSIGNMENT    *p_use_assignment;

    p_use_assignment = (RCM_RESOURCE_USES_ASSIGNMENT *)p_data;

	return RESOURCE_USE_GeneralFilter(
		p_job, p_use_assignment, states, sizeof(states)/sizeof(states[0]));
}

/*===========================================================================*/
PRVFUNC XBOOL RESOURCE_USE_RELEASERS_Filter(
                                _in_ OBC_OBJECT      obj,
                                _in_ void            *p_data)
{
	/* XDEBUG_DEFINE_FUNC(RESOURCE_USE_RELEASERS_Filter) */

	RCM_USE_ASSIGNMENT_STATE states[] = {
		E_RCM_USE_ASSIGNMENT_STATE_RELEASING
	};
    RCM_JOB                         *p_job = (RCM_JOB *)obj;
    RCM_RESOURCE_USES_ASSIGNMENT    *p_use_assignment;

    p_use_assignment = (RCM_RESOURCE_USES_ASSIGNMENT *)p_data;

	return RESOURCE_USE_GeneralFilter(
		p_job, p_use_assignment, states, sizeof(states)/sizeof(states[0]));
}

/*---------------------------------------------------------------------------*/
PRVFUNC XBOOL BY_PROG_ID_Filter(OBC_OBJECT obj, void* data)
/*!<
  \Description: Returns XTRUE if job object (cast from obj) has the same
				prog id as payload data prog id.
  \Parameters:
      \- obj : Job which prog id is tested.
      \- data : sought prog id.
  \Returns: See description.
\*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC(BY_PROG_ID_Filter)

	XSTATUS					stat = X_OK;
    RCM_JOB               *job = (RCM_JOB *)obj;
    JOB_SEARCH_DATA  *queryData = (JOB_SEARCH_DATA *) data;
	RCM_JOB_PROPERTY_VALUE	prop_value;

	RCM_JOB_TYPE		  jobType; /* Job's type */
	XPROGRAM_ID			  prog_id = XPROGRAM_ID_ILLEGAL;
	CDL_JOB				  *p_cdl_job;

	/* Indicate whether job passed the filter */
	XBOOL					result = XFALSE;

	stat = JOB_GetType (job, &jobType);
	XERR_AB( stat==X_OK );

	switch (jobType)
	{

		case E_RCM_JOB_TYPE_RECORDING:
			stat = JOB_GetProp(job, E_REC_PROP_PROG_ID, PROP_USE_ILLEGAL, &prop_value);
			XERR_OK_AB(stat);
			prog_id = prop_value.value.ulongVal;

			break;

		case E_RCM_JOB_TYPE_CDL:
			p_cdl_job = (CDL_JOB*)job;
			prog_id = p_cdl_job->prog_id;

			break;
#ifdef XTVSER_FEATURE_SIDELOADING_SUPPORT
		case E_RCM_JOB_TYPE_TRANSCODE:
			stat = JOB_GetProp(job, E_TRANSCODE_JOB_PROP_PROG_ID, PROP_USE_ILLEGAL, &prop_value);
			XERR_OK_AB(stat);
			prog_id = prop_value.value.ulongVal;

			break;
#endif
		default:
			/* only CDL and RECORDING are relevant */
			break;
	}

	if(prog_id == queryData->info.program_id)
	{
		result = XTRUE;
	}

	XDEBUG_EXIT_POINT;
    return result;
}

/*---------------------------------------------------------------------------*/
PRVFUNC XBOOL LP_REC_TO_DELETE_Filter(
		_in_		OBC_OBJECT			obj,
		_in_		void				*p_data)
/*!<
  \Description: Filters stored recordings. A job is considered as a stored
				recording if it does not logically hold open_credit disk
				but has fixed disk assigned.
  \Parameters:
      \- obj : The filtered job
      \- p_data : Includes:
                 - Quota id for filtering by quotas
                 - Either a valid or an invalid job handle. Used in case all
                   active recordings are of lower priority than stored recordings.
                   In case there is only a single active recording we do not
                   want it displayed in both lines of Disk Immediate OSD, so we
                   filter it out of this view.
  \Returns: XTRUE if job is a stored recording,
			XFALSE otherwise and in error cases.
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(LP_REC_TO_DELETE_Filter)
	XSTATUS								stat = X_OK;

	RCM_JOB							*p_job = (RCM_JOB *)obj;
	RCM_JOB_TYPE					job_type;
	XRCM_JOB_HANDLE					job_handle = XRCM_JOB_HANDLE_ILLEGAL;
	XBOOL							result = XFALSE;
	RCM_RESOURCE_USES_ASSIGNMENT	resource;
	RCM_USE_ASSIGNMENT_STATE		holding_state = E_RCM_USE_ASSIGNMENT_STATE_ASSIGNED;
    XRCM_JOB_HANDLE                 payload_handle = XRCM_JOB_HANDLE_ILLEGAL;
    XQUOTA_ID                       associated_quota;


    QUOTA_FILTER_DATA   *p_filter_data = (QUOTA_FILTER_DATA *)p_data;

    if ( p_filter_data != XNULL ){
        payload_handle = p_filter_data->job_handle;
    }
    else
    {
        return XFALSE;
    }
	stat = JOB_GetHandle (p_job, &job_handle);
	XERR_OK_AB(stat);

	stat = JOB_GetType(p_job, &job_type);
	XERR_OK_AB(stat);


    if (payload_handle != job_handle && job_type == E_RCM_JOB_TYPE_RECORDING)
	{
        if ( p_filter_data->quota_id != XQUOTA_ID_ILLEGAL ) {
            stat = JOB_GetAssociatedStorage (p_job, (void*)&associated_quota);
            XERR_OK_AB(stat);

            /* recording must be on requested quota*/
            if ( associated_quota != p_filter_data->quota_id)
			{
                return XFALSE;
            }
        }

#ifdef XTVSER_FEATURE_CSER_ENABLE
		{
			RCM_JOB_PROPERTY_VALUE	prop_value;

			/* recording must have push content booking type */
			stat = JOB_GetProp (p_job, E_REC_PROP_BOOKING_TYPE, PROP_USE_ILLEGAL, &prop_value);
			XERR_OK_AB(stat);

			if((prop_value.value.ulongVal & F_XBOOKING_TYPE_CSER) != 0)
			{
				return XFALSE;
			}
		}
#endif /*XTVSER_FEATURE_CSER_ENABLE*/

		resource.resource_identifier.resource_type = F_RCM_RESOURCE_TYPE_DISK;
		resource.resource_identifier.host_id = RCM_HOST_ID_ILLEGAL;
		resource.resource_identifier.instance_id = p_filter_data->disk_instance_id; /* might be RCM_RESOURCE_INSTANCE_ID_ILLEGAL */

		resource.num_uses = 1;
		resource.use_assignments[0].resource_use.use_type = E_RCM_USE_TYPE_DISK_SPACE;

		result = RESOURCE_USE_GeneralFilter(p_job, &resource, &holding_state, 1);

         /*fix for the issue 1917242*/
        /*check if it has a open credit space*/
        /*current recordings should be filtered out*/
        if(result == XTRUE)
        {
            resource.use_assignments[0].resource_use.use_type = E_RCM_USE_TYPE_DISK_OPEN_CREDIT_SPACE;

            result = RESOURCE_USE_GeneralFilter(p_job, &resource, &holding_state, 1);
            if (result == XTRUE)
            {
                XDEBUG_LOW_REPORT_1(0u, "current job 0x%x is recording and should not be deleted \n", job_handle);
            }
            /*jobs with open credit disk space should not be added to the delete view*/
            result = !result;
        }

	} /* if job handle != payload handle and a recording job*/

	XDEBUG_EXIT_POINT;
	return result;
}

/*---------------------------------------------------------------------------*/
PRVFUNC XBOOL ACTIVE_REC_Filter(
		_in_		OBC_OBJECT			obj,
		_in_		void				*p_data)
/*!<
  \Description: Filters active recordings. A job is considered as an active
          		recording if it has open_credit disk assigned.CDL job which is
                downloading now, has OC disk in addition to its reservation.
                CDL job should not be considered as active recording.
  \Parameters:
      \- obj : The filtered job
      \- p_data : Irrelevant - should be XNULL.
  \Returns: XTRUE if job is an active recording,
			XFALSE otherwise and in error cases.
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(ACTIVE_REC_Filter)
	XSTATUS								stat;
	RCM_JOB								*p_job = (RCM_JOB *)obj;
	RCM_RESOURCE_IDENTIFIER				resource_id;
	RCM_RESOURCE_USES_ASSIGNMENT_SET	assignment_set;
	RCM_RESOURCE_USES_ASSIGNMENT		*p_resource = XNULL;
	RCM_USE_ASSIGNMENT					*p_use = XNULL;
	RCM_USE_ASSIGNMENT					*p_reserve_use = XNULL;
	XBOOL								result = XTRUE;

	/* Next line is only for warning removal 'unused variable'*/
	p_rcm_un_used_var = (char*)p_data;

	stat = JOB_GetCurrentAssignment(p_job, &assignment_set);
	XERR_AB( stat==X_OK );

	resource_id.host_id = RCM_SINGLE_HOST;
	resource_id.instance_id = RCM_RESOURCE_INSTANCE_ID_ILLEGAL; /* means: ignore instance-id when searching disk resource */
	resource_id.resource_type = F_RCM_RESOURCE_TYPE_DISK;
	stat = RESOURCES_SET_FindResource(&assignment_set, &resource_id, &p_resource );
	XERR_OK_AB(stat);

	if ( p_resource != XNULL )
	{
		stat = RESOURCE_FindUse(p_resource, E_RCM_USE_TYPE_DISK_RESERVATION, &p_reserve_use);
		XERR_OK_AB(stat);

		stat = RESOURCE_FindUse(p_resource, E_RCM_USE_TYPE_DISK_OPEN_CREDIT_SPACE, &p_use);
		XERR_OK_AB(stat);
	}
	/* If there is no disk in job's assignment or there is no OC use of
	the disk return false or the disk is already reserved for this job. */
	if ( (p_resource == XNULL) || (p_use == XNULL) || (p_reserve_use != XNULL))
	{
		 result = XFALSE;
	}
	else
	{
		/* If the OC uses is not assigned then return false. */
		if ( p_use->state != E_RCM_USE_ASSIGNMENT_STATE_ASSIGNED )
		{
			result = XFALSE;
		}
	}

	XDEBUG_EXIT_POINT;
	return result;
}


/*---------------------------------------------------------------------------*/
PRVFUNC XBOOL LP_REC_TO_STOP_Filter(
		_in_		OBC_OBJECT			obj,
		_in_		void				*p_data)
/*!<
  \Description: Filters active recordings. A job is considered as an active
				recording if it has open_credit disk assigned.
				In addition, accepts jobs with same handle as payload data,
				if it is not XNULL.
  \Parameters:
      \- obj : The filtered job
      \- p_data : Includes:
                - quota_id for filtering by quotas
                - job_handle, May be XNULL or a XRCM_JOB_HANDLE. if it is a job handle,
				  and filtered job has same handle it is filtered in.
  \Returns: XTRUE if job is an active recording,
			XFALSE otherwise and in error cases.
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(LP_REC_TO_STOP_Filter)

	XSTATUS stat = X_OK;

	RCM_JOB					*p_job = (RCM_JOB *)obj;
    XRCM_JOB_HANDLE         payload_handle = XRCM_JOB_HANDLE_ILLEGAL;
	XRCM_JOB_HANDLE			job_handle = XRCM_JOB_HANDLE_ILLEGAL;
	XBOOL					result = XFALSE;
    XQUOTA_ID               associated_quota;
    QUOTA_FILTER_DATA       *p_filter_data = (QUOTA_FILTER_DATA *)p_data;
	RCM_RESOURCE_IDENTIFIER				resource_id;
	RCM_RESOURCE_USES_ASSIGNMENT_SET	assignment_set;
	RCM_RESOURCE_USES_ASSIGNMENT		*p_resource = XNULL;
	RCM_USE_ASSIGNMENT					*p_use = XNULL;
	RCM_USE_ASSIGNMENT					*p_reserve_use = XNULL;

    if ( p_filter_data != XNULL ){
        payload_handle = p_filter_data->job_handle;
    }

	stat = JOB_GetHandle (p_job, &job_handle);
	XERR_OK_AB(stat);

    if ( p_filter_data->quota_id != XQUOTA_ID_ILLEGAL )
	{
        stat = JOB_GetAssociatedStorage (p_job, (void*)&associated_quota);
        XERR_OK_AB(stat);

#ifdef XTVSER_FEATURE_CSER_ENABLE
		  if(p_filter_data->quota_id == XQUOTA_ID_NETWORK)
		  {
			  RCM_JOB_TYPE 			  jobType;
			  RCM_JOB_PROPERTY_VALUE  prop_value;

			  stat = JOB_GetType (p_job, &jobType);
			  XERR_AB( stat==X_OK );

			  if (jobType == E_RCM_JOB_TYPE_RECORDING)
			  {
				  /* recording must have push content booking type */
				  stat = JOB_GetProp (p_job, E_REC_PROP_BOOKING_TYPE, PROP_USE_ILLEGAL, &prop_value);
				  XERR_OK_AB(stat);

				  if((prop_value.value.ulongVal & F_XBOOKING_TYPE_CSER) != 0)
				  {
				  		associated_quota = p_filter_data->quota_id;
				  }
			  }
		  }
#endif /*XTVSER_FEATURE_CSER_ENABLE*/

        /* job must be on requested quota*/
		if ( associated_quota != p_filter_data->quota_id )
		{
			result = XFALSE;
        }
		/* Check if filtering by a specific job handle */
		else if (payload_handle != XRCM_JOB_HANDLE_ILLEGAL)
		{
			if (job_handle == payload_handle)
			{
				result = XTRUE;
			}
		}
		/* General filtration */
		else
		{
			/* filter active recording by disk instance id */
			result = XTRUE;
			stat = JOB_GetCurrentAssignment(p_job, &assignment_set);
			XERR_AB( stat==X_OK );

			resource_id.host_id = RCM_SINGLE_HOST;
			resource_id.instance_id = p_filter_data->disk_instance_id; /* might be RCM_RESOURCE_INSTANCE_ID_ILLEGAL, which means: ignore instance-id when searching disk resource */
			resource_id.resource_type = F_RCM_RESOURCE_TYPE_DISK;
			stat = RESOURCES_SET_FindResource(&assignment_set, &resource_id, &p_resource );
			XERR_OK_AB(stat);

			if ( p_resource != XNULL )
			{
				stat = RESOURCE_FindUse(p_resource, E_RCM_USE_TYPE_DISK_RESERVATION, &p_reserve_use);
				XERR_OK_AB(stat);

				stat = RESOURCE_FindUse(p_resource, E_RCM_USE_TYPE_DISK_OPEN_CREDIT_SPACE, &p_use);
				XERR_OK_AB(stat);
			}
			/* If there is no disk in job's assignment or there is no OC use of
			the disk return false or the disk is already reserved for this job. */
			if ( (p_resource == XNULL) || (p_use == XNULL) || (p_reserve_use != XNULL))
			{
				result = XFALSE;
			}
			else
			{
				/* If the OC uses is not assigned then return false. */
				if ( p_use->state != E_RCM_USE_ASSIGNMENT_STATE_ASSIGNED )
				{
					result = XFALSE;
				}
			}
		}
	} /* if (relevant quota id) */

	XDEBUG_EXIT_POINT;
	if (result == XTRUE)
	{
		XDEBUG_LOW_REPORT_1(0u, "Filtered 0x%x in", job_handle);
	}
	return result;
}



/*---------------------------------------------------------------------------*/
PRVFUNC int LP_REC_TO_STOP_Comparator(
							  _in_ const OBC_OBJECT		lhs_obj,
							  _in_ const OBC_OBJECT		rhs_obj,
							  _in_ void					*p_data)
/*!<
  \Description: Comparator for Lowest Priority recording views. Based on the
				conflict policy comparator for Disk Immediate Conflicts.
  \Parameters:
      \- lhs_obj : Left hand side job
      \- rhs_obj : Right hand side job
      \- p_data : May be XNULL or a XRCM_JOB_HANDLE. if it is a job handle,
				  and it matches a job handle of one of the jobs, then that job
				  is of lower priority than the second job.
  \Returns: See CP_CompareJobs().
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(LP_REC_TO_STOP_Comparator)

	XSTATUS stat = X_OK;
    XRCM_JOB_HANDLE      payload_handle = XRCM_JOB_HANDLE_ILLEGAL;
    QUOTA_FILTER_DATA   *p_filter_data = (QUOTA_FILTER_DATA *)p_data;

	/* Casting OBC objects to RCM jobs */
	RCM_JOB *p_lhs_job = (RCM_JOB*)lhs_obj;
	XRCM_JOB_HANDLE	lhs_handle = XRCM_JOB_HANDLE_ILLEGAL;
	RCM_JOB *p_rhs_job = (RCM_JOB*)rhs_obj;
	XRCM_JOB_HANDLE	rhs_handle = XRCM_JOB_HANDLE_ILLEGAL;

	int comparison_result = 0; /* Result of comparison between both jobs */

	stat = JOB_GetHandle (p_lhs_job, &lhs_handle);
	XERR_OK_AB(stat);
	stat = JOB_GetHandle (p_rhs_job, &rhs_handle);
	XERR_OK_AB(stat);

    if ( p_filter_data != XNULL ){
        payload_handle = p_filter_data->job_handle;
    }

    if (payload_handle != XRCM_JOB_HANDLE_ILLEGAL)
	{
		if (lhs_handle == rhs_handle)
		{
			comparison_result = 0;
		}
        else if (lhs_handle == payload_handle)
		{
			comparison_result = -1;
		}
        else if (rhs_handle == payload_handle)
		{
			comparison_result = 1;
		}
	}
	if (comparison_result == 0)
	{
	stat = CP_CompareJobs(p_lhs_job, p_rhs_job,
                E_CP_COMPARISON_TYPE_DISK_IMM_ACTIVE, &comparison_result);
	}
	XERR_OK_AB(stat);

	XDEBUG_EXIT_POINT;
	return comparison_result;
}

/*---------------------------------------------------------------------------*/
PRVFUNC int LP_REC_TO_DELETE_Comparator(
							  _in_ const OBC_OBJECT		lhs_obj,
							  _in_ const OBC_OBJECT		rhs_obj,
							  _in_ void					*p_data)
/*!<
  \Description: Comparator for Lowest Priority recording views. Based on the
				conflict policy comparator for Disk Immediate Conflicts.
  \Parameters:
      \- lhs_obj : Left hand side job
      \- rhs_obj : Right hand side job
      \- p_data : Irrelevant - should be XNULL
  \Returns: See CP_CompareJobs().
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(LP_REC_TO_DELETE_Comparator)

	XSTATUS stat = X_OK;

	/* Casting OBC objects to RCM jobs */
	RCM_JOB *p_lhs_job = (RCM_JOB*)lhs_obj;
	RCM_JOB *p_rhs_job = (RCM_JOB*)rhs_obj;

	int comparison_result = 0; /* Result of comparison between both jobs */

	/* Next line is only for warning removal 'unused variable'*/
	p_rcm_un_used_var = (char*)p_data;

	stat = CP_CompareJobs(p_lhs_job, p_rhs_job,
                E_CP_COMPARISON_TYPE_DISK_IMM_STORED, &comparison_result);
	XERR_OK_AB(stat);

	XDEBUG_EXIT_POINT;
	return comparison_result;
}


/*---------------------------------------------------------------------------*/
PRVFUNC XBOOL ACTIVE_BG_Filter(
		_in_		OBC_OBJECT			obj,
		_in_		void				*p_data)
/*!<
  \Description: Filters active Background recordings.
				A job is considered as an active BG recording if it is
				a recording job with recording strategy of BG, and is
				logically holding a tuner.
  \Parameters:
      \- obj : The filtered job
      \- p_data : Irrelevant - should be XNULL.
  \Returns: XTRUE if job is a active BG recording,
			XFALSE otherwise and in error cases.
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(ACTIVE_BG_Filter)

	XSTATUS					stat = X_OK;
	RCM_JOB					*p_job = (RCM_JOB *)obj;
	RCM_JOB_TYPE			job_type = E_RCM_JOB_TYPE_UNDEF;
	REC_JOB_STRATEGY		recording_strategy = E_REC_JOB_STRATEGY_UNDEF;
	JOB_ASSOCIATION_WITH_RESOURCE		res_association;
	XBOOL					result = XFALSE;

	/* Next line is only for warning removal 'unused variable'*/
	p_rcm_un_used_var = (char*)p_data;

	XDEBUG_ASSERT(p_job != XNULL);



	/* Filter out non-recording jobs */
	stat = JOB_GetType(p_job, &job_type);
	XERR_OK_AB(stat);

	if (job_type == E_RCM_JOB_TYPE_RECORDING)
	{
		/* Check if this is a BG recording */
		stat = RECORDING_JOB_GetStrategy(p_job, &recording_strategy);
		XERR_OK_AB(stat);
		if (recording_strategy == E_REC_JOB_STRATEGY_RECORD &&
			XFALSE == REC_IsFg(p_job))
		{
			/* Set data to check is job is logically holding a tuner */
			res_association.resource_type = F_RCM_RESOURCE_TYPE_TUNER;
			res_association.use_type = E_RCM_USE_TYPE_TUNER_TRIVIAL;
			res_association.use_states[0] = E_RCM_USE_ASSIGNMENT_STATE_ASSIGNED;
			res_association.use_states[1] = E_RCM_USE_ASSIGNMENT_STATE_PENDING;
			res_association.num_states = 2;

			/* Set return value if job is logically holding a tuner */
			stat = JOB_IsAssociatedWithResource(p_job, &res_association,
				&result, XNULL, XNULL);
			XERR_OK_AB(stat);
		}
	}

	XDEBUG_EXIT_POINT;
	/* Check for errors */
	result = (stat == X_OK) ? result : XFALSE;
	return result;
}

/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS IsPlayingOnOtherEPG(
					_in_		RCM_JOB				*p_job,
					_in_		XCLIENT_ID			epg_client_id,
					_out_		XBOOL				*p_is_playing_on_other_epg)
/*!<
  \Description: Checks if given job is playing back, and returns XTRUE if
				one of its playback destination clients is different than
				epg_client_id, XFALSE otherwise.
  \Parameters:
      \- p_job : Job to check
      \- epg_client_id : Client id of EPG that booked p_job
      \- p_is_playing_on_other_epg : See description
  \Returns: X_OK or X_ERROR
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(IsPlayingOnOtherEPG)

	XSTATUS stat = X_OK;

	/* Job data */
	RCM_JOB_INFO job_info;
	XPROGRAM_ID prog_id = XPROGRAM_ID_ILLEGAL;
	XPVR_PROGRAM_INFO prog_info;
	XLOCATOR play_dest;

	int num_play_clients = 0;
	XCLIENT_ID play_client_ids_arr[XPVR_MAX_DESTINATION_XCLIENTS];

	int i = 0;
	int j = 0;

	RCM_JOB_PROPERTY_VALUE	prop_value;
#ifdef DEBUG
	XRCM_JOB_HANDLE job_handle = XRCM_JOB_HANDLE_ILLEGAL;
#endif /* DEBUG */

	/* Init return value */
	*p_is_playing_on_other_epg = XFALSE;

	stat = JOB_GetProp(p_job, E_REC_PROP_IS_PLAYING, PROP_USE_ILLEGAL, &prop_value);
	XERR_OK_AB(stat);

	if (prop_value.value.boolVal == XFALSE)
	{
		/* Event is not playing at all */
		return X_OK;
	}

	/* Get job's prog_id */
	stat = JOB_GetInfo(p_job, &job_info);
	XERR_OK_AB(stat);
	prog_id = job_info.specific_info.recording_info.prog_id;

	/* Get program info */
	stat = XPVR_GetProgramInfo(prog_id, &prog_info);
	XERR_OK_AB(stat);

	for (i = 0; i < prog_info.num_play_xcons; ++i)
	{
		/* Get playback clients on destination */
		stat = XPVR_GetPlaybackDestination(prog_info.play_xcon[i], &play_dest);
		XERR_OK_AB(stat);

		stat = XPVR_GetDestinationClients(&play_dest, &num_play_clients,
			play_client_ids_arr);
		XERR_OK_AB(stat);

		/* Check if at least 1 playback client on destination is different
		than the EPG that performed the booking */
		for (j = 0; j < num_play_clients; ++j)
		{
			if (play_client_ids_arr[j] != epg_client_id)
			{
#ifdef DEBUG
				stat = JOB_GetHandle (p_job, &job_handle);
				XERR_OK_AB(stat);
				XDEBUG_LOW_REPORT_3(0u, "Job %d booking client %d playback client %d",
					job_handle, epg_client_id, play_client_ids_arr[j]);
#endif /* DEBUG */
				*p_is_playing_on_other_epg = XTRUE;
				break;
			} /* if playback client id is different than booking client id */

			if (*p_is_playing_on_other_epg == XTRUE)
			{
				/* Exit loop if found playback on other EPG */
				break;
			}

		} /* Inner for loop over destination clients */
	} /* Outer for loop over playback XCONNECTIONS */

	XDEBUG_EXIT_POINT;
	return stat;
}

/*****************************************************************************/
/* RM related functions for views */
/*---------------------------------------------------------------------------*/
PUBFUNC XBOOL RM_AssociateWithResource_Filter(
						_in_		OBC_OBJECT			obj,
						_in_		void*				data)
/*!<
  \Description: Filters job which has the required association with the given
  resource type. The requested resource type, its uses and their states are
  specified in the data parameter.
  \Parameters:
      \- obj : The filtered job.
      \- data : Specifies the type and assignment states of the required
				resource.
  \Returns: XTRUE if job assignment includes the required resource with
			matching assignment states, XFALSE otherwise and in error cases.
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(RM_AssociateWithResource_Filter)

	RCM_RESOURCE_USES_ASSIGNMENT_SET	assignment_set;
	RCM_RESOURCE_USES_ASSIGNMENT		*p_resource;
	RCM_USE_ASSIGNMENT					*p_use;
	XBOOL								result = XFALSE;
	int									i;
	XSTATUS								stat;
	RCM_JOB_TYPE						job_type;
	RCM_JOB								*p_job = (RCM_JOB *)obj;
	RCM_ASSOCIATE_WITH_RESOURCE_DATA	*p_view_data =
		(RCM_ASSOCIATE_WITH_RESOURCE_DATA*)data;

	stat = JOB_GetCurrentAssignment(p_job, &assignment_set);
	XERR_AB( stat==X_OK );

	stat = RESOURCES_SET_FindResource(&assignment_set, &p_view_data->resource_id,
		&p_resource );
	XERR_OK_AB(stat);
	/* If there is no such a resource type in the job assignment return false
	else continue. */
	if ( p_resource != XNULL )
	{
		if(p_view_data->use_type == E_RCM_USE_TYPE_UNDEF)
		{
			/* in any use case */
			if(p_resource->num_uses > 0)
			{
				result = XTRUE;
			}
		}
		else
		{
			/* Check if the required use of this resource exists.*/
			stat = RESOURCE_FindUse(p_resource, p_view_data->use_type, &p_use);
			XERR_OK_AB(stat);
			/* If there is no such a use return false, else continue. */
			if ( p_use != XNULL )
			{
				if(p_view_data->num_of_uses > 0)
				{
					/* Check if one of the required states of that use exists.*/
					for ( i = 0; i < p_view_data->num_of_uses; ++i)
					{
						/* If one of the requested uses is found return true */
						if ( p_use->state == p_view_data->use_states[i] )
						{
							result = XTRUE;
							break;
						}
					}
				}
				else
				{
					result = XTRUE;
				}
			}/* if p_use */
		}/* if specific use */
	}/* if p_resource */

	/* If a checking for job type should be done .*/
	if ( result == XTRUE && p_view_data->num_of_types > 0 )
	{
		/* set result to false. Will be set to true if job
		type will be found */
		result = XFALSE;

		stat = JOB_GetType(p_job, &job_type);
		XERR_OK_AB(stat);

		for ( i = 0; i < p_view_data->num_of_types; ++i )
		{
			/* If the job_type is in the required types.*/
			if ( job_type == p_view_data->job_types[i] )
			{
				result = XTRUE;
				break;
			}
		}
	}
	/*For CQ998107 limit for max number of the events that can be filtered are 44.
	  Filter the releasing recording jobs here itself so that it does not cross the filtering limit*/
	if ( result == XTRUE )
	{
		if ( ( p_view_data->use_type == E_RCM_USE_TYPE_DISK_SPACE) && \
			  ( p_view_data->use_states[0] == E_RCM_USE_ASSIGNMENT_STATE_RELEASING) && \
				( p_view_data->job_types[0] == E_RCM_JOB_TYPE_RECORDING ) )
		{

			XPROGHANDLE 						prog_handle;
			XBOOL 							is_deleted = XFALSE;

			prog_handle = REC_GetProgHandle(p_job);

			XERR_OK_AB(stat);

			/* Check if the job is set to be deleted by RCM.The checking is done directly with xcatalog,
			 * since this checking may occured in 'close context' in other words:
			 * right after RCM has set this property see implementation notes in
			 * CQ135560
			 */
			 stat = RCM_DB_PROVIDER_GetBool(p_job->db_handle, prog_handle,
													E_XCATALOG_PROP_CONFLICT_MARKED_DELETED,
													&is_deleted);

			XERR_OK_AB(stat);
			if ( XFALSE == is_deleted)
			{
				result = XTRUE;
			}
			else
			{
				result = XFALSE;
			}
		}
	}
	XDEBUG_EXIT_POINT;
	return result;
}

/*---------------------------------------------------------------------------*/
PRVFUNC XBOOL RM_WaitForResource_Filter(
						_in_		OBC_OBJECT			obj,
						_in_		void*				data)
/*!<
  \Description: Filters jobs that are waiting for a resource. A job is
				considered as waiting for a resource if the resource
				appears in the job's requirement, and the job is not logically
				holding the resource.
  \Parameters:
      \- obj : Filtered job
      \- data : Resource type
  \Returns: XTRUE if job is waiting for resource,
			XFALSE otherwise and in case of error.
\*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC(RM_WaitForResource_Filter)

	XSTATUS								stat;
	RCM_JOB								*p_job = (RCM_JOB *)obj;
	/* Result variable declaration + safe init */
	RCM_RESOURCE_USES_ASSIGNMENT		*p_resource = XNULL;
	JOB_REQUIREMENT						temp_job_req;

	RCM_ASSOCIATE_WITH_RESOURCE_DATA	*p_view_data
		= (RCM_ASSOCIATE_WITH_RESOURCE_DATA*)data;

	/* Gets the resources that the job requires and doesn't logically holds them. */
	stat = JOB_GetRequiredResourcesOnly(p_job, &temp_job_req);
	XERR_AB( stat==X_OK );

	if( temp_job_req.num_configs > 0 )
	{
		/* If the required resource type (that was given as data) doesn't exist in
		temp_job_req, then the job doesn't wait for it, return XTRUE. */
		/* Assuming only one configuration requirement for job, this is why I use configs[0] */
		stat = RESOURCES_SET_FindResource(&temp_job_req.configs[0].resources,
			&p_view_data->resource_id, &p_resource);
		XERR_AB( stat==X_OK );

		if ( !p_resource )
		{
			return XFALSE;
		}
		else /* The resource was found in temp_job_req */
		{
			return XTRUE;
		}/* else */
	}
	XDEBUG_EXIT_POINT;

	return XFALSE;
}

/*****************************************************************************/
/* Tuner booking conflict view functions */
/*****************************************************************************/

/*---------------------------------------------------------------------------*/
PRVFUNC int TUNER_BOOK_ByPriority_Comparator(
                    _in_        const OBC_OBJECT          lhs_obj,
                    _in_        const OBC_OBJECT          rhs_obj,
		    _in_		void		*data)
/*!<
  \Description: Compares between two jobs by their priority under the Tuner
				Booking Conflict scheme.
  \Parameters:
      \- lhs_obj : Left hand side job.
      \- rhs_obj : Right hand side job.
  \Returns: See CP_CompareJobs().
\*---------------------------------------------------------------------------*/
{

    XDEBUG_DEFINE_FUNC(TUNER_BOOK_ByPriority_Comparator)
    XSTATUS     stat = X_OK;

	BOOK_CONF_BUILD_DATA *p_buildData = (BOOK_CONF_BUILD_DATA*)data;

	RCM_JOB     *p_lhs_job = (RCM_JOB*)lhs_obj;
	RCM_JOB     *p_rhs_job = (RCM_JOB*)rhs_obj;

	XBOOL		is_playing_on_other_epg = XFALSE;

	int         result = 0;

	/* If the system supports multiple EPG's a job that plays on other EPG
	has higher priority */
	if(XFALSE == FW_CFG_FUNCS_GetConfigFlagState(E_PLG_CONFIG_FLAG_SINGLE_EPG))
	{
		/* DD FRS 1.8.3 - As agreed with Dounia from Sky
		In case two programmes are being played back at the same time, the
		programme viewed at the other location will be given highest priority */
		stat = IsPlayingOnOtherEPG(p_lhs_job,
			p_buildData->booking_client_id, &is_playing_on_other_epg);
		XERR_OK_AB(stat);
		if (is_playing_on_other_epg == XTRUE)
		{
			/* lhs job has the highest priority according to requirement.
			Return value is absed on the fact that the view is sorted in
			descending order. */
			return -1;
		}

		stat = IsPlayingOnOtherEPG(p_rhs_job,
			p_buildData->booking_client_id, &is_playing_on_other_epg);
		XERR_OK_AB(stat);
		if (is_playing_on_other_epg == XTRUE)
		{
			/* rhs job has the highest priority according to requirement.
			Return value is absed on the fact that the view is sorted in
			descending order. */
			return 1;
		}
	}

	/* Continue with comparing priorities according to XT-T314 */
	stat = CP_CompareJobs(p_lhs_job, p_rhs_job, E_CP_COMPARISON_TYPE_TUNER_BOOK_BY_PRIORITY, &result);
	XERR_OK_AB(stat);

	XDEBUG_EXIT_POINT;
    return result;
}

/*---------------------------------------------------------------------------*/
PRVFUNC int TUNER_BOOK_ByTime_Comparator(
                    _in_        const OBC_OBJECT          lhs_obj,
                    _in_        const OBC_OBJECT          rhs_obj,
					_in_		void			          *p_data)
/*!<
  \Description: Compares between two jobs according to time under the Tuner Booking
				Conflict scheme.
  \Parameters:
      \- lhs_obj : Left hand side job.
      \- rhs_obj : Right hand side job.
  \Returns: See CP_CompareJobs().
\*---------------------------------------------------------------------------*/
{

    XDEBUG_DEFINE_FUNC(TUNER_BOOK_ByTime_Comparator)
    XSTATUS     stat = X_OK;
    RCM_JOB     *p_job1 = (RCM_JOB*)lhs_obj;
    RCM_JOB     *p_job2 = (RCM_JOB*)rhs_obj;
    int         result = 0;

	/* Next line is only for warning removal 'unused variable'*/
	p_rcm_un_used_var = (char*)p_data;

    stat = CP_CompareJobs(p_job1, p_job2, E_CP_COMPARISON_TYPE_TUNER_BOOK_BY_TIME, &result);
    XERR_OK_AB(stat);

	XDEBUG_EXIT_POINT;
    return result;
}

/*---------------------------------------------------------------------------*/
PRVFUNC XBOOL REMINDER_BOOK_Filter(
                    _in_        OBC_OBJECT          obj,
                    _in_        void                *p_data)
/*!<
  \Description: Filters jobs for Tuner Booking Conflict according to
				CP_FilterJob().
  \Parameters:
      \- obj : Filtered job
      \- p_data : Filtration criteria. See CP_FilterJob().
  \Returns: See CP_FilterJob().
\*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC(REMINDER_BOOK_Filter)

    XSTATUS			stat = X_OK;
    RCM_JOB			*p_job = (RCM_JOB*)obj;
    XBOOL			result = XFALSE;

    stat = CP_FilterJob(p_job, p_data, E_CP_FILTERING_TYPE_REMINDER_BOOK, &result);
	XERR_AB(stat == X_OK);

	XDEBUG_EXIT_POINT;
    return result;
}

/*---------------------------------------------------------------------------*/
PRVFUNC XBOOL TEMP_REC_Filter(
                                _in_        OBC_OBJECT          obj,
                                _in_        void                *p_data)
/*!<
  \Description: Accepts only recordings that are either temp or temp BG.
				Rejects all other jobs (including temp SRB).
				Assumes additional data is XNULL.
  \Parameters:
      \- obj : Job to check
      \- p_data : Additional data.
  \Returns: XTRUE if job passes filter, XFALSE otherwise.
\*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC(TEMP_REC_Filter)

    XSTATUS				stat = X_OK;
    RCM_JOB				*p_job = (RCM_JOB*)obj;
    XBOOL				result = XFALSE;

	RCM_JOB_TYPE		job_type = E_RCM_JOB_TYPE_UNDEF;
    XBOOL               is_temp = XFALSE;
    XBOOL               is_temp_bg = XFALSE;

	/* Next line is only for warning removal 'unused variable'*/
	p_rcm_un_used_var = (char*)p_data;

	stat = JOB_GetType (p_job, &job_type);
	XERR_OK_AB(stat);

	if (job_type == E_RCM_JOB_TYPE_RECORDING)
	{
		/* Check relevant recording job properties */
        stat = JOB_GetPropBool(p_job, E_REC_PROP_IS_TEMP, PROP_USE_ILLEGAL, &is_temp);
		XERR_AB( stat==X_OK );

        stat = JOB_GetPropBool(p_job, E_REC_PROP_IS_TEMP_BG, PROP_USE_ILLEGAL, &is_temp_bg);
		XERR_AB( stat==X_OK );

		result = CAST2BOOL(is_temp || is_temp_bg);
	}

	XDEBUG_EXIT_POINT;
    return result;
}

/*---------------------------------------------------------------------------*/
PRVFUNC	XBOOL TunerImmConfParticipatingJobsFilter(
								_in_        OBC_OBJECT          obj,
                                _in_        void                *p_data)
/*!<
  \Description: Filters job that is participating in tuner immediate conflict.
  In other words it filters job who holds tuner or wait for tuner.
  is on.
  \Parameters:
      \- obj : The job.
      \- p_data : NO relevant data needed for this view.
  \Returns: XTRUE when the a matching job is found XFALSE otherwise.
\*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC(TunerImmConfParticipatingJobsFilter)

	XSTATUS						stat = X_OK;
	XBOOL						logically_hold = XFALSE;
	XBOOL						wait = XFALSE;
	RCM_JOB_TYPE				job_type;
    XBOOL                       isDummy;
	XBOOL						use_dummy_job = *(XBOOL*)p_data;
	RCM_ASSOCIATE_WITH_RESOURCE_DATA	logic_hold_data;
	RCM_JOB						*p_job = (RCM_JOB*)obj;
    XBOOL                       enter_job = XFALSE;
	XBOOL						is_disappeared = XFALSE;

	/* Setting the data for the logically holding view. */
	logic_hold_data.resource_id.host_id = RCM_HOST_ID_ILLEGAL;
	logic_hold_data.resource_id.instance_id = RCM_RESOURCE_INSTANCE_ID_ILLEGAL;
	logic_hold_data.resource_id.resource_type = F_RCM_RESOURCE_TYPE_TUNER;
	logic_hold_data.use_type = E_RCM_USE_TYPE_TUNER_TRIVIAL;
	logic_hold_data.num_of_uses = 0;
	/* logic_hold_data.use_states[0] = E_RCM_USE_ASSIGNMENT_STATE_ASSIGNED;
	logic_hold_data.use_states[1] = E_RCM_USE_ASSIGNMENT_STATE_PENDING; */
	logic_hold_data.num_of_types = 0;


	logically_hold = RM_AssociateWithResource_Filter(obj, &logic_hold_data);
	/* Waiting filter uses only the resource_id information, to check which job
	waits for tuner. So I can use logic_hold_data variable.*/
	wait = RM_WaitForResource_Filter(obj, &logic_hold_data);

    stat = JOB_GetType((RCM_JOB*)obj, &job_type);
    XERR_OK_AB(stat);

    enter_job = CAST2BOOL(logically_hold || wait);

    switch ( job_type ) {

        case E_RCM_JOB_TYPE_LIVE:
            /* Live job is relevant only if it is the required live job (dummy or real)*/

            stat = JOB_GetPropBool(p_job, E_LIVE_PROP_DUMMY_MONITORED, PROP_USE_ILLEGAL, &isDummy);
            XERR_OK_AB(stat);
            /* If dummy job is required and this is not a dummy job, or if this the
                * dummy job but it is not required then set flag to false.*/
            if ( (use_dummy_job && !isDummy) ||
                (!use_dummy_job && isDummy) )
            {
                enter_job = XFALSE;
            }
            break;

        case E_RCM_JOB_TYPE_RECORDING:
            /* relevant only for E_XRCM_TYPE_TUNER_IMMEDIATE_RECORDING !! */
            stat = JOB_GetPropBool(p_job, E_REC_PROP_IS_MONITORED, PROP_USE_ILLEGAL, &isDummy);
            XERR_OK_AB(stat);
            if ( isDummy ) {
                enter_job = XTRUE;
            }

            /* filtering out event which is disappeared from schedule. */
            stat = JOB_GetPropBool(p_job, E_REC_PROP_IS_DISAPPEARED, PROP_USE_ILLEGAL, &is_disappeared);
            XERR_OK_AB(stat);

            if(is_disappeared == XTRUE)
            {
                 XDEBUG_LOW_REPORT_0(0u, "job is disappeared from schedule");
                 enter_job = XFALSE;
            }

#if 0//def XTVSER_FEATURE_CSER_ENABLE
				{
					RCM_JOB_PROPERTY_VALUE	prop_val;

					stat = JOB_GetProp(p_job, E_REC_PROP_BOOKING_TYPE, PROP_USE_ILLEGAL, &prop_val);
					XERR_OK_AB(stat);

					if ( (prop_val.value.ulongVal & F_XBOOKING_TYPE_CSER) != 0 )
					{
						XDEBUG_LOW_REPORT_0(0u, "job is cser booked");
						enter_job = XFALSE;
					}
				}
#endif /*XTVSER_FEATURE_CSER_ENABLE*/
            break;

        default:
            break;
    }


	XDEBUG_EXIT_POINT;
    return enter_job;
}

#if defined (XTVSER_FEATURE_SIDELOADING_SUPPORT) || defined (XTVSER_FEATURE_STREAMING_SUPPORT)
/*---------------------------------------------------------------------------*/
PRVFUNC	XBOOL DecoderConfParticipatingJobsFilter(
								_in_        OBC_OBJECT          obj,
                                _in_        void                *p_data)
/*!<
  \Description: Filters job that is participating in decoder immediate conflict.
  In other words it filters job who holds decoder or wait for decoder.
  is on.
  \Parameters:
      \- obj : The job.
      \- p_data : NO relevant data needed for this view.
  \Returns: XTRUE when the a matching job is found XFALSE otherwise.
\*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC(DecoderConfParticipatingJobsFilter)

	XSTATUS						stat = X_OK;
	XBOOL						logically_hold = XFALSE;
	XBOOL						wait = XFALSE;
	RCM_JOB_TYPE				job_type;
	RCM_ASSOCIATE_WITH_RESOURCE_DATA	logic_hold_data;
    XBOOL                       enter_job = XFALSE;

	/* Setting the data for the logically holding view. */
	logic_hold_data.resource_id.host_id = RCM_HOST_ID_ILLEGAL;
	logic_hold_data.resource_id.instance_id = RCM_RESOURCE_INSTANCE_ID_ILLEGAL;
	logic_hold_data.resource_id.resource_type = F_RCM_RESOURCE_TYPE_DECODER;
	logic_hold_data.use_type = E_RCM_USE_TYPE_DECODER_TRIVIAL;
	logic_hold_data.num_of_uses = 0;
	logic_hold_data.num_of_types = 0;

	logically_hold = RM_AssociateWithResource_Filter(obj, &logic_hold_data);
	/* Waiting filter uses only the resource_id information, to check which job
	waits for decoder. So I can use logic_hold_data variable.*/
	wait = RM_WaitForResource_Filter(obj, &logic_hold_data);

    stat = JOB_GetType((RCM_JOB*)obj, &job_type);
    XERR_OK_AB(stat);
    if((job_type == E_RCM_JOB_TYPE_CONTENT_STREAM) || (job_type == E_RCM_JOB_TYPE_STREAMING) ||(job_type == E_RCM_JOB_TYPE_TRANSCODE))
    {
       enter_job = CAST2BOOL(logically_hold || wait);
    }
    else
    {
       enter_job = XFALSE;
    }

    XDEBUG_EXIT_POINT;
    return enter_job;
}
#endif

/*---------------------------------------------------------------------------*/
PRVFUNC XBOOL TunerImmRecJobsFilter(
								_in_        OBC_OBJECT          obj,
                                _in_        void                *p_data)
/*!<
  \Description: Filters job that is participating in recording immediate conflict.
  \Parameters:
      \- obj : The job.
      \- p_data : NO relevant data needed for this view.
  \Returns: XTRUE when the a matching job is found XFALSE otherwise.
\*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC(TunerImmRecJobsFilter)

    XSTATUS             stat = X_OK;
    RCM_JOB             *p_job = (RCM_JOB*)obj;
    RCM_JOB             *p_monitored = XNULL;
    XRCM_JOB_HANDLE     monitored_rec = *(XRCM_JOB_HANDLE*)p_data;
    XBOOL               live_dummy = XFALSE;
    XBOOL               filter_in;
    int                 result;

    filter_in = TunerImmConfParticipatingJobsFilter(obj, (void *)&live_dummy);

    /* from jobs currently holding or waiting for tuner get only jobs which are
       higher or equal to the monitored recording  */
    if ( filter_in ) {

        stat = JOBS_GetJobByHandle(monitored_rec, &p_monitored);
        XERR_OK_AB(stat);

        stat = CP_CompareJobs(p_job, p_monitored,
                              E_CP_COMPARISON_TYPE_TUNER_IMM, &result);
        XERR_OK_AB(stat);

        if ( result >= 0 ) {
            return XTRUE;
        }
        else {
            return XFALSE;
        }
    }
    XDEBUG_EXIT_POINT;
    return XFALSE;
}

/*---------------------------------------------------------------------------*/
PRVFUNC	XBOOL TunerImmConfFilter(
								_in_        OBC_OBJECT          obj,
                                _in_        void                *p_data)
/*!<
  \Description: Filters job that its required property is described in p_data.
  is on.
  \Parameters:
      \- obj : The job.
      \- p_data : Includes the required property, property handle and the
	  required flag.
  \Returns: XTRUE when the a matching job is found XFALSE otherwise.
\*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC(TunerImmConfFilter)

	XSTATUS						stat = X_OK;
	XBOOL						result = XFALSE;
	RCM_JOB_PROPERTY_VALUE		prop_value;

	RCM_JOB						*p_job = (RCM_JOB*)obj;
	RCM_JOB_TYPE				job_type;
	TUNER_IMM_CONF_VIEW_DATA	*p_tuner_conf_data =
		(TUNER_IMM_CONF_VIEW_DATA*) p_data;

	XBOOL						is_disappeared = XFALSE;

	stat = JOB_GetType (p_job, &job_type);
	XERR_AB( stat==X_OK );

	if (job_type == E_RCM_JOB_TYPE_RECORDING)
	{
        stat = JOB_GetProp(p_job, E_REC_PROP_TUNER_CONF_DATA,
                           p_tuner_conf_data->prop_handle, &prop_value);
		XERR_AB( stat==X_OK );
		/* If the required flag is on.*/
		if ((prop_value.value.ucharVal) & (p_tuner_conf_data->info_flag ))
		{
			result = XTRUE;
		}
        /* filtering out event which is disappeared from schedule. */
        stat = JOB_GetPropBool(p_job, E_REC_PROP_IS_DISAPPEARED, PROP_USE_ILLEGAL, &is_disappeared);
        XERR_OK_AB(stat);

        if(is_disappeared == XTRUE)
        {
            XDEBUG_LOW_REPORT_0(0u, "job is disappeared from schedule");
            result = XFALSE;
        }
#ifdef XTVSER_FEATURE_CSER_ENABLE
		  {
			  RCM_JOB_PROPERTY_VALUE  prop_val;

			  stat = JOB_GetProp(p_job, E_REC_PROP_BOOKING_TYPE, PROP_USE_ILLEGAL, &prop_val);
			  XERR_OK_AB(stat);

			  if ( (prop_val.value.ulongVal & F_XBOOKING_TYPE_CSER) != 0 )
			  {
				  XDEBUG_LOW_REPORT_0(0u, "job is cser booked");
				  result = XFALSE;
			  }
		  }
#endif /*XTVSER_FEATURE_CSER_ENABLE*/

	}

	XDEBUG_EXIT_POINT;
    return result;
}

/*---------------------------------------------------------------------------*/
PRVFUNC int TunerImmConfComparator(
							  _in_ const OBC_OBJECT		lhs_obj,
							  _in_ const OBC_OBJECT		rhs_obj,
							  _in_ void					*p_data)
/*!<
  \Description: Comparator for The main tuner immediate conflict view, i.e. the one
  from which the affecting and dependent jobs queries are derived. The comparator is based on the
				conflict policy comparator for Tuner Immediate Conflicts.
  \Parameters:
      \- lhs_obj : Left hand side job
      \- rhs_obj : Right hand side job
      \- p_data : Irrelevant - should be XNULL
  \Returns: See CP_CompareJobs().
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(TunerImmConfComparator)

	XSTATUS stat = X_OK;

	/* Casting OBC objects to RCM jobs */
	RCM_JOB *p_lhs_job = (RCM_JOB*)lhs_obj;
	RCM_JOB *p_rhs_job = (RCM_JOB*)rhs_obj;

	int comparison_result = 0; /* Result of comparison between both jobs */

	/* Next line is only for warning removal 'unused variable'*/
	p_rcm_un_used_var = (char*)p_data;

	stat = CP_CompareJobs(p_lhs_job, p_rhs_job,
                E_CP_COMPARISON_TYPE_TUNER_IMM, &comparison_result);
	XERR_OK_AB(stat);

	/* Tuner Immediate Queries promise descending order, so reverse the result. */
	comparison_result *= (-1);

	XDEBUG_EXIT_POINT;
	return comparison_result;
}


/*---------------------------------------------------------------------------*/
PRVFUNC XBOOL ResImmConfFilter(
                                _in_        OBC_OBJECT          obj,
                                _in_        void                *p_data)
/*!<
  \Description: Filters job that its required property is described in p_data.
  is on.
  \Parameters:
      \- obj : The job.
      \- p_data : Includes the required property, property handle and the
      required flag.
  \Returns: XTRUE when the a matching job is found XFALSE otherwise.
\*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC(ResImmConfFilter)

    XSTATUS                     stat = X_OK;
    XBOOL                       result = XFALSE;
    RCM_JOB_PROPERTY_VALUE      prop_value;

    RCM_JOB                     *p_job = (RCM_JOB*)obj;
    RCM_JOB_TYPE                job_type;
    RIC_VIEW_DATA               *p_res_conf_data = (RIC_VIEW_DATA*) p_data;

    XBOOL                       is_disappeared = XFALSE;

    stat = JOB_GetType (p_job, &job_type);
    XERR_AB( stat==X_OK );

    if (job_type == E_RCM_JOB_TYPE_RECORDING)
    {
        stat = JOB_GetProp(p_job, E_REC_PROP_TUNER_CONF_DATA,
                           p_res_conf_data->prop_handle, &prop_value);
        XERR_AB( stat==X_OK );
        /* If the required flag is on.*/
        if ((prop_value.value.ucharVal) & (p_res_conf_data->info_flag ))
        {
            result = XTRUE;
        }
        /* filtering out event which is disappeared from schedule. */
        stat = JOB_GetPropBool(p_job, E_REC_PROP_IS_DISAPPEARED, PROP_USE_ILLEGAL, &is_disappeared);
        XERR_OK_AB(stat);

        if(is_disappeared == XTRUE)
        {
            XDEBUG_LOW_REPORT_0(0u, "job is disappeared from schedule");
            result = XFALSE;
        }
    }

    XDEBUG_EXIT_POINT;
    return result;
}

/*---------------------------------------------------------------------------*/
PRVFUNC int ResImmConfComparator(
                              _in_ const OBC_OBJECT     lhs_obj,
                              _in_ const OBC_OBJECT     rhs_obj,
                              _in_ void                 *p_data)
/*!<
  \Description: Comparator for The main tuner immediate conflict view, i.e. the one
  from which the affecting and dependent jobs queries are derived. The comparator is based on the
                conflict policy comparator for Tuner Immediate Conflicts.
  \Parameters:
      \- lhs_obj : Left hand side job
      \- rhs_obj : Right hand side job
      \- p_data : Irrelevant - should be XNULL
  \Returns: See CP_CompareJobs().
\*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC(ResImmConfComparator)

    XSTATUS stat = X_OK;

    /* Casting OBC objects to RCM jobs */
    RCM_JOB *p_lhs_job = (RCM_JOB*)lhs_obj;
    RCM_JOB *p_rhs_job = (RCM_JOB*)rhs_obj;

    int comparison_result = 0; /* Result of comparison between both jobs */

    /* Next line is only for warning removal 'unused variable'*/
    p_rcm_un_used_var = (char*)p_data;

    stat = CP_CompareJobs(p_lhs_job, p_rhs_job,
                E_CP_COMPARISON_TYPE_TUNER_IMM, &comparison_result);
    XERR_OK_AB(stat);

    /* Tuner Immediate Queries promise descending order, so reverse the result. */
    comparison_result *= (-1);

    XDEBUG_EXIT_POINT;
    return comparison_result;
}

/*---------------------------------------------------------------------------*/
PRVFUNC	XBOOL RelevantJobsToFF(
								_in_        OBC_OBJECT          obj,
                                _in_        void                *p_data)
/*!<
  \Description: Returns true if the given obj is relevant for FF algorithm.
  A relevant is a recording job which isn't a stored recording and its
  start time <= current-time + X seconds and its end-time > current-time.
  The monitored job is also relevant to the FF. the identity of this job,
  whether it is a dummy job or real is determine by the data.
  RB dummy recording isn't relevant fro FF algorithm.

  MSCQ2322246 : New code has been added for TBR sharing with live feature
  to ensure that if there is a conflict because of LP + future TBR on one service
  and there is another EBR is going on another service , EBR is removed from
  the conflicting list of items. User sholud not see the the EBR in his list
  to resolve the conflict.

  \Parameters:
      \- obj : Given obj to be checked if relevant for FF.
      \- p_data : Contain the period of time that relevant for FF algorithm
	  and which monitored job should be included in thw view.

  \Returns: True if the given obj is relevant for FF algorithm, otherwise
  XFALSE.
\*---------------------------------------------------------------------------*/
{
	 XDEBUG_DEFINE_FUNC(RelevantJobsToFF)

	XSTATUS							stat = X_OK;
	RCM_JOB							*p_job = (RCM_JOB*)obj;
	RCM_JOB_PROPERTY_VALUE			prop_value;
	XULONG							start_time;
	XULONG							end_time;
	XULONG							duration;
	RECORD_STATE					rec_state = E_RECORD_STATE_LAST;
	RCM_JOB_TYPE					job_type;
	FF_VIEW_DATA					*p_view_data = (FF_VIEW_DATA*)p_data;
	XRCM_JOB_HANDLE					job_handle;
	XBOOL							has_fixed_disk = XFALSE;
	XBOOL							releasing_oc = XFALSE;
	JOB_ASSOCIATION_WITH_RESOURCE	res_association;
	REC_JOB_STRATEGY				strategy;
	E_INTERNAL_REC					internal_rec_state;
	XBOOL							is_removing = XFALSE;
	XBOOL                           is_moving_to_recorded = XFALSE;
	XBOOL							is_disappeared = XFALSE;
	XUSHORT						loop = 0;
#ifdef	XTVSER_FEATURE_TBR_WITH_LIVE
	XBOOL							same_service_as_live = XFALSE;
#endif /* XTVSER_FEATURE_TBR_WITH_LIVE */

	/* Only recording jobs are relevant.*/
	stat =  JOB_GetType(p_job, &job_type);
	XERR_OK_AB(stat);
	/* If the job is live job then check if is this live match the given data.
	(Check if it is the dummy job).*/
	switch(job_type)
	{
    case E_RCM_JOB_TYPE_STREAMING:
    {
     XULONG                  streaming_type;

     stat = RCM_FW_UTIL_GetUI32Property (p_job, E_STREAMING_JOB_PROP_STREAMING_TYPE, &streaming_type);
     XERR_OK_AB(stat);

     if(streaming_type == E_RCM_STREAMING_TYPE_RAW_LIVE ||
        streaming_type == E_RCM_STREAMING_TYPE_ENCODED_LIVE)
     {
        return XTRUE;
     }

     return XFALSE;
    }
	case E_RCM_JOB_TYPE_LIVE:
	{
		if(p_view_data->is_dummy_exists == XFALSE)
		{
		stat = JOB_GetHandle(p_job, &job_handle);
		XERR_OK_AB(stat);

			for(;loop < p_view_data->ff_view_data_monitored_job_set.num_jobs; loop++)
		{
				if(job_handle == p_view_data->ff_view_data_monitored_job_set.jobs[loop])
				{
					return XTRUE;
				}
			}
			return XFALSE;
	}
		else
		{
			XBOOL is_dummy = XFALSE;

			stat = JOB_GetPropBool(p_job, E_LIVE_PROP_DUMMY_MONITORED, PROP_USE_ILLEGAL, &is_dummy);
			XERR_OK_AB(stat);

			if(is_dummy == XTRUE)
			{
				return XTRUE;
			}
			else
			{
				XLOCATOR current_job_locator;
				XBOOL    isSame = XFALSE;

				stat = JOB_GetAssociatedDisplay(p_job, &current_job_locator);
				XERR_GO(stat == X_OK);

				stat = XMW_LOCATOR_IsSame (&current_job_locator, &p_view_data->decoder_id, &isSame);
				XERR_GO(stat == X_OK);

				if(isSame == XFALSE)
				{
					return XTRUE;
				}
			}
			return XFALSE;
		}
	}
		break;

	case E_RCM_JOB_TYPE_RECORDING:

		stat = JOB_GetHandle(p_job, &job_handle);
		XERR_OK_AB(stat);

		/* Order of checks for statistical efficiency:
		1. Internal record state to filter out passed events.
		2. Has fixed disk and releasing OC, to filter out passed events.
		3. Event time (with or without EIT) to filter out future events.
		4. Planner flags to filter out non visible events.
		5. Event that was marked to be removed from catalog should be filtered out.
		6. Startegy to filter out non recording events.
		7. Filter out events disappeared from schedule.
		*/

		/* This property is true for Failed/Partrec/Recorded events.
		Those events should be filtered out.*/

        stat = JOB_GetProp(p_job, E_REC_PROP_INTERNAL_RECORD_STATUS, PROP_USE_ILLEGAL, &prop_value);
		XERR_OK_AB(stat);
		internal_rec_state = (E_INTERNAL_REC)prop_value.value.ulongVal;

		if ( internal_rec_state > E_INTERNAL_REC_RECORDING )
		{
			if ( internal_rec_state == E_INTERNAL_REC_STOP_REQ )
			{
				stat = JOB_GetProp(p_job, E_REC_PROP_STOPPED_WITHOUT_FORGO, PROP_USE_ILLEGAL, &prop_value);
				XERR_OK_AB(stat);
				if ( prop_value.value.boolVal == XFALSE )
				{
					XDEBUG_HIGH_REPORT_2(0u, "Internal record status of job 0x%x is %d", job_handle, internal_rec_state);
					return XFALSE;
				}
				else
				{
					XDEBUG_HIGH_REPORT_1(0u, "job 0x%x is E_INTERNAL_REC_STOP_REQ but was stopped in internal conflict and its instruction is stop without forgo", job_handle);
				}
			}
			else
			{
				XDEBUG_HIGH_REPORT_2(0u, "Internal record status of job 0x%x is %d", job_handle, internal_rec_state);
				return XFALSE;
			}
		}
        else if(internal_rec_state == E_INTERNAL_REC_TO_RECORD)
        {
            /* To handle an edge case an event already in Recorded state and stopped by user
               booked again and participating in RTC in REC_TO_RECORD state and stopped by user from conflict pop-up.
               To filter out event that will be moved to be recorded state in  immediate future. */
            stat = JOB_GetPropBool(p_job, E_REC_PROP_MOVING_TO_RECORDED, PROP_USE_ILLEGAL, &is_moving_to_recorded);
            XERR_OK_AB(stat);
            if ( is_moving_to_recorded == XTRUE ) {
                return XFALSE;
            }
        }

		/* Job that has RELEASING OC disk and ASSIGNED fixed-disk should be
		filtered out.*/
		/* Check if the job has fixed disk. */
		res_association.resource_type = F_RCM_RESOURCE_TYPE_DISK;
		res_association.use_type = E_RCM_USE_TYPE_DISK_SPACE;
		res_association.use_states[0] = E_RCM_USE_ASSIGNMENT_STATE_ASSIGNED;
		res_association.num_states = 1;

		stat = JOB_IsAssociatedWithResource(p_job, &res_association,
			&has_fixed_disk, XNULL, XNULL);

		/* Check if the job is releasing OC disk. */
		res_association.use_type = E_RCM_USE_TYPE_DISK_OPEN_CREDIT_SPACE;
		res_association.use_states[0] = E_RCM_USE_ASSIGNMENT_STATE_RELEASING;

		stat = JOB_IsAssociatedWithResource(p_job, &res_association,
			&releasing_oc, XNULL, XNULL);

		if(has_fixed_disk && releasing_oc)
		{
			XDEBUG_LOW_REPORT_1(0u, "job 0x%x has fixed disk and releasing OC", job_handle);
			return XFALSE;
		}

		/* Validating start time */
			/* Get the start time of the event.*/
            stat = JOB_GetProp(p_job, E_REC_PROP_START_TIME, PROP_USE_ILLEGAL, &prop_value);
			XERR_OK_AB(stat);
			start_time = prop_value.value.ulongVal;

		/* The FF start time is defined in the view's data. In order to avoid edge
		cases a margin is added to catch events on the edge of the period */

		if(start_time > p_view_data->start_time + p_view_data->time_of_ff + FF_MARGIN)
		{
			/* The event is scheduled to start after the end of FF */

			if(p_view_data->consider_eit)
			{
				stat = JOB_GetProp(p_job, E_REC_PROP_RECORD_STATE, PROP_USE_ILLEGAL, &prop_value);
				XERR_AB(stat == X_OK);

				rec_state = (RECORD_STATE)prop_value.value.ucharVal;

				if(rec_state != E_RECORD_STATE_BODY)
				{
					/* In this case the event did not started yet so it has no early EIT */
					return XFALSE;
				}
				else
				{
					XDEBUG_LOW_REPORT_1(0u, "Job 0x%x in early EIT", job_handle);
				}
			}
			else
			{
				return XFALSE;
			}
		}

		/* Validating end time */

		/* Get the duration of the event.*/
        stat = JOB_GetProp(p_job, E_REC_PROP_DURATION, PROP_USE_ILLEGAL, &prop_value);
		XERR_OK_AB(stat);
		duration = prop_value.value.ulongVal;

			/* Calculate the end_time of the event.*/
		end_time= start_time + (duration/1000);

		if(rec_state == E_RECORD_STATE_LAST)
		{
			/* Did not read the record state yet */
			stat = JOB_GetProp(p_job, E_REC_PROP_RECORD_STATE, PROP_USE_ILLEGAL, &prop_value);
			XERR_AB(stat == X_OK);

			rec_state = (RECORD_STATE)prop_value.value.ucharVal;
		}

		/* CQ1489058/1725816 - Edge case when End_Time of a recording job and Current time are equal,
					    also the rec_state moved to EGT state, advancing the current time to
					    +1 second, by which allowing/rejecting the job for FF algorithm.
					    Particularly TIC on this edge case scenario is resolved with below fix.
						When rec state is still in BODY, Jus t blindly returning it.
		     Scenario 1: Auto Tune = YES, EGT = 5min SGT = 0min
		     Scenario 2: Auto Tune = YES, EGT = 0min SGT = 0min
		     			S1  |----L + R----|
		     			S2  |------R -----|
		     			S3				  |--- Reminder---|
		*/
		if(end_time == p_view_data->start_time)
		{
			if(rec_state == E_RECORD_STATE_BODY)
				return XFALSE;
			else if(rec_state >= E_RECORD_STATE_EGT)
				p_view_data->start_time += 1;
		}

		if(end_time < p_view_data->start_time)
		{
			/* The event is scheduled before the start of FF */
			if(p_view_data->consider_eit)
			{

 				if(rec_state != E_RECORD_STATE_BODY)
                {
					XDEBUG_LOW_REPORT_2(0u, "Job 0x%x is passed, but internal record state is %d",
						job_handle, internal_rec_state);
					/* In this case the event is not in body so it has no late EIT */
					return XFALSE;
				}
				else
				{
					XDEBUG_LOW_REPORT_1(0u, "Job 0x%x in late EIT", job_handle);
				}
            }
            else
            {
				XDEBUG_LOW_REPORT_2(0u, "Job 0x%x is passed, but internal record state is %d",
					job_handle, internal_rec_state);
				return XFALSE;
            }
        }

        /* filter out recordings not visible to the viewer such as pVOD */
        stat = JOB_GetProp(p_job, E_REC_PROP_PLANNER_FLAGS, PROP_USE_ILLEGAL, &prop_value);
		XERR_OK_AB(stat);
        if ( ! (prop_value.value.ulongVal & F_XPLANNER_FLAGS_PLANNER) ) {
			return XFALSE;
        }

#ifdef XTVSER_FEATURE_CSER_ENABLE
		  {
			  RCM_JOB_PROPERTY_VALUE  prop_val;

			  stat = JOB_GetProp(p_job, E_REC_PROP_BOOKING_TYPE, PROP_USE_ILLEGAL, &prop_val);
			  XERR_OK_AB(stat);

			  if ( (prop_val.value.ulongVal & F_XBOOKING_TYPE_CSER) != 0 )
			  {
				  return XFALSE;
			  }
		  }
#endif /*XTVSER_FEATURE_CSER_ENABLE*/

		/* Filter out event that should be removed from catalog. */
		stat = JOB_GetPropBool(p_job, E_REC_PROP_REMOVING, PROP_USE_ILLEGAL, &is_removing);
		XERR_OK_AB(stat);
        if ( is_removing == XTRUE ) {
			return XFALSE;
        }
		/* Get the strategy of the recording.*/
		stat = RECORDING_JOB_GetStrategy(p_job, &strategy);
		XERR_OK_AB(stat);

		XDEBUG_LOW_REPORT_6(0u, "Job 0x%x internal_state %d start %d end %d rec_state %d strategy %d",
			job_handle, internal_rec_state, start_time, end_time, rec_state, strategy);

		/* Toggled-off events should be filtered out. */
		if ( strategy != E_REC_JOB_STRATEGY_RECORD )
		{
			return XFALSE;
		}

		/* filtering out event which is disappeared from schedule. */
		stat = JOB_GetPropBool(p_job, E_REC_PROP_IS_DISAPPEARED, PROP_USE_ILLEGAL, &is_disappeared);
		XERR_OK_AB(stat);

		if ( is_disappeared == XTRUE )
		{
			XDEBUG_LOW_REPORT_0(0u, "job is disappeared from schedule");
			return XFALSE;
		}
#ifdef XTVSER_FEATURE_TBR_WITH_LIVE /* filter out the event which is not on the same service as live in case of TBR sharing with RB conflict scenario */
		if(XTRUE == p_view_data->tbr_rb)
		{
			for(loop = 0;loop < p_view_data->ff_view_data_monitored_job_set.num_jobs; loop++)
			{
				stat = JOBS_IsSameService(job_handle, p_view_data->ff_view_data_monitored_job_set.jobs[loop], &same_service_as_live);
				XERR_OK_AB(stat);

				if(XTRUE == same_service_as_live)
				{
					break;

				}
				else
				{
					same_service_as_live = XFALSE;
				}
			}

			if(XFALSE == same_service_as_live)
				return XFALSE;
		}
#endif /* XTVSER_FEATURE_TBR_WITH_LIVE */



	break;

	default:
		return XFALSE;
	}

	XDEBUG_EXIT_POINT;

	if(stat != X_OK)
	{
		return XFALSE;
	}

	return XTRUE;
}


/*---------------------------------------------------------------------------*/
PRVFUNC XBOOL LiveFilter(
                                _in_        OBC_OBJECT          obj,
                                _in_        void                *p_data)
/*!<
  \Description: Filters only the live jobs.
  \Parameters:
      \- obj :
      \- p_data :
  \Returns:
\*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC(LiveFilter)

    XSTATUS                     stat = X_OK;
    RCM_JOB                     *p_job = (RCM_JOB*)obj;
    RCM_JOB_TYPE                job_type;
    XBOOL                       job_allowed = XFALSE;
    /* Next line is only for warning removal 'unused variable'*/
    p_rcm_un_used_var = (char*)p_data;

    stat = JOB_GetType(p_job, &job_type);
    XERR_OK_AB(stat);


    switch(job_type)
    {
        case E_RCM_JOB_TYPE_LIVE:
        {
         job_allowed = XTRUE;
        }
        break;
#ifdef XTVSER_FEATURE_RBSTREAMING_SUPPORT
#ifndef XTVSER_FEATURE_EXCLUDE_LIVESTREAMING_FROM_MONITORING
        case E_RCM_JOB_TYPE_STREAMING:
        {
            RCM_STREAMING_TYPE  streaming_type = E_RCM_STREAMING_TYPE_UNDEF;

            stat = RCM_FW_UTIL_GetUI32Property(p_job, E_STREAMING_JOB_PROP_STREAMING_TYPE, (XULONG*)&streaming_type);
            XERR_OK_AB(stat);

            if(streaming_type == E_RCM_STREAMING_TYPE_RAW_LIVE ||
            streaming_type == E_RCM_STREAMING_TYPE_ENCODED_LIVE)
            {
                job_allowed = XTRUE;
            }
        }
        break;
#endif
#endif

      default:
         break;
    }
XDEBUG_EXIT_POINT;	
    return job_allowed;
}


/*---------------------------------------------------------------------------*
  \Description: Filters pVOD network recordings.
     Filter in recordings which:
     1. have assigned fix disk on a specified disk instance id
     2. are on the network quota
     3. have PUSH booking type
     Live and RB jobs will be filtered out by checking the quota id
    (currently RB jobs are relevant in Sky projects only for user quota)
*---------------------------------------------------------------------------*/
PRVFUNC XBOOL LP_PVOD_REC_Filter(
                                _in_        OBC_OBJECT          obj,
                                _in_        void                *p_data)
{
    XDEBUG_DEFINE_FUNC(LP_PVOD_REC_Filter)
    XSTATUS                         stat;
    RCM_JOB                         *p_job = (RCM_JOB *)obj;
    XQUOTA_ID                       associated_quota;
    RCM_JOB_TYPE                    jobType;
    RCM_JOB_PROPERTY_VALUE          prop_value;
    XBOOL                           isRecorded=XFALSE;
	 XULONG									booking_type;

	/* Next line is only for warning removal 'unused variable'*/
	p_rcm_un_used_var = (char*)p_data;


    stat = JOB_GetAssociatedStorage (p_job, (void*)&associated_quota);
    XERR_OK_AB(stat);

    stat = JOB_GetType (p_job, &jobType);
	XERR_AB( stat==X_OK );

	if (jobType == E_RCM_JOB_TYPE_RECORDING)
	{
        /* recording must have push content booking type */
        stat = JOB_GetProp (p_job, E_REC_PROP_BOOKING_TYPE, PROP_USE_ILLEGAL, &prop_value);
        XERR_OK_AB(stat);

		booking_type = prop_value.value.ulongVal;

    /*ashokj 02/06/09 CQ451620 */
	/*Ask the record job if it is a RECORDED job or On going recording*/
	stat = JOB_GetPropBool(p_job, E_REC_PROP_IS_STORED, PROP_USE_ILLEGAL, &isRecorded);
	XERR_OK_AB(stat);
    }

	/* recording must be on network quota*/
	if ( associated_quota != XQUOTA_ID_NETWORK )
	{
#ifdef XTVSER_FEATURE_CSER_ENABLE
		if((jobType == E_RCM_JOB_TYPE_RECORDING) && (booking_type & F_XBOOKING_TYPE_CSER) != 0)
		{
		}
		else
#endif /*XTVSER_FEATURE_CSER_ENABLE*/
		{
			return XFALSE;
		}
	}

	if ((jobType == E_RCM_JOB_TYPE_RECORDING) &&(!(booking_type & F_XBOOKING_TYPE_PUSH)))
	{
#ifdef XTVSER_FEATURE_CSER_ENABLE
		if((booking_type & F_XBOOKING_TYPE_CSER) != 0)
		{
		}
		else
#endif /*XTVSER_FEATURE_CSER_ENABLE*/
		{
			return XFALSE;
		}
	}

#ifdef XTVSER_FEATURE_CSER_ENABLE
	/*for prime time event include all the recordings even it is failed */
	isRecorded = XTRUE;
#endif /*XTVSER_FEATURE_CSER_ENABLE*/

XDEBUG_EXIT_POINT;
return isRecorded;
}


/*---------------------------------------------------------------------------*
\Description: Filters active pVOD network recordings.
Filter in recordings which:
1. logically holding a tuner
2. are on the network quota
3. have PUSH booking type
Live and RB jobs will be filtered out by checking the quota id
(currently RB jobs are relevant in Sky projects only for user quota)
*---------------------------------------------------------------------------*/
PRVFUNC XBOOL LP_ACTIVE_PVOD_REC_Filter(
								 _in_        OBC_OBJECT          obj,
								 _in_        void                *p_data)
{
	XDEBUG_DEFINE_FUNC(LP_ACTIVE_PVOD_REC_Filter)
	XSTATUS                         stat;
	RCM_JOB                         *p_job = (RCM_JOB *)obj;
	XQUOTA_ID                       associated_quota;
	RCM_JOB_TYPE                    jobType;
	RCM_JOB_PROPERTY_VALUE          prop_value;
	JOB_ASSOCIATION_WITH_RESOURCE	res_association;
	XBOOL							isTunerAssigned = XFALSE;

	/* Next line is only for warning removal 'unused variable'*/
	p_rcm_un_used_var = (char*)p_data;

	stat = JOB_GetAssociatedStorage (p_job, (void*)&associated_quota);
	XERR_OK_AB(stat);

	/* recording must be on network quota*/
	if ( associated_quota != XQUOTA_ID_NETWORK ) {
		return XFALSE;
	}

	stat = JOB_GetType (p_job, &jobType);
	XERR_AB( stat==X_OK );

	if (jobType == E_RCM_JOB_TYPE_RECORDING)
	{
		/* recording must have push content booking type */
		stat = JOB_GetProp (p_job, E_REC_PROP_BOOKING_TYPE, PROP_USE_ILLEGAL, &prop_value);
		XERR_OK_AB(stat);

		if ( !(prop_value.value.ulongVal & F_XBOOKING_TYPE_PUSH) ) {
			return XFALSE;
		}
	}

	/* Set data to check is job is logically holding a tuner */
	res_association.resource_type = F_RCM_RESOURCE_TYPE_TUNER;
	res_association.use_type = E_RCM_USE_TYPE_TUNER_TRIVIAL;
	res_association.use_states[0] = E_RCM_USE_ASSIGNMENT_STATE_ASSIGNED;
	res_association.use_states[1] = E_RCM_USE_ASSIGNMENT_STATE_PENDING;
	res_association.num_states = 2;

	/* Set return value if job is logically holding a tuner */
	stat = JOB_IsAssociatedWithResource(p_job, &res_association,
		&isTunerAssigned, XNULL, XNULL);
	XERR_OK_AB(stat);

	if (!isTunerAssigned)
	{
		return XFALSE;
	}

	XDEBUG_EXIT_POINT;
	/* Check for errors */
	if (stat == X_OK)
	{
		return XTRUE;
	}
	return XFALSE;
}

/*---------------------------------------------------------------------------*
  \Description: Comparator for Lowest Priority pVOD network recordings.
*---------------------------------------------------------------------------*/
PRVFUNC int LP_PVOD_REC_Comparator(
							  _in_ const OBC_OBJECT		lhs_obj,
							  _in_ const OBC_OBJECT		rhs_obj,
							  _in_ void					*p_data)
{
    XDEBUG_DEFINE_FUNC(LP_PVOD_REC_Comparator)
    XSTATUS                 stat;
	RCM_JOB_PROPERTY_VALUE	prop_value;
    XBOOL                   is_expired;
    int                     comparison_result = 0;
    RCM_JOB                 *p_lhs_job = (RCM_JOB*)lhs_obj;
    RCM_JOB                 *p_rhs_job = (RCM_JOB*)rhs_obj;

    PVOD_LIFE_CYCLE_PRIORITY  lhs_cycle = E_PVOD_LIFE_CYCLE_CACHED;
    PVOD_LIFE_CYCLE_PRIORITY  rhs_cycle = E_PVOD_LIFE_CYCLE_CACHED;

	/* Next line is only for warning removal 'unused variable'*/
	p_rcm_un_used_var = (char*)p_data;

    /* get the life cycle state of each pVOD recording */
    stat = JOB_GetPropBool(p_lhs_job, E_REC_PROP_IS_PVOD_EXPIRY, PROP_USE_ILLEGAL, &is_expired);
    XERR_OK_AB(stat);

    if ( is_expired ) {
        /* left job is in expiry window */
        lhs_cycle = E_PVOD_LIFE_CYCLE_EXPIRY;
    }
    else {
        stat = JOB_GetProp (p_lhs_job, E_REC_PROP_PLANNER_FLAGS, PROP_USE_ILLEGAL, &prop_value);
        XERR_OK_AB(stat);

        if ( prop_value.value.ulongVal & F_XPLANNER_FLAGS_ON_DEMAND_PLANNER) {
            /* left job is in visibility window */
            lhs_cycle = E_PVOD_LIFE_CYCLE_VISIBLE;
        }
    }

    /* now get the right job life cycle priority */
    stat = JOB_GetPropBool(p_rhs_job, E_REC_PROP_IS_PVOD_EXPIRY, PROP_USE_ILLEGAL, &is_expired);
    XERR_OK_AB(stat);

    if ( is_expired ) {
        /* right job is in expiry window */
        rhs_cycle = E_PVOD_LIFE_CYCLE_EXPIRY;
    }
    else {
        stat = JOB_GetProp (p_rhs_job, E_REC_PROP_PLANNER_FLAGS, PROP_USE_ILLEGAL, &prop_value);
        XERR_OK_AB(stat);

        if ( prop_value.value.ulongVal & F_XPLANNER_FLAGS_ON_DEMAND_PLANNER) {
            /* right job is in visibility window */
            rhs_cycle = E_PVOD_LIFE_CYCLE_VISIBLE;
        }
    }

    if ( lhs_cycle == rhs_cycle) {
        /* priority will be determined according to regular primary and secondery priority rules */
        stat = CP_CompareJobs(p_lhs_job,
                              p_rhs_job,
                              E_CP_COMPARISON_TYPE_DISK_IMM_ACTIVE,
                              &comparison_result);
        XERR_OK_AB(stat);
        }
    else {
        comparison_result = (lhs_cycle - rhs_cycle);
    }
	XDEBUG_EXIT_POINT;
	return comparison_result;

}

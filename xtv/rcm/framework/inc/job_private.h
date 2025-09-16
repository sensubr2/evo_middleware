/*****************************************************************************\
  Copyright (C) 2004  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  \Purpose:

  \IMPLEMENTATION DETAILS: This file includes definitions and functions
    which are common to all job types and are RCM internal

\*****************************************************************************/
#ifndef _JOB_PRIVATE_H_
#define _JOB_PRIVATE_H_

/*****************************************************************************\
\Include files
\*****************************************************************************/
#include "rcm.h"
#include "rcm_common.h"
#include "jobs_api.h"
#include "rm_common.h"
#include "job_resources.h"
#include "observed_container.h"
#include "job.h"

/*****************************************************************************\
  \Definitions
\*****************************************************************************/

/* upcasting job object of a specific type to common job object */
#define JOB_UPCAST(this)        ((RCM_JOB *)(this))

#define MAX_COMMON_CACHE_SIZE   (12) /* update when entering new properties! */
/* Cached properties memory pool */
typedef struct _PROP_CACHE_POOL {

	/* non boolean cache - different size for each job type */
    char	*p_memory;
	/* boolean properties cache */
    XULONG  propBitSet;   

} PROP_CACHE_POOL;


/*===========================================================================*/
/* Job virtual methods */
/*===========================================================================*/

/*===========================================================================*/
typedef XSTATUS (* JOB_CONSTRUCT)(
	_in_	RCM_JOB		*p_job,
	_in_	RCM_JOB_PARAMS_HANDLE		param_bag);
/*!<
	\Description: constructor for the job. If the given parameters are 
	irrelevant for this job type an error should be returned.
	\Parameters: 
		\- p_job: 
		\- param_bag : Handle to the paraqmeter bag, which contains relevant 
		parameters for constructing a new job.
		If param_bag == RCM_JOB_PARAMS_HANDLE_ILLEGAL it means construction
		only is required and the constructor should only make basic
		initialization steps like setting the internal pointer to the props
		cache. It is typically in job cloning when only a rough construction
		is required before the data copying is made.
	\Returns: X_OK or X_ERROR
\*===========================================================================*/

/*===========================================================================*/
typedef XSTATUS (* JOB_COPY)(
	_in_	RCM_JOB		*p_job,
	_in_	RCM_JOB		*p_other);
/*!<
	\Description: Called after the main data was copied. Yet, all XDATA fields
	in props cache are corrupted and require initialization.
	\Parameters: 
		\- p_job: 
		\- p_other:
	\Returns: X_OK or X_ERROR
\*===========================================================================*/

/*===========================================================================*/
typedef XSTATUS (* JOB_SET_TO_REF_POINT)(
	_in_	RCM_JOB				*p_job,
	_in_	CONTEXT_REF_POINT	ref_point);
/*!<
	\Description: Called after the job is cloned from its parent. If ref_point
	is CLEAN the job's assignment is already cleaned.

	This is an optional method and skipped if defined as null in the VT.

	\Parameters: 
		\- p_job : 
		\- ref_point :
	\Returns: X_OK or X_ERROR
\*===========================================================================*/

/*===========================================================================*/
typedef XSTATUS (* JOB_GET_RCM_INFO)(
	_in_   RCM_JOB		*p_job,
	_out_  RCM_JOB_INFO *p_job_info);
/*!<
	\Description: virtual method to extract job's info in standard form.
	\Parameters:
		\- p_job:
		\- p_job_info:
	\Returns: X_OK or X_ERROR
\*===========================================================================*/


/*===========================================================================*/
typedef XSTATUS (* JOB_GET_PROPERTY)(
	_in_   RCM_JOB				*p_job,
	_in_   JOB_PROP_INFO		*p_prop_info,
	_out_  RCM_JOB_PROPERTY_VALUE	*p_prop_value);
/*!<
	\Description: virtual method to read job's property.
	\Parameters:
		\- p_job:
		\- p_prop_info:
		\- p_prop_value:
	\Returns: X_OK or X_ERROR
\*===========================================================================*/


/*===========================================================================*/
typedef XSTATUS (* JOB_UPDATE)(
	_in_	RCM_JOB				*p_job,
	_in_	JOB_UPDATE_INFO		*p_update_info,
	_out_	JOB_PRIORITY_CHANGE *p_priority_change);
/*!<
	\Description: virtual method to update the job's properties and/or its
	requirement.
	\Parameters:
		\- p_job:
		\- p_update_info:
		\- p_priority_change:
	\Returns: X_OK or X_ERROR
\*===========================================================================*/


/*===========================================================================*/
typedef XSTATUS (* JOB_GET_ASSOCIATED_DEST)(
	_in_   RCM_JOB	*p_job,
	_out_  XLOCATOR *p_dest);
/*!<
	\Description: virtual method to extract the associated destination XLOCATOR.
	\Parameters:
		\- p_job:
		\- p_dest:
	\Returns: X_OK or X_ERROR
\*===========================================================================*/


/*===========================================================================*/
typedef XSTATUS (* JOB_GET_ASSOCIATED_STORAGE)(
	_in_   RCM_JOB	*p_job,
    _out_  void     *p_dest);
/*!<
    \Description: virtual method to extract the associated quota id.
	\Parameters:
		\- p_job:
		\- p_dest:
	\Returns: X_OK or X_ERROR
\*===========================================================================*/


/*===========================================================================*/
typedef XSTATUS (* JOB_GET_EVENT)(
	_in_   RCM_JOB			*p_job,
	_out_   XLOCATOR_EVENT  *p_event,
	_out_	XBOOL			*p_is_null);
/*!<
	\Description: virtual method to extract the event XLOCATOR.
	\Parameters:
		\- p_job:
		\- p_dest:
	\Returns: X_OK or X_ERROR
\*===========================================================================*/


/*===========================================================================*/
typedef XSTATUS (* JOB_FILTER_SORT_ASSIGN_OPTIONS)(
	_in_		RCM_JOB							*p_job,
	_in_		JOB_CONFIGURATION_REQUIREMENT	*p_config,
                                     _in_        int                            num_of_assignments,
	_in_out_    RM_CONFIGURATION_ASSIGNMENT		*p_assign_options,
	_out_		int								*p_options_num);
/*!<
	\Description: virtual method to filter assignment options.
	\Parameters:
		\- p_job:
		\- p_config:
		\- num_of_assignments:
		\- p_assign_options:
		\- p_options_num:
	\Returns: X_OK or X_ERROR
\*===========================================================================*/


/*===========================================================================*/
typedef XSTATUS (* JOB_STOP_CHECKING_CONFIG)(
	_in_	RCM_JOB *p_job,
                                     _in_       RM_CONFIG_STAT  *p_config_status,
	_out_	XBOOL           *p_stop_check);
/*!<
	\Description: virtual method to tell that current available configuration 
	is enough.
	\Parameters:
		\- p_job:
		\- p_config_status:
		\- p_stop_check:
	\Returns: X_OK or X_ERROR
\*===========================================================================*/

/*===========================================================================*/
typedef XSTATUS (* JOB_GET_POI)(
	_in_	RCM_JOB			*p_job,
	_in_	POI_SET_TYPE	type,
	_out_	POI_SET			*p_poi_set);
/*!<
	\Description: virtual method to extract the set of POI of this job.
	\Parameters:
		\- p_job:
		\- type:
		\- p_poi_set:
	\Returns: X_OK or X_ERROR
\*===========================================================================*/

/*===========================================================================*/
typedef XSTATUS (* JOB_GET_REQUIREMENT_ID)(
	_in_	RCM_JOB				*p_job,
	_out_	JR_REQUIREMENT_ID	*p_requirement_id);
/*!<
	\Description: Returns the current resource-requirement for job.
	\Parameters: 
		\- p_job:
		\- p_requirement_id: The job resources-requirement id.
	\Returns: 
\*===========================================================================*/

/*===========================================================================*/
typedef XSTATUS (* JOB_GET_FRONTEND_TYPE)(
	_in_	RCM_JOB				*p_job,
	_out_	XFRONTEND_TYPE      *p_frontend_type);
/*!<
	\Description: Returns the job's front end type.
	\Parameters:
		\- p_job:
		\- p_frontend_type: The job front end type.
	\Returns:
\*===========================================================================*/
/*===========================================================================*/
typedef XSTATUS (* JOB_GET_DISK_CONTENT_STATE)(
    _in_    RCM_JOB             *p_job,
   _out_    void     *p_dest);
/*!<
    \Description: virtual method to extract the associated disk content movement
    state.
	\Parameters:
		\- p_job:
		\- p_dest:
	\Returns: X_OK or X_ERROR

\*===========================================================================*/



/*===========================================================================*/
typedef XSTATUS (* JOB_DEBUG_PRINT)(_in_ RCM_JOB *p_job);
/*!<
	\Description: job printer for debug.
	is enough.
	\Parameters:
		\- p_job:
	\Returns: X_OK or X_ERROR
\*===========================================================================*/

/*===========================================================================*/
typedef XSTATUS (* JOB_SET_PRIORITY)(_in_ RCM_JOB *p_job,
									 _in_ E_JOB_PRIORITY priority);
/*!<
	\Description: Set the job's priority.
	\Parameters:
		\- p_job: the job to set the priority to
		\- priority: the priority to set to the job
	\Returns: X_OK or X_ERROR
\*===========================================================================*/


/*===========================================================================*/
typedef XSTATUS (* JOB_UPDATE_STRATEGY)(_in_ RCM_JOB *p_job,
										_in_ XULONG	 strategy);
/*!<
	\Description: Set the job's strategy.
	\Parameters:
		\- p_job: the job to set the strategy to
		\- priority: the strategy to set to the job
	\Returns: X_OK or X_ERROR
\*===========================================================================*/


typedef struct _JOB_INTERFACE {

	JOB_CONSTRUCT					construct;
	JOB_COPY						copy;
	JOB_SET_TO_REF_POINT			setToRefPoint;
	JOB_GET_RCM_INFO				getInfo;
	JOB_GET_PROPERTY				getProperty;
	JOB_UPDATE						update;
    JOB_GET_ASSOCIATED_DEST         getAssociatedDest;
    JOB_GET_ASSOCIATED_STORAGE      getAssociatedStorage;
    JOB_GET_EVENT                   getEvent;
    JOB_FILTER_SORT_ASSIGN_OPTIONS  filterSortConfigAssignments;
    JOB_STOP_CHECKING_CONFIG        stopCheckingConfiguration;
	JOB_GET_POI						getPOI;
	JOB_GET_REQUIREMENT_ID			getRequirementID;
	JOB_GET_FRONTEND_TYPE			getFrontEndType;
    JOB_GET_DISK_CONTENT_STATE      getDiskContentMoveState;

	JOB_DEBUG_PRINT					printJob;
	JOB_SET_PRIORITY				setPriority;
	JOB_UPDATE_STRATEGY				updateStrategy;
} JOB_INTERFACE;


/* The RCM job object */
struct _RCM_JOB {
	/* The job factory of this job. The factory holds information relateing to 
	all instances of its type:
	- The virtual table of jobs in this type.
	- The properties description table which tells how the props cache is 
	built. */
    RCM_JOB_FACTORY     *p_factory;
	
	/* The array list item ID */
    XULONG              internal_id;
	
	/* handle of the job's client */
    RCM_CLIENT_HANDLE   client_handle;  
	
	/* the memory all job properties are held */
    PROP_CACHE_POOL     props_cache;

    /* job resources object */
	JOB_RESOURCES       job_resources;
	
	/* Job db handle */
	XCATHANDLE			db_handle;
};

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/

/*===========================================================================*/
PUBFUNC XSTATUS JOB_COMMON_SetXdataPropertyInfo (
	_in_ RCM_JOB		*p_job,
	_in_ JOB_PROP_INFO	*p_prop_info,
	_in_ XDATA			*p_data);
/*!<
	\Description: This function writes the given XDATA value (size and address)
	to the matching place in the job's props cache. It is meant for 
	constructors which have to define the size and address of XDATA fields. The
	prop_info object may refer to a distributed property as well.
	\Parameters:
		\- p_job:
		\- p_prop_info:
		\- p_data:
	\Returns: X_OK or X_ERROR.
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS JOB_COMMON_GetXdataPropertyInfo (
	_in_	RCM_JOB			*p_job,
	_in_	JOB_PROP_INFO	*p_prop_info,
	_out_	XDATA			*p_data);
/*!<
	\Description: Returns the XDATA value of given property.
	\Parameters:
		\- p_job:
		\- p_prop_info:
		\- p_data:
	\Returns: X_OK or X_ERROR.
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS JOB_COMMON_GetCachedProperty (
	_in_	RCM_JOB				*p_job,
	_in_	JOB_PROP_INFO		*p_propInfo,
	_out_	RCM_JOB_PROPERTY_VALUE	*p_propVal);
/*!<
  \Description: Return the value of the requested property.
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS JOB_COMMON_SetCachedProperty (
	_in_	RCM_JOB				*p_job,
									_in_	JOB_PROP_INFO		*p_propInfo,
	_in_	RCM_JOB_PROPERTY_VALUE	*p_propVal);
/*!<
  \Description: Set the new value of a property.
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS JOB_COMMON_GetInfo (
	_in_    RCM_JOB			*p_job,
                                    _out_   RCM_JOB_INFO   *p_jobInfo);
/*!<
  \Description: Set information which is common to all job types.
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS JOB_COMMON_SizeOfType (
	_in_	RCM_JOB_PROP_DATA_TYPE	data_type,
	_out_	int					*p_size);
/*!<
  \Description: Get the size (in bytes) of the given data type.
	\Parmaeters:
		\- data_type :
		\- p_size : The size or negative value on error.
	\Returns: X_OK or X_ERROR. Error when unknown type is given.
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC int JOB_COMMON_PropertyValuesComparator (
	_in_	RCM_JOB_PROPERTY_VALUE	*p_val_1,
	_in_	RCM_JOB_PROPERTY_VALUE	*p_val_2);
/*!<
	\Description: Compares the given prop values and compares. If an XDATA is 
	given 0 is returned.
	\Parmaeters:
		\- p_val_1:
		\- p_val_2:
	\Returns: 
		p_val_1 > p_val_2 ==> positive value (>0)
		p_val_1 < p_val_2 ==> negative value (<0)
		p_val_1 == p_val_2 ==> zero (0)
\*===========================================================================*/


/*===========================================================================*/
PUBFUNC void JOB_COMMON_PrintPropertyValue (RCM_JOB_PROPERTY_VALUE *p_propValue);
/*!<
  \Description: Print property value.
\*===========================================================================*/

#endif /* _JOB_PRIVATE_H_ */

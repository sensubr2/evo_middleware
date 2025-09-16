/*****************************************************************************\
  Copyright (C) 2004  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  \Purpose:

  \IMPLEMENTATION DETAILS:

  \Author:

\*****************************************************************************/
#ifndef _JOB_FACTORY_H_
#define _JOB_FACTORY_H_

/*****************************************************************************\
\Include files
\*****************************************************************************/
#include "job.h"
#include "job_private.h"
#include "array_list.h"

/*****************************************************************************\
  \Definitions
\*****************************************************************************/

/* defines the maximal number of distributed properties (DP) a job factory
supports. */

#define JOB_FACTORY_MAX_NAME_SIZE	(20)

/*****************************************************************************\
	\Properties Description Table Definitions
\*****************************************************************************/

#define ILLEGAL_CACHE_OFFSET    (-1)
#define REQUIRED_CACHE_OFFSET   (-2)
/* definition to declare a property with only single instance in num_uses
field of JOB_PROP_DESC */
#define SINGLE_PROP_USE			(1)

/* definition for declaring the internal property does not have a matching
external property */
#define EXTERNAL_PROP_UNDEF		(-1)

/* Job properties information */
typedef struct _JOB_PROP_DESC
{
	/* Property data type - see RCM_JOB_PROP_DATA_TYPE */
	RCM_JOB_PROP_DATA_TYPE	prop_type;

	/* external property matching the job property */
	int					external_prop;

	/*
	Cache offset values are:
	* ILLEGAL_CACHE_OFFSET for non cached properties
	* Address offset for non-boolean cached props
	* and bit number for boolean cached props
	Before init, the offset for cached properties should be set to
	REQUIRED_CACHE_OFFSET
	*/
	XLONG				cache_offset;

	/* Number of possible concurrent uses for the job property */
	XUSHORT				num_uses;

} JOB_PROP_DESC;

typedef struct _JOB_PROPS_DESCRIPTION_TABLE
{
	JOB_PROP_DESC	*table;
	int				table_size;
}JOB_PROPS_DESCRIPTION_TABLE;

/* Job property use registry - managing multiple-use properties. */
typedef struct _PROP_USES_REGISTRY
{
	/* Property number (id) */
	XUSHORT internal_prop;
	/* Bitmap of property uses.
	Bit 0 indicates a free use.
	Bit 1 indicates an occupied use. */
	XUSHORT registry_bitmap;
} PROP_USES_REGISTRY;

/* common job factory class */
struct _RCM_JOB_FACTORY {

	char name[JOB_FACTORY_MAX_NAME_SIZE];

    RCM_JOB_TYPE     type;

	/* The virtual table of job common API */
    JOB_INTERFACE				jobInterfaceVT;

    /* the size of the properties cache for each of the jobs created by this
	factory, set by the SetPropCacheOffsets method */
	int							instances_cache_size;

	/* registries the factory uses to manage distributed properties */
	PROP_USES_REGISTRY			dp_registry_list[JOB_FACTORY_MAX_DP];

	/* properties description table of jobs created by the factory */
	JOB_PROPS_DESCRIPTION_TABLE	props_table;

	/* Pointer to ArrayList containing all job instances of this factory */
	ARRAY_LIST	*p_jobs_al;
};

/*****************************************************************************\
  \JOB FACTORY METHODS
\*****************************************************************************/

/*===========================================================================*/
PUBFUNC XSTATUS JOB_FACTORY_Init(_in_ RCM_JOB_FACTORY	*p_factory);
/*!<
	\Description: Calls the factory to init. This includes setting the offsets
	in the props description table.
	PRECONDITIONS:
	* the jobs factory object must be initialized.
	* The props table must be initialized.
	* The size of instances cache must be set.
	\Parameters:
		\- p_factory:
	\Returns: X_OK or X_ERROR
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS JOB_FACTORY_CreateJob(
	_in_	RCM_JOB_FACTORY		*p_factory,
	_in_	RCM_JOB_PARAMS_HANDLE	param_bag,
	_in_	RCM_CLIENT_HANDLE	client_handle,
	_out_	RCM_JOB				**p_job_addr);
/*!<
	\Description: Create new job instance from this factory.
	\Parameters:
		\- p_factory:
		\- param_bag:
		\- client_handle:
		\- p_job_addr: XNULL on error.
	\Returns: X_OK or X_ERROR.
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS JOB_FACTORY_DestroyJob(
	_in_ RCM_JOB_FACTORY	*p_factory,
	_in_ RCM_JOB			*p_job);
/*!<
	\Description: Destroy given job.
	\Parameters:
		\- p_factory:
		\- p_job:
	\Returns: X_OK or X_ERROR.
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS JOB_FACTORY_CloneJob(
	_in_	RCM_JOB_FACTORY		*p_factory,
	_in_	RCM_JOB				*p_original,
	_in_	RCM_CLIENT_HANDLE	client_handle,
	_out_	RCM_JOB				**p_clone_addr);
/*!<
	\Description: Clones a job created by this factory and returns pointer
	to the new created instance.
	\Parameters:
		\- p_factory:
		\- p_original:
		\- client_handle:
		\- p_clone_addr:
	\Returns: X_OK or X_ERROR
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS JOB_FACTORY_GetPropItemHandle (
	_in_     RCM_JOB_FACTORY	*p_factory,
	_in_out_ JOB_PROP_INFO		*p_prop_info);
/*!<
	\Description: Allocates a distributed property handle.
	\Parameters:
		\- p_factory:
		\- p_prop_info:
	\Returns: X_OK or X_ERROR
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS JOB_FACTORY_ReleasePropItemHandle (
	_in_	RCM_JOB_FACTORY	*p_factory,
	_in_	JOB_PROP_INFO	*p_prop_info);
/*!<
	\Description: Frees a distributed property handle.
	\Parameters:
		\- p_factory:
		\- p_prop_info:
	\Returns: X_OK or X_ERROR
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS JOB_FACTORY_ConvertToInternalProp(
        _in_    RCM_JOB_FACTORY *p_factory,
        _in_    int              external_prop,
        _out_   int             *p_internal_prop);
/*!<
	\Description: Translates given property from external property to the
	matching internal one.
	\Parameters:
		\- p_factory:
        \- external_prop:
		\- p_internal_prop:
	\Returns: X_OK or X_ERROR
\*===========================================================================*/

#endif

 /*****************************************************************************\
  Copyright (C) 2004  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  \Purpose:

		This file presents the internal (to XTVSER) APIs of the RCM (Resource
		& Conflict Manager).
		External API (exposed to applications/EPG) is presented in xtv1_037.h.

		RCM is responsible for logical allocation of resources (referred to as
		'ASSIGNMENT') to tasks.
		It is also responsible for detecting and for managing conflicts
		related to contradicting assignment requests or to expected future
		requests.


  CONCEPTS:
	--------

	JOB: Job is a task that needs to be performed and needs resources. Examples
	are recording and live viewing.

	RESOURCE: Resource is a physical or virtual thing that is limited and
	necessary to perform certain jobs. Examples for resources are Tuner and Disk.

	USE: A use is a manner of using a resource. Disk, for example, can be used
	for recording and in this case there is use of the disk throughput and use
	of the disk space. Disk can also be used simply for storing the already
	recorded stream, then the job only needs disk space (and not throughput).

	CONFLICT:
	Conflicts occur when there are insufficient resources for performing all
	the jobs in the system.
	RCM is responsible for detecting conflicts and resolving them. Resolution
	may be internal or require user intervention, according to provider policy.
	RCM is also responsible for keeping the system in a consistent state, i.e.
	immediately resolve all detected conflicts.

	RCM JOB CLIENT:
	This is an entity that is responsible for the job. It registers the job and
	is responsible for implementing instructions regarding it. E.g., when RCM
	decides that a job should release a resource it is currently holding, then
	the job's client is instructed to release that resource on its behalf.

	ASSIGNMENT:
	Assignment is granting a specified task the immediate right to use resources
	in one or more manners. The RCM receives requests to use resources for specific
	'jobs'. It may either grant the request immediately, grant it asynchronously
	(leaving it pending until required resources are released - see below) or
	deny it (either leaving it waiting or closing it).
	The RCM does *NOT* allocate the resources physically. Instead, it assigns
	a virtual or actual (depending on resource type) instance identifier to
	the requesting client, and the client then requests the actual resource
	from the component that manages the physical resource.
	Following a resource request, RCM may decide that other jobs should
	release their resources in favor of the requesting job. In this case the
	requesting job is considered as pending for the resources, and it will be
	notified asynchronously to retry and request assignment of resources,
	when the resources become available.


\*****************************************************************************/

#ifndef _RCM_H_
#define _RCM_H_

/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */


/* project include files */
#include "xtvtypes.h"
#include "xtv1_037.h"
#include "xtvser_common.h" /* For XMSG and RCM messages range */
#include "x37_priorities.h"
#include "x37_rcm.h"
#include "x37_psched.h"
#include "xt_t048.h"

/*! @brief \addtogroup RCM  */
/* @{ */

/* TBD !!!!!!!!!!!!!!!!!!!! */
#define XSTATUS_OK_NO_SUCH_JOB_FOUND	  ((XSTATUS)49)	/*!< @brief   The function failed because the requested job could not be found. */

/*****************************************************************************\
  \ General definitions used also by the project dependant definitions
\*****************************************************************************/
typedef XULONG RCM_HOST_ID;					/*!< @brief Id of a resource host */
typedef XULONG RCM_RESOURCE_INSTANCE_ID;	/*!< @brief Id of a resource instance in the scope of a host */

#define RCM_HOST_ID_ILLEGAL					(0xFFFFFFFF) /*!< @brief Illegal resource host id */
#define RCM_RESOURCE_INSTANCE_ID_ILLEGAL	(0xFFFFFFFF) /*!< @brief Illegal resource instance id */

/*****************************************************************************\
  \ Project dependant definitions
\*****************************************************************************/

/*! @brief  Maximum number of resources in a resource set. \n
A single resource type will appear only once in a resource set.
See also #F_RCM_RESOURCE_TYPE. */
#define	RCM_MAX_RESOURCES_IN_SET					(2) /* Disk and Tuner */

/*! @brief Maximum number of jobs returned in denied info: \n
 * 1 recording (in 'body') on a tuner of its own * 3 (MAX_TUNER in 4SR - 1 is 3). \n
 * 3 recordings (in 'body') on a tuner with live and RB (one in late EIT and
 the others may be both in BODY for a short time. \n
 * 1 live job. See also #_RCM_JOB_FAIL_REASON_INFO.
 * total = 7, to be on the safe side = 10... */
#define RCM_MAX_ASSIGNMENT_REQUEST_DENIED_INFO_JOBS (10)

/*! @brief Maximum number of jobs that can share their resources with a Review Buffer job. */
#ifdef XTVSER_FEATURE_USE_TMPFS
#define RCM_MAX_SHARING_JOBS_WITH_RB        (5)
#else
#define RCM_MAX_SHARING_JOBS_WITH_RB				(8)
#endif/*XTVSER_FEATURE_USE_TMPFS*/

/*! @brief Maximum resource uses for a single resource type. See also #RCM_USE_TYPE. */
#define RCM_MAX_USES_IN_RESOURCE					(3) /* For Disk - Space, Open Credit, Bandwidth */


/** @brief Handle of parameter bag (object that allows setting parameters)
used for RCM_CreateJobWithParams */
typedef XULONG RCM_JOB_PARAMS_HANDLE;

/** @brief Illegal handle of a job parameter bag */
#define RCM_JOB_PARAMS_HANDLE_ILLEGAL	(0)

/*! @brief Job comparison types. See also #RCM_JOB_COMPARE_INFO */
typedef enum _RCM_JOB_COMPARE_TYPE
{
	E_RCM_JOB_COMPARE_TYPE_UNDEF = 0,

	/*! @brief  Compare recording jobs by the recording states according to
	provider policy */
	E_RCM_JOB_COMPARE_TYPE_RECORDING_BY_STATE,

	E_RCM_JOB_COMPARE_TYPE_LAST
} RCM_JOB_COMPARE_TYPE;

/*! @brief  Recording state of a job used for comparing between 2 jobs.
See also RCM_CompareJobs() */
typedef RECORD_STATE RCM_RECORDING_JOB_COMPARE_STATE;

/*! @brief  Additional information regarding a job. Used in conjunction with
#RCM_JOB_COMPARE_TYPE, according to which the relevant field is used. */
typedef union _RCM_JOB_COMPARE_SPECIFIC_INFO
{
	/*! @brief  The recording state of a recording job. Relevant only for comparisons
	of type #E_RCM_JOB_COMPARE_TYPE_RECORDING_BY_STATE. */
	RCM_RECORDING_JOB_COMPARE_STATE	state;
} RCM_JOB_COMPARE_SPECIFIC_INFO;


/*!	Types of job update. RCM is notified of updates in jobs when their
characteristics change or when their task information changes, such as a
recording job whose start time was changed. */
typedef enum _RCM_JOB_UPDATE_TYPE
{
	E_RCM_JOB_UPDATE_TYPE_UNDEF = 0,

	/*! @brief  Catalog property changes */
	E_RCM_JOB_UPDATE_TYPE_CATALOG_PROPERTY_CHANGED,

	/*! @brief  Internal updates within the RCM */
	E_RCM_JOB_UPDATE_TYPE_INTERNAL,

	/*! @brief The purpose of coming assignment request */
	E_RCM_JOB_UPDATE_ASSIGNMENT_PURPOSE,

	/*! @brief Required Resource */
	E_RCM_JOB_UPDATE_REQUIRED_RESOURCE,

#ifdef XTVSER_FEATURE_RCM_COMPARE_JOB_BY_USER_PRIORITY
    /*! @brief user properties:
        (1) foreground - to identify RB is running on foreground or not
        (2) user priority - to decide which order to close the existing RB in order to resolve RB conflict */
    E_RCM_JOB_UPDATE_TYPE_USER_PROPERTY,
#endif 

	E_RCM_JOB_UPDATE_TYPE_LAST

} RCM_JOB_UPDATE_TYPE;

/*! @brief  Job property data types. This is an internal definition because
E_XPROP_TYPE does not include the XDATA type. */
typedef enum _RCM_JOB_PROP_DATA_TYPE {

	E_PROP_DATA_TYPE_UNDEF = 0,

	E_PROP_DATA_TYPE_ULONG = E_XPROP_TYPE_ULONG, 	/*!< @brief Correlates to E_XPROP_TYPE_ULONG */
	E_PROP_DATA_TYPE_LONG = E_XPROP_TYPE_LONG,		/*!< @brief Correlates to E_XPROP_TYPE_LONG */
	E_PROP_DATA_TYPE_USHORT = E_XPROP_TYPE_USHORT,	/*!< @brief Correlates to E_XPROP_TYPE_USHORT */
	E_PROP_DATA_TYPE_SHORT = E_XPROP_TYPE_SHORT,	/*!< @brief Correlates to E_XPROP_TYPE_SHORT */
	E_PROP_DATA_TYPE_CHAR = E_XPROP_TYPE_CHAR,		/*!< @brief Correlates to E_XPROP_TYPE_CHAR */
	E_PROP_DATA_TYPE_UCHAR = E_XPROP_TYPE_UCHAR,	/*!< @brief Correlates to E_XPROP_TYPE_UCHAR */
	E_PROP_DATA_TYPE_BOOL = E_XPROP_TYPE_BOOLEAN,	/*!< @brief Correlates to E_XPROP_TYPE_BOOLEAN */
	E_PROP_DATA_TYPE_XDATA,	/*!< @brief Reference to a buffer allocated by the client + length */
	E_PROP_DATA_TYPE_LAST
} RCM_JOB_PROP_DATA_TYPE;

/*! @brief  Possible values for the different Job property data types.
See also #RCM_JOB_PROP_DATA_TYPE. */
typedef union _RCM_DATA_TYPE_VALUE {
	XULONG  ulongVal;	/*!< @brief Unsigned long */
	XLONG   longVal;	/*!< @brief Signed long */
	XUSHORT ushortVal;	/*!< @brief Unsigned short */
	XSHORT  shortVal;	/*!< @brief Signed short */
	XUCHAR  ucharVal;	/*!< @brief Unsigned char */
	XCHAR   charVal;	/*!< @brief Signed char */
	XBOOL   boolVal;	/*!< @brief Boolean */
	XDATA   dataVal;	/*!< @brief XDATA */
} RCM_DATA_TYPE_VALUE;

/*! @brief  Job property value - includes a property type and its value. */
typedef struct _RCM_JOB_PROPERTY_VALUE{
	/*! @brief  Property data type */
	RCM_JOB_PROP_DATA_TYPE  dataType;
	/*! @brief  Property value. Relevant field is determined by the given dataType */
	RCM_DATA_TYPE_VALUE     value;
} RCM_JOB_PROPERTY_VALUE;

/*! @brief  RCM Internal updates information - includes the updated property number and
its value */
typedef struct _RCM_INTERNAL_UPDATE
{
	int					internal_prop; /*!< @brief Updated property */
	RCM_JOB_PROPERTY_VALUE	value;	/*!< @brief New value of the updated property */
} RCM_INTERNAL_UPDATE;


/*! @brief Tasks that the job wants to perform and that need resources. */
typedef enum _F_RCM_ASSIGN_PURPOSE
{
	F_RCM_ASSIGN_PURPOSE_NONE	= 0x0,	/* @breif The job has no purpose of assignment */
	F_RCM_ASSIGN_PURPOSE_BOOKING= 0x1,	/* @breif Purpose is booking */
	F_RCM_ASSIGN_PURPOSE_DISK_RESERVATION	= 0x02, /*!< @brief The job needs disk reservation  */
	F_RCM_ASSIGN_PURPOSE_IP_DOWNLOAD	= 0x04 /*!< @brief  The job is about to download via IP*/

} F_RCM_ASSIGN_PURPOSE;
typedef XULONG RCM_ASSIGN_PURPOSE; /*!< @brief Bit mask of F_RCM_ASSIGN_PURPOSE */

#ifdef XTVSER_FEATURE_RCM_COMPARE_JOB_BY_USER_PRIORITY
/*! Specific information regarding job by user property.for RB conflict handling.*/
typedef enum _RCM_JOB_UPDATE_USER_PROPERTY_TYPE
{
    E_RCM_JOB_UPDATE_USER_PROPERTY_TYPE_UNDEF = 0,

    /*! @brief  to identify RB is running on foreground or not */
    E_RCM_JOB_UPDATE_USER_PROPERTY_TYPE_IS_FOREGROUND,

    /*! @brief  to decide which order to close the existing RB in order to resolve RB conflict  */
    E_RCM_JOB_UPDATE_USER_PROPERTY_TYPE_PRIORITY,

    E_RCM_JOB_UPDATE_USER_PROPERTY_TYPE_LAST

} RCM_JOB_UPDATE_USER_PROPERTY_TYPE;

/*! @brief  Job update user property - includes a user property type and its value. */
typedef struct _RCM_JOB_UPDATE_USER_PROPERTY{
    /*! @brief  user Property data type */
    RCM_JOB_UPDATE_USER_PROPERTY_TYPE type;

    /*! @brief  user Property value */
    RCM_JOB_PROPERTY_VALUE prop_value;

} RCM_JOB_UPDATE_USER_PROPERTY;
#endif

/*! @brief  Specific information regarding job updates. Comes in conjunction with
a #RCM_JOB_UPDATE_TYPE. */
typedef union _RCM_JOB_UPDATE_SPECIFIC_INFO
{
	/*! @brief  Denotes that an XCATALOG property was updated. \n
	Valid when type is #E_RCM_JOB_UPDATE_TYPE_CATALOG_PROPERTY_CHANGED. */
	E_XCATALOG_PROP		xcatalog_prop;
	/*! @brief  Denotes that an internal property was updated. \n
	Valid when type is E_RCM_JOB_UPDATE_TYPE_INTERNAL. */
	RCM_INTERNAL_UPDATE	internal_update;
	/*! @brief Denotes for what purpose the job needs resources. \n
	Valid when type is F_RCM_ASSIGN_REQUEST_TYPE. */
	RCM_ASSIGN_PURPOSE	assign_purpose;
	/*! @brief Denotes what quota part handle is required for the job */
	XQUOTA_PART_HANDLE	quota_part_handle;

#ifdef XTVSER_FEATURE_RCM_COMPARE_JOB_BY_USER_PRIORITY
    /*! @brief Denotes user properties required for the job to resolve RB conflict */
    RCM_JOB_UPDATE_USER_PROPERTY  user_property;
#endif
} RCM_JOB_UPDATE_SPECIFIC_INFO;

/*! @brief  Place holder. Potential system updates may be global Guard Time changes. */
typedef enum _RCM_SYSTEM_UPDATE_TYPE
{
	E_RCM_SYSTEM_UPDATE_TYPE_UNDEF = 0,
	E_RCM_SYSTEM_UPDATE_TYPE_LAST

} RCM_SYSTEM_UPDATE_TYPE;

/*! @brief  Place holder. Correlates to a #RCM_SYSTEM_UPDATE_TYPE. */
typedef union _RCM_SYSTEM_UPDATE_SPECIFIC_INFO
{
	int	reserved;	/*!< @brief Reserved */
} RCM_SYSTEM_UPDATE_SPECIFIC_INFO;


/*! @brief  Types of resources that may be managed by the RCM. */
typedef enum _F_RCM_RESOURCE_TYPE
{
	F_RCM_RESOURCE_TYPE_NONE	= 0x0,
	F_RCM_RESOURCE_TYPE_TUNER	= 0x01, /*!< @brief Tuner */
	F_RCM_RESOURCE_TYPE_DISK	= 0x02, /*!< @brief Disk */
	F_RCM_RESOURCE_TYPE_IP		= 0x04 /*!< @brief Disk */
#if defined (XTVSER_FEATURE_SIDELOADING_SUPPORT) || defined (XTVSER_FEATURE_STREAMING_SUPPORT)
	,F_RCM_RESOURCE_TYPE_DECODER = 0x08 /*!< @brief Decoder */
#endif	
} F_RCM_RESOURCE_TYPE;
typedef XULONG RCM_RESOURCE_TYPE; /*!< @brief Bit mask of #F_RCM_RESOURCE_TYPE */


/*! @brief  Resource uses types */
typedef enum _RCM_USE_TYPE
{
	E_RCM_USE_TYPE_UNDEF = 0,

	/*! @brief  Trivial use of a tuner */
	E_RCM_USE_TYPE_TUNER_TRIVIAL,

	/*! @brief  Using disk space for storing recordings on the disk. Applies for
	ongoing recordings as well as recordings that have ended. */
	E_RCM_USE_TYPE_DISK_SPACE,

	/*! @brief  Actively gaining disk during a recording */
	E_RCM_USE_TYPE_DISK_OPEN_CREDIT_SPACE,

	/* Use a reserved amount of disk. */
	E_RCM_USE_TYPE_DISK_RESERVATION,

	/*! Using bandwidth for recording */
	E_RCM_USE_TYPE_DISK_BANDWIDTH,

	/*! Using bandwidth of IP */
	E_RCM_USE_TYPE_IP_BANDWIDTH,
#if defined (XTVSER_FEATURE_SIDELOADING_SUPPORT) || defined (XTVSER_FEATURE_STREAMING_SUPPORT)
	/*! @brief  Trivial use of a decoder */
	E_RCM_USE_TYPE_DECODER_TRIVIAL,
#endif

	E_RCM_USE_TYPE_LAST

} RCM_USE_TYPE;


/* List of structs that hold information about each resource use type */

/*! @brief  Additional information regarding #E_RCM_USE_TYPE_TUNER_TRIVIAL */
typedef struct _RCM_TUNER_TRIVIAL_USE_INFO
{
	int	reserved; /*!< @brief Reserved */
} RCM_TUNER_TRIVIAL_USE_INFO;


/*! @brief  Additional information regarding #E_RCM_USE_TYPE_DISK_SPACE */
typedef struct _RCM_DISK_SPACE_USE_INFO
{
	/*! @brief  Size in KB. -1 may be used for unknown. */
	int		size;
} RCM_DISK_SPACE_USE_INFO;

/*! @brief  Additional information regarding #E_RCM_USE_TYPE_DISK_OPEN_CREDIT_SPACE */
typedef struct _RCM_DISK_OPEN_CREDIT_SPACE_USE_INFO
{
	int		reserved; /*!< @brief Reserved */
} RCM_DISK_OPEN_CREDIT_SPACE_USE_INFO;

/*! @brief  Additional information regarding #E_RCM_USE_TYPE_DISK_BANDWIDTH */
typedef struct _RCM_DISK_BANDWIDTH_USE_INFO
{
	/*! @brief  Place holder */
	int		size; /* TBD: what units are used for size */
} RCM_DISK_BANDWIDTH_USE_INFO;

/*! Additional information regarding #E_RCM_USE_TYPE_DISK_RESERVATION */
typedef struct _RCM_DISK_RESERVATION_USE_INFO
{
/* Reserved disk amount */
	int		actual_reserved_disk; /* for future needs */
} RCM_DISK_RESERVATION_USE_INFO;

#if defined (XTVSER_FEATURE_SIDELOADING_SUPPORT) || defined (XTVSER_FEATURE_STREAMING_SUPPORT)
/*! @brief  Additional information regarding #E_RCM_USE_TYPE_DECODER_TRIVIAL */
typedef struct _RCM_DECODER_TRIVIAL_USE_INFO
{
	int	reserved; /*!< @brief Reserved */
} RCM_DECODER_TRIVIAL_USE_INFO;
#endif



/*! @brief  Resource use specific information. Comes in conjunction with #RCM_USE_TYPE,
according to which relevant field is used. Each field matches a single use type. */
typedef union _RCM_USE_SPECIFIC_INFO
{
	/*! @brief  Corresponds to #E_RCM_USE_TYPE_TUNER_TRIVIAL */
	RCM_TUNER_TRIVIAL_USE_INFO			tuner_trivial;

	/*! @brief  Corresponds to #E_RCM_USE_TYPE_DISK_SPACE */
	RCM_DISK_SPACE_USE_INFO				disk_space;

	/*! @brief  Corresponds to #E_RCM_USE_TYPE_DISK_OPEN_CREDIT_SPACE */
	RCM_DISK_OPEN_CREDIT_SPACE_USE_INFO	open_credit;

	/*! @brief  Corresponds to #E_RCM_USE_TYPE_DISK_BANDWIDTH */
	RCM_DISK_BANDWIDTH_USE_INFO			disk_bandwidth;

	/*! @brief  Corresponds to #E_RCM_USE_TYPE_DISK_RESERVATION */
	RCM_DISK_RESERVATION_USE_INFO		disk_reservation;
#if defined (XTVSER_FEATURE_SIDELOADING_SUPPORT) || defined (XTVSER_FEATURE_STREAMING_SUPPORT)
	/*! @brief  Corresponds to #E_RCM_USE_TYPE_DECODER_TRIVIAL */
	RCM_DECODER_TRIVIAL_USE_INFO		decoder_trivial;
#endif
} RCM_USE_SPECIFIC_INFO;


/*! @brief  Types of instructions that may be sent to a job's client to perform on the job */
typedef enum _F_RCM_CLIENT_INSTRUCTION_TYPE
{
	F_RCM_CLIENT_INSTRUCTION_TYPE_NONE = 0x0,

	/*! @brief  This instruction concerns jobs in the catalog (past, present and future).
	Upon receiving this message, the job's client should remove the program
	from the catalog */
	F_RCM_CLIENT_INSTRUCTION_TYPE_REMOVE_FROM_CATALOG = 0x02,

	/*! @brief  The client must delete the file used by the job.
	In case the recording is running, the STOP_RECORDING flag will also be set. */
	F_RCM_CLIENT_INSTRUCTION_TYPE_DELETE_RECORDING = 0x04,

	/*! @brief  This instruction concerns recording jobs that are now recording.
	Upon receiving this message, the job's client should stop its recording */
	F_RCM_CLIENT_INSTRUCTION_TYPE_STOP_RECORDING = 0x08,

	/*! @brief  This instruction concerns live jobs of current live viewing.
	Upon receiving this message, the job's client should end the live viewing. */
	F_RCM_CLIENT_INSTRUCTION_TYPE_END_LIVE = 0x10,

	/*! @brief  This instruction concerns live jobs of current live viewing.
	Upon receiving this message, the job's client should the live viewing,
	without a need to instruct the EPG to stop the live */
	F_RCM_CLIENT_INSTRUCTION_TYPE_STOP_LIVE = 0x20,

	/*! @brief  This instruction concerns Review Buffer jobs that are actively recording.
	Upon receiving this message, the job's client should end the RB */
	F_RCM_CLIENT_INSTRUCTION_TYPE_END_RB = 0x40,

	/*! @brief  Instructs a job that was instructed to release resources, that
	it should not attempt to complete the job. This flag also indicates that the
	client should not expect a 'retry' notification, and it need not cancel the
	request */
	F_RCM_CLIENT_INSTRUCTION_TYPE_FORGO = 0x80,

	/*! @brief  In case of a channel change, instructs the PSC to release the resource
	of the old live */
	F_RCM_CLIENT_INSTRUCTION_TYPE_REPLACE_LIVE = 0x100,

	/* The client will only clear remind and record flag (used for series events
	   instead of F_RCM_CLIENT_INSTRUCTION_TYPE_REMOVE_FROM_CATALOG */
	F_RCM_CLIENT_INSTRUCTION_TYPE_MAKE_GHOST = 0x200,

	/*! @brief  This instruction concerns Data Acquisition jobs.
	Upon receiving this message, the job's client should stop the DA job */
	F_RCM_CLIENT_INSTRUCTION_TYPE_STOP_DA = 0x400,

	/*! @brief  In case of a disk immediate with CDL job the MSP should stop the downloading*/
	F_RCM_CLIENT_INSTRUCTION_TYPE_STOP_CDL = 0x800

#ifdef XTVSER_FEATURE_SIDELOADING_SUPPORT 	
	/*! @brief  In case of disk conflict or decoder conflict to stop the transcoding job*/
	,F_RCM_CLIENT_INSTRUCTION_TYPE_STOP_TRANSCODE = 0x1000
#endif	

#ifdef XTVSER_FEATURE_STREAMING_SUPPORT		
	/*! @brief  In case of disk conflict or decoder conflict to stop the content streaming job*/	
	,F_RCM_CLIENT_INSTRUCTION_TYPE_STOP_CONTENT_STREAM = 0x2000
#endif	

#ifdef XTVSER_FEATURE_CSER_ENABLE
	/*! @brief	In case of deleting only cser */	
	,F_RCM_CLIENT_INSTRUCTION_TYPE_DELETE_ONLY_CSER_RECORDING = 0x4000

	,F_RCM_CLIENT_INSTRUCTION_TYPE_DELETE_ONLY_MANUAL_RECORDING = 0x8000
#endif

} F_RCM_CLIENT_INSTRUCTION_TYPE;

/*! @brief  Bit mask of #F_RCM_CLIENT_INSTRUCTION_TYPE */
typedef XULONG RCM_CLIENT_INSTRUCTION_TYPE;


/*! @brief  Reasons for job failure. See also #RCM_JOB_FAIL_REASON_INFO. */
typedef enum _RCM_JOB_FAIL_REASON
{
	E_RCM_JOB_FAIL_REASON_UNDEF = 0,

	/*! @brief  Recording was stopped because it caused a disk clash and the conflict
	was not resolved by deleting another recording. \n
	No jobs are returned in this case */
	E_RCM_JOB_FAIL_REASON_DISK_STOP,

	/*! @brief  Recording was deleted to make way for another recording in a disk clash.\n
	No jobs are returned in this case */
	E_RCM_JOB_FAIL_REASON_DISK_DELETE,

	/*! @brief  There is not enough disk space to start a recording. \n
	No jobs are returned in this case */
	E_RCM_JOB_FAIL_REASON_DISK_CANT_START,

	/*! @brief  A recording job is instructed to stop recording, or remove a booked
	recording from the catalog due to user choice during a tuner booking conflict. \n
    No jobs are returned in this case */
    E_RCM_JOB_FAIL_REASON_TUNER_BOOK_CONFLICT_USER_CANCELLED,

    /*! @brief  A recording job could not start or was stopped due to user choice
	during tuner conflict. \n
	RCM will return all the jobs that use tuners, excluding RB jobs. */
    E_RCM_JOB_FAIL_REASON_TUNER_CONFLICT_USER_CANCELLED,

    /*! @brief  A recording job could not start or was stopped due to a tuner conflict
	which was resolved automatically. \n
	RCM will return all the jobs that use tuners, excluding RB jobs */
    E_RCM_JOB_FAIL_REASON_TUNER_CONFLICT_AUTOMATIC,

	/*! @brief  An old live job lost in favor of a new live, which is replacing it. */
	E_RCM_JOB_FAIL_REASON_REPLACE_LIVE,

#if defined (XTVSER_FEATURE_SIDELOADING_SUPPORT) || defined (XTVSER_FEATURE_STREAMING_SUPPORT)	
	    /*! @brief  A recording job could not start or was stopped due to a decoder conflict
	which was resolved automatically. \n */
    E_RCM_JOB_FAIL_REASON_DECODER_CONFLICT_AUTOMATIC,
#endif    

#ifdef XTVSER_FEATURE_SIDELOADING_SUPPORT 	
/*! @brief A Transcoding job could not get the free disk space and on running DIC there
are sufficient low priority recording jobs to delete so setting the reason as wait for retry so that on 
resources release transcoding job will get the retry notification,
if the E_RCM_JOB_FAIL_REASON_DISK_CANT_START is then there is no conflcit resolution and PVR plugin will
return error to MSP and then transcoding will be stopped*/
    E_RCM_JOB_FAIL_REASON_DISK_WAIT_FOR_RETRY,
#endif    

#ifdef XTVSER_FEATURE_CSER_ENABLE
	E_RCM_JOB_FAIL_REASON_DISK_DELETE_FOR_CSER,

	E_RCM_JOB_FAIL_REASON_TBC_USER_CANCELLED_WITH_CSER,

	E_RCM_JOB_FAIL_REASON_TIC_CANCELLED_WITH_CSER,

#endif /*XTVSER_FEATURE_CSER_ENABLE*/

	E_RCM_JOB_FAIL_REASON_LAST


} RCM_JOB_FAIL_REASON;


/*! @brief enumeration of job priorities.
Mixing the priorities of different does not mean that one these values can be compared between jobs.
I.e., E_RCM_XTUNE_PRIORITY_HIGH does may have higher priority than E_RCM_LIVE_PRIORITY_LOW.
The order is only kept within a specific job type.
The priorities are mixed in order to allow RCM_SetJobPriority() to make sure that a relevant priority is being used. */

typedef enum _RCM_JOB_PRIORITY
{
	E_RCM_JOB_PRIORITY_UNDEF = 0,
	E_RCM_XTUNE_PRIORITY_LOW,
	E_RCM_XTUNE_PRIORITY_MID,
	E_RCM_XTUNE_PRIORITY_HIGH,
	E_RCM_JOB_PRIORITY_LAST
} RCM_JOB_PRIORITY;

/*! @brief  Describes the live job is a normal live job or the live pause live job. */
typedef enum _E_RCM_LIVE_PLAY_TYPE
{
    E_RCM_LIVE_PLAY_TYPE_UNDEF = 0x0, 
    E_RCM_LIVE_PLAY_TYPE_NORMAL_LIVE  = 0x1,	/* @breif Noraml Live */
    E_RCM_LIVE_PLAY_TYPE_PAUSE_LIVE  = 0x2,	/* @breif Live pause live */
    E_RCM_LIVE_PLAY_TYPE_LAST
} E_RCM_LIVE_PLAY_TYPE;

typedef enum _RCM_JOB_CREATION_PARAM_TYPE
{
	E_RCM_JOB_CREATION_PARAM_UNDEF = 0x00,
    E_RCM_JOB_CREATION_PARAM_JOB_TYPE,
    E_RCM_JOB_CREATION_PARAM_PROG_ID,
    E_RCM_JOB_CREATION_PARAM_CLIENT_HDL,
	E_RCM_JOB_CREATION_PARAM_FE_TYPE,
	E_RCM_JOB_CREATION_PARAM_RB_HDL,
	E_RCM_JOB_CREATION_PARAM_JOB_STRATEGY,
	E_RCM_JOB_CREATION_PARAM_STREAMING_TYPE,
	E_RCM_JOB_CREATION_PARAM_SRC_LOCATOR,
	E_RCM_JOB_CREATION_PARAM_DEST_LOCATOR,
	E_RCM_JOB_CREATION_PARAM_PRE_REQ_PRIORITY,
	E_RCM_JOB_CREATION_PARAM_POST_REQ_PRIORITY,
	E_RCM_JOB_CREATION_PARAM_HOST_ID,
	E_RCM_JOB_CREATION_PARAM_SPECIFIC_TUNER_ID,
	E_RCM_JOB_CREATION_PARAM_LIVEJOB_TYPE
} RCM_JOB_CREATION_PARAM_TYPE;
typedef enum _RCM_STREAMING_TYPE
{
	E_RCM_STREAMING_TYPE_UNDEF = 0x00, /*!< @brief Undefined streaming type */
	E_RCM_STREAMING_TYPE_RAW_LIVE = 0x01, /*!< @brief streaming type requiring only tuner resource */
	E_RCM_STREAMING_TYPE_ENCODED_LIVE = 0x02, /*!< @brief streaming type requiring tuner and decoder resource */
	E_RCM_STREAMING_TYPE_RAW_CONTENT = 0x03 /*!< @brief streaming type requiring only decoder resource - Streaming recorded content */
}RCM_STREAMING_TYPE;
/*! @brief  Parameters used to create a live job */
typedef struct _LIVE_PARAMS
{
	XLOCATOR	*p_source; /*!< @brief Pointer to source locator {SIZECONST(1)} */
	XLOCATOR	*p_dest; /*!< @brief Pointer to destination locator {SIZECONST(1)} */
	XULONG      strategy; /*!< @brief Bit mask of XPVR_LIVE_STRATEGY */
	XPRIORITY   priority; /*!< @brief The live job's priority */
    XFRONTEND_TYPE          frontend_type;/*!< @brief The live job's Front end type */

	/*! @brief  Tuner host id. Used when the strategy indicates a specific tuner */
	RCM_HOST_ID					host_id;
	/*! @brief  Tuner instance id. Used when the strategy indicates a specific tuner */
	RCM_RESOURCE_INSTANCE_ID	specific_tuner_physical_id;
   	/*! @brief  Live play type. Used to differnitate between normal live and live pause live*/
    E_RCM_LIVE_PLAY_TYPE        live_play_type;
	/*! @brief LIVE job subtype to differentiate between main, pip and fcz live */
	E_RCM_LIVEJOB_TYPE			live_job_subtype;

} LIVE_PARAMS;

/*! @brief  Parameters used to create a data acquisition job */
typedef struct _DATA_ACQUISITION_PARAMS
{
	XLOCATOR		*p_source; /*!< @brief Pointer to source locator {SIZECONST(1)} */
	XLOCATOR		*p_dest; /*!< @brief Pointer to destination locator {SIZECONST(1)} */
	RCM_JOB_PRIORITY   	priority; /*!< @brief The data acquisition job's priority */

} DATA_ACQUISITION_PARAMS;

/*! @brief Parameters used to create a CDL job */
typedef struct _CDL_PARAMS
{
	/*!< @brief program handle */
    XPROGHANDLE	prog_handle;
    /*!< @brief  program id */
	XPROGRAM_ID	prog_id;
	/*!< @brief  IP locator */
	XLOCATOR_IP_PROGRAM	ip_locator;
} CDL_PARAMS;

/*! @brief  Parameters used to create a recording job */
typedef struct _RECORDING_PARAMS
{
	/*! @brief Program id of matching entry in catalog */
	XPROGRAM_ID				prog_id;
    XFRONTEND_TYPE          frontend_type;
	XRCM_REC_JOB_STRATEGY	rec_job_strategy;
	XLOCATOR				locator; /*!< @brief recording job's event */
} RECORDING_PARAMS;

/*! @brief  Parameters used to create a review buffer job */
typedef struct _REVIEW_BUFFER_PARAMS
{
	/*! @brief RB handle of the Review Buffer */
	XPVR_RB_HANDLE		rb;
    XFRONTEND_TYPE          frontend_type;
} REVIEW_BUFFER_PARAMS;

#ifdef XTVSER_FEATURE_STREAMING_SUPPORT
/*! @brief  Parameters used to create a content streaming job */
typedef struct _CONT_STR_PARAMS
{
	/*! @brief Program id of matching entry in catalog */
	XPROGRAM_ID				prog_id;
}CONT_STR_PARAMS;
#endif
typedef struct _STREAMING_PARAMS
{
	/*! @brief Program id of matching entry in catalog */
	XPROGRAM_ID				prog_id;
	
	/*! @brief streaming type of a particular job */
	RCM_STREAMING_TYPE		streaming_type;

	XFRONTEND_TYPE			frontend_type;
	
	/*! @brief job's source locator information */
	XLOCATOR				*source_loc;

	/*! @brief job's destination locator information */
	XLOCATOR				*dest_loc;
	
}STREAMING_PARAMS;
#ifdef XTVSER_FEATURE_SIDELOADING_SUPPORT
/*! @brief  Parameters used to create a transcoding job */
typedef struct _TRANSCODE_PARAMS
{
	/*! @brief Program id of matching entry in catalog */
	XPROGRAM_ID				prog_id;
}TRANSCODE_PARAMS;
#endif

/*! @brief  Parameters used to create jobs. Comes in conjunction with a #RCM_JOB_TYPE,
according to which the relevant field can be accessed. */
typedef union _JOB_SPECIFIC_PARAMS
{
	RECORDING_PARAMS		recording; /*!< @brief Corresponds to E_RCM_JOB_TYPE_RECORDING */
	REVIEW_BUFFER_PARAMS	rb; /*!< @brief Corresponds to E_RCM_JOB_TYPE_REVIEW_BUFFER */
	LIVE_PARAMS				live; /*!< @brief Corresponds to E_RCM_JOB_TYPE_LIVE */
    CDL_PARAMS				cdl;  /*!< @brief Corresponds to E_RCM_JOB_TYPE_CDL */
	DATA_ACQUISITION_PARAMS da;  /*!< @brief Corresponds to the E_RCM_JOB_TYPE_DATA_ACQUISITION */
#ifdef XTVSER_FEATURE_STREAMING_SUPPORT
	CONT_STR_PARAMS			cs;  /*!< @brief Corresponds to the E_RCM_JOB_TYPE_CONTENT_STREAM */
#endif
	STREAMING_PARAMS		stream;  /*!< @brief Corresponds to the E_RCM_JOB_TYPE_STREAMING */
#ifdef XTVSER_FEATURE_SIDELOADING_SUPPORT
	TRANSCODE_PARAMS			tr; /*!< @brief Corresponds to the E_RCM_JOB_TYPE_TRANSCODE */
#endif	
} JOB_SPECIFIC_PARAMS;

/*! @brief Parameter used for retrieving information regarding recording jobs. */
typedef RECORDING_PARAMS		RECORDING_PARAMS_INFO;
/*! @brief Parameter used for retrieving information regarding RB jobs. */
typedef REVIEW_BUFFER_PARAMS	REVIEW_BUFFER_PARAMS_INFO;

#ifdef XTVSER_FEATURE_STREAMING_SUPPORT
/*! @brief Parameter used for retrieving information regarding Content streaming jobs. */
typedef CONT_STR_PARAMS		CONT_STR_PARAMS_INFO;			
#endif

#ifdef XTVSER_FEATURE_SIDELOADING_SUPPORT
/*! @brief Parameter used for retrieving information regarding transcoding jobs. */
typedef TRANSCODE_PARAMS		TRANSCODE_PARAMS_INFO;			
#endif
typedef STREAMING_PARAMS		STREAMING_PARAMS_INFO;

/*! @brief  Retrieving information of live jobs do not use the same parameters used for
the job creation since they include XLOCATORS that are too big for the RCM to store. */
typedef struct _LIVE_PARAM_INFO
{
	XLOCATOR_EVENT		event; /*!< @brief Live job's event */
} LIVE_PARAM_INFO;

/*! @brief  Specific information on a job, according to its type. Each field matches a
single job type */
typedef union _SPECIFIC_JOB_PARAMS_INFO
{
	/*! @brief  Corresponds to #E_RCM_JOB_TYPE_RECORDING */
	RECORDING_PARAMS_INFO		recording_info;

	/*! @brief  Corresponds to #E_RCM_JOB_TYPE_REVIEW_BUFFER */
	REVIEW_BUFFER_PARAMS_INFO	rb_info;

	/*! @brief  Corresponds to E_RCM_JOB_TYPE_LIVE */
	LIVE_PARAM_INFO				live_info;

	/*! @brief Corresponds to E_RCM_JOB_TYPE_CDL */
	CDL_PARAMS					cdl_info;
#ifdef XTVSER_FEATURE_STREAMING_SUPPORT

	/*! @brief Corresponds to E_RCM_JOB_TYPE_CONTENT_STREAM*/
	CONT_STR_PARAMS_INFO		cont_str_info;	
#endif

#ifdef XTVSER_FEATURE_SIDELOADING_SUPPORT
	/*! @brief Corresponds to E_RCM_JOB_TYPE_TRANSCODE*/
	TRANSCODE_PARAMS_INFO		transcode_info;
#endif	
	STREAMING_PARAMS_INFO		str_info;

} SPECIFIC_JOB_PARAMS_INFO;


/*! @brief  Types of updates on resources */
typedef enum _RCM_RESOURCE_UPDATE_EVENT
{
	E_RCM_RESOURCE_UPDATE_EVENT_UNDEF = 0,

	/*! @brief  Resource passed some threshold */
	E_RCM_RESOURCE_UPDATE_EVENT_PASSED_THRESHOLD,

	/*! @brief  Resource has been disabled */
	E_RCM_RESOURCE_UPDATE_EVENT_DISABLED,

	/*! @brief  Resource has been enabled */
	E_RCM_RESOURCE_UPDATE_EVENT_ENABLED,

	E_RCM_RESOURCE_UPDATE_EVENT_LAST
} RCM_RESOURCE_UPDATE_EVENT;
#if defined (XTVSER_FEATURE_SIDELOADING_SUPPORT) || defined (XTVSER_FEATURE_STREAMING_SUPPORT)
/*! @brief  Groups of decoders on their usage */
typedef enum _RCM_DECDOER_GROUP_INFO
{
	E_RCM_DECDOER_GROUP_INFO_UNDEF = 0,
	/*decoder used for local live and play back i.e,decoder may assigned for 
	Live,Recording and RB jobs*/		
	E_RCM_DECDOER_GROUP_INFO_FOR_LOCAL_STB,
	/*decoder assigned for transcoding , content/live streaming*/		
	E_RCM_DECDOER_GROUP_INFO_FOR_REMOTE_CLIENTS,

	E_RCM_DECDOER_GROUP_INFO_LAST
} RCM_DECDOER_GROUP_INFO;
#endif
/*! @brief  Specific information on disk-update, corresponds to RCM_RESOURCE_UPDATE_EVENT */
typedef union _RCM_DISK_UPDATE_EVENT_INFO
{
	int			total_kb_left; /*!< @brief Corresponds to #E_RCM_RESOURCE_UPDATE_EVENT_PASSED_THRESHOLD: Remaining free disk space, in Kilo Bytes */
} RCM_DISK_UPDATE_EVENT_INFO;

/*! @brief  Specific information given to RCM when the updated resource is a disk */
typedef struct _RCM_DISK_UPDATE_INFO
{
	XQUOTA_PART_HANDLE	quota_part_handle; /*!< @brief Quota-part handle, which the update event relates to */
	RCM_DISK_UPDATE_EVENT_INFO event_info; /*!< @brief info for the specific update-event */
} RCM_DISK_UPDATE_INFO;

/*! @brief  Specific information given to RCM when the updated resource is a tuner */
typedef struct _RCM_TUNER_UPDATE_INFO
{
    XFRONTEND_TYPE  tuner_type;
} RCM_TUNER_UPDATE_INFO;

#if defined (XTVSER_FEATURE_SIDELOADING_SUPPORT) || defined (XTVSER_FEATURE_STREAMING_SUPPORT)
/*! @brief  Specific information given to RCM when the updated resource is a decoder */
typedef struct _RCM_DECODER_UPDATE_INFO
{
  RCM_DECDOER_GROUP_INFO	decoder_group;
} RCM_DECODER_UPDATE_INFO;
#endif

/*! @brief  Specific information regarding a resource update */
typedef union _RCM_RESOURCE_UPDATE_SPECIFIC_INFO
{
	RCM_DISK_UPDATE_INFO	disk_info; /*!< @brief  Corresponds to disk update */
    RCM_TUNER_UPDATE_INFO   tuner_info;
#if defined (XTVSER_FEATURE_SIDELOADING_SUPPORT) || defined (XTVSER_FEATURE_STREAMING_SUPPORT)
	RCM_DECODER_UPDATE_INFO	decoder_info;/*!< @brief  Corresponds to decoder update */
#endif
} RCM_RESOURCE_UPDATE_SPECIFIC_INFO;

/*****************************************************************************\
  \ end of Project dependant definitions
\*****************************************************************************/


/*****************************************************************************\
  \ General definitions
\*****************************************************************************/

 /*! @brief  Maximum number of characters in RCM client name */
#define	RCM_MAX_CLIENT_NAME							(32)

/*! @brief  Illegal RCM client handle. See also #RCM_CLIENT_HANDLE */
#define RCM_CLIENT_HANDLE_ILLEGAL					(0)
/*! @brief  Illegal RCM batch update handle. See also #RCM_BATCH_UPDATE_HANDLE */
#define RCM_BATCH_UPDATE_HANDLE_ILLEGAL				(0)
/*! @brief  Illegal RCM instruction iterator handle. See also #RCM_INSTRUCTION_ITERATOR */
#define RCM_INSTRUCTION_ITERATOR_ILLEGAL			(0)

/*! @brief  The default host id for systems based on a single box */
#define RCM_SINGLE_HOST								(0)

/*! @brief  The default resource instance id used when there is a single resource of
this type in the system, such as #F_RCM_RESOURCE_TYPE_DISK */
#define RCM_SINGLE_INSTANCE_ID						(0)


/*! @brief  RCM clients. Number of clients is limited to 255. See also RCM_AddClient() */
typedef XUCHAR RCM_CLIENT_HANDLE;
/*! @brief  Represents a single update session with the RCM. See also RCM_BeginBatchUpdate() */
typedef XULONG RCM_BATCH_UPDATE_HANDLE;
/*! @brief  Handle to iterator over client instructions. See also RCM_GetNextInstruction() */
typedef XULONG RCM_INSTRUCTION_ITERATOR;

/*! @brief  Additional information on a job supplied when comparing two jobs. */
typedef struct _RCM_JOB_COMPARE_INFO
{
	/*! Comparison type */
	RCM_JOB_COMPARE_TYPE			type;

	/*! Specific job information according to the comparison type. */
	RCM_JOB_COMPARE_SPECIFIC_INFO	specific_info;
} RCM_JOB_COMPARE_INFO;


/*! @brief  Description of a change reported for a job. There is correspondence between
the update type and specific_info, which is defined in the specific part */
typedef struct _RCM_JOB_UPDATE_INFO
{
	RCM_JOB_UPDATE_TYPE				type; /*!< @brief Job update type */

	/*! @brief  Specific information regarding the job update */
	RCM_JOB_UPDATE_SPECIFIC_INFO	specific_info;
} RCM_JOB_UPDATE_INFO;



/*! @brief  Description of a change reported for the system. There is correspondence between
the update type and specific_info, which is defined in the specific part */
typedef struct _RCM_SYSTEM_UPDATE_INFO
{
	RCM_SYSTEM_UPDATE_TYPE			type; /*!< @brief System update type */

	/*! @brief  Specific information regarding the system update */
	RCM_SYSTEM_UPDATE_SPECIFIC_INFO	specific_info;
} RCM_SYSTEM_UPDATE_INFO;



/*! @brief  Identifier of the physical resource */
	/* TBD: resource types, host_id and instance_id are used in the system in many places (HNR, XTT448).
	It should be discussed who controls these values, what is the relation between them etc. */
typedef struct _RCM_RESOURCE_IDENTIFIER
{
	/*! @brief  Defined as F_RCM_RESOURCE_TYPE and not RCM_RESOURCE_TYPE because it must
	include single resource type and not bit mask.
	\n\n\n Open: [Eitan] Why is the definition different than the comment? \n\n\n */
	RCM_RESOURCE_TYPE			resource_type;

	/*! @brief  Identification of the host on which the resource instance is located */
	RCM_HOST_ID					host_id;

	/*! @brief  Identity of the resource within the scope of the host */
	RCM_RESOURCE_INSTANCE_ID	instance_id;
} RCM_RESOURCE_IDENTIFIER;


/*! @brief  Possible resource use assignment states */
typedef enum _RCM_USE_ASSIGNMENT_STATE
{
	E_RCM_USE_ASSIGNMENT_STATE_UNDEF = 0,

	/*! @brief  The use is assigned to the job */
	E_RCM_USE_ASSIGNMENT_STATE_ASSIGNED,

	/*! @brief  The job is waiting for other job/s that were instructed to release
	its/their use assignment */
	E_RCM_USE_ASSIGNMENT_STATE_PENDING,

	/*! @brief  The job was instructed to release the use assignment */
	E_RCM_USE_ASSIGNMENT_STATE_RELEASING,

#ifdef RCM_INTERNAL /* these definitions are for internal use and should not concern the clients of this API */

	/* Used to denote that use is required but not currently allocated */
	E_INTERNAL_RESOURCE_USE_STATE_REQUIRED,

	/* Used to denote that use is no longer held by job */
	E_INTERNAL_RESOURCE_USE_STATE_NONE,

#endif /* RCM_INTERNAL */
	E_RCM_USE_ASSIGNMENT_STATE_LAST
} RCM_USE_ASSIGNMENT_STATE;

typedef enum _RCM_USE_STATE
{
   E_RCM_USE_STATE_UNDEF = 0x00,
   E_RCM_USE_STATE_ASSIGNED = 0x01,
   E_RCM_USE_STATE_PENDING = 0x02,
   E_RCM_USE_STATE_RELEASING = 0x04,
   E_RCM_USE_STATE_REQUIRED = 0x08,
   E_RCM_USE_STATE_NONE = 0x10
}RCM_USE_STATE;

/*! @brief  A specific use with its information. There is correspondence between use_type
and use_info which is defined in the specific part */
typedef struct _RCM_USE_INFO
{
	RCM_USE_TYPE					use_type; /*!< @brief Resource use type */

	/*! @brief  Specific information regarding the resource use */
	RCM_USE_SPECIFIC_INFO			use_info;
} RCM_USE_INFO;


/*! @brief  An resource use assignment, representing the use type and its state,
with relation to a specific job and resource identifier. See also
#RCM_RESOURCE_USES_ASSIGNMENT */
typedef struct _RCM_USE_ASSIGNMENT
{
	RCM_USE_INFO				resource_use; /*!< Assigned resource use */
	RCM_USE_ASSIGNMENT_STATE	state; /*!< Assignment state of resource use */
} RCM_USE_ASSIGNMENT;


/*! @brief  A resource with all uses that are assigned, pending or releasing.
This struct is relevant in the context of some job, and provides information
regarding its assignment state. */
typedef struct _RCM_RESOURCE_USES_ASSIGNMENT
{
	/*! @brief  Resource identifier */
	RCM_RESOURCE_IDENTIFIER			resource_identifier;
	/*! For each resource use, describes the use assignment. {SIZECONST(RCM_MAX_USES_IN_RESOURCE)} */
	RCM_USE_ASSIGNMENT				use_assignments[RCM_MAX_USES_IN_RESOURCE];
	/*! Number of uses in the use_assignments array*/
	int								num_uses;
} RCM_RESOURCE_USES_ASSIGNMENT;

/*! @brief  Collection of several #RCM_RESOURCE_USES_ASSIGNMENT. Always comes in conjunction
of a specific job. */
typedef struct _RCM_RESOURCE_USES_ASSIGNMENT_SET
{
	/*! The job's resource uses assignment. {SIZECONST(RCM_MAX_RESOURCES_IN_SET)} */
	RCM_RESOURCE_USES_ASSIGNMENT	resource_assignments[RCM_MAX_RESOURCES_IN_SET];
	/*! @brief  The actual size of resource_assignments */
	int								num_assignments;
} RCM_RESOURCE_USES_ASSIGNMENT_SET;


/*! @brief  Defines the result of an assignment request. A request will be considered
successful if the job can immediately begin performing what it needs to
do at this stage. It will be considered failed if it cannot, and pending if
it needs to wait for some other job to release its assignment (and will then
receive a 'retry' call). */
typedef enum _RCM_ASSIGNMENT_REQUEST_STATUS
{
	E_RCM_ASSIGNMENT_REQUEST_STATUS_UNDEF = 0,

	/*! @brief  Assignment request was successful */
	E_RCM_ASSIGNMENT_REQUEST_STATUS_SUCCESS,

	/*! @brief  Assignment request failed */
	E_RCM_ASSIGNMENT_REQUEST_STATUS_FAIL,

	/*! @brief  Assignment request is pending the release of resources by another job.
	A retry notification for the requesting job is expected. */
	E_RCM_ASSIGNMENT_REQUEST_STATUS_PENDING,

	/* this value is returned when assign is called for a job that releasing
	resources */
	E_RCM_ASSIGNMENT_REQUEST_STATUS_RELEASING_JOB,

	/* this value is returned when trying to assign a job without requirement */
	E_RCM_ASSIGNMENT_REQUEST_STATUS_NO_REQUIREMENT,

	E_RCM_ASSIGNMENT_REQUEST_STATUS_LAST

} RCM_ASSIGNMENT_REQUEST_STATUS;


/*! @brief  Information regarding why the job failed. A job is considered as failed if
it could not perform its task successfully. Examples are failing to assign
resources, being instructed to release resources, cancelling the task (removing
a recording from the catalog) etc. */
typedef struct _RCM_JOB_FAIL_REASON_INFO
{
	/*! @brief  Reason for job failure. */
	RCM_JOB_FAIL_REASON		reason;

	/*! Jobs that may be considered as responsible for the failure.
	Array is filled according to the returned #RCM_JOB_FAIL_REASON, see there
	for more details. {SIZECONST(RCM_MAX_ASSIGNMENT_REQUEST_DENIED_INFO_JOBS)} */
	XRCM_JOB_HANDLE			job[RCM_MAX_ASSIGNMENT_REQUEST_DENIED_INFO_JOBS];

	/*! @brief  Actual number of jobs returned in the job array */
	int						num_jobs;
} RCM_JOB_FAIL_REASON_INFO;


/*! @brief  Describes an instruction from the RCM a job's client. */
typedef struct _RCM_CLIENT_INSTRUCTION
{
	/*! @brief  Job on which to perform the instruction */
	XRCM_JOB_HANDLE						job;

	/*! @brief  The instruction to perform (see definition in project specific part) */
	RCM_CLIENT_INSTRUCTION_TYPE			instruction;

	/*! @brief  Resources with uses, that that the user should release.
	Note that the #RCM_USE_ASSIGNMENT_STATE of each of the uses is irrelevant
	in this context and should be ignored. */
	RCM_RESOURCE_USES_ASSIGNMENT_SET	resources_to_release;

	/*! @brief  Information regarding the reason for the instructions */
	RCM_JOB_FAIL_REASON_INFO			info;
} RCM_CLIENT_INSTRUCTION;

/*****************************************************************************
******************************************************************************
**  RESTRICTION: API FUNCTIONS MUST NOT BE CALLED FROM WITHIN CALLBACKS   ****
******************************************************************************
******************************************************************************/

/**
  @brief Notifies the client of a job that it has instructions to handle.
  The client is expected to get all the instructions using RCM_GetNextInstruction(),
  then release the handle using RCM_ReleaseInstructionIterator(). {ASYNC}

  @note API functions must not be called from within callbacks.

  @param[in] instruction_iterator  Handle to the iterator on the request.

  @return void
*/
typedef void (*RCM_CLIENT_PERFORM_INSTRUCTIONS)(
					_in_		RCM_INSTRUCTION_ITERATOR		instruction_iterator);


/**
  @brief Notify the client of a job that the state of his outstanding
  request has changed and it's likely to be granted. {ASYNC}

  @note API functions must not be called from within callbacks.

  @param[in] job  Job for which to retry assignment request.

  @return void
*/
typedef void (*RCM_CLIENT_RETRY_ASSIGNMENT_REQUEST)(
					_in_		XRCM_JOB_HANDLE		job);


typedef void (*RCM_CLIENT_SET_FAIL_REASON)( 
					_in_		XPROGRAM_ID 	prog_id,
					_in_		RCM_JOB_FAIL_REASON_INFO  failure_info);



/*! @brief  RCM job client. Currently, all functions are mandatory. \n
For future compatibility - if more notifications are added, the code will
check null pointers and avoid calling the functions. */
typedef struct _RCM_CLIENT
{
	/*! @brief  Registered callback for retrying a job's assignment */
	RCM_CLIENT_RETRY_ASSIGNMENT_REQUEST		retry_assignment;
	/*! @brief  Registered callback for performing instructions */
	RCM_CLIENT_PERFORM_INSTRUCTIONS			perform_instructions;
	/*! Client's name. {SIZENULL SIZECONST(33)} */
	char name[RCM_MAX_CLIENT_NAME + 1];
} RCM_CLIENT;

/*! @brief  RCM job client. Currently, all functions are mandatory. \n
For future compatibility - if more notifications are added, the code will
check null pointers and avoid calling the functions. */
typedef struct _RCM_CLIENT_EX
{
	/*! @brief  Registered callback for retrying a job's assignment */
	RCM_CLIENT_RETRY_ASSIGNMENT_REQUEST		retry_assignment;
	/*! @brief  Registered callback for performing instructions */
	RCM_CLIENT_PERFORM_INSTRUCTIONS			perform_instructions;
	/*! @brief  Registered callback for setting fail reason */
	RCM_CLIENT_SET_FAIL_REASON 				set_fail_reason;
	/*! Client's name. {SIZENULL SIZECONST(33)} */
	char name[RCM_MAX_CLIENT_NAME + 1];
	
} RCM_CLIENT_EX;


/*! @brief  Information on a job. specific_info is a union. The specific type is
determined by the job_type, and there must be correspondence between the two,
as defined above in the project dependent part */
typedef struct _RCM_JOB_INFO
{
	/*! @brief  Job assignment */
	RCM_RESOURCE_USES_ASSIGNMENT_SET	assignment;
	/*! @brief  Job type */
	RCM_JOB_TYPE						job_type;
	/*! @brief  Specific job parameters according to its type */
	SPECIFIC_JOB_PARAMS_INFO			specific_info;
} RCM_JOB_INFO;

/*! @brief  Description of the update on a resource. The specific_info is a union
and it must match the event type */
typedef struct _RCM_RESOURCE_UPDATE_INFO
{
	/*! @brief  Resource identifier */
	RCM_RESOURCE_IDENTIFIER				resource_identifier;
	/*! @brief  Resource update event - describes what happened */
	RCM_RESOURCE_UPDATE_EVENT			event;
	/*! @brief  Additional information according to the event */
	RCM_RESOURCE_UPDATE_SPECIFIC_INFO	specific_info;
} RCM_RESOURCE_UPDATE_INFO;


/*! @brief  Information used for creating a job */
typedef struct _JOB_PARAMS
{
	RCM_JOB_TYPE			type; /*!< @brief Job type */
	JOB_SPECIFIC_PARAMS		specific; /*!< @brief Specific information according to job's type */
} JOB_PARAMS;


/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/


/**
  @brief Initialize the system.
  @pre Called prior to PSC initialization.
  @note The function does not lock RCM from being re-entrant.
  @return
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.
*/
PUBFUNC XSTATUS RCM_Init(void);



/**
  @brief Performs shutdown of the system.
  @return
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.
*/
PUBFUNC XSTATUS RCM_Term(void);



/**
  @brief Start RCM configuration.
  @pre Called only after PSC and catalog are running.
  @return
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.
*/
PUBFUNC XSTATUS RCM_Run(void);



/**
  @brief Start specific mode in RCM.

  @param[in] mode The required mode to start.
  @param[in] action The required action.
  @param[in] cb callback function to call at completetion, in case this EnterMode function is asynchronous.
  @param[in] tag Should be sent as a parameter to the above cb. For the caller-use. 

  @return
      - XSTATUS_OK              Upon successful completion.
      - Other XSTATUS value if an error occurred.
*/
PUBFUNC XSTATUS RCM_EnterMode(
	_in_ XSYSTEM_MODE_BITMASK		mode,
	_in_ XSYSTEM_MODE_ACTION 		action,
	_in_ XINIT_CHANGE_MODE_CALLBACK cb, 
	_in_ XULONG						tag);


/**
  @brief Stop activity on a specific device

  @param[in] hDevice	The stopped device
  @param[in] reason		The reason for stopping the device
  @param[in] cb			A callback function to call at completetion, in case this StopDeviceActivity function is asynchronous.
  @param[in] tag		Should be sent as a parameter to the above cb. For the caller-use.

  @return  XSTATUS_OK  Upon successful completion.
  @return  Other XSTATUS value if an error occurred.
*/
PUBFUNC XSTATUS RCM_StopDeviceActivity(
	_in_	XDEVMAN_LOGICAL_DEVICE_HANDLE	hDevice,
	_in_	XSTOP_DEVICE_REASON				reason,
	_in_	XINIT_STOP_DEVICE_CALLBACK		cb_func,
	_in_	XULONG							compTag);



/**
  @brief Register a client with the RCM

  @param[in] p_client The client to register. Client's name must be unique.
  @param[out] p_handle Handle to the client.

  @return
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred. \n

  An error may occur if the maximum number of clients have already registered.
  In addition if another client has already registered with given client name
  it is considered an error. In case of an error, the returned handle will be
  illegal.
*/
PUBFUNC XSTATUS RCM_AddClient(
	_in_	RCM_CLIENT			*p_client,
	_out_	RCM_CLIENT_HANDLE	*p_handle);


/**
  @brief Register a client with the RCM

  @param[in] p_client The client to register. Client's name must be unique.
  @param[out] p_handle Handle to the client.

  @return
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred. \n

  An error may occur if the maximum number of clients have already registered.
  In addition if another client has already registered with given client name
  it is considered an error. In case of an error, the returned handle will be
  illegal.
*/
PUBFUNC XSTATUS RCM_AddClient_Ex(
	_in_    RCM_CLIENT_EX		*p_client,
					_out_		RCM_CLIENT_HANDLE	*p_handle);
/**
  @brief Returns the next instruction for given instruction iterator.
  @pre instruction_iterator was previously issued by RCM by calling
  #RCM_CLIENT_PERFORM_INSTRUCTIONS.

  @param[in] instruction_iterator	Iterator over the instructions
  @param[out] p_instruction 		Returned instruction
  @param[out] p_is_valid			XTRUE if an instruction was returned,
								XFALSE if there are no more instructions.
  @return
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.
*/
PUBFUNC XSTATUS RCM_GetNextInstruction (
			_in_		RCM_INSTRUCTION_ITERATOR	instruction_iterator,
			_out_		RCM_CLIENT_INSTRUCTION		*p_instruction,
			_out_		XBOOL						*p_is_valid);



/**
  @brief Release a previously acquired instruction_iterator.

  @param[in] instruction_iterator The instruction iterator to release.

  @return
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.
*/
PUBFUNC XSTATUS RCM_ReleaseInstructionIterator (
			_in_		RCM_INSTRUCTION_ITERATOR		instruction_iterator);


/** @brief Creates a parameter bag to be used by the caller for setting parameters
for creating a job.

@param[out] p_param_bag Handle to the newly created parameter bag
@retval #XSTATUS_OK             Upon successful completion.
@retval XRCM_ERR_CANT_ALLOCATE value if an error occurred.


A parameter bag is an opaque handle that allows its recipient to associate values
to a set of predefined properties related to that parameter bag type.
Later on, the parameter bag can be passed to a function, and the function can check the
parameters set by the caller.

The advantage of using this method rather than passing the parameters through direct parameters,
is that it allows for adding parameters in the future and still keep backwards compatibility by
using default values to parameters that did not exist in previous versions.

This specific parameter bag is passed into the RCM_CreateJobWithParams() function

The caller of this function must release the parameter bag when it is no more required.

*/
PUBFUNC XSTATUS RCM_CreateJobParams(
					_out_	RCM_JOB_PARAMS_HANDLE		*p_param_bag);


/** @brief Releases a previously created parameter bag

@param[in] param_bag Handle of parameter bag to be released
@retval #XSTATUS_OK             Upon successful completion.
@retval INVALID_PARAMETER value if an error occurred.

@see RCM_CreateJobParams()
*/
PUBFUNC XSTATUS RCM_ReleaseJobParams(
					_in_	RCM_JOB_PARAMS_HANDLE			param_bag);

PUBFUNC XSTATUS RCM_SetJobCreationParam(
                    _in_ RCM_JOB_PARAMS_HANDLE           param_bag,
                    _in_ RCM_JOB_CREATION_PARAM_TYPE     param_type,
                    _in_ XDATA                           *param_value);
PUBFUNC XSTATUS RCM_GetJobCreationParam(
                    _in_ RCM_JOB_PARAMS_HANDLE           param_bag,
                    _in_ RCM_JOB_CREATION_PARAM_TYPE     param_type,
                    _out_ XDATA                          *param_value);
/** @brief Sets the job type parameter of the parameter bag to the
job type passed as argument.

@param[in] param_bag Handle of parameter bag to be set
@param[in] job_type Job type to be set
@retval #XSTATUS_OK             Upon successful completion.
@retval Other XSTATUS value if an error occurred.
*/
PUBFUNC XSTATUS RCM_SetJobType(
					_in_	RCM_JOB_PARAMS_HANDLE	param_bag,
					_in_	RCM_JOB_TYPE			job_type);


/** @brief Sets the job source locator parameter of the parameter bag to the
source locator passed as argument.
Relevant only for E_RCM_JOB_TYPE_LIVE and E_RCM_JOB_TYPE_DATA_ACQUISITION jobs.

@param[in] param_bag Handle of parameter bag to be set
@param[in] p_source Source locator to be set
@retval #XSTATUS_OK             Upon successful completion.
@retval Other XSTATUS value if an error occurred.
*/
PUBFUNC XSTATUS RCM_SetJobSourceLocator(
					_in_	RCM_JOB_PARAMS_HANDLE	param_bag,
					_in_	XLOCATOR				*p_source);

/** @brief Sets the job destination locator parameter of the parameter bag to the
destination locator passed as argument. The Locator is copied inside this function.
Relevant only for E_RCM_JOB_TYPE_LIVE and E_RCM_JOB_TYPE_DATA_ACQUISITION jobs.

@param[in] param_bag Handle of parameter bag to be set
@param[in] p_dest Destination locator to be set
@return #XSTATUS_OK             Upon successful completion.
@return Other XSTATUS value if an error occurred.
*/
PUBFUNC XSTATUS RCM_SetJobDestLocator(
					_in_	RCM_JOB_PARAMS_HANDLE	param_bag,
					_in_	XLOCATOR				*p_dest);

/** @brief Sets the job strategy parameter of the parameter bag to the
strategy passed as argument.
Relevant only for E_RCM_JOB_TYPE_LIVE jobs.

@param[in] param_bag Handle of parameter bag to be set
@param[in] strategy Strategy to be set
@retval #XSTATUS_OK             Upon successful completion.
@retval Other XSTATUS value if an error occurred.
*/
PUBFUNC XSTATUS RCM_SetJobStrategy(
					_in_	RCM_JOB_PARAMS_HANDLE	param_bag,
					_in_	XULONG					strategy);


/** @brief Sets the job "priority before" parameter of the parameter bag to the
"priority before" passed as argument.
Relevant only for E_RCM_JOB_TYPE_LIVE jobs.

@param[in] param_bag Handle of parameter bag to be set
@param[in] priority_before Priority before to be set
@retval #XSTATUS_OK             Upon successful completion.
@retval Other XSTATUS value if an error occurred.
*/
PUBFUNC XSTATUS RCM_SetJobPriorityBefore(
					_in_	RCM_JOB_PARAMS_HANDLE	param_bag,
					_in_	E_JOB_PRIORITY			pre_request_priority);

/** @brief Sets the job "priority after" parameter of the parameter bag to the
"priority after" passed as argument.
Relevant only for E_RCM_JOB_TYPE_LIVE jobs.

@param[in] param_bag Handle of parameter bag to be set
@param[in] priority_after Priority after to be set
@retval #XSTATUS_OK             Upon successful completion.
@retval Other XSTATUS value if an error occurred.
*/
PUBFUNC XSTATUS RCM_SetJobPriorityAfter(
					_in_	RCM_JOB_PARAMS_HANDLE	param_bag,
					_in_	E_JOB_PRIORITY			post_request_priority);

/** @brief Sets the host id of the specific tuner which will be set in RCM_SetJobSpecificTuner
Relevant only for E_RCM_JOB_TYPE_LIVE jobs.
Relevant only if strategy included F_XPVR_LIVE_STRATEGY_USE_TUNER.

@param[in] param_bag Handle of parameter bag to be set
@param[in] host_id The host id
@retval #XSTATUS_OK             Upon successful completion.
@retval Other XSTATUS value if an error occurred.
*/
PUBFUNC XSTATUS RCM_SetHostId(
					_in_	RCM_JOB_PARAMS_HANDLE		param_bag,
					_in_	RCM_HOST_ID					host_id);


/** @brief Sets the job specific tuner physical id parameter of the parameter bag to the
specific tuner physical id passed as argument.
Relevant only for E_RCM_JOB_TYPE_LIVE jobs.
Relevant only if strategy included F_XPVR_LIVE_STRATEGY_USE_TUNER (TBD: check real name).

@param[in] param_bag Handle of parameter bag to be set
@param[in] specific_tuner_physical_id The specific tuner physical id to be set
@retval #XSTATUS_OK             Upon successful completion.
@retval Other XSTATUS value if an error occurred.
*/
PUBFUNC XSTATUS RCM_SetJobSpecificTuner(
					_in_	RCM_JOB_PARAMS_HANDLE		param_bag,
					_in_	RCM_RESOURCE_INSTANCE_ID	specific_tuner_physical_id);

/** @brief Sets the job prog_handle parameter of the parameter bag to the
prog_handle passed as argument.
Relevant only for E_RCM_JOB_TYPE_CDL jobs.

@param[in] param_bag Handle of parameter bag to be set
@param[in] prog_handle Prog handle to be set
@retval #XSTATUS_OK             Upon successful completion.
@retval Other XSTATUS value if an error occurred.
*/
PUBFUNC XSTATUS RCM_SetJobProgHandle(
					_in_	RCM_JOB_PARAMS_HANDLE		param_bag,
					_in_	XPROGHANDLE					prog_handle);

/** @brief Sets the job prog id parameter of the parameter bag to the
prog id passed as argument.
Relevant only for E_RCM_JOB_TYPE_CDL and E_RCM_JOB_TYPE_RECORDING jobs.

@param[in] param_bag Handle of parameter bag to be set
@param[in] prog_id Prog id to be set
@retval #XSTATUS_OK             Upon successful completion.
@retval Other XSTATUS value if an error occurred.
*/
PUBFUNC XSTATUS RCM_SetJobProgId(
					_in_	RCM_JOB_PARAMS_HANDLE		param_bag,
					_in_	XPROGRAM_ID					prog_id);

/** @brief Sets the rb handle id parameter of the parameter bag to the
rb handle passed as argument.
Relevant only for E_RCM_JOB_TYPE_REVIEW_BUFFER jobs.

@param[in] param_bag Handle of parameter bag to be set
@param[in] rb_handle Rb handle to be set
@retval #XSTATUS_OK             Upon successful completion.
@retval Other XSTATUS value if an error occurred.
*/
PUBFUNC XSTATUS RCM_SetJobRbHandle(
					_in_	RCM_JOB_PARAMS_HANDLE		param_bag,
					_in_	XPVR_RB_HANDLE				rb_handle);

/** @brief Sets the client handle. Relevant for all job types.

@param[in] param_bag Handle of parameter bag to be set
@param[in] rb_handle Ckient handle to be set
@retval #XSTATUS_OK             Upon successful completion.
@retval Other XSTATUS value if an error occurred.
*/
PUBFUNC XSTATUS RCM_SetJobClientHandle(
					_in_	RCM_JOB_PARAMS_HANDLE		param_bag,
					_in_	RCM_CLIENT_HANDLE			client_handle);

/**
  @brief Create and register a job in the RCM.

@param[in] param_bag  Handle of parameter bag
@param[in] client_handle  Handle to a previously created client, to be called
and notified with regard to the job
@param[out] p_handle  Handle to the created job. handles are not reusable.
@retval XSTATUS_OK   Upon successful completion.
@retval XRCM_ERR_CANT_ALLOCATE  value if job cannot be created because of lack of memory.
		X_ERROR for other probolems.
*/
PUBFUNC XSTATUS RCM_CreateJobWithParams(
					_in_		RCM_JOB_PARAMS_HANDLE	param_bag,
					_out_		XRCM_JOB_HANDLE			*p_handle);
/**
  @brief Create and register a job in the RCM.

      @param[in] p_params  Data used for creating the job. Data is specific to job type.
	  @param[in] client_handle  Handle to a previously created client, to be called
	  and notified with regard to the job
      @param[out] p_handle  Handle to the created job. handles are not reusable.
  @return
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred, e.g. job cannot be created
	  because of lack of memory
*/
PUBFUNC XSTATUS RCM_CreateJob(
					_in_		JOB_PARAMS			*p_params,
					_in_		RCM_CLIENT_HANDLE	client_handle,
					_out_		XRCM_JOB_HANDLE		*p_handle);



/**
  @brief Destroys the job and remove it from the RCM.

  @pre Before destroying a job, its resources must be released.
  @pre The job to destroy must be registered in the RCM.
  @post After calling this function, the job handle becomes invalid.

  @param[in] job  The job to destroy
  @return
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred, e.g. job cannot be created
	  because of lack of memory
*/
PUBFUNC XSTATUS RCM_DestroyJob(
					_in_		XRCM_JOB_HANDLE			job);



/**
  @brief Get information regarding a specific job.

  @param[in] job  Job which is queried.
  @param[out] p_info The returned information

  @return
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred, e.g. invalid job handle.
*/
PUBFUNC XSTATUS RCM_GetJobInfo(
					_in_		XRCM_JOB_HANDLE					job,
					_out_		RCM_JOB_INFO					*p_info);

/**
  @brief Get the job type.
  
  @param[in] param_bag  parameter bag to fetch the type from.
  @param[out] p_job_type The job type.

  @return
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred, e.g. invalid job handle.
*/
PUBFUNC XSTATUS RCM_GetJobType(
					_in_	RCM_JOB_PARAMS_HANDLE	param_bag,
					_out_	RCM_JOB_TYPE			*p_job_type);

PUBFUNC XSTATUS RCM_SetFrontEndType(
					_in_	RCM_JOB_PARAMS_HANDLE	param_bag,
					_in_	XFRONTEND_TYPE			frontend_type);


PUBFUNC XSTATUS RCM_GetFrontEndType(
					_in_	RCM_JOB_PARAMS_HANDLE	param_bag,
					_out_	XFRONTEND_TYPE			*p_frontend_type);

/** @brief Sets the live play type. Relevant for only live jobs.

@param[in] param_bag Handle of parameter bag to be set
@param[in] live_play_type to be set
@retval #XSTATUS_OK             Upon successful completion.
@retval Other XSTATUS value if an error occurred.
*/
PUBFUNC XSTATUS RCM_SetLivePlayType(_in_    RCM_JOB_PARAMS_HANDLE    param_bag,
                                    _in_    E_RCM_LIVE_PLAY_TYPE      live_play_type);

/**
  @brief Get the job live play type.
  
  @param[in] param_bag  parameter bag to fetch the live_play_type from.
  @param[out] p_live_play_type The job strategy.

  @return
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.
*/


PUBFUNC XSTATUS RCM_GetLivePlayType(
					_in_	RCM_JOB_PARAMS_HANDLE	param_bag,
					_out_	E_RCM_LIVE_PLAY_TYPE	*p_live_play_type);

/**
  @brief Get the job strategy.
  
  @param[in] param_bag  parameter bag to fetch the strategy from.
  @param[out] p_job_type The job strategy.

  @return
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred, e.g. invalid job handle.
*/
PUBFUNC XSTATUS RCM_GetJobStrategy(
					_in_	RCM_JOB_PARAMS_HANDLE	param_bag,
					_out_	XULONG					*p_strategy);

/**
  @brief Get the job strategy.
  
  @param[in] param_bag  parameter bag to fetch the host id from.
  @param[out] p_job_type The job host id.

  @return
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred, e.g. invalid job handle.
*/
PUBFUNC XSTATUS RCM_GetHostId(
					_in_	RCM_JOB_PARAMS_HANDLE	param_bag,
					_out_	RCM_HOST_ID				*p_host_id);

/**
  @brief Get the job specific tuner.
  
  @param[in] param_bag  parameter bag to fetch the specific tuner from.
  @param[out] p_job_type The job specific tuner.

  @return
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred, e.g. invalid job handle.
*/
PUBFUNC XSTATUS RCM_GetJobSpecificTuner(
					_in_	RCM_JOB_PARAMS_HANDLE		param_bag,
					_out_	RCM_RESOURCE_INSTANCE_ID	*p_spec_tuner_id);

/**
  @brief Get the job prog handle.
  
  @param[in] param_bag  parameter bag to fetch the prog handle from.
  @param[out] p_job_type The job prog handle.

  @return
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred, e.g. invalid job handle.
*/
PUBFUNC XSTATUS RCM_GetJobProgHandle(
					_in_	RCM_JOB_PARAMS_HANDLE		param_bag,
					_out_	XPROGHANDLE					*p_prog_handle);

/**
  @brief Get the job prog id.
  
  @param[in] param_bag  parameter bag to fetch the prog id from.
  @param[out] p_job_type The job prog id.

  @return
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred, e.g. invalid job handle.
*/
PUBFUNC XSTATUS RCM_GetJobProgId(
					_in_	RCM_JOB_PARAMS_HANDLE		param_bag,
					_out_	XPROGRAM_ID					*p_prog_id);
/**
  @brief Get the job prog id.
  
  @param[in] param_bag  parameter bag to fetch the prog id from.
  @param[out] p_job_type The job prog id.

  @return
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred, e.g. invalid job handle.
*/

PUBFUNC XSTATUS RCM_GetJobDbHandle(
					_in_	RCM_JOB_PARAMS_HANDLE		param_bag,
					_out_	XCATHANDLE	*p_db_handle);

/**
  @brief Get the job RB handle.
  
  @param[in] param_bag  parameter bag to fetch the RB handle from.
  @param[out] p_job_type The job RB handle.

  @return
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred, e.g. invalid job handle.
*/
PUBFUNC XSTATUS RCM_GetJobRbHandle(
					_in_	RCM_JOB_PARAMS_HANDLE		param_bag,
					_out_	XPVR_RB_HANDLE				*p_rb_handle);

/**
  @brief Get the job client handle.
  
  @param[in] param_bag  parameter bag to fetch the client handle from.
  @param[out] p_job_type The job client handle.

  @return
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred, e.g. invalid job handle.
*/
PUBFUNC XSTATUS RCM_GetJobClientHandle(
					_in_	RCM_JOB_PARAMS_HANDLE		param_bag,
					_out_	RCM_CLIENT_HANDLE			*p_client_handle);

/**
  @brief Get the job priority before it get a tuner.
  
  @param[in] param_bag  parameter bag to fetch the priority of the job before it has a tuner.
  @param[out] p_job_type The job 'priority before'.

  @return
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred, e.g. invalid job handle.
*/
PUBFUNC XSTATUS RCM_GetJobPriorityBefore(
					_in_	RCM_JOB_PARAMS_HANDLE	param_bag,
					_out_	E_JOB_PRIORITY			*p_pre_request_priority);


/**
  @brief Get the job priority after it got a tuner.
  
  @param[in] param_bag  parameter bag to fetch the priority of the job after it has a tuner.
  @param[out] p_job_type The job 'priority after'.

  @return
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred, e.g. invalid job handle.
*/
PUBFUNC XSTATUS RCM_GetJobPriorityAfter(
					_in_	RCM_JOB_PARAMS_HANDLE	param_bag,
					_out_	E_JOB_PRIORITY			*p_post_request_priority);

/**
  @brief Get the job destination locator
  
  @param[in] param_bag  parameter bag to fetch the destination locator from.
  @param[out] p_job_type The job destination locator.

  @return
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred, e.g. invalid job handle.
*/
PUBFUNC XSTATUS RCM_GetJobDestLocator(
					_in_	RCM_JOB_PARAMS_HANDLE	param_bag,
					_out_	XLOCATOR				**p_dest);

/**
  @brief Get the job source locator
  
  @param[in] param_bag  parameter bag to fetch the source locator from.
  @param[out] p_job_type The job source locator.

  @return
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred, e.g. invalid job handle.
*/
PUBFUNC XSTATUS RCM_GetJobSourceLocator(
					_in_	RCM_JOB_PARAMS_HANDLE	param_bag,
					_out_	XLOCATOR				**p_source);
/**
  @brief Get information for a specific event by program id.

  @param[in] prog_id  The required progeram id.
  @param[out] p_info The returned information

  @return
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred, e.g. invalid job handle.
*/
PUBFUNC XSTATUS RCM_GetJobInfoByProgId(
					_in_		XPROGRAM_ID						prog_id,
					_out_		RCM_JOB_INFO					*p_info);


/**
  @brief Request the assignment of resources for immediate use by the
  job. When this call results from a state change, this function will be called
  \b after RCM has been updated about the change. \n
  Jobs for which this function hasn't been called will have an empty requirement,
  so there will not be 'retry' or other calls resulting from the update call \n

  @param[in] job  Job that needs resources
  @param[out] p_assignment  Resource uses required by the job that are assigned to
	  it or that are pending for it. Currently releasing resource uses are also
	  returned.
  @param[out] p_result  Result of the request
  @param[out] p_info  Information returned when resource assignment request is denied.
  The information is available only when p_result is #E_RCM_ASSIGNMENT_REQUEST_STATUS_FAIL.

  @return
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.
*/
PUBFUNC XSTATUS RCM_AssignJobResources(
			_in_	XRCM_JOB_HANDLE						job,
			_out_	RCM_RESOURCE_USES_ASSIGNMENT_SET	*p_assignment,
			_out_	RCM_ASSIGNMENT_REQUEST_STATUS		*p_result,
			_out_	RCM_JOB_FAIL_REASON_INFO			*p_info);



/**
  @brief Release resource uses that were assigned to a job.
  The release may come either as result of a conflict and an instruction from
  the RCM, or because of reasons extrinsic to the RCM. \n
  The RCM is not aware of which case it is (although a conflict may exist that
  requested this release, there is no guarantee that the release is indeed the
  result of the instruction to release). Therefore, the RCM may not use this
  information to determine what would now happen with the request. In order to
  evaluate the new request state, it must check job state explicitly.
  E.g., a recording that was stopped in SGT due to a conflict, may resume later.
  In this case the state of the recording state machine will indicate that it is
  still running. On the other hand, if the user chose to stop a recording in SGT,
  it will not be resumed automatically by the RCM. The RCM will know this
  from the state of the recording state machine.

  @param[in] job  Job which has released its resources.
  @param[in] p_resource_uses  List of resource uses that have been freed.
	  	The #RCM_USE_ASSIGNMENT_STATE of each of the uses is irrelevant in this
		context and is ignored by the RCM.

  @return
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.
*/
PUBFUNC XSTATUS	RCM_ResourcesReleased(
	_in_	XRCM_JOB_HANDLE						job,
	_in_	RCM_RESOURCE_USES_ASSIGNMENT_SET	*p_resource_uses);



/**
  @brief Notifies RCM that the client of a job is about to release the
  resource uses specified in p_resource_uses (same format as in
  RCM_ResourcesReleased()). \n
  This allows RCM to treat this job as if an instruction to release these
  resources was sent to it. Implication is that it may assign these resources
  (in pending state) to other jobs. When and for which job types it is
  mandatory to call this function is defined per project.

  @param[in] job The job for which resources are about to be released.
  @param[in] p_resource_uses  List of resource uses that about to be freed.
	  	The #RCM_USE_ASSIGNMENT_STATE of each of the uses is irrelevant in this
		context and is ignored by the RCM.

  @return
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.
*/
PUBFUNC XSTATUS	RCM_BeginReleasing(
	_in_	XRCM_JOB_HANDLE						job,
	_in_	RCM_RESOURCE_USES_ASSIGNMENT_SET	*p_resource_uses);



/**
  @brief Begins a series of job updates. The RCM will not perform any
  operation resulting from an update before the series ends and
  RCM_EndBatchUpdate() is called with the returned handle.

  @param[out] p_handle  Handle to the new update session.

  @return
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.
*/
PUBFUNC XSTATUS	RCM_BeginBatchUpdate(
					_out_		RCM_BATCH_UPDATE_HANDLE		*p_handle);



/**
  @brief Ends a series of job updates. The RCM can now perform any
  operation resulting from the updates.

  @param[in] handle  Handle to the update session which ended.

  @return
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.
*/
PUBFUNC XSTATUS	RCM_EndBatchUpdate(
					_in_		RCM_BATCH_UPDATE_HANDLE		handle);



/**
  @brief Notify RCM that the status of the job has changed. This call
  must be made within a batch update session, i.e. between RCM_BeginBatchUpdate()
  and RCM_EndBatchUpdate().

  @param[in] handle  Handle to the batch of job updates.
  @param[in] job  The job that was updated.
  @param[in] p_info  See definition of #RCM_JOB_UPDATE_INFO.

  @return
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.
*/
PUBFUNC XSTATUS	RCM_UpdateJob(
					_in_		RCM_BATCH_UPDATE_HANDLE		handle,
					_in_		XRCM_JOB_HANDLE				job,
					_in_		RCM_JOB_UPDATE_INFO			*p_info);



/**
	@brief Notify RCM that a property of the given prog_id has been
	changed. This call must be made within a batch update session, i.e.
	between RCM_BeginBatchUpdate() and RCM_EndBatchUpdate().

	@param[in] handle  Handle to the batch of job updates.
	@param[in] prog_id  The prog_id that was updated.
	@param[in] p_info  See definition of #RCM_JOB_UPDATE_INFO.

	@return
	- XSTATUS_OK             Upon successful completion.
	- Other XSTATUS value if an error occurred.
*/
PUBFUNC XSTATUS	RCM_UpdateJobByProgID(
	_in_		RCM_BATCH_UPDATE_HANDLE		handle,
	_in_		XPROGRAM_ID					prog_id,
	_in_		RCM_JOB_UPDATE_INFO			*p_info);



/**
  @brief Update the RCM about a special condition regarding one of
  the system's resources, e.g. resource added/removed/near threshold.

  @param[in] p_info  Information regarding the updated resource.

  @return
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.
*/
PUBFUNC XSTATUS RCM_UpdateResource(
					_in_		RCM_RESOURCE_UPDATE_INFO	*p_info);



/**
  @brief Notify the RCM when the specified live job is running.
  Relevant only for E_RCM_JOB_TYPE_LIVE jobs.

  @param[in] job  The job that is connected

  @retval XSTATUS_OK             Upon successful completion.
  @retval Other XSTATUS value if an error occurred.
*/
PUBFUNC XSTATUS RCM_NotifyLiveRunning(
					_in_		XRCM_JOB_HANDLE		job);


/**
  @brief Update the RCM of a change in the system state that is not
  related to a specific job.

  @param[in] p_info  Information regarding the system update.

  @return
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.
*/
PUBFUNC XSTATUS	RCM_UpdateSystem(
					_in_		RCM_SYSTEM_UPDATE_INFO	*p_info);

/**
  @brief After resources were assigned to a job, this function allows
  its client to query the XCONNID that is mapped to the resources it received.
  @note It is assumed that a job can have at most one XCONNID combined by the
  resources assigned to it.

  @param[in] job  Job for which query is performed.
  @param[out] p_conid  The XCONNID that can be used by the job

  @return
		- XSTATUS_OK  Valid XCONNID returned
		- Other XSTATUS value if error occured. Possible errors might be that
		a valid XCONNID can't be figured out either because resources are
		not assigned to this job or the type of job and resources is such
		that a valid XCONNID cannot be figured out.
*/
PUBFUNC XSTATUS RCM_JobGetConId(
					_in_		XRCM_JOB_HANDLE		job,
					_out_		XCONNID				*p_conid);

/**
@brief After resources were assigned to a job, if one of the resources is a disk resource, this function allows
its client to query the XQUOTA_PART_HANDLE that is mapped to the disk-resource it received.

@param[in] diskInstanceId  The disk's instance-id for which query is performed.
@param[out] p_xquotaPartId  The XQUOTA_PART_HANDLE that is associated with the assigned disk instance.

@return
- XSTATUS_OK  Valid XQUOTA_PART_HANDLE returned
- Other XSTATUS value if error occurred.
*/
PUBFUNC XSTATUS RCM_GetDiskQuotaPartId(
								_in_		RCM_RESOURCE_INSTANCE_ID		diskInstanceId,
								_out_		XQUOTA_PART_HANDLE				*p_xquotaPartId);


/**
  @brief Compare jobs by their project-specific priorities.

  @param[in] compare_type  Type of comparison that is required, e.g. compare two
	  recordings that are in the specified record states.
  @param[in] job1  First job to compare.
  @param[in] p_info1  Information related to job1 that is needed for the comparison.
	  Depends on the comparison type.
  @param[in] job2  Second job to compare.
  @param[in] p_info2  Information related to job2 that is needed for the comparison.
	  Depends on the comparison type.
  @param[out] p_result  A negative integer if job1 is of \b lower priority than
	  job2, a positive integer if job1 is of \b higher priority than job2,
	  otherwise returns 0.

  @return
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.
*/
PUBFUNC XSTATUS	RCM_CompareJobs(
					_in_	RCM_JOB_COMPARE_TYPE	compare_type,
					_in_	XRCM_JOB_HANDLE			job1,
					_in_	RCM_JOB_COMPARE_INFO	*p_info1,
					_in_	XRCM_JOB_HANDLE			job2,
					_in_	RCM_JOB_COMPARE_INFO	*p_info2,
					_out_	int						*p_result);



/**
 @brief Transfers the ownership of the job to the given client.
  Once an event is imported to disk (downloading is comlpeted)
  Its ownership must be transferred to a new client which is responsible
  of the stored events on the disk. Currently PSC is also responsible for the sorted events.
  The type of the stored job is RECORDING.

  @pre condition: Transfferd job must assign only fixed disk (or reservation)
  @post condition: The internal record status (E_XCATALOG_PROP_INTERNAL_RECORD_STATUS)
	of the new job must be updated to RECORDED.


  @param[in] orig_job_handle  The handle of the job that should be transferred.
  @param[in] client_handle       The new client of the job.
  @param[out] p_new_job_handle    The handle of new job.

  @return
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.
*/
PUBFUNC XSTATUS	RCM_TransferOwnership(
				  _in_		XRCM_JOB_HANDLE		orig_job_handle,
				  _in_		RCM_CLIENT_HANDLE	client_handle,
				  _out_ 	XRCM_JOB_HANDLE		*p_new_job_handle);


/**
  @brief Receive asynchronous messages. Locks RCM from being re-entrant.

  @param[in] p_msg  The received message.
  @return
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.
*/
PUBFUNC XSTATUS RCM_ReceiveMessage (
					_in_	XMSG					*p_msg);

/**
  @brief Set the job priority.

  @param[in] job  The job to set the priority to.
  @param[in] priority  The priority to set to the job.
  @return
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.
*/
PUBFUNC XSTATUS RCM_SetJobPriority(XRCM_JOB_HANDLE	job,
								   E_JOB_PRIORITY	priority);

/**
  @brief Set the job strategy.
  Relevant only for E_RCM_JOB_TYPE_LIVE jobs.
  
  @param[in] job  The job to set its strategy.
  @param[in] strategy  The strategy to set to the job.
  @return
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.
*/
PUBFUNC XSTATUS RCM_UpdateJobStrategy(_in_		XRCM_JOB_HANDLE		job,
									   _in_		XULONG				strategy);


/**
@brief Closing all open conflicts of the specified client.

@param[in] client_id  specific client id.
@return
- XSTATUS_OK             Upon successful completion.
- Other XSTATUS value if an error occurred.
*/
PUBFUNC XSTATUS RCM_CloseAllOpenConflicts(XCLIENT_ID		client_id);

/**
@brief Cleaning all conflict-param-bag handles (created by XRCM_CreateConflictParams).

@return
- XSTATUS_OK             Upon successful completion.
- Other XSTATUS value if an error occurred.
*/
PUBFUNC XSTATUS RCM_ReleaseAllConflictsParams(void);

/* RCM I/O section - Sending and receiving asynchronous messages */

/*! @brief  Types of internal RCM notifications */
typedef enum _E_RCM_NOTIFY_INTERNAL {

	/*! @brief  Start of message range allocated for RCM */
	E_RCM_NOTIFY_INTERNAL_START = XNOTIFY_TYPE_RCM_RANGE_START,

	/*! @brief  An internal message from within conflicts */
	E_RCM_NOTIFY_INTERNAL_CM_CONFLICT_TIMER,

	/*! @brief  An internal message that triggers a check for conflicts. */
	E_RCM_NOTIFY_INTERNAL_SELF_CHECKING,

	/*! @brief  An internal message from the watcher */
	E_RCM_NOTIFY_INTERNAL_WATCHER_TIMER_EXPIRED,

	E_RCM_NOTIFY_INTERNAL_PERIODICAL_PRINTING,

	/*! @brief  An internal message to handle unneeded resources */
	E_RCM_NOTIFY_INTERNAL_HANDLE_UNNEEDED_RESOURCES,

	/*! @brief  An internal message to handle tuner insertion\removal notifications */
	E_RCM_NOTIFY_INTERNAL_HANDLE_TUNER_NOTIFICATION,

	/*! @brief  End of message range allocated for RCM */
	E_RCM_NOTIFY_INTERNAL_RANGE_END = XNOTIFY_TYPE_RCM_RANGE_END

} E_RCM_NOTIFY_INTERNAL;


/* @brief An RCM client that receives asynchronous messages
	@param[in] p_msg The message to be handled by the client. */
typedef XSTATUS (*RCM_IO_CLIENT)(
		_in_		XMSG				*p_msg);


/**
  @brief Send RCM-internal asynchronous messages. \n
				Should be called from within RCM context only (internal use).
  Does not lock RCM from being re-entrant, because of assumption above.

  @param[in] p_msg  The message to send.

  @return
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.
*/
PUBFUNC XSTATUS RCM_SendMessage(
					_in_	XMSG					*p_msg);


/**
  @brief Add an RCM client that receives asynchronous messages.
				Should be called from within RCM context only (internal use).
				Does not lock RCM from being re-entrant, because of assumption
				above.

  @param[in] client  The client to register.

  @return
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.
*/
PUBFUNC XSTATUS RCM_RegisterIoClient (
					_in_	RCM_IO_CLIENT			client);

/* @} */

/**
  @brief Initialize the system.
  @pre Called prior to PSC initialization.
  @note The function does not lock RCM from being re-entrant.
  @return
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.
*/
PUBFUNC XSTATUS RCM_MW_Tuned(void);


/**
  @brief to get the mode of RCM, weather it is in LIVE mode or PVR mode.

  @param[in] none

  @return
      - XTRUE  if RCM is in PVR mode.
      - XFALSE if RCM is in LIVE mode.
*/

PUBFUNC XBOOL RCM_IsInPvrMode(void);



#endif /* _RCM_H_ */


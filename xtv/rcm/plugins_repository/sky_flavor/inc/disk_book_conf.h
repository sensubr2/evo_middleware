/*****************************************************************************\
  Copyright (C) 2004  : NDS Ltd.
  
  P R O P R I E T A R Y        C O N F I D E N T I A L
  
  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.
  
  ===========================================================================
  \Purpose: Defines an Disk Booking Conflict, and the information relevant 
  to this conflict.
  
\*****************************************************************************/


#ifndef _DISK_BOOK_CONF_H_
#define _DISK_BOOK_CONF_H_

/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */


/* project include files */
#include "rcm_common.h"
#include "conflict_private.h"
#include "array_list.h"
#ifdef XTVSER_FEATURE_RESOLVE_PDL_DISKBOOKCONFLICT
#include "rm_api.h"
#endif
/*****************************************************************************\
  \Definitions
\*****************************************************************************/

struct _DISK_BOOK_CONFLICT
{
	/* Interface */
	CONFLICT					abstract_conflict;

	/* Private data */

	/* This conflict's external resolver */
	XCLIENT_ID					resolver;

	/* initiating job */
	XRCM_JOB_HANDLE				initiating;
	
    XRCM_QUERY_HANDLE           initiating_query_handle;
	
	/* The job which triggered the conflict */
	XBOOL					  is_temp_job_created; 			
};


/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/

/*===========================================================================*/
PUBFUNC void DISK_BOOK_InitVT(_out_ CONFLICT_VIRTUAL_TABLE *p_vt);
/*!<
  \Description: Sets disk booking conflicts virtual functions into given table.
  \Parameters: 
      \- p_vt :
  \Returns: 
\*===========================================================================*/
#ifdef XTVSER_FEATURE_RESOLVE_PDL_DISKBOOKCONFLICT

#define MAX_DISK_IDS 10
#define MAX_JOBS_TO_DELETE 100
PUBFUNC XSTATUS GetJobSize(
					_in_		XRCM_JOB_HANDLE 		job_handle,
					_out_		XULONG					*p_job_size);
/*!<
  \Description: Get the job size
  \Parameters: 
      \- p_vt :
  \Returns: XSTATUS X_OK on success
\*===========================================================================*/
	
	
PRVFUNC XSTATUS ResolveConflictForPDL(_in_		  XQUOTA_ID 				  quota_id,
											_in_		RCM_RESOURCE_INSTANCE_ID  disk_instance_id,XULONG job_size);
/*!<
  \Description:  Resolve the Disk conflict for PDL events during booking time
  				\Conflict for linear Recordings resolved during the time of record start.Not during booking the event.
  				\There is a requirement from customer that for PDL bookings the conflict shall be resolved 
  				\during the booking time in auto mode
  \Parameters:  1. quota_id XQUOTA_ID type user quota or NW Quota
               \2. disk_instance_id - RCM_RESOURCE_INSTANCE_ID - data type
               \3. job_size - XULONG data type - size of the job which needs conflict resolution 
      \- p_vt :
  \Returns: XSTATUS X_OK on success
\*===========================================================================*/
#endif
#endif /* _DISK_BOOK_CONF_H_ */

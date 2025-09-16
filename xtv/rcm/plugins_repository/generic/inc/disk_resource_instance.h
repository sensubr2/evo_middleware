/*****************************************************************************\
  Copyright (C) 2004  : NDS Ltd.
  
  P R O P R I E T A R Y        C O N F I D E N T I A L
  
  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.
  
  ===========================================================================
  \Purpose: DISK_INSTANCE derived from RESOURCE_INSTANCE.
  It represents a disk resource instance in the system.
 
\*****************************************************************************/

#ifndef _DISK_RESOURCE_INSTANCE_H_
#define _DISK_RESOURCE_INSTANCE_H_
/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */

/* project include files */
#include "resource_instance.h"
#include "x37_xdevman.h"
#include "x37_psched.h"
#include "xtvtypes.h"

/*****************************************************************************\
  \Definitions
\*****************************************************************************/

/*typedef RESOURCE_INSTANCE	DISK_INSTANCE;*/
typedef XULONG	RCM_DISK_INSTANCE_ID;

typedef enum _DISK_CAPABILITY_FLAG
{
    E_DISK_CAPABILITY_FLAG_UNDEF = 0,
    E_DISK_CAPABILITY_FLAG_INTERNAL,
    E_DISK_CAPABILITY_FLAG_STORAGE_DEVICE,
    E_DISK_CAPABILITY_FLAG_INVALID,
    E_DISK_CAPABILITY_FLAG_LAST
}DISK_CAPABILITY_FLAG;


typedef struct _DISK_INSTANCE
{
	RESOURCE_INSTANCE			generic_info; /* Common base resource data. must be first field in struct to enable upcasting */
	XQUOTA_ID					quota_id;
	/*using XDEVMAN_MAX_UNIQUE_DISK_ID_LEN , change is for EHDD,
	previously XTV_DISK_LABEL_LENGTH was used, since XDEVMAN_MAX_UNIQUE_DISK_ID_LEN 
	size is more, it is been used,diskLabel is variable is commonly used for
	both EHDD NON EHDD fetaure*/
	XUCHAR						diskLabel[XDEVMAN_MAX_UNIQUE_DISK_ID_LEN];
	XQUOTA_PART_HANDLE			quota_part_id;
	XDEVMAN_LOGICAL_DEVICE_TYPE	deviceType;
    DISK_CAPABILITY_FLAG        capability_flag;    
} DISK_INSTANCE;

typedef enum _DISK_ASSIGNMENT_STRATEGY
{
	E_DISK_ASSIGNMENT_STRATEGY_UNDEF = 0,

	/* Disk use can be assigned to job without any restrictions */
	E_DISK_ASSIGNMENT_STRATEGY_NO_RESTRCIRTION,
	/* Disk use can be assigned to job only if the remaining free quota space is above the quota limit */
	E_DISK_ASSIGNMENT_STRATEGY_ABOVE_DISK_LIMIT,
	/* Disk use can be assigned to job only if 
	(remaining free quota space + job estimated size + max size required for active recording) is above the quota limit */
	E_DISK_ASSIGNMENT_STRATEGY_RESERVATION_CONSIDER_LONGER_ACTIVE_RECORDING,
	/* Disk use can be assigned to job only if (remaining free quota space + job estimated size) is above the quota limit */
	E_DISK_ASSIGNMENT_STRATEGY_RESERVATION_IGNORE_CURRENT_RECORDING,
#ifdef XTVSER_FEATURE_SIDELOADING_SUPPORT 	
	/* Disk use can be assigned to the transcoding job only if (remaining free quota space + job estimated size) is above the quota limit */
	E_DISK_ASSIGNMENT_STRATEGY_RESERVATION_FOR_TRANSCODING_JOB,
#endif	

	E_DISK_ASSIGNMENT_STRATEGY_LAST

}DISK_ASSIGNMENT_STRATEGY;

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/

/*===========================================================================*/
PUBFUNC XSTATUS DISK_INSTANCE_Init(
					_in_	RCM_RESOURCE_USES_ASSIGNMENT    *p_disk,
					_out_	DISK_INSTANCE					*_this);
/*!<
  \Description: Initializes the resource instance. Sets its virtual functions
  and its data fields.
  \Parameters: 
      \- p_disk : Holds basic information about resource.
	  see definition of BASIC_RESOURCE_INSTANCE.
      \- _this : Pointer to the instance itself. 
  \Returns: X_OK when no problems occurred,
			X_ERROR otherwise.
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS DISK_INSTANCE_SemiInit(
								   _in_		XQUOTA_ID					quota_type,
								   _in_		XUCHAR						*disk_label,
								   _out_	DISK_INSTANCE				*p_resource);
/*!<
\Description: Initializes the resource instance with the specified params. The initialized disk-instance might be disconnected.
\The quota_part_id is set to ILLEGAL (will be updated when this disk-instance will be connected).
\Parameters:
\- quota_type : NETWORK/USER quota.
\- disk_label : disk-label string.
\- p_resource : Pointer to the instance itself. 
\Returns: X_OK when no problems occurred,
X_ERROR otherwise.
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XBOOL DISK_FilterByQuota(
                    _in_    OBC_OBJECT  obj,
                    _in_    void        *p_view_data,
                    _in_    void        *p_specific_data);
/*!<
    \Description: Iterator filter function to filter view objects by
                  associated quota id.
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XBOOL DISK_FilterActiveRecordingsByInstanceId(
					_in_    OBC_OBJECT  obj,
					_in_    void        *p_view_data,
					_in_    void        *p_specific_data);
/*!<
\Description: Iterator filter function to filter view objects by
assigned resource-id (p_specific_data should be RCM_RESOURCE_IDENTIFIER*).
\*===========================================================================*/

#ifdef RCM_PATCHES
/*===========================================================================*/
PUBFUNC XSTATUS DISK_EnableBlindAssignment(void);
/*!<
  \Description: Enable "blind assignment" mode. In this mode disk is always 
				granted, regardless of the system state. 
				Note that the system default (in initialization) is to have
				this mode disabled.
  \Parameters: 
      \- void : 
  \Returns: X_OK when no problems occurred,
			X_ERROR if system is already in "blind assignment" mode.
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS DISK_DisableBlindAssignment(void);
/*!<
  \Description: Disable "blind assignment" mode. See also 
				DISK_EnableBlindAssignment()
  \Parameters: 
      \- void : 
  \Returns: X_OK when no problems occurred,
			X_ERROR if system is already out of "blind assignment" mode.
\*===========================================================================*/
#endif /* RCM_PATCHES */

#endif/*_DISK_RESOURCE_INSTANCE_H_*/

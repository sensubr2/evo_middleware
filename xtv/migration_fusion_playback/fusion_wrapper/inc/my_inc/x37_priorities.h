/*****************************************************************************\
Copyright (c) NDS Limited 2005

P R O P R I E T A R Y & C O N F I D E N T I A L

The copyright of this code and related documentation together with
any other associated intellectual property rights are vested in
NDS Limited and may not be used except in accordance with the terms
of the licence that you have entered into with NDS Limited.
Use of this material without an express licence from NDS Limited
shall be an infringement of copyright and any other intellectual
property rights that may be incorporated with this material.
*/
/*****************************************************************************\
 \Purpose: Define attributes that may be set by client for jobs, in order to
 dictate the priority of the job.

\*****************************************************************************/

#ifndef _X37_PRIORITIES_H_
#define _X37_PRIORITIES_H_

#ifdef __cplusplus
extern "C" {
#endif


/*****************************************************************************\
  \Include files
\*****************************************************************************/


/*****************************************************************************\
  \Definitions
\*****************************************************************************/


/*****************************************************************************/
/** @addtogroup x37_priorities
  *
  * The relative priorities between jobs in the system are defined differently 
  * for different projects.
  *
  * The RCM component is responsible for forcing a uniform scale of priorities,
  * based on current state and attributes characterizing each job, and on its 
  * acquaintance with the projects requirements.
  *
  * Since the the different jobs are being managed and mutated by various 
  * components, it is not desirable to force all components to be aware of
  * such uniform scale. This would cause dependencies between the different 
  * components and require adaptations to be made for the different projects. 
  * Instead, the RCM alone is required to know the full scale.
  *
  * Yet, in some cases a client wishes to dictate a priority for a particular 
  * job. Since the client doesn't know the global scale, it cannot directly
  * control the priority of its job amidst all other jobs. Instead, the XTV
  * Services provide way to set attributes which only affect is with respect
  * to the job's priority. 
  *
  * This header file contains all these attributes.
  *  
  *  @{ 
  */

typedef enum E_XPRIORITY_ { /* OBSOLETE - SHOULD NOT BE USED IN NEW CODE */
    E_XPRIORITY_NULL=0,
	E_XPRIORITY_RESERVED_1=1,
	E_XPRIORITY_PVOD=2,
    E_XPRIORITY_LIVE=3,
	E_XPRIORITY_LOW=4,	/*For APP usage*/
	E_XPRIORITY_MID=5,	/*For APP usage*/
	E_XPRIORITY_HIGH=6,	/*For APP usage*/
	E_XPRIORITY_LAST	 /* dummy - last enum value */
} E_XPRIORITY;

typedef XULONG XPRIORITY; /* Shuold be obselete in the future */
/* Enumeration of priority related attributes. 
These values may be assigned for the relevant jobs and may affect the job's priorities.
There is no assumption that higher value in this enumeration means higher priority or the opposite. 
The priorities for each state are determined by project's requirements. */
typedef enum _E_JOB_PRIORITY
{
	E_JOB_PRIORITY_INVALID = 0,
	
	/* To be used for a live job used for tuning (and not for viewing) when the STB is in idle state */
	E_JOB_PRIORITY_IDLE = E_XPRIORITY_LIVE, /* for backwards compatilibity */

	/* To be used for a live job used for tuning (and not for viewing) when in EPG screens */
	E_JOB_PRIORITY_EPG_SCREENS = E_XPRIORITY_LOW, /* for backwards compatilibity */

	/* To be used for a live viewing job */
	E_JOB_PRIORITY_LIVE_VIEWING = E_XPRIORITY_MID, /* for backwards compatilibity */

	/* To be used for high priority live. This may either be live viewing or tuning.*/
	E_JOB_PRIORITY_LIVE_HIGH, 

	/* To be used by data acquisition job in default priority */
	E_JOB_PRIORITY_DATA_ACQUISITION_DEFAULT,

	/* To be used by data acquisition job in high priority - Dtune job with high priority is higher then PVOd evetns and PTT of regular events but is lower then any live jobs (except from live in standby) */
	E_JOB_PRIORITY_DATA_ACQUISITION_HIGH,

	/* To be used by data acquisition job which is higher than EPG screen*/
	E_JOB_PRIORITY_DATA_ACQUISITION_HIGH_ABOVE_EPG_SCREEN,

	E_JOB_PRIORITY_LAST
}  E_JOB_PRIORITY;

/* @} */ /* x37_priorities_obsolete */

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/


#ifdef __cplusplus
}
#endif

#endif      /* #ifndef _X37_PRIORITIES_H_ */

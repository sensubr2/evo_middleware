/*****************************************************************************\
  Copyright (C) 2004  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  \Purpose: Conflict Policy is generic API with project specific 
  implementations. 
  The class provides several comparators according to provider policy 
  which impose order on RCM jobs.
  In addition, the class provides several filters that apply a predicate
  to a job and returns whether the job maintains the predicate.

\*****************************************************************************/


#ifndef _CONFLICT_POLICY_H_
#define _CONFLICT_POLICY_H_

/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */


/* project include files */
#include "observed_container.h"
/*****************************************************************************\
  \Definitions
\*****************************************************************************/

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/

/*===========================================================================*/
PUBFUNC XSTATUS CP_CompareJobs(
	_in_		RCM_JOB	*p_lhs_job,
	_in_		RCM_JOB	*p_rhs_job,
		_in_		E_CP_COMPARISON_TYPE	comparison_type,
	_out_		int		*p_comparison_result);
/*!<
  \Description: Returns a negative integer if left side object is of *lower*
  priorty than the one on the right, Returns a positive integer if left side
  object is of *higher* priority than the one on the right, otherwise returns 0.
  Both jobs must be of the same type.
  \Parameters:
      \- p_lhs_job : Left hand side job
      \- p_rhs_job : Right hand side job
	  \- comparison_type : This allows to define the comparison type. 
	  The values for this field should be declared on a projectal basis.
      \- comparison_result : Result of comparison between jobs.
  \Returns: X_OK or X_ERROR
\*===========================================================================*/


/*===========================================================================*/
PUBFUNC XSTATUS CP_FilterJob(
            _in_        RCM_JOB	*p_job,
            _in_        void    *p_data,
        _in_        E_CP_FILTERING_TYPE     filtering_type,
            _out_       XBOOL   *p_filter_result);
/*!<
  \Description: Returns XTRUE if the job passes the filter, XFALSE otherwise.
  \Parameters:
      \- p_job : The job to check
	  \- p_data :
	  \- filtering_type : This allows to define the filtering type. 
	  The values for this field should be declared on a projectal basis.
      \- p_filter_result : XTRUE if job passed filter, XFALSE otherwise.
  \Returns: X_OK or X_ERROR
\*===========================================================================*/


/*===========================================================================*/
PUBFUNC XSTATUS	CP_CompareJobsWithInfo(
					_in_	RCM_JOB_COMPARE_TYPE	compare_type,
					_in_	XRCM_JOB_HANDLE			lhs_job,
					_in_	RCM_JOB_COMPARE_INFO	*p_lhs_info,
					_in_	XRCM_JOB_HANDLE			rhs_job,
					_in_	RCM_JOB_COMPARE_INFO	*p_rhs_info,
                    _out_   int                     *p_result);
/*!<
  \Description: See RCM_CompareJobs(). If compare_type is 
  E_RCM_JOB_COMPARE_TYPE_RECORDING_BY_STATE and both jobs have the same state
  then comparison is according to XT-T314 tuner conflict secondary rules.
  \Parameters: 
		See RCM_CompareJobs()
  \Returns: See RCM_CompareJobs()
\*===========================================================================*/

#endif /* _CONFLICT_POLICY_H_ */

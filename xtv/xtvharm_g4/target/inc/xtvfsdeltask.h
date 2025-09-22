/*****************************************************************************\
  Copyright (C) 2003  : NDS Ltd.
  
  P R O P R I E T A R Y        C O N F I D E N T I A L
  
  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.
  
  ===========================================================================

  Project:		XTV
  Module:		XTVFS
  File:			XtvfsDelTask.h
  Author:		Ofer Ben-Eliyahu

  Description:  APIs to get Pltatform dependent Deletion Task parameters.

  ===========================================================================
  VSS file:    $Workfile: XtvfsDelTask.h $    $Revision: 6 $
  VSS last change:    $Author: Obeneliy $    $Date: 18/03/04 8:39 $    $Modtime: 18/03/04 8:39 $
  
\*****************************************************************************/

#ifndef H_XTVFSDELTASK
#define H_XTVFSDELTASK

/*****************************************************************************\
  \Include files
\*****************************************************************************/

/*****************************************************************************\
  \Definitions
\*****************************************************************************/

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/

/*===========================================================================*/
unsigned int DelTaskGetPriority (void);
/*!<
  \Description: Gets the priority of the deletion task.
  \Parameters:  None.
  \Returns: The priority of the deletion task.
\*===========================================================================*/
unsigned long DelTaskGetSleepTimeBetweenDel (void);
/*!<
  \Description: Gets the deletion task (minimum) sleep time between deletions.
  \Parameters:  None.
  \Returns: Sleep time between deletions in mSec.
\*===========================================================================*/
unsigned long DelTaskGetWorkTime (void);
/*!<
  \Description: Gets the deletion task work time.
  \Parameters:  None.
  \Returns: Work time in mSec.
\*===========================================================================*/
unsigned long DelTaskGetMaxClustersInOneTime (void);
/*!<
  \Description: Gets the deletion task maximum consecutive clusters to clear before checking
                 the work time.
  \Parameters:  None.
  \Returns: Max consecutive clusters to clear in one time.
\*===========================================================================*/
#ifdef DEBUG
unsigned long DelTaskGetMinClusters (void);
#endif
/*!<
  \Description: For debug : Gets the deletion task defined minimum clusters to clear in one period
                 of work time. Print a warning in case the actual number of cleared clusters
				 is less.
  \Parameters:  None.
  \Returns: Min clusters to clear in one work time period.
\*===========================================================================*/
void DelTaskSetPriority (unsigned int new_priority);
/*!<
  \Description: Sets the priority of the deletion task.
  \Parameters:  
		\- new_priority : in, The new priority of the deletion task (must be defined before the task creation).
  \Returns: None.
\*===========================================================================*/
void DelTaskSetSleepTimeBetweenDel (unsigned long new_sleep_time);
/*!<
  \Description: Sets the deletion task (minimum) sleep time between deletions.
  \Parameters: 
		\- new_sleep_time " in, The new sleep time.
  \Returns: None.
\*===========================================================================*/
void DelTaskSetWorkTime (unsigned long new_work_time);
/*!<
  \Description: Sets the deletion task work time.
  \Parameters:  
		\- new_work_time : in, The new work time.
  \Returns: None.
\*===========================================================================*/
void DelTaskSetMaxClustersInOneTime (unsigned long new_max_clusters);
/*!<
  \Description: Sets the deletion task maximum consecutive clusters to clear before checking
                 the work time.
  \Parameters:  
		\- new_max_clusters : in, The new value.
  \Returns: None.
\*===========================================================================*/
#ifdef DEBUG
void DelTaskSetMinClusters (unsigned long new_min_clusters);
#endif
/*!<
  \Description: For debug : Sets the deletion task defined minimum clusters to clear in one period
                 of work time. Print a warning in case the actual number of cleared clusters
				 is less.
  \Parameters:  
		\- new_min_clusters : in, The new value.
  \Returns: None.
\*===========================================================================*/
unsigned long DelTaskGetQueueSize (void);
/*!<
  \Description: Gets the deletion task queue size (number of messages).
  \Parameters:  None.
  \Returns: The deletion task queue size.
\*===========================================================================*/



#endif  /* H_XTVFSDELTASK */






/*****************************************************************************\
  Copyright (C) 2003  : NDS Ltd.
  
  P R O P R I E T A R Y        C O N F I D E N T I A L
  
  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.
  
  ===========================================================================

  Project:		XTV
  Module:		XTVFS
  File:			NdsTask.c 
  Author:		Semion Zak, Ofer Ben-Eliyahu

  Description:  Nds Task Platform Dependend APIs

  ===========================================================================
  VSS file:    $Workfile: NdsTask.c $    $Revision: 9 $
  VSS last change:    $Author: Obeneliy $    $Date: 15/04/04 15:25 $    $Modtime: 15/04/04 15:24 $
  
\*****************************************************************************/

/*****************************************************************************\
  \Include files
\*****************************************************************************/
#include "xtvdisk.h"
#include "xtvfstask.h"
#include "xporting.h"
#include "xtvfsdeltask.h" 

/*****************************************************************************\
  \Definitions
\*****************************************************************************/
XDEBUG_DEFINE_FILE("ndstask.c",XFS)

/* max recording speed is 20Mbits/sec < 2 clusters/sec, maximum 8 recordings, 20 is sufficient */
/* effectively switch off by setting very big boundary */
#ifndef DEL_TASK_MAX_FREED_CLUSTERS_IN_SEC
#define DEL_TASK_MAX_FREED_CLUSTERS_IN_SEC 20000	/* max clusters count to free in one deletion task loop. */
#endif
#define DEL_TASK_MAX_FREED_CLUSTERS (DEL_TASK_MAX_FREED_CLUSTERS_IN_SEC * DEL_TASK_SLEEP_TIME_BETWEEN_DEL / 1000U)
/* Deletion task minimum number of clusters to free in one period of work time */
#ifndef DEL_TASK_MIN_FREED_CLUSTERS
#define DEL_TASK_MIN_FREED_CLUSTERS 10
#endif
/*****************************************************************************\
  \Constants
\*****************************************************************************/

/*****************************************************************************\
  \Variables
\*****************************************************************************/
/* Deletion task default priority */
static unsigned int del_task_priority = (unsigned int) DEL_TASK_PRIORITY;

/* Deletion task work time */
static unsigned long del_task_work_time = DEL_TASK_WORK_TIME;  /* mSec */

/* Deletion task max number of consecutive clusters to clear in one loop step */
static unsigned long del_task_max_clus_in_one_time = DEL_TASK_MAX_FREED_CLUSTERS;  /* clusters */

/* Deletion task minimum number of clusters to free in one period of work time */
static unsigned long del_task_min_freed_clusters = DEL_TASK_MIN_FREED_CLUSTERS;  /* clusters */

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/

/*---------------------------------------------------------------------------*/
unsigned int DelTaskGetPriority (void)
{
	return del_task_priority;
}
/*---------------------------------------------------------------------------*/
unsigned long DelTaskGetWorkTime (void)
{
	return del_task_work_time;
}
/*---------------------------------------------------------------------------*/
unsigned long DelTaskGetMaxClustersInOneTime (void)
{
	return del_task_max_clus_in_one_time;
}
/*---------------------------------------------------------------------------*/
unsigned long DelTaskGetMinClusters (void)
{
	static unsigned long s_del_task_min_freed_clusters = 0;
	XDEBUG_DEFINE_FUNC(DelTaskGetMinClusters);

	if(s_del_task_min_freed_clusters != del_task_min_freed_clusters){
		XDEBUG_WARNING_1(0u," del_task_min_freed_clusters = %lu", del_task_min_freed_clusters);
		s_del_task_min_freed_clusters = del_task_min_freed_clusters;
	}
	return del_task_min_freed_clusters;
}
/*---------------------------------------------------------------------------*/
void DelTaskSetPriority (unsigned int new_priority)
{
	del_task_priority = new_priority;
	return;
}
/*---------------------------------------------------------------------------*/
void DelTaskSetWorkTime (unsigned long new_work_time)
{
	del_task_work_time=new_work_time;
	return;
}
/*---------------------------------------------------------------------------*/
void DelTaskSetMaxClustersInOneTime (unsigned long new_max_clusters)
{
	del_task_max_clus_in_one_time = new_max_clusters;
	return;
}
/*---------------------------------------------------------------------------*/
void DelTaskSetMinClusters (unsigned long new_min_clusters)
{
	XDEBUG_DEFINE_FUNC(DelTaskSetMinClusters);
	del_task_min_freed_clusters = new_min_clusters;
	XDEBUG_LOW_REPORT_1(0u," del_task_min_freed_clusters = %lu", del_task_min_freed_clusters);
	return;
}
/*---------------------------------------------------------------------------*/
int timePassed (unsigned long refTime, unsigned long duration, unsigned long *passedTime)
{
	unsigned long curTime;

	curTime = XtvCurrentTime();
	if (curTime >= refTime) {
		*passedTime = curTime - refTime;
		if ( (*passedTime) >= duration ){
			return 1;
		}
	}
	else {
		*passedTime = ((~0UL) - refTime) + curTime;
		if ( (*passedTime) >= duration ){
			return 1;
		}
	}
	return 0;
}
/*---------------------------------------------------------------------------*/




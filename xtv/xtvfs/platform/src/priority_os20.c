/*****************************************************************************\
  Copyright (C) 2003  : NDS Ltd.
  
  P R O P R I E T A R Y        C O N F I D E N T I A L
  
  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.
  
  ===========================================================================
  \Implementation details: Coding standards C file template

  ===========================================================================
  VSS file:    $Workfile: priority_os20.c $    $Revision: 1 $
  VSS last change:    $Author: Szak $    $Date: 2/26/04 15:37 $    $Modtime: 2/22/04 11:26 $
  
\*****************************************************************************/
/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */
#include <task.h>
/* project include files */
#include "xtvporting.h"
/*****************************************************************************\
  \Definitions
\*****************************************************************************/
/*****************************************************************************\
  \Constants
\*****************************************************************************/
/* version string_for WHAT.COM */
/*static const char *VersionString = "@(#)XXX_TEMPLATE: version 1.00a "__DATE__" " __TIME__;*/
/*****************************************************************************\
  \Variables
\*****************************************************************************/
/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/
/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/

/*===========================================================================*/
int XTV_OS_PriorityGet(unsigned long task)
{
/*	TRACEMSG("NDS: XTV_OS_PriorityGet: version= %s", VersionString);*/
	return task_priority (task);
}

/*===========================================================================*/
void PrioritySet(unsigned long task, int priority)
{
/*	TRACEMSG("NDS: PrioritySet");*/
	task_priority_set (task, priority);
}

/*---------------------------------------------------------------------------*/
/* priority1 higher then priority2 */
/* ST: The bigger the higher */
int XTV_OS_PriorityHigher(int priority1, int priority2)
{
	return priority1 > priority2; 
}

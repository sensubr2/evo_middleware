/*****************************************************************************\
  Copyright (C) 2007  : NDS Ltd.
  
  P R O P R I E T A R Y        C O N F I D E N T I A L
  
  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.
  
  ===========================================================================
  \Implementation details: 

  ===========================================================================
  VSS file:    $Workfile: $    $Revision: $
  VSS last change:    $Author: $    $Date: $    $Modtime: $
  
\*****************************************************************************/

/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */
#include <stdio.h>
#include <string.h>

/* project include files */
#include "xdebug_ng.h" 
#include "ndstypes.h"
#include "n3t009.h"
#include "tv_core.h"
#include "ca_psc.h" 

/*****************************************************************************\
  \Definitions
\*****************************************************************************/

XDEBUG_DEFINE_FILE(__FILE__, CAST)


/*****************************************************************************\
  \Constants
\*****************************************************************************/


/*****************************************************************************\
  \Variables
\*****************************************************************************/

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/

/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/

/*****************************************************************************/
/***********************		API functions	  	   ***********************/
/*****************************************************************************/

/*===========================================================================*/
NDS_STATUS CA_PSC_InitSystemTime (CAPSC_DATE_TIME *system_time)
{
	XDEBUG_DEFINE_FUNC(CA_PSC_InitSystemTime)

	XDEBUG_HIGH_REPORT_0(0u, "Stub function, Do nothing");
	return (XSTATUS_OK);
}

/*===========================================================================*/
NDS_STATUS CA_PSC_MonitorServiceRequest (int start,
										 CAPSC_MONITOR *serv_desc,
										 CAPSC_PROGRAM_INFO *program_info)
{
	XDEBUG_DEFINE_FUNC(CA_PSC_MonitorServiceRequest)
	XDEBUG_ASSERT_ZERO("Not supported");
	return (0);
}

/*===========================================================================*/
NDS_STATUS CA_PSC_GetServiceStatus (CAPSC_MONITOR *serv_desc,
                                    int *service_data_length,
                                    char *service_data)
{
	XDEBUG_DEFINE_FUNC(CA_PSC_GetServiceStatus)
	XDEBUG_ASSERT_ZERO("Not supported");
	return (0);
}


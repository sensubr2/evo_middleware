/*****************************************************************************\
  Copyright (C) 2003  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  \Implementation details:

   

 
  ===========================================================================
   File name: xapp_xquota.c    Author: eorian  Date: 23/02/06

\*****************************************************************************/


/*****************************************************************************\
  \Include files
\*****************************************************************************/

#include "xapp.h"
#include "xapp_scriptgen.h"


/*****************************************************************************\
  \Definitions
\*****************************************************************************/



/*****************************************************************************\
  \Private Functions Definitions
\*****************************************************************************/


/*****************************************************************************/
/* General definitions section */



/*****************************************************************************\
  \Functions Implementation
\*****************************************************************************/
/*===========================================================================*/
PUBFUNC XSTATUS XAPP_XQUOTA_GetMaxSizeInSeconds(_in_ XQUOTA_ID id,
					   _out_ XDURATION* duration )
/*!<
  \Description     Retrieves the maximum size of a space in the quota in seconds.
  \Parameters
      \in id 		The identifier for the quota.
      \out pDuration  The maximum duration of the quota (estimation in seconds).
  \Returns
      - #XSTATUS_OK             Upon successful completion.
	  - XQUOTA_ERR_INVALID_PARAMS if quota is not present.
      - Other #XSTATUS value if an error occurred.

*//*=========================================================================*/
{
	XSTATUS status;
	
	XBOOL is_quota_present;

    XBOOL is_main;

    XAPP_SCRIPTGEN_XAPP_XQUOTA_GetMaxSizeInSeconds (&is_main,id,duration);

	status =  XAPP_XQUOTA_IsPresent(id,&is_quota_present);
	
	if(is_quota_present)
	{
		status = XQUOTA_GetMaxSizeInSeconds(id,duration );
	XAPP_Debug ( status, "XQUOTA_GetMaxSizeInSeconds :networkid [%d], duration [%d] , returned status [%d]",id, *duration,  status ) ;
	}
	else
	{
		*duration = 0 ;
	}
	
    XAPP_UpdatePrintFlag(is_main);

	return status ;
}
/*===========================================================================*/
PUBFUNC XSTATUS XAPP_XQUOTA_GetFreeSizeInSeconds(_in_ XQUOTA_ID id,
					   _out_ XDURATION* duration )
/*!<
  \Description     Retrieves the maximum size of a space in the quota in seconds.
  \Parameters
      \in id 		The identifier for the quota.
      \out pDuration  The maximum duration of the quota (estimation in seconds).
  \Returns
      - #XSTATUS_OK             Upon successful completion.
	  - XQUOTA_ERR_INVALID_PARAMS if quota is not present.
      - Other #XSTATUS value if an error occurred.

*//*=========================================================================*/
{
	XSTATUS status;
	
	XBOOL is_quota_present;

    XBOOL is_main;

    XAPP_SCRIPTGEN_XAPP_XQUOTA_GetFreeSizeInSeconds(&is_main,id,duration);

	status =  XAPP_XQUOTA_IsPresent(id,&is_quota_present);
	
	if(is_quota_present)
	{
		status =  XQUOTA_GetFreeSizeInSeconds(id,duration );
	XAPP_Debug ( status, "XQUOTA_GetFreeSizeInSeconds :networkid [%d], duration [%d] , returned status [%d]",id, *duration ,  status) ;
	}
	else
	{
		*duration = 0;
	}

    XAPP_UpdatePrintFlag(is_main);

	return status ;
}
/*===========================================================================*/
PUBFUNC XSTATUS XAPP_XQUOTA_IsPresent(XQUOTA_ID id,
									  _out_ XBOOL* is_present)
/*!<
  \Description		This function sets pIs_present to XTRUE if quota quota_id is defined.

					This function will be accessible even if the disk is currently in sleep mode.
  \Parameters
      \in quota_id     Quota`s identifier
      \out pIs_present  	XTRUE if the quota is present, otherwise XFALSE
   \Returns
      - #XSTATUS_OK             Upon successful completion.
	  - XQUOTA_ERR_OUT_OF_RANGE if quota id is outside quota ids range.
      - Other #XSTATUS value if an error occurred.
*//*=========================================================================*/
{
	XSTATUS status;
	
	status =  XQUOTA_IsPresent(id,is_present);
	
	XAPP_Debug ( status, "XQUOTA_IsPresent :networkid [%d] is_present [%d],returned status [%d]  ",id, *is_present, status) ;

	return status ;
}/*===========================================================================*/
/* Live functions section */

/*===========================================================================*/




/*===========================================================================*/

/*****************************************************************************\
  \Private Functions Implementations
\*****************************************************************************/



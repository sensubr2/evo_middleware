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

/* project include files */
#include "type.h"
#include "apitype.h"
#include "xtvtypes.h"
#include "content_util.h"
#include "tv_core.h"
#include "apirtc.h"
#include "apisienq.h"

/*****************************************************************************\
  \Definitions
\*****************************************************************************/




 
/*****************************************************************************\
  \Variables
\*****************************************************************************/


 /*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/



/*****************************************************************************\
  \Constants
\*****************************************************************************/



/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/

XSTATUS XMW_LOCATOR_EVENT_Copy (XLOCATOR_EVENT *pDest_locator,const XLOCATOR_EVENT *pSource_locator)
{
	return 0;
}

XSTATUS XMW_LOCATOR_EVENT_Make(XBOOL valid_event_id,MW_EVENT_REF	mw_event_ref,XLOCATOR_EVENT *pEvent_ref)
{
	pEvent_ref->tag = XLOCATOR_TYPE_EVENT_DVB_SI;
	return 0;
}

XSTATUS XMW_LOCATOR_EVENT_Read(const XLOCATOR_EVENT  *event_ref,XBOOL *pValid_event_id,MW_EVENT_REF  	*pMw_event_ref)
{
	return 0;
}	

XSTATUS XMW_LOCATOR_EVENT_IsSame (const 	XLOCATOR_EVENT *pFirst_locator,const XLOCATOR_EVENT	*pSecond_locator,XBOOL *pIs_same)
{
	*pIs_same = XTRUE;
	return 0;
}

XSTATUS XMW_LOCATOR_CONTEXT_Make(const XULONG context_id,XLOCATOR_CONTEXT *pContext_locator)
{
	return 0;
}

XSTATUS XMW_LOCATOR_IP_PROGRAM_Make( MW_IP_PROGRAM_REF mw_ip_program_ref,XLOCATOR_IP_PROGRAM  *pIp_program_ref )
{
	pIp_program_ref->tag = XLOCATOR_TYPE_IP_PROGRAM;
	return 0;
}
XSTATUS XMW_LOCATOR_IP_PROGRAM_Read (const XLOCATOR_IP_PROGRAM *pIp_program_ref ,MW_IP_PROGRAM_REF	 *pMw_ip_program_ref)
{
	return 0;
}

XSTATUS XMW_LOCATOR_GetType( const XLOCATOR    *pLocator,XUCHAR *pLocator_type)
{
	*pLocator_type = pLocator->type.event.tag;

	return 0;
}

STATUS CU_CreateContentIdentifier(CU_CONTENT_SOURCE source,CU_CONTENT_TYPE type,void *content_data,unsigned char *content_identifier,unsigned long buffer_length)
{
	if(CU_CONTENT_TYPE_PVR == type)
	{
		strcpy(content_identifier,"PEP");
	}
	else if(CU_CONTENT_TYPE_LINEAR == type)
	{
		strcpy(content_identifier,"LEL");
	}
	else if(CU_CONTENT_TYPE_SERVICE== type)
	{
		strcpy(content_identifier,"LES");
	}
	else if(CU_CONTENT_TYPE_VOD == type)
	{
		strcpy(content_identifier,"VAC");
	}
		
	return 0;
}

STATUS CU_GetContentType(unsigned char *content_identifier,CU_CONTENT_TYPE *type)
{
	if(!strcmp(content_identifier,"PEP"))
	{
		*type = CU_CONTENT_TYPE_PVR;
	}
	else if(!strcmp(content_identifier,"LEL"))
	{
		*type = CU_CONTENT_TYPE_LINEAR;
	}
	else if(!strcmp(content_identifier,"LES"))
	{
		*type = CU_CONTENT_TYPE_SERVICE;
	}
	else if(!strcmp(content_identifier,"VAC"))
	{
		*type = CU_CONTENT_TYPE_VOD;
	}

	return 0;
}

STATUS CU_GetContentReference(unsigned char *content_identifier,CU_GET_CONTENT_REF_TYPE content_data_type,void *content_data,unsigned long buffer_length)
{
	return 0;
}

LONG CLIENT_GetLivePriority(void)
{
	return 0;
}

STATUS APIPfCommenceEventPFEnquiry(void)
{
	return 0;
}

STATUS APIPfEvent(const SERVICE_REF *service_ref, UBYTE present_following, NDS_TIME *nds_time, ULONG *duration, USHORT *event_id)
{
	return 0;
}

STATUS APIPfFinishEventPFEnquiry(void)
{
	return 0;
}

STATUS APISchGetEventInfoByEventId(const DVB_EVENT_REF *dvb_event_ref, GENRE_SCH_GRID_EVENT *event_info)
{
	return 0;
}

STATUS APINdsTimeToAnsiTimeType(const NDS_TIME *nds_time, ULONG *ansi_time_t)
{
	return 0;
}


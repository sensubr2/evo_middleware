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
#include "xtvtypes.h"
#include <string.h>
#include "xstring.h"
/* project include files */
#include "n3t008.h" 
#include "Xdebug_ng.h"
#include "xtvser_common.h"
#include "xt_t048.h"

/*****************************************************************************\
  \Definitions
\*****************************************************************************/
#define PDM_VERSION "1.0.1.5"
#define PDM_DISABLE_VERSION "1.0.0.1"

#ifdef XTVSER_VERSION_STRING
#undef XTVSER_VERSION_STRING
#define XTVSER_VERSION_STRING(component_str, version_str) ""
#endif

#ifdef XTVSER_CONFIG_PDM_ON
  const char *PDM_VersionString = XTVSER_VERSION_STRING("PDM", PDM_VERSION);
#else
  const char *PDM_VersionString = XTVSER_VERSION_STRING("PDM", PDM_DISABLE_VERSION);
#endif /* XTVSER_CONFIG_PDM_ON */


/*****************************************************************************\
  \Constants
\*****************************************************************************/


/*****************************************************************************\
  \Variables
\*****************************************************************************/
XDEBUG_DEFINE_VAR(XUTL)

int playStart = 1;
/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/

/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/
/* added to allow link. Should be removed when xtv_stubs component 
will take care of the link error*/
/*===========================================================================*/
char *XTV_VER_VersionName(void)
{
	char *Kaeshu = "XTV_VER_001";
	return Kaeshu;
}

PUBFUNC void XQUOTA_ReceiveMessage(XMSG* msg)
{

}
                                                          
/*===========================================================================*/
NDS_STATUS X_GetIrdSerialNumber (NDS_ULONG *ird_serial_number)
{
	*ird_serial_number = 1010101;
	return (0);
}

XUCHAR* XSTRING_strncpy (_out_       XUCHAR *target,
						 _in_  const XUCHAR *source,
						 _in_ XUSHORT num)
{
	strcpy(target, source);
}
/*===========================================================================*/
PUBFUNC XSTATUS XMW_LOCATOR_EVENT_MakeFromLocator(_in_  const XLOCATOR *event,
									              _out_ XLOCATOR_EVENT *pEvent_ref)
{
	XSTATUS	status = XSTATUS_OK;

	pEvent_ref->tag						= event->type.event.tag;
	pEvent_ref->event_id[0]				= event->type.event.event_id[0];				
	pEvent_ref->event_id[1]				= event->type.event.event_id[1];				
	pEvent_ref->service_id[0]			= event->type.event.service_id[0];
	pEvent_ref->service_id[1]			= event->type.event.service_id[1];			
	pEvent_ref->transport_stream_id[0]  = event->type.event.transport_stream_id[0];
	pEvent_ref->transport_stream_id[1]  = event->type.event.transport_stream_id[1];
	pEvent_ref->original_network_id[0]  = event->type.event.original_network_id[0];
	pEvent_ref->original_network_id[1]  = event->type.event.original_network_id[1];

	return (status);
}

PUBFUNC XSTATUS XMW_LOCATOR_MakeDecoder(_in_	const XULONG	decoder_id,
										_out_	XLOCATOR		*pDecoder_locator)

{
    XSTATUS status = XSTATUS_OK;

	pDecoder_locator->type.decoder.tag			= XLOCATOR_TYPE_DECODER;
	pDecoder_locator->type.decoder.decoder_id	= decoder_id;

	return (status);
}

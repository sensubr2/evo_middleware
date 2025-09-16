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

#include "uplayer.h"
#include "uplugin.h"
#include "apitype.h"
#include "xtvtypes.h"
#include "type.h"
#include "apicontext.h"
#include "content_util.h"


extern XBOOL bIsTranscodeStartedReceived;
extern XBOOL bIsTranscodeStoppedReceived;
extern XBOOL bIsTranscodeEndOfFileReceived;
extern XBOOL bIsTranscodeSuspendedReceived;




PLAYER_PLUGIN_PARAMS pluginparam[PLAYER_SESSION_TYPE_MAXIMUM];





STATUS PLAYER_RegisterPlugin ( 
				_in_ PLAYER_SESSION_TYPE  ptype, 
				_in_ PLAYER_PLUGIN_PARAMS* pparams )
{
	memcpy(&(pluginparam[ptype]),pparams,sizeof(PLAYER_PLUGIN_PARAMS));

	return 0;
}

STATUS PLAYER_UnRegisterPlugin (
				_in_ PLAYER_SESSION_TYPE  ptype )
{
return 0;
}

STATUS PLAYER_Notify (
				_in_ PLAYER_SESSION_HANDLE pHandle,
				_in_ LONG	 unique_id,
				_in_ PLAYER_EVENT_ENUM  player_event,
				_in_ LONG param1,
				_in_ LONG param2 )
{

	if(param1 == PLAYER_SESSION_STATE_RUNNING)
		{
		bIsTranscodeStartedReceived = TRUE;
		bIsTranscodeSuspendedReceived = FALSE;
		bIsTranscodeStoppedReceived = FALSE;
		}
	else if(param1 == PLAYER_SESSION_STATE_NONE)
		{
		bIsTranscodeStartedReceived = FALSE;
		bIsTranscodeSuspendedReceived = FALSE;
		bIsTranscodeStoppedReceived = TRUE;
		}
	else if(param1 == PLAYER_SESSION_STATE_START_SUSPENDED)
		{
		bIsTranscodeStartedReceived = FALSE;
		bIsTranscodeSuspendedReceived = TRUE;
		bIsTranscodeStoppedReceived = FALSE;
		}
	else if(param1 == PLAYER_SESSION_STATE_RUN_SUSPENDED)
		{
		bIsTranscodeStartedReceived = FALSE;
		bIsTranscodeSuspendedReceived = TRUE;
		bIsTranscodeStoppedReceived = FALSE;
		}

	if(PLAYER_POSITION_EOF == param1)
		bIsTranscodeEndOfFileReceived = TRUE;
	return 0;
}

STATUS CU_GetContentReference( unsigned char *content_identifier,
                               CU_GET_CONTENT_REF_TYPE content_data_type,
                               void *content_data, unsigned long buffer_length)
{
	if(strcmp(content_identifier,"SRC"))
		*((unsigned long*)content_data) = 1;
	else
		*((unsigned long*)content_data) = 2;
	return 0;
}

STATUS APIGetContext (CONTEXT_ID context_id, ULONG context_type_mask, CONTEXT *context)
{
		static CONTEXT x;
		context = &x;
		
		return 0;
}

STATUS APIUpdateContext (CONTEXT_ID context_id, CONTEXT *context, ULONG context_type_mask)
{
	
	return 0;
}





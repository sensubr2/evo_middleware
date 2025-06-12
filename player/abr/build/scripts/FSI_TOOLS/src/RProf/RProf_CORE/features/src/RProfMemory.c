/*
 * Copyright (c) NDS Technologies All rights Reserved.
 *
 * All Rights Reserved. No part of this software and its documentation may
 * be used, copied, modified, distributed or transmitted, in any form or
 * by any means, without the prior written permission of NDS Technologies.
 *
 *     @author Mazen Tlais
 *
 *     @date 17/04/2012
 */

#include <RProf.h>

#ifdef RPROF_CONFIG_ENABLE

#include <stdio.h>

#include <RProfTools.h>
#include <RProfMemory.h>
#include <RProfCaps.h>
#include <RProfTLV.h>
#include <RProfMemoryAdaptation.h>
#include <RProfTime.h>

static rprof_memory_field_t * memFields = NULL;
static int * memKey = NULL;
static int nbFields = -1;
static int nbSubkeys = -1;


rprof_status RPROF_MEMORY_get(rprof_session_t * session)
{
	RPROF_PRINT_DEBUG(" RPROF_MEMORY_get entered ");
	
	rprof_status status = RPROF_TIME_get(session);

	if(status != RPROF_STATUS_OK)
	{
		return status;
	}

	status = RProf_formatTLV(session,RPROF_MEMORY_MSG_ID);
	if(status != RPROF_STATUS_OK)
	{
		return status;
	}
	
	return getAdaptationMemory(RPROF_MEMORY_Notification,session);
}

rprof_status RPROF_MEMORY_getKey(rprof_session_t * session)
{
	rprof_status status = RProf_formatTLV(session,RPROF_MEMORY_KEY_ID);
	if(status != RPROF_STATUS_OK)
	{
		return status;
	}

	if(memKey==NULL) 
	{
		memKey = getAdaptationMemoryKey(&nbSubkeys);
	}
	
	if((session != NULL) && (memKey != NULL) && (nbSubkeys > 0))
	{
		int i=0;
		for (;i<nbSubkeys;i++)
		{
			RProf_ShortFieldTLV(session,memKey[i]);
		}
		return RProf_formatTLV(session,RPROF_END_ID);
	}
	else
	{
		status = RProf_formatTLV(session,RPROF_END_ID);
		
		if(status != RPROF_STATUS_OK)
		{
			return status;
		}
	}
	
	RPROF_PRINT_WARNING(" RPROF_MEMORY_getKey: WARNING");
	return RPROF_STATUS_NOTAVAILABLE;
}

rprof_status RPROF_MEMORY_getFields(rprof_session_t * session)
{
	rprof_status status = RProf_formatTLV(session,RPROF_MEMORY_FIELDS_ID);
	if(status != RPROF_STATUS_OK)
	{
		return status;
	}

	if(memFields==NULL) 
	{
		memFields = getAdaptationMemoryFields(&nbFields);
	}
	
	if((session != NULL) && (memFields != NULL) && (nbFields > 0))
	{
		int i=0;
		for (;i<nbFields;i++)
		{
			RProf_CStringFieldTLV(session,memFields[i].fieldDescription);
			RProf_ShortFieldTLV(session,memFields[i].fieldID);
			RProf_ShortFieldTLV(session,memFields[i].fieldType);
		}
		return RProf_formatTLV(session,RPROF_END_ID);
	}
	else
	{
		status = RProf_formatTLV(session,RPROF_END_ID);
		
		if(status != RPROF_STATUS_OK)
		{
			return status;
		}
	}
	
	RPROF_PRINT_WARNING(" RPROF_MEMORY_getFields: WARNING");
	return RPROF_STATUS_NOTAVAILABLE;
}

rprof_status RPROF_MEMORY_Notification(void **data,void * context)
{
	RPROF_PRINT_DEBUG(" RPROF_MEMORY_Notification entered ");

	rprof_session_t * session = (rprof_session_t*)(context);
	char * buffer;
	rprof_status status;
	
	if(session == NULL)
	{
		RPROF_PRINT_WARNING(" RPROF_MEMORY_Notification: session WARNING");
		return RPROF_STATUS_NOTAVAILABLE;
	}
	
	buffer = session->buffer.sendbuffer;

	if(data != NULL)
	{	
		int i=0;
		for (;i<nbFields;i++)
		{
			status = RProf_formatFieldTLV(session,memFields[i].fieldType,data[i]);
			if(status != RPROF_STATUS_OK)
			{
				return status;
			}
		}
	}
	else
	{	
		RPROF_PRINT_DEBUG(" RPROF_MEMORY_Notification End TLV ");
		status = RProf_formatTLV(session,RPROF_END_ID);
		return status;
	}
	return RPROF_STATUS_OK;
}

#endif

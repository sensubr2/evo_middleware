/*
 * Copyright (c) NDS Technologies All rights Reserved.
 *
 * All Rights Reserved. No part of this software and its documentation may
 * be used, copied, modified, distributed or transmitted, in any form or
 * by any means, without the prior written permission of NDS Technologies.
 *
 *     @author Mazen Tlais
 *
 *     @date 02/05/2012
 */

#include <RProf.h>

#ifdef RPROF_CONFIG_ENABLE

#include <stdio.h>

#include <RProfCaps.h>
#include <RProfTLV.h>
#include <RProfTools.h>
#include <RProfCapsAdaptation.h>


static rprof_caps_field_t *caps = NULL;
static int nbCaps;

rprof_status RPROF_CAPS_get(rprof_session_t * session)
{
	RPROF_PRINT_DEBUG(" RPROF_CAPS_get entered ");

	rprof_status status = RProf_formatTLV(session,RPROF_CAPS_MSG_ID);
	if(status != RPROF_STATUS_OK)
	{
		return status;
	}

	if(caps==NULL) 
	{
		caps = RPROF_ADAPTATION_getCaps(&nbCaps);
	}
	
	if((session != NULL) && (caps != NULL) && (nbCaps > 0))
	{
		int i=0;
		for (;i<nbCaps;i++)
		{
			RProf_ShortFieldTLV(session,caps[i].msgId);
			RProf_CStringFieldTLV(session,caps[i].version);
			RProf_CStringFieldTLV(session,caps[i].name);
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
	
	RPROF_PRINT_WARNING(" RPROF_CAPS_get: WARNING");
	return RPROF_STATUS_NOTAVAILABLE;
}

#endif

/*
 * Copyright (c) NDS Technologies All rights Reserved.
 *
 * All Rights Reserved. No part of this software and its documentation may
 * be used, copied, modified, distributed or transmitted, in any form or
 * by any means, without the prior written permission of NDS Technologies.
 *
 *     @author Mazen Tlais
 *
 *     @date 15/05/2012
 */

#include <RProf.h>

#ifdef RPROF_CONFIG_ENABLE

#include <RProfCaps.h>
#include <RProfTLV.h>
#include <RProfTime.h>
#include <RProfTools.h>
#include <RProfTimeAdaptation.h>

rprof_status RPROF_TIME_get(rprof_session_t * session)
{	
	RPROF_PRINT_DEBUG(" RPROF_TIME_get entered ");
	
	rprof_time_t rprof_time = getAdaptationTime();
	
	rprof_status status = RProf_formatTLV(session,RPROF_TIME_MSG_ID);
	if(status != RPROF_STATUS_OK)
	{
		return status;
	}
	
	RProf_TimeFieldTLV(session,rprof_time);
	RProf_formatTLV(session,RPROF_END_ID);
	
	return RPROF_STATUS_OK;
}

#endif

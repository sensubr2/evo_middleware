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

#include <RProfLocal.h>
#include <RProfDataIO.h>
#include <RProfTLV.h>
#include <RProfTools.h>

rprof_status RProf_readTLV(rprof_session_t *session,short *type,short *length)
{	
	if (RProf_readShort(session->inputID,&session->input.socket, type) == RPROF_STATUS_EXIT)
	{
		RPROF_PRINT_ERROR(" RProf_readTLV ERROR type received");
		return RPROF_STATUS_EXIT;
	}

	if (RProf_readShort(session->inputID,&session->input.socket, length) == RPROF_STATUS_EXIT)
	{
		RPROF_PRINT_ERROR(" RProf_readTLV ERROR length received");
		return RPROF_STATUS_EXIT;
	}
	
	RPROF_PRINT_DEBUG(" RProf_readTLV [type %d] [len %d]",*type,*length);

	session->buffer.bufferSizeToRec = *length;
	if (RProf_readFully(session->inputID,&session->input.socket,session->buffer.recbuffer,*length) == RPROF_STATUS_EXIT)
	{
		RPROF_PRINT_ERROR(" RProf_readTLV ERROR recbuffer received");
		return RPROF_STATUS_EXIT;
	}
	return RPROF_STATUS_OK;
}

#endif

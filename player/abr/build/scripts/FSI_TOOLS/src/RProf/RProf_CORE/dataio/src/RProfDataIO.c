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

#include <string.h>

#include <RProfDataIO.h>
#include <RProfSocketIO.h>
#include <RProfBufferRW.h>
#include <RProfLocal.h>

/*Read Methods*/
/*=======================================================================================================================================*/

rprof_status RProf_readFully(int inputID,void * input,char * buffer,int length)
{	
	switch(inputID)
	{
	case RPROF_INPUT_SOCKET:	
		if(RProf_readFullySocket(*(int*)(input),buffer,length) == RPROF_STATUS_EXIT)
		{
			goto return_error;
		}
		
		/********For debug need********/ 
		int i=0;
		RPROF_PRINT_DEBUG(" RProf_readFully buffer");
		for(;i<length;i++)
		{
			RPROF_PRINT_DEBUG("RProf_readFully [%d] ",buffer[i]);
		}
		RPROF_PRINT_DEBUG(" ");

		/*******************************/	
		
		break;
	default:
		RPROF_PRINT_WARNING(" RProfDataIO RProf_readFully ERROR inputID not supported");
		break;
	}
	return RPROF_STATUS_OK;
	
return_error:
	RPROF_PRINT_ERROR(" RProfDataIO RProf_readFully ERROR ");
	return RPROF_STATUS_EXIT;
}


rprof_status RProf_readShort(int inputID,void * input,short *val)
{
    char buffer[2], *ptr = &buffer[0];

	if(RProf_readFully(inputID,input,ptr,2)==RPROF_STATUS_EXIT)
	{
		goto return_error;
	}
	
    *val = RPROF_BUFFER_READ_VALUE16(ptr);
    
	RPROF_PRINT_DEBUG(" RProfDataIO RProf_readShort -> %d ",*val);

	return RPROF_STATUS_OK;
	
return_error:
	RPROF_PRINT_ERROR(" RProfDataIO RProf_readShort ERROR ");
	return RPROF_STATUS_EXIT;
}

/*Write Methods*/
/*=======================================================================================================================================*/

rprof_status RProf_writeFully(int outputID,void * output,char * buffer,short length)
{	
	switch(outputID)
	{
	case RPROF_OUTPUT_SOCKET:	
		if(RProf_writeFullySocket(*(int*)(output),buffer,length) == RPROF_STATUS_EXIT)
		{
			goto return_error;
		}
		/********For debug need********/ 
		int i=0;
		RPROF_PRINT_DEBUG(" RProf_writeFully buffer");
		for(;i<length;i++)
		{
			RPROF_PRINT_DEBUG("RProf_writeFully [%d] ",buffer[i]);
		}
		RPROF_PRINT_DEBUG(" ");

		/*******************************/	
		break;
	default:
		RPROF_PRINT_WARNING(" RProf_writeFully ERROR outputID not supported");
		break;
	}
	return RPROF_STATUS_OK;
	
return_error:
	RPROF_PRINT_ERROR(" RProf_writeFully ERROR ");
	return RPROF_STATUS_EXIT;
}

unsigned char* RProf_formatCString(unsigned char *ptr, const char *str)
{
    short len = strlen(str);

    RPROF_BUFFER_WRITE_VALUE16(ptr, len);
    strcpy((char*)ptr, str);
    ptr += len;
    return ptr;
}

#endif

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
#include <stdint.h>
#include <math.h>

#include <RProfLocal.h>
#include <RProfDataIO.h>
#include <RProfTLV.h>
#include <RProfBufferRW.h>
#include <RProfTools.h>
#include <RProfCaps.h>
#include <RProfTypes.h>

static void insertLengthTLV(char *buffer,short size);
static rprof_status flushTLV(rprof_session_t *session);
static rprof_status reserveBufferTLV(rprof_session_t *session,short dataSize);
static rprof_status RProf_formatShortTLV(rprof_session_t *session,short val);
static rprof_status RProf_formatIntTLV(rprof_session_t *session,int val);
static rprof_status RProf_formatCStringTLV(rprof_session_t *session,char* str);

static void insertLengthTLV(char *buffer,short size)
{
	RPROF_PRINT_DEBUG("RProf insertLengthTLV entered [size %d] ",size);
	
	unsigned char* ptr=(unsigned char*)( (intptr_t)&buffer[0] + 2 );
	RPROF_BUFFER_WRITE_VALUE16(ptr, size);
}

/*
 * take care this method will refresh the session -> bufferSizeToSend
 */
static rprof_status flushTLV(rprof_session_t *session)
{
	RPROF_PRINT_DEBUG("RProf flushTLV entered [session %p] ",session);

	short size = session->buffer.bufferSizeToSend;
	char * buffer = session->buffer.sendbuffer;

	insertLengthTLV(buffer,size-4);/*minu the T and L*/
	
	if(RProf_writeFully(session->outputID,&session->output.socket,buffer,size) == RPROF_STATUS_EXIT)
	{
		goto return_error;
	}
	
	session->buffer.bufferSizeToSend = 0;
	
	return RPROF_STATUS_OK;

return_error:
	RPROF_PRINT_ERROR("RProf flushTLV ERROR ");
	return RPROF_STATUS_EXIT;
}

/*
 * take care this method will reserve the needed size
 * and it will refresh the session -> bufferSizeToSend
 * datasize in byte
 */
static rprof_status reserveBufferTLV(rprof_session_t *session,short dataSize)
{
	short currentSize = session->buffer.bufferSizeToSend;
	char * buffer = session->buffer.sendbuffer;
	
	/*
	 * check if the buffer has enough space for data
	 * if not possible flush the buffer
	 */
	if(currentSize+dataSize >= RPROF_MAX_BUFFER_SIZE)
	{
		char *ptr = &buffer[0];
	    short type = RPROF_BUFFER_READ_VALUE16(ptr);
	    
		if(flushTLV(session) == RPROF_STATUS_EXIT)
		{
			goto return_error;
		}
		
		/*
		 * put type and length in the buffer
		 */
		RProf_formatShortTLV(session,type);
		RProf_formatShortTLV(session,0);/*must be inserted at flush*/

		
		currentSize = 4;
	}
	currentSize+=dataSize;
	
	session->buffer.bufferSizeToSend = currentSize;
	return RPROF_STATUS_OK;

return_error:
	RPROF_PRINT_ERROR("RProf prepareBuffer ERROR ");
	return RPROF_STATUS_EXIT;
}

static rprof_status RProf_formatCharTLV(rprof_session_t *session,char val)
{
	RPROF_PRINT_DEBUG(" RProf_formatCharTLV entered [session %p] [val %d] ",session,val);

	short currentSize = session->buffer.bufferSizeToSend;
	char * buffer = session->buffer.sendbuffer;
	unsigned char *ptr;
	
	if(reserveBufferTLV(session,1)== RPROF_STATUS_EXIT)
	{
		goto return_error;
	}
	
	currentSize = session->buffer.bufferSizeToSend;
	
	ptr=(unsigned char*)( (intptr_t)&buffer[0] + currentSize -1 );

	RPROF_BUFFER_WRITE_VALUE8(ptr, val);
	
	return RPROF_STATUS_OK;

return_error:
	RPROF_PRINT_ERROR(" RProf_formatCharTLV exited - socket error ");
	return RPROF_STATUS_EXIT;
}

static rprof_status RProf_formatFloatTLV(rprof_session_t *session,float val)
{
	RPROF_PRINT_DEBUG(" RProf_formatFloatTLV entered [session %p] [val %lf] ",session,val);

	short currentSize = session->buffer.bufferSizeToSend;
	char * buffer = session->buffer.sendbuffer;
	unsigned char *ptr;
	
	if(reserveBufferTLV(session,4)== RPROF_STATUS_EXIT)
	{
		goto return_error;
	}
	
	currentSize = session->buffer.bufferSizeToSend;
	
	ptr=(unsigned char*)( (intptr_t)&buffer[0] + currentSize -4 );

	RPROF_BUFFER_WRITE_VALUE32(ptr, val);
	
	return RPROF_STATUS_OK;

return_error:
	RPROF_PRINT_ERROR(" RProf_formatFloatTLV exited - socket error ");
	return RPROF_STATUS_EXIT;
}

static rprof_status RProf_formatShortTLV(rprof_session_t *session,short val)
{
	RPROF_PRINT_DEBUG(" RProf_formatShortTLV entered [session %p] [val %d] ",session,val);

	short currentSize = session->buffer.bufferSizeToSend;
	char * buffer = session->buffer.sendbuffer;
	unsigned char *ptr;
	
	if(reserveBufferTLV(session,2)== RPROF_STATUS_EXIT)
	{
		goto return_error;
	}
	
	currentSize = session->buffer.bufferSizeToSend;
	
	ptr=(unsigned char*)( (intptr_t)&buffer[0] + currentSize - 2 );

	RPROF_BUFFER_WRITE_VALUE16(ptr, val);
	
	return RPROF_STATUS_OK;

return_error:
	RPROF_PRINT_ERROR(" RProf_formatShortTLV exited - socket error ");
	return RPROF_STATUS_EXIT;
}

static rprof_status RProf_formatIntTLV(rprof_session_t *session,int val)
{
	RPROF_PRINT_DEBUG(" RProf_formatIntTLV entered [session %p] [val %d] ",session,val);

	short currentSize = session->buffer.bufferSizeToSend;
	char * buffer = session->buffer.sendbuffer;
	unsigned char *ptr;
	
	if(reserveBufferTLV(session,4)== RPROF_STATUS_EXIT)
	{
		goto return_error;
	}
	
	currentSize = session->buffer.bufferSizeToSend;
	
	ptr=(unsigned char*)( (intptr_t)&buffer[0] + currentSize - 4 );

	RPROF_BUFFER_WRITE_VALUE32(ptr, val);
	
	return RPROF_STATUS_OK;

return_error:
	RPROF_PRINT_ERROR(" RProf_formatIntTLV exited - ERROR ");
	return RPROF_STATUS_EXIT;
}

static rprof_status RProf_formatTimeTLV(rprof_session_t *session,rprof_time_t val)
{
    short currentSize;
    unsigned char *ptr;
    int minutes = val.minutes;
    unsigned short millis_seconds = val.seconds ;
    millis_seconds = (millis_seconds << 10) + val.millis;
	
    RPROF_PRINT_DEBUG(" RProf_formatTimeTLV entered [session %p] [minutes %d] [sec %d] [milli %d]",session,val.minutes,millis_seconds >> 10,millis_seconds & 0x03FF);
	/*
	 * we reserve the needed length
	 */
	if(reserveBufferTLV(session,4+2)== RPROF_STATUS_EXIT)
	{
		goto return_error;
	}
	
    currentSize = session->buffer.bufferSizeToSend;
    ptr = (unsigned char *)((intptr_t)(session->buffer.sendbuffer) + currentSize - 4 -2);
	
	RPROF_BUFFER_WRITE_VALUE32(ptr, minutes);
	RPROF_BUFFER_WRITE_VALUE16(ptr, millis_seconds);

	return RPROF_STATUS_OK;

return_error:
	RPROF_PRINT_ERROR(" RProf_formatTimeTLV exited - ERROR ");
	return RPROF_STATUS_EXIT;
}


static rprof_status RProf_formatCStringTLV(rprof_session_t *session,char* str)
{
    short len;
    short currentSize;
    unsigned char *ptr;

    RPROF_PRINT_DEBUG(" RProf_formatCStringTLV entered [session %p] [str %s] ",session,str);

	// Get the C string length.
	len = strlen(str);
	
	
	/*
	 * we reserve the needed length
	 */
	if(reserveBufferTLV(session,len+2)== RPROF_STATUS_EXIT)
	{
		goto return_error;
	}
	
	// Compute the pointer in the buffer to receive the C string.
    currentSize = session->buffer.bufferSizeToSend;
    ptr = (unsigned char *)((intptr_t)(session->buffer.sendbuffer) + currentSize - len -2);
	
	/*
	 * Fill the size of the string then the string itself.
	 */
	RPROF_BUFFER_WRITE_VALUE16(ptr, len);
	memcpy((char*)ptr, str,len);

	return RPROF_STATUS_OK;

return_error:
	RPROF_PRINT_ERROR(" RProf_formatCStringTLV exited - ERROR ");
	return RPROF_STATUS_EXIT;
}

/*
 * used when starting a new msg -> type
 */
rprof_status RProf_formatTLV(rprof_session_t *session,short type)
{
	RPROF_PRINT_DEBUG(" RProf_formatTLV entered [session %p] [type %d] ",session,type);

	short currentSize = session->buffer.bufferSizeToSend;
	
	/*
	 * if the buffer is not empty
	 * flush the buffer
	 */
	if(currentSize > 0)
	{
		if(flushTLV(session) == RPROF_STATUS_EXIT)
		{
			goto return_error;
		}
	}
	
	/*
	 * put type and length in the buffer
	 */
	RProf_formatShortTLV(session,type);
	RProf_formatShortTLV(session,0);/*must be inserted at flush*/
	
	if(type == RPROF_END_ID)
	{
		if(flushTLV(session) == RPROF_STATUS_EXIT)
		{
			goto return_error;
		}
	}

	return RPROF_STATUS_OK;

return_error:
	RPROF_PRINT_ERROR(" RProf_formatTLV ERROR ");
	return RPROF_STATUS_EXIT;
}

rprof_status RProf_formatFieldTLV(rprof_session_t *session,char fieldType,void * data)
{
	switch(fieldType)
	{
//	case RPROF_BOOL_TYPE:
//		break;
	case RPROF_CHAR_TYPE:
		return RProf_CharFieldTLV(session,*(char*)(data));
	case RPROF_SHORT_TYPE:
		return RProf_ShortFieldTLV(session,*(short*)(data));
	case RPROF_INT_TYPE:
		return RProf_IntFieldTLV(session,*(int*)(data));
	case RPROF_FLOAT_TYPE:
		return RProf_FloatFieldTLV(session,*(float*)(data));
//	case RPROF_LONG_TYPE:
//		RProf_writeLong(session,*(long*)(data));
//		break;
//	case RPROF_DOUBLE_TYPE:
//		RProf_writeDouble(session,*(double*)(data));
//		break;
	case RPROF_CSTRING_TYPE:
		return RProf_CStringFieldTLV(session,(char*)(data));
	case RPROF_TIME_TYPE:
		return RProf_TimeFieldTLV(session,*(rprof_time_t*)(data));
	case RPROF_ENUM_TYPE:
		return RProf_IntFieldTLV(session,*(int*)(data));
	default:
		RPROF_PRINT_WARNING(" RProf_writeField: type unknown");
		return RPROF_STATUS_NOTAVAILABLE;
	}
}

rprof_status RProf_ShortFieldTLV(rprof_session_t *session,short data)
{
	return RProf_formatShortTLV(session,data);
}

rprof_status RProf_CharFieldTLV(rprof_session_t *session,char data)
{
	return RProf_formatCharTLV(session,data);
}

rprof_status RProf_CStringFieldTLV(rprof_session_t *session,char * data)
{
	return RProf_formatCStringTLV(session,data);
}

rprof_status RProf_TimeFieldTLV(rprof_session_t *session,rprof_time_t data)
{
	return RProf_formatTimeTLV(session,data);
}

rprof_status RProf_IntFieldTLV(rprof_session_t *session,int data)
{
	return RProf_formatIntTLV(session,data);
}

rprof_status RProf_FloatFieldTLV(rprof_session_t *session,float data)
{
	return RProf_formatFloatTLV(session,data);
}


#endif

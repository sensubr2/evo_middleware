/*
 *     Copyright (c) NDS Limited 2005-2010
 *
 *     P R O P R I E T A R Y  & C O N F I D E N T I A L
 *
 *     The copyright of this code and related documentation together with
 *     any other associated intellectual property rights are vested in
 *     NDS Limited and may not be used except in accordance with the terms
 *     of the licence that you have entered into with NDS Limited.
 *     Use of this material without an express licence from NDS Limited
 *     shall be an infringement of copyright and any other intellectual
 *     property rights that may be incorporated with this material.
 *
 *     @author Mazen Tlais
 *
 *     @date 17/04/2012
 */

#ifndef __RPROF_LOCAL_H__
#define __RPROF_LOCAL_H__

typedef enum
{
	RPROF_SESSION_CREATION_OK = 1,
	RPROF_SESSION_CREATION_FAILED,
	RPROF_SESSION_CREATION_REFUSED_MAX_REACHED	
}rprof_session_status_t;

typedef enum
{
	RPROF_SESSION_WAIT = 1,
	RPROF_SESSION_NO_WAIT,
}rprof_session_create_mode_t;

typedef enum
{
	RPROF_OUTPUT_SOCKET=1,
	RPROF_OUTPUT_FILE,
	RPROF_OUTPUT_TERMINAL,
	RPROF_OUTPUT_NAMED_PIPE,	/*local users*/
}rprof_output_id_t;

typedef enum
{
	RPROF_INPUT_SOCKET=1,
	RPROF_INPUT_NAMED_PIPE	/*local users*/
}rprof_input_id_t;

typedef enum
{
	RPROF_SESSION_CLOSED=1
}rprof_cbk_id_t;

typedef struct
{
	char * sendbuffer;/*filled internally*/
	char * recbuffer;/*filled internally*/
	short bufferSizeToSend;/*filled internally*/
	short bufferSizeToRec;/*filled internally*/	
} rprof_buffer_t;

typedef void (*rprof_session_closed_cbk_t)(/*rprof_session_t*/void * session,int id);

typedef struct
{
	int sessionStatus;/*0 free ---  1 busy*/
	rprof_buffer_t buffer;/*filled internally*/
	
	rprof_output_id_t outputID;
	rprof_input_id_t inputID;
	rprof_session_closed_cbk_t cbk;

	union 
	{
		int socket;
		char * fileName;
		int fd;
	} output;
	
	union 
	{
		int socket;
		int fd;
	} input;
	
} rprof_session_t;

/*for local users only
 * remote users are managed by the RProf_Native_Init
 * */
rprof_session_status_t RPROF_SESSION_CreateRProfProfiler(rprof_session_t *session,rprof_session_create_mode_t flag);

rprof_status RPROF_MEMORY_get(rprof_session_t * session);

rprof_status RPROF_MEMORY_getFields(rprof_session_t * session);

rprof_status RPROF_MEMORY_getKey(rprof_session_t * session);


#endif

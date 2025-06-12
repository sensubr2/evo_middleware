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
 *     @date 02/05/2012
 */

#ifndef __RPROF_CAPS_H__
#define __RPROF_CAPS_H__

#include <RProfLocal.h>
#include <RProfTypes.h>

#define RPROF_END_ID 100

#define RPROF_CAPS_MSG_ID 101

/*until 110 for system communication*/

#define RPROF_MEMORY_FIELDS_ID 110

#define RPROF_MEMORY_MSG_ID 111

#define RPROF_MEMORY_KEY_ID 112

/*until 120 for memory*/

#define RPROF_TIME_MSG_ID 120

/*until 125 for time*/

typedef struct
{
	short msgId;
	char * name;
	char * version;
}rprof_caps_field_t;

rprof_status RPROF_CAPS_get(rprof_session_t * session);



#endif

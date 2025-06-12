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

#ifndef __RPROF_TLV_H__
#define __RPROF_TLV_H__

#include <RProf.h>
#include <RProfLocal.h>
#include <RProfTypes.h>


rprof_status RProf_readTLV(rprof_session_t *session,short *type,short *length);

rprof_status RProf_formatTLV(rprof_session_t *session,short type);

/*
You must take care when uing this function. The filled data must be of the same type idetified within
fieldType. If no, memory corruptions and errors may appear. 
*/
rprof_status RProf_formatFieldTLV(rprof_session_t *session,char fieldType,void * data);

rprof_status RProf_ShortFieldTLV(rprof_session_t *session,short data);

rprof_status RProf_CharFieldTLV(rprof_session_t *session,char data);

rprof_status RProf_CStringFieldTLV(rprof_session_t *session,char * data);

rprof_status RProf_TimeFieldTLV(rprof_session_t *session,rprof_time_t data);

rprof_status RProf_IntFieldTLV(rprof_session_t *session,int data);

rprof_status RProf_FloatFieldTLV(rprof_session_t *session,float data);

#endif

/*
Copyright (c) NDS Limited 2012

P R O P R I E T A R Y & C O N F I D E N T I A L

The copyright of this code and related documentation together with
any other associated intellectual property rights are vested in
NDS Limited and may not be used except in accordance with the terms
of the licence that you have entered into with NDS Limited.
Use of this material without an express licence from NDS Limited
shall be an infringement of copyright and any other intellectual
property rights that may be incorporated with this material.
*/


#define X_NDS_COM_RESET_EVENT (CWMP_EVENT_CODE_METHOD_PREFIX+100)
#define X_NDS_COM_UNEXPECTED_SHUTDOWN_EVENT (CWMP_EVENT_CODE_METHOD_PREFIX+101)

void *X_NDS_COM_RESET_Handler(void *context, xml_t **args,cwmp_session_t *sess);
	

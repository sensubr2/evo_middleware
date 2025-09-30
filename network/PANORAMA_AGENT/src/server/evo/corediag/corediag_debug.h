/*
Copyright (c) NDS Limited 2009

P R O P R I E T A R Y & C O N F I D E N T I A L

The copyright of this code and related documentation together with
any other associated intellectual property rights are vested in
NDS Limited and may not be used except in accordance with the terms
of the licence that you have entered into with NDS Limited.
Use of this material without an express licence from NDS Limited
shall be an infringement of copyright and any other intellectual
property rights that may be incorporated with this material.
*/
#ifndef COREDIAG_DEBUG_H
#define COREDIAG_DEBUG_H

char f_entry_function_name[100];

char f_func_exit_status[100];

char f_error_msg[255];

#define COREDIAG_MSG_ENTRY( __FUNC_NAME__ ) //sprintf(f_entry_function_name, "Entering %s", __FUNC_NAME__);printf("%s\n", f_entry_function_name)

#define COREDIAG_MSG_EXIT(  __FUNC_NAME__ , __EXIT_STATUS__ ) //sprintf(f_func_exit_status, "%s Exit status:%u", __FUNC_NAME__, __EXIT_STATUS__); printf("%s\n", f_func_exit_status)

#define COREDIAG_ERR_SEVERE( __ERR_MSG__ ) //sprintf(f_error_msg, "%s:%d::%s", f_entry_function_name, __LINE__,  __ERR_MSG__ ); printf("%s\n", f_error_msg)


#define COREDIAG_FUNCTION_ENTRY( __FUNC_NAME__ ) //sprintf(f_entry_function_name, "%s", __FUNC_NAME__);printf("%s\n", f_entry_function_name)

#define COREDIAG_FUNCTION_EXIT( __FUNC_NAME__, __EXIT_STATUS__ ) //sprintf(f_func_exit_status, "%s Exit status:%x", __FUNC_NAME__, __EXIT_STATUS__); printf("%s\n", f_func_exit_status)

#define COREDIAG_MESSAGE_ERROR( __ERR_MSG__ ) //sprintf(f_error_msg, "%s:%d::%s", f_entry_function_name, __LINE__,  __ERR_MSG__ ); printf("%s\n", f_error_msg)


#define COREDIAG_LOG(msg) //printf("%s\n",msg)
#define ERROR_LOG(msg) //printf("%s\n",msg)
#define COREDIAG_MESSAGE_LOG(msg) //printf("%s\n",msg)
#define COREDIAG_MESSAGE_LOG1(msg,u1) //printf("%s,%u\n",msg,u1)
#ifdef COREDIAG_DEBUG

#include  "corediag_internal.h"
void dump_param_list( COREDIAG_LIST_TYPES list_type );
#endif

#endif

/*****************************************************************************
*  Copyright (c) 2014 : Cisco Ltd
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name          :  Core version 4.0
*  Task/Module Name  :  ipdebug
*  File Name          	 :  socket_async_interface.h
*  Author          	  	     :  
*  Originated    	         :
*  Description   	         :  
******************************************************************************/
#ifndef SOCKET_ASYNC_INTERFACE_H
#define SOCKET_ASYNC_INTERFACE_H

/*API Argument Types*/
#define IN  
#define OUT

/*API Status Return Types*/
typedef enum _accept_async_status
{
    ACCEPT_ASYNC_NOT_OK = 0,
    ACCEPT_ASYNC_OK
}ACCEPT_ASYNC_STATUS;

/*Async Accept socket callback notify function pointer prototype*/
typedef void (* fp_observer_callback)(int client_socket_id);

/*Accept system call handling in async mode*/
ACCEPT_ASYNC_STATUS accept_async(IN int server_socket_id, IN fp_observer_callback p_observer_callback);

#endif /*SOCKET_ASYNC_INTERFACE_H*/

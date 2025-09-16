/*****************************************************************************\
  Copyright (C) 2003  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  \Implementation details:

 
  ===========================================================================
   File name: xapp_remote.c    Author: agrossma  Date: 02/08/07

\*****************************************************************************/


/*****************************************************************************\
  \Include files
\*****************************************************************************/

#include "xapp.h"
#include <winsock2.h>
#include <ws2tcpip.h>
#include <stdlib.h>
#include <stdio.h>



/*****************************************************************************\
  \Variables
\*****************************************************************************/
    
int script_to_run=0;
int xapp_state = NONE;
SOCKET connect_socket=INVALID_SOCKET;
XBOOL xprocess_connected = XFALSE;

XULONG xprocess_communication_handle = -1 ; 
int xprocess_handle = -1 ; 

/*****************************************************************************\
  \Private functions definitions
\*****************************************************************************/
XSTATUS XAPP_XProcessCommunication (  );
XSTATUS XAPP_ScriptProcess (  ) ;
XSTATUS parse_recv_msg ( char *recvbuf );

/*****************************************************************************\
  \Definitions
\*****************************************************************************/
#define DEFAULT_BUFLEN 512


/*****************************************************************************/
/* General definitions section */


/*===========================================================================*/
/* XAPP Remote functions section */
/*===========================================================================*/
XSTATUS XAPP_REMOTE_InitXProcessComm (  )  
/*!<
  \Description: 
  \Parameters:
      \-             
  \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  	
\*===========================================================================*/
{

	xprocess_handle = X_NDS_OS_CreateProcess ( "Process_communication", 
							  XAPP_XProcessCommunication, 
							  X_NDS_OS_PRIORITY_71, 
							  10000, 
							  40, 
							  XAPP_MAX_MSG, 
							  &xprocess_communication_handle ) ;

	return XSTATUS_OK;

}

/*===========================================================================*/
XSTATUS XAPP_XProcessCommunication (  )  
/*!<
  \Description: local host, port 42000
  \Parameters:
      \-             
  \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  	
\*===========================================================================*/
{
	XULONG last_error = 0;
	WSADATA wsaData;

	int iResult;
	static struct sockaddr_in   server_address;
    static int addr_len = sizeof(struct sockaddr_in);
	XSTATUS status= XSTATUS_OK;
	int bytes_sent;
	char msg[XAPP_MAX_MSG] ;
	int pid = getpid ();
	
	//Initialize Winsock
	iResult = WSAStartup( MAKEWORD(2,2), &wsaData );
    if ( iResult != NO_ERROR )
	{
		XAPP_Debug (XSTATUS_ERROR, "XAPP_XProcessCommunication: WSAStartup failed: %d", iResult);
        return XSTATUS_ERROR;
	}

	//Create a Socket for the Client for connecting to server
	connect_socket = socket( AF_INET, SOCK_DGRAM, IPPROTO_UDP );
    if ( connect_socket == INVALID_SOCKET ) 
    {   
        last_error = WSAGetLastError();
        WSACleanup();
		XAPP_Debug(XSTATUS_ERROR, "XAPP_XProcessCommunication: socket failed %d ",last_error);
        return XSTATUS_ERROR;
    }

	server_address.sin_family = AF_INET;
    server_address.sin_addr.s_addr = inet_addr(LOCAL_HOST);
    server_address.sin_port = htons(PROCESS_PORT);

	iResult = SOCKET_ERROR;
	while (iResult == SOCKET_ERROR) //wait until the server (xprocess) is up 
	{
		iResult = connect (connect_socket, (SOCKADDR*)&server_address, sizeof(server_address));

		/*if (iResult == SOCKET_ERROR)
		{   
			last_error = WSAGetLastError();
			WSACleanup();
			XAPP_Debug(XSTATUS_ERROR, "XAPP_XProcessCommunication: connect failed %d ",last_error);
			return XSTATUS_ERROR;
		}*/
	}
	//XAPP_Debug(XSTATUS_OK, "XAPP_XProcessCommunication: connect passed");

 	while (1)
	{
		//msg: STB IP, STB_communication_port,Monitor_Port,Status,PID,Script_Set-Script_Name,Xapp_Log_port
		if (xapp_state == PROCESSING)
			sprintf_s (msg ,sizeof (msg), "%s,%d,%d,%d,%d,%s-%s,%d", stb_ip, stb_com_port, monitor_port,xapp_state, pid, curr_running_set, curr_running_script, xapp_log_port);
		else
			sprintf_s (msg ,sizeof (msg), "%s,%d,%d,%d,%d,,%d", stb_ip, stb_com_port, monitor_port, xapp_state, pid, xapp_log_port);
#if defined (HEARTBEAT_ON) 
		XAPP_Debug (XSTATUS_OK, "Sending Heartbeat: %s", msg);
#endif //HEARTBEAT_ON
		
		bytes_sent = send(connect_socket,msg,(int)strlen(msg),0);
		
		//Notify Xprocess that a script finished running
		if (script_ended_flag)
		{
			sprintf_s (msg ,sizeof (msg), "UPDATE,%s,%s",script_ended_name, script_ended_path );
#if defined (HEARTBEAT_ON) 
			XAPP_Debug (XSTATUS_OK, "%s", msg);
#endif //HEARTBEAT_ON
			bytes_sent = send(connect_socket,msg,(int)strlen(msg),0);
			script_ended_flag=XFALSE;
		}
		
		Sleep (3000); //send heart bits every 3 sec.
	}

	return status ;
}

/*===========================================================================*/
XSTATUS XAPP_REMOTE_CloseXProcessComm (  ) 
/*!<
  \Description: 
  \Parameters:
      \-  None        
  \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  	
\*===========================================================================*/
{
    int err_code;

	if ( connect_socket != INVALID_SOCKET )
	{
		err_code= shutdown(connect_socket, 2); //2 = Stop both reception and transmission
	
		if ( err_code < 0 ) 
		{   
			WSACleanup();
			XAPP_Debug(XSTATUS_ERROR, "shutdown() of XProcessCommunication failed %d ",WSAGetLastError());
			return XSTATUS_ERROR;
		}
	}

	return XSTATUS_OK;
}







/*****************************************************************************
*  Copyright (c) 2000  : NDS - News Digital Systems
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in News Digital Systems Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        : XTV Harmonizer
*  Task/Module Name    :
*  File Name           : PCcomGlue.cpp
*  Author              : Shlomo Waksman
*  Originated          : 30/07/01 
*
*  Description         : This file init the serial port of the PC. Contains the funtions that 
*					   : interface with the COM drivers. The API used is the windows API for the COM 
*					   : ports. The length of the messages is 256 bytes + 5*4 bytes header
*					   : + 4 bytes to confirm harmonizer message.
*					   :			
*					   : The communication module was developed for the Harmonizer tool(RASP/XTVFS), but it is 
*					   : a general module that gives the ability to comunicate the Target(IRD) and the
*					   : Host (PC).
*                      :
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision: 8 $$Author: Swaksman $$Date: 11/19/03 4:47p $
*
******************************************************************************/

/****************************************************************
*							VSS									*
*****************************************************************
*$Archive: /XTV/XTVHarmonizer/UserInterface/Communication.dll/SRC/PCcomGlue.cpp $Author: SWaksman
*$Date: 11/19/03 4:47p $Modtime:
*$Revision: 8 $Workfile:
*$History: PCcomGlue.cpp $ 	File history, VSS format
 * 
 * *****************  Version 8  *****************
 * User: Swaksman     Date: 11/19/03   Time: 4:47p
 * Updated in $/XTV/XTVHarmonizer/UserInterface/Communication.dll/SRC
 * 
 * *****************  Version 7  *****************
 * User: Swaksman     Date: 10/28/03   Time: 1:00p
 * Updated in $/XTV/XTVHarmonizer/UserInterface/Communication.dll/SRC
 * Set the com port to be able to use any com port number instead of 1-4.
 * 
 * *****************  Version 6  *****************
 * User: Swaksman     Date: 8/23/02    Time: 11:32a
 * Updated in $/XTV/XTVHarmonizer/UserInterface/GUI/MFC/COMMUNICATION.DLL/SRC
 * Add port read write buffer size.
 * 
 * *****************  Version 5  *****************
 * User: Swaksman     Date: 11/14/01   Time: 1:47p
 * Updated in $/XTV/XTVHarmonizer/UserInterface/GUI/MFC/COMMUNICATION.DLL/SRC
 * Set file headers to fit VSS.
*/

#include "stdafx.h"
#include <stdlib.h>
#include <string.h>
#include <stdio.h>



static int      com_port;
static void     *HWsemaphore;

static HANDLE hCom = NULL;
const HANDLE getHCOM(){return hCom;}

//message_item msg_struct;
COMMTIMEOUTS ctimeouts;
LPCOMMTIMEOUTS lpctimeouts;

/*****************************************************************************\
  \Constants
\*****************************************************************************/
//#define RPC_PROTO_REMOTE_IP		"10.63.56.33"
#define RPC_PROTO_PORT			20043
//#define XCOMDBG
#define XCOMDBG(x) printf x
/*****************************************************************************\
  \Variables
\*****************************************************************************/
static  SOCKET    g_socket;
static  long      g_session_id = 0;
typedef int       XTVCOMSTATUS;
static  int       commByIp = 1;
static char       ipTarget[20];

XTVCOMSTATUS setTargetIPAddress(char *ip)
{
	strcpy(ipTarget,ip);
	commByIp = 1;
	if (hCom && hCom!=INVALID_HANDLE_VALUE)
      CloseHandle(hCom); //ilya tried to omit this caused an assert in COM_init which also closes this handle
	//WSACleanup();
	return (COM_init());
}

void setComPort(int ComPort)
{
	com_port=ComPort;
	commByIp = 0;
	if (g_socket)
            closesocket(g_socket); 
}

XTVCOMSTATUS COM_init(void){
  DCB dcb;
  char portName[20];
  char *pcCommPort;
  BOOL fSuccess;
  COMMPROP MyCommProp;
  WSADATA	        wsaData;		
  struct sockaddr_in	service_address;
#ifdef SOCKET_GLUE_SERVER
  struct sockaddr_in	client_address;
  SOCKET		server_listen_socket;
  int			client_address_size;
#endif
  unsigned long		last_error = 0;
  int mode = 1; /* non zero value is non - blocking */
  int i    = 0;
  static int WSAinit = 0;
  
  if (g_socket && g_socket!=INVALID_SOCKET)
	closesocket(g_socket);
  if (commByIp && ipTarget[0]!=48 /*'0'*/)
  {
/*	    
		if (NDS_OS_CreateSemaphore(&HWsemaphore, 0) != NDS_OS_STATUS_OK){
			return(XTVCOM_FAILURE);
		}
		if (NDS_OS_ReleaseSemaphore(HWsemaphore) != NDS_OS_STATUS_OK){
			return(XTVCOM_FAILURE);
		}
*/
//		WSACleanup( );

		if (!WSAinit)
		{
			int iResult = WSAStartup( MAKEWORD(2,2), &wsaData );
			if ( iResult != NO_ERROR )
				return (X_ERROR);
			WSAinit = 1;
		}
		else
		{
			//WSACleanup( );
		}

		service_address.sin_family = AF_INET;
		service_address.sin_port = htons(RPC_PROTO_PORT);
		
		
	#ifdef SOCKET_GLUE_CLIENT
		/*
			if it's a client we must explicitly create the socket
			we're going to use
		*/

		g_socket = socket( AF_INET, SOCK_STREAM, IPPROTO_TCP );

		if ( g_socket == INVALID_SOCKET ) {
			last_error = WSAGetLastError();
			//WSACleanup();
			
			//g_socket = 0;
			XCOMDBG ((" SOCKET_GLUE_CLIENT socket() failed %d", last_error));
			return X_ERROR;
		}

		service_address.sin_addr.s_addr = inet_addr(ipTarget);
		if(connect(g_socket, (struct sockaddr*)&service_address, sizeof(service_address))<0) {
			last_error = WSAGetLastError();
			WSACleanup();
			//g_socket = 0;
			XCOMDBG ((" SOCKET_GLUE_CLIENT connect() failed: %d ", last_error));
			return X_ERROR;
		}
		ioctlsocket(g_socket, FIONBIO, (u_long FAR*) &mode);
		last_error = WSAGetLastError();

	#elif defined SOCKET_GLUE_SERVER

		service_address.sin_addr.s_addr=htonl(INADDR_ANY);

		server_listen_socket = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
		if ( server_listen_socket == INVALID_SOCKET ) {
			last_error = WSAGetLastError();
			WSACleanup();
			XCOMDBG (" SOCKET_GLUE_SERVER socket() failed ");
			return X_ERROR;
		}

		if(bind(server_listen_socket, (struct sockaddr*)&service_address, sizeof(service_address))<0) {
			last_error = WSAGetLastError();
			WSACleanup();
			XCOMDBG (" SOCKET_GLUE_SERVER bind() failed ");
			return X_ERROR;
		}
		if(listen(server_listen_socket, 5)<0) {
			last_error = WSAGetLastError();
			WSACleanup();
			XCOMDBG (" SOCKET_GLUE_SERVER listen() failed ");
			return X_ERROR;
		}
		/*
			if it's a server we get the socket we're going to use
			from the system call accept()
		*/
		client_address_size = sizeof(client_address);
		g_socket = accept(server_listen_socket, (struct sockaddr*)&client_address,& client_address_size);
		if(g_socket < 0)
		{
			last_error = WSAGetLastError();
			WSACleanup();
			XCOMDBG (" SOCKET_GLUE_SERVER accept() failed ");
			return X_ERROR;
		}
		ioctlsocket(g_socket, FIONBIO, (u_long FAR*) &mode);
		last_error = WSAGetLastError();
	#else

	#error "SOCKET_GLUE_SERVER or SOCKET_GLUE_CLIENT must be defined!"

	#endif
	/* If mode != 0, non-blocking mode is enabled */
        return (XTVCOM_SUCCESS);
  }
  else
  {

	  sprintf(portName,"COM%d",com_port);
	  pcCommPort=portName;
	  /*if (com_port==1)
		  pcCommPort = "COM1";
	  else if(com_port==2)
		  pcCommPort = "COM2";
	  else if(com_port==3)
		  pcCommPort = "COM3";
	  else if(com_port==4)
		  pcCommPort = "COM4";
	  else
		  return (XTVCOM_FAILURE);*/

	  hCom = CreateFile( pcCommPort,
						 GENERIC_READ | GENERIC_WRITE,
						 0,				/* comm devices must be opened w/exclusive-access */
						 NULL,			/* no security attributes						  */
						 OPEN_EXISTING, /* comm devices must use OPEN_EXISTING			  */
						 0,				/* not overlapped I/O							  */
						 NULL			/* hTemplate must be NULL for comm devices		  */
						 );

	  if (hCom == INVALID_HANDLE_VALUE){
		return (XTVCOM_FAILURE);
	  }
	  fSuccess =GetCommProperties(hCom,&MyCommProp);
	  fSuccess = SetupComm(hCom,20000,20000);
	  if (!fSuccess)
		  return 1;
	  fSuccess =GetCommProperties(hCom,&MyCommProp);
	  /* We will build on the current configuration, and skip setting the size
		 of the input and output buffers with SetupComm.								  */

	  fSuccess = GetCommState(hCom, &dcb);

	  if (!fSuccess){
		return (XTVCOM_FAILURE);
	  }

	  /* Fill in the DCB: baud=57,600 bps, 8 data bits, no parity, and 1 stop bit.		  */

	  dcb.BaudRate = CBR_57600;			/* set the baud rate							  */
	  dcb.ByteSize = 8;					/* data size, xmit, and rcv						  */
	  dcb.Parity = NOPARITY;			/* no parity bit								  */
	  dcb.StopBits = ONESTOPBIT;		/* one stop bit									  */

	  fSuccess = SetCommState(hCom, &dcb);
	  if (!fSuccess){
		return (XTVCOM_FAILURE);
	  }
  
	  if (NDS_OS_CreateSemaphore(&HWsemaphore, 0) != NDS_OS_STATUS_OK){
		return(XTVCOM_FAILURE);
	  }
	  if (NDS_OS_ReleaseSemaphore(HWsemaphore) != NDS_OS_STATUS_OK){
		return(XTVCOM_FAILURE);
	  }
  
	  PurgeComm (hCom, PURGE_TXABORT | PURGE_RXABORT |
					   PURGE_TXCLEAR | PURGE_RXCLEAR ) ;
  
	  ctimeouts.ReadIntervalTimeout=MAXDWORD;
	  ctimeouts.ReadTotalTimeoutConstant=2000;
	  ctimeouts.ReadTotalTimeoutMultiplier=2;
	  ctimeouts.WriteTotalTimeoutConstant=2000;
	  ctimeouts.WriteTotalTimeoutMultiplier=10;
	  lpctimeouts=&ctimeouts;
	  SetCommTimeouts(hCom,lpctimeouts);

	  fSuccess = GetCommState(hCom, &dcb);
  
	  if (!fSuccess){
		return (XTVCOM_FAILURE);
	  }
  
	  return (XTVCOM_SUCCESS);
  }
}

int PortChange(void)
{
  DCB dcb;
  char portName[20];
  char *pcCommPort;
  BOOL fSuccess;

  if (commByIp)
  {
      return 0;
  }
  else
  {
	  CloseHandle(hCom);

	  sprintf(portName,"COM%d",com_port);
	  pcCommPort=portName;
	  /*if (com_port==1)
		  pcCommPort = "COM1";
	  else if(com_port==2)
		  pcCommPort = "COM2";
	  else if(com_port==3)
		  pcCommPort = "COM3";
	  else if(com_port==4)
		  pcCommPort = "COM4";
	  else
		  return 1;*/

	  hCom = CreateFile( pcCommPort,
						 GENERIC_READ | GENERIC_WRITE,
						 0,				/* comm devices must be opened w/exclusive-access */
						 NULL,			/* no security attributes						  */
						 OPEN_EXISTING, /* comm devices must use OPEN_EXISTING			  */
						 0,				/* not overlapped I/O							  */
						 NULL			/* hTemplate must be NULL for comm devices		  */
						 );

	  if (hCom == INVALID_HANDLE_VALUE){
		return 1;
	  }
	  /* We will build on the current configuration, and skip setting the size
		 of the input and output buffers with SetupComm.								  */

	  fSuccess = GetCommState(hCom, &dcb);

	  if (!fSuccess)
		  return 1;

	  /* Fill in the DCB: baud=57,600 bps, 8 data bits, no parity, and 1 stop bit.		  */

	  dcb.BaudRate = CBR_57600;			/* set the baud rate							  */
	  dcb.ByteSize = 8;					/* data size, xmit, and rcv						  */
	  dcb.Parity = NOPARITY;			/* no parity bit								  */
	  dcb.StopBits = ONESTOPBIT;		/* one stop bit									  */

	  fSuccess = SetCommState(hCom, &dcb);
	  if (!fSuccess)
		  return 1;
	  PurgeComm (hCom, PURGE_TXABORT | PURGE_RXABORT |
					   PURGE_TXCLEAR | PURGE_RXCLEAR ) ;
  
	  ctimeouts.ReadIntervalTimeout=MAXDWORD;
	  ctimeouts.ReadTotalTimeoutConstant=2000;
	  ctimeouts.ReadTotalTimeoutMultiplier=2;
	  ctimeouts.WriteTotalTimeoutConstant=2000;
	  ctimeouts.WriteTotalTimeoutMultiplier=10;
	  lpctimeouts=&ctimeouts;
	  SetCommTimeouts(hCom,lpctimeouts);

	  fSuccess = GetCommState(hCom, &dcb);
  
	  if (!fSuccess)
		  return 1;
	  fSuccess = SetupComm(hCom,20000,20000);
	  if (!fSuccess)
		  return 1;
	  return 0;
  }
}

XTVCOMSTATUS NDS_SendCOMmsg(XULONG app_id, XULONG length, XULONG add1, XULONG add2, XULONG counter, XUCHAR *data)
{
	XUCHAR   msg[4];
	XUCHAR   msg_data[MSG_LEN + 5*4];
//	LPSTR   msg_pointer;
	DWORD   written_bytes;
//	DWORD   	 read_bytes;
	BOOL    boolwrite;
//	BOOL	boolread;
	DWORD dwCommEvent;
	int i,dw;
	int bytesSent;
	unsigned long last_error;
	
	written_bytes = NULL;
	memset(msg,'*',/*(MSG_LEN + 5)*4+*/4);
	msg[0]='h';
	msg[1]='a';
	msg[2]='r';
	msg[3]='m';

	for(dw=0;dw<4;dw++)
	{
		msg_data[dw+0] =(XUCHAR) (app_id>>(3-dw)*8)&0x000000ff;
		msg_data[dw+4] =(XUCHAR) (length>>(3-dw)*8)&0x000000ff;
		msg_data[dw+8] =(XUCHAR) (add1>>(3-dw)*8)&0x000000ff;
		msg_data[dw+12] =(XUCHAR) (add2>>(3-dw)*8)&0x000000ff;
		msg_data[dw+16] =(XUCHAR) (counter>>(3-dw)*8)&0x000000ff;
	}
	

/*	for (i=0; i<(int)(length); i++)
	{
		for(dw=0;dw<4;dw++)
		{
			msg_data[dw+20+i*4] =(XUCHAR) (data[i]>>(3-dw)*8)&0x000000ff;
		}
	
	}*/
	for (i=0; i<(int)(length); i++)
	{
			msg_data[20+i] =data[i];
	}

//	msg_pointer = (char*)msg;

	if (commByIp)
	{
		bytesSent = send( g_socket, (char*)msg_data, MSG_LEN + 5*sizeof(XULONG) , 0 );
		last_error = WSAGetLastError();
		if (bytesSent == SOCKET_ERROR) {
			g_socket = 0;
			return XTVCOM_FAILURE;
		}
		else
			return XTVCOM_SUCCESS;
	}
	else
	{
		if (NDS_OS_RequestSemaphore(HWsemaphore) != NDS_OS_STATUS_OK){
			return(XTVCOM_FAILURE);
		}
	//===========================In The Semaphor=====================================

	//----------------------Writing to debug window------------------------
	/*	sprintf (strtolog,"GOT INTO SEM WRITE DATA = %s\n",(char*)data);
		OutputDebugString (strtolog);*/

	//----------------------Writing to log------------------------


		if (!SetCommMask(hCom, EV_TXEMPTY| EV_CTS| EV_DSR ))
		  // Error setting communications mask
			exit(1);

		boolwrite = WriteFile(hCom, msg/*_pointer*/, /*MSG_LEN + 5+*/4, &written_bytes, NULL);
	//	NDS_OS_Time_Delay (100);
		boolwrite = WriteFile(hCom, (char*)msg_data/*_pointer*/,MSG_LEN /*length*/ + 5*sizeof(XULONG), &written_bytes, NULL);
		if(!boolwrite ||  MSG_LEN /*length*/ + 5*sizeof(XULONG)  != written_bytes)
				exit(1);
		FlushFileBuffers(hCom);

		

   

	   if (!WaitCommEvent(hCom, &dwCommEvent, NULL))
		  // An error occurred waiting for the event.
		  exit(1);
   


	//================================================================================

		if (NDS_OS_ReleaseSemaphore(HWsemaphore) != NDS_OS_STATUS_OK){
			return(XTVCOM_FAILURE);
		}
	//	SEND_DBNLog_MsgARGS(10,3,"Send msg[0]=%c msg[1]=%c msg[2]=%c.",msg[0],msg[1],msg[2]);
	//----------------------Writing to debug window------------------------
	//	sprintf (strtolog,"GOT OUT FROM SEM WRITE\n");
	//	OutputDebugString (strtolog);

	//----------------------Writing to log------------------------

		
		if (boolwrite != 0)
			return XTVCOM_SUCCESS;
		return XTVCOM_FAILURE;
	}
}

XTVCOMSTATUS NDS_GetCOMmsg(XUCHAR *msg)
{
	
	//XUCHAR   in_msg[MSG_LEN + 5*4];
	//XULONG   msg_length;
	//unsigned char *msgPtr=(unsigned char*)in_msg;
	unsigned char header[5];
	unsigned char in_header[5];
	int cur_head_byte;
	BOOL	boolread;
	DWORD   	 read_bytes;
	//int          dw;
	XULONG			read_bytes_counter;
	int			read_flag;
	int rest=0;
	unsigned char syncrobyte;
	syncrobyte=0;
	read_bytes=0;
	cur_head_byte=0;
	int             bytesGot;
	unsigned long	last_error;
	
	sprintf((char*)header,"harm");
	/*for (i=0;i<MSG_LEN + 5; i++){
		in_msg[i] = '*';
	}*/
	

	if (commByIp)
	{
	
		bytesGot = recv(g_socket, (char*)msg, MSG_LEN + 5*sizeof(XULONG), 0);
		last_error = WSAGetLastError();
		if (SOCKET_ERROR == bytesGot)
		{
			 /*	non blocking socket will return WSAEWOULDBLOCK when
				the socket buffer is empty */
			 while (last_error == WSAEWOULDBLOCK)
			 {
			 /* wait a bit. this also allows the RT scheduler to kick in */
			 NDS_OS_Time_Delay (NDS_OS_Time_Tick_Per_Sec() / 100 );
			 bytesGot = recv(g_socket, (char*)msg, MSG_LEN + 5*sizeof(XULONG), 0);
			 last_error = WSAGetLastError();
			 }
		 }
			 
#ifdef SOCKET_GLUE_SERVER
			/*
			if the connection was reset it might due to the client
			has crashed.. so we want to re-establish the TCP connection
			*/
		 if (WSAECONNRESET == last_error) {
			 WSACleanup();
			 COM_init();
			 /* we cant just return error as the 'receive thread' will die.
				so we just call ourselves back, hoping we won't get
				into endless recursion
			 */
			 return NDS_GetCOMmsg (msg);
		 }
#endif		

	return XTVCOM_SUCCESS;		
	}
	else
	{
		if (NDS_OS_RequestSemaphore(HWsemaphore) != NDS_OS_STATUS_OK){
			return(XTVCOM_FAILURE);
		}
	//===========================In The Semaphor====================================

		FlushFileBuffers(hCom);
		do{
			boolread = ReadFile(hCom, &in_header[0], 1, &read_bytes, NULL);
			syncrobyte=in_header[0];
			if((read_bytes == 1)&&syncrobyte == header[cur_head_byte])
			{
			//	SEND_DBNLog_MsgARGS(10,3,"syncrobyte=%c.",syncrobyte);
				cur_head_byte++;
			}
			else if(read_bytes == 1)	/*We have got just part of the 'xtv'.*/
			{
			//	SEND_DBNLog_MsgARGS(1,3,"syncrobyte=%c.",syncrobyte);
				cur_head_byte=0;
			}
			else
				NDS_OS_Time_Delay (10);
		}while ((read_bytes == 1) && cur_head_byte != 4 && !commByIp);
		read_bytes_counter=0;
		read_flag=1;
		boolread=0;
		if(cur_head_byte == 4)
		{
			do
			{		
				boolread = ReadFile(hCom,&msg[read_bytes_counter],(unsigned long)(MSG_LEN+ 5*sizeof(XULONG) - read_bytes_counter), &read_bytes, NULL);
				if (boolread && read_bytes)
				{
					read_flag=1;
					read_bytes_counter=read_bytes_counter+read_bytes;

					//SEND_DBNLog_MsgARGS(1,3,"in_msg %d %d %d %d %d read_bytes=%d.",in_msg[0],in_msg[1],in_msg[2],in_msg[3],in_msg[4],read_bytes);
				}
			}while((read_bytes_counter<MSG_LEN+5*sizeof(XULONG)) && read_flag && !commByIp);
	/*		msg_length=0;
			for(dw=0;dw<4;dw++)
			{
				msg_length+=in_msg[4+dw]<<(3-dw)*8;
			}
			
			while(read_bytes_counter<msg_length+5*sizeof(XULONG))
			{
				boolread = ReadFile(hCom,&in_msg[read_bytes_counter], msg_length +5*sizeof(XULONG)- read_bytes_counter, &read_bytes, NULL);
				if (boolread && read_bytes)
					read_bytes_counter=read_bytes_counter+read_bytes;
			}	*/		
		}

		if((read_bytes_counter!=MSG_LEN + 5*sizeof(XULONG)) && (read_bytes_counter>1) && !commByIp)
			exit(1);

	//================================================================================
		
		if (NDS_OS_ReleaseSemaphore(HWsemaphore) != NDS_OS_STATUS_OK){
			return(XTVCOM_FAILURE);
		}



		if (read_bytes == 0){
			return(XTVCOM_FAILURE);
		}
		
		if (boolread == 0)
			return XTVCOM_FAILURE;
		
	/*	if(msg_length%sizeof(XULONG))rest=1;
		for (i=0;i<(int)(msg_length/sizeof(XULONG)+rest+ 5); i++){
			msg[i]=0;
			for(dw=0;dw<4;dw++)
			{
				msg[i]+=in_msg[4*i+dw]<<(3-dw)*8;
			}
		}
	*/
	/*	for (i=0;i<(int)(msg_length+ 20); i++)
		{
				msg[i]=in_msg[i];
		}*/
	//----------------------Writing to log------------------------
	//	SEND_DBNLog_MsgARGS(10,3,"read read_bytes=%d action=%d add1=%d length= %d ,msg=%s .",read_bytes,(int)msg[0],(int)msg[2],(int)msg[1],&msg[5]);



	//----------------------Writing to debug window------------------------
	//	sprintf(strtolog,"read read_bytes=%d length= %d ,msg=%s \n",read_bytes,(int)msg[1],&msg[5]);
	//	OutputDebugString (strtolog);

	//----------------------Writing to log------------------------



	//	SEND_DBNLog_MsgARGS(10,3,"End of GetMessage.");
		return XTVCOM_SUCCESS;
	}
}

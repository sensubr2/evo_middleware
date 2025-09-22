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
*  File Name           : DataTransferSocketThread.cpp
*  Author              : Shlomo Waksman
*  Originated          : 30/07/01 
*
*  Description         : This file is the parser of the socket for file transferring master.
*					   : Responsable to manage file transferring over Tcp/Ip protocol.
*					   :			
*					   : The communication module was developed for the Harmonizer tool(RASP/XTVFS), but it is 
*					   : a general module that gives the ability to comunicate the Target(IRD) and the
*					   : Host (PC).
*                      :
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision: 1 $$Author: Obental $$Date: 7/20/05 9:01p $
*
******************************************************************************/
  
#include "stdafx.h"
#include "Sock.h"
#include "PCfileconfig.h"
#include <stdio.h>
#include <stdlib.h>
#include <winsock.h>
#include <sys/stat.h>
#include <fcntl.h>



//#include <conio.h>


extern NDS_OS_MAIN_FUNCTION			SocketListenerClientTask;

extern NDS_HANDLE						SocketTask_handle;




int IsServerUp=0;

SOCKET ServerSock = INVALID_SOCKET;		/* Socket bound to the server. */

static char localfilepath[100],distantfilepath[100];
void setTransferFilePath(char *filePath,int LocalOrDistant)
{
	switch(LocalOrDistant)
	{
	case LOCAL_FILE:
		strcpy(localfilepath,filePath);
		break;
	case DISTANT_FILE:
		strcpy(distantfilepath,filePath);
		break;
	}
}
const char *getTransferFilePath(int LocalOrDistant)
{
	switch(LocalOrDistant)
	{
	case LOCAL_FILE:
		return localfilepath;
		break;
	case DISTANT_FILE:
		return distantfilepath;
		break;
	}
	return 0;//error
}

void SocketTrnsferingManager()
{
	int flag=1;
	int timeoutIndex=0;
	INTERNAL_MSG		message;

	SOCKADDR_IN		destination_sin;        /* Server socket address. */
	HOSTENT		phostent;		/* Points to the HOSTENT structure of the server. */	
	XSTATUS			stat;
	XUCHAR IPStr[5];

	/* Initializing the server socket's address information(at the server - IRD). */
	

	IPStr[0] = getGIPaddress()->IP_1;
	IPStr[1] = getGIPaddress()->IP_2;
	IPStr[2] = getGIPaddress()->IP_3;
	IPStr[3] = getGIPaddress()->IP_4;
	
	IsServerUp=1;

	if(!IsServerUp)
		SendMsg2IRD(	4/*app_id*/,
				 	4/*length*/,
					20/*(connect)add1*/,
					0/*add2*/,
					IPStr/*message_data*/);

	while(!IsServerUp && timeoutIndex<0)
	{
		NDS_OS_Time_Delay (500);
		timeoutIndex++;
	}
	
	if(!IsServerUp)
	{
		SEND_DBNLog_MsgARGS(2,5,"Server up time out has passed!");
		setConnectStatus(SOCK_FAIL);
		return;
	}


	/* Initializing the server socket's address information. */
	destination_sin.sin_family = AF_INET;
	destination_sin.sin_port = htons(PORTNUM);
	destination_sin.sin_addr.S_un.S_un_b.s_b1 = getGIPaddress()->IP_1;
	destination_sin.sin_addr.S_un.S_un_b.s_b2 = getGIPaddress()->IP_2;
	destination_sin.sin_addr.S_un.S_un_b.s_b3 = getGIPaddress()->IP_3;
	destination_sin.sin_addr.S_un.S_un_b.s_b4 = getGIPaddress()->IP_4;

	phostent.h_name=NULL;
	stat = NDS_connect(/*destination_sin, phostent*/);
	if(stat != X_OK)
	{
		setConnectStatus(SOCK_FAIL);
		return;
	}
	while(flag)
	{
		setConnectStatus(SOCK_CONNECTED);
		if(!(NDS_OS_Get_Message  (SocketTask_handle, &message)==NDS_OS_STATUS_OK))
			flag=0;
		if (message==CLOSE_SOCKET)
		{
			flag=0;
			continue;
		}
		else if(message==GET_FILE)
		{
			setNowTransfering(1);
			stat=NDS_fget(localfilepath,distantfilepath);
			if(stat == X_OK)
			{
				getGlobalFileManipulatingObj()->RefreshHostExplorer("Target to Host finished successfuly.");
				SEND_DBNLog_MsgARGS(2,5,"NDS_fget finished successfuly.");
			}
			else
			{
				getGlobalFileManipulatingObj()->RefreshHostExplorer("Failing in transfering Target to Host.");
				SEND_DBNLog_MsgARGS(2,5,"NDS_fget failed.");
			}
			setNowTransfering(0);
		}
		else if(message==PUT_FILE)
		{
			setNowTransfering(1);
			stat=NDS_fput(localfilepath,distantfilepath);
			if(stat == X_OK)
			{
				getGlobalFileManipulatingObj()->RefreshTargetExplorer("Host to Target finished successfuly.");
				SEND_DBNLog_MsgARGS(2,5,"NDS_fput finished successfuly.");
			}
			else
			{
				getGlobalFileManipulatingObj()->RefreshTargetExplorer("Failing in transfering Host to Target.");
				SEND_DBNLog_MsgARGS(2,5,"NDS_fput failed.");
			}
			setNowTransfering(0);
		}
	}
	stat = NDS_disconnect();
	if(stat == X_OK)
		SEND_DBNLog_MsgARGS(2,5,"You are disconnected.");
	else
		SEND_DBNLog_MsgARGS(2,5,"Failed to disconnect.");
	setConnectStatus(SOCK_DISCONNECT);
}


/******************************************************************************************\
|
| NDS_connect
|
| This function connects the client to th host. 
|
| IN:	destination_sin - Server socket address.
|		phostent - Points to the HOSTENT structure of the server.
|
| OUT:	X_OK / X_ERROR.		  
|
\******************************************************************************************/
/*XSTATUS NDS_connect(SOCKADDR_IN destination_sin, PHOSTENT phostent)
{
	WSADATA WSAData;				* Contains details of the Winsocket implementation *
	
	* Initialize Winsocket. *
	if (WSAStartup (MAKEWORD(1,1), &WSAData) != 0){
		SEND_DBNLog_MsgARGS(2,5,"Client :: Socket init failed.");
		return X_ERROR;
	}

	* Create a TCP/IP socket that is bound to the server. *
	if ((ServerSock = socket(AF_INET, SOCK_STREAM, 0)) == INVALID_SOCKET){
		SEND_DBNLog_MsgARGS(2,5,"Client :: Create socket failed.");
		return X_ERROR;
	}	

	* Retrieve the host information corresponding to the host name. *
	if ((phostent = gethostbyname (HOSTNAME)) == NULL){
		SEND_DBNLog_MsgARGS(2,5,"Client :: Unable to get host name.");
		closesocket (ServerSock);
		return X_ERROR;
	}

	* Establish a connection to the server socket. *
	if (connect (ServerSock, (PSOCKADDR)&destination_sin, sizeof(destination_sin)) == SOCKET_ERROR){
		SEND_DBNLog_MsgARGS(2,5,"Client :: Connecting to server failed.");
		closesocket (ServerSock);
		return X_ERROR;
	}

	return X_OK;
}
*/
/******************************************************************************************\
|
| NDS_disconnect
|
| This function disconnects the client from the host. 
|
| IN:	void
|
| OUT:	X_OK / X_ERROR.		  
|
\******************************************************************************************/
/*XSTATUS NDS_disconnect()
{	
	* Disable receiving on ServerSock. *
	shutdown (ServerSock, 0x00);

	* Close the socket. *
	closesocket (ServerSock);

	return X_OK;
}
*/
/******************************************************************************************\
|
| NDS_fget
|
| This function copies a file from the host's distantfile to a localfile. 
|
| IN:	localfile - path of the local file. 
|		distantfile - path of the distant file.
|
| OUT:	X_OK / X_ERROR.		  
|
\******************************************************************************************/
/*XSTATUS NDS_fget(const char *localfile, const char *distantfile)
{
	XPACKET			pack;				* data packet. *
	XULONG			received;			* for result of winsock recv function. *
	XULONG			packs = 0;			* Packet counter *
	long			kbytes;
	FILE			*fp;	
		
	pack.module = MODULE;
	pack.action = GET_FILE;
	strcpy((char*)pack.path, distantfile); 
	
	* Sending a get action packet *
	if (send(ServerSock, (char*)&pack, sizeof(pack), 0) == SOCKET_ERROR)
	//	printf("Client :: NDS_fget failed sending data to server.");

	_fmode=_O_BINARY;
	fp = fopen(localfile, "w");
	if(fp == 0){
		SEND_DBNLog_MsgARGS(2,5,"Client :: Failed to open local file: %s for writing.", localfile);
		return X_ERROR;
	}
	* receiving packets from host. *
	do{	
		received = recv(ServerSock, (char*)&pack, sizeof(pack), 0);
		if (received == SOCKET_ERROR){
			SEND_DBNLog_MsgARGS(2,5,"Client :: NDS_fget failed receiving reply.");
			break;
		}
		else if(received == 0){
			SEND_DBNLog_MsgARGS(2,5,"Client :: NDS_fget finished receiving reply.");
			break;
		}
		else{ 
			packs++;
			fwrite(pack.data, pack.data_len, 1, fp);
			//	SEND_DBNLog_MsgARGS(2,5,"Client :: Wrote %d bytes to local file.", pack.data_len);
			
		}
	}while(pack.data_len == DATA_SIZE);

	kbytes = DATA_SIZE * (packs-1);
	kbytes += pack.data_len;
	kbytes /= 1024;
	
//	SEND_DBNLog_MsgARGS(2,5,"Client :: got %.0f packets, got %d KB of data", packs, (int)kbytes);
	
	fclose(fp);

	return X_OK;
}
*/
/******************************************************************************************\
|
| NDS_fput
|
| This function copies a file from the localfile to the host's distantfile. 
|
| IN:	localfile - path of the local file. 
|		distantfile - path of the distant file.
|
| OUT:	X_OK / X_ERROR.		  
|
\******************************************************************************************/
/*XSTATUS NDS_fput(const char *localfile, const char *distantfile)
{
	XPACKET			pack;				* data packet *
	XULONG			left_to_send;		* bytes of file left to be sent *
	XULONG			i, packs = 0;		* packet counter *
	struct _stat	file_info;
	FILE			*fp;
	long			kbytes;


	pack.module = MODULE;
	pack.action = PUT_FILE;
	strcpy((char*)pack.path, distantfile); 
	
	_stat(localfile, &file_info);
	left_to_send = file_info.st_size;	

	_fmode=_O_BINARY;
	fp = fopen(localfile, "r");
	if(fp == 0){
		SEND_DBNLog_MsgARGS(2,5,"Client :: Failed to open local file: %s for reading.", localfile);
		return X_ERROR;
	}
	* sending the file *
	while(left_to_send > DATA_SIZE){
		fread((void*)pack.data, DATA_SIZE, 1, fp);
		pack.data_len = DATA_SIZE;
		if(send(ServerSock, (char*)&pack, sizeof(pack), 0) == SOCKET_ERROR){
			SEND_DBNLog_MsgARGS(2,5,"Client :: NDS_fput failed sending data to server.");
			break;
		}
		left_to_send -= DATA_SIZE;
		packs++;
		for(i=0; i<3500000; i++); * for delay perpuses *
	}
	fread((void*)pack.data, left_to_send, 1, fp);
	pack.data_len = left_to_send;
	if(send(ServerSock, (char*)&pack, sizeof(pack), 0) == SOCKET_ERROR)
		SEND_DBNLog_MsgARGS(2,5,"Client :: NDS_fput failed sending data to server.");
	packs++;
	
	kbytes = DATA_SIZE * (packs-1);
	kbytes += pack.data_len;
	kbytes /= 1024;
	
//	SEND_DBNLog_MsgARGS(2,5,"Client :: sent %.0f packets, data: %d KB.", packs, (int)kbytes);
		
	fclose(fp);

	return X_OK;
}

*/
void SocketListenerClientTask(void *dummy){
	SocketTrnsferingManager();
}



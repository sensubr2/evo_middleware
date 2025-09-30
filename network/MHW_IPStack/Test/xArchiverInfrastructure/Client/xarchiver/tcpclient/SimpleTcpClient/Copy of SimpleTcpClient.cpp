
#include "stdafx.h"

#include "SimpleTcpClient.h"

#define MSG_SIZE 1500

SimpleTcpClient::SimpleTcpClient() 
{
	//For windows - init windows sockets
#ifdef  HAVE_WINSOCK2_H
	WSADATA wsaData;
	// Initialize Winsock
	int iResult = WSAStartup(MAKEWORD(2,2), &wsaData);
	if (iResult != 0) 
	{
		printf("WSAStartup failed: %d\n", iResult);
		exit(1);
	}
#endif  
}

bool SimpleTcpClient::Send(const char *ipAddr, int port, int packetsNum)
{
	o_printf("Simple Tcp Client\n");
	o_printf("Port: %d\nPacket size: %d\nNumber of packets to send: %d\n",port, MSG_SIZE, packetsNum);

	//Open socket
	int sock = socket(PF_INET , SOCK_STREAM, 0);
	if (sock < 0) 
	{
		o_printf("Error : failed to open socket\n");
		return false;
	}	

	//Connect
	struct sockaddr_in serverAddress;
	serverAddress.sin_family =  AF_INET;
	serverAddress.sin_addr.s_addr  = (unsigned long)inet_addr(ipAddr);
	serverAddress.sin_port = htons(port);
	memset(&(serverAddress.sin_zero), '\0', 8);
	if (connect(sock,(struct sockaddr *) &serverAddress,sizeof(struct sockaddr)) < 0) 
	{
		o_printf("Error : failed to connect\n");
		return false;
	}	
	o_printf("Connected to %s\n",ipAddr);


	//Send 	
	o_printf("Start sending\n");
	for(int i=0; i<packetsNum; i++)
	{				
		if(!SendMsg(sock, ipAddr, port))					
			return false;		
	}
	o_printf("Finished sending %d packets\n", packetsNum);


	//Close socket
	if(closesocket(sock) < 0)
	{
		o_printf("Error : failed to close socket\n");
		return false;
	}

	return true;
}

bool SimpleTcpClient::SendMsg(int sock, const char *ipAddr, int port)
{
	char msg[MSG_SIZE];	

	int bytesSent = 0;
	int bytesSentSum = 0;

	while(bytesSentSum < MSG_SIZE)
	{
		bytesSent = send(sock,msg,MSG_SIZE - bytesSentSum,0);	

		o_printf_debug("bytes sent:%d\n",bytesSent);		

		if (bytesSent < 0)
		{
			o_printf("Error: send return value is negative: %d\n",bytesSent);
			o_printf("socket:%d, num of bytes to send:%d\n",sock,MSG_SIZE-bytesSentSum);			
			return false;
		}
		if(bytesSent == 0)
		{
			//?? TBD
			o_printf("Error: send returned 0\n");
			return false;
		}
		bytesSentSum += bytesSent;
	}	

	//Delay between sends
	#ifndef _WIN32
	//X_NDS_OS_Time_Delay (10000);
	#endif

	return true;
}


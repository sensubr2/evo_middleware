#include "stdafx.h"
#include "UDPServer.h"

#define MSG_SIZE 1500

UDPServer::UDPServer() : 
sock_(0),
port_(0),
msgCounter_(0),
msgReceivedSum_(0)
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

bool UDPServer::ReceiveMultiple(int port1, int port2)
{
	return multServer_.Receive(port1, port2);
}

bool UDPServer::Receive(int port)
{
	o_printf("UDP Server\n");

	Init(port);	

	//Open socket
	sock_ = socket(PF_INET , SOCK_DGRAM, 0);
	if (sock_ < 0) 
	{
		o_printf("Error : failed to open socket");
		return false;
	}	

	//Bind to port	
	int res = bind(sock_, (struct sockaddr *)&serverAddress_, sizeof(struct sockaddr));
	if(res <0)
	{
		o_printf("Error : failed to bind\n");
		return false;
	}

	//Receive packets	
	o_printf("Wait for receive\n");
	while(true)
	{		
		WaitForReceive();
	}	

	return true;
}


void UDPServer::Init(int port)
{	
	//Port
	port_ = port;

	//Server Address	
	serverAddress_.sin_family =  AF_INET;
	serverAddress_.sin_addr.s_addr  = htonl(INADDR_ANY);
	serverAddress_.sin_port = htons(port_);
	memset(&(serverAddress_.sin_zero), '\0', 8); // zero the rest of the struct

	o_printf("Port: %d\nPacket size: %d\n",port_, MSG_SIZE);
}


void UDPServer::WaitForReceive()
{
	struct timeval tv;
	fd_set readfds;

	tv.tv_sec = 10;
	tv.tv_usec = 0;

	FD_ZERO(&readfds);
	FD_SET(sock_, &readfds);
	
	//Check if the socket received anything
	int res = select(sock_+1, &readfds, NULL, NULL, &tv);
	if(res < 0)
	{
		o_printf("Error: select returned negative number : %d",res);
		return;
	}

	CheckSocketError();

	char msg[MSG_SIZE];
	
	//int isRes = FD_ISSET(sock_, &readfds);
	//o_printf("isRes=%d\n",isRes);
	
	if (res!=0 && FD_ISSET(sock_, &readfds)) //This works in STB - meaning the ISSET does not work, it returns >0 always
	//if (FD_ISSET(sock_, &readfds))
	{
		CheckSocketError();
		//Message arrived
		o_printf_debug("Msg arrived\n");
		if(!ReceiveMsg(msg))
		{
			o_printf("Error: Failed to receive msg\n");
			return;
		}
		CheckMsgNumber(msg);
	}	
	else if (res==0) //works on STB
	//else //Time out		//if (res==0) works on STB
	{		
		//on Time out - report packet loss
		ReportPacketLoss();
	}
	CheckSocketError();
}

void UDPServer::CheckSocketError()
{
	/*
	#ifndef _MSC_VER
		//Check socket error
		int error, result = 0;
		unsigned int len = 4;
		error = mhw_getsockopt (sock_, SOL_SOCKET, SO_ERROR, (char *)&result, &len);

		o_printf("socket error : result=%d, return value=%d\n",result,error);
	#endif
	*/
}

bool UDPServer::ReceiveMsg(char* msg)
{	
	int bytesReceived = 0;
	int bytesReceivedSum = 0;

	while(bytesReceivedSum < MSG_SIZE)
	{
		#ifdef _MSC_VER
			int fromLen = sizeof(struct sockaddr);
			bytesReceived = recvfrom(sock_, msg, MSG_SIZE - bytesReceivedSum, 0, (sockaddr*)(&serverAddress_), &fromLen);
		#else
			unsigned int fromLen = sizeof(struct sockaddr);
			bytesReceived = recvfrom(sock_, msg, MSG_SIZE - bytesReceivedSum, 0, (sockaddr*)(&serverAddress_), &fromLen);
		#endif

		if (bytesReceived == 0)
		{
			o_printf("Client closed the connection\n");
			return false;
		}
		if (bytesReceived < 0)
		{
			o_printf("Error : recvfrom returned a negative number: %d\n");
			return false;
		}
		bytesReceivedSum += bytesReceived;
	}

	o_printf_debug("Msg received successfully.\n");

	//update counters
	msgCounter_++; 
	msgReceivedSum_++;
	
	return true;
}

void UDPServer::CheckMsgNumber(char* msg)
{	
	int currentMsg = atoi(msg);

	o_printf_debug("currentMsg=%d, msgCounter=%d\n", currentMsg, msgCounter_);

	//if number of current message is bigger than the counter, there was packet loss
	if(currentMsg > msgCounter_)
	{		
		msgCounter_ = currentMsg; //update msg counter to be the last received		
	}
	//if number of current message is smaller than the counter, 
	//it means the client started from scratch, so we RESET the server
	if(currentMsg < msgCounter_)
	{		
		//Reset the counting
		o_printf("Server Reset ----\n");
		msgCounter_ = currentMsg; //normally=1, but can be other
		msgReceivedSum_ = 1; //the current message received just now
	}	
	
	//else currentMsg == msgCounter_, meaning the packet has reached in the right order, no loss
}	

void UDPServer::ReportPacketLoss()
{
	int msgLostSum = msgCounter_ - msgReceivedSum_;

	o_printf("----------------------------------\n");
	o_printf("Packets received : %d\n", msgReceivedSum_);
	o_printf("Packets lost :     %d\n", msgLostSum);
	o_printf("Number of last message received: %d\n", msgCounter_);

	if(msgCounter_ != 0)
		o_printf("Packets loss percentage : %d%%\n", (msgLostSum*100)/msgCounter_);

	o_printf("----------------------------------\n");
}

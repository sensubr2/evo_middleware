#include "stdafx.h"
#include "UDPMultServer.h"

#define MSG_SIZE 1500

UDPMultServer::UDPMultServer() : 
sock1_(0),
sock2_(0),
port1_(0),
port2_(0),
msgCounter1_(0),
msgReceivedSum1_(0),
msgCounter2_(0),
msgReceivedSum2_(0)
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


bool UDPMultServer::Receive(int port1, int port2)
{
	o_printf("UDP Multiple Socket Server\n");

	Init(port1, port2);	

	//Open sockets
	sock1_ = socket(PF_INET , SOCK_DGRAM, 0);
	sock2_ = socket(PF_INET , SOCK_DGRAM, 0);
	if (sock1_ < 0 || sock2_ < 0) 
	{
		o_printf("Error : failed to open socket");
		return false;
	}	

	//Bind to port	
	int res1 = bind(sock1_, (struct sockaddr *)&serverAddress1_, sizeof(struct sockaddr));
	int res2 = bind(sock2_, (struct sockaddr *)&serverAddress2_, sizeof(struct sockaddr));
	if(res1 < 0 || res2 < 0)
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


void UDPMultServer::Init(int port1, int port2)
{	
	//Ports
	port1_ = port1;
	port2_ = port2;

	//Server Address	
	serverAddress1_.sin_family =  AF_INET;
	serverAddress1_.sin_addr.s_addr  = htonl(INADDR_ANY);
	serverAddress1_.sin_port = htons(port1_);
	memset(&(serverAddress1_.sin_zero), '\0', 8); // zero the rest of the struct

	serverAddress2_.sin_family =  AF_INET;
	serverAddress2_.sin_addr.s_addr  = htonl(INADDR_ANY);
	serverAddress2_.sin_port = htons(port2_);
	memset(&(serverAddress2_.sin_zero), '\0', 8); // zero the rest of the struct

	o_printf("Port1: %d\nPacket size: %d\n",port1_, MSG_SIZE);
	o_printf("Port2: %d\nPacket size: %d\n",port2_, MSG_SIZE);
}


void UDPMultServer::WaitForReceive()
{
	struct timeval tv;
	tv.tv_sec = 10;
	tv.tv_usec = 0;	

	fd_set readfds;
	FD_ZERO(&readfds);
	FD_SET(sock1_, &readfds);
	FD_SET(sock2_, &readfds);

	int biggestSock = sock2_;
	if(sock1_>sock2_)
		biggestSock = sock1_;

	//Check if the sockets received anything
	int res = select(biggestSock+1, &readfds, NULL, NULL, &tv);
	if(res < 0)
	{
		o_printf("Error: select returned negative number : %d",res);
		return;
	}

	CheckSocketError();

	char msg[MSG_SIZE];

	//int isRes = FD_ISSET(sock_, &readfds);
	//o_printf("isRes=%d\n",isRes);

	//if (res!=0 && FD_ISSET(sock1_, &readfds)) //This works in STB - meaning the ISSET does not work, it returns >0 always
	if (FD_ISSET(sock1_, &readfds))
	{		
		//Message arrived
		o_printf_debug("Msg arrived sock 1\n");
		if(!ReceiveMsg(msg, 1))
		{
			o_printf("Error: Failed to receive msg\n");
			return;
		}
		CheckMsgNumber1(msg);
	}

	//if (res!=0 && FD_ISSET(sock2_, &readfds))
	if (FD_ISSET(sock2_, &readfds))
	{		
		//Message arrived
		o_printf_debug("Msg arrived sock 2\n");
		if(!ReceiveMsg(msg, 2))
		{
			o_printf("Error: Failed to receive msg\n");
			return;
		}
		CheckMsgNumber2(msg);
	}	

	//if (res==0) //works on STB
	if(!FD_ISSET(sock1_, &readfds) && !FD_ISSET(sock2_, &readfds)) //Time out on both
	{		
		//on Time out - report packet loss
		ReportPacketLoss();
	}

	//CheckSocketError();
}

void UDPMultServer::CheckSocketError()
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

bool UDPMultServer::ReceiveMsg(char* msg, int sockNum)
{	
	int bytesReceived = 0;
	int bytesReceivedSum = 0;

	while(bytesReceivedSum < MSG_SIZE)
	{
		if(sockNum == 1)
		{
#ifdef _MSC_VER
			int fromLen = sizeof(struct sockaddr);
			bytesReceived = recvfrom(sock1_, msg, MSG_SIZE - bytesReceivedSum, 0, (sockaddr*)(&serverAddress1_), &fromLen);
#else
			unsigned int fromLen = sizeof(struct sockaddr);
			bytesReceived = recvfrom(sock1_, msg, MSG_SIZE - bytesReceivedSum, 0, (sockaddr*)(&serverAddress1_), &fromLen);
#endif
		}
		else if(sockNum == 2)
		{
#ifdef _MSC_VER
			int fromLen = sizeof(struct sockaddr);
			bytesReceived = recvfrom(sock2_, msg, MSG_SIZE - bytesReceivedSum, 0, (sockaddr*)(&serverAddress2_), &fromLen);
#else
			unsigned int fromLen = sizeof(struct sockaddr);
			bytesReceived = recvfrom(sock2_, msg, MSG_SIZE - bytesReceivedSum, 0, (sockaddr*)(&serverAddress2_), &fromLen);
#endif
		}
		else
		{
			o_printf("Error: wrong socket number:%d",sockNum);
			return false;
		}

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

	o_printf("Msg received successfully from socket %d.\n", sockNum);

	//update counters
	if(sockNum == 1)
	{
		msgCounter1_++; 
		msgReceivedSum1_++;
	}
	else if(sockNum == 2)
	{
		msgCounter2_++; 
		msgReceivedSum2_++;
	}

	return true;
}


void UDPMultServer::CheckMsgNumber1(char* msg)
{
	int currentMsg = atoi(msg);

	o_printf_debug("currentMsg=%d, msgCounter=%d\n", currentMsg, msgCounter_);

	//if number of current message is bigger than the counter, there was packet loss
	if(currentMsg > msgCounter1_)
	{		
		msgCounter1_ = currentMsg; //update msg counter to be the last received		
	}
	//if number of current message is smaller than the counter, 
	//it means the client started from scratch, so we RESET the server
	if(currentMsg < msgCounter1_)
	{		
		//Reset the counting
		o_printf("Server 1 Reset ----\n");
		msgCounter1_ = currentMsg; //normally=1, but can be other
		msgReceivedSum1_ = 1; //the current message received just now
	}	

	//else currentMsg == msgCounter_, meaning the packet has reached in the right order, no loss
}	
void UDPMultServer::CheckMsgNumber2(char* msg)
{
	int currentMsg = atoi(msg);

	o_printf_debug("currentMsg=%d, msgCounter=%d\n", currentMsg, msgCounter_);

	//if number of current message is bigger than the counter, there was packet loss
	if(currentMsg > msgCounter2_)
	{		
		msgCounter2_ = currentMsg; //update msg counter to be the last received		
	}
	//if number of current message is smaller than the counter, 
	//it means the client started from scratch, so we RESET the server
	if(currentMsg < msgCounter2_)
	{		
		//Reset the counting
		o_printf("Server 2 Reset ----\n");
		msgCounter2_ = currentMsg; //normally=1, but can be other
		msgReceivedSum2_ = 1; //the current message received just now
	}	

	//else currentMsg == msgCounter_, meaning the packet has reached in the right order, no loss
}

void UDPMultServer::ReportPacketLoss()
{
	int msgLostSum1 = msgCounter1_ - msgReceivedSum1_;
	int msgLostSum2 = msgCounter2_ - msgReceivedSum2_;

	o_printf("-----------------1-----------------\n");
	o_printf("Packets received : %d\n", msgReceivedSum1_);
	o_printf("Packets lost :     %d\n", msgLostSum1);
	o_printf("Number of last message received: %d\n", msgCounter1_);

	if(msgCounter1_ != 0)
		o_printf("Packets loss percentage : %d%%\n", (msgLostSum1*100)/msgCounter1_);



	o_printf("-----------------2-----------------\n");
	o_printf("Packets received : %d\n", msgReceivedSum2_);
	o_printf("Packets lost :     %d\n", msgLostSum2);
	o_printf("Number of last message received: %d\n", msgCounter2_);

	if(msgCounter2_ != 0)
		o_printf("Packets loss percentage : %d%%\n", (msgLostSum2*100)/msgCounter2_);

	o_printf("----------------------------------\n");
}




#include "stdafx.h"

#include "UDPClient.h"

#define MSG_SIZE 1500
#define MSG_NUMBER 10000

UDPClient::UDPClient() :
counter_(0)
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

bool UDPClient::Send(const char *ipAddr, int port)
{
	o_printf("UDP Client\n");
	o_printf("Port: %d\nPacket size: %d\nNumber of packets to send: %d\n",port, MSG_SIZE, MSG_NUMBER);

	//reset counter
	counter_ = 0;

	//Open socket
	int sock = socket(PF_INET , SOCK_DGRAM, 0);
	if (sock < 0) 
	{
		o_printf("Error : failed to open socket");
		return false;
	}	
	
	//Send packets	
	o_printf("Start sending\n");
	for(int i=0; i<MSG_NUMBER; i++)
	{		
		char msg[MSG_SIZE];

		BuildMsg(msg);

		SendMsg(sock, ipAddr, port, msg);		
	}
	o_printf("Finished sending\n");


	//Close socket
	if(closesocket(sock) < 0)
	{
		o_printf("Error : failed to close socket\n");
		return false;
	}

	return true;
}

void UDPClient::BuildMsg(char* msg)
{
	counter_++;	
	itoa(counter_,msg,10);
}

void UDPClient::SendMsg(int sock, const char *ipAddr, int port, char* msg)
{
	struct sockaddr_in serverAddress;
	serverAddress.sin_family =  AF_INET;
	serverAddress.sin_addr.s_addr  = (unsigned long)inet_addr(ipAddr);
	serverAddress.sin_port = htons(port);
	memset(&(serverAddress.sin_zero), '\0', 8);

	int bytesSent = 0;
	int bytesSentSum = 0;

	while(bytesSentSum < MSG_SIZE)
	{
		o_printf("Sending msg\n");
		bytesSent = sendto(sock, msg, MSG_SIZE - bytesSentSum, 0, (sockaddr*)(&serverAddress), sizeof(struct sockaddr));
		
		#ifdef _WIN32
		o_printf_debug("sleeping\n");
		//Sleep(1);
		#endif
		//X_NDS_OS_Time_Delay (1);
		
		o_printf_debug("Bytes sent:%d\n",bytesSent);
		if (bytesSent < 0)
		{
			o_printf("Error : sendto returned a negative number: %d\n", bytesSent);
			return;
		}
		bytesSentSum += bytesSent;
	}
}


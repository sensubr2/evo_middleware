
#include "stdafx.h"

#include "SimpleTcpServer.h"

#define MSG_SIZE 1500

SimpleTcpServer::SimpleTcpServer() :
sock_(0),
packetsNum_(0)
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

void SimpleTcpServer::Receive(int port, int packetsNum)
{			
	o_printf("Simple Tcp Server\n");

	packetsNum_ = packetsNum;

	//create socket
	int sock = socket(PF_INET , SOCK_STREAM, 0);

	if (sock < 0) 
	{
		o_printf("Error: failed to create socket\n");
		return;
	}

	//bind
	struct sockaddr_in my_addr;
	my_addr.sin_family = AF_INET;         // host byte order
	my_addr.sin_port = htons(port);     // short, network byte order
	my_addr.sin_addr.s_addr = htonl(INADDR_ANY);  // use my IP address 
	memset(&(my_addr.sin_zero), '\0', 8); // zero the rest of the struct

	int res = bind(sock, (struct sockaddr *)&my_addr, sizeof(struct sockaddr));
	if(res <0)
	{
		o_printf("Error: failed to bind\n");
		return;
	}

	//listen
	res = listen(sock, 1);//1 = the number of connections allowed on the incoming queue
	if(res < 0)
	{
		o_printf("Error: failed to listen\n");
		return;
	}

	o_printf("Port: %d\nPacket size: %d\nTotal number of packets to receive: %d\n",port, MSG_SIZE, packetsNum_);

	while(true)
	{
		o_printf("------------------------\n");
		o_printf("Waiting for connections\n");

		//accept
		struct sockaddr_in their_addr; // connector's address information
		int newSock = -1;

#ifdef  HAVE_WINSOCK2_H
		int sin_size = sizeof(struct sockaddr_in);		
		sock_ = accept(sock, (struct sockaddr *)&their_addr, &sin_size);
#else  
		unsigned int sin_size = sizeof(struct sockaddr_in);
		sock_ = accept(sock, (struct sockaddr *)&their_addr, &sin_size);
#endif

		if (sock_ < 0) 
		{
			o_printf("Error: failed accept\n");
			return;
		}

		o_printf("Client connected!\n");

		WaitForReceive();

	}
}

void SimpleTcpServer::WaitForReceive()
{
	o_printf("start receiving\n");

	char msg[MSG_SIZE];
	
	for(int i=0; i<packetsNum_; i++)
	{
		if(!ReceiveMsg(msg))
		{
			o_printf("Error: failed to receive packet number %i\n",i);
			return;
		}
	}

	o_printf("Successfully received %d packets\n",packetsNum_);

}

bool SimpleTcpServer::ReceiveMsg(char *msg)
{
	int bytesReceived = 0;
	int bytesReceivedSum = 0;

	while(bytesReceived < MSG_SIZE)
	{
		bytesReceived += recv(sock_,msg,MSG_SIZE - bytesReceived,0);
		
		if (bytesReceived < 0)
		{
			o_printf("Error: recv returned a negative number %d\n",bytesReceived);
			return false;
		}	

		bytesReceivedSum += bytesReceived;
	}	

	o_printf_debug("Msg received successfully.\n");

	return true;
}
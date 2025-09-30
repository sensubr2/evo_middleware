#include "StdAfx.h"


void UIServer::start()
{			
	o_printf("UI Server\n");

	//create socket
	int socketFd = socket(PF_INET , SOCK_STREAM, 0);

	if (socketFd < 0) 
	{
		o_printf("error creating socket\n");
		return;
	}
	
	//bind
	struct sockaddr_in my_addr;
	my_addr.sin_family = AF_INET;         // host byte order
	my_addr.sin_port = htons(1501);     // short, network byte order
	my_addr.sin_addr.s_addr = htonl(INADDR_ANY);  // use my IP address 
	memset(&(my_addr.sin_zero), '\0', 8); // zero the rest of the struct
	
	int res = bind(socketFd, (struct sockaddr *)&my_addr, sizeof(struct sockaddr));
	if(res <0)
	{
		o_printf("error binding\n");
		return;
	}

	//listen
	res = listen(socketFd, 1);//1 = the number of connections allowed on the incoming queue
	if(res < 0)
	{
		o_printf("error listening\n");
		return;
	}

	while(true)
	{
		o_printf("Waiting for connections\n");

		//accept
		struct sockaddr_in their_addr; // connector's address information
		int newSocketFd = -1;

		#ifdef  HAVE_WINSOCK2_H
			int sin_size = sizeof(struct sockaddr_in);		
			newSocketFd = accept(socketFd, (struct sockaddr *)&their_addr, &sin_size);
		#else  
			unsigned int sin_size = sizeof(struct sockaddr_in);
			newSocketFd = accept(socketFd, (struct sockaddr *)&their_addr, &sin_size);
		#endif

		if (newSocketFd < 0) 
		{
			o_printf("error while accepting\n");
			return;
		}

		o_printf("Client connected!\n");

		//recieve		
		static char buffer[1]; 
		int bytesRecieved = recv(newSocketFd,buffer,1,0);
		if(bytesRecieved < 0)
		{
			o_printf("error recieving\n");
			return;
		}
		if(bytesRecieved == 0)
		{
			o_printf("client disconnected\n");
		}

		proccessMSg(buffer);
	}
}

void UIServer::proccessMSg(const char* buffer)
{	
	int msg = atoi(buffer);
	bool res = 0;

	switch(msg)
	{
		case TCP_SEND_FILE :		
			o_printf("TCP Sending file\n");
			res = tcpClient_.sendFile("test3.zip","test4.zip","10.63.14.35",1500) > 0;			
			break;
		case TCP_RECEIVE_FILE :
			o_printf("TCP Recieving file\n");
			res = tcpClient_.recieveFile("test2.zip","test3.zip","10.63.14.35",1500) > 0;			
			break;
		case UDP_SEND :
			o_printf("UDP Send\n");
			res = udpClient_.Send("10.63.14.35", 1600);			
			break;
		case SIMPLE_TCP_SEND :
			o_printf("Simple Tcp Send\n");
			res = simpleTcpClient_.Send("10.63.14.35", 1700, 10000);
			break;
		default :
			o_printf("Message unrecognized\n");			
	}

	if(res)	
		o_printf("Operation succeeded\n");
	else
		o_printf("Operation failed\n");	
	
}

#include "stdafx.h"

using namespace xArchiver;


bool TcpServer::libInitialized_ = false;

TcpServer::TcpServer()
{
	if(!libInitialized_)
	{
		//If defined windows use win sock (init windows sockets)
#ifdef  HAVE_WINSOCK2_H
		WSADATA wsaData;

		// Initialize Winsock
		int iResult = WSAStartup(MAKEWORD(2,2), &wsaData);
		if (iResult != 0) 
		{
			printf("WSAStartup failed: %d\n", iResult);
			exit(1);
		}
#endif  //HAVE_WINSOCK2_H
		libInitialized_ = true;
	}
}

void TcpServer::start()
{			
	o_printf("Tcp Server\n");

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
	my_addr.sin_port = htons(1500);     // short, network byte order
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

		waitForCommand(newSocketFd);

	}
}

void TcpServer::waitForCommand(int socketFd)
{
	//receive command	
	char command[COMMAND_PACKET_SIZE];
	if(!TcpUtility::ReceiveCommand(command, COMMAND_PACKET_SIZE, socketFd))
		return;

	//Receive file
	if(strcmp(command, SEND_FILE_COMMAND)==0)	
	{
		o_printf("Processing receive file from client command...\n");

		//Receiving file name
		char fileName[COMMAND_PACKET_SIZE];
		if(!TcpUtility::ReceiveCommand(fileName, COMMAND_PACKET_SIZE, socketFd))
			return;

		//Receiving file size
		char fileSize[COMMAND_PACKET_SIZE];
		if(!TcpUtility::ReceiveCommand(fileSize, COMMAND_PACKET_SIZE, socketFd))
			return;
		int size = atoi(fileSize);

		//Receiving file data
		TcpUtility::ReceiveData(fileName, size, socketFd);

		return;
	}	

	//Send file
	if(strcmp(command, RECIEVE_FILE_COMMAND)==0)
	{
		o_printf("Processing send file to client command...\n");

		//Receiving file name
		char fileName[COMMAND_PACKET_SIZE];
		if(!TcpUtility::ReceiveCommand(fileName, COMMAND_PACKET_SIZE, socketFd))
			return;		
		
				
		unsigned long fileSize = FileUtility::FileSize(fileName);
		if(fileSize < 0)
		{
			o_printf("Error: file was not found, sending error...\n");
			TcpUtility::SendCommand("filenotfound",socketFd);	
			o_printf("exiting...\n");
			return;
		}
		if (fileSize == 0)
		{
			o_printf("Error: file size = 0\n");
			TcpUtility::SendCommand("error",socketFd);
			o_printf("exiting...\n");
			return;
		}
		
		//Sending file size
		o_printf("Sending file size : %d\n",fileSize);
		char fileSizeChar[COMMAND_PACKET_SIZE];
		itoa(fileSize, fileSizeChar, 10);
		TcpUtility::SendCommand(fileSizeChar,socketFd);			

		//Sending Data
		o_printf("Starting file send...\n");
		if(!TcpUtility::SendData(fileName, fileSize, socketFd))
		{
			o_printf("Sending data failed!\n");
			return;
		}
			
	}         
	else //No recognized command
	{
		o_printf("Error: command not recognized\n");
		o_printf("exiting...\n");
	}
}

/*
void TcpServer::SendFile(char* fileName, int socketFd)
{
	int bytesRead = 0;
	char buff[READ_BUFFER_LENGTH];
	tFileHandle fileHandle = -2;
	do 
	{
		//Read file		
		bytesRead = FileUtility::ReadFile(fileName,buff,READ_BUFFER_LENGTH,fileHandle);		

		//o_printf_debug("Sending %d bytes to server\n",bytesRead);

		//Send data to server
		if(!TcpUtility::SendData(buff,bytesRead,socketFd))
		{
			o_printf("Sending data function failed!\n");
			return;
		}

	} while(bytesRead>0); //Do while not eof

	o_printf("End of send operation\n");

}*/

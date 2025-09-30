/*

TcpFileTransfer implementation

*/

#include <stdafx.h>

using namespace xArchiver;


bool TcpFileTransfer::libInitialized=false;

/*
	Create new tcp file transfer class
*/
TcpFileTransfer::TcpFileTransfer()
{
	if(!libInitialized)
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
		libInitialized = true;
	}
}

/*
	Recieve file function
	Descritpion: Receives file from server
	Params:
	dest - path of destination file (file located on server)
	local - local path to save file (on client)
	ipAddr - ip address of the server
	port - port to connect to.
*/
int TcpFileTransfer::recieveFile(const char *dest,const char *local,const char *ipAddr,int port)
{
	int socketDescriptor = -1; 
	int actionResult = -1;
	int fileSize = -1;

	o_printf("Connecting to host... : %s\n",ipAddr);

	//Connect to server, if failed return socketDescriptor (error)
	socketDescriptor = ConnectToHost(ipAddr,port);
	if(socketDescriptor < 0)
	{
		o_printf("Error connecting\n");
		return socketDescriptor;
	}

	o_printf("Connected to host! : %s\n",ipAddr);

	//Send command that will inform server that the client wants to receive file
	actionResult = InvokeReceiveCommand(dest,fileSize,socketDescriptor);

	//Process result and continue with file transmission
	if(actionResult <= 0)
		o_printf("Error occurred in Invoking receive command , error number: %d\n", actionResult);
	else
	{
		o_printf("Starting file receive. file name: %s\n file size : %d\n",local, fileSize);
		//Receive file from server
		actionResult = TcpUtility::ReceiveData(local,fileSize,socketDescriptor);
		if(!actionResult)
			o_printf("Error occurred in receiving data , error number: %d\n", actionResult);					
	}

	//close socket
	if(closesocket(socketDescriptor)<0)
	{
		o_printf("Error closing socket!\n");
		return false;
	}
	else
		return actionResult;
	
}


/*
	sendFile file function
	Description: Sends file to server
	Params:
	local - local path of file (on client)
	dest - path of destination file to be saved(file located on server)
	ipAddr - ip address of the server
	port - port to connect to.
*/
int TcpFileTransfer::sendFile(const char *local,const char *dest,const char *ipAddr,int port )
{
	int socketDescriptor = -1;
	int bytesRead = 0;
	tFileHandle fh = -2;
	
	//Connecting
	o_printf("Connecting to host...\n");
	socketDescriptor = ConnectToHost(ipAddr,port); //Connect to server
	if(socketDescriptor<0)
	{
		o_printf("Error connecting...\n");
		return socketDescriptor;
	}

	o_printf("Connected to %s\n",ipAddr);
	o_printf("Invoking send command... %s\n",ipAddr);

	//Inform server we are going to send it a file
	InvokeSendCommand(local,dest,socketDescriptor);

	int fileSize = FileUtility::FileSize(local);

	//Send Data
	o_printf("Beginning send operation...\n");	
	if(!TcpUtility::SendData(local, fileSize, socketDescriptor))
	{
		o_printf("Sending data failed!\n");
		return false;
	}
		

	//Close socket
	if(closesocket(socketDescriptor)<0)
	{
		o_printf("Error closing socket!\n");
		return false;
	}
	else
		return true;
}

/*
	Private function InvokeReceiveCommand
	Used to inform server it has to send the client a file.
	Params : 
	fileName - The file name we want to receive from server
	fileSize - The file size of the file we are going to receive (byref)
	socketDescriptor - Out socket.
*/
int TcpFileTransfer::InvokeReceiveCommand(const char *fileName,int &fileSize,int socketDescriptor)
{	
	o_printf("Invoking receive command\n");

	//send command
	TcpUtility::SendCommand(RECIEVE_FILE_COMMAND,socketDescriptor);

	o_printf("Sending file name (%s)\n", fileName);

	//send desired file name
	TcpUtility::SendCommand(fileName,socketDescriptor);

	char response[COMMAND_PACKET_SIZE];

	o_printf("Waiting for file size ...");
	if(!TcpUtility::ReceiveCommand(response,COMMAND_PACKET_SIZE,socketDescriptor))
		return false;
	o_printf("Received file size : ",response);

	if(response=="filenotfound" || response=="error")
		return -1;

	fileSize = atoi(response);
	o_printf("%d\n",fileSize);

	if(fileSize ==0)
		return -2;

	return 1;
}


/*
	Private function InvokeSendCommand
	Used to inform server that the client is going to send it a file
	Params : 
	fileName - The file name of the local file.
	destFileName - Destination file name
	socketDescriptor - Out socket.
*/
void TcpFileTransfer::InvokeSendCommand(const char *fileName,const char *destFileName,int socketDescriptor)
{
	int size = FileUtility::FileSize(fileName);

	char csize[COMMAND_PACKET_SIZE];
	char command[COMMAND_PACKET_SIZE];

	o_printf("Sending file send command\n");
	itoa(size,csize,10);
	//send command
	TcpUtility::InitCommand(SEND_FILE_COMMAND,strlen(SEND_FILE_COMMAND),command,COMMAND_PACKET_SIZE);
	TcpUtility::Send(socketDescriptor, command,COMMAND_PACKET_SIZE);
	//send file name
	o_printf("Sending remote file name (%s)\n", destFileName);
	TcpUtility::InitCommand(destFileName,strlen(destFileName),command,COMMAND_PACKET_SIZE);
	TcpUtility::Send(socketDescriptor, command,COMMAND_PACKET_SIZE);
	//send file size
	o_printf("Sending file size (%d)\n", size);
	TcpUtility::InitCommand(csize,strlen(csize),command,COMMAND_PACKET_SIZE);
	TcpUtility::Send(socketDescriptor,command,COMMAND_PACKET_SIZE);
}



//Connect to host function , returns socketDescriptor for further use.
int TcpFileTransfer::ConnectToHost(const char* ipAddr,int port)
{
	int socketDescriptor = -1;

	socketDescriptor = socket(PF_INET , SOCK_STREAM, 0);

	if (socketDescriptor < 0) 
	{
		return socketDescriptor;
	}

//use mhw or windows
//#ifdef _STANDART_SOCKET_CALLS
	struct sockaddr_in serverAddress;

	serverAddress.sin_family =  AF_INET;

	serverAddress.sin_addr.s_addr  = (unsigned long)inet_addr(ipAddr);
	serverAddress.sin_port = htons(port);

	memset(&(serverAddress.sin_zero), '\0', 8);
	if (connect(socketDescriptor,(struct sockaddr *) &serverAddress,sizeof(struct sockaddr)) < 0) 
		return -1;
//#endif


	return socketDescriptor;
}

TcpFileTransfer::~TcpFileTransfer()
{
	
}


#ifndef _WIN32

#include "xarRunner.h"
#include "IFileTransfer.h"
#include "TcpFileTransfer.h"

static const char TCP_FILE_TRANSFER_SERVER[]="10.63.25.3";
static const int TCP_FILE_TRANSFER_PORT=1500;

int TcpClient_run()
{
	IFileTransfer * tcpTransfer = new TcpFileTransfer();

	o_printf("Starting file play...\n");


	char destFileName[] = "test2.zip";
	char destNewFileName[] = "local.tmp";
	char * localFileName = "local.tmp";

	o_printf("sending request for file named : %s on server...\n Will be saved on stb with name : %s\n", destFileName,localFileName);

	if(tcpTransfer->recieveFile(destFileName,localFileName,TCP_FILE_TRANSFER_SERVER,TCP_FILE_TRANSFER_PORT))
	{
		o_printf("Operation successful!!!!\n");

		o_printf("Trying to send file back to server , dest file will be : %s \n" ,destNewFileName );

		if(tcpTransfer->sendFile(localFileName,destNewFileName,TCP_FILE_TRANSFER_SERVER,TCP_FILE_TRANSFER_PORT))
			o_printf("Both operations were successfully finished!\n");
		else
			o_printf("sendFile operation failed!!\n" );

	}
	else
		o_printf("Operation faild!!!!\n");

	o_printf("End file play");

	delete tcpTransfer;

	return 1;
	
}

#endif
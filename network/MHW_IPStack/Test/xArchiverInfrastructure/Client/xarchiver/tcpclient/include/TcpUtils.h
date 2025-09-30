// TcpUtils.h

#pragma once


namespace xArchiver
{
	static const char* SEND_FILE_COMMAND = "SendingFile";
	static const char* RECIEVE_FILE_COMMAND = "ReceivingFile";
	static const char* END_TRANSMISSION_COMMAND = "EndTransmission";
	static const int DATA_PACKET_SIZE = 1024; 
	static const int COMMAND_PACKET_SIZE = 50;
	static const int READ_BUFFER_LENGTH = 1024;

	class TcpUtility
	{

	public:	

		static bool ReceiveCommand(char *recievedCommand,int commandLen,int socketFd);
		static void SendCommand(const char * command,int socketDescriptor);

		static void InitCommand(const char * command,int cmdLen,char * commandBuff, int buffLen);
		
		static int ReceiveData(const char * fileName ,int fileSize,int socketDescriptor);
		static bool SendData(const char* fileName, int fileSize, int socketFd);

		static int SendDataHelper(char* sendBuffer,int bufferLen,int socketDescriptor);

		static bool Send(int socketDescriptor, char* sendBuff,int buffSize);
		
		static int counter_;
	};
}
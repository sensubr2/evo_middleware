// TcpServer.h

#pragma once

class TcpServer 
{
public :
	TcpServer::TcpServer();
	void start();

private:
	
	void waitForCommand(int newSocketFd);

	//void RecieveFile(int socketFd, char* fileName,int fileSize);
	//void SendFile(char* fileName, int socketFd);

	static bool libInitialized_;
};

// SimpleTcpServer.h

#pragma once


class SimpleTcpServer 
{

public :
	SimpleTcpServer();
	void Receive(int port, int packetsNum);

private:
	void WaitForReceive();
	bool ReceiveMsg(char *msg);

	int sock_;		 
	int packetsNum_; //total number of packets to be received by the server
	
};

// UDPServer.h

#pragma once

#ifdef _MSC_VER
#include "winsock2.h"
#endif

class UDPServer {

public:
	UDPServer();
	bool Receive(int port);
	bool ReceiveMultiple(int port1, int port2); //Implemented by UDPMultServer

private:

	void Init(int port);
	void WaitForReceive();
	bool ReceiveMsg(char* msg);
	void CheckMsgNumber(char* msg);
	void ReportPacketLoss();
	void CheckSocketError();

	int sock_;	
	int port_;
	struct sockaddr_in serverAddress_;

	//counters
	int msgCounter_;		//Keeps the number of the last message received
	int msgReceivedSum_;	//Sums the number of packets received so far	
	

};

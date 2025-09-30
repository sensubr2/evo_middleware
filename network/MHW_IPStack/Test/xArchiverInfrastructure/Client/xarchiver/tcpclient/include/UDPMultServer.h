// UDPServer.h

#pragma once

#ifdef _MSC_VER
#include "winsock2.h"
#endif

class UDPMultServer {

public:
	UDPMultServer();
	bool Receive(int port1, int port2);

private:

	void Init(int port1, int port2);
	void WaitForReceive();
	bool ReceiveMsg(char* msg, int sockNum);	
	void CheckMsgNumber1(char* msg);
	void CheckMsgNumber2(char* msg);
	void ReportPacketLoss();	
	void CheckSocketError();

	int sock1_;
	int sock2_;
	int port1_;
	int port2_;
	struct sockaddr_in serverAddress1_;
	struct sockaddr_in serverAddress2_;

	//counters
	int msgCounter1_;		//Keeps the number of the last message received
	int msgReceivedSum1_;	//Sums the number of packets received so far

	int msgCounter2_;		//Keeps the number of the last message received
	int msgReceivedSum2_;	//Sums the number of packets received so far
};



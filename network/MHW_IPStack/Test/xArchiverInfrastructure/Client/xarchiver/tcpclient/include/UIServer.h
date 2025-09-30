#pragma once

#include "TcpFileTransfer.h"
#include "UDPClient.h"
#include "SimpleTcpClient.h"

using namespace xArchiver;

class UIServer
{
public:
	
	void start();

private:
	enum msgType
	{
		TCP_SEND_FILE,
		TCP_RECEIVE_FILE,
		UDP_SEND,
		SIMPLE_TCP_SEND
	};

	void proccessMSg(const char* buffer);

	//Clients to run
	TcpFileTransfer tcpClient_;
	UDPClient udpClient_;
	SimpleTcpClient simpleTcpClient_;

};

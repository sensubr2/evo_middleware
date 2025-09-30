// SimpleTcpClient.h

#pragma once

class SimpleTcpClient {

public:
	SimpleTcpClient();
	bool Send(const char *ipAddr, int port, int packetsNum);

private:
	
	bool SendMsg(int sock, const char *ipAddr, int port);	

};

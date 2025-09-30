// UDPClient.h

#pragma once

class UDPClient {

public:
	UDPClient();
	bool Send(const char *ipAddr, int port);

private:

	void BuildMsg(char* msg);
	void SendMsg(int sock, const char *ipAddr, int port, char* msg);
	int counter_;//used for building numbered massages

};

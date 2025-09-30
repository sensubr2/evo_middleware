
#include "stdafx.h"
#include "UDPServer.h"
#include "UDPMultServer.h"

extern "C"
{
	void  UDPServerMain (void *pdata);	

}

void runUDPServer()
{
	UDPServer* server = new UDPServer();
	server->Receive(2500);

	//UDPMultServer* server = new UDPMultServer();
	//server->Receive(2500, 2600);
}

void UDPServerMain(void *pdata)
{
	runUDPServer();
}

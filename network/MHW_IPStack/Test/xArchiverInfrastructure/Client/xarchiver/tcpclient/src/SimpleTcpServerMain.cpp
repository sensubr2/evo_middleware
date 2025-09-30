
#include "stdafx.h"
#include "SimpleTcpServer.h"

extern "C"
{
	void  SimpleTcpServerMain (void *pdata);	

}

void runSimpleTcpServer()
{
	SimpleTcpServer* server = new SimpleTcpServer();
	server->Receive(1700, 10000);
}

void SimpleTcpServerMain(void *pdata)
{
	runSimpleTcpServer();
}

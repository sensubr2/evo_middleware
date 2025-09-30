
#include "stdafx.h"

extern "C"
{
	void  TcpServerMain (void *pdata);	

}

void runTcpServer()
{
	TcpServer* server = new TcpServer();
	server->start();
}

void TcpServerMain(void *pdata)
{
	runTcpServer();
}
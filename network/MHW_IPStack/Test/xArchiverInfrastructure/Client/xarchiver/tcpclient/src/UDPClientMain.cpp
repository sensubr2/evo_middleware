
#include "stdafx.h"
#include "UDPClient.h"

extern "C"
{
	void  UDPClientMain (void *pdata);	

}

void runUDPClient()
{
	UDPClient* client = new UDPClient();
	client->Send("10.63.14.35", 1600);
}

void UDPClientMain(void *pdata)
{
	runUDPClient();
}

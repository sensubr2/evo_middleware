
#include "stdafx.h"

extern "C"
{
	void  UIServerMain (void *pdata);	

}

void runUIServer()
{
	UIServer* server = new UIServer();
	server->start();
}

void UIServerMain(void *pdata)
{
	runUIServer();
}
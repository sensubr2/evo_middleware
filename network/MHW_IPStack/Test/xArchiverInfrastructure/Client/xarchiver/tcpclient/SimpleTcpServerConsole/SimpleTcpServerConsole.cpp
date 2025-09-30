// SimpleTcpServerConsole.cpp : Defines the entry point for the console application.
//

#include "stdafx.h"
#include <stdio.h>
#include <iostream>
#include <conio.h>
#include "SimpleTcpServer.h"

using std::cout;

int main(int argc, char* argv[])
{
	SimpleTcpServer* server = new SimpleTcpServer();
	server->Receive(1700, 10000);

	cout << "\n\------------------------------------------------\n";
	getch();

	delete server;

	cout << "\n\npress any key to exit\n";
	getch();
	return 0;
}
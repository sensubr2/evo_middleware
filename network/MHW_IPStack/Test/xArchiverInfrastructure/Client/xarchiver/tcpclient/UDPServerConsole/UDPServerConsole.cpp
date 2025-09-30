// UDPServerConsole.cpp : Defines the entry point for the console application.
//

#include "stdafx.h"
#include <stdio.h>
#include <iostream>
#include <conio.h>

using std::cout;

int main(int argc, char* argv[])
{	
	UDPServer* server = new UDPServer();
	server->Receive(2500);

	//UDPMultServer* server = new UDPMultServer();
	//server->Receive(2500, 2600);

	cout << "\n\------------------------------------------------\n";
	getch();

	delete server;

	cout << "\n\npress any key to exit\n";
	getch();
	return 0;
}

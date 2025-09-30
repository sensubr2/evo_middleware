// SimpleTcpClientConsole.cpp : Defines the entry point for the console application.
//


#include "stdafx.h"
#include <stdio.h>
#include <iostream>
#include <conio.h>
#include "SimpleTcpClient.h"

using std::cout;

int main(int argc, char* argv[])
{
	SimpleTcpClient* client = new SimpleTcpClient();

	//Server on my computer
	//client->Send("10.63.14.35", 1700, 10000);

	//server on STB
	client->Send("10.63.15.205", 1700, 10000);

	//server on another computer
	//client->Send("10.63.7.17", 1700, 10000);

	cout << "\n\------------------------------------------------\n";
	getch();

	delete client;

	cout << "\n\npress any key to exit\n";
	getch();
	return 0;
}

// UDPClientConsole.cpp : Defines the entry point for the console application.
//

#include "stdafx.h"
#include <stdio.h>
#include <iostream>
#include <conio.h>

using std::cout;

int main(int argc, char* argv[])
{
	UDPClient* client = new UDPClient();
	
	//Server on my computer
	//client->Send("10.63.14.35", 2500); 
	//client->Send("10.63.14.35", 2600); 
	
	//server on STB
	client->Send("10.63.15.205", 2500);
	//client->Send("10.63.15.205", 2600);

	//server on another computer
	//client->Send("10.63.7.17", 2500);
	
	cout << "\n\------------------------------------------------\n";
	getch();

	delete client;

	cout << "\n\npress any key to exit\n";
	getch();
	return 0;
}

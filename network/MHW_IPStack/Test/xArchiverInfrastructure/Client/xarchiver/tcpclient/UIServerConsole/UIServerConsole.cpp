// UIServerConsole.cpp : Defines the entry point for the console application.
//

#include "stdafx.h"
#include <stdio.h>
#include <string.h>
#include <iostream>
#include <conio.h>

using std::cout;

int main(int argc, char* argv[])
{
	UIServer* server = new UIServer();
	server->start();

	cout << "\n\------------------------------------------------\n";
	getch();

	delete server;

	cout << "\n\npress any key to exit\n";
	getch();
	return 0;
}
/*
int _tmain(int argc, _TCHAR* argv[])
{
	return 0;
}

*/
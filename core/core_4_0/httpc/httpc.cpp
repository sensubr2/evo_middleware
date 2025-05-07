// httpc.cpp : Defines the entry point for the console application.
//

//#include "stdafx.h"
#include <conio.h>
#include <WinSock2.h>
#include <CppUTest/TestHarness.h>
#include <CppUTest/CommandLineTestRunner.h>



int main(int argc, char* argv[])
{
	int i = 0;
	const char *args[] = { "", "-v" ,"-ojunit"};
	WSADATA wsaData;

	WSAStartup(0x202, &wsaData);


	CommandLineTestRunner::RunAllTests(2, args);
	getch();


	WSACleanup();


	return i;
}


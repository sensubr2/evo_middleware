// IntegrationTest.cpp : Defines the entry point for the console application.
//

#include "stdafx.h"

using namespace std;

static void error(const char* msg) {
	cerr << msg << endl << WSAGetLastError() << endl;
	WSACleanup();
	exit(1);
}

int _tmain(int argc, _TCHAR* argv[])
{
	WSADATA wsaData;
	if (NO_ERROR  != WSAStartup( MAKEWORD(2,2), &wsaData ))
		error("WSAStartup(): error");

	int status = XAR_run();

	WSACleanup();
	return status;
}


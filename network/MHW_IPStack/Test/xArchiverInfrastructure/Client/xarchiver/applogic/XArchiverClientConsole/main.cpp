#include "stdafx.h"

using namespace std;

static void error(const char* msg) {
	cerr << msg << endl << WSAGetLastError() << endl;
	WSACleanup();
	exit(1);
}

int cpp_main(int argc, char * argv[]) {
	set_options(argc,argv);
	WSADATA wsaData;
	if (NO_ERROR  != WSAStartup( MAKEWORD(2,2), &wsaData ))
		error("WSAStartup(): error");

	int status = XAR_run();

	WSACleanup();
	return status;
}
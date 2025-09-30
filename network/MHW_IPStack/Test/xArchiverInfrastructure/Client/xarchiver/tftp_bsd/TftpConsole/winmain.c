#include "stdafx.h"

static void error(const char* msg) {
	fprintf(stderr, "%s\n: %s\n", msg, WSAGetLastError());
	WSACleanup();
	exit(1);
}

extern int main_(int argc, char *argv[]);

int main(int argc, char *argv[]) {
	WSADATA wsaData;
	if (NO_ERROR  != WSAStartup( MAKEWORD(2,2), &wsaData ))
		error("WSAStartup(): error");

	int retval = main_(argc, argv);

	WSACleanup();
	return retval;

}

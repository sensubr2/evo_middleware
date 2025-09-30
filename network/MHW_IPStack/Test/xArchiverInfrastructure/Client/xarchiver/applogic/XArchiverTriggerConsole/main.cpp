#include "stdafx.h"

using namespace std;

void error(const char* msg) {
	cerr << msg << endl << WSAGetLastError() << endl;
	WSACleanup();
	exit(1);
}

extern XBOOL       doBackup;
extern XCATHANDLE  hCatalog;
extern XPROGHANDLE hProgram;

int cpp_main(int argc, char * argv[]) {
	set_options(argc,argv);

	WSADATA wsaData;
	if (NO_ERROR  != WSAStartup( MAKEWORD(2,2), &wsaData ))
		error("WSAStartup(): error");

	DLM_BackupPlannerEntry(hCatalog, hProgram, doBackup);

	WSACleanup();

	return 0;
}
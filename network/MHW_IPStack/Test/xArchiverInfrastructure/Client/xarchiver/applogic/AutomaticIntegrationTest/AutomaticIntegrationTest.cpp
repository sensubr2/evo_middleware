#include "stdafx.h"
#include <string.h>
#include <windows.h>


using namespace bmock;

#define MAX_PATH_LEN 1024

struct Integration_tester {
	static char SERVER_ROOT_DIR[MAX_PATH_LEN];
	static char CLIENT_ROOT_DIR[MAX_PATH_LEN];
	static char CLINET_EXE[MAX_PATH_LEN];
	static char TRIGGER_EXE[MAX_PATH_LEN];
};

//char Integration_tester::SERVER_ROOT_DIR[] = "c:\\cc\\Dyukelso_xArchiver_2\\xArchiver\\xArchiverInfrastructure\\Server";
char Integration_tester::SERVER_ROOT_DIR[] = "Server";
char Integration_tester::CLIENT_ROOT_DIR[] = "Client";
char Integration_tester::CLINET_EXE[] = "IntegrationTest.exe";
char Integration_tester::TRIGGER_EXE[] = "IntegrationTrigger.exe";

void createProcess(PROCESS_INFORMATION& pi, char* cmd, char* workingDir) {
	bool status;
	STARTUPINFOA si;

	ZeroMemory(&si, sizeof(si));
	si.cb = sizeof(si);
	ZeroMemory(&pi, sizeof(pi));

	BOOST_CHECK_NO_THROW(status = CreateProcessA( 
		NULL, // No module name (use command line). 
		cmd, // Command line. 
		NULL,             // Process handle not inheritable. 
		NULL,             // Thread handle not inheritable. 
		FALSE,            // Set handle inheritance to FALSE. 
		CREATE_NEW_PROCESS_GROUP,                // No creation flags. 
		NULL,             // Use parent's environment block. 
		workingDir,             // Use parent's starting directory. 
		&si,              // Pointer to STARTUpi_clientNFO structure.
		&pi				  // Pointer to PROCESS_INFORMATION structure.
		));
	BOOST_CHECK(status);
}

void getServerRootFullPath(char* serverPath, char* server, char* client) {
	GetCurrentDirectory(MAX_PATH_LEN-1, serverPath);
	char* p = strstr(serverPath, client);
	strcpy(p, server);
}

BMOCK_TEST(Integration_tester, testAutomaticIntegration_OK) {
	bool status;
	char cmd[MAX_PATH_LEN];
	char serverPath[MAX_PATH_LEN];
	char persistEmptyFile[MAX_PATH_LEN];
	char persistFile[MAX_PATH_LEN];
	DWORD exitCode;
	PROCESS_INFORMATION pi_client;
	PROCESS_INFORMATION pi_server;	
	PROCESS_INFORMATION pi_trigger;

	sprintf(cmd, "%s", Integration_tester::CLINET_EXE);
	createProcess(pi_client, cmd, NULL);

	getServerRootFullPath(serverPath, Integration_tester::SERVER_ROOT_DIR, Integration_tester::CLIENT_ROOT_DIR);

	sprintf(persistFile, "%s\\tests\\xArchiverIntegration.xml", serverPath);
	sprintf(persistEmptyFile, "%s\\tests\\xArchiverEmpty.xml", serverPath);
	CopyFile(persistEmptyFile, persistFile, FALSE);
	SetFileAttributes(persistFile, FILE_ATTRIBUTE_NORMAL);
	sprintf(cmd, "java -cp lib\\xmlParserAPIs.jar;lib\\xml-apis.jar;lib\\xercesImpl.jar;lib\\xArchiverServer.jar; -DxArchiver.home=%s -DxArchiver.config.url=tests\\xArchiverConfigIntegration.xml com.nds.xArchiver.Server.XArchiverServer",
		serverPath);
	createProcess(pi_server, cmd, serverPath);
	Sleep(10000);

	sprintf(cmd, "%s", Integration_tester::TRIGGER_EXE);
	createProcess(pi_trigger, cmd, NULL);

	WaitForSingleObject(pi_trigger.hProcess, 30000); //wait up to 30 seconds
	GetExitCodeProcess(pi_trigger.hProcess, &exitCode);
	BOOST_CHECK(0 == exitCode);

	BOOST_CHECK_NO_THROW(status = TerminateProcess(pi_client.hProcess,0));
	BOOST_CHECK(status);

	BOOST_CHECK_NO_THROW(status = TerminateProcess(pi_server.hProcess,0));
	BOOST_CHECK(status);

	BOOST_CHECK_NO_THROW(status = TerminateProcess(pi_trigger.hProcess,0));
	BOOST_CHECK(false == status);
}


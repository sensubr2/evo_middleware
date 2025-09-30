#include "stdafx.h"
#include <time.h>
#include <windows.h>
#include <string.h>
#include <fstream>
//#include "Thread.h"

using std::string;
using namespace xArchiver;
using namespace bmock;

struct FtpFileTransfer_tester
{
	static string FTP_SERVER_IP; 
	static int FTP_SERVER_PORT;

	static string FTP_FIREWALLED_SERVER_IP;
	static int FTP_FIREWALLED_SERVER_PORT;

	static string BINARY_FILE_SOURCE_PATH;
	static string BINARY_FILE_DEST_PATH;

	static string ASCI_FILE_SOURCE_PATH;
	static string ASCI_FILE_DEST_PATH;

	static string BINARY_BIG_FILE_DEST_PATH;
	static string BINARY_BIG_FILE_SOURCE_PATH;

	static string BIG_BINARY_FILE_SOURCE_PATH;
	static string BIG_BINARY_FILE_DEST_PATH;

	static char USERNAME[];
	static char PASSWORD[]; 

	FtpFileTransfer ftpClient_;

	FtpFileTransfer_tester() : ftpClient_(USERNAME,PASSWORD)
	{
		 //ftpClient_(FTP_SERVER_IP,USERNAME,PASSWORD);
	}

};

const int MULTIPLE_THREAD_COUNT = 3; //number of simultanious transfers to preform

string FtpFileTransfer_tester::FTP_SERVER_IP = "gate.nds.com"; 
int FtpFileTransfer_tester::FTP_SERVER_PORT = 21;
string FtpFileTransfer_tester::FTP_FIREWALLED_SERVER_IP = "gate.nds.com";
int FtpFileTransfer_tester::FTP_FIREWALLED_SERVER_PORT = 21;

string FtpFileTransfer_tester::BINARY_FILE_DEST_PATH="winamp.exe";
string FtpFileTransfer_tester::BINARY_FILE_SOURCE_PATH="Files\\winamp.exe";
string FtpFileTransfer_tester::ASCI_FILE_SOURCE_PATH="Files\\ASCIFILE.txt";
string FtpFileTransfer_tester::ASCI_FILE_DEST_PATH="ASCIFILE.txt";

string FtpFileTransfer_tester::BINARY_BIG_FILE_DEST_PATH="BigBinaryFile/disc.iso";
string FtpFileTransfer_tester::BINARY_BIG_FILE_SOURCE_PATH="Files\\disc.iso";


string FtpFileTransfer_tester::BIG_BINARY_FILE_SOURCE_PATH="Files\\disc.iso";


char FtpFileTransfer_tester::USERNAME[]="dyukel";
char FtpFileTransfer_tester::PASSWORD[]="lekuyd";

struct FileTransferParams
{
	string fileName;
};

struct MultipleDownloadThreadParams
{
	FtpFileTransfer_tester *tester;
	DWORD thread_id;
};

void FileTransferThread(FileTransferParams &params);
void FileGreaterTransfer(FileTransferParams &params);
bool FileSizeGreater(fpos_t greaterEqThen,string fileName);
void MultipleFileTransferThread(MultipleDownloadThreadParams &params);
void SendFileTestThread(FtpFileTransfer_tester &tester);
bool FileExists(const std::string& fileName);

BMOCK_TEST(FtpFileTransfer_tester, testFtpFileTransfer_Send_Receive_Binary_File) 
{
	int result;

	//DELETE NEW FILE

	BOOST_CHECK_NO_THROW(result = ftpClient_.sendFile(BINARY_FILE_SOURCE_PATH.c_str(),BINARY_FILE_DEST_PATH.c_str(),FTP_SERVER_IP.c_str() ,FTP_SERVER_PORT));
	BOOST_CHECK(result);
	BOOST_CHECK_NO_THROW(result = ftpClient_.recieveFile(BINARY_FILE_DEST_PATH.c_str(),((string)(BINARY_FILE_SOURCE_PATH + "new")).c_str(),FTP_SERVER_IP.c_str(),FTP_SERVER_PORT));
	BOOST_CHECK(result);
	
	BOOST_CHECK(FileExists(((string)(BINARY_FILE_SOURCE_PATH + "new")).c_str()));

	
	//now remove the file from the ftp server and local dir
	string command = "del " + BINARY_FILE_SOURCE_PATH + "new";
	system(command.c_str());                                                                                           
	
}

BMOCK_TEST(FtpFileTransfer_tester, testFtpFileTransfer_Send_Receive_ASCI_File) 
{
	int result;

	//delete new file

	BOOST_CHECK_NO_THROW(result = ftpClient_.sendFile(ASCI_FILE_SOURCE_PATH.c_str(),ASCI_FILE_DEST_PATH.c_str(),FTP_SERVER_IP.c_str() ,FTP_SERVER_PORT));
	BOOST_CHECK(result);
	BOOST_CHECK_NO_THROW(result = ftpClient_.recieveFile(ASCI_FILE_DEST_PATH.c_str(),((string)(ASCI_FILE_SOURCE_PATH + "new")).c_str(),FTP_SERVER_IP.c_str(),FTP_SERVER_PORT));
	BOOST_CHECK(result);

	BOOST_CHECK(FileExists(ASCI_FILE_SOURCE_PATH + "new"));

	//now remove the file from the ftp server and local dir
	string command = "del " + ASCI_FILE_SOURCE_PATH + "new";
	system(command.c_str());
}

BMOCK_TEST(FtpFileTransfer_tester, testFtpFileTransfer_Send_Receive_BIG_File) 
{
	int result;

	//delete new file

	BOOST_CHECK_NO_THROW(result = ftpClient_.sendFile(BINARY_BIG_FILE_SOURCE_PATH.c_str(),BINARY_BIG_FILE_DEST_PATH.c_str(),FTP_SERVER_IP.c_str() ,FTP_SERVER_PORT));
	BOOST_CHECK(result);
	BOOST_CHECK_NO_THROW(result = ftpClient_.recieveFile(BINARY_BIG_FILE_DEST_PATH.c_str(),((string)(BINARY_BIG_FILE_SOURCE_PATH + "new")).c_str(),FTP_SERVER_IP.c_str(),FTP_SERVER_PORT));
	BOOST_CHECK(result);

	BOOST_CHECK(FileExists(BINARY_BIG_FILE_SOURCE_PATH + "new"));

	string command = "del " +BINARY_BIG_FILE_SOURCE_PATH + "new";
	system(command.c_str());
}

BMOCK_TEST(FtpFileTransfer_tester, testFtpFileTransfer_Download_Resume) 
{
	int result;
	HANDLE threadHandle1; 
	HANDLE threadHandle2; 
	DWORD threadId;
	
	//up load file
	BOOST_CHECK_NO_THROW(result = ftpClient_.sendFile(BINARY_BIG_FILE_SOURCE_PATH.c_str(),BINARY_BIG_FILE_DEST_PATH.c_str(),FTP_SERVER_IP.c_str() ,FTP_SERVER_PORT));
	BOOST_CHECK(result);

	FileTransferParams threadParams;
	threadParams.fileName = ((string)(BINARY_BIG_FILE_SOURCE_PATH + "new")).c_str();
	
	//start aborting thread
	threadHandle1 = CreateThread(0,0,
		(LPTHREAD_START_ROUTINE)FileTransferThread,
		&threadParams, 0, &threadId);	
	//start downloading file again until aborted
	BOOST_CHECK_NO_THROW(result = ftpClient_.recieveFile(BINARY_BIG_FILE_DEST_PATH.c_str(),((string)(BINARY_BIG_FILE_SOURCE_PATH + "new")).c_str(),FTP_SERVER_IP.c_str(),FTP_SERVER_PORT));

	BOOST_CHECK(result);

	CloseHandle(threadHandle1);
	
	//start file size checking thread
	threadHandle2 = CreateThread(0,0,
		(LPTHREAD_START_ROUTINE)FileGreaterTransfer,
		&threadParams, 0, &threadId);	

	//try to upload
	BOOST_CHECK_NO_THROW(result = ftpClient_.recieveFile(BINARY_BIG_FILE_DEST_PATH.c_str(),((string)(BINARY_BIG_FILE_SOURCE_PATH + "new")).c_str(),FTP_SERVER_IP.c_str(),FTP_SERVER_PORT));

	BOOST_CHECK(result);

	WaitForSingleObject(threadHandle2, INFINITE);
}

// test checks many download uploads one after another.
BMOCK_TEST(FtpFileTransfer_tester, testFtpFileTransfer_MultipleFileDownload) 
{
	HANDLE threadHandles[MULTIPLE_THREAD_COUNT]; 
	MultipleDownloadThreadParams params[MULTIPLE_THREAD_COUNT];
	
	//start multiple file download in theads
	for(int i=0;i<MULTIPLE_THREAD_COUNT;i++)
	{
		
		params[i].tester = this;
		params[i].thread_id = i;
		threadHandles[i] = CreateThread(0,0,
			(LPTHREAD_START_ROUTINE)MultipleFileTransferThread,
			&params[i],0,&params[i].thread_id);	
	}

	WaitForMultipleObjects(2, threadHandles, TRUE /* wait for all */, INFINITE); 
}

BMOCK_TEST(FtpFileTransfer_tester, testFtpFileTransfer_TCPSessionError) 
{
	HANDLE threadHandle; 
	DWORD threadId;
	int result;

	//start file transfer thread
	threadHandle = CreateThread(0,0,
		(LPTHREAD_START_ROUTINE)FileTransferThread,
		this, 0, &threadId);	

	//give it some time to download/upload
	Sleep(900);

	//make a connection error.
	system("ipconfig /release");
	system("ipconfig /renew");

	//try to download again
	BOOST_CHECK_NO_THROW(result = ftpClient_.sendFile(BINARY_FILE_SOURCE_PATH.c_str(),BINARY_FILE_DEST_PATH.c_str(),FTP_SERVER_IP.c_str() ,FTP_SERVER_PORT));

	//check download was ok.
	BOOST_CHECK(result);
}

void FileTransferThread(FileTransferParams &params)
{
	while(!FileSizeGreater(2000,params.fileName))
	{
		//wait
	}
	system("ipconfig /release");
	system("ipconfig /renew");
}

void FileGreaterTransfer(FileTransferParams &params)
{

	Sleep(100);
	
	BOOST_CHECK(FileSizeGreater(2000,params.fileName));
}

void MultipleFileTransferThread(MultipleDownloadThreadParams &params)
{
	int result;
	string s;
	std::stringstream sid;

	sid << params.thread_id;

	sid >> s;

	BOOST_CHECK_NO_THROW(result = params.tester->ftpClient_.sendFile(params.tester->BINARY_FILE_SOURCE_PATH.c_str(),((string)(params.tester->BINARY_FILE_DEST_PATH + s)).c_str(),params.tester->FTP_SERVER_IP.c_str() ,params.tester->FTP_SERVER_PORT));
	BOOST_CHECK(result);

	BOOST_CHECK_NO_THROW(result = params.tester->ftpClient_.recieveFile(((string)(params.tester->BINARY_FILE_DEST_PATH + s)).c_str(),((string)(params.tester->BINARY_FILE_SOURCE_PATH + "new" + s)).c_str(),params.tester->FTP_SERVER_IP.c_str(),params.tester->FTP_SERVER_PORT));
	BOOST_CHECK(result);
}


bool FileSizeGreater(fpos_t greaterEqThen,string fileName)
{
	fpos_t pos;
	FILE * pFile;
	pFile = fopen (fileName.c_str(),"r");
	if(!pFile)
		return false;
	fseek (pFile,0,SEEK_END);
	
	fgetpos (pFile,&pos);
	fclose (pFile);

	if(pos>=greaterEqThen)
		return true;
	else
		return false;
}

void SendFileTestThread(FtpFileTransfer_tester &tester)
{
	int result;
	BOOST_CHECK_NO_THROW(result = tester.ftpClient_.sendFile(tester.BINARY_FILE_SOURCE_PATH.c_str(),tester.BINARY_FILE_DEST_PATH.c_str(),tester.FTP_SERVER_IP.c_str() ,tester.FTP_SERVER_PORT));
}

bool FileExists(const std::string& fileName)
{
	return std::ifstream(fileName.c_str()) != NULL;
}
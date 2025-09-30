#include <stdafx.h>

using namespace xArchiver;


IFileTransfer* IFileTransfer::createFileTransfer()
{
	return new FtpFileTransfer("dyukel","lekuyd");
}

bool FtpFileTransfer::isLibInit_ = false;
FTPLibraryInfo FtpFileTransfer::li_;

FtpFileTransfer::FtpFileTransfer(const char *userName,const char *password)
{
	if(!isLibInit_)
	{
		InitWinsock(); 
		FTPInitLibrary(&li_);
		isLibInit_ = true;
	}
	
	this->userName = new char[strlen(userName)];
	this->password = new char[strlen(password)];

	strcpy(this->userName, userName);
    strcpy(this->password, password);
}

FtpFileTransfer::~FtpFileTransfer()
{
	//DisposeWinsock();
}

int FtpFileTransfer::sendFile(const char *localFileName,const char *remoteSaveAsName,const char *ipAddr,int port)
{
	int result;
	FTPConnectionInfo ci_ = initConnectionSettings(ipAddr,port);
	
	if ((result = FTPOpenHost(&ci_)) < 0) 
	{
		fprintf(stderr, "Cannot open hosxt: %s.\n", FTPStrError(result));
		return false;
	}

	
	result = FTPPutOneFile3(&ci_,localFileName, remoteSaveAsName, kTypeAscii, -1, kAppendNo,
		NULL, "~", kResumeYes, kDeleteNo, kNoFTPConfirmResumeUploadProc, 0);


	FTPCloseHost(&ci_);
	
	if(result < 0)
		return false;
	else
		return true;
}

int FtpFileTransfer::recieveFile(const char *remoteFile,const char *localSaveAsName,const char *ipAddr,int port)
{
	FTPConnectionInfo ci_ = initConnectionSettings(ipAddr,port);

	int result;

	if ((result = FTPOpenHost(&ci_)) < 0) 
	{
		fprintf(stderr, "Cannot open host: %s.\n", FTPStrError(result));
		return false;
	}

	result = FTPGetOneFile2(&ci_, remoteFile, localSaveAsName,kTypeBinary, -1, kResumeYes, kAppendNo);	
	fprintf(stderr, "Cannot download file: %s.\n", FTPStrError(result));

	FTPCloseHost(&ci_);

	if(result < 0)
		return false;
	else
		return true;
}

FTPConnectionInfo FtpFileTransfer::initConnectionSettings(const char *ipAddr,int port)
{

	FTPConnectionInfo ci_;
	
	FTPInitConnectionInfo(&li_, &ci_, kDefaultFTPBufSize);
	
	strcpy(ci_.host, ipAddr);
	strcpy(ci_.user,userName);
	strcpy(ci_.pass,password);

	ci_.port=port;
	
	return ci_;
}
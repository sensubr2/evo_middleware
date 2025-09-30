#pragma once

#include "ncftp.h"
#include "IFileTransfer.h"


namespace xArchiver 
{
	class FtpFileTransfer : public IFileTransfer
	{
	public:

		FtpFileTransfer(const char *userName,const char *password);
		virtual ~FtpFileTransfer();
		virtual int sendFile(const char *source,const char *dest,const char *ipAddr,int port);
		virtual int recieveFile(const char *dest,const char *source,const char *ipAddr,int port);
		
		
	private:
		static FTPLibraryInfo li_;
		static bool isLibInit_;

		char *userName;
		char *password;

		FTPConnectionInfo initConnectionSettings(const char *ipAddr,int port);
	};
}
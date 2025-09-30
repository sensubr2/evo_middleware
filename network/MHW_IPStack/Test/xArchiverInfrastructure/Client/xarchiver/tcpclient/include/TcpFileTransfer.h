#pragma once

#include "IFileTransfer.h"

namespace xArchiver 
{
	class TcpFileTransfer : public IFileTransfer
	{
	public:

		TcpFileTransfer();
		virtual ~TcpFileTransfer();
		virtual int sendFile(const char *local,const char *dest,const char *ipAddr,int port );
		virtual int recieveFile(const char *dest,const char *local,const char *ipAddr,int port );

	private:
		int ConnectToHost(const char* ipAddr,int port);		
		
		void InvokeSendCommand(const char *fileName,const char *destFileName,int socketDescriptor);
		int InvokeReceiveCommand(const char *fileName,int &fileSize, int socketDescriptor);		

		static bool libInitialized;
	};
}

#pragma once

namespace xArchiver 
{

	class IFileTransfer
	{
	public:
		static IFileTransfer* createFileTransfer();
		virtual ~IFileTransfer(){}
		virtual int sendFile(const char *local,const char *dest,const char *ipAddr,int port)=0;
		virtual int recieveFile(const char *dest,const char *local,const char *ipAddr,int port)=0;
	};


}

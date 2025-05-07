#ifndef APP_DATA_H
#define APP_DATA_H

#include <string.h>
//#include "amsData.h"

class AppData : public AmsData{
public:
	AppData() : AmsData(512),
		appId_(0),
		provId_(0),
		networkId_(0),
		transponderId_(0),
		serviceId_(0){}

	long  GetAppId()       {return appId_;}
	long  GetProvId()      {return provId_;}
	unsigned short GetNetwork()					{return networkId_;}
	unsigned short GetTransponder()             {return transponderId_;}
	unsigned short GetService()					{return serviceId_;}
	void SetApp(long appId, long provId){appId_ = appId; provId_ = provId;}
	void  SetProgram(unsigned short networkId, unsigned short transponder, unsigned short service) {networkId_ = networkId;
	transponderId_ = transponder;
	serviceId_ = service;}


private:
	long      appId_;
	long      provId_;
	unsigned short   networkId_;
	unsigned short   transponderId_;
	unsigned short   serviceId_;
	
};

class PrivateData : public AmsData{
public:
	PrivateData() :AmsData(1024){}
	char* GetPrivateData() {return privateData_;}
	void SetPrivateData(const char *data)     {memcpy(privateData_, data, 16);}

private:
	char      privateData_[16];

};

#endif

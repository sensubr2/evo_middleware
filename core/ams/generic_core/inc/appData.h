#ifndef APP_DATA_H
#define APP_DATA_H

#include <string.h>
#include <framework/inc/amsData.h>

class AppData : public AmsData{
public:
	AppData() : AmsData(512), appId_(0), provId_(0){}
	long  GetAppId()       {return appId_;}
	long  GetProvId()      {return provId_;}
	void SetApp(long appId, long provId){appId_ = appId; provId_ = provId;}


private:
	long      appId_;
	long      provId_;
	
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

#ifndef APP_DATA_H
#define APP_DATA_H

/* hmm... #include "data.h" */

class AppData : public AmsData{
public:
	AppData() : AmsData(8), appId_(0), producerId_(0){}
	char GetAppId()        {return appId_;}
	char GetProducerId()   {return producerId_;}
	
private:
	char      appId_;
	char      producerId_;
};

#endif

#ifndef BARB_DATA_H
#define BARB_DATA_H

#include <framework/inc/outBuffer.h>

class BarbData {
public:
	BarbData(){} 
	virtual void  WriteData(OutBufferBe &b){}

};


class BarbLiveData : public BarbData{
public:
	BarbLiveData():networkId_(0), transponderId_(0), serviceId_(0){}
	virtual void Write(OutBufferLe &b);
	void operator= (BarbLiveData& other);	
	bool operator==(BarbLiveData& other);

	unsigned short GetNetwork()					{return networkId_;}
	unsigned short GetTransponder()             {return transponderId_;}
	unsigned short GetService()					{return serviceId_;}

	void  SetLiveData(unsigned short ni, unsigned long t, unsigned long s)
	      {networkId_ = ni;
	       transponderId_ = (unsigned short)t;
	       serviceId_ = (unsigned short)s;}

	
	void Reset   (){SetLiveData(0,0,0);}
	
private:
	unsigned short   networkId_;
	unsigned short   transponderId_;
	unsigned short   serviceId_;
};


class BarbPlayData : public BarbData{
public:
	BarbPlayData():serviceKey_(0), recordedTime_(0), speed_(0){} 
	virtual void   Write    (OutBufferLe &b);
	void operator= (BarbPlayData& other);	
	bool operator==(BarbPlayData& other);

	short          GetServiceKey()              {return (short)serviceKey_;}
	long           GetRecordedTime()            {return recordedTime_;}
	char           GetSpeed()                   {return getSpeedChar(speed_);}

	void  SetPlayData(long sk, long rt, long s)
	                 {serviceKey_   = sk;
	                  recordedTime_ = rt;
	                  speed_ =  s;}
	void Reset   (){SetPlayData(0,0,0);}   

private:
	char           getSpeedChar(long speed);
	long           serviceKey_;
	long            recordedTime_;
	long            speed_;
};


#endif



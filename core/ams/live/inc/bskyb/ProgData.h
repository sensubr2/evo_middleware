#ifndef PROG_DATA_H
#define PROG_DATA_H

#include <framework/inc/amsData.h>

#define INVALID_TRACK 0xff

class ProgData  : public AmsData{
public:
	ProgData() : AmsData(1) 
		,networkId_(0)
		, transponderId_(0)
		, serviceId_(0)
		, videoTrack_(INVALID_TRACK)
		, audioTrack_(INVALID_TRACK)
		, dataTrack_(INVALID_TRACK)
		, videoFlag_(0)
		, appId_(0)
		, producerId_(0)
		, ServiceKey_(0)
		, recordedTime_(0)
		, speed_(0) 
	{}
	unsigned short GetNetwork()					{return networkId_;}
	unsigned short GetTransponder()             {return transponderId_;}
	unsigned short GetService()					{return serviceId_;}

	void  SetProgram(unsigned short networkId, unsigned short transponder, unsigned short service) {networkId_ = networkId;
	transponderId_ = transponder;
	serviceId_ = service;}
	unsigned char  GetVideo()     {return (char)videoTrack_;}
	unsigned char  GetAudio()     {return (char)audioTrack_;}
	unsigned char  GetData()      {return (char)dataTrack_;}
	unsigned char  GetVideoFlag() {return videoFlag_;}
	void  SetVideo      (unsigned char streamTag){videoTrack_ = streamTag; }
	void  SetAudio      (unsigned char streamTag){audioTrack_ = streamTag; }
	void  SetData       (unsigned char streamTag){dataTrack_  = streamTag; } 
	void  SetVideoFlag  (unsigned char videoFlag){videoFlag_ = videoFlag; } 

	unsigned char  GetAppId()     {return appId_;}
	unsigned char  GetProducerId(){return producerId_;}
	
	void SetAppId(unsigned char appId)     {appId_=appId;}
	void setProducerId(unsigned char producerId){producerId_=producerId;}

	void Reset(){SetProgram(0,0,0);}

	
	short GetServiceKey()                 {return ServiceKey_;}
	long  GetRecordedTime()              {return recordedTime_;}
	long  GetSpeed()                     {return speed_;}
	char  GetReviewBufferFlag()          {return reviewBufferFlag_;}
	void  SetChannelKey(short ck)        {ServiceKey_ = ck;}
	void  SetRecordedTime(long rt)       {recordedTime_ = rt;}
	void  SetSpeed(long s)               {speed_ = s;}
	void  SetReviewBufferFlag(char f)    {reviewBufferFlag_ = f;}
	

private:
	unsigned short   networkId_;
	unsigned short   transponderId_;
	unsigned short   serviceId_;
	unsigned char	 videoTrack_;
	unsigned char    audioTrack_;
	unsigned char    dataTrack_;
	unsigned char	 videoFlag_;
	unsigned char	 appId_;
	unsigned char	 producerId_;

	short           ServiceKey_;
	long            recordedTime_;
	long            speed_;
	char			reviewBufferFlag_;
};


#endif



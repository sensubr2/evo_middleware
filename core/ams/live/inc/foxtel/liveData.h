#ifndef LIVE_DATA_H
#define LIVE_DATA_H

#include "amsData.h"

#define INVALID_TRACK 0xffffffff

class LiveData  : public AmsData{
public:
	LiveData() : AmsData(1) 
		        ,networkId_(0)
				, transponderId_(0)
				, serviceId_(0)
				, videoTrack_(INVALID_TRACK)
				, audioTrack_(INVALID_TRACK)
				, dataTrack_(INVALID_TRACK)
				, videoFlag_(0)
				, appId_(0)
				, producerId_(0)
	{}
	unsigned short GetNetwork()					{return networkId_;}
	unsigned short GetTransponder()             {return transponderId_;}
	unsigned short GetService()					{return serviceId_;}
	
	void  SetProgram(unsigned short networkId, unsigned short transponder, unsigned short service) {networkId_ = networkId;
																		 transponderId_ = transponder;
														                 serviceId_ = service;}
	unsigned long  GetVideo()     {return videoTrack_;}
	unsigned long  GetAudio()     {return audioTrack_;}
	unsigned long  GetData()      {return dataTrack_;}
	unsigned char  GetVideoFlag() {return videoFlag_;}
	void  SetVideo      (unsigned long streamTag){videoTrack_ = streamTag; }
	void  SetAudio      (unsigned long streamTag){audioTrack_ = streamTag; }
	void  SetData       (unsigned long streamTag){dataTrack_  = streamTag; } 
	void  SetVideoFlag  (unsigned char videoFlag){videoFlag_ = videoFlag; } 

	unsigned char  GetAppId()     {return appId_;}
	unsigned char  GetProducerId(){return producerId_;}
	void Reset(){SetProgram(0,0,0);}

private:
	unsigned short   networkId_;
	unsigned short   transponderId_;
	unsigned short   serviceId_;
	unsigned long	 videoTrack_;
	unsigned long    audioTrack_;
	unsigned long    dataTrack_;
	unsigned char	 videoFlag_;
	unsigned char	 appId_;
	unsigned char	 producerId_;
};


#endif



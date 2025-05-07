#ifndef LIVE_DATA_H
#define LIVE_DATA_H

#include <framework/inc/amsData.h>

#define INVALID_TRACK   0xffff

class LiveData  : public AmsData{
public:
	LiveData() : AmsData(1)
				,networkId_(0)
				,transponderId_(0)
				,serviceId_(0)
				,videoTrack_((unsigned short)INVALID_TRACK)
				,audioTrack_((unsigned short)INVALID_TRACK)
				,dataTrack_((unsigned short)INVALID_TRACK){}
	unsigned short GetNetworkId()    {return networkId_;}
	unsigned char  GetTransponderId(){return transponderId_;}
	unsigned long  GetServiceId()    {return serviceId_;}
	unsigned short GetVideo()        {return videoTrack_;}
	unsigned short GetAudio()        {return audioTrack_;}
	unsigned short GetData()         {return dataTrack_;}
	void  SetNetworkId(unsigned short network){networkId_ = network;}
	void  SetTransponderId(unsigned char transponder){transponderId_ = transponder;}
	void  SetServiceId(unsigned long service){serviceId_ = service;}
	void  SetVideo (unsigned short streamTag){videoTrack_ = streamTag;}
	void  SetAudio (unsigned short streamTag){audioTrack_ = streamTag;}
	void  SetData  (unsigned short streamTag){dataTrack_  = streamTag;} 
	void Reset(){SetNetworkId(0);}
	
private:
	unsigned short        networkId_;
	unsigned char		 transponderId_;
	unsigned long         serviceId_;
	unsigned short        videoTrack_;
	unsigned short        audioTrack_;
	unsigned short        dataTrack_;
};


#endif



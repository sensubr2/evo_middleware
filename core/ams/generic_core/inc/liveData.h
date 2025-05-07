#ifndef LIVE_DATA_H
#define LIVE_DATA_H

#include <framework/inc/amsData.h>

#define INVALID_TRACK   0xffffffff

class LiveData  : public AmsData{
public:
	LiveData() : AmsData(1)
				,networkId_(0)
				,transponderId_(0)
				,serviceId_(0)
				,videoTrack_(INVALID_TRACK)
				,audioTrack_(INVALID_TRACK)
				,dataTrack_(INVALID_TRACK){}
	unsigned long  GetNetworkId()    {return networkId_;} /* hmm change to GetNetwork() */
	unsigned long  GetTransponderId(){return transponderId_;} /* hmm change to GetTransponder() */
	unsigned long  GetServiceId()    {return serviceId_;} /* hmm change to GetService() */
	unsigned long  GetVideo()        {return videoTrack_;}
	unsigned long  GetAudio()        {return audioTrack_;}
	unsigned long  GetData()         {return dataTrack_;}
	void  SetNetworkId(unsigned long network){networkId_ = network;} /* hmm change to SetNetwork() */
	void  SetTransponderId(unsigned long transponder){transponderId_ = transponder;} /* hmm change to SetTransponder() */
	void  SetServiceId(unsigned long service){serviceId_ = service;} /* hmm change to SetService() */
	void  SetVideo (unsigned long streamTag){videoTrack_ = streamTag;}
	void  SetAudio (unsigned long streamTag){audioTrack_ = streamTag;}
	void  SetData  (unsigned long streamTag){dataTrack_  = streamTag;} 
	void Reset(){SetNetworkId(0);}
	
private:
	unsigned long        networkId_;
	unsigned long		 transponderId_;
	unsigned long        serviceId_;
	unsigned long        videoTrack_;
	unsigned long        audioTrack_;
	unsigned long        dataTrack_;
};


#endif



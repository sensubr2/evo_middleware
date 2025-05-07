#ifndef LIVE_DATA_H
#define LIVE_DATA_H

#include <framework/inc/amsData.h>

#define INVALID_TRACK   0xffff

class LiveData  : public AmsData{
public:
	LiveData() : AmsData(1)
				,channelObjectId_(0)
				,videoTrack_((unsigned short)INVALID_TRACK)
				,audioTrack_((unsigned short)INVALID_TRACK)
				,dataTrack_((unsigned short)INVALID_TRACK){}

	long GetChannelObject(){return channelObjectId_;}
	unsigned short GetVideo()    {return videoTrack_;}
	unsigned short GetAudio()    {return audioTrack_;}
	unsigned short GetData()     {return dataTrack_;}
	void  SetChannelObject(long channelObj){channelObjectId_ = channelObj;}
	void  SetVideo (unsigned short streamTag){videoTrack_ = streamTag;}
	void  SetAudio (unsigned short streamTag){audioTrack_ = streamTag;}
	void  SetData  (unsigned short streamTag){dataTrack_  = streamTag;} 
	void Reset(){SetChannelObject(0);}
	
private:
	long				  channelObjectId_;
	unsigned short        videoTrack_;
	unsigned short        audioTrack_;
	unsigned short        dataTrack_;
};


#endif



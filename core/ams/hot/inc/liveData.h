#ifndef LIVE_DATA_H
#define LIVE_DATA_H

#include <framework/inc/amsData.h>

#define INVALID_TRACK 0xff

class LiveData  : public AmsData{
public:
	LiveData() : AmsData(1) 
		        ,networkId_(0)
				, transponderId_(0)
				, serviceId_(0)
				, videoTrack_(INVALID_TRACK) 
				, audioTrack_(INVALID_TRACK)
				, dataTrack_(INVALID_TRACK)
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
	
	void  SetVideo      (unsigned char streamTag){videoTrack_ = streamTag; }
	void  SetAudio      (unsigned char streamTag){audioTrack_ = streamTag; }
	void  SetData       (unsigned char streamTag){dataTrack_  = streamTag; } 

	void Reset(){SetProgram(0,0,0);}

private:
	unsigned short   networkId_;
	unsigned short   transponderId_;
	unsigned short   serviceId_;
	unsigned char	 videoTrack_;
	unsigned char    audioTrack_;
	unsigned char    dataTrack_;
};


#endif



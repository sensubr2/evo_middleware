#ifndef DVR_DATA_H
#define DVR_DATA_H


#include <framework/inc/amsData.h>

class DvrData  : public AmsData{
public:
	DvrData() : AmsData(64), 
				channelObjectId_(0),
				startRecord_(0),
				endRecord_(0),
				recordedTime_(0),
				reviewBufferFlag_(0),
				bookingType_(0),
	            liveNetworkId_(0),
				liveTransponderId_(0),
				liveServiceId_(0){}

	long GetChannelObgect()     {return channelObjectId_;}
	long GetStream()            {return streamId_;}
	long GetNetwork()           {return networkId_;}
	long GetStartRecord()       {return startRecord_;}
	long GetEndRecord()         {return endRecord_;}
	long GetRecordedTime()      {return recordedTime_;}
	char GetReviewBufferFlag()  {return reviewBufferFlag_;}
	long GetBookingType()       {return bookingType_;}

	/* For Bookable Promo Channel */
	unsigned short GetLiveNetwork()					{return liveNetworkId_;}
	unsigned short GetLiveTransponder()             {return liveTransponderId_;}
	unsigned short GetLiveService()					{return liveServiceId_;}
				
	void SetChannelObject(long coId) {channelObjectId_ = coId;}
	void SetStream(long strId)       {streamId_ = strId;}
	void SetNetwork(long netwId)     {networkId_ = netwId;}
	void SetStartRecord(long sr)	 {startRecord_     = sr;}
	void SetEndRecord(long er)		 {endRecord_       = er;}
	void SetRecordedTime(long rt)    {recordedTime_    = rt;}
	void SetReviewBufferFlag(char f) {reviewBufferFlag_ = f;}
	void SetBookingType(long bt)     {bookingType_ = bt;}

	/* For Bookable Promo Channel */
	void  SetProgram(unsigned short networkId, unsigned short transponder, unsigned short service)
	{liveNetworkId_ = networkId;
	liveTransponderId_ = transponder;
	liveServiceId_ = service;}
	
private:
	long channelObjectId_; /* service_id */
	long streamId_; /* transport_stream_id */
	long networkId_; /* original_network_id */
	long startRecord_;
	long endRecord_;
	long recordedTime_;
	char reviewBufferFlag_;
	long bookingType_;
	/* For Bookable Promo Channel */
	unsigned short   liveNetworkId_;
	unsigned short   liveTransponderId_;
	unsigned short   liveServiceId_;
	
};



#endif

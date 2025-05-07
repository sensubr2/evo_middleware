#ifndef DVR_DATA_H
#define DVR_DATA_H


#include <framework/inc/amsData.h>

class DvrData  : public AmsData{
public:
	DvrData() : AmsData(64), 
				channelObjectId_(0),
				startRecord_(0),
				endRecord_(0),
				recordedTime_(0){}

	long GetChannelObgect()     {return channelObjectId_;}
	long GetStream()            {return streamId_;}
	long GetNetwork()           {return networkId_;}
	long GetStartRecord()       {return startRecord_;}
	long GetEndRecord()         {return endRecord_;}
	long GetRecordedTime()      {return recordedTime_;}
	char GetReviewBufferFlag()  {return reviewBufferFlag_;}
				
	void SetChannelObject(long coId) {channelObjectId_ = coId;}
	void SetStream(long strId)       {streamId_ = strId;}
	void SetNetwork(long netwId)     {networkId_ = netwId;}
	void SetStartRecord(long sr)	 {startRecord_     = sr;}
	void SetEndRecord(long er)		 {endRecord_       = er;}
	void SetRecordedTime(long rt)    {recordedTime_    = rt;}
	void SetReviewBufferFlag(char f) {reviewBufferFlag_ = f;}
	
private:
	long channelObjectId_; /* service_id */
	long streamId_; /* transport_stream_id */
	long networkId_; /* original_network_id */
	long startRecord_;
	long endRecord_;
	long recordedTime_;
	char reviewBufferFlag_;
	
};



#endif

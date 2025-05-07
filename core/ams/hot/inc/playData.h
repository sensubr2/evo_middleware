#ifndef PLAY_DATA_H
#define PLAY_DATA_H

#include <framework/inc/amsData.h>

class PlayData : public AmsData{
public:
	PlayData() : AmsData(2),
		channelKey_(0),
		recordedTime_(0),speed_(0) {}

	short GetChanneKey()                 {return channelKey_;}
	long  GetRecordedTime()              {return recordedTime_;}
	long  GetSpeed()                     {return speed_;}
	char  GetReviewBufferFlag()          {return reviewBufferFlag_;}
	void  SetChannelKey(short ck)        {channelKey_ = ck;}
	void  SetRecordedTime(long rt)       {recordedTime_ = rt;}
	void  SetSpeed(long s)               {speed_ = s;}
	void  SetReviewBufferFlag(char f)    {reviewBufferFlag_ = f;}
	void  Reset(){SetChannelKey(0);}

private:
	short           channelKey_;
	long            recordedTime_;
	long            speed_;
	char			reviewBufferFlag_;
};


#endif


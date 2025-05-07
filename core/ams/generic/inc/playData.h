#ifndef PLAY_DATA_H
#define PLAY_DATA_H

#include <framework/inc/amsData.h>

#ifdef XCATALOG_XTV_S_ASSET_ID_LEN
#define ASSET_ID_LEN XCATALOG_XTV_S_ASSET_ID_LEN
#else
#define ASSET_ID_LEN 20
#endif

class PlayData : public AmsData{
public:
	PlayData() : AmsData(2),
		channelKey_(0),
		recordedTime_(0), reviewBufferFlag_(0),speed_(0), offset_(0),
	    bookingType_(0), progId_(0), catalogId_(0),assetIdLen_(0) {}

	short GetChannelKey()            {return channelKey_;}
	long  GetRecordedTime()         {return recordedTime_;}
	long  GetSpeed()                {return speed_;}
	char  GetReviewBufferFlag()     {return reviewBufferFlag_;}
	long  GetBookingType()          {return bookingType_;}
	unsigned long	GetProgId()				{return progId_;}
	unsigned long	GetCatalogId()			{return catalogId_;}
	long			GetOffset()				{return offset_;}
	char			GetAssetIdLen()			{return assetIdLen_;}
	char*			GetAssetId()			{return assetId_;}

	void    SetChannelKey(short ck)        {channelKey_ = ck;}
	void    SetRecordedTime(long rt)       {recordedTime_ = rt;}
	void    SetSpeed(long s)               {speed_ = s;}
	void	SetReviewBufferFlag(char f)    {reviewBufferFlag_ = f;}
	void	SetBookingType(long bt)         {bookingType_ = bt;}
	void	SetProgId(unsigned long progId)			{progId_ = progId;}
	void	SetCatalogId(unsigned long catalogId)	{catalogId_ = catalogId;}
	void	SetOffset(long o)						{offset_ = o;}
	void	SetAssetId(const char* a, char len)		{AMS_Memcpy(assetId_, (void*)a, len); assetIdLen_ = len;}
	void    Reset(){SetChannelKey(0);}

private:
	short           channelKey_;
	long            recordedTime_;
	char			reviewBufferFlag_;
	long			speed_;
	long			offset_;
	long            bookingType_;
	unsigned long	progId_;
	unsigned long	catalogId_;
	char			assetIdLen_;
	char			assetId_[ASSET_ID_LEN];
};


#endif


#ifndef DVR_DATA_H
#define DVR_DATA_H

#include <framework/inc/amsData.h>
#include "x37_ctlg.h"

#ifdef XCATALOG_XTV_S_ASSET_ID_LEN
#define ASSET_ID_LEN XCATALOG_XTV_S_ASSET_ID_LEN
#else
#define ASSET_ID_LEN 20
#endif

class DvrData  : public AmsData{
public:
	DvrData() : AmsData(64), 
				channelObjectId_(0),
				startRecord_(0),
				endRecord_(0),
				recordedTime_(0){}

	unsigned long GetChannelObgect()     {return channelObjectId_;}
	unsigned long GetStream()            {return streamId_;}
	unsigned long GetNetwork()           {return networkId_;}
	unsigned long GetStartRecord()       {return startRecord_;}
	unsigned long GetEndRecord()         {return endRecord_;}
	unsigned long GetRecordedTime()      {return recordedTime_;}
	unsigned long GetCimpDuration()		{return cimpDuration_;}
	unsigned long GetDownloadSize()		{return downloadSize_;}
	unsigned long GetFinalDownloadSize(){return finalDownloadSize_;}
	unsigned long GetCatalogId()		{return catalog_id_;}
	unsigned long GetClassificationId() {return classification_id_;}
	unsigned long GetOfferId()		{return offer_id_;}
	unsigned char GetReviewBufferFlag()  {return reviewBufferFlag_;}
	unsigned char GetCompletionStat()	{return completion_stat_;}
	unsigned char GetDownloadStat()		{return download_stat_;}
	unsigned char GetStopReas()			{return stop_reas_;}
    unsigned char GetPurchaseStatus()   {return purchaseStatus_;}
	char GetAssetIdLen()				{return assetIdLen_;}
	char* GetAssetId()					{return assetId_;}
				
	void SetChannelObject(unsigned long coId) {channelObjectId_ = coId;}
	void SetStream(unsigned long strId)       {streamId_ = strId;}
	void SetNetwork(unsigned long netwId)     {networkId_ = netwId;}
	void SetStartRecord(unsigned long sr)	 {startRecord_     = sr;}
	void SetEndRecord(unsigned long er)		 {endRecord_       = er;}
	void SetRecordedTime(unsigned long rt)    {recordedTime_    = rt;}
	void SetCimpDuration(unsigned long cd)		{cimpDuration_		= cd;}
	void SetDownloadSize(unsigned long ds)		{downloadSize_      = ds;}
	void SetFinalDownloadSize(unsigned long fds){finalDownloadSize_	= fds;}
	void SetReviewBufferFlag(unsigned char f) {reviewBufferFlag_ = f;}
	void SetCatalogId(unsigned long s)   {catalog_id_ = s;}
	void SetClassificationId(unsigned long s)   {classification_id_ = s;}
	void SetOfferId(unsigned long s)   {offer_id_ = s;}
	void SetCompletionStat(unsigned char s)		{completion_stat_	= s;}
	void SetDownloadStat(unsigned char s)		{download_stat_		= s;}
	void SetStopReas(unsigned char s)			{stop_reas_			= s;}
    void SetPurchaseStatus(unsigned char s)    {purchaseStatus_ = s;}
	void SetAssetId(const char* a, char len)	{AMS_Memcpy(assetId_, (void*)a, len); assetIdLen_ = len;}
	
private:
	unsigned long channelObjectId_; /* service_id */
	unsigned long streamId_; /* transport_stream_id */
	unsigned long networkId_; /* original_network_id */
	unsigned long startRecord_;
	unsigned long endRecord_;
	unsigned long recordedTime_;
	unsigned long	cimpDuration_;
	unsigned long	downloadSize_;
	unsigned long	finalDownloadSize_;
	unsigned long   catalog_id_;
	unsigned long   classification_id_;
	unsigned long   offer_id_;
	unsigned char reviewBufferFlag_;
	unsigned char	download_stat_;
	unsigned char	completion_stat_;
	unsigned char	stop_reas_;
	unsigned char purchaseStatus_;
	char			assetIdLen_;
	char			assetId_[ASSET_ID_LEN];
	
};



#endif

#ifndef PLAY_DATA_H
#define PLAY_DATA_H

#include <framework/inc/amsData.h>
#include <framework/inc/PscAdapter.h>

#ifdef XCATALOG_XTV_S_ASSET_ID_LEN
#define ASSET_ID_LEN XCATALOG_XTV_S_ASSET_ID_LEN
#else
#define ASSET_ID_LEN 20
#endif

#ifdef XCATALOG_CONTENT_ID_MAX_LEN
#define CONTENT_ID_MAX_LEN XCATALOG_CONTENT_ID_MAX_LEN
#else
#define CONTENT_ID_MAX_LEN 128
#endif

#define SERVER_ID_MAX_LEN 128

class PlayData : public AmsData{
public:
	PlayData() : AmsData(2),
		channelObjectId_(0),
		recordedTime_(0),speed_(0) {}

	unsigned long	GetChannelObjectId()	{return channelObjectId_;}
	unsigned long	GetStream()				{return streamId_;}
	unsigned long	GetNetwork()			{return networkId_;}
	unsigned long	GetRecordedTime()		{return recordedTime_;}
	unsigned long	GetCatalogId()			{return catalogId_;}
	char			GetGroupIdLen()			{return groupIdLen_;}
	char*			GetGroupId()			{return groupId_;}
	long			GetOffset()				{return offset_;}
	long			GetStartOffset()		{return startOffset_;}
	long			GetEndOffset()			{return endOffset_;}
	char			GetAssetIdLen()			{return assetIdLen_;}
	char*			GetAssetId()			{return assetId_;}
	char			GetProgIdLen()			{return progIdLen_;}
	char*			GetProgId()				{return progId_;}
	long			GetSpeed()				{return speed_;}
	unsigned char	GetReviewBufferFlag()	{return reviewBufferFlag_;}
	long 			GetDuration()			{return duration_;}
	void	SetChannelObjectId(unsigned long coId)	{channelObjectId_ = coId;}
	void	SetCatalogId(unsigned long catalogId)	{catalogId_ = catalogId;}
	void	SetStream(unsigned long strId)			{streamId_ = strId;}
	void	SetNetwork(unsigned long netwId)		{networkId_ = netwId;}
	void	SetRecordedTime(unsigned long rt)		{recordedTime_ = rt;}
	void	SetSpeed(long s)						{speed_ = s;}
	void	SetOffset(long o)						{offset_ = o;}
	void	SetStartOffset(long so)					{startOffset_ = so;}
	void	SetEndOffset(long eo)					{endOffset_ = eo;}
	void	SetAssetId(const char* a, char len)	 	{AMS_Memset(assetId_, 0, ASSET_ID_LEN); AMS_Memcpy(assetId_, (void*)a, len); assetIdLen_ = len;}
	void	SetGroupId(const char* g, char len)		{AMS_Memcpy(groupId_, (void*)g, len); groupIdLen_ = len;}
	void	SetProgId(const char* c, char len)		{AMS_Memcpy(progId_, (void*)c, len); progIdLen_ = len;}
	void	SetReviewBufferFlag(unsigned char f)	{reviewBufferFlag_ = f;}
	void	SetDuration(long dur)					{duration_ = dur;}
	void	Reset()									{SetChannelObjectId(0);}
#ifdef AMS_PLAYBACK_EXTENDED_EVENT
	char	GetServerIdLen()						{return serverIdLen_;}
	char*	GetServerId()							{return serverId_;}
	void	SetServerId(const char* a, char len)	{AMS_Memset(serverId_, 0, SERVER_ID_MAX_LEN); AMS_Memcpy(serverId_, (void*)a, len); serverIdLen_ = len;}
#endif

private:
	unsigned long	channelObjectId_; /* service_id */
	unsigned long	streamId_; /* transport_stream_id */
	unsigned long	networkId_; /* original_network_id */
	unsigned long	recordedTime_;
	unsigned long	catalogId_;
	long			speed_;
	long			offset_;
	long			startOffset_;
	long			endOffset_;
	char			assetIdLen_;
	char			assetId_[ASSET_ID_LEN];
	char			groupIdLen_;
	char			groupId_[CONTENT_ID_MAX_LEN];
	char			progIdLen_;
	char			progId_[CONTENT_ID_MAX_LEN];
	unsigned char	reviewBufferFlag_;
	long			duration_;
#ifdef AMS_PLAYBACK_EXTENDED_EVENT
	char			serverId_[SERVER_ID_MAX_LEN];
	unsigned char	serverIdLen_;
#endif
};


#endif


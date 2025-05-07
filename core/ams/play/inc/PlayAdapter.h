#ifndef PLAY_ADAPTER_H_
#define PLAY_ADAPTER_H_

#include <framework/inc/PscAdapter.h>
class PscClient;

typedef enum{
	PB_REGULAR,  
	PB_BDL,
	PB_PDL,
	PB_RESET
}PB_ReportType;

class PlayAdapter : public PscAdapter{
public:
	PlayAdapter();
	virtual void ProcessNotification(unsigned short clientId, void* payload);
	virtual void ProcessNotification(unsigned short message);
	unsigned long startOffset;
	unsigned long endOffset;
#ifdef AMS_REMOTE_PB_LOGGING
	void IsMrdvrEvent();
	XSTATUS FindCatProgHandle(XPROGRAM_ID id);
	void FreeProgramHandle();
	void SetLocatorEvent();
	unsigned char IsReviewBuffer();
	void GetCatAssetId(char* data, char* data_len);
	char GetCatGroupIdLen();
	void GetGroupId(char* data);
	char GetCatContentIdLen();
	void GetContentId(char* data);
	XULONG GetIpCatalogId();
	long GetCatDuration();
	unsigned long GetCatLastViewedPosition();
	long GetCatRecordedPosition();
#ifdef AMS_PLAYBACK_EXTENDED_EVENT
	void GetServerDetail(char* data, unsigned char* data_len);
#endif
#endif /* AMS_REMOTE_PB_LOGGING */

private:
	PB_ReportType GetReportType();
	int ResetPDLValues();
	int ResetBDLValues();
#ifdef AMS_REMOTE_PB_LOGGING
	XBOOL is_mrdvr;
	XPVR_REMOTE_PLAYBACK_DETAILS remote_pb_info;
#endif
};


#endif

#ifndef DVR_ADAPTER_H_
#define DVR_ADAPTER_H_

#include <framework/inc/PscAdapter.h>

class PscClient;

class DvrAdapter : public PscAdapter{
public:
	DvrAdapter();
	virtual void ProcessNotification(unsigned short clientId, void* payload);
	virtual void ProcessNotification(unsigned short message);
	XSTATUS getStartEndRecordTime(long* startTime, long* stopTime);	
	XSTATUS IsAMSDVREvent(XULONG reason);
};


#endif




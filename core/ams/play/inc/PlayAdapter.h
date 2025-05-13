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
private:
	PB_ReportType GetReportType();
	int ResetPDLValues();
	int ResetBDLValues();
};


#endif

#ifndef PSC_ADAPTER_H_
#define PSC_ADAPTER_H_

#include <framework/inc/observer.h>


extern "C" {
#include "xtvtypes.h"
#include "xt_t048.h"
#include "xtv1_037.h"
#ifdef DO_NOT_RESET_PDL_VALUES
#include "x37_utils.h"
#endif
}

#define CLIENT_NAME "ams"

typedef enum AMS_XBOOKING_TYPE_
{
	F_AMS_XBOOKING_TYPE_UNDEF = 0x00000000,
	F_AMS_XBOOKING_TYPE_EPG = 0x00000001,
	F_AMS_XBOOKING_TYPE_BOOKABLE_PROMOS = 0x00000002,
	F_AMS_XBOOKING_TYPE_XPUSH = 0x00000004,
	F_AMS_XBOOKING_TYPE_SERIES_LINK = 0x00000008,
	F_AMS_XBOOKING_TYPE_REMOTE_BOOKING = 0x00000010,
	F_AMS_XBOOKING_TYPE_IXTV = 0x00000020
}AMS_XBOOKING_TYPE;

class PscAdapter : public Observer{
public:
	PscAdapter():catHandle_(0),clientId_(0),progHandle_(0),xconnection_(0){}
	XSTATUS OpenCatalog(XFILTER_FUNC_TYPE filter);
	XPROGRAM_ID GetCatProgramId(XCONNECTION identifier);
	XSTATUS FindCatProgHandle(XPROGRAM_ID id);
	void FreeProgramHandle();
	long GetCatChannelObjectId();
	long GetCatChannelNetworkId();
	long GetCatChannelStreamId();
	long GetCatRecordedTime();
	long GetCatProgStartTime();
	long GetCatDuration(); 
	long GetCatRecordedPosition();
	long GetCatSpeed();
	long GetCatSpeed(long speed);
	long GetCatOffset();
	unsigned char IsReviewBuffer();
	long GetBookingType();
	long GetCatDownloadSizeInKb();
	long GetCatFinalDownloadSizeInKb();
	long GetCatCimpDuration();
	unsigned char IsPDLEvent();
	unsigned char IsRecordBDL();
	unsigned char IsXadsEvent();
	char GetCatAssetIdLen();
	void GetCatAssetId(char* data, char* data_len);
	char GetCatGroupIdLen();
	void GetGroupId(char* data);
	char GetCatContentIdLen();
	void GetContentId(char* data);
	long GetCatUCRID();
	void SetLocatorEvent();
	void SetCatalogHandle(XCATHANDLE handle) {catHandle_ = handle;}
	void SetClientId(XCLIENT_ID client)      {clientId_ = client;}
	void SetProgramHandle(XPROGHANDLE progH) {progHandle_ = progH;}
	void SetXconnection(XCONNECTION xcon)    {xconnection_ = xcon;}
	XCATHANDLE  GetCatalogHandle() {return catHandle_;}
	XCLIENT_ID  GetClientId()      {return clientId_;}
	XPROGHANDLE GetProgramHandle() {return progHandle_;}
	XCONNECTION GetXconnection()   {return xconnection_;}
	XULONG GetIpCatalogId();
	XSTATUS SetIpLocatorEvent();
	unsigned long GetCatLastViewedPosition();
	
protected:
	XCATHANDLE  catHandle_;
	XCLIENT_ID  clientId_;
	XPROGHANDLE progHandle_;
	XCONNECTION xconnection_;
	XPROGRAM_ID progId_;
	long getSpeedVal(long speed);
	MW_EVENT_REF locator_event_;
#ifdef AMS_WITH_IP_CLIENTS
	MW_IP_PROGRAM_REF ip_locator_;
#endif

};

#endif

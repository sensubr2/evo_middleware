#include <stdafx.h>
#define __wtypes_h__

#include <ssfmngr/inc/ssfAdapter.h>
#include <ssfmngr/inc/VerifierAdapter.h>
#include <ssfmngr/inc/PersistData.h>
#include <amsportinglayer/inc/Timer.h>
#include <amsportinglayer/inc/System.h>
#include "config.h"
#include <framework/inc/eventProcessor.h>
#include "amsQueue.h"
#include <string.h>
class Config;
class amsQueue;

BMOCK_METHOD(int,SsfAdapter,Open,3,(IN(long, name), IN(int, mode),OUT(int *, file_handle)))
BMOCK_METHOD(int,SsfAdapter,Seek,3,(IN(int, file_handle),IN(int, offset),OUT(int, origin)))
BMOCK_METHOD(int,SsfAdapter,FreeSpace,1,(IN(int, file_handle)))
BMOCK_METHOD(int,SsfAdapter,Write,3,(IN(int, file_handle),RAW_MEM(IN,char *,data, data_length),IN(int, data_length)))
BMOCK_METHOD(int,SsfAdapter,Read,3,(IN(int, file_handle),RAW_MEM(IN,char *,data,4),IN(int*, data_length)))
BMOCK_METHOD(int,SsfAdapter,Close ,2,(IN(int, file_handle),IN(int, mode)))
BMOCK_METHOD(int,SsfAdapter,FileSize,1,(IN(int, file_handle)))
BMOCK_METHOD(int,SsfAdapter,Delete,1,(IN(long, name)))
BMOCK_METHOD(int,SsfAdapter,FileProperty,4,(IN(int, file_handle),IN(int, property_id),IN(int *,property_length),RAW_MEM(OUT,unsigned char *,property,12)))
BMOCK_METHOD(int,SsfAdapter,SetForwardMode,3,(IN(int, file_handle),IN(int, mode),IN(int, flags)))
BMOCK_METHOD(int,SsfAdapter,RequestImmediateForward,2,(IN(long,name),IN(int, rand_depth)))
BMOCK_METHOD(int,SsfAdapter,RegisterNativeClient,5,(IN(int, client_id),IN_PTR(NP_NATIVE_CLIENT *,func), IN(unsigned char, usage_group),IN(unsigned short, min_name), IN(unsigned short, max_name )))
BMOCK_METHOD(int,SsfAdapter,NativeClientGetItem,5,(IN(int, client_id),IN(unsigned char, usage_group), IN(unsigned short ,name),OUT(int *,length), OUT(char *,data)))
BMOCK_METHOD(int,SsfAdapter,RegisterForwardCallback,2,(IN(void *, callback), OUT(int *,handle)))
BMOCK_METHOD(int,SsfAdapter,Flush,1,(IN(int, file_handle)))

BMOCK_METHOD(long,VerifierAdapter,GetCardId,0,())

//BMOCK_METHOD(long,AmsTimer,GetCurrTime,0,())
long AmsTimer::GetCurrTime()
{
	return (long)100;
}

//BMOCK_VOID_METHOD(AmsQueue,PostPayload,2,(RAW_MEM(IN,unsigned char *,payload,MAX_AMS_DESC_SIZE), IN(unsigned short, len)))
void AmsQueue::PostPayload(unsigned char *buf, unsigned short len){}

/************************************************************************/
/* Config Mock                                                          */
/************************************************************************/
Config::Config():
panelId_(0),
liveMinDuration_(DEFAULT_LIVE_DURATION),
playMinDuration_(DEFAULT_PLAY_DURATION),
speedMinDuration_(DEFAULT_SPEED_DURATION),
eventClass_(DEFAULT_EVENT_CLASS),
maxFileSize_(MAXFILESIZE),
thresholdSize_(THRESHOLD_SIZE),
onceCallback_(ONCE_PER_CALLBACK_WINDOWS),
sendEmptyFile_(SEND_EMPTY_FILE),
fillFileToMaxSize_(FILL_FILE_TO_MAX_SIZE),
maxFilesNum_(MAXFILENAME),
amsForwardParams_(USE_AMS_FW_PARAMS),
signalLossDuration_(DEFAULT_SIGNAL_LOSS_DURATION),
recordMinDuration_(DEFAULT_RECORD_DURATION),
safetyValue_(SAFETY_VALUE),
timerInterval_(TIMER_INTERVAL),
forwardRecurrence_(0),
forwardStartTime_(0xffffffff)
{}

BMOCK_VOID_METHOD(Config,UpdateCallbackWin,1,(IN(unsigned char* ,CallbackWinProp)))

/************************************************************************/
/* Persistency mock                                                     */
/************************************************************************/
PersistData::PersistData(){}
BMOCK_VOID_METHOD(PersistData,SaveFileName,1,(IN(long,name)))
BMOCK_METHOD(long,PersistData,ReadFileName,0,())
BMOCK_METHOD(long,PersistData,ReadLastForwardTime,0,())
BMOCK_VOID_METHOD(PersistData,SaveForwardTime,1,(IN(long,time)))


/************************************************************************/
/* Constructors                                                         */
/************************************************************************/
SsfAdapter* SsfAdapter::GetInstance()
{
	static SsfAdapter ssfAdapter;
	return &ssfAdapter;
}

VerifierAdapter* VerifierAdapter::GetInstance()
{
	static VerifierAdapter VerAdapter;
	return &VerAdapter;
}

Config* Config::GetInstance()
{
	static Config cfg;
	return &cfg;
}

AmsQueue* AmsQueue::GetInstance()
{
	static AmsQueue Ams_Queue;
	return &Ams_Queue;
}

AMS_STATUS AMS_GetAMSDiagnosticsInfo(AMS_DIAGNOSTIC_PAYLOAD *diagnostics_info)

{
	AMS_DEBUG_DEFINE_FUNC_INFO("AMS_GetAMSDiagnosticsInfo");
	
	AMS_ULONG forward_time = AmsQueue::GetInstance()->GetLastForwardTime();
	AMS_STATUS forward_status = (AMS_STATUS)AmsQueue::GetInstance()->GetLastForwardStatus();

	if (Config::GetInstance()->GetPanelId() != 0)
	{
		 diagnostics_info->ams_enabled_status  = AMS_ENABLED_STATUS_ENABLED;
	}
	else
	{
		diagnostics_info->ams_enabled_status = AMS_ENABLED_STATUS_DISABLED;
	}

	diagnostics_info->last_forward_time = forward_time;
	diagnostics_info->last_forward_status = forward_status;
    
	AMS_DEBUG_TRACE(("last_forward_time = %d,last_forward_status = %d \n", forward_time, forward_status));
    
    return AMS_SUCCEEDED;
}
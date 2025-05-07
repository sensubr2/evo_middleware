#ifndef _CORESSPADAPTER_H_
#define _CORESSPADAPTER_H_

#include <framework/inc/utils.h>
#include "configParams.h"
extern "C"{
#include "ucos.h"
#include "ams.h"
}
class EventFilter;

/******************************************************
*
******************************************************/
class CoreEventState
{
public:
	virtual  void  XCONNECTIO_NEW_STATUS_Event(EventFilter *context, char* payload);
	virtual  void  SERVICE_STATUS_Event(EventFilter *context, char* payload);
	virtual  void  STREAM_STATUS_Event(EventFilter *context, char* payload);
	virtual  void  APP_START_Event(EventFilter *context, char* payload);
	virtual  void  APP_EXIT_Event(EventFilter *context, char* payload);
	virtual  void  APP_DATA_Event(EventFilter *context, char* payload);
	virtual  void  STANDBY_STATUS_Event(EventFilter *context, char* payload);
	virtual  void  APG_BOOT_Event(EventFilter *context, char* payload);
};

/******************************************************
*
******************************************************/
class CoreInitState : public CoreEventState
{
public:
	virtual  void  XCONNECTIO_NEW_STATUS_Event(EventFilter *context, char* payload);
	virtual  void  SERVICE_STATUS_Event(EventFilter *, char* ){}

};
/******************************************************
*
******************************************************/
class CoreSuspectedLiveState : public CoreEventState
{
public:
	virtual  void  XCONNECTIO_NEW_STATUS_Event(EventFilter *context, char* payload);
	virtual  void  SERVICE_STATUS_Event(EventFilter *context, char* payload);
	virtual  void  STREAM_STATUS_Event(EventFilter *context, char* payload);  
};

/******************************************************
*
******************************************************/
class CoreLiveState : public CoreEventState
{
public:
	virtual  void  XCONNECTIO_NEW_STATUS_Event(EventFilter *context, char* payload);
	virtual  void  SERVICE_STATUS_Event(EventFilter *context, char* payload);
	virtual  void  STREAM_STATUS_Event(EventFilter *context, char* payload);  
};

/******************************************************
*
******************************************************/
class CorePlaybackState : public CoreEventState
{
public:
	virtual  void  XCONNECTIO_NEW_STATUS_Event(EventFilter *context, char* payload);
	virtual  void  STREAM_STATUS_Event(EventFilter *context, char* payload);  
};

/******************************************************
*
******************************************************/
class CoreLiveDeadState : public CoreEventState
{
public:
	virtual  void  XCONNECTIO_NEW_STATUS_Event(EventFilter *context, char* payload);
	virtual  void  STREAM_STATUS_Event(EventFilter *, char* ){}
};

/******************************************************
*
******************************************************/
class CorePlayDeadState : public CoreEventState
{
public:
	virtual  void  XCONNECTIO_NEW_STATUS_Event(EventFilter *context, char* payload);
	virtual  void  STREAM_STATUS_Event(EventFilter *, char* ){}
};

/******************************************************
*
******************************************************/
class EventFilter
{
public:
	EventFilter():sspEventLength_(0),currentState_(&initState_){}
	// returns true if sspDescriptor contains a valid event to be processed, false if no action should be taken.
	bool  SetEvent(ULONG eventId, char* payload, USHORT plSize);
	bool  IsEvent()
	{ 
		if(sspEventLength_ == 0)
			return false;
		else
			return true;
	}

	char  *GetEvent(){return sspEvent_;}
	char  GetEventType(){return sspEvent_[0];}
	void  BuildEventProgram(char const eventType, long const channelObjectId);
	void  BuildEventStreamOpen(char const streamTag, short const streamId);
	void  BuildEventStreamClose(char const streamTag);
	void  BuildEventAppStart(long const applicationId, long const providerId);
	void  BuildEventAppData(long const applicationId, long const providerId, AMS_UCHAR data[16]);
	void  BuildEventAppExit(long const applicationId, long const providerId);
	void  BuildEventStandby(char const type);
	void  BuildEventInitSystem();
	void  BuildEventSignalLoss(long const channelObjectId, char const TransponderId);
	void  BuildEventSignalLock();
	void  BuildEventApgBoot(int const type);

	void  PrintEvent();

	friend class CoreInitState;
	friend class  CoreEventState;
	friend class  CoreLiveState;
	friend class  CoreLiveDeadState;
	friend class  CorePlayDeadState;
	friend class  CorePlaybackState;
	friend class  CoreSuspectedLiveState;

private:

	void PrintState(CoreEventState *state);

	AMS_XCONNECTION   xconnection_;
	AMS_ULONG         serviceId_;
	char  sspEvent_[MAX_AMS_DESC_SIZE];
	int   sspEventLength_;

	CoreEventState               *currentState_;
	CoreInitState				 initState_;
	CoreSuspectedLiveState       suspectedLiveState_;
	CoreLiveState                liveState_;
	CoreLiveDeadState            liveDeadState_;
	CorePlayDeadState            playDeadState_;
	CorePlaybackState            playbackState_;
	
};

#endif

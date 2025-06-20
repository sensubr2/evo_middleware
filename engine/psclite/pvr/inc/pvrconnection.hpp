#ifndef _EPG_SERVICES_PVR_CONNECTION_H_
#define _EPG_SERVICES_PVR_CONNECTION_H_

extern "C"
{
#include "xtv1_037.h"
#include "xtvtypes.h"
}

#include "tmanager.hpp"

typedef enum tPvrState_
{
	PVR_STATE_IDLE = 100,		// To make sure that it is not confused with the event enum 
	PVR_STATE_CONNECTED,
	PVR_STATE_CONNECTING,
	PVR_STATE_ACTIVATING,
	PVR_STATE_ACTIVE,
	PVR_STATE_SUSPENDED_CONFIGURE,	// caused by a configure problem
	PVR_STATE_SUSPENDED_RUN,			// caused by a run problem 
	PVR_STATE_PENDING,
	PVR_STATE_STOPPING,
	PVR_STATE_WAIT_USER_RELEASE,
	PVR_STATE_DISCONNECTING, 

	PVR_STATE_LAST			// enum last value 
} tPvrState;


typedef enum tPvrEvent_
{
	PVR_EVENT_USER_CONFIGURE = 1,
	PVR_EVENT_USER_ALLOW_RUN,
	PVR_EVENT_USER_STOP,
	PVR_EVENT_USER_ALLOW_RELEASE,	
	PVR_EVENT_CONNECTED_OK,
	PVR_EVENT_CONNECTED_WARN,
	PVR_EVENT_CONNECTED_FATAL,
	PVR_EVENT_CONNECTED_PENDING,
	PVR_EVENT_RUN_OK,
	PVR_EVENT_RUN_WARN,
	PVR_EVENT_RUN_FATAL,
	PVR_EVENT_STOP_OK,
	PVR_EVENT_STOP_FATAL,		// The Stop request had a Fatal error 
	PVR_EVENT_STOP_UNSOLICITED_WARN,
	PVR_EVENT_STOP_UNSOLICITED_FATAL,
	PVR_EVENT_DISCONNECTED_OK,
	PVR_EVENT_DISCONNECTED_WARN,
	PVR_EVENT_DISCONNECTED_FATAL	

} tPvrEvent;


typedef enum tXconStatus_
{
	XCON_STATUS_UNDEFINED = 0,
	XCON_STATUS_CONFIGURING,
	XCON_STATUS_CONFIGURED,
	XCON_STATUS_ACTIVATING,
	XCON_STATUS_ACTIVE,
	XCON_STATUS_STOPPING,
	XCON_STATUS_STOPPED,
	XCON_STATUS_RELEASING,

	XCON_STATUS_LAST			// Last value of the enum 

} tXconStatus;

typedef enum tPvrXConType_
{
	PVR_XCON_TYPE_UNDEFINED = 0,
	PVR_XCON_TYPE_AUTOTUNE,
	PVR_XCON_TYPE_LIVE,

	PVR_XCON_TYPE_LAST		/* Last value of the enum */

} tPvrXConType;

typedef enum tPvrMsgType_ {

	PVR_MSG_FIRST = 0, /* Start value of the enum */

	/* XCON state related */
	PVR_MSG_XCON_CONFIGURED,						/* PayLoad: XCON, XCON_TYPE */
	PVR_MSG_XCON_ACTIVE,							/* PayLoad: XCON, XCON_TYPE */
	PVR_MSG_XCON_STOPPED,							/* PayLoad: XCON, XCON_TYPE */
	PVR_MSG_XCON_RELEASED,						/* PayLoad: XCON, XCON_TYPE */

	/* XCON general related */
	PVR_MSG_XCON_ERROR,							/* PayLoad: XCON, REASON */
	PVR_MSG_XCON_WARNING,							/* PayLoad: XCON, REASON */

	/* Signal related */
	PVR_MSG_SIGNAL_CHANGE,						/* PayLoad: TUNER, SIGNAL_STATUS */

	PVR_MSG_LAST									/* Last value of the enum */

} tPvrMsgType;

typedef void tPvrEventData;


class tPvrConnection
{
public:
  tPvrConnection() {Init();}

  void    Copy(const tPvrConnection& pvrConnection);

  void    Init();
  void    Free();

  XSTATUS GetXConStatus(tXconStatus* xconStatus);

  void    SetAllowRelease(bool val) {allowRelease_ = val;}
  void    SetAllowRun(bool val) {allowRun_ = val;}

  bool    IsSharingResource(tPvrConnection& ) {return false;}  // note: does not take into account autotune events

  tSignalStatus    GetSignalStatus();

  XSTATUS NotifyConnectionState(tPvrMsgType);
  //XSTATUS NotifyResult(tPvrMsgType		msg_type, unsigned long			result);

  XSTATUS ConfigureXConnection(tPvrXConType, XLOCATOR*, XLOCATOR*);
  XSTATUS RunXConnection();
  XSTATUS StopXConnection();
  XSTATUS ReleaseXConnection();
  XSTATUS SetOverridenVideoMode(_in_ XSTOP_MODE stop_mode);
  XSTATUS GetOverridenVideoMode(_out_ XSTOP_MODE *pstop_mode);
  void	  ResetOverridenVideoMode();
  XSTATUS ProcessSignalChange();

	XCONNECTION		xcon_;
  XLOCATOR      xloc_;
	tPvrState			state_;
  tPvrXConType  type_;

	bool				  inUse_;
 	bool  				allowRun_;
	bool	  			allowRelease_;
	bool		  		hasBeenActive_;
	bool			  	hasBeenConnected_;
	bool   				isStopModeOverriden_;
	XSTOP_MODE	  		stopMode_;
};

#endif

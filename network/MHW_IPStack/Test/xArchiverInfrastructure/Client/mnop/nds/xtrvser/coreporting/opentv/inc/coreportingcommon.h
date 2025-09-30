#ifndef CORE_PORTING_H
#define CORE_PORTING_H

#include "XTVSer_common.h"
#include "PSCSer_common.h"
#include "xmwinit.h"
#include "xtvtypes.h"

/*==============DEFINITIONS===========*/

/*** temporarily added by Dany ***/

#ifdef PSC_DEBUG_ON

#ifndef ASSERT		/* assert.h is not absent, for example OpenTV */
#define XASSERT(a) if (! ((int) (a)) ) {XPSC_Printf("\r\n XASSERT Failed: %s, file %s, line %d", #a, __FILE__, __LINE__); (1/(int)(a)); }
#else
#include <assert.h>
#define XASSERT(a) assert((int) (a))
#endif /* NOASSERT */

#else
#define XASSERT(a)
#endif

#define C_OK	X_OK
#define C_ERROR X_ERROR

typedef enum {
	PSC_OPERATION_UNKNOWN = -1,
	PSC_OPERATION_RECORDING = 0,/* PSC currently is recording */
	PSC_OPERATION_PLAYING = 1 /* PSC currently is playing */
} E_PSC_OPERATION;

typedef enum {
	PSC_OPERATION_ACTION_UNKNOWN = -1,
	PSC_OPERATION_ACTION_START = 0,
	PSC_OPERATION_ACTION_STOP = 1
} E_PSC_OPERATION_ACTION;

int XPSC_Printf( char *format, ...);

typedef struct XTIME_IN_ {
    XLONG seconds;
    XLONG milli;    /* NOTE this field is always POSITIVE */
} XTIME_IN;     /* Structure of time interval */

typedef XUSHORT                  XCON_ID;
typedef XCON_ID                 XconnectionId;

/*** end of Dany additions ***/


#define HD_NVOD_REF_SVC             0x800   /* CR2019924 */
#define HD_NVOD_TIME_SHIFTED_SVC    0x1000  /* CR2019924 */
#define HD_VIDEO_SVC                0x2000  /* CR2019924 */
#define HD_GENERIC_INTERACTIVE_SVC  0X4000  /* CR2020299 */

#define PANEL_MAX_XCONNECTIONS		15 /* max allowed number of configured xconnections */

#define NSUCC  SUCCESS

#define INFO_STATUS		info.l[0]
#define INFO_HANDLE		info.l[1]

#define X_SI_HANDLE           INFO_STATUS
#define X_SI_TAG              INFO_HANDLE

#define X_MSG_TYPE(_msg)  ((_msg)->type)

#ifdef PSC_DEBUG_ON
#	define DEBUG_MODE 1
#	define PSC_DBG(X)
#	define PSC_ERR(X)					XPSC_Printf##X
#	define PSC_QC(X)					XPSC_Printf##X
#	define PSC_SHW(X)					XPSC_Printf##X
#else
#	define DEBUG_MODE 0
#	define PSC_DBG(X)
#	define PSC_ERR(X)
#	define PSC_QC(X)
#	define PSC_SHW(X)
#endif

#define CON_TUNE_1      507
#define CON_TUNE_2      506

#define		TRIGGERD_START_NONE		0x1		/*00000001*/
#define		TRIGGERD_START_EIT		0x2		/*00000010*/
#define		TRIGGERD_START_TIMER	0x4		/*00000100*/

#define		TRIGGERD_STOP_NONE		0x8		/*00001000*/
#define		TRIGGERD_STOP_EIT		0x10	/*00010000*/
#define		TRIGGERD_STOP_TIMER		0x20	/*00100000*/

#define		START_EIT_EVER_TRIGGERED	0x40	/*01000000*/
#define		STOP_EIT_EVER_TRIGGERED		0x80	/*10000000*/

#define		MARK_TRIGGER(mark_what,mark_on)			(mark_on |= mark_what)
#define		DEL_TRIGGER(del_what,del_on)			((del_on) & del_what)?(del_on ^= del_what):(del_on = del_on)

#define		INIT_TRIGGERED_BY(init_on)				{(init_on &= 0xC0);(init_on |= 0x9);}  /*??001001*/

#define		SET_START_TRIGGERED_BY_EIT(set_on)		{DEL_TRIGGER(TRIGGERD_START_NONE,set_on);MARK_TRIGGER(TRIGGERD_START_EIT,set_on);}
#define		SET_START_TRIGGERED_BY_TIMER(set_on)	{DEL_TRIGGER(TRIGGERD_START_NONE,set_on);MARK_TRIGGER(TRIGGERD_START_TIMER,set_on);}
#define		SET_START_EIT_EVER_TRIGGERED(set_on)	{MARK_TRIGGER(START_EIT_EVER_TRIGGERED,set_on);}

#define		SET_STOP_TRIGGERED_BY_EIT(set_on)		{DEL_TRIGGER(TRIGGERD_STOP_NONE,set_on);MARK_TRIGGER(TRIGGERD_STOP_EIT,set_on);}
#define		SET_STOP_TRIGGERED_BY_TIMER(set_on)		{DEL_TRIGGER(TRIGGERD_STOP_NONE,set_on);MARK_TRIGGER(TRIGGERD_STOP_TIMER,set_on);}
#define		SET_STOP_EIT_EVER_TRIGGERED(set_on)		{MARK_TRIGGER(STOP_EIT_EVER_TRIGGERED,set_on);}
#define		SET_START_NONE_TRIGGERED(set_on)		{MARK_TRIGGER(TRIGGERD_START_NONE,set_on);DEL_TRIGGER(TRIGGERD_START_EIT,set_on);DEL_TRIGGER(TRIGGERD_START_TIMER,set_on);DEL_TRIGGER(START_EIT_EVER_TRIGGERED,set_on);}
#define		SET_STOP_NONE_TRIGGERED(set_on)		{MARK_TRIGGER(TRIGGERD_STOP_NONE,set_on);DEL_TRIGGER(TRIGGERD_STOP_EIT,set_on);DEL_TRIGGER(TRIGGERD_STOP_TIMER,set_on);DEL_TRIGGER(STOP_EIT_EVER_TRIGGERED,set_on);}

#define		IS_START_TRIGGERED_BY_EIT(check_on)		((check_on)	& TRIGGERD_START_EIT)
#define		IS_STOP_TRIGGERED_BY_EIT(check_on)		((check_on)	& TRIGGERD_STOP_EIT)
#define		IS_START_TRIGGERED_BY_TIMER(check_on)		((check_on)	& TRIGGERD_START_TIMER)
#define		IS_STOP_TRIGGERED_BY_TIMER(check_on)		((check_on)	& TRIGGERD_STOP_TIMER)
#define		IS_STOP_EIT_EVER_TRIGGERED(check_on)	((check_on)	& STOP_EIT_EVER_TRIGGERED)
#define		IS_START_EIT_EVER_TRIGGERED(check_on)	((check_on)	& START_EIT_EVER_TRIGGERED)

#define		IS_START_NOT_TRIGGERED(check_on)		((check_on)	& TRIGGERD_START_NONE)
#define		IS_STOP_NOT_TRIGGERED(check_on)			((check_on)	& TRIGGERD_STOP_NONE)
#define		IS_START_TRIGGERED(check_on)			(!(IS_START_NOT_TRIGGERED(check_on)))
#define		IS_STOP_TRIGGERED(check_on)				(!(IS_STOP_NOT_TRIGGERED(check_on)))

/*------------XSI_WL NOTIFY---------------*/
#define XSI_WL_MSG_EVENT_ID		info.s [0]
/* System - XSI */
#define XSI_WL_MSG_CHANNEL_KEY	info.s [1]
#define XSI_WL_MSG_TAG			info.l [1]
/* System - SI */
#define XSI_MSG_SERVICE_ID		info.s [1]
#define XSI_MSG_TRANSPORT_ID	info.s [2]
#define XSI_MSG_NETWORK_ID		info.s [3]

typedef XUSHORT Xconnection;

typedef XTIME                   Xtime;/*xtv core independent*/
typedef XDURATION               Xduration;/*xtv core independent*/
typedef XPROGRAM_ID             XprogramId;

typedef enum {

	/* EMA */
	E_PSC_NOTIFY_INTERNAL_EMA_XSI_NOTIFY=430,
	E_PSC_NOTIFY_INTERNAL_EMA_EPGTRANS_ENTERED_TRIGGER,
	E_PSC_NOTIFY_INTERNAL_EMA_EPGTRANS_EXITED_TRIGGER,
	E_PSC_NOTIFY_INTERNAL_EMA_CACHED_TRIGGER,
	E_PSC_NOTIFY_INTERNAL_EMA_TIMER,

	/*SEMS*/
	E_PSC_NOTIFY_INTERNAL_SEMS_CHANGE=440,
	E_PSC_NOTIFY_INTERNAL_SEMS_APPEAR,
	E_PSC_NOTIFY_INTERNAL_SEMS_DISAPPEAR,


	E_PSC_NOTIFY_INTERNAL_START_RECORD=460,
	E_PSC_NOTIFY_INTERNAL_STOP_RECORD,
	E_PSC_NOTIFY_INTERNAL_START_PLAY,
	E_PSC_NOTIFY_INTERNAL_STOP_PLAY,
	E_PSC_NOTIFY_INTERNAL_START_LIVE,
	E_PSC_NOTIFY_INTERNAL_STOP_LIVE,
    E_PSC_NOTIFY_INTERNAL_CONFIGURE_LIVE,

	E_PSC_NOTIFY_INTERNAL_SPEED=470,
	E_PSC_NOTIFY_INTERNAL_OFFSET,
	E_PSC_NOTIFY_INTERNAL_EIT=475,
	E_PSC_NOTIFY_INTERNAL_EIT_LINKED,
	E_PSC_NOTIFY_INTERNAL_EIT_STOPPED,
	E_PSC_NOTIFY_INTERNAL_AT_POSITION_BEGIN=480,
	E_PSC_NOTIFY_INTERNAL_AT_POSITION_END,
	E_PSC_NOTIFY_INTERNAL_AT_POSITION_CURRENT,
	E_PSC_NOTIFY_INTERNAL_REACHED_BEGIN=485,
	E_PSC_NOTIFY_INTERNAL_REACHED_END,
    E_PSC_NOTIFY_INTERNAL_SAVE_RB_GUARD_TIME=489,  /*RB_SAVE*/

    E_PSC_NOTIFY_INTERNAL_XSI_INFO_APPEAR = 496
}E_CORE_PSCGLUE_TYPE;

/* service types */
#define NVOD_TIME_SHIFTED_SVC   0x10

#endif  //CORE_PORTING_H



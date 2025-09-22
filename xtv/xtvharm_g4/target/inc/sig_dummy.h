#ifndef _SIG_DUMMY_H_
#define _SIG_DUMMY_H_


META_STATUS XLIndexPortRaspRegisterCb(
	/* in parameters */
	XCONNECTION							xconHandle,
	META_EXT_RASP_HANDLE				raspHandle,
	META_PACKET_NUM						recordInitilPkt,
	META_TIME                           recordInitilTime,
	XULONG								maxPidsArraySize,
	/* out parameters */
	META_EXT_RASP_EVENT_CONF			*aRequestedRaspEvents,
	XULONG								*pPidsActualArraySize,
	META_EXT_RASP_EVENT_LISTENER		*pRaspEventListener,
	META_EXT_RASP_FREE_LISTENER			*pRaspFreeListener, 
	META_EXT_RASP_USER_COOKIE			*pCookie);
	
#endif //#ifndef _SIG_DUMMY_H_


#ifndef _EPG_SERVICES_PVR_H
#define _EPG_SERVICES_PVR_H



extern "C"
{
#include "xtv1_037.h"
#include "xtvtypes.h"
}

#include "pvrconnection.hpp"

#define MAX_XCONNECTIONS 10

XSTATUS Action048NotifyInfo(void* payload);
  // Callbacks from core.
XSTATUS Action048NotifyConnected(void * payload);
XSTATUS Action048NotifyRunning(void * payload);
XSTATUS Action048NotifyStopped(void * payload);
XSTATUS Action048NotifyDisconnected(void * payload);
XSTATUS Action048DisablePvr(void * payload);
XSTATUS ActionConfigureLiveConnection(void* payload);
XSTATUS ActionStopAllLiveConnections(void* payload);

class tPvrEngine
{
public:
  static tPvrEngine* Instance();

  XSTATUS Init();
  XSTATUS Term();


  // still to be implemented
  XSTATUS SetEnabled(_in_ XBOOL enabled, _in_ XPVR_ENABLED_INFO *pEnabledInfo);
  XSTATUS GetEnabled(_out_ XBOOL * pEnabled, _out_ XPVR_ENABLED_INFO *pEnabledInfo);
  XSTATUS SetOverridenVideoMode(_in_ XSTOP_MODE stop_mode);
  bool IsEnablePending();
  XSTATUS ResetEnablePending();

#ifdef XTV_2_5_SUPPORTED
  XSTATUS GetCurrentStream(_in_  XCONNECTION    connection,
                           _out_ XPVR_STREAM_STATUS *pStream );
#endif

  // Live Viewing methods
  XSTATUS ConfigLiveViewing( _in_  XLOCATOR *pSrc, _in_  XLOCATOR *pDest,
                             _in_  unsigned long action, _in_  unsigned long strategy, _in_ XPRIORITY priority,
                             _out_ XCONNECTION *pLive_xcon,  _out_ XPROGRAM_ID *pConflict_prog_id  );

  XSTATUS StopLiveViewing( _in_ XCONNECTION liveXcon );
  XSTATUS GetLiveXconnection( _in_ XLOCATOR *pDest, _out_ XCONNECTION *pLiveXcon);
  XSTATUS GetLiveTuner( _in_ XLOCATOR *pDest, _out_ unsigned long *pTunerNum);

  XSTATUS GetConnId(_in_  XCONNECTION connection, _out_ XCONNID     *pConnId );
  XSTATUS GetXconnConnId(_in_ XCONNID      conId,
                         _out_ XCONNECTION *pActiveXconn,
                         _out_ XCONNECTION *pPendingXconn );
  XSTATUS GetXconnectionInfo(_in_ XCONNECTION connection, _out_ XPVR_XCON_INFO *pXcon_info);

  XSTATUS GetXconnectionInfoEx (
				_in_ XCONNECTION 			connection,
				_in_ XPVR_XCON_INFO_TYPE	info_type,
				_out_ void 					*pXcon_info);
  
  XSTATUS QueryMWInfo (_in_  XCONNECTION  xcon, _out_ MW_XCONN_INFO *pMWXconnInfo);


  // Returns Entry by XConnection
  tPvrConnection*	GetEntryByXCon(_in_ XCONNECTION xcon);
  XSTATUS SyncPostForStopLive(_in_ XCONNECTION xconn = XCONNECTION_INVALID);
  XSTATUS ReleaseAllLiveXconn(_in_ XCONNECTION xconn);

protected:
  tPvrEngine() {}

  tPvrConnection* GetNextEntry();

  XSTATUS         StopAllLiveConnections(XCONNECTION xcon = XCONNECTION_INVALID);

  XCONNECTION     ConfigLiveConnection(_in_  bool    allowRun,
                                       _in_  XLOCATOR	*pSrc,
                                       _in_  XLOCATOR	*pDest);

  XSTATUS         TryRetuneToOldConnection();

  XSTATUS         Lock() {return XSTATUS_OK;}
  XSTATUS         Unlock() {return XSTATUS_OK;}

  // data members
  tPvrConnection  cons_[MAX_XCONNECTIONS];

  bool              enabled_;
  bool              enable_pending_;
  XPVR_ENABLED_TYPE enabledType_;

  void* pvrLock_;
};



#endif

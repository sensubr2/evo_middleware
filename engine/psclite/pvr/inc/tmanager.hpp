#ifndef _EPG_SERVICES_TUNER_MANAGER_H_
#define _EPG_SERVICES_TUNER_MANAGER_H_

extern "C"
{
#include "xtv1_037.h"
#include "xtvtypes.h"
}


/*****************************************************************************\
  \Definitions
\*****************************************************************************/

#define FREE_STATUS			0x0		// 0000 0000	Empty Status
#define LIVE_STATUS			0x2		// 0000 0010	Live Status
#define EXCLUSIVE_STATUS	0x8		// 0000 1000	Exclusive Status

typedef enum
{
  SIGNAL_STATUS_UNDEFINED,
 	SIGNAL_STATUS_LOST,
	SIGNAL_STATUS_GAINED,

	SIGNAL_STATUS_LAST			// Last value of the enum

} tSignalStatus;


class tTuner
{
public:
  static tTuner *Instance();

  void      Init(unsigned long tunerNum) {tunerNum_ = tunerNum;}
  XSTATUS   Release();

  void      SetXConnection(XCONNECTION xcon) {xcon_ = xcon;}
  void      SetTunerPriority(XPRIORITY tunerPriority) {tunerPriority_ = tunerPriority;}
  void      SetXLocator(XLOCATOR xloc) {xloc_ = xloc;}
  void      SetIsSnatchAllowed(bool val) {isSnatchAllowed_ = val;}
  void      SetIsLocked(bool val) {isLocked_ = val;}
  void      SetSignalStatus(tSignalStatus status);
  void      SetNeedsRetune(bool val) {needsRetune_ = val;}

  unsigned long GetTunerNumber() {return tunerNum_;}
  bool          GetTunerLocked() {return isLocked_;}
  XCONNECTION   GetXConnection() {return xcon_;}
  tSignalStatus GetSignalStatus() {return signalStatus_;}
  XTIME         GetLastSignalChange() {return lastSignalChange_;}
  bool          GetNeedsRetune() {return needsRetune_;}
  XPROGRAM_ID   GetCurrProgId(){ return currProgId_;}

  bool HasLiveXConnection();
  XSTATUS CheckAllocate(XLOCATOR xloc, unsigned char tunerStatus,
    bool isQueryOnly, bool isNoRetune, XPRIORITY priority);

  XSTATUS IsSameService(XLOCATOR xloc, bool *pIsSame);

  XSTATUS GetTunerConnectionState (XPVR_TUNING_STATE *tunersConnState,
    XDURATION *stateDuration);

  bool IsFrontendTypeChanged(XLOCATOR *xloc);

protected:
  tTuner();

  // data members
	XLOCATOR      xloc_;
	unsigned long tunerNum_;
	tSignalStatus signalStatus_;

	XTIME         lastSignalChange_;
	XPRIORITY     tunerPriority_;

  XCONNECTION   xcon_;
	bool          isLocked_;  // indicates if tuner can only be used for live viewing
	XPROGRAM_ID   currProgId_;
	bool          isSnatchAllowed_;
  bool          needsRetune_; // set by AllocateTuner to determine whether we need to retune

  XSTATUS   Lock() {return XSTATUS_OK;}
  XSTATUS   Unlock() {return XSTATUS_OK;}
};


#endif

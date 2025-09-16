#ifdef XTVSER_FEATURE_PCDB
#ifdef XTVSER_FEATURE_LIVE_DB_SUPPORT

#include "middleware.h"
#include "droid_xtv_interface.h"
#include "x37_init.h"
#include "time.h"
#include "xtvfsapi.h"
#include "xdebug_ng.h"
#include "xdevman_int.h"
#include "xporting.h"
#include "x37_client.h"
#include "x37_deviceman.h"
#include "xdevman_xtv.h"
#include "x37_xdevman.h"
#include "xt_t048.h"
#include "xtvtypes.h"

#include "xapp.h"






#define CLIENT_NAME          "DROID_CLIENT"
#define CATALOG_NAME         "DROID_CATALOG"

extern XDEVMAN_LOGICAL_DEVICE_HANDLE ihdd_devhandle;
extern XDEVMAN_LOGICAL_DEVICE_HANDLE ehdd_devhandle;

extern XCHAR ehdddriveLetter_bind[XDEVMAN_MAX_DRIVE_LETTER_LENGTH];
extern XCHAR ihdddriveLetter_bind[XDEVMAN_MAX_DRIVE_LETTER_LENGTH];

XSTATUS    XTVTodDroidEngineCommandEnteringModeClBk(_in_ XINIT_MODE_BITMASK mode,_in_ XULONG  user_data);
XSTATUS    XTVToDroidEnginePVRStatusNotificationClBk(_in_ XINIT_PVR_STATUS pvr_status, _in_ XULONG payload, _in_ XULONG user_data);

XSTATUS    XTVToDroidEngineStateNotificationClBk(_in_ XINIT_STATE new_state,  _in_ XULONG user_data);


static void Droid_XDevman_Callback_1 (_in_	XDEVMAN_LOGICAL_DEVICE_HANDLE hDevice, _in_	XDEVMAN_STATE_TYPE eStateType, _in_	XUSHORT oldState,_in_	XUSHORT newState,
										 _in_	XULONG nData);

XSTATUS Initialise_Dvrlite();
XSTATUS  Dvrlite_HDD_SafeRemove();


#endif
#endif

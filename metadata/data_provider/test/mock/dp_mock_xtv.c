/* ANSI Includes */
#include <string.h>

/* General Includes */
#include "type.h"
#include "xtvtypes.h"

/* API includes */
#include "xtv1_037.h"
#include "xsignup.h"
#include "apitype.h"
#include "api_cmm.h"
#include "locator.h"

#include "systemstring.h"
#include "systemconfig.h"
#include "systemconfig_common.h"
#include "deviceman.h"

#include "dp_api.h"
/* Service includes */
#include "dp_internal.h"
#include "db_client_api.h"
#include "dp_db_planner.h"
#include "dp_xtvutil.h"



PUBFUNC XSTATUS XSETUP_GetStartRecordGuardTime (_out_ XDURATION *pDuration )
{
    XSTATUS ret = X_OK ;

    return ret;
}

PUBFUNC XSTATUS XSETUP_SetStartRecordGuardTime (_in_ XDURATION duration)
{
    XSTATUS ret = X_OK ;

    return ret;
}

PUBFUNC XSTATUS XSETUP_GetEndRecordGuardTime (XDURATION *pDuration                  )
{
    XSTATUS ret = X_OK ;

    return ret;
}

PUBFUNC XSTATUS XSETUP_SetEndRecordGuardTime (_in_ XDURATION duration)
{
    XSTATUS ret = X_OK ;

    return ret;
}

XSTATUS
    XTVCONTROL_GetDeletionMode(_out_ XDEL_MODE *disk_deletion_mode)
{
    XSTATUS ret = X_OK ;

    return ret;
}

XSTATUS
    XTVCONTROL_SetDeletionMode(_in_ XDEL_MODE disk_deletion_mode)
{
    XSTATUS ret = X_OK ;

    return ret;
}

XSTATUS XINIT_RegisterCommandFuncs(_in_ XCHAR* clientName/* \XRPC IN */, _in_ XINIT_COMMAND_FUNCS command_funcs, _in_ XULONG user_data, _out_ XINIT_USER_HANDLE* phXinitUser/* \XRPC OUT */) 
{
    return X_OK;
}

XSTATUS DEVICEMAN_RegisterClient(_in_ XCHAR * clientName                          /* \XRPC IN SIZENULL SIZECONST(256)*/ ,
										 _in_ XULONG notifyDevices,
										 _in_ DEVICEMAN_NOTIFY_CALLBACK notifyFunc        /* \XRPC CALLBACK(10) */ ,
										 _in_ void * clientData                           /* \XRPC IN */ ,
										 _out_ DEVICEMAN_CLIENT_HANDLE * phClient         /* \XRPC OUT */ )
{
    return X_OK;
}

PUBFUNC XSTATUS XCLIENT_Add(_in_ XUCHAR * client_name                                                  ,
		            _out_ XCLIENT_ID *pClient_id                                              )
{
    return X_OK;
}

PUBFUNC XSTATUS XCLIENT_Open(_in_ XCLIENT_ID client_id,
		_in_ XCLIENT_NOTIFY_TYPE notify_type,
		_in_ XCLIENT_notifyFUNC func                                             )
{
    return X_OK;
}

PUBFUNC XSTATUS XCLIENT_SetPropNumber(_in_ XCLIENT_ID     client_id,
		_in_ XCLIENT_PROP prop_num,
		_in_ XULONG         val)
{
    return X_OK;
}

PUBFUNC XSTATUS XCATALOG_AddManualItem (
            _in_  XCATHANDLE        cat_handle,
            _out_ XPROGHANDLE    *pProg_handle                                   ,
            _in_  XLOCATOR_EVENT    *pEvent_ref                                  ,
            _in_  XTIME             *pTime                                       ,
            _in_  XDURATION         duration,
            _in_  XBOOKING_STRATEGY strategy,
            _in_  XRECORD_MAN_FREQUENCY Frequency)
{
    return X_OK;
}

PUBFUNC XSTATUS XCATALOG_AddItemEx(
            _in_  XCATHANDLE        cat_handle,
            _in_  XPROGRAM_ID       ppvrProgId,
			_out_ XPROGHANDLE       *pProg_handle,
            _in_  XLOCATOR_EVENT    *pEvent_ref,
            _in_  XTIME             *pTime,
            _in_  XDURATION         duration,
            _in_  XBOOKING_STRATEGY strategy)
{
    return X_OK;
}

PUBFUNC XSTATUS XCATALOG_CommitDeleteItem(
            _in_ XCATHANDLE     cat_handle,
            _in_ XPROGHANDLE prog_handle)
{
    return X_OK;
}

PUBFUNC XSTATUS XCATALOG_StartProcess ( _in_ XCATHANDLE     cat_handle,
                                        _in_ XPROGHANDLE prog_handle)
{
    return X_OK;
}

PUBFUNC XSTATUS XCATALOG_FinishProcess (_in_ XCATHANDLE     cat_handle,
                                        _in_ XPROGHANDLE prog_handle,
                                        _in_ XBOOL do_commit)
{
    return X_OK;
}

PUBFUNC XSTATUS XCATALOG_FindById ( _in_  XCATHANDLE     cat_handle,
                                   _out_ XPROGHANDLE *pProg_handle                ,
                                   _in_  XPROGRAM_ID    id)
{
    return X_OK;
}

XCATHANDLE LPSXCTLGSER_GetXTVGeneralCatalogHandle(void)
{
    return 0;
}

XSTATUS LPSXCTLGSER_LockXTVCatalog(_in_ XCATHANDLE catlog_handle)
{
    return X_OK;
}

STATUS LPSXCTLGSER_UnLockXTVCatalog(_in_ XCATHANDLE catlog_handle)
{
    return X_OK;
}

PUBFUNC XSTATUS XCATALOG_SetPropLong(
									  _in_ XCATHANDLE     cat_handle,
									  _in_ XPROGHANDLE prog_handle,
									  _in_ XCATALOG_PROP prop_num,
									  _in_ XULONG         val)
{
    return X_OK;
}

PUBFUNC XSTATUS XCATALOG_SetPropNumber(
        _in_ XCATHANDLE     cat_handle,
        _in_ XPROGHANDLE prog_handle,
        _in_ XCATALOG_PROP prop_num,
        _in_ XULONG         val)
{
    return X_OK;
}

PUBFUNC XSTATUS XCATALOG_SetPropShort(
									  _in_ XCATHANDLE     cat_handle,
									  _in_ XPROGHANDLE prog_handle,
									  _in_ XCATALOG_PROP prop_num,
									  _in_ XUSHORT         val)
{
    return X_OK;
}

XSTATUS XCATALOG_SetPropBool (
	   		_in_  XCATHANDLE     cat_handle,
			_in_  XPROGHANDLE prog_handle,
			_in_  XCATALOG_PROP prop_num,
   			_in_  XBOOL          val)
{
    return X_OK;
}

PUBFUNC XSTATUS XCATALOG_SetPropChar(
									 _in_ XCATHANDLE     cat_handle,
									 _in_ XPROGHANDLE prog_handle,
									 _in_ XCATALOG_PROP prop_num,
									 _in_ XUCHAR         val)
{
    return X_OK;
}

PUBFUNC XSTATUS XCATALOG_SetPropString(
            _in_ XCATHANDLE     cat_handle,
            _in_ XPROGHANDLE prog_handle,
            _in_ XCATALOG_PROP  prop_num,
            _in_ XUCHAR         *str                                              )
{
    return X_OK;
}

PUBFUNC XSTATUS XCATALOG_SetPropData(
            _in_ XCATHANDLE     cat_handle,
            _in_ XPROGHANDLE prog_handle,
            _in_ XCATALOG_PROP prop_num,
            _in_out_ XCDATA         *pData                                             )
{
    return X_OK;
}

PUBFUNC XSTATUS XCATALOG_GetPropNumber(
            _in_  XCATHANDLE     cat_handle,
            _in_  XPROGHANDLE prog_handle,
            _in_  XCATALOG_PROP prop_num,
            _out_ XULONG         *pVal                                        )
{
    return X_OK;
}

XSTATUS XCATALOG_GetPropBool (
		_in_  XCATHANDLE     cat_handle,
		_in_  XPROGHANDLE prog_handle,
		_in_  XCATALOG_PROP prop_num,
		_out_ XBOOL          *pVal                                           )
{
    return X_OK;
}

PUBFUNC XSTATUS XCATALOG_GetPropString(
            _in_ XCATHANDLE     cat_handle,
            _in_ XPROGHANDLE prog_handle,
            _in_ XCATALOG_PROP prop_num,
            _out_ XUCHAR         *str                                           )
{
    return X_OK;
}

PUBFUNC XSTATUS XCATALOG_GetPropData(
            _in_  XCATHANDLE     cat_handle,
            _in_  XPROGHANDLE prog_handle,
            _in_  XCATALOG_PROP prop_num,
            _in_out_ XDATA          *pData                                          )
{
    return X_OK;
}

XSTATUS DBP_GetID(_in_ DBP_DB_TYPE db_type, _out_ XULONG *id)
{
    return X_OK;
}

void PVRUTIL_SetLastProgId(_in_ XULONG program_id)
{
}

void SIGNUPUTIL_SetLastSignupId(_in_ XULONG signup_id)
{
}

STATUS APIXLocatorIPEventMake(IP_EVENT_LOC ip_event_loc,
    XLOCATOR_IP_PROGRAM*    ip_prog_loc)
{
	return X_OK;
}

PUBFUNC XSTATUS XCATALOG_AddIpProgramItem (
	   _in_  XCATHANDLE			cat_handle,
	   _out_ XPROGHANDLE		*pProg_handle		,
	   _in_  XLOCATOR_IP_PROGRAM    *pIp_program		 ,
	   _in_  XIP_PROGRAM_BOOKING_PARAMS *pBooking_params )
{
	return X_OK;
}

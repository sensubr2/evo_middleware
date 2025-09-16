#include "opentvx.h"
#include "rpc_utils.h"
#include "pscser_common.h"
#include "xtvser_common.h"

#include "xdebug.h"
//#include "xdebug_api.h"
#include "XRPC.h"

#define XAPP_VERSION    "XAPP with X-Automation"
#define VERSION_STR		PSC_VERSION_STR " " XAPP_VERSION


XDEBUG_DEFINE_GROUP_INFO(XRPC_XDEBUG_GROUP_ID,"XRPC");
XDEBUG_DEFINE_FILE_INFO(XRPC_XDEBUG_FILE_ID_XRPC_MODULES, "RPC_utils");


/*****************************************************************************\
  \Constants
\*****************************************************************************/


/* version string for WHAT.COM */
//static const char *_PSC_version_str = XTVSER_VERSION_STRING("XAPP", VERSION_STR);

int svl_tag;
static secure_attb register_client_attributes;
extern o_handle xsi_client_handle;

XSTATUS get_xsi_client_handle ( _out_ o_handle * xsi_handle )
{
    *xsi_handle = xsi_client_handle ;
    return X_OK ;
}

XSTATUS get_event_info ( _in_  o_handle sky_event_handle, 
						 _out_ char *event_name , 
						 _out_ time_o *start_time , 
						 _out_ time_in * duration )
{
	o_sky_cond cond;
	sky_event_info_t info;

	cond = o_sky_event_get_info (sky_event_handle, &info );

	o_strcpy(event_name, info.short_event_name);

   *start_time = info.start_time;
   *duration = info.duration;

	return X_OK;
}

XSTATUS GetConflictHandle( _in_  XRCM_CONFLICT_TYPE conf_type , 
						   _in_  XPROGRAM_ID prog_id , 
						   _in_  E_XRCM_DISK_CONF_MODE mode , 
						   _in_  XCLIENT_ID client_id, 
						   _out_ XRCM_CONFLICT_HANDLE * conflict_handle ,
						   _out_ XBOOL * conflict_exists )
{
	XSTATUS status ;

	XRCM_CONFLICT_INFO conf_info ;
	
	conf_info.conflict_type = conf_type ;
	conf_info.specific_info.cat_item_info.program_id = prog_id ; 
	conf_info.additional_info.disk_info.mode = mode ; 

	status = XRCM_GetConflictHandle ( &conf_info, client_id , conflict_handle, conflict_exists ) ;
	
	return status ;
}

/*
XSTATUS GetLiveConflictHandle ( _in_  XRCM_CONFLICT_TYPE conf_type , 
								_in_  E_XRCM_DISK_CONF_MODE mode , 
								_in_  XCLIENT_ID client_id , 
								_in_  XLOCATOR src ,
								_in_  XLOCATOR dest , 
								_in_  XPVR_LIVE_CONFIG live_config ,								
								_out_ XRCM_CONFLICT_HANDLE * conflict_handle , 
								_out_ XBOOL * conflict_exists )
{
	XSTATUS				status ;
	XRCM_CONFLICT_INFO	conf_info ;
	
	conf_info.conflict_type = conf_type ;
	memcpy(&(conf_info.specific_info.live_info.src),&src, sizeof(XLOCATOR));
	memcpy(&(conf_info.specific_info.live_info.dest),&dest,sizeof(XLOCATOR));
	memcpy(&(conf_info.specific_info.live_info.config_params),&live_config,sizeof(XPVR_LIVE_CONFIG));
	conf_info.additional_info.disk_info.mode = mode ; 

	status = XRCM_GetConflictHandle ( &conf_info, client_id , conflict_handle, conflict_exists ) ;
	
	return status ;
}
*/

XSTATUS GetLiveConflictHandle ( _in_  XRCM_CONFLICT_TYPE conf_type , 
								_in_  E_XRCM_DISK_CONF_MODE mode , 
								_in_  XCLIENT_ID client_id , 
								_in_  XUSHORT channel ,
								_in_  int dest , 
								_in_  XPVR_LIVE_CONFIG live_config ,								
								_out_ XRCM_CONFLICT_HANDLE * conflict_handle  /* \XRPC OUT*/ ,  
								_out_ XBOOL * conflict_exists                 /* \XRPC OUT*/ ) 
{
	XSTATUS				status ;
	XRCM_CONFLICT_INFO	conf_info ;
	MW_EVENT_REF		mw_event_ref ;
	XLOCATOR			src ;
	XLOCATOR			xdec ;

	conf_info.conflict_type = E_XRCM_TYPE_TUNER_IMMEDIATE ;

	status = XMW_LOCATOR_MakeDecoder ( dest, &xdec ) ;
	
	mw_event_ref.service_ref.channel_key = channel ;
	mw_event_ref.service_ref.svl_id      = 2;
	mw_event_ref.event_id                = 0;
	
	status = XMW_LOCATOR_MakeEvent ( XFALSE, mw_event_ref, &src ) ;
	
	memcpy(&(conf_info.specific_info.live_info.src),&src, sizeof(XLOCATOR));
	memcpy(&(conf_info.specific_info.live_info.dest),&xdec,sizeof(XLOCATOR));
	memcpy(&(conf_info.specific_info.live_info.config_params),&live_config,sizeof(XPVR_LIVE_CONFIG));
	
	conf_info.additional_info.disk_info.mode = mode ; 
	conf_info.additional_info.disk_info.quota_id = 0 ;

	status = XRCM_GetConflictHandle ( &conf_info, client_id , conflict_handle, conflict_exists ) ;
	
	return status ;
}
XSTATUS RegisterTaskOnOTV ()
{
    XSTATUS	status ;
    XBOOL 	first_time=XTRUE;

    if(first_time)
    {
	
	register_client_attributes.appl_name = "NDS XSG";
	register_client_attributes.prod_name = "IEPG";
	register_client_attributes.prodid = 0x01;
	register_client_attributes.applid = 0x10;
	register_client_attributes.expiration_date = 0x7fffffff;
	register_client_attributes.authorization_flags = 0x28cd8;
	register_client_attributes.file_usage = 0xffffffff;
	register_client_attributes.file_limits = 0xffffffff;

	o_fs_register_client(&register_client_attributes,(char*)NULL);

	first_time = XFALSE;
    }

    return status;
}
PUBFUNC XSTATUS RPC_UTIL_GetPropNumberUCHAR(
            _in_  XCATHANDLE     cat_handle,
            _in_  XPROGHANDLE prog_handle,
            _in_  XCATALOG_PROP prop_num,
            _out_ XUCHAR         *pVal )
{	
	XSTATUS status;
	
	status = XCATALOG_GetPropNumber(cat_handle,prog_handle,prop_num,(XULONG*)pVal );

	return status;
}
PUBFUNC XSTATUS RPC_UTIL_GetPropNumberUSHORT(
            _in_  XCATHANDLE     cat_handle,
            _in_  XPROGHANDLE prog_handle,
            _in_  XCATALOG_PROP prop_num,
            _out_ XUSHORT         *pVal )
{	
	XSTATUS status;

	status = XCATALOG_GetPropNumber(cat_handle,prog_handle,prop_num,(XUSHORT*)pVal );

	return status;
}

XSTATUS PrintToLog(XUCHAR * message)
{	
	XDEBUG_DEFINE_FUNC_INFO("PrintToLog");
	
	XDEBUG_TRACE1_0(message);
	return X_OK;
}



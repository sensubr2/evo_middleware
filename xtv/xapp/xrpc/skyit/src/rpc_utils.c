//#include "opentvx.h"
#include "rpc_utils.h"
#include "pscser_common.h"
#include "xtvser_common.h"
#ifdef XAPP_PROJECT_XTV6
#include "rcm_proj_defs.h"
#endif
#include "xdebug.h"
#include "xdebug_api.h"
#include "XRPC.h"

#if defined (XDEBUG_MILESTONES)	
	#include "mil_debug_api.h"	/* for Milestones debug */
	#include "mil_xtv_xapp_milestones.h"	/* for Milestones debug */
#endif

#define XAPP_VERSION    "XAPP with X-Automation"
#define VERSION_STR		PSC_VERSION_STR " " XAPP_VERSION


//XDEBUG_DEFINE_GROUP_INFO(XRPC_XDEBUG_GROUP_ID,"XRPC");
XDEBUG_DEFINE_GROUP_INFO(XDEBUG_G_XRPC, "XRPC");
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

#ifndef XAPP_PROJECT_XTV6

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

#endif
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

/*XSTATUS PrintToLog(XUCHAR * message)
{	
	XDEBUG_DEFINE_FUNC_INFO("PrintToLog");
	
//JU@NDS we want this print in nondebug also	
	o_printf(message);
	XDEBUG_TRACE1_0(message);
	return X_OK;
}*/
XSTATUS PrintToLog(XUCHAR * message)
{	
	XDEBUG_DEFINE_FUNC_INFO("PrintToLog");
	
//JU@NDS we want this print in nondebug also	
	o_printf(message);
	XDEBUG_TRACE1_0(message);
#if defined (XDEBUG_MILESTONES)	
	//Printing milestones
	if(strstr(message, "START")!=NULL){
		MIL_LOG_1(XSTATUS_OK, START_SCRIPT__SCRIPT_NAME_s, message);
	}
	else if(strstr(message, "STOP")!=NULL){
		MIL_LOG_1(XSTATUS_OK, END_SCRIPT__SCRIPT_NAME_s, message);
	}
#endif
	return X_OK;
}

XSTATUS GetImageVersions(char *project, char *platform, char *tree_version, char *xtv_version)
{	
	XDEBUG_DEFINE_FUNC_INFO("GetImageVersions");

	const char *str1, *str2;
	char *temp;

	char *XTV_Version = XTV_VER_VersionName ();
	/*JU@NDS SKIT doesn't take NDS_XTVSER_VersionName during link */
	//char *NDS_Version = NDS_XTVSER_VersionName ();
	char *NDS_Version = "41.007.I17";

	
	str1 = strstr (XTV_Version, "XTV_VERSION version: ");
	str1 = str1+21;//after "XTV_VERSION version: "
	str2 = strstr (str1, " PROJECT: ");
	strncpy (xtv_version, str1, str2-str1);
	temp = xtv_version+(str2-str1);
	*temp = '\0';

	str1 = str2+10;//after " PROJECT: "
	str2 = strstr (str1, " PLATFORM: ");
	strncpy (project, str1, str2-str1);
	temp = project+(str2-str1);
	*temp = '\0';

	str1 = str2+11;//after " PLATFORM: "
	str2 = strstr (str1, " CPU: ");
	strncpy (platform, str1, str2-str1);
	temp = platform+(str2-str1);
	*temp = '\0';

	/*SKIT doesn't link with it
	str1 = strstr (NDS_Version, "NDS XTV SERVICES VERSION NAME: ");
	str1 = str1+31;//after "NDS XTV SERVICES VERSION NAME: "
	str2 = strstr (str1, " ");
	strncpy (tree_version, str1, str2-str1);
	temp = tree_version+(str2-str1);
	*temp = '\0';*/
	strcpy (tree_version, NDS_Version);

	/* XDEBUG_TRACE1_1("XTV_Version: %s\n", xtv_version);
	XDEBUG_TRACE1_1("NDS_Version: %s\n", tree_version);
	XDEBUG_TRACE1_1("project: %s\n", project);
	XDEBUG_TRACE1_1("platform: %s\n", platform); */

	return X_OK;
}

XSTATUS GET_TYPE2STR_Xprop(char *name, int prop)
{	
	const char *temp;

	XDEBUG_DEFINE_FUNC_INFO("GET_TYPE2STR_Xprop");

	temp = TYPE2STR_Xprop(prop);
	strcpy(name, temp);

	return X_OK;
}

XSTATUS GET_TYPE2STR_XeventStatus(char *name, int status)
{	
	const char *temp;

	XDEBUG_DEFINE_FUNC_INFO("GET_TYPE2STR_XeventStatus");

	temp = TYPE2STR_XeventStatus(status);
	strcpy(name, temp);

	return X_OK;
}

XSTATUS GET_TYPE2STR_XrecordReason(char *name, int reason)
{	
	const char *temp;

	XDEBUG_DEFINE_FUNC_INFO("GET_TYPE2STR_XeventStatus");

	temp = TYPE2STR_XrecordReason(reason);
	strcpy(name, temp);

	return X_OK;
}



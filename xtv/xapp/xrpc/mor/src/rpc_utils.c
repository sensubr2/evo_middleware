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


#define XAPP_VERSION    "XAPP with X-Automation"
#define VERSION_STR		PSC_VERSION_STR " " XAPP_VERSION
XCONMGR_MESSAGE StoredMessage;

XCONMGR_EXTRAINFO ExtraInfo;

XDEBUG_DEFINE_GROUP_INFO(XRPC_XDEBUG_GROUP_ID,"XRPC");
XDEBUG_DEFINE_FILE_INFO(XRPC_XDEBUG_FILE_ID_XRPC_MODULES, "RPC_utils");

static  void CONMGR_FillMessage(XCONMGR_MESSAGE *msg);

static void CONMGR_FillExtraInfo(XCONMGR_EXTRAINFO* pExtraInfo, 
								  XCONMGR_EXTRAINFO** ppStoredInfo);
/*****************************************************************************\
  \Constants
\*****************************************************************************/


/* version string for WHAT.COM */
//static const char *_PSC_version_str = XTVSER_VERSION_STRING("XAPP", VERSION_STR);

/* int svl_tag;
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
*/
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
/* XSTATUS RegisterTaskOnOTV ()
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
}*/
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
	
	//JU@NDS we want this print in nondebug also	
	printf(message);
	XDEBUG_TRACE1_0(message);
	return X_OK;
}

XSTATUS GetImageVersions(char *project, char *platform, char *tree_version, char *xtv_version)
{	
	XDEBUG_DEFINE_FUNC_INFO("GetImageVersions");

	const char *str1, *str2;
	char *temp;

	char *XTV_Version = XTV_VER_VersionName ();
      //JU@NDS for MOR L MOR doesn't use it

	//char *NDS_Version = NDS_XTVSER_VersionName ();

	char *NDS_Version = "mor";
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
#ifndef XTVSER_CONFIG_PROJECT_MOR
	str1 = strstr (NDS_Version, "NDS XTV SERVICES VERSION NAME: ");
	str1 = str1+31;//after "NDS XTV SERVICES VERSION NAME: "
	str2 = strstr (str1, " ");
	strncpy (tree_version, str1, str2-str1);
	temp = tree_version+(str2-str1);
	*temp = '\0';
#else
	strncpy (tree_version, "MOR_Tree", 8);
#endif
	XDEBUG_TRACE1_1("XTV_Version: %s\n", xtv_version);
//	XDEBUG_TRACE1_1("NDS_Version: %s\n", tree_version);
	XDEBUG_TRACE1_1("project: %s\n", project);
	XDEBUG_TRACE1_1("platform: %s\n", platform);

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
#ifdef XTVSER_CONFIG_PROJECT_DVRLITE_SINGLETUNER
XSTATUS RPC_GetPvrStatus(_out_ XINIT_PVR_STATUS *pstatus)
{
	XSTATUS status;
	status=GetXinitPvrStatus(pstatus);
	printf( "RPC_GetPvrStatus *pstatus status[%d] \n", *pstatus);
	return X_OK;
}
/*
XSTATUS RPC_Device_Remove()
{
	XSTATUS status ;
	XCONMGR_MESSAGE my_device1;
	XCONMGR_EXTRAINFO ext_info1;
	my_device1.extra_info = &ext_info1;
	RPC_Fill_device_details(&my_device1,XCONMGR_DEV_REMOVE);
	X48_CONMGR_NotifyEvent(&my_device1);
 	return X_OK;
}
*/
XSTATUS RPC_Device_ADD_Remove(XCONMGR_EVENT action)
{
	XSTATUS status ;
	XCONMGR_MESSAGE my_device1;
	XCONMGR_EXTRAINFO ext_info1;
	
	switch(action)
		{
	case XCONMGR_DEV_ADD:
		RPC_Fill_device_details(&my_device1,XCONMGR_DEV_ADD);
		break;
	case XCONMGR_DEV_REMOVE:
		RPC_Fill_device_details(&my_device1,XCONMGR_DEV_REMOVE);
		break;
		}
	
 	return X_OK;
}
XSTATUS RPC_Fill_device_details(XCONMGR_MESSAGE *dev_details,XCONMGR_EVENT action)
{
	XCONMGR_MESSAGE message;
	static XCONMGR_EXTRAINFO info;
	
	message.event = action;
	strcpy(message.sysfs_dev,"0");
	strcpy(message.device_name, "/dev/sda");
	strcpy(message.usb_port, "0-0.0.0");
    message.dev_desc = 0x13;
	message.sect_size = 512;
	message.num_sect_hi = 0;
    message.num_sect_lo = 625137664;
    message.extra_len = sizeof(XCONMGR_EXTRAINFO);
	info.type=XCONMGR_EXINFO_USB_DEV;
	info.info.usb_dev.vendorId = 4184;
	info.info.usb_dev.productId = 4130;
	strcpy(info.info.usb_dev.productName, "UNKNOWN");
	strcpy(info.info.usb_dev.manufacturer, "WD [Passport AV 1022]");
    strcpy(info.info.usb_dev.serialNumber, "575831304143395836323238");
    message.extra_info = &info;

	CONMGR_FillMessage(&message);


	
	
	return XSTATUS_OK;


}
static  void CONMGR_FillMessage(XCONMGR_MESSAGE *msg)
	{

strcpy(StoredMessage.sysfs_dev, msg->sysfs_dev);
	strcpy(StoredMessage.device_name, msg->device_name);
	strcpy(StoredMessage.usb_port, msg->usb_port);
	StoredMessage.dev_desc = msg->dev_desc;
	StoredMessage.event = msg->event;
	StoredMessage.sect_size = msg->sect_size;
	StoredMessage.num_sect_hi = msg->num_sect_hi;
	StoredMessage.num_sect_lo = msg->num_sect_lo;
	StoredMessage.extra_len = msg->extra_len;
	if(msg->extra_len > 0)
	{
		CONMGR_FillExtraInfo(msg->extra_info, &(StoredMessage.extra_info));
	}
	else
	{
		StoredMessage.extra_info = 0;
	}

	

	X48_CONMGR_NotifyEvent(&StoredMessage);
}


static void CONMGR_FillExtraInfo(XCONMGR_EXTRAINFO* pExtraInfo, 
								  XCONMGR_EXTRAINFO** ppStoredInfo)
{
	switch(pExtraInfo->type)
	{
	case XCONMGR_EXINFO_USB_DEV:
		ExtraInfo.info.usb_dev.vendorId = pExtraInfo->info.usb_dev.vendorId;
		ExtraInfo.info.usb_dev.productId = pExtraInfo->info.usb_dev.productId;
		strncpy(ExtraInfo.info.usb_dev.productName, pExtraInfo->info.usb_dev.productName, XDEV_MAX_PRODUCT_NAME_LENGTH);
		strncpy(ExtraInfo.info.usb_dev.manufacturer, pExtraInfo->info.usb_dev.manufacturer, XDEV_MAX_MANUFACTURER_LENGTH);
		strncpy(ExtraInfo.info.usb_dev.serialNumber, pExtraInfo->info.usb_dev.serialNumber, XDEV_MAX_SERIAL_NUMBER_LENGTH);
		*ppStoredInfo = &ExtraInfo;
		break;
	default:
		break;
	}
}
#endif
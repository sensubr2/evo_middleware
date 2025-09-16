/*****************************************************************************\
  Copyright (C) 2007  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  \Implementation details:	Catalog collapse module
							support collapse on Catalog filters.

  ===========================================================================
  VSS file:    $Workfile: collapse.c $    $Revision: 1 $
  VSS last change:    $Author: mfriedli $    $Date: 31/05/07 15:41 $    $Modtime: 31/05/07 15:41 $

\*****************************************************************************/

#ifndef XTVSER_FEATURE_EXTERNAL_EXPANSION_DISK 
#error "This file should not be compiled in projects without external disks feature"
#endif /* XTVSER_FEATURE_EXTERNAL_EXPANSION_DISK */

/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */


/* project include files */
#include "xdebug_ng.h" 
#include "plugin_external_disks.h"
#include "x37_ctlg.h"
#include "xdevman_xtv.h"
#include "x37_xdevman.h"
#include "deviceman.h"


/*****************************************************************************\
  \Definitions
\*****************************************************************************/

XDEBUG_DEFINE_FILE(__FILE__, CTLG)
XDEBUG_DEFINE_FUNC(UNKNOWN)

#define XCATALOG_XDEVMAN_USER_NAME		"Xcatalog"
#define XCATALOG_INTERNAL_DISK_LABEL	"INTERNAL.DSK"

/*****************************************************************************\
  \Constants
\*****************************************************************************/


/*****************************************************************************\
  \Variables
\*****************************************************************************/

static XDEVMAN_USER_HANDLE	 DeviceUserHandle;

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/

PRVFUNC XSTATUS	GetInternalDiskLabel(_out_ XUCHAR *disk_label);

PRVFUNC XSTATUS	GetExternalDiskDriveLetter(_out_ XUCHAR *str);

PRVFUNC XSTATUS	CalcIsFileAvailable(_in_  XCATHANDLE cat_handle,	
									_in_  XPROGHANDLE prog_handle,
									_out_ XBOOL *val);

PRVFUNC XSTATUS	CalcFullFilePathName(_in_  XCATHANDLE  cat_handle,	
									 _in_  XPROGHANDLE prog_handle,
									 _out_ XUCHAR	   *str);

/* Callback functions */
PRVFUNC void CallbackNotifyDeviceState(_in_ XDEVMAN_LOGICAL_DEVICE_HANDLE device_handle, 
											   _in_ XDEVMAN_STATE_TYPE			  state_type,
											   _in_ XUSHORT						  old_state,
											   _in_ XUSHORT						  new_state,
											   _in_ XULONG						  not_used);

/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/

/*****************************************************************************/
/***********************		API functions	  	   ***********************/
/*****************************************************************************/

/*===========================================================================*/
PUBFUNC XSTATUS CTLG_PLUGIN_EXTERNAL_DISKS_Init(void)
{	
	XSTATUS status;

	status = XDEVMAN_AddDevicesNativeUser(XCATALOG_XDEVMAN_USER_NAME, 
										  E_XDEVMAN_LOGICAL_DEVICE_TYPE_DISK_EXTERNAL_EXPANSION,  
										  CallbackNotifyDeviceState, 
										  0,
										  &DeviceUserHandle); 
	return (status);
}

/*===========================================================================*/
PUBFUNC XSTATUS CTLG_PLUGIN_EXTERNAL_DISKS_Term(void)
{	
	XSTATUS status;

	status = XDEVMAN_RemoveDevicesUser(DeviceUserHandle, E_XDEVMAN_LOGICAL_DEVICE_TYPE_DISK_EXTERNAL_EXPANSION); 
	return (status);
}

/*===========================================================================*/
PUBFUNC XSTATUS CTLG_PLUGIN_EXTERNAL_DISKS_SetFlags(void)
{
	XSTATUS status;


    
	status = CATALOG_setPropFlags(E_XCATALOG_PROP_DISK_LABEL,		  E_PROP_COMMIT_FILTER);	XERR_GO(status == XSTATUS_OK);
	status = CATALOG_setPropFlags(E_XCATALOG_PROP_IS_FILE_AVAILABLE,  E_PROP_VIRTUAL);		    XERR_GO(status == XSTATUS_OK);
	status = CATALOG_setPropFlags(E_XCATALOG_PROP_FULL_FILE_PATH,     E_PROP_VIRTUAL);		    XERR_GO(status == XSTATUS_OK);
    /*behaviour of this property with external disk has not yet been defined, therefore it is not implemented*/
    status = CATALOG_setPropFlags(E_XCATALOG_PROP_IS_FILE_ACCESSIBLE, E_PROP_NOT_IMPLEMENTED);  XERR_GO(status == XSTATUS_OK);

	XDEBUG_EXIT_POINT;
	return (status);
}

/*===========================================================================*/
PUBFUNC XSTATUS CTLG_PLUGIN_EXTERNAL_DISKS_SetDefaultValues(_in_ XCATHANDLE cat_handle, 
													   _in_ XPROGHANDLE prog_handle)
{
	XSTATUS status;
 	status = CATALOG_SetPropStringInternal(cat_handle, prog_handle, E_XCATALOG_PROP_DISK_LABEL,
											(XUCHAR *)"", XFALSE); 
	XERR_GO(status == XSTATUS_OK);

	XDEBUG_EXIT_POINT;
	return (status);
}

/*===========================================================================*/
PUBFUNC XSTATUS CTLG_PLUGIN_EXTERNAL_DISKS_CalcVirtualProp(_in_  XCATHANDLE			cat_handle,	
													  _in_  XPROGHANDLE			prog_handle,
													  _in_  XCATALOG_PROP		prop_num,
													  _in_  PROPUTILS_PROP_TYPE	prop_type,
													  _out_ XBOOL				*is_set,
													  _out_ void				*val)
{
	XSTATUS	status = XSTATUS_OK;   

	*is_set = XTRUE;
	switch (prop_num) 
	{
		case E_XCATALOG_PROP_IS_FILE_AVAILABLE:    
			XDEBUG_ASSERT(prop_type == E_PROPUTILS_PROP_TYPE_BOOLEAN);
			status = CalcIsFileAvailable(cat_handle, prog_handle, (XBOOL*)val);     
			break;   

		case E_XCATALOG_PROP_FULL_FILE_PATH:
			XDEBUG_ASSERT(prop_type == E_PROPUTILS_PROP_TYPE_STRING);
			status = CalcFullFilePathName(cat_handle, prog_handle, (XUCHAR*)val);
			break;

		default:
			*is_set = XFALSE;
			break;
	}

	return (status);
}

/*===========================================================================*/
PUBFUNC XSTATUS CTLG_PLUGIN_EXTERNAL_DISKS_UpdateToNewVersion(XCATHANDLE cat_handle, XPROGHANDLE prog_handle)
{
    XSTATUS		status = X_OK;
    XSTATUS		temp_status;
	XUCHAR		disk_label[XTV_DISK_LABEL_LENGTH+1];
	XUCHAR		file_name[XFILE_NAME_MAX_LEN];
	
	status = GetInternalDiskLabel(disk_label);
	XERR_GO(status == XSTATUS_OK);

	status = XCATALOG_GetPropString(cat_handle, prog_handle, E_XCATALOG_PROP_FILE_NAME, file_name);
	XERR_GO(status == XSTATUS_OK);
	if (file_name[0] == '\0')
	{
		status = XCATALOG_SetPropString(cat_handle, prog_handle, E_XCATALOG_PROP_DISK_LABEL, "");
		XERR_GO(status == XSTATUS_OK);
	}
	else
	{
		status = XCATALOG_SetPropString(cat_handle, prog_handle, E_XCATALOG_PROP_DISK_LABEL, disk_label);
		XERR_GO(status == XSTATUS_OK);
	}

	XDEBUG_EXIT_POINT;
	XDEBUG_HIGH_REPORT_1(0u, "finished: status = %d\n", status);

    return (status);
}

/*****************************************************************************/
/***********************		Private functions 	   ***********************/
/*****************************************************************************/

/*---------------------------------------------------------------------------*/
/** @brief  
	@param[out] disk_label	The internal disk drive label 
    @return XSTATUS_OK if ok, XSTATUS_ERROR otherwise
*/
PRVFUNC XSTATUS	GetInternalDiskLabel(_out_ XUCHAR *disk_label)
/*---------------------------------------------------------------------------*/
{
	XDEVMAN_LOGICAL_DEVICE_INFO		devices_info;
	XDEVMAN_LOGICAL_DEVICE_HANDLE	devices_handle[XDEVMAN_MAX_DEVICES];
	XUSHORT	devices_num;
	XSTATUS status;

	status = XDEVMAN_GetConnectedDevices(E_XDEVMAN_LOGICAL_DEVICE_TYPE_DISK_INTERNAL, devices_handle,&devices_num); 
	XERR_GO(status == XSTATUS_OK);
	if (devices_num <= 0)
	{
		status = XSTATUS_ERROR;
		XERR_AB(status == XSTATUS_OK);
	}

	status = XDEVMAN_GetDeviceInfo(devices_handle[0], &devices_info);
	XERR_GO(status == XSTATUS_OK);

	strncpy(disk_label, devices_info.deviceSpec.diskInfo.diskLabel, XTV_DISK_LABEL_LENGTH+1);

	XDEBUG_EXIT_POINT;
	return(status);
}
/*---------------------------------------------------------------------------*/
/** @brief  
	@param[out] disk_label	The external disk drive letter 
    @return XSTATUS_OK if ok, XSTATUS_ERROR otherwise
*/

PRVFUNC XSTATUS	GetExternalDriveLetter(_out_ XUCHAR *drive_letter)
/*---------------------------------------------------------------------------*/
{
	XDEVMAN_LOGICAL_DEVICE_INFO		devices_info;
	XDEVMAN_LOGICAL_DEVICE_HANDLE	devices_handle[XDEVMAN_MAX_DEVICES];
	XUSHORT	devices_num;
	XSTATUS status;

	status = XDEVMAN_GetConnectedDevices(E_XDEVMAN_LOGICAL_DEVICE_TYPE_DISK_EXTERNAL_EXPANSION, devices_handle,&devices_num); 
	XERR_GO(status == XSTATUS_OK);
	if (devices_num <= 0)
	{
		status = XSTATUS_ERROR;
		XERR_AB(status == XSTATUS_OK);
	}

	status = XDEVMAN_GetDeviceInfo(devices_handle[0], &devices_info);
	XERR_GO(status == XSTATUS_OK);
    strncpy((char *)drive_letter, (char *)devices_info.deviceSpec.diskInfo.driveLetter, XDEVMAN_MAX_DRIVE_LETTER_LENGTH);
	XDEBUG_EXIT_POINT;
	return(status);
}


/*---------------------------------------------------------------------------*/
/** @brief  Calc whether a program file is available (if the file is on a connected disk)
    @param[in] cat_handle The handle for the catalog
	@param[in] prog_handle The handle of the program
	@param[out] val XTRUE if program is available , XFALSE otherwise
    @return XSTATUS_OK if ok, XSTATUS_ERROR otherwise
*/
PRVFUNC XSTATUS	CalcIsFileAvailable(_in_  XCATHANDLE cat_handle,	
									_in_  XPROGHANDLE prog_handle,
									_out_ XBOOL *val)
/*---------------------------------------------------------------------------*/
{
	XDEVMAN_LOGICAL_DEVICE_SEARCH_INFO	device_search_info;
	XDEVMAN_LOGICAL_DEVICE_HANDLE		device_handle;
	XDEVMAN_LOGICAL_DEVICE_INFO			device_info;
#ifdef XTVSER_ENABLE_MULTIPLE_DEVICES_SUPPORT
	XDEVMAN_LOGICAL_DEVICE_PROP device_prop;
	XUCHAR	disk_id[XDEVMAN_MAX_UNIQUE_DISK_ID_LEN];
	XDATA	value;
#endif
	XUCHAR	disk_label[XCATALOG_DISK_LABEL_LEN];
	XSTATUS status;

	*val = XFALSE;
#ifdef XTVSER_ENABLE_MULTIPLE_DEVICES_SUPPORT
        status = XCATALOG_GetPropString(cat_handle, prog_handle, E_XCATALOG_PROP_UNIQUE_DISK_ID, disk_id);
        XERR_GO(status == XSTATUS_OK);
        XDEBUG_LOW_REPORT_2(0u, "stat %d disk id [%s]",status,disk_id);
        value.data = disk_id;
        value.length = strlen(value.data);
        XDEBUG_LOW_REPORT_1(0u,"disk label %s",disk_label);
        if ( (disk_id[0] != '\0')  &&
             (strcmp(disk_id, XCATALOG_INTERNAL_DISK_LABEL) != 0) )
        {
            device_prop = XDEVMAN_LOGICAL_DEVICE_PROP_DISK_UNIQUE_ID;
    
            status = XDEVMAN_FindLogicalDeviceHandleEx(device_prop, &value,&device_handle); 
            if (status == XSTATUS_OK)
            {
                status = XDEVMAN_GetDeviceInfo(device_handle,&device_info);
                XERR_GO(status == XSTATUS_OK);
                if (device_info.DeviceStates.DiskStates.ActivationState == XDEVMAN_DISK_ACTIVATION_STATE_ACTIVE)
                {
                    *val = XTRUE;
                }
            }
            status = XSTATUS_OK;
        }
#else

	status = XCATALOG_GetPropString(cat_handle, prog_handle, E_XCATALOG_PROP_DISK_LABEL, disk_label);
	XERR_GO(status == XSTATUS_OK);

	if ( (disk_label[0] != '\0')  &&
		 (strcmp(disk_label, XCATALOG_INTERNAL_DISK_LABEL) != 0) )
	{
		device_search_info.key = E_XDEVMAN_LOGICAL_DEVICE_SEARCH_KEY_TYPE_LABEL;
		strcpy(device_search_info.value.diskLabel, disk_label);

		status = XDEVMAN_FindLogicalDeviceHandle(&device_search_info, &device_handle);	
		if (status == XSTATUS_OK)
		{
			status = XDEVMAN_GetDeviceInfo(device_handle, &device_info);	
			XERR_GO(status == XSTATUS_OK);
			if (device_info.DeviceStates.DiskStates.ActivationState == XDEVMAN_DISK_ACTIVATION_STATE_ACTIVE)
			{
				*val = XTRUE;
			}
		}
		status = XSTATUS_OK;
	}
#endif /*XTVSER_FEATURE_HDD_EXTENDER*/
	else
	{
		*val = XTRUE;
	}


	XDEBUG_EXIT_POINT;
	return (status);
}

/*---------------------------------------------------------------------------*/
/** @brief  Concatenate The progrem file name with the the drive letter
    @param[in] cat_handle The handle for the catalog
	@param[in] prog_handle The handle of the program
	@param[out] str "The drive letter" \ "The progrem file name" 
    @return XSTATUS_OK if ok, XSTATUS_ERROR otherwise
*/
PRVFUNC XSTATUS	CalcFullFilePathName(_in_  XCATHANDLE  cat_handle,	
									 _in_  XPROGHANDLE prog_handle,
									 _out_ XUCHAR	   *str)
/*---------------------------------------------------------------------------*/
{
	XDEVMAN_LOGICAL_DEVICE_SEARCH_INFO	device_search_info;
	XDEVMAN_LOGICAL_DEVICE_HANDLE		device_handle;
	XDEVMAN_LOGICAL_DEVICE_INFO			device_info;
	int		len;
	XSTATUS status;
	XUCHAR		file_name[XFILE_NAME_MAX_LEN] = "";
#ifdef XTVSER_ENABLE_MULTIPLE_DEVICES_SUPPORT
        XDEVMAN_LOGICAL_DEVICE_PROP device_prop;
        XUCHAR  disk_id[XDEVMAN_MAX_UNIQUE_DISK_ID_LEN];
        XDATA   value;
		XBOOL isAvailable = XTRUE;
#endif
        
    
#ifdef XTVSER_ENABLE_MULTIPLE_DEVICES_SUPPORT
		status = XCATALOG_GetPropBool(cat_handle,prog_handle,E_XCATALOG_PROP_IS_CONTENT_AVAILABLE,&isAvailable);
		if(!isAvailable) {
			return XSTATUS_CONTENT_NOT_AVAILABLE;
		}
        status = XCATALOG_GetPropString(cat_handle, prog_handle, E_XCATALOG_PROP_UNIQUE_DISK_ID, disk_id);
        XERR_GO(status == XSTATUS_OK);
        XDEBUG_LOW_REPORT_1(0u,"Unique disk id [%s]",disk_id);
        value.data = disk_id;
        value.length = strlen(value.data);
        
        device_prop = XDEVMAN_LOGICAL_DEVICE_PROP_DISK_UNIQUE_ID;
        status = XDEVMAN_FindLogicalDeviceHandleEx(device_prop, &value,&device_handle); XERR_GO(status == XSTATUS_OK);
        value.length = XDEVMAN_MAX_DRIVE_LETTER_LENGTH;
        status = XDEVMAN_GetLogicalDeviceProp(device_handle,XDEVMAN_LOGICAL_DEVICE_PROP_DRIVE_LETTER,&value);                   XERR_GO(status == XSTATUS_OK);
        XDEBUG_LOW_REPORT_2(0u," Drive letter %s status %d",value.data,status);
        strncpy(str, value.data, XDEVMAN_MAX_DRIVE_LETTER_LENGTH/*???*/);
        
#else

    

	device_search_info.key = E_XDEVMAN_LOGICAL_DEVICE_SEARCH_KEY_TYPE_LABEL;
	status = XCATALOG_GetPropString(cat_handle, prog_handle, 
									E_XCATALOG_PROP_DISK_LABEL, device_search_info.value.diskLabel);
	XERR_GO(status == XSTATUS_OK);
    if(strcmp((char*)(device_search_info.value.diskLabel), "")==0){
    status = GetExternalDriveLetter(str);
    XERR_GO(status == XSTATUS_OK);
    }
        
	else{
    status = XDEVMAN_FindLogicalDeviceHandle(&device_search_info, &device_handle);	XERR_GO(status == XSTATUS_OK);
	status = XDEVMAN_GetDeviceInfo(device_handle, &device_info);					XERR_GO(status == XSTATUS_OK);

	strncpy(str, device_info.deviceSpec.diskInfo.driveLetter, XDEVMAN_MAX_DRIVE_LETTER_LENGTH/*???*/);
    }
#endif
	len = strlen(str);
#ifndef XTVSER_FEATURE_EXTx_FILESYSTEM_SUPPORT
	status = (len != (XDEVMAN_MAX_DRIVE_LETTER_LENGTH/*???*/-1)) ? XCATALOG_ERR_INVALID_PARAMS : status;
	XERR_GO(status == XSTATUS_OK);
#endif
#ifdef XTVSER_ENABLE_ANDROID_PLATFORM
	str[len] = '/';
#else
	str[len] = '\\';
#endif
	status = XCATALOG_GetPropString(cat_handle, prog_handle, E_XCATALOG_PROP_FILE_NAME, &file_name);
	XERR_GO(status == XSTATUS_OK);
	
	if (!strcmp((char *)file_name, "")) {
       	 str[0] = '\0';
    }
	else{
		strncpy(&str[len+1],file_name,XFILE_NAME_MAX_LEN);		
	}
	XDEBUG_EXIT_POINT;
	
	str[0] = (status != XSTATUS_OK) ? '\0' : str[0];
//	status = (status != XSTATUS_OK) ? XCATALOG_ERR_INVALID_PARAMS : status;
	return (status);
}

/*****************************************************************************/
/***********************		Callback functions	   ***********************/
/*****************************************************************************/

/*---------------------------------------------------------------------------*/
PRVFUNC void CallbackNotifyDeviceState(_in_ XDEVMAN_LOGICAL_DEVICE_HANDLE device_handle, 
									   _in_ XDEVMAN_STATE_TYPE			  state_type,
									   _in_ XUSHORT						  old_state,
									   _in_ XUSHORT						  new_state,
									   _in_ XULONG						  nData)
{
	if (state_type == XDEVMAN_STATE_TYPE_ACTIVATION)
	{
		if (new_state == XDEVMAN_DISK_ACTIVATION_STATE_ACTIVE)
		{	/* a new external disk activated */
			XDEBUG_HIGH_REPORT_0(0u, "a new external disk activated");
		}
		else
		{
			if (old_state == XDEVMAN_DISK_ACTIVATION_STATE_ACTIVE)
			{	/* an activated external disk deactivated */
				XDEBUG_HIGH_REPORT_0(0u, "an activated external disk deactivated");
			}
		}
	}
    
    if(state_type == XDEVMAN_STATE_TYPE_DISK_SUSPEND)
           {
               
               DEVICEMAN_CommandStatusCallback(DeviceUserHandle,DEVICEMAN_NOTIFY_COMMAND_TAG(nData),E_COMMAND_STATUS_SUCCESS);
                     
           }
#ifdef XTVSER_ENABLE_PASSIVE_STANDBY_SUSPEND
	if (state_type == XDEVMAN_STATE_TYPE_RELEASE_DISK)
    {

    	DEVICEMAN_CommandStatusCallback(DeviceUserHandle,DEVICEMAN_NOTIFY_COMMAND_TAG(nData),E_COMMAND_STATUS_SUCCESS);

    }
#endif
}

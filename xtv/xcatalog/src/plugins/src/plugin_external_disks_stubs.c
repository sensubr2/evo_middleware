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


#ifdef XTVSER_FEATURE_EXTERNAL_EXPANSION_DISK 
#error "This file should not be compiled in projects with external disks feature"
#endif /* XTVSER_FEATURE_EXTERNAL_EXPANSION_DISK */

/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */


/* project include files */
#include "xdebug_ng.h" 
#include "plugin_external_disks.h"
#include "x37_xdevman.h"

/*****************************************************************************\
  \Definitions
\*****************************************************************************/

XDEBUG_DEFINE_FILE(__FILE__, CTLG)

/*****************************************************************************\
  \Constants
\*****************************************************************************/


/*****************************************************************************\
  \Variables
\*****************************************************************************/

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/

PRVFUNC XSTATUS	GetInternalDiskLabel(_out_ XUCHAR *disk_label);

PRVFUNC XSTATUS	GetInternalDriveLetter(_out_ XUCHAR *drive_letter);

PRVFUNC XSTATUS	CalcFullFilePathName(_in_  XCATHANDLE  cat_handle,	
									 _in_  XPROGHANDLE prog_handle,
									 _out_ XUCHAR	   *str);

PRVFUNC XSTATUS	CalcIsFileAccessible(_in_  XCATHANDLE cat_handle,	
									 _in_  XPROGHANDLE prog_handle,
								     _out_ XBOOL *val);

/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/

/*===========================================================================*/
PUBFUNC XSTATUS CTLG_PLUGIN_EXTERNAL_DISKS_Init(void)
{	/* Do nothing */
	return (XSTATUS_OK);
}

/*===========================================================================*/
PUBFUNC XSTATUS CTLG_PLUGIN_EXTERNAL_DISKS_Term(void)
{	/* Do nothing */
	return (XSTATUS_OK);
}

/*===========================================================================*/
PUBFUNC XSTATUS CTLG_PLUGIN_EXTERNAL_DISKS_SetFlags(void)
{
	XDEBUG_DEFINE_FUNC(CTLG_PLUGIN_EXTERNAL_DISKS_SetFlags)
	XSTATUS status;

	status = CATALOG_setPropFlags(E_XCATALOG_PROP_DISK_LABEL,		  E_PROP_VIRTUAL);	XERR_GO(status == XSTATUS_OK);
	status = CATALOG_setPropFlags(E_XCATALOG_PROP_IS_FILE_AVAILABLE,  E_PROP_VIRTUAL);	XERR_GO(status == XSTATUS_OK);
	status = CATALOG_setPropFlags(E_XCATALOG_PROP_FULL_FILE_PATH,     E_PROP_VIRTUAL);	XERR_GO(status == XSTATUS_OK);
    status = CATALOG_setPropFlags(E_XCATALOG_PROP_IS_FILE_ACCESSIBLE, E_PROP_VIRTUAL);  XERR_GO(status == XSTATUS_OK);

	XDEBUG_EXIT_POINT;
	return CATALOG_DEBUG_RETURN(status);
}

/*===========================================================================*/
PUBFUNC XSTATUS CTLG_PLUGIN_EXTERNAL_DISKS_SetDefaultValues(_in_ XCATHANDLE cat_handle, 
													   _in_ XPROGHANDLE prog_handle)
{	/* Do nothing */
	return (XSTATUS_OK);
}

/*===========================================================================*/
PUBFUNC XSTATUS CTLG_PLUGIN_EXTERNAL_DISKS_CalcVirtualProp(_in_  XCATHANDLE			cat_handle,	
													  _in_  XPROGHANDLE			prog_handle,
													  _in_  XCATALOG_PROP		prop_num,
													  _in_  PROPUTILS_PROP_TYPE	prop_type,
													  _out_ XBOOL				*is_set,
													  _out_ void				*val)
{
	XDEBUG_DEFINE_FUNC(CTLG_PLUGIN_EXTERNAL_DISKS_CalcVirtualProp)
	XSTATUS	status = XSTATUS_OK; 
	XBOOL	*bool_val = (XBOOL*)val;

	*is_set = XTRUE;
	switch (prop_num) 
	{
		case E_XCATALOG_PROP_DISK_LABEL:
			XDEBUG_ASSERT(prop_type == E_PROPUTILS_PROP_TYPE_STRING);
			status = GetInternalDiskLabel((XUCHAR*)val);
			break;  

		case E_XCATALOG_PROP_IS_FILE_AVAILABLE:    
			XDEBUG_ASSERT(prop_type == E_PROPUTILS_PROP_TYPE_BOOLEAN);
			*bool_val = XTRUE;     
			break;   

		case E_XCATALOG_PROP_FULL_FILE_PATH:
			XDEBUG_ASSERT(prop_type == E_PROPUTILS_PROP_TYPE_STRING);
			status = CalcFullFilePathName(cat_handle, prog_handle, (XUCHAR*)val);
			break;
        case E_XCATALOG_PROP_IS_FILE_ACCESSIBLE:
            XDEBUG_ASSERT(prop_type == E_PROPUTILS_PROP_TYPE_BOOLEAN);
            status = CalcIsFileAccessible(cat_handle, prog_handle, bool_val);
          	break;

		default:
			*is_set = XFALSE;
			break;
	}

	return (status);
}

/*===========================================================================*/
PUBFUNC XSTATUS CTLG_PLUGIN_EXTERNAL_DISKS_UpdateToNewVersion(XCATHANDLE cat_handle, XPROGHANDLE prog_handle)
{	/* Do nothing */
	XDEBUG_DEFINE_FUNC(CTLG_PLUGIN_EXTERNAL_DISKS_UpdateToNewVersion)
	XDEBUG_WARNING_0( 0u, "Not supported if feature is disabled");
	return (XSTATUS_OK);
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
	XDEBUG_DEFINE_FUNC(GetInternalDiskLabel)

	XDEVMAN_LOGICAL_DEVICE_INFO		devices_info;
	XDEVMAN_LOGICAL_DEVICE_HANDLE	devices_handle[XDEVMAN_MAX_DEVICES];
	XUSHORT	devices_num;
	XSTATUS status;

#ifdef XTVSER_FEATURE_USE_TMPFS
	status = XDEVMAN_GetConnectedDevices(E_XDEVMAN_LOGICAL_DEVICE_TYPE_DISK_RAM, devices_handle,&devices_num); 
#else /* XTVSER_FEATURE_USE_TMPFS */
	status = XDEVMAN_GetConnectedDevices(E_XDEVMAN_LOGICAL_DEVICE_TYPE_DISK_INTERNAL, devices_handle,&devices_num); 
#endif /* XTVSER_FEATURE_USE_TMPFS */

	XERR_GO(status == XSTATUS_OK);
	if (devices_num <= 0)
	{
		status = XSTATUS_ERROR;
		XERR_AB(status == XSTATUS_OK);
	}

	status = XDEVMAN_GetDeviceInfo(devices_handle[0], &devices_info);
	XERR_GO(status == XSTATUS_OK);

	strncpy((char*)disk_label, (char*)devices_info.deviceSpec.diskInfo.diskLabel, XTV_DISK_LABEL_LENGTH+1);

	XDEBUG_EXIT_POINT;
	return(status);
}

/*---------------------------------------------------------------------------*/
/** @brief  
	@param[out] drive_letter	The internal disk drive letter 
    @return XSTATUS_OK if ok, XSTATUS_ERROR otherwise
*/
PRVFUNC XSTATUS	GetInternalDriveLetter(_out_ XUCHAR *drive_letter)
/*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(GetInternalDriveLetter)

	XDEVMAN_LOGICAL_DEVICE_INFO		devices_info;
	XDEVMAN_LOGICAL_DEVICE_HANDLE	devices_handle[XDEVMAN_MAX_DEVICES];
	XUSHORT	devices_num;
	XSTATUS status;

#ifdef XTVSER_FEATURE_USE_TMPFS
    status = XDEVMAN_GetConnectedDevices(E_XDEVMAN_LOGICAL_DEVICE_TYPE_DISK_RAM, devices_handle,&devices_num); 
#else
    status = XDEVMAN_GetConnectedDevices(E_XDEVMAN_LOGICAL_DEVICE_TYPE_DISK_INTERNAL, devices_handle,&devices_num); 
#endif
	XERR_GO(status == XSTATUS_OK);
	if (devices_num <= 0)
	{
		status = XSTATUS_ERROR;
		XERR_AB(status == XSTATUS_OK);
	}

	status = XDEVMAN_GetDeviceInfo(devices_handle[0], &devices_info);
	XERR_GO(status == XSTATUS_OK);

	strncpy((char*)drive_letter, (char*)devices_info.deviceSpec.diskInfo.driveLetter, XDEVMAN_MAX_DRIVE_LETTER_LENGTH+1);

	XDEBUG_EXIT_POINT;
	return(status);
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
	XDEBUG_DEFINE_FUNC(CalcFullFilePathName)
	XSTATUS status;

	status = GetInternalDriveLetter(str);
	XERR_GO(status == XSTATUS_OK);
	status = XCATALOG_GetPropString(cat_handle, prog_handle, E_XCATALOG_PROP_FILE_NAME, &str[XDEVMAN_MAX_DRIVE_LETTER_LENGTH]);
	XERR_GO(status == XSTATUS_OK);

	XDEBUG_EXIT_POINT;
	if ( (status != XSTATUS_OK) || (str[XDEVMAN_MAX_DRIVE_LETTER_LENGTH] == '\0') )
	{
		str[0] = '\0';
	}
	return (status);
}

/*---------------------------------------------------------------------------*/
/** @brief  Calc whether a program file is available (if the file is on a connected disk)
    @param[in] cat_handle The handle for the catalog
	@param[in] prog_handle The handle of the program
	@param[out] val XTRUE if program is available , XFALSE otherwise
    @return XSTATUS_OK if ok, XSTATUS_ERROR otherwise
*/
PRVFUNC XSTATUS	CalcIsFileAccessible(_in_  XCATHANDLE cat_handle,	
									_in_  XPROGHANDLE prog_handle,
									_out_ XBOOL *val)
/*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC(CalcIsFileAccessible)

	XSTATUS	status = X_OK;

#ifdef XTVSER_FEATURE_GPM
	XDEVMAN_LOGICAL_DEVICE_INFO		device_info;
	XDEVMAN_LOGICAL_DEVICE_HANDLE	phLDevices[XDEVMAN_MAX_DEVICES];
	XUSHORT							pReturnedDevicesNum;

	*val = XFALSE;

	status = XDEVMAN_GetConnectedDevices(E_XDEVMAN_LOGICAL_DEVICE_TYPE_DISK_INTERNAL, phLDevices, &pReturnedDevicesNum);
	XERR_GO(status == X_OK);
	
    /*in ext disk stub, there is only one internal disk device*/
    XDEBUG_ASSERT(pReturnedDevicesNum == 1);

	status = XDEVMAN_GetDeviceInfo(phLDevices[0], &device_info);
	XERR_GO(status == XSTATUS_OK);
	
	if (device_info.DeviceStates.DiskStates.PowerState == E_XDEVMAN_POWER_STATE_ON)
	{
		*val = XTRUE;
	}
	
    XDEBUG_EXIT_POINT
	
#else

    /*in all other projects (excluding Shrek) file is always accessible*/
    *val = XTRUE;

#endif /*XTVSER_FEATURE_GPM*/
   
	return (status);
}



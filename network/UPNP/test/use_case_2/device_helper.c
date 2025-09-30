/*
 Copyright (c) NDS Limited 2010

 P R O P R I E T A R Y & C O N F I D E N T I A L

 The copyright of this code and related documentation together with
 any other associated intellectual property rights are vested in
 NDS Limited and may not be used except in accordance with the terms
 of the licence that you have entered into with NDS Limited.
 Use of this material without an express licence from NDS Limited
 shall be an infringement of copyright and any other intellectual
 property rights that may be incorporated with this material.
 */

#include "device_helper.h"

/************************ device needs *************************************** */

/*The amount of time (in seconds) before advertisements will expire*/
int default_advr_expire = 100;

/* Global arrays for storing Control Service variable names, values, and defaults */
char *servCtrl_varname[] = { "Power", "Channel", "Volume" };
char servCtrl_varval[CONTROL_VARCOUNT][TV_MAX_VAL_LEN];
char *servCtrl_varval_def[] = { "0", "1", "5" };

/*Global arrays for storing Tv Picture Service variable names, values, and defaults */
char *servPict_varname[] = { "Picture", "Tint", "Contrast"};
char servPict_varval[PICTURE_VARCOUNT][TV_MAX_VAL_LEN];
char *servPict_varval_def[] = { "0", "5", "5" };

/******************************************************************************
 *
 *
 *
 *				Device Functions
 *
 *
 *
 *****************************************************************************/

#if UPNP_HAVE_DEVICE

/********************************************************************************
 * DeviceStateTableInit
 *
 * Description:
 *      function called to fill in the device table with data
 *      provided by the xml description file
 *
 * Parameters:
 *      DescDocURL : URL of the description xml
 *
 * Returns:
 *      UPNP_TEST_STATUS_ERROR if error happens
 *      UPNP_TEST_STATUS_OK if ok
 *
 ********************************************************************************/
uint32_t DeviceStateTableInit( Device_Info *Dev_Info, char *DescDocURL)
{
	SYSTEMUTIL_XML_Document_t DescDoc = NULL;
	uint32_t rc = UPNP_TEST_STATUS_OK;
	char *servid_ctrl = NULL, *evnturl_ctrl = NULL, *ctrlurl_ctrl = NULL;
	char *servid_pict = NULL, *evnturl_pict = NULL, *ctrlurl_pict = NULL;
	char *udn = NULL;
	char **ServTypes = Dev_Info->device_ServiceTypes;

	UPNP_TESTS_LOG_FN_ENTRY("DeviceStateTableInit");

	/*Download description document*/
	if( UpnpDownloadXmlDoc( DescDocURL, &DescDoc ) != UPNP_E_SUCCESS )
	{
		UPNP_TESTS_LOG_ERROR(( "DeviceStateTableInit -- Error Parsing %s\n",DescDocURL ));
		rc = UPNP_TEST_STATUS_ERROR;
		goto error_handler;
	}

	/*retrieves the first UDN of the xml doc*/
	udn = SampleUtil_GetFirstDocumentItem( DescDoc, "UDN" );

	/* retrieves the serviceID, eventURL and controlURL of the "SERVICE_CONTROL" service */
	if( !SampleUtil_FindAndParseService( DescDoc, DescDocURL, ServTypes[SERVICE_CONTROL],
			&servid_ctrl, &evnturl_ctrl, &ctrlurl_ctrl ))
	{
		UPNP_TESTS_LOG_ERROR(("DeviceStateTableInit -- Error: Could not find" " Service: %s\n", ServTypes[SERVICE_CONTROL] ));
		rc = UPNP_TEST_STATUS_ERROR;
		goto error_handler;
	}

	/****************************/
	/* set service table with "SERVICE_CONTROL" IDs */
	/****************************/
	SetServiceTable( Dev_Info, SERVICE_CONTROL, udn, servid_ctrl);

	/* retrieves the serviceID, eventURL and controlURL of the "SERVICE_PICTURE" service */
	if( !SampleUtil_FindAndParseService( DescDoc, DescDocURL, ServTypes[SERVICE_PICTURE], &servid_pict, &evnturl_pict, &ctrlurl_pict ) )
	{
		UPNP_TESTS_LOG_ERROR(( "DeviceStateTableInit -- Error: Could not find" " Service: %s\n", ServTypes[SERVICE_PICTURE]));
		rc = UPNP_TEST_STATUS_ERROR;
		goto error_handler;
	}

	/****************************/
	/*set picture service table */
	/****************************/
	SetServiceTable( Dev_Info,SERVICE_PICTURE, udn, servid_pict);

	error_handler:

	/* clean up */
	if( udn != NULL )
	{
		upnp_tests_free( udn );
	}
	if( servid_ctrl != NULL )
	{
		upnp_tests_free( servid_ctrl );
	}
	if( evnturl_ctrl != NULL )
	{
		upnp_tests_free( evnturl_ctrl );
	}
	if( ctrlurl_ctrl != NULL )
	{
		upnp_tests_free( ctrlurl_ctrl );
	}
	if( servid_pict != NULL )
	{
		upnp_tests_free( servid_pict );
	}
	if( evnturl_pict != NULL )
	{
		upnp_tests_free( evnturl_pict );
	}
	if( ctrlurl_pict != NULL )
	{
		upnp_tests_free( ctrlurl_pict );
	}
	if( DescDoc != NULL )
	{
		SYSTEMUTIL_XML_Document_free( DescDoc );
	}

	UPNP_TESTS_LOG_FN_EXIT(rc);
	return rc;
}

/********************************************************************************
 * DeviceStateTableInit2
 *
 * Description:
 *      function called to fill in the device table with data
 *      provided by the xml description file when the device only offers 1 service
 *
 *
 * Parameters:
 *      DescDocURL : URL of the description xml
 *      numServices : length of the device's service array
 *
 * Returns:
 *      UPNP_TEST_STATUS_ERROR if error happens
 *      UPNP_TEST_STATUS_OK if ok
 *
 ********************************************************************************/
uint32_t DeviceStateTableInit2( Device_Info *Dev_Info, char *DescDocURL, int numServices)
{
	SYSTEMUTIL_XML_Document_t DescDoc = NULL;
	uint32_t rc = UPNP_TEST_STATUS_OK;
	char *servid = NULL, *evnturl = NULL, *ctrlurl = NULL;
	char *udn = NULL;
	char **ServTypes = Dev_Info->device_ServiceTypes;
	int i =0, j = 0;
	int k =0;

	UPNP_TESTS_LOG_FN_ENTRY("DeviceStateTableInit2");

	/*Download description document*/
	if( UpnpDownloadXmlDoc( DescDocURL, &DescDoc ) != UPNP_E_SUCCESS )
	{
		UPNP_TESTS_LOG_ERROR(( "DeviceStateTableInit -- Error Parsing %s\n",DescDocURL ));
		rc = UPNP_TEST_STATUS_ERROR;
		goto error_handler;
	}

	/*retrieves the first UDN of the xml doc*/
	udn = SampleUtil_GetFirstDocumentItem( DescDoc, "UDN" );

	for (i = 0; i < numServices; i++)
	{
		if (ServTypes[i] == NULL)
		{
			UPNP_TESTS_LOG_INFO(("DeviceStateTableInit2 -- nothing to do for ServTypes[%d]\n", i ));
		}
		else if( !SampleUtil_FindAndParseService( DescDoc, DescDocURL, ServTypes[i], &servid, &evnturl, &ctrlurl ))
		{
			UPNP_TESTS_LOG_INFO(("DeviceStateTableInit -- Error: Could not find" " Service: %s\n", ServTypes[i] ));
		}
		else
		{
			/* TODO : make service table filling independant from defined services*/
			j = i;

			if( strcmp(servid, "urn:upnp-org:serviceId:servicecontrol1") == 0)
			{
				j = SERVICE_CONTROL;
			}
			else if( strcmp(servid,  "urn:upnp-org:serviceId:servicepicture1") == 0)
			{
				j = SERVICE_PICTURE;
			}
			SetServiceTable( Dev_Info, j, udn, servid);

			/* set the unused fields to NULL */
			if(j == SERVICE_CONTROL)
			{
				for( k = 0; k < PICTURE_VARCOUNT; k++ )
				{
					Dev_Info->serv_table[SERVICE_PICTURE].VariableName[k] = NULL;
					Dev_Info->serv_table[SERVICE_PICTURE].VariableStrVal[k] = NULL;
				}
			}
			else if(j == SERVICE_PICTURE)
			{
				for( k = 0; k < CONTROL_VARCOUNT; k++ )
				{
					Dev_Info->serv_table[SERVICE_CONTROL].VariableName[k] = NULL;
					Dev_Info->serv_table[SERVICE_CONTROL].VariableStrVal[k] = NULL;
				}
			}

		}
	}

	error_handler:

	/* clean up */
	if( udn != NULL )
	{
		upnp_tests_free( udn );
	}
	if( servid != NULL )
	{
		upnp_tests_free( servid );
	}
	if( evnturl != NULL )
	{
		upnp_tests_free( evnturl );
	}
	if( ctrlurl != NULL )
	{
		upnp_tests_free( ctrlurl );
	}
	if( DescDoc != NULL )
	{
		SYSTEMUTIL_XML_Document_free( DescDoc );
	}

	UPNP_TESTS_LOG_FN_EXIT(rc);
	return rc;
}

/******************************************************************************
 * SetServiceTable
 *
 * Description:
 *       Initializes the service table for the specified service.
 *       Note that knowledge of the service description is
 *       assumed.
 * Parameters:
 *   int serviceType - one of SERVICE_CONTROL or, SERVICE_PICTURE
 *   const char * UDN - UDN of device containing service
 *   const char * serviceId - serviceId of service
 *   const char * serviceTypeS - service type (as specified in Description
 *                                             Document)
 *   struct device_service *out - service containing table to be set.
 *
 *****************************************************************************/
uint32_t SetServiceTable( INOUT Device_Info *Dev_Info, IN int serviceType, IN const char *UDN, IN const char *serviceId)
{
	uint32_t i = 0U;
	device_service *dev_serv = &(Dev_Info->serv_table[serviceType]);

	UPNP_TESTS_LOG_FN_ENTRY("SetServiceTable");

	strncpy( dev_serv->UDN, UDN, strlen(UDN)+1U);
	strncpy( dev_serv->ServiceId, serviceId, strlen(serviceId)+1U);
	strncpy( dev_serv->ServiceType, Dev_Info->device_ServiceTypes[serviceType], strlen(Dev_Info->device_ServiceTypes[serviceType])+1U);

	switch ( serviceType )
	{
	case SERVICE_CONTROL:
		dev_serv->VariableCount = (uint32_t) CONTROL_VARCOUNT;
		for( i = 0U; i < dev_serv[SERVICE_CONTROL].VariableCount; i++ )
		{
			/* store the variable names in the service_table structure*/
			dev_serv->VariableName[i] = servCtrl_varname[i];

			/* store the variable string values in the service_table structure*/
			dev_serv->VariableStrVal[i] = servCtrl_varval[i];

			/* copy the default values of variables in the service_table structure*/
			strncpy( dev_serv->VariableStrVal[i], servCtrl_varval_def[i], strlen(servCtrl_varval_def[i])+1U);
		}

		break;
	case SERVICE_PICTURE:
		dev_serv->VariableCount = (uint32_t) PICTURE_VARCOUNT;

		for( i = 0; i < dev_serv->VariableCount; i++ )
		{
			/* store the variable names in the service_table structure*/
			dev_serv->VariableName[i] = servPict_varname[i];

			/* store the variable string values in the service_table structure*/
			dev_serv->VariableStrVal[i] = servPict_varval[i];

			/* copy the default values of variables in the service_table structure*/
			strncpy( dev_serv->VariableStrVal[i], servPict_varval_def[i], strlen(servPict_varval_def[i])+1U);
		}

		break;
	default:
		break;
		/*assert( 0 );*/
	}

	i = SetActionTable( serviceType, dev_serv );
	if(UPNP_TEST_STATUS_ERROR == i)
	{
		UPNP_TESTS_LOG_ERROR(("device: index out of bound"));
	}

	UPNP_TESTS_LOG_FN_EXIT(i);

	return i;

}

/******************************************************************************
 * DeviceSetServiceTableVar
 *
 * Description:
 *       Update the TvDevice service state table, and notify all subscribed
 *       control points of the updated state.  Note that since this function
 *       blocks on the mutex ServTableMutex, to avoid a hang this function should
 *       not be called within any other function that currently has this mutex
 *       locked.
 *
 * Parameters:
 *   service -- The service number (SERVICE_CONTROL or SERVICE_PICTURE)
 *   variable -- The variable number (CONTROL_POWER, CONTROL_CHANNEL,
 *                   CONTROL_VOLUME, PICTURE_COLOR, PICTURE_TINT,
 *                   PICTURE_CONTRAST, or PICTURE_BRIGHTNESS)
 *   value -- The string representation of the new value
 *
 *****************************************************************************/
uint32_t DeviceSetServiceTableVar(IN Device_Info *Dev_Info,
								  IN unsigned int service,
								  IN unsigned int variable,
								  IN const char *value )
{
	device_service *serv_table = Dev_Info->serv_table;

	if( ( service >= ((uint32_t) SERVICE_SERVCOUNT) ) || ( variable >= serv_table[service].VariableCount )
			|| ( strlen( value ) >= (uint32_t) TV_MAX_VAL_LEN ) )
	{
		return UPNP_TEST_STATUS_ERROR;
	}

	(void)SYSTEMUTIL_THR_MutexLock( &(Dev_Info->ServTableMutex));

	strncpy( serv_table[service].VariableStrVal[variable], value, strlen(value));

	(void)UpnpNotify(Dev_Info->Dev_Hnd,
					 serv_table[service].UDN,
					 serv_table[service].ServiceId,
					 ( const char ** )&serv_table[service].VariableName[variable],
					 ( const char ** )&serv_table[service].VariableStrVal[variable],
					 1 );

	(void)SYSTEMUTIL_THR_MutexUnlock( &(Dev_Info->ServTableMutex));

	return UPNP_TEST_STATUS_OK;
}

/******************************************************************************
 * SetActionTable
 *
 * Description:
 *       Initializes the action table for the specified service.
 *       Note that
 *       knowledge of the service description is
 *       assumed.  Action names are hardcoded.
 * Parameters:
 *   int serviceType - one of SERVICE_CONTROL or, SERVICE_PICTURE
 *   struct device_service *out - service containing action table to set.
 *
 *****************************************************************************/
uint32_t SetActionTable( IN int serviceType, INOUT device_service *out )
{
	uint32_t ret = UPNP_TEST_STATUS_ERROR;

	UPNP_TESTS_LOG_FN_ENTRY("SetActionTable");

	if( serviceType == SERVICE_CONTROL )
	{
		/* name of the action */
		out->ActionNames[0] = "PowerOn";
		/* corresponding function to call */
		out->actions[0] = DevicePowerOn;
		out->ActionNames[1] = "PowerOff";
		/*out->actions[1] = DevicePowerOff;*/
		out->ActionNames[2] = "SetChannel";
		/*out->actions[2] = TvDeviceSetChannel;*/
		out->ActionNames[3] = "IncreaseChannel";
		/*out->actions[3] = TvDeviceIncreaseChannel;*/
		out->ActionNames[4] = "DecreaseChannel";
		/*out->actions[4] = TvDeviceDecreaseChannel;*/
		out->ActionNames[5] = "SetVolume";
		/*out->actions[5] = TvDeviceSetVolume;*/
		out->ActionNames[6] = "IncreaseVolume";
		/*out->actions[6] = TvDeviceIncreaseVolume;*/
		out->ActionNames[7] = "DecreaseVolume";
		/*out->actions[7] = TvDeviceDecreaseVolume;*/
		ret = UPNP_TEST_STATUS_OK;
	}
	else
	{
		if( serviceType == SERVICE_PICTURE )
		{
			out->ActionNames[0] = "PictureEnabled";
			out->actions[0] = DevicePictureEnable;
			out->ActionNames[1] = "PictureDisabled";
			out->ActionNames[2] = "SetTint";
			out->ActionNames[3] = "IncreaseTint";
			out->ActionNames[4] = "DecreaseTint";
			out->ActionNames[5] = "SetBrightness";
			out->ActionNames[6] = "IncreaseBrightness";
			out->ActionNames[7] = "DecreaseBrightness";

			ret = UPNP_TEST_STATUS_OK;
		}
	}

	UPNP_TESTS_LOG_FN_EXIT(ret);
	return ret;
}

/******************************************************************************
 * DevicePowerOn
 *
 * Description:
 *       Turn the power on.
 *
 * Parameters:
 *
 *    SYSTEMUTIL_XML_Document_t in - document of action request
 *    SYSTEMUTIL_XML_Document_t *out - action result
 *    char **errorString - errorString (in case action was unsuccessful)
 *
 *
 *****************************************************************************/
uint32_t DevicePowerOn( IN Device_Info *Dev_Info,
						IN SYSTEMUTIL_XML_Document_t in,
						OUT SYSTEMUTIL_XML_Document_t * out,
						OUT char **errorString )
{
	uint32_t rc = UPNP_TEST_STATUS_OK;
	( *out ) = NULL;
	( *errorString ) = NULL;

	rc = DeviceSetPower(Dev_Info, POWER_ON );
	if( rc == UPNP_TEST_STATUS_OK )
	{
		/*create a response*/
		rc = (uint32_t) UpnpAddToActionResponse( out, "PowerOn", Dev_Info->device_ServiceTypes[SERVICE_CONTROL], "Power", "1" );
		if( rc != UPNP_TEST_STATUS_OK )
		{
			( *out ) = NULL;
			( *errorString ) = "Internal Error";
			return UPNP_TEST_STATUS_ERROR;
		}
		return UPNP_TEST_STATUS_OK;
	}
	else
	{
		( *errorString ) = "Internal Error";
		return UPNP_TEST_STATUS_ERROR;
	}

}

/******************************************************************************
 * DeviceSetPower
 *
 * Description:
 *       Turn the power on/off, update the TvDevice control service
 *       state table, and notify all subscribed control points of the
 *       updated state.
 *
 * Parameters:
 *   on -- If 1, turn power on.  If 0, turn power off.
 *
 *****************************************************************************/
uint32_t DeviceSetPower( IN Device_Info *Dev_Info, IN int on )
{
	char value[TV_MAX_VAL_LEN];
	uint32_t rc = UPNP_TEST_STATUS_ERROR;

	DIAG_DECLARE_FUNCTION("DeviceSetPower");

	if((on != POWER_ON) && (on != POWER_OFF))
	{
		UPNP_TESTS_LOG_ERROR(("error: can't set power to value %d\n", on));
		return rc;
	}

	/* Vendor-specific code to turn the power on/off goes here */
	UPNP_TESTS_LOG_INFO(("*********************************************************"));
	UPNP_TESTS_LOG_INFO(("device %d : LIGHT IS ON ", Dev_Info->Dev_Hnd));
	UPNP_TESTS_LOG_INFO(("*********************************************************"));

	sprintf( value, "%d", on );
	rc = DeviceSetServiceTableVar( Dev_Info, (uint32_t) SERVICE_CONTROL, (uint32_t) CONTROL_POWER, value );

	return rc;
}

/******************************************************************************
 * DevicePictureEnable
 *
 * Description:
 *       Turn the power on.
 *
 * Parameters:
 *
 *    SYSTEMUTIL_XML_Document_t in - document of action request
 *    SYSTEMUTIL_XML_Document_t *out - action result
 *    char **errorString - errorString (in case action was unsuccessful)
 *
 *****************************************************************************/
uint32_t DevicePictureEnable(IN Device_Info *Dev_Info,
							 IN SYSTEMUTIL_XML_Document_t in,
							 OUT SYSTEMUTIL_XML_Document_t * out,
							 OUT char **errorString )
{
	uint32_t rc = UPNP_TEST_STATUS_OK;
	( *out ) = NULL;
	( *errorString ) = NULL;

	rc = DeviceUpdatePictureService(Dev_Info, POWER_ON );
	if( rc == UPNP_TEST_STATUS_OK )
	{
		/*create a response*/
		rc = (uint32_t) UpnpAddToActionResponse( out, "PictureEnabled", Dev_Info->device_ServiceTypes[SERVICE_PICTURE], "Picture", "1" );
		if( rc != UPNP_TEST_STATUS_OK )
		{
			( *out ) = NULL;
			( *errorString ) = "Internal Error";
			return UPNP_TEST_STATUS_ERROR;
		}
		return UPNP_TEST_STATUS_OK;
	}
	else
	{
		( *errorString ) = "Internal Error";
		return UPNP_TEST_STATUS_ERROR;
	}

}

/******************************************************************************
 * DeviceUpdatePictureService
 *
 * Description:
 *       Turn the power on/off, update the TvDevice control service
 *       state table, and notify all subscribed control points of the
 *       updated state.
 *
 * Parameters:
 *   on -- If 1, turn power on.  If 0, turn power off.
 *
 *****************************************************************************/
uint32_t DeviceUpdatePictureService( IN Device_Info *Dev_Info, IN int on )
{
	char value[TV_MAX_VAL_LEN];
	uint32_t rc = UPNP_TEST_STATUS_ERROR;

	DIAG_DECLARE_FUNCTION("DeviceUpdatePictureService");

	if((on != POWER_ON) && (on != POWER_OFF))
	{
		UPNP_TESTS_LOG_ERROR(("error: can't enable to value %d\n", on));
		return rc;
	}

	/*Vendor-specific code to turn the power on/off goes here */
	UPNP_TESTS_LOG_INFO(("*********************************************************"));
	UPNP_TESTS_LOG_INFO(("device %d : Picture service enabled ", Dev_Info->Dev_Hnd));
	UPNP_TESTS_LOG_INFO(("*********************************************************"));

	sprintf( value, "%d", on );
	rc = DeviceSetServiceTableVar( Dev_Info, (uint32_t) SERVICE_PICTURE, (uint32_t) PICTURE_ENABLE, value );

	return rc;
}

/******************************************************************************
 * DeviceHandleActionRequest
 *
 * Description:
 *       Called during an action request callback.  If the
 *       request is for this device and either its control service
 *       or picture service, then perform the action and respond.
 *
 * Parameters:
 *   ca_event -- The control action request event structure
 *
 *****************************************************************************/
int DeviceHandleActionRequest( IN Device_Info *Dev_Info, INOUT struct Upnp_Action_Request *ca_event )
{
	/* Defaults if action not found*/
	int action_found = 0;
	int i = 0;
	/*type of service retrieved ctrlpt is searching for*/
	int service = -1;

	int retCode = 0;
	int rc1 = 0, rc2 = 0;
	char *errorString = NULL;
	device_service *serv_table = Dev_Info->serv_table;

	UPNP_TESTS_LOG_FN_ENTRY("DeviceHandleActionRequest");

	ca_event->ErrCode = 0;
	ca_event->ActionResult = NULL;

	/* compares the ctrlpt searched ids with the SERVICE_CONTROL ids*/
	rc1 = strcmp( ca_event->DevUDN,serv_table[SERVICE_CONTROL].UDN );
	rc2 = strcmp( ca_event->ServiceID,serv_table[SERVICE_CONTROL].ServiceId );
	if( ( rc1 == 0 ) && ( rc2 == 0 ) )
	{
		/* Request for action in the Device Control Service */
		service = SERVICE_CONTROL;
		UPNP_TESTS_LOG_INFO(( "Device: asked service is SERVICE_CONTROL"));

	}
	else
	{
		/* compares the ctrlpt searched ids with the SERVICE_PICTURE ids*/
		rc1 = strcmp( ca_event->DevUDN,serv_table[SERVICE_PICTURE].UDN );
		rc2 = strcmp( ca_event->ServiceID,serv_table[SERVICE_PICTURE].ServiceId );
		if( ( rc1 == 0 ) && ( rc2 ==0 ) )
		{
			/*Request for action in the Picture Service */
			service = SERVICE_PICTURE;
			UPNP_TESTS_LOG_INFO(( "Device: asked service is SERVICE_PICTURE"));
		}
	}

	/*Find and call appropriate procedure based on action name
     Each action name has an associated procedure stored in the
     service table. These are set at initialization.*/

	for( i = 0; ( ( i < MAXACTIONS ) && ( serv_table[service].ActionNames[i] != NULL ) ); i++ )
	{
		UPNP_TESTS_LOG_INFO(( "Device: service_table[%d].ActionNames[%d] = -%s-",service, i ,serv_table[service].ActionNames[i]));

		UPNP_TESTS_LOG_INFO(( "Device: asked actionName = -%s-",ca_event->ActionName));

		/* search the actionName in the device actionName list*/
		rc1 = strcmp( ca_event->ActionName, serv_table[service].ActionNames[i]);
		if( rc1 == 0 )
		{
			UPNP_TESTS_LOG_INFO(( "Device: found command in the actionList !"));

			/* only the DevicePowerOn function is activated for this test concerning the "CONTROL" service */
			/* only the DevicePictureEnabled function is activated fot this test concerning the "PICTURE" service */
			rc1 = strcmp( ca_event->ActionName, "PowerOn" );
			rc2 = strcmp( ca_event->ActionName, "PictureEnabled" );
			if(( rc1 == 0 ) || ( rc2 == 0 ))
			{
				retCode = serv_table[service].actions[i] (Dev_Info, ca_event->ActionRequest, &ca_event->ActionResult, &errorString );
			}
			else
			{
				errorString = "Power is Off";
				retCode = UPNP_E_INTERNAL_ERROR;
			}

			action_found = 1;
			break;
		}
	}

	/*action not found */
	if( !action_found )
	{
		ca_event->ActionResult = NULL;
		strncpy( ca_event->ErrStr, "Invalid Action", strlen("Invalid Action"));
		ca_event->ErrCode = 401;
	}
	else
	{
		if( retCode == UPNP_E_SUCCESS )
		{
			ca_event->ErrCode = UPNP_E_SUCCESS;
		}
		else
		{
			/*copy the error string*/
			strncpy( ca_event->ErrStr, errorString, strlen(errorString));
			switch ( retCode )
			{
			case UPNP_E_INVALID_PARAM:
			{
				ca_event->ErrCode = 402;
				break;
			}
			case UPNP_E_INTERNAL_ERROR:
			default:
			{
				ca_event->ErrCode = 501;
				break;
			}
			}
		}
	}

	UPNP_TESTS_LOG_FN_EXIT(ca_event->ErrCode);
	return ( ca_event->ErrCode );
}

/********************************************************************************
 * DeviceAcceptSubscription
 *
 * Description:
 *      function called by callback when UPNP_EVENT_SUBSCRIPTION_REQUEST event type is retrieved by UPnP
 *		compares UDN and ServerID with the known ones, calls UpnpAcceptSubscription that sends the intial state table dump to
 *		newly subscribed control point
 *
 * Parameters:
 *      Upnp_Subscription_Request : structure containing Server ID, UDN and Subscription id retrieved by device
 *
 * Returns:
 *      UPNP_TEST_STATUS_ERROR : if nothing was found
 *      UPNP_TEST_STATUS_OK : if UpnpAcceptSubscription passes
 *
 ********************************************************************************/
uint32_t DeviceAcceptSubscription( Device_Info *Dev_Info, struct Upnp_Subscription_Request * SubsEvent)
{
	int i = 0, j = 0, k = 0;
	uint32_t rc = UPNP_TEST_STATUS_ERROR;
	device_service *serv_table = Dev_Info->serv_table;
	UPNP_TESTS_LOG_FN_ENTRY("DeviceAcceptSubscription");

	for(i = 0; i < SERVICE_SERVCOUNT ; i++)
	{
		/*checks which device and service is searched */
		j = strcmp(SubsEvent->UDN, serv_table[i].UDN);
		k = strcmp(SubsEvent->ServiceId,serv_table[i].ServiceId);
		if( (j == 0) && (k == 0))
		{
			rc = UpnpAcceptSubscription(Dev_Info->Dev_Hnd,
										serv_table[i].UDN,
										serv_table[i].ServiceId,
										(const char ** )serv_table[i].VariableName,
										(const char ** )serv_table[i].VariableStrVal,
										(int)serv_table[i].VariableCount, SubsEvent->Sid );
		}
	}

	UPNP_TESTS_LOG_FN_EXIT(rc);
	return rc;
}

/********************************************************************************
 * DeviceAcceptSubscriptionExt
 *
 * Description:
 *      function called by callback when UPNP_EVENT_SUBSCRIPTION_REQUEST event type is retrieved by UPnP
 *		compares UDN and ServerID with the known ones, calls UpnpAcceptSubscriptionExt that sends the intial state table dump to
 *		newly subscribed control point
 *
 * Parameters:
 *      Upnp_Subscription_Request : structure containing Server ID, UDN and Subscription id retrieved by device
 *
 * Returns:
 *      UPNP_TEST_STATUS_ERROR : if nothing was found
 *      UPNP_TEST_STATUS_OK : if UpnpAcceptSubscriptionExt passes
 *
 ********************************************************************************/
uint32_t DeviceAcceptSubscriptionExt( Device_Info *Dev_Info, struct Upnp_Subscription_Request * SubsEvent)
{
	int i = 0, j = 0, k = 0;
	uint32_t rc = UPNP_TEST_STATUS_ERROR;
	device_service *serv_table = Dev_Info->serv_table;
	SYSTEMUTIL_XML_Document_t propSet = NULL;

	UPNP_TESTS_LOG_FN_ENTRY("DeviceAcceptSubscriptionExt");

	for(i = 0; i < SERVICE_SERVCOUNT ; i++)
	{
		/*checks which device and service is searched */
		j = strcmp(SubsEvent->UDN, serv_table[i].UDN);
		k = strcmp(SubsEvent->ServiceId,serv_table[i].ServiceId);
		if( (j == 0) && (k == 0))
		{
			propSet = UpnpCreatePropertySet(0, serv_table[i].VariableName[0], serv_table[i].VariableStrVal, NULL);
			rc = UpnpAcceptSubscriptionExt( Dev_Info->Dev_Hnd, serv_table[i].UDN, serv_table[i].ServiceId, propSet, SubsEvent->Sid );
		}
	}

	UPNP_TESTS_LOG_FN_EXIT(rc);
	return rc;
}

#endif

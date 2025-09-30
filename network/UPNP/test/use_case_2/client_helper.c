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

#include "client_helper.h"

/* serviceName targeted */
char *RequiredServiceName[] = {"Picture","Control"};

char VarCount[SERVICE_SERVCOUNT] =
    { CONTROL_VARCOUNT, PICTURE_VARCOUNT };

/* Global arrays for storing variable names and counts for Control and Picture services */
char *VarName[SERVICE_SERVCOUNT][MAXVARS] = {
	    {"Picture", "Tint", "Contrast"},{"Power", "Channel", "Volume"}
};

char *device_ServiceTypes[] = { "urn:schemas-upnp-org:service:servicecontrol:1", "urn:schemas-upnp-org:service:servicepicture:1"};

int default_timeout = 1801;
int g_step = 0;
int in_flag;

int num_downloads = 0;
SYSTEMUTIL_THR_Mutex_t dl_Mutex;

/******************************************************************************
 *
 *
 *
 *				Client Functions
 *
 *
 *
 *****************************************************************************/

#ifdef UPNP_HAVE_CLIENT
/********************************************************************************
 * CtrlPointDestroyDevicesList
 *
 * Description:
 *       destroy the devices list
 *
 * Parameters:
 *   none
 *
 ********************************************************************************/
void CtrlPointDestroyDevicesList( Client_Info2 *Cli_Info )
{
	struct DeviceNode *curdevnode, *next;

	DIAG_DECLARE_FUNCTION("CtrlPointDestryGlobaListDevice");

	(void)SYSTEMUTIL_THR_MutexLock( &(Cli_Info->DevListMutex));

	curdevnode = Cli_Info->DevicesList;
	Cli_Info->DevicesList = NULL;

	while( curdevnode )
	{
		next = curdevnode->next;
		CtrlPointDeleteNode( curdevnode );
		curdevnode = next;
	}

	(void)SYSTEMUTIL_THR_MutexUnlock( &(Cli_Info->DevListMutex));

	return;
}

/********************************************************************************
 * CtrlPointDeleteNode
 *
 * Description:
 *       Remove a node in the devices list
 *
 * Parameters:
 *   none
 *
 ********************************************************************************/
void CtrlPointDeleteNode(struct DeviceNode * curdevnode )
{
	int service, var;

	DIAG_DECLARE_FUNCTION("CtrlPointDeleteNode");

	if( NULL == curdevnode )
	{
		UPNP_TESTS_LOG_ERROR(("ctrlpt: CtrlPointDeleteNode: Node is empty"));
		return;
	}

	for( service = 0; service < SERVICE_SERVCOUNT; service++ )
	{
		for( var = 0; var < VarCount[service]; var++ )
		{
			if( curdevnode->device.RegService[service].VariableStrVal[var] )
			{
				upnp_tests_free( curdevnode->device.RegService[service].VariableStrVal[var] );
			}
		}
	}

	upnp_tests_free(curdevnode);

	return;
}

/********************************************************************************
 * CtrlPointAddDevice
 *
 * Description:
 *       If the device is not already included in the global device list,
 *       add it.  Otherwise, update its advertisement expiration timeout.
 *
 * Parameters:
 * 	 Hnd     -- the handle of the client
 *   DescDoc -- The description document for the device
 *   location -- The location of the description document URL
 *   expires -- The expiration time for this advertisement
 *
 ********************************************************************************/
uint32_t CtrlPointAddDevice( Client_Info2 *Cli_Info, SYSTEMUTIL_XML_Document_t DescDoc, char *location, int expires )
{
	char *deviceType = NULL;
	char *friendlyName = NULL;
	char presURL[200];
	char *baseURL = NULL;
	char *relURL = NULL;
	char *UDN = NULL;
	char *serviceId[SERVICE_SERVCOUNT] = { NULL };
	char *eventURL[SERVICE_SERVCOUNT] = { NULL };
	char *controlURL[SERVICE_SERVCOUNT] = { NULL };
	Upnp_SID eventSID[SERVICE_SERVCOUNT];

	int Nb_Serv_Subs = 2;

	int TimeOut = expires;

	struct DeviceNode *deviceNode;
	struct DeviceNode *tmpdevnode;
	int ret = 1;
	int found = 0;
	int service,
	var;
	int i = 0;

	UPNP_TESTS_LOG_FN_ENTRY("CtrlPointAddDevice");

	(void)SYSTEMUTIL_THR_MutexLock(&(Cli_Info->DevListMutex));

	/* Read key elements from description document */

	for (i = 0; i < 5; i++)
	{
		if ( Cli_Info->Target_List[i] != NULL)
		{
			UPNP_TESTS_LOG_INFO(("ctrlpt: Cli_Info->Target_List[%d]->targetDevice= %s",i, Cli_Info->Target_List[i]->targetDevice));
		}
	}

	UDN = SampleUtil_GetFirstDocumentItem( DescDoc, "UDN" );
	UPNP_TESTS_LOG_INFO(("ctrlpt: UDN = %s", UDN));

	deviceType = SampleUtil_GetFirstDocumentItem( DescDoc, "deviceType" );
	UPNP_TESTS_LOG_INFO(("ctrlpt: deviceType = %s", deviceType));

	friendlyName = SampleUtil_GetFirstDocumentItem( DescDoc, "friendlyName" );
	UPNP_TESTS_LOG_INFO(("ctrlpt: friendlyName = %s", friendlyName));

	baseURL = SampleUtil_GetFirstDocumentItem( DescDoc, "URLBase" );
	UPNP_TESTS_LOG_INFO(("ctrlpt: baseURL = %s", baseURL));

	relURL = SampleUtil_GetFirstDocumentItem( DescDoc, "presentationURL" );
	UPNP_TESTS_LOG_INFO(("ctrlpt: relURL = %s", relURL));

	ret = UpnpResolveURL( ( baseURL ? baseURL : location ), relURL, presURL );
	if( UPNP_E_SUCCESS != ret )
	{
		UPNP_TESTS_LOG_ERROR(( "Error generating presURL from %s + %s", baseURL, relURL ));
	}

	i = 0;
	for (i = 0; i < 5; i++)
	{
		if ( Cli_Info->Target_List[i] != NULL)
		{
			/* adding the device only if it matches the required deviceType */
			UPNP_TESTS_LOG_INFO(("ctrlpt: strlen(Cli_Info->Target_List[i]->targetDevice)= -%d-", strlen(Cli_Info->Target_List[i]->targetDevice)+1U));

			ret = strncmp( deviceType, Cli_Info->Target_List[i]->targetDevice, 10);
			if( (ret == 0) && (UDN != NULL) && (friendlyName != NULL) && (baseURL != NULL) && (relURL != NULL) )
			{
				UPNP_TESTS_LOG_INFO(( "Found device required" ));

				/* Check if this device is already in the list*/
				tmpdevnode = Cli_Info->DevicesList;
				while( tmpdevnode != NULL )
				{
					if( strncmp( tmpdevnode->device.UDN, UDN, strlen(UDN)) == 0 )
					{
						found = 1;
						break;
					}
					tmpdevnode = tmpdevnode->next;
				}

				if( found == 1 )
				{
					/* The device is already there, so just update the advertisement timeout field*/
					tmpdevnode->device.AdvrTimeOut = expires;
					UPNP_TESTS_LOG_INFO(("ctrlpt:          device ALREADY added !! "));
					printf("ctrlpt: device ALREADY added\n");

				}
				else
				{
					for( service = 0; service < Nb_Serv_Subs; service++ )
					{
						UPNP_TESTS_LOG_INFO(("ctrlpt: Cli_Info.ReqServType = -%s-",Cli_Info->Target_List[i]->targetService));

						ret = SampleUtil_FindAndParseService( DescDoc, location, Cli_Info->Target_List[i]->targetService,&serviceId[service],
								&eventURL[service], &controlURL[service] );

						if( ret == 1 )
						{
							UPNP_TESTS_LOG_INFO(( "ctrlpt: Subscribing to EventURL %s", eventURL[service] ));

							ret = UpnpSubscribe( Cli_Info->Cli_Hnd, eventURL[service], &TimeOut, eventSID[service] );
							if( ret == UPNP_E_SUCCESS )
							{
								UPNP_TESTS_LOG_INFO(( "ctrlpt: Subscribed to EventURL with SID=%s",eventSID[service] ));
							}
							else
							{
								UPNP_TESTS_LOG_ERROR(( "ctrlpt: Error Subscribing to EventURL -- %d", ret ));
								strncpy( eventSID[service], "", strlen(""));
							}
						}
						else
						{
							UPNP_TESTS_LOG_INFO(( "ctrlpt: Could not find Service -%s- in the device desc doc", Cli_Info->Target_List[i]->targetService));
						}
					}

					/*Create a new device node*/
					deviceNode = (struct DeviceNode *)upnp_tests_malloc( sizeof( struct DeviceNode ) );
					/* copy the IDs of the device inside the deviceNode */
					strncpy( deviceNode->device.UDN, UDN, strlen(UDN)+1U);
					strncpy( deviceNode->device.DescDocURL, location, strlen(location)+1U);
					strncpy( deviceNode->device.FriendlyName, friendlyName, strlen(friendlyName)+1U);
					strncpy( deviceNode->device.PresURL, presURL, strlen(presURL)+1U);
					deviceNode->device.AdvrTimeOut = expires;

					/* for the subscribed service, add link */
					for( service = 0; service < Nb_Serv_Subs; service++ )
					{
						/* copy the IDs of each service in the device inside the deviceNode*/
						strncpy( deviceNode->device.RegService[service].ServiceId, serviceId[service], strlen(serviceId[service])+1U);
						strncpy( deviceNode->device.RegService[service].ServiceType, Cli_Info->Target_List[i]->targetService, strlen(Cli_Info->Target_List[i]->targetService)+1U );
						strncpy( deviceNode->device.RegService[service].ControlURL, controlURL[service], strlen(controlURL[service])+1U);
						strncpy( deviceNode->device.RegService[service].EventURL, eventURL[service], strlen(eventURL[service])+1U);
						strncpy( deviceNode->device.RegService[service].SID, eventSID[service], strlen(eventSID[service])+1U);
						for( var = 0; var < VarCount[service]; var++ )
						{
							deviceNode->device.RegService[service].VariableStrVal[var] = (char *)upnp_tests_malloc( (size_t)TV_MAX_VAL_LEN );
							strncpy( deviceNode->device.RegService[service]. VariableStrVal[var], "", strlen("")+1U);
						}
					}

					/* initialise pointer to next link*/
					deviceNode->next = NULL;

					/* Insert the new device node in the list */
					tmpdevnode = Cli_Info->DevicesList;

					if( tmpdevnode != NULL )
					{
						while( tmpdevnode != NULL )
						{
							if( tmpdevnode->next != NULL )
							{
								tmpdevnode = tmpdevnode->next;
							}
							/* attach the node at the end of the list*/
							else
							{
								tmpdevnode->next = deviceNode;
								break;
							}
						}
					}
					else
					{
						Cli_Info->DevicesList = deviceNode;
					}

					UPNP_TESTS_LOG_INFO(("ctrlpt: *****************************************************"));
					UPNP_TESTS_LOG_INFO(("ctrlpt %d:   device -%s- added ",Cli_Info->Cli_Hnd,deviceNode->device.UDN));
					UPNP_TESTS_LOG_INFO(("ctrlpt: *****************************************************"));

					/*Notify New Device Added*/
					/*SampleUtil_StateUpdate( NULL, NULL, deviceNode->device.UDN,
											  DEVICE_ADDED );*/
				}
			}
		}
	}

	(void)SYSTEMUTIL_THR_MutexUnlock( &(Cli_Info->DevListMutex) );

	if( deviceType != NULL )
	{
		upnp_tests_free( deviceType );
	}

	if( friendlyName != NULL )
	{
		upnp_tests_free( friendlyName );
	}

	if( UDN != NULL )
	{
		upnp_tests_free( UDN );
	}

	if( baseURL != NULL )
	{
		upnp_tests_free( baseURL );
	}

	if( relURL != NULL )
	{
		upnp_tests_free( relURL );
	}

	for( service = 0; service < SERVICE_SERVCOUNT; service++ )
	{
		if( serviceId[service] != NULL )
		{
			upnp_tests_free( serviceId[service] );
		}
		if( controlURL[service] != NULL )
		{
			upnp_tests_free( controlURL[service] );
		}
		if( eventURL[service] != NULL )
		{
			upnp_tests_free( eventURL[service] );
		}
	}

	UPNP_TESTS_LOG_FN_EXIT(0);
	return ret;
}

/********************************************************************************
 * CtrlPointAddDevice2
 *
 * Description:
 *       If the device is not already included in the global device list,
 *       add it.  Otherwise, update its advertisement expiration timeout.
 *       This functions allow for handling of a device providing only one service.
 *
 * Parameters:
 * 	 Hnd     -- the handle of the client
 *   DescDoc -- The description document for the device
 *   location -- The location of the description document URL
 *   expires -- The expiration time for this advertisement
 *
 ********************************************************************************/
uint32_t CtrlPointAddDevice2( Client_Info2 *Cli_Info, SYSTEMUTIL_XML_Document_t DescDoc, char *location, int expires)
{
	char *deviceType = NULL;
	char *friendlyName = NULL;
	char presURL[200];
	char *baseURL = NULL;
	char *relURL = NULL;
	char *UDN = NULL;
	char * ServiceId = NULL;
	char * EventURL = NULL;
	char * ControlURL = NULL;

	int TimeOut = default_timeout;
	struct DeviceNode *deviceNode;
	struct DeviceNode *tmpdevnode;
	int ret = 1;
	int ret2 = 1;
	int found = 0;
	int service = 0, var;
	int i = 0;
	int unused_service = 0;

	Upnp_SID  EventSID[SERVICE_SERVCOUNT];

	UPNP_TESTS_LOG_FN_ENTRY("CtrlPointAddDevice2");

	(void)SYSTEMUTIL_THR_MutexLock(&(Cli_Info->DevListMutex));

	/* Read key elements from description document */
	for (i = 0; i < 5; i++)
	{
		if ( Cli_Info->Target_List[i] != NULL)
		{
			UPNP_TESTS_LOG_INFO(("ctrlpt: Cli_Info->Target_List[%d]->targetDevice= %s",i, Cli_Info->Target_List[i]->targetDevice));
		}
	}

	UDN = SampleUtil_GetFirstDocumentItem( DescDoc, "UDN" );
	UPNP_TESTS_LOG_INFO(("ctrlpt: UDN = %s", UDN));

	deviceType = SampleUtil_GetFirstDocumentItem( DescDoc, "deviceType" );
	UPNP_TESTS_LOG_INFO(("ctrlpt: deviceType = %s", deviceType));

	friendlyName = SampleUtil_GetFirstDocumentItem( DescDoc, "friendlyName" );
	UPNP_TESTS_LOG_INFO(("ctrlpt: friendlyName = %s", friendlyName));

	baseURL = SampleUtil_GetFirstDocumentItem( DescDoc, "URLBase" );
	UPNP_TESTS_LOG_INFO(("ctrlpt: baseURL = %s", baseURL));

	relURL = SampleUtil_GetFirstDocumentItem( DescDoc, "presentationURL" );
	UPNP_TESTS_LOG_INFO(("ctrlpt: relURL = %s", relURL));

	ret = UpnpResolveURL( ( baseURL ? baseURL : location ), relURL, presURL );
	if( UPNP_E_SUCCESS != ret )
	{
		UPNP_TESTS_LOG_ERROR(( "Error generating presURL from %s + %s", baseURL, relURL ));
	}

	i = 0;
	for (i = 0; i < 5; i++)
	{
		if ( Cli_Info->Target_List[i] != NULL)
		{
			UPNP_TESTS_LOG_INFO(("Cli_Info->Target_List[i] != NULL"));
			/* TODO : Use of IsDevice==1; similarly to CtrlPointAddDevice() with more generic handling of services*/
			if ((ret == 0) && (Cli_Info->Target_List[i]->isDevice ==0))
			{
				UPNP_TESTS_LOG_INFO(("(ret == 0) && (Cli_Info->Target_List[i]->isDevice ==0)"));

				/* adding the device only if it matches the required deviceType and serviceType*/
				ret = strncmp( deviceType, Cli_Info->Target_List[i]->targetDevice, 10);
				ret2 = SampleUtil_FindAndParseService( DescDoc, location, Cli_Info->Target_List[i]->targetService,&ServiceId,
						&EventURL, &ControlURL);
				if( (ret == 0) && (ret2 == 1) && (UDN != NULL) && (friendlyName != NULL) && (baseURL != NULL) && (relURL != NULL) )
				{
					UPNP_TESTS_LOG_INFO(( "Found device required" ));

					/* Check if this device is already in the list*/
					tmpdevnode = Cli_Info->DevicesList;
					while( tmpdevnode != NULL )
					{
						if( strncmp( tmpdevnode->device.UDN, UDN, strlen(UDN)) == 0 )
						{
							found = 1;
							break;
						}
						tmpdevnode = tmpdevnode->next;
					}

					if( found == 1 )
					{
						/* The device is already there, so just update the advertisement timeout field */
						tmpdevnode->device.AdvrTimeOut = expires;
						UPNP_TESTS_LOG_INFO(("ctrlpt: device ALREADY added !! "));
						printf("ctrlpt: device ALREADY added\n");
					}
					else
					{
						/* Create a new device node */
						deviceNode = (struct DeviceNode *)upnp_tests_malloc( sizeof( struct DeviceNode ) );
						/* copy the IDs of the device inside the deviceNode */
						strncpy( deviceNode->device.UDN, UDN, strlen(UDN)+1U);
						strncpy( deviceNode->device.DescDocURL, location, strlen(location)+1U);
						strncpy( deviceNode->device.FriendlyName, friendlyName, strlen(friendlyName)+1U);
						strncpy( deviceNode->device.PresURL, presURL, strlen(presURL)+1U);
						deviceNode->device.AdvrTimeOut = expires;

						/* TODO : more generic handling of services... */
						if ( strcmp(Cli_Info->Target_List[i]->targetService, "urn:schemas-upnp-org:service:servicecontrol:1") ==0)
						{
							unused_service = SERVICE_PICTURE;
							service = SERVICE_CONTROL;
						}
						else if ( strcmp(Cli_Info->Target_List[i]->targetService,  "urn:schemas-upnp-org:service:servicepicture:1") ==0)
						{
							service = SERVICE_PICTURE;
							unused_service = SERVICE_CONTROL;
						}

						UPNP_TESTS_LOG_INFO(( "ctrlpt: Subscribing to EventURL %s", EventURL ));

						ret = UpnpSubscribe( Cli_Info->Cli_Hnd, EventURL, &TimeOut, EventSID[service]);
						if( ret == UPNP_E_SUCCESS )
						{
							UPNP_TESTS_LOG_INFO(( "ctrlpt: Subscribed to EventURL with SID : %s",EventSID[service]));
							/* copy the IDs of each service in the device inside the deviceNode */
							strncpy( deviceNode->device.RegService[service].ServiceId, ServiceId, strlen(ServiceId)+1U);
							strncpy( deviceNode->device.RegService[service].ServiceType, Cli_Info->Target_List[i]->targetService, strlen(Cli_Info->Target_List[i]->targetService)+1U );
							strncpy( deviceNode->device.RegService[service].ControlURL, ControlURL, strlen(ControlURL)+1U);
							strncpy( deviceNode->device.RegService[service].EventURL, EventURL, strlen(EventURL)+1U);
							strncpy( deviceNode->device.RegService[service].SID,  EventSID[service], strlen( EventSID[service])+1U);
							for( var = 0; var < VarCount[service]; var++ )
							{

								deviceNode->device.RegService[service].VariableStrVal[var] = (char *)upnp_tests_malloc( (size_t)TV_MAX_VAL_LEN );
								strncpy( deviceNode->device.RegService[service].VariableStrVal[var], "", strlen("")+1U);
							}
							/* Set the fields of the unused service to NULL */

							memset(deviceNode->device.RegService[unused_service].ServiceId, 0,  NAME_SIZE);
							memset(deviceNode->device.RegService[unused_service].ServiceType, 0,  NAME_SIZE);
							memset(deviceNode->device.RegService[unused_service].ControlURL, 0,  NAME_SIZE);
							memset(deviceNode->device.RegService[unused_service].EventURL, 0,  NAME_SIZE);
							memset(deviceNode->device.RegService[unused_service].SID, 0,  NAME_SIZE);
							for( var = 0; var < VarCount[unused_service]; var++ )
							{
								deviceNode->device.RegService[unused_service].VariableStrVal[var] = NULL;
							}
						}
						else
						{
							UPNP_TESTS_LOG_ERROR(( "ctrlpt: Error Subscribing to EventURL -- %d", ret ));
							strncpy(  EventSID[service], "", strlen(""));
						}
						/* initialise pointer to next link*/
						deviceNode->next = NULL;

						/* Insert the new device node in the list */
						tmpdevnode = Cli_Info->DevicesList;
						if( tmpdevnode != NULL )
						{
							while( tmpdevnode != NULL )
							{
								if( tmpdevnode->next != NULL )
								{
									tmpdevnode = tmpdevnode->next;
								}
								/* attach the node at the end of the list*/
								else
								{
									tmpdevnode->next = deviceNode;
									break;
								}
							}
						}
						else
						{
							Cli_Info->DevicesList = deviceNode;
						}

						UPNP_TESTS_LOG_INFO(("ctrlpt: *****************************************************"));
						UPNP_TESTS_LOG_INFO(("ctrlpt %d:   device -%s- added ",Cli_Info->Cli_Hnd,deviceNode->device.UDN));
						UPNP_TESTS_LOG_INFO(("ctrlpt: *****************************************************"));
					}
				}
			}
			else
			{
				UPNP_TESTS_LOG_INFO(("NOT (ret == 0) && (Cli_Info->Target_List[i]->isDevice ==0)"));
			}

		}
	}

	(void)SYSTEMUTIL_THR_MutexUnlock( &(Cli_Info->DevListMutex) );

	if( deviceType != NULL )
	{
		upnp_tests_free( deviceType );
	}

	if( friendlyName != NULL )
	{
		upnp_tests_free( friendlyName );
	}

	if( UDN != NULL )
	{
		upnp_tests_free( UDN );
	}

	if( baseURL != NULL )
	{
		upnp_tests_free( baseURL );
	}

	if( relURL != NULL )
	{
		upnp_tests_free( relURL );
	}

	if( ServiceId != NULL )
	{
		upnp_tests_free( ServiceId );
	}

	if( ControlURL != NULL )
	{
		upnp_tests_free( ControlURL );
	}

	if( EventURL != NULL )
	{
		upnp_tests_free( EventURL );
	}

	UPNP_TESTS_LOG_FN_EXIT(0);
	return ret;
}

/********************************************************************************
 * StateUpdate
 *
 * Description:
 *       Update a state table.  Called when an event is
 *       received.  Note: this function is NOT thread save.  It must be
 *       called from another function that has locked the global device list.
 *
 * Parameters:
 *   UDN     -- The UDN of the parent device.
 *   Service -- The service state table to update
 *   ChangedVariables -- DOM document representing the XML received
 *                       with the event
 *   State -- pointer to the state table for the Tv  service
 *            to update
 *
 ********************************************************************************/
static void StateUpdate(const char *UDN,
						int Service,
						SYSTEMUTIL_XML_Document_t ChangedVariables,
						const char **State )
{
	SYSTEMUTIL_XML_NodeList_t properties, variables;
	SYSTEMUTIL_XML_Element_t property, variable;

	uint32_t length = 0U, length1 = 0U;
	uint32_t i = 0U , j = 0U;
	char *tmpstate = NULL;

	UPNP_TESTS_LOG_FN_ENTRY("StateUpdate");

	/* Find all of the e:property tags in the document */
	properties = SYSTEMUTIL_XML_Document_getElementsByTagName( ChangedVariables, (uint8_t *) "e:property" );
	if( NULL != properties )
	{
		length = SYSTEMUTIL_XML_NodeList_length( properties );

		UPNP_TESTS_LOG_INFO(( "StateUpdate: length = %u",length));
		UPNP_TESTS_LOG_INFO(( "StateUpdate: VarCount[Service] = %u",VarCount[Service]));

		for( i = 0; i < length; i++ )  /* Loop through each property change found */
		{
			property = (SYSTEMUTIL_XML_Element_t) SYSTEMUTIL_XML_NodeList_item( properties, i );

			/* For each variable name in the state table, check if this is a corresponding property change */
			for( j = 0; j < VarCount[Service]; j++ )
			{
				variables = SYSTEMUTIL_XML_Document_getElementsByTagName( (SYSTEMUTIL_XML_Document_t) property, (uint8_t *) VarName[Service][j] );
				/* If a match is found, extract the value, and update the state table */
				if( variables )
				{
					length1 = SYSTEMUTIL_XML_NodeList_length( variables );
					if( length1 )
					{
						variable = (SYSTEMUTIL_XML_Element_t) SYSTEMUTIL_XML_NodeList_item( variables, 0U );
						tmpstate = SampleUtil_GetElementValue( variable );
						UPNP_TESTS_LOG_INFO(( "StateUpdate: tmpstate = %s",tmpstate));

						if( tmpstate != NULL )
						{
							(void)strncpy( (char *)(State[j]), tmpstate, strlen(tmpstate)+1U);
							UPNP_TESTS_LOG_INFO(( " Variable Name: %s New Value:'%s'", VarName[Service][j], State[j] ));
						}

						if( tmpstate != NULL )
						{
							upnp_tests_free( tmpstate );
						}
						tmpstate = NULL;
					}

					SYSTEMUTIL_XML_NodeList_free( variables );
					variables = NULL;
				}
			}
		}
		SYSTEMUTIL_XML_NodeList_free( properties );
	}

	UPNP_TESTS_LOG_FN_EXIT(UPNP_TEST_STATUS_OK);
	return;
}

/********************************************************************************
 * CtrlPointSendAction
 *
 * Description:
 *       Send an Action request to the specified service of a device.
 *
 * Parameters:
 *   service -- The service
 *   devnum -- The number of the device (order in the list,
 *             starting with 1)
 *   ReqServiceType -- the action's target service type
 *   actionname -- The name of the action
 *   param_name -- An array of parameter names
 *   param_val -- The corresponding parameter values
 *   param_count -- The number of parameters
 *
 ********************************************************************************/
uint32_t CtrlPointSendAction(Client_Info2 *Cli_Info,
							 int service,
							 int devnum,
							 char *ReqServiceType,
							 char *actionname,
							 char **param_name,
							 char **param_val,
							 int param_count,
							 SYSTEMUTIL_XML_Document_t *SoapRespNode )
{
	struct DeviceNode *devnode = Cli_Info->DevicesList;
	SYSTEMUTIL_XML_Document_t actionNode = NULL;
	uint32_t rc = UPNP_TEST_STATUS_OK;
	int param;

	UPNP_TESTS_LOG_FN_ENTRY("CtrlPointSendAction");

	(void)SYSTEMUTIL_THR_MutexLock( &(Cli_Info->DevListMutex));

	/* retrieve the element in the DevicesList of the client*/
	rc = CtrlPointGetDevice( devnum, &devnode );
	if( UPNP_TEST_STATUS_OK == rc )
	{
		if( 0 == param_count )
		{
			actionNode = UpnpMakeAction( actionname, ReqServiceType, 0, NULL );
		}
		else
		{
			for( param = 0; param < param_count; param++ )
			{
				rc = (uint32_t) UpnpAddToAction( &actionNode, actionname, ReqServiceType,param_name[param], param_val[param] );
				if( rc != UPNP_TEST_STATUS_OK )
				{
					UPNP_TESTS_LOG_ERROR(("ctrlpt: CtrlPointSendAction: Trying to add action param"));
					/*return -1;  TBD - BAD! leaves mutex locked */
				}
			}
		}

		rc = (uint32_t) UpnpSendAction( Cli_Info->Cli_Hnd, 30,
										devnode->device.RegService[service].ControlURL,
										ReqServiceType,
										NULL,
										actionNode,
										SoapRespNode);

		if( rc != UPNP_TEST_STATUS_OK )
		{
			UPNP_TESTS_LOG_ERROR(( "ctrlpt: UpnpSendAction -- %d", rc ));
			rc = UPNP_TEST_STATUS_ERROR;
		}
	}

	(void)SYSTEMUTIL_THR_MutexUnlock(&(Cli_Info->DevListMutex));

	if( actionNode != NULL )
	{
		SYSTEMUTIL_XML_Document_free( actionNode );
	}

	UPNP_TESTS_LOG_FN_EXIT(rc);
	return rc;
}

/********************************************************************************
 * CtrlPointSendAction
 *
 * Description:
 *       Send an Action request to the specified service of a device using the Extended API.
 *
 * Parameters:
 *   service -- The service
 *   devnum -- The number of the device (order in the list,
 *             starting with 1)
 *   ReqServiceType -- the action's target service type
 *   actionname -- The name of the action
 *   param_name -- An array of parameter names
 *   param_val -- The corresponding parameter values
 *   param_count -- The number of parameters
 *
 ********************************************************************************/
uint32_t CtrlPointSendActionExt(Client_Info2 *Cli_Info,
								int service,
								int devnum,
								char *ReqServiceType,
								char *actionname,
								char **param_name,
								char **param_val,
								int param_count,
								SYSTEMUTIL_XML_Document_t *SoapRespNode )
{
	struct DeviceNode *devnode = Cli_Info->DevicesList;
	SYSTEMUTIL_XML_Document_t actionNode = NULL;
	uint32_t rc = UPNP_TEST_STATUS_OK;
	int param;

	DOMString soapHeaderStr = (uint8_t *)"<soap:Header></soap:Header>";
	SYSTEMUTIL_XML_Document_t soapHeader = NULL;

	UPNP_TESTS_LOG_FN_ENTRY("CtrlPointSendActionExt");

	SYSTEMUTIL_XML_ParseBuffer( (const uint8_t *)soapHeaderStr, &soapHeader, g_UPNP_test_context );

	(void)SYSTEMUTIL_THR_MutexLock( &(Cli_Info->DevListMutex));

	/* retrieve the element in the DevicesList of the client*/
	rc = CtrlPointGetDevice( devnum, &devnode );
	if( UPNP_TEST_STATUS_OK == rc )
	{
		if( 0 == param_count )
		{
			actionNode = UpnpMakeAction( actionname, ReqServiceType, 0, NULL );
		}
		else
		{
			for( param = 0; param < param_count; param++ )
			{
				rc = (uint32_t) UpnpAddToAction( &actionNode, actionname, ReqServiceType,param_name[param], param_val[param] );
				if( rc != UPNP_TEST_STATUS_OK )
				{
					UPNP_TESTS_LOG_ERROR(("ctrlpt: CtrlPointSendAction: Trying to add action param"));
				}
			}
		}

		rc = (uint32_t) UpnpSendActionEx( Cli_Info->Cli_Hnd, 30,
				devnode->device.RegService[service].ControlURL,
				ReqServiceType,
				NULL,
				soapHeader,
				actionNode,
				SoapRespNode);

		if( rc != UPNP_TEST_STATUS_OK )
		{
			UPNP_TESTS_LOG_ERROR(( "ctrlpt: UpnpSendActionExt -- %d", rc ));
			rc = UPNP_TEST_STATUS_ERROR;
		}
	}

	(void)SYSTEMUTIL_THR_MutexUnlock(&(Cli_Info->DevListMutex));

	if( actionNode != NULL )
	{
		SYSTEMUTIL_XML_Document_free( soapHeader );
	}
	if( actionNode != NULL )
	{
		SYSTEMUTIL_XML_Document_free( actionNode );
	}

	UPNP_TESTS_LOG_FN_EXIT(rc);
	return rc;
}

/********************************************************************************
 * CtrlPointSendActionAsync
 *
 * Description:
 *       Send an Action Asynchronous request to the specified service of a device.
 *
 * Parameters:
 *   service -- The service
 *   devnum -- The number of the device (order in the list,
 *             starting with 1)
 *   ReqServiceType -- the action's target service type
 *   actionname -- The name of the action
 *   param_name -- An array of parameter names
 *   param_val -- The corresponding parameter values
 *   param_count -- The number of parameters
 *
 ********************************************************************************/
uint32_t CtrlPointSendActionAsync(Client_Info2 *Cli_Info,
								  int service,
								  int devnum,
								  char *ReqServiceType,
								  char *actionname,
								  char **param_name,
								  char **param_val,
								  int param_count,
								  Upnp_FunPtr Fun)
{
	struct DeviceNode *devnode = Cli_Info->DevicesList;
	SYSTEMUTIL_XML_Document_t actionNode = NULL;
	uint32_t rc = UPNP_TEST_STATUS_OK;
	int param;

	UPNP_TESTS_LOG_FN_ENTRY("CtrlPointSendActionAsync");

	(void)SYSTEMUTIL_THR_MutexLock( &(Cli_Info->DevListMutex));

	/* retrieve the element in the DevicesList of the client*/
	rc = CtrlPointGetDevice( devnum, &devnode );
	if( UPNP_TEST_STATUS_OK == rc )
	{
		if( 0 == param_count )
		{
			actionNode = UpnpMakeAction( actionname, ReqServiceType, 0, NULL );
		}
		else
		{
			for( param = 0; param < param_count; param++ )
			{
				 rc = (uint32_t) UpnpAddToAction( &actionNode, actionname, ReqServiceType,param_name[param], param_val[param] );
				if( rc != UPNP_TEST_STATUS_OK )
				{
					UPNP_TESTS_LOG_ERROR(("ctrlpt: CtrlPointSendAction: Trying to add action param"));
				}
			}
		}

        rc = (uint32_t)  UpnpSendActionAsync( Cli_Info->Cli_Hnd, 30, devnode->device.RegService[service].ControlURL, ReqServiceType, NULL, actionNode, Fun, (void *) Cli_Info);
		if( rc != UPNP_TEST_STATUS_OK )
		{
			UPNP_TESTS_LOG_ERROR(( "ctrlpt: UpnpSendActionAsync -- %d", rc ));
			rc = UPNP_TEST_STATUS_ERROR;
		}
	}

	(void)SYSTEMUTIL_THR_MutexUnlock(&(Cli_Info->DevListMutex));

	if( actionNode != NULL )
	{
		SYSTEMUTIL_XML_Document_free( actionNode );
	}

	UPNP_TESTS_LOG_FN_EXIT(rc);
	return rc;
}

/********************************************************************************
 * CtrlPointSendActionExtAsync
 *
 * Description:
 *       Send an Action Asynchronous request to the specified service of a device.
 *
 * Parameters:
 *   service -- The service
 *   devnum -- The number of the device (order in the list,
 *             starting with 1)
 *   ReqServiceType -- the action's target service type
 *   actionname -- The name of the action
 *   param_name -- An array of parameter names
 *   param_val -- The corresponding parameter values
 *   param_count -- The number of parameters
 *
 ********************************************************************************/
uint32_t CtrlPointSendActionExtAsync(Client_Info2 *Cli_Info,
									 int service,
									 int devnum,
									 char *ReqServiceType,
									 char *actionname,
									 char **param_name,
									 char **param_val,
									 int param_count,
									 Upnp_FunPtr Fun)
{
	struct DeviceNode *devnode = Cli_Info->DevicesList;
	SYSTEMUTIL_XML_Document_t actionNode = NULL;
	uint32_t rc = UPNP_TEST_STATUS_OK;
	int param;
	DOMString soapHeaderStr = (uint8_t *)"<soap:Header></soap:Header>";
	SYSTEMUTIL_XML_Document_t soapHeader = NULL;

	UPNP_TESTS_LOG_FN_ENTRY("CtrlPointSendActionExAsync");

	SYSTEMUTIL_XML_ParseBuffer( (const uint8_t *)soapHeaderStr, &soapHeader, g_UPNP_test_context );

	(void)SYSTEMUTIL_THR_MutexLock( &(Cli_Info->DevListMutex));

	/* retrieve the element in the DevicesList of the client*/
	rc = CtrlPointGetDevice( devnum, &devnode );
	if( UPNP_TEST_STATUS_OK == rc )
	{
		if( 0 == param_count )
		{
			actionNode = UpnpMakeAction( actionname, ReqServiceType, 0, NULL );
		}
		else
		{
			for( param = 0; param < param_count; param++ )
			{
				rc = (uint32_t) UpnpAddToAction( &actionNode, actionname, ReqServiceType,param_name[param], param_val[param] );
				if( rc != UPNP_TEST_STATUS_OK )
				{
					UPNP_TESTS_LOG_ERROR(("ctrlpt: CtrlPointSendAction: Trying to add action param"));
				}
			}
		}
		rc = (uint32_t)  UpnpSendActionExAsync( Cli_Info->Cli_Hnd, 30,
												devnode->device.RegService[service].ControlURL,
												ReqServiceType,
												NULL,
												soapHeader,
												actionNode,
												Fun,
												(void *) Cli_Info);

		if( rc != UPNP_TEST_STATUS_OK )
		{
			UPNP_TESTS_LOG_ERROR(( "ctrlpt: UpnpSendActionAsync -- %d", rc ));
			rc = UPNP_TEST_STATUS_ERROR;
		}
	}

	(void)SYSTEMUTIL_THR_MutexUnlock(&(Cli_Info->DevListMutex));

	if( actionNode != NULL )
	{
		SYSTEMUTIL_XML_Document_free( soapHeader );
	}
	if( actionNode != NULL )
	{
		SYSTEMUTIL_XML_Document_free( actionNode );
	}

	UPNP_TESTS_LOG_FN_EXIT(rc);
	return rc;
}

/********************************************************************************
 * CtrlPointGetDevice
 *
 * Description:
 *       Given a list number, returns the pointer to the device
 *       node at that position in the global device list.  Note
 *       that this function is not thread safe.  It must be called
 *       from a function that has locked the global device list.
 *
 * Parameters:
 *   devnum -- The number of the device (order in the list,
 *             starting with 1)
 *   devnode -- The output device node pointer
 *
 ********************************************************************************/
uint32_t CtrlPointGetDevice( int devnum, struct DeviceNode **devnode )
{
	int count = devnum;
	struct DeviceNode *tmpdevnode = NULL;

	DIAG_DECLARE_FUNCTION("CtrlPointGetDevice");

	if(count)
	{
		tmpdevnode = *devnode;
	}

	/* search for the deviceNode n� devnum in the DevicesList */
	while( --count && tmpdevnode )
	{
		tmpdevnode = tmpdevnode->next;
	}

	/* if device not found, send error code */
	if( !tmpdevnode )
	{
		UPNP_TESTS_LOG_ERROR(("ctrlpt: finding Device number -- %d", devnum));
		return UPNP_TEST_STATUS_ERROR;
	}

	*devnode = tmpdevnode;
	return UPNP_TEST_STATUS_OK;
}

/********************************************************************************
 * CtrlPointHandleEvent
 *
 * Description:
 *       Handle a UPnP event that was received.  Process the event and update
 *       the appropriate service state table.
 *
 * Parameters:
 *   sid -- The subscription id for the event
 *   eventkey -- The eventkey number for the event
 *   changes -- The DOM document representing the changes
 *
 ********************************************************************************/
int CtrlPointHandleEvent( Client_Info2 *Cli_Info, Upnp_SID sid, int evntkey, SYSTEMUTIL_XML_Document_t changes )
{
	struct DeviceNode *tmpdevnode;
	int service = 0, ret = 0;
	int deviceRank = 0;

	UPNP_TESTS_LOG_FN_ENTRY("CtrlPointHandleEvent");

	(void)SYSTEMUTIL_THR_MutexLock(&(Cli_Info->DevListMutex));

	tmpdevnode = Cli_Info->DevicesList;

	/* read through the list of already subscribed devices */
	while( tmpdevnode != NULL )
	{
		for( service = 0; service < SERVICE_SERVCOUNT; service++ )
		{
			/*checks for matching Sid */
			ret = strncmp( tmpdevnode->device.RegService[service].SID, sid, strlen(sid));
			if( ret ==  0 )
			{
				UPNP_TESTS_LOG_INFO(( "Received %s Event: %d for SID %s", RequiredServiceName[service], evntkey, sid ));
				StateUpdate( tmpdevnode->device.UDN, service, changes, (const char ** )&tmpdevnode->device.RegService[service].VariableStrVal );
				break;
			}
		}
		tmpdevnode = tmpdevnode->next;
		deviceRank ++;
	}

	(void)SYSTEMUTIL_THR_MutexUnlock(&(Cli_Info->DevListMutex));

	UPNP_TESTS_LOG_FN_EXIT(UPNP_TEST_STATUS_OK);
	return deviceRank;

}

/* This function does not currently support concurrent downloads
   The callback and vars declared next used to be local but caused issues when building for stbs. */
static sem_t end_download;

static uint8_t *xmlDocBuffer = NULL;

void CtrlPointXmldownloadCallback (int return_status, uint8_t *buffer, uint8_t *contentType, void * cookie);

void CtrlPointXmldownloadCallback (int return_status, uint8_t *buffer, uint8_t *contentType, void * cookie)
{
	xmlDocBuffer = SYSTEMUTIL_XML_CloneDOMString(buffer, g_UPNP_test_context);
	SYSTEMUTIL_XML_FreeDOMString (buffer, g_UPNP_test_context);
	SYSTEMUTIL_XML_FreeDOMString (contentType, g_UPNP_test_context);

	sem_post(&end_download);

	return;
}

/********************************************************************************
 * CtrlPointDownloadDescDoc
 *
 * Description:
 *       Function to download the description doc of a device, it is actually a
 *       workaround to use the async API, the only one allowing definition of
 *       the SYSTEMUTIL context in which the XML doc is allocated.
 *
 *
 ********************************************************************************/
int CtrlPointDownloadDescDoc(Client_Info2 *Cli_Info, const char *url, SYSTEMUTIL_XML_Document_t *doc)
{
	int ret = UPNP_E_SUCCESS;

	(void)sem_init(&end_download, 0, 1U);

	ret = UpnpDownloadUrlItemAsync(url, g_UPNP_test_context, (UpnpDownloadUrlItemAsyncCallback_t)&CtrlPointXmldownloadCallback, (void *) Cli_Info);
	if(ret != UPNP_E_SUCCESS)
	{
		return UPNP_TEST_STATUS_ERROR;
	}

	sem_wait(&end_download);

	SYSTEMUTIL_XML_ParseBuffer( xmlDocBuffer, doc, g_UPNP_test_context );
	SYSTEMUTIL_XML_FreeDOMString (xmlDocBuffer, g_UPNP_test_context);

	sem_destroy(&end_download);

	return UPNP_TEST_STATUS_OK;
}

/********************************************************************************
 * CtrlPointQueryVarStatus
 *
 * Description:
 *       Send an action request to the query the state of a var
 *       Uses a deprecated API
 *
 ********************************************************************************/
uint32_t CtrlPointQueryVarStatus( Client_Info2 *Cli_Info, int service, int devnum, char *ReqServiceType, char *varName, char **varStatus )
{
	struct DeviceNode *devnode = Cli_Info->DevicesList;
	uint32_t rc = UPNP_TEST_STATUS_OK;

	UPNP_TESTS_LOG_FN_ENTRY("CtrlPointQueryVarStatus");

	(void)SYSTEMUTIL_THR_MutexLock( &(Cli_Info->DevListMutex));

	/* retrieve the element in the DevicesList of the client*/
	rc = CtrlPointGetDevice( devnum, &devnode );
	if( UPNP_TEST_STATUS_OK == rc )
	{
		rc = (uint32_t) UpnpGetServiceVarStatus(Cli_Info->Cli_Hnd,
												devnode->device.RegService[service].ControlURL,
												varName,
												(uint8_t **)varStatus);

		if( rc != UPNP_TEST_STATUS_OK )
		{
			UPNP_TESTS_LOG_ERROR(( "ctrlpt: UpnpGetServiceVarStatus -- %d", rc ));
			rc = UPNP_TEST_STATUS_ERROR;
		}
	}

	(void)SYSTEMUTIL_THR_MutexUnlock(&(Cli_Info->DevListMutex));

	UPNP_TESTS_LOG_FN_EXIT(rc);
	return rc;
}

/********************************************************************************
 * CtrlPointQueryVarStatusAsync
 *
 * Description:
 *       Send an asynchronous action request to the query the state of a var
 *       Uses a deprecated API
 *
 *
 *
 ********************************************************************************/
uint32_t CtrlPointQueryVarStatusAsync( Client_Info2 *Cli_Info, int service, int devnum, char *ReqServiceType, char *varName, Upnp_FunPtr Fun)
{
	struct DeviceNode *devnode = Cli_Info->DevicesList;
	uint32_t rc = UPNP_TEST_STATUS_OK;

	UPNP_TESTS_LOG_FN_ENTRY("CtrlPointQueryVarStatusAsync");

	(void)SYSTEMUTIL_THR_MutexLock( &(Cli_Info->DevListMutex));

	/* retrieve the element in the DevicesList of the client*/
	rc = CtrlPointGetDevice( devnum, &devnode );
	if( UPNP_TEST_STATUS_OK == rc )
	{
		rc = (uint32_t) UpnpGetServiceVarStatusAsync(Cli_Info->Cli_Hnd,
								 	 	 	 	 	 devnode->device.RegService[service].ControlURL,
								 	 	 	 	 	 varName,
								 	 	 	 	 	 //GetCallBackFn(Cli_Info->Cli_Hnd),
								 	 	 	 	 	 Fun,
								 	 	 	 	 	 (void *)Cli_Info);

		if( rc != UPNP_TEST_STATUS_OK )
		{
			UPNP_TESTS_LOG_ERROR(( "ctrlpt: UpnpGetServiceVarStatus -- %d", rc ));
			rc = UPNP_TEST_STATUS_ERROR;
		}
	}

	(void)SYSTEMUTIL_THR_MutexUnlock(&(Cli_Info->DevListMutex));

	UPNP_TESTS_LOG_FN_EXIT(rc);
	return rc;
}

#endif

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

#include <ssdplib.h>
#include <upnpapi.h>
#include "use_case_2_main.h"
#include "client_helper.h"
#include "device_helper.h"
#include "../fifo_helper.h"

int receivedEvent = 0;
int Event_Received_Count = 0;

static Device_Info *g_Device_Struct[MAX_DEVICES];
static Client_Info2 *g_Client_Struct[MAX_CLIENTS];
static Upnp_FIFO *event_fifo = NULL;
static Upnp_FIFO *event_fifo2 = NULL;

extern Upnp_FunPtr GetCallBackFn(UpnpClient_Handle Hnd);
/********************************************************************************
 * init_g_Struct
 *
 * Description:
 *       set the global client and device structures
 *
 ********************************************************************************/
static void init_g_Struct(void)
{
	int i = 0;
	for (i = 0; i < MAX_DEVICES; i++)
	{
		g_Device_Struct[i]= NULL;
	}
	for (i = 0; i < MAX_CLIENTS; i++)
	{
		g_Client_Struct[i]= NULL;
	}
}

#define CALLBACK_STRATEGY_DO_NOTHING							0
#define CALLBACK_STRATEGY_ENQUEUE 								1
#define CALLBACK_STRATEGY_HANDLE_ACTIONS_AND_ENQUEUE 			2
#define CALLBACK_STRATEGY_HANDLE_SUBSCRIPTIONS_AND_ENQUEUE 		3
#define CALLBACK_STRATEGY_COUNT_UPNP_EVENT_AND_ENQUEUE  		4
#define CALLBACK_STRATEGY_ENQUEUE_BASED_ON_COOKIE		  		5
#define CALLBACK_STRATEGY_ANSWER_GETVAR_REQUESTS_AND_ENQUEUE	6

static int deviceCallbackStrategy = CALLBACK_STRATEGY_ENQUEUE;
static int clientCallbackStrategy = CALLBACK_STRATEGY_ENQUEUE;

/********************************************************************************
 * _DeviceCallbackEventHandler
 *
 * Description:
 *       Simply enqueues Event in the event fifo
 *
 ********************************************************************************/
static uint32_t DeviceCallbackEventHandler(Upnp_EventType EventType, void *Event, const void *Cookie) {

	uint32_t rc = UPNP_TEST_STATUS_OK;

	switch(deviceCallbackStrategy)
	{
	case CALLBACK_STRATEGY_ENQUEUE:
	{
		rc = enqueue_UPNP_Event(event_fifo, EventType, Event, Cookie);
		break;
	}
	case CALLBACK_STRATEGY_HANDLE_ACTIONS_AND_ENQUEUE:
	{
		if (EventType == UPNP_CONTROL_ACTION_REQUEST)
		{
			rc = (uint32_t) DeviceHandleActionRequest((Device_Info*)Cookie,(struct Upnp_Action_Request *)Event);
		}
		else
		{
			rc = enqueue_UPNP_Event(event_fifo, EventType, Event, Cookie);
		}
		break;
	}
	case CALLBACK_STRATEGY_HANDLE_SUBSCRIPTIONS_AND_ENQUEUE:
	{
		if (EventType == UPNP_EVENT_SUBSCRIPTION_REQUEST)
		{
			rc = DeviceAcceptSubscription( g_Device_Struct[0], (struct Upnp_Subscription_Request *) Event);
		}
		else
		{
			rc = enqueue_UPNP_Event(event_fifo, EventType, Event, Cookie);
		}
		break;
	}
	case CALLBACK_STRATEGY_ENQUEUE_BASED_ON_COOKIE:
	{
		if (Cookie == g_Device_Struct[0])
		{
			rc = enqueue_UPNP_Event(event_fifo, EventType, Event, Cookie);
		}
		else if (Cookie == g_Device_Struct[1])
		{
			rc = enqueue_UPNP_Event(event_fifo2, EventType, Event, Cookie);
		}
		break;
	}
	case CALLBACK_STRATEGY_ANSWER_GETVAR_REQUESTS_AND_ENQUEUE:
	{
		if (EventType == UPNP_CONTROL_GET_VAR_REQUEST)
		{
			char * returned_value = g_Device_Struct[0]->serv_table[SERVICE_CONTROL].VariableStrVal[0];
			((struct Upnp_State_Var_Request * )Event)->CurrentVal = upnp_tests_malloc(strlen(returned_value)+1U);
			strncpy((char *)((struct Upnp_State_Var_Request *)Event)->CurrentVal, returned_value, strlen(returned_value)+1U);
		}

		rc = enqueue_UPNP_Event(event_fifo, EventType, Event, Cookie);
		break;
	}
	case CALLBACK_STRATEGY_DO_NOTHING:
	default:
	{
		break;
	}
	}
	return rc;
}

/********************************************************************************
 * ClientCallbackEventHandler
 *
 * Description:
 *       Simply enqueues Event in the event fifo
 *
 ********************************************************************************/
static uint32_t ClientCallbackEventHandler(Upnp_EventType EventType, const void *Event, const void *Cookie) {

	uint32_t rc = UPNP_TEST_STATUS_OK;

	switch(clientCallbackStrategy)
	{
	case CALLBACK_STRATEGY_ENQUEUE:
	{
		rc = enqueue_UPNP_Event(event_fifo, EventType, Event, Cookie);
		break;
	}
	case CALLBACK_STRATEGY_COUNT_UPNP_EVENT_AND_ENQUEUE:
	{
		/* Only increment the count of Received Events, as we will receive quite a lot of them,
		 * enqueuing them in the fifo would overcome the UPnP test memory pool  */
		if (EventType == UPNP_EVENT_RECEIVED)
		{
			Event_Received_Count++;
		}
		else
		{
			rc = enqueue_UPNP_Event(event_fifo, EventType, Event, Cookie);
		}
		break;
	}
	case CALLBACK_STRATEGY_DO_NOTHING:
	default:
	{
		break;
	}
	}

	return rc;
}

/********************************************************************************
 * use_case_2_main
 * Nominal use case with One Client and One Device

   	STEP 1 - Device starts sending advertisement
    STEP 2 - Client searchs for the servicepicture service
	STEP 3 - download the xml description file of the device
	STEP 4 - Subscribe client to device using info from the downloaded xml file
    STEP 5 - Client sends action to the device using the servicepicture service
	STEP 6 - Device handles the action
	STEP 7 - Client sends unsubscription request using its SID

 ********************************************************************************/
void upnp_use_case_1_client_1_device(void)
{
	uint32_t rc = UPNP_TEST_STATUS_OK;
	char * ip_address = NULL;
	unsigned short port = 49153U;
	const char *device_ServiceTypes[] = { "urn:schemas-upnp-org:service:servicecontrol:1", "urn:schemas-upnp-org:service:servicepicture:1"};
	const char *device_ServiceTypes1[] = { "urn:schemas-upnp-org:service:servicepicture:1"};
	const char *device_DeviceTypes0[] = {"urn:schemas-upnp-org:device:servicedevice:1"};
	const char desc_doc_name[]="devicedesc.xml";
	const char desc_doc_filename[]="/NDS/config/devicedesc.xml";
	char xmlLocation[DESC_URL_SIZE];
    SYSTEMUTIL_XML_Document_t DescDoc = NULL;
    struct Handle_Info *HndInfo;
    struct Upnp_Subscription_Request *SubsEvent;
    struct Upnp_Event * e_event = NULL;
    int deviceRank = 0;
    struct Upnp_Action_Request *action_req_event = NULL;

    UPNP_TESTS_LOG_FN_ENTRY("upnp_use_case_1_client_1_device");
    printf("entering use case upnp_use_case_1_client_1_device\n");

    event_fifo = (Upnp_FIFO *)upnp_tests_malloc( sizeof (Upnp_FIFO) );
	memset(event_fifo,0,sizeof(Upnp_FIFO));

	rc = SYSTEMUTIL_THR_MutexInit(&(event_fifo->FIFOMutex),NULL,g_UPNP_test_context);
	ASSERT_TRUE(rc == SYSTEMUTIL_STATUS_OK );
	if (rc != SYSTEMUTIL_STATUS_OK )
	{
		printf("SYSTEMUTIL_THR_MutexInit FAILED");
		UPNP_TESTS_LOG_ERROR(("SYSTEMUTIL_THR_MutexInit FAILED"));
		return;
	}

    init_g_Struct();

	rc = UpnpInitializeStack();
	ASSERT_TRUE(rc == UPNP_TEST_STATUS_OK );

    rc = UpnpInit( ip_address);
	ASSERT_TRUE(rc == UPNP_TEST_STATUS_OK );
	if(UPNP_TEST_STATUS_OK != rc)
	{
		printf("UpnpInit FAILED with %d",rc);
		UPNP_TESTS_LOG_ERROR(("UpnpInit FAILED with %d",rc));
		return;
	}

	deviceCallbackStrategy = CALLBACK_STRATEGY_ENQUEUE;
	rc = Init_Device( 0, ip_address, &port, 2, device_ServiceTypes, device_DeviceTypes0[0], (Upnp_FunPtr)&DeviceCallbackEventHandler, desc_doc_name, desc_doc_filename);
	ASSERT_TRUE(rc == UPNP_TEST_STATUS_OK );
	if(UPNP_TEST_STATUS_OK != rc)
	{
		printf("Init_Device FAILED with %d",rc);
		UPNP_TESTS_LOG_ERROR(("Init_Device FAILED with %d",rc));
		return;
	}

	/* set the max subscriptions */
	rc = (uint32_t)UpnpSetMaxSubscriptions( g_Device_Struct[0]->Dev_Hnd, 10 );
	ASSERT_TRUE(rc == UPNP_TEST_STATUS_OK );
	if(UPNP_TEST_STATUS_OK != rc)
	{
		printf("error in UpnpSetMaxSubscriptions, rc = %d\n",rc);
		UPNP_TESTS_LOG_ERROR(("UpnpSetMaxSubscriptions FAILED with %d",rc));
		return;
	}

	/* set the max subscription Timeout */
	rc = (uint32_t) UpnpSetMaxSubscriptionTimeOut( g_Device_Struct[0]->Dev_Hnd, 70 );
	ASSERT_TRUE(rc == UPNP_TEST_STATUS_OK );
	if(UPNP_TEST_STATUS_OK != rc)
	{
		printf("error in UpnpSetMaxSubscriptionTimeOut, rc = %d\n",rc);
		UPNP_TESTS_LOG_ERROR(("UpnpSetMaxSubscriptionTimeOut FAILED with %d",rc));
		return;
	}

	clientCallbackStrategy = CALLBACK_STRATEGY_ENQUEUE;
	rc = Init_Client(0, ip_address, device_ServiceTypes1, device_DeviceTypes0, 1, (Upnp_FunPtr)&ClientCallbackEventHandler);
	ASSERT_TRUE(rc == UPNP_TEST_STATUS_OK );
	if(UPNP_TEST_STATUS_OK != rc)
	{
		printf("error in Init_Client, rc = %d\n",rc);
		UPNP_TESTS_LOG_ERROR(("Init_Client FAILED with %d",rc));
		return;
	}

	/* test the handle info functions  */
	rc = GetHandleInfo(g_Client_Struct[0]->Cli_Hnd, &HndInfo);
	ASSERT_TRUE(rc != -1);
	rc = PrintHandleInfo(g_Client_Struct[0]->Cli_Hnd);
	ASSERT_TRUE(rc == UPNP_TEST_STATUS_OK );

	/* STEP 1 - Device starts sending advertisement */
    rc = (uint32_t) UpnpSendAdvertisement(g_Device_Struct[0]->Dev_Hnd, 100 );
	ASSERT_TRUE(rc == UPNP_TEST_STATUS_OK );
    if( UPNP_TEST_STATUS_OK != rc)
    {
        UPNP_TESTS_LOG_ERROR(("device: UpnpSendAdvertisement FAILED with %d",rc));
        printf("device: UpnpSendAdvertisement FAILED with %d\n",rc);
    	return;
    }

    /* STEP 2 - Client searchs for the service from its search target */
    rc = (uint32_t) UpnpSearchAsync(g_Client_Struct[0]->Cli_Hnd, 5, g_Client_Struct[0]->Target_List[0]->targetService, (void *) g_Client_Struct[0]);
	ASSERT_TRUE(rc == UPNP_TEST_STATUS_OK );
	if (UPNP_TEST_STATUS_OK != rc)
	{
		UPNP_TESTS_LOG_ERROR(("ctrlpt: UpnpSearchAsync FAILED with %d",rc));
		printf("ctrlpt: UpnpSearchAsync FAILED with %d\n",rc);
		return;
	}

	/* Process the event fifo to ensure the search got results */
	rc = process_fifo(event_fifo, UPNP_DISCOVERY_SEARCH_RESULT, NULL, NULL, 10);
	ASSERT_TRUE(rc == UPNP_TEST_STATUS_OK );

    ip_address = UpnpGetServerIpAddress();

	snprintf(xmlLocation, DESC_URL_SIZE, "http://%s:%d/devicedesc.xml", ip_address, port);

	/* STEP 3 - download the xml description file of the device */
	rc = CtrlPointDownloadDescDoc(g_Client_Struct[0], xmlLocation, &DescDoc);
	ASSERT_TRUE(rc == UPNP_TEST_STATUS_OK );
	if( rc != UPNP_TEST_STATUS_OK )
	{
		UPNP_TESTS_LOG_ERROR(("ctrlpt: Error obtaining device description from %s -- error = %d", xmlLocation, rc));
		printf("ctrlpt: Error obtaining device description from %s -- error = %d\n", xmlLocation, rc);
	}

	/* STEP 4 - Subscribe client to device using info from the downloaded xml file */
	rc = CtrlPointAddDevice( g_Client_Struct[0], DescDoc, xmlLocation, 42000U );
	ASSERT_TRUE(rc == UPNP_TEST_STATUS_OK );

    SubsEvent = (struct Upnp_Subscription_Request *)upnp_tests_malloc( sizeof (struct Upnp_Subscription_Request));
    /* Process the fifo to ensure subscription was received, keep the Event data for further use */
    rc = process_fifo(event_fifo, UPNP_EVENT_SUBSCRIPTION_REQUEST, SubsEvent, NULL, 10);
	ASSERT_TRUE(rc == UPNP_TEST_STATUS_OK );

	rc = DeviceAcceptSubscription( g_Device_Struct[0], SubsEvent);
	ASSERT_TRUE(rc == UPNP_TEST_STATUS_OK );
	if(rc == UPNP_TEST_STATUS_ERROR)
	{
		UPNP_TESTS_LOG_WARN(("device: error with DeviceAcceptSubscription"));
		printf("device: DeviceAcceptSubscription FAILED\n");
	}

	e_event = (struct Upnp_Event *)upnp_tests_malloc(sizeof(struct Upnp_Event));
    /* Process the fifo to ensure subscription was accepted and that client receives events, process the Event data */
    rc = process_fifo(event_fifo, UPNP_EVENT_RECEIVED, e_event, NULL, 10);
	ASSERT_TRUE(rc == UPNP_TEST_STATUS_OK );

    deviceRank = CtrlPointHandleEvent( g_Client_Struct[0], e_event->Sid, e_event->EventKey, e_event->ChangedVariables );

    /* STEP 5 - Client sends action to the device */
    rc = CtrlPointSendActionAsync( g_Client_Struct[0], SERVICE_PICTURE, deviceRank, g_Client_Struct[0]->Target_List[0]->targetService ,"PictureEnabled", NULL, NULL,0,(Upnp_FunPtr)GetCallBackFn(g_Client_Struct[0]->Cli_Hnd));
	ASSERT_TRUE(rc == UPNP_TEST_STATUS_OK );
	if( rc != UPNP_TEST_STATUS_OK )
	{
		UPNP_TESTS_LOG_ERROR(("ctrlpt: Error sending action"));
		printf("ctrlpt: Error sending action\n");
	}

	action_req_event = (struct Upnp_Action_Request *)upnp_tests_malloc(sizeof(struct Upnp_Action_Request));
    /*Process the fifo to ensure action was received, keep the Event data for handling by the device*/
	rc = process_fifo(event_fifo, UPNP_CONTROL_ACTION_REQUEST, action_req_event, NULL, 10);
	ASSERT_TRUE(rc == UPNP_TEST_STATUS_OK );

	if (action_req_event->ActionResult != SYSTEMUTIL_XML_DOC_ILLEGAL_VALUE)
	{
		SYSTEMUTIL_XML_Document_free(action_req_event->ActionResult);
		action_req_event->ActionResult = NULL;
	}

	/*STEP 6 - Device handles the action*/
	rc = (uint32_t) DeviceHandleActionRequest(g_Device_Struct[0],action_req_event);
	ASSERT_TRUE(rc == UPNP_TEST_STATUS_OK );
	if( rc != UPNP_TEST_STATUS_OK )
	{
		UPNP_TESTS_LOG_ERROR(("device: DeviceHandleActionRequest FAILED, %d", rc));
	}

    /*Process the fifo to ensure subscription was accepted and that client receives events, process the Event data*/
    rc = process_fifo(event_fifo, UPNP_CONTROL_ACTION_COMPLETE, NULL, NULL, 10);
	ASSERT_TRUE(rc == UPNP_TEST_STATUS_OK );

	/*STEP 7 - Client sends unsubscription request using its SID*/
	rc = UpnpUnSubscribe(g_Client_Struct[0]->Cli_Hnd, e_event->Sid);
	ASSERT_TRUE(rc == UPNP_TEST_STATUS_OK );
	if( rc != UPNP_TEST_STATUS_OK )
	{
		UPNP_TESTS_LOG_ERROR(("ctrlpt: Error unsubscribing : %d", rc));
		printf("ctrlpt: Error unsubscribing : %d\n", rc);
	}

	rc = UpnpUnRegisterRootDevice(g_Device_Struct[0]->Dev_Hnd);
	ASSERT_TRUE(rc == UPNP_TEST_STATUS_OK );
    if(rc != UPNP_TEST_STATUS_OK)
	{
		printf("use_case_main: Error in UpnpUnRegisterRootDevice, retCode = %d\n",rc);
	}

	rc = UpnpUnRegisterClient(g_Client_Struct[0]->Cli_Hnd);
	ASSERT_TRUE(rc == UPNP_TEST_STATUS_OK );
    if(rc != UPNP_TEST_STATUS_OK)
	{
		printf("use_case_main: Error in UpnpUnRegisterClient, retCode = %d\n",rc);
	}

    rc = (uint32_t) UpnpFinish();
	ASSERT_TRUE(rc == UPNP_TEST_STATUS_OK );
    if(rc != UPNP_TEST_STATUS_OK)
    {
    	printf("use_case_main: Error in UpnpFinish, retCode = %d\n",rc);
    }

	rc = UpnpTerminateStack();
	ASSERT_TRUE(rc == UPNP_TEST_STATUS_OK );

    /*Clean up structures*/
    Device_destroy_g_Device_Struct();
	Ctrlpt_destroy_g_Client_Struct();

	if (DescDoc != SYSTEMUTIL_XML_DOC_ILLEGAL_VALUE)
	{
		SYSTEMUTIL_XML_Document_free(DescDoc);
	}

    upnp_tests_free(SubsEvent->UDN);
    upnp_tests_free(SubsEvent->ServiceId);
    upnp_tests_free(SubsEvent);

    if (e_event->ChangedVariables != SYSTEMUTIL_XML_DOC_ILLEGAL_VALUE)
    {
    	SYSTEMUTIL_XML_Document_free(e_event->ChangedVariables);
    }

    upnp_tests_free(e_event);

	if (action_req_event->ActionRequest != SYSTEMUTIL_XML_DOC_ILLEGAL_VALUE)
	{
		SYSTEMUTIL_XML_Document_free(action_req_event->ActionRequest);
	}

	if (action_req_event->SoapHeader != SYSTEMUTIL_XML_DOC_ILLEGAL_VALUE)
	{
		SYSTEMUTIL_XML_Document_free(action_req_event->SoapHeader);
	}

	upnp_tests_free(action_req_event);

	free_UPNP_fifo(event_fifo);

    UPNP_TESTS_LOG_FN_EXIT(0);
    printf("exiting use case upnp_use_case_1_client_1_device\n");
    return;
}

/********************************************************************************
 * upnp_use_case_2_clients_1_device
 * Nominal use case with Two Clients and One Device

	STEP 1 - Device starts sending advertisement
	STEP 2 - Client 1 searchs for the service from its search target
	STEP 2 Bis - Client 2 searchs for the service from its search target
	STEP 3 - download the xml description file of the device
	STEP 4 - Subscribe client 1 to device using info from the downloaded xml file
	STEP 4 Bis - Subscribe client 2 to device using info from the downloaded xml file
	STEP 5 - Client 1 sends action to the device
	STEP 6 - Device handles the action from client 1
	STEP 5 Bis - Client 2 sends action to the device
	STEP 6 - Device handles the action from client 2
	STEP 7 - Client 1 sends unsubscription request using its SID
	STEP 7 Bis - Client 2 sends unsubscription request using its SID

 ********************************************************************************/
void upnp_use_case_2_clients_1_device(void)
{
	uint32_t rc = UPNP_TEST_STATUS_OK;
	char * ip_address = NULL;
	unsigned short port = 49153U;
	const char *device_ServiceTypes[] = { "urn:schemas-upnp-org:service:servicecontrol:1", "urn:schemas-upnp-org:service:servicepicture:1"};
	const char *device_ServiceTypes0[] = {"urn:schemas-upnp-org:service:servicepicture:1"};
	const char *device_ServiceTypes1[] = {"urn:schemas-upnp-org:service:servicecontrol:1"};
	const char *device_DeviceTypes0[] = {"urn:schemas-upnp-org:device:servicedevice:1"};
	char desc_doc_name[]="devicedesc.xml";
	char desc_doc_filename[]="/NDS/config/devicedesc.xml";
    SYSTEMUTIL_XML_Document_t DescDoc = NULL;
    struct Upnp_Subscription_Request *SubsEvent, *SubsEvent2 ;
	char xmlLocation[DESC_URL_SIZE];
	struct Upnp_Event * e_event = NULL, * e_event2 = NULL;
	int deviceRank = 0;
	int deviceRank2 = 0;
	struct Upnp_Action_Request *action_req_event = NULL, *action_req_event2 = NULL;

    UPNP_TESTS_LOG_FN_ENTRY("upnp_use_case_2_clients_1_device");
    printf("entering use case upnp_use_case_2_clients_1_device\n");

    event_fifo = (Upnp_FIFO *)upnp_tests_malloc( sizeof (Upnp_FIFO) );
	memset(event_fifo,0,sizeof(Upnp_FIFO));

	rc = SYSTEMUTIL_THR_MutexInit(&(event_fifo->FIFOMutex),NULL,g_UPNP_test_context);
	ASSERT_TRUE(rc == SYSTEMUTIL_STATUS_OK );
	if (rc != SYSTEMUTIL_STATUS_OK )
	{
		printf("upnp_use_case_2_clients_1_device: SYSTEMUTIL_THR_MutexInit FAILED\n");
		UPNP_TESTS_LOG_ERROR(("upnp_use_case_2_clients_1_device: SYSTEMUTIL_THR_MutexInit FAILED"));
		return;
	}

    init_g_Struct();

	rc = UpnpInitializeStack();
	ASSERT_TRUE(rc == UPNP_TEST_STATUS_OK );

    rc = UpnpInit( ip_address);
	ASSERT_TRUE(rc == UPNP_TEST_STATUS_OK );
	if(UPNP_TEST_STATUS_OK != rc)
	{
		printf("error in upnpinit, rc = %d\n",rc);
		UPNP_TESTS_LOG_ERROR(("UpnpInit FAILED with %d",rc));
		return;
	}

	deviceCallbackStrategy = CALLBACK_STRATEGY_ENQUEUE;
	rc = Init_Device( 0, ip_address, &port, 2, device_ServiceTypes, device_DeviceTypes0[0], (Upnp_FunPtr)&DeviceCallbackEventHandler, desc_doc_name, desc_doc_filename);
	ASSERT_TRUE(rc == UPNP_TEST_STATUS_OK );
	if(UPNP_TEST_STATUS_OK != rc)
	{
		printf("error in Init_Device, rc = %d\n",rc);
		UPNP_TESTS_LOG_ERROR(("Init_Device FAILED with %d",rc));
		return;
	}

	/* set the max subscriptions */
	rc = (uint32_t)UpnpSetMaxSubscriptions( g_Device_Struct[0]->Dev_Hnd, 10 );
	ASSERT_TRUE(rc == UPNP_TEST_STATUS_OK );
	if(UPNP_TEST_STATUS_OK != rc)
	{
		printf("error in UpnpSetMaxSubscriptions, rc = %d\n",rc);
		UPNP_TESTS_LOG_ERROR(("UpnpSetMaxSubscriptions FAILED with %d",rc));
		return;
	}

	/* set the max subscription Timeout */
	rc = (uint32_t) UpnpSetMaxSubscriptionTimeOut( g_Device_Struct[0]->Dev_Hnd, 70 );
	ASSERT_TRUE(rc == UPNP_TEST_STATUS_OK );
	if(UPNP_TEST_STATUS_OK != rc)
	{
		printf("error in UpnpSetMaxSubscriptionTimeOut, rc = %d\n",rc);
		UPNP_TESTS_LOG_ERROR(("UpnpSetMaxSubscriptionTimeOut FAILED with %d",rc));
		return;
	}

	clientCallbackStrategy = CALLBACK_STRATEGY_ENQUEUE;
	rc = Init_Client(0, ip_address, device_ServiceTypes0, device_DeviceTypes0, 1, (Upnp_FunPtr)&ClientCallbackEventHandler);
	ASSERT_TRUE(rc == UPNP_TEST_STATUS_OK );
	if(UPNP_TEST_STATUS_OK != rc)
	{
		printf("error in Init_Client, rc = %d\n",rc);
		UPNP_TESTS_LOG_ERROR(("Init_Client FAILED with %d",rc));
		return;
	}

	rc = Init_Client(1, ip_address, device_ServiceTypes1, device_DeviceTypes0, 1, (Upnp_FunPtr)&ClientCallbackEventHandler);
	ASSERT_TRUE(rc == UPNP_TEST_STATUS_OK );
	if(UPNP_TEST_STATUS_OK != rc)
	{
		printf("error in Init_Client, rc = %d\n",rc);
		UPNP_TESTS_LOG_ERROR(("Init_Client FAILED with %d",rc));
		return;
	}


	/* 	STEP 1 - Device starts sending advertisement*/
    rc = (uint32_t) UpnpSendAdvertisement(g_Device_Struct[0]->Dev_Hnd, 100 );
	ASSERT_TRUE(rc == UPNP_TEST_STATUS_OK );
    if( UPNP_TEST_STATUS_OK != rc)
    {
        UPNP_TESTS_LOG_ERROR(("device: UpnpSendAdvertisement FAILED with %d",rc));
        printf("device: UpnpSendAdvertisement FAILED with %d\n",rc);
    	return;
    }

    /* STEP 2 - Client 1 searchs for the service from its search target*/
    rc = (uint32_t) UpnpSearchAsync(g_Client_Struct[0]->Cli_Hnd, 5, g_Client_Struct[0]->Target_List[0]->targetService, (void *) g_Client_Struct[0]);
	ASSERT_TRUE(rc == UPNP_TEST_STATUS_OK );
	if (UPNP_TEST_STATUS_OK != rc)
	{
		UPNP_TESTS_LOG_ERROR(("ctrlpt: UpnpSearchAsync FAILED with %d",rc));
		printf("ctrlpt: UpnpSearchAsync FAILED with %d\n",rc);
		return;
	}
	/*Process the fifo to ensure the research got results*/
	rc = process_fifo(event_fifo, UPNP_DISCOVERY_SEARCH_RESULT, NULL, NULL, 10);
	ASSERT_TRUE(rc == UPNP_TEST_STATUS_OK );

    /* STEP 2 Bis - Client 2 searchs for the service from its search target*/
    rc = (uint32_t) UpnpSearchAsync(g_Client_Struct[1]->Cli_Hnd, 5, g_Client_Struct[0]->Target_List[0]->targetService, (void *) g_Client_Struct[0]);
	ASSERT_TRUE(rc == UPNP_TEST_STATUS_OK );
	if (UPNP_TEST_STATUS_OK != rc)
	{
		UPNP_TESTS_LOG_ERROR(("ctrlpt: UpnpSearchAsync FAILED with %d",rc));
		printf("ctrlpt: UpnpSearchAsync FAILED with %d\n",rc);
		return;
	}

	/*Process the fifo to ensure the research got results*/
	rc = process_fifo(event_fifo, UPNP_DISCOVERY_SEARCH_RESULT, NULL, NULL, 10);
	ASSERT_TRUE(rc == UPNP_TEST_STATUS_OK );

 	ip_address = UpnpGetServerIpAddress();
	snprintf(xmlLocation, DESC_URL_SIZE, "http://%s:%d/devicedesc.xml", ip_address, port);

	/*STEP 3 - download the xml description file of the device*/
	rc = CtrlPointDownloadDescDoc(g_Client_Struct[0], xmlLocation, &DescDoc);
	ASSERT_TRUE(rc == UPNP_TEST_STATUS_OK );
	if( rc != UPNP_TEST_STATUS_OK )
	{
		UPNP_TESTS_LOG_ERROR(("ctrlpt: Error obtaining device description from %s -- error = %d", xmlLocation, rc));
		printf("ctrlpt: Error obtaining device description from %s -- error = %d\n", xmlLocation, rc);
	}

	/*	STEP 4 - Subscribe client 1 to device using info from the downloaded xml file*/
	rc = CtrlPointAddDevice( g_Client_Struct[0], DescDoc,xmlLocation, 42000U );
	ASSERT_TRUE(rc == UPNP_TEST_STATUS_OK );

    SubsEvent = (struct Upnp_Subscription_Request *)upnp_tests_malloc( sizeof (struct Upnp_Subscription_Request));
    /*Process the fifo to ensure subscription was received, keep the Event data for further use*/
    rc = process_fifo(event_fifo, UPNP_EVENT_SUBSCRIPTION_REQUEST, SubsEvent, NULL, 10);
	ASSERT_TRUE(rc == UPNP_TEST_STATUS_OK );

    rc = DeviceAcceptSubscription( g_Device_Struct[0], (struct Upnp_Subscription_Request *) SubsEvent);
	ASSERT_TRUE(rc == UPNP_TEST_STATUS_OK );
	if(rc == UPNP_TEST_STATUS_ERROR)
	{
		UPNP_TESTS_LOG_WARN(("device: error with DeviceAcceptSubscription"));
		printf("device: DeviceAcceptSubscription FAILED\n");
	}

	e_event = (struct Upnp_Event *)upnp_tests_malloc(sizeof(struct Upnp_Event));
    /*Process the fifo to ensure subscription was accepted and that client 1 receives events, process the Event data*/
	rc = process_fifo(event_fifo, UPNP_EVENT_RECEIVED, e_event, NULL, 10);
	ASSERT_TRUE(rc == UPNP_TEST_STATUS_OK );

	deviceRank = CtrlPointHandleEvent( g_Client_Struct[0], e_event->Sid, e_event->EventKey, e_event->ChangedVariables );

	/*	STEP 4 Bis - Subscribe client 2 to device using info from the downloaded xml file*/
	rc = CtrlPointAddDevice( g_Client_Struct[1], DescDoc,xmlLocation, 42000U );
	ASSERT_TRUE(rc == UPNP_TEST_STATUS_OK );

    SubsEvent2 = (struct Upnp_Subscription_Request *)upnp_tests_malloc( sizeof (struct Upnp_Subscription_Request));
    /*Process the fifo to ensure subscription was received, keep the Event data for further use*/
    rc = process_fifo(event_fifo, UPNP_EVENT_SUBSCRIPTION_REQUEST, SubsEvent2, NULL, 10);
	ASSERT_TRUE(rc == UPNP_TEST_STATUS_OK );

    rc = DeviceAcceptSubscription( g_Device_Struct[0], (struct Upnp_Subscription_Request *) SubsEvent2);
	ASSERT_TRUE(rc == UPNP_TEST_STATUS_OK );
	if(rc == UPNP_TEST_STATUS_ERROR)
	{
		UPNP_TESTS_LOG_WARN(("device: error with DeviceAcceptSubscription"));
		printf("device: DeviceAcceptSubscription FAILED\n");
	}

	e_event2 = (struct Upnp_Event *)upnp_tests_malloc(sizeof(struct Upnp_Event));
    /*Process the fifo to ensure subscription was accepted and that client 1 receives events, process the Event data*/
	rc = process_fifo(event_fifo, UPNP_EVENT_RECEIVED, e_event2, NULL, 10);
	ASSERT_TRUE(rc == UPNP_TEST_STATUS_OK );

	deviceRank2 = CtrlPointHandleEvent( g_Client_Struct[1], e_event2->Sid, e_event2->EventKey, e_event2->ChangedVariables );

    /*STEP 5 - Client 1 sends action to the device*/
    rc = CtrlPointSendActionAsync( g_Client_Struct[0], SERVICE_PICTURE, deviceRank, g_Client_Struct[0]->Target_List[0]->targetService ,"PictureEnabled", NULL, NULL,0,(Upnp_FunPtr) ClientCallbackEventHandler );
	ASSERT_TRUE(rc == UPNP_TEST_STATUS_OK );
	if( rc != UPNP_TEST_STATUS_OK )
	{
		UPNP_TESTS_LOG_ERROR(("ctrlpt: Error sending action"));
		printf("ctrlpt: Error sending action\n");
	}

	action_req_event = (struct Upnp_Action_Request *)upnp_tests_malloc(sizeof(struct Upnp_Action_Request));
    /*Process the fifo to ensure action was received, keep the Event data for handling by the device*/
	rc = process_fifo(event_fifo, UPNP_CONTROL_ACTION_REQUEST, action_req_event, NULL, 10);
	ASSERT_TRUE(rc == UPNP_TEST_STATUS_OK );

	/*STEP 6 - Device handles the action from client 1*/
	rc = (uint32_t) DeviceHandleActionRequest(g_Device_Struct[0],action_req_event);
	ASSERT_TRUE(rc == UPNP_TEST_STATUS_OK );
	if( rc != UPNP_TEST_STATUS_OK )
	{
		UPNP_TESTS_LOG_ERROR(("device: DeviceHandleActionRequest FAILED, %d", rc));
		printf("device: DeviceHandleActionRequest FAILED, %d\n", rc);
	}

    /*STEP 5 Bis - Client 2 sends action to the device*/
	rc = CtrlPointSendActionExtAsync( g_Client_Struct[1], SERVICE_CONTROL, deviceRank2, g_Client_Struct[1]->Target_List[0]->targetService ,"PowerOn", NULL, NULL,0,(Upnp_FunPtr) ClientCallbackEventHandler );
	ASSERT_TRUE(rc == UPNP_TEST_STATUS_OK );
	if( rc != UPNP_TEST_STATUS_OK )
	{
		UPNP_TESTS_LOG_ERROR(("ctrlpt: Error sending action"));
		printf("ctrlpt: Error sending action\n");
	}

	action_req_event2 = (struct Upnp_Action_Request *)upnp_tests_malloc(sizeof(struct Upnp_Action_Request));
	memset(action_req_event2, 0, sizeof(struct Upnp_Action_Request));
    /*Process the fifo to ensure action was received, keep the Event data for handling by the device*/
	rc = process_fifo(event_fifo, UPNP_CONTROL_ACTION_REQUEST, action_req_event2, NULL, 10);
	ASSERT_TRUE(rc == UPNP_TEST_STATUS_OK );

	/*STEP 6 - Device handles the action from client 2*/
	rc = (uint32_t) DeviceHandleActionRequest(g_Device_Struct[0],action_req_event2);
	ASSERT_TRUE(rc == UPNP_TEST_STATUS_OK );
	if( rc != UPNP_TEST_STATUS_OK )
	{
		UPNP_TESTS_LOG_ERROR(("device: DeviceHandleActionRequest FAILED, %d", rc));
		printf("device: DeviceHandleActionRequest FAILED, %d\n", rc);
	}

	/*STEP 7 - Client 1 sends unsubscription request using its SID*/
	rc = UpnpUnSubscribe(g_Client_Struct[0]->Cli_Hnd, e_event->Sid);
	ASSERT_TRUE(rc == UPNP_TEST_STATUS_OK );
	if( rc != UPNP_TEST_STATUS_OK )
	{
		UPNP_TESTS_LOG_ERROR(("ctrlpt: Error unsubscribing : %d", rc));
		printf("ctrlpt: Error unsubscribing : %d\n", rc);
	}

	/*STEP 7 Bis - Client 2 sends unsubscription request using its SID*/
	rc = UpnpUnSubscribe(g_Client_Struct[1]->Cli_Hnd, e_event2->Sid);
	ASSERT_TRUE(rc == UPNP_TEST_STATUS_OK );
	if( rc != UPNP_TEST_STATUS_OK )
	{
		UPNP_TESTS_LOG_ERROR(("ctrlpt: Error unsubscribing : %d", rc));
		printf("ctrlpt: Error unsubscribing : %d\n", rc);
	}

	rc = UpnpUnRegisterRootDevice(g_Device_Struct[0]->Dev_Hnd);
	ASSERT_TRUE(rc == UPNP_TEST_STATUS_OK );
    if(rc != UPNP_TEST_STATUS_OK)
	{
		printf("use_case_main: Error in UpnpUnRegisterRootDevice, retCode = %d\n",rc);
	}

	rc = UpnpUnRegisterClient(g_Client_Struct[0]->Cli_Hnd);
	ASSERT_TRUE(rc == UPNP_TEST_STATUS_OK );
    if(rc != UPNP_TEST_STATUS_OK)
	{
		printf("use_case_main: Error in UpnpUnRegisterClient, retCode = %d\n",rc);
	}

    rc = UpnpUnRegisterClient(g_Client_Struct[1]->Cli_Hnd);
	ASSERT_TRUE(rc == UPNP_TEST_STATUS_OK );
	if(rc != UPNP_TEST_STATUS_OK)
	{
		printf("use_case_main: Error in UpnpUnRegisterClient, retCode = %d\n",rc);
	}

    rc = (uint32_t) UpnpFinish();
	ASSERT_TRUE(rc == UPNP_TEST_STATUS_OK );
    if(rc != UPNP_TEST_STATUS_OK)
    {
    	printf("use_case_main: Error in UpnpFinish, retCode = %d\n",rc);
    }

	rc = UpnpTerminateStack();
	ASSERT_TRUE(rc == UPNP_TEST_STATUS_OK );

    /*Clean up structures*/
    Device_destroy_g_Device_Struct();
	Ctrlpt_destroy_g_Client_Struct();

	if (DescDoc != SYSTEMUTIL_XML_DOC_ILLEGAL_VALUE)
	{
		SYSTEMUTIL_XML_Document_free(DescDoc);
	}

	upnp_tests_free(SubsEvent->UDN);
	upnp_tests_free(SubsEvent->ServiceId);
	upnp_tests_free(SubsEvent);

	upnp_tests_free(SubsEvent2->UDN);
	upnp_tests_free(SubsEvent2->ServiceId);
	upnp_tests_free(SubsEvent2);

	if (e_event->ChangedVariables != SYSTEMUTIL_XML_DOC_ILLEGAL_VALUE)
	{
		SYSTEMUTIL_XML_Document_free(e_event->ChangedVariables);
	}
	upnp_tests_free(e_event);

	if (e_event2->ChangedVariables != SYSTEMUTIL_XML_DOC_ILLEGAL_VALUE)
	{
		SYSTEMUTIL_XML_Document_free(e_event2->ChangedVariables);
	}
	upnp_tests_free(e_event2);

	if (action_req_event->ActionRequest != SYSTEMUTIL_XML_DOC_ILLEGAL_VALUE)
	{
		SYSTEMUTIL_XML_Document_free(action_req_event->ActionRequest);
	}

	if (action_req_event->SoapHeader != SYSTEMUTIL_XML_DOC_ILLEGAL_VALUE)
	{
		SYSTEMUTIL_XML_Document_free(action_req_event->SoapHeader);
	}
	upnp_tests_free(action_req_event);

	if (action_req_event2->ActionRequest != SYSTEMUTIL_XML_DOC_ILLEGAL_VALUE)
	{
		SYSTEMUTIL_XML_Document_free(action_req_event2->ActionRequest);
	}

	if (action_req_event2->SoapHeader != SYSTEMUTIL_XML_DOC_ILLEGAL_VALUE)
	{
		SYSTEMUTIL_XML_Document_free(action_req_event2->SoapHeader);
	}
	upnp_tests_free(action_req_event2);

	free_UPNP_fifo(event_fifo);

    UPNP_TESTS_LOG_FN_EXIT(0);
    printf("exiting use case upnp_use_case_2_clients_1_device\n");
    return;
}

/********************************************************************************
 * upnp_use_case_bad_SID
 * Testing the BAD SID error codes for client side functions

   	STEP 1 - Device starts sending advertisement
    STEP 2 - Client searchs for the servicepicture service
	STEP 3 - download the xml description file of the device
	STEP 4 - Subscribe client to device using info from the downloaded xml file
    STEP 5 - Client sends synchrounous subscription renewal request using a bad SID
    STEP 5 Bis - Client sends synchrounous subscription renewal request
	STEP 6 - Client sends asynchrounous subscription renewal request using a bad SID
	STEP 6 Bis - Client sends asynchrounous subscription renewal request
	STEP 7 - Client sends unsubscription request using a bad SID
	STEP 7 Bis - Client sends asynchrounous unsubscription request using random SID
	STEP 7 Ter - Client sends unsubscription request using its SID

 ********************************************************************************/
void upnp_use_case_bad_SID(void)
{
	uint32_t rc = UPNP_TEST_STATUS_OK;
	const char * ip_address = NULL;
	unsigned short port = 49153U;
	const char *device_ServiceTypes[] = { "urn:schemas-upnp-org:service:servicecontrol:1", "urn:schemas-upnp-org:service:servicepicture:1"};
	const char *device_ServiceTypes0[] = {"urn:schemas-upnp-org:service:servicepicture:1"};
	const char *device_DeviceTypes0[] = {"urn:schemas-upnp-org:device:servicedevice:1"};
	char RandomSubsID[44] = "abd98a26-8d11-4ea5-a934-fde4a0b22de3";
	char desc_doc_name[]="devicedesc.xml";
	char desc_doc_filename[]="/NDS/config/devicedesc.xml";
    SYSTEMUTIL_XML_Document_t DescDoc = NULL;
	struct Upnp_Subscription_Request *SubsEvent;
	struct Upnp_Event * e_event = NULL;
	int TimeoutFromRenewal = 0;
	struct Upnp_Event_Subscribe *RenewCompleteEvent = NULL;
	struct Upnp_Event_Subscribe *UnsubscribeEvent = NULL;
	char xmlLocation[DESC_URL_SIZE];

    UPNP_TESTS_LOG_FN_ENTRY("upnp_use_case_bad_SID");
    printf("entering use case upnp_use_case_bad_SID\n");

    event_fifo = (Upnp_FIFO *)upnp_tests_malloc( sizeof (Upnp_FIFO) );
	memset(event_fifo,0,sizeof(Upnp_FIFO));

	rc = SYSTEMUTIL_THR_MutexInit(&(event_fifo->FIFOMutex),NULL,g_UPNP_test_context);
	ASSERT_TRUE(rc == SYSTEMUTIL_STATUS_OK );
	if (rc != SYSTEMUTIL_STATUS_OK )
	{
		UPNP_TESTS_LOG_ERROR(("upnp_use_case_bad_SID: SYSTEMUTIL_THR_MutexInit FAILED"));
		printf("upnp_use_case_bad_SID: SYSTEMUTIL_THR_MutexInit FAILED\n");
		return;
	}

    init_g_Struct();

	rc = UpnpInitializeStack();
	ASSERT_TRUE(rc == UPNP_TEST_STATUS_OK );

    rc = UpnpInit( ip_address);
	ASSERT_TRUE(rc == UPNP_TEST_STATUS_OK );
	if(UPNP_TEST_STATUS_OK != rc)
	{
		printf("error in upnpinit, rc = %d\n",rc);
		UPNP_TESTS_LOG_ERROR(("UpnpInit FAILED with %d",rc));
		return;
	}

	deviceCallbackStrategy = CALLBACK_STRATEGY_ENQUEUE;
	rc = Init_Device( 0, ip_address, &port, 2, device_ServiceTypes, device_DeviceTypes0[0], (Upnp_FunPtr)&DeviceCallbackEventHandler, desc_doc_name, desc_doc_filename);
	ASSERT_TRUE(rc == UPNP_TEST_STATUS_OK );
	if(UPNP_TEST_STATUS_OK != rc)
	{
		printf("error in Init_Device, rc = %d\n",rc);
		UPNP_TESTS_LOG_ERROR(("Init_Device FAILED with %d",rc));
		return;
	}

	/* set the max subscriptions */
	rc = (uint32_t)UpnpSetMaxSubscriptions( g_Device_Struct[0]->Dev_Hnd, 10 );
	ASSERT_TRUE(rc == UPNP_TEST_STATUS_OK );
	if(UPNP_TEST_STATUS_OK != rc)
	{
		printf("error in UpnpSetMaxSubscriptions, rc = %d\n",rc);
		UPNP_TESTS_LOG_ERROR(("UpnpSetMaxSubscriptions FAILED with %d",rc));
		return;
	}

	/* set the max subscription Timeout */
	rc = (uint32_t) UpnpSetMaxSubscriptionTimeOut( g_Device_Struct[0]->Dev_Hnd, 70 );
	ASSERT_TRUE(rc == UPNP_TEST_STATUS_OK );
	if(UPNP_TEST_STATUS_OK != rc)
	{
		printf("error in UpnpSetMaxSubscriptionTimeOut, rc = %d\n",rc);
		UPNP_TESTS_LOG_ERROR(("UpnpSetMaxSubscriptionTimeOut FAILED with %d",rc));
		return;
	}

	clientCallbackStrategy = CALLBACK_STRATEGY_ENQUEUE;
	rc = Init_Client(0, ip_address, device_ServiceTypes0, device_DeviceTypes0, 1, (Upnp_FunPtr)&ClientCallbackEventHandler);
	ASSERT_TRUE(rc == UPNP_TEST_STATUS_OK );
	if(UPNP_TEST_STATUS_OK != rc)
	{
		printf("error in Init_Client, rc = %d\n",rc);
		UPNP_TESTS_LOG_ERROR(("Init_Client FAILED with %d",rc));
		return;
	}

	/* STEP 1 - Device starts sending advertisement */
    rc = (uint32_t) UpnpSendAdvertisement(g_Device_Struct[0]->Dev_Hnd, 100 );
	ASSERT_TRUE(rc == UPNP_TEST_STATUS_OK );
    if( UPNP_TEST_STATUS_OK != rc)
    {
        UPNP_TESTS_LOG_ERROR(("device: UpnpSendAdvertisement FAILED with %d",rc));
        printf("device: UpnpSendAdvertisement FAILED with %d\n",rc);
    	return;
    }

    /*STEP 2 - Client searchs for the service from its search target*/
    rc = (uint32_t) UpnpSearchAsync(g_Client_Struct[0]->Cli_Hnd, 5, g_Client_Struct[0]->Target_List[0]->targetService, (void *) g_Client_Struct[0]);
	ASSERT_TRUE(rc == UPNP_TEST_STATUS_OK );
	if (UPNP_TEST_STATUS_OK != rc)
	{
		UPNP_TESTS_LOG_ERROR(("ctrlpt: UpnpSearchAsync FAILED with %d",rc));
		printf("ctrlpt: UpnpSearchAsync FAILED with %d\n",rc);
		return;
	}

	/*Process the event fifo to ensure the search got results*/
	rc = process_fifo(event_fifo, UPNP_DISCOVERY_SEARCH_RESULT, NULL, NULL, 10);
	ASSERT_TRUE(rc == UPNP_TEST_STATUS_OK );

    ip_address = UpnpGetServerIpAddress();

    snprintf(xmlLocation, DESC_URL_SIZE, "http://%s:%d/devicedesc.xml", ip_address, port);

	/*STEP 3 - download the xml description file of the device*/
	rc = CtrlPointDownloadDescDoc(g_Client_Struct[0], xmlLocation, &DescDoc);
	ASSERT_TRUE(rc == UPNP_TEST_STATUS_OK );
	if( rc != UPNP_TEST_STATUS_OK )
	{
		UPNP_TESTS_LOG_ERROR(("ctrlpt: Error obtaining device description from %s -- error = %d", xmlLocation, rc));
		printf("ctrlpt: Error obtaining device description from %s -- error = %d\n", xmlLocation, rc);
	}

	/*STEP 4 - Subscribe client to device using info from the downloaded xml file*/
	rc = CtrlPointAddDevice( g_Client_Struct[0], DescDoc,xmlLocation, 42000U );
	ASSERT_TRUE(rc == UPNP_TEST_STATUS_OK );

    SubsEvent = (struct Upnp_Subscription_Request *)upnp_tests_malloc( sizeof (struct Upnp_Subscription_Request));
    /*Process the fifo to ensure subscription was received, keep the Event data for further use*/
    rc = process_fifo(event_fifo, UPNP_EVENT_SUBSCRIPTION_REQUEST, SubsEvent, NULL, 10);
	ASSERT_TRUE(rc == UPNP_TEST_STATUS_OK );

	rc = DeviceAcceptSubscription( g_Device_Struct[0], (struct Upnp_Subscription_Request *) SubsEvent);
	ASSERT_TRUE(rc == UPNP_TEST_STATUS_OK );
	if(rc == UPNP_TEST_STATUS_ERROR)
	{
		UPNP_TESTS_LOG_WARN(("device: error with DeviceAcceptSubscription"));
		printf("device: DeviceAcceptSubscription FAILED\n");
	}

	e_event = (struct Upnp_Event *)upnp_tests_malloc(sizeof(struct Upnp_Event));
    /*Process the fifo to ensure subscription was accepted and that client receives events, process the Event data*/
    rc = process_fifo(event_fifo, UPNP_EVENT_RECEIVED, e_event, NULL, 10);
	ASSERT_TRUE(rc == UPNP_TEST_STATUS_OK );
    CtrlPointHandleEvent( g_Client_Struct[0], e_event->Sid, e_event->EventKey, e_event->ChangedVariables );

    /*STEP 5 - Client sends synchrounous subscription renewal request using a bad SID*/
	rc = UpnpRenewSubscription(g_Client_Struct[0]->Cli_Hnd, &TimeoutFromRenewal, RandomSubsID);
	ASSERT_TRUE(rc == UPNP_E_INVALID_SID );
	if( rc != UPNP_E_INVALID_SID )
	{
		UPNP_TESTS_LOG_ERROR(("ctrlpt: Error renewing subscription with bad SID : %d", rc));
		printf("ctrlpt: Error renewing subscription with bad SID : %d\n", rc);
	}

    /* STEP 5 Bis - Client sends synchrounous subscription renewal request */
	rc = UpnpRenewSubscription(g_Client_Struct[0]->Cli_Hnd, &TimeoutFromRenewal,  e_event->Sid);
	ASSERT_TRUE(rc == UPNP_TEST_STATUS_OK );
	if( rc != UPNP_TEST_STATUS_OK )
	{
		UPNP_TESTS_LOG_ERROR(("ctrlpt: Error renewing subscription : %d", rc));
		printf("ctrlpt: Error renewing subscription : %d\n", rc);
	}

	/*STEP 6 - Client sends asynchrounous subscription renewal request using a bad SID*/
	rc = UpnpRenewSubscriptionAsync(g_Client_Struct[0]->Cli_Hnd, 20, RandomSubsID,(Upnp_FunPtr) ClientCallbackEventHandler, (void *) g_Client_Struct[0]);
	ASSERT_TRUE(rc == UPNP_TEST_STATUS_OK );
	if( rc != UPNP_TEST_STATUS_OK )
	{
		UPNP_TESTS_LOG_ERROR(("ctrlpt: Error renewing subscription asynchronously: %d", rc));
		printf("ctrlpt: Error renewing subscription asynchronously: %d\n", rc);
	}

	/*STEP 6 Bis - Client sends asynchrounous subscription renewal request*/
    RenewCompleteEvent = (struct Upnp_Event_Subscribe *)upnp_tests_malloc( sizeof (struct Upnp_Event_Subscribe));
	rc = process_fifo(event_fifo, UPNP_EVENT_RENEWAL_COMPLETE, RenewCompleteEvent, NULL, 10);
	ASSERT_TRUE(rc == UPNP_TEST_STATUS_OK );
	ASSERT_TRUE(RenewCompleteEvent->ErrCode == UPNP_E_INVALID_SID);

	/* STEP 7 - Client sends unsubscription request using a bad SID */
	rc = UpnpUnSubscribe(g_Client_Struct[0]->Cli_Hnd, RandomSubsID);
	ASSERT_TRUE(rc == UPNP_E_INVALID_SID );
	if( rc != UPNP_E_INVALID_SID )
	{
		UPNP_TESTS_LOG_ERROR(("ctrlpt: Error unsubscribing : %d", rc));
		printf("ctrlpt: Error unsubscribing : %d\n", rc);
	}

    /* STEP 7 Bis - Client sends asynchrounous unsubscription request using random SID */
	rc = UpnpUnSubscribeAsync(g_Client_Struct[0]->Cli_Hnd, RandomSubsID, (Upnp_FunPtr) &ClientCallbackEventHandler, (void *) g_Client_Struct[0]);
	ASSERT_TRUE(rc == UPNP_TEST_STATUS_OK );
    UnsubscribeEvent = (struct Upnp_Event_Subscribe *)upnp_tests_malloc( sizeof (struct Upnp_Event_Subscribe));
	rc = process_fifo(event_fifo, UPNP_EVENT_UNSUBSCRIBE_COMPLETE, UnsubscribeEvent, NULL, 10);
	ASSERT_TRUE(rc == UPNP_TEST_STATUS_OK );
	ASSERT_TRUE(UnsubscribeEvent->ErrCode == UPNP_E_INVALID_SID);

	/*STEP 7 Ter - Client sends unsubscription request using its SID*/
	rc = UpnpUnSubscribe(g_Client_Struct[0]->Cli_Hnd, e_event->Sid);
	ASSERT_TRUE(rc == UPNP_TEST_STATUS_OK );
	if( rc != UPNP_TEST_STATUS_OK )
	{
		UPNP_TESTS_LOG_ERROR(("ctrlpt: Error unsubscribing : %d", rc));
		printf("ctrlpt: Error unsubscribing : %d\n", rc);
	}

	rc = UpnpUnRegisterRootDevice(g_Device_Struct[0]->Dev_Hnd);
	ASSERT_TRUE(rc == UPNP_TEST_STATUS_OK );
    if(rc != UPNP_TEST_STATUS_OK)
	{
		printf("use_case_main: Error in UpnpUnRegisterRootDevice, retCode = %d\n",rc);
	}

	rc = UpnpUnRegisterClient(g_Client_Struct[0]->Cli_Hnd);
	ASSERT_TRUE(rc == UPNP_TEST_STATUS_OK );
    if(rc != UPNP_TEST_STATUS_OK)
	{
		printf("use_case_main: Error in UpnpUnRegisterClient, retCode = %d\n",rc);
	}

    rc = (uint32_t) UpnpFinish();
	ASSERT_TRUE(rc == UPNP_TEST_STATUS_OK );
    if(rc != UPNP_TEST_STATUS_OK)
    {
    	printf("use_case_main: Error in UpnpFinish, retCode = %d\n",rc);
    }

	rc = UpnpTerminateStack();
	ASSERT_TRUE(rc == UPNP_TEST_STATUS_OK );

    /*Clean up structures*/
    Device_destroy_g_Device_Struct();
	Ctrlpt_destroy_g_Client_Struct();

	if (DescDoc != SYSTEMUTIL_XML_DOC_ILLEGAL_VALUE)
	{
		SYSTEMUTIL_XML_Document_free(DescDoc);
	}
    upnp_tests_free(SubsEvent->UDN);
    upnp_tests_free(SubsEvent->ServiceId);
    upnp_tests_free(SubsEvent);

	upnp_tests_free(RenewCompleteEvent);
	upnp_tests_free(UnsubscribeEvent);

	SYSTEMUTIL_XML_Document_free(e_event->ChangedVariables);
	upnp_tests_free(e_event);

	free_UPNP_fifo(event_fifo);

    UPNP_TESTS_LOG_FN_EXIT(0);
    printf("exiting use case upnp_use_case_bad_SID\n");
    return;
}

/********************************************************************************
 * upnp_use_case_synchronous_API
 * Nominal use case with One Client and One Device using synchronous functions

   	STEP 1 - Device starts sending advertisement
    STEP 2 - Client searchs for the servicepicture service
	STEP 3 - download the xml description file of the device
	STEP 4 - Subscribe client to device using info from the downloaded xml file
    STEP 5 - Client sends synchronous action to the device using the servicepicture service
	STEP 6 - Client sends unsubscription request using its SID

 ********************************************************************************/
void upnp_use_case_synchronous_API(void)
{
	uint32_t rc = UPNP_TEST_STATUS_OK;
	const char * ip_address = NULL;
	unsigned short port = 49153U;
	const char *device_ServiceTypes[] = { "urn:schemas-upnp-org:service:servicecontrol:1", "urn:schemas-upnp-org:service:servicepicture:1"};
	const char *device_ServiceTypes0[] = {"urn:schemas-upnp-org:service:servicepicture:1"};
	const char *device_DeviceTypes0[] = {"urn:schemas-upnp-org:device:servicedevice:1"};
	char desc_doc_name[]="devicedesc.xml";
	char desc_doc_filename[]="/NDS/config/devicedesc.xml";
	SYSTEMUTIL_XML_Document_t DescDoc = NULL;
    SYSTEMUTIL_XML_Document_t SoapRespNode;
	char xmlLocation[DESC_URL_SIZE];
	struct Upnp_Subscription_Request *SubsEvent;
	struct Upnp_Event * e_event = NULL;
	int deviceRank = 0;

    UPNP_TESTS_LOG_FN_ENTRY("upnp_use_case_synchronous_API");
    printf("entering use case upnp_use_case_synchronous_API\n");

    event_fifo = (Upnp_FIFO *)upnp_tests_malloc( sizeof (Upnp_FIFO) );
	memset(event_fifo,0,sizeof(Upnp_FIFO));

	rc = SYSTEMUTIL_THR_MutexInit(&(event_fifo->FIFOMutex),NULL,g_UPNP_test_context);
	ASSERT_TRUE(rc == SYSTEMUTIL_STATUS_OK );
	if (rc != SYSTEMUTIL_STATUS_OK )
	{
		UPNP_TESTS_LOG_ERROR(("upnp_use_case_synchronous_API: SYSTEMUTIL_THR_MutexInit FAILED"));
		printf("upnp_use_case_synchronous_API: SYSTEMUTIL_THR_MutexInit FAILED\n");
		return;
	}

    init_g_Struct();

	rc = UpnpInitializeStack();
	ASSERT_TRUE(rc == UPNP_TEST_STATUS_OK );

    rc = UpnpInit( ip_address);
	ASSERT_TRUE(rc == UPNP_TEST_STATUS_OK );
	if(UPNP_TEST_STATUS_OK != rc)
	{
		printf("error in upnpinit, rc = %d\n",rc);
		UPNP_TESTS_LOG_ERROR(("UpnpInit FAILED with %d",rc));
		return;
	}

	deviceCallbackStrategy = CALLBACK_STRATEGY_HANDLE_ACTIONS_AND_ENQUEUE;
	rc = Init_Device( 0, ip_address, &port, 2, device_ServiceTypes, device_DeviceTypes0[0], (Upnp_FunPtr)&DeviceCallbackEventHandler, desc_doc_name, desc_doc_filename);
	ASSERT_TRUE(rc == UPNP_TEST_STATUS_OK );
	if(UPNP_TEST_STATUS_OK != rc)
	{
		printf("error in Init_Device, rc = %d\n",rc);
		UPNP_TESTS_LOG_ERROR(("Init_Device FAILED with %d",rc));
		return;
	}

	/* set the max subscriptions */
	rc = (uint32_t)UpnpSetMaxSubscriptions( g_Device_Struct[0]->Dev_Hnd, 10 );
	ASSERT_TRUE(rc == UPNP_TEST_STATUS_OK );
	if(UPNP_TEST_STATUS_OK != rc)
	{
		printf("error in UpnpSetMaxSubscriptions, rc = %d\n",rc);
		UPNP_TESTS_LOG_ERROR(("UpnpSetMaxSubscriptions FAILED with %d",rc));
		return;
	}

	/* set the max subscription Timeout */
	rc = (uint32_t) UpnpSetMaxSubscriptionTimeOut( g_Device_Struct[0]->Dev_Hnd, 70 );
	ASSERT_TRUE(rc == UPNP_TEST_STATUS_OK );
	if(UPNP_TEST_STATUS_OK != rc)
	{
		printf("error in UpnpSetMaxSubscriptionTimeOut, rc = %d\n",rc);
		UPNP_TESTS_LOG_ERROR(("UpnpSetMaxSubscriptionTimeOut FAILED with %d",rc));
		return;
	}

	clientCallbackStrategy = CALLBACK_STRATEGY_ENQUEUE;
	rc = Init_Client(0, ip_address, device_ServiceTypes0, device_DeviceTypes0, 1, (Upnp_FunPtr)&ClientCallbackEventHandler);
	ASSERT_TRUE(rc == UPNP_TEST_STATUS_OK );
	if(UPNP_TEST_STATUS_OK != rc)
	{
		printf("error in Init_Client, rc = %d\n",rc);
		UPNP_TESTS_LOG_ERROR(("Init_Client FAILED with %d",rc));
		return;
	}

	/* STEP 1 - Device starts sending advertisement */
    rc = (uint32_t) UpnpSendAdvertisement(g_Device_Struct[0]->Dev_Hnd, 100 );
	ASSERT_TRUE(rc == UPNP_TEST_STATUS_OK );
    if( UPNP_TEST_STATUS_OK != rc)
    {
        UPNP_TESTS_LOG_ERROR(("device: UpnpSendAdvertisement FAILED with %d",rc));
        printf("device: UpnpSendAdvertisement FAILED with %d\n",rc);
    	return;
    }

    /*STEP 2 - Client searchs for the service from its search target*/
    rc = (uint32_t) UpnpSearchAsync(g_Client_Struct[0]->Cli_Hnd, 5, g_Client_Struct[0]->Target_List[0]->targetService, (void *) g_Client_Struct[0]);
	ASSERT_TRUE(rc == UPNP_TEST_STATUS_OK );
	if (UPNP_TEST_STATUS_OK != rc)
	{
		UPNP_TESTS_LOG_ERROR(("ctrlpt: UpnpSearchAsync FAILED with %d",rc));
		printf("ctrlpt: UpnpSearchAsync FAILED with %d\n",rc);
		return;
	}

	/*Process the event fifo to ensure the search got results*/
	rc = process_fifo(event_fifo, UPNP_DISCOVERY_SEARCH_RESULT, NULL, NULL, 10);
	ASSERT_TRUE(rc == UPNP_TEST_STATUS_OK );

    ip_address = UpnpGetServerIpAddress();
	snprintf(xmlLocation, DESC_URL_SIZE, "http://%s:%d/devicedesc.xml", ip_address, port);

	/*STEP 3 - download the xml description file of the device*/
	rc = CtrlPointDownloadDescDoc(g_Client_Struct[0], xmlLocation, &DescDoc);
	ASSERT_TRUE(rc == UPNP_TEST_STATUS_OK );
	if( rc != UPNP_TEST_STATUS_OK )
	{
		UPNP_TESTS_LOG_ERROR(("ctrlpt: Error obtaining device description from %s -- error = %d", xmlLocation, rc));
		printf("ctrlpt: Error obtaining device description from %s -- error = %d\n", xmlLocation, rc);
	}

	/*STEP 4 - Subscribe client to device using info from the downloaded xml file*/
	rc = CtrlPointAddDevice( g_Client_Struct[0], DescDoc,xmlLocation, 42000U );
	ASSERT_TRUE(rc == UPNP_TEST_STATUS_OK );

    SubsEvent = (struct Upnp_Subscription_Request *)upnp_tests_malloc( sizeof (struct Upnp_Subscription_Request));
    /*Process the fifo to ensure subscription was received, keep the Event data for further use*/
    rc = process_fifo(event_fifo, UPNP_EVENT_SUBSCRIPTION_REQUEST, SubsEvent, NULL, 10);
	ASSERT_TRUE(rc == UPNP_TEST_STATUS_OK );

	rc = DeviceAcceptSubscription( g_Device_Struct[0], (struct Upnp_Subscription_Request *) SubsEvent);
	ASSERT_TRUE(rc == UPNP_TEST_STATUS_OK );
	if(rc == UPNP_TEST_STATUS_ERROR)
	{
		UPNP_TESTS_LOG_WARN(("device: error with DeviceAcceptSubscription"));
		printf("device: DeviceAcceptSubscription FAILED\n");
	}

	e_event = (struct Upnp_Event *)upnp_tests_malloc(sizeof(struct Upnp_Event));
    /*Process the fifo to ensure subscription was accepted and that client receives events, process the Event data*/
    rc = process_fifo(event_fifo, UPNP_EVENT_RECEIVED, e_event, NULL, 10);
	ASSERT_TRUE(rc == UPNP_TEST_STATUS_OK );
    deviceRank = CtrlPointHandleEvent( g_Client_Struct[0], e_event->Sid, e_event->EventKey, e_event->ChangedVariables );

    /*STEP 5 - Client sends synchronous action to the device*/
    rc = CtrlPointSendAction( g_Client_Struct[0], SERVICE_PICTURE, deviceRank, g_Client_Struct[0]->Target_List[0]->targetService ,"PictureEnabled", NULL, NULL,0,&SoapRespNode);
	ASSERT_TRUE(rc == UPNP_TEST_STATUS_OK );
	if( rc != UPNP_TEST_STATUS_OK )
	{
		UPNP_TESTS_LOG_ERROR(("ctrlpt: Error sending action"));
		printf("ctrlpt: Error sending action\n");
	}

	/* application now responsible to free allocated DOM response and request */
	SYSTEMUTIL_XML_Document_free(SoapRespNode);

	rc = CtrlPointSendActionExt( g_Client_Struct[0], SERVICE_PICTURE, deviceRank, g_Client_Struct[0]->Target_List[0]->targetService ,"PictureEnabled", NULL, NULL,0,&SoapRespNode);
	ASSERT_TRUE(rc == UPNP_TEST_STATUS_OK );
	if( rc != UPNP_TEST_STATUS_OK )
	{
		UPNP_TESTS_LOG_ERROR(("ctrlpt: Error sending action"));
		printf("ctrlpt: Error sending action\n");
	}

	/* application now responsible to free allocated DOM response and request */
	SYSTEMUTIL_XML_Document_free(SoapRespNode);

	/*STEP 6 - Client sends unsubscription request using its SID*/
	rc = UpnpUnSubscribe(g_Client_Struct[0]->Cli_Hnd, e_event->Sid);
	ASSERT_TRUE(rc == UPNP_TEST_STATUS_OK );
	if( rc != UPNP_TEST_STATUS_OK )
	{
		UPNP_TESTS_LOG_ERROR(("ctrlpt: Error unsubscribing : %d", rc));
		printf("ctrlpt: Error unsubscribing : %d\n", rc);
	}

	rc = UpnpUnRegisterRootDevice(g_Device_Struct[0]->Dev_Hnd);
	ASSERT_TRUE(rc == UPNP_TEST_STATUS_OK );
    if(rc != UPNP_TEST_STATUS_OK)
	{
		printf("use_case_main: Error in UpnpUnRegisterRootDevice, retCode = %d\n",rc);
	}

	rc = UpnpUnRegisterClient(g_Client_Struct[0]->Cli_Hnd);
	ASSERT_TRUE(rc == UPNP_TEST_STATUS_OK );
    if(rc != UPNP_TEST_STATUS_OK)
	{
		printf("use_case_main: Error in UpnpUnRegisterClient, retCode = %d\n",rc);
	}

    rc = (uint32_t) UpnpFinish();
	ASSERT_TRUE(rc == UPNP_TEST_STATUS_OK );
    if(rc != UPNP_TEST_STATUS_OK)
    {
    	printf("use_case_main: Error in UpnpFinish, retCode = %d\n",rc);
    }

	rc = UpnpTerminateStack();
	ASSERT_TRUE(rc == UPNP_TEST_STATUS_OK );

    /*Clean up structures*/
	if (DescDoc != SYSTEMUTIL_XML_DOC_ILLEGAL_VALUE)
	{
		SYSTEMUTIL_XML_Document_free(DescDoc);
	}

    Device_destroy_g_Device_Struct();
	Ctrlpt_destroy_g_Client_Struct();

    upnp_tests_free(SubsEvent->UDN);
    upnp_tests_free(SubsEvent->ServiceId);
    upnp_tests_free(SubsEvent);

	SYSTEMUTIL_XML_Document_free(e_event->ChangedVariables);
	upnp_tests_free(e_event);

	free_UPNP_fifo(event_fifo);

    UPNP_TESTS_LOG_FN_EXIT(0);
    printf("exiting use case upnp_use_case_synchronous_API\n");
    return;
}

/********************************************************************************
 * upnp_use_case_subscription_storm
 * Subscription storm use case : client sends huge amount of subscribe request

   	STEP 1 - Device starts sending advertisement
    STEP 2 - Client searchs for the servicepicture service
	STEP 3 - download the xml description file of the device
	STEP 4 - Subscribe client to device using info from the downloaded xml file
    STEP 5 - Send huge amount of subscription requests to the device
	STEP 6 - Client sends unsubscription request using its SID

 ********************************************************************************/
void upnp_use_case_subscription_storm(void)
{
	uint32_t rc = UPNP_TEST_STATUS_OK;
	const char * ip_address = NULL;
	unsigned short port = 49153U;
	const char *device_ServiceTypes[] = { "urn:schemas-upnp-org:service:servicecontrol:1", "urn:schemas-upnp-org:service:servicepicture:1"};
	const char *device_ServiceTypes0[] = {"urn:schemas-upnp-org:service:servicepicture:1"};
	const char *device_DeviceTypes0[] = {"urn:schemas-upnp-org:device:servicedevice:1"};
	char desc_doc_name[]="devicedesc.xml";
	char desc_doc_filename[]="/NDS/config/devicedesc.xml";
	char ServiceSubsURL[DESC_URL_SIZE];
	int i = 0;
	int failedsubs = 0;
	int NumSubReq = 50;
	int TimeOut = 1801;
	Upnp_SID tmpSubsId;
	SYSTEMUTIL_XML_Document_t DescDoc = NULL;
	char xmlLocation[DESC_URL_SIZE];
	struct Upnp_Event * e_event = NULL;

    UPNP_TESTS_LOG_FN_ENTRY("upnp_use_case_subscription_storm");
    printf("entering use case upnp_use_case_subscription_storm\n");

    event_fifo = (Upnp_FIFO *)upnp_tests_malloc( sizeof (Upnp_FIFO) );
	memset(event_fifo,0,sizeof(Upnp_FIFO));

	rc = SYSTEMUTIL_THR_MutexInit(&(event_fifo->FIFOMutex),NULL,g_UPNP_test_context);
	ASSERT_TRUE(rc == SYSTEMUTIL_STATUS_OK );
	if (rc != SYSTEMUTIL_STATUS_OK )
	{
		UPNP_TESTS_LOG_ERROR(("upnp_use_case_subscription_storm: SYSTEMUTIL_THR_MutexInit FAILED"));
		printf("upnp_use_case_subscription_storm: SYSTEMUTIL_THR_MutexInit FAILED\n");
		return;
	}

    init_g_Struct();

	rc = UpnpInitializeStack();
	ASSERT_TRUE(rc == UPNP_TEST_STATUS_OK );

    rc = UpnpInit( ip_address);
	ASSERT_TRUE(rc == UPNP_TEST_STATUS_OK );
	if(UPNP_TEST_STATUS_OK != rc)
	{
		printf("error in upnpinit, rc = %d\n",rc);
		UPNP_TESTS_LOG_ERROR(("UpnpInit FAILED with %d",rc));
		return;
	}

	deviceCallbackStrategy = CALLBACK_STRATEGY_HANDLE_SUBSCRIPTIONS_AND_ENQUEUE;
	rc = Init_Device( 0, ip_address, &port, 2, device_ServiceTypes, device_DeviceTypes0[0], (Upnp_FunPtr)&DeviceCallbackEventHandler, desc_doc_name, desc_doc_filename);
	ASSERT_TRUE(rc == UPNP_TEST_STATUS_OK );
	if(UPNP_TEST_STATUS_OK != rc)
	{
		printf("error in Init_Device, rc = %d\n",rc);
		UPNP_TESTS_LOG_ERROR(("Init_Device FAILED with %d",rc));
		return;
	}

	/* set the max subscriptions */
	rc = (uint32_t)UpnpSetMaxSubscriptions( g_Device_Struct[0]->Dev_Hnd, 10 );
	ASSERT_TRUE(rc == UPNP_TEST_STATUS_OK );
	if(UPNP_TEST_STATUS_OK != rc)
	{
		printf("error in UpnpSetMaxSubscriptions, rc = %d\n",rc);
		UPNP_TESTS_LOG_ERROR(("UpnpSetMaxSubscriptions FAILED with %d",rc));
		return;
	}

	/* set the max subscription Timeout */
	rc = (uint32_t) UpnpSetMaxSubscriptionTimeOut( g_Device_Struct[0]->Dev_Hnd, 70 );
	ASSERT_TRUE(rc == UPNP_TEST_STATUS_OK );
	if(UPNP_TEST_STATUS_OK != rc)
	{
		printf("error in UpnpSetMaxSubscriptionTimeOut, rc = %d\n",rc);
		UPNP_TESTS_LOG_ERROR(("UpnpSetMaxSubscriptionTimeOut FAILED with %d",rc));
		return;
	}

	clientCallbackStrategy = CALLBACK_STRATEGY_ENQUEUE;
	rc = Init_Client(0, ip_address, device_ServiceTypes0, device_DeviceTypes0, 1, (Upnp_FunPtr)&ClientCallbackEventHandler);
	ASSERT_TRUE(rc == UPNP_TEST_STATUS_OK );
	if(UPNP_TEST_STATUS_OK != rc)
	{
		printf("error in Init_Client, rc = %d\n",rc);
		UPNP_TESTS_LOG_ERROR(("Init_Client FAILED with %d",rc));
		return;
	}

	/* STEP 1 - Device starts sending advertisement */
    rc = (uint32_t) UpnpSendAdvertisement(g_Device_Struct[0]->Dev_Hnd, 100 );
	ASSERT_TRUE(rc == UPNP_TEST_STATUS_OK );
    if( UPNP_TEST_STATUS_OK != rc)
    {
        UPNP_TESTS_LOG_ERROR(("device: UpnpSendAdvertisement FAILED with %d",rc));
        printf("device: UpnpSendAdvertisement FAILED with %d\n",rc);
    	return;
    }

    /*STEP 2 - Client searchs for the service from its search target*/
    rc = (uint32_t) UpnpSearchAsync(g_Client_Struct[0]->Cli_Hnd, 5, g_Client_Struct[0]->Target_List[0]->targetService, (void *) g_Client_Struct[0]);
	ASSERT_TRUE(rc == UPNP_TEST_STATUS_OK );
	if (UPNP_TEST_STATUS_OK != rc)
	{
		UPNP_TESTS_LOG_ERROR(("ctrlpt: UpnpSearchAsync FAILED with %d",rc));
		printf("ctrlpt: UpnpSearchAsync FAILED with %d\n",rc);
		return;
	}

	/*Process the event fifo to ensure the search got results*/
	rc = process_fifo(event_fifo, UPNP_DISCOVERY_SEARCH_RESULT, NULL, NULL, 10);
	ASSERT_TRUE(rc == UPNP_TEST_STATUS_OK );

    ip_address = UpnpGetServerIpAddress();
	snprintf(xmlLocation, DESC_URL_SIZE, "http://%s:%d/devicedesc.xml", ip_address, port);

	/*STEP 3 - download the xml description file of the device*/
	rc = CtrlPointDownloadDescDoc(g_Client_Struct[0], xmlLocation, &DescDoc);
	ASSERT_TRUE(rc == UPNP_TEST_STATUS_OK );
	if( rc != UPNP_TEST_STATUS_OK )
	{
		UPNP_TESTS_LOG_ERROR(("ctrlpt: Error obtaining device description from %s -- error = %d", xmlLocation, rc));
		printf("ctrlpt: Error obtaining device description from %s -- error = %d\n", xmlLocation, rc);
	}

	/*STEP 4 - Subscribe client to device using info from the downloaded xml file*/
	rc = CtrlPointAddDevice( g_Client_Struct[0], DescDoc,xmlLocation, 42000U );
	ASSERT_TRUE(rc == UPNP_TEST_STATUS_OK );

	e_event = (struct Upnp_Event *)upnp_tests_malloc(sizeof(struct Upnp_Event));
	/*Process the fifo to ensure subscription was accepted and that client receives events, process the Event data*/
	rc = process_fifo(event_fifo, UPNP_EVENT_RECEIVED, e_event, NULL, 10);
	ASSERT_TRUE(rc == UPNP_TEST_STATUS_OK );
	CtrlPointHandleEvent( g_Client_Struct[0], e_event->Sid, e_event->EventKey, e_event->ChangedVariables );

	/*STEP 5 - Send huge amount of subscription requests to the device*/
	sprintf(ServiceSubsURL, "http://%s:%d/upnp/event/servicepicture1", ip_address, port);
	for (i=0; i<NumSubReq; i++)
	{
		rc = UpnpSubscribe( g_Client_Struct[0]->Cli_Hnd,ServiceSubsURL, &TimeOut, tmpSubsId);
		if( rc != UPNP_TEST_STATUS_OK )
		{
			failedsubs++;
		}
	}
	UPNP_TESTS_LOG_INFO(("%d out of %d synchro subscription requests failed",failedsubs,NumSubReq ));

	for (i=0; i<NumSubReq; i++)
	{
		rc = UpnpSubscribeAsync( g_Client_Struct[0]->Cli_Hnd,ServiceSubsURL, TimeOut,(Upnp_FunPtr) &ClientCallbackEventHandler, (void *)  g_Client_Struct[0]);
	}

	/*STEP 6 - Client sends unsubscription request using its SID*/
	rc = UpnpUnSubscribe(g_Client_Struct[0]->Cli_Hnd, e_event->Sid);
	ASSERT_TRUE(rc == UPNP_TEST_STATUS_OK );
	if( rc != UPNP_TEST_STATUS_OK )
	{
		UPNP_TESTS_LOG_ERROR(("ctrlpt: Error unsubscribing : %d", rc));
		printf("ctrlpt: Error unsubscribing : %d\n", rc);
	}

	rc = UpnpUnRegisterRootDevice(g_Device_Struct[0]->Dev_Hnd);
	ASSERT_TRUE(rc == UPNP_TEST_STATUS_OK );
    if(rc != UPNP_TEST_STATUS_OK)
	{
		printf("use_case_main: Error in UpnpUnRegisterRootDevice, retCode = %d\n",rc);
	}

	rc = UpnpUnRegisterClient(g_Client_Struct[0]->Cli_Hnd);
	ASSERT_TRUE(rc == UPNP_TEST_STATUS_OK );
    if(rc != UPNP_TEST_STATUS_OK)
	{
		printf("use_case_main: Error in UpnpUnRegisterClient, retCode = %d\n",rc);
	}

    rc = (uint32_t) UpnpFinish();
	ASSERT_TRUE(rc == UPNP_TEST_STATUS_OK );
    if(rc != UPNP_TEST_STATUS_OK)
    {
    	printf("use_case_main: Error in UpnpFinish, retCode = %d\n",rc);
    }

	rc = UpnpTerminateStack();
	ASSERT_TRUE(rc == UPNP_TEST_STATUS_OK );

    /*Clean up structures*/
    Device_destroy_g_Device_Struct();
	Ctrlpt_destroy_g_Client_Struct();

	if (DescDoc != SYSTEMUTIL_XML_DOC_ILLEGAL_VALUE)
	{
		SYSTEMUTIL_XML_Document_free(DescDoc);
	}

	if (e_event->ChangedVariables != SYSTEMUTIL_XML_DOC_ILLEGAL_VALUE)
	{
		SYSTEMUTIL_XML_Document_free(e_event->ChangedVariables);
	}
	upnp_tests_free(e_event);

	free_UPNP_fifo(event_fifo);

    UPNP_TESTS_LOG_FN_EXIT(0);
    printf("exiting use case upnp_use_case_subscription_storm\n");
    return;
}

/********************************************************************************
 * upnp_use_case_subscription_storm
 * Subscription storm use case : client sends huge amount of subscribe request

   	STEP 1 - Device starts sending advertisement
    STEP 2 - Client searchs for the servicepicture service
	STEP 3 - download the xml description file of the device
	STEP 4 Start N sequences of N' subscriptions followed by N' unsubscription

 ********************************************************************************/
void upnp_use_case_subscribe_and_unsubscribe(void)
{
	uint32_t rc = UPNP_TEST_STATUS_OK;
	const char * ip_address = NULL;
	unsigned short port = 49153U;
	const char *device_ServiceTypes[] = { "urn:schemas-upnp-org:service:servicecontrol:1", "urn:schemas-upnp-org:service:servicepicture:1"};
	const char *device_ServiceTypes0[] = {"urn:schemas-upnp-org:service:servicepicture:1"};
	const char *device_DeviceTypes0[] = {"urn:schemas-upnp-org:device:servicedevice:1"};
	char desc_doc_name[]="devicedesc.xml";
	char desc_doc_filename[]="/NDS/config/devicedesc.xml";
	char ServiceSubsURL[DESC_URL_SIZE];
	int i=0;
	/* SYSTEMUTIL_XML_Document_t DescDoc = SYSTEMUTIL_XML_DOC_ILLEGAL_VALUE;*/
	char xmlLocation[DESC_URL_SIZE];
	int j = 0;
	int max_loops = 5;
	int TimeOut = 1801;
	int maxSubs = 10;
	/*Upnp_SID tmpSubsId[maxSubs];*/
	Upnp_SID * tmpSubsId;

    UPNP_TESTS_LOG_FN_ENTRY("upnp_use_case_subscribe_and_unsubscribe");
    printf("entering use case upnp_use_case_subscribe_and_unsubscribe\n");

    tmpSubsId = upnp_tests_malloc(maxSubs * sizeof(Upnp_SID));

    Event_Received_Count = 0;
    event_fifo = (Upnp_FIFO *)upnp_tests_malloc( sizeof (Upnp_FIFO) );
	memset(event_fifo,0,sizeof(Upnp_FIFO));

	rc = SYSTEMUTIL_THR_MutexInit(&(event_fifo->FIFOMutex),NULL,g_UPNP_test_context);
	ASSERT_TRUE(rc == SYSTEMUTIL_STATUS_OK );
	if (rc != SYSTEMUTIL_STATUS_OK )
	{
		UPNP_TESTS_LOG_ERROR(("upnp_use_case_subscription_storm: SYSTEMUTIL_THR_MutexInit FAILED"));
		printf("upnp_use_case_subscription_storm: SYSTEMUTIL_THR_MutexInit FAILED\n");
		return;
	}

    init_g_Struct();

	rc = UpnpInitializeStack();
	ASSERT_TRUE(rc == UPNP_TEST_STATUS_OK );

    rc = UpnpInit( ip_address);
	ASSERT_TRUE(rc == UPNP_TEST_STATUS_OK );
	if(UPNP_TEST_STATUS_OK != rc)
	{
		printf("error in upnpinit, rc = %d\n",rc);
		UPNP_TESTS_LOG_ERROR(("UpnpInit FAILED with %d",rc));
		return;
	}

	deviceCallbackStrategy = CALLBACK_STRATEGY_HANDLE_SUBSCRIPTIONS_AND_ENQUEUE;
	rc = Init_Device( 0, ip_address, &port, 2, device_ServiceTypes, device_DeviceTypes0[0], (Upnp_FunPtr)&DeviceCallbackEventHandler, desc_doc_name, desc_doc_filename);
	ASSERT_TRUE(rc == UPNP_TEST_STATUS_OK );
	if(UPNP_TEST_STATUS_OK != rc)
	{
		printf("error in Init_Device, rc = %d\n",rc);
		UPNP_TESTS_LOG_ERROR(("Init_Device FAILED with %d",rc));
		return;
	}

	/* set the max subscriptions */
	rc = (uint32_t)UpnpSetMaxSubscriptions( g_Device_Struct[0]->Dev_Hnd, maxSubs );
	ASSERT_TRUE(rc == UPNP_TEST_STATUS_OK );
	if(UPNP_TEST_STATUS_OK != rc)
	{
		printf("error in UpnpSetMaxSubscriptions, rc = %d\n",rc);
		UPNP_TESTS_LOG_ERROR(("UpnpSetMaxSubscriptions FAILED with %d",rc));
		return;
	}

	/* set the max subscription Timeout */
	rc = (uint32_t) UpnpSetMaxSubscriptionTimeOut( g_Device_Struct[0]->Dev_Hnd, 70 );
	ASSERT_TRUE(rc == UPNP_TEST_STATUS_OK );
	if(UPNP_TEST_STATUS_OK != rc)
	{
		printf("error in UpnpSetMaxSubscriptionTimeOut, rc = %d\n",rc);
		UPNP_TESTS_LOG_ERROR(("UpnpSetMaxSubscriptionTimeOut FAILED with %d",rc));
		return;
	}

	clientCallbackStrategy = CALLBACK_STRATEGY_COUNT_UPNP_EVENT_AND_ENQUEUE;
	rc = Init_Client(0, ip_address, device_ServiceTypes0, device_DeviceTypes0, 1, (Upnp_FunPtr)&ClientCallbackEventHandler);
	ASSERT_TRUE(rc == UPNP_TEST_STATUS_OK );
	if(UPNP_TEST_STATUS_OK != rc)
	{
		printf("error in Init_Client, rc = %d\n",rc);
		UPNP_TESTS_LOG_ERROR(("Init_Client FAILED with %d",rc));
		return;
	}

	/* STEP 1 - Device starts sending advertisement */
    rc = (uint32_t) UpnpSendAdvertisement(g_Device_Struct[0]->Dev_Hnd, 100 );
	ASSERT_TRUE(rc == UPNP_TEST_STATUS_OK );
    if( UPNP_TEST_STATUS_OK != rc)
    {
        UPNP_TESTS_LOG_ERROR(("device: UpnpSendAdvertisement FAILED with %d",rc));
        printf("device: UpnpSendAdvertisement FAILED with %d\n",rc);
    	return;
    }

    /*STEP 2 - Client searchs for the service from its search target*/
    rc = (uint32_t) UpnpSearchAsync(g_Client_Struct[0]->Cli_Hnd, 5, g_Client_Struct[0]->Target_List[0]->targetService, (void *) g_Client_Struct[0]);
	ASSERT_TRUE(rc == UPNP_TEST_STATUS_OK );
	if (UPNP_TEST_STATUS_OK != rc)
	{
		UPNP_TESTS_LOG_ERROR(("ctrlpt: UpnpSearchAsync FAILED with %d",rc));
		printf("ctrlpt: UpnpSearchAsync FAILED with %d\n",rc);
		return;
	}

	/*Process the event fifo to ensure the search got results*/
	rc = process_fifo(event_fifo, UPNP_DISCOVERY_SEARCH_RESULT, NULL, NULL, 10);
	ASSERT_TRUE(rc == UPNP_TEST_STATUS_OK );

    ip_address = UpnpGetServerIpAddress();
	snprintf(xmlLocation, DESC_URL_SIZE, "http://%s:%d/devicedesc.xml", ip_address, port);

	/*STEP 3 - download the xml description file of the device*/
#if 0
	rc = CtrlPointDownloadDescDoc(g_Client_Struct[0], xmlLocation, &DescDoc);
	ASSERT_TRUE(rc == UPNP_TEST_STATUS_OK );
	if( rc != UPNP_TEST_STATUS_OK )
	{
		UPNP_TESTS_LOG_ERROR(("ctrlpt: Error obtaining device description from %s -- error = %d", xmlLocation, rc));
	}
#endif
	/*STEP 4 Start N sequences of N' subscriptions followed by N' unsubscription  */
	sprintf(ServiceSubsURL, "http://%s:%d/upnp/event/servicepicture1", ip_address, port);
	for (i = 0; i < max_loops ; i++)
	{
		j = 0;
		for (j = 0 ; j < maxSubs ; j++)
		{
			rc = UpnpSubscribe( g_Client_Struct[0]->Cli_Hnd, ServiceSubsURL, &TimeOut, tmpSubsId[j]);
			ASSERT_TRUE(rc == UPNP_TEST_STATUS_OK );
			if (rc != UPNP_TEST_STATUS_OK)
			{
				UPNP_TESTS_LOG_ERROR(("Subscription %d from loop %d failed with : %d", j, i, rc));
			}
		}

		rc = UpnpSubscribe( g_Client_Struct[0]->Cli_Hnd, ServiceSubsURL, &TimeOut, tmpSubsId[maxSubs]);
		ASSERT_TRUE(rc == UPNP_E_SUBSCRIBE_UNACCEPTED );
		if (rc != UPNP_E_SUBSCRIBE_UNACCEPTED)
		{
			UPNP_TESTS_LOG_ERROR(("Subscription maxSubs + 1 from loop %d did not return UPNP_E_SUBSCRIBE_UNACCEPTED but : %d", i, rc));
		}
#if 0
		rc = UpnpUnSubscribe( g_Client_Struct[0]->Cli_Hnd, tmpSubsId[maxSubs]);
		ASSERT_TRUE(rc == UPNP_TEST_STATUS_OK );
		if (rc != UPNP_TEST_STATUS_OK)
		{
			UPNP_TESTS_LOG_ERROR(("Unsubscription maxsubs +1 from loop %d failed with : %d", j,  i, rc));
		}
#endif
		for (j = 0 ; j<  maxSubs ; j++)
		{
			rc = UpnpUnSubscribe( g_Client_Struct[0]->Cli_Hnd, tmpSubsId[j]);
			ASSERT_TRUE(rc == UPNP_TEST_STATUS_OK );
			if (rc != UPNP_TEST_STATUS_OK)
			{
				UPNP_TESTS_LOG_ERROR(("Unsubscription %d from loop %d failed with : %d", j,  i, rc));
			}
		}
	}

	upnp_tests_free(tmpSubsId);

	/* Check we received the same amount of notification event as the number of subscription */
	ASSERT_TRUE(Event_Received_Count == max_loops * maxSubs);

	rc = UpnpUnRegisterRootDevice(g_Device_Struct[0]->Dev_Hnd);
	ASSERT_TRUE(rc == UPNP_TEST_STATUS_OK );
    if(rc != UPNP_TEST_STATUS_OK)
	{
		printf("use_case_main: Error in UpnpUnRegisterRootDevice, retCode = %d\n",rc);
	}

	rc = UpnpUnRegisterClient(g_Client_Struct[0]->Cli_Hnd);
	ASSERT_TRUE(rc == UPNP_TEST_STATUS_OK );
    if(rc != UPNP_TEST_STATUS_OK)
	{
		printf("use_case_main: Error in UpnpUnRegisterClient, retCode = %d\n",rc);
	}

    rc = (uint32_t) UpnpFinish();
	ASSERT_TRUE(rc == UPNP_TEST_STATUS_OK );
    if(rc != UPNP_TEST_STATUS_OK)
    {
    	printf("use_case_main: Error in UpnpFinish, retCode = %d\n",rc);
    }

	rc = UpnpTerminateStack();
	ASSERT_TRUE(rc == UPNP_TEST_STATUS_OK );

    /*Clean up structures*/
    Device_destroy_g_Device_Struct();
	Ctrlpt_destroy_g_Client_Struct();

#if 0
	if (DescDoc != SYSTEMUTIL_XML_DOC_ILLEGAL_VALUE)
	{
		SYSTEMUTIL_XML_Document_free(DescDoc);
	}
#endif
	free_UPNP_fifo(event_fifo);

    UPNP_TESTS_LOG_FN_EXIT(0);
    printf("exiting use case upnp_use_case_subscribe_and_unsubscribe\n");
    return;
}

/********************************************************************************
 * upnp_use_case_subscription_autorenewal
 * Testing the subscription auto renewal API
    STEP 1 - Device starts sending advertisement
    STEP 2 - Client searchs for any service
	STEP 3 - download the xml description file of the device
	STEP 4 - Subscribe client to device using info from the downloaded xml file
    STEP 5 - Wait for the subscription to autorenew
    STEP 6 - Make the device notify its subscribers
    STEP 7 - Process the fifo to ensure client was notified of change in device state
	STEP 8 - Client sends unsubscription request using its SID

 ********************************************************************************/
void upnp_use_case_subscription_autorenewal(void)
{
	uint32_t rc = UPNP_TEST_STATUS_OK;
	const char * ip_address = NULL;
	unsigned short port = 49153U;
	const char *device_ServiceTypes[] = { "urn:schemas-upnp-org:service:servicecontrol:1", "urn:schemas-upnp-org:service:servicepicture:1"};
	const char *device_ServiceTypes0[] = {"urn:schemas-upnp-org:service:servicecontrol:1"};
	const char *device_DeviceTypes0[] = {"urn:schemas-upnp-org:device:servicedevice:1"};
	char desc_doc_name[]="devicedesc.xml";
	char desc_doc_filename[]="/NDS/config/devicedesc.xml";
	SYSTEMUTIL_XML_Document_t DescDoc = NULL;
	char xmlLocation[DESC_URL_SIZE];
	struct Upnp_Subscription_Request *SubsEvent;
	struct Upnp_Event * e_event = NULL;
	SYSTEMUTIL_XML_Document_t propSet = NULL;

    UPNP_TESTS_LOG_FN_ENTRY("upnp_use_case_subscription_autorenewal");
    printf("entering use case upnp_use_case_subscription_autorenewal\n");

    event_fifo = (Upnp_FIFO *)upnp_tests_malloc( sizeof (Upnp_FIFO) );
	memset(event_fifo,0,sizeof(Upnp_FIFO));

	rc = SYSTEMUTIL_THR_MutexInit(&(event_fifo->FIFOMutex),NULL,g_UPNP_test_context);
	ASSERT_TRUE(rc == SYSTEMUTIL_STATUS_OK );
	if (rc != SYSTEMUTIL_STATUS_OK )
	{
		UPNP_TESTS_LOG_ERROR(("upnp_use_case_subscription_autorenewal: SYSTEMUTIL_THR_MutexInit FAILED"));
		printf("upnp_use_case_subscription_autorenewal: SYSTEMUTIL_THR_MutexInit FAILED\n");
		return;
	}

    init_g_Struct();

	rc = UpnpInitializeStack();
	ASSERT_TRUE(rc == UPNP_TEST_STATUS_OK );

    rc = UpnpInit( ip_address);
	ASSERT_TRUE(rc == UPNP_TEST_STATUS_OK );
	if(UPNP_TEST_STATUS_OK != rc)
	{
		printf("error in upnpinit, rc = %d\n",rc);
		UPNP_TESTS_LOG_ERROR(("UpnpInit FAILED with %d",rc));
		return;
	}

	deviceCallbackStrategy = CALLBACK_STRATEGY_ENQUEUE;
	rc = Init_Device( 0, ip_address, &port, 2, device_ServiceTypes, device_DeviceTypes0[0], (Upnp_FunPtr)&DeviceCallbackEventHandler, desc_doc_name, desc_doc_filename);
	ASSERT_TRUE(rc == UPNP_TEST_STATUS_OK );
	if(UPNP_TEST_STATUS_OK != rc)
	{
		printf("error in Init_Device, rc = %d\n",rc);
		UPNP_TESTS_LOG_ERROR(("Init_Device FAILED with %d",rc));
		return;
	}

	/* set the max subscriptions */
	rc = (uint32_t)UpnpSetMaxSubscriptions( g_Device_Struct[0]->Dev_Hnd, 10 );
	ASSERT_TRUE(rc == UPNP_TEST_STATUS_OK );
	if(UPNP_TEST_STATUS_OK != rc)
	{
		printf("error in UpnpSetMaxSubscriptions, rc = %d\n",rc);
		UPNP_TESTS_LOG_ERROR(("UpnpSetMaxSubscriptions FAILED with %d",rc));
		return;
	}

	/* set the max subscription Timeout */
	rc = (uint32_t) UpnpSetMaxSubscriptionTimeOut( g_Device_Struct[0]->Dev_Hnd, 70 );
	ASSERT_TRUE(rc == UPNP_TEST_STATUS_OK );
	if(UPNP_TEST_STATUS_OK != rc)
	{
		printf("error in UpnpSetMaxSubscriptionTimeOut, rc = %d\n",rc);
		UPNP_TESTS_LOG_ERROR(("UpnpSetMaxSubscriptionTimeOut FAILED with %d",rc));
		return;
	}

	clientCallbackStrategy = CALLBACK_STRATEGY_ENQUEUE;
	rc = Init_Client(0, ip_address, device_ServiceTypes0, device_DeviceTypes0, 1, (Upnp_FunPtr)&ClientCallbackEventHandler);
	ASSERT_TRUE(rc == UPNP_TEST_STATUS_OK );
	if(UPNP_TEST_STATUS_OK != rc)
	{
		printf("error in Init_Client, rc = %d\n",rc);
		UPNP_TESTS_LOG_ERROR(("Init_Client FAILED with %d",rc));
		return;
	}

	/* STEP 1 - Device starts sending advertisement */
    rc = (uint32_t) UpnpSendAdvertisement(g_Device_Struct[0]->Dev_Hnd, 100 );
	ASSERT_TRUE(rc == UPNP_TEST_STATUS_OK );
    if( UPNP_TEST_STATUS_OK != rc)
    {
        UPNP_TESTS_LOG_ERROR(("device: UpnpSendAdvertisement FAILED with %d",rc));
        printf("device: UpnpSendAdvertisement FAILED with %d\n",rc);
    	return;
    }

    /*STEP 2 - Client searchs for any service*/
    rc = (uint32_t) SearchByTarget(g_Client_Struct[0]->Cli_Hnd, 5, ":all", ( void * ) g_Client_Struct[0]);
    /* the SUCCESS error code for this function is quite oddly 1*/
	ASSERT_TRUE(rc == UPNP_TEST_STATUS_OK );
	if (UPNP_TEST_STATUS_OK != rc)
	{
		UPNP_TESTS_LOG_ERROR(("ctrlpt: UpnpSearchAsync FAILED with %d",rc));
		printf("ctrlpt: UpnpSearchAsync FAILED with %d\n",rc);
		return;
	}

	/*Process the event fifo to ensure the search got results*/
	rc = process_fifo(event_fifo, UPNP_DISCOVERY_SEARCH_RESULT, NULL, NULL, 10);
	ASSERT_TRUE(rc == UPNP_TEST_STATUS_OK );

    ip_address = UpnpGetServerIpAddress();
	snprintf(xmlLocation, DESC_URL_SIZE, "http://%s:%d/devicedesc.xml", ip_address, port);

	/*STEP 3 - download the xml description file of the device*/
	rc = CtrlPointDownloadDescDoc(g_Client_Struct[0], xmlLocation, &DescDoc);
	ASSERT_TRUE(rc == UPNP_TEST_STATUS_OK );
	if( rc != UPNP_TEST_STATUS_OK )
	{
		UPNP_TESTS_LOG_ERROR(("ctrlpt: Error obtaining device description from %s -- error = %d", xmlLocation, rc));
		printf("ctrlpt: Error obtaining device description from %s -- error = %d\n", xmlLocation, rc);
	}

	/*STEP 4 - Subscribe client to device using info from the downloaded xml file*/
	rc = CtrlPointAddDevice( g_Client_Struct[0], DescDoc,xmlLocation, 3U );
	ASSERT_TRUE(rc == UPNP_TEST_STATUS_OK );

    SubsEvent = (struct Upnp_Subscription_Request *)upnp_tests_malloc( sizeof (struct Upnp_Subscription_Request));
    /*Process the fifo to ensure subscription was received, keep the Event data for further use*/
    rc = process_fifo(event_fifo, UPNP_EVENT_SUBSCRIPTION_REQUEST, SubsEvent, NULL, 10);
	ASSERT_TRUE(rc == UPNP_TEST_STATUS_OK );

	rc = DeviceAcceptSubscriptionExt( g_Device_Struct[0], (struct Upnp_Subscription_Request *) SubsEvent);
	ASSERT_TRUE(rc == UPNP_TEST_STATUS_OK );
	if(rc == UPNP_TEST_STATUS_ERROR)
	{
		UPNP_TESTS_LOG_WARN(("device: error with DeviceAcceptSubscription"));
		printf("device: DeviceAcceptSubscription FAILED\n");
	}

	e_event = (struct Upnp_Event *)upnp_tests_malloc(sizeof(struct Upnp_Event));
    /*Process the fifo to ensure subscription was accepted and that client receives events, process the Event data*/
    rc = process_fifo(event_fifo, UPNP_EVENT_RECEIVED, e_event, NULL, 10);
	ASSERT_TRUE(rc == UPNP_TEST_STATUS_OK );
    CtrlPointHandleEvent( g_Client_Struct[0], e_event->Sid, e_event->EventKey, e_event->ChangedVariables );

    /*STEP 5 - Wait for the subscription to autorenew */
    sleep(6U);

    /*STEP 6 - Make the device notify its subscribers */
    propSet = UpnpCreatePropertySet(1,
    								g_Device_Struct[0]->serv_table[SERVICE_CONTROL].VariableName[CONTROL_POWER],
    								g_Device_Struct[0]->serv_table[SERVICE_CONTROL].VariableStrVal[CONTROL_POWER]);

    rc = UpnpNotifyExt( g_Device_Struct[0]->Dev_Hnd,g_Device_Struct[0]->serv_table[SERVICE_CONTROL].UDN,
		    			g_Device_Struct[0]->serv_table[SERVICE_CONTROL].ServiceId,
		    			propSet);
	ASSERT_TRUE(rc == UPNP_TEST_STATUS_OK );
	if( rc != UPNP_TEST_STATUS_OK )
	{
		UPNP_TESTS_LOG_ERROR(("ctrlpt: Error notifying changes : %d", rc));
		printf("ctrlpt: Error notifying changes : %d\n", rc);
	}

	if (propSet != SYSTEMUTIL_XML_DOC_ILLEGAL_VALUE)
	{
		SYSTEMUTIL_XML_Document_free(propSet);
	}

    /*STEP 7 - Process the fifo to ensure client was notified of change in device state*/
	rc = process_fifo(event_fifo, UPNP_EVENT_RECEIVED, NULL, NULL, 10);
	ASSERT_TRUE(rc == UPNP_TEST_STATUS_OK );

	/*STEP 8 - Client sends unsubscription request using its SID*/
	rc = UpnpUnSubscribe(g_Client_Struct[0]->Cli_Hnd, e_event->Sid);
	ASSERT_TRUE(rc == UPNP_TEST_STATUS_OK );
	if( rc != UPNP_TEST_STATUS_OK )
	{
		UPNP_TESTS_LOG_ERROR(("ctrlpt: Error unsubscribing : %d", rc));
		printf("ctrlpt: Error unsubscribing : %d\n", rc);
	}

	rc = UpnpUnRegisterRootDevice(g_Device_Struct[0]->Dev_Hnd);
	ASSERT_TRUE(rc == UPNP_TEST_STATUS_OK );
    if(rc != UPNP_TEST_STATUS_OK)
	{
		printf("use_case_main: Error in UpnpUnRegisterRootDevice, retCode = %d\n",rc);
	}

	rc = UpnpUnRegisterClient(g_Client_Struct[0]->Cli_Hnd);
	ASSERT_TRUE(rc == UPNP_TEST_STATUS_OK );
    if(rc != UPNP_TEST_STATUS_OK)
	{
		printf("use_case_main: Error in UpnpUnRegisterClient, retCode = %d\n",rc);
	}

    rc = (uint32_t) UpnpFinish();
	ASSERT_TRUE(rc == UPNP_TEST_STATUS_OK );
    if(rc != UPNP_TEST_STATUS_OK)
    {
    	printf("use_case_main: Error in UpnpFinish, retCode = %d\n",rc);
    }

	rc = UpnpTerminateStack();
	ASSERT_TRUE(rc == UPNP_TEST_STATUS_OK );

    /*Clean up structures*/
    Device_destroy_g_Device_Struct();
	Ctrlpt_destroy_g_Client_Struct();

	if (DescDoc != SYSTEMUTIL_XML_DOC_ILLEGAL_VALUE)
	{
		SYSTEMUTIL_XML_Document_free(DescDoc);
	}

    upnp_tests_free(SubsEvent->UDN);
    upnp_tests_free(SubsEvent->ServiceId);
    upnp_tests_free(SubsEvent);

	SYSTEMUTIL_XML_Document_free(e_event->ChangedVariables);
	upnp_tests_free(e_event);

	free_UPNP_fifo(event_fifo);

    UPNP_TESTS_LOG_FN_EXIT(0);
    printf("exiting use case upnp_use_case_subscription_autorenewal\n");
    return;
}

#if 0
uint32_t DeviceCallbackEventHandlerLocal(Upnp_EventType EventType, const void *Event, const void *Cookie)
{
	uint32_t rc = UPNP_TEST_STATUS_OK;

	UPNP_TESTS_LOG_FN_ENTRY("DeviceCallbackEventHandlerLocal");

	if (EventType == UPNP_CONTROL_ACTION_REQUEST)
	{
		rc = (uint32_t) DeviceHandleActionRequest((Device_Info*)Cookie,(struct Upnp_Action_Request *)Event);
	}
	else
	{
		rc = enqueue_UPNP_Event(event_fifo, EventType, Event, Cookie);
	}

	UPNP_TESTS_LOG_FN_EXIT(rc);
	return rc;
}
#endif
/********************************************************************************
 * upnp_use_case_bad_action
 * Bad Acrtion Error code Use case

   	STEP 1 - Device starts sending advertisement
    STEP 2 - Client searchs for the servicepicture service
	STEP 3 - download the xml description file of the device
	STEP 4 - Subscribe client to device using info from the downloaded xml file
    STEP 5 - Client sends non existent action to the device
	STEP 6 - Parse the returned XML data to get the 401 error code
	STEP 7 - Client sends unsubscription request using its SID

 ********************************************************************************/
void upnp_use_case_bad_action(void)
{
	uint32_t rc = UPNP_TEST_STATUS_OK;
	const char * ip_address = NULL;
	unsigned short port = 49153U;
	const char *device_ServiceTypes[] = { "urn:schemas-upnp-org:service:servicecontrol:1", "urn:schemas-upnp-org:service:servicepicture:1"};
	const char *device_ServiceTypes0[] = {"urn:schemas-upnp-org:service:servicepicture:1"};
	const char *device_DeviceTypes0[] = {"urn:schemas-upnp-org:device:servicedevice:1"};
	char desc_doc_name[]="devicedesc.xml";
	char desc_doc_filename[]="/NDS/config/devicedesc.xml";
	char * soapErrorCode;
    SYSTEMUTIL_XML_Document_t SoapRespNode = NULL;
    SYSTEMUTIL_XML_Document_t DescDoc = NULL;
	char xmlLocation[DESC_URL_SIZE];
	struct Upnp_Subscription_Request *SubsEvent;
	struct Upnp_Event * e_event = NULL;
	int deviceRank = 0;

    UPNP_TESTS_LOG_FN_ENTRY("upnp_use_case_bad_action");
    printf("entering use case upnp_use_case_bad_action\n");

    event_fifo = (Upnp_FIFO *)upnp_tests_malloc( sizeof (Upnp_FIFO) );
	memset(event_fifo,0,sizeof(Upnp_FIFO));

	rc = SYSTEMUTIL_THR_MutexInit(&(event_fifo->FIFOMutex),NULL,g_UPNP_test_context);
	ASSERT_TRUE(rc == SYSTEMUTIL_STATUS_OK );
	if (rc != SYSTEMUTIL_STATUS_OK )
	{
		UPNP_TESTS_LOG_ERROR(("upnp_use_case_bad_action: SYSTEMUTIL_THR_MutexInit FAILED"));
		printf("upnp_use_case_bad_action: SYSTEMUTIL_THR_MutexInit FAILED\n");
		return;
	}

    init_g_Struct();

	rc = UpnpInitializeStack();
	ASSERT_TRUE(rc == UPNP_TEST_STATUS_OK );

    rc = UpnpInit( ip_address);
	ASSERT_TRUE(rc == UPNP_TEST_STATUS_OK );
	if(UPNP_TEST_STATUS_OK != rc)
	{
		printf("error in upnpinit, rc = %d\n",rc);
		UPNP_TESTS_LOG_ERROR(("UpnpInit FAILED with %d",rc));
		return;
	}

	deviceCallbackStrategy = CALLBACK_STRATEGY_HANDLE_ACTIONS_AND_ENQUEUE;
	rc = Init_Device( 0, ip_address, &port, 2, device_ServiceTypes, device_DeviceTypes0[0], (Upnp_FunPtr)&DeviceCallbackEventHandler, desc_doc_name, desc_doc_filename);
	ASSERT_TRUE(rc == UPNP_TEST_STATUS_OK );
	if(UPNP_TEST_STATUS_OK != rc)
	{
		printf("error in Init_Device, rc = %d\n",rc);
		UPNP_TESTS_LOG_ERROR(("Init_Device FAILED with %d",rc));
		return;
	}

	/* set the max subscriptions */
	rc = (uint32_t)UpnpSetMaxSubscriptions( g_Device_Struct[0]->Dev_Hnd, 10 );
	ASSERT_TRUE(rc == UPNP_TEST_STATUS_OK );
	if(UPNP_TEST_STATUS_OK != rc)
	{
		printf("error in UpnpSetMaxSubscriptions, rc = %d\n",rc);
		UPNP_TESTS_LOG_ERROR(("UpnpSetMaxSubscriptions FAILED with %d",rc));
		return;
	}

	/* set the max subscription Timeout */
	rc = (uint32_t) UpnpSetMaxSubscriptionTimeOut( g_Device_Struct[0]->Dev_Hnd, 70 );
	ASSERT_TRUE(rc == UPNP_TEST_STATUS_OK );
	if(UPNP_TEST_STATUS_OK != rc)
	{
		printf("error in UpnpSetMaxSubscriptionTimeOut, rc = %d\n",rc);
		UPNP_TESTS_LOG_ERROR(("UpnpSetMaxSubscriptionTimeOut FAILED with %d",rc));
		return;
	}

	clientCallbackStrategy = CALLBACK_STRATEGY_ENQUEUE;
	rc = Init_Client(0, ip_address, device_ServiceTypes0, device_DeviceTypes0, 1, (Upnp_FunPtr)&ClientCallbackEventHandler);
	ASSERT_TRUE(rc == UPNP_TEST_STATUS_OK );
	if(UPNP_TEST_STATUS_OK != rc)
	{
		printf("error in Init_Client, rc = %d\n",rc);
		UPNP_TESTS_LOG_ERROR(("Init_Client FAILED with %d",rc));
		return;
	}

	/* STEP 1 - Device starts sending advertisement */
    rc = (uint32_t) UpnpSendAdvertisement(g_Device_Struct[0]->Dev_Hnd, 100 );
	ASSERT_TRUE(rc == UPNP_TEST_STATUS_OK );
    if( UPNP_TEST_STATUS_OK != rc)
    {
        UPNP_TESTS_LOG_ERROR(("device: UpnpSendAdvertisement FAILED with %d",rc));
        printf("device: UpnpSendAdvertisement FAILED with %d\n",rc);
    	return;
    }

    /*STEP 2 - Client searchs for the service from its search target*/
    rc = (uint32_t) UpnpSearchAsync(g_Client_Struct[0]->Cli_Hnd, 5, g_Client_Struct[0]->Target_List[0]->targetService, (void *) g_Client_Struct[0]);
	ASSERT_TRUE(rc == UPNP_TEST_STATUS_OK );
	if (UPNP_TEST_STATUS_OK != rc)
	{
		UPNP_TESTS_LOG_ERROR(("ctrlpt: UpnpSearchAsync FAILED with %d",rc));
		printf("ctrlpt: UpnpSearchAsync FAILED with %d\n",rc);
		return;
	}

	/*Process the event fifo to ensure the search got results*/
	rc = process_fifo(event_fifo, UPNP_DISCOVERY_SEARCH_RESULT, NULL, NULL, 10);
	ASSERT_TRUE(rc == UPNP_TEST_STATUS_OK );

    ip_address = UpnpGetServerIpAddress();
	snprintf(xmlLocation, DESC_URL_SIZE, "http://%s:%d/devicedesc.xml", ip_address, port);

	/*STEP 3 - download the xml description file of the device*/
	rc = CtrlPointDownloadDescDoc(g_Client_Struct[0], xmlLocation, &DescDoc);
	ASSERT_TRUE(rc == UPNP_TEST_STATUS_OK );
	if( rc != UPNP_TEST_STATUS_OK )
	{
		UPNP_TESTS_LOG_ERROR(("ctrlpt: Error obtaining device description from %s -- error = %d", xmlLocation, rc));
		printf("ctrlpt: Error obtaining device description from %s -- error = %d\n", xmlLocation, rc);
	}

	/*STEP 4 - Subscribe client to device using info from the downloaded xml file*/
	rc = CtrlPointAddDevice( g_Client_Struct[0], DescDoc,xmlLocation, 42000U );
	ASSERT_TRUE(rc == UPNP_TEST_STATUS_OK );

    SubsEvent = (struct Upnp_Subscription_Request *)upnp_tests_malloc( sizeof (struct Upnp_Subscription_Request));
    /*Process the fifo to ensure subscription was received, keep the Event data for further use*/
    rc = process_fifo(event_fifo, UPNP_EVENT_SUBSCRIPTION_REQUEST, SubsEvent, NULL, 10);
	ASSERT_TRUE(rc == UPNP_TEST_STATUS_OK );

	rc = DeviceAcceptSubscription( g_Device_Struct[0], (struct Upnp_Subscription_Request *) SubsEvent);
	ASSERT_TRUE(rc == UPNP_TEST_STATUS_OK );
	if(rc == UPNP_TEST_STATUS_ERROR)
	{
		UPNP_TESTS_LOG_WARN(("device: error with DeviceAcceptSubscription"));
		printf("device: DeviceAcceptSubscription FAILED\n");
	}

	e_event = (struct Upnp_Event *)upnp_tests_malloc(sizeof(struct Upnp_Event));
    /*Process the fifo to ensure subscription was accepted and that client receives events, process the Event data*/
    rc = process_fifo(event_fifo, UPNP_EVENT_RECEIVED, e_event, NULL, 10);
	ASSERT_TRUE(rc == UPNP_TEST_STATUS_OK );
    deviceRank = CtrlPointHandleEvent( g_Client_Struct[0], e_event->Sid, e_event->EventKey, e_event->ChangedVariables );

    /*STEP 5 - Client sends non existent action to the device*/
    rc = CtrlPointSendAction( g_Client_Struct[0], SERVICE_PICTURE, deviceRank, g_Client_Struct[0]->Target_List[0]->targetService ,"FakeAction", NULL, NULL,0, &SoapRespNode);
	ASSERT_TRUE(rc == UPNP_TEST_STATUS_ERROR );

	/*STEP 6 - Parse the returned XML data to get the 401 error code*/
	soapErrorCode = SampleUtil_GetFirstDocumentItem(SoapRespNode, "errorCode");
	ASSERT_TRUE(atoi(soapErrorCode) == UPNP_SOAP_E_INVALID_ACTION);
	upnp_tests_free(soapErrorCode);

	/*STEP 7 - Client sends unsubscription request using its SID*/
	rc = UpnpUnSubscribe(g_Client_Struct[0]->Cli_Hnd, e_event->Sid);
	ASSERT_TRUE(rc == UPNP_TEST_STATUS_OK );
	if( rc != UPNP_TEST_STATUS_OK )
	{
		UPNP_TESTS_LOG_ERROR(("ctrlpt: Error unsubscribing : %d", rc));
		printf("ctrlpt: Error unsubscribing : %d\n", rc);
	}

	rc = UpnpUnRegisterRootDevice(g_Device_Struct[0]->Dev_Hnd);
	ASSERT_TRUE(rc == UPNP_TEST_STATUS_OK );
    if(rc != UPNP_TEST_STATUS_OK)
	{
		printf("use_case_main: Error in UpnpUnRegisterRootDevice, retCode = %d\n",rc);
	}

	rc = UpnpUnRegisterClient(g_Client_Struct[0]->Cli_Hnd);
	ASSERT_TRUE(rc == UPNP_TEST_STATUS_OK );
    if(rc != UPNP_TEST_STATUS_OK)
	{
		printf("use_case_main: Error in UpnpUnRegisterClient, retCode = %d\n",rc);
	}

	if (SoapRespNode != SYSTEMUTIL_XML_DOC_ILLEGAL_VALUE)
	{
		SYSTEMUTIL_XML_Document_free(SoapRespNode);
	}

    rc = (uint32_t) UpnpFinish();
	ASSERT_TRUE(rc == UPNP_TEST_STATUS_OK );
    if(rc != UPNP_TEST_STATUS_OK)
    {
    	printf("use_case_main: Error in UpnpFinish, retCode = %d\n",rc);
    }

	rc = UpnpTerminateStack();
	ASSERT_TRUE(rc == UPNP_TEST_STATUS_OK );

    /*Clean up structures*/
	if (DescDoc != SYSTEMUTIL_XML_DOC_ILLEGAL_VALUE)
	{
		SYSTEMUTIL_XML_Document_free(DescDoc);
	}

    Device_destroy_g_Device_Struct();
	Ctrlpt_destroy_g_Client_Struct();

    upnp_tests_free(SubsEvent->UDN);
    upnp_tests_free(SubsEvent->ServiceId);
    upnp_tests_free(SubsEvent);

	SYSTEMUTIL_XML_Document_free(e_event->ChangedVariables);
	upnp_tests_free(e_event);

	free_UPNP_fifo(event_fifo);

    UPNP_TESTS_LOG_FN_EXIT(0);
    printf("exiting use case upnp_use_case_bad_action\n");
    return;
}

/********************************************************************************
 * upnp_use_case_1_client_2_devices
 * Nominal use case with One Client and One Device
 *
  	STEP 1 - Device 1 starts sending advertisement
	STEP 1 Bis - Device 2 starts sending advertisement
    STEP 2 - Client searchs for the service from its first search target
    STEP 2 bis - Client searchs for the service from its second search target
	STEP 3 - download the xml description file of the device 1
	STEP 4 - Subscribe client to device 1 using info from the downloaded xml file
	STEP 5 - Device 1 retrieves the Upnp_Subscription_Request and accepts it
	STEP 3 Bis - download the xml description file of the device 2
	STEP 4 Bis - Subscribe client to device 2 using info from the downloaded xml file
	STEP 5 Bis - Device 2 retrieves the Upnp_Subscription_Request and accepts it
    STEP 6 - Client sends action to device 1
	STEP 7 - Device 1 handles the action
	STEP 6 Bis - Client sends action to device 2
	STEP 7 Bis - Device 2 handles the action

 ********************************************************************************/
void upnp_use_case_1_client_2_devices(void)
{
	uint32_t rc = UPNP_TEST_STATUS_OK;
	const char * ip_address = NULL;
	unsigned short port = 49153U;
	const char * DeviceType1 = "urn:schemas-upnp-org:device:servicedevice:1";
	const char * DeviceType2 = "urn:schemas-upnp-org:device:servicedevice:1";
	const char *client_ServiceTypes[] = {"urn:schemas-upnp-org:service:servicepicture:1",  "urn:schemas-upnp-org:service:servicecontrol:1"};
	const char *client_DeviceTypes[] = {"urn:schemas-upnp-org:device:servicedevice:1", "urn:schemas-upnp-org:device:servicedevice:1"};
	const char *device_ServiceTypes1[] = {"urn:schemas-upnp-org:service:servicepicture:1"};
	const char *device_ServiceTypes2[] = {"urn:schemas-upnp-org:service:servicecontrol:1"};
	char desc_doc_name1[]="devicedesc1.xml";
	char desc_doc_filename1[]="/NDS/config/devicedesc1.xml";
	char desc_doc_name2[]="devicedesc2.xml";
	char desc_doc_filename2[]="/NDS/config/devicedesc2.xml";
    SYSTEMUTIL_XML_Document_t DescDoc1 = NULL;
	char xmlLocation1[DESC_URL_SIZE];
    SYSTEMUTIL_XML_Document_t DescDoc2 = NULL;
	char xmlLocation2[DESC_URL_SIZE];

	struct Upnp_Subscription_Request *SubsEvent, *SubsEvent2;
	struct Upnp_Event * e_event, * e_event2;
	int deviceRank, deviceRank2;
	struct Upnp_Action_Request *action_req_event, *action_req_event2;

    UPNP_TESTS_LOG_FN_ENTRY("upnp_use_case_1_client_2_devices");
    printf("entering use case upnp_use_case_1_client_2_devices\n");

    event_fifo = (Upnp_FIFO *)upnp_tests_malloc( sizeof (Upnp_FIFO) );
	memset(event_fifo,0,sizeof(Upnp_FIFO));

	rc = SYSTEMUTIL_THR_MutexInit(&(event_fifo->FIFOMutex),NULL,g_UPNP_test_context);
	ASSERT_TRUE(rc == SYSTEMUTIL_STATUS_OK );
	if (rc != SYSTEMUTIL_STATUS_OK )
	{
		UPNP_TESTS_LOG_ERROR(("upnp_use_case_1_client_2_devices: SYSTEMUTIL_THR_MutexInit FAILED"));
		printf("upnp_use_case_1_client_2_devices: SYSTEMUTIL_THR_MutexInit FAILED\n");
		return;
	}

    event_fifo2 = (Upnp_FIFO *)upnp_tests_malloc( sizeof (Upnp_FIFO) );
	memset(event_fifo2,0,sizeof(Upnp_FIFO));

	rc = SYSTEMUTIL_THR_MutexInit(&(event_fifo2->FIFOMutex),NULL,g_UPNP_test_context);
	ASSERT_TRUE(rc == SYSTEMUTIL_STATUS_OK );
	if (rc != SYSTEMUTIL_STATUS_OK )
	{
		UPNP_TESTS_LOG_ERROR(("upnp_use_case_1_client_2_devices: SYSTEMUTIL_THR_MutexInit FAILED"));
		printf("upnp_use_case_1_client_2_devices: SYSTEMUTIL_THR_MutexInit FAILED\n");
		return;
	}

    init_g_Struct();

	rc = UpnpInitializeStack();
	ASSERT_TRUE(rc == UPNP_TEST_STATUS_OK );

    rc = UpnpInit( ip_address);
	ASSERT_TRUE(rc == UPNP_TEST_STATUS_OK );
	if(UPNP_TEST_STATUS_OK != rc)
	{
		printf("error in upnpinit, rc = %d\n",rc);
		UPNP_TESTS_LOG_ERROR(("UpnpInit FAILED with %d",rc));
		return;
	}

	deviceCallbackStrategy = CALLBACK_STRATEGY_ENQUEUE_BASED_ON_COOKIE;
	rc = Init_Device2( 0, ip_address, &port, 1, device_ServiceTypes1, DeviceType1, (Upnp_FunPtr)&DeviceCallbackEventHandler, desc_doc_name1, desc_doc_filename1);
	ASSERT_TRUE(rc == UPNP_TEST_STATUS_OK );
	if(UPNP_TEST_STATUS_OK != rc)
	{
		printf("error in Init_Device 1 , rc = %d\n",rc);
		UPNP_TESTS_LOG_ERROR(("Init_Device 1 FAILED with %d",rc));
		return;
	}

	/* set the max subscriptions */
	rc = (uint32_t)UpnpSetMaxSubscriptions( g_Device_Struct[0]->Dev_Hnd, 10 );
	ASSERT_TRUE(rc == UPNP_TEST_STATUS_OK );
	if(UPNP_TEST_STATUS_OK != rc)
	{
		printf("error in UpnpSetMaxSubscriptions, rc = %d\n",rc);
		UPNP_TESTS_LOG_ERROR(("UpnpSetMaxSubscriptions FAILED with %d",rc));
		return;
	}

	/* set the max subscription Timeout */
	rc = (uint32_t) UpnpSetMaxSubscriptionTimeOut( g_Device_Struct[0]->Dev_Hnd, 70 );
	ASSERT_TRUE(rc == UPNP_TEST_STATUS_OK );
	if(UPNP_TEST_STATUS_OK != rc)
	{
		printf("error in UpnpSetMaxSubscriptionTimeOut, rc = %d\n",rc);
		UPNP_TESTS_LOG_ERROR(("UpnpSetMaxSubscriptionTimeOut FAILED with %d",rc));
		return;
	}

	rc = Init_Device2( 1, ip_address, &port, 1, device_ServiceTypes2, DeviceType2, (Upnp_FunPtr)&DeviceCallbackEventHandler, desc_doc_name2, desc_doc_filename2);
	ASSERT_TRUE(rc == UPNP_TEST_STATUS_OK );
	if(UPNP_TEST_STATUS_OK != rc)
	{
		printf("error in Init_Device 2, rc = %d\n",rc);
		UPNP_TESTS_LOG_ERROR(("Init_Device 2 FAILED with %d",rc));
		return;
	}

	/* set the max subscriptions */
	rc = (uint32_t)UpnpSetMaxSubscriptions( g_Device_Struct[1]->Dev_Hnd, 10 );
	ASSERT_TRUE(rc == UPNP_TEST_STATUS_OK );
	if(UPNP_TEST_STATUS_OK != rc)
	{
		printf("error in UpnpSetMaxSubscriptions, rc = %d\n",rc);
		UPNP_TESTS_LOG_ERROR(("UpnpSetMaxSubscriptions FAILED with %d",rc));
		return;
	}

	/* set the max subscription Timeout */
	rc = (uint32_t) UpnpSetMaxSubscriptionTimeOut( g_Device_Struct[1]->Dev_Hnd, 70 );
	ASSERT_TRUE(rc == UPNP_TEST_STATUS_OK );
	if(UPNP_TEST_STATUS_OK != rc)
	{
		printf("error in UpnpSetMaxSubscriptionTimeOut, rc = %d\n",rc);
		UPNP_TESTS_LOG_ERROR(("UpnpSetMaxSubscriptionTimeOut FAILED with %d",rc));
		return;
	}

	clientCallbackStrategy = CALLBACK_STRATEGY_ENQUEUE;
	rc = Init_Client(0, ip_address, client_ServiceTypes, client_DeviceTypes, 2, (Upnp_FunPtr)&ClientCallbackEventHandler);
	ASSERT_TRUE(rc == UPNP_TEST_STATUS_OK );
	if(UPNP_TEST_STATUS_OK != rc)
	{
		printf("error in Init_Client, rc = %d\n",rc);
		UPNP_TESTS_LOG_ERROR(("Init_Client FAILED with %d",rc));
		return;
	}

	/* STEP 1 - Device 1 starts sending advertisement */
    rc = (uint32_t) UpnpSendAdvertisement(g_Device_Struct[0]->Dev_Hnd, 100 );
	ASSERT_TRUE(rc == UPNP_TEST_STATUS_OK );
    if( UPNP_TEST_STATUS_OK != rc)
    {
        UPNP_TESTS_LOG_ERROR(("device: UpnpSendAdvertisement FAILED with %d",rc));
        printf("device: UpnpSendAdvertisement FAILED with %d\n",rc);
    	return;
    }

	/* STEP 1 Bis - Device 2 starts sending advertisement */
    rc = (uint32_t) UpnpSendAdvertisement(g_Device_Struct[1]->Dev_Hnd, 100 );
	ASSERT_TRUE(rc == UPNP_TEST_STATUS_OK );
    if( UPNP_TEST_STATUS_OK != rc)
    {
        UPNP_TESTS_LOG_ERROR(("device: UpnpSendAdvertisement FAILED with %d",rc));
        printf("device: UpnpSendAdvertisement FAILED with %d\n",rc);
    	return;
    }

    /*STEP 2 - Client searchs for the service from its first search target*/
    rc = (uint32_t) UpnpSearchAsync(g_Client_Struct[0]->Cli_Hnd, 5, g_Client_Struct[0]->Target_List[0]->targetService, (void *) g_Client_Struct[0]);
	ASSERT_TRUE(rc == UPNP_TEST_STATUS_OK );
	if (UPNP_TEST_STATUS_OK != rc)
	{
		UPNP_TESTS_LOG_ERROR(("ctrlpt: UpnpSearchAsync FAILED with %d",rc));
		printf("ctrlpt: UpnpSearchAsync FAILED with %d\n",rc);
		return;
	}

	/*Process the event fifo to ensure the search got results*/
	rc = process_fifo(event_fifo, UPNP_DISCOVERY_SEARCH_RESULT, NULL, NULL, 10);
	ASSERT_TRUE(rc == UPNP_TEST_STATUS_OK );

    /*STEP 2 bis - Client searchs for the service from its second search target*/
    rc = (uint32_t) UpnpSearchAsync(g_Client_Struct[0]->Cli_Hnd, 5, g_Client_Struct[0]->Target_List[1]->targetService, (void *) g_Client_Struct[0]);
	ASSERT_TRUE(rc == UPNP_TEST_STATUS_OK );
	if (UPNP_TEST_STATUS_OK != rc)
	{
		UPNP_TESTS_LOG_ERROR(("ctrlpt: UpnpSearchAsync FAILED with %d",rc));
		printf("ctrlpt: UpnpSearchAsync FAILED with %d\n",rc);
		return;
	}

	/*Process the event fifo to ensure the search got results*/
	rc = process_fifo(event_fifo, UPNP_DISCOVERY_SEARCH_RESULT, NULL, NULL, 10);
	ASSERT_TRUE(rc == UPNP_TEST_STATUS_OK );

	/*STEP 3 - download the xml description file of the device 1*/
    ip_address = UpnpGetServerIpAddress();
	snprintf(xmlLocation1, DESC_URL_SIZE, "http://%s:%d/devicedesc1.xml", ip_address, port);

	rc = CtrlPointDownloadDescDoc(g_Client_Struct[0], xmlLocation1, &DescDoc1);
	ASSERT_TRUE(rc == UPNP_TEST_STATUS_OK );
	if( rc != UPNP_TEST_STATUS_OK )
	{
		UPNP_TESTS_LOG_ERROR(("ctrlpt: Error obtaining device description from %s -- error = %d", xmlLocation1, rc));
		printf("ctrlpt: Error obtaining device description from %s -- error = %d\n", xmlLocation1, rc);
	}

	/*STEP 4 - Subscribe client to device 1 using info from the downloaded xml file*/
	rc = CtrlPointAddDevice2( g_Client_Struct[0], DescDoc1,xmlLocation1, 42000U );
	ASSERT_TRUE(rc == UPNP_TEST_STATUS_OK );

	/*STEP 5 - Device 1 retrieves the Upnp_Subscription_Request and accepts it*/
    SubsEvent = (struct Upnp_Subscription_Request *)upnp_tests_malloc( sizeof (struct Upnp_Subscription_Request));
    /*Process the fifo to ensure subscription was received, keep the Event data for further use*/
    rc = process_fifo(event_fifo, UPNP_EVENT_SUBSCRIPTION_REQUEST, SubsEvent, NULL, 10);
	ASSERT_TRUE(rc == UPNP_TEST_STATUS_OK );
	if(rc == UPNP_TEST_STATUS_ERROR)
	{
		UPNP_TESTS_LOG_ERROR(("device: Subscription request was not received"));
		printf("device: Subscription request was not received\n");
		return;
	}

	rc = DeviceAcceptSubscription( g_Device_Struct[0], SubsEvent);
	ASSERT_TRUE(rc == UPNP_TEST_STATUS_OK );
	if(rc == UPNP_TEST_STATUS_ERROR)
	{
		UPNP_TESTS_LOG_WARN(("device: error with DeviceAcceptSubscription"));
		printf("device: DeviceAcceptSubscription FAILED\n");
	}

	e_event = (struct Upnp_Event *)upnp_tests_malloc(sizeof(struct Upnp_Event));
    /*Process the fifo to ensure subscription was accepted and that client receives events, process the Event data*/
    rc = process_fifo(event_fifo, UPNP_EVENT_RECEIVED, e_event, NULL, 10);
	ASSERT_TRUE(rc == UPNP_TEST_STATUS_OK );
    deviceRank = CtrlPointHandleEvent( g_Client_Struct[0], e_event->Sid, e_event->EventKey, e_event->ChangedVariables );

	/*STEP 3 Bis - download the xml description file of the device 2 */
	snprintf(xmlLocation2, DESC_URL_SIZE, "http://%s:%d/devicedesc2.xml", ip_address, port);

	rc = CtrlPointDownloadDescDoc(g_Client_Struct[0], xmlLocation2, &DescDoc2);
	ASSERT_TRUE(rc == UPNP_TEST_STATUS_OK );
	if( rc != UPNP_TEST_STATUS_OK )
	{
		UPNP_TESTS_LOG_ERROR(("ctrlpt: Error obtaining device description from %s -- error = %d", xmlLocation2, rc));
		printf("ctrlpt: Error obtaining device description from %s -- error = %d\n", xmlLocation2, rc);
	}

	/*STEP 4 Bis - Subscribe client to device 2 using info from the downloaded xml file*/
	rc = CtrlPointAddDevice2( g_Client_Struct[0], DescDoc2,xmlLocation2, 42000U);
	ASSERT_TRUE(rc == UPNP_TEST_STATUS_OK);

	/*STEP 5 Bis - Device 2 retrieves the Upnp_Subscription_Request and accepts it*/
    SubsEvent2 = (struct Upnp_Subscription_Request *)upnp_tests_malloc( sizeof (struct Upnp_Subscription_Request));
    /*Process the fifo to ensure subscription was received, keep the Event data for further use*/
    rc = process_fifo(event_fifo2, UPNP_EVENT_SUBSCRIPTION_REQUEST, SubsEvent2, NULL, 10);
	ASSERT_TRUE(rc == UPNP_TEST_STATUS_OK );
	if(rc == UPNP_TEST_STATUS_ERROR)
	{
		UPNP_TESTS_LOG_ERROR(("device: Subscription request was not received"));
		printf("device: Subscription request was not received\n");
		return;
	}

	rc = DeviceAcceptSubscription( g_Device_Struct[1], SubsEvent2);
	ASSERT_TRUE(rc == UPNP_TEST_STATUS_OK );
	if(rc == UPNP_TEST_STATUS_ERROR)
	{
		UPNP_TESTS_LOG_WARN(("device: error with DeviceAcceptSubscription"));
		printf("device: DeviceAcceptSubscription FAILED\n");
	}

	e_event2 = (struct Upnp_Event *)upnp_tests_malloc(sizeof(struct Upnp_Event));
    /*Process the fifo to ensure subscription was accepted and that client receives events, process the Event data*/
    rc = process_fifo(event_fifo, UPNP_EVENT_RECEIVED, e_event2, NULL, 10);
	ASSERT_TRUE(rc == UPNP_TEST_STATUS_OK );
    deviceRank2 = CtrlPointHandleEvent( g_Client_Struct[0], e_event2->Sid, e_event2->EventKey, e_event2->ChangedVariables );

    /*STEP 6 - Client sends action to device 1*/
    rc = CtrlPointSendActionAsync( g_Client_Struct[0], SERVICE_PICTURE, deviceRank, g_Client_Struct[0]->Target_List[0]->targetService ,"PictureEnabled", NULL, NULL,0,(Upnp_FunPtr) &ClientCallbackEventHandler );
	ASSERT_TRUE(rc == UPNP_TEST_STATUS_OK );
	if( rc != UPNP_TEST_STATUS_OK )
	{
		UPNP_TESTS_LOG_ERROR(("ctrlpt: Error sending action"));
		printf("ctrlpt: Error sending action\n");
	}

	action_req_event = (struct Upnp_Action_Request *)upnp_tests_malloc(sizeof(struct Upnp_Action_Request));
    /*Process the fifo to ensure action was received, keep the Event data for handling by the device*/
	rc = process_fifo(event_fifo, UPNP_CONTROL_ACTION_REQUEST, action_req_event, NULL, 10);
	ASSERT_TRUE(rc == UPNP_TEST_STATUS_OK );

	/*STEP 7 - Device 1 handles the action*/
	rc = (uint32_t) DeviceHandleActionRequest(g_Device_Struct[0],action_req_event);
	ASSERT_TRUE(rc == UPNP_TEST_STATUS_OK );
	if( rc != UPNP_TEST_STATUS_OK )
	{
		UPNP_TESTS_LOG_ERROR(("device: DeviceHandleActionRequest FAILED, %d", rc));
	}

    /*Process the fifo to ensure subscription was accepted and that client receives events, process the Event data*/
    rc = process_fifo(event_fifo, UPNP_CONTROL_ACTION_COMPLETE, NULL, NULL, 10);
	ASSERT_TRUE(rc == UPNP_TEST_STATUS_OK );

   /*STEP 6 Bis - Client sends action to device 2*/
	rc = CtrlPointSendActionAsync( g_Client_Struct[0], SERVICE_CONTROL, deviceRank2, g_Client_Struct[0]->Target_List[1]->targetService ,"PowerOn", NULL, NULL,0,(Upnp_FunPtr) &ClientCallbackEventHandler );
	ASSERT_TRUE(rc == UPNP_TEST_STATUS_OK );
	if( rc != UPNP_TEST_STATUS_OK )
	{
		UPNP_TESTS_LOG_ERROR(("ctrlpt: Error sending action"));
		printf("ctrlpt: Error sending action\n");
	}

	action_req_event2 = (struct Upnp_Action_Request *)upnp_tests_malloc(sizeof(struct Upnp_Action_Request));
	/*Process the fifo to ensure action was received, keep the Event data for handling by the device*/
	rc = process_fifo(event_fifo2, UPNP_CONTROL_ACTION_REQUEST, action_req_event2, NULL, 10);
	ASSERT_TRUE(rc == UPNP_TEST_STATUS_OK );

	/*STEP 7 Bis - Device 2 handles the action*/
	rc = (uint32_t) DeviceHandleActionRequest(g_Device_Struct[1],action_req_event2);
	ASSERT_TRUE(rc == UPNP_TEST_STATUS_OK );
	if( rc != UPNP_TEST_STATUS_OK )
	{
		UPNP_TESTS_LOG_ERROR(("device: DeviceHandleActionRequest FAILED, %d", rc));
	}

	/*Process the fifo to ensure subscription was accepted and that client receives events, process the Event data*/
	rc = process_fifo(event_fifo, UPNP_CONTROL_ACTION_COMPLETE, NULL, NULL, 10);
	ASSERT_TRUE(rc == UPNP_TEST_STATUS_OK );

	rc = UpnpUnRegisterRootDevice(g_Device_Struct[0]->Dev_Hnd);
	ASSERT_TRUE(rc == UPNP_TEST_STATUS_OK );
    if(rc != UPNP_TEST_STATUS_OK)
	{
		printf("use_case_main: Error in UpnpUnRegisterRootDevice, retCode = %d\n",rc);
	}

	rc = UpnpUnRegisterRootDevice(g_Device_Struct[1]->Dev_Hnd);
	ASSERT_TRUE(rc == UPNP_TEST_STATUS_OK );
    if(rc != UPNP_TEST_STATUS_OK)
	{
		printf("use_case_main: Error in UpnpUnRegisterRootDevice, retCode = %d\n",rc);
	}

	rc = UpnpUnRegisterClient(g_Client_Struct[0]->Cli_Hnd);
	ASSERT_TRUE(rc == UPNP_TEST_STATUS_OK );
    if(rc != UPNP_TEST_STATUS_OK)
	{
		printf("use_case_main: Error in UpnpUnRegisterClient, retCode = %d\n",rc);
	}

    rc = (uint32_t) UpnpFinish();
	ASSERT_TRUE(rc == UPNP_TEST_STATUS_OK );
    if(rc != UPNP_TEST_STATUS_OK)
    {
    	printf("use_case_main: Error in UpnpFinish, retCode = %d\n",rc);
    }

	rc = UpnpTerminateStack();
	ASSERT_TRUE(rc == UPNP_TEST_STATUS_OK );

    /*Clean up structures*/
    Device_destroy_g_Device_Struct();
	Ctrlpt_destroy_g_Client_Struct();

	upnp_tests_free(SubsEvent->UDN);
	upnp_tests_free(SubsEvent->ServiceId);
	upnp_tests_free(SubsEvent);

	upnp_tests_free(SubsEvent2->UDN);
	upnp_tests_free(SubsEvent2->ServiceId);
	upnp_tests_free(SubsEvent2);

	if (DescDoc1 != SYSTEMUTIL_XML_DOC_ILLEGAL_VALUE)
	{
		SYSTEMUTIL_XML_Document_free(DescDoc1);
	}

	if (DescDoc2 != SYSTEMUTIL_XML_DOC_ILLEGAL_VALUE)
	{
		SYSTEMUTIL_XML_Document_free(DescDoc2);
	}

    if (e_event->ChangedVariables != NULL)
    {
    	SYSTEMUTIL_XML_Document_free(e_event->ChangedVariables);
    }
    upnp_tests_free(e_event);

    if (e_event2->ChangedVariables != NULL)
    {
    	SYSTEMUTIL_XML_Document_free(e_event2->ChangedVariables);
    }
    upnp_tests_free(e_event2);

	if (action_req_event->ActionRequest != NULL)
	{
		SYSTEMUTIL_XML_Document_free(action_req_event->ActionRequest);
	}
	if (action_req_event->SoapHeader != NULL)
	{
		SYSTEMUTIL_XML_Document_free(action_req_event->SoapHeader);
	}
	upnp_tests_free(action_req_event);

	if (action_req_event2->ActionRequest != NULL)
	{
		SYSTEMUTIL_XML_Document_free(action_req_event2->ActionRequest);
	}

	if (action_req_event2->SoapHeader != NULL)
	{
		SYSTEMUTIL_XML_Document_free(action_req_event2->SoapHeader);
	}
	upnp_tests_free(action_req_event2);

	free_UPNP_fifo(event_fifo);
	free_UPNP_fifo(event_fifo2);

    UPNP_TESTS_LOG_FN_EXIT(0);
    printf("exiting use case upnp_use_case_1_client_2_devices\n");

    return;
}

/********************************************************************************
 * upnp_use_case_1_client_2_devices
 * Nominal use case with One Client and One Device
 *
  	STEP 1 - Device 1 starts sending advertisement
	STEP 1 Bis - Device 2 starts sending advertisement
    STEP 2 - Client searchs for the service from its first search target
    STEP 2 bis - Client searchs for the service from its second search target
	STEP 3 - download the xml description file of the device 1
	STEP 4 - Subscribe client to device 1 using info from the downloaded xml file
	STEP 5 - Device 1 retrieves the Upnp_Subscription_Request and accepts it
	STEP 3 Bis - download the xml description file of the device 2
	STEP 4 Bis - Subscribe client to device 2 using info from the downloaded xml file
	STEP 5 Bis - Device 2 retrieves the Upnp_Subscription_Request and accepts it
    STEP 6 - Client sends action to device 1
	STEP 7 - Device 1 handles the action
	STEP 8 - Unregister device 1
	STEP 6 Bis - Client sends action to device 2
	STEP 7 Bis - Device 2 handles the action
	STEP 8 Bis - Unregister device 2

 ********************************************************************************/
void upnp_use_case_alias_testing(void)
{
	uint32_t rc = UPNP_TEST_STATUS_OK;
	const char * ip_address = NULL;
	unsigned short port = 49153U;
	const char * DeviceType1 = "urn:schemas-upnp-org:device:servicedevice:1";
	const char * DeviceType2 = "urn:schemas-upnp-org:device:servicedevice:1";
	const char *client_ServiceTypes[] = {"urn:schemas-upnp-org:service:servicepicture:1",  "urn:schemas-upnp-org:service:servicecontrol:1"};
	const char *client_DeviceTypes[] = {"urn:schemas-upnp-org:device:servicedevice:1", "urn:schemas-upnp-org:device:servicedevice:1"};
	const char *device_ServiceTypes1[] = {"urn:schemas-upnp-org:service:servicepicture:1"};
	const char *device_ServiceTypes2[] = {"urn:schemas-upnp-org:service:servicecontrol:1"};
	char desc_doc_name1[]="description0.xml";
	char desc_doc_name2[]="description1.xml";

    SYSTEMUTIL_XML_Document_t DescDoc1 = NULL;
	char xmlLocation1[DESC_URL_SIZE];
    SYSTEMUTIL_XML_Document_t DescDoc2 = NULL;
	char xmlLocation2[DESC_URL_SIZE];
	struct Upnp_Subscription_Request *SubsEvent;
	struct Upnp_Event * e_event;
	struct Upnp_Event * e_event2;
	int deviceRank, deviceRank2;
	struct Upnp_Subscription_Request *SubsEvent2;
	struct Upnp_Action_Request *action_req_event;
	struct Upnp_Action_Request *action_req_event2;

	char * desc_buffer1 = "<?xml version=\"1.0\"?>"
			"<root xmlns=\"urn:schemas-upnp-org:device-1-0\">"
			"<specVersion>"
			"	<major>1</major>"
			"	<minor>0</minor>"
			"</specVersion>"
			"<device>"
			"	<deviceType>urn:schemas-upnp-org:device:servicedevice:1</deviceType>"
			"	<friendlyName>UPnP test service device number 1</friendlyName>"
			"	<manufacturer>NDS corp</manufacturer>"
			"	<manufacturerURL>http://www.nds.com</manufacturerURL>"
			"	<modelDescription>UPnP test service device 1.0</modelDescription>"
			"	<modelName>ServiceDevice</modelName>"
			"	<modelNumber>1.0</modelNumber>"
			"	<modelURL>http://www.nds.com/test</modelURL>"
			"	<serialNumber>444666444666</serialNumber>"
			"	<UDN>uuid:Upnp-ServiceDevice-1_0-444666444666</UDN>"
			"	<UPC>294466651</UPC>"
			"	<serviceList>"
			"		<service>"
			"	    	<serviceType>urn:schemas-upnp-org:service:servicepicture:1</serviceType>"
			"	        <serviceId>urn:upnp-org:serviceId:servicepicture1</serviceId>"
			"	        <controlURL>/upnp/picture/servicepicture1</controlURL>"
			"	        <eventSubURL>/upnp/event/servicepicture1</eventSubURL>"
			"	        <SCPDURL>/servicepictureSCPD.xml</SCPDURL>"
			"	    </service>"
			"	</serviceList>"
			"	<presentationURL>/tvdevicepres.html</presentationURL>"
			"</device>"
			"</root>";


	char * desc_buffer2 = "<?xml version=\"1.0\"?> "
			"<root xmlns=\"urn:schemas-upnp-org:device-1-0\">"
			"<specVersion>"
			"<major>1</major>"
			"<minor>0</minor>"
			"</specVersion>"
			"<device>"
			"<deviceType>urn:schemas-upnp-org:device:servicedevice:1</deviceType>"
			"<friendlyName>UPnP test service device number 2</friendlyName>"
			"<manufacturer>NDS corp</manufacturer>"
			"<manufacturerURL>http://www.nds.com</manufacturerURL>"
			"<modelDescription>UPnP test service device 1.0</modelDescription>"
			"<modelName>ServiceDevice</modelName>"
			"<modelNumber>1.0</modelNumber>"
			"<modelURL>http://www.nds.com/test</modelURL>"
			"<serialNumber>123456789001</serialNumber>"
			"<UDN>uuid:Upnp-ServiceDevice-1_0-1234567890001</UDN>"
			"<UPC>123456789</UPC>"
			"<serviceList>"
			"<service>"
			"<serviceType>urn:schemas-upnp-org:service:servicecontrol:1</serviceType>"
			"<serviceId>urn:upnp-org:serviceId:servicecontrol1</serviceId>"
			"<controlURL>/upnp/control/servicecontrol1</controlURL>"
			"<eventSubURL>/upnp/event/servicecontrol1</eventSubURL>"
			"<SCPDURL>/servicecontrolSCPD.xml</SCPDURL>"
			"</service>"
			"</serviceList>"
			"<presentationURL>/tvdevicepres.html</presentationURL>"
			"</device>"
			"</root>";

    UPNP_TESTS_LOG_FN_ENTRY("upnp_use_case_alias_testing");
    printf("entering use case upnp_use_case_alias_testing\n");

    event_fifo = (Upnp_FIFO *)upnp_tests_malloc( sizeof (Upnp_FIFO) );
	memset(event_fifo,0,sizeof(Upnp_FIFO));

	rc = SYSTEMUTIL_THR_MutexInit(&(event_fifo->FIFOMutex),NULL,g_UPNP_test_context);
	ASSERT_TRUE(rc == SYSTEMUTIL_STATUS_OK );
	if (rc != SYSTEMUTIL_STATUS_OK )
	{
		UPNP_TESTS_LOG_ERROR(("upnp_use_case_alias_testing: SYSTEMUTIL_THR_MutexInit FAILED"));
		printf("upnp_use_case_alias_testing: SYSTEMUTIL_THR_MutexInit FAILED\n");
		return;
	}

    event_fifo2 = (Upnp_FIFO *)upnp_tests_malloc( sizeof (Upnp_FIFO) );
	memset(event_fifo2,0,sizeof(Upnp_FIFO));

	rc = SYSTEMUTIL_THR_MutexInit(&(event_fifo2->FIFOMutex),NULL,g_UPNP_test_context);
	ASSERT_TRUE(rc == SYSTEMUTIL_STATUS_OK );
	if (rc != SYSTEMUTIL_STATUS_OK )
	{
		UPNP_TESTS_LOG_ERROR(("upnp_use_case_alias_testing: SYSTEMUTIL_THR_MutexInit FAILED"));
		printf("upnp_use_case_alias_testing: SYSTEMUTIL_THR_MutexInit FAILED\n");
		return;
	}

    init_g_Struct();

	rc = UpnpInitializeStack();
	ASSERT_TRUE(rc == UPNP_TEST_STATUS_OK );

    rc = UpnpInit( ip_address);
	ASSERT_TRUE(rc == UPNP_TEST_STATUS_OK );
	if(UPNP_TEST_STATUS_OK != rc)
	{
		printf("error in upnpinit, rc = %d\n",rc);
		UPNP_TESTS_LOG_ERROR(("UpnpInit FAILED with %d",rc));
		return;
	}

	deviceCallbackStrategy = CALLBACK_STRATEGY_ENQUEUE_BASED_ON_COOKIE;
	rc = Init_Device3( 0, ip_address, &port, 1, device_ServiceTypes1, DeviceType1, (Upnp_FunPtr)&DeviceCallbackEventHandler, desc_doc_name1, desc_buffer1);
	ASSERT_TRUE(rc == UPNP_TEST_STATUS_OK );
	if(UPNP_TEST_STATUS_OK != rc)
	{
		printf("error in Init_Device, rc = %d\n",rc);
		UPNP_TESTS_LOG_ERROR(("Init_Device FAILED with %d",rc));
		return;
	}

	/* set the max subscriptions */
	rc = (uint32_t)UpnpSetMaxSubscriptions( g_Device_Struct[0]->Dev_Hnd, 10 );
	ASSERT_TRUE(rc == UPNP_TEST_STATUS_OK );
	if(UPNP_TEST_STATUS_OK != rc)
	{
		printf("error in UpnpSetMaxSubscriptions, rc = %d\n",rc);
		UPNP_TESTS_LOG_ERROR(("UpnpSetMaxSubscriptions FAILED with %d",rc));
		return;
	}

	/* set the max subscription Timeout */
	rc = (uint32_t) UpnpSetMaxSubscriptionTimeOut( g_Device_Struct[0]->Dev_Hnd, 70 );
	ASSERT_TRUE(rc == UPNP_TEST_STATUS_OK );
	if(UPNP_TEST_STATUS_OK != rc)
	{
		printf("error in UpnpSetMaxSubscriptionTimeOut, rc = %d\n",rc);
		UPNP_TESTS_LOG_ERROR(("UpnpSetMaxSubscriptionTimeOut FAILED with %d",rc));
		return;
	}

	rc = Init_Device3( 1, ip_address, &port, 1, device_ServiceTypes2, DeviceType2, (Upnp_FunPtr)&DeviceCallbackEventHandler, desc_doc_name2, desc_buffer2);
	ASSERT_TRUE(rc == UPNP_TEST_STATUS_OK );
	if(UPNP_TEST_STATUS_OK != rc)
	{
		printf("error in Init_Device, rc = %d\n",rc);
		UPNP_TESTS_LOG_ERROR(("Init_Device FAILED with %d",rc));
		return;
	}

	/* set the max subscriptions */
	rc = (uint32_t)UpnpSetMaxSubscriptions( g_Device_Struct[1]->Dev_Hnd, 10 );
	ASSERT_TRUE(rc == UPNP_TEST_STATUS_OK );
	if(UPNP_TEST_STATUS_OK != rc)
	{
		printf("error in UpnpSetMaxSubscriptions, rc = %d\n",rc);
		UPNP_TESTS_LOG_ERROR(("UpnpSetMaxSubscriptions FAILED with %d",rc));
		return;
	}

	/* set the max subscription Timeout */
	rc = (uint32_t) UpnpSetMaxSubscriptionTimeOut( g_Device_Struct[1]->Dev_Hnd, 70 );
	ASSERT_TRUE(rc == UPNP_TEST_STATUS_OK );
	if(UPNP_TEST_STATUS_OK != rc)
	{
		printf("error in UpnpSetMaxSubscriptionTimeOut, rc = %d\n",rc);
		UPNP_TESTS_LOG_ERROR(("UpnpSetMaxSubscriptionTimeOut FAILED with %d",rc));
		return;
	}

	clientCallbackStrategy = CALLBACK_STRATEGY_ENQUEUE;
	rc = Init_Client(0, ip_address, client_ServiceTypes, client_DeviceTypes, 2, (Upnp_FunPtr)&ClientCallbackEventHandler);
	ASSERT_TRUE(rc == UPNP_TEST_STATUS_OK );
	if(UPNP_TEST_STATUS_OK != rc)
	{
		printf("error in Init_Client, rc = %d\n",rc);
		UPNP_TESTS_LOG_ERROR(("Init_Client FAILED with %d",rc));
		return;
	}

	/* STEP 1 - Device 1 starts sending advertisement */
    rc = (uint32_t) UpnpSendAdvertisement(g_Device_Struct[0]->Dev_Hnd, 100 );
	ASSERT_TRUE(rc == UPNP_TEST_STATUS_OK );
    if( UPNP_TEST_STATUS_OK != rc)
    {
        UPNP_TESTS_LOG_ERROR(("device: UpnpSendAdvertisement FAILED with %d",rc));
        printf("device: UpnpSendAdvertisement FAILED with %d\n",rc);
    	return;
    }

	/* STEP 1 Bis - Device 2 starts sending advertisement */
    rc = (uint32_t) UpnpSendAdvertisement(g_Device_Struct[1]->Dev_Hnd, 100 );
	ASSERT_TRUE(rc == UPNP_TEST_STATUS_OK );
    if( UPNP_TEST_STATUS_OK != rc)
    {
        UPNP_TESTS_LOG_ERROR(("device: UpnpSendAdvertisement FAILED with %d",rc));
        printf("device: UpnpSendAdvertisement FAILED with %d\n",rc);
    	return;
    }

    /*STEP 2 - Client searchs for the service from its first search target*/
    rc = (uint32_t) UpnpSearchAsync(g_Client_Struct[0]->Cli_Hnd, 5, g_Client_Struct[0]->Target_List[0]->targetService, (void *) g_Client_Struct[0]);
	ASSERT_TRUE(rc == UPNP_TEST_STATUS_OK );
	if (UPNP_TEST_STATUS_OK != rc)
	{
		UPNP_TESTS_LOG_ERROR(("ctrlpt: UpnpSearchAsync FAILED with %d",rc));
		printf("ctrlpt: UpnpSearchAsync FAILED with %d\n",rc);
		return;
	}

	/*Process the event fifo to ensure the search got results*/
	rc = process_fifo(event_fifo, UPNP_DISCOVERY_SEARCH_RESULT, NULL, NULL, 10);
	ASSERT_TRUE(rc == UPNP_TEST_STATUS_OK );

    /*STEP 2 bis - Client searchs for the service from its second search target*/
    rc = (uint32_t) UpnpSearchAsync(g_Client_Struct[0]->Cli_Hnd, 5, g_Client_Struct[0]->Target_List[1]->targetService, (void *) g_Client_Struct[0]);
	ASSERT_TRUE(rc == UPNP_TEST_STATUS_OK );
	if (UPNP_TEST_STATUS_OK != rc)
	{
		UPNP_TESTS_LOG_ERROR(("ctrlpt: UpnpSearchAsync FAILED with %d",rc));
		printf("ctrlpt: UpnpSearchAsync FAILED with %d\n",rc);
		return;
	}

	/*Process the event fifo to ensure the search got results*/
	rc = process_fifo(event_fifo, UPNP_DISCOVERY_SEARCH_RESULT, NULL, NULL, 10);
	ASSERT_TRUE(rc == UPNP_TEST_STATUS_OK );

	/*STEP 3 - download the xml description file of the device 1*/
    ip_address = UpnpGetServerIpAddress();
    snprintf(xmlLocation1, DESC_URL_SIZE, "http://%s:%d/%s", ip_address, port, desc_doc_name1);

	rc = CtrlPointDownloadDescDoc(g_Client_Struct[0], xmlLocation1, &DescDoc1);
	ASSERT_TRUE(rc == UPNP_TEST_STATUS_OK );
	if( rc != UPNP_TEST_STATUS_OK )
	{
		UPNP_TESTS_LOG_ERROR(("ctrlpt: Error obtaining device description from %s -- error = %d", xmlLocation1, rc));
		printf("ctrlpt: Error obtaining device description from %s -- error = %d\n", xmlLocation1, rc);
	}

	/*STEP 4 - Subscribe client to device 1 using info from the downloaded xml file*/
	rc = CtrlPointAddDevice2( g_Client_Struct[0], DescDoc1,xmlLocation1, 42000U );
	ASSERT_TRUE(rc == UPNP_TEST_STATUS_OK );

	/*STEP 5 - Device 1 retrieves the Upnp_Subscription_Request and accepts it*/
    SubsEvent = (struct Upnp_Subscription_Request *)upnp_tests_malloc( sizeof (struct Upnp_Subscription_Request));
    /*Process the fifo to ensure subscription was received, keep the Event data for further use*/
    rc = process_fifo(event_fifo, UPNP_EVENT_SUBSCRIPTION_REQUEST, SubsEvent, NULL, 10);
	ASSERT_TRUE(rc == UPNP_TEST_STATUS_OK );
	if(rc == UPNP_TEST_STATUS_ERROR)
	{
		UPNP_TESTS_LOG_ERROR(("device: Subscription request was not received"));
		printf("device: Subscription request was not received\n");
		return;
	}

	rc = DeviceAcceptSubscription( g_Device_Struct[0], (struct Upnp_Subscription_Request *) SubsEvent);
	ASSERT_TRUE(rc == UPNP_TEST_STATUS_OK );
	if(rc == UPNP_TEST_STATUS_ERROR)
	{
		UPNP_TESTS_LOG_WARN(("device: error with DeviceAcceptSubscription"));
		printf("device: DeviceAcceptSubscription FAILED\n");
	}

	e_event = (struct Upnp_Event *)upnp_tests_malloc(sizeof(struct Upnp_Event));
    /*Process the fifo to ensure subscription was accepted and that client receives events, process the Event data*/
    rc = process_fifo(event_fifo, UPNP_EVENT_RECEIVED, e_event, NULL, 10);
	ASSERT_TRUE(rc == UPNP_TEST_STATUS_OK );
    deviceRank = CtrlPointHandleEvent( g_Client_Struct[0], e_event->Sid, e_event->EventKey, e_event->ChangedVariables );

	/*STEP 3 Bis - download the xml description file of the device 2 */
    snprintf(xmlLocation2, DESC_URL_SIZE, "http://%s:%d/%s", ip_address, port, desc_doc_name2);

	rc = CtrlPointDownloadDescDoc(g_Client_Struct[0], xmlLocation2, &DescDoc2);
	ASSERT_TRUE(rc == UPNP_TEST_STATUS_OK );
	if( rc != UPNP_TEST_STATUS_OK )
	{
		UPNP_TESTS_LOG_ERROR(("ctrlpt: Error obtaining device description from %s -- error = %d", xmlLocation2, rc));
		printf("ctrlpt: Error obtaining device description from %s -- error = %d\n", xmlLocation2, rc);
	}

	/*STEP 4 Bis - Subscribe client to device 2 using info from the downloaded xml file*/
	rc = CtrlPointAddDevice2( g_Client_Struct[0], DescDoc2,xmlLocation2, 42000U);
	ASSERT_TRUE(rc == UPNP_TEST_STATUS_OK );

	/*STEP 5 Bis - Device 2 retrieves the Upnp_Subscription_Request and accepts it*/
    SubsEvent2 = (struct Upnp_Subscription_Request *)upnp_tests_malloc( sizeof (struct Upnp_Subscription_Request));
    /*Process the fifo to ensure subscription was received, keep the Event data for further use*/
    rc = process_fifo(event_fifo2, UPNP_EVENT_SUBSCRIPTION_REQUEST, SubsEvent2, NULL, 10);
	ASSERT_TRUE(rc == UPNP_TEST_STATUS_OK );
	if(rc == UPNP_TEST_STATUS_ERROR)
	{
		UPNP_TESTS_LOG_ERROR(("device: Subscription request was not received"));
		printf("device: Subscription request was not received\n");
		return;
	}

	rc = DeviceAcceptSubscription( g_Device_Struct[1], (struct Upnp_Subscription_Request *) SubsEvent2);
	ASSERT_TRUE(rc == UPNP_TEST_STATUS_OK );
	if(rc == UPNP_TEST_STATUS_ERROR)
	{
		UPNP_TESTS_LOG_WARN(("device: error with DeviceAcceptSubscription"));
		printf("device: DeviceAcceptSubscription FAILED\n");
	}

	e_event2 = (struct Upnp_Event *)upnp_tests_malloc(sizeof(struct Upnp_Event));
    /*Process the fifo to ensure subscription was accepted and that client receives events, process the Event data*/
    rc = process_fifo(event_fifo, UPNP_EVENT_RECEIVED, e_event2, NULL, 10);
	ASSERT_TRUE(rc == UPNP_TEST_STATUS_OK );
    deviceRank2 = CtrlPointHandleEvent( g_Client_Struct[0], e_event2->Sid, e_event2->EventKey, e_event2->ChangedVariables );

    /*STEP 6 - Client sends action to device 1*/
    rc = CtrlPointSendActionAsync( g_Client_Struct[0], SERVICE_PICTURE, deviceRank, g_Client_Struct[0]->Target_List[0]->targetService ,"PictureEnabled", NULL, NULL,0,(Upnp_FunPtr) &ClientCallbackEventHandler );
	ASSERT_TRUE(rc == UPNP_TEST_STATUS_OK );
	if( rc != UPNP_TEST_STATUS_OK )
	{
		UPNP_TESTS_LOG_ERROR(("ctrlpt: Error sending action"));
		printf("ctrlpt: Error sending action\n");
	}

	action_req_event = (struct Upnp_Action_Request *)upnp_tests_malloc(sizeof(struct Upnp_Action_Request));
    /*Process the fifo to ensure action was received, keep the Event data for handling by the device*/
	rc = process_fifo(event_fifo, UPNP_CONTROL_ACTION_REQUEST, action_req_event, NULL, 10);
	ASSERT_TRUE(rc == UPNP_TEST_STATUS_OK );

	/*STEP 7 - Device 1 handles the action*/
	rc = (uint32_t) DeviceHandleActionRequest(g_Device_Struct[0],action_req_event);
	ASSERT_TRUE(rc == UPNP_TEST_STATUS_OK );
	if( rc != UPNP_TEST_STATUS_OK )
	{
		UPNP_TESTS_LOG_ERROR(("device: DeviceHandleActionRequest FAILED, %d", rc));
		printf("device: DeviceHandleActionRequest FAILED, %d\n", rc);
	}

    /*Process the fifo to ensure subscription was accepted and that client receives events, process the Event data*/
    rc = process_fifo(event_fifo, UPNP_CONTROL_ACTION_COMPLETE, NULL, NULL, 10);
	ASSERT_TRUE(rc == UPNP_TEST_STATUS_OK );

	/*STEP 8 - Unregister device 1*/
	rc = UpnpUnRegisterRootDevice(g_Device_Struct[0]->Dev_Hnd);
	ASSERT_TRUE(rc == UPNP_TEST_STATUS_OK );
	if(rc != UPNP_TEST_STATUS_OK)
	{
		printf("use_case_main: Error in UpnpUnRegisterRootDevice, retCode = %d\n",rc);
	}

	/*STEP 6 Bis - Client sends action to device 2*/
	rc = CtrlPointSendActionAsync( g_Client_Struct[0], SERVICE_CONTROL, deviceRank2, g_Client_Struct[0]->Target_List[1]->targetService ,"PowerOn", NULL, NULL,0,(Upnp_FunPtr) &ClientCallbackEventHandler );
	ASSERT_TRUE(rc == UPNP_TEST_STATUS_OK );
	if( rc != UPNP_TEST_STATUS_OK )
	{
		UPNP_TESTS_LOG_ERROR(("ctrlpt: Error sending action"));
		printf("ctrlpt: Error sending action\n");
	}

	action_req_event2 = (struct Upnp_Action_Request *)upnp_tests_malloc(sizeof(struct Upnp_Action_Request));
	/*Process the fifo to ensure action was received, keep the Event data for handling by the device*/
	rc = process_fifo(event_fifo2, UPNP_CONTROL_ACTION_REQUEST, action_req_event2, NULL, 10);
	ASSERT_TRUE(rc == UPNP_TEST_STATUS_OK );

	/*STEP 7 Bis - Device 2 handles the action*/
	rc = (uint32_t) DeviceHandleActionRequest(g_Device_Struct[1],action_req_event2);
	ASSERT_TRUE(rc == UPNP_TEST_STATUS_OK );
	if( rc != UPNP_TEST_STATUS_OK )
	{
		UPNP_TESTS_LOG_ERROR(("device: DeviceHandleActionRequest FAILED, %d", rc));
		printf("device: DeviceHandleActionRequest FAILED, %d\n", rc);
	}

	/*Process the fifo to ensure subscription was accepted and that client receives events, process the Event data*/
	rc = process_fifo(event_fifo, UPNP_CONTROL_ACTION_COMPLETE, NULL, NULL, 10);
	ASSERT_TRUE(rc == UPNP_TEST_STATUS_OK );

	/*STEP 8 Bis- Unregister device 2*/
	rc = UpnpUnRegisterRootDevice(g_Device_Struct[1]->Dev_Hnd);
	ASSERT_TRUE(rc == UPNP_TEST_STATUS_OK );
    if(rc != UPNP_TEST_STATUS_OK)
	{
		printf("use_case_main: Error in UpnpUnRegisterRootDevice, retCode = %d\n",rc);
	}

	rc = UpnpUnRegisterClient(g_Client_Struct[0]->Cli_Hnd);
	ASSERT_TRUE(rc == UPNP_TEST_STATUS_OK );
    if(rc != UPNP_TEST_STATUS_OK)
	{
		printf("use_case_main: Error in UpnpUnRegisterClient, retCode = %d\n",rc);
	}

    rc = (uint32_t) UpnpFinish();
	ASSERT_TRUE(rc == UPNP_TEST_STATUS_OK );
    if(rc != UPNP_TEST_STATUS_OK)
    {
    	printf("use_case_main: Error in UpnpFinish, retCode = %d\n",rc);
    }

	rc = UpnpTerminateStack();
	ASSERT_TRUE(rc == UPNP_TEST_STATUS_OK );

    /*Clean up structures*/
    Device_destroy_g_Device_Struct();
	Ctrlpt_destroy_g_Client_Struct();

	upnp_tests_free(SubsEvent->UDN);
	upnp_tests_free(SubsEvent->ServiceId);
	upnp_tests_free(SubsEvent);

	upnp_tests_free(SubsEvent2->UDN);
	upnp_tests_free(SubsEvent2->ServiceId);
	upnp_tests_free(SubsEvent2);

	if (DescDoc1 != SYSTEMUTIL_XML_DOC_ILLEGAL_VALUE)
	{
		SYSTEMUTIL_XML_Document_free(DescDoc1);
	}
	if (DescDoc2 != SYSTEMUTIL_XML_DOC_ILLEGAL_VALUE)
	{
		SYSTEMUTIL_XML_Document_free(DescDoc2);
	}

    if (e_event->ChangedVariables != NULL)
    {
    	SYSTEMUTIL_XML_Document_free(e_event->ChangedVariables);
    }
	upnp_tests_free(e_event);
    if (e_event2->ChangedVariables != NULL)
    {
    	SYSTEMUTIL_XML_Document_free(e_event2->ChangedVariables);
    }
	upnp_tests_free(e_event2);

	if (action_req_event->ActionRequest != NULL)
	{
		SYSTEMUTIL_XML_Document_free(action_req_event->ActionRequest);
	}
	if (action_req_event->SoapHeader != NULL)
	{
		SYSTEMUTIL_XML_Document_free(action_req_event->SoapHeader);
	}
	upnp_tests_free(action_req_event);

	if (action_req_event2->ActionRequest != NULL)
	{
		SYSTEMUTIL_XML_Document_free(action_req_event2->ActionRequest);
	}
	if (action_req_event2->SoapHeader != NULL)
	{
		SYSTEMUTIL_XML_Document_free(action_req_event2->SoapHeader);
	}
	upnp_tests_free(action_req_event2);

	free_UPNP_fifo(event_fifo);
	free_UPNP_fifo(event_fifo2);

    UPNP_TESTS_LOG_FN_EXIT(0);
    printf("exiting use case upnp_use_case_alias_testing\n");
    return;
}

/********************************************************************************
 * upnp_use_case_deprecated_API
 * Tests the query var status Synchronous and Asynchronous functions

   	STEP 1 - Device starts sending advertisement
    STEP 2 - Client searchs for the servicepicture service
	STEP 3 - download the xml description file of the device
	STEP 4 - Subscribe client to device using info from the downloaded xml file
	STEP 5  tests the Asynchronous API : UPnPQueryVarStatusAsync
	STEP 6  tests the Synchronous API : UPnPQueryVarStatus
	STEP 7 - Client sends unsubscription request using its SID

 ********************************************************************************/
void upnp_use_case_deprecated_API(void)
{
	uint32_t rc = UPNP_TEST_STATUS_OK;
	char * ip_address = NULL;
	unsigned short port = 49153U;
	const char *device_ServiceTypes[] = { "urn:schemas-upnp-org:service:servicecontrol:1", "urn:schemas-upnp-org:service:servicepicture:1"};
	const char *device_ServiceTypes1[] = { "urn:schemas-upnp-org:service:servicecontrol:1"};
	const char *device_DeviceTypes0[] = {"urn:schemas-upnp-org:device:servicedevice:1"};
	const char desc_doc_name[]="devicedesc.xml";
	const char desc_doc_filename[]="/NDS/config/devicedesc.xml";
	char xmlLocation[DESC_URL_SIZE];
    SYSTEMUTIL_XML_Document_t DescDoc = NULL;
	struct Upnp_Subscription_Request *SubsEvent;
	struct Upnp_Event * e_event;
	int deviceRank;
	struct Upnp_State_Var_Request *getVarReq;
	struct Upnp_State_Var_Complete* getVarCmplte;
	char * VarStatus0 = NULL;
    /*struct Handle_Info *HndInfo; */

    UPNP_TESTS_LOG_FN_ENTRY("upnp_use_case_deprecated_API");
    printf("entering use case upnp_use_case_deprecated_API\n");

    event_fifo = (Upnp_FIFO *)upnp_tests_malloc( sizeof (Upnp_FIFO) );
	memset(event_fifo,0,sizeof(Upnp_FIFO));

	rc = SYSTEMUTIL_THR_MutexInit(&(event_fifo->FIFOMutex),NULL,g_UPNP_test_context);
	ASSERT_TRUE(rc == SYSTEMUTIL_STATUS_OK );
	if (rc != SYSTEMUTIL_STATUS_OK )
	{
		UPNP_TESTS_LOG_ERROR(("SYSTEMUTIL_THR_MutexInit FAILED"));
		printf("SYSTEMUTIL_THR_MutexInit FAILED\n");
		return;
	}

    init_g_Struct();

	rc = UpnpInitializeStack();
	ASSERT_TRUE(rc == UPNP_TEST_STATUS_OK );

    rc = UpnpInit( ip_address);
	ASSERT_TRUE(rc == UPNP_TEST_STATUS_OK );
	if(UPNP_TEST_STATUS_OK != rc)
	{
		printf("error in upnpinit, rc = %d\n",rc);
		UPNP_TESTS_LOG_ERROR(("UpnpInit FAILED with %d",rc));
		return;
	}

	deviceCallbackStrategy = CALLBACK_STRATEGY_ANSWER_GETVAR_REQUESTS_AND_ENQUEUE;
	rc = Init_Device( 0, ip_address, &port, 2, device_ServiceTypes, device_DeviceTypes0[0], (Upnp_FunPtr)&DeviceCallbackEventHandler, desc_doc_name, desc_doc_filename);
	ASSERT_TRUE(rc == UPNP_TEST_STATUS_OK );
	if(UPNP_TEST_STATUS_OK != rc)
	{
		printf("error in Init_Device, rc = %d\n",rc);
		UPNP_TESTS_LOG_ERROR(("Init_Device FAILED with %d",rc));
		return;
	}

	/* set the max subscriptions */
	rc = (uint32_t)UpnpSetMaxSubscriptions( g_Device_Struct[0]->Dev_Hnd, 10 );
	ASSERT_TRUE(rc == UPNP_TEST_STATUS_OK );
	if(UPNP_TEST_STATUS_OK != rc)
	{
		printf("error in UpnpSetMaxSubscriptions, rc = %d\n",rc);
		UPNP_TESTS_LOG_ERROR(("UpnpSetMaxSubscriptions FAILED with %d",rc));
		return;
	}

	/* set the max subscription Timeout */
	rc = (uint32_t) UpnpSetMaxSubscriptionTimeOut( g_Device_Struct[0]->Dev_Hnd, 70 );
	ASSERT_TRUE(rc == UPNP_TEST_STATUS_OK );
	if(UPNP_TEST_STATUS_OK != rc)
	{
		printf("error in UpnpSetMaxSubscriptionTimeOut, rc = %d\n",rc);
		UPNP_TESTS_LOG_ERROR(("UpnpSetMaxSubscriptionTimeOut FAILED with %d",rc));
		return;
	}

	clientCallbackStrategy = CALLBACK_STRATEGY_ENQUEUE;
	rc = Init_Client(0, ip_address, device_ServiceTypes1, device_DeviceTypes0, 1, (Upnp_FunPtr)&ClientCallbackEventHandler);
	ASSERT_TRUE(rc == UPNP_TEST_STATUS_OK );
	if(UPNP_TEST_STATUS_OK != rc)
	{
		printf("error in Init_Client, rc = %d\n",rc);
		UPNP_TESTS_LOG_ERROR(("Init_Client FAILED with %d",rc));
		return;
	}

	/* STEP 1 - Device starts sending advertisement */
    rc = (uint32_t) UpnpSendAdvertisement(g_Device_Struct[0]->Dev_Hnd, 100 );
	ASSERT_TRUE(rc == UPNP_TEST_STATUS_OK );
    if( UPNP_TEST_STATUS_OK != rc)
    {
        UPNP_TESTS_LOG_ERROR(("device: UpnpSendAdvertisement FAILED with %d",rc));
        printf("device: UpnpSendAdvertisement FAILED with %d\n",rc);
    	return;
    }

    /*STEP 2 - Client searchs for the service from its search target*/
    rc = (uint32_t) UpnpSearchAsync(g_Client_Struct[0]->Cli_Hnd, 5, g_Client_Struct[0]->Target_List[0]->targetService, (void *) g_Client_Struct[0]);
	ASSERT_TRUE(rc == UPNP_TEST_STATUS_OK );
	if (UPNP_TEST_STATUS_OK != rc)
	{
		UPNP_TESTS_LOG_ERROR(("ctrlpt: UpnpSearchAsync FAILED with %d",rc));
		printf("ctrlpt: UpnpSearchAsync FAILED with %d\n",rc);
		return;
	}

	/*Process the event fifo to ensure the search got results*/
	rc = process_fifo(event_fifo, UPNP_DISCOVERY_SEARCH_RESULT, NULL, NULL, 10);
	ASSERT_TRUE(rc == UPNP_TEST_STATUS_OK );

    ip_address = UpnpGetServerIpAddress();

	snprintf(xmlLocation, DESC_URL_SIZE, "http://%s:%d/devicedesc.xml", ip_address, port);

	/*STEP 3 - download the xml description file of the device*/
	rc = CtrlPointDownloadDescDoc(g_Client_Struct[0], xmlLocation, &DescDoc);
	ASSERT_TRUE(rc == UPNP_TEST_STATUS_OK );
	if( rc != UPNP_TEST_STATUS_OK )
	{
		UPNP_TESTS_LOG_ERROR(("ctrlpt: Error obtaining device description from %s -- error = %d", xmlLocation, rc));
		printf("ctrlpt: Error obtaining device description from %s -- error = %d\n", xmlLocation, rc);
	}

	/*STEP 4 - Subscribe client to device using info from the downloaded xml file*/
	rc = CtrlPointAddDevice( g_Client_Struct[0], DescDoc, xmlLocation, 42000U );
	ASSERT_TRUE(rc == UPNP_TEST_STATUS_OK );

    SubsEvent = (struct Upnp_Subscription_Request *)upnp_tests_malloc( sizeof (struct Upnp_Subscription_Request));
    /*Process the fifo to ensure subscription was received, keep the Event data for further use*/
    rc = process_fifo(event_fifo, UPNP_EVENT_SUBSCRIPTION_REQUEST, SubsEvent, NULL, 10);
	ASSERT_TRUE(rc == UPNP_TEST_STATUS_OK );

	rc = DeviceAcceptSubscription( g_Device_Struct[0], SubsEvent);
	ASSERT_TRUE(rc == UPNP_TEST_STATUS_OK );
	if(rc == UPNP_TEST_STATUS_ERROR)
	{
		UPNP_TESTS_LOG_WARN(("device: error with DeviceAcceptSubscription"));
		printf("device: DeviceAcceptSubscription FAILED\n");
	}

	upnp_tests_free(SubsEvent->UDN);
	upnp_tests_free(SubsEvent->ServiceId);
	upnp_tests_free(SubsEvent);

	e_event = (struct Upnp_Event *)upnp_tests_malloc(sizeof(struct Upnp_Event));
    /*Process the fifo to ensure subscription was accepted and that client receives events, process the Event data*/
    rc = process_fifo(event_fifo, UPNP_EVENT_RECEIVED, e_event, NULL, 10);
	ASSERT_TRUE(rc == UPNP_TEST_STATUS_OK );

    deviceRank = CtrlPointHandleEvent( g_Client_Struct[0], e_event->Sid, e_event->EventKey, e_event->ChangedVariables );

	/*STEP 5  tests the Asynchronous API : UPnPQueryVarStatusAsync*/
    //rc = CtrlPointQueryVarStatusAsync(g_Client_Struct[0], SERVICE_CONTROL, deviceRank,  g_Client_Struct[0]->Target_List[0]->targetService, "PowerOn");

    rc = CtrlPointQueryVarStatusAsync(g_Client_Struct[0], SERVICE_CONTROL, deviceRank,  g_Client_Struct[0]->Target_List[0]->targetService, "PowerOn", (Upnp_FunPtr) ClientCallbackEventHandler);
	ASSERT_TRUE(rc == UPNP_TEST_STATUS_OK );
	if( rc != UPNP_TEST_STATUS_OK )
	{
		UPNP_TESTS_LOG_ERROR(("ctrlpt: Error retrieving var status : %d", rc));
		printf("ctrlpt: Error retrieving var status : %d\n", rc);
	}

	getVarReq = (struct Upnp_State_Var_Request *)upnp_tests_malloc( sizeof (struct Upnp_State_Var_Request));
	/*Process the fifo to ensure subscription was received, keep the Event data for further use*/
	rc = process_fifo(event_fifo, UPNP_CONTROL_GET_VAR_REQUEST, getVarReq, NULL, 10);
	ASSERT_TRUE(rc == UPNP_TEST_STATUS_OK );

	if(getVarReq->CurrentVal != NULL)
	{
		upnp_tests_free(getVarReq->CurrentVal);
	}

	upnp_tests_free(getVarReq);

	getVarCmplte = (struct Upnp_State_Var_Complete *)upnp_tests_malloc( sizeof (struct Upnp_State_Var_Complete));
	rc = process_fifo(event_fifo, UPNP_CONTROL_GET_VAR_COMPLETE, getVarCmplte, NULL, 10);
	ASSERT_TRUE(rc == UPNP_TEST_STATUS_OK );
	ASSERT_TRUE(strcmp((char *)getVarCmplte->CurrentVal, g_Device_Struct[0]->serv_table[SERVICE_CONTROL].VariableStrVal[0]) == 0);

	if(getVarCmplte->CurrentVal != NULL)
	{
		upnp_tests_free(getVarCmplte->CurrentVal);
	}
	upnp_tests_free(getVarCmplte);

	/*STEP 6  tests the Synchronous API : UPnPQueryVarStatus*/
    rc = CtrlPointQueryVarStatus(g_Client_Struct[0], SERVICE_CONTROL, deviceRank,  g_Client_Struct[0]->Target_List[0]->targetService, "PowerOn", &VarStatus0);
    ASSERT_TRUE(strcmp(VarStatus0, g_Device_Struct[0]->serv_table[SERVICE_CONTROL].VariableStrVal[0]) == 0);

    if(VarStatus0 != NULL)
    {
    	g_UPNP_context->freeFn( (void *)VarStatus0);
    	/*upnp_tests_free(VarStatus0);*/
    }

	/*STEP 7 - Client sends unsubscription request using its SID*/
	rc = UpnpUnSubscribe(g_Client_Struct[0]->Cli_Hnd, e_event->Sid);
	ASSERT_TRUE(rc == UPNP_TEST_STATUS_OK );
	if( rc != UPNP_TEST_STATUS_OK )
	{
		UPNP_TESTS_LOG_ERROR(("ctrlpt: Error unsubscribing : %d", rc));
		printf("ctrlpt: Error unsubscribing : %d\n", rc);
	}

	rc = UpnpUnRegisterRootDevice(g_Device_Struct[0]->Dev_Hnd);
	ASSERT_TRUE(rc == UPNP_TEST_STATUS_OK );
    if(rc != UPNP_TEST_STATUS_OK)
	{
		printf("use_case_main: Error in UpnpUnRegisterRootDevice, retCode = %d\n",rc);
	}

	rc = UpnpUnRegisterClient(g_Client_Struct[0]->Cli_Hnd);
	ASSERT_TRUE(rc == UPNP_TEST_STATUS_OK );
    if(rc != UPNP_TEST_STATUS_OK)
	{
		printf("use_case_main: Error in UpnpUnRegisterClient, retCode = %d\n",rc);
	}

    rc = (uint32_t) UpnpFinish();
	ASSERT_TRUE(rc == UPNP_TEST_STATUS_OK );
    if(rc != UPNP_TEST_STATUS_OK)
    {
    	printf("use_case_main: Error in UpnpFinish, retCode = %d\n",rc);
    }

	rc = UpnpTerminateStack();
	ASSERT_TRUE(rc == UPNP_TEST_STATUS_OK );

    /*Clean up structures*/
    Device_destroy_g_Device_Struct();
	Ctrlpt_destroy_g_Client_Struct();

	if (DescDoc != SYSTEMUTIL_XML_DOC_ILLEGAL_VALUE)
	{
		SYSTEMUTIL_XML_Document_free(DescDoc);
	}

    if (e_event->ChangedVariables != SYSTEMUTIL_XML_DOC_ILLEGAL_VALUE)
    {
    	SYSTEMUTIL_XML_Document_free(e_event->ChangedVariables);
    }

	upnp_tests_free(e_event);

	free_UPNP_fifo(event_fifo);

    UPNP_TESTS_LOG_FN_EXIT(0);
    printf("exiting use case upnp_use_case_deprecated_API\n");
    return;
}

/********************************************************************************
 * upnp_use_case_obsolete_client
 * Use case with client using an older version of UPnP to ensure backward compatibility of devices
 *

   	STEP 1 - Device starts sending advertisement
    STEP 2 - Client searchs for the servicepicture service
	STEP 3 - download the xml description file of the device
	STEP 4 - Subscribe client to device
    STEP 5 - Client sends action to the device using the servicepicture service
	STEP 6 - Device handles the action
	STEP 7 - Client sends unsubscription request using its SID

 ********************************************************************************/
void upnp_use_case_obsolete_client(void)
{
	uint32_t rc = UPNP_TEST_STATUS_OK;
	char * ip_address = NULL;
	unsigned short port = 49153U;
	const char *device_ServiceTypes[] = { "urn:schemas-upnp-org:service:servicecontrol:2", "urn:schemas-upnp-org:service:servicepicture:2"};
	const char *client_ServiceTypes[] = { "urn:schemas-upnp-org:service:servicepicture:1"};
	const char *client_DeviceTypes[] = {"urn:schemas-upnp-org:device:servicedevice:1"};
	const char *device_DeviceTypes[] = {"urn:schemas-upnp-org:device:servicedevice:2"};
	const char desc_doc_name[]="devicedesc4.xml";
	const char desc_doc_filename[]="/NDS/config/devicedesc4.xml";
    SYSTEMUTIL_XML_Document_t DescDoc = NULL;
	char ServiceSubsURL[DESC_URL_SIZE];
	char ServiceCtrlURL[DESC_URL_SIZE];
	int TimeOut = 1801;
	SYSTEMUTIL_XML_Document_t actionNode;
    struct Upnp_Subscription_Request *SubsEvent;
	struct Upnp_Event * e_event;
	struct Upnp_Action_Request *action_req_event;

    UPNP_TESTS_LOG_FN_ENTRY("upnp_use_case_obsolete_client");
    printf("entering use case upnp_use_case_obsolete_client\n");

    event_fifo = (Upnp_FIFO *)upnp_tests_malloc( sizeof (Upnp_FIFO) );
	memset(event_fifo,0,sizeof(Upnp_FIFO));

	rc = SYSTEMUTIL_THR_MutexInit(&(event_fifo->FIFOMutex),NULL,g_UPNP_test_context);
	ASSERT_TRUE(rc == SYSTEMUTIL_STATUS_OK );
	if (rc != SYSTEMUTIL_STATUS_OK )
	{
		UPNP_TESTS_LOG_ERROR(("upnp_use_case_obsolete_client: SYSTEMUTIL_THR_MutexInit FAILED"));
		printf("upnp_use_case_obsolete_client: SYSTEMUTIL_THR_MutexInit FAILED\n");
		return;
	}

    init_g_Struct();

	rc = UpnpInitializeStack();
	ASSERT_TRUE(rc == UPNP_TEST_STATUS_OK );

    rc = UpnpInit( ip_address);
	ASSERT_TRUE(rc == UPNP_TEST_STATUS_OK );
	if(UPNP_TEST_STATUS_OK != rc)
	{
		printf("error in upnpinit, rc = %d\n",rc);
		UPNP_TESTS_LOG_ERROR(("UpnpInit FAILED with %d",rc));
		return;
	}

	deviceCallbackStrategy = CALLBACK_STRATEGY_ENQUEUE;
	rc = Init_Device( 0, ip_address, &port, 2, device_ServiceTypes, device_DeviceTypes[0], (Upnp_FunPtr)&DeviceCallbackEventHandler, desc_doc_name, desc_doc_filename);
	ASSERT_TRUE(rc == UPNP_TEST_STATUS_OK );
	if(UPNP_TEST_STATUS_OK != rc)
	{
		printf("error in Init_Device, rc = %d\n",rc);
		UPNP_TESTS_LOG_ERROR(("Init_Device FAILED with %d",rc));
		return;
	}

	/* set the max subscriptions */
	rc = (uint32_t)UpnpSetMaxSubscriptions( g_Device_Struct[0]->Dev_Hnd, 10 );
	ASSERT_TRUE(rc == UPNP_TEST_STATUS_OK );
	if(UPNP_TEST_STATUS_OK != rc)
	{
		printf("error in UpnpSetMaxSubscriptions, rc = %d\n",rc);
		UPNP_TESTS_LOG_ERROR(("UpnpSetMaxSubscriptions FAILED with %d",rc));
		return;
	}

	/* set the max subscription Timeout */
	rc = (uint32_t) UpnpSetMaxSubscriptionTimeOut( g_Device_Struct[0]->Dev_Hnd, 70 );
	ASSERT_TRUE(rc == UPNP_TEST_STATUS_OK );
	if(UPNP_TEST_STATUS_OK != rc)
	{
		printf("error in UpnpSetMaxSubscriptionTimeOut, rc = %d\n",rc);
		UPNP_TESTS_LOG_ERROR(("UpnpSetMaxSubscriptionTimeOut FAILED with %d",rc));
		return;
	}

	clientCallbackStrategy = CALLBACK_STRATEGY_ENQUEUE;
	rc = Init_Client(0, ip_address, client_ServiceTypes, client_DeviceTypes, 1, (Upnp_FunPtr)&ClientCallbackEventHandler);
	ASSERT_TRUE(rc == UPNP_TEST_STATUS_OK );
	if(UPNP_TEST_STATUS_OK != rc)
	{
		printf("error in Init_Client, rc = %d\n",rc);
		UPNP_TESTS_LOG_ERROR(("Init_Client FAILED with %d",rc));
		return;
	}

	/* STEP 1 - Device starts sending advertisement */
    rc = (uint32_t) UpnpSendAdvertisement(g_Device_Struct[0]->Dev_Hnd, 100 );
	ASSERT_TRUE(rc == UPNP_TEST_STATUS_OK );
    if( UPNP_TEST_STATUS_OK != rc)
    {
        UPNP_TESTS_LOG_ERROR(("device: UpnpSendAdvertisement FAILED with %d",rc));
        printf("device: UpnpSendAdvertisement FAILED with %d\n",rc);
    	return;
    }

    /*STEP 2 - Client searchs for the service from its search target*/
    rc = (uint32_t) UpnpSearchAsync(g_Client_Struct[0]->Cli_Hnd, 5, g_Client_Struct[0]->Target_List[0]->targetService, (void *) g_Client_Struct[0]);
	ASSERT_TRUE(rc == UPNP_TEST_STATUS_OK );
	if (UPNP_TEST_STATUS_OK != rc)
	{
		UPNP_TESTS_LOG_ERROR(("ctrlpt: UpnpSearchAsync FAILED with %d",rc));
		printf("ctrlpt: UpnpSearchAsync FAILED with %d\n",rc);
		return;
	}

	/*Process the event fifo to ensure the search got results*/
	rc = process_fifo(event_fifo, UPNP_DISCOVERY_SEARCH_RESULT, NULL, NULL, 10);
	ASSERT_TRUE(rc == UPNP_TEST_STATUS_OK );

    ip_address = UpnpGetServerIpAddress();

	/*STEP 4 - Subscribe client to device */
	sprintf(ServiceSubsURL, "http://%s:%d/upnp/event/servicepicture1", ip_address, port);
	rc = UpnpSubscribeAsync( g_Client_Struct[0]->Cli_Hnd,ServiceSubsURL, TimeOut,(Upnp_FunPtr) &ClientCallbackEventHandler, (void *)  g_Client_Struct[0]);
	ASSERT_TRUE(rc == UPNP_TEST_STATUS_OK );

    SubsEvent = (struct Upnp_Subscription_Request *)upnp_tests_malloc( sizeof (struct Upnp_Subscription_Request));
    /*Process the fifo to ensure subscription was received, keep the Event data for further use*/
    rc = process_fifo(event_fifo, UPNP_EVENT_SUBSCRIPTION_REQUEST, SubsEvent, NULL, 10);
	ASSERT_TRUE(rc == UPNP_TEST_STATUS_OK );

	rc = DeviceAcceptSubscription( g_Device_Struct[0], SubsEvent);
	ASSERT_TRUE(rc == UPNP_TEST_STATUS_OK );
	if(rc == UPNP_TEST_STATUS_ERROR)
	{
		UPNP_TESTS_LOG_WARN(("device: error with DeviceAcceptSubscription"));
		printf("device: DeviceAcceptSubscription FAILED\n");
	}

	e_event = (struct Upnp_Event *)upnp_tests_malloc(sizeof(struct Upnp_Event));
    /*Process the fifo to ensure subscription was accepted and that client receives events, process the Event data*/
    rc = process_fifo(event_fifo, UPNP_EVENT_RECEIVED, e_event, NULL, 10);
	ASSERT_TRUE(rc == UPNP_TEST_STATUS_OK );

    /*STEP 5 - Client sends action to the device*/
	sprintf(ServiceCtrlURL, "http://%s:%d/upnp/picture/servicepicture1", ip_address, port);
    actionNode = UpnpMakeAction( "PictureEnabled", g_Client_Struct[0]->Target_List[0]->targetService, 0, NULL );

    rc = (uint32_t)  UpnpSendActionAsync( g_Client_Struct[0]->Cli_Hnd, 30, ServiceCtrlURL, g_Client_Struct[0]->Target_List[0]->targetService, NULL, actionNode, (Upnp_FunPtr)&ClientCallbackEventHandler, (void *) g_Client_Struct[0]);
	ASSERT_TRUE(rc == UPNP_TEST_STATUS_OK );
	if( rc != UPNP_TEST_STATUS_OK )
	{
		UPNP_TESTS_LOG_ERROR(("ctrlpt: Error sending action : %d", rc));
		printf("ctrlpt: Error sending action : %d\n", rc);
	}

	if (actionNode != SYSTEMUTIL_XML_DOC_ILLEGAL_VALUE)
	{
			SYSTEMUTIL_XML_Document_free(actionNode);
	}

	action_req_event = (struct Upnp_Action_Request *)upnp_tests_malloc(sizeof(struct Upnp_Action_Request));
    /*Process the fifo to ensure action was received, keep the Event data for handling by the device*/
	rc = process_fifo(event_fifo, UPNP_CONTROL_ACTION_REQUEST, action_req_event, NULL, 10);
	ASSERT_TRUE(rc == UPNP_TEST_STATUS_OK );

	if (action_req_event->ActionResult != SYSTEMUTIL_XML_DOC_ILLEGAL_VALUE)
	{
		SYSTEMUTIL_XML_Document_free(action_req_event->ActionResult);
		action_req_event->ActionResult = NULL;
	}

	/*STEP 6 - Device handles the action*/
	rc = (uint32_t) DeviceHandleActionRequest(g_Device_Struct[0],action_req_event);
	ASSERT_TRUE(rc == UPNP_TEST_STATUS_OK );
	if( rc != UPNP_TEST_STATUS_OK )
	{
		UPNP_TESTS_LOG_ERROR(("device: DeviceHandleActionRequest FAILED, %d", rc));
	}

    /*Process the fifo to ensure subscription was accepted and that client receives events, process the Event data*/
    rc = process_fifo(event_fifo, UPNP_CONTROL_ACTION_COMPLETE, NULL, NULL, 10);
	ASSERT_TRUE(rc == UPNP_TEST_STATUS_OK );

	/*STEP 7 - Client sends unsubscription request using its SID*/
	rc = UpnpUnSubscribe(g_Client_Struct[0]->Cli_Hnd, e_event->Sid);
	ASSERT_TRUE(rc == UPNP_TEST_STATUS_OK );
	if( rc != UPNP_TEST_STATUS_OK )
	{
		UPNP_TESTS_LOG_ERROR(("ctrlpt: Error unsubscribing : %d", rc));
		printf("ctrlpt: Error unsubscribing : %d\n", rc);
	}

	rc = UpnpUnRegisterRootDevice(g_Device_Struct[0]->Dev_Hnd);
	ASSERT_TRUE(rc == UPNP_TEST_STATUS_OK );
    if(rc != UPNP_TEST_STATUS_OK)
	{
		printf("use_case_main: Error in UpnpUnRegisterRootDevice, retCode = %d\n",rc);
	}

	rc = UpnpUnRegisterClient(g_Client_Struct[0]->Cli_Hnd);
	ASSERT_TRUE(rc == UPNP_TEST_STATUS_OK );
    if(rc != UPNP_TEST_STATUS_OK)
	{
		printf("use_case_main: Error in UpnpUnRegisterClient, retCode = %d\n",rc);
	}

    rc = (uint32_t) UpnpFinish();
	ASSERT_TRUE(rc == UPNP_TEST_STATUS_OK );
    if(rc != UPNP_TEST_STATUS_OK)
    {
    	printf("use_case_main: Error in UpnpFinish, retCode = %d\n",rc);
    }

	rc = UpnpTerminateStack();
	ASSERT_TRUE(rc == UPNP_TEST_STATUS_OK );

    /*Clean up structures*/
    Device_destroy_g_Device_Struct();
	Ctrlpt_destroy_g_Client_Struct();

	if (DescDoc != SYSTEMUTIL_XML_DOC_ILLEGAL_VALUE)
	{
		SYSTEMUTIL_XML_Document_free(DescDoc);
	}

    upnp_tests_free(SubsEvent->UDN);
    upnp_tests_free(SubsEvent->ServiceId);
    upnp_tests_free(SubsEvent);

    if (e_event->ChangedVariables != SYSTEMUTIL_XML_DOC_ILLEGAL_VALUE)
    {
    	SYSTEMUTIL_XML_Document_free(e_event->ChangedVariables);
    }
	upnp_tests_free(e_event);

	if (action_req_event->ActionRequest != SYSTEMUTIL_XML_DOC_ILLEGAL_VALUE)
	{
		SYSTEMUTIL_XML_Document_free(action_req_event->ActionRequest);
	}
	if (action_req_event->SoapHeader != SYSTEMUTIL_XML_DOC_ILLEGAL_VALUE)
	{
		SYSTEMUTIL_XML_Document_free(action_req_event->SoapHeader);
	}
	upnp_tests_free(action_req_event);

	free_UPNP_fifo(event_fifo);

    UPNP_TESTS_LOG_FN_EXIT(0);
    printf("exiting use case upnp_use_case_obsolete_client\n");
    return;
}

/********************************************************************************
 * Init_Client
 *
 * Description:
 *       Initialises the device used for the tests.
 *
 ********************************************************************************/
uint32_t Init_Client(int client_index, const char *ip_address, const char **ReqServList, const char **ReqDevList, int targetsize, Upnp_FunPtr CB_Fun)
{
	uint32_t rc = UPNP_TEST_STATUS_OK;
    int i;
	Client_Info2 * Client_Struc;

    UPNP_TESTS_LOG_FN_ENTRY("Init_Client");

    if (client_index >= MAX_CLIENTS)
    {
		UPNP_TESTS_LOG_ERROR(("Init_Client: Index %d out of range", client_index));
		rc = UPNP_TEST_STATUS_ERROR;
		goto error;
	}

    if (g_Client_Struct[client_index] !=   NULL)
	{
		UPNP_TESTS_LOG_ERROR(("Init_Client: Index %d already assigned", client_index));
		rc = UPNP_TEST_STATUS_ERROR;
		goto error;
	}

    /* creates a new client: alloc the structure and sets the values of the Client_Info*/
    Client_Struc = (Client_Info2 *)upnp_tests_malloc( sizeof (Client_Info2) );
    memset(Client_Struc,0,sizeof(Client_Info2));

	for (i = 0; i < 5; i++)
	{
	    /*Client_Struc->Target_List[i]= NULL;*/
	    if (i < targetsize)
	    {
	    	/* creates a new search_target item for the client: alloc the structure and sets the values of the search_target*/
	    	Client_Struc->Target_List[i] = (Search_Target *)upnp_tests_malloc( sizeof (Search_Target) );
	    	memset( Client_Struc->Target_List[i],0,sizeof(Search_Target));

	    	Client_Struc->Target_List[i]->targetDevice = (char *)upnp_tests_malloc( strlen(ReqDevList[i])+1U);
	    	strncpy(Client_Struc->Target_List[i]->targetDevice,ReqDevList[i], strlen(ReqDevList[i])+1U);

	    	Client_Struc->Target_List[i]->targetService = (char *)upnp_tests_malloc( strlen(ReqServList[i])+1U);
	    	strncpy(Client_Struc->Target_List[i]->targetService,ReqServList[i],strlen(ReqServList[i])+1U);

	    	/*TODO : use of isDevice == 1*/
	    	Client_Struc->Target_List[i]->isDevice = 0;
	    }
	    else
	    {
	    	Client_Struc->Target_List[i] = NULL;
	    }
	}

    rc = SYSTEMUTIL_THR_MutexInit(&(Client_Struc->DevListMutex),NULL,g_UPNP_test_context);
    if (rc != SYSTEMUTIL_STATUS_OK )
    {
        UPNP_TESTS_LOG_ERROR(("ctrlpt: UpnpRegisterClient FAILED"));
    	goto error;
    }

    rc = (uint32_t) UpnpRegisterClient( CB_Fun,(void *) Client_Struc, &(Client_Struc->Cli_Hnd));
    if (UPNP_TEST_STATUS_OK != rc)
    {
        UPNP_TESTS_LOG_ERROR(("ctrlpt: UpnpRegisterClient FAILED with %d",rc));
    	goto error;
    }

    g_Client_Struct[client_index] = Client_Struc;

error:
	if(rc != UPNP_TEST_STATUS_OK )
	{
		printf("ctrlpt error\n");

		(void)UpnpFinish();
		(void)UpnpTerminateStack();

		/* destroys all the allocated clients structures */
		Ctrlpt_destroy_g_Client_Struct();
	}

    UPNP_TESTS_LOG_FN_EXIT(rc);
	return rc;
}

/********************************************************************************
 * Init_Device
 *
 * Description:
 *       Initialises the device used for the tests.
 * Parameters:
 *   dev_hnd -- Handle to the device
 *
 ********************************************************************************/
uint32_t Init_Device(int device_index, const char *ip_address, unsigned short * port, int numServs, const char **ServType, const char *DevType, Upnp_FunPtr CB_Fun, const char *desc_doc_name, const char *desc_doc_filename)
{
	/* path to the xml description file of the device*/
    char desc_doc_url[DESC_URL_SIZE];
    Device_Info * Device_Struct;
    uint32_t rc = UPNP_TEST_STATUS_OK;
    int i = 0;

    UPNP_TESTS_LOG_FN_ENTRY("Init_Device");

    if (device_index >= MAX_DEVICES)
    {
    	UPNP_TESTS_LOG_ERROR(("Init_Device: Index %d out of range", device_index));
    	rc = UPNP_TEST_STATUS_ERROR;
    	goto error;
	}

    if (g_Device_Struct[device_index] !=   NULL)
    {
        UPNP_TESTS_LOG_ERROR(("Init_Device: Index %d already assigned", device_index));
        rc = UPNP_TEST_STATUS_ERROR;
        goto error;
    }

    Device_Struct = (Device_Info *)upnp_tests_malloc(sizeof(Device_Info));
    memset(Device_Struct,0,sizeof(Device_Info));

    Device_Struct->DeviceType = (char *)upnp_tests_malloc( strlen(DevType)+1U);
    strncpy(Device_Struct->DeviceType,DevType, strlen(DevType)+1U);

    /* alloc of the serviceTypes structure of the device */
    Device_Struct->device_ServiceTypes = (char **)upnp_tests_malloc(sizeof(char *));

    for(i = 0; i < 2; i++)
    {
    	Device_Struct->device_ServiceTypes[i]= (char *)upnp_tests_malloc(strlen(ServType[i])+1U);
    	strncpy(Device_Struct->device_ServiceTypes[i],ServType[i], strlen(ServType[i])+1U);
    }

    /* TODO : Alloc the appropriate size depending on the number of services*/
    /* alloc of the service structure: as there are 2 service, table takes 2 entries */
    Device_Struct->serv_table = (device_service *)upnp_tests_malloc( 2U * sizeof(device_service));
    memset(Device_Struct->serv_table,0, 2U * sizeof(device_service));

    rc = SYSTEMUTIL_THR_MutexInit(&(Device_Struct->ServTableMutex),NULL,g_UPNP_test_context);
    if(SYSTEMUTIL_STATUS_OK != rc)
    {
        UPNP_TESTS_LOG_ERROR(("device: SYSTEMUTIL_THR_MutexInit FAILED"));
    	goto error;
    }

    rc = (uint32_t) UpnpSetWebServerRootDir( "/NDS/config/" );
    if( UPNP_TEST_STATUS_OK != rc )
    {
        UPNP_TESTS_LOG_ERROR(("device: UpnpSetWebServerRootDir FAILED with %d",rc));
    	goto error;
    }

    rc = UpnpRegisterRootDevice2(UPNPREG_FILENAME_DESC, desc_doc_filename , 0U, 1, CB_Fun, (void *) Device_Struct, &(Device_Struct->Dev_Hnd));
    if( UPNP_E_SUCCESS != (int) rc )
    {
        UPNP_TESTS_LOG_ERROR(("device: UpnpRegisterRootDevice2 FAILED with %d",rc));
    	goto error;
    }

    /* get ip address and port number*/
    ip_address = UpnpGetServerIpAddress();
    if( ip_address == NULL )
    {
        UPNP_TESTS_LOG_ERROR(("device: UpnpGetServerIpAddress FAILED"));
        rc = UPNP_TEST_STATUS_ERROR;
    	goto error;
    }

    *port = UpnpGetServerPort();
    if( *port == 0U )
    {
        UPNP_TESTS_LOG_ERROR(("device: UpnpGetServerPort FAILED"));
        rc = UPNP_TEST_STATUS_ERROR;
    	goto error;
    }

    (void)snprintf( desc_doc_url, (uint32_t) DESC_URL_SIZE, "http://%s:%hu/%s", ip_address, *port, desc_doc_name );

    /*sets the state table of the device */
    rc = DeviceStateTableInit( Device_Struct, desc_doc_url);
    if( rc != UPNP_TEST_STATUS_OK )
    {
        UPNP_TESTS_LOG_ERROR(("device: DeviceStateTableInit FAILED with %d",rc));
    	goto error;
    }

	g_Device_Struct[device_index] = Device_Struct;

error:
	if( rc != UPNP_TEST_STATUS_OK)
	{
		printf("device error\n");

		(void)UpnpFinish();
		(void)UpnpTerminateStack();

		/* destroys all the allocated devices structures */
		Device_destroy_g_Device_Struct();
	}
    UPNP_TESTS_LOG_FN_EXIT(rc);
    return rc;

}

/********************************************************************************
 * Init_Device2
 *
 * Description:
 *       Initialises the device used for the tests.
 *
 ********************************************************************************/
uint32_t Init_Device2(int device_index, const char *ip_address, unsigned short * port, int numServs, const char **ServType, const char *DevType, Upnp_FunPtr CB_Fun, const char *desc_doc_name, const char *desc_doc_filename)
{
	/* path to the xml description file of the device*/
    char desc_doc_url[DESC_URL_SIZE];
    Device_Info * Device_Struct;
    uint32_t rc = UPNP_TEST_STATUS_OK;
    int i = 0;

    UPNP_TESTS_LOG_FN_ENTRY("Init_Device");

    if (device_index >= MAX_DEVICES)
    {
    	UPNP_TESTS_LOG_ERROR(("Init_Device: Index %d out of range", device_index));
    	rc = UPNP_TEST_STATUS_ERROR;
    	goto error;
	}

    if (g_Device_Struct[device_index] !=   NULL)
    {
        UPNP_TESTS_LOG_ERROR(("Init_Device: Index %d already assigned", device_index));
        rc =UPNP_TEST_STATUS_ERROR;
        goto error;
    }

    Device_Struct = (Device_Info *)upnp_tests_malloc(sizeof(Device_Info));
    memset(Device_Struct,0,sizeof(Device_Info));

    Device_Struct->DeviceType = (char *)upnp_tests_malloc( strlen(DevType)+1U);
    strncpy(Device_Struct->DeviceType,DevType, strlen(DevType)+1U);

    /* alloc of the serviceTypes structure of the device */
    Device_Struct->device_ServiceTypes = (char **)upnp_tests_malloc(sizeof(char *));
    /* TODO : Service Independant structure : work needed in device helper*/
    for(i = 0; i < numServs; i++)
	{
    	if (strcmp(ServType[i], "urn:schemas-upnp-org:service:servicepicture:1") == 0)
    	{
    		Device_Struct->device_ServiceTypes[0] = NULL;
    		Device_Struct->device_ServiceTypes[1]= (char *)upnp_tests_malloc(strlen(ServType[i])+1U);
    		strncpy(Device_Struct->device_ServiceTypes[1],ServType[i], strlen(ServType[i])+1U);
    	}
    	else if (strcmp(ServType[i], "urn:schemas-upnp-org:service:servicecontrol:1") == 0)
    	{
    		Device_Struct->device_ServiceTypes[0]= (char *)upnp_tests_malloc(strlen(ServType[i])+1U);
    		strncpy(Device_Struct->device_ServiceTypes[0],ServType[i], strlen(ServType[i])+1U);
    		Device_Struct->device_ServiceTypes[1] = NULL;
    	}
	}

    /* alloc of the service structure: as there are 2 service, table takes 2 entries */
    Device_Struct->serv_table = (device_service *)upnp_tests_malloc( 2U * sizeof(device_service));
    memset(Device_Struct->serv_table,0, 2U * sizeof(device_service));

    rc = SYSTEMUTIL_THR_MutexInit(&(Device_Struct->ServTableMutex),NULL,g_UPNP_test_context);
    if(SYSTEMUTIL_STATUS_OK != rc)
    {
        UPNP_TESTS_LOG_ERROR(("device: SYSTEMUTIL_THR_MutexInit FAILED"));
    	goto error;
    }

    rc = (uint32_t) UpnpSetWebServerRootDir( "/NDS/config/" );
    if( UPNP_TEST_STATUS_OK != rc )
    {
        UPNP_TESTS_LOG_ERROR(("device: UpnpSetWebServerRootDir FAILED with %d",rc));
    	goto error;
    }

    rc = UpnpRegisterRootDevice2(UPNPREG_FILENAME_DESC, desc_doc_filename , 0U, 1, CB_Fun, (void *) Device_Struct, &(Device_Struct->Dev_Hnd));
    if( UPNP_E_SUCCESS != (int) rc )
    {
        UPNP_TESTS_LOG_ERROR(("device: UpnpRegisterRootDevice2 FAILED with %d",rc));
    	goto error;
    }

    /* get ip address and port number*/
    ip_address = UpnpGetServerIpAddress();
    if( ip_address == NULL )
    {
        UPNP_TESTS_LOG_ERROR(("device: UpnpGetServerIpAddress FAILED"));
        rc = UPNP_TEST_STATUS_ERROR;
    	goto error;
    }

    *port = UpnpGetServerPort();
    if( *port == 0U )
    {
        UPNP_TESTS_LOG_ERROR(("device: UpnpGetServerPort FAILED"));
        rc = UPNP_TEST_STATUS_ERROR;
    	goto error;
    }

    (void)snprintf( desc_doc_url, (uint32_t) DESC_URL_SIZE, "http://%s:%hu/%s", ip_address, *port, desc_doc_name );

    /*sets the state table of the device */
    rc = DeviceStateTableInit2( Device_Struct, desc_doc_url, 2);
    if( rc != UPNP_TEST_STATUS_OK )
    {
        UPNP_TESTS_LOG_ERROR(("device: DeviceStateTableInit FAILED with %d",rc));
    	goto error;
    }

	g_Device_Struct[device_index] = Device_Struct;

    UPNP_TESTS_LOG_FN_EXIT(UPNP_TEST_STATUS_OK);
    return rc;

error:
	printf("device error\n");

	(void)UpnpFinish();
	(void)UpnpTerminateStack();

	/* destroys all the allocated devices structures */
    Device_destroy_g_Device_Struct();
    UPNP_TESTS_LOG_FN_EXIT(UPNP_TEST_STATUS_ERROR);
    return rc;

}

/********************************************************************************
 * Init_Device3
 *
 * Description:
 *       Initialises the device used for the tests using a memory buffer instead of an xml document.
 *
 ********************************************************************************/
uint32_t Init_Device3(int device_index, const char *ip_address, unsigned short * port, int numServs, const char **ServType, const char *DevType, Upnp_FunPtr CB_Fun, const char *desc_doc_name, const char *desc_buffer)
{
	/* path to the xml description file of the device*/
    char desc_doc_url[DESC_URL_SIZE];
    Device_Info * Device_Struct;
    uint32_t rc = UPNP_TEST_STATUS_OK;
    int i = 0;

    UPNP_TESTS_LOG_FN_ENTRY("Init_Device");

    if (device_index >= MAX_DEVICES)
    {
    	UPNP_TESTS_LOG_ERROR(("Init_Device: Index %d out of range", device_index));
    	rc = UPNP_TEST_STATUS_ERROR;
    	goto error;
	}

    if (g_Device_Struct[device_index] !=   NULL)
    {
        UPNP_TESTS_LOG_ERROR(("Init_Device: Index %d already assigned", device_index));
        rc =UPNP_TEST_STATUS_ERROR;
        goto error;
    }

    Device_Struct = (Device_Info *)upnp_tests_malloc(sizeof(Device_Info));
    memset(Device_Struct,0,sizeof(Device_Info));

    Device_Struct->DeviceType = (char *)upnp_tests_malloc( strlen(DevType)+1U);
    strncpy(Device_Struct->DeviceType,DevType, strlen(DevType)+1U);

    /* alloc of the serviceTypes structure of the device */
    Device_Struct->device_ServiceTypes = (char **)upnp_tests_malloc(sizeof(char *));
    /* TODO : Service Independant structure : work needed in device helper*/
    for(i = 0; i < numServs; i++)
	{
    	if (strcmp(ServType[i], "urn:schemas-upnp-org:service:servicepicture:1") == 0)
    	{
    		Device_Struct->device_ServiceTypes[0] = NULL;
    		Device_Struct->device_ServiceTypes[1]= (char *)upnp_tests_malloc(strlen(ServType[i])+1U);
    		strncpy(Device_Struct->device_ServiceTypes[1],ServType[i], strlen(ServType[i])+1U);
    	}
    	else if (strcmp(ServType[i], "urn:schemas-upnp-org:service:servicecontrol:1") == 0)
    	{
    		Device_Struct->device_ServiceTypes[0]= (char *)upnp_tests_malloc(strlen(ServType[i])+1U);
    		strncpy(Device_Struct->device_ServiceTypes[0],ServType[i], strlen(ServType[i])+1U);
    		Device_Struct->device_ServiceTypes[1] = NULL;
    	}
	}

    /* alloc of the service structure: as there are 2 service, table takes 2 entries */
    Device_Struct->serv_table = (device_service *)upnp_tests_malloc( 2U * sizeof(device_service));
    memset(Device_Struct->serv_table,0, 2U * sizeof(device_service));

    rc = SYSTEMUTIL_THR_MutexInit(&(Device_Struct->ServTableMutex),NULL,g_UPNP_test_context);
    if(SYSTEMUTIL_STATUS_OK != rc)
    {
        UPNP_TESTS_LOG_ERROR(("device: SYSTEMUTIL_THR_MutexInit FAILED"));
    	goto error;
    }

    rc = (uint32_t) UpnpSetWebServerRootDir( "/NDS/config/" );
    if( UPNP_TEST_STATUS_OK != rc )
    {
        UPNP_TESTS_LOG_ERROR(("device: UpnpSetWebServerRootDir FAILED with %d",rc));
    	goto error;
    }

    rc = UpnpRegisterRootDevice2(UPNPREG_BUF_DESC, desc_buffer , 0U, 1, CB_Fun, (void *) Device_Struct, &(Device_Struct->Dev_Hnd));
    if( UPNP_E_SUCCESS != (int) rc )
    {
        UPNP_TESTS_LOG_ERROR(("device: UpnpRegisterRootDevice2 FAILED with %d",rc));
    	goto error;
    }

    /* get ip address and port number*/
    ip_address = UpnpGetServerIpAddress();
    if( ip_address == NULL )
    {
        UPNP_TESTS_LOG_ERROR(("device: UpnpGetServerIpAddress FAILED"));
        rc = UPNP_TEST_STATUS_ERROR;
    	goto error;
    }

    *port = UpnpGetServerPort();
    if( *port == 0U )
    {
        UPNP_TESTS_LOG_ERROR(("device: UpnpGetServerPort FAILED"));
        rc = UPNP_TEST_STATUS_ERROR;
    	goto error;
    }

    (void)snprintf( desc_doc_url, (uint32_t) DESC_URL_SIZE, "http://%s:%hu/%s", ip_address, *port, desc_doc_name );

    /*sets the state table of the device */
    rc = DeviceStateTableInit2( Device_Struct, desc_doc_url, 2);
    if( rc != UPNP_TEST_STATUS_OK )
    {
        UPNP_TESTS_LOG_ERROR(("device: DeviceStateTableInit FAILED with %d",rc));
    	goto error;
    }

	g_Device_Struct[device_index] = Device_Struct;

    UPNP_TESTS_LOG_FN_EXIT(UPNP_TEST_STATUS_OK);
    return rc;

error:
	printf("device error\n");

	(void)UpnpFinish();
	(void)UpnpTerminateStack();

	/* destroys all the allocated devices structures */
    Device_destroy_g_Device_Struct();
    UPNP_TESTS_LOG_FN_EXIT(UPNP_TEST_STATUS_ERROR);
    return rc;

}

/********************************************************************************
 * SampleUtil_GetFirstDocumentItem
 *
 * Description:
 *       Given a document node, this routine searches for the first element
 *       named by the input string item, and returns its value as a string.
 *       String must be freed by caller using free.
 * Parameters:
 *   doc -- The DOM document from which to extract the value
 *   item -- The item to search for
 *
 ********************************************************************************/
char *
SampleUtil_GetFirstDocumentItem( IN SYSTEMUTIL_XML_Document_t doc,
                                 	 	IN const char *item )
{
    SYSTEMUTIL_XML_NodeList_t nodeList = NULL;
    SYSTEMUTIL_XML_Node_t textNode = NULL;
    SYSTEMUTIL_XML_Node_t tmpNode = NULL;

    char *ret = NULL;

    nodeList = SYSTEMUTIL_XML_Document_getElementsByTagName( doc, ( uint8_t * )item );
    if( nodeList )
    {
        tmpNode = SYSTEMUTIL_XML_NodeList_item( nodeList, 0U );
        if(tmpNode)
        {
            textNode = SYSTEMUTIL_XML_Node_getFirstChild( tmpNode );
            ret = upnp_tests_strdup( (char *) SYSTEMUTIL_XML_Node_getNodeValue( textNode ) );
        }
    }

    if( nodeList )
    {
    	SYSTEMUTIL_XML_NodeList_free( nodeList );
    }

    return ret;
}

/********************************************************************************
 * SampleUtil_FindAndParseService
 *
 * Description:
 *       This routine finds the first occurance of a service in a DOM representation
 *       of a description document and parses it.
 *
 * Parameters:
 *   DescDoc -- The DOM description document
 *   location -- The location of the description document
 *   serviceSearchType -- The type of service to search for
 *   serviceId -- OUT -- The service ID
 *   eventURL -- OUT -- The event URL for the service
 *   controlURL -- OUT -- The control URL for the service
 *
 ********************************************************************************/
int
SampleUtil_FindAndParseService( IN SYSTEMUTIL_XML_Document_t DescDoc,
                                IN char *location,
                                IN const char *serviceType,
                                OUT char **serviceId,
                                OUT char **eventURL,
                                OUT char **controlURL )
{
    uint32_t length, i;
    int found = 0;
    int ret;
    char *tempServiceType = NULL;
    char *baseURL = NULL;
    char *base;
    char *relcontrolURL = NULL, *releventURL = NULL;
    SYSTEMUTIL_XML_NodeList_t serviceList = NULL;
    SYSTEMUTIL_XML_Element_t service = NULL;

    UPNP_TESTS_LOG_FN_ENTRY("SampleUtil_FindAndParseService");

    baseURL = SampleUtil_GetFirstDocumentItem( DescDoc, "URLBase" );

    if( baseURL != NULL )
    {
        base = baseURL;
    }
    else
    {
        base = location;
    }

    /* retrieves the service list from the root device */
    serviceList = SampleUtil_GetFirstServiceList( DescDoc );

    length = SYSTEMUTIL_XML_NodeList_length( serviceList );

    for( i = 0U; i < length; i++ )
    {
    	/* retrieves service n�i in the serviceList */
        service = ( SYSTEMUTIL_XML_Element_t ) SYSTEMUTIL_XML_NodeList_item( serviceList, i );

        /* get the serviceType of the service */
        tempServiceType =  SampleUtil_GetFirstElementItem( ( SYSTEMUTIL_XML_Element_t ) service, "serviceType" );

        /* if retrieved serviceType corresponds to searched one */
        if( strncmp( tempServiceType, serviceType, strlen(serviceType) ) == 0 )
        {
            *serviceId = SampleUtil_GetFirstElementItem( service, "serviceId" );

            relcontrolURL = SampleUtil_GetFirstElementItem( service, "controlURL" );
            releventURL = SampleUtil_GetFirstElementItem( service, "eventSubURL" );

            *controlURL = upnp_tests_malloc( strlen( base ) + strlen( relcontrolURL ) + 1U );
            if( *controlURL != NULL )
            {
                ret = UpnpResolveURL( base, relcontrolURL, *controlURL );
                if( ret != UPNP_E_SUCCESS )
                {
                    UPNP_TESTS_LOG_ERROR(( "Error generating controlURL from %s + %s\n",base, relcontrolURL ));
                }
            }

            *eventURL = upnp_tests_malloc( strlen( base ) + strlen( releventURL ) + 1U );
            if( *eventURL != NULL )
            {
            	ret = UpnpResolveURL( base, releventURL, *eventURL );
                if( ret != UPNP_E_SUCCESS )
                {
                    UPNP_TESTS_LOG_ERROR(( "Error generating eventURL from %s + %s\n", base, releventURL ));
                }
            }

            if( relcontrolURL != NULL )
            {
            	upnp_tests_free( relcontrolURL );
            }
            if( releventURL != NULL )
            {
            	upnp_tests_free( releventURL );
            }
            relcontrolURL = NULL;
            releventURL = NULL;

            found ++;
            break;
        }

        if( tempServiceType != NULL )
        {
        	upnp_tests_free( tempServiceType );
        }
        tempServiceType = NULL;
    }

    if( tempServiceType != NULL )
    {
    	upnp_tests_free( tempServiceType );
    }
    if( serviceList != NULL )
    {
    	SYSTEMUTIL_XML_NodeList_free( serviceList );
    }
    if( baseURL != NULL )
    {
    	upnp_tests_free( baseURL );
    }

    UPNP_TESTS_LOG_FN_EXIT(found);
    return ( found );
}

/********************************************************************************
 * SampleUtil_GetFirstElementItem
 *
 * Description:
 *       Given a DOM element, this routine searches for the first element
 *       named by the input string item, and returns its value as a string.
 *       The string must be freed using free.
 * Parameters:
 *   node -- The DOM element from which to extract the value
 *   item -- The item to search for
 *
 ********************************************************************************/
char *
SampleUtil_GetFirstElementItem( IN SYSTEMUTIL_XML_Element_t element,
                                IN const char *item )
{
    SYSTEMUTIL_XML_NodeList_t nodeList = NULL;
    SYSTEMUTIL_XML_Node_t textNode = NULL;
    SYSTEMUTIL_XML_Node_t tmpNode = NULL;

    char *ret = NULL;

    DIAG_DECLARE_FUNCTION("SampleUtil_GetFirstElementItem");

    nodeList = SYSTEMUTIL_XML_Document_getElementsByTagName( (SYSTEMUTIL_XML_Document_t) element, ( uint8_t * )item );

    if( nodeList == NULL )
    {
        UPNP_TESTS_LOG_ERROR(( "Error finding %s in XML Node\n", item ));
        return NULL;
    }

    tmpNode = SYSTEMUTIL_XML_NodeList_item( nodeList, 0U );
    if( tmpNode == NULL )
    {
        UPNP_TESTS_LOG_ERROR(( "Error finding %s value in XML Node\n", item ));
        SYSTEMUTIL_XML_NodeList_free( nodeList );
        return NULL;
    }

    textNode = SYSTEMUTIL_XML_Node_getFirstChild( tmpNode );

    ret = upnp_tests_strdup( (char *) SYSTEMUTIL_XML_Node_getNodeValue( textNode ) );

    if( !ret )
    {
        UPNP_TESTS_LOG_ERROR(( "Error allocating memory for %s in XML Node\n", item ));
        SYSTEMUTIL_XML_NodeList_free( nodeList );
        return NULL;
    }

    SYSTEMUTIL_XML_NodeList_free( nodeList );

    return ret;
}

/********************************************************************************
 * SampleUtil_GetFirstServiceList
 *
 * Description:
 *       Given a DOM node representing a UPnP Device Description Document,
 *       this routine parses the document and finds the first service list
 *       (i.e., the service list for the root device).  The service list
 *       is returned as a DOM node list.
 *
 * Parameters:
 *   node -- The DOM node from which to extract the service list
 *
 ********************************************************************************/
SYSTEMUTIL_XML_NodeList_t
SampleUtil_GetFirstServiceList( IN SYSTEMUTIL_XML_Document_t doc )
{
    SYSTEMUTIL_XML_NodeList_t ServiceList = NULL;
    SYSTEMUTIL_XML_NodeList_t servlistnodelist = NULL;
    SYSTEMUTIL_XML_Node_t servlistnode = NULL;
    uint32_t ret;

    /* search for the element "serviceList" in the doc */
    servlistnodelist = SYSTEMUTIL_XML_Document_getElementsByTagName( doc, (uint8_t *) "serviceList" );

    ret = SYSTEMUTIL_XML_NodeList_length( servlistnodelist );

    if( servlistnodelist && ret )
    {
        /*  we only care about the first service list, from the root device */
        servlistnode = SYSTEMUTIL_XML_NodeList_item( servlistnodelist, 0U );
        /* create as list of DOM nodes */
        ServiceList = SYSTEMUTIL_XML_Document_getElementsByTagName( (SYSTEMUTIL_XML_Document_t) servlistnode, (uint8_t *) "service" );
    }

    if( servlistnodelist != NULL )
    {
    	SYSTEMUTIL_XML_NodeList_free( servlistnodelist );
    }

    return ServiceList;
}

/********************************************************************************
 * SampleUtil_GetElementValue
 *
 * Description:
 *       Given a DOM node such as <Channel>11</Channel>, this routine
 *       extracts the value (e.g., 11) from the node and returns it as
 *       a string. The string must be freed by the caller using
 *       free.
 *
 * Parameters:
 *   node -- The DOM node from which to extract the value
 *
 ********************************************************************************/
char *
SampleUtil_GetElementValue( IN SYSTEMUTIL_XML_Element_t element )
{

	SYSTEMUTIL_XML_Node_t child = SYSTEMUTIL_XML_Node_getFirstChild( (SYSTEMUTIL_XML_Node_t) element );

    char *temp = NULL;

    SYSTEMUTIL_XML_NODE_TYPE node_type = SYSTEMUTIL_XML_Node_getNodeType( child );
    if( ( child != 0 ) && ( node_type == eTEXT_NODE ) )
    {
        temp = upnp_tests_strdup( (char *) SYSTEMUTIL_XML_Node_getNodeValue( child ) );
    }

    return temp;
}

/******************************************************************************
 * device_destroy_g_Device_Struct
 *
 * Description:
 *       destroys all the allocated structures for the devices.
 *
 * Parameters:
 *
 *
 *****************************************************************************/
void
Device_destroy_g_Device_Struct(void)
{
	int i = 0, j = 0;
	Device_Info *finger = NULL;

	UPNP_TESTS_LOG_FN_ENTRY("Device_destroy_g_Device_Struct");

	for (i = 0; i < MAX_DEVICES ; i++)
	{
		finger = g_Device_Struct[i];

		if( finger != NULL)
		{
			/* destroys DeviceType */
			if(finger->DeviceType != NULL)
			{
				upnp_tests_free(finger->DeviceType);
			}

			/* destroys of the serviceTypes structure of the device */
			for(j = 0; j < 2; j++)
			{
				if(finger->device_ServiceTypes[j])
				{
					upnp_tests_free(finger->device_ServiceTypes[j]);
					finger->device_ServiceTypes[j] = NULL;
				}
			}
			upnp_tests_free(finger->device_ServiceTypes);
			finger->device_ServiceTypes = NULL;

			/* destroys the service table */
			upnp_tests_free(finger->serv_table);
			finger->serv_table = NULL;

			/* destroys the mutex */
			(void)SYSTEMUTIL_THR_MutexDestroy(&(finger->ServTableMutex));

			/* finally destroys the structure*/
			upnp_tests_free(finger);
			g_Device_Struct[i] = NULL;
		}
	}
	UPNP_TESTS_LOG_FN_EXIT(0);

}

/********************************************************************************
 * ctrlpt_destroy_g_Client_Struct
 *
 * Description:
 *       Removes all the clients
 *
 * Parameters:
 *   none
 *
 ********************************************************************************/
void
Ctrlpt_destroy_g_Client_Struct(void)
{
	int i = 0,j = 0;
	Client_Info2 *finger = NULL;

	UPNP_TESTS_LOG_FN_ENTRY("Ctrlpt_destroy_g_Client_Struct");

	for (i = 0; i < MAX_CLIENTS ; i++)
	{
		finger = g_Client_Struct[i];
		if( finger != NULL)
		{
			for (j= 0; j < 5 ; j++)
			{
				if(finger->Target_List[j] != NULL)
				{
					if (finger->Target_List[j]->targetDevice != NULL)
					{
						upnp_tests_free(finger->Target_List[j]->targetDevice);
					}
					if (finger->Target_List[j]->targetService != NULL)
					{
						upnp_tests_free(finger->Target_List[j]->targetService);
					}
					upnp_tests_free(finger->Target_List[j]);
				}
			}

			/* destroys the devicesList*/
			CtrlPointDestroyDevicesList(finger);

			/* destroys the mutex */
			(void)SYSTEMUTIL_THR_MutexDestroy(&(finger->DevListMutex));

			/*finally, destroys the structure*/
			upnp_tests_free(finger);
		}
	}
	UPNP_TESTS_LOG_FN_EXIT(0);

}


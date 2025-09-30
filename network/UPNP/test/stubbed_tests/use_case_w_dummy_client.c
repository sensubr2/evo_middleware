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

#include <errno.h>
#include <unistd.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include "use_case_w_dummy_client.h"

#define CORRECT_REQUESTS 0

#define HTTP_PRECONDITION_FAILED 412
#define HTTP_BAD_REQUEST 400
#define HTTP_HDR_BAD_REQUEST "HTTP/1.1 400 Bad Request"
#define HTTP_HDR_PRECONDITION_FAILED "HTTP/1.1 412 Precondition Failed"
#define HTTP_HDR_UNAUTHORIZED "HTTP/1.1 401 Unauthorized"
#define HTTP_HDR_OK "HTTP/1.1 200 OK"

#define MAX_GENA_SIZE 400
#define MAX_SOAP_SIZE 1024
#define MAX_GET_SIZE 400

Device_Info * Device_Struct;
static Upnp_FIFO *event_fifo = NULL;

#ifdef STBS
#define perror
#endif

extern void Device_destroy_g_Device_Struct(void);
extern uint32_t DeviceStateTableInit( Device_Info *Dev_Info, char *DescDocURL);
extern int DeviceHandleActionRequest( IN Device_Info *Dev_Info, INOUT struct Upnp_Action_Request *ca_event );
extern uint32_t DeviceAcceptSubscription( Device_Info *Dev_Info, struct Upnp_Subscription_Request * SubsEvent);

/********************************************************************************
 * Soap action packets
 ********************************************************************************/
char * soap_action_request_bad_content_type_BODY =
		"<s:Envelope xmlns:s=\"http://schemas.xmlsoap.org/soap/envelope/\" s:encodingStyle=\"http://schemas.xmlsoap.org/soap/encoding/\">\r\n" \
		"<s:Header>\r\n" \
		"<soap:Header>\r\n" \
		"</soap:Header>\r\n" \
		"</s:Header>\r\n" \
		"<s:Body>\r\n"  \
		"<u:PowerOn xmlns:u=\"urn:schemas-upnp-org:service:servicecontrol:1\"></u:PowerOn>\r\n" \
		"</s:Body>\r\n" \
		"</s:Envelope>\r\n";

char * soap_action_request_empty_soap_header_BODY =
		"<s:Envelope xmlns:s=\"http://schemas.xmlsoap.org/soap/envelope/\" s:encodingStyle=\"http://schemas.xmlsoap.org/soap/encoding/\">\r\n" \
		"<s:Header>\r\n" \
		"</s:Header>\r\n" \
		"<s:Body>\r\n"  \
		"<u:PowerOn xmlns:u=\"urn:schemas-upnp-org:service:servicecontrol:1\"></u:PowerOn>\r\n" \
		"</s:Body>\r\n" \
		"</s:Envelope>\r\n";

char * soap_action_request_no_action_BODY =
		"<s:Envelope xmlns:s=\"http://schemas.xmlsoap.org/soap/envelope/\" s:encodingStyle=\"http://schemas.xmlsoap.org/soap/encoding/\">\r\n" \
		"<s:Header>\r\n" \
		"<soap:Header>\r\n" \
		"</soap:Header>\r\n" \
		"</s:Header>\r\n" \
		"<s:Body>\r\n"  \
		"</s:Body>\r\n" \
		"</s:Envelope>\r\n";

char * soap_action_request_no_sharp_BODY =
		"<s:Envelope xmlns:s=\"http://schemas.xmlsoap.org/soap/envelope/\" s:encodingStyle=\"http://schemas.xmlsoap.org/soap/encoding/\">\r\n" \
		"<s:Header>\r\n" \
		"<soap:Header>\r\n" \
		"</soap:Header>\r\n" \
		"</s:Header>\r\n" \
		"<s:Body>\r\n"  \
		"<u:PowerOn xmlns:u=\"urn:schemas-upnp-org:service:servicecontrol:1\"></u:PowerOn>\r\n" \
		"</s:Body>\r\n" \
		"</s:Envelope>\r\n";

char * soap_action_request_non_matching_action_name_BODY =
		"<s:Envelope xmlns:s=\"http://schemas.xmlsoap.org/soap/envelope/\" s:encodingStyle=\"http://schemas.xmlsoap.org/soap/encoding/\">\r\n" \
		"<s:Header>\r\n" \
		"<soap:Header>\r\n" \
		"</soap:Header>\r\n" \
		"</s:Header>\r\n" \
		"<s:Body>\r\n"  \
		"<u:PowerDown xmlns:u=\"urn:schemas-upnp-org:service:servicecontrol:1\"></u:PowerDown>\r\n" \
		"</s:Body>\r\n" \
		"</s:Envelope>\r\n";

char * soap_action_request_no_body_BODY =
		"<s:Envelope xmlns:s=\"http://schemas.xmlsoap.org/soap/envelope/\" s:encodingStyle=\"http://schemas.xmlsoap.org/soap/encoding/\">\r\n" \
		"<s:Header>\r\n" \
		"<soap:Header>\r\n" \
		"</soap:Header>\r\n" \
		"</s:Header>\r\n" \
		"</s:Envelope>\r\n";

char * soap_action_request_empty_body_BODY =
		"<s:Envelope xmlns:s=\"http://schemas.xmlsoap.org/soap/envelope/\" s:encodingStyle=\"http://schemas.xmlsoap.org/soap/encoding/\">\r\n" \
		"<s:Header>\r\n" \
		"<soap:Header>\r\n" \
		"</soap:Header>\r\n" \
		"</s:Header>\r\n" \
		"<s:Body>\r\n"  \
		"</s:Body>\r\n" \
		"</s:Envelope>\r\n";

char * soap_heavy_action_request_BODY =
		"<s:Envelope xmlns:s=\"http://schemas.xmlsoap.org/soap/envelope/\" s:encodingStyle=\"http://schemas.xmlsoap.org/soap/encoding/\">\r\n" \
		"<s:Header>\r\n" \
		"<soap:Header>\r\n" \
		"</soap:Header>\r\n" \
		"</s:Header>\r\n" \
		"<s:Body>\r\n"  \
		"<u:PowerOn xmlns:u=\"urn:schemas-upnp-org:service:servicecontrol:1\"></u:PowerOn>\r\n" \
		"<u:PowerOn xmlns:u=\"urn:schemas-upnp-org:service:servicecontrol:1\"></u:PowerOn>\r\n" \
		"<u:PowerOn xmlns:u=\"urn:schemas-upnp-org:service:servicecontrol:1\"></u:PowerOn>\r\n" \
		"<u:PowerOn xmlns:u=\"urn:schemas-upnp-org:service:servicecontrol:1\"></u:PowerOn>\r\n" \
		"<u:PowerOn xmlns:u=\"urn:schemas-upnp-org:service:servicecontrol:1\"></u:PowerOn>\r\n" \
		"<u:PowerOn xmlns:u=\"urn:schemas-upnp-org:service:servicecontrol:1\"></u:PowerOn>\r\n" \
		"<u:PowerOn xmlns:u=\"urn:schemas-upnp-org:service:servicecontrol:1\"></u:PowerOn>\r\n" \
		"<u:PowerOn xmlns:u=\"urn:schemas-upnp-org:service:servicecontrol:1\"></u:PowerOn>\r\n" \
		"<u:PowerOn xmlns:u=\"urn:schemas-upnp-org:service:servicecontrol:1\"></u:PowerOn>\r\n" \
		"<u:PowerOn xmlns:u=\"urn:schemas-upnp-org:service:servicecontrol:1\"></u:PowerOn>\r\n" \
		"<u:PowerOn xmlns:u=\"urn:schemas-upnp-org:service:servicecontrol:1\"></u:PowerOn>\r\n" \
		"<u:PowerOn xmlns:u=\"urn:schemas-upnp-org:service:servicecontrol:1\"></u:PowerOn>\r\n" \
		"<u:PowerOn xmlns:u=\"urn:schemas-upnp-org:service:servicecontrol:1\"></u:PowerOn>\r\n" \
		"<u:PowerOn xmlns:u=\"urn:schemas-upnp-org:service:servicecontrol:1\"></u:PowerOn>\r\n" \
		"<u:PowerOn xmlns:u=\"urn:schemas-upnp-org:service:servicecontrol:1\"></u:PowerOn>\r\n" \
		"<u:PowerOn xmlns:u=\"urn:schemas-upnp-org:service:servicecontrol:1\"></u:PowerOn>\r\n" \
		"<u:PowerOn xmlns:u=\"urn:schemas-upnp-org:service:servicecontrol:1\"></u:PowerOn>\r\n" \
		"<u:PowerOn xmlns:u=\"urn:schemas-upnp-org:service:servicecontrol:1\"></u:PowerOn>\r\n" \
		"<u:PowerOn xmlns:u=\"urn:schemas-upnp-org:service:servicecontrol:1\"></u:PowerOn>\r\n" \
		"</s:Body>\r\n" \
		"</s:Envelope>\r\n";

/********************************************************************************
 * Gena propertyset
 ********************************************************************************/
#if 0
static char * gena_notification_propertyset = "<e:propertyset xmlns:e=\"urn:schemas-upnp-org:event-1-0\"><e:property>\r\n" \
		 "<Picture>0</Picture>\r\n"  \
		 "</e:property>\r\n" \
		 "<e:property>\r\n"   \
		 "<Tint>5</Tint>\r\n" \
		 "</e:property>\r\n"   \
		 "<e:property>\r\n"   \
		 "<Contrast>5</Contrast>\r\n" \
		 "</e:property>\r\n"   \
		 "</e:propertyset>\r\n";
#endif

/********************************************************************************
 * DeviceCallbackEventHandler
 *
 * Description:
 *       Simply enqueues Event in the event fifo
 *
 ********************************************************************************/
static uint32_t DeviceCallbackEventHandler(Upnp_EventType EventType, void *Event, const void *Cookie)
{
	uint32_t rc = UPNP_TEST_STATUS_OK;

	UPNP_TESTS_LOG_FN_ENTRY("DeviceCallbackEventHandler");
#if CORRECT_REQUESTS
	rc = enqueue_UPNP_Event(event_fifo, EventType, Event, Cookie);
#endif
	UPNP_TESTS_LOG_FN_EXIT(rc);

	return rc;
}

#if 0
static uint32_t DeviceCallbackEventHandler_w_subscription(Upnp_EventType EventType, void *Event, const void *Cookie)
{
	uint32_t rc = UPNP_TEST_STATUS_OK;

	UPNP_TESTS_LOG_FN_ENTRY("DeviceCallbackEventHandler");
	if (EventType == UPNP_EVENT_SUBSCRIPTION_REQUEST)
	{
		rc = DeviceAcceptSubscription( Device_Struct, (struct Upnp_Subscription_Request *) Event);
	}
	UPNP_TESTS_LOG_FN_EXIT(rc);

	return rc;
}
#endif

static uint32_t DeviceCallbackEventHandler_w_actionrequest(Upnp_EventType EventType, void *Event, const void *Cookie)
{
	uint32_t rc = UPNP_TEST_STATUS_OK;

	UPNP_TESTS_LOG_FN_ENTRY("DeviceCallbackEventHandler");
	if (EventType == UPNP_CONTROL_ACTION_REQUEST)
	{
		rc = (uint32_t) DeviceHandleActionRequest(Device_Struct,( struct Upnp_Action_Request *)Event);
		ASSERT_TRUE(rc == UPNP_TEST_STATUS_OK );
		if( rc != UPNP_TEST_STATUS_OK )
		{
			UPNP_TESTS_LOG_ERROR(("device: DeviceHandleActionRequest FAILED, %d", rc));
		}
	}

	UPNP_TESTS_LOG_FN_EXIT(rc);

	return rc;
}

static uint32_t ClientCallbackEventHandler(Upnp_EventType EventType, void *Event, const void *Cookie)
{
	uint32_t rc = UPNP_TEST_STATUS_OK;

	UPNP_TESTS_LOG_FN_ENTRY("ClientCallbackEventHandler");

	UPNP_TESTS_LOG_FN_EXIT(rc);

	return rc;
}

/********************************************************************************
 * use_case_w_dummy_client_gena_requests
 * Test of Gena requests using a dummy client
 ********************************************************************************/
void use_case_w_dummy_client_gena_requests(void)
{
	uint32_t rc = UPNP_TEST_STATUS_OK;
	char * ip_address = NULL;
	unsigned short port = 49153U;
	const char desc_doc_name[]="devicedesc.xml";
	const char desc_doc_filename[]="/NDS/config/devicedesc.xml";
	//UpnpDevice_Handle dev_hnd = '\0';
	UpnpClient_Handle cli_hnd = '\0';
	int j;
	const char *device_ServiceTypes[] = { "urn:schemas-upnp-org:service:servicecontrol:1", "urn:schemas-upnp-org:service:servicepicture:1"};
	const char *device_DeviceTypes0[] = {"urn:schemas-upnp-org:device:servicedevice:1"};
	char * reception_buffer = NULL;
	//struct Upnp_Subscription_Request *SubsEvent = NULL;
#if CORRECT_REQUESTS
	char * gena_subscribe_request = "SUBSCRIBE /upnp/event/servicecontrol1 HTTP/1.1\r\n" \
		"HOST: 172.21.136.140:49153\r\n" \
		"CALLBACK: <http://172.21.136.140:49153/>\r\n" \
		"NT: upnp:event\r\n" \
		"TIMEOUT: Second-1801\r\n" \
		"\r\n";
#endif
	char gena_subscribe_request_bad_nt_header[MAX_GENA_SIZE];
	char gena_subscribe_request_with_SID[MAX_GENA_SIZE];
	char gena_subscribe_request_no_callback[MAX_GENA_SIZE];
	char gena_subscribe_request_bad_callback[MAX_GENA_SIZE];
	char gena_subscribe_request_no_nt_header[MAX_GENA_SIZE];

    UPNP_TESTS_LOG_FN_ENTRY("use_case_w_dummy_client_gena_requests");
    printf("entering use case use_case_w_dummy_client_gena_requests\n");

    event_fifo = (Upnp_FIFO *)upnp_tests_malloc( sizeof (Upnp_FIFO) );
	memset(event_fifo,0,sizeof(Upnp_FIFO));

	rc = SYSTEMUTIL_THR_MutexInit(&(event_fifo->FIFOMutex),NULL,g_UPNP_test_context);
	ASSERT_TRUE(rc == SYSTEMUTIL_STATUS_OK );
	if (rc != SYSTEMUTIL_STATUS_OK )
	{
		UPNP_TESTS_LOG_ERROR(("upnp_use_case_1_client_1_device: SYSTEMUTIL_THR_MutexInit FAILED"));
		return;
	}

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

	/* get ip address and port number*/
	ip_address = UpnpGetServerIpAddress();
	if( ip_address == NULL )
	{
		UPNP_TESTS_LOG_ERROR(("device: UpnpGetServerIpAddress FAILED"));
		rc = UPNP_TEST_STATUS_ERROR;
		return;
	}

	port = UpnpGetServerPort();
	if( port == 0U )
	{
		UPNP_TESTS_LOG_ERROR(("device: UpnpGetServerPort FAILED"));
		rc = UPNP_TEST_STATUS_ERROR;
		return;
	}

	rc =  init_Device(ip_address, port, 2, device_ServiceTypes, device_DeviceTypes0[0], (Upnp_FunPtr)&DeviceCallbackEventHandler, desc_doc_name, desc_doc_filename);
	ASSERT_TRUE(rc == UPNP_TEST_STATUS_OK );
	if(UPNP_TEST_STATUS_OK != rc)
	{
		printf("error in Init_Device, rc = %d\n",rc);
		UPNP_TESTS_LOG_ERROR(("Init_Device FAILED with %d",rc));
		return;
	}

	/* set the max subscriptions */
	rc = (uint32_t)UpnpSetMaxSubscriptions( Device_Struct->Dev_Hnd, 10 );
	ASSERT_TRUE(rc == UPNP_TEST_STATUS_OK );
	if(UPNP_TEST_STATUS_OK != rc)
	{
		printf("error in UpnpSetMaxSubscriptions, rc = %d\n",rc);
		UPNP_TESTS_LOG_ERROR(("UpnpSetMaxSubscriptions FAILED with %d",rc));
		return;
	}

	/* set the max subscription Timeout */
	rc = (uint32_t) UpnpSetMaxSubscriptionTimeOut( Device_Struct->Dev_Hnd, 70 );
	ASSERT_TRUE(rc == UPNP_TEST_STATUS_OK );
	if(UPNP_TEST_STATUS_OK != rc)
	{
		printf("error in UpnpSetMaxSubscriptionTimeOut, rc = %d\n",rc);
		UPNP_TESTS_LOG_ERROR(("UpnpSetMaxSubscriptionTimeOut FAILED with %d",rc));
		return;
	}

    rc = (uint32_t) UpnpRegisterClient( (Upnp_FunPtr)&ClientCallbackEventHandler,(void *) cli_hnd, &cli_hnd);
    if (UPNP_TEST_STATUS_OK != rc)
    {
    	printf("error in UpnpRegisterClient, rc = %d\n",rc);
        UPNP_TESTS_LOG_ERROR(("ctrlpt: UpnpRegisterClient FAILED with %d",rc));
        return;
    }

#if CORRECT_REQUESTS

	send_data2((const void *)gena_subscribe_request, strlen(gena_subscribe_request), reception_buffer);
	printf("received gena answer : %s", reception_buffer);
	SubsEvent = (struct Upnp_Subscription_Request *)upnp_tests_malloc( sizeof (struct Upnp_Subscription_Request));
	/*Process the fifo to ensure subscription was received, keep the Event data for further use*/
	rc = process_fifo(event_fifo, UPNP_EVENT_SUBSCRIPTION_REQUEST, SubsEvent, NULL, 10);
	ASSERT_TRUE(rc == UPNP_TEST_STATUS_OK );

	rc = DeviceAcceptSubscription( Device_Struct, SubsEvent);
	ASSERT_TRUE(rc == UPNP_TEST_STATUS_OK );
	if(rc == UPNP_TEST_STATUS_ERROR)
	{
		UPNP_TESTS_LOG_WARN(("device: error with DeviceAcceptSubscription"));
		printf("device: DeviceAcceptSubscription FAILED\n");
	}
	upnp_tests_free(SubsEvent->UDN);
	upnp_tests_free(SubsEvent->ServiceId);
	upnp_tests_free(SubsEvent);
#endif

	sprintf(gena_subscribe_request_no_nt_header, "SUBSCRIBE /upnp/event/servicecontrol1 HTTP/1.1\r\n" \
			"HOST: %s:%d\r\n" \
			"CALLBACK: <http://%s:%d/>\r\n" \
			"TIMEOUT: Second-1801\r\n" \
			"\r\n", ip_address, port, ip_address, port);

	sprintf(gena_subscribe_request_bad_nt_header, "SUBSCRIBE /upnp/event/servicecontrol1 HTTP/1.1\r\n" \
			"HOST: %s:%d\r\n" \
			"CALLBACK: <http://%s:%d/>\r\n" \
			"NT: upnp:fakevalue\r\n" \
			"TIMEOUT: Second-1801\r\n" \
			"\r\n", ip_address, port, ip_address, port);

	sprintf(gena_subscribe_request_with_SID, "SUBSCRIBE /upnp/event/servicecontrol1 HTTP/1.1\r\n" \
			"HOST: %s:%d\r\n" \
			"CALLBACK: <http://%s:%d/>\r\n" \
			"NT: upnp:event\r\n" \
			"TIMEOUT: Second-1801\r\n" \
			"SID: uuid:88e26db4-1dd2-11b2-9cea-8b001d4dcc3a\r\n" \
			"\r\n", ip_address, port, ip_address, port);

	sprintf(gena_subscribe_request_no_callback, "SUBSCRIBE /upnp/event/servicecontrol1 HTTP/1.1\r\n" \
			"HOST: %s:%d\r\n" \
			"NT: upnp:event\r\n" \
			"TIMEOUT: Second-1801\r\n" \
			"\r\n", ip_address, port);

	sprintf(gena_subscribe_request_bad_callback, "SUBSCRIBE /upnp/event/servicecontrol1 HTTP/1.1\r\n" \
			"HOST: %s:%d\r\n" \
			"CALLBACK: badvalue\r\n" \
			"NT: upnp:event\r\n" \
			"TIMEOUT: Second-1801\r\n" \
			"\r\n", ip_address, port);

	reception_buffer = (char *)upnp_tests_malloc(2048U);

	send_data2((void *)gena_subscribe_request_no_nt_header, strlen(gena_subscribe_request_no_nt_header), reception_buffer);
	ASSERT_TRUE(strstr(reception_buffer, HTTP_HDR_BAD_REQUEST) != NULL);
	if (strstr(reception_buffer, HTTP_HDR_BAD_REQUEST) == NULL)
	{
		UPNP_TESTS_LOG_ERROR(("gena_subscribe_request_no_nt_header did not return HTTP_BAD_REQUEST"));
	}

	send_data2((void *)gena_subscribe_request_bad_nt_header, strlen(gena_subscribe_request_bad_nt_header), reception_buffer);
	ASSERT_TRUE(strstr(reception_buffer, HTTP_HDR_PRECONDITION_FAILED) != NULL);
	if (strstr(reception_buffer, HTTP_HDR_PRECONDITION_FAILED) == NULL)
	{
		UPNP_TESTS_LOG_ERROR(("gena_subscribe_request_bad_nt_header did not return HTTP_PRECONDITION_FAILED"));
	}

	send_data2((void *)gena_subscribe_request_with_SID, strlen(gena_subscribe_request_with_SID), reception_buffer);
	ASSERT_TRUE(strstr(reception_buffer, HTTP_HDR_BAD_REQUEST) != NULL);
	if (strstr(reception_buffer, HTTP_HDR_BAD_REQUEST) == NULL)
	{
		UPNP_TESTS_LOG_ERROR(("gena_subscribe_request_with_SID did not return HTTP_BAD_REQUEST"));
	}

	send_data2((void *)gena_subscribe_request_no_callback, strlen(gena_subscribe_request_no_callback), reception_buffer);
	ASSERT_TRUE(strstr(reception_buffer, HTTP_HDR_PRECONDITION_FAILED) != NULL);
	if (strstr(reception_buffer, HTTP_HDR_PRECONDITION_FAILED) == NULL)
	{
		UPNP_TESTS_LOG_ERROR(("gena_subscribe_request_no_callback did not return HTTP_PRECONDITION_FAILED"));
	}

	send_data2((void *)gena_subscribe_request_bad_callback, strlen(gena_subscribe_request_bad_callback), reception_buffer);
	ASSERT_TRUE(strstr(reception_buffer, HTTP_HDR_PRECONDITION_FAILED) != NULL);
	if (strstr(reception_buffer, HTTP_HDR_PRECONDITION_FAILED) == NULL)
	{
		UPNP_TESTS_LOG_ERROR(("gena_subscribe_request_bad_callback did not return HTTP_PRECONDITION_FAILED"));
	}

	upnp_tests_free(reception_buffer);

	/* destroys DeviceType */
	if(Device_Struct->DeviceType != NULL)
	{
		upnp_tests_free(Device_Struct->DeviceType);
	}

	/* destroys of the serviceTypes structure of the device */
	for(j = 0; j < 2; j++)
	{
		if(Device_Struct->device_ServiceTypes[j])
		{
			upnp_tests_free(Device_Struct->device_ServiceTypes[j]);
		}
	}
	upnp_tests_free(Device_Struct->device_ServiceTypes);

	/* destroys the service table */
	upnp_tests_free(Device_Struct->serv_table);

	/* destroys the mutex */
	(void)SYSTEMUTIL_THR_MutexDestroy(&(Device_Struct->ServTableMutex));

	/* finally destroys the structure*/
	upnp_tests_free(Device_Struct);
	free_UPNP_fifo(event_fifo);

	rc = UpnpUnRegisterClient(cli_hnd);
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

    UPNP_TESTS_LOG_FN_EXIT(0);
    printf("exiting use case use_case_w_dummy_client_gena_requests\n");
    return;
}

#ifdef SECURITY_TESTING
/********************************************************************************
 * use_case_w_dummy_client_gena_malicious_callback
 * Test of attack using callback subscription url on third party server
 ********************************************************************************/
void use_case_w_dummy_client_gena_malicious_callback(void)
{
	uint32_t rc = UPNP_TEST_STATUS_OK;
	char * ip_address = NULL;
	unsigned short port = 49153U;
	const char desc_doc_name[]="devicedesc.xml";
	const char desc_doc_filename[]="/NDS/config/devicedesc.xml";
	UpnpClient_Handle cli_hnd = '\0';
	int j;
	const char *device_ServiceTypes[] = { "urn:schemas-upnp-org:service:servicecontrol:1", "urn:schemas-upnp-org:service:servicepicture:1"};
	const char *device_DeviceTypes[] = {"urn:schemas-upnp-org:device:servicedevice:1"};
	char * reception_buffer = NULL;

	const char * victimUrl = "<http://172.21.204.224:8080/>";
	char gena_subscribe_request_malicious_callback[MAX_GENA_SIZE];
	SYSTEMUTIL_XML_Document_t PropSet;
	int NumReqs = 50;

    UPNP_TESTS_LOG_FN_ENTRY("use_case_w_dummy_client_gena_malicious_callback");
    printf("entering use case use_case_w_dummy_client_gena_malicious_callback\n");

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

	/* get ip address and port number*/
	ip_address = UpnpGetServerIpAddress();
	if( ip_address == NULL )
	{
		UPNP_TESTS_LOG_ERROR(("device: UpnpGetServerIpAddress FAILED"));
		rc = UPNP_TEST_STATUS_ERROR;
		return;
	}

	port = UpnpGetServerPort();
	if( port == 0U )
	{
		UPNP_TESTS_LOG_ERROR(("device: UpnpGetServerPort FAILED"));
		rc = UPNP_TEST_STATUS_ERROR;
		return;
	}

	rc =  init_Device(ip_address, port, 2, device_ServiceTypes, device_DeviceTypes[0], (Upnp_FunPtr)&DeviceCallbackEventHandler_w_subscription, desc_doc_name, desc_doc_filename);
	ASSERT_TRUE(rc == UPNP_TEST_STATUS_OK );
	if(UPNP_TEST_STATUS_OK != rc)
	{
		printf("error in Init_Device, rc = %d\n",rc);
		UPNP_TESTS_LOG_ERROR(("Init_Device FAILED with %d",rc));
		return;
	}

	/* set the max subscriptions */
	rc = (uint32_t)UpnpSetMaxSubscriptions( Device_Struct->Dev_Hnd, 10 );
	ASSERT_TRUE(rc == UPNP_TEST_STATUS_OK );
	if(UPNP_TEST_STATUS_OK != rc)
	{
		printf("error in UpnpSetMaxSubscriptions, rc = %d\n",rc);
		UPNP_TESTS_LOG_ERROR(("UpnpSetMaxSubscriptions FAILED with %d",rc));
		return;
	}

	/* set the max subscription Timeout */
	rc = (uint32_t) UpnpSetMaxSubscriptionTimeOut( Device_Struct->Dev_Hnd, 70 );
	ASSERT_TRUE(rc == UPNP_TEST_STATUS_OK );
	if(UPNP_TEST_STATUS_OK != rc)
	{
		printf("error in UpnpSetMaxSubscriptionTimeOut, rc = %d\n",rc);
		UPNP_TESTS_LOG_ERROR(("UpnpSetMaxSubscriptionTimeOut FAILED with %d",rc));
		return;
	}

    rc = (uint32_t) UpnpRegisterClient( ClientCallbackEventHandler,(void *) cli_hnd, &cli_hnd);
    if (UPNP_TEST_STATUS_OK != rc)
    {
    	printf("error in UpnpRegisterClient, rc = %d\n",rc);
        UPNP_TESTS_LOG_ERROR(("ctrlpt: UpnpRegisterClient FAILED with %d",rc));
        return;
    }

    sprintf(gena_subscribe_request_malicious_callback, "SUBSCRIBE /upnp/event/servicecontrol1 HTTP/1.1\r\n" \
			"HOST: %s:%d\r\n" \
			"CALLBACK: %s\r\n" \
			"NT: upnp:event\r\n" \
			"TIMEOUT: Second-1801\r\n" \
			"\r\n", ip_address, port, victimUrl);

	reception_buffer = (char *)upnp_tests_malloc(2048U);
	for(j = 0; j < 500; j++)
	{
		send_data2((const void *)gena_subscribe_request_malicious_callback, strlen(gena_subscribe_request_malicious_callback), reception_buffer);
		ASSERT_TRUE(strstr(reception_buffer, HTTP_HDR_OK) != NULL);
		if (strstr(reception_buffer, HTTP_HDR_OK) == NULL)
		{
			UPNP_TESTS_LOG_ERROR(("gena_subscribe_request_malicious_callback did not return HTTP_HDR_OK : \n%s\n", reception_buffer));
			printf("gena_subscribe_request_malicious_callback did not return HTTP_HDR_OK : \n%s\n", reception_buffer);
		}
	}
	upnp_tests_free(reception_buffer);

	/* destroys DeviceType */
	if(Device_Struct->DeviceType != NULL)
	{
		upnp_tests_free(Device_Struct->DeviceType);
	}

	/* destroys of the serviceTypes structure of the device */
	for(j = 0; j < 2; j++)
	{
		if(Device_Struct->device_ServiceTypes[j])
		{
			upnp_tests_free(Device_Struct->device_ServiceTypes[j]);
		}
	}
	upnp_tests_free(Device_Struct->device_ServiceTypes);

	/* destroys the service table */
	upnp_tests_free(Device_Struct->serv_table);

	/* destroys the mutex */
	(void)SYSTEMUTIL_THR_MutexDestroy(&(Device_Struct->ServTableMutex));

	/* finally destroys the structure*/
	upnp_tests_free(Device_Struct);

	rc = UpnpUnRegisterClient(cli_hnd);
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

    UPNP_TESTS_LOG_FN_EXIT(0);
    printf("exiting use case use_case_w_dummy_client_gena_malicious_callback\n");
    return;
}
#endif

/********************************************************************************
 * use_case_w_dummy_client_soap_actions
 * Tests of SOAP Requests using a dummy client
 ********************************************************************************/
void use_case_w_dummy_client_soap_actions(void)
{
	uint32_t rc = UPNP_TEST_STATUS_OK;
	char * ip_address = NULL;
	unsigned short port = 49153U;
	const char desc_doc_name[]="devicedesc.xml";
	const char desc_doc_filename[]="/NDS/config/devicedesc.xml";
	int j;
	const char *device_ServiceTypes[] = { "urn:schemas-upnp-org:service:servicecontrol:1", "urn:schemas-upnp-org:service:servicepicture:1"};
	const char *device_DeviceTypes0[] = {"urn:schemas-upnp-org:device:servicedevice:1"};
	char * reception_buffer;
	char * soapErrorCode;
	SYSTEMUTIL_XML_Document_t response_doc = NULL;
	uint8_t * envelope;

	char soap_action_request_bad_content_type[MAX_SOAP_SIZE];
	char soap_action_request_non_matching_action_name[MAX_SOAP_SIZE];
	char soap_action_request_empty_body[MAX_SOAP_SIZE];
	char soap_action_request_no_body[MAX_SOAP_SIZE];
	char soap_action_request_no_sharp[MAX_SOAP_SIZE];
	char soap_action_request_no_action[MAX_SOAP_SIZE];
	char soap_action_request_empty_soap_header[MAX_SOAP_SIZE];

    UPNP_TESTS_LOG_FN_ENTRY("use_case_w_dummy_client_soap_actions");
    printf("entering use case use_case_w_dummy_client_soap_actions\n");

    event_fifo = (Upnp_FIFO *)upnp_tests_malloc( sizeof (Upnp_FIFO) );
	memset(event_fifo,0,sizeof(Upnp_FIFO));

	rc = SYSTEMUTIL_THR_MutexInit(&(event_fifo->FIFOMutex),NULL,g_UPNP_test_context);
	ASSERT_TRUE(rc == SYSTEMUTIL_STATUS_OK );
	if (rc != SYSTEMUTIL_STATUS_OK )
	{
		UPNP_TESTS_LOG_ERROR(("upnp_use_case_1_client_1_device: SYSTEMUTIL_THR_MutexInit FAILED"));
		return;
	}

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

	/* get ip address and port number*/
	ip_address = UpnpGetServerIpAddress();
	if( ip_address == NULL )
	{
		UPNP_TESTS_LOG_ERROR(("device: UpnpGetServerIpAddress FAILED"));
		rc = UPNP_TEST_STATUS_ERROR;
		return;
	}

	port = UpnpGetServerPort();
	if( port == 0U )
	{
		UPNP_TESTS_LOG_ERROR(("device: UpnpGetServerPort FAILED"));
		rc = UPNP_TEST_STATUS_ERROR;
		return;
	}

	rc =  init_Device(ip_address, port, 2, device_ServiceTypes, device_DeviceTypes0[0], (Upnp_FunPtr)&DeviceCallbackEventHandler, desc_doc_name, desc_doc_filename);
	ASSERT_TRUE(rc == UPNP_TEST_STATUS_OK );
	if(UPNP_TEST_STATUS_OK != rc)
	{
		printf("error in Init_Device, rc = %d\n",rc);
		UPNP_TESTS_LOG_ERROR(("Init_Device FAILED with %d",rc));
		return;
	}

	/* set the max subscriptions */
	rc = (uint32_t)UpnpSetMaxSubscriptions( Device_Struct->Dev_Hnd, 10 );
	ASSERT_TRUE(rc == UPNP_TEST_STATUS_OK );
	if(UPNP_TEST_STATUS_OK != rc)
	{
		printf("error in UpnpSetMaxSubscriptions, rc = %d\n",rc);
		UPNP_TESTS_LOG_ERROR(("UpnpSetMaxSubscriptions FAILED with %d",rc));
		return;
	}

	/* set the max subscription Timeout */
	rc = (uint32_t) UpnpSetMaxSubscriptionTimeOut( Device_Struct->Dev_Hnd, 70 );
	ASSERT_TRUE(rc == UPNP_TEST_STATUS_OK );
	if(UPNP_TEST_STATUS_OK != rc)
	{
		printf("error in UpnpSetMaxSubscriptionTimeOut, rc = %d\n",rc);
		UPNP_TESTS_LOG_ERROR(("UpnpSetMaxSubscriptionTimeOut FAILED with %d",rc));
		return;
	}

#if CORRECT_REQUESTS
	{
		char * soap_action_request = "POST /upnp/control/servicecontrol1 HTTP/1.1\r\n" \
			"HOST: 172.21.136.140:49153\r\n" \
			"CONTENT-LENGTH: 299\r\n" \
			"CONTENT-TYPE: text/xml; charset=\"utf-8\"\r\n" \
			"SOAPACTION: \"urn:schemas-upnp-org:service:servicecontrol:1#PowerOn\"\r\n" \
			"USER-AGENT: Linux/2.6.18-6.4, UPnP/1.0, NDS_MHF\r\n" \
			"\r\n" \
			"<s:Envelope xmlns:s=\"http://schemas.xmlsoap.org/soap/envelope/\" s:encodingStyle=\"http://schemas.xmlsoap.org/soap/encoding/\">\r\n" \
			"<s:Header>\r\n" \
			"<soap:Header>\r\n" \
			"</soap:Header>\r\n" \
			"</s:Header>\r\n" \
			"<s:Body>\r\n"  \
			"<u:PowerOn xmlns:u=\"urn:schemas-upnp-org:service:servicecontrol:1\"></u:PowerOn>\r\n" \
			"</s:Body>\r\n" \
			"</s:Envelope>\r\n";

		send_data2((const void *)soap_action_request, strlen(soap_action_request), reception_buffer0);
		printf("received server answer : %s", reception_buffer0);
		upnp_tests_free(reception_buffer0);

		struct Upnp_Action_Request *action_req_event = (struct Upnp_Action_Request *)upnp_tests_malloc(sizeof(struct Upnp_Action_Request));
		/*Process the fifo to ensure action was received, keep the Event data for handling by the device*/
		rc = process_fifo(event_fifo, UPNP_CONTROL_ACTION_REQUEST, action_req_event, NULL, 10);
		ASSERT_TRUE(rc == UPNP_TEST_STATUS_OK );

		rc = (uint32_t) DeviceHandleActionRequest(Device_Struct,action_req_event);
		ASSERT_TRUE(rc == UPNP_TEST_STATUS_OK );
		if( rc != UPNP_TEST_STATUS_OK )
		{
			UPNP_TESTS_LOG_ERROR(("device: DeviceHandleActionRequest FAILED, %d", rc));
		}

		if (action_req_event->ActionRequest != SYSTEMUTIL_XML_DOC_ILLEGAL_VALUE)
		{
			SYSTEMUTIL_XML_Document_free(action_req_event->ActionRequest);
		}
		if (action_req_event->SoapHeader != SYSTEMUTIL_XML_DOC_ILLEGAL_VALUE)
		{
			SYSTEMUTIL_XML_Document_free(action_req_event->SoapHeader);
		}
		upnp_tests_free(action_req_event);
	}
#endif

	sprintf(soap_action_request_empty_soap_header,
			"POST /upnp/control/servicecontrol1 HTTP/1.1\r\n" \
			"HOST: %s:%d\r\n" \
			"CONTENT-LENGTH: %d\r\n" \
			"CONTENT-TYPE: text/xml; charset=\"utf-8\"\r\n" \
			"SOAPACTION: \"urn:schemas-upnp-org:service:servicecontrol:1#PowerOn\"\r\n" \
			"USER-AGENT: Linux/2.6.18-6.4, UPnP/1.0, NDS_MHF\r\n" \
			"\r\n" \
			"%s",
			ip_address,
			port,
			strlen(soap_action_request_empty_soap_header_BODY),
			soap_action_request_empty_soap_header_BODY);

	sprintf(soap_action_request_no_action , "POST /upnp/control/servicecontrol1 HTTP/1.1\r\n" \
			"HOST: %s:%d\r\n" \
			"CONTENT-LENGTH: %d\r\n" \
			"CONTENT-TYPE: text/xml; charset=\"utf-8\"\r\n" \
			"SOAPACTION: \"urn:schemas-upnp-org:service:servicecontrol:1#PowerOn\"\r\n" \
			"USER-AGENT: Linux/2.6.18-6.4, UPnP/1.0, NDS_MHF\r\n" \
			"\r\n" \
			"%s",
			ip_address,
			port,
			strlen(soap_action_request_no_action_BODY),
			soap_action_request_no_action_BODY);

	sprintf(soap_action_request_no_sharp , "POST /upnp/control/servicecontrol1 HTTP/1.1\r\n" \
			"HOST: %s:%d\r\n" \
			"CONTENT-LENGTH: %d\r\n" \
			"CONTENT-TYPE: text/xml; charset=\"utf-8\"\r\n" \
			"SOAPACTION: \"urn:schemas-upnp-org:service:servicecontrol:1PowerOn\"\r\n" \
			"USER-AGENT: Linux/2.6.18-6.4, UPnP/1.0, NDS_MHF\r\n" \
			"\r\n" \
			"%s",
			ip_address,
			port,
			strlen(soap_action_request_no_sharp_BODY),
			soap_action_request_no_sharp_BODY);

	sprintf(soap_action_request_non_matching_action_name , "POST /upnp/control/servicecontrol1 HTTP/1.1\r\n" \
			"HOST: %s:%d\r\n" \
			"CONTENT-LENGTH: %d\r\n" \
			"CONTENT-TYPE: text/xml; charset=\"utf-8\"\r\n" \
			"SOAPACTION: \"urn:schemas-upnp-org:service:servicecontrol:1#PowerOn\"\r\n" \
			"USER-AGENT: Linux/2.6.18-6.4, UPnP/1.0, NDS_MHF\r\n" \
			"\r\n" \
			"%s",
			ip_address,
			port,
			strlen(soap_action_request_non_matching_action_name_BODY),
			soap_action_request_non_matching_action_name_BODY);

	sprintf(soap_action_request_no_body , "POST /upnp/control/servicecontrol1 HTTP/1.1\r\n" \
			"HOST: %s:%d\r\n" \
			"CONTENT-LENGTH: %d\r\n" \
			"CONTENT-TYPE: text/xml; charset=\"utf-8\"\r\n" \
			"SOAPACTION: \"urn:schemas-upnp-org:service:servicecontrol:1#PowerOn\"\r\n" \
			"USER-AGENT: Linux/2.6.18-6.4, UPnP/1.0, NDS_MHF\r\n" \
			"\r\n" \
			"%s",
			ip_address,
			port,
			strlen(soap_action_request_no_body_BODY),
			soap_action_request_no_body_BODY);

	sprintf(soap_action_request_empty_body , "POST /upnp/control/servicecontrol1 HTTP/1.1\r\n" \
			"HOST: %s:%d\r\n" \
			"CONTENT-LENGTH: %d\r\n" \
			"CONTENT-TYPE: text/xml; charset=\"utf-8\"\r\n" \
			"SOAPACTION: \"urn:schemas-upnp-org:service:servicecontrol:1#PowerOn\"\r\n" \
			"USER-AGENT: Linux/2.6.18-6.4, UPnP/1.0, NDS_MHF\r\n" \
			"\r\n" \
			"%s",
			ip_address,
			port,
			strlen(soap_action_request_empty_body_BODY),
			soap_action_request_empty_body_BODY);

	sprintf(soap_action_request_bad_content_type , "POST /upnp/control/servicecontrol1 HTTP/1.1\r\n" \
			"HOST: %s:%d\r\n" \
			"CONTENT-LENGTH: %d\r\n" \
			"CONTENT-TYPE: text/html; charset=ISO-8859-4\"\r\n" \
			"SOAPACTION: \"urn:schemas-upnp-org:service:servicecontrol:1#PowerOn\"\r\n" \
			"USER-AGENT: Linux/2.6.18-6.4, UPnP/1.0, NDS_MHF\r\n" \
			"\r\n" \
			"%s",
			ip_address,
			port,
			strlen(soap_action_request_bad_content_type_BODY),
			soap_action_request_bad_content_type_BODY);

	reception_buffer = (char *)upnp_tests_malloc(2048U);

	send_data2((void *)soap_action_request_empty_soap_header, strlen(soap_action_request_empty_soap_header), reception_buffer);
	envelope = (uint8_t *)strstr(reception_buffer, "<s:Envelope");
	if (envelope == NULL)
	{
		UPNP_TESTS_LOG_ERROR(("soap_action_request_empty_soap_header returned with no envelope"));
		goto end;
	}
	SYSTEMUTIL_XML_ParseBuffer(envelope, &response_doc, g_UPNP_test_context );
	soapErrorCode = SampleUtil_GetFirstDocumentItem(response_doc, "errorCode");
	ASSERT_TRUE(atoi(soapErrorCode) == UPNP_SOAP_E_ACTION_FAILED);
	if (atoi(soapErrorCode) != UPNP_SOAP_E_ACTION_FAILED)
	{
		UPNP_TESTS_LOG_ERROR(("soap_action_request_empty_soap_header did not return UPNP_SOAP_E_ACTION_FAILED"));
	}
	upnp_tests_free(soapErrorCode);
	SYSTEMUTIL_XML_Document_free(response_doc);
	response_doc = NULL;
	soapErrorCode = NULL;

	send_data2((void *)soap_action_request_no_action, strlen(soap_action_request_no_action), reception_buffer);
	envelope = (uint8_t *)strstr(reception_buffer, "<s:Envelope");
	if (envelope == NULL)
	{
		UPNP_TESTS_LOG_ERROR(("soap_action_request_empty_soap_header returned with no envelope"));
		goto end;
	}
	SYSTEMUTIL_XML_ParseBuffer(envelope, &response_doc, g_UPNP_test_context );
	soapErrorCode = SampleUtil_GetFirstDocumentItem(response_doc, "errorCode");
	ASSERT_TRUE(atoi(soapErrorCode) == UPNP_SOAP_E_INVALID_ACTION);
	if (atoi(soapErrorCode) != UPNP_SOAP_E_INVALID_ACTION)
	{
		UPNP_TESTS_LOG_ERROR(("soap_action_request_no_soap_header did not return UPNP_SOAP_E_INVALID_ACTION"));
	}
	upnp_tests_free(soapErrorCode);
	SYSTEMUTIL_XML_Document_free(response_doc);
	response_doc = NULL;
	soapErrorCode = NULL;

	send_data2((void *)soap_action_request_no_sharp, strlen(soap_action_request_no_sharp), reception_buffer);
	envelope = (uint8_t *)strstr(reception_buffer, "<s:Envelope");
	if (envelope == NULL)
	{
		UPNP_TESTS_LOG_ERROR(("soap_action_request_empty_soap_header returned with no envelope"));
		goto end;
	}
	SYSTEMUTIL_XML_ParseBuffer(envelope, &response_doc, g_UPNP_test_context );
	soapErrorCode = SampleUtil_GetFirstDocumentItem(response_doc, "errorCode");
	ASSERT_TRUE(atoi(soapErrorCode) == UPNP_SOAP_E_INVALID_ACTION);
	if (atoi(soapErrorCode) != UPNP_SOAP_E_INVALID_ACTION)
	{
		UPNP_TESTS_LOG_ERROR(("soap_action_request_no_sharp did not return UPNP_SOAP_E_INVALID_ACTION"));
	}
	upnp_tests_free(soapErrorCode);
	SYSTEMUTIL_XML_Document_free(response_doc);
	response_doc = NULL;
	soapErrorCode = NULL;

	send_data2((void *)soap_action_request_non_matching_action_name, strlen(soap_action_request_non_matching_action_name), reception_buffer);
	envelope = (uint8_t *)strstr(reception_buffer, "<s:Envelope");
	if (envelope == NULL)
	{
		UPNP_TESTS_LOG_ERROR(("soap_action_request_empty_soap_header returned with no envelope"));
		goto end;
	}
	SYSTEMUTIL_XML_ParseBuffer(envelope, &response_doc, g_UPNP_test_context );
	soapErrorCode = SampleUtil_GetFirstDocumentItem(response_doc, "errorCode");
	ASSERT_TRUE(atoi(soapErrorCode) == UPNP_SOAP_E_INVALID_ACTION);
	if (atoi(soapErrorCode) != UPNP_SOAP_E_INVALID_ACTION)
	{
		UPNP_TESTS_LOG_ERROR(("soap_action_request_non_matching_action_name did not return UPNP_SOAP_E_INVALID_ACTION : %d", atoi(soapErrorCode)));
	}
	upnp_tests_free(soapErrorCode);
	SYSTEMUTIL_XML_Document_free(response_doc);
	response_doc = NULL;
	soapErrorCode = NULL;

	send_data2((void *)soap_action_request_no_body, strlen(soap_action_request_no_body), reception_buffer);
	envelope = (uint8_t *)strstr(reception_buffer, "<s:Envelope");
	if (envelope == NULL)
	{
		UPNP_TESTS_LOG_ERROR(("soap_action_request_empty_soap_header returned with no envelope"));
		goto end;
	}
	SYSTEMUTIL_XML_ParseBuffer(envelope, &response_doc, g_UPNP_test_context );
	soapErrorCode = SampleUtil_GetFirstDocumentItem(response_doc, "errorCode");
	ASSERT_TRUE(atoi(soapErrorCode) == UPNP_SOAP_E_INVALID_ACTION);
	if (atoi(soapErrorCode) != UPNP_SOAP_E_INVALID_ACTION)
	{
		UPNP_TESTS_LOG_ERROR(("soap_action_request_no_body did not return UPNP_SOAP_E_INVALID_ACTION"));
	}
	upnp_tests_free(soapErrorCode);
	SYSTEMUTIL_XML_Document_free(response_doc);
	response_doc = NULL;
	soapErrorCode = NULL;

	send_data2((void *)soap_action_request_empty_body, strlen(soap_action_request_empty_body), reception_buffer);
	envelope = (uint8_t *)strstr(reception_buffer, "<s:Envelope");
	if (envelope == NULL)
	{
		UPNP_TESTS_LOG_ERROR(("soap_action_request_empty_soap_header returned with no envelope"));
		goto end;
	}
	SYSTEMUTIL_XML_ParseBuffer(envelope, &response_doc, g_UPNP_test_context );
	soapErrorCode = SampleUtil_GetFirstDocumentItem(response_doc, "errorCode");
	ASSERT_TRUE(atoi(soapErrorCode) == UPNP_SOAP_E_INVALID_ACTION);
	if (atoi(soapErrorCode) != UPNP_SOAP_E_INVALID_ACTION)
	{
		UPNP_TESTS_LOG_ERROR(("soap_action_request_empty_body did not return UPNP_SOAP_E_INVALID_ACTION"));
	}
	upnp_tests_free(soapErrorCode);
	SYSTEMUTIL_XML_Document_free(response_doc);
	response_doc = NULL;
	soapErrorCode = NULL;

	send_data2((void *)soap_action_request_bad_content_type, strlen(soap_action_request_bad_content_type), reception_buffer);
	ASSERT_TRUE(strstr(reception_buffer, HTTP_HDR_BAD_REQUEST) != NULL);
	if (strstr(reception_buffer, HTTP_HDR_BAD_REQUEST) == NULL)
	{
		UPNP_TESTS_LOG_ERROR(("soap_action_request_bad_content_type did not return HTTP_BAD_REQUEST"));
	}

end:
	upnp_tests_free(reception_buffer);

	/* destroys DeviceType */
	if(Device_Struct->DeviceType != NULL)
	{
		upnp_tests_free(Device_Struct->DeviceType);
	}

	/* destroys of the serviceTypes structure of the device */
	for(j = 0; j < 2; j++)
	{
		if(Device_Struct->device_ServiceTypes[j])
		{
			upnp_tests_free(Device_Struct->device_ServiceTypes[j]);
		}
	}
	upnp_tests_free(Device_Struct->device_ServiceTypes);

	/* destroys the service table */
	upnp_tests_free(Device_Struct->serv_table);

	/* destroys the mutex */
	(void)SYSTEMUTIL_THR_MutexDestroy(&(Device_Struct->ServTableMutex));

	/* finally destroys the structure*/
	upnp_tests_free(Device_Struct);

	free_UPNP_fifo(event_fifo);

	rc = (uint32_t) UpnpFinish();
	ASSERT_TRUE(rc == UPNP_TEST_STATUS_OK );
	if(rc != UPNP_TEST_STATUS_OK)
	{
		printf("use_case_main: Error in UpnpFinish, retCode = %d\n",rc);
	}

	rc = UpnpTerminateStack();
	ASSERT_TRUE(rc == UPNP_TEST_STATUS_OK );

    UPNP_TESTS_LOG_FN_EXIT(0);
    printf("exiting use case use_case_w_dummy_client_soap_actions\n");
    return;
}

/********************************************************************************
 * use_case_w_dummy_client_soap_actions
 * Tests of SOAP Requests using a dummy client
 ********************************************************************************/
void use_case_w_dummy_client_soap_fuzzing(void)
{
	uint32_t rc = UPNP_TEST_STATUS_OK;
	char * ip_address = NULL;
	unsigned short port = 49153U;
	const char desc_doc_name[]="devicedesc.xml";
	const char desc_doc_filename[]="/NDS/config/devicedesc.xml";
	int j;
	const char *device_ServiceTypes[] = { "urn:schemas-upnp-org:service:servicecontrol:1", "urn:schemas-upnp-org:service:servicepicture:1"};
	const char *device_DeviceTypes0[] = {"urn:schemas-upnp-org:device:servicedevice:1"};
	char * reception_buffer;
	int NumReqs = 50;
	char soap_heavy_action_request[2048];

    UPNP_TESTS_LOG_FN_ENTRY("use_case_w_dummy_client_soap_fuzzing");
    printf("entering use case use_case_w_dummy_client_soap_fuzzing\n");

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

	/* get ip address and port number*/
	ip_address = UpnpGetServerIpAddress();
	if( ip_address == NULL )
	{
		UPNP_TESTS_LOG_ERROR(("device: UpnpGetServerIpAddress FAILED"));
		rc = UPNP_TEST_STATUS_ERROR;
		return;
	}

	port = UpnpGetServerPort();
	if( port == 0U )
	{
		UPNP_TESTS_LOG_ERROR(("device: UpnpGetServerPort FAILED"));
		rc = UPNP_TEST_STATUS_ERROR;
		return;
	}

	rc =  init_Device(ip_address, port, 2, device_ServiceTypes, device_DeviceTypes0[0], (Upnp_FunPtr)&DeviceCallbackEventHandler_w_actionrequest, desc_doc_name, desc_doc_filename);
	ASSERT_TRUE(rc == UPNP_TEST_STATUS_OK );
	if(UPNP_TEST_STATUS_OK != rc)
	{
		printf("error in Init_Device, rc = %d\n",rc);
		UPNP_TESTS_LOG_ERROR(("Init_Device FAILED with %d",rc));
		return;
	}

	/* set the max subscriptions */
	rc = (uint32_t)UpnpSetMaxSubscriptions( Device_Struct->Dev_Hnd, 10 );
	ASSERT_TRUE(rc == UPNP_TEST_STATUS_OK );
	if(UPNP_TEST_STATUS_OK != rc)
	{
		printf("error in UpnpSetMaxSubscriptions, rc = %d\n",rc);
		UPNP_TESTS_LOG_ERROR(("UpnpSetMaxSubscriptions FAILED with %d",rc));
		return;
	}

	/* set the max subscription Timeout */
	rc = (uint32_t) UpnpSetMaxSubscriptionTimeOut( Device_Struct->Dev_Hnd, 70 );
	ASSERT_TRUE(rc == UPNP_TEST_STATUS_OK );
	if(UPNP_TEST_STATUS_OK != rc)
	{
		printf("error in UpnpSetMaxSubscriptionTimeOut, rc = %d\n",rc);
		UPNP_TESTS_LOG_ERROR(("UpnpSetMaxSubscriptionTimeOut FAILED with %d",rc));
		return;
	}

	sprintf((char *)soap_heavy_action_request,
			"POST /upnp/control/servicecontrol1 HTTP/1.1\r\n" \
			"HOST: %s:%d\r\n" \
			"CONTENT-LENGTH: %d\r\n" \
			"CONTENT-TYPE: text/xml; charset=\"utf-8\"\r\n" \
			"SOAPACTION: \"urn:schemas-upnp-org:service:servicecontrol:1#PowerOn\"\r\n" \
			"USER-AGENT: Linux/2.6.18-6.4, UPnP/1.0, NDS_MHF\r\n" \
			"\r\n" \
			"%s",
			ip_address,
			port,
			strlen(soap_heavy_action_request_BODY),
			soap_heavy_action_request_BODY);

	reception_buffer = (char *)upnp_tests_malloc(2048U);

	for (j=0; j<NumReqs; j++)
	{
		send_data2((void *)soap_heavy_action_request, strlen(soap_heavy_action_request), reception_buffer);
	}
	upnp_tests_free(reception_buffer);

	/* destroys DeviceType */
	if(Device_Struct->DeviceType != NULL)
	{
		upnp_tests_free(Device_Struct->DeviceType);
	}

	/* destroys of the serviceTypes structure of the device */
	for(j = 0; j < 2; j++)
	{
		if(Device_Struct->device_ServiceTypes[j])
		{
			upnp_tests_free(Device_Struct->device_ServiceTypes[j]);
		}
	}
	upnp_tests_free(Device_Struct->device_ServiceTypes);

	/* destroys the service table */
	upnp_tests_free(Device_Struct->serv_table);

	/* destroys the mutex */
	(void)SYSTEMUTIL_THR_MutexDestroy(&(Device_Struct->ServTableMutex));

	/* finally destroys the structure*/

	upnp_tests_free(Device_Struct);

	rc = (uint32_t) UpnpFinish();
	ASSERT_TRUE(rc == UPNP_TEST_STATUS_OK );
	if(rc != UPNP_TEST_STATUS_OK)
	{
		printf("use_case_main: Error in UpnpFinish, retCode = %d\n",rc);
	}

	rc = UpnpTerminateStack();
	ASSERT_TRUE(rc == UPNP_TEST_STATUS_OK );

    UPNP_TESTS_LOG_FN_EXIT(0);
    printf("exiting use case use_case_w_dummy_client_soap_fuzzing\n");
    return;
}

#ifdef BSKYB_USERAGENT_FILTERING_MANUAL_TEST
/********************************************************************************
 * use_case_w_dummy_client_filtering_option_test
 * Test of the useragent filtering option
 *
 * This tests requires activation of filtering in libupnp.cfg
 * Activation of filtering compromises other tests

 ********************************************************************************/
void use_case_w_dummy_client_filtering_option_test(void)
{
	uint32_t rc = UPNP_TEST_STATUS_OK;
	char * ip_address = NULL;
	unsigned short port = 49153U;
	const char desc_doc_name[]="devicedesc.xml";
	const char desc_doc_filename[]="/NDS/config/devicedesc.xml";
	UpnpDevice_Handle dev_hnd = '\0';
	//UpnpClient_Handle cli_hnd = '\0';
	int j, i;
	const char *device_ServiceTypes[] = { "urn:schemas-upnp-org:service:servicecontrol:1", "urn:schemas-upnp-org:service:servicepicture:1"};
	const char *device_DeviceType = "urn:schemas-upnp-org:device:servicedevice:1";
	char * reception_buffer;
	reception_buffer = (char *)upnp_tests_malloc(2048U);
	SYSTEMUTIL_XML_Document_t response_doc;
	SYSTEMUTIL_XML_Document_t DescDoc;

	char get_device_description_request[MAX_GET_SIZE]="";
	char get_device_description_request_no_useragent[MAX_GET_SIZE]="";
	char get_device_description_request_with_acceptable_useragent[MAX_GET_SIZE]="";

	char * desc_buffer = "<?xml version=\"1.0\"?>"
			"<root xmlns=\"urn:schemas-upnp-org:device-1-0\">"
			"<specVersion>"
			"	    <major>1</major>"
			"	    <minor>0</minor>"
			"	  </specVersion>"
			"	  <device>"
			"	    <deviceType>urn:schemas-upnp-org:device:servicedevice:1</deviceType>"
			"	    <friendlyName>UPnP test service device</friendlyName>"
			"	    <manufacturer>NDS corp</manufacturer>"
			"	    <manufacturerURL>http://www.nds.com</manufacturerURL>"
			"	    <modelDescription>UPnP test service device 1.0</modelDescription>"
			"	    <modelName>ServiceDevice</modelName>"
			"	    <modelNumber>1.0</modelNumber>"
			"	    <modelURL>http://www.nds.com/test</modelURL>"
			"	    <serialNumber>123456789001</serialNumber>"
			"	    <UDN>uuid:Upnp-ServiceDevice-1_0-1234567890001</UDN>"
			"	    <UPC>123456789</UPC>"
			"	    <serviceList>"
			"	      <service>"
			"	        <serviceType>urn:schemas-upnp-org:service:servicecontrol:1</serviceType>"
			"	        <serviceId>urn:upnp-org:serviceId:servicecontrol1</serviceId>"
			"	        <controlURL>/upnp/control/servicecontrol1</controlURL>"
			"	        <eventSubURL>/upnp/event/servicecontrol1</eventSubURL>"
			"	        <SCPDURL>/servicecontrolSCPD.xml</SCPDURL>"
			"	      </service>"
			"	      <service>"
			"	        <serviceType>urn:schemas-upnp-org:service:servicepicture:1</serviceType>"
			"	        <serviceId>urn:upnp-org:serviceId:servicepicture1</serviceId>"
			"	        <controlURL>/upnp/picture/servicepicture1</controlURL>"
			"	        <eventSubURL>/upnp/event/servicepicture1</eventSubURL>"
			"	        <SCPDURL>/servicepictureSCPD.xml</SCPDURL>"
			"	      </service>"
			"	    </serviceList>"
			"	   <presentationURL>/tvdevicepres.html</presentationURL>"
			"	</device>"
			"	</root>";

	UPNP_TESTS_LOG_FN_ENTRY("use_case_w_dummy_client_filtering_option_test");
	printf("entering use case use_case_w_dummy_client_filtering_option_test\n");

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

	port = UpnpGetServerPort();
	if( port == 0U )
	{
		UPNP_TESTS_LOG_ERROR(("device: UpnpGetServerPort FAILED"));
		rc = UPNP_TEST_STATUS_ERROR;
		return;
	}

	rc = (uint32_t) UpnpSetWebServerRootDir( "/NDS/config/" );
	ASSERT_TRUE( UPNP_E_SUCCESS ==  rc )
	if( UPNP_TEST_STATUS_OK != rc )
	{
		printf("error in UpnpSetWebServerRootDir, rc = %d\n",rc);
		UPNP_TESTS_LOG_ERROR(("device: UpnpSetWebServerRootDir FAILED with %d",rc));
	}

	rc = UpnpRegisterRootDevice2(UPNPREG_BUF_DESC, desc_buffer , 0U, 1, (Upnp_FunPtr)&DeviceCallbackEventHandler, (void *) dev_hnd, &dev_hnd);
	ASSERT_TRUE( UPNP_E_SUCCESS ==  rc )
	if( UPNP_E_SUCCESS !=  rc )
	{
		printf("error in UpnpRegisterRootDevice2, rc = %d\n",rc);
		UPNP_TESTS_LOG_ERROR(("device: UpnpRegisterRootDevice2 FAILED with %d",rc));
	}

	/* set the max subscriptions */
	rc = (uint32_t)UpnpSetMaxSubscriptions(dev_hnd, 10 );
	ASSERT_TRUE(rc == UPNP_TEST_STATUS_OK );
	if(UPNP_TEST_STATUS_OK != rc)
	{
		printf("error in UpnpSetMaxSubscriptions, rc = %d\n",rc);
		UPNP_TESTS_LOG_ERROR(("UpnpSetMaxSubscriptions FAILED with %d",rc));
		return;
	}

	/* set the max subscription Timeout */
	rc = (uint32_t) UpnpSetMaxSubscriptionTimeOut( dev_hnd, 70 );
	ASSERT_TRUE(rc == UPNP_TEST_STATUS_OK );
	if(UPNP_TEST_STATUS_OK != rc)
	{
		printf("error in UpnpSetMaxSubscriptionTimeOut, rc = %d\n",rc);
		UPNP_TESTS_LOG_ERROR(("UpnpSetMaxSubscriptionTimeOut FAILED with %d",rc));
		return;
	}

	sprintf(get_device_description_request,
			"GET /devicedesc.xml HTTP/1.1\r\n" \
			"HOST: %s:%d\r\n" \
			"CONNECTION: close\r\n" \
			"USER-AGENT: Linux/2.6.18-6.4 UPnP/1.0 unknown_agent DLNADOC/1.50\r\n" \
			"\r\n",
			ip_address,
			port);

	send_data2((const void *)get_device_description_request, strlen(get_device_description_request), reception_buffer);
	ASSERT_TRUE(strstr(reception_buffer, HTTP_HDR_UNAUTHORIZED) != NULL);
	if (strstr(reception_buffer, HTTP_HDR_UNAUTHORIZED) == NULL)
	{
		UPNP_TESTS_LOG_ERROR(("get_device_description_request_no_useragent did not return HTTP_HDR_UNAUTHORIZED"));
	}

	sprintf(get_device_description_request_no_useragent,
				"GET /devicedesc.xml HTTP/1.1\r\n" \
				"HOST: 172.21.136.140:49153\r\n" \
				"CONNECTION: close\r\n" \
				"\r\n",
				ip_address,
				port);

	send_data2((const void *)get_device_description_request_no_useragent, strlen(get_device_description_request_no_useragent), reception_buffer);
	ASSERT_TRUE(strstr(reception_buffer, HTTP_HDR_UNAUTHORIZED) != NULL);
	if (strstr(reception_buffer, HTTP_HDR_UNAUTHORIZED) == NULL)
	{
		UPNP_TESTS_LOG_ERROR(("get_device_description_request_no_useragent did not return HTTP_HDR_UNAUTHORIZED"));
	}

	sprintf(get_device_description_request_with_acceptable_useragent,
				"GET /devicedesc.xml HTTP/1.1\r\n" \
				"HOST: 172.21.136.140:49153\r\n" \
				"CONNECTION: close\r\n" \
				"USER-AGENT: NDS_MHF\r\n" \
				"\r\n",
				ip_address,
				port);

	send_data2((const void *)get_device_description_request_with_acceptable_useragent, strlen(get_device_description_request_with_acceptable_useragent), reception_buffer);
	ASSERT_TRUE(strstr(reception_buffer, HTTP_HDR_OK) != NULL);
	if (strstr(reception_buffer, HTTP_HDR_OK) == NULL)
	{
		UPNP_TESTS_LOG_ERROR(("get_device_description_request_with_acceptable_useragent did not return HTTP_HDR_OK"));
	}

	/* other acceptable user agents */
    sprintf(get_device_description_request_with_acceptable_useragent,
                "GET /devicedesc.xml HTTP/1.1\r\n" \
                "HOST: 172.21.136.140:49153\r\n" \
                "CONNECTION: close\r\n" \
                "USER-AGENT: NNNNDS_MHF123333\r\n" \
                "\r\n",
                ip_address,
                port);

    send_data2((const void *)get_device_description_request_with_acceptable_useragent, strlen(get_device_description_request_with_acceptable_useragent), reception_buffer);
    ASSERT_TRUE(strstr(reception_buffer, HTTP_HDR_OK) != NULL);
    if (strstr(reception_buffer, HTTP_HDR_OK) == NULL)
    {
        UPNP_TESTS_LOG_ERROR(("get_device_description_request_with_acceptable_useragent did not return HTTP_HDR_OK"));
    }

    sprintf(get_device_description_request_with_acceptable_useragent,
                "GET /devicedesc.xml HTTP/1.1\r\n" \
                "HOST: 172.21.136.140:49153\r\n" \
                "CONNECTION: close\r\n" \
                "USER-AGENT: NDS_MFNDS_MHF\r\n" \
                "\r\n",
                ip_address,
                port);

    send_data2((const void *)get_device_description_request_with_acceptable_useragent, strlen(get_device_description_request_with_acceptable_useragent), reception_buffer);
    ASSERT_TRUE(strstr(reception_buffer, HTTP_HDR_OK) != NULL);
    if (strstr(reception_buffer, HTTP_HDR_OK) == NULL)
    {
        UPNP_TESTS_LOG_ERROR(("get_device_description_request_with_acceptable_useragent did not return HTTP_HDR_OK"));
    }

	rc = (uint32_t) UpnpFinish();
	ASSERT_TRUE(rc == UPNP_TEST_STATUS_OK );
	if(rc != UPNP_TEST_STATUS_OK)
	{
		printf("use_case_main: Error in UpnpFinish, retCode = %d\n",rc);
	}

	rc = UpnpTerminateStack();
	ASSERT_TRUE(rc == UPNP_TEST_STATUS_OK );

    UPNP_TESTS_LOG_FN_EXIT(0);
    printf("exiting use case use_case_w_dummy_client_filtering_option_test\n");
    return;
}
#endif

/********************************************************************************
 * Init_Device
 *
 * Description:
 *       Initialises the device used for the tests.
 * Parameters:
 *   dev_hnd -- Handle to the device
 *
 ********************************************************************************/
uint32_t init_Device(const char *ip_address, unsigned short port, int numServs, const char **ServType, const char *DevType, Upnp_FunPtr CB_Fun, const char *desc_doc_name, const char *desc_doc_filename)
{
	/* path to the xml description file of the device*/
    char desc_doc_url[DESC_URL_SIZE];

    uint32_t rc = UPNP_TEST_STATUS_OK;
    int i = 0;

    UPNP_TESTS_LOG_FN_ENTRY("Init_Device");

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

    //TODO : Alloc the appropriate size depending on the number of services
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

    UPNP_TESTS_LOG_INFO(("device: UpnpRegisterRootDevice2 PASSED"));

    (void)snprintf( desc_doc_url, (uint32_t) DESC_URL_SIZE, "http://%s:%hu/%s", ip_address, port, desc_doc_name );
    UPNP_TESTS_LOG_INFO(("url = %s",desc_doc_url));

    /*sets the state table of the device */
    rc = DeviceStateTableInit( Device_Struct, desc_doc_url);
    if( rc != UPNP_TEST_STATUS_OK )
    {
        UPNP_TESTS_LOG_ERROR(("device: DeviceStateTableInit FAILED with %d",rc));
    	goto error;
    }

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

int send_data2(void *buffer, size_t len, char *rcpt_buffer)
{
    struct timeval l_timeout;
    fd_set l_fdWr;
    size_t bytes_sent = 0U;
    ssize_t retval = -1;
    char reception_buffer[2048U];
    struct sockaddr_in sa;
	uint16_t dest_port = 49153;
	int sockt;
	int nread;
	UPNP_TESTS_LOG_FN_ENTRY("send_data2");

	(void)memset(&sa,0,sizeof(struct sockaddr_in));

	sa.sin_family = (sa_family_t)AF_INET;
	sa.sin_addr.s_addr = inet_addr("127.0.0.1");
	sa.sin_port = htons((uint16_t) dest_port);
    sockt = socket(AF_INET, SOCK_STREAM, 0);
	if(-1 == sockt)
	{
		UPNP_TESTS_LOG_ERROR(("Failed to create socket"));
	}

	retval = connect(sockt, (struct sockaddr *)((void *)&sa),(socklen_t)sizeof(struct sockaddr_in));
	if(retval != UPNP_E_SUCCESS)
	{
		UPNP_TESTS_LOG_ERROR(("Failed to connect to server: %d", retval));
	}

    do
    {
        FD_ZERO(&l_fdWr);
        FD_SET(sockt, &l_fdWr);
        l_timeout.tv_sec  = 1;
        l_timeout.tv_usec = 0;

        retval = select(sockt+1, NULL, &l_fdWr, NULL, &l_timeout);
        if (retval > 0)
        {
            retval = send(sockt, (void *)((uint8_t *)buffer + bytes_sent),  len - bytes_sent, 0);
            if (retval == -1)
            {
                printf("<-- ERROR: Message could not be sent! errno = %d\n",errno);
            }
            else
            {
                bytes_sent += (size_t)retval;
            }
        }
        else
        {
            printf("<-- ERROR: File descriptor not ready! errno = %d\n",errno);
        }
    } while ((retval > 0) && (bytes_sent < len));

    /* Get the data from the server and compare to the expected answer */
    nread = recv(sockt,(void *)reception_buffer,2048U,0);

    reception_buffer[nread] = '\0';
    strncpy(rcpt_buffer, reception_buffer, 2048U);
    close(sockt);
    UPNP_TESTS_LOG_FN_EXIT(retval);
    return bytes_sent;
}

/********************************************************************************
 * use_case_w_dummy_client_stressed_ssdp
 * Tests where application bombards with :
 *  -> multicast SSDP MSearch messages
 *  -> unicast GET messages
 *
 * Application will register a device on the UPNP ctrl pt in order to reply to those.
 *
 ********************************************************************************/
#define NUMBER_OF_CYCLES 120
void use_case_w_dummy_client_stressed_ssdp(void)
{
    unsigned char ttl = 3;
    unsigned char one = 1;
    int yes = 1;
    struct sockaddr_in mcastaddr, sourceAddr4, serverAddr;
    struct in_addr iaddr;
    int ssdpReqSock = 0;
    int GetReqSock[NUMBER_OF_CYCLES], byte_left = 0, bytes_sent = 0, num_written = 0;
    int loop_counter = 0, j;
    char * ip_address = NULL;
    unsigned short port = 49153U;
    const char *device_ServiceTypes[] = { "urn:schemas-upnp-org:service:servicecontrol:1", "urn:schemas-upnp-org:service:servicepicture:1"};
    const char *device_DeviceTypes0[] = {"urn:schemas-upnp-org:device:servicedevice:1"};
    const char desc_doc_name[]="devicedesc.xml";
    const char desc_doc_filename[]="/NDS/config/devicedesc.xml";
    int rc = 0, socklen;
    char get_devicedesc_packet[1024]= "";
    char ssdp_msearch_packet[]= "M-SEARCH * HTTP/1.1\r\n"\
            					"HOST: 239.255.255.250:1900\r\n"\
            					"MAN: \"ssdp:discover\"\r\n"\
            					"ST: ssdp:rootdevice\r\n"
            					"User-Agent: dummyclient SKY DLNADOC/1.50\r\n"
            					"MX: 15\r\n\r\n";
    char errorBuffer[256]="";

    UPNP_TESTS_LOG_FN_ENTRY("use_case_w_dummy_client_stressed_ssdp");
    printf("entering use case use_case_w_dummy_client_stressed_ssdp\n");

    (void)errorBuffer;

    ssdpReqSock = socket(AF_INET, SOCK_DGRAM, 0);

    /* first step, initialise UPNP ctrlpt */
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

    /* get ip address and port number*/
    ip_address = UpnpGetServerIpAddress();
    if( ip_address == NULL )
    {
        UPNP_TESTS_LOG_ERROR(("device: UpnpGetServerIpAddress FAILED"));
        rc = UPNP_TEST_STATUS_ERROR;
        return;
    }

    port = UpnpGetServerPort();
    if( port == 0U )
    {
        UPNP_TESTS_LOG_ERROR(("device: UpnpGetServerPort FAILED"));
        rc = UPNP_TEST_STATUS_ERROR;
        return;
    }

    rc = init_Device(ip_address, port, 2, device_ServiceTypes, device_DeviceTypes0[0], (Upnp_FunPtr)&DeviceCallbackEventHandler, desc_doc_name, desc_doc_filename);
    ASSERT_TRUE(rc == UPNP_TEST_STATUS_OK );
    if(UPNP_TEST_STATUS_OK != rc)
    {
        printf("error in Init_Device, rc = %d\n",rc);
        UPNP_TESTS_LOG_ERROR(("Init_Device FAILED with %d",rc));
        return;
    }

    memset(&iaddr, 0, sizeof(struct in_addr));
    memset(&mcastaddr, 0, sizeof(struct sockaddr_in));
    memset(&sourceAddr4, 0, sizeof(struct sockaddr_in));
    memset(&serverAddr, 0, sizeof(struct sockaddr_in));

    /* create a mcast client socket to bombard with SSDP msearch */
    rc = bind(ssdpReqSock, (struct sockaddr *)&mcastaddr, sizeof(struct sockaddr_in));
    if ( rc < 0 )
    {
        perror("Error binding socket to interface"), exit(0);
    }
    iaddr.s_addr = INADDR_ANY; // use DEFAULT interface

#ifndef STBS /* IP_MULTICAST_IF, IP_MULTICAST_TTL, IP_MULTICAST_LOOP are not posix subset compliant */
    // Set the outgoing interface to DEFAULT
    setsockopt(ssdpReqSock, IPPROTO_IP, IP_MULTICAST_IF, &iaddr, sizeof(struct in_addr));

    // Set multicast packet TTL to 3; default TTL is 1
    setsockopt(ssdpReqSock, IPPROTO_IP, IP_MULTICAST_TTL, &ttl, sizeof(unsigned char));

    // send multicast traffic to myself too
    rc = setsockopt(ssdpReqSock, IPPROTO_IP, IP_MULTICAST_LOOP, &one, sizeof(unsigned char));
#endif

    // set destination multicast address
    mcastaddr.sin_family = AF_INET;
    mcastaddr.sin_addr.s_addr = inet_addr("239.255.255.250");
    mcastaddr.sin_port = htons(1900);

    socklen = sizeof(struct sockaddr_in);
    // receive packet from socket

    /* create a IPv4 address to bombard with GET packets */
    sourceAddr4.sin_family = AF_INET;
    sourceAddr4.sin_addr.s_addr = inet_addr(ip_address);
    /* don't get precisions on the source port, it will take a free port on each run */

    UPNP_TESTS_LOG_INFO(("ipaddress = %s", ip_address));

    // set destination address (UPNP server) to "GET" packets
    serverAddr.sin_family = AF_INET;
    serverAddr.sin_addr.s_addr = inet_addr(ip_address);
    serverAddr.sin_port = htons(port);

    sprintf(get_devicedesc_packet, "GET /devicedesc.xml HTTP/1.1\r\n" \
            "User-Agent: dummyclient SKY DLNADOC/1.50\r\n" \
            "Host: %s:%d\r\n\r\n",ip_address, port);

    do
    {
        //usleep(20000);

        rc = sendto(ssdpReqSock, ssdp_msearch_packet, strlen(ssdp_msearch_packet), 0, (struct sockaddr *)&mcastaddr, socklen);
        if(rc < 0)
        {
            UPNP_TESTS_LOG_ERROR(("Error while sending MCAST MSEARCH!"));
        }
        else
        {
            UPNP_TESTS_LOG_ERROR(("sent a MCAST MSEARCH message of %d bytes!", rc));
        }

        GetReqSock[loop_counter] = socket(AF_INET, SOCK_STREAM, 0);
        sourceAddr4.sin_port = htons(4000 + loop_counter);
        if (setsockopt(GetReqSock[loop_counter], SOL_SOCKET, SO_REUSEADDR, &yes, sizeof(int)) == -1)
        {
            perror("setsockopt");
            exit(1);
        }

        rc = connect(GetReqSock[loop_counter],(struct sockaddr *)&serverAddr, sizeof(serverAddr));
        UPNP_TESTS_LOG_INFO(("Connecting socket to UPNP miniserver returned %d!", rc));
        if(rc != 0)
        {
            UPNP_TESTS_LOG_ERROR(("Error when connecting to UPNP miniserver: %s",strerror_r(errno, errorBuffer, 256)));
            //break;
        }

        UPNP_TESTS_LOG_INFO(("Connecting socket to UPNP miniserver OK!"));

        byte_left = strlen(get_devicedesc_packet);
        bytes_sent = 0;
        while( byte_left > 0 )
        {
            // write data
            num_written = send( GetReqSock[loop_counter], get_devicedesc_packet + bytes_sent, byte_left,
                                          MSG_DONTROUTE
#ifndef STBS
                                          |MSG_NOSIGNAL
#endif
                                          );
            if( num_written == -1 )
            {
                UPNP_TESTS_LOG_ERROR(("Error when writing data to miniserver !"));
                break;
            }
            byte_left = byte_left - num_written;
            bytes_sent += num_written;
        }

        /* first draft, let the sockets pending in order to receive data from miniserver */

        loop_counter++;

    }while(loop_counter < NUMBER_OF_CYCLES);

    sleep(2);
    while(loop_counter > 0)
    {
        close(GetReqSock[loop_counter]);
        loop_counter --;
    }

    /* destroys DeviceType */
    if(Device_Struct->DeviceType != NULL)
    {
        upnp_tests_free(Device_Struct->DeviceType);
    }

    /* destroys of the serviceTypes structure of the device */
    for(j = 0; j < 2; j++)
    {
        if(Device_Struct->device_ServiceTypes[j])
        {
            upnp_tests_free(Device_Struct->device_ServiceTypes[j]);
        }
    }
    upnp_tests_free(Device_Struct->device_ServiceTypes);

    /* destroys the service table */
    upnp_tests_free(Device_Struct->serv_table);

    /* destroys the mutex */
    (void)SYSTEMUTIL_THR_MutexDestroy(&(Device_Struct->ServTableMutex));

    /* finally destroys the structure*/

    upnp_tests_free(Device_Struct);

    rc = (uint32_t) UpnpFinish();
    ASSERT_TRUE(rc == UPNP_TEST_STATUS_OK );
    if(rc != UPNP_TEST_STATUS_OK)
    {
        printf("use_case_main: Error in UpnpFinish, retCode = %d\n",rc);
    }

	rc = UpnpTerminateStack();
	ASSERT_TRUE(rc == UPNP_TEST_STATUS_OK );

    UPNP_TESTS_LOG_FN_EXIT(0);
    printf("exiting use case use_case_w_dummy_client_stressed_ssdp\n");
    return;
}


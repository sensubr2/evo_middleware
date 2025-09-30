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

#include <unistd.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <spawn.h>
#include "use_case_w_dummy_server.h"

#define CORRECT_REQUESTS 0
#define HTTP_HDR_PRECONDITION_FAILED  "HTTP/1.1 412 Precondition Failed"
#define HTTP_HDR_BAD_REQUEST 		  "HTTP/1.1 400 Bad Request"

/* Pointer to environment variables passed with posix_spawn() */
#ifdef STBS
char *environ[1]={NULL};
#else
extern char **environ;
#endif

extern void Device_destroy_g_Device_Struct(void);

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

	UPNP_TESTS_LOG_FN_EXIT(rc);

	return rc;
}

/********************************************************************************
 * ClientCallbackEventHandler
 *
 * Description:
 *       Simply enqueues Event in the event fifo
 *
 ********************************************************************************/
static uint32_t ClientCallbackEventHandler(Upnp_EventType EventType, const void *Event, const void *Cookie)
{
	uint32_t rc = UPNP_TEST_STATUS_OK;

	UPNP_TESTS_LOG_FN_ENTRY("ClientCallbackEventHandler");

	UPNP_TESTS_LOG_FN_EXIT(rc);

	return rc;
}

/********************************************************************************
 * use_case_w_dummy_server
 * Test of chunk mode responses using a dummy server
 ********************************************************************************/
void use_case_w_dummy_server_chunked_responses(void)
{
    uint32_t rc = UPNP_TEST_STATUS_OK;
    char * ip_address = NULL;
    char *xml_buf = NULL;
    char content_type[180]="";

    UPNP_TESTS_LOG_FN_ENTRY("use_case_w_dummy_server_chunked_responses");
    printf("entering use case use_case_w_dummy_server_chunked_responses\n");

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

    rc = launch_http_server("/NDS/bin/test_server");
    ASSERT_TRUE(rc == UPNP_TEST_STATUS_OK );

    rc = UpnpDownloadUrlItem("http://127.0.0.1:17000/chunk_mode_transfer_xml_file", &xml_buf,content_type);
    ASSERT_TRUE(rc == UPNP_TEST_STATUS_OK );

    if(xml_buf)
    {
        osport_free(xml_buf);
        xml_buf = NULL;
    }

    rc = UpnpDownloadUrlItem("http://127.0.0.1:17000/tricky_chunk_mode_transfer_xml_file",&xml_buf,content_type);
    ASSERT_TRUE(rc == UPNP_TEST_STATUS_OK );

    if(xml_buf)
    {
        osport_free(xml_buf);
        xml_buf = NULL;
    }

    /* test with a non valid chunk flow */
    rc = UpnpDownloadUrlItem("http://127.0.0.1:17000/invalid_chunk_mode_transfer_xml_file",&xml_buf,content_type);
    ASSERT_TRUE(rc == UPNP_E_BAD_HTTPMSG );

    /* the http test server stays on accept after first en request due to threaded processing of requests.
     * A second request is needed to actually stop the server.*/
    end_http_server();
    (void)sleep(3U);
    end_http_server();

    rc = (uint32_t) UpnpFinish();
    ASSERT_TRUE(rc == UPNP_TEST_STATUS_OK );
    if(rc != UPNP_TEST_STATUS_OK)
    {
        printf("Error in UpnpFinish, retCode = %d\n",rc);
    }

	rc = UpnpTerminateStack();
	ASSERT_TRUE(rc == UPNP_TEST_STATUS_OK );

    (void)sleep(2U);

    UPNP_TESTS_LOG_FN_EXIT(0);
    printf("exiting use case use_case_w_dummy_server_chunked_responses\n");
    return;

}

/********************************************************************************
 * use_case_w_dummy_server
 * Test of corrupted GENA responses using a dummy server
 ********************************************************************************/
void use_case_w_dummy_server_gena_requests(void)
{
	uint32_t rc = UPNP_TEST_STATUS_OK;
	char * ip_address = NULL;
	unsigned short port = 49153U;
	const char desc_doc_filename[]="/NDS/config/devicedesc3.xml";
	UpnpDevice_Handle dev_hnd = '\0';
	UpnpClient_Handle cli_hnd = '\0';
	int TimeOut = 45000;
	Upnp_SID SubsId;
	char ServiceSubsURL[DESC_URL_SIZE];

    UPNP_TESTS_LOG_FN_ENTRY("use_case_w_dummy_server_gena_requests");
    printf("entering use case use_case_w_dummy_server_gena_requests\n");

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

	rc = launch_http_server("/NDS/bin/test_server");
	ASSERT_TRUE(rc == UPNP_TEST_STATUS_OK );

	rc = (uint32_t) UpnpRegisterClient((Upnp_FunPtr)&ClientCallbackEventHandler,(void *) NULL, &cli_hnd);
	if (UPNP_TEST_STATUS_OK != rc)
	{
		printf("UpnpRegisterClient FAILED with %d",rc);
		UPNP_TESTS_LOG_ERROR(("UpnpRegisterClient FAILED with %d",rc));
		return;
	}

	rc = InitRedirectionDevice(dev_hnd, ip_address, &port, (Upnp_FunPtr)&DeviceCallbackEventHandler, desc_doc_filename);
	ASSERT_TRUE(rc == UPNP_TEST_STATUS_OK );
	if(UPNP_TEST_STATUS_OK != rc)
	{
		printf("error in InitRedirectionDevice, rc = %d\n",rc);
		UPNP_TESTS_LOG_ERROR(("InitRedirectionDevice FAILED with %d",rc));
		return;
	}

	sprintf(ServiceSubsURL, "http://127.0.0.1:17000/upnp/event/no_sid_servicecontrol1");
	rc = UpnpSubscribe( cli_hnd,ServiceSubsURL, &TimeOut, SubsId);
	ASSERT_TRUE(rc == UPNP_E_BAD_RESPONSE );
	if (rc != UPNP_E_BAD_RESPONSE)
	{
		UPNP_TESTS_LOG_INFO(("Subscription to %s did not return UPNP_E_BAD_RESPONSE : %d",ServiceSubsURL,  rc));
		printf("Subscription to %s did not return UPNP_E_BAD_RESPONSE : %d\n",ServiceSubsURL,  rc);
	}

	sprintf(ServiceSubsURL, "http://127.0.0.1:17000/upnp/event/empty_sid_servicecontrol1");
	rc = UpnpSubscribe( cli_hnd,ServiceSubsURL, &TimeOut, SubsId);
	ASSERT_TRUE(rc == UPNP_E_BAD_RESPONSE );
	if (rc != UPNP_E_BAD_RESPONSE)
	{
		printf("Subscription to %s did not return UPNP_E_BAD_RESPONSE : %d\n",ServiceSubsURL,  rc);
		UPNP_TESTS_LOG_INFO(("Subscription to %s did not return UPNP_E_BAD_RESPONSE", ServiceSubsURL));
	}

	sprintf(ServiceSubsURL, "http://127.0.0.1:17000/upnp/event/no_timeout_servicecontrol1");
    rc = UpnpSubscribe( cli_hnd,ServiceSubsURL, &TimeOut, SubsId);
	ASSERT_TRUE(rc == UPNP_E_BAD_RESPONSE );
	if (rc != UPNP_E_BAD_RESPONSE)
	{
		printf("Subscription to %s did not return UPNP_E_BAD_RESPONSE : %d\n",ServiceSubsURL,  rc);
		UPNP_TESTS_LOG_INFO(("Subscription to %s did not return UPNP_E_BAD_RESPONSE", ServiceSubsURL ));
	}

	sprintf(ServiceSubsURL, "http://127.0.0.1:17000/upnp/event/wrong_timeout_servicecontrol1");
	rc = UpnpSubscribe( cli_hnd,ServiceSubsURL, &TimeOut, SubsId);
    ASSERT_TRUE(rc == UPNP_E_BAD_RESPONSE );
    if (rc != UPNP_E_BAD_RESPONSE)
    {
        printf("Subscription to %s did not return UPNP_E_BAD_RESPONSE : %d\n",ServiceSubsURL,  rc);
        UPNP_TESTS_LOG_INFO(("Subscription to %s did not return UPNP_E_BAD_RESPONSE", ServiceSubsURL));
    }

	sprintf(ServiceSubsURL, "http://127.0.0.1:17000/upnp/event/empty_timeout_servicecontrol1");
	rc = UpnpSubscribe( cli_hnd,ServiceSubsURL, &TimeOut, SubsId);
	ASSERT_TRUE(rc == UPNP_E_BAD_RESPONSE );
	if (rc != UPNP_E_BAD_RESPONSE)
	{
		printf("Subscription to %s did not return UPNP_E_BAD_RESPONSE : %d\n",ServiceSubsURL,  rc);
		UPNP_TESTS_LOG_INFO(("Subscription to %s did not return UPNP_E_BAD_RESPONSE", ServiceSubsURL));
	}

	/* the http test server stays on accept after first en request due to threaded processing of requests.
	 * A second request is needed to actually stop the server.*/
	end_http_server();
	sleep(3U);
	end_http_server();

	rc = (uint32_t) UpnpFinish();
	ASSERT_TRUE(rc == UPNP_TEST_STATUS_OK );
	if(rc != UPNP_TEST_STATUS_OK)
	{
		printf("Error in UpnpFinish, retCode = %d\n",rc);
	}

	rc = UpnpTerminateStack();
	ASSERT_TRUE(rc == UPNP_TEST_STATUS_OK );

    UPNP_TESTS_LOG_FN_EXIT(0);
    printf("exiting use case use_case_w_dummy_server_gena_requests\n");
    return;
}

/********************************************************************************
 * use_case_w_dummy_server_gena_notifications
 * Test of corrupted GENA notifications using a dummy server
 ********************************************************************************/
void use_case_w_dummy_server_gena_notifications(void)
{
	uint32_t rc = UPNP_TEST_STATUS_OK;
	char * ip_address = NULL;
	unsigned short port = 49153U;
	const char desc_doc_filename[]="/NDS/config/devicedesc3.xml";
	UpnpDevice_Handle dev_hnd = '\0';
	UpnpClient_Handle cli_hnd = '\0';
	int TimeOut = 45;
	Upnp_SID SubsId;
	char ServiceSubsURL[DESC_URL_SIZE];
	//char * reception_buffer;
	char  reception_buffer[512U];
	//reception_buffer = (char *)upnp_tests_malloc(1024U);

    UPNP_TESTS_LOG_FN_ENTRY("use_case_w_dummy_server_gena_notifications");
    printf("entering use case use_case_w_dummy_server_gena_notifications\n");

	rc = UpnpInitializeStack();
	ASSERT_TRUE(rc == UPNP_TEST_STATUS_OK );

	rc = UpnpInit( ip_address);
	ASSERT_TRUE(rc == UPNP_TEST_STATUS_OK );
	if(UPNP_TEST_STATUS_OK != rc)
	{
		printf("error in upnpinit, rc = %d\n",rc);
		UPNP_TESTS_LOG_ERROR(("UpnpInit FAILED with %d",rc));
		goto end;
	}

	rc = launch_http_server("/NDS/bin/test_server");
	ASSERT_TRUE(rc == UPNP_TEST_STATUS_OK );

	rc = (uint32_t) UpnpRegisterClient((Upnp_FunPtr)&ClientCallbackEventHandler,(void *) NULL, &cli_hnd);
	if (UPNP_TEST_STATUS_OK != rc)
	{
		printf("UpnpRegisterClient FAILED with %d",rc);
		UPNP_TESTS_LOG_ERROR(("UpnpRegisterClient FAILED with %d",rc));
		return;
	}

	rc = InitRedirectionDevice(dev_hnd, ip_address, &port, (Upnp_FunPtr)&DeviceCallbackEventHandler, desc_doc_filename);
	ASSERT_TRUE(rc == UPNP_TEST_STATUS_OK );
	if(UPNP_TEST_STATUS_OK != rc)
	{
		printf("error in InitRedirectionDevice, rc = %d\n",rc);
		UPNP_TESTS_LOG_ERROR(("InitRedirectionDevice FAILED with %d",rc));
		goto end;
	}

	sprintf(ServiceSubsURL, "http://127.0.0.1:17000/upnp/event/servicepicture1");
	rc = UpnpSubscribe( cli_hnd, ServiceSubsURL, &TimeOut, SubsId);
	ASSERT_TRUE(rc == UPNP_TEST_STATUS_OK );
	if (rc != UPNP_TEST_STATUS_OK)
	{
		UPNP_TESTS_LOG_INFO(("Subscription to %s failed", ServiceSubsURL));
	}

	demand_notification("/notification_empty_sid", reception_buffer);
	ASSERT_TRUE(strstr(reception_buffer, HTTP_HDR_PRECONDITION_FAILED) != NULL);
	if (strstr(reception_buffer, HTTP_HDR_PRECONDITION_FAILED) == NULL)
	{
		UPNP_TESTS_LOG_ERROR(("notification_empty_sid did not return HTTP_PRECONDITION_FAILED"));
	}

	demand_notification("/notification_no_sid", reception_buffer);
	ASSERT_TRUE(strstr(reception_buffer, HTTP_HDR_PRECONDITION_FAILED) != NULL);
	if (strstr(reception_buffer, HTTP_HDR_PRECONDITION_FAILED) == NULL)
	{
		UPNP_TESTS_LOG_ERROR(("notification_no_sid did not return HTTP_PRECONDITION_FAILED"));
	}

	demand_notification("/notification_empty_seq", reception_buffer);
	ASSERT_TRUE(strstr(reception_buffer, HTTP_HDR_BAD_REQUEST) != NULL);
	if (strstr(reception_buffer, HTTP_HDR_BAD_REQUEST) == NULL)
	{
		UPNP_TESTS_LOG_ERROR(("notification_empty_seq did not return HTTP_HDR_BAD_REQUEST"));
	}

	demand_notification("/notification_empty-nt", reception_buffer);
	ASSERT_TRUE(strstr(reception_buffer, HTTP_HDR_PRECONDITION_FAILED) != NULL);
	if (strstr(reception_buffer, HTTP_HDR_PRECONDITION_FAILED) == NULL)
	{
		UPNP_TESTS_LOG_ERROR(("notification_empty_nt did not return HTTP_HDR_PRECONDITION_FAILED"));
	}

	demand_notification("/notification_empty_nts", reception_buffer);
	ASSERT_TRUE(strstr(reception_buffer, HTTP_HDR_PRECONDITION_FAILED) != NULL);
	if (strstr(reception_buffer, HTTP_HDR_PRECONDITION_FAILED) == NULL)
		UPNP_TESTS_LOG_ERROR(("notification_empty_nts did not return HTTP_HDR_PRECONDITION_FAILED"));

	demand_notification("/notification_no_seq", reception_buffer);
	ASSERT_TRUE(strstr(reception_buffer, HTTP_HDR_BAD_REQUEST) != NULL);
	if (strstr(reception_buffer, HTTP_HDR_BAD_REQUEST) == NULL)
	{
		UPNP_TESTS_LOG_ERROR(("notification_empty_seq did not return HTTP_HDR_BAD_REQUEST"));
	}

	demand_notification("/notification_no-nt", reception_buffer);
	ASSERT_TRUE(strstr(reception_buffer, HTTP_HDR_BAD_REQUEST) != NULL);
	if (strstr(reception_buffer, HTTP_HDR_BAD_REQUEST) == NULL)
	{
		UPNP_TESTS_LOG_ERROR(("notification_empty_nt did not return HTTP_HDR_BAD_REQUEST"));
	}

	demand_notification("/notification_no_nts", reception_buffer);
	ASSERT_TRUE(strstr(reception_buffer, HTTP_HDR_BAD_REQUEST) != NULL);
	if (strstr(reception_buffer, HTTP_HDR_BAD_REQUEST) == NULL)
	{
		UPNP_TESTS_LOG_ERROR(("notification_empty_nts did not return HTTP_HDR_BAD_REQUEST"));
	}

end:
	/* the http test server stays on accept after first en request due to threaded processing of requests.
	 * A second request is needed to actually stop the server.*/
	end_http_server();
	sleep(3U);
	end_http_server();

	rc = (uint32_t) UpnpFinish();
	ASSERT_TRUE(rc == UPNP_TEST_STATUS_OK );
	if(rc != UPNP_TEST_STATUS_OK)
	{
		printf("Error in UpnpFinish, retCode = %d\n",rc);
	}

	rc = UpnpTerminateStack();
	ASSERT_TRUE(rc == UPNP_TEST_STATUS_OK );

    UPNP_TESTS_LOG_FN_EXIT(0);
    printf("exiting use case use_case_w_dummy_server_gena_notifications\n");

    return;
}

/********************************************************************************
 * use_case_w_dummy_server
 * Test of corrupted SOAP responses from a dummy server
 ********************************************************************************/
void use_case_w_dummy_server_soap_requests(void)
{
	uint32_t rc = UPNP_TEST_STATUS_OK;
	char * ip_address = NULL;
	unsigned short port = 49153U;
	const char desc_doc_filename[]="/NDS/config/devicedesc3.xml";
	UpnpDevice_Handle dev_hnd = '\0';
	UpnpClient_Handle cli_hnd = '\0';
	char ActionCtrlURL[DESC_URL_SIZE];
	char * target_service = "urn:schemas-upnp-org:service:servicecontrol:1";
	DOMString soapHeaderStr = (uint8_t *) "<soap:Header></soap:Header>";
	SYSTEMUTIL_XML_Document_t soapHeader = NULL;
	SYSTEMUTIL_XML_Document_t SoapRespNode = NULL;
	SYSTEMUTIL_XML_Document_t actionNode = NULL;

    UPNP_TESTS_LOG_FN_ENTRY("use_case_w_dummy_server_soap_requests");
    printf("entering use case use_case_w_dummy_server_soap_requests\n");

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

	rc = launch_http_server("/NDS/bin/test_server");
	ASSERT_TRUE(rc == UPNP_TEST_STATUS_OK );

	rc = (uint32_t) UpnpRegisterClient((Upnp_FunPtr)&ClientCallbackEventHandler,(void *) NULL, &cli_hnd);
	if (UPNP_TEST_STATUS_OK != rc)
	{
		printf("UpnpRegisterClient FAILED with %d",rc);
		UPNP_TESTS_LOG_ERROR(("UpnpRegisterClient FAILED with %d",rc));
		return;
	}

	rc = InitRedirectionDevice(dev_hnd, ip_address, &port, (Upnp_FunPtr)&DeviceCallbackEventHandler, desc_doc_filename);
	ASSERT_TRUE(rc == UPNP_TEST_STATUS_OK );
	if(UPNP_TEST_STATUS_OK != rc)
	{
		printf("error in InitRedirectionDevice, rc = %d\n",rc);
		UPNP_TESTS_LOG_ERROR(("InitRedirectionDevice FAILED with %d",rc));
		return;
	}

	SYSTEMUTIL_XML_ParseBuffer( (const uint8_t *)soapHeaderStr, &soapHeader, g_UPNP_test_context );

	actionNode = UpnpMakeAction( "PowerOn", "urn:schemas-upnp-org:service:servicecontrol:1", 0, NULL );
	sprintf(ActionCtrlURL, "http://127.0.0.1:17000/service_no_enveloppe");
	rc = (uint32_t)  UpnpSendActionEx(cli_hnd, 30, ActionCtrlURL,target_service, NULL, soapHeader, actionNode, &SoapRespNode);
	ASSERT_TRUE(rc == UPNP_E_BAD_RESPONSE );
	if(UPNP_E_BAD_RESPONSE != rc)
	{
		printf("UpnpSendActionEx on service_no_enveloppe did not return UPNP_E_BAD_RESPONSE : %d\n",rc);
		UPNP_TESTS_LOG_ERROR(("UpnpSendActionEx on service_no_enveloppe did not return UPNP_E_BAD_RESPONSE : %d",rc));
	}
	SYSTEMUTIL_XML_Document_free(SoapRespNode);

	sprintf(ActionCtrlURL, "http://127.0.0.1:17000/service_null_root_node");
	rc = (uint32_t)  UpnpSendActionEx(cli_hnd, 30, ActionCtrlURL,target_service, NULL, soapHeader, actionNode, &SoapRespNode);
	ASSERT_TRUE(rc == UPNP_E_BAD_RESPONSE );
	if(UPNP_E_BAD_RESPONSE != rc)
	{
		printf("UpnpSendActionEx on service_null_root_node did not return UPNP_E_BAD_RESPONSE : %d\n",rc);
		UPNP_TESTS_LOG_ERROR(("UpnpSendActionEx on service_null_root_node did not return UPNP_E_BAD_RESPONSE : %d",rc));
	}
	SYSTEMUTIL_XML_Document_free(SoapRespNode);

	sprintf(ActionCtrlURL, "http://127.0.0.1:17000/service_no_action");
	rc = (uint32_t)  UpnpSendActionEx(cli_hnd, 30, ActionCtrlURL,target_service, NULL, soapHeader, actionNode, &SoapRespNode);
	ASSERT_TRUE(rc == UPNP_E_BAD_RESPONSE );
	if(UPNP_E_BAD_RESPONSE != rc)
	{
		printf("UpnpSendActionEx on service_no_action did not return UPNP_E_BAD_RESPONSE : %d\n",rc);
		UPNP_TESTS_LOG_ERROR(("UpnpSendActionEx on service_no_action did not return UPNP_E_BAD_RESPONSE : %d",rc));
	}

	sprintf(ActionCtrlURL, "http://127.0.0.1:17000/service_internal_error");
	rc = (uint32_t)  UpnpSendActionEx(cli_hnd, 30, ActionCtrlURL,target_service, NULL, soapHeader, actionNode, &SoapRespNode);
	ASSERT_TRUE(rc == UPNP_SOAP_E_ACTION_FAILED );
	if(UPNP_SOAP_E_ACTION_FAILED != rc)
	{
		printf("UpnpSendActionEx on service_no_action did not return UPNP_SOAP_E_ACTION_FAILED : %d\n",rc);
		UPNP_TESTS_LOG_ERROR(("UpnpSendActionEx on service_no_action did not return UPNP_SOAP_E_ACTION_FAILED : %d",rc));
	}

	/* ade: M-POST not correctly implemented in UPNP */
	/* see soap_request_and_response method */

#if 0
	sprintf(ActionCtrlURL, "http://127.0.0.1:17000/http_method_not_allowed");
	rc = (uint32_t)  UpnpSendActionEx(cli_hnd, 30, ActionCtrlURL,target_service, NULL, soapHeader, actionNode, &SoapRespNode);
	ASSERT_TRUE(rc == UPNP_SOAP_E_ACTION_FAILED );
	if(UPNP_SOAP_E_ACTION_FAILED != rc)
	{
		printf("UpnpSendActionEx on service_no_action did not return UPNP_SOAP_E_ACTION_FAILED : %d\n",rc);
		UPNP_TESTS_LOG_ERROR(("UpnpSendActionEx on service_no_action did not return UPNP_SOAP_E_ACTION_FAILED : %d",rc));
	}
#endif

	SYSTEMUTIL_XML_Document_free(soapHeader);
	SYSTEMUTIL_XML_Document_free(actionNode);
	SYSTEMUTIL_XML_Document_free(SoapRespNode);

	/* the http test server stays on accept after first en request due to threaded processing of requests.
	 * A second request is needed to actually stop the server.*/
	end_http_server();
	sleep(3U);
	end_http_server();

	rc = (uint32_t) UpnpFinish();
	ASSERT_TRUE(rc == UPNP_TEST_STATUS_OK );
	if(rc != UPNP_TEST_STATUS_OK)
	{
		printf("Error in UpnpFinish, retCode = %d\n",rc);
	}

	rc = UpnpTerminateStack();
	ASSERT_TRUE(rc == UPNP_TEST_STATUS_OK );

    UPNP_TESTS_LOG_FN_EXIT(0);
    printf("exiting use case use_case_w_dummy_server_soap_requests\n");
    return;
}

/********************************************************************************
 * use_case_w_dummy_server_soap_requests_timeout
 * Test of corrupted SOAP responses from a dummy server
 ********************************************************************************/
void use_case_w_dummy_server_soap_requests_timeout(void)
{
	uint32_t rc = UPNP_TEST_STATUS_OK;
	char * ip_address = NULL;
	unsigned short port = 49999U;
	const char desc_doc_filename[]="/NDS/config/devicedesc3.xml";
	UpnpDevice_Handle dev_hnd = '\0';
	UpnpClient_Handle cli_hnd = '\0';
	char ActionCtrlURL[DESC_URL_SIZE];
	char * target_service = "urn:schemas-upnp-org:service:servicecontrol:1";
	DOMString soapHeaderStr = (uint8_t *)"<soap:Header></soap:Header>";
	SYSTEMUTIL_XML_Document_t soapHeader = NULL;
	SYSTEMUTIL_XML_Document_t SoapRespNode = NULL;
	SYSTEMUTIL_XML_Document_t actionNode = NULL;

    UPNP_TESTS_LOG_FN_ENTRY("use_case_w_dummy_server_soap_requests_timeout");
    printf("entering use case use_case_w_dummy_server_soap_requests_timeout\n");

	rc = UpnpInitializeStack();
	ASSERT_TRUE(rc == UPNP_TEST_STATUS_OK );

	rc = UpnpInit( ip_address );
	ASSERT_TRUE(rc == UPNP_TEST_STATUS_OK );
	if(UPNP_TEST_STATUS_OK != rc)
	{
		printf("error in upnpinit, rc = %d\n",rc);
		UPNP_TESTS_LOG_ERROR(("UpnpInit FAILED with %d",rc));
		return;
	}

	rc = launch_http_server("/NDS/bin/test_server");
	ASSERT_TRUE(rc == UPNP_TEST_STATUS_OK );

	rc = (uint32_t) UpnpRegisterClient((Upnp_FunPtr)&ClientCallbackEventHandler,(void *) NULL, &cli_hnd);
	if (UPNP_TEST_STATUS_OK != rc)
	{
		printf("UpnpRegisterClient FAILED with %d",rc);
		UPNP_TESTS_LOG_ERROR(("UpnpRegisterClient FAILED with %d",rc));
		return;
	}

	rc = InitRedirectionDevice(dev_hnd, ip_address, &port, (Upnp_FunPtr)&DeviceCallbackEventHandler, desc_doc_filename);
	ASSERT_TRUE(rc == UPNP_TEST_STATUS_OK );
	if(UPNP_TEST_STATUS_OK != rc)
	{
		printf("error in InitRedirectionDevice, rc = %d\n",rc);
		UPNP_TESTS_LOG_ERROR(("InitRedirectionDevice FAILED with %d",rc));
		return;
	}

	SYSTEMUTIL_XML_ParseBuffer( (const uint8_t *)soapHeaderStr, &soapHeader, g_UPNP_test_context );

	actionNode = UpnpMakeAction( "PowerOn", "urn:schemas-upnp-org:service:servicecontrol:1", 0, NULL );
	sprintf(ActionCtrlURL, "http://127.0.0.1:17000/service_no_response");
	rc = (uint32_t)  UpnpSendActionEx(cli_hnd, 5, ActionCtrlURL,target_service, NULL, soapHeader, actionNode, &SoapRespNode);
	ASSERT_TRUE(rc == UPNP_E_TIMEDOUT );
	if(UPNP_E_TIMEDOUT != rc)
	{
		printf("UpnpSendActionEx on service_no_enveloppe did not return UPNP_E_BAD_RESPONSE : %d\n",rc);
		UPNP_TESTS_LOG_ERROR(("UpnpSendActionEx on service_no_enveloppe did not return UPNP_E_BAD_RESPONSE : %d",rc));
	}
#if 0
	sprintf(ActionCtrlURL, "http://127.0.0.1:17000/service_null_root_node");
	rc = (uint32_t)  UpnpSendActionEx(cli_hnd, 30, ActionCtrlURL,target_service, NULL, soapHeader, actionNode, &SoapRespNode);
	ASSERT_TRUE(rc == UPNP_E_BAD_RESPONSE );
	if(UPNP_E_BAD_RESPONSE != rc)
	{
		printf("UpnpSendActionEx on service_null_root_node did not return UPNP_E_BAD_RESPONSE : %d\n",rc);
		UPNP_TESTS_LOG_ERROR(("UpnpSendActionEx on service_null_root_node did not return UPNP_E_BAD_RESPONSE : %d",rc));
	}

	sprintf(ActionCtrlURL, "http://127.0.0.1:17000/service_no_action");
	rc = (uint32_t)  UpnpSendActionEx(cli_hnd, 30, ActionCtrlURL,target_service, NULL, soapHeader, actionNode, &SoapRespNode);
	ASSERT_TRUE(rc == UPNP_E_BAD_RESPONSE );
	if(UPNP_E_BAD_RESPONSE != rc)
	{
		printf("UpnpSendActionEx on service_no_action did not return UPNP_E_BAD_RESPONSE : %d\n",rc);
		UPNP_TESTS_LOG_ERROR(("UpnpSendActionEx on service_no_action did not return UPNP_E_BAD_RESPONSE : %d",rc));
	}
#endif
	SYSTEMUTIL_XML_Document_free(soapHeader);
	SYSTEMUTIL_XML_Document_free(actionNode);
	SYSTEMUTIL_XML_Document_free(SoapRespNode);

	/* the http test server stays on accept after first en request due to threaded processing of requests.
	 * A second request is needed to actually stop the server.*/
	end_http_server();
	sleep(3U);
	end_http_server();

	rc = (uint32_t) UpnpFinish();
	ASSERT_TRUE(rc == UPNP_TEST_STATUS_OK );
	if(rc != UPNP_TEST_STATUS_OK)
	{
		printf("Error in UpnpFinish, retCode = %d\n",rc);
	}

	rc = UpnpTerminateStack();
	ASSERT_TRUE(rc == UPNP_TEST_STATUS_OK );

    UPNP_TESTS_LOG_FN_EXIT(0);
    printf("exiting use case use_case_w_dummy_server_soap_requests_timeout\n");
    return;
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
uint32_t InitRedirectionDevice(UpnpDevice_Handle dev_hnd, const char *ip_address, unsigned short * port, Upnp_FunPtr CB_Fun, const char *desc_doc_filename)
{
    uint32_t rc = UPNP_TEST_STATUS_OK;

    UPNP_TESTS_LOG_FN_ENTRY("InitRedirectionDevice");

    rc = (uint32_t) UpnpSetWebServerRootDir( "/NDS/config/" );
    if( UPNP_TEST_STATUS_OK != rc )
    {
        UPNP_TESTS_LOG_ERROR(("device: UpnpSetWebServerRootDir FAILED with %d",rc));
    	goto error;
    }

    rc = UpnpRegisterRootDevice2(UPNPREG_FILENAME_DESC, desc_doc_filename , 0U, 1, CB_Fun, NULL, &dev_hnd);
    if( UPNP_E_SUCCESS != (int) rc )
    {
        UPNP_TESTS_LOG_ERROR(("device: UpnpRegisterRootDevice2 FAILED with %d",rc));
    	goto error;
    }
    UPNP_TESTS_LOG_INFO(("device: UpnpRegisterRootDevice2 PASSED"));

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

error:

	if(rc != UPNP_TEST_STATUS_OK)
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

uint32_t launch_http_server(char *server_name)
{
    pid_t pid = 0;
    char *args[2];

    UPNP_TESTS_LOG_FN_ENTRY("launch_http_server");

    args[0] = server_name;
    args[1] = NULL;

    if (posix_spawn(&pid, server_name, NULL, NULL, args, environ) != 0)
    {
#ifdef DEBUG
        printf("Could not spawn process %s\n", server_name);
#endif
        UPNP_TESTS_LOG_ERROR(("Could not spawn process %s\n", server_name));
        return -1;
    }
    sleep(1U);
#ifdef DEBUG
    printf("%s spawned (PID = %d)\n", server_name, pid);
#endif
    UPNP_TESTS_LOG_INFO(("%s spawned (PID = %d)\n", server_name, pid));

    UPNP_TESTS_LOG_FN_EXIT(UPNP_TEST_STATUS_OK);

    return 0;
}

void end_http_server(void)
{
	uint32_t rc = UPNP_E_SUCCESS;
	int sock;
	struct sockaddr_in sa;
	uint16_t port = 17000U;

	char * close_server_request = "GET /generic/end_server/ HTTP/1.1\r\n" \
		      	  	  	  	  	  "Host: www.w3.org\r\n"  \
		      	  	  	  	  	  "Content-Length: 9\r\n"  \
		      	  	  	  	  	  "\r\n"  \
		      	  	  	  	  	  "MyContent";

    UPNP_TESTS_LOG_FN_ENTRY("end_http_server");

	(void)memset(&sa,0,sizeof(struct sockaddr_in));

	sa.sin_family = (sa_family_t)AF_INET;
	sa.sin_addr.s_addr = inet_addr("127.0.0.1");
	sa.sin_port = htons((uint16_t) port);

	sock = socket(AF_INET, SOCK_STREAM, 0);
	if(-1 == sock)
	{
        UPNP_TESTS_LOG_ERROR(("Failed to create socket"));
        goto error;
	}

	rc = connect(sock, (struct sockaddr *)((void *)&sa),(socklen_t)sizeof(struct sockaddr_in));
	if(rc != UPNP_E_SUCCESS)
	{
		UPNP_TESTS_LOG_ERROR(("Failed to connect to server: %d", rc));
		goto error;
	}

	rc = send(sock, (const void *)close_server_request, strlen(close_server_request), 0);
	if(rc <= 0)
	{
		UPNP_TESTS_LOG_ERROR(("Failed to connect to server: %d", rc));
		goto error;
	}

error:
	(void)close(sock);

    UPNP_TESTS_LOG_FN_EXIT(UPNP_TEST_STATUS_OK);
    return;
}

/********************************************************************************
 * demand_notification
 *
 * Description:
 *       Sends a GET request to the test server to trigger the GENA notification request associated to the URI
 *
 * WARNING : The server executes the GENA request before responding to the GET and transmits the response from UPnP to the
 * test class as the response to this GET. Scenarios can this way use ASSERT the value of the response associated to the request.
 * Obviously, the response of this get does not reflect the success of the notification request
 *
 ********************************************************************************/
void demand_notification(char * notif_uri, char *rcpt_buffer)
{
	uint32_t rc =  UPNP_E_SUCCESS;
	int sock;
	int nread = 0;
	struct sockaddr_in sa;
	uint16_t port = 17000U;
    /* char reception_buffer[1024U]; */
	char reception_buffer[512U]="";
	char notification_request[200]="";

    UPNP_TESTS_LOG_FN_ENTRY("demand_notification");

	sprintf(notification_request, "GET %s HTTP/1.1\r\n" \
				  	  	  	  	  "Host: 127.0.0.1:%d\r\n"  \
				  	  	  	  	  "\r\n", notif_uri, port);
	(void)memset(&sa,0,sizeof(struct sockaddr_in));

	sa.sin_family = (sa_family_t)AF_INET;
	sa.sin_addr.s_addr = inet_addr("127.0.0.1");
	sa.sin_port = htons((uint16_t) port);

	sock = socket(AF_INET, SOCK_STREAM, 0);
	if(-1 == sock)
	{
        UPNP_TESTS_LOG_ERROR(("Failed to create socket"));
        goto error;
	}

	rc = connect(sock, (struct sockaddr *)((void *)&sa),(socklen_t)sizeof(struct sockaddr_in));
	if(rc != UPNP_E_SUCCESS)
	{
		UPNP_TESTS_LOG_ERROR(("Failed to connect to server: %d", rc));
		goto error;
	}

	rc = send(sock, (const void *)notification_request, strlen(notification_request), 0);
	if(rc <= 0)
	{
		UPNP_TESTS_LOG_ERROR(("Failed to connect to server: %d", rc));
		goto error;
	}

    /* nread = recv(sock,(void *)reception_buffer,1024U,0); */
	nread = recv(sock,(void *)reception_buffer,512U,0);

    reception_buffer[nread] = '\0';

	strncpy(rcpt_buffer, reception_buffer, strlen(reception_buffer));

error:
	(void)close(sock);
    UPNP_TESTS_LOG_FN_EXIT(UPNP_TEST_STATUS_OK);

}

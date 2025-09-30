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

#include "test_init.h"
#include "osport.h"
#include <statcodes.h>
#include <uri.h>
#include <LinkedList.h>
#include <service_table.h>
#include <httpparser.h>
#include <ThreadPool.h>
#include <gena.h>
#include <gena_device.h>
#include <ssdplib.h>

#ifndef UPNP_VERSION_STATUS_OK
#define UPNP_VERSION_STATUS_OK  SYSTEM_MAKE_COMPONENT_STATUS(UPNP_COMP_ID, 0, SEVERITY_NONE, 0) /*!< @brief Success */
#endif

void test_osport()
{
	int ret = 0;
	char *ret_code = NULL;

	UPNP_TESTS_LOG_FN_ENTRY("upnp private API tests");
	printf("entering test_upnp_private_API\n");

	ret = UpnpInitializeStack();
	ASSERT_TRUE(ret == UPNP_E_SUCCESS );

	ret = no_posix_strncasecmp(NULL,NULL,32);
	ASSERT_TRUE(ret == 0);

	ret = no_posix_strncasecmp("test",NULL,32);
	ASSERT_TRUE(ret == 0);

	ret = no_posix_strncasecmp(NULL,"test",32);
	ASSERT_TRUE(ret == 0);

	ret_code = no_posix_strrchr(NULL,2);
	ASSERT_TRUE(ret_code == NULL);

	ret_code = no_posix_strcasestr(NULL,NULL);
	ASSERT_TRUE(ret_code == NULL);

	ret_code = no_posix_strcasestr("test",NULL);
	ASSERT_TRUE(ret_code == NULL);

	ret_code = no_posix_strcasestr(NULL,"test");
	ASSERT_TRUE(ret_code == NULL);

	ret = UpnpTerminateStack();
	ASSERT_TRUE(ret == UPNP_E_SUCCESS );

	UPNP_TESTS_LOG_FN_EXIT(0);
	printf("exiting test_upnp_private_API\n");
}

void test_statcodes()
{
	int ret = 0;
	char *ret_code = NULL;
	int statusCode = 0;

	UPNP_TESTS_LOG_FN_ENTRY("upnp private API tests");
	printf("entering test_upnp_private_API\n");

	ret = UpnpInitializeStack();
	ASSERT_TRUE(ret == UPNP_E_SUCCESS );

	ret_code = (char *)http_get_code_text(statusCode);
	ASSERT_TRUE(ret_code == NULL);

	statusCode = 700;
	ret_code = (char *)http_get_code_text(statusCode);
	ASSERT_TRUE(ret_code == NULL);

	statusCode = -2;
	ret_code = (char *)http_get_code_text(statusCode);
	ASSERT_TRUE(ret_code == NULL);

	statusCode = 100;
	ret_code = (char *)http_get_code_text(statusCode);
	ret = strncmp(ret_code, "Continue", (size_t) 8);
	ASSERT_TRUE(ret == 0);

	statusCode = 102;
	ret_code = (char *)http_get_code_text(statusCode);
	ASSERT_TRUE(ret_code == NULL);

	statusCode = 200;
	ret_code = (char *)http_get_code_text(statusCode);
	ret = strncmp(ret_code, "OK", (size_t) 2);
	ASSERT_TRUE(ret == 0);

	statusCode = 209;
	ret_code = (char *)http_get_code_text(statusCode);
	ASSERT_TRUE(ret_code == NULL);

	statusCode = 302;
	ret_code = (char *)http_get_code_text(statusCode);
	ret = strncmp(ret_code, "Found", (size_t) 5);
	ASSERT_TRUE(ret == 0);

	statusCode = 309;
	ret_code = (char *)http_get_code_text(statusCode);
	ASSERT_TRUE(ret_code == NULL);

	statusCode = 400;
	ret_code = (char *)http_get_code_text(statusCode);
	ret = strncmp(ret_code, "Bad Request", (size_t) 11);
	ASSERT_TRUE(ret == 0);

	statusCode = 421;
	ret_code = (char *)http_get_code_text(statusCode);
	ASSERT_TRUE(ret_code == NULL);

	statusCode = 500;
	ret_code = (char *)http_get_code_text(statusCode);
	ret = strncmp(ret_code, "Internal Server Error", (size_t) 21);
	ASSERT_TRUE(ret == 0);

	statusCode = 511;
	ret_code = (char *)http_get_code_text(statusCode);
	ASSERT_TRUE(ret_code == NULL);

	ret = UpnpTerminateStack();
	ASSERT_TRUE(ret == UPNP_E_SUCCESS );

	UPNP_TESTS_LOG_FN_EXIT(0);
	printf("exiting test_upnp_private_API\n");
}

void test_uri()
{
	int ret = 0;
	token tok0, tok1, tok3;
	hostport_type type;

	UPNP_TESTS_LOG_FN_ENTRY("upnp private API tests");
	printf("entering test_upnp_private_API\n");

	ret = UpnpInitializeStack();
	ASSERT_TRUE(ret == UPNP_E_SUCCESS );

	tok0.buff = "test1";
	tok0.size = strlen("test1");
	tok1.buff = "test1";
	tok1.size = strlen("test1");
	tok3.buff = "tests3";
	tok3.size = strlen("tests3");

	ret = is_escaped("%20");
	ASSERT_TRUE(ret == 1);

	ret = token_cmp(&tok0,&tok3);
	ASSERT_TRUE(ret == 1);

	ret = token_string_cmp(&tok3,"token");
	ASSERT_TRUE(ret == 1);

	ret = token_string_cmp(&tok0,"token");
	ASSERT_TRUE(ret < 0);

	ret = token_string_casecmp(&tok1,"tests3");
	ASSERT_TRUE(ret == 1);

	ret = token_string_casecmp(&tok1,"test2");
	ASSERT_TRUE(ret == -1);

	ret = token_string_casecmp(&tok1,"test1");
	ASSERT_TRUE(ret == 0);

	ret = parse_hostport("[jeje",8,&type);
	ASSERT_TRUE(ret == UPNP_E_INVALID_URL);

	ret = parse_hostport("[jeje]",8,&type);
	ASSERT_TRUE(ret == UPNP_E_INVALID_URL);

	ret = parse_hostport("[jeje]:8888",12,&type);
	ASSERT_TRUE(ret == UPNP_E_INVALID_URL);

	ret = parse_hostport("[jeje]:aa",12,&type);
	ASSERT_TRUE(ret == UPNP_E_INVALID_URL);

	ret = UpnpTerminateStack();
	ASSERT_TRUE(ret == UPNP_E_SUCCESS );

	UPNP_TESTS_LOG_FN_EXIT(0);
	printf("exiting test_upnp_private_API\n");

}

void test_webserver()
{
	int ret = 0;

	UPNP_TESTS_LOG_FN_ENTRY("upnp private API tests");
	printf("entering test_upnp_private_API\n");

	ret = UpnpInitializeStack();
	ASSERT_TRUE(ret == UPNP_E_SUCCESS );

	web_server_clean_alias(NULL);

	ret = web_server_set_alias(NULL,NULL,0,0);
	ASSERT_TRUE(ret == 0);

	ret = UpnpTerminateStack();
	ASSERT_TRUE(ret == UPNP_E_SUCCESS );

	UPNP_TESTS_LOG_FN_EXIT(0);
	printf("exiting test_upnp_private_API\n");
}

void test_linkedlist()
{
	int ret = 0;
	LinkedList list;
	ListNode *newNode = NULL;

	UPNP_TESTS_LOG_FN_ENTRY("upnp private API tests");
	printf("entering test_upnp_private_API\n");

	ret = UpnpInitializeStack();
	ASSERT_TRUE(ret == UPNP_E_SUCCESS );

	ret = ListInit(&list,NULL,NULL);

	newNode = ListAddBefore(&list,NULL,NULL);
	ASSERT_TRUE(newNode == NULL);

	ASSERT_TRUE(NULL == ListDelNode(&list,NULL,0));

	ASSERT_TRUE(NULL == ListFind(NULL,NULL,NULL));

	ret = ListSize(&list);
	ASSERT_TRUE(ret == 0);

	ret = ListDestroy(NULL,1);
	ASSERT_TRUE(ret == EINVAL);

	ret = UpnpTerminateStack();
	ASSERT_TRUE(ret == UPNP_E_SUCCESS );

	UPNP_TESTS_LOG_FN_EXIT(0);
	printf("exiting test_upnp_private_API\n");
}

void test_servicetable()
{
	int ret = 0;
	DOMString elt;
	service_info *srv;
	service_table srv_table, srv_table2, srv_table3;
	SYSTEMUTIL_XML_Document_t doc;
	SYSTEMUTIL_XML_Document_t doc2;
	SYSTEMUTIL_XML_Document_t doc3;
	SYSTEMUTIL_XML_Node_t node = NULL;
	SYSTEMUTIL_XML_Node_t out;

    char * desc_buffer ="<root>"
    					"<specVersion>"
    					"<major>1</major>"
    					"<minor>0</minor>"
    					"</specVersion>"
    					"</root>";

	char * desc_buffer2 = "<?xml version=\"1.0\"?>"
					"<root xmlns=\"urn:schemas-upnp-org:device-1-0\">"
					"<specVersion>"
					"	    <major>1</major>"
					"	    <minor>0</minor>"
					"</specVersion>"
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
					"			<serviceType>urn:schemas-upnp-org:service:servicecontrol:1</serviceType>"
					"	        <serviceId>urn:upnp-org:serviceId:servicecontrol1</serviceId>"
					"	        <controlURL>/upnp/control/servicecontrol1</controlURL>"
					"	        <eventSubURL>/upnp/event/servicecontrol1</eventSubURL>"
					"	        <SCPDURL>/servicecontrolSCPD.xml</SCPDURL>"
					"	      </service>"
					"	    </serviceList>"
					"	   <presentationURL>/tvdevicepres.html</presentationURL>"
					"	</device>"
					"</root>";

	char * desc_buffer3 = "<?xml version=\"1.0\"?>"
					"<root xmlns=\"urn:schemas-upnp-org:device-1-0\">"
					"<specVersion>"
					"	    <major>1</major>"
					"	    <minor>0</minor>"
					"</specVersion>"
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
					"	      </service>"
					"	    </serviceList>"
					"	   <presentationURL>/tvdevicepres.html</presentationURL>"
					"	</device>"
					"</root>";

	UPNP_TESTS_LOG_FN_ENTRY("upnp private API tests");
	printf("entering test_servicetable\n");

	ret = UpnpInitializeStack();
	ASSERT_TRUE(ret == UPNP_E_SUCCESS );

    ret = SYSTEMUTIL_XML_ParseBuffer( (uint8_t *)desc_buffer, &doc, g_UPNP_test_context );
    ASSERT_TRUE(ret == SYSTEMUTIL_STATUS_OK);

    ret = SYSTEMUTIL_XML_ParseBuffer( (uint8_t *)desc_buffer2, &doc2, g_UPNP_test_context );
    ASSERT_TRUE(ret == SYSTEMUTIL_STATUS_OK);

    ret = SYSTEMUTIL_XML_ParseBuffer( (uint8_t *)desc_buffer3, &doc3, g_UPNP_test_context );
    ASSERT_TRUE(ret == SYSTEMUTIL_STATUS_OK);

	elt = getElementValue(NULL);
	ASSERT_TRUE(elt == NULL);

	ret = getSubElement(NULL,node,&out);
	ASSERT_TRUE(ret == 0);

	srv = getServiceList(NULL,NULL,NULL);
	ASSERT_TRUE(srv == NULL);

	ret = getServiceTable(NULL,NULL,NULL);
	ASSERT_TRUE(ret == 0);

	ret = getServiceTable((SYSTEMUTIL_XML_Node_t)doc, &srv_table, NULL);
	ASSERT_TRUE(ret == 0);

	ret = getServiceTable((SYSTEMUTIL_XML_Node_t)doc, &srv_table, "http://127.0.0.1:8888");
	ASSERT_TRUE(ret == 0);

	ret = getServiceTable((SYSTEMUTIL_XML_Node_t)doc2, &srv_table2, NULL);

	ret = getServiceTable((SYSTEMUTIL_XML_Node_t)doc3, &srv_table3, NULL);

	SYSTEMUTIL_XML_Document_free(doc);
	SYSTEMUTIL_XML_Document_free(doc2);
	SYSTEMUTIL_XML_Document_free(doc3);

	ret = UpnpTerminateStack();
	ASSERT_TRUE(ret == UPNP_E_SUCCESS );

	UPNP_TESTS_LOG_FN_EXIT(0);
	printf("exiting test_servicetable\n");
}

void routine()
{
	return;
}

void test_threadpool()
{
	int ret = 0;
	ThreadPool job;
	ThreadPoolJob jobs;
	ThreadPoolStats stats;

	UPNP_TESTS_LOG_FN_ENTRY("upnp private API tests");
	printf("entering test_threadpool\n");

	ret = UpnpInitializeStack();
	ASSERT_TRUE(ret == UPNP_E_SUCCESS );

	ret = ThreadPoolInit(NULL, NULL, NULL);
	ASSERT_TRUE(ret == EINVAL);

	ret = ThreadPoolAddPersistent(NULL,NULL,NULL);
	ASSERT_TRUE(ret == EINVAL);

	ret = ThreadPoolAddPersistent(&job,NULL,NULL);
	ASSERT_TRUE(ret == EINVAL);

	ret = ThreadPoolAddPersistent(NULL,&jobs,NULL);
	ASSERT_TRUE(ret == EINVAL);

	ret = ThreadPoolAdd(NULL,NULL,NULL);
	ASSERT_TRUE(ret == EINVAL);

	ret = ThreadPoolAdd(&job,NULL,NULL);
	ASSERT_TRUE(ret == EINVAL);

	ret = ThreadPoolAdd(NULL,&jobs,NULL);
	ASSERT_TRUE(ret == EINVAL);

	ret = TPAttrInit(NULL);
	ASSERT_TRUE(ret == EINVAL);

	ret = TPJobInit(NULL,routine,NULL);
	ASSERT_TRUE(ret == EINVAL);

	ret = TPJobInit(NULL,NULL,NULL);
	ASSERT_TRUE(ret == EINVAL);

	ret = TPJobSetPriority(NULL,8);
	ASSERT_TRUE(ret == EINVAL);

	ret = TPJobSetPriority(&job,8);
	ASSERT_TRUE(ret == EINVAL);

	ret = TPJobSetFreeFunction(NULL, routine);
	ASSERT_TRUE(ret == EINVAL);

	ret = TPAttrSetMaxThreads(NULL, 8);
	ASSERT_TRUE(ret == EINVAL);

	ret = TPAttrSetStackSize(NULL,8);
	ASSERT_TRUE(ret == EINVAL);

	ret = TPAttrSetJobsPerThread(NULL, 7);
	ASSERT_TRUE(ret == EINVAL);

	ret = NDS_TPAttrSetThreadName(NULL, "name");
	ASSERT_TRUE(ret == EINVAL);

	ret = ThreadPoolGetStats(NULL,NULL);
	ASSERT_TRUE(ret == EINVAL);

	ret = ThreadPoolGetStats(&job,NULL);
	ASSERT_TRUE(ret == EINVAL);

	ret = ThreadPoolGetStats(NULL,&stats);
	ASSERT_TRUE(ret == EINVAL);

	ret = ThreadPoolGetStats(&job,&stats);
	ASSERT_TRUE(ret == 0);

	job.stats.totalJobsHQ = 0;
	job.stats.totalJobsLQ = 0;
	job.stats.totalJobsMQ = 0;

	ret = ThreadPoolGetStats(&job,&stats);
	ASSERT_TRUE(ret == 0);

	ThreadPoolPrintStats(&stats);

	ret = ThreadPoolShutdown(NULL);
	ASSERT_TRUE(ret == EINVAL);

	ret = UpnpTerminateStack();
	ASSERT_TRUE(ret == UPNP_E_SUCCESS );

	UPNP_TESTS_LOG_FN_EXIT(0);
	printf("exiting test_threadpool\n");
}

void test_gena()
{
	int ret = 0;
	UpnpString *out_sid;

	UPNP_TESTS_LOG_FN_ENTRY("upnp private API tests");
	printf("entering test_gena\n");

	ret = UpnpInitializeStack();
	ASSERT_TRUE(ret == UPNP_E_SUCCESS );

	ret = genaInitNotify(-1, NULL, NULL, NULL, NULL, -1, NULL);
	ASSERT_TRUE(ret == GENA_SUCCESS);

	ret = genaInitNotify(-1, "UDN", "SERVID", NULL, NULL, 1, NULL);
	ASSERT_TRUE(ret == GENA_E_BAD_HANDLE);

	ret = genaInitNotifyExt(-1, NULL, NULL, 0, NULL);
	ASSERT_TRUE(ret == GENA_SUCCESS);

	out_sid = UpnpString_new();
	ret = genaSubscribe(-1, "URL", NULL, out_sid);
	ASSERT_TRUE(ret == GENA_E_BAD_HANDLE);

	ret = genaUnSubscribe(-1, "SID");
	ASSERT_TRUE(ret == GENA_E_BAD_HANDLE);

	ret = UpnpTerminateStack();
	ASSERT_TRUE(ret == UPNP_E_SUCCESS );

	UPNP_TESTS_LOG_FN_EXIT(0);
	printf("exiting test_gena\n");
}

void test_ssdp()
{
	int ret = 0;
	char *cmd = "uuid:schemas:Upnp-ServiceDevice-1_0-1234567890001";
	char *cmd2 = "uuid:schemas:device:UpnpDevice-1_0-1234567890001";
	SsdpEvent Evt;

	UPNP_TESTS_LOG_FN_ENTRY("upnp private API tests");
	printf("entering test_ssdp\n");

	ret = UpnpInitializeStack();
	ASSERT_TRUE(ret == UPNP_E_SUCCESS );

	ret = AdvertiseAndReply(0, -1, 0, NULL, NULL, NULL, NULL,0);
	ASSERT_TRUE(ret == UPNP_E_INVALID_HANDLE);

	memset( &Evt, 0, sizeof( SsdpEvent ) );
	ret = unique_service_name(cmd, &Evt);
	ASSERT_TRUE(ret == -1);

	memset( &Evt, 0, sizeof( SsdpEvent ) );
	ret = unique_service_name(cmd2, &Evt);
	ASSERT_TRUE(ret == -1);

	ret = ssdp_request_type1("all");
	ASSERT_TRUE(ret == SSDP_SERROR);

	ret = ssdp_request_type("all", &Evt);
	ASSERT_TRUE(ret == -1);

	ret = UpnpTerminateStack();
	ASSERT_TRUE(ret == UPNP_E_SUCCESS );

	UPNP_TESTS_LOG_FN_EXIT(0);
	printf("exiting test_ssdp\n");
}

void test_urlconfig()
{
	int ret = 0;
	SYSTEMUTIL_XML_Document_t doc,doc2,doc3;
	time_t last_modified;
	char * desc_buffer2 = "<?xml version=\"1.0\"?>"
					"<root xmlns=\"urn:schemas-upnp-org:device-1-0\">"
					"<specVersion>"
					"	    <major>1</major>"
					"	    <minor>0</minor>"
					"</specVersion>"
					"<URLBase>127.0.0.1:9999</URLBase>"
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
	char * desc_buffer3 = "<?xml version=\"1.0\"?>"
					"<root xmlns=\"urn:schemas-upnp-org:device-1-0\">"
					"<specVersion>"
					"	    <major>1</major>"
					"	    <minor>0</minor>"
					"</specVersion>"
					"<URLBase></URLBase>"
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
	char * desc_buffer4 = "<?xml version=\"1.0\"?>"
					"<root xmlns=\"urn:schemas-upnp-org:device-1-0\">"
					"<specVersion>"
					"	    <major>1</major>"
					"	    <minor>0</minor>"
					"</specVersion>"
					"<URLBase>http://127.0.0.1:9999/uneverybigbigbigurlincroyablementlonguecommeantinconstitutionnellementfpnaepgnepgnpangpnaepvnpanpnbnnbanbanbznpbnzpbnpzrnbpznrpbnzprnbpzrnbpnzpbnzornbpzrnbpznrpbnzprnbpzrnnozrnbpozrnbopnzeropbnzropnbpozrnbpozrnrbponzpbnzrb</URLBase>"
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
	struct sockaddr addr;
	char *docURL;

	UPNP_TESTS_LOG_FN_ENTRY("upnp private API tests");
	printf("entering test_urlconfig\n");

	ret = UpnpInitializeStack();
	ASSERT_TRUE(ret == UPNP_E_SUCCESS );

	ret = SYSTEMUTIL_XML_ParseBuffer( (uint8_t *) desc_buffer2, &doc, g_UPNP_context );
	ret = SYSTEMUTIL_XML_ParseBuffer( (uint8_t *) desc_buffer3, &doc2, g_UPNP_context );
	ret = SYSTEMUTIL_XML_ParseBuffer( (uint8_t *) desc_buffer4, &doc3, g_UPNP_context );

	addr.sa_family = AF_INET6;
	ret = configure_urlbase(doc, &addr, "myalias.xml", last_modified, docURL);
	ASSERT_TRUE(ret == UPNP_E_INVALID_URL);

	addr.sa_family = AF_INET;
	ret = configure_urlbase(doc, &addr, "myalias.xml", last_modified, docURL);
	ASSERT_TRUE(ret == UPNP_E_INVALID_URL);

	ret = configure_urlbase(doc2, &addr, "myalias.xml",last_modified, docURL);
	ASSERT_TRUE(ret == UPNP_E_INVALID_DESC);

	ret = configure_urlbase(doc3, &addr, "myalias.xml",last_modified, docURL);
	ASSERT_TRUE(ret == UPNP_E_URL_TOO_BIG);

	SYSTEMUTIL_XML_Document_free(doc);
	SYSTEMUTIL_XML_Document_free(doc2);
	SYSTEMUTIL_XML_Document_free(doc3);

	ret = UpnpTerminateStack();
	ASSERT_TRUE(ret == UPNP_E_SUCCESS );

	UPNP_TESTS_LOG_FN_EXIT(0);
	printf("exiting test_urlconfig\n");
}

void test_membuffer()
{
	int ret = 0;
	membuffer m;
	UPNP_TESTS_LOG_FN_ENTRY("upnp private API tests");
	printf("entering test_membuffer\n");

	ret = UpnpInitializeStack();
	ASSERT_TRUE(ret == UPNP_E_SUCCESS );

	ret = membuffer_assign(&m, NULL, 18);
	ASSERT_TRUE(ret == 0);

	ret = membuffer_insert(&m, NULL, 15, 19);
	ASSERT_TRUE(ret == UPNP_E_OUTOF_BOUNDS);
;
	membuffer_init(&m);
	membuffer_delete(&m, 5, 45);

	ret = membuffer_assign_str(&m, "JEJE");
	ASSERT_TRUE(ret == 0);

	membuffer_delete(&m, 2, 45);

	membuffer_destroy(NULL);

	ret = UpnpTerminateStack();
	ASSERT_TRUE(ret == UPNP_E_SUCCESS );

	UPNP_TESTS_LOG_FN_EXIT(0);
	printf("exiting test_membuffer\n");
}

void test_miniserver()
{
	int ret = 0;
	bool retBool;

	UPNP_TESTS_LOG_FN_ENTRY("upnp private API tests");
	printf("entering test_miniserver\n");

	ret = UpnpInitializeStack();
	ASSERT_TRUE(ret == UPNP_E_SUCCESS )

	retBool = get_gMServState();
	ASSERT_TRUE(retBool == false );

	ret = StopMiniServer();
	ASSERT_TRUE(ret == 0 );

	ret = UpnpTerminateStack();
	ASSERT_TRUE(ret == UPNP_E_SUCCESS );

	UPNP_TESTS_LOG_FN_EXIT(0);
	printf("exiting test_miniserver\n");
}

void test_http()
{
	int ret = 0;
	int response_major_vers,response_minor_vers;
	uri_type real,fixed;

	UPNP_TESTS_LOG_FN_ENTRY("upnp private API tests");
	printf("entering test_http\n");

	ret = UpnpInitializeStack();
	ASSERT_TRUE(ret == UPNP_E_SUCCESS );

	ret = sock_config(-1);
	ASSERT_TRUE(ret == UPNP_E_SOCKET_ERROR);

	ret = http_FixStrUrl("Myurl",2,&fixed);
	ASSERT_TRUE(ret == UPNP_E_INVALID_URL);

	real.hostport.IPaddress.ss_family = -1;
	ret = http_Connect(&real,&fixed);
	ASSERT_TRUE(ret == UPNP_E_OUTOF_SOCKET);

	http_CalcResponseVersion(1,0,&response_major_vers,&response_minor_vers);

	ret = UpnpTerminateStack();
	ASSERT_TRUE(ret == UPNP_E_SUCCESS );

	UPNP_TESTS_LOG_FN_EXIT(0);
	printf("exiting test_http\n");

}


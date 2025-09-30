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

#include <TimerThread.h>
#include <upnpdebug.h>
#include "test_init.h"
#include "upnpapi.h"

/*
 * aim of this C file = calling once all the functions of the API
 * contained in the UPnP section
 *
 */

#ifndef UPNP_VERSION_STATUS_OK
#define UPNP_VERSION_STATUS_OK  SYSTEM_MAKE_COMPONENT_STATUS(UPNP_COMP_ID, 0, SEVERITY_NONE, 0) /*!< @brief Success */
#endif

#ifndef IXML_SUCCESS
#define IXML_SUCCESS 0
#endif

#define BAD_HANDLE 0xFFFF

static uint32_t DeviceUselessCallbackEventHandler(Upnp_EventType EventType, const void *Event, const void *Cookie);

void test_upnp_API(void)
{
    /* definition of variables that will be needed for the test of the upnp api */
    int ret = 0;
    unsigned short retour = 0U;
    char *retChar = NULL;
    char *pt_char = NULL, *pt_char2 = NULL, *pt_char3 = NULL, *pt_char4 = NULL;
    const char *pt_char5 = NULL;
    SYSTEMUTIL_XML_Document_t pt_Document = NULL;
    SYSTEM_STATUS l_ret;
    char upnp_version[COMPONENT_MAX_VERSION_STRING_LENGTH];
    int nbdevices;
    char **devices;
    char *u_agent[1];
    char *client_filter[3] = {"filter-1", "filter-2", "filter-3"};
#if 0
    char *invalid_client_filter[2] = {"filter-4", NULL};
    struct Handle_Info *handle_info;
    UpnpClient_Handle t_Client_out;
#endif
    UpnpClient_Handle t_ClientHandle = 0;
    UpnpDevice_Handle t_DeviceHandle = 0, *pt_DeviceHandle = NULL;
    Upnp_FunPtr t_FunPtr = NULL;
    Upnp_SID t_SID;
    SYSTEMUTIL_XML_Document_t pt_IXML_Document = NULL;
    DOMString *pt_DOMString = NULL;
    Upnp_DescType t_DescType = UPNPREG_URL_DESC;

    /* test of the upnp api */

    UPNP_TESTS_LOG_FN_ENTRY("upnp API tests");
    printf("entering test_upnp_API\n");

    UPNP_TESTS_LOG_INFO(("\n***************************************************\n"));
    UPNP_TESTS_LOG_INFO(("*********** => dummy tests *****************\n"));
    UPNP_TESTS_LOG_INFO(("***************************************************\n\n"));

    /***********************************************************************************/
    /******************** dummy calls before sdk initialised ***************************/
    /***********************************************************************************/

    /* For gcov compliancy */
    dummyDebug();
    dummytimerThread();

    /* For API coverage compliancy */
      
    ret = UpnpFinish();
    ASSERT_TRUE(ret == UPNP_E_FINISH);

    (void)UpnpInit2(NULL, 0U);

    (void)UpnpGetServerPort6();

    (void)UpnpGetServerIp6Address();

    (void)UpnpGetServerUlaGuaIp6Address();

    ret = UpnpSetMaxContentLength(0);
    ASSERT_TRUE(ret == UPNP_E_FINISH);

    ret = UpnpIsWebserverEnabled();
    ASSERT_TRUE(ret == 0);

#ifdef DEBUG
    retour = UpnpGetServerPort();
    ASSERT_TRUE(retour == 0U);

#ifdef UPNP_ENABLE_IPV6
    retour = UpnpGetServerPort6();
    ASSERT_TRUE(retour == 0U);
#endif

    retChar = UpnpGetServerIpAddress();
    ASSERT_TRUE(retChar == NULL);

#ifdef UPNP_ENABLE_IPV6
    retChar = UpnpGetServerIp6Address();
    ASSERT_TRUE(retChar == NULL);

    retChar = UpnpGetServerUlaGuaIp6Address();
    ASSERT_TRUE(retChar == NULL);
#endif

#if UPNP_HAVE_DEVICE
    ret = UpnpRegisterRootDevice(NULL,t_FunPtr,NULL, pt_DeviceHandle);
    ASSERT_TRUE(ret == UPNP_E_FINISH);
    ret = UpnpRegisterRootDevice2(t_DescType,NULL,0U,0,t_FunPtr,NULL,pt_DeviceHandle);
    ASSERT_TRUE(ret == UPNP_E_FINISH);

#ifdef UPNP_ENABLE_IPV6
    ret = UpnpRegisterRootDevice3(NULL,NULL,NULL,NULL,0);
    ASSERT_TRUE(ret == UPNP_E_FINISH);
#endif
#endif

#if UPNP_HAVE_DEVICE
    ret = UpnpUnRegisterRootDevice(t_DeviceHandle);
    ASSERT_TRUE(ret == UPNP_E_FINISH);
#endif

#if UPNP_HAVE_CLIENT
    ret = UpnpRegisterClient( t_FunPtr, NULL,&t_ClientHandle);
    ASSERT_TRUE(ret == UPNP_E_FINISH);

    ret = UpnpUnRegisterClient( t_ClientHandle );
    ASSERT_TRUE(ret == UPNP_E_FINISH);
#endif

#if UPNP_HAVE_CLIENT
    ret = UpnpSearchAsync(t_ClientHandle,0,NULL,NULL);
    ASSERT_TRUE(ret == UPNP_E_FINISH);
#endif

#if UPNP_HAVE_DEVICE
    ret = UpnpSendAdvertisement(t_DeviceHandle,0);
    ASSERT_TRUE(ret == UPNP_E_FINISH);
#endif

#if UPNP_HAVE_CLIENT
#if 0
    ret = UpnpGetServiceVarStatus(t_ClientHandle,NULL,NULL,pt_DOMString);
    ASSERT_TRUE(ret == UPNP_E_FINISH);

    ret = UpnpGetServiceVarStatusAsync(t_ClientHandle,NULL,NULL,t_FunPtr,NULL);
    ASSERT_TRUE(ret == UPNP_E_FINISH);
#endif
    ret = UpnpSendAction(t_ClientHandle, 0, NULL,NULL,NULL,pt_IXML_Document,&pt_IXML_Document);
    ASSERT_TRUE(ret == UPNP_E_FINISH);

    ret = UpnpSendActionEx(t_ClientHandle, 0, NULL,NULL,NULL,pt_IXML_Document,pt_IXML_Document,&pt_IXML_Document);
    ASSERT_TRUE(ret == UPNP_E_FINISH);

    ret = UpnpSendActionAsync(t_ClientHandle, 0, NULL,NULL,NULL,pt_IXML_Document,t_FunPtr,NULL);
    ASSERT_TRUE(ret == UPNP_E_FINISH);

    ret = UpnpSendActionExAsync(t_ClientHandle, 0, NULL,NULL,NULL,pt_IXML_Document,pt_IXML_Document,t_FunPtr,NULL);
    ASSERT_TRUE(ret == UPNP_E_FINISH);
#endif

#if UPNP_HAVE_DEVICE
    ret = UpnpAcceptSubscription(t_DeviceHandle,NULL,NULL,NULL,NULL,0,t_SID);
    ASSERT_TRUE(ret == UPNP_E_FINISH);

    ret = UpnpAcceptSubscriptionExt(t_DeviceHandle,NULL,NULL,pt_IXML_Document,t_SID);
    ASSERT_TRUE(ret == UPNP_E_FINISH);

    ret = UpnpNotify(t_DeviceHandle,NULL,NULL,NULL,NULL,0);
    ASSERT_TRUE(ret == UPNP_E_FINISH);

    ret = UpnpNotifyExt(t_DeviceHandle,NULL,NULL,pt_IXML_Document);
    ASSERT_TRUE(ret == UPNP_E_FINISH);
#endif

#if UPNP_HAVE_CLIENT
    ret = UpnpRenewSubscription(t_ClientHandle,NULL,t_SID);
    ASSERT_TRUE(ret == UPNP_E_FINISH);

    ret = UpnpRenewSubscriptionAsync(t_ClientHandle,0,t_SID,t_FunPtr,NULL);
    ASSERT_TRUE(ret == UPNP_E_FINISH);
#endif

#if UPNP_HAVE_DEVICE
    ret = UpnpSetMaxSubscriptions(t_DeviceHandle,0);
    ASSERT_TRUE(ret == UPNP_E_FINISH);

    ret = UpnpSetMaxSubscriptionTimeOut(t_DeviceHandle,0);
    ASSERT_TRUE(ret == UPNP_E_FINISH);
#endif

#if UPNP_HAVE_CLIENT
    ret = UpnpSubscribeAsync(t_ClientHandle, NULL,0,t_FunPtr,NULL);
    ASSERT_TRUE(ret == UPNP_E_FINISH);

    ret = UpnpSubscribe(t_ClientHandle,NULL,NULL,t_SID);
    ASSERT_TRUE(ret == UPNP_E_FINISH);

    ret = UpnpUnSubscribe(t_ClientHandle,t_SID);
    ASSERT_TRUE(ret == UPNP_E_FINISH);

    ret = UpnpUnSubscribeAsync(t_ClientHandle,t_SID,t_FunPtr,NULL);
    ASSERT_TRUE(ret == UPNP_E_FINISH);
#endif
    ret = UpnpSetWebServerRootDir(NULL);
    ASSERT_TRUE(ret == UPNP_E_FINISH);

    ret = UpnpEnableWebserver(10);
    ASSERT_TRUE(ret == UPNP_E_FINISH);

    ret = UpnpIsWebserverEnabled();
    ASSERT_TRUE(ret == 0);

    ret = UpnpAddVirtualDir(NULL);
    ASSERT_TRUE(ret == UPNP_E_FINISH);

    ret = UpnpRemoveVirtualDir(NULL);
    ASSERT_TRUE(ret == UPNP_E_FINISH);

    /*void return type for this function */
    UpnpRemoveAllVirtualDirs();

#ifdef DEBUG
    ret = UpnpFinish();
    ASSERT_TRUE(ret == UPNP_E_FINISH);
    ret = UpnpTerminateStack();
    ASSERT_TRUE(ret == UPNP_E_SUCCESS );
#endif

#ifdef UPNP_ENABLE_IPV6
    ret = UpnpInit2(NULL,0U);
    ASSERT_TRUE(ret == UPNP_E_FINISH);
#endif

#endif /* DEBUG */

    /*********************************************************************************/
    /******************** dummy calls after initialisation ***************************/
    /*********************************************************************************/

    ret = UpnpInitializeStack();
    ASSERT_TRUE(ret == UPNP_E_SUCCESS );

    ret = UpnpInitEx(NULL,49999,50000);
    ASSERT_TRUE(ret == UPNP_E_SUCCESS);

    ret = CheckServerDescription(NULL,0);
    ASSERT_TRUE(ret == 1);

    ret = CheckServerDescription("Server",2);
    ASSERT_TRUE(ret == 1);

    devices = GetDeviceFilterStrings(&nbdevices);
    ASSERT_TRUE(nbdevices == 0);

    devices = GetDomain_IdStrings(&nbdevices);
    ASSERT_TRUE(nbdevices == 0);
    ASSERT_TRUE(devices == NULL);

    ret = UPnPSetClientProperty(UPNP_ClientPropertyType_Domain_Id, 1, client_filter);
    ASSERT_TRUE(ret == UPNP_E_SUCCESS);    

    devices = GetDomain_IdStrings(&nbdevices);
    ASSERT_TRUE(nbdevices == 1);
    ASSERT_TRUE(devices != NULL);
    osport_free(devices[0]);
    osport_free(devices);

    ret = UPnPSetClientProperty(UPNP_ClientPropertyType_Domain_Id, 0, NULL);
    ASSERT_TRUE(ret == UPNP_E_SUCCESS);


    ret = UPnPSetClientProperty(UPNP_ClientPropertyType_Domain_Id, 2, client_filter);
    ASSERT_TRUE(ret == UPNP_E_SUCCESS);    

    devices = GetDomain_IdStrings(&nbdevices);
    ASSERT_TRUE(nbdevices == 2);
    ASSERT_TRUE(devices != NULL);
    ASSERT_TRUE(strcmp(devices[0], (char *)client_filter[0]) == 0);
    ASSERT_TRUE(strcmp(devices[1], (char *)client_filter[1]) == 0);

    UPNP_TESTS_LOG_INFO(("devices[0] = [%s]\n devices[1] = [%s]\n",devices[0], devices[1]));
    osport_free(devices[0]);
    osport_free(devices[1]);
    osport_free(devices);

    ret = UPnPSetClientProperty(UPNP_ClientPropertyType_Domain_Id, 0, NULL);
    ASSERT_TRUE(ret == UPNP_E_SUCCESS);

    ret = UPnPSetDeviceProperty(UPNP_DevicePropertyType_None, 0, NULL);
    ASSERT_TRUE(ret == UPNP_E_INVALID_PARAM);

    ret = UPnPSetDeviceProperty(UPNP_DevicePropertyType_None, sizeof(client_filter) / sizeof(char*), client_filter);
    ASSERT_TRUE(ret == UPNP_E_INVALID_PARAM);

    ret = UPnPSetDeviceProperty(UPNP_DevicePropertyType_Lastvalue, 0, NULL);
    ASSERT_TRUE(ret == UPNP_E_INVALID_PARAM);

    ret = UPnPSetDeviceProperty(UPNP_DevicePropertyType_Lastvalue, 0, client_filter);
    ASSERT_TRUE(ret == UPNP_E_INVALID_PARAM);

    ret = UPnPSetDeviceProperty(UPNP_DevicePropertyType_Lastvalue, 3, NULL);
    ASSERT_TRUE(ret == UPNP_E_INVALID_PARAM);

    ret = UPnPSetDeviceProperty(UPNP_DevicePropertyType_Lastvalue, sizeof(client_filter) / sizeof(char*), client_filter);
    ASSERT_TRUE(ret == UPNP_E_INVALID_PARAM);

    ret = UPnPSetDeviceProperty(UPNP_DevicePropertyType_Server_header, -1, NULL);
    ASSERT_TRUE(ret == UPNP_E_INVALID_PARAM);

    ret = UPnPSetDeviceProperty(UPNP_DevicePropertyType_Client_filter, -1, NULL);
    ASSERT_TRUE(ret == UPNP_E_INVALID_PARAM);

    ret = UPnPSetClientProperty(UPNP_ClientPropertyType_None, 0, NULL);
    ASSERT_TRUE(ret == UPNP_E_INVALID_PARAM);

    ret = UPnPSetClientProperty(UPNP_ClientPropertyType_Device_filter, -1, NULL);
    ASSERT_TRUE(ret == UPNP_E_INVALID_PARAM);

    ret = UPnPSetClientProperty(UPNP_ClientPropertyType_Device_filter, 0, client_filter);
    ASSERT_TRUE(ret == UPNP_E_INVALID_PARAM);

    ret = UPnPSetClientProperty(UPNP_ClientPropertyType_Device_filter, 3, NULL);
    ASSERT_TRUE(ret == UPNP_E_INVALID_PARAM);

    /* set the user agent before doing anything */
    u_agent[0] = upnp_tests_strdup("Linux/2.6.18.8 UPnP/1.0 DLNADOC/1.50");

    ret = UPnPSetClientProperty(UPNP_ClientPropertyType_User_agent, 1, u_agent);
    ASSERT_TRUE(ret == UPNP_E_SUCCESS);

    l_ret = UPNP_GetVersionString(NULL);
    ASSERT_TRUE(l_ret == UPNP_VERSION_STATUS_OK);

    l_ret = UPNP_GetVersionString(upnp_version);
    ASSERT_TRUE(l_ret == UPNP_VERSION_STATUS_OK);

    UPNP_TESTS_LOG_INFO(("tests: retrieved VersionString = -%s-\n",upnp_version));

#if 0
    l_ret = GetClientHandleInfo(&t_Client_out,&handle_info);
    ASSERT_TRUE(l_ret == HND_INVALID);

    ret = PrintHandleInfo(-1);
    ASSERT_TRUE(ret == UPNP_E_INVALID_HANDLE);
#endif

    ret = UpnpVirtualDir_set_GetInfoCallback(NULL);
    ASSERT_TRUE(ret == UPNP_E_INVALID_PARAM);

    ret = UpnpVirtualDir_set_OpenCallback(NULL);
    ASSERT_TRUE(ret == UPNP_E_INVALID_PARAM);

    ret = UpnpVirtualDir_set_ReadCallback(NULL);
    ASSERT_TRUE(ret == UPNP_E_INVALID_PARAM);

    ret = UpnpVirtualDir_set_WriteCallback(NULL);
    ASSERT_TRUE(ret == UPNP_E_INVALID_PARAM);

    ret = UpnpVirtualDir_set_SeekCallback(NULL);
    ASSERT_TRUE(ret == UPNP_E_INVALID_PARAM);

    ret = UpnpVirtualDir_set_CloseCallback(NULL);
    ASSERT_TRUE(ret == UPNP_E_INVALID_PARAM);

    ret = UpnpSetMaxContentLength(16000U);
    ASSERT_TRUE(ret == UPNP_E_SUCCESS);

    retour = UpnpGetServerPort();
    ASSERT_TRUE(retour != 0U);

    retChar = UpnpGetServerIpAddress();
    ASSERT_TRUE(retChar != NULL);

#if UPNP_HAVE_DEVICE
    ret = UpnpRegisterRootDevice(NULL, t_FunPtr, NULL, pt_DeviceHandle);
    ASSERT_TRUE(ret == UPNP_E_INVALID_PARAM);

    ret = UpnpRegisterRootDevice2(t_DescType, NULL, 0U, 0, t_FunPtr, NULL, pt_DeviceHandle);
    ASSERT_TRUE(ret == UPNP_E_INVALID_PARAM);

    ret = UpnpRegisterRootDevice3(NULL, NULL, 0U, pt_DeviceHandle, 0);
    ASSERT_TRUE(ret == UPNP_E_INVALID_PARAM);
#endif

#if UPNP_HAVE_CLIENT
    ret = UpnpRegisterClient(t_FunPtr, NULL, &t_ClientHandle);
    ASSERT_TRUE(ret == UPNP_E_INVALID_PARAM);
#endif

#if UPNP_HAVE_CLIENT
    ret = UpnpUnRegisterClient(t_ClientHandle);
    ASSERT_TRUE(ret == UPNP_E_INVALID_HANDLE);
#endif

#if UPNP_HAVE_DEVICE
    ret = UpnpUnRegisterRootDevice(t_DeviceHandle);
    ASSERT_TRUE(ret == UPNP_E_INVALID_HANDLE);
#endif

    ret = UpnpSetMaxContentLength(16000U);
    ASSERT_TRUE(ret == UPNP_E_SUCCESS);

#if UPNP_HAVE_CLIENT
    ret = UpnpSearchAsync(t_ClientHandle, 0, NULL, NULL);
    ASSERT_TRUE(ret == UPNP_E_INVALID_HANDLE);
#endif

#if UPNP_HAVE_DEVICE
    ret = UpnpSendAdvertisement(t_DeviceHandle, 0);
    ASSERT_TRUE(ret == UPNP_E_INVALID_HANDLE);
#endif

#if UPNP_HAVE_CLIENT
    ret = UpnpGetServiceVarStatus(t_ClientHandle, NULL, NULL, pt_DOMString);
    ASSERT_TRUE(ret == UPNP_E_INVALID_HANDLE);

    ret = UpnpGetServiceVarStatusAsync(t_ClientHandle, NULL, NULL, t_FunPtr, NULL);
    ASSERT_TRUE(ret == UPNP_E_INVALID_HANDLE);

    ret = UpnpSendAction(t_ClientHandle, 0, NULL, NULL, NULL, pt_IXML_Document, &pt_IXML_Document);
    ASSERT_TRUE(ret == UPNP_E_INVALID_HANDLE);

    ret = UpnpSendActionEx(t_ClientHandle, 0, NULL, NULL, NULL, pt_IXML_Document, pt_IXML_Document, &pt_IXML_Document);
    ASSERT_TRUE(ret == UPNP_E_INVALID_HANDLE);

    ret = UpnpSendActionAsync(t_ClientHandle, 0, NULL, NULL, NULL, pt_IXML_Document, t_FunPtr, NULL);
    ASSERT_TRUE(ret == UPNP_E_INVALID_HANDLE);

    ret = UpnpSendActionExAsync(t_ClientHandle, 0, NULL, NULL, NULL, pt_IXML_Document, pt_IXML_Document, t_FunPtr, NULL);
    ASSERT_TRUE(ret == UPNP_E_INVALID_HANDLE);
#endif

#if UPNP_HAVE_DEVICE
    ret = UpnpAcceptSubscription(t_DeviceHandle, NULL, NULL, NULL, NULL, 0, t_SID);
    ASSERT_TRUE(ret == UPNP_E_INVALID_HANDLE);

    ret = UpnpAcceptSubscriptionExt(t_DeviceHandle, NULL, NULL, pt_IXML_Document, t_SID);
    ASSERT_TRUE(ret == UPNP_E_INVALID_HANDLE);

    ret = UpnpNotify(t_DeviceHandle, NULL, NULL, NULL, NULL, 0);
    ASSERT_TRUE(ret == UPNP_E_INVALID_HANDLE);

    ret = UpnpNotifyExt(t_DeviceHandle, NULL, NULL, pt_IXML_Document);
    ASSERT_TRUE(ret == UPNP_E_INVALID_HANDLE);
#endif

#if UPNP_HAVE_CLIENT
    ret = UpnpRenewSubscription(t_ClientHandle, NULL, NULL);
    ASSERT_TRUE(ret == UPNP_E_INVALID_PARAM);

    ret = UpnpRenewSubscriptionAsync(t_ClientHandle, 0, t_SID, t_FunPtr, NULL);
    ASSERT_TRUE(ret == UPNP_E_INVALID_HANDLE);
#endif

#if UPNP_HAVE_DEVICE
    ret = UpnpSetMaxSubscriptions(t_DeviceHandle, 0);
    ASSERT_TRUE(ret == UPNP_E_INVALID_HANDLE);

    ret = UpnpSetMaxSubscriptionTimeOut(t_DeviceHandle, 0);
    ASSERT_TRUE(ret == UPNP_E_INVALID_HANDLE);
#endif

#if UPNP_HAVE_CLIENT
    ret = UpnpSubscribeAsync(t_ClientHandle, NULL, 0, t_FunPtr, NULL);
    ASSERT_TRUE(ret == UPNP_E_INVALID_HANDLE);

    ret = UpnpSubscribe(t_ClientHandle, NULL, NULL, t_SID);
    ASSERT_TRUE(ret == UPNP_E_INVALID_PARAM);

    ret = UpnpUnSubscribe(t_ClientHandle, NULL);
    ASSERT_TRUE(ret == UPNP_E_INVALID_PARAM);

    ret = UpnpUnSubscribeAsync(t_ClientHandle, NULL, t_FunPtr, NULL);
    ASSERT_TRUE(ret == UPNP_E_INVALID_PARAM);
#endif

    ret = UpnpDownloadUrlItem(NULL, NULL, NULL);
    ASSERT_TRUE(ret == UPNP_E_INVALID_PARAM);
#if 0
    ret = UpnpOpenHttpGet(NULL, NULL, NULL, NULL, NULL, 0);
    ASSERT_TRUE(ret == UPNP_E_INVALID_PARAM);

    ret = UpnpOpenHttpGetProxy(NULL, NULL, NULL, NULL, NULL, NULL, 0);
    ASSERT_TRUE(ret == UPNP_E_INVALID_PARAM);

    ret = UpnpOpenHttpGetEx(NULL, NULL, NULL, NULL, NULL, 0, 0, 0);
    ASSERT_TRUE(ret == UPNP_E_INVALID_PARAM);

    ret = UpnpReadHttpGet(NULL, NULL, NULL, 0);
    ASSERT_TRUE(ret == UPNP_E_INVALID_PARAM);

    ret = UpnpHttpGetProgress(NULL, NULL, NULL);
    ASSERT_TRUE(ret == UPNP_E_INVALID_PARAM);

    ret = UpnpDownloadUrlItem(NULL, NULL, NULL);
    ASSERT_TRUE(ret == UPNP_E_INVALID_PARAM);

    ret = UpnpCancelHttpGet(NULL);
    ASSERT_TRUE(ret == UPNP_E_INVALID_PARAM);

    ret = UpnpCloseHttpGet(NULL);
    ASSERT_TRUE(ret == UPNP_E_INVALID_PARAM);

    ret = UpnpOpenHttpPost(NULL, NULL, NULL, 0, 0);
    ASSERT_TRUE(ret == UPNP_E_INVALID_PARAM);

    ret = UpnpWriteHttpPost(NULL, NULL, NULL, 0);
    ASSERT_TRUE(ret == UPNP_E_INVALID_PARAM);

    ret = UpnpCloseHttpPost(NULL, NULL, 0);
    ASSERT_TRUE(ret == UPNP_E_INVALID_PARAM);
#endif

    ret = UpnpDownloadXmlDoc(NULL, &pt_IXML_Document);
    ASSERT_TRUE(ret == UPNP_E_INVALID_PARAM);

    ret = UpnpSetWebServerRootDir(NULL);
    ASSERT_TRUE(ret == UPNP_E_INVALID_PARAM);

    ret = UpnpSetWebServerRootDir("");
    ASSERT_TRUE(ret == UPNP_E_INVALID_PARAM);

    ret = UpnpEnableWebserver(10);
    ASSERT_TRUE(ret == UPNP_E_INVALID_PARAM);

    ret = UpnpIsWebserverEnabled();
    ASSERT_TRUE(ret == 1);

    ret = UpnpAddVirtualDir(NULL);
    ASSERT_TRUE(ret == UPNP_E_INVALID_PARAM);

    ret = UpnpAddVirtualDir("");
    ASSERT_TRUE(ret == UPNP_E_INVALID_PARAM);

    ret = UpnpAddVirtualDir("REP");
    ASSERT_TRUE(ret == UPNP_E_SUCCESS);

    ret = UpnpRemoveVirtualDir("/REP");
    ASSERT_TRUE(ret == UPNP_E_SUCCESS);

    ret = UpnpAddVirtualDir("DIR");
    ASSERT_TRUE(ret == UPNP_E_SUCCESS);

    ret = UpnpAddVirtualDir("/DDIR");
    ASSERT_TRUE(ret == UPNP_E_SUCCESS);

    ret = UpnpAddVirtualDir("DDIR");
    ASSERT_TRUE(ret == UPNP_E_SUCCESS);

    ret = UpnpAddVirtualDir("DIRECTORY/");
    ASSERT_TRUE(ret == UPNP_E_SUCCESS);

    ret = UpnpRemoveVirtualDir(NULL);
    ASSERT_TRUE(ret == UPNP_E_INVALID_PARAM);

    ret = UpnpRemoveVirtualDir("DIR");
    ASSERT_TRUE(ret == UPNP_E_INVALID_PARAM);

    /* void return type for this function */
    UpnpRemoveAllVirtualDirs();

    ret = UpnpRemoveVirtualDir("DIRECTORY");
    ASSERT_TRUE(ret == UPNP_E_INVALID_PARAM);

    /******************************/
    /********* UPnP tools *********/
    /******************************/

    ret = UpnpResolveURL2(NULL, NULL, NULL);
    ASSERT_TRUE(ret == UPNP_E_SUCCESS);

    ret = UpnpResolveURL2("/NDS/config",NULL,pt_char3);
    ASSERT_TRUE(ret == UPNP_E_SUCCESS);

    ret = UpnpResolveURL2(NULL,"~",&pt_char3);
    ASSERT_TRUE(ret == UPNP_E_SUCCESS);

    ret = UpnpResolveURL(pt_char, pt_char2, pt_char3);
    ASSERT_TRUE(ret == UPNP_E_INVALID_PARAM);

    ret = UpnpResolveURL("/NDS/config","/url",pt_char3);
    ASSERT_TRUE(ret == UPNP_E_INVALID_URL);

    pt_Document = UpnpMakeAction(pt_char, pt_char2, 0, pt_char3);
    ASSERT_TRUE(pt_Document == NULL);

    pt_Document = UpnpMakeAction( "PowerOn", "urn:schemas-upnp-org:service:servicecontrol:1", 1, NULL );
    ASSERT_TRUE(pt_Document != NULL);

    ret = UpnpAddToAction(&pt_Document, pt_char, pt_char2, pt_char3, pt_char4);
    ASSERT_TRUE(ret == UPNP_E_INVALID_PARAM);

    pt_Document = UpnpMakeActionResponse(pt_char, pt_char2, 0, pt_char3);
    ASSERT_TRUE(pt_Document == NULL);

    pt_Document = UpnpMakeActionResponse("PowerOn", "urn:schemas-upnp-org:service:servicecontrol:1", 1, NULL );
    ASSERT_TRUE(pt_Document != NULL);

    ret = UpnpAddToActionResponse(&pt_Document, pt_char, pt_char2, pt_char3, pt_char4);
    ASSERT_TRUE(ret == UPNP_E_INVALID_PARAM);

    pt_Document = UpnpCreatePropertySet(0, pt_char);
    ASSERT_TRUE(pt_Document != NULL);

    ret = UpnpAddToPropertySet(NULL, pt_char, pt_char2);
    ASSERT_TRUE(ret == UPNP_E_INVALID_PARAM);

    pt_Document = UpnpCreatePropertySet(0, pt_char);
    ASSERT_TRUE(pt_Document != NULL);

    pt_char5 = UpnpGetErrorMessage(0);
    ret = strncmp(pt_char5, "UPNP_E_SUCCESS", (size_t) 14);
    ASSERT_TRUE(ret == 0);

    pt_char5 = UpnpGetErrorMessage(155);
    ret = strncmp(pt_char5, "Unknown error code", (size_t) 18);
    ASSERT_TRUE(ret == 0);

    /* dummy calls to set various actions Callback !*/

    ret = UpnpVirtualDir_set_GetInfoCallback((VDCallback_GetInfo)0xDEADBEEF);
    ASSERT_TRUE(ret == UPNP_E_SUCCESS);

    ret = UpnpVirtualDir_set_OpenCallback((VDCallback_Open)0xDEADBEEF);
    ASSERT_TRUE(ret == UPNP_E_SUCCESS);

    ret = UpnpVirtualDir_set_ReadCallback((VDCallback_Read)0xDEADBEEF);
    ASSERT_TRUE(ret == UPNP_E_SUCCESS);

    ret = UpnpVirtualDir_set_WriteCallback((VDCallback_Write)0xDEADBEEF);
    ASSERT_TRUE(ret == UPNP_E_SUCCESS);

    ret = UpnpVirtualDir_set_SeekCallback((VDCallback_Seek)0xDEADBEEF);
    ASSERT_TRUE(ret == UPNP_E_SUCCESS);

    ret = UpnpVirtualDir_set_CloseCallback((VDCallback_Close)0xDEADBEEF);
    ASSERT_TRUE(ret == UPNP_E_SUCCESS);

    ret = UpnpFinish();
    ASSERT_TRUE(ret == UPNP_E_SUCCESS);
    ret = UpnpTerminateStack();
    ASSERT_TRUE(ret == UPNP_E_SUCCESS );

    UPNP_TESTS_LOG_INFO(("\n***************************************************\n"));
    UPNP_TESTS_LOG_INFO(("************** <= dummy tests ********************\n"));
    UPNP_TESTS_LOG_INFO(("***************************************************\n\n"));

    UPNP_TESTS_LOG_FN_EXIT(0);
    printf("exiting test_upnp_API\n");
    CU_PASS("*** 1.0 upnp API test coverage SUCCESS ***");

    return;
}

static uint32_t DeviceUselessCallbackEventHandler(Upnp_EventType EventType,
                                                  const void *Event,
                                                  const void *Cookie)
{
    UPNP_TESTS_LOG_FN_ENTRY("DeviceUselessCallbackEventHandler");
    UPNP_TESTS_LOG_FN_EXIT(0);
    return 0U;
}

static uint32_t ClientUselessCallbackEventHandler(Upnp_EventType EventType,
                                                  const void *Event,
                                                  const void *Cookie)
{
    UPNP_TESTS_LOG_FN_ENTRY("ClientUselessCallbackEventHandler");
    UPNP_TESTS_LOG_FN_EXIT(0);
    return 0U;
}

void test_upnp_Bad_Parameter(void)
{
    UpnpDevice_Handle l_dev_hnd;
    UpnpDevice_Handle l_bad_dev_hnd = BAD_HANDLE;
    UpnpClient_Handle l_cli_hnd;
    UpnpClient_Handle l_bad_cli_hnd = BAD_HANDLE;
    int ret = 0;
    char l_inexistent_desc_file[] = "inexistent_desc_file";
    char l_invalid_xml_filename[] = "/NDS/config/diag.cfg";
    char l_correct_xml_filename[] = "/NDS/config/devicedesc.xml";
    char l_url[] = "", l_inexistent_url[] = "999.999.999.999/nothing";
    char l_invalid_desc_buf[] = "je suis invalide, et fier";
    char correctServID[] = "urn:upnp-org:serviceId:servicecontrol1";
    char validAction[] = "action0";
#if 0
    char invalidServID[] = "uqsdfqrnu";
    void ** ConnectionHandle = NULL;
    int contentlength, httpStatus;
#endif
    char correctURL[] = "10.42.42.66/something";
    char desc_doc_url[200]="", desc_doc_no_xml[]="";
    char desc_doc_name[]="devicedesc.xml", desc_doc_name_no_xml[]="diag.cfg";
#if 0
    const char proxyURL[] = "proxyURL";
#endif
    const char correctDeviceID[] = "DeviceID";
    const char * varNames[] = { "var1", "var2", "var3" };
    const char * newValues[] = { "value1", "value2", "value3" };
    char correctSubsID[44] = "abd98a26-8d11-4ea5-a934-fde4a0b22de3";
    int TimeOut = 4200;
    int badTimeOut = -42;
    int MaxSubscriptions = 10;
#if 0
    size_t BufferSize = 32;
    char HTTPReadBuffer[32];
    char HTTPWriteBuffer[32] = "this is the data to be posted";
    char * ContentType;
#endif
    char *u_agent[1] = {NULL};
    char * ip_address;
    unsigned short l_port;

    /* ADE create device & load files */
    /* SYSTEMUTIL_XML_Document_t pt_ActionDoc = NULL;*/
    SYSTEMUTIL_XML_Document_t pt_IXML_Action_Document = NULL;
    SYSTEMUTIL_XML_Document_t pt_IXML_Header_Document = NULL;
    SYSTEMUTIL_XML_Document_t *pt_DOMString = NULL;
    SYSTEMUTIL_XML_Document_t pt_IXML_PropSet = NULL;
    SYSTEMUTIL_XML_Document_t pt_IXML_SoapHeader = NULL;
    SYSTEMUTIL_XML_Document_t xmlDoc;
#if 0
    SYSTEMUTIL_XML_Document_t testPropSet = NULL;
       DOMString act_req_domstr = "<?xml version=\"1.0\"?><u:PictureEnabled xmlns:u=\"urn:schemas-upnp-org:service:servicepicture:1\"></u:PictureEnabled>";
    DOMString propset;
#endif
    SYSTEMUTIL_XML_Document_t pt_Document;
    SYSTEMUTIL_XML_Document_t pt_PropSetDocument = SYSTEMUTIL_XML_DOC_ILLEGAL_VALUE;
    DOMString propset0 = (uint8_t *)("<?xml version=\"1.0\" ?> \
            <Schema name=\"urn:schemas-upnp-org:event-1-0\" xmlns=\"urn:schemas-microsoft-com:xml-data\" xmlns:dt=\"urn:schemas-microsoft-com:datatypes\"> \
            <ElementType name=\"propertyset\" content=\"eltOnly\">\
            <element type=\"property\" minOccurs=\"1\" maxOccurs=\"*\" />\
            </ElementType>\
            <ElementType name=\"property\" content=\"eltOnly\" />\
            </Schema>");
    DOMString soapHeader = "<soap:Header></soap:Header>";
    int rc = 0;

    UPNP_TESTS_LOG_FN_ENTRY("upnp Error Code tests");
    printf("entering test_upnp_Bad_Parameter\n");

    (void)rc;

    rc = SYSTEMUTIL_XML_ParseBuffer( (const uint8_t *)propset0, &pt_PropSetDocument, g_UPNP_test_context );
    rc = SYSTEMUTIL_XML_ParseBuffer(soapHeader, &pt_IXML_SoapHeader, g_UPNP_test_context);

    ret = UpnpInitializeStack();
    ASSERT_TRUE(ret == UPNP_E_SUCCESS );

    ret = UpnpInit(NULL);
    ASSERT_TRUE(ret == UPNP_E_SUCCESS);

    pt_Document = UpnpCreatePropertySet(0, "Variable", "Value", NULL);
    ASSERT_TRUE(pt_Document != NULL);

    ret = UpnpAddToPropertySet(&pt_Document,"Var","Val");
    ASSERT_TRUE(ret == UPNP_E_SUCCESS);

    /* set the user agent before doing anything */
    u_agent[0] = upnp_tests_strdup("Linux/2.6.18.8 UPnP/1.0 DLNADOC/1.50");
    ret = UPnPSetClientProperty(UPNP_ClientPropertyType_User_agent, 1, u_agent);
    ASSERT_TRUE(ret == UPNP_E_SUCCESS);

    UPNP_TESTS_LOG_INFO(("\n\n***************************************************\n"));
    UPNP_TESTS_LOG_INFO(("*********** => tests error code *****************\n"));
    UPNP_TESTS_LOG_INFO(("***************************************************\n"));

    /* ADE: axe d'amélioration des tests */
    /* Get the available memory size */
#if 0
    memsize = MEMMAN_API_GetMemorySizeP(g_UPNP_test_context, MEMMAN_API_MemInfoPoolFreeSize);
    UPNP_TESTS_LOG_INFO((" - memsize = %u\n",memsize));
#endif

    ret = UpnpInitEx(NULL, 0,49999);
    ASSERT_TRUE(ret == UPNP_E_INTERNAL_ERROR);

    ret = UpnpInitEx(NULL,49999, 0);
    ASSERT_TRUE(ret == UPNP_E_INTERNAL_ERROR);

    ret = UpnpInitEx(NULL, 0, 0);
    ASSERT_TRUE(ret == UPNP_E_INTERNAL_ERROR);

    ret = UpnpInitEx(NULL, 49999, 49999);
    ASSERT_TRUE(ret == UPNP_E_INTERNAL_ERROR);

    ret = UpnpInitEx(NULL, 49999, 50000);
    ASSERT_TRUE(ret == UPNP_E_INIT);

    /* ****************   UpnpRegisterRootDevice2 *************** */

    (void) UpnpSetWebServerRootDir("/NDS/config/");

    /* with a buffer */
    ret = UpnpRegisterRootDevice2(UPNPREG_BUF_DESC, l_invalid_desc_buf, 0U, 1,(Upnp_FunPtr) &DeviceUselessCallbackEventHandler, NULL, &l_dev_hnd);
    ASSERT_TRUE(ret == UPNP_E_INVALID_DESC);

    /* with a URL */
    ret = UpnpRegisterRootDevice2(UPNPREG_URL_DESC, l_url, 0U, 0,(Upnp_FunPtr) &DeviceUselessCallbackEventHandler, NULL, &l_dev_hnd);
    ASSERT_TRUE(ret == UPNP_E_INVALID_URL);

    /* with a filename*/
    ret = UpnpRegisterRootDevice2(UPNPREG_FILENAME_DESC, NULL, 0U, 1,(Upnp_FunPtr) &DeviceUselessCallbackEventHandler, NULL, &l_dev_hnd);
    ASSERT_TRUE(ret == UPNP_E_INVALID_PARAM);

    ret = UpnpRegisterRootDevice2(UPNPREG_FILENAME_DESC, l_inexistent_desc_file, 0U, 1, (Upnp_FunPtr) &DeviceUselessCallbackEventHandler, NULL, &l_dev_hnd);
    ASSERT_TRUE(ret == UPNP_E_FILE_NOT_FOUND);

    /* point on a non xml file */
    ret = UpnpRegisterRootDevice2(UPNPREG_FILENAME_DESC, l_invalid_xml_filename, 0U, 1, (Upnp_FunPtr) &DeviceUselessCallbackEventHandler, NULL, &l_dev_hnd);
    ASSERT_TRUE(ret == UPNP_E_INVALID_DESC);

    ret = UpnpRegisterRootDevice3(l_invalid_xml_filename, (Upnp_FunPtr) &DeviceUselessCallbackEventHandler, NULL, &l_dev_hnd, AF_INET);
    ASSERT_TRUE(ret == UPNP_E_INVALID_URL);

    /* register a proper xml file */

    /* ****************   UpnpRegisterRootDevice *************** */
    ip_address = UpnpGetServerIpAddress();
    ASSERT_TRUE(ip_address != NULL);

    l_port = UpnpGetServerPort();
    ASSERT_TRUE(l_port != 0U);

    /* with fake a URL */
    ret = UpnpRegisterRootDevice(l_inexistent_url, (Upnp_FunPtr) &DeviceUselessCallbackEventHandler , NULL, &l_dev_hnd);
    ASSERT_TRUE(ret == UPNP_E_INVALID_URL);

    /* with a valid URL but not an XML file */
    (void)snprintf( desc_doc_no_xml, 200U, "http://%s:%hu/%s", ip_address, l_port, desc_doc_name_no_xml );
    UPNP_TESTS_LOG_INFO(("url = %s",desc_doc_no_xml));

    /* ade: a voir */
#if 0
    ret = UpnpRegisterRootDevice(desc_doc_no_xml, (Upnp_FunPtr) &DeviceUselessCallbackEventHandler , NULL, &l_dev_hnd);
    ASSERT_TRUE(ret == UPNP_E_BAD_HTTPMSG);
#endif

    /* with a valid URL*/
    (void)snprintf( desc_doc_url, 200U, "http://%s:%hu/%s", ip_address, l_port, desc_doc_name );
    UPNP_TESTS_LOG_INFO(("url = %s",desc_doc_url));

    /* ****************   UpnpRegisterClient *************** */
    ret = UpnpRegisterClient((Upnp_FunPtr) &ClientUselessCallbackEventHandler, NULL, NULL);
    ASSERT_TRUE(ret == UPNP_E_INVALID_PARAM);

    ret = UpnpRegisterClient(NULL, NULL, &l_cli_hnd);
    ASSERT_TRUE(ret == UPNP_E_INVALID_PARAM);

    /*Register Client and device for further testing*/
    ret = UpnpRegisterClient((Upnp_FunPtr) &ClientUselessCallbackEventHandler, NULL, &l_cli_hnd);
    ASSERT_TRUE(ret == UPNP_E_SUCCESS);

    ret = UpnpRegisterRootDevice2(UPNPREG_FILENAME_DESC, l_correct_xml_filename, 0U, 1, (Upnp_FunPtr) &DeviceUselessCallbackEventHandler, NULL, &l_dev_hnd);
    ASSERT_TRUE(ret == UPNP_E_SUCCESS);

    /******************************************************************************
     ******************************************************************************
     *                                                                            *
     *                        D I S C O V E R Y                                   *
     *                                                                            *
     ******************************************************************************
     ******************************************************************************/

    /***************** UpnpSearchAsync ****************/

    ret = UpnpSearchAsync(l_cli_hnd, 0, NULL, NULL);
    ASSERT_TRUE(ret == UPNP_E_INVALID_PARAM);
    ret = UpnpSearchAsync(l_bad_cli_hnd, 0, correctServID, NULL);
    ASSERT_TRUE(ret == UPNP_E_INVALID_HANDLE);
    ret = UpnpSearchAsync(l_dev_hnd, 0, correctServID, NULL);
    ASSERT_TRUE(ret == UPNP_E_INVALID_HANDLE);

    /***************** UpnpSendAdvertisement ****************/

    ret = UpnpSendAdvertisement(l_bad_dev_hnd, 10);
    ASSERT_TRUE(ret == UPNP_E_INVALID_HANDLE);
    ret = UpnpSendAdvertisement(l_cli_hnd, 10);
    ASSERT_TRUE(ret == UPNP_E_INVALID_HANDLE);

    /******************************************************************************
     ******************************************************************************
     *                                                                            *
     *                            C O N T R O L                                   *
     *                                                                            *
     ******************************************************************************
     ******************************************************************************/

    /* **************** UpnpSendAction *************** */

    ret = UpnpSendAction(l_bad_cli_hnd, 30, NULL, NULL, NULL, NULL, pt_DOMString);
    ASSERT_TRUE(ret == UPNP_E_INVALID_HANDLE);

    ret = UpnpSendAction(l_bad_cli_hnd, 30, correctServID, validAction, NULL, pt_IXML_Action_Document, pt_DOMString);
    ASSERT_TRUE(ret == UPNP_E_INVALID_HANDLE);

    ret = UpnpSendAction(l_dev_hnd, 30, correctServID, validAction, NULL, pt_IXML_Action_Document, pt_DOMString);
    ASSERT_TRUE(ret == UPNP_E_INVALID_HANDLE);

    ret = UpnpSendAction(l_cli_hnd, 30, correctServID, NULL, NULL, pt_IXML_Action_Document, pt_DOMString);
    ASSERT_TRUE(ret == UPNP_E_INVALID_PARAM);

    ret = UpnpSendAction(l_cli_hnd, 30, NULL, validAction, NULL, pt_IXML_Action_Document, pt_DOMString);
    ASSERT_TRUE(ret == UPNP_E_INVALID_PARAM);

    ret = UpnpSendAction(l_cli_hnd, -1, correctServID, validAction, NULL, pt_IXML_Action_Document, pt_DOMString);
    ASSERT_TRUE(ret == UPNP_E_INVALID_PARAM);

    ret = UpnpSendAction(l_cli_hnd, 30, correctServID, validAction, NULL, pt_IXML_Action_Document, NULL);
    ASSERT_TRUE(ret == UPNP_E_INVALID_PARAM);

    ret = UpnpSendAction(l_cli_hnd, 30, correctServID, validAction, NULL, NULL, pt_DOMString);
    ASSERT_TRUE(ret == UPNP_E_INVALID_PARAM);

    /* **************** UpnpSendActionEx *************** */

    ret = UpnpSendActionEx(l_bad_cli_hnd, 30, NULL, NULL, NULL, NULL, pt_IXML_Action_Document, pt_DOMString);
    ASSERT_TRUE(ret == UPNP_E_INVALID_HANDLE);

    ret = UpnpSendActionEx(l_bad_cli_hnd, 30, correctServID, validAction, NULL, pt_IXML_Header_Document, pt_IXML_Action_Document, pt_DOMString);
    ASSERT_TRUE(ret == UPNP_E_INVALID_HANDLE);

    ret = UpnpSendActionEx(l_cli_hnd, 30, correctServID, NULL, NULL, pt_IXML_Header_Document, pt_IXML_Action_Document, pt_DOMString);
    ASSERT_TRUE(ret == UPNP_E_INVALID_PARAM);

    ret = UpnpSendActionEx(l_cli_hnd, 30, NULL, validAction, NULL, pt_IXML_Header_Document, pt_IXML_Action_Document, pt_DOMString);
    ASSERT_TRUE(ret == UPNP_E_INVALID_PARAM);

    ret = UpnpSendActionEx(l_cli_hnd, 30, correctServID, validAction, NULL, pt_IXML_Header_Document, NULL, pt_DOMString);
    ASSERT_TRUE(ret == UPNP_E_INVALID_PARAM);

    ret = UpnpSendActionEx(l_cli_hnd, -1, correctServID, validAction, NULL, pt_IXML_Header_Document, pt_IXML_Action_Document, pt_DOMString);
    ASSERT_TRUE(ret == UPNP_E_INVALID_PARAM);

    ret = UpnpSendActionEx(l_cli_hnd, 30, correctServID, validAction, NULL, pt_IXML_Header_Document, pt_IXML_Action_Document, NULL);
    ASSERT_TRUE(ret == UPNP_E_INVALID_PARAM);

    ret = UpnpSendActionEx(l_bad_cli_hnd, 30, NULL, NULL, NULL, pt_IXML_SoapHeader, pt_IXML_Action_Document, NULL);
    ASSERT_TRUE(ret == UPNP_E_INVALID_HANDLE);

    ret = UpnpSendActionEx(l_cli_hnd, 30, NULL, NULL, NULL, pt_IXML_SoapHeader, pt_IXML_Action_Document, NULL);
    ASSERT_TRUE(ret == UPNP_E_INVALID_PARAM);

    ret = UpnpSendActionEx(l_cli_hnd, 30, correctServID, NULL, NULL, pt_IXML_SoapHeader, pt_IXML_Action_Document, NULL);
    ASSERT_TRUE(ret == UPNP_E_INVALID_PARAM);

    /* **************** UpnpSendActionAsync *************** */
    
    ret = UpnpSendActionAsync(l_bad_cli_hnd, 30, NULL, NULL, NULL, NULL, NULL, NULL);
    ASSERT_TRUE(ret == UPNP_E_INVALID_HANDLE);

    ret = UpnpSendActionAsync(l_bad_cli_hnd, 30, correctServID, validAction, NULL, pt_IXML_Action_Document,
                              (Upnp_FunPtr) &ClientUselessCallbackEventHandler, NULL);
    ASSERT_TRUE(ret == UPNP_E_INVALID_HANDLE);

    ret = UpnpSendActionAsync(l_dev_hnd, 30, correctServID, validAction, NULL, pt_IXML_Action_Document,
                              (Upnp_FunPtr) &ClientUselessCallbackEventHandler, NULL);
    ASSERT_TRUE(ret == UPNP_E_INVALID_HANDLE);

    ret = UpnpSendActionAsync(l_cli_hnd, 30, correctServID, NULL, NULL, pt_IXML_Action_Document,
                              (Upnp_FunPtr) &ClientUselessCallbackEventHandler, NULL);
    ASSERT_TRUE(ret == UPNP_E_INVALID_PARAM);

    ret = UpnpSendActionAsync(l_cli_hnd, 30, NULL, validAction, NULL, pt_IXML_Action_Document,
                              (Upnp_FunPtr) &ClientUselessCallbackEventHandler, NULL);
    ASSERT_TRUE(ret == UPNP_E_INVALID_PARAM);

    ret = UpnpSendActionAsync(l_cli_hnd, -1, correctServID, validAction, NULL, pt_IXML_Action_Document,
                              (Upnp_FunPtr) &ClientUselessCallbackEventHandler, NULL);
    ASSERT_TRUE(ret == UPNP_E_INVALID_PARAM);

    ret = UpnpSendActionAsync(l_cli_hnd, 30, correctServID, validAction, NULL, NULL,
                              (Upnp_FunPtr) &ClientUselessCallbackEventHandler, NULL);
    ASSERT_TRUE(ret == UPNP_E_INVALID_PARAM);

    ret = UpnpSendActionAsync(l_cli_hnd, 30, correctServID, validAction, NULL, pt_IXML_Action_Document, NULL, NULL);
    ASSERT_TRUE(ret == UPNP_E_INVALID_PARAM);

    /* **************** UpnpSendActionExAsync *************** */

    ret = UpnpSendActionExAsync(l_bad_cli_hnd, 30, correctServID, validAction, NULL, pt_IXML_Header_Document, pt_IXML_Action_Document,
                                (Upnp_FunPtr) &ClientUselessCallbackEventHandler, NULL);
    ASSERT_TRUE(ret == UPNP_E_INVALID_HANDLE);

    ret = UpnpSendActionExAsync(l_dev_hnd, 30, correctServID, validAction, NULL, pt_IXML_Header_Document, pt_IXML_Action_Document,
                                (Upnp_FunPtr) &ClientUselessCallbackEventHandler, NULL);
    ASSERT_TRUE(ret == UPNP_E_INVALID_HANDLE);

    ret = UpnpSendActionExAsync(l_cli_hnd, 30, correctServID, NULL, NULL,pt_IXML_Header_Document, pt_IXML_Action_Document,
                                (Upnp_FunPtr) &ClientUselessCallbackEventHandler, NULL);
    ASSERT_TRUE(ret == UPNP_E_INVALID_PARAM);

    ret = UpnpSendActionExAsync(l_cli_hnd, 30, NULL, validAction, NULL, pt_IXML_Header_Document, pt_IXML_Action_Document,
                                (Upnp_FunPtr) &ClientUselessCallbackEventHandler, NULL);
    ASSERT_TRUE(ret == UPNP_E_INVALID_PARAM);

    ret = UpnpSendActionExAsync(l_cli_hnd, 30, correctServID, validAction, NULL, NULL, NULL,
                                (Upnp_FunPtr) &ClientUselessCallbackEventHandler, NULL);
    ASSERT_TRUE(ret == UPNP_E_INVALID_PARAM);

    ret = UpnpSendActionExAsync(l_cli_hnd, -1, correctServID, validAction, NULL, pt_IXML_Header_Document, pt_IXML_Action_Document,
                                (Upnp_FunPtr) &ClientUselessCallbackEventHandler, NULL);
    ASSERT_TRUE(ret == UPNP_E_INVALID_PARAM);

    ret = UpnpSendActionExAsync(l_cli_hnd, 30, correctServID, validAction, NULL, pt_IXML_Header_Document, pt_IXML_Action_Document, NULL, NULL);
    ASSERT_TRUE(ret == UPNP_E_INVALID_PARAM);

    ret = UpnpSendActionExAsync(l_cli_hnd, 30, NULL, NULL, NULL, pt_IXML_SoapHeader, pt_IXML_Action_Document, NULL, NULL);
    ASSERT_TRUE(ret == UPNP_E_INVALID_PARAM);

    ret = UpnpSendActionExAsync(l_bad_cli_hnd, 30, NULL, NULL, NULL, pt_IXML_SoapHeader, pt_IXML_Action_Document, NULL, NULL);
    ASSERT_TRUE(ret == UPNP_E_INVALID_HANDLE);

    /******************************************************************************
     ******************************************************************************
     *                                                                            *
     *                        E V E N T I N G                                     *
     *                                                                            *
     ******************************************************************************
     ******************************************************************************/

    /* **************** UpnpAcceptSubscription *************** */

    ret = UpnpAcceptSubscription(l_bad_dev_hnd, correctDeviceID, correctServID, varNames, newValues, 3, correctSubsID);
    ASSERT_TRUE(ret == UPNP_E_INVALID_HANDLE);
    ret = UpnpAcceptSubscription(l_cli_hnd, correctDeviceID, correctServID, varNames, newValues, 3, correctSubsID);
    ASSERT_TRUE(ret == UPNP_E_INVALID_HANDLE);
    ret = UpnpAcceptSubscription(l_dev_hnd, NULL, correctServID, varNames, newValues, 3, correctSubsID);
    ASSERT_TRUE(ret == UPNP_E_INVALID_PARAM);
    ret = UpnpAcceptSubscription(l_dev_hnd, correctDeviceID, NULL, varNames, newValues, 3, correctSubsID);
    ASSERT_TRUE(ret == UPNP_E_INVALID_PARAM);
    ret = UpnpAcceptSubscription(l_dev_hnd, correctDeviceID, correctServID, varNames, newValues, 3, NULL);
    ASSERT_TRUE(ret == UPNP_E_INVALID_PARAM);

    /*TODO : fill appropriate info in propset.xml*/

    /* **************** UpnpAcceptSubscriptionExt *************** */

    ret = UpnpAcceptSubscriptionExt(l_bad_dev_hnd, correctDeviceID, correctServID, pt_IXML_PropSet, correctSubsID);
    ASSERT_TRUE(ret == UPNP_E_INVALID_HANDLE);
    ret = UpnpAcceptSubscriptionExt(l_cli_hnd, correctDeviceID, correctServID, pt_IXML_PropSet, correctSubsID);
    ASSERT_TRUE(ret == UPNP_E_INVALID_HANDLE);
    ret = UpnpAcceptSubscriptionExt(l_dev_hnd, NULL, correctServID, pt_IXML_PropSet, correctSubsID);
    ASSERT_TRUE(ret == UPNP_E_INVALID_PARAM);
    ret = UpnpAcceptSubscriptionExt(l_dev_hnd, correctDeviceID, NULL, pt_IXML_PropSet, correctSubsID);
    ASSERT_TRUE(ret == UPNP_E_INVALID_PARAM);
    ret = UpnpAcceptSubscriptionExt(l_dev_hnd, correctDeviceID, correctServID, pt_IXML_PropSet, NULL);
    ASSERT_TRUE(ret == UPNP_E_INVALID_PARAM);

#if 0
    testPropSet = UpnpCreatePropertySet(0, ("Channel", 5), NULL);
    propset = SYSTEMUTIL_XML_DocumenttoString(testPropSet, g_UPNP_test_context);
    ret = UpnpAcceptSubscriptionExt(l_dev_hnd, correctDeviceID, correctServID, NULL, correctSubsID);
    ASSERT_TRUE(ret == UPNP_E_SUCCESS);
    UPNP_TESTS_LOG_INFO(("ret = %d", ret));

    ret = UpnpAcceptSubscriptionExt(l_dev_hnd, correctDeviceID, correctServID, pt_PropSetDocument, correctSubsID);
    ASSERT_TRUE(ret == UPNP_E_INVALID_PARAM)

    ret = UpnpAcceptSubscriptionExt(l_dev_hnd, correctDeviceID, correctServID, pt_IXML_PropSet, correctSubsID);
    ASSERT_TRUE(ret == UPNP_E_INVALID_PARAM)
#endif


    /* **************** UpnpNotify *************** */

    ret = UpnpNotify(l_bad_dev_hnd, correctDeviceID, correctServID, varNames, newValues, 3);
    ASSERT_TRUE(ret== UPNP_E_INVALID_HANDLE);
    ret = UpnpNotify(l_cli_hnd, correctDeviceID, correctServID, varNames, newValues, 3);
    ASSERT_TRUE(ret== UPNP_E_INVALID_HANDLE);
    ret = UpnpNotify(l_dev_hnd, correctDeviceID, correctServID, varNames, newValues, -42);
    ASSERT_TRUE(ret==UPNP_E_INVALID_PARAM);
    ret = UpnpNotify(l_dev_hnd, correctDeviceID, correctServID, NULL, newValues, 3);
    ASSERT_TRUE(ret==UPNP_E_INVALID_PARAM);
    ret = UpnpNotify(l_dev_hnd, correctDeviceID, correctServID, varNames, NULL, 3);
    ASSERT_TRUE(ret==UPNP_E_INVALID_PARAM);
    ret = UpnpNotify(l_dev_hnd, correctDeviceID, NULL, varNames, newValues, 3);
    ASSERT_TRUE(ret==UPNP_E_INVALID_PARAM);
    ret = UpnpNotify(l_dev_hnd, NULL, correctServID, varNames, newValues, 3);
    ASSERT_TRUE(ret==UPNP_E_INVALID_PARAM);

    /* **************** UpnpNotifyExt *************** */

    ret = UpnpNotifyExt(l_bad_dev_hnd, correctDeviceID, correctServID, pt_IXML_PropSet);
    ASSERT_TRUE(ret ==UPNP_E_INVALID_HANDLE);
    ret = UpnpNotifyExt(l_cli_hnd, correctDeviceID, correctServID, pt_IXML_PropSet);
    ASSERT_TRUE(ret ==UPNP_E_INVALID_HANDLE);
    ret = UpnpNotifyExt(l_dev_hnd, NULL, correctServID, pt_IXML_PropSet);
    ASSERT_TRUE(ret == UPNP_E_INVALID_PARAM);
    ret = UpnpNotifyExt(l_dev_hnd, correctDeviceID, NULL, pt_IXML_PropSet);
    ASSERT_TRUE(ret == UPNP_E_INVALID_PARAM);
    ret = UpnpNotifyExt(l_dev_hnd, correctDeviceID, correctServID, NULL);
    ASSERT_TRUE(ret == UPNP_E_INVALID_PARAM);

    //TODO : Load XML Data
#if 0
    ret = Parser_LoadDocument(&pt_IXML_PropSet, "./propsetbadval.xml", true);
    ASSERT_TRUE(ret == IXML_SUCCESS);
    ret = UpnpNotifyExt(l_dev_hnd, correctDeviceID, correctServID, pt_IXML_PropSet);
    ASSERT_TRUE(ret == UPNP_E_INVALID_PARAM);
    ret =Parser_LoadDocument(&pt_IXML_PropSet, "./propsetbadvar.xml", true);
    ASSERT_TRUE(ret == IXML_SUCCESS);
    ret = UpnpNotifyExt(l_dev_hnd, correctDeviceID, correctServID, pt_IXML_PropSet);
    ASSERT_TRUE(ret == UPNP_E_INVALID_PARAM);
#endif

    /*!                 *
     *     \li \c UPNP_E_INVALID_PARAM: Either \b VarName, \b NewVal,
     *              \b DevID, \b ServID, or \b PropSet
     *              is not a valid pointer or \b cVariables is less than zero.
     *
     */

    /* **************** UpnpRenewSubscription *************** */

    ret = UpnpRenewSubscription(l_bad_cli_hnd, &TimeOut, correctSubsID);
    ASSERT_TRUE(ret == UPNP_E_INVALID_HANDLE);
    ret = UpnpRenewSubscription(l_dev_hnd, &TimeOut, correctSubsID);
    ASSERT_TRUE(ret == UPNP_E_INVALID_HANDLE);
    ret = UpnpRenewSubscription(l_cli_hnd, NULL, correctSubsID);
    ASSERT_TRUE(ret == UPNP_E_INVALID_PARAM);

    /* **************** UpnpRenewSubscriptionAsync *************** */

    ret = UpnpRenewSubscriptionAsync(l_bad_cli_hnd, TimeOut, correctSubsID,(Upnp_FunPtr) &ClientUselessCallbackEventHandler, NULL);
    ASSERT_TRUE(ret == UPNP_E_INVALID_HANDLE);
    ret = UpnpRenewSubscriptionAsync(l_dev_hnd, TimeOut, correctSubsID,(Upnp_FunPtr) &ClientUselessCallbackEventHandler, NULL);
    ASSERT_TRUE(ret == UPNP_E_INVALID_HANDLE);
    ret = UpnpRenewSubscriptionAsync(l_cli_hnd, TimeOut, NULL, NULL, NULL);
    ASSERT_TRUE(ret==UPNP_E_INVALID_PARAM);
    ret = UpnpRenewSubscriptionAsync(l_cli_hnd, TimeOut, correctSubsID, NULL, NULL);
    ASSERT_TRUE(ret==UPNP_E_INVALID_PARAM);
    ret = UpnpRenewSubscriptionAsync(l_cli_hnd, badTimeOut, correctSubsID,(Upnp_FunPtr) &ClientUselessCallbackEventHandler, NULL);
    ASSERT_TRUE(ret==UPNP_E_INVALID_PARAM);

    /* **************** UpnpSetMaxSubscriptions *************** */

    ret = UpnpSetMaxSubscriptions(l_bad_dev_hnd, MaxSubscriptions);
    ASSERT_TRUE(ret==UPNP_E_INVALID_HANDLE);
    ret = UpnpSetMaxSubscriptions(l_cli_hnd, MaxSubscriptions);
    ASSERT_TRUE(ret==UPNP_E_INVALID_HANDLE);

    /* **************** UpnpSetMaxSubscriptionTimeOut *************** */

    ret = UpnpSetMaxSubscriptionTimeOut(l_bad_dev_hnd, TimeOut);
    ASSERT_TRUE(ret==UPNP_E_INVALID_HANDLE);
    ret = UpnpSetMaxSubscriptionTimeOut(l_cli_hnd, TimeOut);
    ASSERT_TRUE(ret==UPNP_E_INVALID_HANDLE);

    /* **************** UpnpSubscribe *************** */

    ret = UpnpSubscribe(l_bad_cli_hnd, correctURL, &TimeOut, correctSubsID);
    ASSERT_TRUE(ret == UPNP_E_INVALID_HANDLE);
    ret = UpnpSubscribe(l_dev_hnd, correctURL, &TimeOut, correctSubsID);
    ASSERT_TRUE(ret == UPNP_E_INVALID_HANDLE);
    ret = UpnpSubscribe(l_cli_hnd, NULL, &TimeOut, correctSubsID);
    ASSERT_TRUE(ret == UPNP_E_INVALID_PARAM);
    ret = UpnpSubscribe(l_cli_hnd, correctURL, &TimeOut, NULL);
    ASSERT_TRUE(ret == UPNP_E_INVALID_PARAM);
    ret = UpnpSubscribe(l_cli_hnd, correctURL, NULL, correctSubsID);
    ASSERT_TRUE(ret == UPNP_E_INVALID_PARAM);

    /* **************** UpnpSubscribeAsync *************** */

    ret = UpnpSubscribeAsync(l_bad_cli_hnd, correctURL, TimeOut,(Upnp_FunPtr) &ClientUselessCallbackEventHandler, NULL);
    ASSERT_TRUE(ret == UPNP_E_INVALID_HANDLE);
    ret = UpnpSubscribeAsync(l_dev_hnd, correctURL, TimeOut,(Upnp_FunPtr) &ClientUselessCallbackEventHandler, NULL);
    ASSERT_TRUE(ret == UPNP_E_INVALID_HANDLE);
    ret = UpnpSubscribeAsync(l_cli_hnd, correctURL, 0, (Upnp_FunPtr) &ClientUselessCallbackEventHandler, NULL);
    ASSERT_TRUE(ret == UPNP_E_INVALID_PARAM);
    ret = UpnpSubscribeAsync(l_cli_hnd, correctURL, TimeOut, NULL, NULL);
    ASSERT_TRUE(ret == UPNP_E_INVALID_PARAM);
    ret = UpnpSubscribeAsync(l_cli_hnd, NULL, TimeOut, (Upnp_FunPtr) &ClientUselessCallbackEventHandler, NULL);
    ASSERT_TRUE(ret == UPNP_E_INVALID_PARAM);

    /*!
     *      \li \c UPNP_E_INVALID_PARAM: Either \b TimeOut or \b Fun or
     *              \b PublisherUrl is not a valid pointer.
     *              TODO :
     */

    /* **************** UpnpUnSubscribe *************** */

    ret = UpnpUnSubscribe(l_bad_cli_hnd, correctSubsID);
    ASSERT_TRUE(ret==UPNP_E_INVALID_HANDLE);
    ret = UpnpUnSubscribe(l_dev_hnd, correctSubsID);
    ASSERT_TRUE(ret==UPNP_E_INVALID_HANDLE);

    /* **************** UpnpUnSubscribeAsync *************** */

    ret = UpnpUnSubscribeAsync(l_bad_dev_hnd, correctSubsID, (Upnp_FunPtr) &ClientUselessCallbackEventHandler, NULL);
    ASSERT_TRUE(ret==UPNP_E_INVALID_HANDLE)
    ret = UpnpUnSubscribeAsync(l_dev_hnd, correctSubsID, (Upnp_FunPtr) &ClientUselessCallbackEventHandler, NULL);
    ASSERT_TRUE(ret==UPNP_E_INVALID_HANDLE)
    ret = UpnpUnSubscribeAsync(l_dev_hnd, correctSubsID, NULL, NULL);
    ASSERT_TRUE(ret==UPNP_E_INVALID_PARAM)

    /* **************** UpnpUnSubscribeAsync *************** */

    ret = UpnpUnSubscribeAsync(l_bad_cli_hnd, correctSubsID, (Upnp_FunPtr) &ClientUselessCallbackEventHandler, NULL);
    ASSERT_TRUE(ret == UPNP_E_INVALID_HANDLE);
    ret = UpnpUnSubscribeAsync(l_dev_hnd, correctSubsID, (Upnp_FunPtr) &ClientUselessCallbackEventHandler, NULL);
    ASSERT_TRUE(ret == UPNP_E_INVALID_HANDLE);
    ret = UpnpUnSubscribeAsync(l_dev_hnd, correctSubsID, NULL, NULL);
    ASSERT_TRUE(ret == UPNP_E_INVALID_PARAM);

    /* **************** UpnpGetServiceVarStatus **************** */

    ret = UpnpGetServiceVarStatus(l_cli_hnd, NULL, NULL, NULL);
    ASSERT_TRUE(ret == UPNP_E_INVALID_PARAM);
    ret = UpnpGetServiceVarStatus(l_cli_hnd, validAction, NULL, NULL);
    ASSERT_TRUE(ret == UPNP_E_INVALID_PARAM);

    /* ************** UpnpGetServiceVarStatusAsync ************** */

    ret = UpnpGetServiceVarStatusAsync(l_cli_hnd, NULL, NULL, NULL,NULL);
    ASSERT_TRUE(ret == UPNP_E_INVALID_PARAM);
    ret = UpnpGetServiceVarStatusAsync(l_cli_hnd, validAction, NULL, NULL,NULL);
    ASSERT_TRUE(ret == UPNP_E_INVALID_PARAM);

    /******************************************************************************
     ******************************************************************************
     *                                                                            *
     *                        C L I E N T - A P I                                 *
     *                                                                            *
     ******************************************************************************
     ******************************************************************************/

    /* **************** UpnpDownloadUrlItem *************** */
    ret = UpnpDownloadUrlItem(NULL, NULL, NULL);
    ASSERT_TRUE(ret == UPNP_E_INVALID_PARAM);

    /* **************** UpnpDownloadUrlItemAsync *************** */
    ret = UpnpDownloadUrlItemAsync(NULL, NULL, NULL, NULL);
    ASSERT_TRUE(ret == UPNP_E_INVALID_PARAM);
#if 0
    ret = UpnpDownloadUrlItemAsync(NULL, client_context, cli_xml_cb, NULL);
    ASSERT_TRUE(ret == UPNP_E_INVALID_PARAM);
#endif
    /** {\bf UpnpDownloadUrlItemAsync} downloads a file specified in a URL

     TODO :\item {\tt UPNP_E_OUTOF_MEMORY}: no memory in the pool {\bf url}, {\bf outBuf}
     *      \item {\tt UPNP_E_INVALID_PARAM}: Either {\bf url}, {\bf outBuf}
     *              or {\bf contentType} is not a valid pointer.
     *    \end{itemize}
     */

#if 0
    /* **************** UpnpOpenHttpGet *************** */
    ret = UpnpOpenHttpGet(NULL, ConnectionHandle, &ContentType, &contentlength, &httpStatus, TimeOut);
    ASSERT_TRUE(ret==UPNP_E_INVALID_PARAM);
    ret = UpnpOpenHttpGet(correctURL, NULL, &ContentType, &contentlength, &httpStatus, TimeOut);
    ASSERT_TRUE(ret==UPNP_E_INVALID_PARAM);
    ret = UpnpOpenHttpGet(correctURL, ConnectionHandle, NULL, &contentlength, &httpStatus, TimeOut);
    ASSERT_TRUE(ret==UPNP_E_INVALID_PARAM);
    ret = UpnpOpenHttpGet(correctURL, ConnectionHandle, &ContentType, NULL, &httpStatus, TimeOut);
    ASSERT_TRUE(ret==UPNP_E_INVALID_PARAM);
    ret = UpnpOpenHttpGet(correctURL, ConnectionHandle, &ContentType, &contentlength, NULL, TimeOut);
    ASSERT_TRUE(ret==UPNP_E_INVALID_PARAM);

    /* **************** UpnpOpenHttpGetProxy *************** */
    ret = UpnpOpenHttpGetProxy(NULL, proxyURL, ConnectionHandle, &ContentType, &contentlength, &httpStatus, TimeOut);
    ASSERT_TRUE(ret==UPNP_E_INVALID_PARAM);
    ret = UpnpOpenHttpGetProxy(correctURL, proxyURL, NULL, &ContentType, &contentlength, &httpStatus, TimeOut);
    ASSERT_TRUE(ret==UPNP_E_INVALID_PARAM);
    ret = UpnpOpenHttpGetProxy(correctURL, proxyURL, ConnectionHandle, NULL, &contentlength, &httpStatus, TimeOut);
    ASSERT_TRUE(ret==UPNP_E_INVALID_PARAM);
    ret = UpnpOpenHttpGetProxy(correctURL, proxyURL, ConnectionHandle, &ContentType, NULL, &httpStatus, TimeOut);
    ASSERT_TRUE(ret==UPNP_E_INVALID_PARAM);
    ret = UpnpOpenHttpGetProxy(correctURL, proxyURL, ConnectionHandle, &ContentType, &contentlength, NULL, TimeOut);
    ASSERT_TRUE(ret==UPNP_E_INVALID_PARAM);
    ret = UpnpOpenHttpGetProxy(l_inexistent_url, proxyURL, ConnectionHandle, &ContentType, &contentlength,  &httpStatus, TimeOut);
    ASSERT_TRUE(ret==UPNP_E_INVALID_PARAM);

    /* **************** UpnpOpenHttpGetEx *************** */
    ret = UpnpOpenHttpGetEx(NULL, ConnectionHandle, &ContentType, &contentlength, &httpStatus, 42, 66, TimeOut);
    ASSERT_TRUE(ret==UPNP_E_INVALID_PARAM);
    ret = UpnpOpenHttpGetEx(correctURL, NULL, &ContentType, &contentlength, &httpStatus, 42, 66, TimeOut);
    ASSERT_TRUE(ret==UPNP_E_INVALID_PARAM);
    ret = UpnpOpenHttpGetEx(correctURL, ConnectionHandle, NULL, &contentlength, &httpStatus, 42, 66, TimeOut);
    ASSERT_TRUE(ret==UPNP_E_INVALID_PARAM);
    ret = UpnpOpenHttpGetEx(correctURL, ConnectionHandle, &ContentType, NULL, &httpStatus, 42, 66, TimeOut);
    ASSERT_TRUE(ret==UPNP_E_INVALID_PARAM);
    ret = UpnpOpenHttpGetEx(correctURL, ConnectionHandle, &ContentType, &contentlength, NULL, 42, 66, TimeOut);
    ASSERT_TRUE(ret==UPNP_E_INVALID_PARAM);

    /* **************** UpnpReadHttpGet *************** */
    ret = UpnpReadHttpGet(NULL, HTTPReadBuffer, &BufferSize, TimeOut);
    ASSERT_TRUE(ret==UPNP_E_INVALID_PARAM);
    ret = UpnpReadHttpGet(ConnectionHandle, NULL, &BufferSize, TimeOut);
    ASSERT_TRUE(ret==UPNP_E_INVALID_PARAM);
    ret = UpnpReadHttpGet(ConnectionHandle, HTTPReadBuffer, NULL, TimeOut);
    ASSERT_TRUE(ret==UPNP_E_INVALID_PARAM);

    size_t receivedbytes, totalbytes;
    /* **************** UpnpHttpGetProgress *************** */
    ret = UpnpHttpGetProgress(NULL, &receivedbytes, &totalbytes);
    ASSERT_TRUE(ret==UPNP_E_INVALID_PARAM);
    ret = UpnpHttpGetProgress(ConnectionHandle, NULL, &totalbytes);
    ASSERT_TRUE(ret==UPNP_E_INVALID_PARAM);
    ret = UpnpHttpGetProgress(ConnectionHandle, &receivedbytes, NULL);
    ASSERT_TRUE(ret==UPNP_E_INVALID_PARAM);

    /* **************** UpnpCancelHttpGet *************** */
    ret = UpnpCancelHttpGet(NULL);
    ASSERT_TRUE(ret==UPNP_E_INVALID_PARAM);

    /* **************** UpnpCloseHttpGet *************** */
    ret = UpnpCloseHttpGet(NULL);
    ASSERT_TRUE(ret==UPNP_E_INVALID_PARAM);

    /* **************** UpnpOpenHttpPost *************** */
    ret = UpnpOpenHttpPost(NULL, ConnectionHandle,  ContentType, contentlength, TimeOut);
    ASSERT_TRUE(ret==UPNP_E_INVALID_PARAM);
    ret = UpnpOpenHttpPost(correctURL, NULL, ContentType, contentlength, TimeOut);
    ASSERT_TRUE(ret==UPNP_E_INVALID_PARAM);
    ret = UpnpOpenHttpPost(correctURL, ConnectionHandle,  NULL, contentlength, TimeOut);
    ASSERT_TRUE(ret==UPNP_E_INVALID_PARAM);

    /* **************** UpnpWriteHttpPost *************** */
    ret = UpnpWriteHttpPost(NULL, HTTPWriteBuffer, &BufferSize, TimeOut);
    ASSERT_TRUE(ret==UPNP_E_INVALID_PARAM);
    ret = UpnpWriteHttpPost(ConnectionHandle, NULL, &BufferSize, TimeOut);
    ASSERT_TRUE(ret==UPNP_E_INVALID_PARAM);
    ret = UpnpWriteHttpPost(ConnectionHandle, HTTPWriteBuffer, NULL, TimeOut);
    ASSERT_TRUE(ret==UPNP_E_INVALID_PARAM);

    /* **************** UpnpCloseHttpPost *************** */
    ret = UpnpCloseHttpPost(NULL, &httpStatus, TimeOut);
    ASSERT_TRUE(ret==UPNP_E_INVALID_PARAM);
    ret = UpnpCloseHttpPost(ConnectionHandle, NULL, TimeOut);
    ASSERT_TRUE(ret==UPNP_E_INVALID_PARAM);
#endif

    /* **************** UpnpDownloadXmlDoc *************** */
    ret = UpnpDownloadXmlDoc(NULL, &xmlDoc);
    ASSERT_TRUE(ret==UPNP_E_INVALID_PARAM);
    ret = UpnpDownloadXmlDoc(correctURL, NULL);
    ASSERT_TRUE(ret==UPNP_E_INVALID_PARAM);


    /*!
     *     TODO : \li \c UPNP_E_INVALID_DESC: The XML document was not
     *              found or it does not contain a valid XML description.
     */

    /******************************************************************************
     ******************************************************************************
     *                                                                            *
     *                    W E B  S E R V E R  A P I                               *
     *                                                                            *
     ******************************************************************************
     ******************************************************************************/

    /* ****************   UpnpSetWebServerRootDir *************** */
    ret = UpnpSetWebServerRootDir(NULL);
    ASSERT_TRUE(ret==UPNP_E_INVALID_PARAM);

    /* ****************   UpnpVirtualDir_set_GetInfoCallback *************** */
    ret = UpnpVirtualDir_set_GetInfoCallback(NULL);
    ASSERT_TRUE(ret==UPNP_E_INVALID_PARAM);

    /* ****************   UpnpVirtualDir_set_OpenCallback *************** */
    ret = UpnpVirtualDir_set_OpenCallback(NULL);
    ASSERT_TRUE(ret==UPNP_E_INVALID_PARAM);

    /* ****************   UpnpVirtualDir_set_ReadCallback *************** */
    ret = UpnpVirtualDir_set_ReadCallback(NULL);
    ASSERT_TRUE(ret==UPNP_E_INVALID_PARAM);

    /* ****************   UpnpVirtualDir_set_WriteCallback *************** */
    ret = UpnpVirtualDir_set_WriteCallback(NULL);
    ASSERT_TRUE(ret==UPNP_E_INVALID_PARAM);

    /* ****************   UpnpVirtualDir_set_SeekCallback *************** */
    ret = UpnpVirtualDir_set_SeekCallback(NULL);
    ASSERT_TRUE(ret==UPNP_E_INVALID_PARAM);

    /* ****************   UpnpVirtualDir_set_CloseCallback *************** */
    ret = UpnpVirtualDir_set_CloseCallback(NULL);
    ASSERT_TRUE(ret==UPNP_E_INVALID_PARAM);

    /* ****************   UpnpEnableWebserver *************** */
    ret = UpnpEnableWebserver(42);
    ASSERT_TRUE(ret==UPNP_E_INVALID_PARAM);

    /* ****************   UpnpAddVirtualDir *************** */
    ret = UpnpAddVirtualDir(NULL);
    ASSERT_TRUE(ret==UPNP_E_INVALID_PARAM);

    /* ****************   UpnpRemoveVirtualDir *************** */
    ret = UpnpRemoveVirtualDir(NULL);
    ASSERT_TRUE(ret==UPNP_E_INVALID_PARAM);

    /******************************************************************************
     ******************************************************************************
     *                                                                            *
     *                            UNINITIALISATION                                *
     *                                                                            *
     ******************************************************************************
     ******************************************************************************/

    /* ****************   UpnpUnRegisterClient *************** */

    ret = UpnpUnRegisterClient(l_bad_cli_hnd);
    ASSERT_TRUE(ret == UPNP_E_INVALID_HANDLE);
    ret = UpnpUnRegisterClient(l_dev_hnd);
    ASSERT_TRUE(ret == UPNP_E_INVALID_HANDLE);
    ret = UpnpUnRegisterClient(l_cli_hnd);
    ASSERT_TRUE(ret == UPNP_E_SUCCESS);

    /* ****************   UpnpUnRegisterRootDevice *************** */

    /* unregister with an invalid device handle */
    ret = UpnpUnRegisterRootDevice(0);
    ASSERT_TRUE(ret == UPNP_E_INVALID_HANDLE);
    ret = UpnpUnRegisterRootDevice(l_dev_hnd);
    ASSERT_TRUE(ret == UPNP_E_SUCCESS);

    /* ****************   UpnpFinish *************** */

    ret = UpnpFinish();
    ASSERT_TRUE(ret == UPNP_E_SUCCESS);
    ret = UpnpTerminateStack();
    ASSERT_TRUE(ret == UPNP_E_SUCCESS );

    UPNP_TESTS_LOG_INFO(("\n***************************************************\n"));
    UPNP_TESTS_LOG_INFO(("*********** <= tests Bad Parameter *****************\n"));
    UPNP_TESTS_LOG_INFO(("***************************************************\n\n"));

    UPNP_TESTS_LOG_FN_EXIT(0);
    printf("exiting test_upnp_Bad_Parameter\n");
    CU_PASS("*** 1.1 upnp Bad Parameter coverage SUCCESS ***");

    return;
}

void test_upnp_Bad_Service(void)
{
    int ret = 0;
    UpnpDevice_Handle l_dev_hnd;
    UpnpClient_Handle l_cli_hnd;
    char l_correct_xml_filename[] = "/NDS/config/devicedesc.xml";
    char correctSubsID[44] = "abd98a26-8d11-4ea5-a934-fde4a0b22de3";

    char correctServID[] = "urn:upnp-org:serviceId:servicecontrol1";
    char invalidServID[] = "uqsdfqrnu";
    const char correctDeviceID[] = "DeviceID";
    const char invalidDeviceID[] = "DeviceIDthat should raise an error";

    const char * varNames[] = { "var1", "var2", "var3" };
    const char * newValues[] = { "value1", "value2", "value3" };
    char *u_agent[1] = {NULL};

    UPNP_TESTS_LOG_FN_ENTRY("upnp Invalid Service tests");
    printf("entering test_upnp_Bad_Service\n");

    ret = UpnpInitializeStack();
    ASSERT_TRUE(ret == UPNP_E_SUCCESS );

    ret = UpnpInit(NULL);
    ASSERT_TRUE(ret == UPNP_E_SUCCESS);

    /* set the user agent before doing anything */
    u_agent[0] = upnp_tests_strdup("Linux/2.6.18.8 UPnP/1.0 DLNADOC/1.50");
    ret = UPnPSetClientProperty(UPNP_ClientPropertyType_User_agent, 1, u_agent);
    ASSERT_TRUE(ret == UPNP_E_SUCCESS);

    UPNP_TESTS_LOG_INFO(("\n\n***************************************************\n"));
    UPNP_TESTS_LOG_INFO(("*********** => tests Bad Service *****************\n"));
    UPNP_TESTS_LOG_INFO(("***************************************************\n"));

    /*Register Client and device for the following tests*/
    ret = UpnpRegisterClient((Upnp_FunPtr) &ClientUselessCallbackEventHandler,NULL, &l_cli_hnd);
    ASSERT_TRUE(ret == UPNP_E_SUCCESS);

    ret = UpnpRegisterRootDevice2(UPNPREG_FILENAME_DESC, l_correct_xml_filename, 0U, 1, (Upnp_FunPtr) &DeviceUselessCallbackEventHandler, NULL,    &l_dev_hnd);
    ASSERT_TRUE(ret == UPNP_E_SUCCESS);

    ret = UpnpAcceptSubscription(l_dev_hnd, correctDeviceID, invalidServID, varNames, newValues, 3, correctSubsID);
    ASSERT_TRUE(ret == UPNP_E_INVALID_SERVICE);

    ret = UpnpAcceptSubscription(l_dev_hnd, invalidDeviceID, correctServID, varNames, newValues, 3, correctSubsID);
    ASSERT_TRUE(ret == UPNP_E_INVALID_SERVICE);

    ret = UpnpAcceptSubscription(l_dev_hnd, invalidDeviceID, invalidServID, varNames, newValues, 3, correctSubsID);
    ASSERT_TRUE(ret == UPNP_E_INVALID_SERVICE);

#if 0
    ret = UpnpAcceptSubscriptionExt(l_dev_hnd, correctDeviceID, invalidServID, pt_IXML_PropSet, correctSubsID);
    ASSERT_TRUE(ret == UPNP_E_INVALID_SERVICE);
    ret = UpnpAcceptSubscriptionExt(l_dev_hnd, invalidDeviceID, correctServID, pt_IXML_PropSet, correctSubsID);
    ASSERT_TRUE(ret == UPNP_E_INVALID_SERVICE);
    ret = UpnpAcceptSubscriptionExt(l_dev_hnd, invalidDeviceID, invalidServID, pt_IXML_PropSet, correctSubsID);
    ASSERT_TRUE(ret == UPNP_E_INVALID_SERVICE);
#endif
    ret = UpnpNotify(l_dev_hnd, invalidDeviceID, correctServID, varNames, newValues, 3);
    ASSERT_TRUE(ret==UPNP_E_INVALID_SERVICE);

    ret = UpnpNotify(l_dev_hnd, invalidDeviceID, invalidServID, varNames, newValues, 3);
    ASSERT_TRUE(ret==UPNP_E_INVALID_SERVICE);

#if 0
    ret = UpnpNotifyExt(l_dev_hnd, correctDeviceID, invalidServID, pt_IXML_PropSet);
    ASSERT_TRUE(ret == UPNP_E_INVALID_SERVICE);
    ret = UpnpNotifyExt(l_dev_hnd, invalidDeviceID, correctServID, pt_IXML_PropSet);
    ASSERT_TRUE(ret == UPNP_E_INVALID_SERVICE);
    ret = UpnpNotifyExt(l_dev_hnd, invalidDeviceID, invalidServID, pt_IXML_PropSet);
    ASSERT_TRUE(ret == UPNP_E_INVALID_SERVICE);
#endif

    /* Unregister Client and device */
    ret = UpnpUnRegisterClient(l_cli_hnd);
    ASSERT_TRUE(ret == UPNP_E_SUCCESS);

    ret = UpnpUnRegisterRootDevice(l_dev_hnd);
    ASSERT_TRUE(ret == UPNP_E_SUCCESS);

    ret = UpnpFinish();
    ASSERT_TRUE(ret == UPNP_E_SUCCESS);
    ret = UpnpTerminateStack();
    ASSERT_TRUE(ret == UPNP_E_SUCCESS );

    UPNP_TESTS_LOG_INFO(("\n***************************************************\n"));
    UPNP_TESTS_LOG_INFO(("*********** <= tests Invalid Service *****************\n"));
    UPNP_TESTS_LOG_INFO(("***************************************************\n\n"));

    UPNP_TESTS_LOG_FN_EXIT(0);
    printf("exiting test_upnp_Bad_Service\n");
    CU_PASS("*** 1.1 upnp BAD Service coverage SUCCESS ***");
    return;
}

void test_upnp_Out_Of_Memory(void)
{
    int ret = 0, i = 0;
#if 0
    UpnpDevice_Handle Dev_Hnd_Table[10];
#endif
    UpnpClient_Handle Cli_Hnd_Table[10];
#if 0
    char l_correct_xml_filename[] = "/NDS/config/devicedesc.xml";
#endif
    char desc_doc_url[200]="";
    char *ip_address = NULL;
    unsigned short l_port = 0U;
    char *u_agent[1] = {NULL};

    UPNP_TESTS_LOG_FN_ENTRY("upnp Out Of Memory tests");
    printf("entering test_upnp_Out_Of_Memory\n");

    ret = UpnpInitializeStack();
    ASSERT_TRUE(ret == UPNP_E_SUCCESS );

    ret = UpnpInit(NULL);
    ASSERT_TRUE(ret == UPNP_E_SUCCESS);

    /* set the user agent before doing anything */
    u_agent[0] = upnp_tests_strdup("Linux/2.6.18.8 UPnP/1.0 DLNADOC/1.50");
    ret = UPnPSetClientProperty(UPNP_ClientPropertyType_User_agent, 1, u_agent);
    ASSERT_TRUE(ret == UPNP_E_SUCCESS);

    UPNP_TESTS_LOG_INFO(("\n\n***************************************************\n"));
    UPNP_TESTS_LOG_INFO(("*********** => tests Out Of Memory *****************\n"));
    UPNP_TESTS_LOG_INFO(("***************************************************\n"));

    (void) UpnpSetWebServerRootDir("/NDS/config/");

    ip_address = UpnpGetServerIpAddress();
    ASSERT_TRUE(ip_address != NULL);

    l_port = UpnpGetServerPort();
    ASSERT_TRUE(l_port != 0U);

    (void)snprintf( desc_doc_url, 200U, "http://%s:%hu/%s", ip_address, l_port, "devicedesc2.xml" );
    UPNP_TESTS_LOG_INFO(("url = %s",desc_doc_url));

#if 0
    /* ade: a corriger */
    /**********************************UpnpRegisterRootDevice***************************************/
    for (i = 0; i < 9 ; i++)
    {
        ret = UpnpRegisterRootDevice(desc_doc_url, (Upnp_FunPtr) &DeviceUselessCallbackEventHandler , NULL,  &Dev_Hnd_Table[i]);
        ASSERT_TRUE(ret == UPNP_E_SUCCESS);
    }
    ret = UpnpRegisterRootDevice(desc_doc_url, (Upnp_FunPtr) &DeviceUselessCallbackEventHandler , NULL,  &Dev_Hnd_Table[9]);
    ASSERT_TRUE(ret == UPNP_E_OUTOF_MEMORY);
    for (i = 0; i < 9 ; i++)
    {
        ret = UpnpUnRegisterRootDevice(Dev_Hnd_Table[i]);
        ASSERT_TRUE(ret == UPNP_E_SUCCESS);
    }

    /**********************************UpnpRegisterRootDevice2***************************************/
    for (i = 0; i < 9; i++)
    {
        ret = UpnpRegisterRootDevice2(UPNPREG_FILENAME_DESC, l_correct_xml_filename, 0U, 1, (Upnp_FunPtr) &DeviceUselessCallbackEventHandler, NULL, &Dev_Hnd_Table[i]);
        ASSERT_TRUE(ret == UPNP_E_SUCCESS);
    }
    ret = UpnpRegisterRootDevice2(UPNPREG_FILENAME_DESC, l_correct_xml_filename, 0U, 1, (Upnp_FunPtr) &DeviceUselessCallbackEventHandler, NULL, &Dev_Hnd_Table[9]);
    ASSERT_TRUE(ret == UPNP_E_OUTOF_MEMORY);
    for (i = 0; i < 9; i++)
    {
        ret = UpnpUnRegisterRootDevice(Dev_Hnd_Table[i]);
        ASSERT_TRUE(ret == UPNP_E_SUCCESS);
    }
#endif

    /**********************************UpnpRegisterClient***************************************/
    for (i = 0; i < 9; i++)
    {
        ret = UpnpRegisterClient((Upnp_FunPtr) &ClientUselessCallbackEventHandler, NULL, &Cli_Hnd_Table[i]);
        ASSERT_TRUE(ret == UPNP_E_SUCCESS);
    }
    ret = UpnpRegisterClient((Upnp_FunPtr) &ClientUselessCallbackEventHandler, NULL, &Cli_Hnd_Table[9]);
    ASSERT_TRUE(ret == UPNP_E_OUTOF_MEMORY);
    for (i = 0; i < 9; i++)
    {
        ret = UpnpUnRegisterClient(Cli_Hnd_Table[i]);
        ASSERT_TRUE(ret == UPNP_E_SUCCESS);
    }

    ret = UpnpFinish();
    ASSERT_TRUE(ret == UPNP_E_SUCCESS);
    ret = UpnpTerminateStack();
    ASSERT_TRUE(ret == UPNP_E_SUCCESS );

    UPNP_TESTS_LOG_INFO(("\n***************************************************\n"));
    UPNP_TESTS_LOG_INFO(("*********** <= tests Out Of Memory *****************\n"));
    UPNP_TESTS_LOG_INFO(("***************************************************\n\n"));

    UPNP_TESTS_LOG_FN_EXIT(0);
    printf("exiting test_upnp_Out_Of_Memory\n");
    CU_PASS("*** 1.1 upnp Out Of Memory coverage SUCCESS ***");
    return;
}

void test_upnp_Bad_Xml_Description(void)
{
    int ret = 0;
    UpnpDevice_Handle Dev_Hnd;
    char desc_doc_url[200]="";
    char l_correct_xml_filename[] = "/NDS/config/devicedesc5.xml";
    //char l_toobigurl_xml_filename[] = "/NDS/config/aaaaaaaaaazzzzzzzzzzeeeeeeeeeerrrrrrrrrrttttttttttyyyyyyyyyyuuuuuuuuuuiiiiiiiiiiooooooooooppppppppppjjjjjjjjjjhhhhhhhhhhhggggggggggffffffffffddddddddddsssssssssssxxxxxxxxxxvvvvvvvvvvbbbbbbbbbbnnnnnnnnnnwwwwwwwwwww.xml";
    char l_nonexisting_xml_filename[] = "/NDS/config/devicedesc9.xml";
    char l_noncorrect_devicedesc_filename[] = "/NDS/config/devicedesc6.cfg";
    char *ip_address = NULL;
    unsigned short l_port = 0U;
    char *u_agent[1] = {NULL};
/*
    char * desc_buffer = "<?xml version=\"1.0\"?>"
                    "<root xmlns=\"urn:schemas-upnp-org:device-1-0\">"
                    "<specVersion>"
                    "        <major>1</major>"
                    "        <minor>0</minor>"
                    "</specVersion>"
                    "      <device>"
                    "        <deviceType>urn:schemas-upnp-org:device:servicedevice:1</deviceType>"
                    "        <friendlyName>UPnP test service device</friendlyName>"
                    "        <manufacturer>NDS corp</manufacturer>"
                    "        <manufacturerURL>http://www.nds.com</manufacturerURL>"
                    "        <modelDescription>UPnP test service device 1.0</modelDescription>"
                    "        <modelName>ServiceDevice</modelName>"
                    "        <modelNumber>1.0</modelNumber>"
                    "        <modelURL>http://www.nds.com/test</modelURL>"
                    "        <serialNumber>123456789001</serialNumber>"
                    "        <UDN>uuid:Upnp-ServiceDevice-1_0-1234567890001</UDN>"
                    "        <UPC>123456789</UPC>"
                    "        <serviceList>"
                    "          <service>"
                    "            <serviceType>urn:schemas-upnp-org:service:servicecontrol:1</serviceType>"
                    "            <serviceId>urn:upnp-org:serviceId:servicecontrol1</serviceId>"
                    "            <controlURL>/upnp/control/servicecontrol1</controlURL>"
                    "            <eventSubURL>/upnp/event/servicecontrol1</eventSubURL>"
                    "            <SCPDURL>/servicecontrolSCPD.xml</SCPDURL>"
                    "          </service>"
                    "          <service>"
                    "            <serviceType>urn:schemas-upnp-org:service:servicepicture:1</serviceType>"
                    "            <serviceId>urn:upnp-org:serviceId:servicepicture1</serviceId>"
                    "            <controlURL>/upnp/picture/servicepicture1</controlURL>"
                    "            <eventSubURL>/upnp/event/servicepicture1</eventSubURL>"
                    "            <SCPDURL>/servicepictureSCPD.xml</SCPDURL>"
                    "          </service>"
                    "        </serviceList>"
                    "       <presentationURL>/tvdevicepres.html</presentationURL>"
                    "    </device>"
                    "    </root>";

    char * desc_buffer2 = "<?xml version=\"1.0\"?>"
                "<root xmlns=\"urn:schemas-upnp-org:device-1-0\">"
                "<specVersion>"
                "        <major>1</major>"
                "        <minor>0</minor>"
                "</specVersion>"
                "<URLBase>127.0.0.1:9999</URLBase>"
                "      <device>"
                "        <deviceType>urn:schemas-upnp-org:device:servicedevice:1</deviceType>"
                "        <friendlyName>UPnP test service device</friendlyName>"
                "        <manufacturer>NDS corp</manufacturer>"
                "        <manufacturerURL>http://www.nds.com</manufacturerURL>"
                "        <modelDescription>UPnP test service device 1.0</modelDescription>"
                "        <modelName>ServiceDevice</modelName>"
                "        <modelNumber>1.0</modelNumber>"
                "        <modelURL>http://www.nds.com/test</modelURL>"
                "        <serialNumber>123456789001</serialNumber>"
                "        <UDN>uuid:Upnp-ServiceDevice-1_0-1234567890001</UDN>"
                "        <UPC>123456789</UPC>"
                "        <serviceList>"
                "          <service>"
                "            <serviceType>urn:schemas-upnp-org:service:servicecontrol:1</serviceType>"
                "            <serviceId>urn:upnp-org:serviceId:servicecontrol1</serviceId>"
                "            <controlURL>/upnp/control/servicecontrol1</controlURL>"
                "            <eventSubURL>/upnp/event/servicecontrol1</eventSubURL>"
                "            <SCPDURL>/servicecontrolSCPD.xml</SCPDURL>"
                "          </service>"
                "          <service>"
                "            <serviceType>urn:schemas-upnp-org:service:servicepicture:1</serviceType>"
                "            <serviceId>urn:upnp-org:serviceId:servicepicture1</serviceId>"
                "            <controlURL>/upnp/picture/servicepicture1</controlURL>"
                "            <eventSubURL>/upnp/event/servicepicture1</eventSubURL>"
                "            <SCPDURL>/servicepictureSCPD.xml</SCPDURL>"
                "          </service>"
                "        </serviceList>"
                "       <presentationURL>/tvdevicepres.html</presentationURL>"
                "    </device>"
                "    </root>";

    char * desc_buffer3 = "<?xml version=\"1.0\"?>"
                "<root xmlns=\"urn:schemas-upnp-org:device-1-0\">"
                "<specVersion>"
                "        <major>1</major>"
                "        <minor>0</minor>"
                "</specVersion>"
                "<URLBase></URLBase>"
                "      <device>"
                "        <deviceType>urn:schemas-upnp-org:device:servicedevice:1</deviceType>"
                "        <friendlyName>UPnP test service device</friendlyName>"
                "        <manufacturer>NDS corp</manufacturer>"
                "        <manufacturerURL>http://www.nds.com</manufacturerURL>"
                "        <modelDescription>UPnP test service device 1.0</modelDescription>"
                "        <modelName>ServiceDevice</modelName>"
                "        <modelNumber>1.0</modelNumber>"
                "        <modelURL>http://www.nds.com/test</modelURL>"
                "        <serialNumber>123456789001</serialNumber>"
                "        <UDN>uuid:Upnp-ServiceDevice-1_0-1234567890001</UDN>"
                "        <UPC>123456789</UPC>"
                "        <serviceList>"
                "          <service>"
                "            <serviceType>urn:schemas-upnp-org:service:servicecontrol:1</serviceType>"
                "            <serviceId>urn:upnp-org:serviceId:servicecontrol1</serviceId>"
                "            <controlURL>/upnp/control/servicecontrol1</controlURL>"
                "            <eventSubURL>/upnp/event/servicecontrol1</eventSubURL>"
                "            <SCPDURL>/servicecontrolSCPD.xml</SCPDURL>"
                "          </service>"
                "          <service>"
                "            <serviceType>urn:schemas-upnp-org:service:servicepicture:1</serviceType>"
                "            <serviceId>urn:upnp-org:serviceId:servicepicture1</serviceId>"
                "            <controlURL>/upnp/picture/servicepicture1</controlURL>"
                "            <eventSubURL>/upnp/event/servicepicture1</eventSubURL>"
                "            <SCPDURL>/servicepictureSCPD.xml</SCPDURL>"
                "          </service>"
                "        </serviceList>"
                "       <presentationURL>/tvdevicepres.html</presentationURL>"
                "    </device>"
                "    </root>";

    char * desc_buffer4 = "<?xml version=\"1.0\"?>"
                "<root xmlns=\"urn:schemas-upnp-org:device-1-0\">"
                "<specVersion>"
                "        <major>1</major>"
                "        <minor>0</minor>"
                "</specVersion>"
                "<URLBase>http://127.0.0.1:9999/uneverybigbigbigurlincroyablementlonguecommeantinconstitutionnellementfpnaepgnepgnpangpnaepvnpanpnbnnbanbanbznpbnzpbnpzrnbpznrpbnzprnbpzrnbpnzpbnzornbpzrnbpznrpbnzprnbpzrnnozrnbpozrnbopnzeropbnzropnbpozrnbpozrnrbponzpbnzrb</URLBase>"
                "      <device>"
                "        <deviceType>urn:schemas-upnp-org:device:servicedevice:1</deviceType>"
                "        <friendlyName>UPnP test service device</friendlyName>"
                "        <manufacturer>NDS corp</manufacturer>"
                "        <manufacturerURL>http://www.nds.com</manufacturerURL>"
                "        <modelDescription>UPnP test service device 1.0</modelDescription>"
                "        <modelName>ServiceDevice</modelName>"
                "        <modelNumber>1.0</modelNumber>"
                "        <modelURL>http://www.nds.com/test</modelURL>"
                "        <serialNumber>123456789001</serialNumber>"
                "        <UDN>uuid:Upnp-ServiceDevice-1_0-1234567890001</UDN>"
                "        <UPC>123456789</UPC>"
                "        <serviceList>"
                "          <service>"
                "            <serviceType>urn:schemas-upnp-org:service:servicecontrol:1</serviceType>"
                "            <serviceId>urn:upnp-org:serviceId:servicecontrol1</serviceId>"
                "            <controlURL>/upnp/control/servicecontrol1</controlURL>"
                "            <eventSubURL>/upnp/event/servicecontrol1</eventSubURL>"
                "            <SCPDURL>/servicecontrolSCPD.xml</SCPDURL>"
                "          </service>"
                "          <service>"
                "            <serviceType>urn:schemas-upnp-org:service:servicepicture:1</serviceType>"
                "            <serviceId>urn:upnp-org:serviceId:servicepicture1</serviceId>"
                "            <controlURL>/upnp/picture/servicepicture1</controlURL>"
                "            <eventSubURL>/upnp/event/servicepicture1</eventSubURL>"
                "            <SCPDURL>/servicepictureSCPD.xml</SCPDURL>"
                "          </service>"
                "        </serviceList>"
                "       <presentationURL>/tvdevicepres.html</presentationURL>"
                "    </device>"
                "    </root>";
*/
    UPNP_TESTS_LOG_FN_ENTRY("upnp Bad XML Descripiton tests");
    printf("entering test_upnp_Bad_Xml_Description\n");

    ret = UpnpInitializeStack();
    ASSERT_TRUE(ret == UPNP_E_SUCCESS );

    ret = UpnpInit(NULL);
    ASSERT_TRUE(ret == UPNP_E_SUCCESS);

    /* set the user agent before doing anything */
    u_agent[0] = upnp_tests_strdup("Linux/2.6.18.8 UPnP/1.0 DLNADOC/1.50");
    ret = UPnPSetClientProperty(UPNP_ClientPropertyType_User_agent, 1, u_agent);
    ASSERT_TRUE(ret == UPNP_E_SUCCESS);

    (void) UpnpSetWebServerRootDir("/NDS/config/");

    ip_address = UpnpGetServerIpAddress();
    ASSERT_TRUE(ip_address != NULL);

    l_port = UpnpGetServerPort();
    ASSERT_TRUE(l_port != 0U);

    ret = UpnpRegisterRootDevice2(5, l_correct_xml_filename, 0U, 1, (Upnp_FunPtr) &DeviceUselessCallbackEventHandler, NULL, &Dev_Hnd);
    ASSERT_TRUE(ret == UPNP_E_INVALID_PARAM);

    ret = UpnpRegisterRootDevice2(UPNPREG_FILENAME_DESC, l_noncorrect_devicedesc_filename, 0U, 1, (Upnp_FunPtr) &DeviceUselessCallbackEventHandler, NULL, &Dev_Hnd);
    ASSERT_TRUE(ret == UPNP_E_EXT_NOT_XML);

    ret = UpnpRegisterRootDevice2(UPNPREG_FILENAME_DESC, l_nonexisting_xml_filename, 0U, 1, (Upnp_FunPtr) &DeviceUselessCallbackEventHandler, NULL, &Dev_Hnd);
    ASSERT_TRUE(ret == UPNP_E_FILE_NOT_FOUND);

    ret = UpnpRegisterRootDevice2(UPNPREG_FILENAME_DESC, l_correct_xml_filename, 0U, 1, (Upnp_FunPtr) &DeviceUselessCallbackEventHandler, NULL, &Dev_Hnd);
    ASSERT_TRUE(ret == UPNP_E_INVALID_DESC);

    ret = UpnpRegisterRootDevice2(UPNPREG_FILENAME_DESC, l_correct_xml_filename, 0U, 1, (Upnp_FunPtr) &DeviceUselessCallbackEventHandler, NULL, &Dev_Hnd);
    ASSERT_TRUE(ret == UPNP_E_INVALID_DESC);

    ret = UpnpRegisterRootDevice2(UPNPREG_FILENAME_DESC, l_correct_xml_filename, 0U, 0, (Upnp_FunPtr) &DeviceUselessCallbackEventHandler, NULL, &Dev_Hnd);
    ASSERT_TRUE(ret == UPNP_E_INVALID_PARAM);

#if 0
    ret = UpnpRegisterRootDevice2(UPNPREG_BUF_DESC, desc_buffer2, 0U, 1, (Upnp_FunPtr) &DeviceUselessCallbackEventHandler, NULL, &Dev_Hnd);
    ASSERT_TRUE(ret == UPNP_E_INVALID_URL);

    ret = UpnpRegisterRootDevice2(UPNPREG_BUF_DESC, desc_buffer3, 0U, 1, (Upnp_FunPtr) &DeviceUselessCallbackEventHandler, NULL, &Dev_Hnd);
    ASSERT_TRUE(ret == UPNP_E_INVALID_DESC);

    ret = UpnpRegisterRootDevice2(UPNPREG_BUF_DESC, desc_buffer4, 0U, 1, (Upnp_FunPtr) &DeviceUselessCallbackEventHandler, NULL, &Dev_Hnd);
    ASSERT_TRUE(ret == UPNP_E_URL_TOO_BIG);

    ret = UpnpRegisterRootDevice2(UPNPREG_BUF_DESC, desc_buffer, 0U, 1, (Upnp_FunPtr) &DeviceUselessCallbackEventHandler, NULL, &Dev_Hnd);
    ASSERT_TRUE(ret == UPNP_E_SUCCESS);

    ret = UpnpUnRegisterRootDevice(Dev_Hnd);
    ASSERT_TRUE(ret == UPNP_E_SUCCESS);
#endif

    (void)snprintf(desc_doc_url, 200U, "http://%s:%hu/%s", ip_address, l_port, "devicedesc.xml");

    ret = UpnpRegisterRootDevice2(UPNPREG_URL_DESC, desc_doc_url, 0U, 0, (Upnp_FunPtr) &DeviceUselessCallbackEventHandler, NULL, &Dev_Hnd);
    ASSERT_TRUE(ret == UPNP_E_SUCCESS);

    ret = UpnpUnRegisterRootDevice(Dev_Hnd);
    ASSERT_TRUE(ret == UPNP_E_SUCCESS);

    ret = UpnpFinish();
    ASSERT_TRUE(ret == UPNP_E_SUCCESS);

    ret = UpnpTerminateStack();
    ASSERT_TRUE(ret == UPNP_E_SUCCESS );

    UPNP_TESTS_LOG_FN_EXIT(0);
    printf("exiting test_upnp_Bad_Xml_Description\n");
    return;
}

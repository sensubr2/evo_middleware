/*
Copyright (c) NDS Limited 2005
 
P R O P R I E T A R Y & C O N F I D E N T I A L
 
The copyright of this code and related documentation together with
any other associated intellectual property rights are vested in
NDS Limited and may not be used except in accordance with the terms
of the licence that you have entered into with NDS Limited.
Use of this material without an express licence from NDS Limited
shall be an infringement of copyright and any other intellectual
property rights that may be incorporated with this material.
*/

#include <stdio.h>
#include <stdlib.h>
#include <stdarg.h>
#include <pthread.h>
#include <unistd.h>
#include "mock_UPNP.h"
#include "Automated.h"

/******************************************************************************
 * Details for UpnpInit
 *****************************************************************************/
static FUNC_TYPE_UpnpInit f_UpnpInit = NULL;
void Register_Mock_UpnpInit(FUNC_TYPE_UpnpInit fn_ptr)
{
    f_UpnpInit = fn_ptr;
}

int UpnpInit(IN const char *HostIP)
{
    if (NULL == f_UpnpInit)
    {
        CU_FAIL("Using an uninitialised mock function (UpnpInit)!");
        return(0xFFFFFFFF);
    }
    else
    {
        return f_UpnpInit(HostIP);
    }
}

/******************************************************************************
 * Details for UpnpInitEx
 *****************************************************************************/
static FUNC_TYPE_UpnpInitEx f_UpnpInitEx = NULL;
void Register_Mock_UpnpInitEx(FUNC_TYPE_UpnpInitEx fn_ptr)
{
    f_UpnpInitEx = fn_ptr;
}
int UpnpInitEx(IN const char *HostIP, unsigned short port, unsigned short ssdp_port)
{
    if (NULL == f_UpnpInitEx)
    {
        CU_FAIL("Using an uninitialised mock function (UpnpInitEx)!");
        return(0xFFFFFFFF);
    }
    else
    {
        return f_UpnpInitEx(HostIP,port,ssdp_port);
    }
}

/******************************************************************************
 * Details for UpnpInitializeStack
 *****************************************************************************/
static FUNC_TYPE_UpnpInitializeStack f_UpnpInitializeStack = NULL;
void Register_Mock_UpnpInitializeStack(FUNC_TYPE_UpnpInitializeStack fn_ptr)
{
	f_UpnpInitializeStack = fn_ptr;
}

int UpnpInitializeStack( void )
{
    if (NULL == f_UpnpInitializeStack)
    {
        CU_FAIL("Using an uninitialised mock function (f_UpnpInitializeStack)!");
        return(0xFFFFFFFF);
    }
    else
    {
        return f_UpnpInitializeStack();
    }
}

/******************************************************************************
 * Details for UpnpInit2
 *****************************************************************************/
static FUNC_TYPE_UpnpInit2 f_UpnpInit2 = NULL;
void Register_Mock_UpnpInit2(FUNC_TYPE_UpnpInit2 fn_ptr)
{
    f_UpnpInit2 = fn_ptr;
}

int UpnpInit2(IN const char *ifName, IN unsigned short DestPort)
{
    if (NULL == f_UpnpInit2)
    {
        CU_FAIL("Using an uninitialised mock function (UpnpInit2)!");
        return(0xFFFFFFFF);
    }
    else
    {
        return f_UpnpInit2(ifName,DestPort);
    }
}


/******************************************************************************
 * Details for UpnpFinish
 *****************************************************************************/
static FUNC_TYPE_UpnpFinish f_UpnpFinish = NULL;
void Register_Mock_UpnpFinish(FUNC_TYPE_UpnpFinish fn_ptr)
{
    f_UpnpFinish = fn_ptr;
}

int UpnpFinish(void)
{
    if (NULL == f_UpnpFinish)
    {
        CU_FAIL("Using an uninitialised mock function (UpnpFinish)!");
        return(0xFFFFFFFF);
    }
    else
    {
        return f_UpnpFinish();
    }
}

/******************************************************************************
 * Details for UpnpInitializeStack
 *****************************************************************************/
static FUNC_TYPE_UpnpTerminateStack f_UpnpTerminateStack = NULL;
void Register_Mock_UpnpTerminateStack(FUNC_TYPE_UpnpTerminateStack fn_ptr)
{
	f_UpnpTerminateStack = fn_ptr;
}

int UpnpTerminateStack( void )
{
    if (NULL == f_UpnpTerminateStack)
    {
        CU_FAIL("Using an uninitialised mock function (f_UpnpTerminateStack)!");
        return(0xFFFFFFFF);
    }
    else
    {
        return f_UpnpTerminateStack();
    }
}

/******************************************************************************
 * Details for UpnpGetServerPort
 *****************************************************************************/
static FUNC_TYPE_UpnpGetServerPort f_UpnpGetServerPort = NULL;
void Register_Mock_UpnpGetServerPort(FUNC_TYPE_UpnpGetServerPort fn_ptr)
{
    f_UpnpGetServerPort = fn_ptr;
}

unsigned short UpnpGetServerPort(void)
{
    if (NULL == f_UpnpGetServerPort)
    {
        CU_FAIL("Using an uninitialised mock function (UpnpGetServerPort)!");
        return(0xFFFF);
    }
    else
    {
        return f_UpnpGetServerPort();
    }
}

/******************************************************************************
 * Details for UpnpGetServerPort6
 *****************************************************************************/
static FUNC_TYPE_UpnpGetServerPort6 f_UpnpGetServerPort6 = NULL;
void Register_Mock_UpnpGetServerPort6(FUNC_TYPE_UpnpGetServerPort6 fn_ptr)
{
    f_UpnpGetServerPort6 = fn_ptr;
}

unsigned short UpnpGetServerPort6(void)
{
    if (NULL == f_UpnpGetServerPort6)
    {
        CU_FAIL("Using an uninitialised mock function (UpnpGetServerPort6)!");
        return(0xFFFF);
    }
    else
    {
        return f_UpnpGetServerPort6();
    }
}

/******************************************************************************
 * Details for UpnpGetServerIpAddress
 *****************************************************************************/
static FUNC_TYPE_UpnpGetServerIpAddress f_UpnpGetServerIpAddress = NULL;
void Register_Mock_UpnpGetServerIpAddress(FUNC_TYPE_UpnpGetServerIpAddress fn_ptr)
{
    f_UpnpGetServerIpAddress = fn_ptr;
}

char * UpnpGetServerIpAddress(void)
{
    if (NULL == f_UpnpGetServerIpAddress)
    {
        CU_FAIL("Using an uninitialised mock function (UpnpGetServerIpAddress)!");
        return(char*)(0xFFFFFFFF);
    }
    else
    {
        return f_UpnpGetServerIpAddress();
    }
}

/******************************************************************************
 * Details for UpnpGetServerUlaGuaIp6Address
 *****************************************************************************/
static FUNC_TYPE_UpnpGetServerUlaGuaIp6Address f_UpnpGetServerUlaGuaIp6Address = NULL;
void Register_Mock_UpnpGetServerUlaGuaIp6Address(FUNC_TYPE_UpnpGetServerUlaGuaIp6Address fn_ptr)
{
    f_UpnpGetServerUlaGuaIp6Address = fn_ptr;
}

char * UpnpGetServerUlaGuaIp6Address(void)
{
    if (NULL == f_UpnpGetServerUlaGuaIp6Address)
    {
        CU_FAIL("Using an uninitialised mock function (UpnpGetServerUlaGuaIp6Address)!");
        return(char*)(0xFFFFFFFF);
    }
    else
    {
        return f_UpnpGetServerUlaGuaIp6Address();
    }
}

/******************************************************************************
 * Details for UpnpRegisterClient
 *****************************************************************************/
static FUNC_TYPE_UpnpRegisterClient f_UpnpRegisterClient = NULL;
void Register_Mock_UpnpRegisterClient(FUNC_TYPE_UpnpRegisterClient fn_ptr)
{
    f_UpnpRegisterClient = fn_ptr;
}

int UpnpRegisterClient(IN Upnp_FunPtr Callback,
                                   IN const void *Cookie,
                                   OUT UpnpClient_Handle *Hnd)
{
    if (NULL == f_UpnpRegisterClient)
    {
        CU_FAIL("Using an uninitialised mock function (UpnpRegisterClient)!");
        return(0xFFFFFFFF);
    }
    else
    {
        return f_UpnpRegisterClient(Callback,
                                    Cookie,
                                    Hnd);
    }
}

/******************************************************************************
 * Details for UpnpRegisterRootDevice
 *****************************************************************************/
static FUNC_TYPE_UpnpRegisterRootDevice f_UpnpRegisterRootDevice = NULL;
void Register_Mock_UpnpRegisterRootDevice(FUNC_TYPE_UpnpRegisterRootDevice fn_ptr)
{
    f_UpnpRegisterRootDevice = fn_ptr;
}

int UpnpRegisterRootDevice(IN const char *DescUrl,
                                       IN Upnp_FunPtr Callback,
                                       IN const void *Cookie,
                                       OUT UpnpDevice_Handle *Hnd)
{
    if (NULL == f_UpnpRegisterRootDevice)
    {
        CU_FAIL("Using an uninitialised mock function (UpnpRegisterRootDevice)!");
        return(0xFFFFFFFF);
    }
    else
    {
        return f_UpnpRegisterRootDevice(DescUrl,
                                        Callback,
                                        Cookie,
                                        Hnd);
    }
}

/******************************************************************************
 * Details for UpnpRegisterRootDevice2
 *****************************************************************************/
static FUNC_TYPE_UpnpRegisterRootDevice2 f_UpnpRegisterRootDevice2 = NULL;
void Register_Mock_UpnpRegisterRootDevice2(FUNC_TYPE_UpnpRegisterRootDevice2 fn_ptr)
{
    f_UpnpRegisterRootDevice2 = fn_ptr;
}

int UpnpRegisterRootDevice2(IN Upnp_DescType descriptionType,
                                        IN const char *description,
                                        IN size_t bufferLen,
                                        IN int config_baseURL,
                                        IN Upnp_FunPtr Fun,
                                        IN const void *Cookie,
                                        OUT UpnpDevice_Handle *Hnd)
{
    if (NULL == f_UpnpRegisterRootDevice2)
    {
        CU_FAIL("Using an uninitialised mock function (UpnpRegisterRootDevice2)!");
        return(0xFFFFFFFF);
    }
    else
    {
        return f_UpnpRegisterRootDevice2(descriptionType,
                                         description,
                                         bufferLen,
                                         config_baseURL,
                                         Fun,
                                         Cookie,
                                         Hnd);
    }
}

/******************************************************************************
 * Details for UpnpRegisterRootDevice3
 *****************************************************************************/
static FUNC_TYPE_UpnpRegisterRootDevice3 f_UpnpRegisterRootDevice3 = NULL;
void Register_Mock_UpnpRegisterRootDevice3(FUNC_TYPE_UpnpRegisterRootDevice3 fn_ptr)
{
    f_UpnpRegisterRootDevice3 = fn_ptr;
}

int UpnpRegisterRootDevice3(IN const char *DescUrl,
        IN Upnp_FunPtr Callback,
        IN const void *Cookie,
        OUT UpnpDevice_Handle *Hnd,
        const int  AddressFamily)
{
    if (NULL == f_UpnpRegisterRootDevice3)
    {
        CU_FAIL("Using an uninitialised mock function (UpnpRegisterRootDevice3)!");
        return(0xFFFFFFFF);
    }
    else
    {
        return f_UpnpRegisterRootDevice3(DescUrl,
                                        Callback,
                                        Cookie,
                                        Hnd,
                                        AddressFamily);
    }
}


/******************************************************************************
 * Details for UpnpUnRegisterClient
 *****************************************************************************/
static FUNC_TYPE_UpnpUnRegisterClient f_UpnpUnRegisterClient = NULL;
void Register_Mock_UpnpUnRegisterClient(FUNC_TYPE_UpnpUnRegisterClient fn_ptr)
{
    f_UpnpUnRegisterClient = fn_ptr;
}

int UpnpUnRegisterClient(IN UpnpClient_Handle Hnd)
{
    if (NULL == f_UpnpUnRegisterClient)
    {
        CU_FAIL("Using an uninitialised mock function (UpnpUnRegisterClient)!");
        return(0xFFFFFFFF);
    }
    else
    {
        return f_UpnpUnRegisterClient(Hnd);
    }
}

/******************************************************************************
 * Details for UpnpUnRegisterRootDevice
 *****************************************************************************/
static FUNC_TYPE_UpnpUnRegisterRootDevice f_UpnpUnRegisterRootDevice = NULL;
void Register_Mock_UpnpUnRegisterRootDevice(FUNC_TYPE_UpnpUnRegisterRootDevice fn_ptr)
{
    f_UpnpUnRegisterRootDevice = fn_ptr;
}

int UpnpUnRegisterRootDevice(IN UpnpDevice_Handle Hnd)
{
    if (NULL == f_UpnpUnRegisterRootDevice)
    {
        CU_FAIL("Using an uninitialised mock function (UpnpUnRegisterRootDevice)!");
        return(0xFFFFFFFF);
    }
    else
    {
        return f_UpnpUnRegisterRootDevice(Hnd);
    }
}


/******************************************************************************
 * Details for UpnpSetMaxContentLength
 *****************************************************************************/
static FUNC_TYPE_UpnpSetMaxContentLength f_UpnpSetMaxContentLength = NULL;
void Register_Mock_UpnpSetMaxContentLength(FUNC_TYPE_UpnpSetMaxContentLength fn_ptr)
{
    f_UpnpSetMaxContentLength = fn_ptr;
}

int UpnpSetMaxContentLength(IN size_t contentLength)
{
    if (NULL == f_UpnpSetMaxContentLength)
    {
        CU_FAIL("Using an uninitialised mock function (UpnpSetMaxContentLength)!");
        return(0xFFFFFFFF);
    }
    else
    {
        return f_UpnpSetMaxContentLength(contentLength);
    }
}

/******************************************************************************
 * Details for UpnpSearchAsync
 *****************************************************************************/
static FUNC_TYPE_UpnpSearchAsync f_UpnpSearchAsync = NULL;
void Register_Mock_UpnpSearchAsync(FUNC_TYPE_UpnpSearchAsync fn_ptr)
{
    f_UpnpSearchAsync = fn_ptr;
}

int UpnpSearchAsync(IN UpnpClient_Handle Hnd,
                                IN int Mx,
                                IN const char *Target,
                                IN const void *Cookie)
{
    if (NULL == f_UpnpSearchAsync)
    {
        CU_FAIL("Using an uninitialised mock function (UpnpSearchAsync)!");
        return(0xFFFFFFFF);
    }
    else
    {
        return f_UpnpSearchAsync(Hnd,
                                 Mx,
                                 Target,
                                 Cookie);
    }
}

/******************************************************************************
 * Details for UpnpSendAdvertisement
 *****************************************************************************/
static FUNC_TYPE_UpnpSendAdvertisement f_UpnpSendAdvertisement = NULL;
void Register_Mock_UpnpSendAdvertisement(FUNC_TYPE_UpnpSendAdvertisement fn_ptr)
{
    f_UpnpSendAdvertisement = fn_ptr;
}

int UpnpSendAdvertisement(IN UpnpDevice_Handle Hnd,
                                      IN int Exp)
{
    if (NULL == f_UpnpSendAdvertisement)
    {
        CU_FAIL("Using an uninitialised mock function (UpnpSendAdvertisement)!");
        return(0xFFFFFFFF);
    }
    else
    {
        return f_UpnpSendAdvertisement(Hnd,
                                       Exp);
    }
}

/******************************************************************************
 * Details for UpnpGetServiceVarStatus
 *****************************************************************************/
static FUNC_TYPE_UpnpGetServiceVarStatus f_UpnpGetServiceVarStatus = NULL;
void Register_Mock_UpnpGetServiceVarStatus(FUNC_TYPE_UpnpGetServiceVarStatus fn_ptr)
{
    f_UpnpGetServiceVarStatus = fn_ptr;
}

int UpnpGetServiceVarStatus(IN UpnpClient_Handle Hnd,
                                        IN const char *ActionURL,
                                        IN const char *VarName,
                                        OUT DOMString *StVarVal)
{
    if (NULL == f_UpnpGetServiceVarStatus)
    {
        CU_FAIL("Using an uninitialised mock function (UpnpGetServiceVarStatus)!");
        return(0xFFFFFFFF);
    }
    else
    {
        return f_UpnpGetServiceVarStatus(Hnd,
                                         ActionURL,
                                         VarName,
                                         StVarVal);
    }
}

/******************************************************************************
 * Details for UpnpGetServiceVarStatusAsync
 *****************************************************************************/
static FUNC_TYPE_UpnpGetServiceVarStatusAsync f_UpnpGetServiceVarStatusAsync = NULL;
void Register_Mock_UpnpGetServiceVarStatusAsync(FUNC_TYPE_UpnpGetServiceVarStatusAsync fn_ptr)
{
    f_UpnpGetServiceVarStatusAsync = fn_ptr;
}

int UpnpGetServiceVarStatusAsync(IN UpnpClient_Handle Hnd,
                                             IN const char *ActionURL,
                                             IN const char *VarName,
                                             IN Upnp_FunPtr Fun,
                                             IN const void *Cookie)
{
    if (NULL == f_UpnpGetServiceVarStatusAsync)
    {
        CU_FAIL("Using an uninitialised mock function (UpnpGetServiceVarStatusAsync)!");
        return(0xFFFFFFFF);
    }
    else
    {
        return f_UpnpGetServiceVarStatusAsync(Hnd,
                                              ActionURL,
                                              VarName,
                                              Fun,
                                              Cookie);
    }
}

/******************************************************************************
 * Details for UpnpSendAction
 *****************************************************************************/
static FUNC_TYPE_UpnpSendAction f_UpnpSendAction = NULL;
void Register_Mock_UpnpSendAction(FUNC_TYPE_UpnpSendAction fn_ptr)
{
    f_UpnpSendAction = fn_ptr;
}

int UpnpSendAction(IN UpnpClient_Handle Hnd,
                               IN int SecTimeout,
                               IN const char *ActionURL,
                               IN const char *ServiceType,
                               IN const char *DevUDN,
                               IN SYSTEMUTIL_XML_Document_t Action,
                               OUT SYSTEMUTIL_XML_Document_t *RespNode)
{
    if (NULL == f_UpnpSendAction)
    {
        CU_FAIL("Using an uninitialised mock function (UpnpSendAction)!");
        return(0xFFFFFFFF);
    }
    else
    {
        return f_UpnpSendAction(Hnd,
                                SecTimeout,
                                ActionURL,
                                ServiceType,
                                DevUDN,
                                Action,
                                RespNode);
    }
}

/******************************************************************************
 * Details for UpnpSendActionEx
 *****************************************************************************/
static FUNC_TYPE_UpnpSendActionEx f_UpnpSendActionEx = NULL;
void Register_Mock_UpnpSendActionEx(FUNC_TYPE_UpnpSendActionEx fn_ptr)
{
    f_UpnpSendActionEx = fn_ptr;
}

int UpnpSendActionEx(IN UpnpClient_Handle Hnd,
                                 IN int SecTimeout,
                                 IN const char *ActionURL,
                                 IN const char *ServiceType,
                                 IN const char *DevUDN,
                                 IN SYSTEMUTIL_XML_Document_t Header,
                                 IN SYSTEMUTIL_XML_Document_t Action,
                                 OUT SYSTEMUTIL_XML_Document_t *RespNode)
{
    if (NULL == f_UpnpSendActionEx)
    {
        CU_FAIL("Using an uninitialised mock function (UpnpSendActionEx)!");
        return(0xFFFFFFFF);
    }
    else
    {
        return f_UpnpSendActionEx(Hnd,
                                  SecTimeout,
                                  ActionURL,
                                  ServiceType,
                                  DevUDN,
                                  Header,
                                  Action,
                                  RespNode);
    }
}

/******************************************************************************
 * Details for UpnpSendActionAsync
 *****************************************************************************/
static FUNC_TYPE_UpnpSendActionAsync f_UpnpSendActionAsync = NULL;
void Register_Mock_UpnpSendActionAsync(FUNC_TYPE_UpnpSendActionAsync fn_ptr)
{
    f_UpnpSendActionAsync = fn_ptr;
}

int UpnpSendActionAsync(IN UpnpClient_Handle Hnd,
                                    IN int SecTimeout,
                                    IN const char *ActionURL,
                                    IN const char *ServiceType,
                                    IN const char *DevUDN,
                                    IN SYSTEMUTIL_XML_Document_t Action,
                                    IN Upnp_FunPtr Fun,
                                    IN const void *Cookie)
{
    if (NULL == f_UpnpSendActionAsync)
    {
        CU_FAIL("Using an uninitialised mock function (UpnpSendActionAsync)!");
        return(0xFFFFFFFF);
    }
    else
    {
        return f_UpnpSendActionAsync(Hnd,
                                     SecTimeout,
                                     ActionURL,
                                     ServiceType,
                                     DevUDN,
                                     Action,
                                     Fun,
                                     Cookie);
    }
}

/******************************************************************************
 * Details for UpnpSendActionExAsync
 *****************************************************************************/
static FUNC_TYPE_UpnpSendActionExAsync f_UpnpSendActionExAsync = NULL;
void Register_Mock_UpnpSendActionExAsync(FUNC_TYPE_UpnpSendActionExAsync fn_ptr)
{
    f_UpnpSendActionExAsync = fn_ptr;
}

int UpnpSendActionExAsync(IN UpnpClient_Handle Hnd,
                                      IN int SecTimeout,
                                      IN const char *ActionURL,
                                      IN const char *ServiceType,
                                      IN const char *DevUDN,
                                      IN SYSTEMUTIL_XML_Document_t Header,
                                      IN SYSTEMUTIL_XML_Document_t Action,
                                      IN Upnp_FunPtr Fun,
                                      IN const void *Cookie)
{
    if (NULL == f_UpnpSendActionExAsync)
    {
        CU_FAIL("Using an uninitialised mock function (UpnpSendActionExAsync)!");
        return(0xFFFFFFFF);
    }
    else
    {
        return f_UpnpSendActionExAsync(Hnd,
                                       SecTimeout,
                                       ActionURL,
                                       ServiceType,
                                       DevUDN,
                                       Header,
                                       Action,
                                       Fun,
                                       Cookie);
    }
}

/******************************************************************************
 * Details for UpnpAcceptSubscription
 *****************************************************************************/
static FUNC_TYPE_UpnpAcceptSubscription f_UpnpAcceptSubscription = NULL;
void Register_Mock_UpnpAcceptSubscription(FUNC_TYPE_UpnpAcceptSubscription fn_ptr)
{
    f_UpnpAcceptSubscription = fn_ptr;
}

int UpnpAcceptSubscription(IN UpnpDevice_Handle Hnd,
                                       IN const char *DevID,
                                       IN const char *ServID,
                                       IN const char **VarName,
                                       IN const char **NewVal,
                                       IN int cVariables,
                                       IN const Upnp_SID SubsId)
{
    if (NULL == f_UpnpAcceptSubscription)
    {
        CU_FAIL("Using an uninitialised mock function (UpnpAcceptSubscription)!");
        return(0xFFFFFFFF);
    }
    else
    {
        return f_UpnpAcceptSubscription(Hnd,
                                        DevID,
                                        ServID,
                                        VarName,
                                        NewVal,
                                        cVariables,
                                        SubsId);
    }
}

/******************************************************************************
 * Details for UpnpAcceptSubscriptionExt
 *****************************************************************************/
static FUNC_TYPE_UpnpAcceptSubscriptionExt f_UpnpAcceptSubscriptionExt = NULL;
void Register_Mock_UpnpAcceptSubscriptionExt(FUNC_TYPE_UpnpAcceptSubscriptionExt fn_ptr)
{
    f_UpnpAcceptSubscriptionExt = fn_ptr;
}

int UpnpAcceptSubscriptionExt(IN UpnpDevice_Handle Hnd,
                                          IN const char *DevID,
                                          IN const char *ServID,
                                          IN SYSTEMUTIL_XML_Document_t PropSet,
                                          IN Upnp_SID SubsId)
{
    if (NULL == f_UpnpAcceptSubscriptionExt)
    {
        CU_FAIL("Using an uninitialised mock function (UpnpAcceptSubscriptionExt)!");
        return(0xFFFFFFFF);
    }
    else
    {
        return f_UpnpAcceptSubscriptionExt(Hnd,
                                           DevID,
                                           ServID,
                                           PropSet,
                                           SubsId);
    }
}

/******************************************************************************
 * Details for UpnpNotify
 *****************************************************************************/
static FUNC_TYPE_UpnpNotify f_UpnpNotify = NULL;
void Register_Mock_UpnpNotify(FUNC_TYPE_UpnpNotify fn_ptr)
{
    f_UpnpNotify = fn_ptr;
}

int UpnpNotify(IN UpnpDevice_Handle Hnd,
                           IN const char *DevID,
                           IN const char *ServID,
                           IN const char **VarName,
                           IN const char **NewVal,
                           IN int cVariables)
{
    if (NULL == f_UpnpNotify)
    {
        CU_FAIL("Using an uninitialised mock function (UpnpNotify)!");
        return(0xFFFFFFFF);
    }
    else
    {
        return f_UpnpNotify(Hnd,
                            DevID,
                            ServID,
                            VarName,
                            NewVal,
                            cVariables);
    }
}

/******************************************************************************
 * Details for UpnpNotifyExt
 *****************************************************************************/
static FUNC_TYPE_UpnpNotifyExt f_UpnpNotifyExt = NULL;
void Register_Mock_UpnpNotifyExt(FUNC_TYPE_UpnpNotifyExt fn_ptr)
{
    f_UpnpNotifyExt = fn_ptr;
}

int UpnpNotifyExt(IN UpnpDevice_Handle Hnd,
                              IN const char *DevID,
                              IN const char *ServID,
                              IN SYSTEMUTIL_XML_Document_t PropSet)
{
    if (NULL == f_UpnpNotifyExt)
    {
        CU_FAIL("Using an uninitialised mock function (UpnpNotifyExt)!");
        return(0xFFFFFFFF);
    }
    else
    {
        return f_UpnpNotifyExt(Hnd,
                               DevID,
                               ServID,
                               PropSet);
    }
}

/******************************************************************************
 * Details for UpnpRenewSubscription
 *****************************************************************************/
static FUNC_TYPE_UpnpRenewSubscription f_UpnpRenewSubscription = NULL;
void Register_Mock_UpnpRenewSubscription(FUNC_TYPE_UpnpRenewSubscription fn_ptr)
{
    f_UpnpRenewSubscription = fn_ptr;
}

int UpnpRenewSubscription(IN UpnpClient_Handle Hnd,
                                      INOUT int *TimeOut,
                                      IN const Upnp_SID SubsId)
{
    if (NULL == f_UpnpRenewSubscription)
    {
        CU_FAIL("Using an uninitialised mock function (UpnpRenewSubscription)!");
        return(0xFFFFFFFF);
    }
    else
    {
        return f_UpnpRenewSubscription(Hnd,
                                       TimeOut,
                                       SubsId);
    }
}

/******************************************************************************
 * Details for UpnpRenewSubscriptionAsync
 *****************************************************************************/
static FUNC_TYPE_UpnpRenewSubscriptionAsync f_UpnpRenewSubscriptionAsync = NULL;
void Register_Mock_UpnpRenewSubscriptionAsync(FUNC_TYPE_UpnpRenewSubscriptionAsync fn_ptr)
{
    f_UpnpRenewSubscriptionAsync = fn_ptr;
}

int UpnpRenewSubscriptionAsync(IN UpnpClient_Handle Hnd,
                                           IN int TimeOut,
                                           IN Upnp_SID SubsId,
                                           IN Upnp_FunPtr Fun,
                                           IN const void *Cookie)
{
    if (NULL == f_UpnpRenewSubscriptionAsync)
    {
        CU_FAIL("Using an uninitialised mock function (UpnpRenewSubscriptionAsync)!");
        return(0xFFFFFFFF);
    }
    else
    {
        return f_UpnpRenewSubscriptionAsync(Hnd,
                                            TimeOut,
                                            SubsId,
                                            Fun,
                                            Cookie);
    }
}

/******************************************************************************
 * Details for UpnpSetMaxSubscriptions
 *****************************************************************************/
static FUNC_TYPE_UpnpSetMaxSubscriptions f_UpnpSetMaxSubscriptions = NULL;
void Register_Mock_UpnpSetMaxSubscriptions(FUNC_TYPE_UpnpSetMaxSubscriptions fn_ptr)
{
    f_UpnpSetMaxSubscriptions = fn_ptr;
}

int UpnpSetMaxSubscriptions(IN UpnpDevice_Handle Hnd,
                                        IN int MaxSubscriptions)
{
    if (NULL == f_UpnpSetMaxSubscriptions)
    {
        CU_FAIL("Using an uninitialised mock function (UpnpSetMaxSubscriptions)!");
        return(0xFFFFFFFF);
    }
    else
    {
        return f_UpnpSetMaxSubscriptions(Hnd,
                                         MaxSubscriptions);
    }
}

/******************************************************************************
 * Details for UpnpSetMaxSubscriptionTimeOut
 *****************************************************************************/
static FUNC_TYPE_UpnpSetMaxSubscriptionTimeOut f_UpnpSetMaxSubscriptionTimeOut = NULL;
void Register_Mock_UpnpSetMaxSubscriptionTimeOut(FUNC_TYPE_UpnpSetMaxSubscriptionTimeOut fn_ptr)
{
    f_UpnpSetMaxSubscriptionTimeOut = fn_ptr;
}

int UpnpSetMaxSubscriptionTimeOut(IN UpnpDevice_Handle Hnd,
                                              IN int MaxSubscriptionTimeOut)
{
    if (NULL == f_UpnpSetMaxSubscriptionTimeOut)
    {
        CU_FAIL("Using an uninitialised mock function (UpnpSetMaxSubscriptionTimeOut)!");
        return(0xFFFFFFFF);
    }
    else
    {
        return f_UpnpSetMaxSubscriptionTimeOut(Hnd,
                                               MaxSubscriptionTimeOut);
    }
}

/******************************************************************************
 * Details for UpnpSubscribe
 *****************************************************************************/
static FUNC_TYPE_UpnpSubscribe f_UpnpSubscribe = NULL;
void Register_Mock_UpnpSubscribe(FUNC_TYPE_UpnpSubscribe fn_ptr)
{
    f_UpnpSubscribe = fn_ptr;
}

int UpnpSubscribe(IN UpnpClient_Handle Hnd,
                              IN const char *PublisherUrl,
                              INOUT int *TimeOut,
                              OUT Upnp_SID SubsId)
{
    if (NULL == f_UpnpSubscribe)
    {
        CU_FAIL("Using an uninitialised mock function (UpnpSubscribe)!");
        return(0xFFFFFFFF);
    }
    else
    {
        return f_UpnpSubscribe(Hnd,
                               PublisherUrl,
                               TimeOut,
                               SubsId);
    }
}

/******************************************************************************
 * Details for UpnpSubscribeAsync
 *****************************************************************************/
static FUNC_TYPE_UpnpSubscribeAsync f_UpnpSubscribeAsync = NULL;
void Register_Mock_UpnpSubscribeAsync(FUNC_TYPE_UpnpSubscribeAsync fn_ptr)
{
    f_UpnpSubscribeAsync = fn_ptr;
}

int UpnpSubscribeAsync(IN UpnpClient_Handle Hnd,
                                   IN const char *PublisherUrl,
                                   IN int TimeOut,
                                   IN Upnp_FunPtr Fun,
                                   IN const void *Cookie)
{
    if (NULL == f_UpnpSubscribeAsync)
    {
        CU_FAIL("Using an uninitialised mock function (UpnpSubscribeAsync)!");
        return(0xFFFFFFFF);
    }
    else
    {
        return f_UpnpSubscribeAsync(Hnd,
                                    PublisherUrl,
                                    TimeOut,
                                    Fun,
                                    Cookie);
    }
}

/******************************************************************************
 * Details for UpnpUnSubscribe
 *****************************************************************************/
static FUNC_TYPE_UpnpUnSubscribe f_UpnpUnSubscribe = NULL;
void Register_Mock_UpnpUnSubscribe(FUNC_TYPE_UpnpUnSubscribe fn_ptr)
{
    f_UpnpUnSubscribe = fn_ptr;
}

int UpnpUnSubscribe(IN UpnpClient_Handle Hnd,
                                IN const Upnp_SID SubsId)
{
    if (NULL == f_UpnpUnSubscribe)
    {
        CU_FAIL("Using an uninitialised mock function (UpnpUnSubscribe)!");
        return(0xFFFFFFFF);
    }
    else
    {
        return f_UpnpUnSubscribe(Hnd,
                                 SubsId);
    }
}

/******************************************************************************
 * Details for UpnpUnSubscribeAsync
 *****************************************************************************/
static FUNC_TYPE_UpnpUnSubscribeAsync f_UpnpUnSubscribeAsync = NULL;
void Register_Mock_UpnpUnSubscribeAsync(FUNC_TYPE_UpnpUnSubscribeAsync fn_ptr)
{
    f_UpnpUnSubscribeAsync = fn_ptr;
}

int UpnpUnSubscribeAsync(IN UpnpClient_Handle Hnd,
                                     IN Upnp_SID SubsId,
                                     IN Upnp_FunPtr Fun,
                                     IN const void *Cookie)
{
    if (NULL == f_UpnpUnSubscribeAsync)
    {
        CU_FAIL("Using an uninitialised mock function (UpnpUnSubscribeAsync)!");
        return(0xFFFFFFFF);
    }
    else
    {
        return f_UpnpUnSubscribeAsync(Hnd,
                                      SubsId,
                                      Fun,
                                      Cookie);
    }
}

/******************************************************************************
 * Details for UpnpDownloadUrlItem
 *****************************************************************************/
static FUNC_TYPE_UpnpDownloadUrlItem f_UpnpDownloadUrlItem = NULL;
void Register_Mock_UpnpDownloadUrlItem(FUNC_TYPE_UpnpDownloadUrlItem fn_ptr)
{
    f_UpnpDownloadUrlItem = fn_ptr;
}

int UpnpDownloadUrlItem(IN const char *url,
                                    OUT char **outBuf,
                                    OUT char *contentType)
{
    if (NULL == f_UpnpDownloadUrlItem)
    {
        CU_FAIL("Using an uninitialised mock function (UpnpDownloadUrlItem)!");
        return(0xFFFFFFFF);
    }
    else
    {
        return f_UpnpDownloadUrlItem(url,
                                     outBuf,
                                     contentType);
    }
}

/******************************************************************************
 * Details for UpnpDownloadUrlItemAsync
 *****************************************************************************/
static FUNC_TYPE_UpnpDownloadUrlItemAsync f_UpnpDownloadUrlItemAsync = NULL;
void Register_Mock_UpnpDownloadUrlItemAsync(FUNC_TYPE_UpnpDownloadUrlItemAsync fn_ptr)
{
    f_UpnpDownloadUrlItemAsync = fn_ptr;
}

int UpnpDownloadUrlItemAsync( IN const char *url,
                        IN SYSTEMUTIL_CTX_Context client_context,
                        IN UpnpDownloadUrlItemAsyncCallback_t cli_xml_cb,
                        IN void *cookie   )
{
    if (NULL == f_UpnpDownloadUrlItemAsync)
    {
        CU_FAIL("Using an uninitialised mock function (UpnpDownloadUrlItemAsync)!");
        return(0xFFFFFFFF);
    }
    else
    {
        return f_UpnpDownloadUrlItemAsync(url,
                client_context,
                cli_xml_cb,
                cookie);
    }
}

/******************************************************************************
 * Details for UpnpDownloadXmlDoc
 *****************************************************************************/
static FUNC_TYPE_UpnpDownloadXmlDoc f_UpnpDownloadXmlDoc = NULL;
void Register_Mock_UpnpDownloadXmlDoc(FUNC_TYPE_UpnpDownloadXmlDoc fn_ptr)
{
    f_UpnpDownloadXmlDoc = fn_ptr;
}

int UpnpDownloadXmlDoc(IN const char *url,
                                   OUT SYSTEMUTIL_XML_Document_t *xmlDoc)
{
    if (NULL == f_UpnpDownloadXmlDoc)
    {
        CU_FAIL("Using an uninitialised mock function (UpnpDownloadXmlDoc)!");
        return(0xFFFFFFFF);
    }
    else
    {
        return f_UpnpDownloadXmlDoc(url,
                                    xmlDoc);
    }
}

/******************************************************************************
 * Details for UpnpSetWebServerRootDir
 *****************************************************************************/
static FUNC_TYPE_UpnpSetWebServerRootDir f_UpnpSetWebServerRootDir = NULL;
void Register_Mock_UpnpSetWebServerRootDir(FUNC_TYPE_UpnpSetWebServerRootDir fn_ptr)
{
    f_UpnpSetWebServerRootDir = fn_ptr;
}

int UpnpSetWebServerRootDir(IN const char *rootDir)
{
    if (NULL == f_UpnpSetWebServerRootDir)
    {
        CU_FAIL("Using an uninitialised mock function (UpnpSetWebServerRootDir)!");
        return(0xFFFFFFFF);
    }
    else
    {
        return f_UpnpSetWebServerRootDir(rootDir);
    }
}

/******************************************************************************
 * Details for UpnpSetVirtualDirCallbacks
 *****************************************************************************/
static FUNC_TYPE_UpnpSetVirtualDirCallbacks f_UpnpSetVirtualDirCallbacks = NULL;
void Register_Mock_UpnpSetVirtualDirCallbacks(FUNC_TYPE_UpnpSetVirtualDirCallbacks fn_ptr)
{
    f_UpnpSetVirtualDirCallbacks = fn_ptr;
}

int UpnpSetVirtualDirCallbacks(IN struct UpnpVirtualDirCallbacks *callbacks)
{
    if (NULL == f_UpnpSetVirtualDirCallbacks)
    {
        CU_FAIL("Using an uninitialised mock function (UpnpSetVirtualDirCallbacks)!");
        return(0xFFFFFFFF);
    }
    else
    {
        return f_UpnpSetVirtualDirCallbacks(callbacks);
    }
}

/******************************************************************************
 * Details for UpnpEnableWebserver
 *****************************************************************************/
static FUNC_TYPE_UpnpEnableWebserver f_UpnpEnableWebserver = NULL;
void Register_Mock_UpnpEnableWebserver(FUNC_TYPE_UpnpEnableWebserver fn_ptr)
{
    f_UpnpEnableWebserver = fn_ptr;
}

int UpnpEnableWebserver(IN int enable)
{
    if (NULL == f_UpnpEnableWebserver)
    {
        CU_FAIL("Using an uninitialised mock function (UpnpEnableWebserver)!");
        return(0xFFFFFFFF);
    }
    else
    {
        return f_UpnpEnableWebserver(enable);
    }
}

/******************************************************************************
 * Details for UpnpIsWebserverEnabled
 *****************************************************************************/
static FUNC_TYPE_UpnpIsWebserverEnabled f_UpnpIsWebserverEnabled = NULL;
void Register_Mock_UpnpIsWebserverEnabled(FUNC_TYPE_UpnpIsWebserverEnabled fn_ptr)
{
    f_UpnpIsWebserverEnabled = fn_ptr;
}

int UpnpIsWebserverEnabled(void)
{
    if (NULL == f_UpnpIsWebserverEnabled)
    {
        CU_FAIL("Using an uninitialised mock function (UpnpIsWebserverEnabled)!");
        return(0xFFFFFFFF);
    }
    else
    {
        return f_UpnpIsWebserverEnabled();
    }
}

/******************************************************************************
 * Details for UpnpAddVirtualDir
 *****************************************************************************/
static FUNC_TYPE_UpnpAddVirtualDir f_UpnpAddVirtualDir = NULL;
void Register_Mock_UpnpAddVirtualDir(FUNC_TYPE_UpnpAddVirtualDir fn_ptr)
{
    f_UpnpAddVirtualDir = fn_ptr;
}

int UpnpAddVirtualDir(IN const char *dirName)
{
    if (NULL == f_UpnpAddVirtualDir)
    {
        CU_FAIL("Using an uninitialised mock function (UpnpAddVirtualDir)!");
        return(0xFFFFFFFF);
    }
    else
    {
        return f_UpnpAddVirtualDir(dirName);
    }
}

/******************************************************************************
 * Details for UpnpRemoveVirtualDir
 *****************************************************************************/
static FUNC_TYPE_UpnpRemoveVirtualDir f_UpnpRemoveVirtualDir = NULL;
void Register_Mock_UpnpRemoveVirtualDir(FUNC_TYPE_UpnpRemoveVirtualDir fn_ptr)
{
    f_UpnpRemoveVirtualDir = fn_ptr;
}

int UpnpRemoveVirtualDir(IN const char *dirName)
{
    if (NULL == f_UpnpRemoveVirtualDir)
    {
        CU_FAIL("Using an uninitialised mock function (UpnpRemoveVirtualDir)!");
        return(0xFFFFFFFF);
    }
    else
    {
        return f_UpnpRemoveVirtualDir(dirName);
    }
}

/******************************************************************************
 * Details for UpnpRemoveAllVirtualDirs
 *****************************************************************************/
static FUNC_TYPE_UpnpRemoveAllVirtualDirs f_UpnpRemoveAllVirtualDirs = NULL;
void Register_Mock_UpnpRemoveAllVirtualDirs(FUNC_TYPE_UpnpRemoveAllVirtualDirs fn_ptr)
{
    f_UpnpRemoveAllVirtualDirs = fn_ptr;
}

void UpnpRemoveAllVirtualDirs(void)
{
    if (NULL == f_UpnpRemoveAllVirtualDirs)
    {
        CU_FAIL("Using an uninitialised mock function (UpnpRemoveAllVirtualDirs)!");
    }
    else
    {
        f_UpnpRemoveAllVirtualDirs();
    }
}

/******************************************************************************
 * Details for UpnpFree
 *****************************************************************************/
static FUNC_TYPE_UpnpFree f_UpnpFree = NULL;
void Register_Mock_UpnpFree(FUNC_TYPE_UpnpFree fn_ptr)
{
    f_UpnpFree = fn_ptr;
}

void UpnpFree(IN void *item)
{
    if (NULL == f_UpnpFree)
    {
        CU_FAIL("Using an uninitialised mock function (UpnpFree)!");
    }
    else
    {
        f_UpnpFree(item);
    }
}

/******************************************************************************
 * Mock Callback Helper for Upnp_FunPtr
 *****************************************************************************/
typedef struct STR_MOCK_Upnp_FunPtr
{
    Upnp_FunPtr cb_fn_ptr;
    int delay;
    IN Upnp_EventType EventType;
    IN void *Event;
    IN void *Cookie;
} T_MOCK_Upnp_FunPtr;

static void* Mock_ResponseThread_Upnp_FunPtr(void *args)
{
    T_MOCK_Upnp_FunPtr *params = (T_MOCK_Upnp_FunPtr*)args;

    usleep(params->delay);

    if (params->cb_fn_ptr != NULL)
    {
        params->cb_fn_ptr(params->EventType,
                          params->Event,
                          params->Cookie);
    }

    free( params );

    return NULL;
}

void Mock_Callback_Upnp_FunPtr(Upnp_FunPtr cb_fn_ptr,
                               int delay,
                               IN Upnp_EventType EventType,
                               IN void *Event,
                               IN void *Cookie)
{
    int rv = -1;
    pthread_t new_thread;
    T_MOCK_Upnp_FunPtr *resp_obj = NULL;

    if (cb_fn_ptr != NULL)
    {
        if (delay == 0)
        {
            cb_fn_ptr(EventType,
                      Event,
                      Cookie);
        }
        else
        {
            resp_obj = malloc(sizeof(T_MOCK_Upnp_FunPtr));
            if (resp_obj != NULL)
            {
                resp_obj->cb_fn_ptr = cb_fn_ptr;
                resp_obj->delay = delay;
                resp_obj->EventType = EventType;
                resp_obj->Event = Event;
                resp_obj->Cookie = Cookie;
                rv = pthread_create(&new_thread,
                                    NULL,
                                    Mock_ResponseThread_Upnp_FunPtr,
                                    (void*)resp_obj);
                if (rv != 0)
                {
                    free(resp_obj);
                }
                else
                {
                    pthread_detach(new_thread);
                }
            }
        }
    }
}

/******************************************************************************
 * Details for UpnpGetVersionString
 *****************************************************************************/
static FUNC_TYPE_UpnpGetVersionString f_UpnpGetVersionString = NULL;
void Register_Mock_UpnpGetVersionString(FUNC_TYPE_UpnpGetVersionString fn_ptr)
{
    f_UpnpGetVersionString = fn_ptr;
}

const SYSTEM_STATUS UpnpGetVersionString(IN char *pStaticVersionString)
{
    if (NULL == f_UpnpGetVersionString)
    {
        CU_FAIL("Using an uninitialised mock function (UpnpGetVersionString)!");
        return(const char *)(0xFFFFFFFF);
    }
    else
    {
        return f_UpnpGetVersionString(pStaticVersionString);
    }
}

/******************************************************************************
 * Details for UPnPSetClientProperty
 *****************************************************************************/
static FUNC_TYPE_UPnPSetClientProperty f_UpnpSetClientProperty = NULL;
void Register_Mock_UPnPSetClientProperty(FUNC_TYPE_UPnPSetClientProperty fn_ptr)
{
	f_UpnpSetClientProperty = fn_ptr;
}

int UPnPSetClientProperty(IN UPNP_ClientPropertyType property,
						IN int NumOfParams,
						IN char** string)
{
	if (NULL == f_UpnpSetClientProperty)
	{
		CU_FAIL("Using an uninitialised mock function (UPnPSetClientProperty)!");
		return(0xFFFFFFFF);
	}
	else
	{
		return f_UpnpSetClientProperty(property, NumOfParams, string);
	}
}

/******************************************************************************
 * Details for UPnPSetDeviceProperty
 *****************************************************************************/
static FUNC_TYPE_UPnPSetDeviceProperty f_UpnpSetDeviceProperty = NULL;
void Register_Mock_UPnPSetDeviceProperty(FUNC_TYPE_UPnPSetDeviceProperty fn_ptr)
{
	f_UpnpSetDeviceProperty = fn_ptr;
}

int UPnPSetDeviceProperty(IN UPNP_DevicePropertyType property,
						IN int NumOfParams,
						IN char** string)
{
	if (NULL == f_UpnpSetDeviceProperty)
	{
		CU_FAIL("Using an uninitialised mock function (UPnPSetDeviceProperty)!");
		return(0xFFFFFFFF);
	}
	else
	{
		return f_UpnpSetDeviceProperty(property, NumOfParams, string);
	}
}

/******************************************************************************
 * Common
 *****************************************************************************/
void UnRegister_Mocks_upnp(void)
{
    f_UpnpInit = NULL;
    f_UpnpInit2 = NULL;
    f_UpnpInitEx = NULL;
    f_UpnpFinish = NULL;
    f_UpnpGetServerPort = NULL;
    f_UpnpGetServerPort6 = NULL;
    f_UpnpGetServerIpAddress = NULL;
    f_UpnpGetServerUlaGuaIp6Address = NULL;
    f_UpnpRegisterClient = NULL;
    f_UpnpRegisterRootDevice = NULL;
    f_UpnpRegisterRootDevice2 = NULL;
    f_UpnpRegisterRootDevice3 = NULL;
    f_UpnpUnRegisterClient = NULL;
    f_UpnpUnRegisterRootDevice = NULL;
    f_UpnpSetMaxContentLength = NULL;
    f_UpnpSearchAsync = NULL;
    f_UpnpSendAdvertisement = NULL;
    f_UpnpGetServiceVarStatus = NULL;
    f_UpnpGetServiceVarStatusAsync = NULL;
    f_UpnpSendAction = NULL;
    f_UpnpSendActionEx = NULL;
    f_UpnpSendActionAsync = NULL;
    f_UpnpSendActionExAsync = NULL;
    f_UpnpAcceptSubscription = NULL;
    f_UpnpAcceptSubscriptionExt = NULL;
    f_UpnpNotify = NULL;
    f_UpnpNotifyExt = NULL;
    f_UpnpRenewSubscription = NULL;
    f_UpnpRenewSubscriptionAsync = NULL;
    f_UpnpSetMaxSubscriptions = NULL;
    f_UpnpSetMaxSubscriptionTimeOut = NULL;
    f_UpnpSubscribe = NULL;
    f_UpnpSubscribeAsync = NULL;
    f_UpnpUnSubscribe = NULL;
    f_UpnpUnSubscribeAsync = NULL;
    f_UpnpDownloadUrlItem = NULL;
    f_UpnpDownloadXmlDoc = NULL;
    f_UpnpSetWebServerRootDir = NULL;
    f_UpnpSetVirtualDirCallbacks = NULL;
    f_UpnpEnableWebserver = NULL;
    f_UpnpIsWebserverEnabled = NULL;
    f_UpnpAddVirtualDir = NULL;
    f_UpnpRemoveVirtualDir = NULL;
    f_UpnpRemoveAllVirtualDirs = NULL;
    f_UpnpFree = NULL;
    f_UpnpGetVersionString = NULL;
    f_UpnpSetClientProperty = NULL;
}


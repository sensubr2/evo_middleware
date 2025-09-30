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

#ifndef MOCK_UPNP_H
#define MOCK_UPNP_H

#include <stdarg.h>
#include "systemutil_xml.h"
/******************************************************************************
 * Details for upnp.h
 ******************************************************************************/
#include "upnp.h"


typedef int (*FUNC_TYPE_UpnpInit)(IN const char *HostIP);
void Register_Mock_UpnpInit(FUNC_TYPE_UpnpInit fn_ptr);

typedef int (*FUNC_TYPE_UpnpInit2)(IN const char *IfName, IN unsigned short DestPort);
void Register_Mock_UpnpInit2(FUNC_TYPE_UpnpInit2 fn_ptr);

typedef int (*FUNC_TYPE_UpnpInitEx)(IN const char *HostIP, IN unsigned short DestPort, IN unsigned short SSDPport);
void Register_Mock_UpnpInitEx(FUNC_TYPE_UpnpInitEx fn_ptr);

typedef int (*FUNC_TYPE_UpnpInitializeStack)(void);
void Register_Mock_UpnpInitializeStack(FUNC_TYPE_UpnpInitializeStack fn_ptr);

typedef int (*FUNC_TYPE_UpnpFinish)(void);
void Register_Mock_UpnpFinish(FUNC_TYPE_UpnpFinish fn_ptr);

typedef int (*FUNC_TYPE_UpnpTerminateStack)(void);
void Register_Mock_UpnpTerminateStack(FUNC_TYPE_UpnpTerminateStack fn_ptr);

typedef unsigned short (*FUNC_TYPE_UpnpGetServerPort)(void);
void Register_Mock_UpnpGetServerPort(FUNC_TYPE_UpnpGetServerPort fn_ptr);

typedef unsigned short (*FUNC_TYPE_UpnpGetServerPort6)(void);
void Register_Mock_UpnpGetServerPort6(FUNC_TYPE_UpnpGetServerPort6 fn_ptr);

typedef char * (*FUNC_TYPE_UpnpGetServerIpAddress)(void);
void Register_Mock_UpnpGetServerIpAddress(FUNC_TYPE_UpnpGetServerIpAddress fn_ptr);

typedef char * (*FUNC_TYPE_UpnpGetServerUlaGuaIp6Address)(void);
void Register_Mock_UpnpGetServerUlaGuaIp6Address(FUNC_TYPE_UpnpGetServerUlaGuaIp6Address fn_ptr);

typedef int (*FUNC_TYPE_UpnpRegisterClient)(IN Upnp_FunPtr Callback,
                                                        IN const void *Cookie,
                                                        OUT UpnpClient_Handle *Hnd);
void Register_Mock_UpnpRegisterClient(FUNC_TYPE_UpnpRegisterClient fn_ptr);

typedef int (*FUNC_TYPE_UpnpRegisterRootDevice)(IN const char *DescUrl,
                                                            IN Upnp_FunPtr Callback,
                                                            IN const void *Cookie,
                                                            OUT UpnpDevice_Handle *Hnd);
void Register_Mock_UpnpRegisterRootDevice(FUNC_TYPE_UpnpRegisterRootDevice fn_ptr);

typedef int (*FUNC_TYPE_UpnpRegisterRootDevice2)(IN Upnp_DescType descriptionType,
                                                             IN const char *description,
                                                             IN size_t bufferLen,
                                                             IN int config_baseURL,
                                                             IN Upnp_FunPtr Fun,
                                                             IN const void *Cookie,
                                                             OUT UpnpDevice_Handle *Hnd);
void Register_Mock_UpnpRegisterRootDevice2(FUNC_TYPE_UpnpRegisterRootDevice2 fn_ptr);

typedef int (*FUNC_TYPE_UpnpRegisterRootDevice3)(IN const char *DescUrl,
                                                             IN Upnp_FunPtr Callback,
                                                             IN const void *Cookie,
                                                             OUT UpnpDevice_Handle *Hnd,
                                                             const int  AddressFamily);
void Register_Mock_UpnpRegisterRootDevice3(FUNC_TYPE_UpnpRegisterRootDevice3 fn_ptr);

typedef int (*FUNC_TYPE_UpnpUnRegisterClient)(IN UpnpClient_Handle Hnd);
void Register_Mock_UpnpUnRegisterClient(FUNC_TYPE_UpnpUnRegisterClient fn_ptr);

typedef int (*FUNC_TYPE_UpnpUnRegisterRootDevice)(IN UpnpDevice_Handle);
void Register_Mock_UpnpUnRegisterRootDevice(FUNC_TYPE_UpnpUnRegisterRootDevice fn_ptr);

typedef int (*FUNC_TYPE_UpnpSetContentLength)(IN UpnpClient_Handle Hnd,
                                                          IN size_t contentLength);
void Register_Mock_UpnpSetContentLength(FUNC_TYPE_UpnpSetContentLength fn_ptr);

typedef int (*FUNC_TYPE_UpnpSetMaxContentLength)(IN size_t contentLength);
void Register_Mock_UpnpSetMaxContentLength(FUNC_TYPE_UpnpSetMaxContentLength fn_ptr);

typedef int (*FUNC_TYPE_UpnpSearchAsync)(IN UpnpClient_Handle Hnd,
                                                     IN int Mx,
                                                     IN const char *Target,
                                                     IN const void *Cookie);
void Register_Mock_UpnpSearchAsync(FUNC_TYPE_UpnpSearchAsync fn_ptr);

typedef int (*FUNC_TYPE_UpnpSendAdvertisement)(IN UpnpDevice_Handle Hnd,
                                                           IN int Exp);
void Register_Mock_UpnpSendAdvertisement(FUNC_TYPE_UpnpSendAdvertisement fn_ptr);

typedef int (*FUNC_TYPE_UpnpGetServiceVarStatus)(IN UpnpClient_Handle Hnd,
                                                             IN const char *ActionURL,
                                                             IN const char *VarName,
                                                             OUT DOMString *StVarVal);
void Register_Mock_UpnpGetServiceVarStatus(FUNC_TYPE_UpnpGetServiceVarStatus fn_ptr);

typedef int (*FUNC_TYPE_UpnpGetServiceVarStatusAsync)(IN UpnpClient_Handle Hnd,
                                                                  IN const char *ActionURL,
                                                                  IN const char *VarName,
                                                                  IN Upnp_FunPtr Fun,
                                                                  IN const void *Cookie);
void Register_Mock_UpnpGetServiceVarStatusAsync(FUNC_TYPE_UpnpGetServiceVarStatusAsync fn_ptr);

typedef int (*FUNC_TYPE_UpnpSendAction)(IN UpnpClient_Handle Hnd,
                                                    IN int SecTimeout,
                                                    IN const char *ActionURL,
                                                    IN const char *ServiceType,
                                                    IN const char *DevUDN,
                                                    IN SYSTEMUTIL_XML_Document_t Action,
                                                    OUT SYSTEMUTIL_XML_Document_t *RespNode);
void Register_Mock_UpnpSendAction(FUNC_TYPE_UpnpSendAction fn_ptr);

typedef int (*FUNC_TYPE_UpnpSendActionEx)(IN UpnpClient_Handle Hnd,
                                                      IN int SecTimeout,
                                                      IN const char *ActionURL,
                                                      IN const char *ServiceType,
                                                      IN const char *DevUDN,
                                                      IN SYSTEMUTIL_XML_Document_t Header,
                                                      IN SYSTEMUTIL_XML_Document_t Action,
                                                      OUT SYSTEMUTIL_XML_Document_t *RespNode);
void Register_Mock_UpnpSendActionEx(FUNC_TYPE_UpnpSendActionEx fn_ptr);

typedef int (*FUNC_TYPE_UpnpSendActionAsync)(IN UpnpClient_Handle Hnd,
                                                         IN int SecTimeout,
                                                         IN const char *ActionURL,
                                                         IN const char *ServiceType,
                                                         IN const char *DevUDN,
                                                         IN SYSTEMUTIL_XML_Document_t Action,
                                                         IN Upnp_FunPtr Fun,
                                                         IN const void *Cookie);
void Register_Mock_UpnpSendActionAsync(FUNC_TYPE_UpnpSendActionAsync fn_ptr);

typedef int (*FUNC_TYPE_UpnpSendActionExAsync)(IN UpnpClient_Handle Hnd,
                                                           IN int SecTimeout,
                                                           IN const char *ActionURL,
                                                           IN const char *ServiceType,
                                                           IN const char *DevUDN,
                                                           IN SYSTEMUTIL_XML_Document_t Header,
                                                           IN SYSTEMUTIL_XML_Document_t Action,
                                                           IN Upnp_FunPtr Fun,
                                                           IN const void *Cookie);
void Register_Mock_UpnpSendActionExAsync(FUNC_TYPE_UpnpSendActionExAsync fn_ptr);

typedef int (*FUNC_TYPE_UpnpAcceptSubscription)(IN UpnpDevice_Handle Hnd,
                                                            IN const char *DevID,
                                                            IN const char *ServID,
                                                            IN const char **VarName,
                                                            IN const char **NewVal,
                                                            IN int cVariables,
                                                            IN const Upnp_SID SubsId);
void Register_Mock_UpnpAcceptSubscription(FUNC_TYPE_UpnpAcceptSubscription fn_ptr);

typedef int (*FUNC_TYPE_UpnpAcceptSubscriptionExt)(IN UpnpDevice_Handle Hnd,
                                                               IN const char *DevID,
                                                               IN const char *ServID,
                                                               IN SYSTEMUTIL_XML_Document_t PropSet,
                                                               IN Upnp_SID SubsId);
void Register_Mock_UpnpAcceptSubscriptionExt(FUNC_TYPE_UpnpAcceptSubscriptionExt fn_ptr);

typedef int (*FUNC_TYPE_UpnpNotify)(IN UpnpDevice_Handle Hnd,
                                                IN const char *DevID,
                                                IN const char *ServID,
                                                IN const char **VarName,
                                                IN const char **NewVal,
                                                IN int cVariables);
void Register_Mock_UpnpNotify(FUNC_TYPE_UpnpNotify fn_ptr);

typedef int (*FUNC_TYPE_UpnpNotifyExt)(IN UpnpDevice_Handle Hnd,
                                                   IN const char *DevID,
                                                   IN const char *ServID,
                                                   IN SYSTEMUTIL_XML_Document_t PropSet);
void Register_Mock_UpnpNotifyExt(FUNC_TYPE_UpnpNotifyExt fn_ptr);

typedef int (*FUNC_TYPE_UpnpRenewSubscription)(IN UpnpClient_Handle Hnd,
                                                           INOUT int *TimeOut,
                                                           IN const Upnp_SID SubsId);
void Register_Mock_UpnpRenewSubscription(FUNC_TYPE_UpnpRenewSubscription fn_ptr);

typedef int (*FUNC_TYPE_UpnpRenewSubscriptionAsync)(IN UpnpClient_Handle Hnd,
                                                                IN int TimeOut,
                                                                IN Upnp_SID SubsId,
                                                                IN Upnp_FunPtr Fun,
                                                                IN const void *Cookie);
void Register_Mock_UpnpRenewSubscriptionAsync(FUNC_TYPE_UpnpRenewSubscriptionAsync fn_ptr);

typedef int (*FUNC_TYPE_UpnpSetMaxSubscriptions)(IN UpnpDevice_Handle Hnd,
                                                             IN int MaxSubscriptions);
void Register_Mock_UpnpSetMaxSubscriptions(FUNC_TYPE_UpnpSetMaxSubscriptions fn_ptr);

typedef int (*FUNC_TYPE_UpnpSetMaxSubscriptionTimeOut)(IN UpnpDevice_Handle Hnd,
                                                                   IN int MaxSubscriptionTimeOut);
void Register_Mock_UpnpSetMaxSubscriptionTimeOut(FUNC_TYPE_UpnpSetMaxSubscriptionTimeOut fn_ptr);

typedef int (*FUNC_TYPE_UpnpSubscribe)(IN UpnpClient_Handle Hnd,
                                                   IN const char *PublisherUrl,
                                                   INOUT int *TimeOut,
                                                   OUT Upnp_SID SubsId);
void Register_Mock_UpnpSubscribe(FUNC_TYPE_UpnpSubscribe fn_ptr);

typedef int (*FUNC_TYPE_UpnpSubscribeAsync)(IN UpnpClient_Handle Hnd,
                                                        IN const char *PublisherUrl,
                                                        IN int TimeOut,
                                                        IN Upnp_FunPtr Fun,
                                                        IN const void *Cookie);
void Register_Mock_UpnpSubscribeAsync(FUNC_TYPE_UpnpSubscribeAsync fn_ptr);

typedef int (*FUNC_TYPE_UpnpUnSubscribe)(IN UpnpClient_Handle Hnd,
                                                     IN Upnp_SID SubsId);
void Register_Mock_UpnpUnSubscribe(FUNC_TYPE_UpnpUnSubscribe fn_ptr);

typedef int (*FUNC_TYPE_UpnpUnSubscribeAsync)(IN UpnpClient_Handle Hnd,
                                                          IN const Upnp_SID SubsId,
                                                          IN Upnp_FunPtr Fun,
                                                          IN const void *Cookie);
void Register_Mock_UpnpUnSubscribeAsync(FUNC_TYPE_UpnpUnSubscribeAsync fn_ptr);

typedef int (*FUNC_TYPE_UpnpDownloadUrlItem)(IN const char *url,
                                                         OUT char **outBuf,
                                                         OUT char *contentType);
void Register_Mock_UpnpDownloadUrlItem(FUNC_TYPE_UpnpDownloadUrlItem fn_ptr);

typedef int (*FUNC_TYPE_UpnpDownloadUrlItemAsync)(    IN const char *url,
                                                    IN SYSTEMUTIL_CTX_Context client_context,
                                                    IN UpnpDownloadUrlItemAsyncCallback_t cli_xml_cb,
                                                    IN void *cookie   );
void Register_Mock_UpnpDownloadUrlItemAsync(FUNC_TYPE_UpnpDownloadUrlItemAsync fn_ptr);

typedef int (*FUNC_TYPE_UpnpDownloadXmlDoc)(IN const char *url,
                                                        OUT SYSTEMUTIL_XML_Document_t *xmlDoc);
void Register_Mock_UpnpDownloadXmlDoc(FUNC_TYPE_UpnpDownloadXmlDoc fn_ptr);

typedef int (*FUNC_TYPE_UpnpSetWebServerRootDir)(IN const char *rootDir);
void Register_Mock_UpnpSetWebServerRootDir(FUNC_TYPE_UpnpSetWebServerRootDir fn_ptr);

typedef int (*FUNC_TYPE_UpnpSetVirtualDirCallbacks)(IN struct UpnpVirtualDirCallbacks *callbacks);
void Register_Mock_UpnpSetVirtualDirCallbacks(FUNC_TYPE_UpnpSetVirtualDirCallbacks fn_ptr);

typedef int (*FUNC_TYPE_UpnpEnableWebserver)(IN int enable);
void Register_Mock_UpnpEnableWebserver(FUNC_TYPE_UpnpEnableWebserver fn_ptr);

typedef int (*FUNC_TYPE_UpnpIsWebserverEnabled)(void);
void Register_Mock_UpnpIsWebserverEnabled(FUNC_TYPE_UpnpIsWebserverEnabled fn_ptr);

typedef int (*FUNC_TYPE_UpnpAddVirtualDir)(IN const char *dirName);
void Register_Mock_UpnpAddVirtualDir(FUNC_TYPE_UpnpAddVirtualDir fn_ptr);

typedef int (*FUNC_TYPE_UpnpRemoveVirtualDir)(IN const char *dirName);
void Register_Mock_UpnpRemoveVirtualDir(FUNC_TYPE_UpnpRemoveVirtualDir fn_ptr);

typedef void (*FUNC_TYPE_UpnpRemoveAllVirtualDirs)(void);
void Register_Mock_UpnpRemoveAllVirtualDirs(FUNC_TYPE_UpnpRemoveAllVirtualDirs fn_ptr);

typedef void (*FUNC_TYPE_UpnpFree)(IN void *item);
void Register_Mock_UpnpFree(FUNC_TYPE_UpnpFree fn_ptr);

void Mock_Callback_Upnp_FunPtr(Upnp_FunPtr cb_fn_ptr,
                               int delay,
                               IN Upnp_EventType EventType,
                               IN void *Event,
                               IN void *Cookie);

typedef int (*FUNC_TYPE_UpnpResolveURL)(IN const char * BaseURL,
										IN const char * RelURL,
										OUT char * AbsURL );
void Register_Mock_UpnpResolveURL(FUNC_TYPE_UpnpResolveURL fn_ptr);


typedef SYSTEMUTIL_XML_Document_t (*FUNC_TYPE_UpnpMakeAction)(IN const char * ActionName,
												IN const char * ServType,
												IN int NumArg,
												IN const char * Arg,
												IN ...);
void Register_Mock_UpnpMakeAction(FUNC_TYPE_UpnpMakeAction fn_ptr);


typedef int (*FUNC_TYPE_UpnpAddToAction)(IN OUT SYSTEMUTIL_XML_Document_t * ActionDoc,
									IN const char * ActionName,
									IN const char * ServType,
									IN const char * ArgName,
									IN const char * ArgVal
									);
void Register_Mock_UpnpAddToAction(FUNC_TYPE_UpnpAddToAction fn_ptr);


typedef SYSTEMUTIL_XML_Document_t (*FUNC_TYPE_UpnpMakeActionResponse)(IN const char * ActionName,
														IN const char * ServType,
														IN int NumArg,
														IN const char * Arg,
														IN ...
														);
void Register_Mock_UpnpMakeActionResponse(FUNC_TYPE_UpnpMakeActionResponse fn_ptr);


typedef int (*FUNC_TYPE_UpnpAddToActionResponse)(INOUT SYSTEMUTIL_XML_Document_t * ActionResponse,
											IN const char * ActionName,
											IN const char * ServType,
											IN const char * ArgName,
											IN const char * ArgVal
											);
void Register_Mock_UpnpAddToActionResponse(FUNC_TYPE_UpnpAddToActionResponse fn_ptr);


typedef int (*FUNC_TYPE_UpnpAddToPropertySet)(INOUT SYSTEMUTIL_XML_Document_t *PropSet,
											IN const char * ArgName,
											IN const char * ArgVal
											);
void Register_Mock_UpnpAddToPropertySet(FUNC_TYPE_UpnpAddToPropertySet fn_ptr);


typedef SYSTEMUTIL_XML_Document_t  (*FUNC_TYPE_UpnpCreatePropertySet)(IN int NumArg,
														IN const char* Arg,
														IN ...
														);
void Register_Mock_UpnpCreatePropertySet(FUNC_TYPE_UpnpCreatePropertySet fn_ptr);


typedef const char * (*FUNC_TYPE_UpnpGetErrorMessage)(int errorcode);
void Register_Mock_UpnpGetErrorMessage(FUNC_TYPE_UpnpGetErrorMessage fn_ptr);

typedef SYSTEM_STATUS (*FUNC_TYPE_UpnpGetVersionString)(IN char *pStaticVersionString);
void Register_Mock_UpnpGetVersionString(FUNC_TYPE_UpnpGetVersionString fn_ptr);

typedef int (*FUNC_TYPE_UPnPSetClientProperty)(IN UPNP_ClientPropertyType property,
											IN int NumOfParams,
											IN char** string);
void Register_Mock_UPnPSetClientProperty(FUNC_TYPE_UPnPSetClientProperty fn_ptr);

typedef int (*FUNC_TYPE_UPnPSetDeviceProperty)(IN UPNP_DevicePropertyType property,
											IN int NumOfParams,
											IN char** string);
void Register_Mock_UPnPSetDeviceProperty(FUNC_TYPE_UPnPSetDeviceProperty fn_ptr);


void UnRegister_Mocks_upnp(void);

void UnRegister_Mocks_common_UPNP(void);

#endif /* MOCK_UPNP_H */

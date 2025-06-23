/*
    Copyright (c) CISCO Limited 2014

    P R O P R I E T A R Y  & C O N F I D E N T I A L

    The copyright of this code and related documentation together with
    any other associated intellectual property rights are vested in
    NDS Limited and may not be used except in accordance with the terms
    of the license that you have entered into with NDS Limited.
    Use of this material without an express license from NDS Limited
    shall be an infringement of copyright and any other intellectual
    property rights that may be incorporated with this material.
*/

#ifndef _UPNPCLIENT_H_
#define _UPNPCLIENT_H_

typedef struct _UPNP_CLIENT_PAYLOAD
{
    ULONG upnp_mgr_status;
} UPNP_CLIENT_PAYLOAD;

#if (defined(FEATURE_MEDIA_EXTENDER) || defined(FEATURE_MEDIA_GATEWAY_CLIENT))
typedef void (*UPNPMGRStatusHandler)(ULONG upnp_mgr_status);

/**
@brief Function to register the method to get UPNP status calback . 
@param[in] UPNPMGRStatusHandler
@return void.
*/

void ENGAPIUPNPClientRegisterStatusHandler(_in_ UPNPMGRStatusHandler handler);

/**
@brief Function to get UPNP status synchrnously.
@param[in] UPNP_STATUS
@return void.
*/
void ENGAPIUPNPClientGetUPNPStatus(_out_ ULONG *upnp_status);
#endif
/**
@brief Function to Initalize UPNP Client Module . Currently Engine register as observer  
with Navigator if Box is MediaGateway Client
@param[in] void
@return void.
*/
void UPNPCLIENT_Init(void);

/**
@brief Function to Initalize global varaiable under UPNP Client Module .
@param[in] void
@return void.
*/
void UPNPCLIENT_InitGlobals(void);


#ifdef FEATURE_EPGE_UPNP_DEVICE_SETTINGS

/**
@brief Function to set the upnp server properies with device and client 
filters with UPNP manager.
@param[_in_] #props_data structure data 
@return # OK   if function is exculted succesfully.
@return #ERROR if an error occurred.
*/
STATUS UPNPCLIENT_SetServerProperties(
                     CLIENT_UPNP_MEDIASERVER_PROPERTIES *props_data);

/**
@brief Function to enable/disable Upnp services based on the user option
(nvram value) and the smart card bit values
@param[_in_] #void 
@return # OK   if function is exculted succesfully.
@return #ERROR if an error occurred.
*/
STATUS UPNPCLIENT_ControlServices(void);

/**
@brief Function to set Upnp device properties with CORE
@param[_in_] #string - Input string that need to be set with CORE
@param[_in_] #type - Type of property defined in api_upnp.h
@return # OK   if function is exculted succesfully.
@return #ERROR if an error occurred.
*/
STATUS UPNPCLIENT_SetDeviceProperty(_in_ UBYTE *string, _in_ ULONG type);

/**
@brief Function to reset the Upnp service 
@param[_in_] #void 
@return # OK   if function is exculted succesfully.
@return #ERROR if an error occurred.
*/
STATUS UPNPCLIENT_RestartServices(void);

/**
@brief Function to set/reset the Upnp service enable flag
@param[_in_] #void
@return # OK   if function is exculted succesfully.
@return #ERROR if an error occurred.
*/
void UPNPCLIENT_SetEnableServices(BOOLEAN enable);

/**
@brief Function to enable Upnp services based on the static variable
@param[_in_] #void
@return # OK   if function is exculted succesfully.
@return #ERROR if an error occurred.
*/
STATUS UPNPCLIENT_EnableServices(void);

#endif /*FEATURE_EPGE_UPNP_DEVICE_SETTINGS*/

#ifdef ENABLE_BG_DEVICE_DISCOVERY

/**
@brief Function to enable/disable Upnp control point operations
based on the smart card bit values and status.
@param[_in_] #void 
@return # OK   if function is exculted succesfully.
@return #ERROR if an error occurred.
*/
STATUS UPNPCLIENT_ControlCPOperations(void);

/**
@brief Function to disable Upnp control point operations
@param[_in_] #void 
@return # OK   if function is executed succesfully.
@return #ERROR if an error occurred.
*/
STATUS UPNPCLIENT_StopCPOperations(void);

#endif /* ENABLE_BG_DEVICE_DISCOVERY */

#if (defined(FEATURE_MEDIA_EXTENDER) || defined(FEATURE_MEDIA_GATEWAY_CLIENT))

/**
@brief Function to handle multiple event for UPNP client 
based on the smart card bit values and status.
@param[_in_] #void payload 
@return void.
*/
void UPNPCLIENT_Handler(void* payload );
#endif /*(defined(FEATURE_MEDIA_EXTENDER) || defined(FEATURE_MEDIA_GATEWAY_CLIENT))*/
#endif /*_UPNPCLIENT_H_*/


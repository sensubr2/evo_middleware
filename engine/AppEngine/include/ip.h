/******************************************************************************
*			Copyright (c) 2006		 : NDS - News Digital Systems			  *
*																			  *
*			 P R O P R I E T A R Y		 C O N F I D E N T I A L			  *
*******************************************************************************
* The copyright of this document is vested in News Digital Systems Ltd. 	  *
* without whose prior written permission its contents must not be published,  *
* adapted or reproduced in any form or disclosed or issued to any third party.*
*******************************************************************************
*																			  *
*  Project Name 	   :  AppEngine 										  *
*  Task/Module Name    :  IP MANAGER                                          *
*  File Name		   :  IP.h                                                *
*  Author			   :  SHIV K							 				  *
*  Originated		   :													  *
*																			  *
*  Description		   :  Interface to deal with IP MANAGER 		          *
*					   :													  *
*																			  *
*******************************************************************************
*																			  *
*  Last Modification  (Ref. PVCS for Modification History)					  *
*  -------------------------------------------------------					  *
*  $Revision:   $$Author:   $$Date:    $ *
*																			  *
******************************************************************************/

#ifndef _IP_H_
#define _IP_H_

#ifndef _in_
#define _in_
#endif

#ifndef _out_
#define _out_
#endif

#ifndef _in_out_
#define _in_out_
#endif

/* OCT UPDATE EVENT */
#define NEW_OCT_UPDATE_EVENT_ACQUIRED	(0)
#define NEW_CONFIG_FILE_ACQUIRED		(0)

#define OIG_INVALID_REQUEST_TAG 0x00

/* callback for OCT EVENT UPDATE */
typedef void (*OCTEventHandler)(UBYTE notification_type, USHORT status);

typedef void (*ServerStatusHandler)(void *payload);

typedef enum _RETURN_PATH
{
    RETURN_PATH_BOTH_UNAVAILABLE = -1,
    RETURN_PATH_RS232 = 0,
    RETURN_PATH_CABLE =1,
    RETURN_PATH_PSTN = 3,
    RETURN_PATH_ETHERNET = 4,
    RETURN_PATH_ANY = 0XFF
} RETURN_PATH;

typedef struct
{
    USHORT request_tag;
    ULONG response_len;
    UBYTE response_data[EPGE_MAX_OIG_RESPONSE_BUFFER_SIZE];
    OIG_SERVER_REQUEST_STATUS  request_status;

}OIG_RESPONSE_BUFFER;

typedef struct
{
    ULONG url_handle;
    ULONG url_size;
} PL_AP_EV_MISC_CSDSC_SGW_URL_UPDATE;

/* callback for OIG REQUEST STATUS EVENT */
typedef void
    (*OIGRequestStatusEventHandler)(unsigned int request_status, USHORT request_tag);

typedef void
    (*PingRequestStatusHandler)(_in_ ULONG request_handle,
                           _in_ ULONG round_trip_time,
                           _in_ ULONG ping_status,
                           _in_ ULONG error_code);

typedef void
    (*NameResolutionRequestStatusHandler)(_in_ ULONG dns_status,
                            _in_ ULONG  request_handle);

typedef void (*RecoverNetworkStatusHandler) (ULONG status);

/*********************External Functions exposed*****************************/

/***************************************************************************/
/* Function:	 IP_RecoverOctServerInfo		     				   */
/*																		   */
/* Description:  Recovers all the element of nvram octserver slot data.	   */
/*																		   */
/* Returns: 															   */
/*	 OK 		 If successful											   */
/*	 ERROR		 otherwise. 											   */
/*																		   */
/*                                                                         */
/***************************************************************************/
STATUS IP_RecoverOctServerInfo(void);



/***************************************************************************/
/* Function:	 IPEvent_Handler		     				  			   */
/*																		   */
/* Description:  Main Handler for all the IP related events				   */
/*																		   */
/* Returns: 															   */
/*	 OK 		 If successful											   */
/*	 ERROR		 otherwise. 											   */
/*																		   */
/*                                                                         */
/***************************************************************************/
STATUS
    IPEvent_Handler (_in_ ULONG event, _in_ void* payload);


/***************************************************************************/
/* Function:	 ENGAPIIPOIGSendRequest		     				   		   */
/*																		   */
/* Description: 					   									   */
/*																		   */
/* Returns: 															   */
/*	 OK 		 If successful											   */
/*	 ERROR		 otherwise. 											   */
/*																		   */
/***************************************************************************/
STATUS
    ENGAPIIPOIGSendRequest( _in_ UBYTE* requestQuery, _in_ USHORT requestQueryLength,
						  _out_ USHORT* request_tag,_in_ OIG_SERVER_CONFIG_INFO* server_info );


/***************************************************************************/
/* Function:	 ENGAPIIPGetOIGResponseData		     				   	   */
/*																		   */
/* Description: 					   									   */
/*																		   */
/* Returns: 															   */
/*	 OK 		 If successful											   */
/*	 ERROR		 otherwise. 											   */
/*																		   */
/***************************************************************************/
STATUS
    ENGAPIIPGetOIGResponseData(_out_ PL_OIG_SERVER_REQUEST_STATUS* resp_data);


/***************************************************************************/
/* Function:	 ENGAPIIPOIGCancelRequest		     				   	   */
/*																		   */
/* Description:  Cancel the OIG request with request ID					   */
/*																		   */
/* Returns: 															   */
/*	 OK 		 If successful											   */
/*	 ERROR		 otherwise. 											   */
/*																		   */
/* Parameters:															   */
/* Request Tag to idtentify the OIG request Uniquely 					   */
/***************************************************************************/
STATUS
    ENGAPIIPOIGCancelRequest(_in_ USHORT request_tag);


/*****************************************************************************
*
* Function Name :   ENGAPIIPFreeOIGResponseData
* Description   :   A helper function used to free the OIG response buffer so
*                      that the next OIG querry can make use of this static
*                      buffer slot.
*
* Returns       :   OK    - on success
*                   ERROR - otherwise
*
*****************************************************************************/
STATUS
    ENGAPIIPFreeOIGResponseData(USHORT request_Tag);


/************************************************************************************************/
/* Function:        ENGAPIIPGetServerInfoList													*/
/*																								*/
/* Description:     Create the server info list for the give provision info type,				*/
/*																								*/
/* Returns:																						*/
/*   OK             on successful completion													*/
/*   ERROR          otherwise.																	*/
/*																								*/
/* Parameters:																					*/
/*                  PROVISION_INFORMATION           IN : server info .							*/
/*                  PROV_INFO_TYPE                  IN : provision info type (i.e server type)  */
/*                  OCT_SERVER_INFORMATION_LIST     OUT: the serverlist struct.					*/
/*																								*/
/************************************************************************************************/
STATUS
    ENGAPIIPGetServerInfoList( _in_ PROV_INFO_TYPE prov_info_type, _in_out_ PROVISION_INFORMATION* ip_provision_info,
                             _out_ OCT_SERVER_INFORMATION_LIST* oct_server_list);


/************************************************************************************************/
/* Function:        ENGAPIIPDestoryServerInfoList												*/
/*																								*/
/* Description:     Destory the server info list for the give provision info type,				*/
/*																								*/
/* Returns:																						*/
/*   OK             on successful completion													*/
/*   ERROR          otherwise.																	*/
/*																								*/
/* Parameters:																					*/
/*                  PROV_INFO_TYPE         IN : provision info type (i.e server type)			*/
/*																								*/
/************************************************************************************************/
STATUS
    ENGAPIIPDestoryServerInfoList(_in_ PROV_INFO_TYPE prov_info_type);

/***************************************************************************/
 /* Function:     ENGAPIIPGetIPDiagnostics                                  */
 /*                                                                         */
 /* Description:  Get the IP Diagnostics Information                        */
 /*               for the the Network Device Type                           */
 /* Returns:                                                                */
 /*   OK          If successful                                             */
 /*   ERROR       otherwise.                                                */
 /*                                                                         */
 /* Parameters:  DIAGNOSTIC_TYPE         IN :diagnostic type                */
 /*              DIAGNOSTIC_PARAMETER    OUT:diagnostic parameter           */
 /*              NW_DEV_TYPE             IN:network device type             */
 /* IPDIAGNOSTICS_INFORMATION* OUT IP Diagnostics Information data structure*/
 /***************************************************************************/
 STATUS
      ENGAPIIPGetIPDiagnostics( _in_ DIAGNOSTIC_TYPE diag_info_type,
                                           _out_ DIAGNOSTIC_PARAMETER* ipdiagnostics_info,_in_ NW_DEV_TYPE nw_dev_type);

/***************************************************************************/
/* Function:	 ENGAPIIPCreateIPAddressList		     				   */
/*																		   */
/* Description:  Get the IP Diagnostics Information	List of IP Address     */
/*               for the the Network Device Type                           */
/*																		   */
/* Returns: 															   */
/*	 OK 		 If successful											   */
/*	 ERROR		 otherwise. 											   */
/*																		   */
/* Parameters:IN: list_type  (List type being STBInet,DNS,DHCP etc)        */
/*            IN: interfact_type(ETH0,ETH1,cable or STB_IP_ADDRESS(default)*/
/*            IN: object_devicetype(ETHERNET, Wi-Fi or                     */
/*                                        IPDiagnostics.NW_DEV_TYPE_INVALID*/
/*            OUT: list_size                                               */
/* IPDIAGNOSTICS_INFORMATION* OUT IP Diagnostics Information data structure*/
/***************************************************************************/
STATUS
    ENGAPIIPCreateIPAddressList( _in_ USHORT list_type, _in_ USHORT interface_type,_out_ ULONG* list_size,_in_ NW_DEV_TYPE object_devicetype);

/***************************************************************************/
/* Function:	 ENGAPIIPRegisterOCTEventHandler		     			   */
/*																		   */
/* Description:  REgister OCT Listener									   */
/*																		   */
/* Parameters:															   */
/* OCTEventHandler OCT handler											   */
/***************************************************************************/
void
	ENGAPIIPRegisterOCTEventHandler(_in_ OCTEventHandler handler);

/***************************************************************************/
/* Function:	 ENGAPIIPRegisterOIGEventHandler		     			   */
/*																		   */
/* Description:  REgister OIG Listener									   */
/*																		   */
/* Parameters:															   */
/* OCTEventHandler OIG handler											   */
/***************************************************************************/
STATUS
	ENGAPIIPRegisterOIGEventHandler(_in_ OIGRequestStatusEventHandler handler);

STATUS
	ENGAPIIPGetIPProvisionInfo(_in_ PROV_INFO_TYPE prov_info_type , _out_ PROVISION_INFORMATION * ip_provision_info);
/*****************************************************************************
*
* Function Name 	:   ENGAPIIPSetIPProvisionInfo
* Description		:   set the provision information
*
* Returns       	:   STATUS OK		:Set the info successfully
*							   ERROR	:In case of NULL values
*****************************************************************************/
STATUS
ENGAPIIPSetIPProvisionInfo(_in_ PROV_INFO_TYPE prov_info_type , _out_ PROVISION_INFORMATION * ip_provision_info);

/*****************************************************************************
*
* Function Name 	:   ENGAPIIPPingRemoteHost
* Description		:   Pings the remote host
*
* Returns       	:   STATUS OK		:Ping request successfully posted
*							   ERROR:In case of NULL values
*****************************************************************************/
STATUS ENGAPIIPPingRemoteHost(_in_ const BYTE* remote_address,  _in_ USHORT  timeout,
                 _in_ USHORT max_retries, _in_ PINGFNCLBK ping_callback_fn, _out_ PING_HANDLE * ping_handle);

/*****************************************************************************
*
* Function Name 	:   ENGAPIIPSendPingRequest
* Description		:   sends the ping request.
*
* Returns       	:   STATUS OK		:Ping request is successful
*							   ERROR:In case of NULL values
*****************************************************************************/
STATUS ENGAPIIPSendPingRequest(_in_ const UBYTE* remote_address,
                         _in_ USHORT  timeout,
                         _in_ USHORT max_retries,
                         _out_ ULONG *ping_handle);


/*****************************************************************************
*
* Function Name 	:   ENGAPIIPSendPingRequestEx
* Description		:   sends the ping request to specific network device.
*
* Returns       	:   STATUS OK		:Ping request is successful
*							   ERROR:In case of NULL values
*****************************************************************************/
STATUS ENGAPIIPSendPingRequestEx(_in_ const UBYTE* remote_address,
                         _in_ USHORT  timeout,
                         _in_ USHORT max_retries,
                         _in_ NW_DEV_TYPE network_device_type,
                         _out_ ULONG *ping_handle);


/*****************************************************************************
*
* Function Name 	:   ENGAPIIPSendNameResolutionRequest
* Description		:   sends the name resolution request.
*
* Returns       	:   STATUS OK		:send request successfully posted
*							   ERROR:In case of NULL values
*****************************************************************************/
STATUS ENGAPIIPSendNameResolutionRequest(_in_ UBYTE* name,
                         _in_ ULONG request_type,
                         _in_ ULONG look_in_cache,
                         _out_ ULONG *request_handle);
/*****************************************************************************
*
* Function Name 	:   ENGAPIRegisterNameResolutionRequestHandler
* Description		:   Handler for Name resolution request.
*
* Returns       	:   void
*****************************************************************************/
void
    ENGAPIRegisterNameResolutionRequestHandler(_in_ NameResolutionRequestStatusHandler handler);

/*****************************************************************************
*
* Function Name 	:   ENGAPIRegisterPingRequestHandler
* Description		:   Handler for ping request
*
* Returns       	:   void
*****************************************************************************/
void
    ENGAPIRegisterPingRequestHandler(_in_ PingRequestStatusHandler handler);

STATUS
    ENGAPIIPGetIPAddressList( _in_ PROV_INFO_TYPE prov_info_type ,
                             _out_ PROVISION_INFORMATION *ip_provision_info);

void
	ENGAPIRegisterServerStatusHandler(_in_ ServerStatusHandler handler);

STATUS
    ENGAPIDestoryIPAddressList(_in_ PROV_INFO_TYPE prov_info_type);

/****************************************************************************************/
/* Function: IP_InitGlobals																	*/
/*																						*/
/* Description: Function To Initialize Unitialized global variables 									*/
/*			   																			*/
/* Returns: 																				*/
/*																						*/
/*Parameters: 																			*/
/*			 																			*/
/*****************************************************************************************/
void IP_InitGlobals(void);

STATUS
	IP_Initialize(void);

/****************************************************************************************/
/* Function		:	ENGAPIIPSetIPDiagErrorInfo		     								*/
/*																						*/
/* Description	:	Get the IP Diagnostics Error Information [Error Codes / Error Time]	*/
/*																						*/
/* Returns		: 																		*/
/*					OK 		 	If successful											*/
/*					ERROR		otherwise. 												*/
/*																						*/
/****************************************************************************************/
STATUS
    ENGAPIIPSetIPDiagErrorInfo( _in_ DIAG_ERROR_TYPE error_type,
                                _out_ DIAG_ERROR_INFO* error_info);

/************************************************************************************************/
/* Function		:	ENGAPIIPGetDiagErrorInfoList												*/
/*																								*/
/* Description	:   Create the diag error info list for the give error info type,				*/
/*																								*/
/* Returns		:																				*/
/*					OK             on successful completion										*/
/*   ERROR          otherwise.																	*/
/*																								*/
/* Parameters	:																				*/
/*                  DIAG_ERROR_TYPE          IN : diag error  info type							*/
/*                  DIAG_ERROR_INFO_LIST     OUT: the error info struct.						*/
/*																								*/
/************************************************************************************************/
STATUS
    ENGAPIIPGetDiagErrorInfoList( _in_ DIAG_ERROR_TYPE error_type ,
    							  _out_ DIAG_ERROR_INFO_LIST* error_info_list);

/************************************************************************************************/
/* Function		:	ENGAPIIPDestoryDiagErrorInfoList											*/
/*																								*/
/* Description	:   Destory the error info list for the											*/
/*																								*/
/* Returns		:																				*/
/*					OK            on successful completion										*/
/*					ERROR         otherwise.													*/
/*																								*/
/* Parameters	:																				*/
/*                  DIAG_ERROR_TYPE          IN : diag error  info type							*/
/*                  DIAG_ERROR_INFO_LIST         _in_out_ :  error_info_list					*/
/*																								*/
/************************************************************************************************/
STATUS
    ENGAPIIPDestoryDiagErrorInfoList(_in_ DIAG_ERROR_TYPE error_type ,
    										 _in_out_ DIAG_ERROR_INFO_LIST* error_info_list);

/************************************************************************************************/
/* Function		:	ENGAPIIPSetPASServerInformation											    */
/*																								*/
/* Description	:   Set the PAS server address and port number with MSP             			*/
/*																								*/
/* Returns		:																				*/
/*					OK            on successful completion										*/
/*					ERROR         otherwise.													*/
/*																								*/
/* Parameters	:	None																		*/
/*																								*/
/************************************************************************************************/

STATUS ENGAPIIPSetPASServerInformation(void);

/************************************************************************************************/
/* Function		:	ENGAPIIPSetSNTPServerInformation											*/
/*																								*/
/* Description	:   Fill the SNTPC_CONFIG structure and sets this value with core.				*/
/*																								*/
/* Returns		:																				*/
/*					OK            on successful completion										*/
/*					ERROR         otherwise.													*/
/*																								*/
/* Parameters	:	NONE																			*/
/*																								*/
/************************************************************************************************/

STATUS ENGAPIIPSetSNTPServerInformation(void);

/************************************************************************************************/
/* Function		:	ENGAPIIPSetSCGWServerInformation											*/
/*																								*/
/* Description	:   Read the secure gateway server info from NVRAM and sets this value with core.				*/
/*			    If not found in NVRAM then get from client and set to core.                                         	*/
/* Returns		:																				*/
/*					OK            on successful completion										*/
/*					ERROR         otherwise.													*/
/*																								*/
/* Parameters	:	NONE																			*/
/*																								*/
/************************************************************************************************/

STATUS ENGAPIIPSetSCGWServerInformation(void);

#ifdef FEATURE_VOICE_COMMAND
/************************************************************************************************/
/* Function		:	ENGAPIIPSetVCPWSServerInformation											*/
/*																								*/
/* Description	:   Read the vcpws server info from NVRAM and set this value with core.				*/
/*			    If not found in NVRAM then get from client and set to core.                                         	*/
/* Returns		:																				*/
/*					OK            on successful completion										*/
/*					ERROR         otherwise.													*/
/*																								*/
/* Parameters	:	NONE																			*/
/*																								*/
/************************************************************************************************/

STATUS ENGAPIIPSetVCPWSServerInformation(void);
#endif /*FEATURE_VOICE_COMMAND*/

#ifdef FEATURE_REMOTEDIAG_PANORAMA
/*****************************************************************************
* Function Name : ENGAPIIPSetRemoteDiagServersInfo
* Description   : Read the Remotediag servers info from NVRAM and sets this value with core
* Parameters    : NONE
* Returns       : STATUS
*****************************************************************************/
STATUS ENGAPIIPSetRemoteDiagServersInfo(void);

#endif


/*****************************************************************************
* Function Name : ENGAPIGetIPConnectionStatus
* Description   : Get the IP Connection status
* Parameters    : Out: pointer to ip_connection_status
* Returns       : STATUS
*****************************************************************************/
STATUS ENGAPIGetIPConnectionStatus( _out_ ULONG *ip_connection_status);

/*****************************************************************************
* Function Name : ENGAPIGetIPConnectionState
* Description   : Get the IP Connection state
* Parameters    : IN: interface type
*                 IN: device type
*                 Out: pointer to ip_connection_state
* Returns       : STATUS
*****************************************************************************/
STATUS ENGAPIGetIPConnectionState(_in_ ULONG interface_type, _in_ UBYTE device_type,
    _out_ ULONG *ip_connection_status);

/*****************************************************************************
* Function Name : ENGAPIGetMulticastAddress
* Description   : Get the Multicast Address.
* Parameters    : In: stream type and xConnection
                : Out: pointer to IPADDRESS_AND_PORT
* Returns       : STATUS
*****************************************************************************/
STATUS ENGAPIGetMulticastAddress(_in_ ULONG stream_type, _in_ ULONG connection_type,
                                _out_ IPADDRESS_AND_PORT *ip_address_and_port);

#ifdef FEATURE_ENABLE_ABR_SESSION_MANAGEMENT
/******************************************************************************
 *
 * Function Name :   IP_PRMSetServerInformation
 * Description      :   Function to set the PRM server information.
 * Parameters      :   None
 * Returns           :   None
 *
 *****************************************************************************/
void IP_PRMSetServerInformation(void);
#endif

#ifdef FEATURE_MULTIDRM_SUPPORT
/******************************************************************************
 *
 * Function Name :   IP_MDRMSetServerInformation
 * Description      :   Function to set the PRM server information.
 * Parameters      :   None
 * Returns           :   None
 *
 *****************************************************************************/
void IP_MDRMSetServerInformation(void);
#endif

#ifdef CSDS_SUPPORT_ENABLED
/*****************************************************************************
* Function Name : SetSecureGatewayURL
* Description   : to Set SecureGateway URL from csds
* Parameters    : url
* Returns       : None
*****************************************************************************/
void SetSecureGatewayURL(PL_AP_EV_MISC_CSDSC_SGW_URL_UPDATE *payload);
#endif /* CSDS_SUPPORT_ENABLED */

/*****************************************************************************
* Function Name : ENGAPIIPRecoverNetwork
* Description   : to reset the network 
* Parameters    : callback function
* Returns       : None
*****************************************************************************/

STATUS ENGAPIIPRecoverNetwork( RecoverNetworkStatusHandler recover_network_callback);

/*****************************************************************************
* Function Name : ENGAPIIPSetOCTServerInformationEx
* Description   : To set provisioning info with core component 
* Parameters    : server_type
* Returns       : OK                        Succes
*                 NOT_OK                    Error
*****************************************************************************/
STATUS ENGAPIIPSetOCTServerInformationEx(OCT_SERVER_TYPE server_type);

#endif /* _IP_H_ */

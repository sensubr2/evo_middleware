/*
    Copyright (c) BSKYB Limited 2008

    P R O P R I E T A R Y  & C O N F I D E N T I A L

    The copyright of this code and related documentation together with
    any other associated intellectual property rights are vested in
    BSKYB Limited and may not be used except in accordance with the terms
    of the licence that you have entered into with BSKYB Limited.
    Use of this material without an express licence from BSKYB Limited
    shall be an infringement of copyright and any other intellectual
    property rights that may be incorporated with this material.
*/
/**
 * @mainpage PPPD - point to point protocol development
 *
 * pppd Messages
 * This file exposes message formats and APIs to manipulates these messages 
 * between pppd server and pppd client.
 *  
 
 * @author Karim sayed 
 * @version 1.0.0 Draft A
 * @date 22/07/2008
 *
 * @modification history
 * @author dinesh M. Bhoyar
 * @version 1.1.0
 * @date 21/10/2008
 */

#ifndef PPPD_MESSAGES_H_
#define PPPD_MESSAGES_H_

#include <stdbool.h>
#include <pppd_api.h>
#include <ipc_client.h>
#include <ipc_common.h>
#include <ipc_server.h>
#include <systemitc_api.h>
#include <ssm_api_componentrecord.h>
#include <diag.h>

#define MAX_STRING_SIZE 64   /*!< @brief Macro specifing arry diamenssion*/
#define CHAT_STRING_SIZE 100 /*!< @brief Macro specifing buffer size for chat*/
#define MAX_LIST_NUMBER 20   /*!< @brief Macro specifing Lnegth of phone number*/

#define PPPD_MAJOR_VERSION   3U       /*!< @brief PPPD Major Version number  */
#define PPPD_MEDIUM_VERSION  0U        /*!< @brief PPPD Medium Version number */
#define PPPD_MINOR_VERSION   12U        /*!< @brief PPPD Minor Version number  */
#define PPPD_PATCH_VERSION   0U        /*!< @brief PPPD Patch Version number  */
#define PPPD_NAME    "PPPD"            /*!< @brief PPPD Component name        */
#define PPPD_DATE    __DATE__      /*!< @brief PPPD Release date          */
#define IPC_INTERFACE_NAME    "PPPD_CLIENT"       /*!< @brief IPC Interface name */

/** @brief macro to convert sec to msec  */
#define PPPD_SEC_MSEC 1000
 
#define PPPD_CREATE_VERSION_NUMBER(major, medium, minor, patch) ((uint16_t) ( (major) << 12 || (medium) << 8 || (minor)  << 4 || (patch)  << 0))
 
                        /*!< @brief Creates component version number */
 
#define PPPD_VERSION_NUMBER PPPD_CREATE_VERSION_NUMBER(PPPD_MAJOR_VERSION, PPPD_MEDIUM_VERSION, PPPD_MINOR_VERSION, PPPD_PATCH_VERSION)

/*!< @brief enumartion used by client (through messaging mechanism) to notify server thread 
 * for current status, ask for information or for event notification*/
typedef enum {
	PPPD_OPEN,				/*!< @brief Represents pppd OPEN state*/
	PPPD_CLOSE,				/*!< @brief Represents pppd CLOSE state*/
	PPPD_LINKDOWN,			/*!< @brief Represents pppd LINKDOWN state*/
	PPPD_SHUTDOWN,			/*!< @brief Represents pppd SHUTDOWN state*/
	PPPD_OPTIONS,			/*!< @brief Represents pppd OPTIONS state*/
	PPPD_ASYNC_ERROR,		/*!< @brief Represents pppd ASYNC error state*/
	PPPD_ASYNC_PROGRESS,	/*!< @brief Represents pppd ASYNC progress state*/
	PPPD_IPC_EVENT,			/*!< @brief Represents pppd IPC event state*/
	PPPD_ASYNC_CLOSE,		/*!< @brief Represents pppd ASYNC close state*/
	PPPD_OPEN_ABORTED,      /*!< @brief Represents pppd OPEN ABORTED state*/
	PPPD_REGISTER_CLIENT,   /*!< @brief Represents pppd REGISTER_CLIENT state*/
	PPPD_UNREGISTER_CLIENT,  /*!< @brief Represents pppd UNREGISTER_CLIENT state*/
	PPPD_NETWORK_CONFIGURATION_RESP  /*!< @brief Represents pppd Network configuration response */
}pppd_msg_type_e;

/*!< @brief Structure specifing chat specific information*/
typedef struct PPPD_ChatInfoTag{
	char ChatSeq[CHAT_STRING_SIZE]; /*!< @brief Buffer containing either chat script or chat sequence */
	bool     IsFilePath;            /*!< @brief boolean flag specifies whether to use chat script or not*/
}PPPD_ChatInfo;

/*!< @brief Structure specifing Dial specific information*/
typedef struct PPPD_DialNumInfoTag{
	uint32_t NbPhoneNumbers;                              /*!< @brief Variable specifies count of Phone numbers*/
	char     PhoneNumber[MAX_LIST_NUMBER][MAX_STRING_SIZE];/*!< @brief Array holding Phone number strings*/
	PPPD_DialType	 DialType;			 /*!< @brief Pulse or tone mode dialing. */
}PPPD_DialNumInfo;

/*!< @brief Structure specifing Authontication specific information*/
typedef struct PPPD_AuthInfoTag{
	char UserName[MAX_STRING_SIZE];   /*!< @brief Element holds username string*/
	char AusDomain[MAX_STRING_SIZE];	/*!< @brief PPPD appends AusDomain to user name. */
	char ChapSecrets[MAX_STRING_SIZE];/*!< @brief Element holds chapsecreats string*/
	char PapSecrets[MAX_STRING_SIZE]; /*!< @brief Element holds papsecrect string*/
	bool IsFilePath;                  /*!< @brief Element holds boolean value which specifies 
										whether to use chap/pap configuration from config file
										specified by ChapSecrets/PapSecrets element*/
}PPPD_AuthInfo;                       
                                      
/*!< @brief Structure hold client specific Configuration/Query information 
 * and used to send messeges to server*/
typedef struct PPPD_CLIENT_OpenMsgTag{
	pppd_msg_type_e type;             /*!< @brief Message type*/
	char TTYName[MAX_STRING_SIZE];    /*!< @brief Interface Device name*/
	PPPD_TTYConfiguration  ptTTYConf; /*!< @brief Interface Device configuration information*/
	PPPD_DialNumInfo NumList;         /*!< @brief Phone numbet list*/
	PPPD_AuthInfo AuthInfo;           /*!< @brief Authontication information*/
	PPPD_PPPConfiguration  ptPPPConf; /*!< @brief Pap configuration information*/
	PPPD_IPConfiguration   ptIPConf;  /*!< @brief IP specific information*/
	PPPD_AppConfiguration  ptAppConf; /*!< @brief Application configuration specific information*/
	uint32_t ptProgressCb;            /*!< @brief callback specific information(unused at server side) */
	PPPD_Baudrate minBaudRate;        /*!< @brief Minimum baud rate*/
	PPPD_Baudrate maxBaudRate;        /*!< @brief Maximum baud rate*/
	uint32_t timeout;                 /*!< @brief Timeout value for connection to establish*/ 
	PPPD_IfName interfaceName;        /*!< @brief Interface name Example:- ppp0*/
}PPPD_CLIENT_OpenMsg;

/*!< @brief Structure holds clients close message*/
typedef struct PPPD_CLIENT_CloseMsgTag{
	pppd_msg_type_e type;             /*!< @brief Message type*/
	PPPD_IfName interfaceName;        /*!< @brief Interface name Example:- ppp0*/
}PPPD_CLIENT_CloseMsg;

/*!< @brief Structure holds clients Link-Down message*/
typedef struct PPPD_CLIENT_LinkDownMsgTag{
	pppd_msg_type_e type;          /*!< @brief Message type*/
	struct bundle* bundle_info;    /*!< @brief Bundle information*/
	PPPD_IfName interfaceName;     /*!< @brief Interface name Example:- ppp0*/
	SYSTEM_STATUS ret_status;      /*!< @brief Status of link down operation*/
}PPPD_CLIENT_LinkDownMsg;

/*!< @brief Structure holds clients IPC Close message*/
typedef struct PPPD_CLIENT_IpcCloseMsgTag{
	pppd_msg_type_e type;                /*!< @brief Message type*/
	IPC_SERVER_ControlEvent	eventType;   /*!< @brief Evnet for Server IPC Control Listner */
	IPC_ConnectionHandle ipcConnHandle;  /*!< @brief Handle for IPC*/
	PPPD_IfName ifName;                  /*!< @brief Interface name Example:- ppp0*/
}PPPD_CLIENT_IpcEventMsg;

/*!< @brief Structure holds clients Options message*/
typedef struct PPPD_CLIENT_OptionsMsgTag{
	pppd_msg_type_e type;          /*!< @brief Message type*/
	PPPD_IfName interfaceName;     /*!< @brief Interface name Example:- ppp0*/
}PPPD_CLIENT_OptionsMsg;

/*!< @brief Structure holds clients Shutdown message*/
typedef struct PPPD_CLIENT_ShutdownMsgTag{
	pppd_msg_type_e type; /*!< @brief Message type*/
}PPPD_CLIENT_ShutdownMsg; 

/*!< @brief Structure holds clients registration message*/
typedef struct PPPD_CLIENT_RegisterClientMsgTag{
	pppd_msg_type_e type;          /*!< @brief Message type*/	
}PPPD_CLIENT_RegisterClientMsg;

/*!< @brief Structure holds clients unregistration message*/
typedef struct PPPD_CLIENT_UnRegisterClientMsgTag{
	pppd_msg_type_e type;          /*!< @brief Message type*/	
}PPPD_CLIENT_UnRegisterClientMsg;


/*!< @brief Union of Mesegges which PPPD client send to PPPD server */
typedef union PPPD_CLIENT_MsgTag{
	PPPD_CLIENT_OpenMsg ClientOpenMsg;         /*!< @brief Open Message*/
	PPPD_CLIENT_CloseMsg ClientCloseMsg;       /*!< @brief Close Message*/
	PPPD_CLIENT_LinkDownMsg ClientLinkDownMsg; /*!< @brief LinkDown Message*/
	PPPD_CLIENT_IpcEventMsg ClientIpcEventMsg; /*!< @brief IPC Event Message*/
	PPPD_CLIENT_OptionsMsg ClientOptionsMsg;   /*!< @brief Options Message*/
	PPPD_CLIENT_ShutdownMsg ClientShutdownMsg; /*!< @brief ShutDown Message*/
    PPPD_CLIENT_RegisterClientMsg ClientRegisterMsg; /*!< @brief RegisterCleint Message*/
    PPPD_CLIENT_UnRegisterClientMsg ClientUnRegisterMsg; /*!< @brief UnRegisterCleint Message*/
}PPPD_CLIENT_Msg;

/*!< @brief Structure holds Servers Open message acknowledgment*/
typedef struct PPPD_SERVER_OpenMsgTag{
	pppd_msg_type_e type;       /*!< @brief Message type*/
	PPPD_IfName interfaceName;  /*!< @brief Interface name Example:- ppp0*/
	SYSTEM_STATUS ret_status;   /*!< @brief Status of Open Message*/
}PPPD_SERVER_OpenMsg;

/*!< @brief Structure holds Servers Close message acknowledgment*/
typedef struct PPPD_SERVER_CloseMsgTag{
	pppd_msg_type_e type;       /*!< @brief Message type*/
	PPPD_IfName interfaceName;  /*!< @brief Interface name Example:- ppp0*/
	SYSTEM_STATUS ret_status;   /*!< @brief Status of Close*/
}PPPD_SERVER_CloseMsg;

/*!< @brief Structure holds Servers Options message acknowledgment*/
typedef struct PPPD_SERVER_OptionsMsgTag{
	pppd_msg_type_e type;                /*!< @brief Message type*/
	PPPD_IfName interfaceName;           /*!< @brief Interface name Example:- ppp0*/
	uint32_t MTU;                        /*!< @brief Maximum Trancefer Unit*/
	uint32_t MRU;                        /*!< @brief Maximum Receive Unit*/
	PPPD_AddressString localAddress;     /*!< @brief Local address*/
	PPPD_AddressString peerAddress;      /*!< @brief Peer Address*/
	PPPD_AddressString defaultGateway;   /*!< @brief Gateway*/
	PPPD_AddressString primaryDNS;       /*!< @brief Primary DNS*/
	PPPD_AddressString secondaryDNS;     /*!< @brief Secondary DNS*/
	SYSTEM_STATUS ret_status;            /*!< @brief Sattus of Options Message*/
}PPPD_SERVER_OptionsMsg;

/*!< @brief Structure holds Servers RegisterClient message acknowledgment*/
typedef struct PPPD_SERVER_RegisterClientMsgTag{
	pppd_msg_type_e type;               /*!< @brief Message type*/
	PPPD_ClientHandle handle;           /*!< @brief Client handle */
	SYSTEM_STATUS ret_status;           /*!< @brief Status of Close*/
}PPPD_SERVER_RegisterClientMsg;


/*!< @brief Structure holds PPPD_SERVER_XnetResponseMsgTag message */
typedef struct PPPD_SERVER_XnetResponseMsgTag{
	pppd_msg_type_e type;               /*!< @brief Message type*/
	PPPD_ClientHandle handle;           /*!< @brief Client handle */
    PPPD_NetworkConfiguration *xnet_configuration; /*!< @brief PPPD_NetworkConfiguration*/
    uint32_t num_configuration;         /*!< @brief num_configuration*/
	SYSTEM_STATUS ret_status;           /*!< @brief Status of Close*/
}PPPD_SERVER_XnetResponseMsg;


/*!< @brief Structure holds Servers Async Error Notification message */
typedef struct PPPD_SERVER_AsyncErrorMsgTag{
	pppd_msg_type_e type;          /*!< @brief Message type*/
	PPPD_IfName interfaceName;     /*!< @brief Interface name Example:- ppp0*/
	SYSTEM_STATUS error_code;      /*!< @brief Status of Asynchronous Close Error*/
}PPPD_SERVER_AsyncErrorMsg;

/*!< @brief Structure holds Servers Async State Notification message */
typedef struct PPPD_SERVER_AsyncStateMsgTag{
	pppd_msg_type_e type;          /*!< @brief Message type*/
	PPPD_IfName interfaceName;     /*!< @brief Interface name Example:- ppp0*/
	uint32_t ptprogressCb;         /*!< @brief Progress Callback*/
	PPPD_State currentState;       /*!< @brief Current state of PPPD server*/
}PPPD_SERVER_AsyncStateMsg;

/*!< @brief Union holds Servers acknowledgment/Status message*/
typedef union PPPD_SERVER_MsgTag{
	PPPD_SERVER_OpenMsg ServerOpenMsg;                /*!< @brief Acknowledgment for Open request */
	PPPD_SERVER_CloseMsg ServerCloseMsg;              /*!< @brief Acknowledgment for Close request*/
	PPPD_SERVER_OptionsMsg ServerOptionsMsg;          /*!< @brief Acknowledgment for Options request*/
	PPPD_SERVER_AsyncStateMsg ServerAsyncStateMsg;    /*!< @brief Acknowledgment for Async State */
	PPPD_SERVER_AsyncErrorMsg ServerAsyncErrorMsg;    /*!< @brief Acknowledgment for Async Error */
    PPPD_SERVER_RegisterClientMsg ServerRegisterClientMsg;  /*!< @brief Acknowledgment for RegisterClient */
    PPPD_SERVER_RegisterClientMsg ServerUnRegisterClientMsg;  /*!< @brief Acknowledgment for UnRegisterClient */
    PPPD_SERVER_XnetResponseMsg ServerXnetResponseMsg;   /*!< @brief XNET setting Response */
}PPPD_SERVER_Msg;

typedef struct
{
    PPPD_ClientHandle handle;          
    PPPD_XNET_NOTIFIER  notifyCallback;
    void* user_context;
}PPPD_callBackEntry_t;

extern PPPD_callBackEntry_t g_PPPD_Server_CallBackEntry;

#endif /* PPPD_MESSAGES_H_ */

/* ICD RULE - must have final whitespace at end of header (and source files) */

/*
 * Copyright (c) NDS Limited 2012
 *  
 *  P R O P R I E T A R Y & C O N F I D E N T I A L
 *   
 *   The copyright of this code and related documentation together with
 *   any other associated intellectual property rights are vested in
 *   NDS Limited and may not be used except in accordance with the terms
 *   of the licence that you have entered into with NDS Limited.
 *   Use of this material without an express licence from NDS Limited
 *   shall be an infringement of copyright and any other intellectual
 *   property rights that may be incorporated with this material.
 *   */

#ifndef XCL_H_
#define XCL_H_

#ifdef __cplusplus
extern "C" {
#endif

#include <stdbool.h>
#include <system_common.h>



/***************************************
 * Status and return value declaration 
 ***************************************/
#define XCL_STATUS_OK 				    		SYSTEM_MAKE_COMPONENT_STATUS( RNC_COMP_ID, 20, SEVERITY_NONE,   0 )
#define XCL_STATUS_ERR 				      		SYSTEM_MAKE_COMPONENT_STATUS( RNC_COMP_ID, 20, SEVERITY_SEVERE, 1 )
#define XCL_STATUS_NOT_INITIALIZED 	      		SYSTEM_MAKE_COMPONENT_STATUS( RNC_COMP_ID, 20, SEVERITY_SEVERE, 2 )
#define XCL_STATUS_MAX_HANDLERS_LIMIT   		SYSTEM_MAKE_COMPONENT_STATUS( RNC_COMP_ID, 20, SEVERITY_SEVERE, 3 )
#define XCL_STATUS_ERR_XMPP_CREATE_CONTEXT 		SYSTEM_MAKE_COMPONENT_STATUS( RNC_COMP_ID, 20, SEVERITY_SEVERE, 4 )
#define XCL_STATUS_ERR_XMPP_CREATE_CONNECTION 	SYSTEM_MAKE_COMPONENT_STATUS( RNC_COMP_ID, 20, SEVERITY_SEVERE, 5 )
#define XCL_STATUS_ERR_MEMORY				 	SYSTEM_MAKE_COMPONENT_STATUS( RNC_COMP_ID, 20, SEVERITY_SEVERE, 6 )
#define XCL_STATUS_ERR_INVALID_HANDLE			SYSTEM_MAKE_COMPONENT_STATUS( RNC_COMP_ID, 20, SEVERITY_SEVERE, 7 )


typedef enum XCL_ConnectionStatusTag
{
	XCL_Connection_UNDEF,
	XCL_Connection_Connected,				/* The server connection established */
	XCL_Connection_ConnectionFailed,		/* The connection attempting to the server failed */
	XCL_Connection_Disconnected,			/* The active connection with the server was dropped either by communication or stream error */
	XCL_Connection_LastValue
} XCL_ConnectionStatus;

typedef enum XCL_MessageTypeTag
{
	XCL_MessageType_UNDEF = 0,
	XCL_MessageType_Simple,					/* Simple message stanza */
	XCL_MessageType_PubSub,					/* PubSub event message stanza */
	XCL_MessageType_LastValue
} XCL_MessageType;


/*
 * Struct to hold a message filter information, to be used by the
 * XCL_RegisterMessageCallback function.
 *
 * Each member that initial with NULL will be ignore.
 *
 *
 * see XCL_RegisterMessageCallback for more information.
 *
 **/
typedef struct XCL_MessageFilter_Tag
{
	XCL_MessageType messageType;			/* Message type to be filter - see the enum declaration for more inforamtion */
	const char *ns;							/* xmlns filtering */
	const char *from;						/* Filter by message from */
	const char *to;							/* Filter by message to */
	const char *nodeId;						/* Filter by pubsub message node */
} XCL_MessageFilter;

/* 
 * Struct to hold message information to pass to a registered callback.
 * See XCL_RegisterMessageCallback for more detail.
 *
 **/
typedef struct XCL_MessageTag 
{
	char *payload;							/* The payload of the required filter */
	size_t len;								/* The length of the payload */
} XCL_Message;

typedef struct _XCL_Conn XCL_Conn;
typedef XCL_Conn* XCL_CONN_HANDLE;
#define XCL_CONN_HANDLE_INVALID 	NULL

/* Callback type definition for connection status changed events */
typedef void (*XCL_ConnectionStatusChange_CB)( XCL_ConnectionStatus conn_status, uint32_t userdata );

/* Callback type definition for registered message handler */
typedef void (*XCL_MessageListner_CB)( XCL_Message *message, uint32_t userdata );

#define MAX_ONLINE_USER_LIST_SIZE   (25)

typedef struct _XCL_ONLINE_USER_LIST
{
    char* login_id[MAX_ONLINE_USER_LIST_SIZE];
    size_t size;
} XCL_ONLINE_USER_LIST;

typedef void (* XCL_ONLINE_USER_LIST_RESPONSE_CB )(XCL_ONLINE_USER_LIST *list);

/**
 * Public function Interface
 **/

/*===========================================================================*/
/**  @brief XCL initalization method 
  *
  *  Request the RNC component to enter the specified run level.
  *
  *
  *  @retval XCL_STATUS_OK if successful.
  *  @retval 
  *
  *  
  */
/*===========================================================================*/
SYSTEM_STATUS XCL_init( void );
SYSTEM_STATUS XCL_term( void );



void XCL_RegisterConnectionStatusChangeListner( XCL_CONN_HANDLE conn, XCL_ConnectionStatusChange_CB conn_cb, uint32_t userdata );

XCL_CONN_HANDLE XCL_CreateConn( void );

SYSTEM_STATUS XCL_ReleaseConn( XCL_CONN_HANDLE conn );






/*
 * @brief Initiate the login process, this function will return immediately
 * and the connection process will be handle async.
 * upon successful or failure the callback registered by
 * XCL_RegisterConnectionStatusChangeListner will be called.
 *
 * NOTE: The string should be available only while call the function, after the function return all strings can be free.
 * conn     - A connection object created prevoiusly with XCL_CreateConn
 * jid 		- client's bare JID  (<localpart@domainpart>)  without resource part
 * password - the password for the user
 * resource - the resource part of the full JID (<loaclpart@domainpart>/resource)
 * server   - Hostname or IP of the XMPP server
 * port     - the port or the server
 * ssl_required - ssl required parametr
 *
 * Return Values:
 * XCL_STATUS_OK  			  - The connection request initiate successfully
 * XCL_STATUS_NOT_INITIALIZED - The module not initiate
 * XCL_STATUS_ERR 			  - In any failure
 * */
SYSTEM_STATUS XCL_login( XCL_CONN_HANDLE conn, const char *jid, const char* password, const char *resource, const char *server, int port, bool ssl_required );


/*
 * @brief Initiate the logout process, this function will return immediately
 * and the disconnection process will be handle async.
 * upon successful or failure the callback registered by
 * XCL_RegisterConnectionStatusChangeListner will be called.
 *
 * conn     - A connection object created prevoiusly with XCL_CreateConn
 * 
 * Return Values:
 * XCL_STATUS_OK  			  - The logout request initiate successfully
 * */
SYSTEM_STATUS XCL_logout( XCL_CONN_HANDLE conn );

/*
 * @brief Register a message callback
 *
 * NOTE: The string and filter should be available only while calling the function, after the function return all strings can be free.
 * conn     - A connection object created prevoiusly with XCL_CreateConn
 * message_listner_cb - A pointer to function to be called upon a message received
 * filter 			  - A pointer to XCL_MessageFilter that hold the message filter information
 * userdata           - A data to be passed to the callback function
 *
 * NOTE: For messages supported see the implementation 
 *
 * Return Values:
 * XCL_STATUS_OK  			     - The connection request initiate successfully
 * XCL_STATUS_NOT_INITIALIZED    - The module not initiate
 * XCL_STATUS_MAX_HANDLERS_LIMIT - The max handler limit reached
 * XCL_STATUS_ERR 			     - In any failure
 * */
SYSTEM_STATUS XCL_RegisterMessageCallback( XCL_CONN_HANDLE conn, XCL_MessageListner_CB message_listner_cb, XCL_MessageFilter *filter, uint32_t userdata );


SYSTEM_STATUS XCL_SendMessage(XCL_CONN_HANDLE conn, const char *toJid, const char *toResource, const char* payload);

SYSTEM_STATUS XCL_RequestOnlineUserList(XCL_CONN_HANDLE conn, const char *toJid);

SYSTEM_STATUS XCL_RegisterOnlineUserListResponseListener(XCL_ONLINE_USER_LIST_RESPONSE_CB callback);
/* For fixing Warning Type - [-Wmissing-prototypes] */
#ifdef ENABLE_LP64_SUPPORT
SYSTEM_STATUS XCL_CreatePubsubNode(XCL_CONN_HANDLE conn, const char *toJid, const char* nodeName);

SYSTEM_STATUS XCL_SubscribePubsubNode(XCL_CONN_HANDLE conn, const char *toJid, const char* nodeName);

SYSTEM_STATUS XCL_PublishPubsubNode(XCL_CONN_HANDLE conn, const char *toJid, const char* nodeName, const char *ns_name, const char *ns_URL, const char *stanzaName, const char *stanzaText);
#endif
#ifdef __cplusplus
}
#endif

#endif /* #ifndef XCL_H_ */
 

/* ***** RPIO.H - Return path i/o library Prototypes ***** */
/* All functions and data types in this file are intended to support
 verifier callback functionality */

#ifndef H_RPIO
#define H_RPIO

/* Connection types */
#define RP_DIALUP		0
#define RP_CABLE		1
#define RP_SAT			2

/* protocol types */
#define RP_RAW			0
#define RP_HTTP			1
#define RP_HTTPS		2
#define RP_TCP			3
#define RP_UDP			4
#define RP_TCP_UDP		5
#define RP_PPP			6
#define RP_PPTP			7

/* authentication types */
#define RP_NO_AUTHENTICATION	0
#define RP_PAP			1
#define RP_UNICHAP_MD5_STB	2
#define RP_UNICHAP_MD5_CAM	3
#define RP_BICHAP_MD5_STB	4
#define RP_BICHAP_MD5_CAM	5
#define RP_FS_AUTHENTICATE	6

/* transport signature types */
#define RP_NO_SIGNATURE		0
#define RP_MD5			1
#define RP_FS_SIGNATURE		2

/* encryption types */
#define RP_NO_ENCRYPTION	0
#define RP_RC4			1
#define RP_DES			2

/* event types */
#define RP_EVENT_CONNECT_COMPLETE	1
#define RP_EVENT_CONNECT_FAIL		2
#define RP_EVENT_SEND_COMPLETE		3
#define RP_EVENT_SEND_FAIL		4
#define RP_EVENT_RECEIVE_COMPLETE	5
#define RP_EVENT_RECEIVE_FAIL		6
#define RP_EVENT_DISCONNECT_COMPLETE	7
#define RP_EVENT_DISCONNECT_FAIL	8
#define RP_EVENT_CONNECTION_LOST	9


typedef struct {
NDS_BYTE authentication;
NDS_BYTE signature;
NDS_BYTE encryption;
} RPSECURITY;


typedef struct {
NDS_BYTE *phone_no;
void *login_script;
char *username;
char *password;	
char *host_server;
char *targetapp;
}RPCONNECTPARAMS;

/* FUTURE: Functions will be non-blocking */
NDS_STATUS ReturnPath_Connect (NDS_ULONG * connection, NDS_BYTE connect_type, NDS_BYTE protocol_type, RPCONNECTPARAMS * params, RPSECURITY * security);
NDS_STATUS ReturnPath_Send (NDS_ULONG connection, NDS_BYTE * send_data, NDS_USHORT * length);
NDS_STATUS ReturnPath_Receive (NDS_ULONG connection, NDS_BYTE * receive_data,	NDS_USHORT * length, NDS_USHORT timeout);
NDS_STATUS ReturnPath_Disconnect(NDS_ULONG connection);

/* Called by core  if the connection is lost 
     FUTURE: also upon completion of previous operation */
NDS_STATUS ReturnPath_Notify(NDS_ULONG connection, NDS_BYTE event, NDS_ULONG descriptor);		


/* The return codes used internally by the callback module */
enum {
CB_CARRIER_DROPED_WITHOUT_DATA = 1,
CB_CARRIER_DROPED,
CB_TIMEOUT_EXCEEDED,
CB_FRAIMING_ERROR,
CB_INVALID_PACKET,
CB_INVALID_LRC,
CB_INSUFFICIENT_PACKETS,
CB_ACC_BUFFER_OVERFLOW,
CB_MODEM_ACCESS_ERROR,
CB_MODEM_RESET_ERROR,
CB_MODEM_NO_CARRIER,
CB_MODEM_NO_DIALTONE,
CB_MODEM_BUSY,
CB_MODEM_NO_ANSWER,
CB_MODEM_DIAL_ERROR,
CB_LOGIN_FAIL,
CB_SEND_DATA_FAILURE,
CB_GENERAL_ERROR,
/* extended callback errors */
CB_INVALID_HANDLE,
CB_INVALID_PROTOCOL,
CB_LINK_INVALID,
CB_LINK_IN_USE,
CB_LINK_UNREGISTERED,
CB_LINK_DOWN,
CB_SECURITY,
CB_PROTOCOL_ERROR,
CB_HW_FAILURE,
CB_SOCKET_INVALID,
CB_SOCKET_IN_USE,
CB_SOCKET_CONNECT_FAIL,
CB_WRONG_STATE,
CB_RECEIVE_DATA_FAILURE
};


#endif

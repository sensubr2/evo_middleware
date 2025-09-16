/********************************************************************************
*
*  N3T002.H File
*  -----------
*  Return path API header file.
*  All functions and data types in this file are intended to support
*  Verifier callback functionality
*
**********************************************************************************/

#ifndef H_N3T002
#define H_N3T002

/* Connection types */
#define RP_DIALUP					0
#define RP_CABLE					1

/* protocol types */
#define RP_RAW						0
#define RP_HTTP						1
#define RP_TCP						2
#define RP_UDP						3

/* authentication types */
#define RP_NO_AUTHENTICATION		0
#define RP_PAP			1

/* transport signature types */
#define RP_NO_SIGNATURE				0

/* encryption types */
#define RP_NO_ENCRYPTION			0

/* event types */
#define RP_EVENT_CONNECTION_LOST	1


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


/* Functions Prototypes */
/* -------------------- */
NDS_STATUS ReturnPath_Connect (NDS_ULONG * connection, NDS_BYTE connect_type, NDS_BYTE protocol_type, RPCONNECTPARAMS * params, RPSECURITY * security);
NDS_STATUS ReturnPath_Send (NDS_ULONG connection, NDS_BYTE * send_data, NDS_USHORT * length);
NDS_STATUS ReturnPath_Receive (NDS_ULONG connection, NDS_BYTE * receive_data,	NDS_USHORT * length, NDS_USHORT timeout);
NDS_STATUS ReturnPath_Disconnect(NDS_ULONG connection);

/* Called by core  if the connection is lost */
NDS_STATUS ReturnPath_Notify(NDS_ULONG connection, NDS_BYTE event, NDS_ULONG descriptor);


/* Return Codes */
enum {
CB_STATUS_OK = 0,
CB_STATUS_FAIL,
CB_CARRIER_DROPED_WITHOUT_DATA,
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

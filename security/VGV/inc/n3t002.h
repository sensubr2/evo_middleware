/********************************************************************************
*
*  N3T002.H File
*  -----------
*  Return path - VERN3-API-002 header file.
*  All functions and data types in this file are intended to support
*  Verifier callback functionality
*
**********************************************************************************/

#ifndef H_N3T002
#define H_N3T002

#ifdef __cplusplus
extern "C" {
#endif

/* Connection types */
#define RP_DIALUP                   0
#define RP_CABLE                    1
#define RP_ETHERNET                 2
#define RP_ETHERNET_DIALUP          3
#define RP_CELLULAR_GENERIC         4
#define RP_MAX_CONNECTION_MEDIA_TYPES  5

/* protocol types */
typedef enum{
	RP_RAW,
	RP_HTTP,
	RP_TCP,
	RP_UDP,

	RP_MAX_COMMUNICATION_TYPES  /* THIS VALUE MUST BE LAST IN ENUM */
}COMMUNICATION_TYPES;

/* authentication types */
#define RP_NO_AUTHENTICATION		0
#define RP_PAP			1
#define RP_SGW                      2
#define RP_VGDRM_AUTHENTICATION  3

/* transport signature types */
#define RP_NO_SIGNATURE				0

/* encryption types */
#define RP_NO_ENCRYPTION			0

/* event types */
#define RP_EVENT_CONNECTION_LOST	1


typedef struct __RPSECURITY
{
NDS_BYTE authentication;
NDS_BYTE signature;
NDS_BYTE encryption;
} RPSECURITY;


typedef struct __RPCONNECTPARAMS
{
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

/* This function is obsolete, isn't present in VERN3-API-002 and kept here only because of need to maintain backward compatibility */
NDS_STATUS CheckIfPhoneLineIsConnected ( void );


/* Return Codes */
typedef enum {
   CB_STATUS_OK = 0,
   CB_STATUS_FAIL,
   CB_CARRIER_DROPED_WITHOUT_DATA, /* deprecated - kept for backward compatibility only */
   CB_CARRIER_DROPED,              /* deprecated - kept for backward compatibility only */
   CB_TIMEOUT_EXCEEDED,
   CB_FRAIMING_ERROR,              /* deprecated - kept for backward compatibility only */
   CB_INVALID_PACKET,              /* deprecated - kept for backward compatibility only */
   CB_INVALID_LRC,                 /* deprecated - kept for backward compatibility only */
   CB_INSUFFICIENT_PACKETS,        /* deprecated - kept for backward compatibility only */
   CB_ACC_BUFFER_OVERFLOW,         /* deprecated - kept for backward compatibility only */

   CB_MODEM_ACCESS_ERROR,
   CB_MODEM_RESET_ERROR,
   CB_MODEM_NO_CARRIER,
   CB_MODEM_NO_DIALTONE,
   CB_MODEM_BUSY,
   CB_MODEM_NO_ANSWER,
   CB_MODEM_DIAL_ERROR,
   CB_LOGIN_FAIL,                  /* deprecated - kept for backward compatibility only */
   CB_SEND_DATA_FAILURE,           /* deprecated - kept for backward compatibility only */
   CB_GENERAL_ERROR,               /* deprecated - kept for backward compatibility only */

   /* extended callback errors */
   CB_INVALID_HANDLE,
   CB_INVALID_PROTOCOL,
   CB_LINK_INVALID,
   CB_LINK_IN_USE,
   CB_LINK_UNREGISTERED,           /* deprecated - kept for backward compatibility only */
   CB_LINK_DOWN,                   /* deprecated - kept for backward compatibility only */
   CB_SECURITY,                    /* deprecated - kept for backward compatibility only */
   CB_PROTOCOL_ERROR,
   CB_HW_FAILURE,                  /* deprecated - kept for backward compatibility only */
   CB_SOCKET_INVALID,

   CB_SOCKET_IN_USE,
   CB_SOCKET_CONNECT_FAIL,
   CB_WRONG_STATE,                 /* deprecated - kept for backward compatibility only */
   CB_RECEIVE_DATA_FAILURE,        /* deprecated - kept for backward compatibility only */
   CB_PHONE_LINE_NOT_CONNECTED     /* deprecated - kept for backward compatibility only */
}
N3T002_STAT_E;

#if (N3T002_API_VERSION >= 5)

/* Two following functions are defined starting from version 5 of N3-T002 API */

/* This function replaces obsolete CheckIfPhoneLineIsConnected;
 * "media_type" input parameter takes values from the "Connection types" listed above;
 * returns STATUS_OK if corresponding connection is physically available, or STATUS_FAIL otherwise */
NDS_STATUS ReturnPath_CheckConnectionAbility ( NDS_UBYTE media_type );

/* This function extends ReturnPath_CheckConnectionAbility;
 * "media_type" input parameter takes values from the "Connection types" listed above;
 * "interface_inx" can be used is there are more that one connection of the same type; by default is 0;
 * "
n3t002_stat" is output parameter; can take any value listed above in the definition of N3T002_STAT_E enumerator type;
 * returns STATUS_OK, unless media_type or interface_inx are unknown - then, returns STATUS_FAIL */
NDS_STATUS ReturnPath_GetConnectionStatus ( NDS_UBYTE media_type, NDS_UBYTE interface_inx, N3T002_STAT_E *n3t002_stat);

#endif


#ifdef __cplusplus
}
#endif

#endif

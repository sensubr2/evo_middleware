/******************************************************************************
*
*  NSS.H
*  -----
*  NDS Secure Socket Layer Interface
*
*  Author :     Arie Haenel
*  Originated:  24/02/02
*  Description: Provides NDS Core Middleware HTTP layer with a secure (signed
*               and encrypted) socket services
*
*******************************************************************************/

#ifndef NDS_NSS_H
#define NDS_NSS_H

#ifdef __cplusplus
extern "C" {
#endif

/* -------------------------------------------------------------------------- */

#ifndef NSS_LIB_API
#define NSS_LIB_API
#endif

#ifndef NSS_NEW_INTERFACE /* if new NSS interface defined */

#ifdef _WINSOCKAPI_
typedef unsigned char byte;
typedef char *PFCHAR;
typedef const struct sockaddr *PCSOCKADDR;
typedef const char *PFCCHAR;
typedef struct fd_set *PFDSET;
#endif

#ifndef PCTIMEVAL
#define PCTIMEVAL const struct timeval*
#endif

/* ----------------------- Define NSS socket data type ---------------------- */

typedef int *NSS_SOCKET;

/* ----------------------- NSS Service Routines ----------------------------- */

NSS_LIB_API NSS_SOCKET NSS_Socket (int family, int type, int protocol);

NSS_LIB_API int NSS_Connect     (NSS_SOCKET sec_s, PCSOCKADDR sockaddress, int namelen);
NSS_LIB_API int NSS_Recv        (NSS_SOCKET sec_s, PFCHAR buf, int len, int flags);
NSS_LIB_API int NSS_Send        (NSS_SOCKET sec_s, PFCCHAR buffer, int bufflen, int flags);
NSS_LIB_API int NSS_CloseSocket (NSS_SOCKET sec_s);

NSS_LIB_API int NSS_Select (int fd, PFDSET fread, PFDSET fwrite,
                                    PFDSET fexception, PCTIMEVAL timeout);

NSS_LIB_API int NSS_SetSecurityMode (unsigned char *security_blob);

NSS_LIB_API int NSS_IoctlSocket (NSS_SOCKET sec_s, long cmd, unsigned long *arg);
NSS_LIB_API int NSS_SetSockOpt  (NSS_SOCKET sec_s, int level, int option_name,
                                                   const char *option_value, int option_len);
NSS_LIB_API int NSS_GetSockOpt  (NSS_SOCKET sec_s, int level, int option_name,
                                                   char *option_value, int *option_len);

NSS_LIB_API int NSS_FdClr     (NSS_SOCKET sec_s, PFDSET set);
NSS_LIB_API int NSS_FdSet     (NSS_SOCKET sec_s, PFDSET set);
NSS_LIB_API int NSS_FdIsSet   (NSS_SOCKET sec_s, PFDSET set);
NSS_LIB_API int NSS_FdZero    (PFDSET set);

NSS_LIB_API unsigned long NSS_XnGetLastError (void);

#else /* if new NSS interface defined */

#ifndef CFG_NSS_Max_Sockets
#define CFG_NSS_Max_Sockets 1
#endif

#ifndef CFG_HTTP_PAYLOAD_MAX_LENGTH
#define CFG_HTTP_PAYLOAD_MAX_LENGTH 100
#endif

#define SOCKET int             /* For the first iteration (pass through) only */

#ifdef _WINSOCKAPI_
typedef char *PFCHAR;
typedef const struct sockaddr *PCSOCKADDR;
typedef const char *PFCCHAR;
typedef struct fd_set *PFDSET;
#endif

#ifndef PCTIMEVAL
#define PCTIMEVAL const struct timeval*
#endif

#ifdef _WINSOCKAPI_
typedef unsigned char byte;
#endif

/* ---------------------- Define macros ------------------------------------- */

#define NSS_htons(s) htons(s)
#define NSS_gethostbyname(name) gethostbyname(name)

#define NSS_ioctlsocket(PNSS_SOCKET,cmd,arg) ioctlsocket(PNSS_SOCKET->s,cmd,arg)
#define NSS_setsockopt(PNSS_SOCKET,level,opname,opvalue,oplen) setsockopt(PNSS_SOCKET->s,level,opname,opvalue,oplen)
#define NSS_getsockopt(PNSS_SOCKET,level,opname,opvalue,oplen) getsockopt(PNSS_SOCKET->s,level,opname,opvalue,oplen)

#define RTIP_error(l) l & 0x0000FFFF
#define NSS_error(l)  l >> 16

#define NSS_FD_CLR(PNSS_SOCKET, set)   FD_CLR(PNSS_SOCKET->s,set)
#define NSS_FD_SET(PNSS_SOCKET, set)   FD_SET(PNSS_SOCKET->s,set)     /* RMAC */
#define NSS_FD_ZERO(set)               FD_ZERO(set)
#define NSS_FD_ISSET(PNSS_SOCKET, set) FD_ISSET(PNSS_SOCKET->s,set)

/* --------------------- Define NSS data structures ------------------------- */

typedef enum NSS_SESSION_STATUS
{
	NSS_STAT_CLOSED = 0,
	NSS_STAT_OPEN,
	NSS_STAT_FAILED
};

struct ICH_RESP_PACKET
{
	byte Version;
	byte SmartCardID[4];
	byte SessionNumber[4];
	byte SignatureType;
	byte Signature[8];
	byte EncryptionType;
	short Length;
	byte BytesAcquired[2];
	byte RequestCounter[4];
	unsigned short PacketCounter;
	unsigned short TotalPacketCounter;
	byte EncPad[4];
	byte RecvBuffer[CFG_HTTP_PAYLOAD_MAX_LENGTH];
	int RemainingBytes;
	int ToRecvAddr;   /* offset of the next recv part to be sent to by NSS_recv
	                     to the HTTPTask */
};

struct NSS_ICH_SESSION
{
	byte SmartCardID[4];
	byte SecretSetNumber;
	byte SessionNumber[4];
	int SessionHandle;
	byte CAS_ID[2];
	byte STB_Challenge[16];
	byte STB_Challenge_Answer[16];
	byte AUS_Challenge[16];
	byte AUS_Challenge_Answer[16];
	byte STB_ID[4];
	byte SignatureType;
	byte EncryptionType;
	enum NSS_SESSION_STATUS MyStatus;
	struct ICH_RESP_PACKET MyRespPacket;
    char CaSessionInfo[128];
	SOCKET s;
};

typedef struct NSS_ICH_SESSION *NSS_SOCKET;

/* --------------------- Functions exported by NSS -------------------------- */

NSS_LIB_API NSS_SOCKET NSS_socket (int family, int type, int protocol);

NSS_LIB_API int NSS_recv        (NSS_SOCKET s, PFCHAR buf, int len, int flags);
NSS_LIB_API int NSS_connect     (NSS_SOCKET s, PCSOCKADDR sockaddress, int namelen);
NSS_LIB_API int NSS_send        (NSS_SOCKET s, PFCCHAR buffer, int bufflen, int flags);
NSS_LIB_API int NSS_closesocket (NSS_SOCKET s);

NSS_LIB_API int NSS_select (int fd, PFDSET fread, PFDSET fwrite,
                            PFDSET fexception, PCTIMEVAL timeout);

/* Return a 32 bytes error code */
NSS_LIB_API unsigned long NSS_xn_getlasterror (void);

NSS_LIB_API void Set_BILA_Timeout (int msecs);

NSS_LIB_API int NSS_SetSecurityMode (unsigned char *security_blob);

/* -------------------------------------------------------------------------- */

#endif /* if new NSS interface defined */

/* ----------------------- Define error values ------------------------------- */

enum NSS_ERROR
{
	NSS_ERR_NONE = 0x0000,
	NSS_ERR_WRONG_SIZE,  /* For example, iChannel chunk is bigger than buffer */
	AUS_REJECT_UNRECOGNIZED_MSG = 0x0100,
	AUS_REJECT_PROTOCOL,
	AUS_REJECT_SECRET_SET,
	AUS_REJECT_CAS_ID,
	AUS_REJECT_CARD_ID,
	AUS_REJECT_SIG_TYPE,
	AUS_REJECT_ENC_TYPE,
	AUS_REJECT_HTTP_MAX_LENGTH,
	AUS_REJECT_MESSAGE,
	AUS_REJECT_ISSH_ERROR,
	AUS_REJECT_KM_ERROR,
	AUS_REJECT_APS_ERROR,
	AUS_REJECT_SIGNATURE_ERROR,
	AUS_REJECT_SESSION_EXPIRED = 0x0200,
	AUS_REJECT_CHALLENGE_ANSWER,
	AUS_REJECT_RESERVED,
	AUS_REJECT_SYSTEM_ERROR = 0x300,
	AUS_REJECT_UNKNOWN = 0x0500,
	NSS_ERR_UNRECOGNISED_ACTION_CODE= 0x0600,
	NSS_ERR_VERIFIER_ERROR,
	NSS_ERR_INVALID_SECURITY_MODE,
	NSS_ERR_PK_SIGNATURE_INVALID,
	NSS_ERR_PK_INCORRECT_IP_ADDRESS,
	NSS_ERR_PK_CERT_EXPIRED,
	NSS_ERR_PK_READING_CERT_FROM_AUS,
	NSS_ERR_PK_UNABLE_TO_VERIFY_CERT,
	NSS_ERR_PK_CREATING_SESSION_KEYS,
	AUS_REDIRECT_ZERO_LENGTH_HOSTNAME = 0x0700
};

/* --------------------- Define return values ------------------------------- */

#define _SOCKET_ERROR (-1)

enum
{
	NSS_STATUS_OK = 0,
	NSS_SOCKET_WITH_PENDING_DATA = 1,
	NSS_INVALID_SECURITY_MODE,
	NSS_SESSION_ACTIVE_UNABLE_TO_SET_MODE,
	NSS_INVALID_SECURITY_BLOB,
	NSS_SOCKET_ERROR = -1
};

/* -------------------------------------------------------------------------- */

#ifdef __cplusplus
}
#endif

#endif /* NDS_NSS_H */

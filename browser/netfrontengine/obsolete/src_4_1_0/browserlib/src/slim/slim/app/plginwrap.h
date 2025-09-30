/*
	plginwrap.h
	Copyright(c) 2009-2010 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#ifndef	PLUGINWRAP_H
#define	PLUGINWRAP_H

/* #include	<sdk/app/libapp.h> (wildcat porting) */
#include	<slim/libcore.h>
#include	<slim/state/statemachine.h>
#include <slim/package/libbrow/brwlib.h>

SLIM_BEGIN_C_LINKAGE

#ifdef SLIM_CONFIG_USE_TCPWRAPPER

/************************************************/
/* Define                                       */
/************************************************/
/*--- Abort Operation --------------------------*/
enum {
	SLIM_PLUGIN_OPERATION_CONNECT,				/* connection operation			*/
	SLIM_PLUGIN_OPERATION_READ,					/* read operation				*/
	SLIM_PLUGIN_OPERATION_WRITE,				/* write operation				*/
	SLIM_PLUGIN_OPERATION_MAX					/* max							*/
};

/*--- StateMachine Event -----------------------*/
enum {
	SLIM_TCPWRAP_EVENT_NONE						=  STATEMACHINE_EVENT_ID_USER,
												/* None							*/
	SLIM_TCPWRAP_EVENT_CONNECT,					/* Connect Request				*/
	SLIM_TCPWRAP_EVENT_DISCONNECT,				/* Disconnect Request			*/
	SLIM_TCPWRAP_EVENT_READ,					/* Read Request					*/
	SLIM_TCPWRAP_EVENT_WRITE,					/* Write Request				*/
	SLIM_TCPWRAP_EVENT_ABORT,					/* Abort Request				*/
	SLIM_TCPWRAP_EVENT_PROGRESS,				/* Progress Request				*/
	SLIM_TCPWRAP_EVENT_CONNECT_NOTIFY,			/* Event Notify Connection		*/
	SLIM_TCPWRAP_EVENT_READ_NOTIFY,				/* Event Notify Read			*/
	SLIM_TCPWRAP_EVENT_WRITE_NOTIFY,			/* Event Notify Write			*/
	SLIM_TCPWRAP_EVENT_CHECK_AVAIL,				/* Check Socket Alive or Not	*/
	SLIM_TCPWRAP_EVENT_FINISH,					/* Finish statemachine			*/
	SLIM_TCPWRAP_EVENT_MAX						/* MAX							*/
};

#ifndef SLIM_PLUGIN_STREAM_READ_MAX
#define SLIM_PLUGIN_STREAM_READ_MAX			2048
#endif

/************************************************/
/* Structure                                    */
/************************************************/
/*--- TPluginStream_ConnectData ----------------*/
struct TPluginStream_ConnectData_ {
	slim_char *fHostName;						/* Address						*/
	slim_int fHostNameLen;						/* Address string length		*/
	slim_int fPort;								/* Port							*/
};
typedef struct TPluginStream_ConnectData_ TPluginStream_ConnectData;

/*--- TPluginStream_ReadData -------------------*/
struct TPluginStream_ReadData_ {
	slim_byte *fBuf;							/* Read Buffer					*/
	slim_int fLen;								/* Read length					*/
};
typedef struct TPluginStream_ReadData_ TPluginStream_ReadData;

/*--- TPluginStream_WriteData ------------------*/
struct TPluginStream_WriteData_ {
	slim_byte *fBuf;							/* Write Buffer					*/
	slim_int fLen;								/* Write length					*/
};
typedef struct TPluginStream_WriteData_ TPluginStream_WriteData;

/*--- TPluginStream_AbortData ------------------*/
struct TPluginStream_AbortData_ {
	slim_int fOperation;						/* Operation					*/
};
typedef struct TPluginStream_AbortData_ TPluginStream_AbortData;

/*--- TPluginStream_NotifyData ------------------*/
struct TPluginStream_NotifyData_ {
	slim_int fEventCode;						/* EventCode					*/
	slim_int fSubCode;							/* SubCode						*/
};
typedef struct TPluginStream_NotifyData_ TPluginStream_NotifyData;

/*--- TPluginStreamData ------------------------*/
union TPluginStreamData_ {
	TPluginStream_ConnectData fConnectData;			/* TPluginStream_ConnectData	*/
	TPluginStream_ReadData fReadData;				/* TPluginStream_ReadData		*/
	TPluginStream_WriteData fWriteData;				/* TPluginStream_WriteData		*/
	TPluginStream_AbortData fAbortData;				/* TPluginStream_AbortData		*/
	TPluginStream_NotifyData fNotifyData;			/* TPluginStream_NotifyData		*/
};
typedef union TPluginStreamData_ TPluginStreamData;

/*--- TTCPWrapEvent ----------------------------*/
struct TTCPWrapEvent_ {
    TStateMachineEvent fEvent;					/* State Machine Event			*/
	TPluginStreamData fData;					/* Sub Event					*/
    slim_int fReturn;			 				/* Event fReturn				*/
};
typedef struct TTCPWrapEvent_ TTCPWrapEvent;

typedef struct TTCPWrapStateMachine_ TTCPWrapStateMachine;

typedef struct TPluginStream_ TPluginStream;

/* function table */
struct TTCPWrapTable_ {
	slim_int (*fOpenProc)(TPluginStream *self, TTCPWrapEvent *in_event);
	void (*fCloseProc)(TPluginStream *self, TTCPWrapEvent *in_event);
	slim_int (*fStartConnectProc)(TPluginStream *self, TTCPWrapEvent *in_event);
	slim_int (*fConnectProc)(TPluginStream *self, TTCPWrapEvent *in_event);
	slim_int (*fCanReadWriteProc)(TPluginStream *self, TTCPWrapEvent *in_event, slim_int in_rw);
	slim_int (*fStartResolveProc)(TPluginStream *self, TTCPWrapEvent *in_event);
	slim_int (*fResolveProc)(TPluginStream *self, TTCPWrapEvent *in_event);
	slim_int (*fStartSecureProc)(TPluginStream *self, TTCPWrapEvent *in_event);
	slim_int (*fEndSecureProc)(TPluginStream *self, TTCPWrapEvent *in_event);
	slim_int (*fHandshakeProc)(TPluginStream *self, TTCPWrapEvent *in_event);
	slim_int (*fReadProc)(TPluginStream *self, TTCPWrapEvent *in_event);
	slim_int (*fWriteProc)(TPluginStream *self, TTCPWrapEvent *in_event);
};

typedef struct TTCPWrapTable_ TTCPWrapTable;

/*--- TPluginStream ----------------------------*/
struct TPluginStream_ {
	TTCPWrapStateMachine *fStateMachine;		/* State Machineインスタンス	*/
	NPP fPlugin;								/* Pluginインスタンス			*/
	slim_int fDesc;								/* descriptor					*/
	TTCPWrapTable fTable;						/* TCP Wrapper funtion table	*/
	slim_char fRBuf[SLIM_PLUGIN_STREAM_READ_MAX];	/* buffer for read data			*/
	slim_int fRBufLen;							/* uncopied received bytes in buffer		*/
	slim_char *fWBuf;							/* buffer for write data					*/
	slim_int fWBufLen;							/* write data bytes in buffer				*/
	slim_bool fIsSecure;						/* slim_true as SSL communication, slim_false as TCP communication */
	TSSL fSSL;									/* SSL structure */
	
	slim_int fDNSTicket;						/* DNS Ticket */
	slim_bool fIsWaitConnect;						/* slim_true as SSL communication, slim_false as TCP communication */
	TFixedString fConnectHost;					/* HostName for Connecting */
	slim_ip_addr fIPAddress;						/* Address for Connecting */
	slim_int fPort;								/* Port number for SSL */
};

/*--- TTCPWrapStateMachine ---------------------*/
struct TTCPWrapStateMachine_ {
    TStateMachine fBase;						/* State Machine のベース		*/
    TPluginStream *fStream; 					/* Stream のインスタンス		*/
};
/************************************************/
/* Macro                                        */
/************************************************/
#define TPluginStream_DoesHaveReadBuffer(self) ((self)->fRBufLen > 0)


/************************************************/
/* Function                                     */
/************************************************/
SLIM_API slim_int PluginStream_New(NPP in_plugin, TPluginStream **out_pluginstream);
SLIM_API void TPluginStream_Delete(TPluginStream *self);
SLIM_API slim_int TPluginStream_Connect(TPluginStream *self, slim_char *in_host_name, slim_int in_host_name_len, slim_int in_port, slim_bool in_isSecure);
SLIM_API void TPluginStream_Disconnect(TPluginStream *self);
SLIM_API slim_int TPluginStream_Read(TPluginStream *self, slim_byte *out_buf, slim_int in_len);
SLIM_API slim_int TPluginStream_Write(TPluginStream *self, slim_byte *in_buf, slim_int in_len);
SLIM_API void TPluginStream_Abort(TPluginStream *self, slim_int in_operation);
SLIM_API slim_int TPluginStream_Progress_start(TPluginStream *self, slim_int in_interval);
SLIM_API slim_int TPluginStream_Progress_stop(TPluginStream *self);
SLIM_API slim_bool TPluginStream_EventNotify(TPluginStream *self, slim_int in_eventcode, slim_int in_subcode, slim_opaque in_arg);
SLIM_API slim_int TPluginStream_ResolverProgress_start(TPluginStream *self, slim_int in_interval);
SLIM_API slim_int TPluginStream_ResolverProgress_stop(TPluginStream *self);

/* funtion for tcp wrapper */
TTCPWrapStateMachine* TCPWrapStateMachine_New(TPluginStream *in_stream);
void TTCPWrapStateMachine_Delete(TTCPWrapStateMachine *self);
slim_bool TTCPWrapStateMachine_Run(TTCPWrapStateMachine *self);
slim_bool TTCPWrapStateMachine_Dispatch(TTCPWrapStateMachine *self, TTCPWrapEvent *in_event);
slim_bool TTCPWrapStateMachine_IsRunning(TTCPWrapStateMachine *self);


/*** Debug **************************************/
#ifdef	SLIM_CONFIG_DEBUG
#endif	/* SLIM_CONFIG_DEBUG */

/*----------------------------------------------*/

#endif	/* SLIM_CONFIG_USE_TCPWRAPPER		*/

SLIM_END_C_LINKAGE

#endif	/* PLUGINWRAP_H */












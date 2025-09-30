/*
	pollingc.h
	Copyright(c) 2010 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/


#ifndef POLLING_CLIENT_H
#define POLLING_CLIENT_H

SLIM_BEGIN_C_LINKAGE

typedef struct iTPollingClient_ **TPollingClient;
typedef struct iTPollingClient_ iTPollingClient;

typedef slim_int (*TPollingClient_StateProc)(TPollingClient self, slim_int in_state);

struct iTPollingClient_ {
	slim_opaque fEbl;
	TURLString fPollingURL;
	TString fName;
	TString fType;
	slim_int fPeriod;

	TPollingClient_StateProc fStateProc;
	THTTPStream fStream;
	slim_int fLastErrorCode;
	TString fReceivedData;
	slim_byte *fReceivedBuffer;
	
	slim_int fTimeout;
#ifdef SLIM_CONFIG_3PN_POLLING_TIMEOUT_RETRY_COUNT
	slim_int fRetryCount;
#endif
};

enum {
	SLIM_POLLING_E_OK			= SLIM_E_OK
	, SLIM_POLLING_E_NOMEM		= SLIM_E_enum_tail
	, SLIM_POLLING_E_NOTFOUND	= SLIM_E_enum_tail - 1
	, SLIM_POLLING_E_SAME		= SLIM_E_enum_tail - 2
	, SLIM_POLLING_E_CANCEL		= SLIM_E_enum_tail - 3
#ifdef SLIM_CONFIG_3PN_POLLING_TIMEOUT_RETRY_COUNT
	, SLIM_POLLING_E_TIMEOUT	= SLIM_E_enum_tail - 4
#endif
	, SLIM_POLLING_E_tail		= SLIM_E_enum_tail - 5
};

/* API */
slim_int TPollingClient_Progress(TPollingClient self);
TPollingClient PollingClient_New(slim_opaque  in_ebl, TURLString in_url, TString in_name, TString in_type, slim_int in_period);
void TPollingClient_Tidy(TPollingClient self);
slim_int TPollingClient_Update(TPollingClient self, TString in_name, TString in_type, slim_int in_period);
TURLString TPollingClient_PollingURL(TPollingClient self);
slim_int TPollingClient_LastErrorCode(TPollingClient self);

SLIM_END_C_LINKAGE

#endif	/* POLLING_CLIENT_H */

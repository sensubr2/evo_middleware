/*
 * $History: backchan.h $
 * 
 * *****************  Version 1  *****************
 * User: Dkaplins     Date: 6/27/01    Time: 6:44p
 * Created in $/XTV/XTV_0_5/Environment/NEC/NEC_NDS_Lib/Include
 *
 * *****************  Version 7  *****************
 * User: Arozen       Date: 6/04/99    Time: 1:18p
 * Updated in $/Jupiter/Inc
 */

/* ***** BACKCHAN.H - Definitions for back channel security functions ***** */


#ifndef H_BACKCHAN
#define H_BACKCHAN


#ifndef H_NDSTYPES
typedef unsigned short              NDS_STATUS;
#endif

#ifndef H_N2T008
typedef struct _APP_ID {
   unsigned long application_id;
   unsigned long provider_id;
}APP_ID;
#endif

#define MAX_CHALLENGE_LEN               128
#define MAX_RESPONSE_LEN                 64
#define MAX_CA_FIELD_LEN                128

#define NETWORK_CHALLENGE_LENGTH         16
#define NETWORK_RESPONSE_LENGTH          16
#define BI_CHALLENGE_LENGTH              16
#define BI_RESPONSE_LENGTH               16


#define MAX_NUM_PACKETS					256/*max number of packets for encryption/signature */

typedef int 	CAHANDLE;
typedef char 	CASESSIONINFO;
typedef char	CA_FIELD;

typedef enum {
	CHAP                                 /* default */
}PROTOCOL_ID;

typedef enum {
DUMMY_ENCRYPTION,
RC4,                                    /* default */
DES
}ENCRYPTION_ID;

typedef enum {
DUMMY_SIGNATURE,
FS,
MD5                                     /* default */
}SIGNATURE_ID;


NDS_STATUS QueryAuthenticationType (PROTOCOL_ID type);
NDS_STATUS SetAuthenticationType   (PROTOCOL_ID type);
NDS_STATUS QuerySignatureType      (SIGNATURE_ID type);
NDS_STATUS SetSignatureType        (SIGNATURE_ID type);
NDS_STATUS QueryEncryptionType     (ENCRYPTION_ID type);
NDS_STATUS SetEncryptionType       (ENCRYPTION_ID type);

NDS_STATUS OpenSession                 (CAHANDLE *session_handle,
                                        APP_ID application, CASESSIONINFO *info);
NDS_STATUS NetworkResponseToChallenge  (CAHANDLE session_handle, char *challenge, int challenge_len, char *response_buff, int *response_len);
NDS_STATUS EnterBilateralAuthentication(CAHANDLE session_handle);
NDS_STATUS BiRequestChallenge          (CAHANDLE session_handle, char *challenge1);
NDS_STATUS BiProcessResponseToChallenge(CAHANDLE session_handle, char *response1, char *challenge2, char *response2);
NDS_STATUS ExitBilateralAuthentication (CAHANDLE session_handle);
NDS_STATUS SignPacket          (CAHANDLE session_handle, int num_packets, char **packets, int *packet_lengths, CA_FIELD *ca_field);
NDS_STATUS CheckPacketSignature(CAHANDLE session_handle, int num_packets, char **packets, int *packet_lengths, CA_FIELD *ca_field);
NDS_STATUS EncryptPacket       (CAHANDLE session_handle, int num_packets, char **packets, int *packet_lengths, CA_FIELD *ca_field);
NDS_STATUS DecryptPacket       (CAHANDLE session_handle, int num_packets, char **packets, int *packet_lengths, CA_FIELD *ca_field);
NDS_STATUS CloseSession        (CAHANDLE session_handle);


enum {
BCH_OK,
PROTOCOL_NOT_SUPPORTED,
PROTOCOL_SUPPORTED,
ENCRYPTION_NOT_SUPPORTED,
ENCRYPTION_SUPPORTED,
SIGNATURE_NOT_SUPPORTED,
SIGNATURE_SUPPORTED,
INVALID_REQUEST_HANDLE,
INVALID_SESSION_HANDLE,
CA_MODULE_NOT_READY,
PACKET_NOT_ENCRYPTED,
PACKET_NOT_SIGNED,
SESSION_ACTIVE,
BAD_RESPONSE,
BUFFER_TOO_SMALL,
INVALID_DATA,
INVALID_SIGNATURE,
INVALID_SMART_CARD,
ORDER_ERROR,
INVALID_MESSAGE_NUMBER
};


#endif



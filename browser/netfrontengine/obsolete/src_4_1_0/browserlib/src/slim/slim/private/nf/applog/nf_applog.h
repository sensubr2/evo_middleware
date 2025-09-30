/*
	private / nf_applog.h
	Copyright(c) 1996-2010 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/
#ifndef NF_APPLOG_H_PRIVATE
#define NF_APPLOG_H_PRIVATE

#include <slim/slim.h>
#include <slim/nf/applog/nf_applog.h>
#include <ext/zlib/zlib.h>

SLIM_BEGIN_C_LINKAGE

#define TAppLogBuffer_Lock(self) slim_handle_lock((slim_handle)(self))
#define TAppLogBuffer_Unlock(self) slim_handle_unlock((slim_handle)(self))
#define TAppLogBuffer_Locate(self) slim_handle_locate((slim_handle)(self))
#define TAppLogBuffer_Unlocate(self) slim_handle_unlocate((slim_handle)(self))
#define AppLogBuffer_New0(sz) ((TAppLogBuffer)slim_handle_zeroalloc(sz))
#define TAppLogBuffer_Delete0(self) (slim_handle_free((slim_handle)self))

#define TAppLogManager_FirstChild(self, pix) TTree_FirstChild(&(self)->fTree, (pix))
#define TAppLogManager_Next(self, pix) TTree_Next(&(self)->fTree, (pix))
#define TAppLogManager_Remove(self, pix) TTree_Remove(&(self)->fTree, (pix))
#define TAppLogManager_ChainChildFirst(self, parent, pix) TTree_ChainChildFirst(&(self)->fTree, (parent), (pix))
#define TAppLogManager_ChainChildLast(self, parent, pix) TTree_ChainChildLast(&(self)->fTree, (parent), (pix))
#define TAppLogManager_LogEntryNew0(self) TTree_ZeroNewItem(&(self)->fTree, sizeof(TAppLogEntry));
#define TAppLogManager_LogEntryRemove(self, pix) TTree_Remove(&(self)->fTree, (pix));
#define TAppLogManager_LogEntryLock(self, pix) (TAppLogEntry *)TTree_LockItem(&(self)->fTree, (pix))
#define TAppLogManager_LogEntryUnlock(self, pix) TTree_UnlockItem(&(self)->fTree, (pix))
#define TAppLogManager_LogEntryLocate(self, pix) (TAppLogEntry *)TTree_LocateItem(&(self)->fTree, (pix))
#define TAppLogManager_LogEntryUnlocate(self, pix) TTree_UnlocateItem(&(self)->fTree, (pix))
#define TAppLogManager_LogEntryTidyRemove(self) TTree_TidyRemove(&(self)->fTree,(self)->fLogEntryRoot,TAppLogManager_TidyLogEntry,(slim_opaque)self);

#define SLIM_APPLOG_MNGR_FLAG_REQUEST_UPDATE 0x00000001
#define SLIM_APPLOG_MNGR_FLAG_IN_PROGRESS    0x00000002
#define SLIM_APPLOG_MNGR_FLAG_IN_FINALIZE    0x00000004
#define SLIM_APPLOG_MNGR_FLAG_ABORT          0x00000008
#define SLIM_APPLOG_MNGR_FLAG_SSL_SERVER_CERT_CALLBACKED          0x00000010

#define SLIM_APPLOG_MAGIC_NUMBER 0xfaf7faf4/*magic number*/
#define SLIM_APPLOG_VERSION           0x00000010/* ver. 1.0*/
#define SLIM_APPLOG_CUSTOM_HEADER SLIM_T("X-APP-LOG-VER: 1.0")

#ifndef SLIM_APPLOG_BSIZE
#define SLIM_APPLOG_BSIZE 4096
#endif
#define SLIM_APPLOG_AES_SIZE 16
SLIM_PRIVATE SLIM_ROM slim_byte cSlim_APPLOG_AES_KEY[16] = {
  0x08, 0xf9, 0x09, 0x2c, 0x39, 0x7e, 0xda, 0x35, 0x25, 0x6d, 0x81, 0x61, 0x63, 0x77, 0x4d, 0x00
};
#define SLIM_APPLOG_AES_KEY ((slim_byte *)cSlim_APPLOG_AES_KEY)
#define SLIM_APPLOG_AES_KEY_LEN 16
#define SLIM_APPLOG_EXT_NAME SLIM_T(".dat")

#define SLIM_APPLOG_SLEEPCONNECT_INTERVAL_MS 900000 /* 900000 It means 15min. 1000ms x 60sec. x 15min. */

enum {
	SLIM_APPLOG_MNGR_STATE_LOG_WRITING,
	SLIM_APPLOG_MNGR_STATE_QUERY_UPDATING,
	SLIM_APPLOG_MNGR_STATE_REPLY_WAITING,
	SLIM_APPLOG_MNGR_STATE_REPLY_CANCELED,
	SLIM_APPLOG_MNGR_STATE_BUFFER_FLUSH,
	SLIM_APPLOG_MNGR_STATE_PREPARE_SENDING,
	SLIM_APPLOG_MNGR_STATE_DATA_SENDING,
	SLIM_APPLOG_MNGR_STATE_RSP_RECEIVING,
	SLIM_APPLOG_MNGR_STATE_RSP_RECIEVED
};

enum {
	SLIM_E_APPLOG_SERVER_ERROR = SLIM_E_enum_tail,
	SLIM_E_APPLOG_QUEUE_FULL = SLIM_E_enum_tail - 1,
	SLIM_E_APPLOG_BLOCKBUF_FULL = SLIM_E_enum_tail - 2,
	SLIM_E_APPLOG_LOGFILE_FULL = SLIM_E_enum_tail - 3
};

struct TAppLogBlockHeader_ {
	slim_word fMagicNumber;
	slim_word fVersion;
	slim_word fItemNum;
	slim_word fNextSeqNum;
	slim_word fWriteOffset;
	slim_word fAvailSize;
	slim_byte fDigest[SLIM_CRYPT_MD5_DIGESTSIZE];
};
typedef struct TAppLogBlockHeader_ TAppLogBlockHeader;
#define SLIM_APPLOG_BLOCK_HEADER_SIZE_EXCEPT_DIGEST 24
#define SLIM_APPLOG_BLOCK_HEADER_SIZE 40/* sizeof(TAppLogBlockHeader) except for padding. */

struct TAppLogRecordHeader_ {
	slim_half fSize;
	slim_int fDay;
	slim_int fMsec;
	slim_word fSeqNum;
	slim_half fRecordLen;
};
typedef struct TAppLogRecordHeader_ TAppLogRecordHeader;
#define SLIM_APPLOG_RECORD_HEADER_SIZE 16/* sizeof(TAppLogRecordHeader) except for padding */

#define SLIM_APPLOG_ENTRY_FLAG_FILE_COPY 0x00000001

struct TAppLogEntry_ {
	slim_int fFlag;
	TString fId;
	TString fLogFileName;
	TURLString fURL;
	TAppLogBuffer fBlockBuf;
	slim_int fMaxSize;
	slim_int fAlertSize;
	slim_int fMinThreshold;
	slim_int fFileSizeCache;
	slim_int fSleepConnectTick;
	slim_bool fSleepConnect;
};
typedef struct TAppLogEntry_ TAppLogEntry;

#define SLIM_APPLOG_RECV_SIZE 512
struct iTAppLogManagerSendContext_ {
	slim_int fFlag;
	slim_int fDesc;
	slim_int fLogFileSize;
	z_stream fZStream;
	slim_int fReadOffset;
	slim_int fSendingDataSize;
	THTTPStream fHTTPStream;
	TSSL fSSL;
	slim_char fRecvBuf[SLIM_APPLOG_RECV_SIZE];
	slim_bool fDeflateFinished;
};
typedef struct iTAppLogManagerSendContext_ iTAppLogManagerSendContext;

#define SLIM_APPLOG_SENDCTX_FLAG_FILE_TO_BE_DELETED 0x00000001

slim_bool TAppLogManager_VerifyDigest(TAppLogManager *self, TAppLogBuffer in_buf);
slim_bool TAppLogManager_VerifyLogFileSize(TAppLogManager *self, slim_int in_file_size);
void TAppLogManager_ReadBlockHeader(TAppLogManager *self, TAppLogBuffer in_buf, TAppLogBlockHeader *out_header);
void TAppLogManager_Wakeup(TAppLogManager *self);
void TAppLogManager_NotifyHTTPError(TAppLogManager *self, TString in_id, slim_int in_error_code, TURLString in_url);
void TAppLogManager_NotifyHTTPStatusCodeError(TAppLogManager *self, TString in_id, slim_int in_status_code, TURLString in_url);
slim_int TAppLogManager_WriteLog(TAppLogManager *self, slim_bool in_flush);
slim_int TAppLogManager_DataSend(TAppLogManager *self, slim_int *out_sleep);
slim_int TAppLogManager_ReceiveResponse(TAppLogManager *self, slim_int *out_sleep);
slim_int TAppLogManager_FlushAllBuffer(TAppLogManager *self);
slim_pix TAppLogManager_FindLogEntryById(TAppLogManager *self, TString in_id);
void TAppLogManager_TidyLogEntry(TTree *self, slim_pix in_pix, slim_opaque in_arg);
void TAppLogManager_BlockBufferTidy(TAppLogManager *self, TAppLogBuffer in_buf);
slim_int TAppLogManager_ReadBlockBuffer(TAppLogManager *self, TAppLogEntry *in_entry);

void slimDebugAppLogPrintfPeer(char *in_format, ...);

#ifdef SLIM_CONFIG_DEBUG
#define APPLOG_DP(arg) slimDebugAppLogPrintfPeer arg;\
	SLIM_DP(arg);
#else
#define APPLOG_DP(arg) ((void)0)
#endif

SLIM_END_C_LINKAGE

#endif/*NF_APPLOG_H_PRIVATE*/

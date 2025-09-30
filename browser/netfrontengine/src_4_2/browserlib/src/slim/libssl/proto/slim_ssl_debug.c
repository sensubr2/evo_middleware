/*
	slim_ssl_debug.c
	Copyright(c) 1996-2006 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#include <slim/libssl.h>

#ifdef SLIM_CONFIG_USE_SSL

#ifndef SLIM_CONFIG_SSL_DEBUG
SLIM_ROM slim_byte cSlim_SLIM_SSL_DEBUG_Generated = 1;	/* to avoid empty .c file */


#else /* defined(SLIM_CONFIG_SSL_DEBUG) */

/*========
	API
 ========*/

void
iTSSL_Debug_Notify(iTSSL *iself, slim_int in_type)
{
	if (iself->fClass->fDebugSockNotifyProc && iself->fFd >= 0) {
		TSSLDebugSockNotify notify;

		notify.fType = in_type;
		notify.fTCPDesc = iself->fFd;
		switch (in_type) {
		case SLIM_SSL_DEBUG_SOCKNTFY_NEW:
			notify.uArg.fNew.fServerName = TString_Lock(iself->fServerName);
			notify.uArg.fNew.fServerPort = iself->fServerPort;
			break;
		case SLIM_SSL_DEBUG_SOCKNTFY_DELETE:
			break;
		case SLIM_SSL_DEBUG_SOCKNTFY_STATE:
			notify.uArg.fState = iself->fState;
			break;
		case SLIM_SSL_DEBUG_SOCKNTFY_VERSION:
			notify.uArg.fVersion = iself->fVersion;
			break;
		case SLIM_SSL_DEBUG_SOCKNTFY_CH_READ_CIPHER:
			notify.uArg.fCipherSuite = iself->fCurrentSWParams.fCipherSuite;
			break;
		case SLIM_SSL_DEBUG_SOCKNTFY_CH_WRITE_CIPHER:
			notify.uArg.fCipherSuite = iself->fCurrentCWParams.fCipherSuite;
			break;
		case SLIM_SSL_DEBUG_SOCKNTFY_READ_SEQNUM:
			notify.uArg.fSeqNum = iself->fReadSeqNum;
			break;
		case SLIM_SSL_DEBUG_SOCKNTFY_WRITE_SEQNUM:
			notify.uArg.fSeqNum = iself->fWriteSeqNum;
			break;
		case SLIM_SSL_DEBUG_SOCKNTFY_TIMER_START:
		case SLIM_SSL_DEBUG_SOCKNTFY_TIMER_STOP:
		case SLIM_SSL_DEBUG_SOCKNTFY_TIMER_TIMEDOUT:
			notify.uArg.fTimerEvent = iself->fTimerEvent;
			break;
		case SLIM_SSL_DEBUG_SOCKNTFY_SEND_REC:
			notify.uArg.fRec.fPtr = iself->fWriteBuf.fPtr + iself->fWriteBuf.fOfs;
			notify.uArg.fRec.fLen = iself->fWriteBuf.fLen;
			break;
		case SLIM_SSL_DEBUG_SOCKNTFY_RECV_REC:
			notify.uArg.fRec.fPtr = iself->fReadBuf.fPtr + iself->fReadBuf.fOfs;
			notify.uArg.fRec.fLen = iself->fReadBuf.fLen;
			break;
		default:
			return;
		}

			(*iself->fClass->fDebugSockNotifyProc)(&notify);

		if (in_type == SLIM_SSL_DEBUG_SOCKNTFY_NEW)
			TString_Unlock(iself->fServerName);
	}
}


void
TSSLSessionCache_Debug_Notify(TSSLSessionCache *self, slim_pix in_pix, slim_int in_type)
{
	if (self->fClass->fDebugSessNotifyProc && in_pix) {
		TSSLDebugSessNotify notify;
		TSSLSession *session;

		notify.fType = in_type;
		notify.fSessionPix = in_pix;

		session = TSSLSessionCache_LockItem(self, in_pix);

		switch (in_type) {
		case SLIM_SSL_DEBUG_SESSNTFY_NEW:
			notify.uArg.fNew.fServerName = TString_Lock(session->fKey.fServerName);
			notify.uArg.fNew.fServerPort = session->fKey.fServerPort;
			break;
		case SLIM_SSL_DEBUG_SESSNTFY_DELETE:
			break;
		case SLIM_SSL_DEBUG_SESSNTFY_VERSION:
			notify.uArg.fVersion.fMajor = (slim_short)session->fRecord.fMajorVersion;
			notify.uArg.fVersion.fMinor = (slim_short)session->fRecord.fMinorVersion;
			break;
		case SLIM_SSL_DEBUG_SESSNTFY_CIPHERSUITE:
			notify.uArg.fCipherSuite = session->fRecord.fCipherSuite;
			break;
		case SLIM_SSL_DEBUG_SESSNTFY_STAT:
			notify.uArg.fStat.fRefCnt = session->fStatRefCnt;
			notify.uArg.fStat.fHitCnt = session->fStatHitCnt;
			break;
		case SLIM_SSL_DEBUG_SESSNTFY_CERT_VERIF_RESULT:
			notify.uArg.fCertVerifResult = session->fRecord.fCertVerifyResult;
			break;
		default:
			TSSLSessionCache_UnlockItem(self, in_pix);
			return;
		}
		
		(*self->fClass->fDebugSessNotifyProc)(&notify);

		if (in_type == SLIM_SSL_DEBUG_SESSNTFY_NEW)
			TString_Unlock(session->fKey.fServerName);

		TSSLSessionCache_UnlockItem(self, in_pix);
	}
}


void
iTSSL_Debug_NotifyAlert(iTSSL *iself)
{
	if (iself->fClass->fDebugAlrtNotifyProc) {
		TSSLDebugAlrtNotify notify;

		notify.fTCPDesc = iself->fFd;
		notify.fServerName = TString_Lock(iself->fServerName);
		notify.fServerPort = iself->fServerPort;
		notify.fVersion = iself->fVersion;
		notify.fAlert = iself->fAlert;

		(*iself->fClass->fDebugAlrtNotifyProc)(&notify);
		TString_Unlock(iself->fServerName);
	}
}

#endif /* SLIM_CONFIG_SSL_DEBUG */

#endif /* SLIM_CONFIG_USE_SSL */

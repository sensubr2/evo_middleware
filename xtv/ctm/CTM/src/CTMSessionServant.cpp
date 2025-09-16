/* Next 2 lines must appear before ctm_common_int.h include, because it is used also by CTMEvent.hpp */
#include "ctm_ft_xdebug.h"
XDEBUG_DEFINE_FILE("CTMSessionServant.cpp", CTM_FT)

#include "ctm_common_int.h"
#ifdef XTVSER_FEATURE_PMON_ON 
#include "pmon_perf.h"
#endif /* XTVSER_FEATURE_PMON_ON */

#define CTM_PROGRESS_MONITOR_UNDEF	(0xFFFFFFFF)

using namespace FT_NS;
using namespace CTM_NS;

#ifndef _MSC_VER
#pragma instantiate PropertyBag<XULONG, CTM_LISTENER_HANDLE, CTM_NS::CTM_PROGRESS_LISTENERS_TABLE_SIZE>
#pragma instantiate StoragePool<CTM_LISTENER_HANDLE, CTM_NS::CTM_STATE_LISTENERS_TABLE_SIZE>
#pragma instantiate StoragePool<CTM_LISTENER_HANDLE, CTM_NS::CTM_PROGRESS_LISTENERS_TABLE_SIZE>
#endif

void impexpCallback(IMPEXP_HANDLE handle, IMPEXP_CALLBACK_EVENT event,
					XSTATUS stat, void* tag)
{
	CTMSessionProxy* sessionProxy = (CTMSessionProxy*)tag;
	//enqueue it
	sessionProxy->impexpCallback(event);
}

XSTATUS CTMSessionServant::init(IMPEXP_HANDLE ieHandle, XCONNECTION xconnection,
							   CTMTransferRequest* request, CTMSessionProxy* proxy) {
	XDEBUG_DEFINE_FUNC(CTMSessionServant::init)
	XSTATUS st = XSTATUS_OK;
	xconnection_ = xconnection;
	proxy_ = proxy;

	CHECK_STATUS_AND_RETURN(!ImpExp::getInstance()->getSession(ieHandle, &ieSession_, proxy_->getHandle()), CTM_ERR_INVALID_HANDLE);
	st = ieSession_->getFileInfo(IMPEXP_METADATA, metadataPath_, &metadataSize_);
	if (st) return st;
	st = ieSession_->getFileInfo(IMPEXP_CONTENT, contentPath_, &contentSize_);
	if (st) return st;
	XDEBUG_HIGH_REPORT_2(XDEBUG_LABU_MSG_FLAG, "Metadata info from ImpExp: path=%s, size=%s", metadataPath_, XI64ToChar(&metadataSize_));
	XDEBUG_HIGH_REPORT_2(XDEBUG_LABU_MSG_FLAG, "Content info from ImpExp: path=%s, size=%s", contentPath_, XI64ToChar(&contentSize_));

	sessionStartStamp_ = NDSOS::gettime();
	ctmPrevTimeStamp_ = ctmTimeStamp_ = 0;
	ctmByteCount_ = ctmPrevByteCount_ = 0;
	transfer_ = 0;
	request_ = (CTMTransferRequestImp*)request;
	request_->open(metadataPath_, contentPath_);
	error_ = XSTATUS_OK;
	itemType_ = E_CTM_CONTENT_TYPE_METADATA;
	streamProgress_ = true;
	initialMonitorId_ = CTM_PROGRESS_MONITOR_UNDEF;
	downloadingToc_ = false;
	lastErrorToNotify_ = XSTATUS_OK;
	notifiedStartToImpExp_ = false;
	XI64SetLong(&expectedContentSizeFromTOC_, 0, 0);
	memset(&pInfoItem,0,sizeof(ExtendedInfoItem));
	return XSTATUS_OK;
}

void CTMSessionServant::close()
{
	XDEBUG_DEFINE_FUNC(CTMSessionServant::close)
	request_->close();
	ieSession_->close();

	//release session's listener
	CTM_LISTENER_HANDLE* item;
	State_Listeners_Pool::Iterator stateIter(stateListenersPool_);
	while (stateIter.next(&item)) {
		CTMStateListenerAdapter::getInstance()->releaseListener(*item);
	}
	stateListenersPool_.clear();

	Progress_Listeners_Pool::Iterator progIter(progressListenersPool_);
	while (progIter.next(&item)) {
		CTMProgressListenerAdapter::getInstance()->releaseListener(*item);
	}
	progressListenersPool_.clear();
	Monitors_Map::Iterator progressIter(monitorsMap_);
	CTM_LISTENER_HANDLE listener;
	XULONG monitorId;
	while (progressIter.nextProperty(monitorId,listener)) {
		CTMProgressListenerAdapter::getInstance()->releaseListener(listener);
	}
	monitorsMap_.clear();

}

void CTMSessionServant::upgradeByteCount(CT_size_t ctmByteCount) {
	/* SARA: TBD what should be here and if this function is needed when modifying progress listener */
}

XSTATUS CTMSessionServant::notifyFailureMetadata(XSTATUS reason) {
XDEBUG_DEFINE_FUNC(CTMSessionServant::notifyFailureMetadata)
	FT_NFY_EXT_INFO_TYPE infoType;
	FT_NFY_EXT_INFO_VAL	 infoVal;
	
	//check for extended info
	if (transfer_)	{
		if (transfer_->getLastInfo(&infoType, &infoVal) == FT_OK) {
			if (infoType == E_FT_NFY_URL_REDIRECTION) {
				pInfoItem.type=E_CTM_LISTENER_NFY_URL_REDIRECTION;				
				strcpy(pInfoItem.val.pUrlRedirection, infoVal.pUrlRedirection);
				XDEBUG_HIGH_REPORT_1(XDEBUG_LEVEL_HIGH_REPORT | XDEBUG_LABU_MSG_FLAG, "notifyFailureMetadata: extended info: type=URL_REDIRECTION, new url=%s", pInfoItem.val.pUrlRedirection);
			}		
			else 
			{
				memset(&pInfoItem,0,sizeof(ExtendedInfoItem));
				XDEBUG_HIGH_REPORT_0(XDEBUG_LEVEL_HIGH_REPORT | XDEBUG_LABU_MSG_FLAG,"not redirection");				
			}				
		}
	}
	if (notifiedStartToImpExp_) {
		notifiedStartToImpExp_ = false;
		XSTATUS st = ieSession_->stopMetadataImport(impexpCallback, (void*)proxy_);
		if (st == X_OK) {
			lastErrorToNotify_ = (reason) ? reason : XSTATUS_ERROR;
			return XSTATUS_OK;
		}
	}

	//ImpExp_stop failed or wasn't called. just notify error to listener
	CHECK_STATUS_AND_RETURN(notifyStateToListeners(E_CTM_CONTENT_TYPE_METADATA, E_CTM_TRANSFER_EV_ERROR, reason), XSTATUS_ERROR);
	return XSTATUS_OK;
}

XSTATUS CTMSessionServant::notifyFailureContent(XSTATUS reason) {
XDEBUG_DEFINE_FUNC(CTMSessionServant::notifyFailureContent)
	FT_NFY_EXT_INFO_TYPE infoType;
	FT_NFY_EXT_INFO_VAL	 infoVal;
	
	//check for extended info
	if (transfer_)	{
		if (transfer_->getLastInfo(&infoType, &infoVal) == FT_OK) {
			if (infoType == E_FT_NFY_URL_REDIRECTION) {
				pInfoItem.type=E_CTM_LISTENER_NFY_URL_REDIRECTION;				
				strcpy(pInfoItem.val.pUrlRedirection, infoVal.pUrlRedirection);
				XDEBUG_HIGH_REPORT_1(XDEBUG_LEVEL_HIGH_REPORT | XDEBUG_LABU_MSG_FLAG, "notifyFailureContent: extended info: type=URL_REDIRECTION, new url=%s", pInfoItem.val.pUrlRedirection);
			}		
			else 
			{
				memset(&pInfoItem,0,sizeof(ExtendedInfoItem));
				XDEBUG_HIGH_REPORT_0(XDEBUG_LEVEL_HIGH_REPORT | XDEBUG_LABU_MSG_FLAG,"not redirection");				
			}			
		}
	}
	

	CHECK_STATUS_AND_RETURN(ieSession_->failedContentImport(), XSTATUS_ERROR);
	
	if (notifiedStartToImpExp_) {
		notifiedStartToImpExp_ = false;
		XSTATUS st = ieSession_->stopContentImport(impexpCallback, (void*)proxy_);
		if (st == X_OK) {
			lastErrorToNotify_ = (reason) ? reason : XSTATUS_ERROR;
			return XSTATUS_OK;
		}
	}

	//ImpExp_stop failed or wasn't called. just notify error to listener
	CHECK_STATUS_AND_RETURN(notifyStateToListeners(E_CTM_CONTENT_TYPE_STREAM, E_CTM_TRANSFER_EV_ERROR, reason), XSTATUS_ERROR);
	return XSTATUS_OK;
}

XSTATUS CTMSessionServant::notifyProgressToListeners(XULONG monitorId, XI64 byteCount, XULONG timeStamp, XI64 totalFileBytes) {
	XDEBUG_DEFINE_FUNC(CTMSessionServant::notifyProgressToListeners)
	//find the relevant listener according to the monitor Id
	if (monitorId != initialMonitorId_) {
		//notification is not for CTM internal only
		CTM_LISTENER_HANDLE listenerHandle;
		if (monitorsMap_.getProperty(monitorId, listenerHandle)) {
			CTMProgressListenerImp* pListener = CTMProgressListenerAdapter::getInstance()->getListenerByHandle(listenerHandle);
			if (pListener) {
				XDEBUG_HIGH_REPORT_3(XDEBUG_LABU_MSG_FLAG, "notifying progress to listener 0x%x: time-stamp=0x%x, file bytes=%u", listenerHandle, timeStamp, totalFileBytes);
				pListener->notifyProgress(byteCount,timeStamp,totalFileBytes);
			}
		}
	}
	return XSTATUS_OK;
}

XSTATUS CTMSessionServant::notifyProgressStoppedToListeners() {
	XDEBUG_DEFINE_FUNC(CTMSessionServant::notifyProgressStoppedToListeners)
	//notify stopped to all progress-listeners
	Progress_Listeners_Pool::Iterator iter(progressListenersPool_);
	CTM_LISTENER_HANDLE* listener;
	CTMProgressListenerImp* pListener;
	while (iter.next(&listener)) {
		pListener = CTMProgressListenerAdapter::getInstance()->getListenerByHandle(*listener);
		if (pListener) {
			//notify 'stopped' (with no progress-data)
			XDEBUG_HIGH_REPORT_1(XDEBUG_LABU_MSG_FLAG, "notifying stop of progress to listener 0x%x", *listener);
			XI64 zero_bytes;
			XI64SetLong(&zero_bytes, 0, 0);
			pListener->notifyProgress(zero_bytes,0,zero_bytes,true);
		}
	}
	return XSTATUS_OK;
}

XSTATUS CTMSessionServant::notifyStateToListeners(CTM_CONTENT_TYPE transfer_type, CTM_TRANSFER_EVENT event, CTM_TRANSFER_ERROR error) {
	XDEBUG_DEFINE_FUNC(CTMSessionServant::notifyStateToListeners)
	State_Listeners_Pool::Iterator iter(stateListenersPool_);
	CTM_LISTENER_HANDLE* item;
	CTMStateListenerImp* pListener;
	XSTATUS st = XSTATUS_OK;

	//Notify all state-listeners
	while (iter.next(&item)) {
		pListener = CTMStateListenerAdapter::getInstance()->getListenerByHandle(*item);
		if (event == E_CTM_TRANSFER_EV_ERROR) {
			XDEBUG_HIGH_REPORT_2(XDEBUG_LABU_MSG_FLAG, "notifying error to listener 0x%x: error=%d", *item, error);
			st = pListener->notifyError(proxy_->getHandle(),transfer_type,&error, &pInfoItem);
		}
		else {
			XDEBUG_HIGH_REPORT_2(XDEBUG_LABU_MSG_FLAG, "notifying state to listener 0x%x: event=%d", *item, event);
			st = pListener->notifyState(proxy_->getHandle(),transfer_type,event,expectedContentSizeFromTOC_);
		}
	}

	//In case the transfer was stopped, notify progress-listeners too
	if ((event == E_CTM_TRANSFER_EV_ERROR) || 
		(event == E_CTM_TRANSFER_EV_STOPPED) || 
		(event == E_CTM_TRANSFER_EV_COMPLETE)) {
			st = notifyProgressStoppedToListeners();
	}

	return st;
}


bool CTMSessionServant::isMetadataReady() {
	XDEBUG_DEFINE_FUNC(CTMSessionServant::isMetadataReady)
	IMPEXP_MD_STATE state;
	if (ieSession_->getMetadataState(&state)) return false;
	return ((E_IMPEXP_MD_STATE_IMPORT_DONE == state) || (E_IMPEXP_MD_STATE_DONE == state));
}
XSTATUS CTMSessionServant::startMetadata() {
	XDEBUG_DEFINE_FUNC(CTMSessionServant::startMetadata)

#ifdef XTVSER_FEATURE_PMON_ON 
	PMON_PERF_DWNLD_MD_START(9999)
#endif /* XTVSER_FEATURE_PMON_ON */

	notifiedStartToImpExp_ = false;
	resetTransferListeners();
	//notify ImpExp only in openItem... (only after downloading the TOC)
	return XSTATUS_OK;
}
XSTATUS CTMSessionServant::finishMetadata() {
	XDEBUG_DEFINE_FUNC(CTMSessionServant::finishMetadata)
	XSTATUS st = XSTATUS_OK;
	if (notifiedStartToImpExp_) {

#ifdef XTVSER_FEATURE_PMON_ON 
		PMON_PERF_DWNLD_MD_END(9999)		
#endif /* XTVSER_FEATURE_PMON_ON */

		notifiedStartToImpExp_ = false;
		st = ieSession_->finishedMetadataImport();
		if (st) return st;
	}
	if (notifyStateToListeners(E_CTM_CONTENT_TYPE_METADATA, E_CTM_TRANSFER_EV_COMPLETE)) {
		XDEBUG_HIGH_REPORT_0(XDEBUG_LABU_MSG_FLAG, "CTMSessionServant::finishMetadata: Failed to notify listeners on completing metadata");
	}
	return XSTATUS_OK;
}

XSTATUS CTMSessionServant::notifyStartedMetadata()
{
	XDEBUG_DEFINE_FUNC(CTMSessionServant::notifyStartedMetadata)
	//Do not notify started on TOC download
	if (!downloadingToc_) {
		CHECK_STATUS_AND_RETURN(notifyStateToListeners(E_CTM_CONTENT_TYPE_METADATA, E_CTM_TRANSFER_EV_STARTED), XSTATUS_ERROR);
	}
	return XSTATUS_OK;
}

XSTATUS CTMSessionServant::notifyStoppedMetadata()
{
	XDEBUG_DEFINE_FUNC(CTMSessionServant::notifyStoppedMetadata)
	if (notifiedStartToImpExp_) {
		notifiedStartToImpExp_ = false;
		return ieSession_->stopMetadataImport(impexpCallback, (void*)proxy_);
	}

	//No need to update ImpExp. just notify listeners
	CHECK_STATUS_AND_RETURN(notifyStateToListeners(E_CTM_CONTENT_TYPE_METADATA, E_CTM_TRANSFER_EV_STOPPED), XSTATUS_ERROR);
	return XSTATUS_OK;
}

XSTATUS CTMSessionServant::startContent() {
	XDEBUG_DEFINE_FUNC(CTMSessionServant::startContent)
	notifiedStartToImpExp_ = false;
	resetTransferListeners();
	//notify ImpExp only in openItem... (only after downloading the TOC)
	return XSTATUS_OK;
}
XSTATUS CTMSessionServant::finishContent() {
	XDEBUG_DEFINE_FUNC(CTMSessionServant::finishContent)
	XSTATUS st = XSTATUS_OK;
	if (notifiedStartToImpExp_) {
		notifiedStartToImpExp_ = false;
		st = ieSession_->finishedContentImport();
		if (st) return st;
	}
	if (notifyStateToListeners(E_CTM_CONTENT_TYPE_STREAM, E_CTM_TRANSFER_EV_COMPLETE)) {
		XDEBUG_HIGH_REPORT_0(XDEBUG_LABU_MSG_FLAG, "CTMSessionServant::finishContent: Failed to notify listeners on completing content");
	}
	return XSTATUS_OK;
}

XSTATUS CTMSessionServant::notifyStartedContent()
{
	XDEBUG_DEFINE_FUNC(CTMSessionServant::notifyStartedContent)
	if (!downloadingToc_) {
		CHECK_STATUS_AND_RETURN(notifyStateToListeners(E_CTM_CONTENT_TYPE_STREAM, E_CTM_TRANSFER_EV_STARTED), XSTATUS_ERROR);
	}
	return XSTATUS_OK;
}

XSTATUS CTMSessionServant::notifyStoppedContent()
{
	XDEBUG_DEFINE_FUNC(CTMSessionServant::notifyStoppedContent)
	if (notifiedStartToImpExp_) {
		notifiedStartToImpExp_ = false;
		return ieSession_->stopContentImport(impexpCallback, (void*)proxy_);
	}

	//No need to update ImpExp. just notify listeners
	CHECK_STATUS_AND_RETURN(notifyStateToListeners(E_CTM_CONTENT_TYPE_STREAM, E_CTM_TRANSFER_EV_STOPPED), XSTATUS_ERROR);
	return XSTATUS_OK;

}

XSTATUS CTMSessionServant::getNextContentItem(CTMTransferItemImp** item) {
	XDEBUG_DEFINE_FUNC(CTMSessionServant::getNextContentItem)
	return request_->nextContent(item);
}
XSTATUS CTMSessionServant::getNextMetadataItem(CTMTransferItemImp** item) {
	XDEBUG_DEFINE_FUNC(CTMSessionServant::getNextMetadataItem)
	return request_->nextMetadata(item);
}

XSTATUS CTMSessionServant::addCTMStateListener(CTM_LISTENER_HANDLE listener) {
	XDEBUG_DEFINE_FUNC(CTMSessionServant::addCTMStateListener)
	//add the listener's handle to a private (per session) pool of state listener handles
	int idx;
	CTM_LISTENER_HANDLE* s;
	if (!stateListenersPool_.getFreeEntry(&idx, &s)) return CTM_ERR_CANT_ALLOCATE;
	*s = listener;
	XDEBUG_HIGH_REPORT_1(XDEBUG_LABU_MSG_FLAG, "added a state listener 0x%x", listener);
	return XSTATUS_OK;
}

XSTATUS CTMSessionServant::removeCTMStateListener(CTM_LISTENER_HANDLE listener) {
	XDEBUG_DEFINE_FUNC(CTMSessionServant::removeCTMStateListener)
	XSTATUS st = XSTATUS_OK;
	stateListenersPool_.releaseByVal(&listener);
	st = CTMStateListenerAdapter::getInstance()->releaseListener(listener);
	XDEBUG_HIGH_REPORT_1(XDEBUG_LABU_MSG_FLAG, "removed a state listener 0x%x", listener);
	return st;	
}

XSTATUS CTMSessionServant::addCTMProgressListener(CTM_LISTENER_HANDLE listener) {
	XDEBUG_DEFINE_FUNC(CTMSessionServant::addCTMProgressListener)
	//addition of progress listener can be done only after creation of a transfer object
	if(!transfer_) return XSTATUS_ERROR;

	//extract the listener object from global pool, according to handle
	CTMProgressListenerImp* listener_obj = CTMProgressListenerAdapter::getInstance()->getListenerByHandle(listener);
	if (!listener_obj) return CTM_ERR_INVALID_HANDLE;

	XULONG bytesThreshold;
	XDURATION minDuration;
	XDURATION maxDuration;
	listener_obj->getListenerParams(bytesThreshold, minDuration, maxDuration);

	//save this monitor request in CTM. the monitor-id per this listener-handle will be updated
	// when FT will call attachMonitorToHandle.
	int idx;
	CTM_LISTENER_HANDLE* s;
	if (!progressListenersPool_.getFreeEntry(&idx, &s)) return CTM_ERR_CANT_ALLOCATE;
	*s = listener;
	//Ask FT to add a monitor for this listener.
	CHECK_STATUS_AND_RETURN(transfer_->addProgressMonitor(bytesThreshold, minDuration, maxDuration, listener), XSTATUS_ERROR);
	XDEBUG_HIGH_REPORT_1(XDEBUG_LABU_MSG_FLAG, "added a progress listener 0x%x", listener);
	return XSTATUS_OK;
}

XSTATUS CTMSessionServant::removeCTMProgressListener(CTM_LISTENER_HANDLE listener) {
	XDEBUG_DEFINE_FUNC(CTMSessionServant::removeCTMProgressListener)
	XSTATUS st = XSTATUS_OK;

	XDEBUG_HIGH_REPORT_1(XDEBUG_LABU_MSG_FLAG,"start removing listener 0x%x", listener);
	progressListenersPool_.releaseByVal(&listener);

	Monitors_Map::Iterator iter(monitorsMap_);
	CTM_LISTENER_HANDLE currListener;
	XULONG monitorId;
	XDEBUG_HIGH_REPORT_0(XDEBUG_LEVEL_HIGH_REPORT |XDEBUG_LABU_MSG_FLAG, "searching for relevant monitor-id to remove");
	while (iter.nextProperty(monitorId,currListener)) {
		XDEBUG_HIGH_REPORT_2(XDEBUG_LEVEL_HIGH_REPORT | XDEBUG_LABU_MSG_FLAG, "current monitor-id = 0x%x, listener-handle = 0x%x", monitorId, currListener);
		if (currListener == listener) {
			if(transfer_) {
				//stop this monitor 
				// (although this is an asynchronous operation, we are just sending the stop request to FT, and not waiting for completeness)
				CHECK_STATUS_AND_RETURN(transfer_->removeProgressMonitor(monitorId), XSTATUS_ERROR);
				XDEBUG_HIGH_REPORT_0(XDEBUG_LEVEL_HIGH_REPORT | XDEBUG_LABU_MSG_FLAG, "after calling FT to remove monitor");
			}
			else {
				XDEBUG_HIGH_REPORT_1(XDEBUG_LEVEL_HIGH_REPORT | XDEBUG_LABU_MSG_FLAG, "monitor id 0x%x was not properly stopped (this should not happen)", monitorId);				
			}
			//remove this monitor from map
			monitorsMap_.clear(monitorId);
			break;
		}
	}

	XDEBUG_HIGH_REPORT_0(XDEBUG_LEVEL_HIGH_REPORT | XDEBUG_LABU_MSG_FLAG, "now removing the listener");
	st = CTMProgressListenerAdapter::getInstance()->releaseListener(listener);
	XDEBUG_HIGH_REPORT_1(XDEBUG_LABU_MSG_FLAG, "removed a progress listener 0x%x", listener);
	return st;	
}

XSTATUS CTMSessionServant::openItem(CTMTransferItemImp* item) {
	XDEBUG_DEFINE_FUNC(CTMSessionServant::openItem)
	FTSource* source;
	FTSink* sink;
	XI64 sourceOffset;
	XI64 sourceLength;
	XI64 sinkOffset;
	XLONG highOffset, highLength;
	XULONG lowOffset, lowLength;
	char	printOffset[50];
	char	printLength[50];
	XSTATUS st = XSTATUS_OK;
	XI64 contentLength;

	//first, clean the list of monitors from previous transfer
	monitorsMap_.clear();

	//create source and sink objects for FT, with required offset and length
	item->getOffset(sourceOffset);
	item->getLength(sourceLength);
	XI64GetLong(&sourceOffset,&highOffset,&lowOffset);
	XI64GetLong(&sourceLength,&highLength,&lowLength);
	if (lowOffset == UNDEF_ULONG) XI64SetLong(&sourceOffset,0,0);
	if (lowLength == UNDEF_ULONG) XI64SetLong(&sourceLength,0,0);
	if (item->getType() == METADATA_ITEM) {
		//first, update ImpExp on starting metadata
		if (!item->isToc()) {

#ifdef XTVSER_FEATURE_PMON_ON 
			PMON_PERF_DWNLD_MDOBJ_START(9999)
#endif /* XTVSER_FEATURE_PMON_ON */

			item->getContentLength(contentLength);
			// Save the expected content-size, to be reported to the listeners on STARTED state-notification
			XI64Set(&expectedContentSizeFromTOC_, &contentLength); 
			// update ImpExp
			st = ieSession_->startingMetadataImport(contentLength);
			XDEBUG_HIGH_REPORT_2(XDEBUG_LABU_MSG_FLAG, "Called ImpExp::startingMetadataImport, expected content size=%s, returned status=%d", XI64ToChar(&contentLength), st);
			if (st) return st;
			notifiedStartToImpExp_ = true;
		}
		else
		{
#ifdef XTVSER_FEATURE_PMON_ON 
			PMON_PERF_DWNLD_TOC_START(9999)
#endif /* XTVSER_FEATURE_PMON_ON */
		}

		XI64SetLong(&sinkOffset,0,0);
		//XI64ToChar return pointer to static char array, so return value should be copied in a separate line...
		sprintf(printOffset, "%s", XI64ToChar(&sourceOffset));
		sprintf(printLength, "%s", XI64ToChar(&sourceLength));
		XDEBUG_HIGH_REPORT_2(XDEBUG_LABU_MSG_FLAG, "Going to open FT item for metadata: source-offset=%s, source-length=%s", printOffset, printLength);
	}
	else {
#ifdef XTVSER_FEATURE_PMON_ON 
        PMON_PERF_CONTENT_START(9999)
#endif /* XTVSER_FEATURE_PMON_ON */

		// Save the expected content-size, to be reported to the listeners on STARTED state-notification
		XI64Set(&expectedContentSizeFromTOC_, &sourceLength); 
		//now, update ImpExp on starting content
		st = ieSession_->startingContentImport(sourceLength);
		XDEBUG_HIGH_REPORT_2(XDEBUG_LABU_MSG_FLAG, "Called ImpExp::startingContentImport - expected content size=%s, returned status=%d", XI64ToChar(&sourceLength), st);
		if (st) return st;
		notifiedStartToImpExp_ = true;

		//handle append option
		XI64Set(&sinkOffset, &contentSize_);
		XI64Add(&sourceOffset, &sourceOffset, &contentSize_);
		XI64Sub(&sourceLength, &sourceLength, &contentSize_);
		//XI64ToChar return pointer to static char array, so return value should be copied in a separate line...
		sprintf(printOffset, "%s", XI64ToChar(&sourceOffset));
		sprintf(printLength, "%s", XI64ToChar(&sourceLength));
		XDEBUG_HIGH_REPORT_2(XDEBUG_LABU_MSG_FLAG, "Going to open FT item for content: source-offset=%s, source-length=%s", printOffset, printLength);
		//check validity of new source length
		if (XI64Negative(&sourceLength) || XI64Equal0(&sourceLength)) {
			//something wrong with the append point. start download from the beginning.
			XI64SetLong(&sinkOffset,0,0);
			item->getOffset(sourceOffset);
			item->getLength(sourceLength);
			XI64GetLong(&sourceOffset,&highOffset,&lowOffset);
			XI64GetLong(&sourceLength,&highLength,&lowLength);
			if (lowOffset == UNDEF_ULONG) XI64SetLong(&sourceOffset,0,0);
			if (lowLength == UNDEF_ULONG) XI64SetLong(&sourceLength,0,0);
			sprintf(printOffset, "%s", XI64ToChar(&sourceOffset));
			sprintf(printLength, "%s", XI64ToChar(&sourceLength));
			XDEBUG_HIGH_REPORT_2(XDEBUG_LABU_MSG_FLAG, "Append point is not valid. Updated params: source-offset=%s, source-length=%s", printOffset, printLength);
		}
	}
	CHECK_STATUS_AND_RETURN(FTSourceSinkFactory::getInstance()->createUrlSource(item->getUrl(),	
		sourceOffset, sourceLength, &source), XSTATUS_ERROR);
	CHECK_STATUS_AND_RETURN(FTSourceSinkFactory::getInstance()->createUrlSink(item->getPath(),
		sinkOffset, METADATA_ITEM == item->getType() ? DFS : VFS, &sink), XSTATUS_ERROR);
	CHECK_STATUS_AND_RETURN(FT::getInstance()->createTransfer(&transfer_), XSTATUS_ERROR);
	CHECK_STATUS_AND_RETURN(transfer_->setListener(this, CTM_INITIAL_BYTE_THRESHOLD, 0, 0), XSTATUS_ERROR);
	CHECK_STATUS_AND_RETURN(transfer_->open(source, sink, xconnection_), XSTATUS_ERROR);
	downloadingToc_ = item->isToc();
	return XSTATUS_OK;
}
XSTATUS CTMSessionServant::openStreamItem(CTMTransferItemImp* item) {
	XDEBUG_DEFINE_FUNC(CTMSessionServant::openStreamItem)
	itemType_ = E_CTM_CONTENT_TYPE_STREAM;
	streamProgress_ = (CONTENT_ITEM == item->getType());
	return openItem(item);
}
XSTATUS CTMSessionServant::openDataItem(CTMTransferItemImp* item) {
	XDEBUG_DEFINE_FUNC(CTMSessionServant::openDataItem)
	itemType_ = E_CTM_CONTENT_TYPE_METADATA;
	return openItem(item);
}
XSTATUS CTMSessionServant::closeItem() {
	XDEBUG_DEFINE_FUNC(CTMSessionServant::closeItem)
	if (!transfer_) return XSTATUS_OK;
	CHECK_STATUS_AND_RETURN(transfer_->close(), XSTATUS_ERROR);
	
	//At this point - all monitors should be already stopped, either by the client calling CTM_LISTENER_Detach, or by 
	// FT object which stops all monitors upon download completion, so we should clear the monitors-map.
	XDEBUG_HIGH_REPORT_0(XDEBUG_LEVEL_HIGH_REPORT |XDEBUG_LABU_MSG_FLAG, "clearing monitors-map");
	
	monitorsMap_.clear();
	transfer_ = 0;
	downloadingToc_ = false;
	return XSTATUS_OK;
}

XSTATUS CTMSessionServant::stopItem()
{
	XDEBUG_DEFINE_FUNC(CTMSessionServant::stopItem)
	if(!transfer_) return XSTATUS_OK;
	CHECK_STATUS_AND_RETURN(transfer_->stop(), XSTATUS_ERROR);
	//inform the caller that the async stop was called and he should wait to notification from FT...
	return XSTATUS_ASYNCHRONOUS; 
}


XSTATUS CTMSessionServant::setImpexpProgressThreshold(unsigned int threshold) {
	return CTM_ERR_NOT_IMPLEMENTED;
}

void CTMSessionServant::notifyState( const FT_NS::FTTransfer* transfer, FT_TriggerEvent event, 
									XI64 currByteCount, XSTATUS errorCode) {

	XDEBUG_DEFINE_FUNC(CTMSessionServant::notifyState)
//CTM receives the transfer parameter here. Currently this parameter is not used, since only 
// one transfer is available, but in the future - this parameter should be forwarded to further layers.
	switch(event) {
	case FT_EV_STARTED:
		proxy_->started();
		break;
	case FT_EV_COMPLETE:
#ifdef XTVSER_FEATURE_PMON_ON 
		if (itemType_ == E_CTM_CONTENT_TYPE_METADATA) {
			if (downloadingToc_) {
				PMON_PERF_DWNLD_TOC_END(9999)
			}
			else {
				PMON_PERF_DWNLD_MDOBJ_END(9999,currByteCount);
			}
		}
		else
		{
			if (itemType_ == E_CTM_CONTENT_TYPE_STREAM)
			{
				PMON_PERF_CONTENT_END(9999)
			}
		  
		}			
#endif

		proxy_->complete(itemType_, currByteCount);
		break;
	case FT_EV_ERROR:
		proxy_->failure(itemType_, errorCode);
		break;
	case FT_EV_STOPPED:
		proxy_->stopped();
		break;
	default:
		break;
	}
}

void CTMSessionServant::notifyProgress(const FT_NS::FTTransfer* transfer, FT_TriggerEvent event, XULONG monitorId, 
									   XI64 currByteCount, XULONG currTimeStamp, XI64 totalFileBytes) {
	XDEBUG_DEFINE_FUNC(CTMSessionServant::notifyProgress)
	switch(event) {
	case FT_EV_PROGRESS_REPORT:
		proxy_->progress(itemType_, monitorId, currByteCount, currTimeStamp, totalFileBytes);
		break;
	default:
		break;
	}
}

void CTMSessionServant::attachMonitorToHandle(XULONG monitorId, XULONG handle) {
	XDEBUG_DEFINE_FUNC(CTMSessionServant::attachMonitorToHandle)
	//save the monitorId and the listener-handle as a pair in monitorsMap
	monitorsMap_.setProperty(monitorId, handle);
	XDEBUG_HIGH_REPORT_2(XDEBUG_LABU_MSG_FLAG, "attach monitor id 0x%x to listener 0x%x", monitorId, handle);
}

void CTMSessionServant::setInitialMonitorId(XULONG monitorId) {
	XDEBUG_DEFINE_FUNC(CTMSessionServant::setInitialMonitorId)
	initialMonitorId_ = monitorId;
	XDEBUG_HIGH_REPORT_1(XDEBUG_LABU_MSG_FLAG, "Initial monitor id is 0x%x", monitorId);
	resetMonitorRequestsInFT();
}

void CTMSessionServant::resetMonitorRequestsInFT() {
	XDEBUG_DEFINE_FUNC(CTMSessionServant::resetMonitorRequestsInFT)
	if(!transfer_) return;
	//A new transfer was created. the monitor-requests (progress-listeners) should
	// be added to the new transfer in order to receive the relevant progress notifications.
	Progress_Listeners_Pool::Iterator iter(progressListenersPool_);
	CTM_LISTENER_HANDLE* item;
	CTMProgressListenerImp* pListener;
	while (iter.next(&item)) {
        // If a monitor is already attached to this listener - in the current transfer, continue
        bool isMonitorAttached = false; 
        Monitors_Map::Iterator itr(monitorsMap_);
        CTM_LISTENER_HANDLE currListener;
        XULONG monitorId;
        while (itr.nextProperty(monitorId,currListener)) {
            if (currListener == *item) {
                isMonitorAttached = true;
                break;
            }
        }
        if (isMonitorAttached) continue;
		pListener = CTMProgressListenerAdapter::getInstance()->getListenerByHandle(*item);
		if (!pListener) continue;
		XULONG bytesThreshold;
		XDURATION minDuration;
		XDURATION maxDuration;
		pListener->getListenerParams(bytesThreshold, minDuration, maxDuration);
		transfer_->addProgressMonitor(bytesThreshold, minDuration, maxDuration, *item);
	}
}

void CTMSessionServant::resetTransferListeners() {
	XDEBUG_DEFINE_FUNC(CTMSessionServant::resetTransferListeners)
	//should be called when starting a new download (different content type) within the same session.
	// (not when starting a new transfer within the same download request (TOC transfer/ different chunk, etc.)
	//In this case - progress listeners - which are attached per download, should be ignored in the new download
	// (and the client should detach them...)
	progressListenersPool_.clear();
}

XSTATUS CTMSessionServant::handleImpExpEvent(IMPEXP_CALLBACK_EVENT event) {
	XDEBUG_DEFINE_FUNC(CTMSessionServant::handleImpExpEvent)
	switch(event) {
	case E_IMPEXP_SESSION_CALLBACK_EVENT_MD_STOPPED:
		if (lastErrorToNotify_ == XSTATUS_OK) {
			//transfer was stopped with no error. notify STOPPED.
			notifyStateToListeners(E_CTM_CONTENT_TYPE_METADATA, E_CTM_TRANSFER_EV_STOPPED);
		}
		else {
			//transfer was stopped due to error. notify ERROR.
			notifyStateToListeners(E_CTM_CONTENT_TYPE_METADATA, E_CTM_TRANSFER_EV_ERROR, lastErrorToNotify_);
		}
		break;
	case E_IMPEXP_SESSION_CALLBACK_EVENT_CONT_STOPPED:
		if (lastErrorToNotify_ == XSTATUS_OK) {
			notifyStateToListeners(E_CTM_CONTENT_TYPE_STREAM, E_CTM_TRANSFER_EV_STOPPED);
		}
		else {
			//transfer was stopped due to error. notify ERROR.
			notifyStateToListeners(E_CTM_CONTENT_TYPE_STREAM, E_CTM_TRANSFER_EV_ERROR, lastErrorToNotify_);
		}
		break;
	default:
		break;
	}
	//reset error
	lastErrorToNotify_ = XSTATUS_OK;
	return XSTATUS_OK;
}



/* Next 2 lines must appear before ft_common.h include, because it is used also by FTEvent.hpp */
#include "ctm_ft_xdebug.h"
XDEBUG_DEFINE_FILE("FTTransferServant.cpp", CTM_FT)

#include "ft_common.h"


using namespace FT_NS;

FT_STATUS FTTransferServant::init(FTTransferProxy* proxy) {
	XDEBUG_DEFINE_FUNC(FTTransferServant::init)
	proxy_ = proxy;
	source_ = 0;
	sink_ = 0;
	xconnection_ = 0;
	listener_ = 0;
	byteThreshold_ = 0;
	minTimeInterval_ = 0;
	maxTimeInterval_ = 0;
	msItemInfo_[0] = 0;
	error_ = FT_OK;
	lastMSItemInfo_.type = MS_PDL_ITEM_INFO_TYPE_INVALID;
	msRedirectedUrl_[0] =0;
	return FT_OK;
}

FT_STATUS FTTransferServant::setFTListener(FTListener* listener, XULONG byteThreshold,
							   XDURATION minTimeInterval, XDURATION maxTimeInterval) {
	XDEBUG_DEFINE_FUNC(FTTransferServant::setFTListener)
	listener_ = listener;
	byteThreshold_ = byteThreshold;
	minTimeInterval_ = (XULONG)minTimeInterval;
	maxTimeInterval_ = (XULONG)maxTimeInterval;
	return FT_OK;
}

FT_STATUS FTTransferServant::addFTProgressMonitor(XULONG listener, XULONG bytesThreshold,
												  XDURATION minDuration, XDURATION maxDuration) {
	XDEBUG_DEFINE_FUNC(FTTransferServant::addFTProgressMonitor)
	if (!msItem_) return FT_OK;
	XULONG monitorId;
	XDEBUG_HIGH_REPORT_3(XDEBUG_LABU_MSG_FLAG, "Going to start new MS monitor: bytesThreshold=%ld, minDuration=%ld, maxDuration=%ld", bytesThreshold, minDuration, maxDuration);	
	CHECK_STATUS_AND_RETURN(msItem_->startMonitor(bytesThreshold, (XULONG)minDuration, (XULONG)maxDuration, monitorId), FT_TRANSFER_ERROR);
	//inform CTM about the monitor-Id (which should be attached to a specific listener)
	if (listener_) listener_->attachMonitorToHandle(monitorId, listener);
	return FT_OK;
}
//////////////////////////////////////////////////////////////////////////
FT_STATUS FTTransferServant::openTransfer(FTSource* source, FTSink* sink, XCONNECTION xconnection) {
	XDEBUG_DEFINE_FUNC(FTTransferServant::openTransfer)
	source_ = source;
	sink_ = sink;
	xconnection_ = xconnection;
	CHECK_STATUS_AND_RETURN(MSAdapter::getInstance()->createItem(xconnection_, this,
		byteThreshold_, minTimeInterval_, maxTimeInterval_, &msItem_), FT_OBJ_POOL_IS_FULL);
	CHECK_STATUS_AND_RETURN(msItem_->open(MS_XCON_TYPE_FILE_TRANSFER, getItemInfo()), FT_TRANSFER_ERROR);
	lastMSItemInfo_.type = MS_PDL_ITEM_INFO_TYPE_INVALID;
	return FT_OK;
}

FT_STATUS FTTransferServant::prepareMSItem() {
	XDEBUG_DEFINE_FUNC(FTTransferServant::prepareMSItem)
	//call prepare asynchronously, after calling open (and receiving OPENED notification from MS), and before calling run.
	CHECK_STATUS_AND_RETURN(msItem_->prepare(""), FT_TRANSFER_ERROR);
	return FT_OK;
}

FT_STATUS FTTransferServant::runMSItem() {
	XDEBUG_DEFINE_FUNC(FTTransferServant::runMSItem)
	XULONG monitorId = 0;
	//call run asynchronously, after prepare (and PREPARED notification from MS).
	CHECK_STATUS_AND_RETURN(msItem_->run(), FT_TRANSFER_ERROR);
	//update CTM with the monitor id
	if (listener_) listener_->setInitialMonitorId(monitorId);
	return FT_OK;
}

FT_STATUS FTTransferServant::getMSExtendedInfo(MS_PDL_ITEM_INFO_TYPE request_type) {
	XDEBUG_DEFINE_FUNC(FTTransferServant::getMSExtendedInfo)
	//Asynchronous call. info will be received in nfyInfo callback
	if (msItem_) {
		CHECK_STATUS_AND_RETURN(msItem_->getExtendedInfo(request_type), FT_TRANSFER_ERROR);
		return FT_OK;
	}
	else {
		return FT_OBJ_NOT_FOUND;
	}
}

FT_STATUS FTTransferServant::closeTransfer() {
	XDEBUG_DEFINE_FUNC(FTTransferServant::closeTransfer)
	if (msItem_)
		CHECK_STATUS_AND_RETURN(msItem_->close(), FT_TRANSFER_ERROR);
	((FTUrlSource*)source_)->close();
	((FTUrlSink*)sink_)->close();
	msItem_ = 0;
	source_ = 0;
	sink_ = 0;
	return FT_OK;
}

FT_STATUS FTTransferServant::closeMSItem() {
	XDEBUG_DEFINE_FUNC(FTTransferServant::closeMSItem)
	if (msItem_) {
		CHECK_STATUS_AND_RETURN(msItem_->close(), FT_TRANSFER_ERROR);
		msItem_ = 0;
		return FT_OK;
	}
	else {
		return FT_OBJ_NOT_FOUND;
	}
}

FT_STATUS FTTransferServant::stopMSItem() {
	XDEBUG_DEFINE_FUNC(FTTransferServant::stopMSItem)
	if (msItem_) {
		CHECK_STATUS_AND_RETURN(msItem_->stop(), FT_TRANSFER_ERROR);
		return FT_OK; //asynchronous stop was called
	}
	else {
		return FT_OBJ_NOT_FOUND; //stop was not called (caller should not wait to response)
	}
}

FT_STATUS FTTransferServant::stoppedTransfer() {
	XDEBUG_DEFINE_FUNC(FTTransferServant::stoppedTransfer)
	XI64 zero_byteCount;
	XI64SetLong(&zero_byteCount, 0, 0);
	if (listener_) listener_->notifyState(proxy_, FT_EV_STOPPED, zero_byteCount);
	return FT_OK;
}

FT_STATUS FTTransferServant::startedTransfer() {
	XDEBUG_DEFINE_FUNC(FTTransferServant::startedTransfer)
	XI64 zero_byteCount;
	XI64SetLong(&zero_byteCount, 0, 0);
	if (listener_) listener_->notifyState(proxy_, FT_EV_STARTED, zero_byteCount);
	return FT_OK;
}

FT_STATUS FTTransferServant::progressTransfer(XULONG monitorId, XI64 currByteCount, XULONG timeStamp) {
	XDEBUG_DEFINE_FUNC(FTTransferServant::progressTransfer)
	//currently, currByteCount is not reported by MS. will be calculated by CTM later...
	//The param currByteCount is actually file byte count
	XI64 zero_byteCount;
	XI64SetLong(&zero_byteCount, 0, 0);
	if (listener_) listener_->notifyProgress(proxy_, FT_EV_PROGRESS_REPORT, monitorId, zero_byteCount, timeStamp, currByteCount);
	return FT_OK;
}

FT_STATUS FTTransferServant::completeTransfer(XI64 currByteCount) {
	XDEBUG_DEFINE_FUNC(FTTransferServant::completeTransfer)
	if (listener_) listener_->notifyState(proxy_, FT_EV_COMPLETE, currByteCount);
	return FT_OK;
}

FT_STATUS FTTransferServant::failureTransfer(XSTATUS reason) {
	XDEBUG_DEFINE_FUNC(FTTransferServant::failureTransfer)
	XI64 zero_byteCount;
	XI64SetLong(&zero_byteCount, 0, 0);
	if (listener_) listener_->notifyState(proxy_, FT_EV_ERROR, zero_byteCount, reason);
	return FT_OK;
}

const char* FTTransferServant::getItemInfo() {
	XDEBUG_DEFINE_FUNC(FTTransferServant::getItemInfo)
	FTUrlSource* uSource = (FTUrlSource*)source_;
	FTUrlSink* uSink = (FTUrlSink*)sink_;
	XI64 sourceOffset, sourceLength, sinkOffset;
	XLONG highOffset, highLength;
	XULONG lowOffset, lowLength;

	//\\3\\3.STR, \\4\\COPY.STR  \"
	strcat(msItemInfo_, "download_src_url=\"");
	strcat(msItemInfo_, uSource->getUrl());
	strcat(msItemInfo_,"\"");

	if(uSink->getFSType()==VFS)  {
		strcat(msItemInfo_, " data_file=\"false\" packet_size=\"188\"");
		uSink->getOffset(sinkOffset);
		if (!XI64Equal0(&sinkOffset)) {
			strcat(msItemInfo_, " append_to_file=\"true\" open_new_file=\"false\"");
		}else {
			strcat(msItemInfo_, " append_to_file=\"false\" open_new_file=\"true\"");
		}
	} else {
		strcat(msItemInfo_, " data_file=\"true\"");
		strcat(msItemInfo_, " append_to_file=\"false\" open_new_file=\"true\"");
		}

	strcat(msItemInfo_, " dest_file=\"");
	strcat(msItemInfo_, uSink->getUrl());
	strcat(msItemInfo_, "\"");

	uSource->getLength(sourceLength);
	if (!XI64Equal0(&sourceLength)) {
		uSource->getOffset(sourceOffset);
		XI64GetLong(&sourceOffset,&highOffset,&lowOffset);
		XI64GetLong(&sourceLength,&highLength,&lowLength);
		if (highOffset > 0) {
			long long offset = highOffset;
            offset = (offset<<32) + lowOffset;
            sprintf(msItemInfo_ + strlen(msItemInfo_), " download_source_offset=\"%llX\"",offset);			
		}
		else {
			sprintf(msItemInfo_ + strlen(msItemInfo_), " download_source_offset=\"%lX\"", lowOffset);
		}
		if (highLength > 0) {
			long long length = highLength;
            length = (length<<32) + lowLength;
			sprintf(msItemInfo_ + strlen(msItemInfo_), " download_source_length=\"%llX\"",length);
		}
		else {
			sprintf(msItemInfo_ + strlen(msItemInfo_), " download_source_length=\"%lX\"", lowLength);
		}
	}

	XDEBUG_HIGH_REPORT_1(XDEBUG_LABU_MSG_FLAG, "Item info for MS: %s", msItemInfo_);
	return msItemInfo_;
}

void FTTransferServant::progress(XULONG monitorId, XI64 byteCount, XULONG timeStamp)
{
	XDEBUG_DEFINE_FUNC(FTTransferServant::progress)
	if (byteThreshold_) proxy_->progress(monitorId, byteCount, timeStamp);
}

void FTTransferServant::complete(XI64 byteCount)
{
	XDEBUG_DEFINE_FUNC(FTTransferServant::complete)
	proxy_->complete(byteCount);
}

void FTTransferServant::failure(XSTATUS reason)
{
	XDEBUG_DEFINE_FUNC(FTTransferServant::failure)
	proxy_->failure(reason);
}

void FTTransferServant::stopped()
{
	XDEBUG_DEFINE_FUNC(FTTransferServant::stopped)
	proxy_->stopped();
}

void FTTransferServant::closed()
{
	XDEBUG_DEFINE_FUNC(FTTransferServant::closed)
	proxy_->closed();
}

void FTTransferServant::started()
{
	XDEBUG_DEFINE_FUNC(FTTransferServant::started)
	proxy_->started();
}

void FTTransferServant::opened()
{
	XDEBUG_DEFINE_FUNC(FTTransferServant::opened)
	proxy_->opened();
}

void FTTransferServant::prepared()
{
	XDEBUG_DEFINE_FUNC(FTTransferServant::prepared)
	proxy_->prepared();
}

void FTTransferServant::nfyInfo(MS_STATUS status, const MS_PDL_ITEM_INFO *p_info)
{
	XDEBUG_DEFINE_FUNC(FTTransferServant::nfyInfo)
	//store the info
	if ((status == MS_STATUS_OK) && (p_info)) {
		lastMSItemInfo_ = *p_info;
		if (p_info->type == MS_PDL_ITEM_INFO_TYPE_REDIRECTED_URL) {
			// Copying the url string to msRedirectedUrl_, because the definition of lastMSItemInfo_ structure 
			// (MS_PDL_ITEM_INFO type in MS) was changed to include only a pointer to url and not a char-array,
			// and we want to avoid dynamic allocation of this pointer.
			strcpy(msRedirectedUrl_ ,p_info->data.http_url.url);
		}
	}
	//notify proxy
	proxy_->infoNotified();
}

FT_STATUS FTTransferServant::getLastInfo(FT_NFY_EXT_INFO_TYPE* infoType, FT_NFY_EXT_INFO_VAL* infoVal)
{
	XDEBUG_DEFINE_FUNC(FTTransferServant::getLastInfo)
	if (lastMSItemInfo_.type != MS_PDL_ITEM_INFO_TYPE_INVALID) {
		if (lastMSItemInfo_.type == MS_PDL_ITEM_INFO_TYPE_REDIRECTED_URL) {
			*infoType = E_FT_NFY_URL_REDIRECTION;
			strcpy(infoVal->pUrlRedirection, msRedirectedUrl_);
			return FT_OK;
		}		
	}
	return FT_OBJ_NOT_FOUND;
}

void FTTransferServant::monStopped(XULONG monitorId)
{
	XDEBUG_DEFINE_FUNC(FTTransferServant::monStopped)
	proxy_->monStopped(monitorId);
}

FT_STATUS FTTransferServant::stopMSItemMonitors(int & numMonitors)
{
	XDEBUG_DEFINE_FUNC(FTTransferServant::stopMSItemMonitors)
	if (msItem_) {
		CHECK_STATUS_AND_RETURN(msItem_->stopAllMonitors(numMonitors), FT_TRANSFER_ERROR);
		XDEBUG_HIGH_REPORT_1(XDEBUG_LABU_MSG_FLAG, "Now stopping %d MS-monitors", numMonitors);
		return FT_OK; //asynchronous stopAllMonitors was called
	}
	else {
		return FT_OBJ_NOT_FOUND; //stopAllMonitors was not called (caller should not wait to response)
	}	
}

FT_STATUS FTTransferServant::stopMSMonitor(XULONG monitorId)
{
	XDEBUG_DEFINE_FUNC(FTTransferServant::stopMSMonitor)
	if (msItem_) {
		XDEBUG_HIGH_REPORT_1(XDEBUG_LABU_MSG_FLAG, "Stopping monitor id 0x%x", monitorId);
		CHECK_STATUS_AND_RETURN(msItem_->stopMonitor(monitorId), FT_TRANSFER_ERROR);
		return FT_OK;
	}
	else {
		return FT_OBJ_NOT_FOUND; //stopMonitor was not called (caller should not wait to response)
	}	
}

FT_STATUS FTTransferServant::destroyMSMonitor(XULONG monitorId)
{
	XDEBUG_DEFINE_FUNC(FTTransferServant::destroyMSMonitor)
	//synchronously, destroy a monitor.
	if (msItem_) {
		XDEBUG_HIGH_REPORT_1(XDEBUG_LABU_MSG_FLAG, "Destroying monitor id 0x%x", monitorId);
		CHECK_STATUS_AND_RETURN(msItem_->destroyMonitor(monitorId), FT_TRANSFER_ERROR);
	}
	return FT_OK;
}

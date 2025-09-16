/* Next 2 lines must appear before ft_common.h include, because it is used also by FTEvent.hpp */
#include "ctm_ft_xdebug.h"
XDEBUG_DEFINE_FILE("FTTransferProxy.cpp", CTM_FT)

#include "ft_common.h"

using namespace FT_NS;

FTTransferProxy::FTTransferProxy() : controller_(&servant_) {
}
FT_STATUS FTTransferProxy::init() {
	CHECK_FT_STATUS(servant_.init(this));
	controller_.init();
	return FT_OK;
}
FT_STATUS FTTransferProxy::release() {
	return ((FTImp*)FT::getInstance())->releaseTransfer(this);
}
FT_STATUS FTTransferProxy::open(FTSource* source, FTSink* sink, XCONNECTION xconnection) {
	FTOpenEvent::Payload p = makeTuple(source, sink, xconnection);
	FTOpenEvent::getInstance()->enqueue(getHandle(), p);
	return FT_OK;
}
FT_STATUS FTTransferProxy::close() {
	FTCloseEvent::Payload p = makeTuple();
	FTCloseEvent::getInstance()->enqueue(getHandle(), p);
	return FT_OK;
}
FT_STATUS FTTransferProxy::stop() {
	FTStopEvent::Payload p = makeTuple();
	FTStopEvent::getInstance()->enqueue(getHandle(),p);
	return FT_OK;
}

FT_STATUS FTTransferProxy::stopped()
{
	FTMsStoppedEvent::Payload p = makeTuple();
	FTMsStoppedEvent::getInstance()->enqueue(getHandle(),p);
	return FT_OK;
}

FT_STATUS FTTransferProxy::closed()
{
	FTMsClosedEvent::Payload p = makeTuple();
	FTMsClosedEvent::getInstance()->enqueue(getHandle(),p);
	return FT_OK;
}

FT_STATUS FTTransferProxy::started()
{
	FTMsStartedEvent::Payload p = makeTuple();
	FTMsStartedEvent::getInstance()->enqueue(getHandle(),p);
	return FT_OK;
}

FT_STATUS FTTransferProxy::opened()
{
	FTMsOpenedEvent::Payload p = makeTuple();
	FTMsOpenedEvent::getInstance()->enqueue(getHandle(),p);
	return FT_OK;
}

FT_STATUS FTTransferProxy::prepared()
{
	FTMsPreparedEvent::Payload p = makeTuple();
	FTMsPreparedEvent::getInstance()->enqueue(getHandle(),p);
	return FT_OK;
}

FT_STATUS FTTransferProxy::infoNotified()
{
	FTMsInfoNfyEvent::Payload p = makeTuple();
	FTMsInfoNfyEvent::getInstance()->enqueue(getHandle(),p);
	return FT_OK;
}

FT_STATUS FTTransferProxy::monStopped(XULONG monitorId)
{
	FTMsMonStoppedEvent::getInstance()->enqueue(getHandle(), monitorId);
	return FT_OK;
}

FT_STATUS FTTransferProxy::setListener(FTListener* listener, XULONG byteThreshold,
									   XDURATION minTimeInterval, XDURATION maxTimeInterval) {
	FTSetListenerEvent::Payload p = makeTuple(listener, byteThreshold,
			minTimeInterval, maxTimeInterval);
	FTSetListenerEvent::getInstance()->enqueue(getHandle(), p);
	return FT_OK;
}

FT_STATUS FTTransferProxy::addProgressMonitor(XULONG bytesThreshold, XDURATION minDuration, XDURATION maxDuration,
											  XULONG listener) {
	FTAddMonitorEvent::Payload p = makeTuple(listener, bytesThreshold, minDuration, maxDuration);
	FTAddMonitorEvent::getInstance()->enqueue(getHandle(), p);
	return FT_OK;
}

FT_STATUS FTTransferProxy::removeProgressMonitor(XULONG monitorId) {
	FTRemMonitorEvent::getInstance()->enqueue(getHandle(), monitorId);
	return FT_OK;
}

FT_STATUS FTTransferProxy::progress(XULONG monitorId, XI64 byteCount, XULONG timeStamp) {
	XLONG	byteCount_high;
	XULONG	byteCount_low;
	XI64GetLong(&byteCount, &byteCount_high, &byteCount_low);
	FTMsProgressEvent::Payload p = makeTuple(monitorId, byteCount_high, byteCount_low, timeStamp);
	FTMsProgressEvent::getInstance()->enqueue(getHandle(), p);
	return FT_OK;
}

FT_STATUS FTTransferProxy::complete(XI64 byteCount) {
	XLONG	byteCount_high;
	XULONG	byteCount_low;
	XI64GetLong(&byteCount, &byteCount_high, &byteCount_low);
	FTMsCompleteEvent::Payload p = makeTuple(byteCount_high, byteCount_low);
	FTMsCompleteEvent::getInstance()->enqueue(getHandle(), p);
	return FT_OK;
}
FT_STATUS FTTransferProxy::failure(XSTATUS reason) {	
	FTMsFailureEvent::getInstance()->enqueue(getHandle(), reason);
	return FT_OK;
}
FT_STATUS FTTransferProxy::getLastError(FT_STATUS* errorCode) {
	//*errorCode = servant_.getLastError();
	return FT_OK;
}
FT_TransferHandle FTTransferProxy::getHandle() {
	return FT::getInstance()->getHandleByTransfer(this);
}

FTListener* FTTransferProxy::getListener() {
	return servant_.getListener();
}

FT_STATUS FTTransferProxy::getLastInfo(FT_NFY_EXT_INFO_TYPE* infoType, FT_NFY_EXT_INFO_VAL* infoVal) {
	FT_STATUS stat = FT_OK;
	stat = servant_.getLastInfo(infoType, infoVal);
	return stat;
}

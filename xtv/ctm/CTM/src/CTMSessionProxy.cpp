/* Next 2 lines must appear before ctm_common_int.h include, because it is used also by CTMEvent.hpp */
#include "ctm_ft_xdebug.h"
XDEBUG_DEFINE_FILE("CTMSessionProxy.cpp", CTM_FT)

#include "ctm_common_int.h"

using namespace CTM_NS;

/*===========================================================================*/
CTMSessionProxy::CTMSessionProxy() : asset_(&servant_) {
}
/*===========================================================================*/
XSTATUS CTMSessionProxy::init(IMPEXP_HANDLE ieHandle, XCONNECTION xconnection,
								 CTMTransferRequest* request) {
	CHECK_CTM_STATUS(servant_.init(ieHandle, xconnection, request, this));
	asset_.init();
	return XSTATUS_OK;
}
/*===========================================================================*/
XSTATUS CTMSessionProxy::release() {
	return ((CTMImp*)CTM::getInstance())->releaseSession(this);
}
/* All the asynch functions - post a message with the event to the queue, to be
handles by servant in order, without the need to use semaphores, etc. */
/*===========================================================================*/
XSTATUS CTMSessionProxy::addStateListener(CTM_LISTENER_HANDLE stateListenerHandle) {
	CTMAddStateListenerEvent::Payload p = stateListenerHandle;
	CTMAddStateListenerEvent::getInstance()->enqueue(getHandle(), p);
	return XSTATUS_OK;
}
/*===========================================================================*/
XSTATUS CTMSessionProxy::addProgressListener(CTM_LISTENER_HANDLE progressListenerHandle) {
	CTMAddProgressListenerEvent::Payload p = progressListenerHandle;
	CTMAddProgressListenerEvent::getInstance()->enqueue(getHandle(), p);
	return XSTATUS_OK;
}
/*===========================================================================*/
XSTATUS CTMSessionProxy::removeStateListener(CTM_LISTENER_HANDLE listenerHandle){
	CTMRemoveStateListenerEvent::Payload p = listenerHandle;
	CTMRemoveStateListenerEvent::getInstance()->enqueue(getHandle(), p);
	return XSTATUS_OK;
}
/*===========================================================================*/
XSTATUS CTMSessionProxy::removeProgressListener(CTM_LISTENER_HANDLE listenerHandle){
	CTMRemoveProgressListenerEvent::Payload p = listenerHandle;
	CTMRemoveProgressListenerEvent::getInstance()->enqueue(getHandle(), p);
	return XSTATUS_OK;
}
/*===========================================================================*/
/*
XSTATUS CTMSessionProxy::setListener(CTMListener* listener) {
	CTMSetListenerEvent::Payload p = listener;
	CTMSetListenerEvent::getInstance()->enqueue(getHandle(), p);
	return XSTATUS_OK;
}
*/
/*===========================================================================*/
XSTATUS CTMSessionProxy::download(CTM_CONTENT_TYPE type) {
	CTMDownloadEvent::getInstance()->enqueue(getHandle(), type);
	return XSTATUS_OK;
}

/*===========================================================================*/
XSTATUS CTMSessionProxy::stop()
{
	CTMStopEvent::Payload p = makeTuple();
	CTMStopEvent::getInstance()->enqueue(getHandle(),p);
	return XSTATUS_OK;
}

/*===========================================================================*/
XSTATUS CTMSessionProxy::started()
{
	CTMStartedEvent::Payload p = makeTuple();
	CTMStartedEvent::getInstance()->enqueue(getHandle(),p);
	return XSTATUS_OK;
}

/*===========================================================================*/
XSTATUS CTMSessionProxy::stopped()
{
	CTMStoppedEvent::Payload p = makeTuple();
	CTMStoppedEvent::getInstance()->enqueue(getHandle(),p);
	return XSTATUS_OK;
}

/*===========================================================================*/
XSTATUS CTMSessionProxy::upload(CTM_CONTENT_TYPE type) {
	//TODO: upload
	return XSTATUS_OK;
}
/*===========================================================================*/
XSTATUS CTMSessionProxy::close() {
	CTMCloseEvent::Payload p = makeTuple();
	CTMCloseEvent::getInstance()->enqueue(getHandle(), p);
	return XSTATUS_OK;
}
/*===========================================================================*/
XSTATUS CTMSessionProxy::abort() {
	CTMAbortEvent::Payload p = makeTuple();
	CTMAbortEvent::getInstance()->enqueue(getHandle(), p);
	return XSTATUS_OK;
}
/*===========================================================================*/
XSTATUS CTMSessionProxy::progress(CTM_CONTENT_TYPE t, XULONG monitorId, XI64 byteCount, XULONG timeStamp, XI64 totalFileBytes) {
	XLONG	byteCount_high, totalBytes_high;
	XULONG	byteCount_low, totalBytes_low;
	XI64GetLong(&byteCount, &byteCount_high, &byteCount_low);
	XI64GetLong(&totalFileBytes, &totalBytes_high, &totalBytes_low);
	CTMProgressEvent::Payload p = makeTuple(t, monitorId, byteCount_high, byteCount_low, timeStamp, totalBytes_high, totalBytes_low);
	CTMProgressEvent::getInstance()->enqueue(getHandle(), p);
	return XSTATUS_OK;
}
/*===========================================================================*/
XSTATUS CTMSessionProxy::complete(CTM_CONTENT_TYPE t, XI64 byteCount) {
	XLONG	byteCount_high;
	XULONG	byteCount_low;
	XI64GetLong(&byteCount, &byteCount_high, &byteCount_low);
	CTMCompleteEvent::Payload p = makeTuple(t, byteCount_high, byteCount_low);
	CTMCompleteEvent::getInstance()->enqueue(getHandle(), p);
	return XSTATUS_OK;
}
/*===========================================================================*/
XSTATUS CTMSessionProxy::failure(CTM_CONTENT_TYPE t, XSTATUS reason) {	
	CTMFailureEvent::Payload p = makeTuple(t, reason);
	CTMFailureEvent::getInstance()->enqueue(getHandle(), p);
	return XSTATUS_OK;
}
/*===========================================================================*/
XSTATUS CTMSessionProxy::impexpCallback(IMPEXP_CALLBACK_EVENT event) {
	CTMImpexpCallbackEvent::getInstance()->enqueue(getHandle(), event);
	return XSTATUS_OK;
}
/*===========================================================================*/
XSTATUS CTMSessionProxy::impExpAbortComplete() {
	CTMImpExpAbortCompleteEvent::Payload p = makeTuple();
	CTMImpExpAbortCompleteEvent::getInstance()->enqueue(getHandle(), p);
	return XSTATUS_OK;
}
/*===========================================================================*/
XSTATUS CTMSessionProxy::setImpexpProgressThreshold(unsigned int threshold) {
	CTMSetImpexpProgressThresholdEvent::getInstance()->enqueue(getHandle(), threshold);
	return XSTATUS_OK;
}

/*===========================================================================*/
XSTATUS CTMSessionProxy::getLastError(XSTATUS* errorCode) {
	*errorCode = servant_.getLastError();
	return XSTATUS_OK;
}

/*===========================================================================*/
CTM_SESSION_HANDLE CTMSessionProxy::getHandle() {
	return CTM::getInstance()->getHandleBySession(this);
}

/*===========================================================================*/
/*
CTMListener* CTMSessionProxy::getProgressListener() {
	return servant_.getProgressListener();
}
*/



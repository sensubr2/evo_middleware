/* Next 2 lines must appear before ctm_common_int.h include, because it is used also by CTMEvent.hpp */
#include "ctm_ft_xdebug.h"
XDEBUG_DEFINE_FILE("CTMAssetComponentState.cpp", CTM_FT)

#include "ctm_common_int.h"

using namespace CTM_NS;

#define STATE_CHECK_STATUS(exp) \
    do { \
    st = exp; \
    if (XSTATUS_OK != st) { \
    context->failureInCTM(st); \
    return st; \
    } \
    } while(0)


/************************************************************************/
/*  CTMAssetComponentState                                              */
/************************************************************************/

CTMAssetComponentState::CTMAssetComponentState() {
	lastError = XSTATUS_OK;
}

CTMAssetComponentState::~CTMAssetComponentState() {
}

XSTATUS CTMAssetComponentState::download(CTMAssetComponent*) {
    return XSTATUS_OK;
}

XSTATUS CTMAssetComponentState::stop(CTMAssetComponent* context)
{
	return XSTATUS_OK;
}

XSTATUS CTMAssetComponentState::stopped(CTMAssetComponent* context)
{
	return XSTATUS_OK;
}

XSTATUS CTMAssetComponentState::started(CTMAssetComponent* context)
{
	return XSTATUS_OK;
}

XSTATUS CTMAssetComponentState::close(CTMAssetComponent*) {
    return XSTATUS_OK;
}

XSTATUS CTMAssetComponentState::complete(CTMAssetComponent*, XI64) {
    return XSTATUS_OK;
}

XSTATUS CTMAssetComponentState::failure(CTMAssetComponent* context,
										XSTATUS status) 
{
	XDEBUG_DEFINE_FUNC(CTMAssetComponentState::failure)
	//This function is called after the transfer is already closed.
	//It can be called either by CTMEvents - when the failure originated from a lower level (FT),
	//or by CTMAssetComponentFailureClass - when CTM initiated the failure, and stopped the transfer asynchronously. 
	XSTATUS st;
	st = context->notifyFailure(status);
	st = context->closeItem();
	context->setState(CTMAssetComponentEmpty::getInstance());
	return st;
}

XSTATUS CTMAssetComponentState::failureInCTM(CTMAssetComponent* context,   
												XSTATUS status) 
{
	XDEBUG_DEFINE_FUNC(CTMAssetComponentState::failureInCTM)
	//Error in CTM. Stopping transfer, and only after receiving stopped from FT,
	// notifying error to listeners.
	XDEBUG_HIGH_REPORT_1(XDEBUG_LABU_MSG_FLAG, "Error detected in CTM, status=%d", status);
	lastError = status;
	XSTATUS st = context->stopItem();
	if (st == XSTATUS_ASYNCHRONOUS)
	{
		XDEBUG_HIGH_REPORT_0(XDEBUG_LABU_MSG_FLAG, "Asked FT to stop transfer");
		context->setState(CTMAssetComponentFailure::getInstance());	
		return XSTATUS_OK;
	}
	else
	{
		XDEBUG_HIGH_REPORT_0(XDEBUG_LABU_MSG_FLAG, "No active transfer need to be stopped. Just notify error");
		return failure(context,status);
	}
}


XSTATUS CTMAssetComponentState::progress(CTMAssetComponent*,
										 XULONG monitorId, XI64 byteCount, XULONG timeStamp, XI64 totalFileBytes) {
	return XSTATUS_OK;
}


/************************************************************************/
/* CTMAssetComponentEmpty                                               */
/************************************************************************/
CTMAssetComponentEmptyClass::CTMAssetComponentEmptyClass() {

}


XSTATUS processNextItem(CTMAssetComponent* context) {
	XDEBUG_DEFINE_FUNC(processNextItem)
    XSTATUS st;
	CTMTransferItemImp* item = (CTMTransferItemImp*)NULL;
	STATE_CHECK_STATUS(context->getNextItem(&item));
    if (item) {
        STATE_CHECK_STATUS(context->openItem(item));
        context->setState(CTMAssetComponentDownloading::getInstance());
    } else {
        STATE_CHECK_STATUS(context->endComponent());
        context->setState(CTMAssetComponentComplete::getInstance());
    }
    return XSTATUS_OK;
}

XSTATUS CTMAssetComponentEmptyClass::download(CTMAssetComponent* context) {
	XDEBUG_DEFINE_FUNC(CTMAssetComponentEmptyClass::download)
    XSTATUS st;
    STATE_CHECK_STATUS(context->startComponent());
    return processNextItem(context);
}

XSTATUS CTMAssetComponentEmptyClass::close(CTMAssetComponent* context) {
	XDEBUG_DEFINE_FUNC(CTMAssetComponentEmptyClass::close)
    context->setState(CTMAssetComponentComplete::getInstance());
    return XSTATUS_OK;
}

/************************************************************************/
/* CTMAssetComponentDownloading                                         */
/************************************************************************/
CTMAssetComponentDownloadingClass::CTMAssetComponentDownloadingClass() {
}

XSTATUS CTMAssetComponentDownloadingClass::complete(CTMAssetComponent* context, 
													XI64 byteCount) {
	XDEBUG_DEFINE_FUNC(CTMAssetComponentDownloadingClass::complete)
    XSTATUS st;
    STATE_CHECK_STATUS(context->closeItem());
    return processNextItem(context);
}


XSTATUS CTMAssetComponentDownloadingClass::progress(CTMAssetComponent* context,
													XULONG monitorId, XI64 byteCount, XULONG timeStamp, XI64 totalFileBytes) {
	XDEBUG_DEFINE_FUNC(CTMAssetComponentDownloadingClass::progress)
	XSTATUS st;
	STATE_CHECK_STATUS(context->notifyProgress(monitorId, byteCount, timeStamp, totalFileBytes));
	return XSTATUS_OK;
}

XSTATUS CTMAssetComponentDownloadingClass::stop(CTMAssetComponent* context)
{
	XDEBUG_DEFINE_FUNC(CTMAssetComponentDownloadingClass::stop)
	XSTATUS st = context->stopItem();
	if (st == XSTATUS_ASYNCHRONOUS)
	{
		//wait to stopped notification before notifying stopped to listeners
		context->setState(CTMAssetComponentStopping::getInstance());	
		return XSTATUS_OK;
	}
	else
	{
		STATE_CHECK_STATUS(context->closeItem());
		STATE_CHECK_STATUS(context->stopComponent());
		context->setState(CTMAssetComponentDone::getInstance());
		return XSTATUS_OK;		
	}
}

XSTATUS CTMAssetComponentDownloadingClass::started(CTMAssetComponent* context)
{
	XDEBUG_DEFINE_FUNC(CTMAssetComponentDownloadingClass::started)
	XSTATUS st;
	STATE_CHECK_STATUS(context->notifyStarted());
	return XSTATUS_OK;	
}

/************************************************************************/
/* CTMAssetComponentComplete                                            */
/************************************************************************/

CTMAssetComponentCompleteClass::CTMAssetComponentCompleteClass() {

}

XSTATUS CTMAssetComponentCompleteClass::download(CTMAssetComponent* context) {
	XDEBUG_DEFINE_FUNC(CTMAssetComponentCompleteClass::download)
	XSTATUS st;
	STATE_CHECK_STATUS(context->endComponent());
	return XSTATUS_OK;
}

/************************************************************************/
/* CTMAssetComponentStoppingClass                                       */
/************************************************************************/
CTMAssetComponentStoppingClass::CTMAssetComponentStoppingClass(){}

XSTATUS CTMAssetComponentStoppingClass::stopped(CTMAssetComponent* context)
{
	XDEBUG_DEFINE_FUNC(CTMAssetComponentStoppingClass::stopped)
	XSTATUS st;
	STATE_CHECK_STATUS(context->closeItem());
	STATE_CHECK_STATUS(context->stopComponent());
	context->setState(CTMAssetComponentDone::getInstance());
	return XSTATUS_OK;
}

XSTATUS CTMAssetComponentStoppingClass::complete(CTMAssetComponent* context, XI64 byteCount)
{
	XDEBUG_DEFINE_FUNC(CTMAssetComponentStoppingClass::complete)
	XSTATUS st;
	CTMTransferItemImp* item = (CTMTransferItemImp*)NULL;

	STATE_CHECK_STATUS(context->closeItem());

	STATE_CHECK_STATUS(context->getNextItem(&item));
	if (item) {
		//if more items in this context, then notify stopped and not completed,
		// since only one item has completed
		STATE_CHECK_STATUS(context->stopComponent());
		context->setState(CTMAssetComponentDone::getInstance());
	} else {
		//notify completed
		STATE_CHECK_STATUS(context->endComponent());
		context->setState(CTMAssetComponentComplete::getInstance());
	}
	return XSTATUS_OK;
}

/************************************************************************/
/* CTMAssetComponentFailureClass										*/
/* This state is active only when an error occurred in CTM				*/
/* (not an error from FT)												*/
/************************************************************************/
CTMAssetComponentFailureClass::CTMAssetComponentFailureClass(){}

XSTATUS CTMAssetComponentFailureClass::stopped(CTMAssetComponent* context)
{
	XDEBUG_DEFINE_FUNC(CTMAssetComponentFailureClass::stopped)
	failure(context, lastError);
	return XSTATUS_OK;
}

XSTATUS CTMAssetComponentFailureClass::complete(CTMAssetComponent* context, XI64 byteCount)
{
	XDEBUG_DEFINE_FUNC(CTMAssetComponentFailureClass::complete)
	failure(context, lastError);
	return XSTATUS_OK;
}

/************************************************************************/
/* CTMAssetComponentAlreadyCompleteClass                                */
/************************************************************************/
CTMAssetComponentAlreadyCompleteClass::CTMAssetComponentAlreadyCompleteClass(){}

XSTATUS CTMAssetComponentAlreadyCompleteClass::download(CTMAssetComponent* context)
{
	XDEBUG_DEFINE_FUNC(CTMAssetComponentAlreadyCompleteClass::download)
	XSTATUS st;
	STATE_CHECK_STATUS(context->endComponent());
	context->setState(CTMAssetComponentComplete::getInstance());
	return XSTATUS_OK;
}

/************************************************************************/
/* CTMAssetComponentDoneClass                                */
/************************************************************************/
CTMAssetComponentDoneClass::CTMAssetComponentDoneClass(){}

XSTATUS CTMAssetComponentDoneClass::download(CTMAssetComponent* context)
{
	return XSTATUS_OK;
}


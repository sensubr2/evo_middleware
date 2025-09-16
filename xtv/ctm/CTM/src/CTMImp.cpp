/* Next 2 lines must appear before ctm_common_int.h include, because it is used also by CTMEvent.hpp */
#include "ctm_ft_xdebug.h"
XDEBUG_DEFINE_FILE("CTMImp.cpp", CTM_FT)

#include "ctm_common_int.h"

using namespace CTM_NS;
using namespace FT_NS;

#ifndef _MSC_VER
#pragma instantiate StoragePool<CTMSessionProxy, CTM_SESSION_TABLE_SIZE>
#endif

/*===========================================================================*/
CTMImp::CTMImp() {}

/*===========================================================================*/
CTMImp::CTMImp(const CTMImp&) {}

/*===========================================================================*/
CTMImp& CTMImp::operator= (const CTMImp&) {
	return *this;
}

/*===========================================================================*/
CTM* CTM::getInstance() {
	static CTMImp i;
	return &i;
}

/*===========================================================================*/
XSTATUS CTMImp::init(Queue* queue) {
	queue_ = queue;
	CHECK_STATUS_AND_RETURN(!eventRegistration(), XSTATUS_ERROR);
	/* start the FT object */
	CHECK_STATUS_AND_RETURN(FT::getInstance()->init(queue_), XSTATUS_ERROR);
	return XSTATUS_OK;
}

/*===========================================================================*/
XSTATUS CTMImp::shutdown() {
	clear();
	/* shutdown the FT component */
	CHECK_STATUS_AND_RETURN(FT::getInstance()->shutdown(), XSTATUS_ERROR);
	/* TBD: Shouldn't order be the opposite - clear FT first and then clean up the sessions? */
	return XSTATUS_OK;
}

/*===========================================================================*/
bool CTMImp::eventRegistration() {
	MsgProcessor* msgProcessor = queue_->getMsgProcessor();

	if (!msgProcessor->registerEvent(CTM_DOWNLOAD_OPCODE, CTMDownloadEvent::getInstance()) ||
		!msgProcessor->registerEvent(CTM_ADD_STATE_LISTENER_OPCODE, CTMAddStateListenerEvent::getInstance()) ||
		!msgProcessor->registerEvent(CTM_ADD_PROGRESS_LISTENER_OPCODE, CTMAddProgressListenerEvent::getInstance()) ||
		!msgProcessor->registerEvent(CTM_REMOVE_STATE_LISTENER_OPCODE, CTMRemoveStateListenerEvent::getInstance()) ||
		!msgProcessor->registerEvent(CTM_REMOVE_PROGRESS_LISTENER_OPCODE, CTMRemoveProgressListenerEvent::getInstance()) ||
		!msgProcessor->registerEvent(CTM_CLOSE_OPCODE, CTMCloseEvent::getInstance()) ||
		!msgProcessor->registerEvent(CTM_ABORT_OPCODE, CTMAbortEvent::getInstance()) ||
		!msgProcessor->registerEvent(CTM_PROGRESS_OPCODE, CTMProgressEvent::getInstance()) ||
		!msgProcessor->registerEvent(CTM_COMPLETE_OPCODE, CTMCompleteEvent::getInstance()) ||
		!msgProcessor->registerEvent(CTM_FAILURE_OPCODE, CTMFailureEvent::getInstance()) ||
		!msgProcessor->registerEvent(CTM_IMPEXP_CALLBACK_OPCODE, CTMImpexpCallbackEvent::getInstance()) ||
		!msgProcessor->registerEvent(CTM_IMPEXP_ABORT_COMPLETE_OPCODE, CTMImpExpAbortCompleteEvent::getInstance()) ||
		!msgProcessor->registerEvent(CTM_STOP_OPCODE, CTMStopEvent::getInstance()) ||
		!msgProcessor->registerEvent(CTM_STARTED_OPCODE, CTMStartedEvent::getInstance()) ||
		!msgProcessor->registerEvent(CTM_STOPPED_OPCODE, CTMStoppedEvent::getInstance()) ||
		!msgProcessor->registerEvent(CTM_IMPEXP_SET_PROGRESS_THRESHOLD_OPCODE, CTMSetImpexpProgressThresholdEvent::getInstance()))
		return false;
	return true;
}

/*===========================================================================*/
void CTMImp::clear() {
	CTMSessionProxy* v;
	Iterator it(*this);
	while (it.next(&v)) {
		v->close();
	}
	StoragePool<CTMSessionProxy, CTM_SESSION_TABLE_SIZE>::clear();
}

/*===========================================================================*/
XSTATUS CTMImp::createSession(IMPEXP_HANDLE impExpSesion, 
				XCONNECTION xconnection, CTMTransferRequest* request,
				CTMSession** session) {
	int idx;
	XSTATUS stat = XSTATUS_OK;
	CTMSessionProxy* s = 0;
	*session = 0;

	if (!getFreeEntry(&idx, &s)) return CTM_ERR_CANT_ALLOCATE;
	stat = s->init(impExpSesion, xconnection, request);
	if (stat == XSTATUS_OK) {
		*session = s;
	}
	else {
		release(s);
	}
	return stat;
}

/*===========================================================================*/
CTMSession* CTMImp::getSessionByHandle(const CTM_SESSION_HANDLE handle) {
    CTMSessionProxy* retVal;
    return (getObjByIndex(handle, &retVal)) ? retVal : (CTMSession*)NULL;
} 

/*===========================================================================*/
CTM_SESSION_HANDLE CTMImp::getHandleBySession(CTMSession* session) {
	int handle;
	return (getIndexByObj((CTMSessionProxy*)session, &handle)) ? handle : -1;
}

/*===========================================================================*/
XSTATUS CTMImp::releaseSession(CTMSession* session) {
	if (!release((CTMSessionProxy*)session)) return CTM_ERR_CANT_ALLOCATE;
	return XSTATUS_OK;
}


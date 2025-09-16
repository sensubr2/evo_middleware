
/* Next 2 lines must appear before ft_common.h include, because it is used also by FTEvent.hpp */
#include "ctm_ft_xdebug.h"
XDEBUG_DEFINE_FILE("FTImp.cpp", CTM_FT)

#include "ft_common.h"
#ifdef CTM_MW_OTV
#include "FLM.h" /* TBD move to XMWInit */
#endif /* CTM_MW_OTV */

using namespace FT_NS;

#ifndef _MSC_VER
#pragma instantiate StoragePool<FTTransferProxy, FT_TRANSFER_TABLE_SIZE>
#endif /* _MSC_VER */

FTImp::FTImp() {}
FTImp::FTImp(const FTImp&) {}
FTImp& FTImp::operator= (const FTImp&) {
	return *this;
} 

FT* FT::getInstance() {
	static FTImp i;
	return &i;
}

FT_STATUS FTImp::init(Queue* queue) {
	queue_ = queue;
	CHECK_STATUS_AND_RETURN(!eventRegistration(), FT_EVENT_REG_ERROR);
#ifdef CTM_MW_OTV
	CHECK_STATUS_AND_RETURN(FLM_Run(X_NDS_OS_PRIORITY_30, 4*1024), FT_INTERNAL); /* Should be called by XMW Init */
#endif /* CTM_MW_OTV */
	MSAdapter::getInstance()->init();
	return FT_OK;
}

FT_STATUS FTImp::shutdown() {
	clear();
#ifdef CTM_MW_OTV
	FLM_Shutdown(); /* Should be called by XMWInit (where?) */
#endif /* CTM_MW_OTV */
	return FT_OK;
}

bool FTImp::eventRegistration() {
	MsgProcessor* msgProcessor = queue_->getMsgProcessor();
	if (!msgProcessor->registerEvent(FT_OPEN_OPCODE, FTOpenEvent::getInstance()) ||
		!msgProcessor->registerEvent(FT_SET_LISTENER_OPCODE, FTSetListenerEvent::getInstance()) ||
		!msgProcessor->registerEvent(FT_ADD_MONITOR_OPCODE, FTAddMonitorEvent::getInstance()) ||
		!msgProcessor->registerEvent(FT_REM_MONITOR_OPCODE, FTRemMonitorEvent::getInstance()) ||
		!msgProcessor->registerEvent(FT_CLOSE_OPCODE, FTCloseEvent::getInstance()) ||
		!msgProcessor->registerEvent(FT_MS_PROGRESS_OPCODE, FTMsProgressEvent::getInstance()) ||
		!msgProcessor->registerEvent(FT_MS_COMPLETE_OPCODE, FTMsCompleteEvent::getInstance()) ||
		!msgProcessor->registerEvent(FT_STOP_OPCODE, FTStopEvent::getInstance()) ||
		!msgProcessor->registerEvent(FT_MS_STOPPED_OPCODE, FTMsStoppedEvent::getInstance()) ||
		!msgProcessor->registerEvent(FT_MS_CLOSED_OPCODE, FTMsClosedEvent::getInstance()) ||
		!msgProcessor->registerEvent(FT_MS_OPENED_OPCODE, FTMsOpenedEvent::getInstance()) ||
		!msgProcessor->registerEvent(FT_MS_PREPARED_OPCODE, FTMsPreparedEvent::getInstance()) ||
		!msgProcessor->registerEvent(FT_MS_STARTED_OPCODE, FTMsStartedEvent::getInstance()) ||
		!msgProcessor->registerEvent(FT_MS_INFO_NFY_OPCODE, FTMsInfoNfyEvent::getInstance()) ||
		!msgProcessor->registerEvent(FT_MS_MON_STOPPED_OPCODE, FTMsMonStoppedEvent::getInstance()) ||
		!msgProcessor->registerEvent(FT_MS_FAILURE_OPCODE, FTMsFailureEvent::getInstance())) return false;
	return true;
}

void FTImp::clear() {
	FTTransferProxy* v;
	Iterator it(*this);
	while (it.next(&v)) {
		v->close();
	}
	StoragePool<FTTransferProxy, FT_TRANSFER_TABLE_SIZE>::clear();
}

FT_STATUS FTImp::createTransfer(FTTransfer** transfer) {
	FTTransferProxy* t = 0;
	int idx;
	if (!getFreeEntry(&idx, &t)) return FT_OBJ_POOL_IS_FULL;
	t->init();
	*transfer = t;
	return FT_OK;
}

FTTransfer* FTImp::getTransferByHandle(const FT_TransferHandle handle) {
	FTTransferProxy* retVal;
	return getObjByIndex(handle, &retVal) ? retVal : (FTTransfer*)NULL;
} 

FT_TransferHandle FTImp::getHandleByTransfer(FTTransfer* transfer) {
	int handle;
	return (getIndexByObj((FTTransferProxy*)transfer, &handle)) ? handle : -1;
}

FT_STATUS FTImp::releaseTransfer(FTTransfer* transfer) {
	if (!release((FTTransferProxy*)transfer)) return FT_OBJ_NOT_FOUND;
	return FT_OK;
}

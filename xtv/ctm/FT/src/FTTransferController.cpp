/* Next 2 lines must appear before ft_common.h include, because it is used also by FTEvent.hpp */
#include "ctm_ft_xdebug.h"
XDEBUG_DEFINE_FILE("FTTransferController.cpp", CTM_FT)

#include "ft_common.h"
#include "StatusCodesConverter.hpp"

using namespace FT_NS;
using namespace NDS_NS;

#define CHECK_FAILURE(exp) if (st=(exp)) break;
#define IF_FAILURE(st)  if ((st)) {\
	SM_TRAN(&FTTransferController::done);\
	return 0;\
}

#define FT_CHECK_STATUS(exp) \
	do { \
		FT_STATUS_TO_XSTATUS(exp); \
		if (XSTATUS_OK != xst) { \
			failureInFT(xst); \
			return 0; \
		} \
	} while(0)


FTTransferController::FTTransferController(FTTransferServant* servant)
: StateMachine((SMPseudoState)&FTTransferController::initial), servant_(servant)  {
	StateMachine::init();
}

void FTTransferController::init() {
	XI64SetLong(&lastCompletedData, 0, 0);
	lastFailureStatus = XSTATUS_OK;
	nNumMonitorsToWaitFor_ = 0;
	static const SMEvent ev = {FTS_START_SIG, 0};
	dispatch(&ev);
}

void FTTransferController::failureInFT(XSTATUS status, bool bCheckStatus) {
	//fatal error detected by FT. 

	bool bWait = false;
	//First, check if extended info is available according to the status-code
	if (bCheckStatus) {
		if ((status == XSTATUS_IP_ERR_CONTENT_GONE) || (status == XSTATUS_IP_ERR_OBJECT_REDIRECTED)) {
			//ask for redirected URL, and wait for response, before reporting error up.
			if (servant_->getMSExtendedInfo(MS_PDL_ITEM_INFO_TYPE_REDIRECTED_URL) == FT_OK) {
				//wait for response, in failure state
				lastFailureStatus = status;
				SM_TRAN(&FTTransferController::waitingForInfo);
				bWait = true;
			}
		}
	}

	if (!bWait) {
		//stop transfer.
		lastFailureStatus = status;
		endMSItem((SMState)&FTTransferController::failure);
	}
}

void FTTransferController::endMSItem(SMState newState) {
	//first - stop all item's monitors asynchronously. Only after being notified that all monitors were stopped,
	// stop and close the item itself
	bool bEndDone = false;
	int numMonitors = 0;
	FT_STATUS stat = servant_->stopMSItemMonitors(numMonitors);

	if ((stat != FT_OK) || (numMonitors < 1)) {
		//No need to wait for monitors to be stopped.
		if (servant_->stopMSItem() != FT_OK) {
			//stop failed, try close.
			if (servant_->closeMSItem() != FT_OK) {
				//close also failed, despair and just inform the listener (CTM)
				if (newState == (SMState)&FTTransferController::failure) {
					servant_->failureTransfer(lastFailureStatus);
				}
				else if (newState == (SMState)&FTTransferController::completing) {
					servant_->completeTransfer(lastCompletedData);
				}
				else if (newState == (SMState)&FTTransferController::stopping) {
					servant_->stoppedTransfer();
				}
				SM_TRAN(&FTTransferController::done);
				bEndDone = true;
			}
		}
	}
	else {
			nNumMonitorsToWaitFor_ += numMonitors;
	}

	if (!bEndDone) {
		//move to the relevant state and wait for notifications
		SM_TRAN(newState);
	}
}

void FTTransferController::stopMSItemMonitor(XULONG monitorId) {

	FT_STATUS stat = servant_->stopMSMonitor(monitorId);
	if (stat == FT_OK) {
		nNumMonitorsToWaitFor_++;
	}
}

void FTTransferController::initial(SMEvent const *) {
	SM_INIT(&FTTransferController::ready);
}

#ifdef _MSC_VER
bool FTTransferController::isReady() {
	return 0 != isIn((SMState)&FTTransferController::ready);
}
bool FTTransferController::isIdle() {
	return 0 != isIn((SMState)&FTTransferController::idle);
}
bool FTTransferController::isStopping() {
	return 0 != isIn((SMState)&FTTransferController::stopping);
}
bool FTTransferController::isOpening() {
	return 0 != isIn((SMState)&FTTransferController::opening);
}
bool FTTransferController::isRunning() {
	return 0 != isIn((SMState)&FTTransferController::running);
}
bool FTTransferController::isCompleting() {
	return 0 != isIn((SMState)&FTTransferController::completing);
}
bool FTTransferController::isFailure() {
	return 0 != isIn((SMState)&FTTransferController::failure);
}
bool FTTransferController::isWaitingForInfo() {
	return 0 != isIn((SMState)&FTTransferController::waitingForInfo);
}
bool FTTransferController::isDone() {
	return 0 != isIn((SMState)&FTTransferController::done);
}
bool FTTransferController::isClosed() {
	return 0 != isIn((SMState)&FTTransferController::closed);
}
#endif

SMSTATE FTTransferController::ready(SMEvent const *e) {
	FT_STATUS st = FT_OK;
	switch (e->sig) {
		case FTS_START_SIG:
			SM_TRAN(&FTTransferController::idle);
			return 0;					
	}
	IF_FAILURE(st);
	return (SMSTATE)&FTTransferController::top;
}

SMSTATE FTTransferController::idle(SMEvent const *e) {
	XSTATUS xst = XSTATUS_OK;
	switch (e->sig) {
		case FTS_OPEN_SIG:
			{
				nNumMonitorsToWaitFor_ = 0;
				TransferOpenData* data = (TransferOpenData*)e->data;
				FT_CHECK_STATUS(servant_->openTransfer(data->source, data->sink, data->xconnection));
				SM_TRAN(&FTTransferController::opening);
				return 0;
			}
		case FTS_CLOSE_SIG:
			servant_->closeTransfer();
			SM_TRAN(&FTTransferController::closed);
			return 0;
	}
	return (SMSTATE)&FTTransferController::ready;
}

SMSTATE FTTransferController::closed(SMEvent const *e) {
	switch (e->sig) {
		case FTS_CLOSE_SIG:
			return 0; //ignore
	}
	return (SMSTATE)&FTTransferController::ready;
}

SMSTATE FTTransferController::opening(SMEvent const *e) {
	FT_STATUS st = FT_OK;
	XSTATUS xst = XSTATUS_OK;
	XULONG* pMonId;
	XSTATUS* pSt;
	switch (e->sig) {
		case FTS_TRANSFER_OPENED_SIG:
			FT_CHECK_STATUS(servant_->prepareMSItem());
			//stay in opening state
			return 0;
		case FTS_TRANSFER_PREPARED_SIG:
			FT_CHECK_STATUS(servant_->runMSItem());
			//stay in opening state
			return 0;
		case FTS_STOP_SIG:
			endMSItem((SMState)&FTTransferController::stopping);
			return 0;
		case FTS_STOP_MON_SIG:
			pMonId = (XULONG*)e->data;
			stopMSItemMonitor(*pMonId);
			return 0;
		case FTS_TRANSFER_STARTED_SIG:
			servant_->startedTransfer();
			SM_TRAN(&FTTransferController::running);
			return 0;
		case FTS_TRANSFER_FAILURE_SIG:
			pSt = (XSTATUS*)e->data;
			failureInFT(*pSt);
			return 0;
		case FTS_TRANSFER_MON_STOPPED_SIG:
			nNumMonitorsToWaitFor_--;
			//destroy the stopped monitor
			pMonId = (XULONG*)e->data;
			servant_->destroyMSMonitor(*pMonId);
			return 0;
	}
	IF_FAILURE(st);
	return (SMSTATE)&FTTransferController::ready;
}

SMSTATE FTTransferController::running(SMEvent const *e) {
	FT_STATUS st = FT_OK;
	ProgressReportData* progressData;
	XI64_Size*	pByteCount;
	XI64		byteCount;
	XULONG* pMonId;
	XSTATUS* pSt;
	switch (e->sig) {
		case FTS_TRANSFER_COMPLETE_SIG:
			pByteCount = (XI64_Size*)e->data;
			XI64SetLong(&lastCompletedData, pByteCount->size_high, pByteCount->size_low);
			endMSItem((SMState)&FTTransferController::completing);			
			return 0;
		case FTS_TRANSFER_PROGRESS_SIG:
			progressData = (ProgressReportData*)e->data;
			XI64SetLong(&byteCount, progressData->byteCount.size_high, progressData->byteCount.size_low);
			servant_->progressTransfer(progressData->monitorId, byteCount, progressData->timeStamp);
			return 0;
		case FTS_STOP_SIG:
			endMSItem((SMState)&FTTransferController::stopping);
			return 0;			
		case FTS_STOP_MON_SIG:
			pMonId = (XULONG*)e->data;
			stopMSItemMonitor(*pMonId);
			return 0;
		case FTS_TRANSFER_FAILURE_SIG:
			pSt = (XSTATUS*)e->data;
			failureInFT(*pSt);
			return 0;
		case FTS_TRANSFER_MON_STOPPED_SIG:
			nNumMonitorsToWaitFor_--;
			//destroy the stopped monitor
			pMonId = (XULONG*)e->data;
			servant_->destroyMSMonitor(*pMonId);
			return 0;
		}
	IF_FAILURE(st);
	return (SMSTATE)&FTTransferController::ready;
}

SMSTATE FTTransferController::completing(SMEvent const *e) {
	FT_STATUS st = FT_OK;
	XSTATUS* pst;
	XULONG* pMonId;
	switch (e->sig) {
		case FTS_TRANSFER_MON_STOPPED_SIG:
			nNumMonitorsToWaitFor_--;
			//destroy the stopped monitor
			pMonId = (XULONG*)e->data;
			servant_->destroyMSMonitor(*pMonId);
			if (nNumMonitorsToWaitFor_ == 0) {
				//all monitors were stopped, now stop the MsItem.
				if (servant_->stopMSItem() != FT_OK) {
					if (servant_->closeMSItem() != FT_OK) {
						servant_->completeTransfer(lastCompletedData);
						SM_TRAN(&FTTransferController::done);
					}
				}
			}
			return 0;
		case FTS_TRANSFER_STOPPED_SIG:
			if (servant_->closeMSItem() != FT_OK) {
				servant_->completeTransfer(lastCompletedData);
				SM_TRAN(&FTTransferController::done);				
			}
			return 0;
		case FTS_TRANSFER_FAILURE_SIG:
			pst = (XSTATUS*)e->data;
			lastFailureStatus = *pst;
			if (nNumMonitorsToWaitFor_ > 0) {
				//in the middle of stopping monitors. just move to failure state.
				SM_TRAN(&FTTransferController::failure);
			}
			else {
				if (servant_->closeMSItem() == FT_OK) {
					SM_TRAN(&FTTransferController::failure);
				}
				else {
					servant_->failureTransfer(lastFailureStatus);
					SM_TRAN(&FTTransferController::done);
				}
			}
			return 0;
		case FTS_TRANSFER_CLOSED_SIG:
			servant_->completeTransfer(lastCompletedData);
			SM_TRAN(&FTTransferController::done);
			return 0;
	}
	IF_FAILURE(st);
	return (SMSTATE)&FTTransferController::ready;
}

SMSTATE FTTransferController::stopping(SMEvent const *e) {
	FT_STATUS st = FT_OK;
	XSTATUS* pst;
	XULONG* pMonId;
	XI64_Size* pByteCount;
	switch (e->sig) {
		case FTS_TRANSFER_MON_STOPPED_SIG:
			nNumMonitorsToWaitFor_--;
			//destroy the stopped monitor
			pMonId = (XULONG*)e->data;
			servant_->destroyMSMonitor(*pMonId);
			if (nNumMonitorsToWaitFor_ == 0) {
				//all monitors were stopped, now stop the MsItem.
				if (servant_->stopMSItem() != FT_OK) {
					if (servant_->closeMSItem() != FT_OK) {
						servant_->stoppedTransfer();
						SM_TRAN(&FTTransferController::done);
					}
				}
			}
			return 0;
		case FTS_TRANSFER_STOPPED_SIG:
			if (servant_->closeMSItem() != FT_OK) {
				servant_->stoppedTransfer();
				SM_TRAN(&FTTransferController::done);
			}
			return 0;
		case FTS_TRANSFER_COMPLETE_SIG:
			pByteCount = (XI64_Size*)e->data;
			XI64SetLong(&lastCompletedData, pByteCount->size_high, pByteCount->size_low);
			if (nNumMonitorsToWaitFor_ > 0) {
				//in the middle of stopping monitors. just move to completing state.
				SM_TRAN(&FTTransferController::completing);
			}
			else {
				if  (servant_->closeMSItem() == FT_OK) {
					SM_TRAN(&FTTransferController::completing);
				}
				else {
					servant_->completeTransfer(lastCompletedData);
					SM_TRAN(&FTTransferController::done);
				}
			}
			return 0;
		case FTS_TRANSFER_FAILURE_SIG:
			pst = (XSTATUS*)e->data;
			lastFailureStatus = *pst;

			if (nNumMonitorsToWaitFor_ > 0) {
				//in the middle of stopping monitors. just move to failure state.
				SM_TRAN(&FTTransferController::failure);
			}
			else {
				if (servant_->closeMSItem() == FT_OK) {
					SM_TRAN(&FTTransferController::failure);
				}
				else {
					servant_->failureTransfer(lastFailureStatus);
					SM_TRAN(&FTTransferController::done);
				}
			}
			return 0;
		case FTS_TRANSFER_CLOSED_SIG:
			servant_->stoppedTransfer();
			SM_TRAN(&FTTransferController::done);
			return 0;
	}
	IF_FAILURE(st);
	return (SMSTATE)&FTTransferController::ready;
}

SMSTATE FTTransferController::failure(SMEvent const *e) {
	FT_STATUS st = FT_OK;
	XULONG* pMonId;
	switch (e->sig) {
		case FTS_TRANSFER_MON_STOPPED_SIG:
			nNumMonitorsToWaitFor_--;
			//destroy the stopped monitor
			pMonId = (XULONG*)e->data;
			servant_->destroyMSMonitor(*pMonId);
			if (nNumMonitorsToWaitFor_ == 0) {
				//all monitors were stopped, now stop the MsItem.
				if (servant_->stopMSItem() != FT_OK) {
					if (servant_->closeMSItem() != FT_OK) {
						if (lastFailureStatus != XSTATUS_OK) {
							servant_->failureTransfer(lastFailureStatus);
						}
						else
						{
							servant_->failureTransfer(XSTATUS_ERROR);
						}
						SM_TRAN(&FTTransferController::done);
					}
				}
			}
			return 0;
		case FTS_TRANSFER_STOPPED_SIG:
		case FTS_TRANSFER_COMPLETE_SIG:
		case FTS_TRANSFER_FAILURE_SIG:
			//If still waiting for monitors to be stopped, do nothing.
			if (nNumMonitorsToWaitFor_ == 0) {
				if (servant_->closeMSItem() != FT_OK) {
					if (lastFailureStatus != XSTATUS_OK) {
						servant_->failureTransfer(lastFailureStatus);
					}
					else
					{
						servant_->failureTransfer(XSTATUS_ERROR);
					}
					SM_TRAN(&FTTransferController::done);
				}
			}
			return 0;
		case FTS_TRANSFER_CLOSED_SIG:
			if (lastFailureStatus != XSTATUS_OK) {
				servant_->failureTransfer(lastFailureStatus);
			}
			else
			{
				servant_->failureTransfer(XSTATUS_ERROR);
			}
			SM_TRAN(&FTTransferController::done);
			return 0;
	}
	IF_FAILURE(st);
	return (SMSTATE)&FTTransferController::ready;
}

SMSTATE FTTransferController::done(SMEvent const *e) {
	FT_STATUS st = FT_OK;
	switch (e->sig) {
		case FTS_CLOSE_SIG:
			servant_->closeTransfer();
			SM_TRAN(&FTTransferController::closed);
			return 0;
	}
	IF_FAILURE(st);
	return (SMSTATE)&FTTransferController::ready;
}

SMSTATE FTTransferController::waitingForInfo(SMEvent const *e) {
	FT_STATUS st = FT_OK;
	switch (e->sig) {
		case FTS_TRANSFER_INFO_NFY_SIG:
			//got extended info from MS. now continue the regular treatment for error.
			failureInFT(lastFailureStatus, false);
			return 0;
	}
	IF_FAILURE(st);
	return (SMSTATE)&FTTransferController::ready;
}


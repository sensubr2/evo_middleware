#ifndef _INCLUDE_FTTRANSFERCONTROLLER_HPP_
#define _INCLUDE_FTTRANSFERCONTROLLER_HPP_

#include <ms.h>
#include "ct_types.h"
#include "statemachine.h"
#include "FTTransferServant.hpp"

namespace FT_NS {

    using namespace NDS_NS;

    enum {
		FTS_START_SIG = SM_USER_SIG,
		FTS_OPEN_SIG,
		FTS_CLOSE_SIG,
		FTS_STOP_SIG,
		FTS_STOP_MON_SIG,
		FTS_TRANSFER_OPENED_SIG,
		FTS_TRANSFER_PREPARED_SIG,
		FTS_TRANSFER_STARTED_SIG,
		FTS_TRANSFER_STOPPED_SIG,
		FTS_TRANSFER_CLOSED_SIG,
		FTS_TRANSFER_COMPLETE_SIG,
		FTS_TRANSFER_FAILURE_SIG,
		FTS_TRANSFER_PROGRESS_STOPPED_SIG,
		FTS_TRANSFER_PROGRESS_SIG,
		FTS_TRANSFER_INFO_NFY_SIG,
		FTS_TRANSFER_MON_STOPPED_SIG
	};
	struct TransferOpenData {
		FTSource* source;
		FTSink* sink;
		XCONNECTION xconnection;
	};

	struct XI64_Size {
		XLONG	size_high;
		XULONG	size_low;
	};

	struct ProgressReportData {
		XULONG			monitorId;
		XI64_Size		byteCount;
		unsigned int	timeStamp;
	};

	class FTTransferController : public StateMachine {
	public:
		FTTransferController(FTTransferServant* servant);
		void init();
#ifdef _MSC_VER
		bool isReady();
		bool isIdle();
		bool isStopping();
		bool isOpening();
		bool isRunning();
		bool isCompleting();
		bool isFailure();
		bool isWaitingForInfo();
		bool isDone();
		bool isClosed();
#endif

	private:
		void initial(SMEvent const *e);
		void failureInFT(XSTATUS status, bool bCheckStatus = true);
		void endMSItem(SMState newState);
		void stopMSItemMonitor(XULONG monitorId);
		SMSTATE ready(SMEvent const *e);
			SMSTATE idle(SMEvent const *e);
			SMSTATE stopping(SMEvent const *e);
			SMSTATE opening(SMEvent const *e);
			SMSTATE running(SMEvent const *e);
			SMSTATE completing(SMEvent const *e);
			SMSTATE failure(SMEvent const *e);
			SMSTATE waitingForInfo(SMEvent const *e);
			SMSTATE done(SMEvent const *e);
			SMSTATE closed(SMEvent const *e);

	private:
		FTTransferServant* servant_;
		XSTATUS		lastFailureStatus;
		XI64		lastCompletedData;
		int			nNumMonitorsToWaitFor_;
	};
}

#endif /* _INCLUDE_FTTRANSFERCONTROLLER_HPP_ */

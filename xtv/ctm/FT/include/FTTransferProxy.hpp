#ifndef _INCLUDE_FTTRANSFERPROXY_HPP_
#define _INCLUDE_FTTRANSFERPROXY_HPP_

#include "FT.hpp"
#include "FTTransferServant.hpp"
#include "FTTransferController.hpp"

namespace FT_NS {

	class FTTransferProxy : public FTTransfer {
	public:
		FTTransferProxy();

		// Asynch methods
		FT_STATUS open(FTSource* source, FTSink* sink, XCONNECTION xconnection);
		FT_STATUS setListener(FTListener* listener, XULONG byteThreshold,
			XDURATION minTimeInterval, XDURATION maxTimeInterval);
		FT_STATUS addProgressMonitor(XULONG bytesThreshold, XDURATION minDuration, XDURATION maxDuration,
			XULONG listener);
		FT_STATUS removeProgressMonitor(XULONG monitorId);
		FT_STATUS close();
		FT_STATUS stop();

		FT_STATUS opened();
		FT_STATUS prepared();
		FT_STATUS started();
		FT_STATUS progress(XULONG monitorId, XI64 byteCount, XULONG timeStamp);
		FT_STATUS complete(XI64 byteCount);
		FT_STATUS stopped();
		FT_STATUS closed();
		FT_STATUS failure(XSTATUS reason);
		FT_STATUS infoNotified();
		FT_STATUS monStopped(XULONG monitorId);

		//Synch methods
		FT_STATUS init();
		FT_STATUS release();
		FT_STATUS getLastError(FT_STATUS* errorCode);
		FT_STATUS getLastInfo(FT_NFY_EXT_INFO_TYPE* infoType, FT_NFY_EXT_INFO_VAL* infoVal);
		FT_TransferHandle getHandle();
		FTListener* getListener();

		FTTransferController* getController() { return &controller_; }
		FTTransferServant* getServant() { return &servant_; }

	protected:
		FTTransferController controller_;
		FTTransferServant servant_;
	};
}

#endif /* _INCLUDE_FTTRANSFERPROXY_HPP_ */

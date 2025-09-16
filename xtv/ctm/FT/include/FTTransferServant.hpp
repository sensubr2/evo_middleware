#ifndef _INCLUDE_FTTRANSFERSERVANT_HPP_
#define _INCLUDE_FTTRANSFERSERVANT_HPP_

#include "MSAdapter.hpp"
#include "FT.hpp"

namespace FT_NS {
    using namespace NDS_NS;

	class FTTransferProxy;
	class FTTransferServant : public MSAdapterListener {
	public:
		FT_STATUS init(FTTransferProxy* proxy);
		FT_STATUS setFTListener(FTListener* listener, XULONG byteThreshold, 
			XDURATION minTimeInterval, XDURATION maxTimeInterval);
		FT_STATUS addFTProgressMonitor(XULONG listener, XULONG bytesThreshold, 
			XDURATION minDuration, XDURATION maxDuration);

		FT_STATUS openTransfer(FTSource* source, FTSink* sink, XCONNECTION xconnection);
		FT_STATUS prepareMSItem();
		FT_STATUS runMSItem();
		FT_STATUS closeTransfer();
		FT_STATUS closeMSItem();
		FT_STATUS progressTransfer(XULONG monitorId, XI64 currByteCount, XULONG timeStamp);
		FT_STATUS completeTransfer(XI64 currByteCount);
		FT_STATUS failureTransfer(XSTATUS reason);
		FT_STATUS stopMSItem();
		FT_STATUS stoppedTransfer();
		FT_STATUS startedTransfer();
		FT_STATUS getMSExtendedInfo(MS_PDL_ITEM_INFO_TYPE request_type);
		FT_STATUS stopMSItemMonitors(int & numMonitors);
		FT_STATUS stopMSMonitor(XULONG monitorId);
		FT_STATUS destroyMSMonitor(XULONG monitorId);

		// from MSAdapterListener interface
		void opened();
		void prepared();
		void started();
		void progress(XULONG monitorId, XI64 byteCount, XULONG timeStamp);
		void complete(XI64 byteCount);
		void stopped();
		void closed();
		void failure(XSTATUS reason);
		void nfyInfo(MS_STATUS status, const MS_PDL_ITEM_INFO *p_info);
		void monStopped(XULONG monitorId);

		FT_STATUS getLastError() { return error_; }
		FTListener* getListener() { return listener_; }
		FT_STATUS getLastInfo(FT_NFY_EXT_INFO_TYPE* infoType, FT_NFY_EXT_INFO_VAL* infoVal);

#ifdef _MSC_VER // for test only
		bool isFreed() { return !msItem_ && !source_ && !sink_; }
		FTTransferProxy* getFTTransferProxy() { return proxy_; }
		FTSource* getFTSource() { return source_; }
		FTSink* getFTSink() { return sink_; }
		FTListener* getFTListener() { return listener_; }
		XCONNECTION getXCONNECTION() { return xconnection_; }
		unsigned int getByteThreshold() { return byteThreshold_; }
		unsigned int getMinTimeInterval() { return minTimeInterval_; }
		unsigned int getMaxTimeInterval() { return maxTimeInterval_; }
		MSItemAdapter* getMSItemAdapter() { return msItem_; }
		char* getMsItemInfo() { return msItemInfo_; }
		void setSourceSink(FTSource* source, FTSink* sink) { source_ = source; sink_ = sink; }
		FT_STATUS getError() { return error_; }
#endif

	protected:
		FTTransferProxy* proxy_;
		FTSource* source_;
		FTSink* sink_;
		FTListener* listener_;
		XCONNECTION xconnection_;
		XULONG byteThreshold_;
		XULONG minTimeInterval_;
		XULONG maxTimeInterval_;
		MSItemAdapter* msItem_;
		char msItemInfo_[IP_DEFS_MAX_HTTP_URL_LEN*2];
		FT_STATUS error_;
		MS_PDL_ITEM_INFO lastMSItemInfo_;
		char msRedirectedUrl_[IP_DEFS_MAX_HTTP_URL_LEN];

	private:
		const char* getItemInfo();
	};
}

#endif /* _INCLUDE_FTTRANSFERSERVANT_HPP_*/

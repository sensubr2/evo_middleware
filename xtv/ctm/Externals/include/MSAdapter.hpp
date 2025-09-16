#ifndef _INCLUDE_MSADAPTER_HPP_
#define _INCLUDE_MSADAPTER_HPP_

#include "xtv.h"
#include "storagepool.h"
#include "ct_types.h"
extern "C" {
 #include "ms.h"
 #include "ms_pdl.h"
}

#define CHECK_MS_STATUS(st) \
	do { MS_STATUS s = st; if (MS_STATUS_OK != s) return s;} while(0)


namespace NDS_NS {
	enum MSAdapterDefs {
		MS_ITEM_TABLE_SIZE = 4,
		MS_ITEM_MAX_MONITORS = 10
	};

	class MSAdapterListener {
	public:
		virtual void opened() = 0;
		virtual void prepared() = 0;
		virtual void started() = 0;
		virtual void progress(XULONG monitorId, XI64 byteCount, XULONG timeStamp) = 0;
		virtual void complete(XI64 byteCount) = 0;
		virtual void stopped() = 0;
		virtual void closed() = 0;
		virtual void failure(XSTATUS reason) = 0;
		virtual void nfyInfo(MS_STATUS status, const MS_PDL_ITEM_INFO *p_info) = 0;
		virtual void monStopped(XULONG monitorId) = 0;
	};

	class MSItemAdapter {
	public:
		MSItemAdapter();
		virtual ~MSItemAdapter();

		MS_STATUS init(XCONNECTION xcon, MSAdapterListener* listener,
			unsigned int byteThreshold, unsigned int minTimeInterval,
			unsigned int maxTimeInterval);
		MS_STATUS open(MS_XCON_TYPE xconType, const char* itemExtInfo);
		MS_STATUS prepare(const char* itemExtInfo);
		MS_STATUS run();
		MS_STATUS stop();
		MS_STATUS close();
		MS_STATUS startMonitor(XULONG byteThreshold, XULONG minTimeInterval, 
			XULONG maxTimeInterval, XULONG& monitorId);
		MS_STATUS stopAllMonitors(int &numMonitors);
		MS_STATUS stopMonitor(XULONG monitorId);
		MS_STATUS destroyMonitor(XULONG monitorId);
		MS_STATUS getExtendedInfo(MS_PDL_ITEM_INFO_TYPE request_type);

		XCONNECTION getXConnection() { return xcon_; }
		void stateChanged(MS_STATUS status, MS_ITEM_STATE newState);
		void complete();
		void progress(XULONG monitorId, XI64 byteCount, XULONG timeStamp);
		void failure(MS_STATUS status);
		void nfyInfo(MS_STATUS status, const MS_PDL_ITEM_INFO *p_info);
		void monStopped(XULONG monitorId);

	private:
		XI64 byteCount_;
		XCONNECTION xcon_;
		XULONG monitorId_;
		MSAdapterListener* listener_;
		MS_STATUS status_;
		bool isEof_;
		XULONG byteThreshold_;
		XULONG minTimeInterval_;
		XULONG maxTimeInterval_;
		XULONG monitorsArr_[MS_ITEM_MAX_MONITORS];
		int numMonitorsUsed;

		bool isSendProgress();
	};

	class MSAdapter : public StoragePool<MSItemAdapter, MS_ITEM_TABLE_SIZE> {
	private:
		MSAdapter();
		// private copy constructor and assignment operator to avoid object copying
		MSAdapter(const MSAdapter&);
		MSAdapter& operator= (const MSAdapter&);

	public:
		static MSAdapter* getInstance();
		MS_STATUS init();
		MS_STATUS shutdown();

		MS_STATUS createItem(XCONNECTION xcon, MSAdapterListener* listener,
			unsigned int byteThreshold, unsigned int minTimeInterval,
			unsigned int maxTimeInterval, MSItemAdapter** item);
		MS_STATUS releaseItem(MSItemAdapter* item);
		MS_STATUS getItemByXConnection(XCONNECTION xcon, MSItemAdapter** item);

		static void MSEofReached(XCONNECTION xcon, XBOOL is_end_of_file);
		static void MSStateChanged(XCONNECTION xcon, MS_STATUS status,
			MS_ITEM_STATE newState);
		static void MSMonitorEvent(XCONNECTION xcon, XULONG monitorId,
			MS_STATUS status, const MS_ITEM_EVENT *p_event);
		static void MSNfyInfo(XCONNECTION xcon, MS_STATUS status, const MS_PDL_ITEM_INFO *p_info);
	};
}

#endif /* _INCLUDE_MSADAPTER_HPP_ */

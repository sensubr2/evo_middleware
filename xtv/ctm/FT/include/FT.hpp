#ifndef _INCLUDE_FT_HPP_
#define _INCLUDE_FT_HPP_

#include <xtvtypes.h>
#include "ft_types.h"
#include "ft_status.h"
#include "ct_types.h"
#include "Queue.hpp"

namespace FT_NS {

	class FTSource;
	class FTSink;
	class FTTransfer;

	class FTListener {
	public:
		virtual ~FTListener() {}
		virtual void notifyState( const FTTransfer* transfer, FT_TriggerEvent event, 
			XI64 currByteCount, XSTATUS errorCode = XSTATUS_OK) = 0;
		virtual void notifyProgress(const FTTransfer* transfer, FT_TriggerEvent event, XULONG monitorId, 
			XI64 currByteCount, XULONG currTimeStamp, XI64 totalFileBytes) = 0;

		virtual void attachMonitorToHandle(XULONG monitorId, XULONG handle) {};
		virtual void setInitialMonitorId(XULONG monitorId) {};
	};

/*
	class FTProgressListener {
	public:
		virtual ~FTProgressListener() {}
		virtual void notify(const FTTransfer* transfer, FT_TriggerEvent event, 
			CT_size_t byteCount) = 0;
	};
*/

	/** @brief Interface class for the FT transfer.
	*/
	class FTTransfer {
	public:
		/** @brief Destructor
		*/
		virtual ~FTTransfer() {}
		virtual FT_STATUS open(FTSource* source, FTSink* sink, XCONNECTION xconnection) = 0;
		virtual FT_STATUS setListener(FTListener* listener, XULONG byteThreshold,
			XDURATION minTimeInterval, XDURATION maxTimeInterval) = 0;
		virtual FT_STATUS addProgressMonitor(XULONG bytesThreshold, XDURATION minDuration, XDURATION maxDuration,
			XULONG listener) = 0;
		virtual FT_STATUS removeProgressMonitor(XULONG monitorId) = 0;
		virtual FT_STATUS close() = 0;
		virtual FT_STATUS stop() = 0;

		virtual FT_STATUS getLastError(FT_STATUS* errorCode) = 0;
		virtual FT_STATUS getLastInfo(FT_NFY_EXT_INFO_TYPE* infoType, FT_NFY_EXT_INFO_VAL* infoVal) = 0;
		virtual FT_TransferHandle getHandle() = 0;
		virtual FTListener* getListener() = 0;
	};

	class FTSourceSinkFactory {
	public:
		static FTSourceSinkFactory* getInstance();
		virtual ~FTSourceSinkFactory() {}
		virtual FT_STATUS createUrlSource(const char* url, XI64 offset, 
			XI64 length, FTSource** source) = 0;
		virtual FT_STATUS createUrlSink(const char* url, XI64 offset, 
			SinkFS fsType, FTSink** sink) = 0;
		virtual FTSource* getUrlSourceByHandle(const FT_SourceHandle handle) = 0;
		virtual FTSink* getUrlSinkByHandle(const FT_SinkHandle handle) = 0;
	};

	/** @brief Interface class for the FT component (singleton).
	*/
	class FT {
	public:
		/** @brief Retrieve the instance of the FT object. 
			@return the instance of the FT singleton.
		*/
		static FT* getInstance();
		/** @brief Destructor
		*/
		virtual ~FT() {}
		/** @brief Initialize the FT.
			@param[in] queue  Task message queue for the FT.
			@return FT_OK if FT successfully initialized.
			@return other error status values in case of error.
		*/
		virtual FT_STATUS init(NDS_NS::Queue* queue) = 0;
		/** @brief Terminates the FT.
			@return FT_OK if FT successfully terminated.
			@return other error status values in case of error.
		*/
		virtual FT_STATUS shutdown() = 0;

		/** @brief Creates an FT transfer.
			@param[out] The new transfer created.
			@return FT_OK if FT successfully initialized.
			@return other error status values in case of error.
		*/
		virtual FT_STATUS createTransfer(FTTransfer** transfer) = 0;
		/** @brief Retrieves the FT transfer for a given transfer handle.
			@param[in] handle  Transfer handle of the transfer.
			@return FT transfer object corresponding to the transfer handle.
		*/
		virtual FTTransfer* getTransferByHandle(const FT_TransferHandle handle) = 0;
		/** @brief Retrieves the FT transfer handle for a given FT transfer.
			@param[in] transfer  FT transfer.
			@return FT transfer handle corresponding to the transfer.
		*/
		virtual FT_TransferHandle getHandleByTransfer(FTTransfer* transfer) = 0; 
		/** @brief Retrieves the FT task message queue.
			@return FT task message queue.
		*/
		virtual NDS_NS::Queue* getQueue() = 0;
	};
}
#endif /* _INCLUDE_FT_HPP_ */

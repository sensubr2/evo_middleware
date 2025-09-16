#ifndef _INCLUDE_CTMSESSIONSERVANT_HPP_
#define _INCLUDE_CTMSESSIONSERVANT_HPP_

#include "ctm_common.h"
#include "CTMListenerAdapter.hpp"
#include "CTM.hpp"
#include "FT.hpp"
#include "ImpExpAdapter.hpp"
#include "CTMTransferRequestImp.hpp"
#include "storagepool.h"

namespace CTM_NS {
	using namespace NDS_NS;

	enum CTMMonitorDefs {
		CTM_INITIAL_BYTE_THRESHOLD = 1000000 /**< Initial byte-threshold for monitoring of download progress. */
	};

	class CTMSessionProxy;
	class CTMSessionServant : public FT_NS::FTListener {
    public:
		XSTATUS init(IMPEXP_HANDLE ieHandle, XCONNECTION xconnection,
			CTMTransferRequest* request, CTMSessionProxy* proxy);
		void close();

		//XSTATUS setCTMProgressListener(CTMListener* listener);
		XSTATUS addCTMStateListener(CTM_LISTENER_HANDLE listener);
		XSTATUS removeCTMStateListener(CTM_LISTENER_HANDLE listener);
		XSTATUS addCTMProgressListener(CTM_LISTENER_HANDLE listener);
		XSTATUS removeCTMProgressListener(CTM_LISTENER_HANDLE listener);
		void	resetMonitorRequestsInFT();
		void	resetTransferListeners();

		XSTATUS handleImpExpEvent(IMPEXP_CALLBACK_EVENT event);
        XSTATUS setImpexpProgressThreshold(unsigned int threshold);
		//static void	impexpCallback (IMPEXP_HANDLE handle, IMPEXP_CALLBACK_EVENT event,
		//						XSTATUS stat, void* tag);

		XSTATUS notifyFailureMetadata(XSTATUS reason);
		XSTATUS notifyFailureContent(XSTATUS reason);
		XSTATUS notifyProgressToListeners(XULONG monitorId, XI64 byteCount, XULONG timeStamp, XI64 totalFileBytes);
		XSTATUS notifyProgressStoppedToListeners();
		XSTATUS notifyStateToListeners(CTM_CONTENT_TYPE tranfer_type, CTM_TRANSFER_EVENT event, CTM_TRANSFER_ERROR error = 0);
		bool isMetadataReady();

        XSTATUS startMetadata();
		//Notifies ctm clients of ctm meta data started event
		XSTATUS notifyStartedMetadata();
		//Notifies ctm clients of ctm meta data stopped event
		XSTATUS notifyStoppedMetadata();
        XSTATUS finishMetadata();

        XSTATUS startContent();
		//notifies ctm clients of ctm meta data started event
		XSTATUS notifyStartedContent();
		//notifies ctm clients of ctm meta data stopped event
		XSTATUS notifyStoppedContent();
        XSTATUS finishContent();

        XSTATUS getNextContentItem(CTMTransferItemImp** item);
        XSTATUS getNextMetadataItem(CTMTransferItemImp** item);
        XSTATUS openStreamItem(CTMTransferItemImp* item);
        XSTATUS openDataItem(CTMTransferItemImp* item);
        XSTATUS closeItem();
		XSTATUS stopItem();
		
		XSTATUS getLastError() { return error_; }
#ifdef _MSC_VER
		CTM_CONTENT_TYPE getItemType() { return itemType_; }
		void setItemType(CTM_CONTENT_TYPE itemType) { itemType_ = itemType; }
#endif
		void notifyState( const FT_NS::FTTransfer* transfer, FT_TriggerEvent event, 
			XI64 currByteCount, XSTATUS errorCode = XSTATUS_OK);
		void notifyProgress(const FT_NS::FTTransfer* transfer, FT_TriggerEvent event, XULONG monitorId, 
			XI64 currByteCount, XULONG currTimeStamp, XI64 totalFileBytes);
		void attachMonitorToHandle(XULONG monitorId, XULONG handle);
		void setInitialMonitorId(XULONG monitorId);

	protected:
		XSTATUS openItem(CTMTransferItemImp* item);
		void upgradeByteCount(CT_size_t ctmByteCount);

	protected:
		CTMSessionProxy* proxy_;
		ImpExpSession* ieSession_;
		XCONNECTION xconnection_;
		CTMTransferRequestImp* request_;
		
		XI64 metadataSize_;
		XI64 contentSize_;
		char metadataPath_[IMPEXP_MAX_FILE_PATH_LENGTH];
		char contentPath_[IMPEXP_MAX_FILE_PATH_LENGTH];

		FT_NS::FTTransfer* transfer_;
		CTM_CONTENT_TYPE itemType_;
		bool streamProgress_;
		XULONG initialMonitorId_;
		bool downloadingToc_;
		XI64 expectedContentSizeFromTOC_;
		ExtendedInfoItem pInfoItem;

		CT_size_t ctmByteCount_;
		CT_size_t ctmPrevByteCount_;
		unsigned long ctmPrevTimeStamp_;
		unsigned long ctmTimeStamp_;
		unsigned long sessionStartStamp_;

		XSTATUS error_;

		typedef StoragePool<CTM_LISTENER_HANDLE, CTM_NS::CTM_STATE_LISTENERS_TABLE_SIZE> State_Listeners_Pool; 
		State_Listeners_Pool stateListenersPool_;
		typedef StoragePool<CTM_LISTENER_HANDLE, CTM_NS::CTM_PROGRESS_LISTENERS_TABLE_SIZE> Progress_Listeners_Pool; 
		Progress_Listeners_Pool progressListenersPool_;

		typedef PropertyBag<XULONG, CTM_LISTENER_HANDLE, CTM_NS::CTM_PROGRESS_LISTENERS_TABLE_SIZE> Monitors_Map;
		Monitors_Map monitorsMap_;

		XSTATUS	lastErrorToNotify_;
		bool	notifiedStartToImpExp_;
    };
}
#endif /* _INCLUDE_CTMSESSIONSERVANT_HPP_ */

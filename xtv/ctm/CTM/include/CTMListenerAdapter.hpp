#ifndef _INCLUDE_CTMLISTENERADAPTER_HPP_
#define _INCLUDE_CTMLISTENERADAPTER_HPP_

#include <Singleton.hpp>
#include "HandleBasedStoragePool.h"
#include "CTMListenersParamBag.hpp"
//#include "ctm_common_int.h"
//#include "CTMImp.hpp"


/** @brief Static pool of one CTMListenerNotifyParamBag - for the last notification only (this object is initialized before each notification)
*/
namespace CTM_NS {
	using namespace NDS_NS;

	/** @brief Definitions for this class.
	*/
	enum CTMListenerDefs {
		CTM_STATE_LISTENERS_TABLE_SIZE = 5, /**< The maximum number of active state listeners in CTM. */
		CTM_PROGRESS_LISTENERS_TABLE_SIZE = 5 /**< The maximum number of active progress listeners in CTM. */ 
	};

	class CTMListener {
	public:
		virtual ~CTMListener() {}
		void setSessionHandle(CTM_SESSION_HANDLE session);
		void setUserData(XULONG userData);
		void getSessionHandle(CTM_SESSION_HANDLE &session);
	protected:
		CTM_SESSION_HANDLE sessionHandle_;
		XULONG userData_;
	};

	class CTMStateListenerImp : public	CTMListener {
	public:
		void init(CTM_LISTENER_STATE_NOTIFY state_callback);
		XSTATUS notifyState(CTM_TRANSFER_HANDLE transfer, 
			CTM_CONTENT_TYPE tranfer_type, CTM_TRANSFER_EVENT event, XI64 expectedContentSize);
		XSTATUS notifyError(CTM_TRANSFER_HANDLE transfer, 
			CTM_CONTENT_TYPE tranfer_type, CTM_TRANSFER_ERROR *pError_code, ExtendedInfoItem* pExtInfo = ((ExtendedInfoItem*)NULL));
	private:
		CTM_LISTENER_STATE_NOTIFY state_callback_;
	};

	class CTMProgressListenerImp : public CTMListener {
	public:
		void init(CTM_LISTENER_PROGRESS_NOTIFY progress_callback);
		void setTransferHandle(CTM_TRANSFER_HANDLE transfer);
		void setListenerParams(XULONG bytesThreshold, XDURATION minDuration, XDURATION maxDuration);
		void getListenerParams(XULONG &bytesThreshold, XDURATION &minDuration, XDURATION &maxDuration);
		XSTATUS notifyProgress(XI64 currByteCount, XDURATION currTimeStamp, XI64 fileByteCount, bool bStopped = false);
	private:
		CTM_LISTENER_PROGRESS_NOTIFY progress_callback_;
		CTM_TRANSFER_HANDLE transfer_;
		XULONG bytesThreshold_;
		XDURATION minDuration_;
		XDURATION maxDuration_;
		XI64 lastByteCount_;
		XI64 lastFileCount_;
		XDURATION lastTimeStamp_;
	};

	class CTMStateListenerAdapterClass: public NDS_NS::HandleBasedStoragePool<CTMStateListenerImp, CTM_STATE_LISTENERS_TABLE_SIZE> {
	protected:
		CTMStateListenerAdapterClass();
	public:
		XSTATUS addListener(CTM_LISTENER_STATE_NOTIFY state_callback, CTM_SESSION_HANDLE session,
			CTMListenerRequestParamBag* pBag, CTMStateListenerImp** listener);
		XSTATUS releaseListener(CTM_LISTENER_HANDLE listener);
		CTM_LISTENER_HANDLE getHandleByListener(CTMStateListenerImp* listener);
		CTMStateListenerImp* getListenerByHandle(CTM_LISTENER_HANDLE handle);
	};
	typedef NDS_NS::Singleton<CTMStateListenerAdapterClass> CTMStateListenerAdapter;


	class CTMProgressListenerAdapterClass: public NDS_NS::HandleBasedStoragePool<CTMProgressListenerImp, CTM_PROGRESS_LISTENERS_TABLE_SIZE> {
	protected:
		CTMProgressListenerAdapterClass();
	public:
		XSTATUS addListener(CTM_LISTENER_PROGRESS_NOTIFY progress_callback, CTM_SESSION_HANDLE session, CTM_TRANSFER_HANDLE transfer,
			CTMListenerRequestParamBag* pBag, CTMProgressListenerImp** listener);
		XSTATUS releaseListener(CTM_LISTENER_HANDLE listener);
		CTM_LISTENER_HANDLE getHandleByListener(CTMProgressListenerImp* listener);
		CTMProgressListenerImp* getListenerByHandle(CTM_LISTENER_HANDLE handle);
	};
	typedef NDS_NS::Singleton<CTMProgressListenerAdapterClass> CTMProgressListenerAdapter;

}

//global pool of notification's params-bag. 
// This params-bag is referred from 2 files: 
// It is initialized in CTMListenerAdapter.cpp, when calling
// the listener's callback with a new notification. 
// Then, when a client wants to retrive data from this bag, it calls (from within the callback context) the relevant API getter functions
// (implemeted in ctm_int.cpp).
extern NDS_NS::HandleBasedStoragePool<CTM_NS::CTMListenerNotifyParamBag, 1> notifyPBagPool;

#endif /* _INCLUDE_CTMLISTENERADAPTER_HPP_ */

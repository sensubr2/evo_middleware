/* Next 2 lines must appear before ctm_common_int.h include, because it is used also by CTMEvent.hpp */
#include "ctm_ft_xdebug.h"
XDEBUG_DEFINE_FILE("CTMListenerAdapter.cpp", CTM_FT)

#include "ctm_common_int.h"

using namespace CTM_NS;

HandleBasedStoragePool<CTM_NS::CTMListenerNotifyParamBag, 1> notifyPBagPool("CTMNotifyParamBag");

#ifndef _MSC_VER
#pragma instantiate StoragePool<CTMStateListenerImp, CTM_STATE_LISTENERS_TABLE_SIZE>
#pragma instantiate StoragePool<CTMProgressListenerImp, CTM_PROGRESS_LISTENERS_TABLE_SIZE>
#pragma instantiate StoragePool<CTMListenerNotifyParamBag, 1>
#pragma instantiate HandleBasedStoragePool<CTMStateListenerImp, CTM_STATE_LISTENERS_TABLE_SIZE>
#pragma instantiate HandleBasedStoragePool<CTMProgressListenerImp, CTM_PROGRESS_LISTENERS_TABLE_SIZE>
#pragma instantiate HandleBasedStoragePool<CTMListenerNotifyParamBag, 1>
#endif

/*----------------------------------------------------------------------------*\
CTMListener functions
\*----------------------------------------------------------------------------*/
void CTMListener::setSessionHandle(CTM_SESSION_HANDLE session) {
	sessionHandle_ = session;
}

void CTMListener::setUserData(XULONG userData) {
	userData_ = userData;
}

void CTMListener::getSessionHandle(CTM_SESSION_HANDLE &session) {
	session = sessionHandle_;
}

/*----------------------------------------------------------------------------*\
  CTMStateListenerImp functions
\*----------------------------------------------------------------------------*/
void CTMStateListenerImp::init(CTM_LISTENER_STATE_NOTIFY state_callback) {
	XDEBUG_DEFINE_FUNC(CTMStateListenerImp::init)

	state_callback_ = state_callback;
	sessionHandle_ = CTM_SESSION_HANDLE_ILLEGAL;
	userData_ = 0;
}

XSTATUS CTMStateListenerImp::notifyState(CTM_TRANSFER_HANDLE transfer, 
									  CTM_CONTENT_TYPE tranfer_type, CTM_TRANSFER_EVENT event, XI64 expectedContentSize) {

	XDEBUG_DEFINE_FUNC(CTMStateListenerImp::notifyState)
	//Allocate a notification param-bag
	CTMListenerNotifyParamBag* v;
	CTM_LISTENER_NOTIFY_PARAMS_HANDLE bagHandle;
	bagHandle = notifyPBagPool.allocate(&v);
	if (CTM_LISTENER_NOTIFY_PARAMS_HANDLE_ILLEGAL == bagHandle)
	{
		return CTM_ERR_CANT_ALLOCATE;		
	}

	//The relevant params in a state notification are user-data and session. for E_CTM_TRANSFER_EV_STARTED - fileByteCount is also relevant.
	// Other params are not set
	// and later calls to getter functions for the unset params will return false.
	v->clean();
	v->setUserData(userData_);
	v->setSessionHandle(sessionHandle_);
	if (event == E_CTM_TRANSFER_EV_STARTED) {
		v->setFileByteCount(expectedContentSize);
	}

	//call the user's callback function (synchronously)
	state_callback_(sessionHandle_,transfer,tranfer_type,
		event, bagHandle);

	//release the notification-bag's handle (any information should be queried by the user within the context of the callback)
	bool res = notifyPBagPool.release(bagHandle);
	if (false == res)
	{
		//this should not happen (since the handle was created in this function).
		//anyway - the callback was called - so return OK.
		return XSTATUS_OK;
	}

	return XSTATUS_OK;		
}

XSTATUS CTMStateListenerImp::notifyError(CTM_TRANSFER_HANDLE transfer, 
									  CTM_CONTENT_TYPE tranfer_type, CTM_TRANSFER_ERROR *pError_code, ExtendedInfoItem* pExtInfo) {

	XDEBUG_DEFINE_FUNC(CTMStateListenerImp::notifyError)
	//Allocate a notification param-bag
	CTMListenerNotifyParamBag* v;
	CTM_LISTENER_NOTIFY_PARAMS_HANDLE bagHandle;
	bagHandle = notifyPBagPool.allocate(&v);
	if (CTM_LISTENER_NOTIFY_PARAMS_HANDLE_ILLEGAL == bagHandle)
	{
		return CTM_ERR_CANT_ALLOCATE;		
	}

	//The relevant params in an error notification are user-data,session and error-code. Other params are not set
	// and later calls to getter functions for the unset params will return false.
	v->clean();
	v->setUserData(userData_);
	v->setSessionHandle(sessionHandle_);
	v->setErrorCode(*pError_code);

	if (pExtInfo) {
		v->addExtendedInfoItem(pExtInfo->type, pExtInfo->val);
	}

	//call the user's callback function (synchronously)
	state_callback_(sessionHandle_,transfer,tranfer_type,
		E_CTM_TRANSFER_EV_ERROR, bagHandle);

	//release the notification-bag's handle (any information should be queried by the user within the context of the callback)
	bool res = notifyPBagPool.release(bagHandle);
	if (false == res)
	{
		//this should not happen (since the handle was created in this function).
		//anyway - the callback was called - so return OK.
		return XSTATUS_OK;
	}

	return XSTATUS_OK;
}



/*----------------------------------------------------------------------------*\
  CTMProgressListenerImp functions
\*----------------------------------------------------------------------------*/

void CTMProgressListenerImp::init(CTM_LISTENER_PROGRESS_NOTIFY progress_callback) {
	XDEBUG_DEFINE_FUNC(CTMProgressListenerImp::init)
	progress_callback_ = progress_callback;
	XI64SetLong(&lastByteCount_, 0, 0);
	XI64SetLong(&lastFileCount_, 0, 0);
	lastTimeStamp_ = 0;
	sessionHandle_ = CTM_SESSION_HANDLE_ILLEGAL;
	transfer_ = CTM_TRANSFER_HANDLE_ILLEGAL;
	userData_ = 0;
	bytesThreshold_ = 0;
	minDuration_ = 0;
	maxDuration_ = 0;
}

void CTMProgressListenerImp::setTransferHandle(CTM_TRANSFER_HANDLE transfer) {
	XDEBUG_DEFINE_FUNC(CTMProgressListenerImp::setTransferHandle)
	transfer_ = transfer;
}

void CTMProgressListenerImp::setListenerParams(XULONG bytesThreshold, XDURATION minDuration, XDURATION maxDuration) {
	XDEBUG_DEFINE_FUNC(CTMProgressListenerImp::setListenerParams)
	bytesThreshold_ = bytesThreshold;
	minDuration_ = minDuration;
	maxDuration_ = maxDuration;
}

void CTMProgressListenerImp::getListenerParams(XULONG &bytesThreshold, XDURATION &minDuration, XDURATION &maxDuration) {
	XDEBUG_DEFINE_FUNC(CTMProgressListenerImp::getListenerParams)
	bytesThreshold = bytesThreshold_;
	minDuration = minDuration_;
	maxDuration = maxDuration_;
}

XSTATUS CTMProgressListenerImp::notifyProgress(XI64 currByteCount, XDURATION currTimeStamp, XI64 fileByteCount, bool bStopped) {
	XDEBUG_DEFINE_FUNC(CTMProgressListenerImp::notifyProgress)
	//Allocate a notification param-bag
	CTMListenerNotifyParamBag* v;
	CTM_LISTENER_NOTIFY_PARAMS_HANDLE bagHandle;
	bagHandle = notifyPBagPool.allocate(&v);
	if (CTM_LISTENER_NOTIFY_PARAMS_HANDLE_ILLEGAL == bagHandle)
	{
		return CTM_ERR_CANT_ALLOCATE;		
	}

	XI64 calcByteCount;
	XI64SetLong(&calcByteCount, 0, 0);
	if ((!XI64Equal0(&lastFileCount_)) && (XI64GE(&fileByteCount, &lastFileCount_))) {
		//calculate byte count as the difference between 2 consecutive file count (excluding the first notification)
		XI64Sub(&calcByteCount, &fileByteCount, &lastFileCount_);
		XI64Add(&calcByteCount, &calcByteCount, &lastByteCount_);
	}

	v->clean();
	v->setUserData(userData_);
	v->setSessionHandle(sessionHandle_);
	v->setProgressData(calcByteCount, lastByteCount_, currTimeStamp, lastTimeStamp_, fileByteCount);

	char	printCurrBytes[50];
	char	printLastBytes[50];
	char	printTotalBytes[50];
	sprintf(printCurrBytes, "%s", XI64ToChar(&calcByteCount));
	sprintf(printLastBytes, "%s", XI64ToChar(&lastByteCount_));
	sprintf(printTotalBytes, "%s", XI64ToChar(&fileByteCount));	
	XDEBUG_HIGH_REPORT_5(XDEBUG_LABU_MSG_FLAG, "progress data: byte-count=%s, prev byte-count=%s, time-stamp=0x%x, prev time-stamp=0x%x, file bytes=%s", 
		printCurrBytes, printLastBytes, currTimeStamp, lastTimeStamp_, printTotalBytes);


	//call the user's callback function (synchronously)
	CTM_PROGRESS_EVENT currEvent = (bStopped) ? E_CTM_LISTENER_PROGRESS_NOTIFY_EV_STOPPED : E_CTM_LISTENER_PROGRESS_NOTIFY_EV_REPORT;
	progress_callback_(transfer_, currEvent, bagHandle);

	//update private members with last notification's values
	XI64Set(&lastFileCount_, &fileByteCount);
	XI64Set(&lastByteCount_, &calcByteCount);
	lastTimeStamp_ = currTimeStamp;

	//release the notification-bag's handle (any information should be queried by the user within the context of the callback)
	bool res = notifyPBagPool.release(bagHandle);
	if (false == res)
	{
		//this should not happen (since the handle was created in this function).
		//anyway - the callback was called - so return OK.
		return XSTATUS_OK;
	}

	return XSTATUS_OK;
}



/*----------------------------------------------------------------------------*\
  CTMStateListenerAdapterClass functions
\*----------------------------------------------------------------------------*/

CTMStateListenerAdapterClass::CTMStateListenerAdapterClass() : HandleBasedStoragePool<CTMStateListenerImp, CTM_STATE_LISTENERS_TABLE_SIZE>("CTMStateListenersPool",1) {
}

XSTATUS CTMStateListenerAdapterClass::addListener(CTM_LISTENER_STATE_NOTIFY state_callback, CTM_SESSION_HANDLE session,
												  CTMListenerRequestParamBag* pBag, CTMStateListenerImp** listener) {

	XDEBUG_DEFINE_FUNC(CTMStateListenerAdapterClass::addListener)
	//"Allocate" a listener object in the pool (not a real allocation, but only reusing of an existing object...), 
	// and receive a unique handle to it.
	CTMStateListenerImp* l;
	CTM_LISTENER_HANDLE listenerHandle;
	listenerHandle = allocate(&l);
	if (CTM_LISTENER_HANDLE_ILLEGAL == listenerHandle)
	{
		return CTM_ERR_CANT_ALLOCATE;		
	}

	//Initialize the listener
	l->init(state_callback);
	l->setSessionHandle(session);

	//The pBag is valid only in this synchronous context. Query the relevant data from it.
	XULONG userData;
	if (pBag->getUserData(userData)) //false - if the user didn't set userData in the request
		l->setUserData(userData);

	*listener = l;
	return XSTATUS_OK;
}

XSTATUS CTMStateListenerAdapterClass::releaseListener(CTM_LISTENER_HANDLE listener) {
	XDEBUG_DEFINE_FUNC(CTMStateListenerAdapterClass::releaseListener)
	if (!release(listener)) return CTM_ERR_INVALID_HANDLE;
	return XSTATUS_OK;
}

CTM_LISTENER_HANDLE CTMStateListenerAdapterClass::getHandleByListener(CTMStateListenerImp* listener) {
	XDEBUG_DEFINE_FUNC(CTMStateListenerAdapterClass::getHandleByListener)
	CTM_LISTENER_HANDLE handle;
    return (getHandlebyObj(listener, &handle)) ? handle : CTM_LISTENER_HANDLE_ILLEGAL;
}

CTMStateListenerImp* CTMStateListenerAdapterClass::getListenerByHandle(CTM_LISTENER_HANDLE handle) {
	XDEBUG_DEFINE_FUNC(CTMStateListenerAdapterClass::getListenerByHandle)
    CTMStateListenerImp* retVal;
    return (get(handle, &retVal)) ? retVal : (CTMStateListenerImp*)NULL;
}

/*----------------------------------------------------------------------------*\
  CTMProgressListenerAdapterClass functions
\*----------------------------------------------------------------------------*/

CTMProgressListenerAdapterClass::CTMProgressListenerAdapterClass() : HandleBasedStoragePool<CTMProgressListenerImp, CTM_PROGRESS_LISTENERS_TABLE_SIZE>("CTMProgressListenersPool",2) {
}

XSTATUS CTMProgressListenerAdapterClass::addListener(CTM_LISTENER_PROGRESS_NOTIFY progress_callback, CTM_SESSION_HANDLE session, 
													 CTM_TRANSFER_HANDLE transfer, CTMListenerRequestParamBag* pBag, 
													 CTMProgressListenerImp** listener) {
	XDEBUG_DEFINE_FUNC(CTMProgressListenerAdapterClass::addListener)
	//"Allocate" a listener object in the pool (reusing of an existing object...), 
	// and receive a unique handle to it.
	CTMProgressListenerImp* l;
	CTM_LISTENER_HANDLE listenerHandle;
	listenerHandle = allocate(&l);
	if (CTM_LISTENER_HANDLE_ILLEGAL == listenerHandle)
	{
		return CTM_ERR_CANT_ALLOCATE;		
	}

	//Initialize the listener
	l->init(progress_callback);
	l->setSessionHandle(session);
	l->setTransferHandle(transfer);

	//The pBag is valid only in this synchronous context. Query the relevant data from it.
	XULONG userData;
	XULONG bytesThreshold;
	XDURATION minDuration;
	XDURATION maxDuration;

	if (pBag->getUserData(userData)) //false - if the user didn't set userData in the request
		l->setUserData(userData);
	
	if (pBag->getProgressReqParams(minDuration, maxDuration, bytesThreshold)) //false - if the user didn't set listener's params in the request
		l->setListenerParams(bytesThreshold, minDuration, maxDuration);

	*listener = l;
	return XSTATUS_OK;
}

XSTATUS CTMProgressListenerAdapterClass::releaseListener(CTM_LISTENER_HANDLE listener) {
	XDEBUG_DEFINE_FUNC(CTMProgressListenerAdapterClass::releaseListener)
	if (!release(listener)) return CTM_ERR_INVALID_HANDLE;
	return XSTATUS_OK;
}

CTM_LISTENER_HANDLE CTMProgressListenerAdapterClass::getHandleByListener(CTMProgressListenerImp* listener) {
	XDEBUG_DEFINE_FUNC(CTMProgressListenerAdapterClass::getHandleByListener)
	CTM_LISTENER_HANDLE handle;
    return (getHandlebyObj(listener, &handle)) ? handle : CTM_LISTENER_HANDLE_ILLEGAL;
}

CTMProgressListenerImp* CTMProgressListenerAdapterClass::getListenerByHandle(CTM_LISTENER_HANDLE handle) {
	XDEBUG_DEFINE_FUNC(CTMProgressListenerAdapterClass::getListenerByHandle)
    CTMProgressListenerImp* retVal;
    return (get(handle, &retVal)) ? retVal : (CTMProgressListenerImp*)NULL;
}


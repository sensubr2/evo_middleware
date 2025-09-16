#define WIN32_LEAN_AND_MEAN		// Exclude rarely-used stuff from Windows headers
#include "MSAdapter.hpp"
#include "ndsos.hpp"
#include "StatusCodesConverter.hpp"

using namespace NDS_NS;

/* Special XCONNECTION value to use when calling MS.
TBD : Temp as part of MS multi-client patch for MOR */
//#define PDL_XCONN (0xFFFE)

#ifndef _MSC_VER
#pragma instantiate StoragePool<MSItemAdapter, MS_ITEM_TABLE_SIZE>
#endif

MSAdapter::MSAdapter() {}
MSAdapter::MSAdapter(const MSAdapter&) {}
MSAdapter& MSAdapter::operator= (const MSAdapter&) {
	return *this;
}

//////////////////////////////////////////////////////////////////////////
// Description: Media Streamer notify function that checks when MS has changed State.
// Parameters:
// xcon - the xconnection which has changed state
// status - if new state is an error state hold the corresponding error
// newState - the new state of this xconnection
//////////////////////////////////////////////////////////////////////////
void MSAdapter::MSStateChanged(XCONNECTION xcon, MS_STATUS status,
							   MS_ITEM_STATE newState) {
	MSItemAdapter* item;
	if (MS_STATUS_OK != getInstance()->getItemByXConnection(xcon, &item)) return;
	item->stateChanged(status, newState);
}

//////////////////////////////////////////////////////////////////////////
// Description: Media Streamer notify function that checks when MS has reached edge of file
// Parameters:
// xcon - the xconnection which has reached edge of file
// is_end_of_file - whether this is an end of file
//////////////////////////////////////////////////////////////////////////
void MSAdapter::MSEofReached(XCONNECTION xcon, XBOOL is_end_of_file) {
	MSItemAdapter* item;
	if (MS_STATUS_OK != getInstance()->getItemByXConnection(xcon, &item)) return;
	if (XTRUE == is_end_of_file) item->complete();
}

void MSAdapter::MSMonitorEvent(XCONNECTION xcon, XULONG monitorId,
							   MS_STATUS status, const MS_ITEM_EVENT *p_event) {
	MSItemAdapter* item;
	if (MS_STATUS_OK != getInstance()->getItemByXConnection(xcon, &item)) return;

	if (MS_STATUS_OK != status) {
		item->failure(status);
		return;
	}

	switch(p_event->type)
	{
	case MS_ITEM_EVENT_BYTES_PROGRESS:
		{
			item->progress(monitorId, p_event->data.byte_progress.bytes_from_start, p_event->data.byte_progress.time_stamp);
			break;		
		}
	case MS_ITEM_EVENT_MONITOR_STOPPED:
		{
			item->monStopped(monitorId);
			break;
		}
	default:
		break;
	}
}

void MSAdapter::MSNfyInfo(XCONNECTION xcon, MS_STATUS status, const MS_PDL_ITEM_INFO *p_info) {
	MSItemAdapter* item;
	if (MS_STATUS_OK != getInstance()->getItemByXConnection(xcon, &item)) return;
	item->nfyInfo(status, p_info);
}

MSAdapter* MSAdapter::getInstance() {
	static MSAdapter i;
	return &i;
}

MS_STATUS MSAdapter::init() {
	MS_PDL_RegisterNfyState(MSStateChanged);
	MS_PDL_RegisterNfyEOF(MSEofReached);
	MS_PDL_RegisterNfyItemInfo(MSNfyInfo);
	return MS_STATUS_OK;
}

MS_STATUS MSAdapter::shutdown() {
	//TODO: close all ms open item
	return MS_STATUS_OK;
}

MS_STATUS MSAdapter::createItem(XCONNECTION xcon, MSAdapterListener* listener, unsigned int byteThreshold,
								unsigned int minTimeInterval, unsigned int maxTimeInterval, MSItemAdapter** item) {
	MSItemAdapter* i = 0;
	int idx;
	if (!getFreeEntry(&idx, &i)) return MS_STATUS_LAST;
	i->init(xcon, listener, byteThreshold, minTimeInterval, maxTimeInterval);
	*item = i;
	return MS_STATUS_OK;
}

MS_STATUS MSAdapter::releaseItem(MSItemAdapter* item) {
	if (!release((MSItemAdapter*)item)) return MS_STATUS_LAST;
	return MS_STATUS_OK;
}

MS_STATUS MSAdapter::getItemByXConnection(XCONNECTION xcon, MSItemAdapter** item) {
	MSItemAdapter* i;
	Iterator it(*this);
	while (it.next(&i)) {
		if (xcon == i->getXConnection()) {
			*item = i;
			return MS_STATUS_OK;
		}
	}
	return MS_STATUS_LAST;
}

//////////////////////////////////////////////////////////////////////////
MSItemAdapter::MSItemAdapter()
{
}

MSItemAdapter::~MSItemAdapter() {
}

MS_STATUS MSItemAdapter::init(XCONNECTION xcon, MSAdapterListener* listener,
							  unsigned int byteThreshold, unsigned int minTimeInterval,
							  unsigned int maxTimeInterval) {
	xcon_ = PDL_XCONN;
	listener_ = listener;

	//Set attributes for the primary monitor (the default monitor which is created in the open function)
	//(Additional monitors might be created later, with different attributes. see startMonitor function).
	byteThreshold_ = byteThreshold;
	minTimeInterval_ = minTimeInterval;
	maxTimeInterval_ = maxTimeInterval;
	monitorId_ = UNDEF_ULONG;

	XI64SetLong(&byteCount_, 0, 0);
	status_ = MS_STATUS_OK;
	isEof_ = false;

	//init monitors array
	numMonitorsUsed = 0;
	for (int i=0; i<MS_ITEM_MAX_MONITORS; i++) {
		monitorsArr_[i] = UNDEF_ULONG;
	}
	return MS_STATUS_OK;
}

MS_STATUS MSItemAdapter::open(MS_XCON_TYPE xconType, const char* itemExtInfo) {
	MS_OpenItem(xcon_, xconType, itemExtInfo);
	return MS_STATUS_OK;
}

MS_STATUS MSItemAdapter::prepare(const char* itemExtInfo) {
	MS_PrepareItem(xcon_, itemExtInfo);
	return MS_STATUS_OK;
}

MS_STATUS MSItemAdapter::run() {
	MS_RunItem(xcon_);

	//Start the primary monitor
	//startMonitor(byteThreshold_,minTimeInterval_,maxTimeInterval_,monitorId_);

	return MS_STATUS_OK;
}

MS_STATUS MSItemAdapter::stop() {
	MS_StopItem(xcon_); // close item should closed
	return MS_STATUS_OK;
}

MS_STATUS MSItemAdapter::close() {
	MS_CloseItem(xcon_); // close item should closed
	return MS_STATUS_OK;
}

MS_STATUS MSItemAdapter::getExtendedInfo(MS_PDL_ITEM_INFO_TYPE request_type) {
	MS_PDL_GetItemInfo(xcon_, request_type);
	return MS_STATUS_OK;
}

void MSItemAdapter::stateChanged(MS_STATUS status, MS_ITEM_STATE newState)
{
	status_ = status;
	switch(newState)
	{
	case MS_ITEM_ERROR:
	case MS_ITEM_UNSOLICITED_ERROR:
		{
			failure(status);
			break;
		}
	case MS_ITEM_STOPPED:
		{
			listener_->stopped();
			break;
		}
	case MS_ITEM_CLOSED:
		{
			listener_->closed();
			break;
		}
	case MS_ITEM_RUNNING:
		{
			listener_->started();
			break;
		}
	case MS_ITEM_OPENED:
		{
			listener_->opened();
			break;
		}
	case MS_ITEM_PREPARED:
		{
			listener_->prepared();
			break;
		}
	default:
		break;
	}

	//Just before end of function:
	if (newState == MS_ITEM_CLOSED) {
		MSAdapter::getInstance()->releaseItem(this);
	}
}

bool MSItemAdapter::isSendProgress() {
	return !isEof_ && (status_ == MS_STATUS_OK);
}
void MSItemAdapter::complete() {
	isEof_ = true;
	listener_->complete(byteCount_);
}

void MSItemAdapter::progress(XULONG monitorId, XI64 byteCount, XULONG timeStamp) {
	XI64Set(&byteCount_, &byteCount);
	if (isSendProgress()) listener_->progress(monitorId, byteCount, timeStamp);
}

void MSItemAdapter::monStopped(XULONG monitorId) {
	listener_->monStopped(monitorId);
}

void MSItemAdapter::failure(MS_STATUS status) {
	//convert MS_STATUS to XSTATUS
	XSTATUS xst = XSTATUS_OK;
	MS_STATUS_TO_XSTATUS(status);
	listener_->failure(xst);
}

void MSItemAdapter::nfyInfo(MS_STATUS status, const MS_PDL_ITEM_INFO *p_info) {
	listener_->nfyInfo(status, p_info);
}

MS_STATUS MSItemAdapter::startMonitor(XULONG byteThreshold, XULONG minTimeInterval, 
									  XULONG maxTimeInterval, XULONG& monitorId) {
	monitorId = UNDEF_ULONG;
	if (byteThreshold > 0) {

		//check min interval parameter: if it <= 0 - it should be ignored
		XBOOL isMinSet = (minTimeInterval > 0) ? XTRUE : XFALSE;
		//check max interval parameter: if it < min-valid-interval as defined by MS - it should be ignored
		XBOOL isMaxSet = (maxTimeInterval > 0) ? XTRUE : XFALSE;
		XULONG validMaxInterval = maxTimeInterval;
		XULONG validMinInterval = minTimeInterval;
		if ((minTimeInterval > 0) && (minTimeInterval < (1000/MAX_NOTIFICATIONS_IN_SECOND))) {
			validMinInterval = (1000/MAX_NOTIFICATIONS_IN_SECOND); 
		} 
		if ((maxTimeInterval > 0) && (maxTimeInterval < (1000/MAX_NOTIFICATIONS_IN_SECOND))) {
			validMaxInterval = (1000/MAX_NOTIFICATIONS_IN_SECOND); 
		} 
		
		if (numMonitorsUsed < MS_ITEM_MAX_MONITORS) {
			MS_MONITOR_REQUEST monitorRequest = {MS_MONITOR_TYPE_NFY_PROGRESS_IN_BYTES,
				isMinSet, validMinInterval, isMaxSet, validMaxInterval, byteThreshold};
			CHECK_MS_STATUS(MS_CreateItemMonitor(xcon_, MSAdapter::MSMonitorEvent,
			  &monitorRequest, &monitorId));
			MS_StartItemMonitor(monitorId);
			//add to monitors array
			monitorsArr_[numMonitorsUsed] = monitorId;
			numMonitorsUsed++;
		}
		else {
			return MS_STATUS_ERROR;
		}
	}
	return MS_STATUS_OK;
}

MS_STATUS MSItemAdapter::stopAllMonitors(int &numMonitors) {
	for (int i=0; i<numMonitorsUsed; i++) {
		//MS_StopItemMonitor is async. caller should wait to monitor-stopped notification on each monitor.
		MS_StopItemMonitor(monitorsArr_[i]);
		//CHECK_MS_STATUS(MS_DestroyItemMonitor(monitorsArr_[i]));
		monitorsArr_[i] = UNDEF_ULONG;
	}
	numMonitors = numMonitorsUsed; //so the caller will know for how many notifications he should wait
	numMonitorsUsed = 0;
	return MS_STATUS_OK;
}

MS_STATUS MSItemAdapter::stopMonitor(XULONG monitorId) {
	/* search this monitor in monitorsArr_ and delete it */
	for (int i=0; i<numMonitorsUsed; i++) {
		if (monitorsArr_[i] == monitorId) {
			monitorsArr_[i] = monitorsArr_[numMonitorsUsed-1];
			monitorsArr_[numMonitorsUsed-1] = UNDEF_ULONG;
			numMonitorsUsed--;
			break;
		}
	}	

	MS_StopItemMonitor(monitorId);
	return MS_STATUS_OK;
}

MS_STATUS MSItemAdapter::destroyMonitor(XULONG monitorId) {
	return (MS_DestroyItemMonitor(monitorId));
}


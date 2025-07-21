package com.nds.droid.app.testcases.reviewBuffer;

import com.nds.droid.app.helper.EventListHelper;
import com.nds.droid.app.helper.RecordHelper;
import com.nds.droid.app.helper.ServiceSelector;
import com.nds.droid.app.helper.TimerListener;
import com.nds.droid.app.helper.TimerManager;
import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;
import com.nds.epg.appbase.EPGTime;
import com.nds.epg.appbase.InvalidLocatorException;
import com.nds.epg.appbase.InvalidParameterException;
import com.nds.epg.servicequery.EnhancedServiceFilter;
import com.nds.epg.si.event.Event;
import com.nds.epg.si.event.EventList;
import com.nds.epg.si.event.EventLocator;
import com.nds.epg.si.event.InvalidEventFilterException;
import com.nds.epg.si.service.DVBServiceFilter;
import com.nds.epg.si.service.InvalidServiceException;
import com.nds.epg.si.service.InvalidServiceFilterException;
import com.nds.epg.si.service.Service;
import com.nds.epg.si.service.ServiceList;
import com.nds.epg.si.service.ServiceLocator;
import com.nds.epg.si.service.ServiceNotFoundException;
import com.nds.epg.stream.StreamException;
import com.nds.epg.stream.StreamManager;
import com.nds.epg.stream.StreamRBListener;
import com.nds.epg.xtvsi.BookingException;
import com.nds.epg.xtvsi.BookingType;
import com.nds.epg.xtvsi.RecordListener;
import com.nds.epg.xtvsi.RecordNotificationType;
import com.nds.epg.xtvsi.XTVEvent;
import com.nds.epg.xtvsi.XTVManager;
import com.nds.epg.xtvsi.rcm.ConflictException;

/*Tune to a service, check for RB start, then record*/

public class ReviewBufferTestCase18 extends TestCase implements
		StreamRBListener, RecordListener, TimerListener, ReviewBufferParams {

	ServiceSelector serviceSelector = null;
	RecordHelper recordHelper = null;
	DVBServiceFilter dvbServiceFilter = null;
	private XTVEvent xtvEvent;
	private EventList list;
	private Event eventToBeRecorded = null;
	private StreamManager streamManager;
	private ServiceList serviceList = null;
	ServiceLocator serviceLocator = null;
	private int serviceFilter;
	private int index = 0;
	Service service;
	private boolean recordStartNotification = false;
	private TimerManager timer = TimerManager.getInstace();
	private boolean passstatus;

	public boolean init(String sequenceId, TestCaseParam param) {
		try {
			TestLog.debug("Reviewbuffer Test case 18 Init(): Start");

			recordHelper = new RecordHelper();
			recordHelper.deleteAllRecords();
			TestLog.debug("Reviewbuffer Test case 18 Init(): Deleting ALL Reccords ");
			serviceFilter = EnhancedServiceFilter.SVC_TYPE_DIGITAL_TV_MASK;
			serviceSelector = new ServiceSelector();
			serviceList = serviceSelector.createServiceList(serviceFilter);
			streamManager = StreamManager.getInstance();
			service = (Service) serviceList.getCurrentElement();
			serviceLocator = service.getServiceLocator();
			if (!serviceList.isEmpty()) {
				TestLog.debug("Reviewbuffer Test case 18 Init(): service list size:" + serviceList.size());
				index = serviceList.findService(serviceLocator);
				TestLog.debug("Reviewbuffer Test case 18 Init(): Found at " + index);
				TestLog.debug("Reviewbuffer Test case 18 Init(): Registering RB_LISTENER:");
				streamManager.registerListener(StreamRBListener.RB_LISTENER,
						this);
				TestLog.debug("Reviewbuffer Test case 18 Init(): Tuning to channel by index:");
				serviceSelector.tuneToChannelByIndex(index);
				stall(stall3 * 4);

			} else {
				TestLog.debug("Reviewbuffer Test case 18 Init(): Empty service list");
			}
		} catch (InvalidServiceFilterException e) {
			TestLog.debug("Reviewbuffer Test case 18 Init(): InvalidServiceFilterException " + e.getMessageId());
			e.printStackTrace();
		} catch (IllegalArgumentException e) {
			TestLog.debug("Reviewbuffer Test case 18 Init(): IllegalArgumentException ");
			e.printStackTrace();
		} catch (ServiceNotFoundException e) {
			TestLog.debug("Reviewbuffer Test case 18 Init(): ServiceNotFoundException " + e.getMessageId());
			e.printStackTrace();
		} catch (InvalidLocatorException e) {
			TestLog.debug("Reviewbuffer Test case 18 Init(): InvalidLocatorException " + e.getMessageId());
			e.printStackTrace();
		} catch (StreamException e) {
			TestLog.debug("Reviewbuffer Test case 18 Init(): StreamException " + e.getMessageId());
			e.printStackTrace();
		} catch (InvalidParameterException e) {
			TestLog.debug("Reviewbuffer Test case 18 Init(): InvalidParameterException ");
			e.printStackTrace();
		} catch (BookingException e) {
			TestLog.debug("Reviewbuffer Test case 18 Init(): BookingException " + e.getMessageId());
			e.printStackTrace();
		}
		TestLog.debug("Reviewbuffer Test case 18 Init() : End");
		return true;
	}

	public void execute() {
		TestLog.debug("Reviewbuffer Test case 18 execute() : Start");
		try {

			recordHelper.registerRecordListener(this, null);
			TestLog.debug("Current Time " + EPGTime.getUTCCurrentTime());

			/* book the event for recording */
			TestLog
					.debug(" [Reviewbuffer Test case 18][execute()]  Event for booked program:"
							+ eventToBeRecorded.getEventName());
			recordHelper.addXTVBooking(eventToBeRecorded,
					BookingType.SCHEDULER_RECORD);

			xtvEvent = (XTVEvent) XTVManager.getInstance().getXTVEvent(
					recordHelper.currLoc);
			if (null != xtvEvent) {
				TestLog
						.debug(" [Reviewbuffer Test case 18][execute()] XTV Event for booked program:"
								+ xtvEvent.getName());
			} else {
				TestLog.debug("[Reviewbuffer Test case 18][execute()] Failed To book an event");
			}
			stall(EventListHelper.WAIT_FOR_NOTIFICATION);

		} catch (InvalidParameterException e) {
			TestLog.debug("[Reviewbuffer Test case 18][execute()]  InvalidParameterException ");
			e.printStackTrace();
		} catch (BookingException e) {
			TestLog.debug("[Reviewbuffer Test case 18][execute()]  BookingException " + e.getMessageId());
			e.printStackTrace();
		} catch (InvalidLocatorException e) {
			TestLog.debug("[Reviewbuffer Test case 18][execute()]  InvalidLocatorException " + e.getMessageId());
		} catch (ConflictException e) {
			TestLog.debug("[Reviewbuffer Test case 18][execute()]  ConflictException " + e.getMessageId());
		}
		TestLog.debug("Reviewbuffer Test case 18 execute() : End");
	}

	public void rbStateChanged(int newState) {
		TestLog
				.debug("[Reviewbuffer Test case 18][rbStateChanged()]  Inside RBCallBack and newstate:"
						+ newState);
		if (newState == RB_STARTED) {
			TestLog.debug("[Reviewbuffer Test case 18][rbStateChanged()]  Review Buffer started");
			try {
				timer.registerTimerListener(this);
			} catch (InvalidParameterException e) {
				TestLog.info("[Reviewbuffer Test case 18][rbStateChanged()]  Err: InvalidParameterException" + e.getMessage()
						+ e.getMessageId());
				passstatus = false;

			}
			timer.setWaitTime(stall3);
		} else if (newState == RB_STOPPED) {
			TestLog.debug("[Reviewbuffer Test case 18][rbStateChanged()]   Review Buffer stopped");
		} else if (newState == RB_STOPPED_DISK_FULL) {
			TestLog.debug("[Reviewbuffer Test case 18][rbStateChanged()]   Review Buffer stopped- Disk Full");
		}
	}

	public void recordNotification(EventLocator eventLocator, int type,
			int reason) {
		TestLog.debug("[Reviewbuffer Test case 18][recordNotification()]   record listenertype");
		TestLog.debug("[Reviewbuffer Test case 18][recordNotification()]Got RecordListener CallBack: Record Type:" + type);
		if (!recordStartNotification) {
			if (type == RecordNotificationType.RECORD_STARTED) {
				TestLog.debug("[Reviewbuffer Test case 18][recordNotification()]Recording Started");
				recordStartNotification = true;
				passstatus = true;
				stall(stall15);
			} else if (type == RecordNotificationType.RECORD_STOPED) {
				TestLog.debug("[Reviewbuffer Test case 18][recordNotification()] Record stopped");
			} else if (type == RecordNotificationType.RECORD_FAILED) {
				TestLog.debug("[Reviewbuffer Test case 18][recordNotification()] Record Failed");
				passstatus = false;
			}
		}
	}

	public void unInit() {
		TestLog.debug("Reviewbuffer Test case 18 unInit() : Start");
		if (passstatus == true) {
			setResult(PASS);
		} else {
			setResult(FAIL);
		}

		try {
			serviceSelector.channelUp();
		} catch (IllegalArgumentException e) {
			TestLog.debug("[Reviewbuffer Test case 18][unInit()] IllegalArgumentException ");
			e.printStackTrace();
		} catch (ServiceNotFoundException e) {
			TestLog.debug("[Reviewbuffer Test case 18][unInit()] ServiceNotFoundException " + e.getMessageId());
			e.printStackTrace();
		} catch (InvalidLocatorException e) {
			TestLog.debug("[Reviewbuffer Test case 18][unInit()] InvalidLocatorException " + e.getMessageId());
			e.printStackTrace();
		} catch (StreamException e) {
			TestLog.debug("[Reviewbuffer Test case 18][unInit()] StreamException " + e.getMessageId());
			e.printStackTrace();
		} catch (InvalidServiceException e) {
			TestLog.debug("[Reviewbuffer Test case 18][unInit()] InvalidServiceException " + e.getMessageId());
			e.printStackTrace();
		}
		try {
			streamManager
					.deRegisterListener(StreamRBListener.RB_LISTENER, this);
		} catch (InvalidParameterException e) {
			TestLog.debug("[Reviewbuffer Test case 18][unInit()] InvalidParameterException ");
			e.printStackTrace();
		}
		try {
			recordHelper.deRegisterRecordListener(this, null);
		} catch (InvalidParameterException e) {
			TestLog.debug("[Reviewbuffer Test case 18][unInit()] InvalidParameterException ");
			e.printStackTrace();
		}
		try {
			recordHelper.deleteAllRecords();
		} catch (InvalidParameterException e) {
			TestLog.debug("[Reviewbuffer Test case 18][unInit()] InvalidParameterException ");
			e.printStackTrace();
		} catch (BookingException e) {
			TestLog.debug("[Reviewbuffer Test case 18][unInit()] BookingException " + e.getMessageId());
			e.printStackTrace();
		}

		serviceSelector = null;
		streamManager = null;
		serviceLocator = null;
		serviceList = null;
		TestLog.debug("[Reviewbuffer Test case 18][unInit()]  End");
	}

	public void waitTimeComplete() {
		TestLog.debug("Reviewbuffer Test case 18 waitTimecomplete");
		try {
			list = EventListHelper.generateEventList();
		} catch (InvalidServiceException e) {
			TestLog.info("[Reviewbuffer Test case 18][waitTimeComplete()] Err: InvalidServiceException" + e.getMessage() + " "
					+ e.getMessageId());
			setResult(FAIL);

		} catch (InvalidParameterException e) {
			TestLog.info("[Reviewbuffer Test case 18][waitTimeComplete()] Err: InvalidParameterException" + e.getMessage()
					+ " " + e.getMessageId());
			setResult(FAIL);

		} catch (InvalidEventFilterException e) {
			TestLog.info("[Reviewbuffer Test case 18][waitTimeComplete()] Err: InvalidEventFilterException" + e.getMessage()
					+ " " + e.getMessageId());
			setResult(FAIL);

		}
		TestLog.debug("[Reviewbuffer Test case 18][waitTimeComplete()] Wait time complete ");
		eventToBeRecorded = (Event) list
				.elementAt(EventListHelper.SELECTED_EVENT_INDEX);
		int currentTime = EPGTime.getUTCCurrentTime();
		int eventStartTime = eventToBeRecorded.getEventStartTime();
		int eventDuration = ((eventToBeRecorded.getEventDuration()) / 1000);
		TestLog.debug("Event Start time"
				+ eventToBeRecorded.getEventStartTime());
		if (((eventStartTime + eventDuration) - currentTime) < 10) {
			// if The event is about to end in 10 seconds wait for the event to
			// complete
			timer.setWaitTime(stall3);
			TestLog
					.debug("[ReviewBufferTestCase18] [waitTimeComplete] Boundary conditiion wait for current event to complete");
		} else {
			TestLog
					.debug("[ReviewBufferTestCase18] [waitTimeComplete] The Event is safe for Booking ");
			timer.deRegisterTimerListener(this);
			stall(0);
		}
	}
}

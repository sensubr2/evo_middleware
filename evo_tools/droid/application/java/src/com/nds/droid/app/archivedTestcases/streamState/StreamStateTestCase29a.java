package com.nds.droid.app.testcases.streamState;

import com.nds.core.FeatureNotSupportedException;
import com.nds.droid.app.helper.RecordHelper;
import com.nds.droid.app.helper.ServiceSelector;
import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;
import com.nds.epg.appbase.EPGTime;
import com.nds.epg.appbase.InvalidLocatorException;
import com.nds.epg.appbase.InvalidParameterException;
import com.nds.epg.si.event.DVBEventFilter;
import com.nds.epg.si.event.DVBEventList;
import com.nds.epg.si.event.Event;
import com.nds.epg.si.event.EventLocator;
import com.nds.epg.si.event.EventNotFoundException;
import com.nds.epg.si.event.InvalidEventFilterException;
import com.nds.epg.si.service.DVBServiceFilter;
import com.nds.epg.si.service.InvalidServiceException;
import com.nds.epg.si.service.InvalidServiceFilterException;
import com.nds.epg.si.service.Service;
import com.nds.epg.si.service.ServiceList;
import com.nds.epg.si.service.ServiceNotFoundException;
import com.nds.epg.stream.StreamException;
import com.nds.epg.stream.StreamListener;
import com.nds.epg.stream.StreamManager;
import com.nds.epg.stream.StreamStateListener;
import com.nds.epg.stream.StreamType;
import com.nds.epg.xtvsi.BookingException;
import com.nds.epg.xtvsi.BookingType;
import com.nds.epg.xtvsi.CancelOption;
import com.nds.epg.xtvsi.RecordListener;
import com.nds.epg.xtvsi.RecordNotificationType;
import com.nds.epg.xtvsi.XTVEvent;
import com.nds.epg.xtvsi.XTVEventFilter;
import com.nds.epg.xtvsi.XTVEventList;
import com.nds.epg.xtvsi.XTVEventLocator;
import com.nds.epg.xtvsi.XTVFilterType;
import com.nds.epg.xtvsi.XTVManager;
import com.nds.epg.xtvsi.XTVSortType;
import com.nds.epg.xtvsi.rcm.ConflictException;

/* During RBPlayback - Same Playback , Playback should begin  */

public class StreamStateTestCase29a extends TestCase implements
		StreamStateListener, RecordListener {

	private ServiceSelector serviceSelector;
	private StreamManager streamManager;
	private ServiceList serviceList;

	private Service service;
	private RecordHelper recordHelper;
	private XTVEvent xtvEvent;
	private boolean recordStarted;
	private XTVEventFilter xEventFilter;
	private XTVManager xtvMgr;
	private XTVEventList xtvEventList;
	private XTVEvent currentEvent;
	private int indexOfEvent;
	private XTVEventLocator currentPlayBackEvent;
	private boolean playBackCalled;
	private XTVEventLocator xtvEventLocator;
	private int xtvId;
	private XTVEventLocator currentEventLocator;
	private int currentXTVEventID;
	private boolean liveStarted;

	public boolean init(String sequenceId, TestCaseParam param) {

		serviceSelector = new ServiceSelector();

		streamManager = StreamManager.getInstance();

		try {
			streamManager.registerListener(
					StreamListener.STREAM_STATE_LISTENER, this);

			serviceList = serviceSelector
					.createServiceList(DVBServiceFilter.SVC_TYPE_DIGITAL_TV_MASK);

			TestLog.debug("serviceList size is : " + serviceList.size());

			if (serviceList.size() > 2) {
				//modified line tuning to zero index instead of 3
				serviceSelector.tuneToChannelByIndex(0);
				TestLog.debug("Tuned to channel at index 0");
				stall(15000);
				TestLog.debug("Stall for 15 sec");
			}
		} catch (IllegalArgumentException e) {
			TestLog.debug("IllegalArgumentException " + e.getMessage());
		} catch (ServiceNotFoundException e) {
			TestLog.debug("ServiceNotFoundException " + e.getMessage());
		} catch (InvalidLocatorException e) {
			TestLog.debug("InvalidLocatorException " + e.getMessage());
		} catch (StreamException e) {
			TestLog.debug("StreamException " + e.getMessageId());
		} catch (FeatureNotSupportedException e) {
			TestLog.debug("FeatureNotSupportedException " + e.getMessage());
		} catch (InvalidParameterException e) {
			TestLog.debug("InvalidParameterException " + e.getMessage());
		} catch (InvalidServiceFilterException e) {
			TestLog.debug("InvalidServiceFilterException " + e.getMessage());
		}
		return true;
	}

	public void execute() {
		TestLog.debug("Inside execute");

		if (liveStarted) {

			try {
				streamManager.getStream().setSpeed(0);
				TestLog.debug("Paused the current stream");
				stall(10000);
			} catch (InvalidParameterException e) {
				TestLog.debug("InvalidParameterException : " + e.getMessage());
			} catch (StreamException e) {
				TestLog.debug("StreamException : " + e.getMessageId());
			}

		} else {
			TestLog.debug("live not started");
		}
		TestLog.debug(" execute ends ");
	}

	public void streamStateChanged(int streamType, int newState) {

		TestLog.debug("streamstateChanged callback");
		TestLog.debug("streamType : " + streamType + " newState : " + newState);

		if (!playBackCalled) {
			if ((streamType == StreamType.LIVE)
					&& (newState == StreamStateListener.STREAM_STARTED)) {
				liveStarted = true;

			}
		}

		if ((streamType == StreamType.RB_PLAYBACK)
				&& (newState == StreamStateListener.STREAM_STARTED)) {
			TestLog.debug("RBPlayBack Started");

			DVBEventFilter eventFilter = (DVBEventFilter) DVBEventFilter
					.getDVBEventFilter();
			try {
				recordHelper = new RecordHelper();
				TestLog.debug(" recordHelper object created sucess fully ");
				recordHelper.registerRecordListener(this, null);
				eventFilter
						.setEventFilterStartTime(EPGTime.getUTCCurrentTime());
				eventFilter.setEventFilterDuration(6 * 60 * 60);
				service = (Service) serviceList.getCurrentElement();
				DVBEventList eventList = (DVBEventList) service
						.getServiceEventList(eventFilter);
				TestLog.debug("  Size of Event List is = " + eventList.size());
				Event event = (Event) eventList.elementAt(0);
				TestLog.debug("  Event name = " + event.getEventName());
				TestLog
						.debug("  Event duaration = "
								+ event.getEventDuration());
				TestLog.debug("  Event start time = "
						+ event.getEventStartTime());
				recordHelper.addXTVBooking(event, BookingType.SCHEDULER_RECORD);
				xtvEvent = (XTVEvent) XTVManager.getInstance().getXTVEvent(
						recordHelper.currLoc);
				xtvEventLocator = (XTVEventLocator) xtvEvent.getEventLocator();
				xtvId = xtvEventLocator.getXTVEventId();
				stall(100000);

			} catch (InvalidParameterException e) {
				TestLog
						.debug("InvalidParameterException : "
								+ e.getMessageId());
			} catch (InvalidServiceException e) {
				TestLog.debug("InvalidServiceException : " + e.getMessageId());
			} catch (InvalidEventFilterException e) {
				TestLog.debug("InvalidEventFilterException : "
						+ e.getMessageId());
			} catch (BookingException e) {
				TestLog.debug("BookingException : " + e.getMessageId());
			} catch (ConflictException e) {
				TestLog.debug("ConflictException : " + e.getMessageId());
			} catch (InvalidLocatorException e) {
				TestLog.debug("InvalidLocatorException : " + e.getMessageId());
			} catch (Exception e) {
				TestLog.debug("Exception :streamStateChanged ");
			}
		}

		if (playBackCalled) {

			if ((streamType == StreamType.PLAYBACK)
					&& (newState == StreamStateListener.STREAM_STARTED)) {

				try {

					currentEventLocator = (XTVEventLocator) StreamManager
							.getInstance().getStream().getCurrentDecoderEvent()
							.getEventLocator();
					currentXTVEventID = currentEventLocator.getXTVEventId();

				} catch (StreamException e) {
					TestLog
							.debug("StreamException : while getiing channel number "
									+ e.getMessageId());
				}

				if (xtvId == currentXTVEventID) {
					TestLog.debug(" TestCase PASS");
					setResult(PASS);
					try {
						streamManager.getStream().stop();
						stall(3000);
					} catch (StreamException e) {
						TestLog.debug("StreamException : while stopping "
								+ e.getMessageId());
					}

				} else {
					TestLog
							.debug("Mismatch in XTV Event ID number : TestCase failed");
					setResult(FAIL);
					try {
						streamManager.getStream().stop();
						stall(3000);
					} catch (StreamException e) {
						TestLog
								.debug("StreamException : while stoppint stream "
										+ e.getMessageId());
					}

				}

			}
		}
	}

	public void unInit() {
		TestLog.debug("Inside uninit");

		try {
			streamManager.deRegisterListener(
					StreamListener.STREAM_STATE_LISTENER, this);

			recordHelper.deRegisterRecordListener(this, null);

		} catch (InvalidParameterException e) {
			TestLog.debug("InvalidParameterException : " + e.getMessage());
		}

		try {
			xtvMgr.cancelXTVEvent(currentEventLocator,
					CancelOption.USER_RECORD_SUSPEND);
			TestLog.debug("recorded event cancelled ");
		} catch (InvalidParameterException e) {
			TestLog.debug("InvalidParameterException : " + e.getMessage());
		} catch (BookingException e) {
			TestLog.debug("BookingException : " + e.getMessage());
		}

		serviceSelector = null;
		streamManager = null;
		serviceList = null;

	}

	public void recordNotification(EventLocator eventLocator, int type,
			int reason) {

		/*
		 * This notification happens when an watching (tuned service) event is
		 * booked for recording
		 */
		TestLog.debug("  recordNotification  type " + type + " and reason "
				+ reason);

		if (type == RecordNotificationType.RECORD_STARTED) {
			recordStarted = true;
		}

		if (recordStarted) {

			xEventFilter = (XTVEventFilter) XTVEventFilter.getXTVEventFilter();
			xtvMgr = XTVManager.getInstance();
			xEventFilter.setXTVFilterType(XTVFilterType.RECORD);

			try {
				xtvEventList = (XTVEventList) xtvMgr.getXTVEventList(
						xEventFilter, XTVSortType.EVENT_START_TIME);
				TestLog.debug("xtvEventList size-->" + xtvEventList.size());
				if ((xtvEventList == null) || (xtvEventList.size() < 1)) {
					TestLog.debug("recorded event list size is less than 1");

				} else {
					indexOfEvent = xtvEventList.findEvent(eventLocator);
					currentEvent = (XTVEvent) xtvEventList
							.elementAt(indexOfEvent);

					currentPlayBackEvent = (XTVEventLocator) currentEvent
							.getEventLocator();
				}

				TestLog.debug("regigtered streamstate listner ");
				// start play back current recorded event
				streamManager.playback(currentPlayBackEvent, 0);
				TestLog.debug("Playback A DONE");
				playBackCalled = true;
				stall(60000);

			} catch (StreamException e) {
				TestLog.debug("StreamException  " + e.getMessageId());
			} catch (InvalidParameterException e) {
				TestLog.debug(" InvalidParameterException---- >"
						+ e.getMessageId());
			} catch (BookingException e) {
				TestLog.debug("BookingException  " + e.getMessageId());
			} catch (InvalidLocatorException e) {
				TestLog.debug("InvalidLocatorException  " + e.getMessageId());
			} catch (EventNotFoundException e) {
				TestLog.debug("InvalidLocatorException  " + e.getMessageId());
			}

		}

	}

}

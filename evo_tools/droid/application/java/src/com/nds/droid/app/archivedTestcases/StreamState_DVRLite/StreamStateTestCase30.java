package com.nds.droid.app.testcases.streamState_DVRLite;

import com.nds.core.FeatureNotSupportedException;
import com.nds.droid.app.helper.ServiceSelector;
import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;
import com.nds.epg.appbase.InvalidLocatorException;
import com.nds.epg.appbase.InvalidParameterException;
import com.nds.epg.si.service.DVBService;
import com.nds.epg.si.service.DVBServiceFilter;
import com.nds.epg.si.service.InvalidServiceFilterException;
import com.nds.epg.si.service.ServiceList;
import com.nds.epg.si.service.ServiceNotFoundException;
import com.nds.epg.stream.StreamException;
import com.nds.epg.stream.StreamListener;
import com.nds.epg.stream.StreamManager;
import com.nds.epg.stream.StreamStateListener;
import com.nds.epg.stream.StreamType;
import com.nds.epg.xtvsi.BookingException;
import com.nds.epg.xtvsi.XTVEvent;
import com.nds.epg.xtvsi.XTVEventFilter;
import com.nds.epg.xtvsi.XTVEventList;
import com.nds.epg.xtvsi.XTVEventLocator;
import com.nds.epg.xtvsi.XTVFilterType;
import com.nds.epg.xtvsi.XTVManager;
import com.nds.epg.xtvsi.XTVSortType;

/* from  playback A  stream , start playback B ,  tune to LIVE Service : we should get notification for LIVE stream started , NO AV loss  */
public class StreamStateTestCase30 extends TestCase implements
		StreamStateListener {

	private boolean playBackStarted;
	private XTVEventFilter xEventFilter;
	private XTVEventList xtvEventList;
	private XTVManager xtvMgr;
	private XTVEventLocator firstPlayBackEvent;

	private StreamManager streamManager;
	private ServiceSelector serviceSelector;
	private int serviceFilter;
	private ServiceList serviceList;
	Listner listner = null;
	private XTVEventLocator secondPlayBackEvent;
	private int channelNo;
	private boolean status;
	private DVBService currentService;
	private int currentChannelNo;
	private XTVEvent firstEvent;
	private boolean streamStopCalled;

	public boolean init(String sequenceId, TestCaseParam param) {
		TestLog.debug("INIT STARTED");

		streamManager = StreamManager.getInstance();
		listner = new Listner();
		xEventFilter = (XTVEventFilter) XTVEventFilter.getXTVEventFilter();
		xtvMgr = XTVManager.getInstance();
		xEventFilter.setXTVFilterType(XTVFilterType.RECORD);
		try {
			xtvEventList = (XTVEventList) xtvMgr.getXTVEventList(xEventFilter,
					XTVSortType.EVENT_START_TIME);
			TestLog.debug("xtvEventList size-->" + xtvEventList.size());
			if ((xtvEventList == null) || (xtvEventList.size() < 2)) {
				TestLog.debug("recorded event list size is less than two");
				return false;
			} else {

				for (int i = 0; i < xtvEventList.size(); i++) {

					XTVEvent event = (XTVEvent) xtvEventList.elementAt(i);

					TestLog.debug("Name of event" + event.getName());

					TestLog
							.debug(" event duration "
									+ event.getEventDuration());
					TestLog.debug(" event start time  "
							+ event.getEventStartTime());

				}

				firstEvent = (XTVEvent) xtvEventList.elementAt(0);
				firstPlayBackEvent = (XTVEventLocator) firstEvent
						.getEventLocator();
			}

			streamManager.registerListener(
					StreamListener.STREAM_STATE_LISTENER, listner);
			TestLog.debug("registered streamstate listner ");
			// stop all stream
			streamManager.getStream().stop();
			streamStopCalled = true;
			TestLog.debug("stream stopped");
			stall(20000);
			status = true;
		} catch (StreamException e) {
			TestLog.debug("StreamException in init " + e.getMessageId());
			if (e.getMessageId() == StreamException.GET_FAILED) {
				try {
					// start play back A
					streamManager.playback(firstPlayBackEvent, 0);
					TestLog.debug("Playback A DONE");
					stall(15000);
					status = true;
				} catch (InvalidParameterException e1) {
					TestLog.debug("InvalidParameterException while PB "
							+ e.getMessageId());
				} catch (StreamException e1) {
					TestLog.debug("StreamException while PB  "
							+ e.getMessageId());
				}
			}

		} catch (InvalidParameterException e) {
			TestLog
					.debug(" InvalidParameterException---- >"
							+ e.getMessageId());
		} catch (BookingException e) {
			TestLog.debug("BookingException in init " + e.getMessageId());
		}
		TestLog.debug("INIT ENDED");

		return status;

	}

	public void execute() {
		TestLog.debug("EXECUTE STARTED ");

		if (playBackStarted) {
			try {

				secondPlayBackEvent = (XTVEventLocator) xtvEventList
						.getEventLocatorAt(1);

				serviceSelector = new ServiceSelector();
				// take service list here
				serviceFilter = DVBServiceFilter.SVC_TYPE_DIGITAL_TV_MASK;
				serviceList = serviceSelector.createServiceList(serviceFilter);
				TestLog.debug("Service list size " + serviceList.size());

				if (!serviceList.isEmpty()) {
					streamManager.registerListener(
							StreamListener.STREAM_STATE_LISTENER, this);
					TestLog.debug("registered streamstate listner ");

					// start play back B
					streamManager.playback(secondPlayBackEvent, 0);
					TestLog.debug("Playback B DONE");

					// tune to live service
					serviceSelector.tuneToChannelByIndex(0);
					channelNo = serviceSelector.getCurrentChannelNumber();
					TestLog.debug("tune to channel " + channelNo);
					stall(100000);
				} else {
					TestLog.debug("SERvice list is emplty ! ");
					return;
				}

			} catch (InvalidParameterException e) {
				TestLog.debug(" InvalidParameterException---- >"
						+ e.getMessageId());
			} catch (StreamException e) {
				TestLog.debug(" StreamException --->" + e.getMessageId());
			} catch (IllegalArgumentException e) {
				TestLog.debug(" InvalidParameterException --->"
						+ e.getMessage());
			} catch (FeatureNotSupportedException e) {
				TestLog.debug(" FeatureNotSupportedException --->"
						+ e.getExceptionId());
			} catch (InvalidServiceFilterException e) {
				TestLog.debug(" InvalidServiceFilterException --->"
						+ e.getMessageId());
			} catch (InvalidLocatorException e) {
				TestLog.debug(" InvalidLocatorException --->"
						+ e.getMessageId());
			} catch (ServiceNotFoundException e) {
				TestLog.debug(" ServiceNotFoundException --->"
						+ e.getMessageId());
			}

		} else {
			TestLog.debug("play back not started  ");
		}

		TestLog.debug("EXECUTE ENDS ");
	}

	public void unInit() {

		TestLog.debug(" in UnInit");
		try {
			streamManager.deRegisterListener(
					StreamListener.STREAM_STATE_LISTENER, this);
			streamManager.deRegisterListener(
					StreamListener.STREAM_STATE_LISTENER, listner);
		} catch (InvalidParameterException e) {
			TestLog
					.debug(" InvalidParameterException : while deregistering stream ");
		}
		xEventFilter = null;
		xtvEventList = null;
		xtvMgr = null;
		firstPlayBackEvent = null;
		streamManager = null;
		serviceSelector = null;
		serviceList = null;
		listner = null;
		secondPlayBackEvent = null;
		TestLog.debug(" UnInit ends");

	}

	public void streamStateChanged(int streamType, int newState) {

		TestLog.debug("Callback for streamstateChanged");
		TestLog.debug("StreamType : " + streamType + "and NewState : "
				+ newState);

		if (newState == StreamStateListener.STREAM_STARTED
				&& streamType == StreamType.LIVE) {

			TestLog.debug("Stream state notification recieved");
			TestLog.debug("Tune to PLAYBACK  is sucess");

			try {
				currentService = (DVBService) StreamManager.getInstance()
						.getStream().getService();
				currentChannelNo = currentService.getServiceChannelNumber();

				TestLog.debug("currentChannelNo " + currentChannelNo);
				TestLog.debug("channelNo " + channelNo);
				if (currentChannelNo == channelNo) {
					TestLog.debug("TestCase :PASS");
					setResult(PASS);
					stall(0);
				} else {
					TestLog.debug("TestCase :FAIL");
					setResult(FAIL);
				}
			} catch (StreamException e) {
				TestLog.debug("StreamException----->" + e.getMessageId());
			}

		} else {
			TestLog.debug("No STREAM_STARTED callBack : TestCase Failed");
		}
	}

	public class Listner implements StreamStateListener {

		public void streamStateChanged(int streamType, int newState) {
			TestLog.debug("Callback for streamstateChanged");
			TestLog.debug("StreamType : " + streamType + "and NewState : "
					+ newState);

			if (streamStopCalled) {
				if (newState == StreamStateListener.STREAM_STOPPED) {
					TestLog.debug("STREAM_STOPPED");
					streamStopCalled = false;
					// start play back A
					try {
						streamManager.playback(firstPlayBackEvent, 0);
						TestLog.debug("Playback A DONE");
					} catch (InvalidParameterException e) {
						TestLog.debug(" InvalidParameterException --->"
								+ e.getMessage());
					} catch (StreamException e) {
						TestLog
								.debug(" StreamException  : while starting playback A ->"
										+ e.getMessageId());
					}

				}
			}
			if (newState == StreamStateListener.STREAM_STARTED
					&& streamType == StreamType.PLAYBACK) {
				TestLog.debug("STREAM_STARTED ");
				playBackStarted = true;
			}

		}

	}

}

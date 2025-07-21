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

/* from  playback A  stream ,  tune to LIVE Service  A ,  tune to LIVE Service  B : we should get notification for LIVE Service B stream started , NO AV loss  */
public class StreamStateTestCase34 extends TestCase implements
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
	private int channelNo;
	private boolean status;
	private DVBService currentService;
	private int currentChannelNo;
	private XTVEvent firstEvent;
	private boolean streamStopCalled;

	public boolean init(String sequenceId, TestCaseParam param) {
		TestLog.debug("INIT STARTED");
		listner = new Listner();
		streamManager = StreamManager.getInstance();
		xEventFilter = (XTVEventFilter) XTVEventFilter.getXTVEventFilter();
		xtvMgr = XTVManager.getInstance();
		xEventFilter.setXTVFilterType(XTVFilterType.RECORD);
		try {
			xtvEventList = (XTVEventList) xtvMgr.getXTVEventList(xEventFilter,
					XTVSortType.EVENT_START_TIME);
			TestLog.debug("xtvEventList size-->" + xtvEventList.size());
			if ((xtvEventList == null) || (xtvEventList.size() <= 0)) {
				TestLog.debug("recorded event list size is  Zero");
				return false;
			} else {
				firstEvent = (XTVEvent) xtvEventList.elementAt(0);
				firstPlayBackEvent = (XTVEventLocator) firstEvent
						.getEventLocator();
			}

			streamManager.registerListener(
					StreamListener.STREAM_STATE_LISTENER, listner);
			TestLog.debug("regigtered streamstate listner ");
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
					TestLog.debug("StreamException while pB  "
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
				serviceSelector = new ServiceSelector();
				serviceFilter = DVBServiceFilter.SVC_TYPE_DIGITAL_TV_MASK;
				serviceList = serviceSelector.createServiceList(serviceFilter);
				TestLog.debug("Service list size " + serviceList.size());
				if (!serviceList.isEmpty() && serviceList.size() > 2) {
					streamManager.registerListener(
							StreamListener.STREAM_STATE_LISTENER, this);
					TestLog.debug("registered streamstate listner ");
					// tune to first live service
					serviceSelector.tuneToChannelByIndex(0);

					// tune to second live service
					serviceSelector.tuneToChannelByIndex(1);
					channelNo = serviceSelector.getCurrentChannelNumber();

					TestLog.debug("tune to index ");
					stall(20000);
				} else {
					TestLog.debug("Service list is emplty ! ");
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

		TestLog.debug("TestCase  UnInit");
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

		TestLog.debug("TestCase in UnInit ends");

	}

	public void streamStateChanged(int streamType, int newState) {

		TestLog.debug("Callback for streamstateChanged");
		TestLog.debug("StreamType : " + streamType + "and NewState : "
				+ newState);

		if (newState == StreamStateListener.STREAM_STARTED
				&& streamType == StreamType.LIVE) {

			try {
				currentService = (DVBService) StreamManager.getInstance()
						.getStream().getService();
			} catch (StreamException e) {
				TestLog
						.debug("StreamException : while getting current service "
								+ e.getMessageId());
			}
			currentChannelNo = currentService.getServiceChannelNumber();

			TestLog.debug("currentChannelNo " + currentChannelNo);
			TestLog.debug("channelNo " + channelNo);
			if (currentChannelNo == channelNo) {
				TestLog.debug("TestCase :PASS");
				TestLog.debug(" tuned to first service  currentChannelNo--> "
						+ currentChannelNo + " channelNo  " + channelNo);
				TestLog.debug("TestCase :PASS : LIVE :STREAM_STARTED");
				setResult(PASS);
				stall(0);
			} else {
				TestLog.debug("TestCase :FAIL : LIVE :STREAM_NOT_STARTED");
				setResult(FAIL);

			}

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
										+ e.getMessage());
					}

				}
			}

			if (newState == StreamStateListener.STREAM_STARTED
					&& streamType == StreamType.PLAYBACK) {
				TestLog.debug("PLAYBACK :STREAM_STARTED");
				playBackStarted = true;
			}

		}

	}

}

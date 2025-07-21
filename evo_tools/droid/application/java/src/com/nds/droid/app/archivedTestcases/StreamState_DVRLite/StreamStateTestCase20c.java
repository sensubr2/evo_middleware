package com.nds.droid.app.testcases.streamState_DVRLite;

import com.nds.core.FeatureNotSupportedException;
import com.nds.droid.app.helper.ServiceSelector;
import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;
import com.nds.epg.appbase.InvalidLocatorException;
import com.nds.epg.appbase.InvalidParameterException;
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

/* During Live - Play back   request :  play back should start  */

public class StreamStateTestCase20c extends TestCase implements
		StreamStateListener {

	private ServiceSelector serviceSelector;
	private StreamManager streamManager;
	private ServiceList serviceList;
	private boolean liveStarted;
	private XTVEventFilter xEventFilter;
	private XTVEventList xtvEventList;
	private XTVEvent playbckXtvEvent;
	private boolean playback;

	public boolean init(String sequenceId, TestCaseParam param) {

		serviceSelector = new ServiceSelector();

		streamManager = StreamManager.getInstance();

		try {
			streamManager.registerListener(
					StreamListener.STREAM_STATE_LISTENER, this);
			TestLog.debug("register");
			serviceList = serviceSelector
					.createServiceList(DVBServiceFilter.SVC_TYPE_DIGITAL_TV_MASK);
			TestLog.debug("service list");
			TestLog.debug("serviceList size is : " + serviceList.size());

			if (serviceList.size() > 0) {

				serviceSelector.tuneToChannelByIndex(0);

				TestLog.debug("Tuned to channel at index zero");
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
			xEventFilter = (XTVEventFilter) XTVEventFilter.getXTVEventFilter();
			xEventFilter.setXTVFilterType(XTVFilterType.RECORD);
			try {
				xtvEventList = (XTVEventList) XTVManager.getInstance()
						.getXTVEventList(xEventFilter,
								XTVSortType.EVENT_START_TIME);
			} catch (InvalidParameterException e) {
				TestLog.debug("InvalidParameterException : " + e.getMessage());
			} catch (BookingException e) {
				TestLog.debug("BookingException : " + e.getMessage());
			}

			TestLog.debug("xtvEventList size : " + xtvEventList.size());

			if (xtvEventList.size() < 1) {
				TestLog.debug("XTVEvent list size is less than 2");
				return;
			}

			playbckXtvEvent = (XTVEvent) xtvEventList.elementAt(0);
			try {
				streamManager.playback((XTVEventLocator) playbckXtvEvent
						.getEventLocator(), 0);
				stall(20000);
				playback = true;
				TestLog.debug(" playedback event started");
			} catch (InvalidParameterException e) {
				TestLog.debug("InvalidParameterException : " + e.getMessage());
			} catch (StreamException e) {
				TestLog.debug("StreamException : " + e.getMessageId());
			}

		}

		else {
			TestLog.debug("Live not started");
		}

	}

	public void streamStateChanged(int streamType, int newState) {
		TestLog.debug("streamstateChanged callback");
		TestLog.debug("streamType : " + streamType + " newState : " + newState);
		if ((streamType == StreamType.LIVE)
				&& (newState == StreamStateListener.STREAM_STARTED)) {

			liveStarted = true;
			TestLog.debug("LIVE : STREAM_STARTED ");
		}

		if (playback) {
			if ((streamType == StreamType.PLAYBACK)
					&& (newState == StreamStateListener.STREAM_STARTED)) {
				TestLog.debug("PLAYBACK  :STREAM_STARTED : Testcase PASS");
				setResult(PASS);
				stall(0);
			} else {
				TestLog
						.debug("PLAYBACK OR LIVE  :STREAM_NOT_STARTED :: Testcase FAIL");
				setResult(FAIL);
			}
		}
	}

	public void unInit() {
		TestLog.debug("Inside uninit");

		try {
			streamManager.deRegisterListener(
					StreamListener.STREAM_STATE_LISTENER, this);
		} catch (InvalidParameterException e) {
			TestLog.debug("InvalidParameterException : " + e.getMessage());
		}

		serviceSelector = null;
		streamManager = null;
		serviceList = null;
		xEventFilter = null;
		xtvEventList = null;
		playbckXtvEvent = null;

	}

}

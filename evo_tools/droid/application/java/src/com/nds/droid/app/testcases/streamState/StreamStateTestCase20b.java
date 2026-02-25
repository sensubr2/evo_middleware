package com.nds.droid.app.testcases.streamState;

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

/* During Live, service A - Live, service B, stop all stream   */

public class StreamStateTestCase20b extends TestCase implements
		StreamStateListener {

	private ServiceSelector serviceSelector;
	private StreamManager streamManager;
	private ServiceList serviceList;
	private boolean liveStarted;
	private int channelNoOne;
	private DVBService currentService;
	private int currentChannelNo;
	private boolean streamStoppedNotification;
	private boolean streamStopCalled;

	public boolean init(String sequenceId, TestCaseParam param) {

		serviceSelector = new ServiceSelector();

		streamManager = StreamManager.getInstance();

		try {
			streamManager.registerListener(
					StreamListener.STREAM_STATE_LISTENER, this);

			serviceList = serviceSelector
					.createServiceList(streamStateSuite.serviceFilterMask);

			TestLog.debug("serviceList size is : " + serviceList.size());

			if (serviceList.size() > 0) {

				// tune to service A
				serviceSelector.tuneToChannelByIndex(streamStateSuite.indexOfRec1Service);
				channelNoOne = serviceSelector.getCurrentChannelNumber();
				TestLog.debug("Tuned to channel at index : " + streamStateSuite.indexOfRec1Service);
				stall(15000);
				TestLog.debug("Stall for 15 sec");
			} else {
				TestLog.debug("service list is less then 1 ");
			}
		} catch (IllegalArgumentException e) {
			TestLog.debug("IllegalArgumentException " + e.getMessage());
		} catch (ServiceNotFoundException e) {
			TestLog.debug("ServiceNotFoundException " + e.getMessage());
		} catch (InvalidLocatorException e) {
			TestLog.debug("InvalidLocatorException " + e.getMessage());
		} catch (StreamException e) {
			TestLog.debug("StreamException " + e.getMessage());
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

				if (serviceList.size() > 1) {
					// tune to service B
					serviceSelector.tuneToChannelByIndex(streamStateSuite.indexOfRec2Service);
					TestLog.debug("Tuned to channel at index : " + streamStateSuite.indexOfRec2Service);

					// call stream stop
					streamManager.getStream().stop();
					streamStopCalled = true;

					TestLog.debug("Stopped the stream");
					stall(100000);

				} else {
					TestLog.debug("service list is less then 1 ");
				}

			} catch (StreamException e) {
				TestLog.debug("StreamException " + e.getMessageId());
			} catch (IllegalArgumentException e) {
				TestLog.debug("IllegalArgumentException " + e.getMessage());
			} catch (ServiceNotFoundException e) {
				TestLog.debug("ServiceNotFoundException " + e.getMessageId());
			} catch (InvalidLocatorException e) {
				TestLog.debug("InvalidLocatorException " + e.getMessageId());
			}
		} else {
			TestLog.debug("Live not started");
		}

	}

	public void streamStateChanged(int streamType, int newState) {

		TestLog.debug("streamstateChanged callback");
		TestLog.debug("streamType : " + streamType + " newState : " + newState);

		if ((streamType == StreamType.LIVE)
				&& (newState == StreamStateListener.STREAM_STARTED)) {

			TestLog.debug("first time streamstateChanged callback");
			try {
				currentService = (DVBService) StreamManager.getInstance()
						.getStream().getService();
				currentChannelNo = currentService.getServiceChannelNumber();

				TestLog.debug("currentChannelNo " + currentChannelNo);
				TestLog.debug("channelNoOne " + channelNoOne);
				if (currentChannelNo == channelNoOne) {
					liveStarted = true;
					TestLog
							.debug(" tuned to first service  currentChannelNo--> "
									+ currentChannelNo
									+ " channelNoOne  "
									+ channelNoOne);
				} else {
					liveStarted = false;
				}
			} catch (StreamException e) {
				TestLog.debug("StreamException----->" + e.getMessageId());
			}

		} else {
			TestLog.debug("NO LIVE STARTED");
		}

		if (streamStopCalled) {
			if (newState == StreamStateListener.STREAM_STOPPED) {
				TestLog
						.debug("Stream state notification recieved STREAM_STOPPED");
				streamStoppedNotification = true;
			} else {
				TestLog.debug("No STREAM_STOPPED callBack :");
			}

			if (streamStoppedNotification) {
				setResult(PASS);
				stall(0);
				TestLog.debug("stream is stand by hence : Testcase pass  ");
			} else {
				setResult(FAIL);
				TestLog
						.debug("stream not went  stand by hence : Testcase faill  ");
			}
		}
	}

	public void unInit() {
		TestLog.debug("Inside uninit");

		try {
			streamManager.deRegisterListener(
					StreamListener.STREAM_STATE_LISTENER, this);
		} catch (InvalidParameterException e) {
			TestLog.debug("InvalidParameterException : " + e.getMessageId());
		}

		serviceSelector = null;
		streamManager = null;
		serviceList = null;
	}

}

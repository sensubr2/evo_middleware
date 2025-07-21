package com.nds.droid.app.testcases.streamState;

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
import com.nds.epg.stream.Stream;
import com.nds.epg.stream.StreamException;
import com.nds.epg.stream.StreamListener;
import com.nds.epg.stream.StreamManager;
import com.nds.epg.stream.StreamStateListener;
import com.nds.epg.stream.StreamType;

/* During RBPlayback - Live transition, stop is requested */

public class StreamStateTestCase27 extends TestCase implements
		StreamStateListener {

	private ServiceSelector serviceSelector;
	private StreamManager streamManager;
	private ServiceList serviceList;
	private boolean rbPlayBackStarted;
	private boolean streamStopCalled;
	private boolean livestarted;
	private Stream currentStream;
	private Listner listner = null;

	public boolean init(String sequenceId, TestCaseParam param) {

		listner = new Listner();
		serviceSelector = new ServiceSelector();

		streamManager = StreamManager.getInstance();

		try {
			streamManager.registerListener(
					StreamListener.STREAM_STATE_LISTENER, this);

			serviceList = serviceSelector
					.createServiceList(DVBServiceFilter.SVC_TYPE_DIGITAL_TV_MASK);

			TestLog.debug("serviceList size is : " + serviceList.size());

			if (serviceList.size() < 2) {
				TestLog.debug("List size not suffecient to run testcase");
				return false;
			}
			//modified lined Tuned to index Zero instead of 3
			serviceSelector.tuneToChannelByIndex(0);

			TestLog.debug("Tuned to channel at index zero");
			stall(15000);
			TestLog.debug("Stall for 15 sec");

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

		if (livestarted) {

			try {
				streamManager.registerListener(
						StreamListener.STREAM_STATE_LISTENER, listner);
				streamManager.getStream().setSpeed(0);
				TestLog.debug("Paused the current stream");
				stall(40000);
			} catch (InvalidParameterException e) {
				TestLog.debug("InvalidParameterException : " + e.getMessage());
			} catch (StreamException e) {
				TestLog.debug("StreamException : " + e.getMessageId());
			}

		}

		else {
			TestLog.debug("live not started");
		}

	}

	public void streamStateChanged(int streamType, int newState) {

		TestLog.debug("streamstateChanged callback");
		TestLog.debug("streamType : " + streamType + " newState : " + newState);

		if ((streamType == StreamType.LIVE)
				&& (newState == StreamStateListener.STREAM_STARTED)
				&& !rbPlayBackStarted) {
			livestarted = true;

		}

		if (streamStopCalled) {

			if (((streamType == StreamType.LIVE) || (streamType == StreamType.RB_PLAYBACK))
					&& (newState == StreamStateListener.STREAM_STOPPED)) {
				setResult(PASS);
				stall(0);
			} else {
				TestLog.debug("TestCase failed");
				setResult(FAIL);
			}
		}
	}

	public void unInit() {
		TestLog.debug("Inside uninit");

		try {
			streamManager.deRegisterListener(
					StreamListener.STREAM_STATE_LISTENER, this);
			streamManager.deRegisterListener(
					StreamListener.STREAM_STATE_LISTENER, listner);
		} catch (InvalidParameterException e) {
			TestLog.debug("InvalidParameterException : " + e.getMessage());
		}

		serviceSelector = null;
		streamManager = null;
		serviceList = null;
	}

	public class Listner implements StreamStateListener {
		public void streamStateChanged(int streamType, int newState) {

			TestLog.debug("streamstateChanged callback");
			TestLog.debug("streamType : " + streamType + " newState : "
					+ newState);

			if ((streamType == StreamType.RB_PLAYBACK)
					&& (newState == StreamStateListener.STREAM_STARTED)) {
				TestLog.debug("RBPlayBack Started");
				try {
					currentStream = streamManager.getStream();
					serviceSelector.tuneToChannelByIndex(1);
					TestLog.debug("Tuned to channel");

					currentStream.stop();
					TestLog.debug("Stream stopped called");
					streamStopCalled = true;
					stall(50000);

				} catch (StreamException e) {
					TestLog.debug("StreamException : " + e.getMessageId());
				} catch (IllegalArgumentException e) {
					TestLog.debug("IllegalArgumentException : "
							+ e.getMessage());
				} catch (ServiceNotFoundException e) {
					TestLog.debug("ServiceNotFoundException : "
							+ e.getMessage());
				} catch (InvalidLocatorException e) {
					TestLog
							.debug("InvalidLocatorException : "
									+ e.getMessage());
				}

			}

		}

	}
}

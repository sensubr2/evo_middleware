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

/* During Live - RBplayback  transition, stop all streams 
 */

public class StreamStateTestCase18 extends TestCase implements
		StreamStateListener {

	private ServiceSelector serviceSelector;
	private StreamManager streamManager;
	private ServiceList serviceList;
	private boolean liveStarted;
	private int tunedChannelNumber;
	private Listner listner;
	private boolean streamStoppedNotification;
	private boolean streamStopCalled;

	public boolean init(String sequenceId, TestCaseParam param) {

		serviceSelector = new ServiceSelector();
		listner = new Listner();
		streamManager = StreamManager.getInstance();

		try {
			streamManager.registerListener(
					StreamListener.STREAM_STATE_LISTENER, this);

			serviceList = serviceSelector
					.createServiceList(DVBServiceFilter.SVC_TYPE_DIGITAL_TV_MASK);

			TestLog.debug("serviceList size is : " + serviceList.size());

			if (serviceList.size() > 0) {
				serviceSelector.tuneToChannelByIndex(0);
				TestLog.debug("Tuned to channel by index zero....");
				tunedChannelNumber = serviceSelector.getCurrentChannelNumber();
				TestLog
						.debug("Channel number tuned to : "
								+ tunedChannelNumber);
				stall(40000);
				TestLog.debug("Stall for 20 sec");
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
				streamManager.registerListener(
						StreamListener.STREAM_STATE_LISTENER, listner);

				// RB Playback started
				streamManager.getStream().setSpeed(0);
				TestLog.debug("Stream is paused");

				// stop all streams
				streamManager.getStream().stop();
				streamStopCalled = true;
				TestLog.debug("Stopped the stream");

				stall(100000);

			} catch (InvalidParameterException e) {
				TestLog.debug("InvalidParameterException " + e.getMessage());
			} catch (StreamException e) {
				TestLog.debug("StreamException " + e.getMessageId());
			} catch (IllegalArgumentException e) {
				TestLog.debug("IllegalArgumentException " + e.getMessage());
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

			liveStarted = true;
			TestLog.debug("liveStarted ----- >" + liveStarted);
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
		listner = null;
	}

	public class Listner implements StreamStateListener {

		public void streamStateChanged(int streamType, int newState) {
			TestLog.debug("Callback for streamstateChanged");
			TestLog.debug("StreamType : " + streamType + "and NewState : "
					+ newState);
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
					TestLog.debug("stream is STREAM_STOPPED : Testcase pass  ");
				} else {
					setResult(FAIL);
					TestLog
							.debug("stream not stopped : Testcase faill  ");
				}

			}
		}
	}

}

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

/* During RBPlayback - Live transition, new live requested */

public class StreamStateTestCase28 extends TestCase implements
		StreamStateListener {

	private ServiceSelector serviceSelector;
	private StreamManager streamManager;
	private ServiceList serviceList;
	private boolean rbPlayBackStarted;
	private boolean tuneCalled;
	private int lastTunedChannelNumber;
	private int decoderChannelnumber;
	private boolean livestarted;

	public boolean init(String sequenceId, TestCaseParam param) {

		serviceSelector = new ServiceSelector();

		streamManager = StreamManager.getInstance();

		try {
			streamManager.registerListener(
					StreamListener.STREAM_STATE_LISTENER, this);

			serviceList = serviceSelector
					.createServiceList(DVBServiceFilter.SVC_TYPE_DIGITAL_TV_MASK);

			TestLog.debug("serviceList size is : " + serviceList.size());

			if (serviceList.size() < 3) {
				TestLog.debug("List size not suffecient to run testcase");
				return false;
			}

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

		if (livestarted) {

			try {
				streamManager.getStream().setSpeed(0);
				TestLog.debug("Paused the current stream");
				stall(5000);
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

		if ((streamType == StreamType.RB_PLAYBACK)
				&& (newState == StreamStateListener.STREAM_STARTED)) {
			TestLog.debug("RBPlayBack Started");
			rbPlayBackStarted = true;
			try {
				serviceSelector.tuneToChannelByIndex(1);
				TestLog.debug("Tuned to channel at index 1");
				serviceSelector.tuneToChannelByIndex(2);
				TestLog.debug("Tuned to channel at index 2");
				tuneCalled = true;
				lastTunedChannelNumber = serviceSelector
						.getCurrentChannelNumber();
				TestLog.debug("lastTunedChannelNumber : "
						+ lastTunedChannelNumber);
				stall(15000);
				TestLog.debug("Stall for 15 sec");
			} catch (StreamException e) {
				TestLog.debug("StreamException : " + e.getMessage());
			} catch (IllegalArgumentException e) {
				TestLog.debug("IllegalArgumentException : " + e.getMessage());
			} catch (ServiceNotFoundException e) {
				TestLog.debug("ServiceNotFoundException : " + e.getMessage());
			} catch (InvalidLocatorException e) {
				TestLog.debug("InvalidLocatorException : " + e.getMessage());
			}
		}

		if (tuneCalled) {

			if ((streamType == StreamType.LIVE)
					&& (newState == StreamStateListener.STREAM_STARTED)) {

				try {
					decoderChannelnumber = ((DVBService) (streamManager
							.getStream().getService()))
							.getServiceChannelNumber();
					TestLog.debug("decoderChannelnumber : "
							+ decoderChannelnumber);
				} catch (StreamException e) {
					TestLog.debug("StreamException " + e.getMessage());
				}

				if (lastTunedChannelNumber == decoderChannelnumber) {
					setResult(PASS);
				} else {
					TestLog
							.debug("Mismatch in channel number : TestCase failed");
					setResult(FAIL);
				}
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
	}
}

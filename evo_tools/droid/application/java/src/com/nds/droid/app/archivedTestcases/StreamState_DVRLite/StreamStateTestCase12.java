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
import com.nds.epg.system.PVRControl;
import com.nds.epg.system.SystemManager;
import com.nds.epg.system.persistentstore.PersistentStoreException;

/* During Live - RBplayback  transition, a 
 * same Live (catch up to live) request */

public class StreamStateTestCase12 extends TestCase implements
		StreamStateListener {

	private ServiceSelector serviceSelector;
	private StreamManager streamManager;
	private ServiceList serviceList;
	private boolean liveStarted;
	private boolean catchupCalled;
	private int decoderChannelnumber;
	private int tunedChannelNumber;
	private PVRControl pvrControl;

	

	public boolean init(String sequenceId, TestCaseParam param) {

		serviceSelector = new ServiceSelector();

		streamManager = StreamManager.getInstance();
		try {
			pvrControl = SystemManager.getInstance().getXTVControl();
		} catch (PersistentStoreException e1) {

			TestLog.debug("PersistentStoreException : in init "
					+ e1.getExceptionID());
			return false;
		}
		try {
			streamManager.registerListener(
					StreamListener.STREAM_STATE_LISTENER, this);

			serviceList = serviceSelector
					.createServiceList(DVBServiceFilter.SVC_TYPE_DIGITAL_TV_MASK);

			TestLog.debug("serviceList size is : " + serviceList.size());
			// set RB depth == 0
			pvrControl.setRBDuration(0, true);
			SystemManager.getInstance().setXTVControl(pvrControl);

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
		} catch (PersistentStoreException e) {
			TestLog.debug("PersistentStoreException " + e.getMessage());
		}
		return true;
	}

	public void execute() {
		TestLog.debug("Inside execute");

		if (liveStarted) {

			try {
				streamManager.getStream().setSpeed(0);
				TestLog.debug("Stream is paused");

				stall(20000);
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
			TestLog.debug("catchupCalled ----- >" + catchupCalled);

			if (catchupCalled) {
				try {
					TestLog.debug("catchupCalled ");
					decoderChannelnumber = ((DVBService) (streamManager
							.getStream().getService()))
							.getServiceChannelNumber();
					TestLog.debug("decoderChannelnumber : "
							+ decoderChannelnumber);
					TestLog.debug("tunedChannelNumber : " + tunedChannelNumber);
				} catch (StreamException e) {
					TestLog.debug("StreamException " + e.getMessage());
				}

				TestLog.debug("tunedChannelNumber " + tunedChannelNumber);
				TestLog.debug("decoderChannelnumber " + decoderChannelnumber);

				if (tunedChannelNumber == decoderChannelnumber) {
					TestLog.debug("TestCase :PASS");
					setResult(PASS);
					stall(0);

				} else {
					TestLog
							.debug("Mismatch in channel number : TestCase failed");
					setResult(FAIL);

				}
			}

		}

		if ((streamType == StreamType.RB_PLAYBACK)
				&& (newState == StreamStateListener.STREAM_STARTED)) {
			TestLog.debug("RB_PLAYBACK :  STREAM_STARTED");
			try {
				streamManager.getStream().catchLive();
				catchupCalled = true;
				stall(40000);
			} catch (StreamException e) {
				TestLog.debug("StreamException " + e.getMessageId());
			}
			TestLog.debug("Catch live called");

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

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

/* stop stream ,then tune to LIVE  : we should get notification for LIVE stream started , NO AV loss  */
public class StreamStateTestCase8 extends TestCase implements
		StreamStateListener {

	private boolean streamTypeNone;
	private StreamManager streamManager;
	private ServiceSelector serviceSelector;
	private int serviceFilter;
	private ServiceList serviceList;
	private Listner listner = null;

	private boolean tunedToChannelCalled;
	private boolean tuneToServiceSucess;

	public boolean init(String sequenceId, TestCaseParam param) {
		TestLog.debug("INIT STARTED");
		try {
			streamManager = StreamManager.getInstance();
			listner = new Listner();
			streamManager.registerListener(
					StreamListener.STREAM_STATE_LISTENER, listner);
			streamManager.getStream().stop();
			stall(10000);
		} catch (StreamException e) {
			if (StreamException.GET_FAILED == e.getMessageId()) {
				TestLog.debug("Exception will raise if all stream are stopped");
				streamTypeNone = true;
			}
		} catch (InvalidParameterException e) {
			TestLog
					.debug(" InvalidParameterException---- >"
							+ e.getMessageId());
		}
		TestLog.debug("INIT ENDED");

		return true;

	}

	public void execute() {
		TestLog.debug("EXECUTE STARTED ");

		if (streamTypeNone) {
			try {
				serviceSelector = new ServiceSelector();
				// take list here
				serviceFilter = DVBServiceFilter.SVC_TYPE_AVC_HD_DIGITAL_TV_MASK
						| DVBServiceFilter.SVC_TYPE_DIGITAL_TV_MASK
						| DVBServiceFilter.SVC_TYPE_AVC_SD_DIGITAL_TV_MASK;
				serviceList = serviceSelector.createServiceList(serviceFilter);
				TestLog.debug("Service list size " + serviceList.size());
				if (!serviceList.isEmpty()) {
					streamManager.registerListener(
							StreamListener.STREAM_STATE_LISTENER, this);
					TestLog.debug("registered streamstate listner ");
					// tune to live service
					serviceSelector.tuneToChannelByIndex(1);
					TestLog.debug("tuned to service ");
					tunedToChannelCalled = true;
					stall(20000);
				} else {
					TestLog.debug("Service list is emplty ! ");
				}
			} catch (InvalidParameterException e) {
				TestLog.debug(" InvalidParameterException---- >"
						+ e.getMessageId());
			} catch (StreamException e) {
				TestLog.debug(" StreamException --->" + e.getMessageId());
			} catch (IllegalArgumentException e) {
				TestLog.debug(" InvalidParameterException --->");
			} catch (ServiceNotFoundException e) {
				TestLog.debug(" ServiceNotFoundException -->"
						+ e.getMessageId());
			} catch (InvalidLocatorException e) {
				TestLog.debug(" InvalidLocatorException --->"
						+ e.getMessageId());
			} catch (FeatureNotSupportedException e) {
				TestLog.debug(" FeatureNotSupportedException --->"
						+ e.getExceptionId());
			} catch (InvalidServiceFilterException e) {
				TestLog.debug(" InvalidServiceFilterException --->"
						+ e.getMessageId());
			}

		} else {
			TestLog.debug("Srtrem is not in stopped stae ");
		}

		TestLog.debug("EXECUTE END ");
	}

	public void unInit() {

		TestLog.debug("TestCase in UnInit");
		try {
			streamManager.deRegisterListener(
					StreamListener.STREAM_STATE_LISTENER, this);
			streamManager.deRegisterListener(
					StreamListener.STREAM_STATE_LISTENER, listner);
		} catch (InvalidParameterException e) {
			TestLog
					.debug(" exception while deRegistering stream : InvalidParameterException ");
		}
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

			TestLog.debug("Stream state notification recieved");
			TestLog
					.debug("Tune to LIVE channel is sucess : LIVE :STREAM_STARTED ");

			tuneToServiceSucess = true;
		} else {
			TestLog.debug("No STREAM_STARTED callBack :");
		}

		if (tunedToChannelCalled) {
			if (tuneToServiceSucess) {
				TestLog.debug("TestCase :PASS");
				setResult(PASS);

				try {
					streamManager.getStream().stop();
					stall(3000);
				} catch (StreamException e) {
					TestLog.debug(" StreamException --->" + e.getMessageId());
				}

			} else {
				TestLog.debug("TestCase :FAIL");
				setResult(FAIL);
				try {
					streamManager.getStream().stop();
					stall(3000);
				} catch (StreamException e) {
					TestLog.debug(" StreamException --->" + e.getMessageId());
				}

			}
		}
	}

	public class Listner implements StreamStateListener {

		public void streamStateChanged(int streamType, int newState) {

			if (newState == StreamStateListener.STREAM_STOPPED) {
				TestLog.debug("Strem Stoped in listner");
				streamTypeNone = true;
			}

		}

	}

}

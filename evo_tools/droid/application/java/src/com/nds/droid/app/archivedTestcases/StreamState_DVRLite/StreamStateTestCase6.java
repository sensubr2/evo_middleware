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

/* stop stream , start live  ,  stop all stream : we should get notification for  stream stopped , NO AV loss  */
public class StreamStateTestCase6 extends TestCase implements
		StreamStateListener {

	private boolean streamTypeNone;
	private StreamManager streamManager;
	private ServiceSelector serviceSelector;
	private int serviceFilter;
	private ServiceList serviceList;
	private Listner listner = null;
	private boolean stopStreamCalled;
	private boolean streamStoppedNotification;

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
				// take list here
				serviceSelector = new ServiceSelector();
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
					TestLog.debug("TUNE TO LIVE DONE");
					// go to stream stop
					streamManager.getStream().stop();
					TestLog.debug("Stopped the stream");
					stopStreamCalled = true;
					stall(100000);
				} else {
					TestLog.debug("SERvice list is emplty ! ");
				}
			} catch (InvalidParameterException e) {
				TestLog.debug(" InvalidParameterException---- >"
						+ e.getMessageId());
			} catch (StreamException e) {
				TestLog.debug(" StreamException --->" + e.getMessageId());
			} catch (IllegalArgumentException e) {
				TestLog.debug(" InvalidParameterException --->"
						+ e.getMessage());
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

		TestLog.debug("EXECUTE FAIL ");
	}

	public void unInit() {

		TestLog.debug("TestCase6 in UnInit");
		try {
			streamManager.deRegisterListener(
					StreamListener.STREAM_STATE_LISTENER, this);
			streamManager.deRegisterListener(
					StreamListener.STREAM_STATE_LISTENER, listner);
		} catch (InvalidParameterException e) {
			TestLog
					.debug(" InvalidParameterException : while deregistering stream ");
		}

		streamManager = null;
		serviceSelector = null;
		serviceList = null;
		listner = null;
		TestLog.debug("TestCase6 in UnInit ends");

	}

	public void streamStateChanged(int streamType, int newState) {

		TestLog.debug("Callback for streamstateChanged");
		TestLog.debug("StreamType : " + streamType + "and NewState : "
				+ newState);

		if (stopStreamCalled) {
			if (newState == StreamStateListener.STREAM_STOPPED) {
				TestLog
						.debug("Stream state notification recieved STREAM_STOPPED");
				streamStoppedNotification = true;
			} else {
				TestLog.debug("No STREAM_STOPPED callBack :");
			}
		}
		if (streamStoppedNotification) {
			setResult(PASS);
			stall(0);
			TestLog.debug("stream is stand by hence : Testcase pass  ");
		} else {
			setResult(FAIL);
			TestLog.debug("stream not went  stand by hence : Testcase faill  ");
		}

	}

	public class Listner implements StreamStateListener {

		public void streamStateChanged(int streamType, int newState) {

			if (newState == StreamStateListener.STREAM_STOPPED) {
				TestLog.debug("Strem Stoped");
				streamTypeNone = true;
			}

		}

	}

}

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

/* stop stream , tune to LIVE A  , then tune to LIVE B : we should get notification for LIVE B stream Sstarted , NO AV loss  */
public class StreamStateTestCase5 extends TestCase implements
		StreamStateListener {
	private boolean streamTypeNone;

	private StreamManager streamManager;
	private ServiceSelector serviceSelector;

	private int serviceFilter;
	private ServiceList serviceList;
	Listner listner = null;
	private int channelNo;
	private DVBService currentService;
	private int currentChannelNo;

	private int channelNo1;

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
				if ((serviceList != null) || (serviceList.size() > 1)) {
					streamManager.registerListener(
							StreamListener.STREAM_STATE_LISTENER, this);
					TestLog.debug("registered streamstate listner ");

					// tune to LIVE A service
					serviceSelector.tuneToChannelByIndex(0);
					channelNo1 = serviceSelector.getCurrentChannelNumber();
					TestLog.debug("tune to LIVE A service DONE    "
							+ channelNo1);

					// tune to LIVE B service

					serviceSelector.tuneToChannelByIndex(1);

					channelNo = serviceSelector.getCurrentChannelNumber();

					TestLog
							.debug("tune to LIVE B service DONE    "
									+ channelNo);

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
			TestLog.debug("Stream is not in stopped state ");
		}

		TestLog.debug("EXECUTE ENDS ");
	}

	public void unInit() {

		TestLog.debug("TestCase5 in UnInit");
		try {
			streamManager.deRegisterListener(
					StreamListener.STREAM_STATE_LISTENER, this);
			streamManager.deRegisterListener(
					StreamListener.STREAM_STATE_LISTENER, listner);
		} catch (InvalidParameterException e) {
			TestLog
					.debug("[exception while deRegistering stream ] InvalidParameterException ");
		}

		streamManager = null;
		serviceSelector = null;
		serviceList = null;
		listner = null;

		TestLog.debug("TestCase5 in UnInit ends");

	}

	public void streamStateChanged(int streamType, int newState) {

		TestLog.debug("Callback for streamstateChanged");
		TestLog.debug("StreamType : " + streamType + "and NewState : "
				+ newState);

		if (newState == StreamStateListener.STREAM_STARTED
				&& streamType == StreamType.LIVE) {

			TestLog.debug("Stream state notification recieved");
			TestLog.debug("Tune to LIVE channel is sucess");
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
			TestLog.debug("No STREAM_STARTED callBack :");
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

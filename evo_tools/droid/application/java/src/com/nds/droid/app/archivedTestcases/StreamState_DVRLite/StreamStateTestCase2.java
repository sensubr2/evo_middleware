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
import com.nds.epg.si.service.Service;
import com.nds.epg.si.service.ServiceList;
import com.nds.epg.si.service.ServiceLocator;
import com.nds.epg.si.service.ServiceNotFoundException;
import com.nds.epg.stream.StreamException;
import com.nds.epg.stream.StreamListener;
import com.nds.epg.stream.StreamManager;
import com.nds.epg.stream.StreamStateListener;
import com.nds.epg.stream.StreamType;
import com.nds.epg.xtvsi.BookingException;
import com.nds.epg.xtvsi.XTVEventFilter;
import com.nds.epg.xtvsi.XTVEventList;
import com.nds.epg.xtvsi.XTVEventLocator;
import com.nds.epg.xtvsi.XTVFilterType;
import com.nds.epg.xtvsi.XTVManager;
import com.nds.epg.xtvsi.XTVSortType;

/* stop stream , start play back , stop all stream ,  then tune to LIVE  : we should get notification for LIVE stream Started , NO AV loss  */
public class StreamStateTestCase2 extends TestCase implements
		StreamStateListener {

	private boolean streamTypeNone;
	private XTVEventFilter xEventFilter;
	private XTVEventList xtvEventList;
	private XTVManager xtvMgr;
	private XTVEventLocator firstPlayBackEvent;

	private StreamManager streamManager;
	private ServiceSelector serviceSelector;
	private int serviceFilter;
	private ServiceList serviceList;
	Listner listner = null;
	private Service service;
	private ServiceLocator serviceLocator;
	private int index;
	private int channelNo;
	private DVBService currentService;
	private int currentChannelNo;

	public boolean init(String sequenceId, TestCaseParam param) {
		TestLog.info("INIT STARTED");
		try {
			streamManager = StreamManager.getInstance();
			listner = new Listner();
			streamManager.registerListener(
					StreamListener.STREAM_STATE_LISTENER, listner);
			streamManager.getStream().stop();
			stall(10000);
		} catch (StreamException e) {
			if (StreamException.GET_FAILED == e.getMessageId()) {
				System.out
						.println("Exception will raise if all stream are stopped");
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
			// start play back here and tune to live
			xEventFilter = (XTVEventFilter) XTVEventFilter.getXTVEventFilter();
			xtvMgr = XTVManager.getInstance();
			xEventFilter.setXTVFilterType(XTVFilterType.RECORD);
			try {
				xtvEventList = (XTVEventList) xtvMgr.getXTVEventList(
						xEventFilter, XTVSortType.EVENT_START_TIME);
				TestLog.debug("xtvEventList size-->" + xtvEventList.size());
				if ((xtvEventList == null) || (xtvEventList.size() <= 0)) {
					TestLog.debug("recorded event list size is zero");
					return;
				} else {
					firstPlayBackEvent = (XTVEventLocator) xtvEventList
							.getEventLocatorAt(0);
				}

				serviceSelector = new ServiceSelector();
				// create a service list
				serviceFilter =  DVBServiceFilter.SVC_TYPE_DIGITAL_TV_MASK;
						
				serviceList = serviceSelector.createServiceList(serviceFilter);
				TestLog.debug("Service list size " + serviceList.size());
				if (!serviceList.isEmpty()) {
					service = (Service) serviceList.getCurrentElement();
					serviceLocator = service.getServiceLocator();

					TestLog.debug("service list size:" + serviceList.size());
					index = serviceList.findService(serviceLocator);

					TestLog.debug("Found at " + index);
					streamManager.registerListener(
							StreamListener.STREAM_STATE_LISTENER, this);
					TestLog.debug("registered streamstate listner ");
					// start play back (check for play back object)
					streamManager.playback(firstPlayBackEvent, 0);
					TestLog.debug("Playback DONE");
					// stream.stop()
					streamManager.getStream().stop();
					TestLog.debug("SREAM STOP DONE");
					// tune to live service
					serviceSelector.tuneToChannelByIndex(0);
					channelNo = serviceSelector.getCurrentChannelNumber();
					TestLog.debug("TUNE TO CHANNEL  DONE");
					stall(20000);
				} else {
					TestLog.debug("SERvice list is emplty ! ");
				}
			} catch (InvalidParameterException e) {
				TestLog.debug(" InvalidParameterException---- >"
						+ e.getMessageId());
			} catch (BookingException e) {
				TestLog.debug(" BookingException --- >" + e.getMessageId());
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

		TestLog.debug("EXECUTE END ");
	}

	public void unInit() {

		TestLog.debug("TestCase1 in UnInit");
		try {
			streamManager.deRegisterListener(
					StreamListener.STREAM_STATE_LISTENER, this);
			streamManager.deRegisterListener(
					StreamListener.STREAM_STATE_LISTENER, listner);
		} catch (InvalidParameterException e) {
			TestLog
					.debug(" InvalidParameterException : while deregister lisner");
		}

		xEventFilter = null;
		xtvEventList = null;
		xtvMgr = null;
		firstPlayBackEvent = null;
		streamManager = null;
		serviceSelector = null;
		serviceList = null;
		listner = null;
		service = null;
		serviceLocator = null;

		TestLog.debug("TestCase2 in UnInit ends");

	}

	public void streamStateChanged(int streamType, int newState) {

		TestLog.debug("Callback for streamstateChanged");
		TestLog.debug("StreamType : " + streamType + "and NewState : "
				+ newState);

		if (newState == StreamStateListener.STREAM_STARTED
				&& streamType == StreamType.LIVE) {

			TestLog.debug("Stream state notification recieved");
			TestLog.debug("Tune to LIVE channel is sucess");

			serviceSelector.getCurrentChannelNumber();
			try {
				currentService = (DVBService) StreamManager.getInstance()
						.getStream().getService();
				currentChannelNo = currentService.getServiceChannelNumber();
				if (currentChannelNo == channelNo) {
					TestLog.debug("TestCase :PASS");
					setResult(PASS);
					stall(0);
				} else {
					TestLog.debug("TestCase :FAIL");
					setResult(FAIL);
					stall(0);
				}

			} catch (StreamException e) {
				TestLog.debug("StreamException----->" + e.getMessageId());
			}

		} else {
			TestLog.debug("No STREAM_STARTED callBack ");
		}
	}

	public class Listner implements StreamStateListener {

		public void streamStateChanged(int streamType, int newState) {

			if (newState == StreamStateListener.STREAM_STOPPED) {
				TestLog.debug("Stream Stoped");
				streamTypeNone = true;
			}

		}

	}

}

/*****************************************************************************
 *  Copyright (c) 2012  : NDS Ltd.
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in NDS Ltd. without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 *****************************************************************************
 *
 *  Project Name           			: NDS  Core Engine DROID
 *  Task/Module Name   				: XTVTwoSR
 *  File Name               		: XTVTwoSRTestcase4 
 *  Author                  		: heerawanthik
 *
 *****************************************************************************/

package com.nds.droid.app.testcases.XTVTwoSR;

import java.util.NoSuchElementException;
import java.util.Timer;
import java.util.TimerTask;
import com.nds.droid.app.helper.EventListHelper;
import com.nds.droid.app.helper.ParameterExtractor;
import com.nds.droid.app.helper.RecordHelper;
import com.nds.droid.app.helper.ServiceSelector;
import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;
import com.nds.epg.stream.PlaybackConfig;
import com.nds.epg.stream.StreamException;
import com.nds.epg.stream.StreamListener;
import com.nds.epg.stream.StreamStateListener;
import com.nds.epg.stream.StreamType;
import com.nds.epg.appbase.EPGTime;
import com.nds.epg.appbase.InvalidParameterException;
import com.nds.epg.appbase.InvalidLocatorException;
import com.nds.epg.si.event.DVBEventFilter;
import com.nds.epg.si.event.DVBEventList;
import com.nds.epg.si.event.Event;
import com.nds.epg.si.event.InvalidEventFilterException;
import com.nds.epg.si.service.InvalidServiceException;
import com.nds.epg.si.service.ServiceNotFoundException;
import com.nds.epg.si.service.Service;
import com.nds.epg.si.service.ServiceList;
import com.nds.epg.xtvsi.BookingException;
import com.nds.epg.xtvsi.BookingType;
import com.nds.epg.xtvsi.CancelOption;
import com.nds.epg.xtvsi.RecordStatus;
import com.nds.epg.xtvsi.XTVEvent;
import com.nds.epg.xtvsi.XTVEventFilter;
import com.nds.epg.xtvsi.XTVManager;
import com.nds.epg.xtvsi.XTVFilterType;
import com.nds.epg.xtvsi.XTVEventList;
import com.nds.epg.xtvsi.XTVEventLocator;
import com.nds.epg.xtvsi.XTVSortType;
import com.nds.epg.stream.StreamManager;
import com.nds.core.epg.xtvsi.XTVManagerImpl;
import com.nds.epg.stream.StreamPositionOrigin;

/* TestCase Description - Book the current event of two services and check if recording 2SR 
 * 2SR  on SD and HD channels (with playback during recording )
 * */

public class XTVTwoSRTestcase4 extends TestCase {

	TestCaseParam tcp = null;
	ServiceList serList = null;
	private Service service1 = null;
	private Service service2 = null;
	int indexOfService = 0;
	boolean notificationRecieved = false;
	int recordingStartedCount = 0;
	XTVEvent xtvEvent1 = null;
	XTVEvent xtvEvent2 = null;
	private RecordTimerTask recordTimerTask;
	private Timer timer = null;
	RecordHelper recordHelper = null;
	boolean isPlayback = false;
	private PlaybackConfig playBackConfig;
	XTVEvent event = null;
	Listner listner = null;
	private XTVEventLocator secondPlayBackEvent;
	private XTVEventList xtvEventList;
	private XTVEventFilter xEventFilter;
	private XTVManager xtvMgr;
	private XTVEventLocator firstPlayBackEvent;
	boolean twoSRPass = false;

	public boolean init(String id, TestCaseParam param) {
		listner = new Listner();
		this.tcp = param;
		TestLog.info(" Inside init XTVTwoSRTestcase4... ");

		try {

			recordHelper = new RecordHelper();
			recordTimerTask = new RecordTimerTask(this);
			timer = new Timer();
			recordHelper.deleteAllRecords();
			ServiceSelector serviceSelector = new ServiceSelector();
			serList = serviceSelector.getServiceList();
			indexOfService = serList.findService(ParameterExtractor
					.getIntParamValue(tcp, "Service1"));
			service1 = (Service) serList.elementAt(indexOfService);
			TestLog.info(" [XTVTwoSRTestcase4][init()] Service name = "
					+ service1.getServiceName());
			indexOfService = serList.findService(ParameterExtractor
					.getIntParamValue(tcp, "Service2"));
			service2 = (Service) serList.elementAt(indexOfService);
			TestLog.info(" [XTVTwoSRTestcase4][init()] Service name = "
					+ service2.getServiceName());

			/* Book for recording */

			TestLog.info(" [XTVTwoSRTestcase4][init()] called ");
			DVBEventFilter eventFilter = (DVBEventFilter) DVBEventFilter
					.getDVBEventFilter();
			eventFilter.setEventFilterStartTime(EPGTime.getUTCCurrentTime());
			eventFilter.setEventFilterDuration(6 * 60 * 60);
			DVBEventList eventList = (DVBEventList) service1
					.getServiceEventList(eventFilter);
			TestLog.info(" [XTVTwoSRTestcase4][init()] Size of Event List is = "
					+ eventList.size());

			Event event = (Event) eventList.elementAt(0);

			TestLog.info(" [XTVTwoSRTestcase4][init()] Event name = "
					+ event.getEventName());
			notificationRecieved = false;
			recordHelper.addXTVBooking(event, BookingType.SCHEDULER_RECORD); // First
																				// event
			xtvEvent1 = (XTVEvent) XTVManager.getInstance().getXTVEvent(
					recordHelper.currLoc);

			if (null != xtvEvent1) {
				TestLog.info(" [XTVTwoSRTestcase4][init()] XTV Event for booked program");
			} else {
				TestLog.info(" [XTVTwoSRTestcase4][init()] XTVEvent for 1st event is returning NULL so FAIL");
				setResult(FAIL);
			}

			eventList = (DVBEventList) service2
					.getServiceEventList(eventFilter);
			TestLog.info(" [XTVTwoSRTestcase4][init()] Size of Event List is = "
					+ eventList.size());

			event = (Event) eventList.elementAt(0);

			TestLog.info(" [XTVTwoSRTestcase4][init()] Event name = "
					+ event.getEventName());
			recordHelper.addXTVBooking(event, BookingType.SCHEDULER_RECORD); // Second
																				// event
			xtvEvent2 = (XTVEvent) XTVManager.getInstance().getXTVEvent(
					recordHelper.currLoc);
			if (null != xtvEvent2) {
				TestLog.info(" [XTVTwoSRTestcase4][init()] XTV Event for booked program");
			} else {
				TestLog.info(" [XTVTwoSRTestcase4][init()] XTVEvent for 2nd event is returning NULL so FAIL");
				setResult(FAIL);
			}

			/* Max wait time for notification 60 seconds */
			stall(60000);

		} catch (InvalidParameterException e) {
			TestLog.info(" [XTVTwoSRTestcase4][init()] Exception Caught:InvalidParameterException " + e.getMessage() + e.getMessageId());
			setResult(FAIL);
		} catch (NoSuchElementException e) {
			TestLog.info(" [XTVTwoSRTestcase4][init()] Exception Caught:NoSuchElementException " + e.getMessage());
			setResult(FAIL);
		} catch (InvalidEventFilterException e) {
			TestLog.info(" [XTVTwoSRTestcase4][init()] Exception Caught:InvalidEventFilterException " + e.getMessage() + e.getMessageId());
			setResult(FAIL);
		} catch (BookingException e) {
			TestLog.info(" [XTVTwoSRTestcase4][init()] Exception Caught: BookingException" + e.getMessage() + e.getMessageId());
			setResult(FAIL);

		} catch (Exception e) {
			TestLog.info(" [XTVTwoSRTestcase4][init()] Exception Caught:"
					+ e.getMessage());
			setResult(FAIL);
		}
		return true;
	}

	public void execute() {

		/* Playback */

		try {
			xEventFilter = (XTVEventFilter) XTVEventFilter.getXTVEventFilter();
			xtvMgr = XTVManager.getInstance();
			xEventFilter.setXTVFilterType(XTVFilterType.RECORD);
			xtvEventList = (XTVEventList) xtvMgr.getXTVEventList(xEventFilter,
					XTVSortType.EVENT_START_TIME);
			TestLog.debug("xtvEventList size-->" + xtvEventList.size());
			if (xtvEventList == null) {
				TestLog.debug("recorded event list size is less than three");

			} else {
				event = (XTVEvent) xtvEventList.elementAt(0);
				firstPlayBackEvent = (XTVEventLocator) event.getEventLocator();
			}

			StreamManager.getInstance().registerListener(
					StreamListener.STREAM_STATE_LISTENER, listner);
			StreamManager.getInstance().playback(firstPlayBackEvent, 0);
			TestLog.debug("Playback DONE");
			stall(EventListHelper.WAIT_FOR_STREAM_CHANGE);
		} catch (BookingException e) {
			TestLog.debug("BookingException in execute "  + e.getMessage() + e.getMessageId());
		} catch (InvalidParameterException e) {
			TestLog.debug(" InvalidParameterException in execute---- >"
					 + e.getMessage() + e.getMessageId());
		} catch (StreamException e) {
			TestLog.info("StreamException in execute : "  + e.getMessage() + e.getMessageId());
			setResult(FAIL);
		}

	}

	public class Listner implements StreamStateListener {

		public void streamStateChanged(int streamType, int newState) {
			TestLog.info("Callback for streamstateChanged");
			TestLog.info("StreamType : " + streamType + "and NewState : "
					+ newState);
			if ((newState == StreamStateListener.STREAM_STARTED)
					&& (streamType == StreamType.PLAYBACK)) {
				notificationRecieved = true;
				TestLog.info("[XTVRecordTestcase3][StreamStateChanged]"
						+ "Playback Started");
				isPlayback = true; // Set to true, stating playback started
				/* Max wait time for notification 15 seconds */
				stall(15000);
				TestLog.info("RecordTimerTask");
				/* wait for 7 seconds and check if both recordings have started */
				timer.schedule(recordTimerTask, 7000); // Goes to
														// recordTimeDone()

				/* Max wait time for notification 10 seconds */
				stall(10000);
			}
		}

	}

	public void recordTimeDone() {

		XTVEvent xtvEvent = null;
		XTVEventList xtvEventList = null;
		DVBEventList eventList = null;

		TestLog.info(" [XTVTwoSRTestcase4][recordTimeDone()] Done waiting ");

		TestLog.info(" [XTVTwoSRTestcase4][recordTimeDone()] Getting xtv Event List ");

		try {
			/* get xtv event list to check if recordings started */
			xtvEventList = recordHelper
					.getXTVEventListForType(XTVFilterType.RECORD);

			if (null == xtvEventList) {
				TestLog.info(" [XTVTwoSRTestcase4][recordTimeDone()] Getting xtv Event List returned NULL ");
			} else {
				TestLog.info(" [XTVTwoSRTestcase4][recordTimeDone()] Got xtv Event List size "
						+ xtvEventList.size());
			}
			if (xtvEventList.size() > 1) {
				/* Check if got event is recording */
				xtvEvent = (XTVEvent) xtvEventList.elementAt(0);

				if (RecordStatus.PARTIAL_RECORDING == xtvEvent
						.getEventRecordStatus()
						|| RecordStatus.RECORDING == xtvEvent
								.getEventRecordStatus()) {
					TestLog.info("event 1 rec status "
							+ xtvEvent.getEventRecordStatus());
					xtvEvent = (XTVEvent) xtvEventList.elementAt(1);
					TestLog.info(" [XTVTwoSRTestcase4][recordTimeDone()] 1st recording has started");
					TestLog.info("event 2 rec status "
							+ xtvEvent.getEventRecordStatus());
					if (RecordStatus.PARTIAL_RECORDING == xtvEvent
							.getEventRecordStatus()
							|| RecordStatus.RECORDING == xtvEvent
									.getEventRecordStatus()) {
						TestLog.info(" [XTVTwoSRTestcase4][recordTimeDone()] 2nd recording has also started");
						twoSRPass = true; // Set to true, stating 2SR has
											// started
					} else {
						TestLog.info(" [XTVTwoSRTestcase4][recordTimeDone()] 2nd recording has not started Failed");
						setResult(FAIL);

					}
				} else {
					TestLog.info(" [XTVTwoSRTestcase4][recordTimeDone()] 1st recording has not started Failed");
					setResult(FAIL);
				}

			} else {
				TestLog.info(" [XTVTwoSRTestcase4][recordTimeDone()] xtv event list does not have the 2 bookings");
				setResult(FAIL);

			}

		} catch (InvalidParameterException e) {
			TestLog.info(" [XTVTwoSRTestcase4][recordTimeDone()] Exception Caught:InvalidParameterException " + e.getMessage() + e.getMessageId());
			setResult(FAIL);
		} catch (BookingException e) {
			TestLog.info(" [XTVTwoSRTestcase4][recordTimeDone()] Exception Caught: BookingException" + e.getMessage() + e.getMessageId());
			setResult(FAIL);
		}
		notificationRecieved = true;
	}

	public void unInit() {
		TestLog.info(" Inside uninit XTVTwoSRTestcase4... ");

		if (twoSRPass) {
			if (isPlayback) {
				setResult(PASS);
			}
		}
		try {
			// Stop recording
			XTVManager.getInstance().cancelXTVEvent(
					xtvEvent1.getEventLocator(),
					CancelOption.USER_RECORD_SUSPEND);
			XTVManager.getInstance().cancelXTVEvent(
					xtvEvent2.getEventLocator(),
					CancelOption.USER_RECORD_SUSPEND);

			stall(60000); /* wait for notificaiton */
		} catch (InvalidParameterException e) {
			TestLog.info(" [XTVTwoSRTestcase4][unInit()] Exception Caught:InvalidParameterException " + e.getMessage() + e.getMessageId());
			setResult(FAIL);
		} catch (BookingException e) {
			TestLog.info(" [XTVTwoSRTestcase4][unInit()] Exception Caught: BookingException" + e.getMessage() + e.getMessageId());
			setResult(FAIL);
		}
		try {
			if (!notificationRecieved) {
				TestLog.info(" [XTVTwoSRTestcase4][unInit()] No notification Recieved for recording start of 2SR ");
				setResult(FAIL);
			}
			recordHelper.deleteAllRecords();
		} catch (InvalidParameterException e) {
			TestLog.info(" [XTVTwoSRTestcase4][unInit()] Exception Caught:InvalidParameterException " + e.getMessage() + e.getMessageId());
		} catch (BookingException e) {
			TestLog.info(" [XTVTwoSRTestcase4][unInit()] Exception Caught:BookingException " + e.getMessage() + e.getMessageId());
		}
		return;
	}

	/**
	 * The Class RecordTimerTask.
	 */
	private class RecordTimerTask extends TimerTask {

		/*
		 * (non-Javadoc)
		 * 
		 * @see java.util.TimerTask#run()
		 */
		private XTVTwoSRTestcase4 toCallObject = null;

		public RecordTimerTask(XTVTwoSRTestcase4 cbObject) {
			toCallObject = cbObject;
		}

		public void run() {
			{
				toCallObject.recordTimeDone();
			}
		}
	}

}

/* ***************************************************************************
 *  Created on Feb 9, 2009
 *  Copyright (c) 2009  : NDS Ltd.
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in NDS Ltd. without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 ******************************************************************************
 *
 *  Project Name        :  NDS Core EPG Engine
 *  Task/Module Name    :  recording
 *  File Name           :  BookRecordingTestCase29.java
 *  Author              :  prithvir
 *
 *****************************************************************************
 */

package com.nds.droid.app.testcases.BookRecording_DVRLite;

import java.util.NoSuchElementException;
import java.util.Timer;
import java.util.TimerTask;

import com.nds.droid.app.helper.ParameterExtractor;
import com.nds.droid.app.helper.RecordHelper;

import com.nds.droid.app.helper.ServiceSelector;

import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;
import com.nds.epg.stream.StreamException;
import com.nds.epg.appbase.EPGTime;
import com.nds.epg.appbase.InvalidParameterException;
import com.nds.epg.appbase.InvalidLocatorException;
import com.nds.epg.si.event.DVBEventFilter;
import com.nds.epg.si.event.DVBEventList;
import com.nds.epg.si.event.Event;
import com.nds.epg.si.event.EventLocator;
import com.nds.epg.si.event.InvalidEventFilterException;
import com.nds.epg.si.service.InvalidServiceException;
import com.nds.epg.si.service.ServiceNotFoundException;
import com.nds.epg.si.service.Service;
import com.nds.epg.si.service.ServiceList;
import com.nds.epg.xtvsi.BookingException;
import com.nds.epg.xtvsi.BookingType;
import com.nds.epg.xtvsi.RecordStatus;
import com.nds.epg.xtvsi.XTVEventNotificationType;
import com.nds.epg.xtvsi.XTVEvent;
import com.nds.epg.xtvsi.XTVManager;
import com.nds.epg.xtvsi.XTVEventList;
import com.nds.epg.xtvsi.XTVFilterType;
import com.nds.epg.xtvsi.XTVEventLocator;
import com.nds.epg.xtvsi.RecordListener;
import com.nds.epg.xtvsi.RecordNotificationType;
import com.nds.epg.xtvsi.XTVEventListener;
import com.nds.epg.xtvsi.XTVCollectionInfo;
import com.nds.epg.xtvsi.CancelOption;

/*TestCase Description - delete all episodes in series */

public class BookRecordingTestCase29 extends TestCase implements
		RecordListener, XTVEventListener {

	TestCaseParam tcp = null;
	ServiceList serList = null;
	private Service service = null;
	int indexOfService = 0;
	XTVEvent xtvEvent = null;
	private WaitTimerTask29 waitTimerTask29;
	private Timer timer = null;
	Event event = null;
	EventLocator evtLoc = null;
	Event seriesEvent = null;
	Event seriesEventOther = null;
	RecordHelper recordHelper = null;
	boolean notificationReceived = false;

	public boolean init(String id, TestCaseParam param) {

		this.tcp = param;
		TestLog.debug(" Inside init BookRecordingTestCase29... ");

		try {
			recordHelper = new RecordHelper();
			waitTimerTask29 = new WaitTimerTask29(this);
			timer = new Timer();
			recordHelper.deleteAllRecords();
			recordHelper.registerRecordListener(this, this);
			ServiceSelector serviceSelector = new ServiceSelector();
			serList = serviceSelector.getServiceList();
			indexOfService = serList.findService(ParameterExtractor
					.getIntParamValue(tcp, "Service1"));
			service = (Service) serList.elementAt(indexOfService);
			TestLog.debug(" [BookRecordingTestCase29][init()] Service name = "
					+ service.getServiceName());

		} catch (ServiceNotFoundException e) {
			TestLog
					.debug(" [BookRecordingTestCase29][init()] Exception Caught:ServiceNotFoundException ");
		} catch (InvalidServiceException e) {
			TestLog
					.debug(" [BookRecordingTestCase29][init()] Exception Caught:InvalidServiceException ");
		} catch (InvalidParameterException e) {
			TestLog
					.debug(" [BookRecordingTestCase29][init()] Exception Caught:InvalidParameterException ");
		} catch (BookingException e) {
			TestLog
					.debug(" [BookRecordingTestCase29][init()] Exception Caught:BookingException ");
		}
		return true;
	}

	public void waitTimeDone() {
		XTVEventList xtvEventList = null;
		int xtvEventListSize = 0;
		int seriesEventListSize = 0;
		XTVCollectionInfo xtvCollectionInfo = null;
		XTVEventList seriesEventList = null;

		/* Check if other series event is also listed in xtvlist */
		try {
			xtvEventList = recordHelper
					.getXTVEventListForType(XTVFilterType.SERIES_LINK_ALL);
			xtvEventListSize = xtvEventList.size();
			TestLog
					.debug(" [BookRecordingTestCase29][waitTimeDone()] Size of series booked list "
							+ xtvEventListSize);
			/*
			 * xtv list size > 1 if the series linked event of the current event
			 * is automatically booked
			 */
			if (xtvEventListSize > 1) {
				TestLog
						.debug(" [BookRecordingTestCase29][waitTimeDone()] Xtv list size >1, now delete");
				/* Delete all episodes of the series */
				xtvEvent = (XTVEvent) xtvEventList.elementAt(0);
				xtvCollectionInfo = XTVManager.getInstance()
						.getXTVCollectionInfo(xtvEvent.getEventLocator());
				xtvCollectionInfo.delete(CancelOption.DELETE_ALL_EPISODES);

				/* Check if the series events are deleted from list */
				seriesEventList = recordHelper
						.getXTVEventListForType(XTVFilterType.SERIES_LINK_ALL);
				seriesEventListSize = seriesEventList.size();
				TestLog
						.debug(" [BookRecordingTestCase29][waitTimeDone()] Size of series booked list "
								+ seriesEventListSize);

				if (0 == seriesEventListSize) {
					TestLog
							.debug(" [BookRecordingTestCase29][waitTimeDone()] Size of series booked list = 0, PASS");
					setResult(PASS);
				} else {
					TestLog
							.debug(" [BookRecordingTestCase29][waitTimeDone()] Size of series list after deletion not = 0, FAIL");
					setResult(FAIL);
				}
			} else {
				TestLog
						.debug(" [BookRecordingTestCase29][waitTimeDone()] series list size not >1, FAIL");
				setResult(FAIL);
			}

		} catch (InvalidParameterException e) {
			TestLog
					.debug(" [BookRecordingTestCase29][waitTimeDone()] Exception Caught:InvalidParameterException ");
			setResult(FAIL);
		} catch (BookingException e) {
			TestLog
					.debug(" [BookRecordingTestCase29][waitTimeDone()] Exception Caught: BookingException");
			setResult(FAIL);

		}

	}

	public void execute() {

		String eventName = null;
		int eventListSize = 0;
		String eventNameOfSeries = null;

		try {
			TestLog.debug(" [BookRecordingTestCase29][execute()] called ");
			DVBEventFilter eventFilter = (DVBEventFilter) DVBEventFilter
					.getDVBEventFilter();
			eventFilter.setEventFilterStartTime(EPGTime.getUTCCurrentTime());
			/* Get 24 hours events to book series event */
			eventFilter.setEventFilterDuration(24 * 60 * 60);
			DVBEventList eventList = (DVBEventList) service
					.getServiceEventList(eventFilter);

			eventListSize = eventList.size();
			TestLog
					.debug(" [BookRecordingTestCase29][execute()] Size of Event List is = "
							+ eventListSize);
			if (eventListSize >= 1) {
				/* book current event for series */
				event = (Event) eventList.elementAt(0);
				eventNameOfSeries = event.getEventName();
				TestLog
						.debug(" [BookRecordingTestCase29][execute()] Event name of series = "
								+ eventNameOfSeries);

				/* Check if series event */
				if (event.isSeriesEvent()) {
					TestLog
							.debug(" [BookRecordingTestCase29][execute()] Event is series, booking for series");
					/* Continue with booking event for series */
					recordHelper
							.addXTVBooking(event, BookingType.SERIES_RECORD);
					/* wait for notification */
					stall(120000);
				} else {
					TestLog
							.debug(" [BookRecordingTestCase29][execute()] Event is not series, hence cannot continue test");
					setResult(FAIL);
				}

			} else {
				TestLog
						.debug(" [BookRecordingTestCase29][execute()] Event list size < 1, FAIL");
				setResult(FAIL);
			}
		} catch (InvalidParameterException e) {
			TestLog
					.debug(" [BookRecordingTestCase29][execute()] Exception Caught:InvalidParameterException ");
			setResult(FAIL);
		} catch (NoSuchElementException e) {
			TestLog
					.debug(" [BookRecordingTestCase29][execute()] Exception Caught:NoSuchElementException ");
			setResult(FAIL);
		} catch (InvalidEventFilterException e) {
			TestLog
					.debug(" [BookRecordingTestCase29][execute()] Exception Caught:InvalidEventFilterException ");
			setResult(FAIL);
		} catch (BookingException e) {
			TestLog
					.debug(" [BookRecordingTestCase29][execute()] Exception Caught: BookingException");
			setResult(FAIL);

		} catch (Exception e) {
			TestLog
					.debug(" [BookRecordingTestCase29][execute()] Exception Caught:"
							+ e.getMessage());
			setResult(FAIL);
		}
	}

	public void xtvEventNotification(EventLocator eventLocator, int type,
			int eventPropertyType) {

		if (true == notificationReceived) {
			return;
		}

		TestLog
				.debug(" [BookRecordingTestCase29][xtvEventNotification] Received notification type "
						+ type + " and eventPropertyType " + eventPropertyType);
		evtLoc = event.getEventLocator();
		int bookedStatus = BookingType.NONE;
		if (type == XTVEventNotificationType.BOOKED) {
			TestLog
					.debug("[BookRecordingTestCase29][xtvEventNotification]Received XTVEventNotificationType.BOOKED");
			try {
				bookedStatus = XTVManager.getInstance().isEventBooked(evtLoc);
			} catch (InvalidParameterException e) {
				TestLog
						.debug(" [BookRecordingTestCase29][xtvEventNotification] Exception Caught:InvalidParameterException ");
				setResult(FAIL);
			}
			if (bookedStatus == BookingType.SERIES_RECORD) {
				TestLog
						.debug(" [BookRecordingTestCase29][xtvEventNotification] Event is booked for series");
				notificationReceived = true;
				/* wait for some time for chaining events */
				timer.schedule(waitTimerTask29, 50000);

				/* Overall wait for 60 seconds */
				stall(60000);
			} else {
				TestLog
						.debug(" [BookRecordingTestCase29][xtvEventNotification] Event is not booked for series, booked type "
								+ bookedStatus);
				setResult(FAIL);
			}
		}

		else {
			TestLog
					.debug("[BookRecordingTestCase29][xtvEventNotification]Did not receive XTVEventNotificationType.BOOKED FAIL");
			setResult(FAIL);
		}

	}

	public void recordNotification(EventLocator eventLocator, int type,
			int reason) {

		TestLog
				.debug(" [BookRecordingTestCase29][recordNotification] Received notification type "
						+ type + " and reason " + reason);
	}

	public void unInit() {
		TestLog.debug(" Inside uninit BookRecordingTestCase29... ");
		
		try {			
			recordHelper.deleteAllRecords();
			recordHelper.deRegisterRecordListener(this, this);	
		} catch (InvalidParameterException e) {
			TestLog
					.debug(" [BookRecordingTestCase29][unInit()] Exception Caught:InvalidParameterException ");
		} catch (BookingException e) {
			TestLog
					.debug(" [BookRecordingTestCase29][unInit()] Exception Caught:BookingException ");
		}

		timer.cancel();
		waitTimerTask29.cancel();
		timer=null;
		waitTimerTask29=null;
	
	}

	/**
	 * The Class RecordTimerTask.
	 */
	private class WaitTimerTask29 extends TimerTask {

		/*
		 * (non-Javadoc)
		 * 
		 * @see java.util.TimerTask#run()
		 */
		private BookRecordingTestCase29 toCallObject = null;

		public WaitTimerTask29(BookRecordingTestCase29 cbObject) {
			toCallObject = cbObject;
		}

		public void run() {
			{
				toCallObject.waitTimeDone();
			}
		}
	}
}

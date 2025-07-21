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
 *  Task/Module Name   				: XTVRecord
 *  File Name               		: XTVRecordTestcase5 
 *  Author                  		: heerawanthik
 *
 *****************************************************************************/

package com.nds.droid.app.testcases.XTVRecord;

import java.util.NoSuchElementException;

import com.nds.droid.app.helper.ParameterExtractor;
import com.nds.droid.app.helper.RecordHelper;
import com.nds.droid.app.helper.ReminderOperartion;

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
import com.nds.epg.xtvsi.RecordListener;
import com.nds.epg.xtvsi.RecordNotificationType;
import com.nds.epg.xtvsi.XTVEventListener;
import com.nds.epg.xtvsi.rcm.ConflictException;

/* Testcase description: Book series record, 
 * Upgrade series to reminder*/

public class XTVRecordTestcase5 extends TestCase implements RecordListener,
		XTVEventListener {

	TestCaseParam tcp = null;
	ServiceList serList = null;
	private Service service = null;
	int indexOfService = 0;
	XTVEvent xtvEvent = null;
	RecordHelper recordHelper = null;
	Event event = null;
	EventLocator evtLoc = null;
	boolean isUpgraded = false;

	public boolean init(String id, TestCaseParam param) {

		this.tcp = param;
		TestLog.info(" Inside init XTVRecordTestcase5... ");

		try {
			recordHelper = new RecordHelper();
			recordHelper.registerRecordListener(this, this);
			recordHelper.deleteAllRecords();
			ReminderOperartion.deleteAllReminders();
			ServiceSelector serviceSelector = new ServiceSelector();
			serList = serviceSelector.getServiceList();
			indexOfService = serList.findService(ParameterExtractor
					.getIntParamValue(tcp, "Service1"));
			service = (Service) serList.elementAt(indexOfService); // Get a service
			TestLog.info(" [XTVRecordTestcase5][init()] Service name = "
					+ service.getServiceName());
          stall(80000);
		} catch (ServiceNotFoundException e) {
			TestLog.info(" [XTVRecordTestcase5][init()] Exception Caught:ServiceNotFoundException " + e.getMessage() + e.getMessageId());
		} catch (InvalidServiceException e) {
			TestLog.info(" [XTVRecordTestcase5][init()] Exception Caught:InvalidServiceException " + e.getMessage() + e.getMessageId());
		} catch (InvalidParameterException e) {
			TestLog.info(" [XTVRecordTestcase5][init()] Exception Caught:InvalidParameterException " + e.getMessage() + e.getMessageId());
		} catch (BookingException e) {
			TestLog.info(" [XTVRecordTestcase5][init()] Exception Caught:BookingException " + e.getMessage() + e.getMessageId());
		}
		return true;
	}

	public void execute() {
		String eventNameOfSeries = null;
		int eventListSize = 0;

		try {
			TestLog.info(" [XTVRecordTestcase5][execute()] called ");
			DVBEventFilter eventFilter = (DVBEventFilter) DVBEventFilter
					.getDVBEventFilter();
			eventFilter.setEventFilterStartTime(EPGTime.getUTCCurrentTime());
			/* Get 24 hours events to book series event */
			eventFilter.setEventFilterDuration(24 * 60 * 60);
			DVBEventList eventList = (DVBEventList) service
					.getServiceEventList(eventFilter);

			eventListSize = eventList.size();
			TestLog.info(" [XTVRecordTestcase5][execute()] Size of Event List is = "
					+ eventListSize);
			if (eventListSize >= 1) {
				/* book current event for series */
				event = (Event) eventList.elementAt(2);
				eventNameOfSeries = event.getEventName();
				TestLog.info(" [XTVRecordTestcase5][execute()] Event name of series = "
						+ eventNameOfSeries);

				/* Check if series event */
				if (event.isSeriesEvent()) {
					TestLog.info(" [XTVRecordTestcase5][execute()] Event is series, booking for series");
					/* Continue with booking event for series */
					recordHelper
							.addXTVBooking(event, BookingType.SERIES_RECORD);
					/* Max wait time for notification 5 seconds */
					stall(5000);
				} else {
					TestLog.info(" [XTVRecordTestcase5][execute()] Event is not series, hence cannot continue test");
					setResult(FAIL);
				}
			} else {
				TestLog.info(" [XTVRecordTestcase5][execute()] Eventlist size <1, FAIL");
				setResult(FAIL);
			}
		} catch (InvalidParameterException e) {
			TestLog.info(" [XTVRecordTestcase5][execute()] Exception Caught:InvalidParameterException " + e.getMessage() + e.getMessageId());
			setResult(FAIL);
		} catch (NoSuchElementException e) {
			TestLog.info(" [XTVRecordTestcase5][execute()] Exception Caught:NoSuchElementException " + e.getMessage());
			setResult(FAIL);
		} catch (InvalidEventFilterException e) {
			TestLog.info(" [XTVRecordTestcase5][execute()] Exception Caught:InvalidEventFilterException " + e.getMessage() + e.getMessageId());
			setResult(FAIL);
		} catch (BookingException e) {
			TestLog.info(" [XTVRecordTestcase5][execute()] Exception Caught: BookingException"
					 + e.getMessage() + e.getMessageId());
			setResult(FAIL);

		} catch (Exception e) {
			TestLog.info(" [XTVRecordTestcase5][execute()] Exception Caught:"
					+ e.getMessage());
			setResult(FAIL);
		}
	}

	public void xtvEventNotification(EventLocator eventLocator, int type,
			int eventPropertyType) {

		TestLog.info(" [XTVRecordTestcase5][XTVEventNotification] Received notification type "
				+ type);
		evtLoc = event.getEventLocator();
		int bookedStatus = BookingType.NONE;
		if (type == XTVEventNotificationType.BOOKED) {
			TestLog.info("[XTVRecordTestcase5][XTVEventNotification] Received XTVEventNotificationType.BOOKED");
			try {
				bookedStatus = XTVManager.getInstance().isEventBooked(evtLoc);
			} catch (InvalidParameterException e) {
				TestLog.info(" [XTVRecordTestcase5][XTVEventNotification()] Exception Caught:InvalidParameterException " + e.getMessage() + e.getMessageId());
				setResult(FAIL);
			}
			try {
				if (bookedStatus == BookingType.SERIES_RECORD) {
					TestLog.info(" [XTVRecordTestcase5][XTVEventNotification()] Event is booked for series");
					/* Change to reminder */
					ReminderOperartion.addXTVBooking(event, BookingType.REMIND);
					ReminderOperartion.commit();
					evtLoc = event.getEventLocator();
					bookedStatus = XTVManager.getInstance().isEventBooked(
							evtLoc);
					TestLog.info(" [XTVRecordTestcase5][XTVEventNotification()] bookedStatus = "
							+ bookedStatus);
					/* Max wait time for notification 5 seconds */
					stall(5000);

					/* Check if the event is upgraded to reminder */
					if (bookedStatus == BookingType.REMIND) {
						TestLog.info(" [XTVRecordTestcase5][XTVEventNotification()] Event is booked for remind, PASS");
						isUpgraded = true; // Set it to true as its changed to remind
					}
				} else {
					TestLog.info(" [XTVRecordTestcase5][XTVEventNotification()] Event is not booked for series, booked type "
							+ bookedStatus);
					setResult(FAIL);
				}
			} catch (InvalidParameterException e) {
				TestLog.info(" [XTVRecordTestcase5][XTVEventNotification()] Exception Caught:InvalidParameterException " + e.getMessage() + e.getMessageId());
				setResult(FAIL);
			} catch (ConflictException e) {
				TestLog.info(" [XTVRecordTestcase5][XTVEventNotification()] Exception Caught:ConflictException " + e.getMessage() + e.getMessageId());
				setResult(FAIL);
			} catch (BookingException e) {
				TestLog.info(" [XTVRecordTestcase5][XTVEventNotification()] Exception Caught: BookingException"
						 + e.getMessage() + e.getMessageId());
				setResult(FAIL);

			}
		}

		else {
			TestLog.info("[XTVRecordTestcase5][XTVEventNotification] Did not receive XTVEventNotificationType.BOOKED FAIL");
			setResult(FAIL);
		}
	}

	public void recordNotification(EventLocator eventLocator, int type,
			int reason) {
		TestLog.info(" [XTVRecordTestcase5][recordNotification] Received notification type "
				+ type);
	}

	public void unInit() {
		TestLog.info(" Inside uninit XTVRecordTestcase5... ");
		if (isUpgraded) {
			setResult(PASS);
		}
		try {
			recordHelper.deRegisterRecordListener(this, this);
			recordHelper.deleteAllRecords();

		} catch (InvalidParameterException e) {
			TestLog.info(" [XTVRecordTestcase5][unInit()] Exception Caught:InvalidParameterException " + e.getMessage() + e.getMessageId());
		} catch (BookingException e) {
			TestLog.info(" [XTVRecordTestcase5][unInit()] Exception Caught:BookingException " + e.getMessage() + e.getMessageId());
		}

	}
}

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
 *  File Name               		: XTVRecordTestcase3 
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
import com.nds.epg.appbase.EPGTime;
import com.nds.epg.appbase.InvalidParameterException;
import com.nds.epg.si.event.DVBEventFilter;
import com.nds.epg.si.event.DVBEventList;
import com.nds.epg.si.event.Event;
import com.nds.epg.si.event.EventLocator;
import com.nds.epg.si.event.InvalidEventFilterException;
import com.nds.epg.si.service.InvalidServiceException;
import com.nds.epg.si.service.Service;
import com.nds.epg.si.service.ServiceList;
import com.nds.epg.xtvsi.BookingException;
import com.nds.epg.xtvsi.BookingType;
import com.nds.epg.xtvsi.XTVEvent;
import com.nds.epg.xtvsi.XTVEventNotificationType;
import com.nds.epg.xtvsi.XTVManager;
import com.nds.epg.xtvsi.RecordListener;
import com.nds.epg.xtvsi.rcm.ConflictException;
import com.nds.epg.xtvsi.XTVEventListener;

/*TestCase Description - Reminders upgrade to SL
 * 
 * STEPS
 * Book an event for reminder
 * Delete it and change it to Series Link
 * 
 * */

public class XTVRecordTestcase3 extends TestCase implements RecordListener,
		XTVEventListener {

	TestCaseParam tcp = null;
	EventLocator evtLoc = null;
	ServiceList serList = null;
	Event event = null;
	private Service service = null;
	boolean isUpgraded = false;
	RecordHelper recordHelper = null;
	XTVEvent xtvEvent = null;
	XTVManager xtvMgr = XTVManager.getInstance();

	public boolean init(String id, TestCaseParam param) {

		tcp = param;

		TestLog.info(" Inside init XTVRecordTestcase3... ");

		try {
			recordHelper = new RecordHelper();
			recordHelper.registerRecordListener(this, this);
			recordHelper.deleteAllRecords();
			ReminderOperartion.deleteAllReminders();
			ServiceSelector serviceSelector = new ServiceSelector();
			serList = serviceSelector.getServiceList();
			service = (Service) serList.elementAt(ParameterExtractor
					.getIntParamValue(tcp, "Service1")); // Get a service
			TestLog.info(" [XTVRecordTestcase3][init()] Service name = "
					+ service.getServiceName());
			stall(30000);

		} catch (InvalidServiceException e) {
			TestLog.info(" [XTVRecordTestcase3][init()] Exception Caught:InvalidServiceException " + e.getMessage() + e.getMessageId());
		} catch (InvalidParameterException e) {
			TestLog.info(" [XTVRecordTestcase3][init()] Exception Caught:InvalidParameterException " + e.getMessage() + e.getMessageId());
		} catch (BookingException e) {
			TestLog.info(" [XTVRecordTestcase3][init()] Exception Caught:BookingException " + e.getMessage() + e.getMessageId());
		}

		return true;
	}

	public void execute() {

		int bookedStatus = BookingType.NONE;

		try {

			TestLog.info(" [XTVRecordTestcase3][execute()] called ");
			DVBEventFilter eventFilter = (DVBEventFilter) DVBEventFilter
					.getDVBEventFilter();
			eventFilter.setEventFilterStartTime(EPGTime.getUTCCurrentTime());
			eventFilter.setEventFilterDuration(24 * 60 * 60);
			DVBEventList eventList = (DVBEventList) service
					.getServiceEventList(eventFilter);
			TestLog.info(" [XTVRecordTestcase3][execute()] Size of Event List is = "
					+ eventList.size());
			event = (Event) eventList.elementAt(0);

			TestLog.info(" [XTVRecordTestcase3][execute()] Event name = "
					+ event.getEventName());
			ReminderOperartion.addXTVBooking(event, BookingType.REMIND); // Mark
																			// an
																			// event
																			// for
																			// reminder
			ReminderOperartion.commit();

			TestLog.info(" [XTVRecordTestcase3][execute()]Reminder booked");

			stall(20000);

			EventLocator evtLoc = event.getEventLocator();
			bookedStatus = xtvMgr.isEventBooked(evtLoc);
			TestLog.debug(" [XTVRecordTestcase3][execute()] bookedStatus = "
					+ bookedStatus);
			if (bookedStatus == BookingType.REMIND) // Check for reminder
			{
				try {
					/* Delete all reminders */
					ReminderOperartion.deleteAllReminders();

					/* Check if series event */
					if (event.isSeriesEvent()) {

						TestLog.info(" [XTVRecordTestcase3][execute()] Event is series, booking for series");
						/* Continue with booking event for series */
						recordHelper.addXTVBooking(event,
								BookingType.SERIES_RECORD);
						/* Max wait time for notification 5 seconds */
						stall(5000);
					}
				} catch (ConflictException e1) {
					TestLog.info(" [XTVRecordTestcase3][execute()] Exception Caught:ConflictException " + e1.getMessage() + e1.getMessageId());
				} catch (InvalidParameterException e1) {
					TestLog.info(" [XTVRecordTestcase3][execute()] Exception Caught:InvalidParameterException " + e1.getMessage() + e1.getMessageId());
				} catch (BookingException e1) {
					TestLog.info(" [XTVRecordTestcase3][execute()] Exception Caught:BookingException " + e1.getMessage() + e1.getMessageId());
				}
			}

		} catch (InvalidParameterException e) {
			TestLog.info(" [XTVRecordTestcase3][execute()] Exception Caught:InvalidParameterException " + e.getMessage() + e.getMessageId());
			setResult(FAIL);
		} catch (NoSuchElementException e) {
			TestLog.info(" [XTVRecordTestcase3][execute()] Exception Caught:NoSuchElementException " + e.getMessage());
			setResult(FAIL);
		} catch (InvalidEventFilterException e) {
			TestLog.info(" [XTVRecordTestcase3][execute()] Exception Caught:InvalidEventFilterException " + e.getMessage() + e.getMessageId());
			setResult(FAIL);
		} catch (BookingException e) {
			TestLog.info(" [XTVRecordTestcase3][execute()] Exception Caught: BookingException" + e.getMessage() + e.getMessageId());

		} catch (Exception e) {
			TestLog.info(" [XTVRecordTestcase3][execute()] Exception Caught:"
					+ e.getMessage());
			setResult(FAIL);
		}
	}

	public void xtvEventNotification(EventLocator eventLocator, int type,
			int eventPropertyType) {

		TestLog.info(" [XTVRecordTestcase3][XTVEventNotification] Received notification type "
				+ type);
		evtLoc = event.getEventLocator();
		int bookedStatus = BookingType.NONE;
		if (type == XTVEventNotificationType.BOOKED) {
			TestLog.info("[XTVRecordTestcase3][XTVEventNotification] Received XTVEventNotificationType.BOOKED");
			try {
				bookedStatus = XTVManager.getInstance().isEventBooked(evtLoc);
			} catch (InvalidParameterException e) {
				TestLog.info(" [XTVRecordTestcase3][XTVEventNotification()] Exception Caught:InvalidParameterException " + e.getMessage() + e.getMessageId());
				setResult(FAIL);
			}

			if (bookedStatus == BookingType.SERIES_RECORD) {
				TestLog.info(" [XTVRecordTestcase3][XTVEventNotification()] Event is booked for series");
				isUpgraded = true; // Set it to true as its changed to Series

			} else {
				TestLog.info(" [XTVRecordTestcase3][XTVEventNotification()] Event is not booked for series, booked type "
						+ bookedStatus);
				setResult(FAIL);
			}
		}

	}

	public void recordNotification(EventLocator eventLocator, int type,
			int reason) {
		TestLog.info(" [XTVRecordTestcase3][recordNotification] Received notification type "
				+ type);
	}

	public void unInit() {

		TestLog.info(" Inside uninit XTVRecordTestcase3... ");
		if (isUpgraded) {
			TestLog.info(" [XTVRecordTestcase3][unInit()] Testcase passed");
			setResult(PASS);
		}
		try {
			recordHelper.deRegisterRecordListener(this, this);
			recordHelper.deleteAllRecords();
			ReminderOperartion.deleteAllReminders();
		} catch (InvalidParameterException e) {
			TestLog.info(" [XTVRecordTestcase3][unInit()] Exception Caught:InvalidParameterException " + e.getMessage() + e.getMessageId());
		} catch (BookingException e) {
			TestLog.info(" [XTVRecordTestcase3][unInit()] Exception Caught:BookingException " + e.getMessage() + e.getMessageId());
		}
		return;
	}
}

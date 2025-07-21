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
 *  Task/Module Name    :  Booking
 *  File Name           :  ReminderTestCase8.java
 *  Author              :  anoops
 *
 *****************************************************************************
 */

package com.nds.droid.app.testcases.booking_DVRLite;

import com.nds.droid.app.helper.ReminderOperartion;
import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;
import com.nds.epg.appbase.InvalidParameterException;
import com.nds.epg.si.event.Event;
import com.nds.epg.si.event.EventList;
import com.nds.epg.si.event.InvalidEventFilterException;
import com.nds.epg.si.service.InvalidServiceException;
import com.nds.epg.si.service.ServiceList;
import com.nds.epg.xtvsi.BookingException;
import com.nds.epg.xtvsi.BookingType;
import com.nds.epg.xtvsi.XTVEvent;
import com.nds.epg.xtvsi.XTVEventFilter;
import com.nds.epg.xtvsi.XTVEventList;
import com.nds.epg.xtvsi.XTVFilterType;
import com.nds.epg.xtvsi.XTVManager;
import com.nds.epg.xtvsi.XTVSortType;
import com.nds.epg.xtvsi.rcm.ConflictException;

/*TestCase Description - Reminder Deletion scenario*/

public class ReminderTestCase8 extends TestCase {

	XTVManager xtvMgr = XTVManager.getInstance();

	TestCaseParam tcp = null;

	ServiceList serList = null;

	public boolean init(String id, TestCaseParam param) {
		tcp = param;
		TestLog.debug(" Inside init ReminderTestCase8... ");
		boolean status = false;
		status = !ReminderOperartion.isServiceListEmpty();
		if (status) {
			try {
				ReminderOperartion.deleteAllReminders();
			} catch (InvalidParameterException e) {
				TestLog
						.debug(" [ReminderTestCase8][init()] Exception Caught:InvalidParameterException ");
			} catch (BookingException e) {
				TestLog
						.debug(" [ReminderTestCase8][init()] Exception Caught:BookingException ");
			}
		}
		return status;
	}

	public void execute() {

		int sizeOfReminderListBeforeDeletion = 0;
		int sizeOfReminderListAfterDeletion = 0;

		try {
			TestLog.debug(" [ReminderTestCase8][execute()] called ");
			Event event1 = ReminderOperartion.getFutureEventForBooking();
			TestLog.debug(" [ReminderTestCase8][execute()] Event name = "
					+ event1.getEventName());
			EventList currentEventList = ReminderOperartion
					.getSelectedEventList();
			if (currentEventList.size() > (ReminderOperartion
					.getFutureEventIndex() + 1)) {
				Event event2 = (Event) currentEventList
						.elementAt(ReminderOperartion.getFutureEventIndex() + 1);

				TestLog.debug(" [ReminderTestCase8][execute()] Event name = "
						+ event2.getEventName());

				ReminderOperartion.addXTVBooking(event1, BookingType.REMIND);
				ReminderOperartion.commit();
				ReminderOperartion.addXTVBooking(event2, BookingType.REMIND);
				ReminderOperartion.commit();

				XTVEventFilter xEventFilter = (XTVEventFilter) XTVEventFilter
						.getXTVEventFilter();
				xEventFilter.setXTVFilterType(XTVFilterType.REMIND);
				XTVEventList xEventList1 = (XTVEventList) xtvMgr
						.getXTVEventList(xEventFilter,
								XTVSortType.EVENT_START_TIME);
				XTVEvent xtvEvent1 = (XTVEvent) xEventList1.elementAt(1);
				sizeOfReminderListBeforeDeletion = xEventList1.size();
				TestLog
						.debug(" [ReminderTestCase8][execute()] sizeOfReminderListBeforeDeletion"
								+ sizeOfReminderListBeforeDeletion);
				ReminderOperartion.deleteReminder(xtvEvent1);
				XTVEventList xEventList2 = (XTVEventList) xtvMgr
						.getXTVEventList(xEventFilter,
								XTVSortType.EVENT_START_TIME);
				sizeOfReminderListAfterDeletion = xEventList2.size();
				TestLog
						.debug(" [ReminderTestCase8][execute()] sizeOfReminderListAfterDeletion"
								+ sizeOfReminderListAfterDeletion);

				if (sizeOfReminderListBeforeDeletion <= sizeOfReminderListAfterDeletion) {
					TestLog
							.debug(" [ReminderTestCase8][execute()] Testcase failed");
					setResult(FAIL);
				} else {
					TestLog
							.debug("[ReminderTestCase8][execute()] Testcase passed");
					setResult(PASS);
				}
			} else {
				TestLog.debug("not enough events");
				setResult(FAIL);
			}

		} catch (InvalidParameterException e) {
			TestLog
					.debug(" [ReminderTestCase8][execute()] Exception Caught:InvalidParameterException ");
			setResult(FAIL);
		} catch (InvalidEventFilterException e) {
			TestLog
					.debug(" [ReminderTestCase8][execute()] Exception Caught:InvalidEventFilterException ");
			setResult(FAIL);
		} catch (BookingException e) {
			TestLog.debug("Err: BookingException" + e.getMessage()
					+ e.getMessageId());
			setResult(FAIL);
		} catch (InvalidServiceException e) {
			TestLog.debug("Err: InvalidServiceException" + e.getMessage()
					+ e.getMessageId());
			setResult(FAIL);
		} catch (ConflictException e) {
			TestLog.debug("Err: ConflictException" + e.getMessage()
					+ e.getMessageId());
			setResult(FAIL);
		}
	}

	public void unInit() {

		TestLog.debug(" Inside uninit ReminderTestCase8... ");

		try {
			ReminderOperartion.deleteAllReminders();
		} catch (InvalidParameterException e) {
			TestLog
					.debug(" [ReminderTestCase8][unInit()] Exception Caught:InvalidParameterException ");
		} catch (BookingException e) {
			TestLog
					.debug(" [ReminderTestCase8][unInit()] Exception Caught:BookingException ");
		}
	}
}
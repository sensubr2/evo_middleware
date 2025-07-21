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
 *  File Name               		: XTVRecordTestcase4 
 *  Author                  		: heerawanthik
 *
 *****************************************************************************/

package com.nds.droid.app.testcases.XTVRecord;

import java.util.NoSuchElementException;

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
import com.nds.epg.xtvsi.XTVEventList;
import com.nds.epg.xtvsi.XTVEventNotificationType;
import com.nds.epg.xtvsi.XTVEvent;
import com.nds.epg.xtvsi.XTVFilterType;
import com.nds.epg.xtvsi.XTVManager;
import com.nds.epg.xtvsi.RecordListener;
import com.nds.epg.xtvsi.RecordNotificationType;
import com.nds.epg.xtvsi.XTVEventListener;

/*TestCase Description - Book a current event of tuned service for booking type RECORD, 
 * 
 * Delete while recording, check if the recording is deleted and has stopped*/

public class XTVRecordTestcase4 extends TestCase implements RecordListener,
		XTVEventListener {

	TestCaseParam tcp = null;
	ServiceList serList = null;
	private Service service = null;
	int indexOfService = 0;
	boolean notificationRecieved = false;
	XTVEvent xtvEvent = null;
	RecordHelper recordHelper = null;
	boolean isSizeZero = false;

	public boolean init(String id, TestCaseParam param) {

		this.tcp = param;
		TestLog.info(" Inside init XTVRecordTestcase4... ");

		try {
			recordHelper = new RecordHelper();
			recordHelper.registerRecordListener(this, this);
			recordHelper.deleteAllRecords();
			ServiceSelector serviceSelector = new ServiceSelector();
			serList = serviceSelector.getServiceList();
			indexOfService = serList.findService(ParameterExtractor
					.getIntParamValue(tcp, "Service1"));
			service = (Service) serList.elementAt(indexOfService);
			serviceSelector.tuneToChannel(ParameterExtractor // Tune to a channel
					.getIntParamValue(tcp, "Service1"));
			TestLog.info(" [XTVRecordTestcase4][init()] Service name = "
					+ service.getServiceName());

		} catch (InvalidLocatorException e) {
			TestLog.info("[XTVRecordTestcase4][init()]InvalidLocatorException" + e.getMessage() + e.getMessageId());
			e.printStackTrace();
		} catch (StreamException e) {
			TestLog.info("[XTVRecordTestcase4][init()]StreamException" + e.getMessage() + e.getMessageId());
			e.printStackTrace();
		} catch (IllegalArgumentException e) {
			TestLog.info("[XTVRecordTestcase4][init()]IllegalArgumentException" + e.getMessage());
		} catch (ServiceNotFoundException e) {
			TestLog.info(" [XTVRecordTestcase4][init()] Exception Caught:ServiceNotFoundException " + e.getMessage() + e.getMessageId());
		} catch (InvalidServiceException e) {
			TestLog.info(" [XTVRecordTestcase4][init()] Exception Caught:InvalidServiceException " + e.getMessage() + e.getMessageId());
		} catch (InvalidParameterException e) {
			TestLog.info(" [XTVRecordTestcase4][init()] Exception Caught:InvalidParameterException " + e.getMessage() + e.getMessageId());
		} catch (BookingException e) {
			TestLog.info(" [XTVRecordTestcase4][init()] Exception Caught:BookingException " + e.getMessage() + e.getMessageId());
		}
		return true;
	}

	public void execute() {

		try {
			// Start a recording
			TestLog.info(" [XTVRecordTestcase4][execute()] called ");
			DVBEventFilter eventFilter = (DVBEventFilter) DVBEventFilter
					.getDVBEventFilter();
			eventFilter.setEventFilterStartTime(EPGTime.getUTCCurrentTime());
			eventFilter.setEventFilterMaxEvent(5);
			DVBEventList eventList = (DVBEventList) service
					.getServiceEventList(eventFilter);
			TestLog.info(" [XTVRecordTestcase4][execute()] Size of Event List is = "
					+ eventList.size());

			Event event = (Event) eventList.elementAt(0);

			TestLog.info(" [XTVRecordTestcase4][execute()] Event name = "
					+ event.getEventName());
			notificationRecieved = false;
			// Record started notification is notified
			recordHelper.addXTVBooking(event, BookingType.SCHEDULER_RECORD);
			xtvEvent = (XTVEvent) XTVManager.getInstance().getXTVEvent(
					recordHelper.currLoc);

			if (null != xtvEvent) {
				TestLog.info(" [XTVRecordTestcase4][execute()] XTV Event for booked program");
			}

			/* Max wait time for notification 5 seconds */
			stall(5000);

		} catch (InvalidParameterException e) {
			TestLog.info(" [XTVRecordTestcase4][execute()] Exception Caught:InvalidParameterException " + e.getMessage() + e.getMessageId());
			setResult(FAIL);
		} catch (NoSuchElementException e) {
			TestLog.info(" [XTVRecordTestcase4][execute()] Exception Caught:NoSuchElementException " + e.getMessage());
			setResult(FAIL);
		} catch (InvalidEventFilterException e) {
			TestLog.info(" [XTVRecordTestcase4][execute()] Exception Caught:InvalidEventFilterException " + e.getMessage() + e.getMessageId());
			setResult(FAIL);
		} catch (BookingException e) {
			TestLog.info(" [XTVRecordTestcase4][execute()] Exception Caught: BookingException" + e.getMessage() + e.getMessageId());
			setResult(FAIL);

		} catch (Exception e) {
			TestLog.info(" [XTVRecordTestcase4][execute()] Exception Caught:"
					+ e.getMessage());
			setResult(FAIL);
		}
	}

	public void xtvEventNotification(EventLocator eventLocator, int type,
			int eventPropertyType) {
		XTVEventList xtvEventList1 = null;

		if (XTVEventNotificationType.CANCELED == type) {
			try {
				/* check if the event is still recording */
				xtvEventList1 = recordHelper
						.getXTVEventListForType(XTVFilterType.RECORDING);
				TestLog.info("Size of list is " + xtvEventList1.size());
			} catch (BookingException e) {
				TestLog.info(" [XTVRecordTestcase4][XTVEventNotification()] Exception Caught: BookingException" + e.getMessage() + e.getMessageId());
				setResult(FAIL);

			} catch (InvalidParameterException e) {
				TestLog.info(" [XTVRecordTestcase4][XTVEventNotification()] Exception Caught:InvalidParameterException " + e.getMessage() + e.getMessageId());
				setResult(FAIL);
			}

			if (xtvEventList1.size() == 0) {
				isSizeZero = true; // Set it to true, Test case passes
			}
		}
		TestLog.info(" [XTVRecordTestcase4][XTVEventNotification()] Received notification type "
				+ type);

	}

	public void recordNotification(EventLocator eventLocator, int type,
			int reason) {

		/*
		 * This notification happens when an watching (tuned service) event is
		 * booked for recording
		 */
		TestLog.info(" [XTVRecordTestcase4][recordNotification()] Received notification type "
				+ type);

		if (type == RecordNotificationType.RECORD_STARTED) {

			try {
				//deleteAllRecords is used instead of using locator since initially 
				//all the records are deleted thus this would be the only recording event in the list
				recordHelper.deleteAllRecords(); // Delete all records, notifies a
													// xtvEventNotification "canceled"
				stall(60000);

			} catch (BookingException e) {
				TestLog.info(" [XTVRecordTestcase4][recordNotification()] Exception Caught: BookingException" + e.getMessage() + e.getMessageId());
				setResult(FAIL);

			} catch (InvalidParameterException e) {
				TestLog.info(" [XTVRecordTestcase4][recordNotification()] Exception Caught:InvalidParameterException " + e.getMessage() + e.getMessageId());
				setResult(FAIL);
			}
		} else {
			setResult(FAIL);
		}
		notificationRecieved = true;
	}

	public void unInit() {
		TestLog.info(" Inside uninit XTVRecordTestcase4... ");

		try {
			if (!notificationRecieved) {
				TestLog.info(" [XTVRecordTestcase4][unInit()] No notification Recieved ");
				setResult(FAIL);
			}
			if (isSizeZero) {
				setResult(PASS);
			}
			recordHelper.deRegisterRecordListener(this, this);
			recordHelper.deleteAllRecords();
		} catch (InvalidParameterException e) {
			TestLog.info(" [XTVRecordTestcase4][unInit()] Exception Caught:InvalidParameterException " + e.getMessage() + e.getMessageId());
		} catch (BookingException e) {
			TestLog.info(" [XTVRecordTestcase4][unInit()] Exception Caught:BookingException " + e.getMessage() + e.getMessageId());
		}
	}
}

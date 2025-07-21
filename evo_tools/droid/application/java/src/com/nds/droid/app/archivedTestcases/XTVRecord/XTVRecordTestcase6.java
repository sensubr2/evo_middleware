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
 *  File Name               		: XTVRecordTestcase6 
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
import com.nds.epg.xtvsi.CancelOption;
import com.nds.epg.xtvsi.RecordStatus;
import com.nds.epg.xtvsi.XTVCollectionInfo;
import com.nds.epg.xtvsi.XTVEventList;
import com.nds.epg.xtvsi.XTVEventNotificationType;
import com.nds.epg.xtvsi.XTVEvent;
import com.nds.epg.xtvsi.XTVFilterType;
import com.nds.epg.xtvsi.XTVManager;
import com.nds.epg.xtvsi.RecordListener;
import com.nds.epg.xtvsi.RecordNotificationType;
import com.nds.epg.xtvsi.XTVEventListener;
import com.nds.epg.xtvsi.rcm.ConflictException;

/* Testcase description: Book series record
 *  Upgrade series to record*/

public class XTVRecordTestcase6 extends TestCase implements RecordListener,
		XTVEventListener {

	TestCaseParam tcp = null;
	ServiceList serList = null;
	private Service service = null;
	int indexOfService = 0;
	XTVEvent xtvEvent = null;
	RecordHelper recordHelper = null;
	Event event = null;
	EventLocator evtLoc = null;
	boolean token = false;
	boolean isUpgraded = false;

	public boolean init(String id, TestCaseParam param) {

		this.tcp = param;
		TestLog.info(" Inside init XTVRecordTestcase6... ");

		try {
			recordHelper = new RecordHelper();
			recordHelper.registerRecordListener(this, this);
			recordHelper.deleteAllRecords();
			ServiceSelector serviceSelector = new ServiceSelector();
			serList = serviceSelector.getServiceList();
			indexOfService = serList.findService(ParameterExtractor // Get
																	// service
					.getIntParamValue(tcp, "Service1"));
			service = (Service) serList.elementAt(indexOfService);
			TestLog.info(" [XTVRecordTestcase6][init()] Service name = "
					+ service.getServiceName());

		} catch (ServiceNotFoundException e) {
			TestLog.info(" [XTVRecordTestcase6][init()] Exception Caught:ServiceNotFoundException " + e.getMessage() + e.getMessageId());
		} catch (InvalidServiceException e) {
			TestLog.info(" [XTVRecordTestcase6][init()] Exception Caught:InvalidServiceException " + e.getMessage() + e.getMessageId());
		} catch (InvalidParameterException e) {
			TestLog.info(" [XTVRecordTestcase6][init()] Exception Caught:InvalidParameterException " + e.getMessage() + e.getMessageId());
		} catch (BookingException e) {
			TestLog.info(" [XTVRecordTestcase6][init()] Exception Caught:BookingException " + e.getMessage() + e.getMessageId());
		}
		return true;
	}

	public void execute() {
		String eventNameOfSeries = null;
		int eventListSize = 0;

		try {
			TestLog.info(" [XTVRecordTestcase6][execute()] called ");
			DVBEventFilter eventFilter = (DVBEventFilter) DVBEventFilter
					.getDVBEventFilter();
			eventFilter.setEventFilterStartTime(EPGTime.getUTCCurrentTime());
			/* Get 24 hours events to book series event */
			eventFilter.setEventFilterDuration(24 * 60 * 60);
			DVBEventList eventList = (DVBEventList) service
					.getServiceEventList(eventFilter);

			eventListSize = eventList.size();
			TestLog.info(" [XTVRecordTestcase6][execute()] Size of Event List is = "
					+ eventListSize);
			if (eventListSize >= 1) {
				/* book current event for series */
				event = (Event) eventList.elementAt(1);
				eventNameOfSeries = event.getEventName();
				TestLog.info(" [XTVRecordTestcase6][execute()] Event name of series = "
						+ eventNameOfSeries);

				/* Check if series event */
				if (event.isSeriesEvent()) {
					TestLog.info(" [XTVRecordTestcase6][execute()] Event is series, booking for series");
					/* Continue with booking event for series */
					recordHelper
							.addXTVBooking(event, BookingType.SERIES_RECORD);
					xtvEvent = (XTVEvent) XTVManager.getInstance().getXTVEvent(
							recordHelper.currLoc);
					/* Max wait time for notification 5 seconds */
					stall(5000);
				} else {
					TestLog.info(" [XTVRecordTestcase6][execute()] Event is not series, hence cannot continue test");
					setResult(FAIL);
				}
			} else {
				TestLog.info(" [XTVRecordTestcase6][execute()] Eventlist size <1, FAIL");
				setResult(FAIL);
			}
		} catch (InvalidParameterException e) {
			TestLog.info(" [XTVRecordTestcase6][execute()] Exception Caught:InvalidParameterException " + e.getMessage() + e.getMessageId());
			setResult(FAIL);
		} catch (NoSuchElementException e) {
			TestLog.info(" [XTVRecordTestcase6][execute()] Exception Caught:NoSuchElementException " + e.getMessage());
			setResult(FAIL);
		} catch (InvalidEventFilterException e) {
			TestLog.info(" [XTVRecordTestcase6][execute()] Exception Caught:InvalidEventFilterException " + e.getMessage() + e.getMessageId());
			setResult(FAIL);
		} catch (BookingException e) {
			TestLog.info(" [XTVRecordTestcase6][execute()] Exception Caught: BookingException"
					 + e.getMessage() + e.getMessageId());
			setResult(FAIL);

		} catch (Exception e) {
			TestLog.info(" [XTVRecordTestcase6][execute()] Exception Caught:"
					+ e.getMessage());
			setResult(FAIL);
		}
	}

	public void xtvEventNotification(EventLocator eventLocator, int type,
			int eventPropertyType) {
		XTVEventList xtvEventList = null;
		XTVCollectionInfo xtvCollectionInfo = null;
		TestLog.info(" [XTVRecordTestcase6][XTVEventNotification] Received notification type "
				+ type);
		evtLoc = event.getEventLocator();
		int bookedStatus = BookingType.NONE;

		if (type == XTVEventNotificationType.BOOKED) {
			if (token == false) {
				TestLog.info("[XTVRecordTestcase6][XTVEventNotification] Received XTVEventNotificationType.BOOKED");
				try {
					bookedStatus = XTVManager.getInstance().isEventBooked(
							evtLoc);
				} catch (InvalidParameterException e) {
					TestLog.info(" [XTVRecordTestcase6][XTVEventNotification()] Exception Caught:InvalidParameterException " + e.getMessage() + e.getMessageId());
					setResult(FAIL);
				}
				try {
					if (bookedStatus == BookingType.SERIES_RECORD) {
						xtvEventList = recordHelper
								.getXTVEventListForType(XTVFilterType.SERIES_LINK_ALL);
						xtvEvent = (XTVEvent) xtvEventList.elementAt(0);
						xtvCollectionInfo = XTVManager.getInstance()
								.getXTVCollectionInfo(
										xtvEvent.getEventLocator());
						xtvCollectionInfo
								.delete(CancelOption.DELETE_ALL_EPISODES);

						TestLog.info(" [XTVRecordTestcase6][XTVEventNotification()] Event is booked for series");
						/*
						 * Cancel the series so that a single event can be
						 * booked for record
						 */
						TestLog.info(" [XTVRecordTestcase6][XTVEventNotification()] Cancelling");
						XTVManager.getInstance().cancelXTVEvent(
								xtvEvent.getEventLocator(),
								CancelOption.USER_RECORD_SUSPEND);
						stall(60000); /* wait for notificaiton */
					}

				} catch (InvalidParameterException e) {
					TestLog.info(" [XTVRecordTestcase6][XTVEventNotification()] Exception Caught:InvalidParameterException " + e.getMessage() + e.getMessageId());
					setResult(FAIL);
				} catch (BookingException e) {
					TestLog.info(" [XTVRecordTestcase6][XTVEventNotification()] Exception Caught: BookingException"
							 + e.getMessage() + e.getMessageId());
					setResult(FAIL);

				}
			}
		} else {
			TestLog.info("[XTVRecordTestcase6][XTVEventNotification] Did not receive XTVEventNotificationType.BOOKED FAIL");
			setResult(FAIL);
		}
		if (type == XTVEventNotificationType.CANCELED) {
			TestLog.info("[XTVRecordTestcase6][XTVEventNotification] Received XTVEventNotificationType.CANCELED");
			try {
				/* upgrade to record */

				recordHelper.addXTVBooking(event, BookingType.SCHEDULER_RECORD);
				token = true;
				EventLocator evtLoc = event.getEventLocator();
				bookedStatus = XTVManager.getInstance().isEventBooked(evtLoc);
				TestLog.info(" [XTVRecordTestcase6][XTVEventNotification()] bookedStatus = "
						+ bookedStatus);

				/* Max wait time for notification 5 seconds */

				stall(5000);
			} catch (ConflictException e) {
				TestLog.info(" [XTVRecordTestcase6][XTVEventNotification()] Exception Caught:ConflictException " + e.getMessage() + e.getMessageId());
				setResult(FAIL);
			} catch (BookingException e) {
				TestLog.info(" [XTVRecordTestcase6][XTVEventNotification()] Exception Caught: BookingException"
						 + e.getMessage() + e.getMessageId());
				setResult(FAIL);

			} catch (InvalidParameterException e) {
				TestLog.info(" [XTVRecordTestcase6][XTVEventNotification()] Exception Caught:InvalidParameterException " + e.getMessage() + e.getMessageId());
				setResult(FAIL);
			}
		}
		if (type == XTVEventNotificationType.BOOKED) {
			if (token == true) {
				try {
					bookedStatus = XTVManager.getInstance().isEventBooked(
							evtLoc);
					if (bookedStatus == BookingType.SCHEDULER_RECORD) {
						TestLog.info(" [XTVRecordTestcase6][XTVEventNotification()] Event is booked for record, PASS");
						isUpgraded = true; // Set it to true once its changed to
											// record
					}
				} catch (InvalidParameterException e) {
					TestLog.info(" [XTVRecordTestcase6][XTVEventNotification()] Exception Caught:InvalidParameterException " + e.getMessage() + e.getMessageId());
					setResult(FAIL);
				}
			}
		}

	}

	public void recordNotification(EventLocator eventLocator, int type,
			int reason) {

		TestLog.info(" [XTVRecordTestcase6][recordNotification] Received notification type "
				+ type);

	}

	public void unInit() {
		TestLog.info(" Inside uninit XTVRecordTestcase6... ");
		if (isUpgraded) {
			setResult(PASS);
		}
		try {
			recordHelper.deRegisterRecordListener(this, this);
			recordHelper.deleteAllRecords();

		} catch (InvalidParameterException e) {
			TestLog.info(" [XTVRecordTestcase6][unInit()] Exception Caught:InvalidParameterException " + e.getMessage() + e.getMessageId());
		} catch (BookingException e) {
			TestLog.info(" [XTVRecordTestcase6][unInit()] Exception Caught:BookingException " + e.getMessage() + e.getMessageId());
		}

	}
}

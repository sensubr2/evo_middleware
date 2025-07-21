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
 *  File Name               		: XTVRecordTestcase7 
 *  Author                  		: heerawanthik
 *
 *****************************************************************************/

package com.nds.droid.app.testcases.XTVRecord;

import java.util.NoSuchElementException;

import com.nds.droid.app.helper.EventListHelper;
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
import com.nds.epg.xtvsi.RecordListener;
import com.nds.epg.xtvsi.RecordNotificationType;
import com.nds.epg.xtvsi.XTVEventListener;
import com.nds.epg.xtvsi.CancelOption;

import com.nds.epg.xtvsi.XTVEventList;
import com.nds.epg.xtvsi.XTVFilterType;

/*TestCase Description - Record a current event for sometime after sometime stop the recording and delete it
 */

public class XTVRecordTestcase7 extends TestCase implements RecordListener,
		XTVEventListener {

	TestCaseParam tcp = null;
	ServiceList serList = null;
	private Service service = null;
	int indexOfService = 0;
	boolean notificationRecieved = false;
	boolean recordingStarted = false;
	boolean recordingStopped = false;
	int sizeOfXTVListBeforeDeletion = 0;
	int sizeOfXTVListAfterDeletion = 0;
	XTVEvent xtvEvent = null;
	RecordHelper recordHelper = null;
	Event event = null;
	boolean isDeleted = false;

	public boolean init(String id, TestCaseParam param) {

		this.tcp = param;
		TestLog.info(" Inside init XTVRecordTestcase7... ");

		try {
			recordHelper = new RecordHelper();
			recordHelper.registerRecordListener(this, this);
			recordHelper.deleteAllRecords();
			ServiceSelector serviceSelector = new ServiceSelector();
			serList = serviceSelector.getServiceList();
			indexOfService = serList.findService(ParameterExtractor
					.getIntParamValue(tcp, "Service1"));
			service = (Service) serList.elementAt(indexOfService);
			serviceSelector.tuneToChannel(ParameterExtractor.getIntParamValue(
					tcp, "Service1"));
			TestLog.info(" [XTVRecordTestcase7][init()] Service name = "
					+ service.getServiceName());
			waitRecord();
			waitRecord();
			TestLog.info(" [XTVRecordTestcase7][execute()] called ");
			/* set the event filter */
			DVBEventFilter eventFilter = (DVBEventFilter) DVBEventFilter
					.getDVBEventFilter();
			/* set event filter to get max 5 events from current time */
			eventFilter.setEventFilterStartTime(EPGTime.getUTCCurrentTime());
			//eventFilter.setEventFilterMaxEvent(6 * 60 * 60);
			
			/* get the event list of the selected service */
			DVBEventList eventList = (DVBEventList) service
					.getServiceEventList(eventFilter);
			TestLog.info(" [XTVRecordTestcase7][execute()] Size of Event List is = "
							+ eventList.size());
			
			/* get the current event from the event list */
			event = (Event) recordHelper.getCurrentEvent(eventList); 
			TestLog.debug(" [BookRecordingTestCase1][init()] Event name = "
						+ event.getEventName());
				
			
				
			/* book the event for recording */
			recordHelper.addXTVBooking(event, BookingType.SCHEDULER_RECORD);			
			xtvEvent = (XTVEvent) XTVManager.getInstance().getXTVEvent(recordHelper.currLoc);				
	
			if (null != xtvEvent){
				TestLog.debug(" [BookRecordingTestCase1][init()] XTV Event for booked program"
						+xtvEvent);	
			}
			
			/* Max wait time for notification 20 seconds */
			stall(20000);	
		} catch (InvalidLocatorException e) {
			TestLog.info("[XTVRecordTestcase7][init()]InvalidLocatorException" + e.getMessage() + e.getMessageId());
			e.printStackTrace();
		} catch (StreamException e) {
			TestLog.info("[XTVRecordTestcase7][init()]StreamException" + e.getMessage() + e.getMessageId());
			e.printStackTrace();
		} catch (IllegalArgumentException e) {
			TestLog.info("[XTVRecordTestcase7][init()]IllegalArgumentException" + e.getMessage());
		} catch (ServiceNotFoundException e) {
			TestLog.info(" [XTVRecordTestcase7][init()] Exception Caught:ServiceNotFoundException " + e.getMessage() + e.getMessageId());
		} catch (InvalidServiceException e) {
			TestLog.info(" [XTVRecordTestcase7][init()] Exception Caught:InvalidServiceException " + e.getMessage() + e.getMessageId());
		} catch (InvalidParameterException e) {
			TestLog.info(" [XTVRecordTestcase7][init()] Exception Caught:InvalidParameterException " + e.getMessage() + e.getMessageId());
		} catch (BookingException e) {
			TestLog.info(" [XTVRecordTestcase7][init()] Exception Caught:BookingException " + e.getMessage() + e.getMessageId());
		} catch (InvalidEventFilterException e) {
			TestLog.info(" [XTVRecordTestcase7][init()] Exception Caught:InvalidEventFilterException " + e.getMessage() + e.getMessageId());
			setResult(FAIL);
		} catch (Exception e) {
			TestLog.info(" [XTVRecordTestcase7][init()] Exception Caught:"
					+ e.getMessage());
			setResult(FAIL);
		}
		return true;
	}

    public void waitRecord()
    {
    	stall(80000);
    }
	public void execute() {
		TestLog.info(" [XTVRecordTestcase7][execute()] called ");

		TestLog.info(" [XTVRecordTestcase7][execute()] Stopping the recording");
		if (recordingStarted == true) {
			try {
				XTVManager.getInstance().cancelXTVEvent(
						xtvEvent.getEventLocator(),
						CancelOption.USER_RECORD_SUSPEND);
				stall(60000); /* wait for notificaiton */
			} catch (InvalidParameterException e) {
				TestLog.info(" [XTVRecordTestcase7][execute()] Exception Caught:InvalidParameterException " + e.getMessage() + e.getMessageId());
				setResult(FAIL);
			} catch (BookingException e) {
				TestLog.info(" [XTVRecordTestcase7][execute()] Exception Caught: BookingException" + e.getMessage() + e.getMessageId());
				setResult(FAIL);
			}
		} else {
			TestLog.info(" [XTVRecordTestcase7][execute()] Trying to stop recording without starting it, FAIL ");
			setResult(FAIL);
		}

	}

	public void xtvEventNotification(EventLocator eventLocator, int type,
			int eventPropertyType) {

		TestLog.info(" [XTVRecordTestcase7][XTVEventNotification] Received notification type "
				+ type);

		/* Avoiding any suprious notifications */
		if (notificationRecieved) {
			return;
		}
		try {
			if (recordingStopped) { /*
									 * Recording is stopped and waiting for
									 * Cancel Notification
									 */
				TestLog.info(" [XTVRecordTestcase7][XTVEventNotification] record cancel notification expecting ");
				/* Expecting a Record Cancel Notification */
				if (type == XTVEventNotificationType.CANCELED) {
					TestLog.info(" [XTVRecordTestcase7][XTVEventNotification] Recording Deleted ");
					/* check if xtvEventList size is reduced by one */
					XTVEventList xtvEventList = recordHelper
							.getXTVEventListForType(XTVFilterType.RECORD);
					sizeOfXTVListAfterDeletion = xtvEventList.size();
					if (sizeOfXTVListAfterDeletion == (sizeOfXTVListBeforeDeletion - 1)) {
						isDeleted = true;
					} else {
						TestLog.info(" [XTVRecordTestcase7][XTVEventNotification] Record cancel notification arrived,"
								+ "but list size not reduced. Before del size "
								+ sizeOfXTVListBeforeDeletion
								+ " after del size "
								+ sizeOfXTVListAfterDeletion);
						setResult(FAIL);
					}
				} else {
					TestLog.info(" [XTVRecordTestcase7][XTVEventNotification] Record cancel notification not got");
					setResult(FAIL);
				}
				notificationRecieved = true;
			} else {
				TestLog.info(" [XTVRecordTestcase7][XTVEventNotification] Recording still not completed ");
			}
		} catch (InvalidParameterException e) {
			TestLog.info(" [XTVRecordTestcase7][XTVEventNotification] Exception Caught:InvalidParameterException " + e.getMessage() + e.getMessageId());
		} catch (BookingException e) {
			TestLog.info(" [XTVRecordTestcase7][XTVEventNotification] Exception Caught: BookingException" + e.getMessage() + e.getMessageId());
		}

	}

	public void recordNotification(EventLocator eventLocator, int type,
			int reason) {

		TestLog.info(" [XTVRecordTestcase7][recordNotification] Received notification type "
				+ type);

		if (!notificationRecieved) {
			switch (type) {
			case RecordNotificationType.RECORD_STARTED:
				TestLog.info(" [XTVRecordTestcase7][recordNotification] Record Started ");
				recordingStarted = true;
				break;
			case RecordNotificationType.RECORD_STOPED:
				recordingStopped = true;
				try {
					XTVEventList xtvEventList = recordHelper
							.getXTVEventListForType(XTVFilterType.RECORD);
					sizeOfXTVListBeforeDeletion = xtvEventList.size();

					TestLog.info(" [XTVRecordTestcase7][recordNotification] Delete Record");
					/* Delete the recorded event */
					XTVManager.getInstance().cancelXTVEvent(
							xtvEvent.getEventLocator(), CancelOption.DELETE);

					stall(120000); /* wait for notificaiton */
				} catch (InvalidParameterException e) {
					TestLog.info(" [XTVRecordTestcase7][recordNotification] Exception Caught:InvalidParameterException " + e.getMessage() + e.getMessageId());
				} catch (BookingException e) {
					TestLog.info(" [XTVRecordTestcase7][recordNotification] Exception Caught:BookingException " + e.getMessage() + e.getMessageId());
				}

				TestLog.info(" [XTVRecordTestcase7][recordNotification] Recording Stopped ");

				break;
			default:
				TestLog.info(" [XTVRecordTestcase7][recordNotification] Notification not expected =  "
						+ type);
				break;
			}

		} else {
			TestLog.info(" [XTVRecordTestcase7][recordNotification] stop notification already received so ignore");
		}

	}

	public void unInit() {
		TestLog.info(" Inside uninit XTVRecordTestcase7... ");
		if (isDeleted) {
			setResult(PASS);
		}
		try {
			if (!notificationRecieved) {
				TestLog.info(" [XTVRecordTestcase7][unInit()] No notification Recieved ");
				setResult(FAIL);
			}

			recordHelper.deRegisterRecordListener(this, this);
			recordHelper.deleteAllRecords();
		} catch (InvalidParameterException e) {
			TestLog.info(" [XTVRecordTestcase7][unInit()] Exception Caught:InvalidParameterException " + e.getMessage() + e.getMessageId());
		} catch (BookingException e) {
			TestLog.info(" [XTVRecordTestcase7][unInit()] Exception Caught:BookingException " + e.getMessage() + e.getMessageId());
		}
		return;
	}
}

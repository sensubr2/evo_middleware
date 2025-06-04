/* ***************************************************************************
 *  Copyright (c) 2009  : NDS Ltd.
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in NDS Ltd. without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 *****************************************************************************
 *
 *  Project Name            :   NDS Core EPG Engine
 *  Task/Module Name        :   com.nds.droid.app.testcases.reviewBuffer
 *  File Name               :   PlaybackTestcase39.java
 *  Author                  :   Alok R
 *
 *****************************************************************************
 */
package com.nds.droid.app.testcases.playBack;

import java.util.NoSuchElementException;

import com.nds.core.epg.xtvsi.XTVManagerImpl;
import com.nds.droid.app.helper.EventListHelper;
import com.nds.droid.app.helper.MessageDetails;
import com.nds.droid.app.helper.RecordHelper;
import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;
import com.nds.epg.appbase.InvalidLocatorException;
import com.nds.epg.appbase.InvalidParameterException;
import com.nds.epg.si.event.DVBEvent;
import com.nds.epg.si.event.DVBEventList;
import com.nds.epg.si.event.EventLocator;
import com.nds.epg.si.event.InvalidEventFilterException;
import com.nds.epg.xtvsi.BookingException;
import com.nds.epg.xtvsi.CancelOption;
import com.nds.epg.xtvsi.RecordListener;
import com.nds.epg.xtvsi.RecordNotificationType;
import com.nds.epg.xtvsi.XTVEvent;
import com.nds.epg.xtvsi.XTVEventLocator;

/* Record an event, stop recording, do not view, check whether viewed */

public class PlayBackTestCase39 extends TestCase implements RecordListener {

	private RecordHelper recordHelper;
	private XTVEvent xtvEvent;
	private boolean recordStarted = false;
	private boolean recordStopped;
	private int waitForOperationCompleted;
	private boolean isRecordOperationSucess;
	private DVBEvent eventToBeRecorded;
	private EventListHelper eventListHelper = new EventListHelper();
	private boolean isStatusMatch;

	public boolean init(String sequenceId, TestCaseParam param) {

		try {
			recordHelper = new RecordHelper();
			TestLog.debug("Deleted all recordings");
			recordHelper.deleteAllRecords();
			DVBEventList currentEventList = EventListHelper.generateEventList();
			/* if Event list size is empty,Tune to 101 service and wait for event information */
			if (currentEventList != null && currentEventList.size() == 0) {
				waitForOperationCompleted = eventListHelper
						.tuneToChannelWithRecording(true);
				isRecordOperationSucess = true;
				stall(waitForOperationCompleted);
			} else {
				eventToBeRecorded = (DVBEvent) currentEventList.elementAt(0);
				waitForOperationCompleted = eventListHelper
						.addEventForRecordings(eventToBeRecorded);
				xtvEvent = eventListHelper.getCurrentRecordedEvent();
				if (null != xtvEvent) {
					TestLog.debug("XTV Event for booked program ");
					isRecordOperationSucess = true;
					stall(waitForOperationCompleted);
				} else {
					TestLog.debug("Failed to book event");
				}
			}

		} catch (IllegalArgumentException e) {
			TestLog.debug("IllegalArgumentException");
		} catch (InvalidParameterException e) {
			TestLog.debug("Exception Caught:InvalidParameterException "
					+ e.getMessageId());
		} catch (BookingException e) {
			TestLog.debug("Exception Caught:BookingException "
					+ e.getMessageId());
		} catch (NoSuchElementException e) {
			TestLog.debug("Exception Caught:NoSuchElementException "
					+ e.getMessage());
			
		} catch (InvalidEventFilterException e) {
			TestLog.debug("Exception Caught:InvalidEventFilterException "
					+ e.getMessageId());
			
		} catch (Exception e) {
			TestLog.debug("Exception Caught:" + e.getMessage());
			
		}

		return isRecordOperationSucess;

	}

	public void execute() {

		TestLog.debug("Inside execute");

		recordStarted = eventListHelper.isRecordStarted();
		if (recordStarted) {

			if (xtvEvent == null) {
				xtvEvent = eventListHelper.getCurrentRecordedEvent();
			}

			try {
				recordHelper.registerRecordListener(this, null);
				recordHelper.cancelXTVEvent(xtvEvent,
						CancelOption.USER_RECORD_SUSPEND);
				/*15 seconds delay */
				stall(EventListHelper.WAIT_FOR_CHANGE);
			} catch (InvalidParameterException e) {
				TestLog.info("Err: InvalidParameterException" + e.getMessage()
						+ e.getMessageId());
				
			}
		} else {
			TestLog.debug("Record not started");
			if (eventListHelper.isError()) {
				MessageDetails messageDetails = eventListHelper
						.getErrorDetails();
				TestLog.debug("Message ID" + messageDetails.getId()
						+ "Message " + messageDetails.getMessage());
			} else {
				TestLog.debug("No error details found");
			}
		}

	}

	public void recordNotification(EventLocator eventLocator, int type,
			int reason) {

		TestLog.debug("Got record notification : " + type);

		if (type == RecordNotificationType.RECORD_STARTED) {
			TestLog.debug("Record Started");
			recordStarted = true;
		}

		if ((type == RecordNotificationType.RECORD_STOPED) && recordStarted
				&& !recordStopped) {
			TestLog.debug("RECORD_STOPED");
			recordStopped = true;
			XTVEventLocator xtvEventLocator = recordHelper
					.getRecordedEventLocator();
			TestLog.debug("Got recorded eventlocator : " + xtvEventLocator);
			if (xtvEventLocator != null) {
				try {
					XTVEvent event = (XTVEvent) XTVManagerImpl.getInstance()
							.getXTVEvent(xtvEventLocator);
					if (event.getEventViewedStatus() == false) {
						isStatusMatch = true;
						
					} else {
						TestLog.debug("Event Viewed Status is : "
								+ event.getEventViewedStatus());
						
					}
					recordHelper.deRegisterRecordListener(this, null);
				} catch (InvalidLocatorException e) {
					TestLog.debug("InvalidLocatorException : "
							+ e.getMessageId());
					
				} catch (BookingException e) {
					TestLog.debug("BookingException : " + e.getMessageId());
					
				} catch (InvalidParameterException e) {
					TestLog.info("Err: InvalidParameterException"
							+ e.getMessage() + e.getMessageId());
					

				}

			}

		}

	}

	public void unInit() {
		TestLog.debug("Inside uninit");

		if (isStatusMatch) {
			setResult(PASS);
		} else {
			setResult(FAIL);
			TestLog
					.debug("ERROR: Failed to recieve the required notification STREAM CHANGED"
							+ isStatusMatch);

			if (!recordStopped) {
				try {
					eventListHelper.clearRecordings();
					recordHelper.deRegisterRecordListener(this, null);
				} catch (InvalidParameterException e) {
					TestLog.info("Err: InvalidParameterException"
							+ e.getMessage() + e.getMessageId());
					

				}
			}
		}

		try {
			eventListHelper.clearRecordings();
			recordHelper.deRegisterRecordListener(this, null);
		} catch (InvalidParameterException e) {
			TestLog.debug("InvalidParameterException in uninit "
					+ e.getMessageId());
		}
		try {
			recordHelper.deleteAllRecords();
		} catch (InvalidParameterException e) {
			TestLog.debug("InvalidParameterException in uninit "
					+ e.getMessageId());
		} catch (BookingException e) {
			TestLog.debug("BookingException in uninit " + e.getMessageId());
		}

		recordHelper = null;
		xtvEvent = null;

	}

}

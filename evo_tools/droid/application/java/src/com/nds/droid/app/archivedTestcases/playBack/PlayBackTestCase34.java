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
import com.nds.epg.si.event.Event;
import com.nds.epg.si.event.EventLocator;
import com.nds.epg.si.event.InvalidEventFilterException;
import com.nds.epg.xtvsi.BookingException;
import com.nds.epg.xtvsi.CancelOption;
import com.nds.epg.xtvsi.RecordListener;
import com.nds.epg.xtvsi.RecordNotificationType;
import com.nds.epg.xtvsi.XTVEvent;
import com.nds.epg.xtvsi.XTVEventLocator;

/* Record an event, stop recording and check for event content */

public class PlayBackTestCase34 extends TestCase implements RecordListener {

	private RecordHelper recordHelper;
	private XTVEvent xtvEvent;
	private boolean recordStarted = false;
	private boolean recordStopped;
	private int eventContent = -1;
	private int waitForOperationCompleted;
	private boolean isRecordOperationSucess;
	private Event eventToBeRecorded;
	private EventListHelper eventListHelper = new EventListHelper();
	private boolean isEventContentMatch;

	public boolean init(String sequenceId, TestCaseParam param) {

		try {
			TestLog.debug("Deleted all recordings");
			recordHelper = new RecordHelper();
			recordHelper.deleteAllRecords();
			DVBEventList currentEventList = EventListHelper.generateEventList();
			if (currentEventList != null && currentEventList.size() == 0) {
				waitForOperationCompleted = eventListHelper
						.tuneToChannelWithRecording(true);
				isRecordOperationSucess = true;
				stall(waitForOperationCompleted);
			} else {
				eventToBeRecorded = (Event) currentEventList.elementAt(0);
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
			setResult(FAIL);
		} catch (InvalidEventFilterException e) {
			TestLog.debug("Exception Caught:InvalidEventFilterException "
					+ e.getMessageId());
			setResult(FAIL);
		} catch (Exception e) {
			TestLog.debug("Exception Caught:" + e.getMessage());
			setResult(FAIL);
		}

		return isRecordOperationSucess;

	}

	public void execute() {

		TestLog.debug("Inside execute");

		recordStarted = eventListHelper.isRecordStarted();
		if (recordStarted) {

			if (eventToBeRecorded == null) {
				eventToBeRecorded = (DVBEvent) eventListHelper
						.getEvenToBeRecorded();
			}

			if (eventToBeRecorded != null) {
				eventContent = eventToBeRecorded.getEventContent();
			}

			if (xtvEvent == null) {
				xtvEvent = eventListHelper.getCurrentRecordedEvent();
			}

			try {
				recordHelper.registerRecordListener(this, null);
				recordHelper.cancelXTVEvent(xtvEvent,
						CancelOption.USER_RECORD_SUSPEND);
				stall(EventListHelper.WAIT_FOR_CHANGE);
			} catch (InvalidParameterException e) {
				TestLog.info("Err: InvalidParameterException" + e.getMessage()
						+ e.getMessageId());
				setResult(FAIL);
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
					if (event.getEventContent() == eventContent) {
						isEventContentMatch = true;
					} else {
						TestLog.debug("Event eventContent is : "
								+ event.getEventContent());
						setResult(FAIL);
						stall(0);
					}
					recordHelper.deRegisterRecordListener(this, null);
				} catch (InvalidLocatorException e) {
					TestLog.debug("InvalidLocatorException : "
							+ e.getMessageId());
					setResult(FAIL);
				} catch (BookingException e) {
					TestLog.debug("BookingException : " + e.getMessageId());
					setResult(FAIL);
				} catch (InvalidParameterException e) {
					TestLog.info("Err: InvalidParameterException"
							+ e.getMessage() + e.getMessageId());
					setResult(FAIL);

				}

			}

		}

	}

	public void unInit() {
		TestLog.debug("Inside uninit");

		if (isEventContentMatch) {
			setResult(PASS);
		} else {
			TestLog
					.debug("ERROR: Failed to recieve the required notification STREAM CHANGED"
							+ isEventContentMatch);

			if (!recordStopped) {
				try {
					eventListHelper.clearRecordings();
					recordHelper.deRegisterRecordListener(this, null);
				} catch (InvalidParameterException e) {
					TestLog.info("Err: InvalidParameterException"
							+ e.getMessage() + e.getMessageId());
					setResult(FAIL);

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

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
 *  File Name               		: XTVTwoSRTestcase2 
 *  Author                  		: heerawanthik
 *
 *****************************************************************************/

package com.nds.droid.app.testcases.XTVTwoSR;

import java.util.NoSuchElementException;
import java.util.Timer;
import java.util.TimerTask;
import java.util.Vector;
import com.nds.droid.app.helper.EventListHelper;
import com.nds.droid.app.helper.ParameterExtractor;
import com.nds.droid.app.helper.RecordHelper;
import com.nds.droid.app.helper.ReminderOperartion;
import com.nds.droid.app.helper.ServiceSelector;
import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;
import com.nds.epg.appbase.InvalidParameterException;
import com.nds.epg.appbase.InvalidLocatorException;
import com.nds.epg.si.MonitorSITableStatusListener;
import com.nds.epg.si.SIManager;
import com.nds.epg.si.event.DVBEventFilter;
import com.nds.epg.si.event.DVBEventList;
import com.nds.epg.si.event.Event;
import com.nds.epg.si.event.EventLocator;
import com.nds.epg.si.event.InvalidEventFilterException;
import com.nds.epg.si.service.InvalidServiceException;
import com.nds.epg.si.service.Service;
import com.nds.epg.si.service.ServiceList;
import com.nds.epg.system.DisplayControl;
import com.nds.epg.system.SystemManager;
import com.nds.epg.system.persistentstore.PersistentStoreException;
import com.nds.epg.xtvsi.BookingException;
import com.nds.epg.xtvsi.BookingType;
import com.nds.epg.xtvsi.CancelOption;
import com.nds.epg.xtvsi.RecordStatus;
import com.nds.epg.xtvsi.ReminderListener;
import com.nds.epg.xtvsi.ReminderNotificationType;
import com.nds.epg.xtvsi.XTVEvent;
import com.nds.epg.xtvsi.XTVFilterType;
import com.nds.epg.xtvsi.XTVEventList;
import com.nds.epg.xtvsi.RecordListener;
import com.nds.epg.xtvsi.XTVEventListener;
import com.nds.epg.xtvsi.rcm.ConflictException;
import com.nds.epg.xtvsi.rcm.ConflictListener;
import com.nds.epg.xtvsi.rcm.ConflictReason;
import com.nds.epg.xtvsi.rcm.ConflictType;
import com.nds.epg.xtvsi.rcm.ResourceConflictManager;
import com.nds.epg.xtvsi.XTVManager;
import com.nds.epg.system.VideoControl;
import com.nds.epg.appbase.EPGTime;

/* Reminders during 2SR
 *
 * STEPS
 * Tune to channel 1
 * Mark future event on channel 1 and 3 for record
 * Mark future event on channel 2 for reminder auto tune
 * Check for 2SR, tries to tune to channel 2 when reminder occurs
 * Results in conflict, test case passes on live conflict
 */

public class XTVTwoSRTestcase2 extends TestCase implements RecordListener,
		XTVEventListener, MonitorSITableStatusListener, ConflictListener {

	RecordHelper recordHelper = null;
	ServiceList serList = null;
	private boolean gotEITPF;
	boolean notificationRecieved = false;
	private RecordTimerTask recordTimerTask;
	private Timer timer = null;
	boolean doneTestWithNotifications = false;
	private Service service1 = null;
	private Service service2 = null;
	private Service service3 = null;
	XTVEvent xtvEvent1 = null;
	XTVEvent xtvEvent2 = null;
	XTVEvent xtvEvent3 = null;
	int index;
	int channelNumber;
	Event event1 = null;
	Event event2 = null;
	Event event3 = null;
	ServiceSelector serSel = new ServiceSelector();
	DVBEventList eventList1 = null;
	DVBEventList eventList2 = null;
	DVBEventList eventList3 = null;
	boolean ignoreSupriousNotifications = false;
	XTVManager xtvMgr = XTVManager.getInstance();
	ResourceConflictManager conMgr = ResourceConflictManager.getInstance();
	private boolean testCasePassed = false;
	private ReminderListenerImpl reminderListener = new ReminderListenerImpl();
	SystemManager sysMgr = SystemManager.getInstance();
	int reminderNotificationDuration = 120;
	int auto_tune = 1;
	XTVEvent xtvNotifiedEvent = null;
	static int maxEvent = 20;
	TestCaseParam tcp = null;

	public boolean init(String sequenceId, TestCaseParam param) {

		TestLog.info("[XTVTwoSRTestcase2][Init] called");

		try {
			this.tcp = param;
			ReminderOperartion.registerReminderListener(reminderListener);
			recordHelper = new RecordHelper();
			recordHelper.registerRCMListener(this);
			recordHelper.registerRecordListener(this, this);
			recordHelper.deleteAllRecords();
			ReminderOperartion.deleteAllReminders();
			stall(60000);
		}

		catch (Exception e) {
			TestLog.info("[XTVTwoSRTestcase2][Init] caught exception"
					+ e.getMessage());
			e.printStackTrace();
		}

		return true;

	}

	public void execute() {

		try {

			TestLog.info(" [XTVTwoSRTestcase2][execute()] called ");
			serList = serSel.getServiceList();
			TestLog.info("serviceList size is : " + serList.size());
			index = serList.findService(ParameterExtractor.getIntParamValue(
					tcp, "Service1"));
			service1 = (Service) serList.elementAt(index); /* First Channel */
			TestLog.info("Service 1 " + serList.elementAt(index));
			index = serList.findService(ParameterExtractor.getIntParamValue(
					tcp, "Service2")); // Second Channel
			service2 = (Service) serList.elementAt(index);
			TestLog.info("Service 2 " + serList.elementAt(index));

			index = serList.findService(ParameterExtractor.getIntParamValue(
					tcp, "Service3")); // Third Channel
			service3 = (Service) serList.elementAt(index);
			TestLog.info("Service 3 " + serList.elementAt(index));
			SIManager.getInstance().monitorSITableStatus(
					SIManager.EIT_PF_TABLE_ID_MASK, this);
			serSel.tuneToChannel(ParameterExtractor // Tune to a channel
					.getIntParamValue(tcp, "Service1"));
			stall(EventListHelper.WAIT_FOR_CHANGE);
			channelNumber = serSel.getCurrentChannelNumber();
			TestLog.info("The tuned service is " + channelNumber);

		} catch (NoSuchElementException e) {
			TestLog.info(" [XTVTwoSRTestcase2][execute()] Exception Caught:NoSuchElementException " + e.getMessage());
			setResult(FAIL);
		} catch (Exception e) {
			TestLog.info(" [XTVTwoSRTestcase2][execute()] Exception Caught:"
					+ e.getMessage());
			setResult(FAIL);
			e.printStackTrace();
		}
		stall(60000);

	}

	public void siTableAquired(int tableId, Vector obj) {

		recordTimerTask = new RecordTimerTask(this);
		timer = new Timer();

		if (tableId == MonitorSITableStatusListener.EIT_PF_TABLE_ID) {
			gotEITPF = true;
			TestLog.info("GOT EIT_PF");
		}

		if (gotEITPF) {
			SIManager.getInstance().clearSITableStatusMonitor(EIT_PF_TABLE_ID,
					this);
			stall(14000);
			/* Create event list for the 3 services */
			DVBEventFilter eventFilter = (DVBEventFilter) DVBEventFilter
					.getDVBEventFilter();
			try {

				eventFilter
						.setEventFilterStartTime(EPGTime.getUTCCurrentTime());
				eventFilter.setEventFilterMaxEvent(maxEvent);
				eventList1 = (DVBEventList) service1
						.getServiceEventList(eventFilter);

				eventList2 = (DVBEventList) service2
						.getServiceEventList(eventFilter);

				eventList3 = (DVBEventList) service3
						.getServiceEventList(eventFilter);

				TestLog.info(" [XTVTwoSRTestcase2][execute()] Size of Event List1 is = "
						+ eventList1.size());
				TestLog.info(" [XTVTwoSRTestcase2][execute()] Size of Event List2 is = "
						+ eventList2.size());
				TestLog.info(" [XTVTwoSRTestcase2][execute()] Size of Event List3 is = "
						+ eventList3.size());

				event1 = (Event) eventList1.elementAt(1);
				event2 = (Event) eventList2.elementAt(1);
				event3 = (Event) eventList3.elementAt(1);

				TestLog.info(" [XTVTwoSRTestcase2][execute()] Event1 name is = "
						+ event1.getEventName());
				TestLog.info(" [XTVTwoSRTestcase2][execute()] Event2 name is = "
						+ event2.getEventName());
				TestLog.info(" [XTVTwoSRTestcase2][execute()] Event3 name is = "
						+ event3.getEventName());

				TestLog.info("Event 1 strt time" + event1.getEventStartTime());
				TestLog.info("Event 2 strt time" + event2.getEventStartTime());
				TestLog.info("Event 3 strt time" + event3.getEventStartTime());

				recordHelper.addXTVBooking(event1, BookingType.SCHEDULER_RECORD); // Book
																		// for
																		// record
				xtvEvent1 = (XTVEvent) XTVManager.getInstance().getXTVEvent(
						recordHelper.currLoc);

				stall(5000);

				recordHelper.addXTVBooking(event3, BookingType.SCHEDULER_RECORD); // Book
																		// for
																		// record
				xtvEvent2 = (XTVEvent) XTVManager.getInstance().getXTVEvent(
						recordHelper.currLoc);

				if (null != xtvEvent1) {
					TestLog.info(" [XTVTwoSRTestcase2][execute()] XTV Event for booked program");
				} else {
					TestLog.info(" [XTVTwoSRTestcase2][execute()] XTVEvent for 1st event is returning NULL so FAIL");
					setResult(FAIL);
				}

				if (null != xtvEvent2) {
					TestLog.info(" [XTVTwoSRTestcase2][execute()] XTV Event for booked program");
				} else {
					TestLog.info(" [XTVTwoSRTestcase2][execute()] XTVEvent for 1st event is returning NULL so FAIL");
					setResult(FAIL);
				}

				try {
					/* Setting reminder notification time in seconds */
					DisplayControl displayControl = sysMgr.getDisplayControl();
					displayControl
							.setEventReminderNotificationTime(reminderNotificationDuration);
					sysMgr.setDisplayControl(displayControl);

					/* Setting auto tune value. */
					VideoControl videoControl = sysMgr.getVideoControl();
					videoControl.setAutoTuneOption(auto_tune);

					sysMgr.setVideoControl(videoControl);
					TestLog.info(" [XTVTwoSRTestcase2][execute()] called ");

					TestLog.info(" [XTVTwoSRTestcase2][execute()] called ");
					ReminderOperartion.addXTVBooking(event2,
							BookingType.AUTO_TUNE_REMIND);

					ReminderOperartion.commit();
					TestLog.info("[XTVTwoSRTestcase2][execute()]Reminder operation wait time"
							+ ReminderOperartion.getWaitTime(event3));

				} catch (InvalidParameterException e) {
					TestLog.info(" [XTVTwoSRTestcase2][execute()] Exception Caught:InvalidParameterException " + e.getMessage() + e.getMessageId());
				} catch (PersistentStoreException e) {
					TestLog.info(" [XTVTwoSRTestcase2][execute()] Exception Caught:PersistentStoreException " + e.getMessage());
				} catch (BookingException e) {
					TestLog.info("[XTVTwoSRTestcase2][execute()]Err: BookingException"
							+ e.getMessage() + e.getMessageId());
					setResult(FAIL);
				}

				/* Max wait time for notification 30 seconds */
				stall(30000);
				TestLog.info("[XTVTwoSRTestcase2][execute()]RecordTimerTask");
				int time = (ReminderOperartion.getWaitTime(event2) + 1) * 1000;
				TestLog.info("Time" + time);
				stall(time);
				timer.schedule(recordTimerTask, time); // Goes to
														// RecordTimeDone()

			} catch (InvalidParameterException e) {
				TestLog.info("[XTVTwoSRTestcase2][execute()] Err: InvalidParameterException"
						+ e.getMessage() + e.getMessageId());
				setResult(FAIL);

			} catch (InvalidServiceException e) {
				TestLog.info("[XTVTwoSRTestcase2] [execute()] Err: InvalidServiceException"
						+ e.getMessage() + e.getMessageId());
				setResult(FAIL);

			} catch (InvalidEventFilterException e) {
				TestLog.info("[XTVTwoSRTestcase2] [execute()] Err: InvalidEventFilterException"
						+ e.getMessage() + e.getMessageId());
				setResult(FAIL);

			} catch (BookingException e) {
				TestLog.info("[XTVTwoSRTestcase2] [execute()]Err: BookingException"
						+ e.getMessage() + e.getMessageId());
				setResult(FAIL);

			} catch (ConflictException e) {
				TestLog.info("[XTVTwoSRTestcase2] [execute()] Err: ConflictException"
						+ e.getMessage() + e.getMessageId());
				setResult(FAIL);

			} catch (InvalidLocatorException e) {
				TestLog.info("[XTVTwoSRTestcase2] [execute()] Err: InvalidLocatorException"
						+ e.getMessage() + e.getMessageId());
				setResult(FAIL);
			} catch (Exception e) {
				TestLog.info(" [XTVTwoSRTestcase2][execute()] Exception Caught:"
						+ e.getMessage());
				setResult(FAIL);
				e.printStackTrace();
			}
		} else {
			TestLog.info("Failed to get EITPF");
		}
	}

	public void recordTimeDone() {

		XTVEvent xtvEvent = null;
		XTVEventList xtvEventList = null;
		TestLog.info(" [XTVTwoSRTestcase2][recordTimeDone()] Done waiting ");
		TestLog.info(" [XTVTwoSRTestcase2][recordTimeDone()] Getting xtv Event List ");
		try {
			/* get xtv event list to check if recordings started */
			xtvEventList = recordHelper.getXTVEventListForType(XTVFilterType.RECORD);
			if (null == xtvEventList) {
				TestLog.info(" [XTVTwoSRTestcase2][recordTimeDone()] Getting xtv Event List returned NULL ");
			} else {
				TestLog.info(" [XTVTwoSRTestcase2][recordTimeDone()] Got xtv Event List size "
						+ xtvEventList.size());
			}
			if (xtvEventList.size() > 1) {
				/* Check if got event is recording */
				xtvEvent = (XTVEvent) xtvEventList.elementAt(0); // Check for 2SR
				TestLog.info("First recording status is"
						+ xtvEvent.getEventRecordStatus());
				if (RecordStatus.PARTIAL_RECORDING == xtvEvent
						.getEventRecordStatus()
						|| RecordStatus.RECORDING == xtvEvent
								.getEventRecordStatus()
						|| RecordStatus.PARTIAL_RECORDED == xtvEvent
								.getEventRecordStatus()) {
					xtvEvent = (XTVEvent) xtvEventList.elementAt(1);
					TestLog.info(" [XTVTwoSRTestcase2][recordTimeDone()] 1st recording has started or is recorded");
					TestLog.info("Second recording status is"
							+ xtvEvent.getEventRecordStatus());

					if (RecordStatus.PARTIAL_RECORDING == xtvEvent
							.getEventRecordStatus()
							|| RecordStatus.PARTIAL_RECORDED == xtvEvent
									.getEventRecordStatus()
							|| RecordStatus.RECORDING == xtvEvent
									.getEventRecordStatus()
							|| RecordStatus.SCHEDULED_TO_RECORD == xtvEvent
									.getEventRecordStatus()) {
						TestLog.info("Status is"
								+ xtvEvent.getEventRecordStatus());
						TestLog.info(" [XTVTwoSRTestcase2][recordTimeDone()] 2nd recording has also started or is recorded");
						stall(60000);
					} else {
						TestLog.info(" [XTVTwoSRTestcase2][recordTimeDone()] 2nd recording has not started ");
						setResult(FAIL);
					}
				} else {
					TestLog.info(" [XTVTwoSRTestcase2][recordTimeDone()] 1st recording has not started ");
					setResult(FAIL);
				}
			} else {
				TestLog.info(" [XTVTwoSRTestcase2][recordTimeDone()] xtv event list does not have the 2 bookings");
				setResult(FAIL);
			}

		} catch (InvalidParameterException e) {
			TestLog.info(" [XTVTwoSRTestcase2][recordTimeDone()] Exception Caught:InvalidParameterException " + e.getMessage() + e.getMessageId());
			setResult(FAIL);
		} catch (BookingException e) {
			TestLog.info(" [XTVTwoSRTestcase2][recordTimeDone()] Exception Caught: BookingException" + e.getMessage() + e.getMessageId());
			setResult(FAIL);
		}
	}

	private class ReminderListenerImpl implements ReminderListener {

		public void reminderNotification(EventLocator eventLocator,
				int notificationType) {
			TestLog.info(" [XTVTwoSRTestcase2][reminderNotification()] called ");
			try {
				xtvNotifiedEvent = (XTVEvent) xtvMgr.getXTVEvent(eventLocator);
			} catch (InvalidLocatorException e1) {
				TestLog.info(" [XTVTwoSRTestcase2][reminderNotification()] Exception Caught:InvalidLocatorException " + e1.getMessage() + e1.getMessageId());
				setResult(FAIL);
			} catch (BookingException e1) {
				TestLog.info(" [XTVTwoSRTestcase2][reminderNotification()] Exception Caught:BookingException " + e1.getMessage() + e1.getMessageId());
				setResult(FAIL);
			}
			switch (notificationType) {
			case ReminderNotificationType.REMINDER:
				TestLog.info(" [XTVTwoSRTestcase2][reminderNotification()] Notification for REMINDER ");
				if (xtvNotifiedEvent != null) {
					try {
						xtvNotifiedEvent.setEventBookingAccepted(); // Accept
																	// the
																	// reminder
																	// when
																	// notification
																	// thrown

						TestLog.info(" [XTVTwoSRTestcase2][reminderNotification()]Booking accepted by user ");

					} catch (BookingException e1) {
						TestLog.info(" [XTVTwoSRTestcase2][reminderNotification()] Exception Caught:BookingException " + e1.getMessage() + e1.getMessageId());
						setResult(FAIL);
					}
				} else {
					TestLog.info("Failed to recieve reminder notification");
					setResult(FAIL);
				}
				break;

			case ReminderNotificationType.TUNE:
				TestLog.info(" [XTVTwoSRTestcase2][reminderNotification()] Notification for TUNE ");
				stall(ReminderOperartion.waitForActionCompletion);

				try {
					serSel.tuneToChannel(ParameterExtractor // Tune to second
															// channel
							.getIntParamValue(tcp, "Service2"));
					stall(EventListHelper.WAIT_FOR_CHANGE);
					channelNumber = serSel.getCurrentChannelNumber();
					TestLog.info("The tuned service is " + channelNumber);
				} catch (Exception e) {
					TestLog.info(" [XTVTwoSRTestcase2][reminderNotification()] Exception Caught:"
							+ e.getMessage());
					setResult(FAIL);
				}
				stall(60000);
				break;
			}
		}
	}

	public void xtvEventNotification(EventLocator eventLocator, int type,
			int eventPropertyType) {

		/*
		 * This notification happens when an event is booked for recording other
		 * than tuned channel
		 */

		TestLog.info(" [XTVTwoSRTestcase2][XTVEventNotification] Received notification type "
				+ type);

		/* Need not consider this callback in this testcase scenario */
	}

	public void recordNotification(EventLocator eventLocator, int type,
			int reason) {

		/*
		 * This notification happens when an watching (tuned service) event is
		 * booked for recording
		 */

		TestLog.info(" [XTVTwoSRTestcase2][recordNotification] Received notification type "
				+ type);

	}

	public boolean conflictNotification(int xtvConflictType,
			int conflictIdentifier, int conflictReason) {
		TestLog.info("in conflict");
		if (ignoreSupriousNotifications) {
			return true;
		}
		ignoreSupriousNotifications = true;

		try {
			doneTestWithNotifications = true;
			TestLog.info("conflict type" + xtvConflictType);
			if (xtvConflictType == ConflictType.TUNER_IMMEDIATE) {
				TestLog.info(" [XTVTwoSRTestcase2][conflictNotification] ConflictType.TUNER_IMMEDIATE notification Recieved");
				TestLog.info("conflict reason" + conflictReason);
				if (conflictReason == ConflictReason.LIVE_CHANNEL_CHANGE) {
					TestLog.info(" [XTVTwoSRTestcase2][conflictNotification] ConflictReason.LIVE_CHANNEL_CHANGE notification Recieved, PASS");
					testCasePassed = true; // Test case passes
					try {
						// Stop recording
						XTVManager.getInstance().cancelXTVEvent(
								xtvEvent1.getEventLocator(),
								CancelOption.USER_RECORD_SUSPEND);
						XTVManager.getInstance().cancelXTVEvent(
								xtvEvent2.getEventLocator(),
								CancelOption.USER_RECORD_SUSPEND);

						stall(60000); /* wait for notificaition */
					} catch (InvalidParameterException e) {
						TestLog.info(" [XTVTwoSRTestcase2][conflictNotification()] Exception Caught:InvalidParameterException " + e.getMessage() + e.getMessageId());
						setResult(FAIL);
					} catch (BookingException e) {
						TestLog.info(" [XTVTwoSRTestcase2][conflictNotification()] Exception Caught: BookingException" + e.getMessage() + e.getMessageId());
						setResult(FAIL);
					}

				} else {
					if (conflictReason == ConflictReason.RECORD_STARTING
							&& recordHelper.isBoundaryCondition()) {
						TestLog.info("[XTVTwoSRTestcase2][conflictNotification]"
								+ " Test case is executed in boundry condition Hence change in conflict reason");

					} else {
						TestLog.info(" [XTVTwoSRTestcase2][conflictNotification] not ConflictReason.LIVE_CHANNEL_CHANGE notification Recieved, reason "
								+

								conflictReason);
						setResult(FAIL);
					}
				}
			} else {
				TestLog.info(" [XTVTwoSRTestcase2][conflictNotification] Not ConflictType.TUNER_IMMEDIATE notification Recieved,  type received is "
						+ xtvConflictType);
				setResult(FAIL);

			}

			/* Release ConflictIdentifier */
			ResourceConflictManager.getInstance().releaseConflictIdentifier(
					conflictIdentifier);
		} catch (ConflictException e) {
			TestLog.info(" [XTVTwoSRTestcase2][conflictNotification]ConflictException" + e.getMessage() + e.getMessageId());
			setResult(FAIL);
		}
		return true;
	}

	public void unInit() {
		TestLog.info(" Inside uninit Record... ");

		try {
			recordHelper.deRegisterRecordListener(this, this);
			if (testCasePassed == false) {

				TestLog.info(" [XTVTwoSRTestcase2][unInit()] Testcase failed");
				setResult(FAIL);
			}
			if (testCasePassed) {

				TestLog.info(" [XTVTwoSRTestcase2][unInit()] Testcase Passed");
				setResult(PASS);
			}

		} catch (InvalidParameterException e) {
			TestLog.info(" [XTVTwoSRTestcase2][unInit()] Exception Caught:InvalidParameterException " + e.getMessage() + e.getMessageId());
		}
		try {
			recordHelper.deRegisterRCMListener(this);
			recordHelper.deRegisterRecordListener(this, this);
			ReminderOperartion.deRegisterReminderListener(reminderListener);

		} catch (InvalidParameterException e) {
			TestLog.info(" [XTVTwoSRTestcase2][unInit()] InvalidParameterException" + e.getMessage() + e.getMessageId());
		}
		return;
	}

	/**
	 * The Class RecordTimerTask.
	 */
	/**
	 * The Class RecordTimerTask.
	 */
	private class RecordTimerTask extends TimerTask {

		/*
		 * (non-Javadoc)
		 * 
		 * @see java.util.TimerTask#run()
		 */
		private XTVTwoSRTestcase2 toCallObject = null;

		public RecordTimerTask(XTVTwoSRTestcase2 cbObject) {
			toCallObject = cbObject;
		}

		public void run() {
			{
				toCallObject.recordTimeDone();
			}
		}
	}

}

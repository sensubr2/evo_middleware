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
 *  File Name               		: XTVTwoSRTestcase1 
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
import com.nds.epg.stream.StreamException;
import com.nds.epg.stream.StreamListener;
import com.nds.epg.stream.StreamManager;
import com.nds.epg.stream.StreamSpeedListener;
import com.nds.epg.stream.StreamType;
import com.nds.epg.xtvsi.BookingException;
import com.nds.epg.xtvsi.BookingType;
import com.nds.epg.xtvsi.CancelOption;
import com.nds.epg.xtvsi.RecordStatus;
import com.nds.epg.xtvsi.XTVEvent;
import com.nds.epg.xtvsi.XTVFilterType;
import com.nds.epg.xtvsi.XTVEventList;
import com.nds.epg.xtvsi.RecordListener;
import com.nds.epg.xtvsi.XTVEventListener;
import com.nds.epg.xtvsi.rcm.ConflictException;
import com.nds.epg.xtvsi.XTVManager;

/* 2SR, TS 2 mins on one of the recordings.
 *
 *STEPS
 *Start a 2SR
 *Pause on a channel for 2mins
 *And play it back
 *
 **/
public class XTVTwoSRTestcase1 extends TestCase implements RecordListener,
		XTVEventListener, MonitorSITableStatusListener, StreamSpeedListener {

	RecordHelper recordHelper = null;
	ServiceList serList = null;
	private boolean gotEITPF;
	boolean notificationRecieved = false;
	private RecordTimerTask recordTimerTask;
	private Timer timer = null;
	boolean doneTestWithNotifications = false;
	private Service service1 = null;
	private Service service2 = null;
	XTVEvent xtvEvent1 = null;
	XTVEvent xtvEvent2 = null;
	boolean first = true;
	boolean second = true;
	boolean pause = false;
	int index;
	int channelNumber;
	Event event1 = null;
	Event event2 = null;
	ServiceSelector serSel = new ServiceSelector();
	DVBEventList eventList1 = null;
	DVBEventList eventList2 = null;
	boolean flag = false;
	TestCaseParam tcp = null;
	boolean isStreamRB = false;

	public boolean init(String sequenceId, TestCaseParam param) {
		this.tcp = param;
		TestLog.info("[XTVTwoSRTestcase1][Init] called");

		try {

			recordHelper = new RecordHelper();
			recordHelper.registerRecordListener(this, this);
			recordHelper.deleteAllRecords();
			stall(60000);
		}

		catch (Exception e) {
			TestLog.info("[XTVTwoSRTestcase1][Init] caught exception"
					+ e.getMessage());
			e.printStackTrace();
		}

		return true;

	}

	public void execute() {

		try {

			TestLog.info(" [XTVTwoSRTestcase1][execute()] called ");
			serList = serSel.getServiceList();
			TestLog.info("serviceList size is : " + serList.size());
			index = serList.findService(ParameterExtractor.getIntParamValue(
					tcp, "Service1"));
			service1 = (Service) serList.elementAt(index);/* First Channel */

			TestLog.info("Service 1 " + serList.elementAt(index));

			index = serList.findService(ParameterExtractor.getIntParamValue(
					tcp, "Service2"));
			service2 = (Service) serList.elementAt(index);/* Second Channel */

			TestLog.info("Service 2 " + serList.elementAt(index));

			SIManager.getInstance().monitorSITableStatus(
					SIManager.EIT_PF_TABLE_ID_MASK, this);
			serSel.tuneToChannel(ParameterExtractor // Tune to a channel
					.getIntParamValue(tcp, "Service1"));
			stall(EventListHelper.WAIT_FOR_CHANGE);
			channelNumber = serSel.getCurrentChannelNumber();
			TestLog.info("The tuned service is " + channelNumber);

		} catch (NoSuchElementException e) {
			TestLog.info(" [XTVTwoSRTestcase1][execute()] Exception Caught:NoSuchElementException " + e.getMessage());
			setResult(FAIL);
		} catch (Exception e) {
			TestLog.info(" [XTVTwoSRTestcase1][execute()] Exception Caught:"
					+ e.getMessage());
			setResult(FAIL);
			e.printStackTrace();
		}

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
			DVBEventFilter eventFilter = (DVBEventFilter) DVBEventFilter
					.getDVBEventFilter();
			try {

				eventFilter.setEventFilterMaxEvent(5);
				eventList1 = (DVBEventList) service1
						.getServiceEventList(eventFilter);

				eventList2 = (DVBEventList) service2
						.getServiceEventList(eventFilter);

				if (eventList1.size() == 0 || eventList2.size() == 0) {
					eventFilter.setEventFilterDuration(6 * 60 * 60);
					eventList1 = (DVBEventList) service1
							.getServiceEventList(eventFilter);
					eventList2 = (DVBEventList) service2
							.getServiceEventList(eventFilter);

				}
				if (eventList1.size() == 0 || eventList2.size() == 0) {
					eventFilter.setEventFilterDuration(600000);
					eventList1 = (DVBEventList) service1
							.getServiceEventList(eventFilter);
					eventList2 = (DVBEventList) service2
							.getServiceEventList(eventFilter);
				}

				TestLog.info(" [XTVTwoSRTestcase1][execute()] Size of Event List1 is = "
						+ eventList1.size());
				TestLog.info(" [XTVTwoSRTestcase1][execute()] Size of Event List2 is = "
						+ eventList2.size());
				event1 = (Event) eventList1.elementAt(0);
				event2 = (Event) eventList2.elementAt(0);

				TestLog.info(" [XTVTwoSRTestcase1][execute()] The name of Event1 is = "
						+ event1.getEventName());
				TestLog.info(" [XTVTwoSRTestcase1][execute()] The name of Event2 is = "
						+ event2.getEventName());

				recordHelper.addXTVBooking(event1, BookingType.SCHEDULER_RECORD); // Start
																		// recording
				xtvEvent1 = (XTVEvent) XTVManager.getInstance().getXTVEvent(
						recordHelper.currLoc);

				stall(5000);

				recordHelper.addXTVBooking(event2, BookingType.SCHEDULER_RECORD); // Start
																		// recording
				xtvEvent2 = (XTVEvent) XTVManager.getInstance().getXTVEvent(
						recordHelper.currLoc);

				if (null != xtvEvent1) {
					TestLog.info(" [XTVTwoSRTestcase1][execute()] XTV Event for booked program");
				} else {
					TestLog.info(" [XTVTwoSRTestcase1][execute()] XTVEvent for 1st event is returning NULL so FAIL");
					setResult(FAIL);
				}

				if (null != xtvEvent2) {
					TestLog.info(" [XTVTwoSRTestcase1][execute()] XTV Event for booked program");
				} else {
					TestLog.info(" [XTVTwoSRTestcase1][execute()] XTVEvent for 1st event is returning NULL so FAIL");
					setResult(FAIL);
				}

				/* Max wait time for notification 30 seconds */
				stall(30000);
				TestLog.info("RecordTimerTask");
				/* wait for 7 seconds and check if both recordings have started */
				timer.schedule(recordTimerTask, 7000); // Goes to
														// recordTimeDone()

				/* Max wait time for notification 10 seconds */
				stall(10000);
			} catch (InvalidParameterException e) {
				TestLog.info("[XTVTwoSRTestcase1][execute()] Err: InvalidParameterException"
						+ e.getMessage() + e.getMessageId());
				setResult(FAIL);

			} catch (InvalidServiceException e) {
				TestLog.info("[XTVTwoSRTestcase1] [execute()] Err: InvalidServiceException"
						+ e.getMessage() + e.getMessageId());
				setResult(FAIL);

			} catch (InvalidEventFilterException e) {
				TestLog.info("[XTVTwoSRTestcase1] [execute()] Err: InvalidEventFilterException"
						+ e.getMessage() + e.getMessageId());
				setResult(FAIL);

			} catch (BookingException e) {
				TestLog.info("[XTVTwoSRTestcase1] [execute()]Err: BookingException"
						+ e.getMessage() + e.getMessageId());
				setResult(FAIL);

			} catch (ConflictException e) {
				TestLog.info("[XTVTwoSRTestcase1] [execute()] Err: ConflictException"
						+ e.getMessage() + e.getMessageId());
				setResult(FAIL);

			} catch (InvalidLocatorException e) {
				TestLog.info("[XTVTwoSRTestcase1] [execute()] Err: InvalidLocatorException"
						+ e.getMessage() + e.getMessageId());
				setResult(FAIL);
			} catch (Exception e) {
				TestLog.info(" [XTVTwoSRTestcase1][execute()] Exception Caught:"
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

		TestLog.info(" [XTVTwoSRTestcase1][recordTimeDone()] Done waiting ");

		TestLog.info(" [XTVTwoSRTestcase1][recordTimeDone()] Getting xtv Event List ");

		try {
			/* get xtv event list to check if recordings started */
			xtvEventList = recordHelper.getXTVEventListForType(XTVFilterType.RECORD);

			if (null == xtvEventList) {
				TestLog.info(" [XTVTwoSRTestcase1][recordTimeDone()] Getting xtv Event List returned NULL ");
			} else {
				TestLog.info(" [XTVTwoSRTestcase1][recordTimeDone()] Got xtv Event List size "
						+

						xtvEventList.size());
			}
			if (xtvEventList.size() > 1) {
				/* Check if got event is recording */
				xtvEvent = (XTVEvent) xtvEventList.elementAt(0); // Check for
																	// 2SR
				TestLog.info("First status" + xtvEvent.getEventRecordStatus());
				if (RecordStatus.PARTIAL_RECORDING == xtvEvent
						.getEventRecordStatus() ||

				RecordStatus.RECORDING == xtvEvent.getEventRecordStatus()) {
					xtvEvent = (XTVEvent) xtvEventList.elementAt(1);
					TestLog.info(" [XTVTwoSRTestcase1][recordTimeDone()] 1st recording has started");
					TestLog.info("Second status"
							+ xtvEvent.getEventRecordStatus());

					if (RecordStatus.PARTIAL_RECORDING == xtvEvent
							.getEventRecordStatus() ||

					RecordStatus.RECORDING == xtvEvent.getEventRecordStatus()) {
						TestLog.info(" [XTVTwoSRTestcase1][recordTimeDone()] 2nd recording has also started");

						try {
							TestLog.info("Registered STREAM_SPEED_LISTENER");
							StreamManager.getInstance().registerListener(
									StreamListener.STREAM_SPEED_LISTENER, this);
							StreamManager.getInstance().getStream().setSpeed(0); // Pause
																					// on
																					// 2nd
																					// recording

							stall(EventListHelper.WAIT_FOR_CHANGE);
							TestLog.info("Paused");

						} catch (InvalidParameterException e) {
							TestLog.info("[XTVTwoSRTestcase1][recordTimeDone] InvalidParameterException "
									 + e.getMessage() + e.getMessageId());
						} catch (StreamException e) {
							TestLog.info("[XTVTwoSRTestcase1][recordTimeDone] StreamException "
									 + e.getMessage() + e.getMessageId());
						}

					} else {
						TestLog.info(" [XTVTwoSRTestcase1][recordTimeDone()] 2nd recording has not started Failed");
						setResult(FAIL);

					}
				} else {
					TestLog.info(" [XTVTwoSRTestcase1][recordTimeDone()] 1st recording has not started Failed");
					setResult(FAIL);
				}

			} else {
				TestLog.info(" [XTVTwoSRTestcase1][recordTimeDone()] xtv event list does not have the 2 bookings");
				setResult(FAIL);

			}

		} catch (InvalidParameterException e) {
			TestLog.info(" [XTVTwoSRTestcase1][recordTimeDone()] Exception Caught:InvalidParameterException " + e.getMessage() + e.getMessageId());
			setResult(FAIL);
		} catch (BookingException e) {
			TestLog.info(" [XTVTwoSRTestcase1][recordTimeDone()] Exception Caught: BookingException" + e.getMessage() + e.getMessageId());
			setResult(FAIL);
		}
		notificationRecieved = true;
	}

	public void xtvEventNotification(EventLocator eventLocator, int type,
			int eventPropertyType) {

		/*
		 * This notification happens when an event is booked for recording other
		 * than tuned channel
		 */

		TestLog.info(" [XTVTwoSRTestcase1][XTVEventNotification] Received notification type "
				+ type);

		/* Need not consider this callback in this testcase scenario */
	}

	public void recordNotification(EventLocator eventLocator, int type,
			int reason) {

		/*
		 * This notification happens when an watching (tuned service) event is
		 * booked for recording
		 */
		TestLog.info(" [XTVTwoSRTestcase1][recordNotification] Received notification type "
				+ type);

	}

	public void streamSpeedChanged(int streamType, int newSpeed) {
		stall(120000);/* pause 2 mins */

		TestLog.info("StreamSpeedChanged : streamtype : " + streamType
				+ "and new speed : " + newSpeed);
		if (flag == false) {
			if ((newSpeed == 0)) {

				TestLog.info("[XTVTwoSRTestcase1][streamSpeedChanged] Xtv Event has been paused");
				pause = true;
				flag = true;

			}
			if (!pause) {
				TestLog.info("[XTVTwoSRTestcase1][streamSpeedChanged] Event not paused : Testcase failed");
				setResult(FAIL);
			}
		}
		if (flag) {
			try {

				StreamManager.getInstance().getStream().setSpeed(1000); // Start
																		// the
																		// stream
																		// again
				stall(EventListHelper.WAIT_FOR_CHANGE);
				TestLog.info("Play");
				stall(3000);
				if ((newSpeed == 1000)) {
					if (StreamType.RB_PLAYBACK == streamType) {
						isStreamRB = true; // Set to true, which indicates test
											// case pass
						doneTestWithNotifications = true;

					}
					try {
						StreamManager.getInstance().deRegisterListener(
								StreamListener.STREAM_SPEED_LISTENER, this);
						try {
							// Stop recording
							XTVManager.getInstance().cancelXTVEvent(
									xtvEvent1.getEventLocator(),
									CancelOption.USER_RECORD_SUSPEND);
							XTVManager.getInstance().cancelXTVEvent(
									xtvEvent2.getEventLocator(),
									CancelOption.USER_RECORD_SUSPEND);

							stall(60000); /* wait for notificaiton */
						} catch (InvalidParameterException e) {
							TestLog.info(" [XTVTwoSRTestcase1][streamSpeedChanged()] Exception Caught:InvalidParameterException " + e.getMessage() + e.getMessageId());
							setResult(FAIL);
						} catch (BookingException e) {
							TestLog.info(" [XTVTwoSRTestcase1][streamSpeedChanged()] Exception Caught: BookingException" + e.getMessage() + e.getMessageId());
							setResult(FAIL);

						}
					} catch (InvalidParameterException e) {
						TestLog.info("[XTVTwoSRTestcase1][streamSpeedChanged] InvalidParameterException in uninit "
								 + e.getMessage() + e.getMessageId());
					}
				} else {
					TestLog.info("Live not strted");
				}
			} catch (InvalidParameterException e) {
				TestLog.info("[XTVTwoSRTestcase1][streamSpeedChanged]InvalidParameterException "
						 + e.getMessage() + e.getMessageId());
			} catch (StreamException e) {
				TestLog.info("[XTVTwoSRTestcase1][streamSpeedChanged] StreamException"
						 + e.getMessage() + e.getMessageId());
			}

		}

	}

	public void unInit() {
		TestLog.info(" Inside uninit XTVTwoSRTestcase1... ");
		if (isStreamRB) {
			setResult(PASS);
		}
		try {
			recordHelper.deRegisterRecordListener(this, this);
			if (false == doneTestWithNotifications) {
				TestLog.info(" [XTVTwoSRTestcase1][unInit()] Notification not received");
				setResult(FAIL);
			}

		} catch (InvalidParameterException e) {
			TestLog.info(" [XTVTwoSRTestcase1][unInit()] Exception Caught:InvalidParameterException " + e.getMessage() + e.getMessageId());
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
		private XTVTwoSRTestcase1 toCallObject = null;

		public RecordTimerTask(XTVTwoSRTestcase1 cbObject) {
			toCallObject = cbObject;
		}

		public void run() {
			{
				toCallObject.recordTimeDone();
			}
		}
	}

}

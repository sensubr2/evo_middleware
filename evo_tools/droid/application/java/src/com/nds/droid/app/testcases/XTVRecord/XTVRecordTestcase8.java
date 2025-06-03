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
 *  File Name               		: XTVRecordTestcase8 
 *  Author                  		: vinayvi
 *
 *****************************************************************************/

package com.nds.droid.app.testcases.XTVRecord;

import java.util.NoSuchElementException;
import java.util.Timer;
import java.util.TimerTask;

import com.nds.droid.app.helper.ParameterExtractor;
import com.nds.droid.app.helper.RecordHelper;
import com.nds.droid.app.helper.ServiceSelector;
import com.nds.droid.app.helper.TimerManager;
import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;
import com.nds.epg.stream.StreamException;
import com.nds.epg.stream.StreamListener;
import com.nds.epg.stream.StreamManager;
import com.nds.epg.stream.StreamStateListener;
import com.nds.epg.stream.StreamType;
import com.nds.epg.system.PVRControl;
import com.nds.epg.system.SystemManager;
import com.nds.epg.system.persistentstore.PersistentStoreException;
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
import com.nds.epg.xtvsi.XTVEvent;
import com.nds.epg.xtvsi.XTVFilterType;
import com.nds.epg.xtvsi.XTVEventList;
import com.nds.epg.xtvsi.RecordListener;
import com.nds.epg.xtvsi.XTVEventListener;
import com.nds.epg.xtvsi.rcm.ConflictException;
import com.nds.core.FeatureNotSupportedException;
import com.nds.core.epg.system.PVRControlImpl;
import com.nds.core.media.Stream;

/*TestCase Description - Recordlist with filter Recorded, Recording Back to Back events
 * 
 * Note : This TestCase always fails for zapper because Engine is not checking for event expiration 
 * 
 * STEPS
 * Set RB off
 * Book back to back recordings
 * Wait and check if recordings start
 * Test case passes when the recording is fully recorded
 * */

public class XTVRecordTestcase8 extends TestCase implements RecordListener,
		XTVEventListener, StreamStateListener {

	boolean isFullyRecorded = false;
	RecordHelper recordHelper = null;
	int indexOfService;
	ServiceList serList = null;
	Stream stream = null;
	TestCaseParam tcp = null;
	StreamManager streamManager = null;
	private PVRControl pvrControl;
	boolean isOperationSucess = true;
	boolean livestarted = false;
	int count = 0;
	private Timer timer = null;
	int countOne = 1;
	private RecordTimerTask recordTimerTask;
	boolean doneTestWithNotifications = false;
	private Service service = null;

	public boolean init(String sequenceId, TestCaseParam param) {
		TestLog.info("[XTVRecordTestcase8][Init] called");
		this.tcp = param;
		streamManager = StreamManager.getInstance();

		try {
			pvrControl = SystemManager.getInstance().getXTVControl();
			streamManager = StreamManager.getInstance();
			recordHelper = new RecordHelper();
			recordHelper.deleteAllRecords();
			// set RB depth == 0
			recordTimerTask = new RecordTimerTask(this);
			timer = new Timer();
			pvrControl.setRBDuration(0, true);
			SystemManager.getInstance().setXTVControl(pvrControl);
			ServiceSelector serSel = new ServiceSelector();
			serList = serSel.getServiceList();
			try {
				recordHelper.registerRecordListener(this, this);
				TestLog.info("Registered Record Listener");
				streamManager.registerListener(
						StreamListener.STREAM_STATE_LISTENER, this);
				TestLog.info("Registered STREAM_STATE_LISTENER");
			} catch (InvalidParameterException e1) {
				TestLog.info("[XTVRecordTestcase8][init()]"
						+ "caught InvalidParameterException " + e1.getMessage() + e1.getMessageId());
				e1.printStackTrace();
			}
			TestLog.info("serviceList size is : " + serList.size());
			indexOfService = serList.findService(ParameterExtractor
					.getIntParamValue(tcp, "Service1"));
			service = (Service) serList.elementAt(indexOfService);
			serSel.tuneToChannel(ParameterExtractor // Tune to a channel
					.getIntParamValue(tcp, "Service1"));
			int channelNumber = serSel.getCurrentChannelNumber();
			TestLog.info("The tuned service is " + channelNumber);
			stall(80000);
		} catch (NoSuchElementException e) {
			TestLog.info("[XTVRecordTestcase8][Init] caught NoSuchElementException "
					 + e.getMessage());
			isOperationSucess = false;
		} catch (ServiceNotFoundException e) {
			TestLog.info("[XTVRecordTestcase8][Init] caught ServiceNotFoundException "
					 + e.getMessage() + e.getMessageId());
			isOperationSucess = false;
		} catch (StreamException e) {
			TestLog.info("[XTVRecordTestcase8][Init] caught StreamException "
					 + e.getMessage() + e.getMessageId());
			isOperationSucess = false;
		} catch (FeatureNotSupportedException e) {
			TestLog.info("[XTVRecordTestcase8][Init] caught FeatureNotSupportedException "
					 + e.getMessage());
			isOperationSucess = false;
		} catch (InvalidParameterException e) {
			TestLog.info("[XTVRecordTestcase8][Init] caught InvalidParameterException "
					 + e.getMessage() + e.getMessageId());
			isOperationSucess = false;
		} catch (PersistentStoreException e) {
			TestLog.info("[XTVRecordTestcase8][Init] caught  PersistentStoreException "
					+ e.getMessage());
			isOperationSucess = false;
		} catch (IllegalArgumentException e) {
			TestLog.info("[XTVRecordTestcase8][Init] caught  IllegalArgumentException "
					+ e.getMessage());
			isOperationSucess = false;
			e.printStackTrace();
		} catch (InvalidLocatorException e) {
			TestLog.info("[XTVRecordTestcase8][Init] caught  InvalidLocatorException  "
					 + e.getMessage() + e.getMessageId());
			isOperationSucess = false;
			e.printStackTrace();
		} catch (Exception e) {
			TestLog.info("[XTVRecordTestcase8][Init] caught   exception"
					+ e.getMessage());
			isOperationSucess = false;
			e.printStackTrace();
		}

		if (isOperationSucess)
			return true;
		else
			return false;

	}

	public void recordTimeDone() {
		XTVEvent xtvEvent = null;
		XTVEventList xtvEventList = null;
		TestLog.info(" [XTVRecordTestcase8][recordTimeDone()] Done waiting ");
		TestLog.info(" [XTVRecordTestcase8][recordTimeDone()] Getting xtv Event List ");
		try {
			/* get all xtv event list to check if more than 1 event is there */
			xtvEventList = recordHelper
					.getXTVEventListForType(XTVFilterType.RECORD
							| XTVFilterType.RECORDING | XTVFilterType.BOOKED);

			if (null == xtvEventList) {
				TestLog.info(" [XTVRecordTestcase8][recordTimeDone()] Getting xtv Event List returned NULL , FAIL");
				setResult(FAIL);
			} else if (xtvEventList.size() < 1) {
				TestLog.info(" [XTVRecordTestcase8][recordTimeDone()] Got xtv Event List size < 1 FAIL "
						+ xtvEventList.size());
				setResult(FAIL);
			} else {
				TestLog.info(" [XTVRecordTestcase8][recordTimeDone()] Getting xtv list for testing filter "
						+ XTVFilterType.RECORDED_ON_DISK);
				/* get only checking list filter for xtv event list */
				xtvEventList = recordHelper
						.getXTVEventListForType(XTVFilterType.RECORDED_ON_DISK);

				if (null == xtvEventList) {
					TestLog.info(" [XTVRecordTestcase8][recordTimeDone()] Getting xtv Event List returned NULL ");
					setResult(FAIL);
				} else {
					if (xtvEventList.size() < 1) {
						TestLog.info(" [XTVRecordTestcase8][recordTimeDone()] List size is zero, hence terminating test");
						setResult(FAIL);
					}

					else {
						TestLog.info(" [XTVRecordTestcase8][recordTimeDone()] Got xtv Event List for expected filter size "
								+ xtvEventList.size());
						/* Check if got event is expected event */
						xtvEvent = (XTVEvent) xtvEventList.elementAt(1);

						if (RecordStatus.FULLY_RECORDED == xtvEvent
								.getEventRecordStatus()) {

							isFullyRecorded = true;
						} else {
							TestLog.info(" [XTVRecordTestcase8][recordTimeDone()] Xtv event type got not expected type, got type "
									+ xtvEvent.getEventRecordStatus());
							setResult(FAIL);
						}

					}
				}

			}
		} catch (InvalidParameterException e) {
			TestLog.info(" [XTVRecordTestcase8][recordTimeDone()] Exception Caught:InvalidParameterException " + e.getMessage() + e.getMessageId());
			setResult(FAIL);
		} catch (BookingException e) {
			TestLog.info(" [XTVRecordTestcase8][recordTimeDone()] Exception Caught: BookingException" + e.getMessage() + e.getMessageId());
			setResult(FAIL);
		}

		doneTestWithNotifications = true;
	}

	public void execute() {
		Event event_recording = null;
		Event event = null;
		Event eventOne = null;
		Event eventThree = null;
		Event eventTwo = null;
		DVBEventList eventList = null;
		PVRControlImpl pvrControl = new PVRControlImpl();
		int endGuardTime = 0;

		try {

			TestLog.info(" [XTVRecordTestcase8][execute()] called ");

			DVBEventFilter eventFilter = (DVBEventFilter) DVBEventFilter
					.getDVBEventFilter();
			eventFilter.setEventFilterStartTime(EPGTime.getUTCCurrentTime());
			eventFilter.setEventFilterMaxEvent(6); /*
													 * To Do one full recording
													 * & 4 future recordings
													 */
			eventList = (DVBEventList) service.getServiceEventList(eventFilter);
			TestLog.info(" [XTVRecordTestcase8][execute()] Size of Event List is = "
					+ eventList.size());

			if (eventList.size() >= 6) {
				/* Record full event */
				event_recording = (Event) eventList.elementAt(1);
				recordHelper.addXTVBooking(event_recording,
						BookingType.SCHEDULER_RECORD);

				/*
				 * Record future recording, to make sure the list is getting
				 * only asked filter
				 */
				event = (Event) eventList.elementAt(2);
				recordHelper.addXTVBooking(event, BookingType.SCHEDULER_RECORD);

				eventOne = (Event) eventList.elementAt(3);
				recordHelper.addXTVBooking(eventOne,
						BookingType.SCHEDULER_RECORD);

				eventTwo = (Event) eventList.elementAt(4);
				recordHelper.addXTVBooking(eventTwo,
						BookingType.SCHEDULER_RECORD);

				eventThree = (Event) eventList.elementAt(5);
				recordHelper.addXTVBooking(eventThree,
						BookingType.SCHEDULER_RECORD);

				/*
				 * wait for end of event to complete recording and check the
				 * list
				 */
				TestLog.info("To complete recording waitng for seconds "
						+ ((event_recording.getEventDuration() / 1000) - (EPGTime
								.getUTCCurrentTime() - event_recording
								.getEventStartTime())));

				int time = event_recording.getEventDuration()
						+ event.getEventDuration()
						+ eventOne.getEventDuration()
						+ eventTwo.getEventDuration();
				endGuardTime = pvrControl.getRecordGuardTime(1); /*
																 * 1 to get end
																 * guard time
																 */

				timer.schedule(recordTimerTask, time);

				stall(event_recording.getEventDuration()
						+ event.getEventDuration()
						+ eventOne.getEventDuration()
						+ eventTwo.getEventDuration() + (5 * 60 * 1000));
				recordTimerTask.run();
				TestLog.info("called run() method");

			} else {
				TestLog.info(" [XTVRecordTestcase8][execute()] Size of Event List is < 6 so cannot continue test, FAIL ");
				setResult(FAIL);
			}

		} catch (InvalidParameterException e) {
			TestLog.info(" [XTVRecordTestcase8][execute()] Exception Caught:InvalidParameterException " + e.getMessage() + e.getMessageId());
			setResult(FAIL);
		} catch (NoSuchElementException e) {
			TestLog.info(" [XTVRecordTestcase8][execute()] Exception Caught:NoSuchElementException " + e.getMessage());
			setResult(FAIL);
		} catch (InvalidEventFilterException e) {
			TestLog.info(" [XTVRecordTestcase8][execute()] Exception Caught:InvalidEventFilterException "
					 + e.getMessage() + e.getMessageId());
			setResult(FAIL);
		} catch (BookingException e) {
			TestLog.info(" [XTVRecordTestcase8][execute()] Exception Caught: BookingException"
					 + e.getMessage() + e.getMessageId());
			setResult(FAIL);

		} catch (InvalidServiceException e) {
			TestLog.info(" [XTVRecordTestcase8][execute()] InvalidServiceException Caught:"
					 + e.getMessage() + e.getMessageId());
			setResult(FAIL);
			e.printStackTrace();
		} catch (ConflictException e) {
			TestLog.info(" [XTVRecordTestcase8][execute()] ConflictException Caught:"
					 + e.getMessage() + e.getMessageId());
			setResult(FAIL);
			e.printStackTrace();
		} catch (Exception e) {
			TestLog.info(" [XTVRecordTestcase8][execute()] Exception Caught:"
					+ e.getMessage());
			setResult(FAIL);
			e.printStackTrace();
		}

	}

	public void xtvEventNotification(EventLocator eventLocator, int type,
			int eventPropertyType) {

		/*
		 * This notification happens when an event is booked for recording other
		 * than tuned channel
		 */

		TestLog.info(" [XTVRecordTestcase8][XTVEventNotification] Received notification type "
				+ type);

		/* Need not consider this callback in this testcase scenario */
	}

	public void recordNotification(EventLocator eventLocator, int type,
			int reason) {

		/*
		 * This notification happens when an watching (tuned service) event is
		 * booked for recording
		 */
		TestLog.info(" [XTVRecordTestcase8][recordNotification] Received notification type "
				+ type);
	}

	public void unInit() {
		TestLog.info(" Inside uninit XTVRecordTestcase8... ");
		if (isFullyRecorded) {
			setResult(PASS);
		}

		try {
			recordHelper.deRegisterRecordListener(this, this);

			if (false == doneTestWithNotifications) {
				TestLog.info(" [XTVRecordTestcase8][unInit()] Notification not received");
				setResult(FAIL);
			}

		} catch (InvalidParameterException e) {
			TestLog.info(" [XTVRecordTestcase8][unInit()] Exception Caught:InvalidParameterException " + e.getMessage() + e.getMessageId());
		}
		return;
	}

	/**
	 * The Class RecordTimerTask.
	 */
	private class RecordTimerTask extends TimerTask {

		/*
		 * (non-Javadoc)
		 * 
		 * @see java.util.TimerTask#run()
		 */
		private XTVRecordTestcase8 toCallObject = null;

		public RecordTimerTask(XTVRecordTestcase8 cbObject) {
			toCallObject = cbObject;
		}

		public void run() {
			{
				toCallObject.recordTimeDone();
			}
		}
	}

	public void streamStateChanged(int streamType, int newState) {
		TestLog.info("Callback for streamstateChanged");
		TestLog.info("StreamType : " + streamType + "and NewState : "
				+ newState);
		if ((newState == StreamStateListener.STREAM_STARTED)
				&& (streamType == StreamType.LIVE)) {
		}
		TestLog.info("[XTVRecordTestcase8][StreamStateChanged]"
				+ "Live Started");

	}
}

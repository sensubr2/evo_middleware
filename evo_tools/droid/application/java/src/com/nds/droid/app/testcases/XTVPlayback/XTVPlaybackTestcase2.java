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
 *  Task/Module Name   				: XTVPlayback
 *  File Name               		: XTVPlaybackTestcase2 
 *  Author                  		: heerawanthik
 *
 *****************************************************************************/

package com.nds.droid.app.testcases.XTVPlayback;

import java.util.Vector;

import com.nds.core.vod.Stream;
import com.nds.droid.app.helper.EventListHelper;
import com.nds.droid.app.helper.MessageDetails;
import com.nds.droid.app.helper.ParameterExtractor;
import com.nds.droid.app.helper.RecordHelper;
import com.nds.droid.app.helper.ServiceSelector;
import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;
import com.nds.epg.appbase.EPGTime;
import com.nds.epg.appbase.InvalidLocatorException;
import com.nds.epg.appbase.InvalidParameterException;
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
import com.nds.epg.si.service.ServiceNotFoundException;
import com.nds.epg.stream.StreamException;
import com.nds.epg.xtvsi.BookingException;
import com.nds.epg.xtvsi.BookingType;
import com.nds.epg.xtvsi.CancelOption;
import com.nds.epg.xtvsi.RecordListener;
import com.nds.epg.xtvsi.RecordNotificationType;
import com.nds.epg.xtvsi.RecordStatus;
import com.nds.epg.xtvsi.XTVEvent;
import com.nds.epg.xtvsi.XTVEventListener;
import com.nds.epg.xtvsi.XTVEventLocator;
import com.nds.epg.xtvsi.XTVEventNotificationType;
import com.nds.epg.xtvsi.XTVManager;
import com.nds.epg.xtvsi.rcm.ConflictException;
import com.nds.epg.stream.PlaybackConfig;
import com.nds.epg.stream.StreamListener;
import com.nds.epg.stream.StreamManager;
import com.nds.epg.stream.StreamStateListener;
import com.nds.epg.stream.StreamType;

/* Append recording and play back
 * 
 * STEPS
 * Delete all records
 * Tune to a channel and Start a recording
 * Stop the recording within ten seconds
 * Start the recording of same event again
 * Playback the event
 * 
 * 
 * */

public class XTVPlaybackTestcase2 extends TestCase implements RecordListener,
		XTVEventListener, MonitorSITableStatusListener, StreamStateListener {

	TestCaseParam tcp = null;
	ServiceList serList = null;
	private Service service = null;
	int indexOfService = 0;
	boolean notificationRecieved = false;
	boolean recordingStarted = false;
	XTVEvent xtvEvent = null;
	RecordHelper recordHelper = null;
	Event event;
	private boolean gotEITPF;
	private boolean isStopped = false;
	int flag = 0;
	boolean recordingStopped = false;
	private PlaybackConfig playBackConfig;
	boolean isPlayback = false;
	private EventListHelper eventListHelper = new EventListHelper();

	public boolean init(String id, TestCaseParam param) {

		this.tcp = param;
		TestLog.info(" [XTVPlaybackTestcase2][init] Inside init... ");

		try {

			recordHelper = new RecordHelper();
			recordHelper.registerRecordListener(this, this);
			recordHelper.deleteAllRecords();

			ServiceSelector serviceSelector = new ServiceSelector();
			serList = serviceSelector.getServiceList();
			indexOfService = serList.findService(ParameterExtractor
					.getIntParamValue(tcp, "Service1"));
			service = (Service) serList.elementAt(indexOfService);
			SIManager.getInstance().monitorSITableStatus( // Tune to a channel
															// and book
															// recording
					SIManager.EIT_PF_TABLE_ID_MASK, this);

			serviceSelector.tuneToChannelByIndex(indexOfService);

			stall(EventListHelper.WAIT_FOR_CHANGE);
			TestLog.info(" [XTVPlaybackTestcase2][init()] Service name = "
					+ service.getServiceName());
			stall(30000);

		} catch (InvalidLocatorException e) {
			TestLog.info("[XTVPlaybackTestcase2][init()]InvalidLocatorException");
			e.printStackTrace();
		} catch (StreamException e) {
			TestLog.info("[XTVPlaybackTestcase2][init()]StreamException");
			e.printStackTrace();
		} catch (IllegalArgumentException e) {
			TestLog.info("[XTVPlaybackTestcase2][init()]IllegalArgumentException");
		} catch (ServiceNotFoundException e) {
			TestLog.info(" [XTVPlaybackTestcase2][init()] Exception Caught:ServiceNotFoundException ");
		} catch (InvalidServiceException e) {
			TestLog.info(" [XTVPlaybackTestcase2][init()] Exception Caught:InvalidServiceException ");
		} catch (InvalidParameterException e) {
			TestLog.info(" [XTVPlaybackTestcase2][init()] Exception Caught:InvalidParameterException ");
		} catch (BookingException e) {
			TestLog.info(" [XTVPlaybackTestcase2][init()] Exception Caught:BookingException ");
		} catch (Exception e) {
			TestLog.info(" [XTVPlaybackTestcase2][init()] Exception Caught:"
					+ e.getMessage());
			setResult(FAIL);
		}
		return true;
	}

	public void execute() {

		/* Stopping the recording */
		TestLog.info(" [XTVPlaybackTestcase2][execute()] called ");

		TestLog.info(" [XTVPlaybackTestcase2][execute()] Stopping the recording");
		if (recordingStarted == true) {
			try {
				XTVManager.getInstance().cancelXTVEvent(
						xtvEvent.getEventLocator(),
						CancelOption.USER_RECORD_SUSPEND);
				stall(60000); /* wait for notificaiton */
			} catch (InvalidParameterException e) {
				TestLog.info(" [XTVPlaybackTestcase2][execute()] Exception Caught:InvalidParameterException ");
				setResult(FAIL);
			} catch (BookingException e) {
				TestLog.info(" [XTVPlaybackTestcase2][execute()] Exception Caught: BookingException");
				setResult(FAIL);

			}
		} else {

		}
		stall(60000); /* wait for notificaiton */

	}

	public void recordNotification(EventLocator eventLocator, int type,
			int reason) {

		/*
		 * This notification happens when an watching (tuned service) event is
		 * booked for recording
		 */
		TestLog.info(" [XTVPlaybackTestcase2][recordNotification()] Received notification type "
				+ type);

		if (!notificationRecieved) {
			switch (type) {
			case RecordNotificationType.RECORD_STARTED:
				TestLog.info(" [XTVPlaybackTestcase2][recordNotification()] Record Started ");
				recordingStarted = true;

				if (flag == 1) // Initially flag will be set to 0, goes to
								// execute block
				{
					stall(300000); /* rec for few mins */
					try {
						recordHelper.deRegisterRecordListener(this, null);
					} catch (InvalidParameterException e) {
						TestLog.info("InvalidParameterException in recordNotification "
								+ e.getMessageId());
					}
					playRecording(); // Go to function for playing back the
										// recording

				}

				break;
			case RecordNotificationType.RECORD_STOPED:
				TestLog.info("[XTVPlaybackTestcase2][recordNotification()] In record stopped");
				stall(60000); /* stop for a min */
				notificationRecieved = false;
				try {
					isStopped = true;
					recordHelper = new RecordHelper();
					recordHelper.registerRecordListener(this, this);
					ServiceSelector serviceSelector = new ServiceSelector();
					serList = serviceSelector.getServiceList();
					indexOfService = serList.findService(ParameterExtractor
							.getIntParamValue(tcp, "Service1"));
					service = (Service) serList.elementAt(indexOfService);
					SIManager.getInstance().monitorSITableStatus(
							SIManager.EIT_PF_TABLE_ID_MASK, this); // Tune and
																	// record
																	// the same
																	// event
																	// again

					serviceSelector.tuneToChannel(ParameterExtractor
							.getIntParamValue(tcp, "Service1"));
					TestLog.info(" [XTVPlaybackTestcase2][recordNotification()] Service name = "
							+ service.getServiceName());
					stall(EventListHelper.WAIT_FOR_CHANGE);

					/* Max wait time for notification 20 seconds */
					stall(20000);

				} catch (InvalidLocatorException e) {
					TestLog.info("[XTVPlaybackTestcase2][recordNotification()]InvalidLocatorException");
					e.printStackTrace();
				} catch (StreamException e) {
					TestLog.info("[XTVPlaybackTestcase2][recordNotification()]StreamException");
					e.printStackTrace();
				} catch (IllegalArgumentException e) {
					TestLog.info("[XTVPlaybackTestcase2][recordNotification()]IllegalArgumentException");
				} catch (ServiceNotFoundException e) {
					TestLog.info(" [XTVPlaybackTestcase2][recordNotification()] Exception Caught:ServiceNotFoundException ");
				} catch (InvalidServiceException e) {
					TestLog.info(" [XTVPlaybackTestcase2][recordNotification()] Exception Caught:InvalidServiceException ");
				} catch (InvalidParameterException e) {
					TestLog.info(" [XTVPlaybackTestcase2][recordNotification()] Exception Caught:InvalidParameterException ");
				} catch (Exception e) {
					TestLog.info(" [XTVPlaybackTestcase2][recordNotification()] Exception Caught:"
							+ e.getMessage());
					setResult(FAIL);
				}
			default:
				TestLog.info(" [XTVPlaybackTestcase2][recordNotification()] Notification not expected =  "
						+ type);
				break;
			}

		} else {
			TestLog.info(" [XTVPlaybackTestcase2][recordNotification()] stop notification already received so ignore");
		}

	}

	public void playRecording() {

		// Playback the recording

		if (xtvEvent == null) {
			xtvEvent = eventListHelper.getCurrentRecordedEvent();
		}
		playBackConfig = PlaybackConfig.getPlaybackConfig();
		playBackConfig.setPosition(PlaybackConfig.PLAYBACK_OFFSET_START);
		TestLog.info("playbk code");
		stall(300000);
		try {
			StreamManager.getInstance().registerListener(
					StreamListener.STREAM_STATE_LISTENER, this);
			TestLog.info("Registered STREAM_STATE_LISTENER");
			StreamManager.getInstance().playback(
					(XTVEventLocator) xtvEvent.getEventLocator(),
					playBackConfig);
			stall(60000);

		} catch (InvalidParameterException e) {
			TestLog.info("[XTVPlaybackTestcase2][playRecording()]InvalidParameterException"
					+ e.getMessageId());
			e.printStackTrace();
		} catch (StreamException e) {
			TestLog.info("[XTVPlaybackTestcase2][playRecording()]StreamException"
					+ e.getMessageId());
			e.printStackTrace();
		} catch (Exception e) {
			TestLog.info("[XTVPlaybackTestcase2][playRecording()]Geneal Exception"
					+ e.getMessage());
		}
	}

	public void xtvEventNotification(EventLocator eventLocator, int type,
			int eventPropertyType) {

		/*
		 * This notification happens when an event is booked for recording other
		 * than tuned channel
		 */

		TestLog.info(" [XTVPlaybackTestcase2][XTVEventNotification()] Received notification type "
				+ type);
		if (notificationRecieved) {
			return;
		}
		try {
			if (type == XTVEventNotificationType.BOOKED) {
				TestLog.info(" [XTVPlaybackTestcase2][XTVEventNotification()] Recording booked ");
			}

			else {
				TestLog.info(" [XTVPlaybackTestcase2][XTVEventNotification()] Record not booked again");
				setResult(FAIL);
			}
		} catch (Exception e) {
			TestLog.info(" [XTVPlaybackTestcase2][XTVEventNotification()] Exception Caught: Exception"
					+ e.getMessage());
			setResult(FAIL);
		}
		/* Need not consider this callback in this testcase scenario */
	}

	public void unInit() {
		TestLog.info("[XTVPlaybackTestcase2][unInit] Inside uninit... ");

		try {
			if (!notificationRecieved) {
				TestLog.info(" [XTVPlaybackTestcase2][unInit] No notification Recieved ");
				setResult(FAIL);
			}
			if (isPlayback) {
				setResult(PASS);
			}

			recordHelper.deRegisterRecordListener(this, this);
			recordHelper.deleteAllRecords();
		} catch (InvalidParameterException e) {
			TestLog.info(" [XTVPlaybackTestcase2][unInit()] Exception Caught:InvalidParameterException ");
		} catch (BookingException e) {
			TestLog.info(" [XTVPlaybackTestcase2][unInit()] Exception Caught:BookingException ");
		}
		stall(60000);
		return;
	}

	public void siTableAquired(int tableId, Vector obj) {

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

				eventFilter
						.setEventFilterStartTime(EPGTime.getUTCCurrentTime());
				eventFilter.setEventFilterDuration(6 * 60 * 60);
				DVBEventList eventList = (DVBEventList) service
						.getServiceEventList(eventFilter);
				TestLog.info(" [XTVPlaybackTestcase2][execute()] Size of Event List is = "
						+ eventList.size());
				event = (Event) eventList.elementAt(0);
				TestLog.info(" [XTVPlaybackTestcase2][execute()] Event name = "
						+ event.getEventName());
				recordHelper.addXTVBooking(event, BookingType.SCHEDULER_RECORD);
				xtvEvent = (XTVEvent) XTVManager.getInstance().getXTVEvent(
						recordHelper.currLoc);

				if (null != xtvEvent) {
					TestLog.info(" [XTVPlaybackTestcase2][execute()] XTV Event for booked program");
					if (isStopped) {
						flag = 1;
					}
				}
				/* Max wait time for notification 30 seconds */
				stall(30000);

			} catch (InvalidParameterException e) {
				TestLog.info("[XTVPlaybackTestcase2][execute()] Err: InvalidParameterException"
						+ e.getMessage() + e.getMessageId());
				setResult(FAIL);

			} catch (InvalidServiceException e) {
				TestLog.info("[XTVPlaybackTestcase2] [execute()] Err: InvalidServiceException"
						+ e.getMessage() + e.getMessageId());
				setResult(FAIL);

			} catch (InvalidEventFilterException e) {
				TestLog.info("[XTVPlaybackTestcase2] [execute()] Err: InvalidEventFilterException"
						+ e.getMessage() + e.getMessageId());
				setResult(FAIL);

			} catch (BookingException e) {
				TestLog.info("[XTVPlaybackTestcase2] [execute()]Err: BookingException"
						+ e.getMessage() + e.getMessageId());
				setResult(FAIL);

			} catch (ConflictException e) {
				TestLog.info("[XTVPlaybackTestcase2] [execute()] Err: ConflictException"
						+ e.getMessage() + e.getMessageId());
				setResult(FAIL);

			} catch (InvalidLocatorException e) {
				TestLog.info("[XTVPlaybackTestcase2] [execute()] Err: InvalidLocatorException"
						+ e.getMessage() + e.getMessageId());
				setResult(FAIL);
			}
		} else {
			TestLog.info("Failed to get EITPF");
		}
	}

	public void streamStateChanged(int streamType, int newState) {
		TestLog.info("Callback for streamstateChanged");
		TestLog.info("StreamType : " + streamType + "and NewState : "
				+ newState);
		if ((newState == StreamStateListener.STREAM_STARTED)
				&& (streamType == StreamType.PLAYBACK)) {
			notificationRecieved = true;
			TestLog.info("[XTVPlaybackTestcase2][StreamStateChanged]"
					+ "Playback Started");
			isPlayback = true; // Set it to true, stating test case pass

		}

	}

}

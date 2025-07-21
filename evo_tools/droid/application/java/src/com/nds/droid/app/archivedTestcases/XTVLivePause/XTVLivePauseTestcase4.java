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
 *  Task/Module Name   				: XTVLivePause
 *  File Name               		: XTVLivePauseTestcase4 
 *  Author                  		: vinayvi
 *
 *****************************************************************************/

package com.nds.droid.app.testcases.XTVLivePause;

import java.util.NoSuchElementException;
import java.util.Timer;
import java.util.TimerTask;
import com.nds.core.FeatureNotSupportedException;
import com.nds.core.media.Stream;
import com.nds.droid.app.helper.EventListHelper;
import com.nds.droid.app.helper.ParameterExtractor;
import com.nds.droid.app.helper.RecordHelper;
import com.nds.droid.app.helper.ServiceSelector;
import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;
import com.nds.epg.appbase.EPGTime;
import com.nds.epg.appbase.InvalidParameterException;
import com.nds.epg.si.event.DVBEventFilter;
import com.nds.epg.si.event.DVBEventList;
import com.nds.epg.si.event.Event;
import com.nds.epg.si.event.EventList;
import com.nds.epg.si.event.EventLocator;
import com.nds.epg.si.event.InvalidEventFilterException;
import com.nds.epg.si.service.InvalidServiceException;
import com.nds.epg.si.service.Service;
import com.nds.epg.si.service.ServiceList;
import com.nds.epg.si.service.ServiceNotFoundException;
import com.nds.epg.stream.StreamException;
import com.nds.epg.stream.StreamListener;
import com.nds.epg.stream.StreamManager;
import com.nds.epg.stream.StreamRBListener;
import com.nds.epg.stream.StreamStateListener;
import com.nds.epg.stream.StreamType;
import com.nds.epg.system.PVRControl;
import com.nds.epg.system.SystemManager;
import com.nds.epg.system.persistentstore.PersistentStoreException;
import com.nds.epg.xtvsi.BookingException;
import com.nds.epg.xtvsi.BookingType;
import com.nds.epg.xtvsi.RecordStatus;
import com.nds.epg.xtvsi.XTVEvent;
import com.nds.epg.xtvsi.XTVEventList;
import com.nds.epg.xtvsi.XTVEventLocator;
import com.nds.epg.xtvsi.XTVFilterType;
import com.nds.epg.xtvsi.XTVManager;

/*Test case description: Live Pause, save alternate events
 * 
 * STEPS
 *Set RB Depth to 30 and tune to a channel 
 *Pause and wait for several minutes
 *Save the event from review buffer
 *Test case passes on event being fully recorded 
 * 
 * */

public class XTVLivePauseTestcase4 extends TestCase implements
		StreamStateListener, StreamRBListener {

	RecordHelper recordHelper = null;
	ServiceList serList = null;
	Stream stream = null;
	TestCaseParam tcp = null;
	int indexOfService;
	private Service service = null;
	PVRControl pvrControl = null;
	boolean isOperationSucess = true;
	StreamManager streamManager = null;
	boolean liveStarted = false;
	int count = 0;
	XTVEvent xtvEvent = null;
	boolean eventInRB = false;
	public boolean rbStopped = false;
	private Timer timer = null;
	private RecordTimerTask recordTimerTask;
	DVBEventList eventList = null;
	Event event = null;
	Event eventOne = null;
	private EventList list;
	public EventLocator eventLocator1 = null;
	public EventLocator eventLocator2 = null;
	boolean testcasepass = false;

	public boolean init(String sequenceId, TestCaseParam param) {
		TestLog.info("[XTVLivePauseTestcase4][Init] called");
		this.tcp = param;
		streamManager = StreamManager.getInstance();
		try {
			pvrControl = SystemManager.getInstance().getXTVControl();
			streamManager = StreamManager.getInstance();
			recordHelper = new RecordHelper();
			recordHelper.deleteAllRecords();
			// set RB depth == 30
			pvrControl.setRBDuration(30, true);
			SystemManager.getInstance().setXTVControl(pvrControl);
			TestLog.info("The RB is set to---->" + pvrControl.getRBDuration());
			timer = new Timer();
			recordTimerTask = new RecordTimerTask(this);
			ServiceSelector serSel = new ServiceSelector();
			serList = serSel.getServiceList();
			try {
				streamManager.registerListener(StreamListener.STREAM_STATE_LISTENER, this);
				TestLog.info("Registered STREAM_STATE_LISTENER");
				streamManager.registerListener(StreamRBListener.RB_LISTENER, this);
				TestLog.info("[XTVLivePauseTestcase4][int()]"
						+ "Registered StreamRBListener");
			} catch (InvalidParameterException e1) {
				TestLog.info("[XTVLivePauseTestcase4][init()]"
						+ "caught InvalidParameterException " + e1.getMessageId());
				e1.printStackTrace();
			}
			TestLog.info("serviceList size is : " + serList.size());
			serList = serSel.getServiceList();
			indexOfService = serList.findService(ParameterExtractor
					.getIntParamValue(tcp, "Service1"));
			service = (Service) serList.elementAt(indexOfService);
			serSel.tuneToChannel(ParameterExtractor // Tune to a channel, Goes
													// to StreamStateChanged for
													// LIVE
					.getIntParamValue(tcp, "Service1"));
			int channelNumber = serSel.getCurrentChannelNumber();
			TestLog.info("The tuned service is " + channelNumber);
			stall(80000);
		} catch (NoSuchElementException e) {
			TestLog.info("[XTVLivePauseTestcase4][Init] caught NoSuchElementException "
					+ e.getMessage());
			isOperationSucess = false;
		} catch (ServiceNotFoundException e) {
			TestLog.info("[XTVLivePauseTestcase4][Init] caught ServiceNotFoundException "
					+ e.getMessage() + e.getMessageId());
			isOperationSucess = false;
		} catch (StreamException e) {
			TestLog.info("[XTVLivePauseTestcase4][Init] caught StreamException "
					+ e.getMessageId() + e.getMessageId());
			isOperationSucess = false;
		} catch (FeatureNotSupportedException e) {
			TestLog.info("[XTVLivePauseTestcase4][Init] caught FeatureNotSupportedException "
					+ e.getMessage());
			isOperationSucess = false;
		} catch (InvalidParameterException e) {
			TestLog.info("[XTVLivePauseTestcase4][Init] caught InvalidParameterException "
					+ e.getMessage() + e.getMessageId());
			isOperationSucess = false;
		} catch (PersistentStoreException e) {
			TestLog.info("[XTVLivePauseTestcase4][Init] caught  PersistentStoreException "
					+ e.getMessage());
			isOperationSucess = false;
		} catch (Exception e) {
			TestLog.info("[XTVLivePauseTestcase4][Init] caught   exception"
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

		XTVEventList xtvEventList = null;
		TestLog.info("inside recordTimeDone()");
		TestLog.info("[XTVLivePauseTestcase4][recordTimeDone]  rb is stopped"
				+ rbStopped);
		if (true) {
			try {

				TestLog.info("is event in RB depth which are unsaved?"
						+ streamManager.getStream().isRBEventsUnsaved());
				eventLocator1 = streamManager.getStream().getCurrentEvent();
				TestLog.info("Event locator of ev1" + eventLocator1);
				EventLocator locXTV = XTVManager.getInstance()
						.saveRBRecordinging(eventLocator1); // Save from review buffer
				xtvEventList = recordHelper
						.getXTVEventListForType(XTVFilterType.RECORDED_ON_DISK);
				TestLog.info("XTV Event List Size for recorded on disk is "
						+ xtvEventList.size());
				if (xtvEventList.size() > 0) {
					xtvEvent = (XTVEvent) xtvEventList.elementAt(0);
					if (RecordStatus.FULLY_RECORDED == xtvEvent
							.getEventRecordStatus()) // Check if fully recorded
					{

						testcasepass = true;
					}
				}

			} catch (InvalidParameterException e) {
				TestLog.info("[XTVLivePauseTestcase4][recordTimeDOne] caught  InvalidParameteException"
						+ e.getMessageId());
				e.printStackTrace();
			} catch (BookingException e) {
				TestLog.info("[XTVLivePauseTestcase4][recordTimeDOne] caught Booking Exception"
						+ e.getMessageId());
				e.printStackTrace();
			} catch (Exception e) {
				TestLog.info("[XTVLivePauseTestcase4][recordTimeDOne] caught Exception" + e.getMessage());
				e.printStackTrace();
			}
		}
	}

	public void execute() {
		TestLog.info("[XTVLivePauseTestcase4][exceute()]called");
		if (liveStarted) {
			try {
				streamManager.getStream().setSpeed(0); // Pause
				TestLog.info("[XTVLivePauseTestcase4][execute] called LivePause on the stream");
				stall(5 * 10 * 1000);
			} catch (InvalidParameterException e) {
				TestLog.info("[XTVLivePauseTestcase4][execute]caught InvalidParameterException with message ID"
						+ e.getMessageId());
				e.printStackTrace();
			} catch (StreamException e) {
				TestLog.info("[XTVLivePauseTestcase4][execute]caught StreamException with message ID"
						+ e.getMessageId());
				e.printStackTrace();
			}
		}
	}

	public void unInit() {
		TestLog.info("[XTVLivePauseTestcase4][uninit()]called");
		if (testcasepass) {
			setResult(PASS);
		}
		if (getResult() == 0) {
			TestLog.info("[XTVLivePauseTestcase4][uninit]passed");
		} else {
			TestLog.info("failed");

		}
	}

	public void streamStateChanged(int streamType, int newState) {
		TestLog.info("Callback for streamstateChanged");
		TestLog.info("StreamType : " + streamType + "and NewState : "
				+ newState);
		if (streamType == StreamType.LIVE
				&& newState == StreamStateListener.STREAM_STARTED) {
			TestLog.info("[XTVLivePauseTestcase4][streamStateChanged]Live Started");

			liveStarted = true;
			TestLog.info("live Started-->" + liveStarted);
			stall(20000);
		}
		if (streamType == StreamType.RB_PLAYBACK
				&& newState == StreamStateListener.STREAM_STARTED) {
			TestLog.info("rb palyback");
			try {
				TestLog.info("is event in rb ?"
						+ streamManager.getStream().isInReviewBufferDepth());
			} catch (StreamException e1) {
				TestLog.info("[XTVLivePauseTestcase4][streamStateChanged] caught Stream Exception" + e1.getMessageId());
				e1.printStackTrace();
			}
			try {
				list = EventListHelper.generateEventList();
				event = (Event) list.elementAt(1);
				eventOne = (Event) list.elementAt(3);

				TestLog.info("event loct of ev1 " + eventLocator1);
				XTVLivePauseTestcase4 XTVLivePauseTestcase4 = new XTVLivePauseTestcase4();
				XTVLivePauseTestcase4.waitFunc();

				timer.schedule(recordTimerTask, 30 * 60 * 1000);
				long timeWait = recordTimerTask.scheduledExecutionTime();
				TestLog.info("The wait time in milli second " + timeWait);
				stall(35 * 60 * 1000);
			} catch (Exception e) {
				TestLog.info("[XTVLivePauseTestcase4][streamStateChanged] caught Exception" + e.getMessage());
				e.printStackTrace();
			}
		}

	}

	public void rbStateChanged(int newState) {

		TestLog.info("[XTVLivePauseTestcase4][rbStateChanged] ");
		if (newState == StreamRBListener.RB_STARTED) {
			TestLog.info("[XTVLivePauseTestcase4][rbStateChanged]"
					+ "Rb started on the tuned channel");

		}
		if (newState == StreamRBListener.RB_STOPPED) {
			rbStopped = true;
			TestLog.info("rb stopped-+-+" + rbStopped);

		}

	}

	public void waitFunc() {
		TestLog.info("Inside waitFunc ");
		stall(10 * 60 * 1000);
		return;
	}

	private class RecordTimerTask extends TimerTask {

		/*
		 * (non-Javadoc)
		 * 
		 * @see java.util.TimerTask#run()
		 */
		private XTVLivePauseTestcase4 toCallObject = null;

		public RecordTimerTask(XTVLivePauseTestcase4 cbObject) {
			toCallObject = cbObject;
		}

		public void run() {
			{
				toCallObject.recordTimeDone();
			}
		}
	}

}

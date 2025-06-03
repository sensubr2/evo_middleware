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
 *  File Name               		: XTVLivePauseTestcase2 
 *  Author                  		: vinayvi
 *
 *****************************************************************************/

package com.nds.droid.app.testcases.XTVLivePause;

import java.util.NoSuchElementException;

import com.nds.core.FeatureNotSupportedException;
import com.nds.core.epg.si.event.DVBEventImpl;
import com.nds.core.epg.xtvsi.XTVEventLocatorImpl;
import com.nds.core.media.Stream;
import com.nds.droid.app.helper.EventListHelper;
import com.nds.droid.app.helper.ParameterExtractor;
import com.nds.droid.app.helper.RecordHelper;
import com.nds.droid.app.helper.ServiceSelector;
import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;
import com.nds.epg.appbase.InvalidLocatorException;
import com.nds.epg.appbase.InvalidParameterException;
import com.nds.epg.si.event.DVBEvent;
import com.nds.epg.si.event.DVBEventFilter;
import com.nds.epg.si.event.DVBEventList;
import com.nds.epg.si.event.Event;
import com.nds.epg.si.event.EventFilter;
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
import com.nds.epg.stream.StreamStateListener;
import com.nds.epg.stream.StreamType;
import com.nds.epg.system.PVRControl;
import com.nds.epg.system.SystemManager;
import com.nds.epg.system.persistentstore.PersistentStoreException;
import com.nds.epg.xtvsi.BookingException;
import com.nds.epg.xtvsi.RecordListener;
import com.nds.epg.xtvsi.RecordNotificationType;
import com.nds.epg.xtvsi.XTVEvent;
import com.nds.epg.xtvsi.XTVEventFilter;
import com.nds.epg.xtvsi.XTVEventLocator;
import com.nds.epg.xtvsi.XTVManager;

/**
 * Live Pause and SFRB(Save from review buffer)
 * */

public class XTVLivePauseTestcase2 extends TestCase implements
		StreamStateListener, RecordListener {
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
	private EventLocator eventLocator;
	boolean testcasepassed = false;

	public boolean init(String sequenceId, TestCaseParam param) {

		TestLog.info("[XTVLivePauseTestcase2][Init] called");
		this.tcp = param;
		streamManager = StreamManager.getInstance();

		try {
			pvrControl = SystemManager.getInstance().getXTVControl();
			streamManager = StreamManager.getInstance();
			recordHelper = new RecordHelper();
			recordHelper.deleteAllRecords();
			// set RB depth == 0

			pvrControl.setRBDuration(0, true);
			SystemManager.getInstance().setXTVControl(pvrControl);
			ServiceSelector serSel = new ServiceSelector();
			serList = serSel.getServiceList();

			try {
				streamManager.registerListener(StreamListener.STREAM_STATE_LISTENER, this);
				TestLog.info("Registered STREAM_STATE_LISTENER");
			} catch (InvalidParameterException e1) {
				TestLog.info("[XTVLivePauseTestcase2][init()]"
						+ "caught InvalidParameterException " + e1.getMessageId());
				e1.printStackTrace();
			}

			TestLog.info("serviceList size is : " + serList.size());
			serList = serSel.getServiceList();

			indexOfService = serList.findService(ParameterExtractor
					.getIntParamValue(tcp, "Service1"));
			service = (Service) serList.elementAt(indexOfService);
			serSel.tuneToChannel(ParameterExtractor // Tune to a channel, Goes to StreamStateChanged for LIVE
					.getIntParamValue(tcp, "Service1"));
			int channelNumber = serSel.getCurrentChannelNumber();
			TestLog.info("The tuned service is " + channelNumber);
			stall(80000);

		}

		catch (NoSuchElementException e) {
			TestLog.info("[XTVLivePauseTestcase2][Init] caught NoSuchElementException "
					+ e.getMessage());
			isOperationSucess = false;
		}

		catch (ServiceNotFoundException e) {
			TestLog.info("[XTVLivePauseTestcase2][Init] caught ServiceNotFoundException "
					+ e.getMessage() + e.getMessageId());
			isOperationSucess = false;
		} catch (StreamException e) {
			TestLog.info("[XTVLivePauseTestcase2][Init] caught StreamException "
					+ e.getMessageId() + e.getMessageId());
			isOperationSucess = false;
		} catch (FeatureNotSupportedException e) {
			TestLog.info("[XTVLivePauseTestcase2][Init] caught FeatureNotSupportedException "
					+ e.getMessage());
			isOperationSucess = false;
		} catch (InvalidParameterException e) {
			TestLog.info("[XTVLivePauseTestcase2][Init] caught InvalidParameterException "
					+ e.getMessage() + e.getMessageId());
			isOperationSucess = false;
		} catch (PersistentStoreException e) {
			TestLog.info("[XTVLivePauseTestcase2][Init] caught  PersistentStoreException "
					+ e.getMessage());
			isOperationSucess = false;
		} catch (Exception e) {
			TestLog.info("[XTVLivePauseTestcase2][Init] caught   exception"
					+ e.getMessage());
			isOperationSucess = false;
			e.printStackTrace();
		}

		if (isOperationSucess)
			return true;
		else
			return false;

	}

	public void execute() {
		TestLog.info("[XTVLivePauseTestcase2][Execute()]");
		if (liveStarted) {
			try {
				streamManager.getStream().setSpeed(0); // Pause, Goes to streamStateChanged

				stall(1000000);
			} catch (InvalidParameterException e) {
				TestLog.info("[XTVLivePauseTestcase2][Execute()]"
						+ "caught InvalidParameterException" + e.getMessageId());
				e.printStackTrace();
			} catch (StreamException e) {
				TestLog.info("[XTVLivePauseTestcase2][Execute()]"
						+ "caught StreamException" + e.getMessageId());
				e.printStackTrace();
			} catch (Exception e) {

				TestLog.info("[XTVLivePauseTestcase2][Execute()]"
						+ "caught Exception" + e.getMessage());
				e.printStackTrace();
			}

		}
	}

	public void unInit() {
		TestLog.info("[XTVLivePauseTestcase2][uninit()]");
		if (testcasepassed) {
			setResult(PASS);
		}
		if (getResult() == 0) {

			try {
				StreamManager.getInstance().deRegisterListener(
						STREAM_STATE_LISTENER, this);
				TestLog.info("DeRegistered STREAM_STATE_LISTENER");

			} catch (InvalidParameterException e) {

				TestLog.info("[XTVLivePauseTestcase2][unInit()]"
						+ "caught InvalidParameterException" + e.getMessageId());
				e.printStackTrace();
			}
		}
		recordHelper = null;
		serList = null;
		stream = null;
		tcp = null;
	}

	public void streamStateChanged(int streamType, int newState) {
		TestLog.info("Callback for streamstateChanged");
		TestLog.info("StreamType : " + streamType + "and NewState : "
				+ newState);
		if ((newState == StreamStateListener.STREAM_STARTED)
				&& (streamType == StreamType.LIVE)) {

			count = count + 1; // Initially count is set to 0, here count=1
			TestLog.info("[XTVLivePauseTestcase2][streamStateChanged()] Count----->"
					+ count);
			if (count == 1) {
				liveStarted = true;
				TestLog.info("[XTVLivePauseTestcase2][streamStateChanged()] Live Started ----- >"
						+ liveStarted);
			} else {
				TestLog.info("The stream has been played");
			}
		}

		if ((newState == StreamStateListener.STREAM_STARTED)
				&& (streamType == StreamType.RB_PLAYBACK)) {
			TestLog.info("[XTVLivePauseTestcase2][streamStateChanged()]"
					+ "stream state changed to LIVE PAUSE");
			try {
				eventInRB = streamManager.getStream().isInReviewBufferDepth(); // Check if
																	// event is
																	// in review
																	// buffer
																	// depth
				streamManager.getStream().setSpeed(1000);
				TestLog.info("the stream is set in normal speed of 1000");
				if (eventInRB) {
					TestLog.info("[XTVLivePauseTestcase2][streamStateChanged()]"
							+ " the event is in RB");

					DVBEventFilter eventFilter = (DVBEventFilter) DVBEventFilter
							.getDVBEventFilter();

					EventList eventList = service
							.getServiceEventList(eventFilter);

					Event event = recordHelper.getCurrentEvent(eventList);
					EventLocator dvbloc = event.getEventLocator();
					if (dvbloc != null) {
						if (dvbloc instanceof XTVEventLocator) {
							TestLog.info("------XTVEventLocator");
						}
					}
					/*
					 * get name b4 saving save rb create xtv event list get
					 * event saved n chk with name
					 */

					EventLocator locXTV = XTVManager.getInstance()
							.saveRBRecordinging(
									streamManager.getStream().getCurrentEvent());
					if (locXTV != null) {
						TestLog.info("Name : " + locXTV.getClass().getName());
						testcasepassed = true;
						TestLog.info("The test case has Passed");
					} else {
						setResult(FAIL);
						TestLog.info("The test case has Failed");
					}
					TestLog.info("saved events from RB");
				}
			} catch (StreamException e) {
				TestLog.info("[XTVLivePauseTestcase2][streamStateChanged()]"
						+ "caught StreamException" + e.getMessageId());
				e.printStackTrace();
			} catch (NoSuchElementException e) {
				TestLog.info("[XTVLivePauseTestcase2][streamStateChanged()]"
						+ "caught NoSuchElementException" + e.getMessage());
				e.printStackTrace();
			} catch (InvalidParameterException e) {
				TestLog.info("[XTVLivePauseTestcase2][streamStateChanged()]"
						+ "caught InvalidParameterException" + e.getMessageId());
				e.printStackTrace();
			} catch (BookingException e) {
				TestLog.info("[XTVLivePauseTestcase2][streamStateChanged()]"
						+ "caught BookingException" + e.getMessageId());
				e.printStackTrace();
			} catch (InvalidServiceException e) {
				TestLog.info("[XTVLivePauseTestcase2][streamStateChanged()]"
						+ "caught InvalidServiceException" + e.getMessageId());
				e.printStackTrace();
			} catch (InvalidEventFilterException e) {
				TestLog.info("[XTVLivePauseTestcase2][streamStateChanged()]"
						+ "caughtInvalidEventFilterException"
						+ e.getMessageId());
				e.printStackTrace();
			} catch (ClassCastException e) {
				TestLog.info("[XTVLivePauseTestcase2][streamStateChanged()]"
						+ "ClassCastException" + e.getMessage());
				e.printStackTrace();
			} catch (Exception e) {
				TestLog.info("[XTVLivePauseTestcase2][streamStateChanged()]"
						+ "caught Exception" + e.getMessage());
				e.printStackTrace();
			}

		}

	}

	public void recordNotification(EventLocator eventLocator, int type,
			int reason) {
		TestLog.info(" [XTVLivePauseTestcase2][recordNotification] Received notification type "
				+ type);

	}
}

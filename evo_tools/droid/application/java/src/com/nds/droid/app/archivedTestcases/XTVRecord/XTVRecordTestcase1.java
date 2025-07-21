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
 *  File Name               		: XTVRecordTestcase1 
 *  Author                  		: heerawanthik
 *
 *****************************************************************************/

package com.nds.droid.app.testcases.XTVRecord;

import com.nds.droid.app.helper.EventListHelper;
import com.nds.droid.app.helper.MessageDetails;
import com.nds.droid.app.helper.RecordHelper;
import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;
import com.nds.epg.appbase.InvalidLocatorException;
import com.nds.epg.appbase.InvalidParameterException;
import com.nds.epg.si.event.DVBEventList;
import com.nds.epg.si.event.Event;
import com.nds.epg.si.event.InvalidEventFilterException;
import com.nds.epg.si.service.InvalidServiceException;
import com.nds.epg.si.service.ServiceList;
import com.nds.epg.si.service.ServiceNotFoundException;
import com.nds.epg.stream.PlaybackConfig;
import com.nds.epg.stream.StreamException;
import com.nds.epg.stream.StreamListener;
import com.nds.epg.stream.StreamManager;
import com.nds.epg.stream.StreamStateListener;
import com.nds.epg.stream.StreamType;
import com.nds.epg.xtvsi.BookingException;
import com.nds.epg.xtvsi.XTVEvent;
import com.nds.epg.xtvsi.XTVEventList;
import com.nds.epg.xtvsi.XTVEventLocator;
import com.nds.epg.xtvsi.XTVFilterType;
import com.nds.epg.xtvsi.rcm.ConflictException;

;
/* Delete all recordings during playback 
 *STEPS
 *Start a recording
 *Playback that recording
 *Delete all recordings
 *
 **/

public class XTVRecordTestcase1 extends TestCase implements StreamStateListener {

	private RecordHelper recordHelper;
	private XTVEvent xtvEvent;
	private PlaybackConfig playBackConfig;
	private boolean recordStarted = false;
	private EventListHelper eventListHelper = new EventListHelper();
	private boolean isStreamStateNotificationRecieved, isTuneSuccess,
			isDeleted;
	ServiceList serList = null;
	Event event;

	public boolean init(String sequenceId, TestCaseParam param) {

		TestLog.info("Inside init");
		boolean isRecordOperationSucess = false;
		recordHelper = new RecordHelper();
		int waitForOperationCompleted = 0;
		try {
			TestLog.info("Deleted all recordings");
			recordHelper.deleteAllRecords();
			stall(60000);
			DVBEventList currentEventList = EventListHelper.generateEventList();
			if (currentEventList != null && currentEventList.size() == 0) {
				waitForOperationCompleted = eventListHelper
						.tuneToChannelWithRecording(true);
				stall(waitForOperationCompleted); // Record
				isRecordOperationSucess = true;
			} else {
				Event eventToBeRecorded = (Event) currentEventList.elementAt(0);
				waitForOperationCompleted = eventListHelper
						.addEventForRecordings(eventToBeRecorded);
				xtvEvent = eventListHelper.getCurrentRecordedEvent();
				if (null != xtvEvent) {
					TestLog.info("XTV Event for booked program ");
					isRecordOperationSucess = true;
					stall(waitForOperationCompleted);
				} else {
					TestLog.info("Failed to book event");
				}
			}
		} catch (InvalidParameterException e) {
			TestLog.info("[XTVRecordTestcase1][Init][Err: InvalidParameterException"
					+ e.getMessage() + e.getMessageId());
			isRecordOperationSucess = false;
		} catch (BookingException e) {
			TestLog.info("[XTVRecordTestcase1][Init]Err: BookingException"
					+ e.getMessage() + e.getMessageId());
			isRecordOperationSucess = false;
		} catch (IllegalArgumentException e) {
			TestLog.info("[XTVRecordTestcase1][Init]Err: IllegalArgumentException"
					+ e.getMessage());
			isRecordOperationSucess = false;
		} catch (ServiceNotFoundException e) {
			TestLog.info("[XTVRecordTestcase1][Init]Err: ServiceNotFoundException"
					+ e.getMessage() + e.getMessageId());
			isRecordOperationSucess = false;
		} catch (InvalidLocatorException e) {
			TestLog.info("[XTVRecordTestcase1][Init]Err: InvalidLocatorException"
					+ e.getMessage() + e.getMessageId());
			isRecordOperationSucess = false;
		} catch (StreamException e) {
			TestLog.info("[XTVRecordTestcase1][Init]Err: StreamException"
					+ e.getMessage() + e.getMessageId());
			isRecordOperationSucess = false;
		} catch (InvalidServiceException e) {
			TestLog.info("[XTVRecordTestcase1][Init]Err: InvalidServiceException"
					+ e.getMessage() + e.getMessageId());
			isRecordOperationSucess = false;
			setResult(FAIL);
		} catch (InvalidEventFilterException e) {
			TestLog.info("[XTVRecordTestcase1][Init]Err: InvalidEventFilterException"
					+ e.getMessage() + e.getMessageId());
			isRecordOperationSucess = false;
			setResult(FAIL);
		} catch (ConflictException e) {
			TestLog.info("[XTVRecordTestcase1][Init]Err: ConflictException"
					+ e.getMessage() + e.getMessageId());
			isRecordOperationSucess = false;
			setResult(FAIL);
		} catch (Exception e) {
			TestLog.info("[XTVRecordTestcase1][Init]Err: Exception"
					+ e.getMessage());
			isRecordOperationSucess = false;
			setResult(FAIL);

		}
		return isRecordOperationSucess;
	}

	public void execute() {

		recordStarted = eventListHelper.isRecordStarted();
		TestLog.info("Record started " + recordStarted);
		if (recordStarted) {
			if (xtvEvent == null) {
				xtvEvent = eventListHelper.getCurrentRecordedEvent();
			}
			playBackConfig = PlaybackConfig.getPlaybackConfig();
			playBackConfig.setPosition(PlaybackConfig.PLAYBACK_OFFSET_START);
			TestLog.info("playbk code");
			try {
				StreamManager.getInstance().registerListener(
						StreamListener.STREAM_STATE_LISTENER, this);
				TestLog.info("Registered STREAM_STATE_LISTENER");
				StreamManager.getInstance().playback(
						// Playback
						(XTVEventLocator) xtvEvent.getEventLocator(),
						playBackConfig);
				stall(EventListHelper.WAIT_FOR_STREAM_CHANGE);
				stall(60000);
			} catch (InvalidParameterException e) {
				TestLog.info("[XTVRecordTestcase1][Execute]InvalidParameterException"
						+ e.getMessageId());
				e.printStackTrace();
			} catch (StreamException e) {
				TestLog.info("[XTVRecordTestcase1][Execute]StreamException"
						+ e.getMessageId());
				e.printStackTrace();
			} catch (Exception e) {
				TestLog.info("[XTVRecordTestcase1][Execute]General Exception"
						+ e.getMessage());
			}
		} else {
			TestLog.info("Record not started");
			if (eventListHelper.isError()) {
				MessageDetails messageDetails = eventListHelper
						.getErrorDetails();
				TestLog.info("Message ID" + messageDetails.getId() + "Message "
						+ messageDetails.getMessage());
			} else {
				TestLog.info("No error details found");
			}
		}
	}

	public void streamStateChanged(int streamType, int newState) {
		XTVEventList xtvEventList = null;
		TestLog.info("Callback for streamstateChanged");
		TestLog.info("StreamType : " + streamType + "and NewState : "
				+ newState);

		if (newState == StreamStateListener.STREAM_STARTED
				&& streamType == StreamType.PLAYBACK) {

			isStreamStateNotificationRecieved = true;
			TestLog.info("[XTVRecordTestcase1][StreamStateChanged]Stream state notification recieved");

			try {
				TestLog.info("[XTVRecordTestcase1][StreamStateChanged]Deleted all recordings");
				recordHelper.deleteAllRecords(); // Delete recordings
				xtvEventList = recordHelper
						.getXTVEventListForType(XTVFilterType.RECORD);
				if (xtvEventList.size() == 0) {
					isDeleted = true;
				}
			} catch (InvalidParameterException e) {
				TestLog.info("[XTVRecordTestcase1][StreamStateChanged]InvalidParameterException in uninit "
						+ e.getMessageId());
			} catch (BookingException e) {
				TestLog.info("[XTVRecordTestcase1][StreamStateChanged]Err: BookingException"
						+ e.getMessage() + e.getMessageId());
			}

		} else {
			TestLog.info("[XTVRecordTestcase1][StreamStateChanged]No STREAM_STARTED callBack : TestCase Failed");
			setResult(FAIL);
		}

	}

	public void unInit() {
		TestLog.info("Inside uninit");

		if (isStreamStateNotificationRecieved && isDeleted) {
			setResult(PASS);
		} else {
			TestLog.info("ERROR: Failed to recieve the required notification STREAM CHANGED"
					+ isStreamStateNotificationRecieved
					+ " TUNE"
					+ isTuneSuccess);
			try {
				StreamManager.getInstance().deRegisterListener(
						STREAM_STATE_LISTENER, this);
			} catch (InvalidParameterException e) {
				TestLog.info("[XTVRecordTestcase1][unInit]Err: InvalidParameterException"
						+ e.getMessage() + e.getMessageId());
			}
		}

		recordHelper = null;
		xtvEvent = null;
		playBackConfig = null;
	}
}

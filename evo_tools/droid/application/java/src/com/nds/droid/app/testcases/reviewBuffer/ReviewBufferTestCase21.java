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
 *  File Name               :   ReviewBufferTestCase21.java
 *  Author                  :   Prathik R
 *
 *****************************************************************************
 */
package com.nds.droid.app.testcases.reviewBuffer;

import com.nds.core.ObjectNotCreatedException;
import com.nds.droid.app.helper.ServiceListHelper;
import com.nds.droid.app.helper.ServiceSelector;
import com.nds.droid.app.helper.TimerListener;
import com.nds.droid.app.helper.TimerManager;
import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;
import com.nds.epg.appbase.InvalidLocatorException;
import com.nds.epg.appbase.InvalidParameterException;
import com.nds.epg.servicequery.EPGServiceList;
import com.nds.epg.si.service.InvalidServiceException;
import com.nds.epg.si.service.ServiceNotFoundException;
import com.nds.epg.stream.StreamException;
import com.nds.epg.stream.StreamListener;
import com.nds.epg.stream.StreamManager;
import com.nds.epg.stream.StreamStateListener;
import com.nds.epg.stream.StreamType;

/**
 * Press rewind key(Set speed to negative) before RB start on live channel
 * should start RB playback
 * 
 * @author prathikr
 * 
 */
public class ReviewBufferTestCase21 extends TestCase implements
		StreamStateListener, TimerListener,ReviewBufferParams {

	private ServiceListHelper serviceSelector = new ServiceListHelper();

	private TimerManager timerManager = TimerManager.getInstace();

	private StreamManager streamManager = StreamManager.getInstance();

	private boolean rbPlaybackNotificationRecieved;

	private ServiceSelector tuner = new ServiceSelector();

	private EPGServiceList availableServiceList;

	public boolean init(String sequenceId, TestCaseParam param) {
		boolean errorCondition = false;
		try {
			availableServiceList = serviceSelector.getDigitalTvServiceList();
			TestLog.debug("[ReviewBufferTestCase21] [init] Service list size"
					+ availableServiceList);
			if (availableServiceList.size() == 0) {
				errorCondition = true;
			}
			stall(serviceSelector.waitBeforeChannelTune(availableServiceList));
		} catch (InvalidParameterException e) {
			TestLog.info("Err: InvalidParameterException" + e.getMessage()
					+ e.getMessageId());
			setResult(FAIL);

		} catch (ObjectNotCreatedException e) {
			TestLog.info("Err: ObjectNotCreatedException" + e.getMessage());
			setResult(FAIL);

		}
		return !errorCondition;
	}

	public void execute() {
		TestLog.debug("Reviewbuffer Test case 21 execute() : Start");
		try {

			tuner.tuneToChannelByIndex(ServiceListHelper.DEFAULT_INDEX);
			streamManager.registerListener(
					StreamListener.STREAM_STATE_LISTENER, this);
			stall(stall0*4);
		} catch (InvalidParameterException e) {
			TestLog.info("Err: InvalidParameterException" + e.getMessage()
					+ e.getMessageId());
			setResult(FAIL);

		} catch (IllegalArgumentException e) {
			TestLog.info("Err: IllegalArgumentException" + e.getMessage());
			setResult(FAIL);

		} catch (ServiceNotFoundException e) {
			TestLog.info("Err: ServiceNotFoundException" + e.getMessage()+" "
					+ e.getMessageId());
			setResult(FAIL);

		} catch (InvalidLocatorException e) {
			TestLog.info("Err: InvalidLocatorException" + e.getMessage()+" "
					+ e.getMessageId());
			setResult(FAIL);

		} catch (StreamException e) {
			TestLog.info("Err: StreamException" + e.getMessage()+" "
					+ e.getMessageId());
			setResult(FAIL);

		}
		TestLog.debug("Reviewbuffer Test case 21 execute() : End");
	}

	public void unInit() {
		TestLog.debug("Reviewbuffer Test case 21 unInit() : Start");
		try {
			streamManager.deRegisterListener(STREAM_STATE_LISTENER, this);
		} catch (InvalidParameterException e) {
			TestLog.info("Err: InvalidParameterException" + e.getMessage()+" "
					+ e.getMessageId());
			setResult(FAIL);

		}
		availableServiceList.destroy();
		if (rbPlaybackNotificationRecieved) {
			setResult(PASS);
		} else {
			TestLog
					.debug("[ReviewBufferTestCase21] [unInit] Failed to recieve notification"
							+ rbPlaybackNotificationRecieved);
			setResult(FAIL);
		}
		TestLog.debug("Reviewbuffer Test case 21 unInit() : End");
	}

	public void streamStateChanged(int streamType, int newState) {
		TestLog
				.debug("[ReviewBufferTestCase21] [streamStateChanged] StreamType"
						+ streamType + "new State" + newState);

		if (StreamType.LIVE == streamType && newState == STREAM_STARTED) {
			try {

				TestLog.debug("[ReviewBufferTestCase21] [streamStateChanged] ");

				timerManager.registerTimerListener(this);
				stall(stall0*8);
				timerManager.setWaitTime(5000);
			} catch (InvalidParameterException e) {
				TestLog.info("Err: InvalidParameterException" + e.getMessage()
						+ e.getMessageId());
				setResult(FAIL);
			}
		} else if (StreamType.RB_PLAYBACK == streamType
				&& newState == STREAM_STARTED) {

			TestLog
					.debug("[ReviewBufferTestCase21] [streamStateChanged] Required notification recieved");
			rbPlaybackNotificationRecieved = true;

			try {
				streamManager.deRegisterListener(STREAM_STATE_LISTENER, this);
				tuner.channelUp();
				stall(stall0*3);
			} catch (InvalidLocatorException e) {
				TestLog.info("Err: InvalidLocatorException" + e.getMessage()+" "
						+ e.getMessageId());
				setResult(FAIL);

			} catch (StreamException e) {
				TestLog.info("Err: StreamException" + e.getMessage()+" "
						+ e.getMessageId());
				setResult(FAIL);

			} catch (ServiceNotFoundException e) {
				TestLog.info("Err: ServiceNotFoundException" + e.getMessage()+" "
						+ e.getMessageId());
				setResult(FAIL);

			} catch (InvalidServiceException e) {
				TestLog.info("Err: InvalidServiceException" + e.getMessage()+" "
						+ e.getMessageId());
				setResult(FAIL);
			} catch (InvalidParameterException e) {
				TestLog.info("Err: InvalidParameterException" + e.getMessage()+" "
						+ e.getMessageId());
				setResult(FAIL);

			}

		}
	}

	public void waitTimeComplete() {
		TestLog.debug("Reviewbuffer Test case 21 WaitTimecomplete");
		try {
			TestLog
					.debug("[ReviewBufferTestCase21] [streamStateChanged] Set speed");
			streamManager.getStream().setSpeed(-1000);
			timerManager.deRegisterTimerListener(this);
			stall(stall0*3);
		} catch (InvalidParameterException e) {
			TestLog.info("Err: InvalidParameterException" + e.getMessage()
					+ e.getMessageId());
			setResult(FAIL);

		} catch (StreamException e) {
			TestLog.info("Err: StreamException" + e.getMessage()
					+ e.getMessageId());
			setResult(FAIL);

		}
		TestLog
				.debug("[ReviewBufferTestCase21] [streamStateChanged] Speed succesfully set");

	}
}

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
 *  Task/Module Name        :   com.nds.droid.app.testcases.masterList
 *  File Name               :   GenericTestCase41.java
 *  Author                  :   Prathik R
 *
 *****************************************************************************
 */
package com.nds.droid.app.testcases.masterList;

import com.nds.core.ObjectNotCreatedException;
import com.nds.core.util.Iterator;
import com.nds.droid.app.helper.ServiceListHelper;
import com.nds.droid.app.helper.TimerListener;
import com.nds.droid.app.helper.TimerManager;
import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;
import com.nds.epg.appbase.InvalidLocatorException;
import com.nds.epg.appbase.InvalidParameterException;
import com.nds.epg.servicequery.EPGServiceList;
import com.nds.epg.si.service.DVBService;
import com.nds.epg.si.service.InvalidServiceException;
import com.nds.epg.stream.StreamException;
import com.nds.epg.stream.StreamListener;
import com.nds.epg.stream.StreamManager;
import com.nds.epg.stream.StreamStateListener;
import com.nds.epg.stream.StreamType;

/**
 * Zap between services retrieved from service list
 * 
 * @author prathikr
 * 
 */
public class GenericTestCase41 extends TestCase implements StreamStateListener,
		TimerListener {

	private DVBService secondService;
	private int tuneNotification;
	private StreamManager streamManager = StreamManager.getInstance();
	TimerManager timerManager = TimerManager.getInstace();
	private EPGServiceList digitalTvServiceList;

	public boolean init(String sequenceId, TestCaseParam param) {
		TestLog.debug("[GenericTestCase41] [init] ");
		return true;
	}

	public void execute() {

		ServiceListHelper serviceListHelper = new ServiceListHelper();
		TestLog
				.debug("[GenericTestCase41] [execute] The various services available are ");
		try {
			int sizeOfTheList = serviceListHelper.getDigitalTvServiceList()
					.size();
			if (sizeOfTheList > 0) {
				TestLog.debug("[GenericTestCase41] [execute] TV service"
						+ sizeOfTheList);
				digitalTvServiceList = serviceListHelper
						.getDigitalTvServiceList();

				if (digitalTvServiceList.size() > 1) {

					Iterator listIterator = digitalTvServiceList.listIterator();
					DVBService firstService = (DVBService) listIterator.next();
					secondService = (DVBService) listIterator.next();
					TestLog
							.debug("[GenericTestCase41] [execute] first Channel number"
									+ firstService.getServiceChannelNumber());
					TestLog
							.debug("[GenericTestCase41] [execute] Second channel number"
									+ secondService.getServiceChannelNumber());
					streamManager.registerListener(
							StreamListener.STREAM_STATE_LISTENER, this);
					streamManager.tune(firstService.getServiceLocator());
					stall(2 * 60 * 1000);
				}
			} else {
				TestLog
						.debug("[GenericTestCase41] [execute] No Digital TV services present in the stream");
			}
		} catch (InvalidParameterException e) {
			TestLog.info("Err: InvalidParameterException" + e.getMessage()
					+ e.getMessageId());
			setResult(FAIL);
		} catch (ObjectNotCreatedException e) {
			TestLog.info("Err: ObjectNotCreatedException" + e.getMessage());
			setResult(FAIL);
		} catch (InvalidLocatorException e) {
			TestLog.info("Err: InvalidLocatorException" + e.getMessage()
					+ e.getMessageId());
			setResult(FAIL);

		} catch (StreamException e) {
			TestLog.info("Err: StreamException" + e.getMessage()
					+ e.getMessageId());
			setResult(FAIL);

		}

	}

	public void unInit() {
		digitalTvServiceList.destroy();
		try {
			streamManager.deRegisterListener(STREAM_STATE_LISTENER, this);
		} catch (InvalidParameterException e) {
			TestLog.info("Err: InvalidParameterException" + e.getMessage()
					+ e.getMessageId());
			setResult(FAIL);

		}
		if (tuneNotification == 2) {
			setResult(PASS);
		} else {
			TestLog
					.debug("[GenericTestCase41] [unInit] Total number of tune notification"
							+ tuneNotification);
			setResult(FAIL);
		}
		TestLog.debug("[GenericTestCase41] [unInit] ");
	}

	public void streamStateChanged(int streamType, int newState) {
		TestLog.debug("[GenericTestCase41] [streamStateChanged] Stream Type "
				+ streamType + "new state" + newState);
		try {
			TestLog.debug("[GenericTestCase41] [streamStateChanged] "
					+ streamManager.getStream().getService().getServiceName());
			if (streamType == StreamType.LIVE && newState == STREAM_STARTED) {
				tuneNotification++;
				if (tuneNotification == 2)
					stall(0);
			}
			try {
				timerManager.registerTimerListener(this);

				// wait for 3 seconds to make sure there are no timing issues
				timerManager.setWaitTime(1 * 30 * 1000);
			} catch (InvalidParameterException e) {
				TestLog.info("Err: InvalidParameterException" + e.getMessage()
						+ e.getMessageId());
				setResult(FAIL);

			}

		} catch (InvalidServiceException e) {
			TestLog.info("Err: InvalidServiceException" + e.getMessage()
					+ e.getMessageId());
			setResult(FAIL);

		} catch (StreamException e) {
			TestLog.info("Err: StreamException" + e.getMessage()
					+ e.getMessageId());
			setResult(FAIL);

		}
	}

	public void waitTimeComplete() {
		try {
			streamManager.tune(secondService.getServiceLocator());
			timerManager.deRegisterTimerListener(this);
			stall(1 * 60 * 1000);
		} catch (InvalidLocatorException e) {
			TestLog.info("Err: InvalidLocatorException" + e.getMessage()
					+ e.getMessageId());
			setResult(FAIL);

		} catch (StreamException e) {
			TestLog.info("Err: StreamException" + e.getMessage()
					+ e.getMessageId());
			setResult(FAIL);

		}
	}

}

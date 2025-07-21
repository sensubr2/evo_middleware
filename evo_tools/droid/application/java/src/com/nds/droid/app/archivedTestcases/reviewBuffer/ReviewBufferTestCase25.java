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
 *  File Name               :   ReviewBufferTestCase25.java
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
import com.nds.epg.stream.StreamManager;
import com.nds.epg.stream.StreamRBListener;
import com.nds.epg.system.PVRControl;
import com.nds.epg.system.SystemManager;
import com.nds.epg.system.persistentstore.PersistentStoreException;

/**
 * Change in RB depth should restart RB immediately
 * 
 * @author prathikr
 * 
 */
public class ReviewBufferTestCase25 extends TestCase implements
		StreamRBListener, TimerListener,ReviewBufferParams {

	private ServiceListHelper serviceSelector = new ServiceListHelper();

	private TimerManager timerManager = TimerManager.getInstace();

	private StreamManager streamManager = StreamManager.getInstance();

	private ServiceSelector tuner = new ServiceSelector();

	private SystemManager systemManager = SystemManager.getInstance();

	private PVRControl pvrControl;

	private boolean errorCondition;

	private int noOfNotification=0;

	private boolean requiredNotificationRecieved;

	private int initialRbDuration;

	private EPGServiceList availableServiceList;

	public boolean init(String sequenceId, TestCaseParam param) {
		
		try {
			TestLog.debug("[ReviewBufferTestCase25] [init] Get Service list");
			availableServiceList = serviceSelector.getDigitalTvServiceList();
			TestLog.debug("[ReviewBufferTestCase25] [init] Service list size"
					+ availableServiceList);
			if (availableServiceList.size() == 0) {
				errorCondition = true;
			}
			streamManager.registerListener(RB_LISTENER, this);
			pvrControl = systemManager.getXTVControl();
			initialRbDuration = pvrControl.getRBDuration();
			stall(serviceSelector.waitBeforeChannelTune(availableServiceList));
		} catch (InvalidParameterException e) {
			TestLog.info("Err: InvalidParameterException" + e.getMessage()
					+ e.getMessageId());
			setResult(FAIL);

		} catch (ObjectNotCreatedException e) {
			TestLog.info("Err: ObjectNotCreatedException" + e.getMessage());
			setResult(FAIL);

		} catch (PersistentStoreException e) {
			TestLog.info("Err: PersistentStoreException" + e.getMessage());
			setResult(FAIL);

		}
		return !errorCondition;
	}

	public void execute() {
		TestLog.debug("Reviewbuffer Test case 25 execute() : Start");
		try {
			
			System.out.println("tuning to channel");
			tuner.tuneToChannelByIndex(ServiceListHelper.DEFAULT_INDEX);
			System.out.println("tuned to channel");
			
			stall(stall15);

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
			TestLog.info("Err: StreamException " + e.getMessage()+" "
					+ e.getMessageId());
			setResult(FAIL);

		} 
		TestLog.debug("Reviewbuffer Test case 25 execute() : End");
	}

	public void unInit() {
		TestLog.debug("Reviewbuffer Test case 25 unInit() : Start");
		availableServiceList.destroy();
		try {
			streamManager.deRegisterListener(RB_LISTENER, this);
			pvrControl.setRBDuration(initialRbDuration, true);
			SystemManager.getInstance().setXTVControl(pvrControl);
			tuner.tuneToChannelByIndex(0);

		}
		catch (ServiceNotFoundException e) {
			TestLog.debug("ServiceNotFoundException "+e.getMessageId());
			e.printStackTrace();
		} catch (InvalidLocatorException e) {
			TestLog.debug("InvalidLocatorException "+e.getMessageId());
			e.printStackTrace();
		}catch (StreamException e) {
			TestLog.debug("StreamException "+e.getMessageId());
			e.printStackTrace();
		} catch (InvalidParameterException e) {
			TestLog.debug("InvalidParameterException");
			e.printStackTrace();
		} catch (PersistentStoreException e) {
			TestLog.info("Err: PersistentStoreException" + e.getMessage());
			setResult(FAIL);

		}
		if (requiredNotificationRecieved) {
			setResult(PASS);
		} else {
			setResult(FAIL);
		}
		serviceSelector=null;
		streamManager=null;
		timerManager=null;
		tuner=null;
		System.gc();
		TestLog.debug("Reviewbuffer Test case 25 unInit() : End");
	}

	public void rbStateChanged(int newState) {
		
		if (newState == RB_STARTED)
		{    
			if( noOfNotification < 1 || noOfNotification == 1)
			{
			System.out.println("rb started");
			TestLog
			.debug("[ReviewBufferTestCase25] [rbStateChanged] Recieved Notification Rb started");
			noOfNotification++;
			try {
				
				stall(stall2);
				timerManager.registerTimerListener(this);
				timerManager.setWaitTime(15000);
				
			} catch (InvalidParameterException e) {
				TestLog.info("Err: InvalidParameterException"
						+ e.getMessage()+" " + e.getMessageId());
				setResult(FAIL);
			}
		}
			if (noOfNotification > 1) {
				TestLog
						.debug("[ReviewBufferTestCase25] [rbStateChanged] Recieved notification for RB restart");
				requiredNotificationRecieved = true;
				
			} 
		}
	
		
		if(newState == RB_STOPPED){
			System.out.println("rb stopped");
			TestLog.debug("waiting for rb to start ");
			stall(30000);
		}
		
			else {
				// To avoid timing issues
				stall(stall1*5);
			}
		
	}

	public void waitTimeComplete() {
		TestLog.debug("Reviewbuffer Test case waitTillcomplete");
		try {
			System.out.println("inside wait till complete");
			timerManager.deRegisterTimerListener(this);
			System.out.println("setting duration");
			pvrControl.setRBDuration(45 * 60 * 1000, true);
			System.out.println("duration set");
			systemManager.setXTVControl(pvrControl);
			System.out.println("waiting for rb to start");
			// Wait for RB to re-start after changing the depth
			stall(stall15);
		} catch (InvalidParameterException e) {
			TestLog.info("Err: InvalidParameterException" + e.getMessage()
					+ e.getMessageId());
			setResult(FAIL);

		} catch (PersistentStoreException e) {
			TestLog.info("Err: PersistentStoreException" + e.getMessage());
			setResult(FAIL);

		}
	}
}

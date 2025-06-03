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
 *  File Name               :   ReviewBufferTestCase27.java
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
import com.nds.epg.si.service.ServiceNotFoundException;
import com.nds.epg.stream.StreamException;
import com.nds.epg.stream.StreamListener;
import com.nds.epg.stream.StreamManager;
import com.nds.epg.stream.StreamRBListener;
import com.nds.epg.stream.StreamType;
import com.nds.epg.system.SystemManager;
import com.nds.epg.system.persistentstore.PersistentStoreException;

/**
 * Once box is put on standby RB should stop
 * 
 * @author prathikr
 * 
 */
public class ReviewBufferTestCase27 extends TestCase implements
		StreamRBListener, TimerListener,ReviewBufferParams {

	private ServiceListHelper serviceSelector = new ServiceListHelper();

	private TimerManager timerManager = TimerManager.getInstace();

	private StreamManager streamManager = StreamManager.getInstance();

	private ServiceSelector tuner = new ServiceSelector();

	private SystemManager systemManager = SystemManager.getInstance();

	private boolean errorCondition=false;

	private boolean stopNotificationRecieved=false;
	
	private boolean STBYNotificationRecieved=false;
	
	private boolean Strtnotification;
	
	
	private EPGServiceList availableServiceList;
	
	

	public boolean init(String sequenceId, TestCaseParam param) {
		
		try {
			TestLog.debug("[ReviewBufferTestCase27] [init] Get Service list");
			availableServiceList = serviceSelector.getDigitalTvServiceList();
			TestLog.debug("[ReviewBufferTestCase27] [init] Service list size"
					+ availableServiceList);
			if (availableServiceList.size() == 0) {
				errorCondition = true;
			}
			TestLog.debug("registering listener"); 
			streamManager.registerListener(RB_LISTENER, this);
			stall(serviceSelector.waitBeforeChannelTune(availableServiceList));
			
		} catch (InvalidParameterException e) {
			TestLog.info("Err: InvalidParameterException " + e.getMessage()
					+ e.getMessageId());
			setResult(FAIL);
		} catch (ObjectNotCreatedException e) {
			TestLog.info("Err: ObjectNotCreatedException " + e.getMessage());
			setResult(FAIL);
		}
		return !errorCondition;
	}

	public void execute() {
		TestLog.debug("Reviewbuffer Test case 27 execute() : Start");
		try {
			
			tuner.tuneToChannelByIndex(ServiceListHelper.DEFAULT_INDEX);
			stall(stall1*8);

		} catch (IllegalArgumentException e) {
			TestLog.info("Err: IllegalArgumentException " + e.getMessage());
			setResult(FAIL);

		} catch (ServiceNotFoundException e) {
			TestLog.info("Err: ServiceNotFoundException " + e.getMessage()
					+ e.getMessageId());
			setResult(FAIL);

		} catch (StreamException e) {
			TestLog.info("Err: StreamException " + e.getMessage()+" "
					+ e.getMessageId());
			setResult(FAIL);

		} catch (InvalidLocatorException e) {
			TestLog.info("Err: InvalidLocatorException " + e.getMessage()+" "
					+ e.getMessageId());
			setResult(FAIL);

		}
		TestLog.debug("Reviewbuffer Test case 27 execute() : End");
	}

	public void unInit() {
		TestLog.debug("Reviewbuffer Test case 27 unInit() : Start");
		try{
			if (systemManager.getSTBOperatingMode() == SystemManager.OPERATING_MODE_NORMAL){
				
				
			}
			else{
				systemManager.setSTBOperatingMode(SystemManager.OPERATING_MODE_NORMAL);
			}
			streamManager.deRegisterListener(RB_LISTENER, this);
			
		}
		catch (InvalidParameterException e) {
			TestLog.info("Err: InvalidParameterException " + e.getMessage()+" "
					+ e.getMessageId());
			setResult(FAIL);
		} 
		 catch (PersistentStoreException e) {
				TestLog.info("Err: PersistentStoreException " + e.getMessage());
				setResult(FAIL);

			}
		 availableServiceList.destroy();
		if (stopNotificationRecieved==true) {
			setResult(PASS);
		} 
		else {
			setResult(FAIL);
		}
		serviceSelector=null;
		streamManager=null;
		timerManager=null;
		tuner=null;
		System.gc();
		TestLog.debug("Reviewbuffer Test case 27 unInit() : end");


	}

	public void rbStateChanged(int newState) {
		TestLog.debug("[ReviewBufferTestCase27] [rbStateChanged] new state"
				+ newState);
			if (newState == RB_STARTED) {
				TestLog.debug("rb strt notification");
				Strtnotification=true;
				try {
     			timerManager.registerTimerListener(this);
				stall(stall1*8);
				timerManager.setWaitTime(50*1000);
			} catch (InvalidParameterException e) {
				TestLog.info("Err: InvalidParameterException " + e.getMessage()+" "
						+ e.getMessageId());
				setResult(FAIL);

			}
		}  
			
			if (newState == RB_STOPPED) {
				TestLog.debug("rb stopped");
				if(STBYNotificationRecieved==true)
					stopNotificationRecieved = true;
					 TestLog.debug("RB Stopped notification is recieved");	
				
				
			
			try {
				systemManager
				.setSTBOperatingMode(SystemManager.OPERATING_MODE_NORMAL);
				System.out.println("operating mode="+systemManager.getSTBOperatingMode());
				TestLog
				.debug("pass the tst case");
				
			} catch (InvalidParameterException e) {
				TestLog.info("Err: InvalidParameterException " + e.getMessage()+" "
						+ e.getMessageId());
				setResult(FAIL);
			} catch (PersistentStoreException e) {
				TestLog.info("Err: PersistentStoreException " + e.getMessage());
				setResult(FAIL);

			}
			
		}
			else if(Strtnotification==true){
		
				TestLog.debug(" Rb not Stopped");
				
				
				stall(stall15);
			}
		
	}
	
	public void waitTimeComplete() {
		TestLog.debug("Reviewbuffer Test case 23 waitTimecomplete");
		try {
			timerManager.deRegisterTimerListener(this);
			TestLog.debug("[ReviewBufferTestCase27] [waitTimeComplete] "
					+ systemManager.getSTBOperatingMode());
			if (systemManager.getSTBOperatingMode() == SystemManager.OPERATING_MODE_NORMAL) {
				TestLog
						.debug("[ReviewBufferTestCase27] [waitTimeComplete] Go to stand by");
				STBYNotificationRecieved=true;
				systemManager
						.setSTBOperatingMode(SystemManager.OPERATING_MODE_STANDBY);
				
				stall(stall1*8);
				TestLog
				.debug("[ReviewBufferTestCase27] [waitTimeComplete] in stand by");
				System.out.println("operating mode="+systemManager.getSTBOperatingMode());
				TestLog
				.debug("[ReviewBufferTestCase27] [waitTimeComplete] restarting");
				
			}
		} catch (PersistentStoreException e) {
			TestLog.info("Err: PersistentStoreException " + e.getMessage());
			setResult(FAIL);

		} catch (InvalidParameterException e) {
			TestLog.info("Err: InvalidParameterException " + e.getMessage()
					+ e.getMessageId());
			setResult(FAIL);

		}
	}

}

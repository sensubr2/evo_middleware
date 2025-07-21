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
 *  File Name               :   ReviewBufferTestCase24.java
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

/**
 * After RB start tune to different channel should restart RB
 * 
 * @author prathikr
 * 
 */
public class ReviewBufferTestCase24 extends TestCase implements
		StreamRBListener, TimerListener,ReviewBufferParams {

	private ServiceListHelper serviceSelector = new ServiceListHelper();

	private TimerManager timerManager = TimerManager.getInstace();

	private StreamManager streamManager = StreamManager.getInstance();

	private boolean firstRbNotificationRecieved=false;

	private ServiceSelector tuner = new ServiceSelector();

	private boolean secondRbNotificationRecieved=false;

	private boolean channelChangePerformed=false;
	
	
	private EPGServiceList availableServiceList;

	public boolean init(String sequenceId, TestCaseParam param) {
		boolean errorCondition = false;
		
		try {
			TestLog.debug("[ReviewBufferTestCase24] [init] Get Service list");
			availableServiceList = serviceSelector.getDigitalTvServiceList();
			TestLog.debug("[ReviewBufferTestCase24] [init] Service list size"
					+ availableServiceList);
			if (availableServiceList.size() == 0) {
				errorCondition = true;
			}
			streamManager.registerListener(RB_LISTENER, this);
			stall(serviceSelector.waitBeforeChannelTune(availableServiceList));
		} catch (InvalidParameterException e) {
			TestLog.info("Err: InvalidParameterException " + e.getMessage()+" "
					+ e.getMessageId());
			setResult(FAIL);

		} catch (ObjectNotCreatedException e) {
			TestLog.info("Err: ObjectNotCreatedException " + e.getMessage());
			setResult(FAIL);

		}
		return !errorCondition;

	}

	public void execute() {
		TestLog.debug("Reviewbuffer Test case 24 execute() : Start");
		try {
			tuner.tuneToChannelByIndex(2);
			
			stall(stall15);
		} catch (IllegalArgumentException e) {
			TestLog.info("Err: IllegalArgumentException exe " + e.getMessage());
			setResult(FAIL);
		} catch (ServiceNotFoundException e) {
			TestLog.info("Err: ServiceNotFoundException exe " + e.getMessage()+" "
					+ e.getMessageId());
			setResult(FAIL);
		} catch (InvalidLocatorException e) {
			TestLog.info("Err: InvalidLocatorException exe " + e.getMessage()+" "
					+ e.getMessageId());
			setResult(FAIL);
		} catch (StreamException e) {
			TestLog.info("Err: StreamException exe " + e.getMessage()+" "
					+ e.getMessageId());
			setResult(FAIL);
		}

		TestLog.debug("Reviewbuffer Test case 24 execute() : Start");
	}

	public void unInit() {
		TestLog.debug("Reviewbuffer Test case 24 unInit() : Start");
		availableServiceList.destroy();
		try {
			streamManager.deRegisterListener(RB_LISTENER, this);
			tuner.tuneToChannelByIndex(0);
	     	
		}
		catch (ServiceNotFoundException e) {
			TestLog.debug("ServiceNotFoundException "+e.getMessageId());
			e.printStackTrace();
		} 
		catch (InvalidLocatorException e) {
			TestLog.debug("InvalidLocatorException "+e.getMessageId());
			e.printStackTrace();
		}
		catch (StreamException e) {
			TestLog.debug("StreamException "+e.getMessageId());
			e.printStackTrace();
		}
		
		catch (InvalidParameterException e) {
			TestLog.info("Err: InvalidParameterException"
					+ e.getMessage() + e.getMessageId());
			setResult(FAIL);

		}
	
		if (firstRbNotificationRecieved && secondRbNotificationRecieved) {
			setResult(PASS);
		}
		else {
			TestLog
					.debug("[ReviewBufferTestCase24] [unInit] Failed to recieve the required notification "
							+ firstRbNotificationRecieved
							+ "Second Notification"
							+ secondRbNotificationRecieved);
			setResult(FAIL);
		}
		serviceSelector=null;
		streamManager=null;
		timerManager=null;
		tuner=null;
		System.gc();
		TestLog.debug("Reviewbuffer Test case 24 unInit() : Start");
	}

	public void rbStateChanged(int newState) {
		TestLog.debug("[ReviewBufferTestCase24] [rbStateChanged] new state"
				+ newState);

		if (newState == RB_STARTED) {
			System.out.println("rb started"); 
			if (firstRbNotificationRecieved == false) {
				TestLog
						.debug("[ReviewBufferTestCase24] [rbStateChanged] First RB notification recieved");
				firstRbNotificationRecieved = true;
			
				try {
					
					timerManager.registerTimerListener(this);
					stall(stall1*8);
					timerManager.setWaitTime(stall1*5);
					
				} catch (InvalidParameterException e) {
					TestLog.info("Err: InvalidParameterException"
							+ e.getMessage()+" " + e.getMessageId());
					setResult(FAIL);
				}
			}
			else  {
				
				if(channelChangePerformed == true ){
					System.out.println("rb started for the second time"); 
					TestLog.debug("second notification recieved");
					secondRbNotificationRecieved = true;
					
						}
				else{
					
					stall(stall1*5);
					secondRbNotificationRecieved = false;
				}
				
				
				
			}
		}
		else if(newState == RB_STOPPED) 
		{
			TestLog.debug("waiting for rb to start");
			stall(stall1*7);
		}

	}

	public void waitTimeComplete() {
		TestLog.debug("Reviewbuffer Test case 23 waitTimecomplete");

		try {
			timerManager.deRegisterTimerListener(this);
			System.out.println("inside wait til complete");

			TestLog
					.debug("[ReviewBufferTestCase24] [waitTimeComplete] Performing tune to second channel");
			tuner.tuneToChannelByIndex(ServiceListHelper.DEFAULT_INDEX);
			stall(stall1*7);
			System.out.println("inside wait til complete 2 ");
			if (channelChangePerformed==false) {
				System.out.println("inside if ");
				channelChangePerformed = true;
				TestLog
						.debug("[ReviewBufferTestCase24] [waitTimeComplete] Wait for RB started notification call back");
				System.out.println("inside wait til complete 3 ");
			} else {

				
				System.out.println("inside wait til complete 4 ");
				channelChangePerformed = false; 
			}

			
		} catch (InvalidLocatorException e) {
			TestLog.info("Err: InvalidLocatorException  " + e.getMessage()+" "
					+ e.getMessageId());
			setResult(FAIL);

		} catch (StreamException e) {
			TestLog.info("Err: StreamException  " + e.getMessage()+" "
					+ e.getMessageId());
			setResult(FAIL);

		} catch (ServiceNotFoundException e) {
			TestLog.info("Err: ServiceNotFoundException  " + e.getMessage()+" "
					+ e.getMessageId());
			setResult(FAIL);

		}
	}
}

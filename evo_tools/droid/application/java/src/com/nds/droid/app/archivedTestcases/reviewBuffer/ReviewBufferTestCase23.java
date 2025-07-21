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
 *  File Name               :   ReviewBufferTestCase23.java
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
import com.nds.epg.si.SIManager;
import com.nds.epg.si.service.DVBService;
import com.nds.epg.si.service.DVBServiceFilter;
import com.nds.epg.si.service.InvalidServiceException;
import com.nds.epg.si.service.InvalidServiceFilterException;
import com.nds.epg.si.service.ServiceList;
import com.nds.epg.si.service.ServiceNotFoundException;
import com.nds.epg.stream.StreamException;
import com.nds.epg.stream.StreamManager;
import com.nds.epg.stream.StreamRBListener;

/**
 * Force Tune to same channel after RB start should restart RB
 * 
 */
public class ReviewBufferTestCase23 extends TestCase implements
		StreamRBListener, TimerListener,ReviewBufferParams {

	private ServiceListHelper serviceSelector = new ServiceListHelper();

	private TimerManager timerManager = TimerManager.getInstace();

	private StreamManager streamManager = StreamManager.getInstance();

	private boolean rbNotificationRecieved;

	private ServiceSelector tuner = new ServiceSelector();

	private boolean ismultipleNotificationRecieved;

	private EPGServiceList availableServiceList;
	
	private int notifcount=0;
	
	private ServiceList serviceList = null;
	
	private boolean firsttunestatus;
	

	public boolean init(String sequenceId, TestCaseParam param) {
		boolean errorCondition = false;
		
		try {
			TestLog.debug("[ReviewBufferTestCase23] [init] Get Service list");
			availableServiceList = serviceSelector.getDigitalTvServiceList();
			TestLog.debug("[ReviewBufferTestCase23] [init] Service list size"
					+ availableServiceList);
			DVBServiceFilter serviceFilter = 
	            (DVBServiceFilter) DVBServiceFilter.getDVBServiceFilter();
			serviceList = SIManager.getInstance().getServiceList(serviceFilter);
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
		catch (InvalidServiceFilterException e) {
	        TestLog.debug(" InvalidServiceFilterException "+e.getMessageId());
	    }
		return !errorCondition;
	}

	public void execute() {
		TestLog.debug("Reviewbuffer Test case 23 execute() : Start");
		try {

			// Tune to channel and wait for RB to start
			tuner.tuneToChannelByIndex(ServiceListHelper.DEFAULT_INDEX);
			streamManager.registerListener(RB_LISTENER, this);
			stall(stall15);
		} catch (IllegalArgumentException e) {
			TestLog.info("Err: IllegalArgumentException" + e.getMessage());
			setResult(FAIL);

		} catch (ServiceNotFoundException e) {
			TestLog.info("Err: ServiceNotFoundException " + e.getMessage()+" "
					+ e.getMessageId());
			setResult(FAIL);

		} catch (InvalidLocatorException e) {
			TestLog.info("Err: InvalidLocatorException " + e.getMessage()+" "
					+ e.getMessageId());
			setResult(FAIL);

		} catch (StreamException e) {
			TestLog.info("Err: StreamException " + e.getMessage()+" "
					+ e.getMessageId());
			setResult(FAIL);

		} catch (InvalidParameterException e) {
			TestLog.info("Err: InvalidParameterException " + e.getMessage()+" "
					+ e.getMessageId());
			setResult(FAIL);

		}
		TestLog.debug("Reviewbuffer Test case 23 execute() : End");
	}

	public void unInit() {
		TestLog.debug("Reviewbuffer Test case 23 unInit() : Start");
		
		try {
		  streamManager.deRegisterListener(RB_LISTENER, this);
		} catch (InvalidParameterException e) {
			TestLog.info("Err: InvalidParameterException " + e.getMessage()+" "
					+ e.getMessageId());
			setResult(FAIL);

		}
		catch(Exception e){
			TestLog.info("Err: InvalidParameterException" + e.getMessage());
			setResult(FAIL);
		}
		availableServiceList.destroy();
		if (rbNotificationRecieved && !ismultipleNotificationRecieved) {
			setResult(FAIL);
		} else {
			TestLog
					.debug("[ReviewBufferTestCase23] [unInit] Multiple notification recieved for RB Start "
							+ rbNotificationRecieved
							+ " ismultipleNotificationRecieved "
							+ ismultipleNotificationRecieved);
			setResult(PASS);
		}
		serviceSelector=null;
		streamManager=null;
		timerManager=null;
		tuner=null;
		serviceList=null;
		 
		
		System.gc();

		TestLog.debug("Reviewbuffer Test case 23 unInit() : End");
	}

	public void rbStateChanged(int newState) {
		TestLog.debug("[ReviewBufferTestCase23] [rbStateChanged] new State"
				+ newState);

		
			if (newState == RB_STARTED) 
			{	
				System.out.println("rb started");  
				rbNotificationRecieved = true;
				notifcount++;
				
				try {
					TestLog
							.debug("[ReviewBufferTestCase23] [rbStateChanged] Perform tuning");
					TestLog
					.debug("[ReviewBufferTestCase23] [rbStateChanged] inside if block new state="+ newState);
               if(notifcount==1 && !firsttunestatus){
            	   
					// Force Tune to the same channel should restart RB
            	    firsttunestatus=true;
					TestLog.debug("Tuning to Same channel ");
					tuner.tuneToChannelByIndex(ServiceListHelper.DEFAULT_INDEX);
					stall(stall1*4);
					TestLog.debug("Tuned to Same Channel");
					timerManager.registerTimerListener(this);
					// Wait for 15 seconds for RB notification
					timerManager.setWaitTime(stall2);
                   }
               else  if(notifcount>1) {
   				ismultipleNotificationRecieved = true;
   				TestLog
   						.debug("[ReviewBufferTestCase23] [rbStateChanged] Multiple Notification Recieved");
   			}
               else if(notifcount==1 && firsttunestatus)
   			{
   				ismultipleNotificationRecieved = false;
   				TestLog
   				.debug("[ReviewBufferTestCase23] [rbStateChanged] Multiple Notification not Recieved");
   				
   				
   			}
   			

				} catch (IllegalArgumentException e) {
					TestLog.info("Err: IllegalArgumentException " + e.getMessage());
					setResult(FAIL);
				}  catch (InvalidParameterException e) {
					TestLog.info("Err: InvalidParameterException" + e.getMessage()+" "
							+ e.getMessageId());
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
			}
			
		if(newState == RB_STOPPED)
			{
				TestLog.debug("state in if block of RBSTOPPED =" +newState);
			 TestLog.debug("review buffer stopped waiting to start");
			 stall(stall15);
			}
	}
	public void waitTimeComplete() {
		TestLog.debug("Reviewbuffer Test case 23 waitTimecomplete");
		
		try {
            
			// After 15 seconds tune to different channel this to perform a
			// cleanup or to stop RB
			tuner.channelUp();
			stall(stall1);
			 }
		   catch (InvalidLocatorException e) {
			TestLog.info("Err: InvalidLocatorException" + e.getMessage()+" "
					+ e.getMessageId());
			setResult(FAIL);
		} catch (StreamException e) {
			TestLog.info("Err: StreamException " + e.getMessage()+" "
					+ e.getMessageId());
			setResult(FAIL);
		} 
		  catch (Exception e) {
			TestLog.info("Err: Exception" + e.getMessage());
			setResult(FAIL);
		}
	}

}

/*****************************************************************************
 *  Copyright (c) 2009  : CISCO Video Technologies Pvt. Ltd.
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in NDS Ltd. without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 *****************************************************************************
 *
 *  Project Name            :  EPG Engine DROID
 *  Task/Module Name   		:  SkippedChannel
 *  File Name               :  SkipChannel_002_AddServiceInSkipListAndTuneSameService.java
 *  Author                  :  Asif Kamal
 *
 *****************************************************************************
 */

package com.nds.droid.app.testcases.SkippedChannel;

import com.nds.core.ObjectNotCreatedException;
import com.nds.droid.app.helper.ServiceListHelper;
import com.nds.droid.app.helper.ServiceSelector;
import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;
import com.nds.epg.appbase.InvalidLocatorException;
import com.nds.epg.appbase.InvalidParameterException;
import com.nds.epg.servicequery.EPGServiceList;
import com.nds.epg.si.service.DVBService;
import com.nds.epg.stream.Stream;
import com.nds.epg.stream.StreamException;
import com.nds.epg.stream.StreamListener;
import com.nds.epg.stream.StreamManager;
import com.nds.epg.stream.StreamStateListener;
import com.nds.epg.stream.StreamType;
import com.nds.epg.system.persistentstore.PersistentStoreException;

/*
 * add a service in the "skip services list" and tune the same service, check for tuned notification
 * 
 * Steps
 * ::::::::::::::::::::::::
 * remove all skip services
 *add service to skip list
 *create skip list
 *tune skipped service 
 *receive tuned notification
 *pass the testcase if receiving tuned notification for skipped service
 *::::::::::::::::::::::::::
 */

public class SkipChannel_002_AddServiceInSkipListAndTuneSameService  extends TestCase implements StreamStateListener {

	private String testCaseName = "SkipChannel_002_AddServiceInSkipListAndTuneSameService";
	ServiceListHelper serviceListHelper = null;
	ServiceSelector serviceSelector = null;
	EPGServiceList serviceList = null;
	DVBService service = null;
	DVBService serviceForMatch = null;
    EPGServiceList epgSkippedServiceList = null;
    StreamManager streamManager = null;
    private boolean result = false;
    
	public boolean init(String sequenceId, TestCaseParam param) {
		TestLog
		.debug(testCaseName + "  init() : Start ");
	     boolean status = true;
	     try {
	    	 streamManager = StreamManager.getInstance();
	    	 serviceListHelper = new ServiceListHelper();
	    	 serviceListHelper
	    	 	.removeAllSkippedServices();	 
	     	} catch (InvalidParameterException e) {
				TestLog
				.debug("InvalidParameterException in init");
				status = false;
			} catch (ObjectNotCreatedException e) {
				TestLog
				.debug("ObjectNotCreatedException in init");
				status = false;
			} catch (PersistentStoreException e) {
				TestLog
				.info("PersistentStoreException in init");
				status = false;
			}
			TestLog
			.debug(testCaseName + "  init() : end ");
			return status;
	}

	public void execute() {	
		TestLog
		.debug(testCaseName + "  execute() : Start ");
		 boolean serviceAdded = false;
	     try {
	    	 serviceList =  serviceListHelper
							.getServiceListWithAllServices();
			TestLog
			.debug("Service list size : " + serviceList.size());
			if ((serviceList != null)
					&& (serviceList.size() > SkippedChannelSuite.ZERO_VALUE_MASK)) {		
				service = (DVBService) serviceList
							.get(SkippedChannelSuite.ZERO_INDEX_MASK);
				} else {
					/*FAIL THE TEST CASE */
					TestLog.debug("Service lit is empty. Testcase failed");
				}
	            if (service != null)
	            {
	                serviceListHelper
	                	.addServiceToSkippedList(service);
	                serviceAdded = true;
	            }
	            else 
	            {
	                TestLog
	               	.debug("NULL service. Testcase failed");  
	            } 
	            if (serviceAdded)
	            {
	                TestLog
	               	.debug("Channel number added to skipped list : "
	               			+ service.getServiceChannelNumber());
	                /*
	                 *creating the epgServiceList again after adding the skipped channel
	                 */
	                epgSkippedServiceList = serviceListHelper
	                						.getSkippedServiceList();
	                if((epgSkippedServiceList!= null)
	                		&& (epgSkippedServiceList.size() > SkippedChannelSuite.ZERO_VALUE_MASK)) {
	                	TestLog
	                	.debug("after adding skipped  list is : "+epgSkippedServiceList.size());
	                	/*
	                	 *getting the skipped service which is currently added to the skipped list
	                	 */
	                	serviceForMatch = (DVBService) epgSkippedServiceList
	                						.get(SkippedChannelSuite.ZERO_INDEX_MASK);
	                	/*
	                	 *checking the skipped service with the same dvb service which is currently added to the skip list 
	                	 */
	                	if(service.getServiceChannelNumber() == serviceForMatch.getServiceChannelNumber())
	                	{
	                		streamManager
	                			.registerListener(StreamListener.STREAM_STATE_LISTENER, this);
							TestLog
								.debug("registering the streamStateListener");
							/*
							 *tuning to live the same service which is currently added to the skip list 
							 */
	                		streamManager
	                			.tune(serviceForMatch.getServiceLocator(), true);
	                		stall(SkippedChannelSuite.STALL_WAIT_TIME);
	                		TestLog
							.debug("tuned for the skipped service");
	                	}
	                }
	            } else {
	                TestLog
	                .debug("Service not added to skipped list");   
	            }
	        } catch (InvalidParameterException e) {
	            TestLog
	            .debug("Invalid parameter exception in execute");    
	        } catch (PersistentStoreException e) {
	            TestLog
	           	.debug("PersistentStoreException in execute");
	        } catch (IllegalArgumentException e) {
	            TestLog
	           	.debug("IllegalArgumentException in execute");
	        } catch (ObjectNotCreatedException e) {
	        	TestLog
            	.debug("ObjectNotCreatedException in execute");
			} catch (InvalidLocatorException e) {
				TestLog
            	.debug("InvalidLocatorException in execute");
			} catch (StreamException e) {
				TestLog
            	.debug("StreamException in execute");
			}
			TestLog
			.debug(testCaseName + "  execute() : end ");
	}
	
	public void unInit() {
		TestLog
		.debug(testCaseName + "  execute() : start ");
        if(result) {
            setResult(PASS);
        } else {
            setResult(FAIL);
        }
        if(serviceList != null) {
        	serviceList.destroy();
        	serviceList = null;
        }
        if(epgSkippedServiceList != null) {
        	epgSkippedServiceList.destroy();
        	epgSkippedServiceList = null;
        }
        try {
        	streamManager
        		.deRegisterListener(StreamStateListener.STREAM_STATE_LISTENER, this);
        	 /*
             *clearing the skipped list 
             */
           serviceListHelper
           		.removeAllSkippedServices();
        } catch (PersistentStoreException e) {
        	TestLog
        	.debug("PersistentStoreException in uninit");
        } catch (InvalidParameterException e) {
        	TestLog
        	.debug("InvalidParameterException in uninit");
        } catch (ObjectNotCreatedException e) {
        	TestLog
        	.debug("ObjectNotCreatedException in uninit");
        }
        serviceListHelper = null;
        streamManager = null;
        service = null;
        serviceForMatch = null;
        TestLog
		.debug(testCaseName + "  execute() : end ");
	}

	public void streamStateChanged(int streamType, int newState) {
		TestLog
		.debug(testCaseName + "  streamStateChanged() : start ");		
		if((streamType == StreamType.LIVE) 
					&& (newState == StreamStateListener.STREAM_STARTED )) {
			try {
				/*
				 *getting the current stream and checking with the service which is currently added to the skip list, 
				 *if match, testcase is passed 
				 */
				Stream stream = streamManager.getStream();
				DVBService tunedService = (DVBService) stream.getService();
				if(tunedService.getServiceChannelNumber() == service.getServiceChannelNumber())	{	
					result = true;
					
					/*
					 *stopping the current decoding stream 
					 */
					stream.stop();
					TestLog
					.debug("Inside streamStateChanged : testcase passed");
					stall(SkippedChannelSuite.ZERO_WAIT_TIME);
				} else {
					TestLog
					.info("tunedService is not equal to normal service");
				}
			} catch (StreamException e) {
				TestLog
				.debug("inside streamStateChanged StreamException");
			}					
		}
		TestLog
		.debug(testCaseName + "  streamStateChanged() : end ");
	}
}

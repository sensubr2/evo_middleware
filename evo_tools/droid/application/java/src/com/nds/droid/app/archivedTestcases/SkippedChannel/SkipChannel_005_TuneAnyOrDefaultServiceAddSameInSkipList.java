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
 *  File Name               :  SkipChannel_005_TuneAnyOrDefaultServiceAddSameInSkipList.java
 *  Author                  :  Asif Kamal
 *
 *****************************************************************************
 */

package com.nds.droid.app.testcases.SkippedChannel;

import com.nds.core.ObjectNotCreatedException;
import com.nds.droid.app.helper.ParameterExtractor;
import com.nds.droid.app.helper.ServiceListHelper;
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
 *tune to any/default service then add the same service in the "skip services list", then check the skip list 
 *and current stream after adding to the skip list 
 *
 *Steps
 *:::::::::::::::::::::::::::::::::::::::::::::::::::
 *tune service 
 *receive tuned notification
 *remove all skipped services
 *add tuned service to skip list
 *create skip list
 *tuned service should be added to skip list
 *pass the testcase if tuned service added to skip list
 *:::::::::::::::::::::::::::::::::::::::::::::::::::::
 */

public class SkipChannel_005_TuneAnyOrDefaultServiceAddSameInSkipList extends TestCase implements StreamStateListener {
	
	private String testCaseName = "SkipChannel_005_TuneAnyOrDefaultServiceAddSameInSkipList";
	ServiceListHelper serviceListHelper = null;
	TestCaseParam tcp = null;
	EPGServiceList serviceList = null;
	DVBService service = null;
	DVBService serviceForMatch = null;
    EPGServiceList epgSkippedServiceList = null;
    StreamManager streamManager = null;
    private boolean result = false;
    private boolean streamStarted = false;
    
	public boolean init(String sequenceId, TestCaseParam param) {
		TestLog
		.debug(testCaseName + "  init() : Start ");
		 tcp = param;
	     boolean status = true;
	     int index = 0;
	     try {
	    	 streamManager = StreamManager.getInstance();
	    	 serviceListHelper = new ServiceListHelper();
	    	 
	    	 /*
             *creating the dvb service list 
             */
	    	 serviceList = serviceListHelper
            				.getServiceListWithAllServices();
	    	 if ((serviceList != null)
	    			 && (serviceList.size() > SkippedChannelSuite.ZERO_VALUE_MASK)) {
	    		 
	    		 TestLog
	    		 .debug("Service list size : " + serviceList.size());
	    		 index = serviceList
	    		 		.findService(ParameterExtractor.getIntParamValue(tcp, "serviceChannel"));
	    		 TestLog
	    		 .info("index no is : "+index);
	    		 service = (DVBService) serviceList
               				.get(index);						
	    		 streamManager
	    		 	.registerListener(StreamListener.STREAM_STATE_LISTENER, this);
	    		 TestLog
	    		 .debug("registering the streamStateListener");
                if(service != null) {
					streamManager
						.tune(service.getServiceLocator(), true); 
					stall(SkippedChannelSuite.STALL_WAIT_TIME);
					TestLog
					.debug("tuned for the normal service");
                } else {
                	/*FAIL THE TEST CASE */
                	TestLog
                	.debug("Service null Testcase failed");
                	status = false;
                }
            } else {
            	/*FAIL THE TEST CASE */
                TestLog
                .debug("Service lit is empty. Testcase failed");
                status = false;
            }
		} catch (InvalidParameterException e) {
			TestLog
	    	.debug("InvalidParameterException");
		} catch (InvalidLocatorException e) {
			TestLog
	    	.debug("InvalidLocatorException");
		} catch (StreamException e) {
			TestLog
	    	.debug("StreamException");
		} catch (ObjectNotCreatedException e) {
			TestLog
	    	.debug("ObjectNotCreatedException");
		}
		TestLog
		.debug(testCaseName + "  init() : end ");
         return status;
	}

	public void execute() {
		TestLog
		.debug(testCaseName + "  execute() : Start ");
		 if(streamStarted) {
			 boolean serviceAdded = false;
			 try {
				 serviceListHelper
				 	.removeAllSkippedServices();
				 if (service != null) {
					 serviceListHelper
					 	.addServiceToSkippedList(service);
					 serviceAdded = true;
	            } else  {
	            	/*FAIL THE TEST CASE */
	            	TestLog
	            	.debug("NULL service. Testcase failed");  
	            } 
	            if (serviceAdded) {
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
	                	TestLog
            			.debug(" skipped service channel no. : "+serviceForMatch.getServiceChannelNumber());
	                	
	                	/*
	                	 *checking the skipped service with the same dvb service which is currently added to the skip list 
	                	 */
	                	if(service.getServiceChannelNumber() == serviceForMatch.getServiceChannelNumber()) {
	                		TestLog
	                		.debug(" normal and skipped channel matched");
	                		/*
	        				 *getting the current stream and checking with the service which is currently added to the skip list, 
	        				 *if match, testcase is passed 
	        				 */
	                		try {
	            				Stream stream = streamManager.getStream();
	            				DVBService tunedService = (DVBService) stream.getService();
	            				TestLog
	            				.debug(" current stream service channel no. : "+tunedService.getServiceChannelNumber());
	            				if(tunedService.getServiceChannelNumber() == service.getServiceChannelNumber()) {
	            					result = true;
	            					stream.stop();
	            					TestLog
	            					.info("tunedService matched with normal service");
	            				} else {
	            					/*FAIL THE TEST CASE */
	            					TestLog
	            						.info("tunedService is not equal to normal service");
	            				}
	            			} catch (StreamException e) {
	            				TestLog
	            				.debug("inside streamStateChanged StreamException");
	            			}	
	                	} else {
	                		/*FAIL THE TEST CASE */
	                		TestLog
    						.info("skip service is not equal to normal service");
	                	}
	                } else {
	                	/*FAIL THE TEST CASE */
	                	TestLog
						.info("epgSkippedServiceList is null or less than zero");
	                }
	            } else {
	            	/*FAIL THE TEST CASE */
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
			 }
		 }
		 TestLog
		.debug(testCaseName + "  execute() : end ");
	}
	
	public void unInit() {
		TestLog
		.debug(testCaseName + "  unInit() : Start ");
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
		.debug(testCaseName + "  unInit() : end ");
	}

	public void streamStateChanged(int streamType, int newState) {
		TestLog
		.debug("Inside streamStateChanged");		
		if( streamType == StreamType.LIVE && newState == StreamStateListener.STREAM_STARTED ) {
			streamStarted = true;
			TestLog
			.debug("Inside streamStateChanged : stream started");	
			stall(SkippedChannelSuite.ZERO_WAIT_TIME);
		} else {
			/*FAIL THE TEST CASE */
			TestLog
			.info("stream not started");
		}
		TestLog	
		.debug("Leaving streamStateChanged");
	}
}

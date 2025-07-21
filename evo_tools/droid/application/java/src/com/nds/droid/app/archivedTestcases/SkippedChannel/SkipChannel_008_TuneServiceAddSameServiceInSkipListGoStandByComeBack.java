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
 *  File Name               :  SkipChannel_008_TuneServiceAddSameServiceInSkipListGoStandByComeBack.java
 *  Author                  :  Asif Kamal
 *
 *****************************************************************************
 */

package com.nds.droid.app.testcases.SkippedChannel;

import com.nds.core.ObjectNotCreatedException;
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
import com.nds.epg.system.SystemManager;
import com.nds.epg.system.persistentstore.PersistentStoreException;

/*
 *tune to any service,  add the same service to the "skip services list",
 * then go to the standby and come back from the standby and check the skip list and current stream 
 * 
 * Steps
 * ::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::
 * tune service
 * receive tuned notification 
 * remove all skip services 
 * add tuned service to skip list
 * create skip list
 * set stb to standby mode 
 * set stb to normal mode
 * receive the current stream
 * pass the testcase if current stream is same as that was tuned last.
 * :::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::
 */

public class SkipChannel_008_TuneServiceAddSameServiceInSkipListGoStandByComeBack extends TestCase 
	implements StreamStateListener {

	private String testCaseName = "SkipChannel_008_TuneServiceAddSameServiceInSkipListGoStandByComeBack";
	EPGServiceList serviceList = null;
	DVBService service = null;
	DVBService serviceForMatch = null;
    EPGServiceList epgSkippedServiceList = null;
    StreamManager streamManager = null;
    private boolean result = false;
    private boolean streamStarted = false;
    ServiceListHelper serviceListHelper = null;
    
	public boolean init(String sequenceId, TestCaseParam param) {
		TestLog
		.debug(testCaseName + "  init() : Start ");
	     boolean status = true;
	     streamManager = StreamManager.getInstance();
	     try {
	    	 serviceListHelper = new ServiceListHelper();
	    	 serviceListHelper
	    	 	.removeAllSkippedServices();  
	    	 
	    	 /*
	    	  *creating the dvb service list 
	    	  */
	    	 serviceList =  serviceListHelper
         					.getServiceListWithAllServices();
	    	 if ((serviceList != null)
	    			 && (serviceList.size() > SkippedChannelSuite.ZERO_VALUE_MASK)) {
	    		 TestLog
   		 		.debug("Service list size : " + serviceList.size());
	    		 service = (DVBService) serviceList
             				.get(SkippedChannelSuite.ZERO_INDEX_MASK);
	    		 streamManager
 					.registerListener(StreamListener.STREAM_STATE_LISTENER, this);
	    		 TestLog
	    		 .debug("SkipChannel_001_AddServiceInSkipList : registering the streamStateListener");
	    		 if(service != null) {	 
	    			 streamManager
	    			 	.tune(service.getServiceLocator(), true); 
	    			 stall(SkippedChannelSuite.STALL_WAIT_TIME);
	    			 TestLog
	    			 .debug("SkipChannel_001_AddServiceInSkipList :  tuned for the normal service");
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
	    	 .debug("InvalidParameterException in init");
	    	 status = false;
	     } catch (ObjectNotCreatedException e) {
	    	 TestLog
	    	 .debug("ObjectNotCreatedException in init");
	    	 status = false;
	     } catch (PersistentStoreException e) {
	    	 TestLog
	    	 .debug("PersistentStoreException in init");
	    	 status = false;   
	     } catch (InvalidLocatorException e) {
	    	 TestLog
	    	 .debug("InvalidLocatorException in init");
	    	 status = false;   
	     } catch (StreamException e) {
			TestLog
      		.debug("StreamException in init");
			status = false;   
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
				if (service != null) {
					serviceListHelper
                		.addServiceToSkippedList(service);
					serviceAdded = true;
            } else {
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
            					/*
            					 *setting STB to the standby mode
            					 */
            					SystemManager.getInstance()
            						.setSTBOperatingMode(SystemManager.OPERATING_MODE_STANDBY);
            					TestLog
        						.debug("now STB in OPERATING_MODE_STANDBY mode");
            					
            					/*
            					 *setting STB to the normal mode
            					 */
            					if(SystemManager.getInstance().getSTBOperatingMode() == SystemManager.OPERATING_MODE_STANDBY) {
            						SystemManager.getInstance()
            							.setSTBOperatingMode(SystemManager.OPERATING_MODE_NORMAL);
            						TestLog
            						.debug("now STB in OPERATING_MODE_NORMAL mode");
            					} else {
            						/*FAIL THE TEST CASE */
            						TestLog
            						.info("stb not in OPERATING_MODE_STANDBY");
            					}
            					
            					if(SystemManager.getInstance().getSTBOperatingMode() == SystemManager.OPERATING_MODE_NORMAL) {
            						try {	
            							Stream stream1 = streamManager.getStream();
            							DVBService tunedService1 = (DVBService) stream1.getService();
            							TestLog
            							.debug(" current stream service channel no. : "+tunedService.getServiceChannelNumber());
            							if(tunedService1.getServiceChannelNumber() == service.getServiceChannelNumber()) {
            								TestLog
            								.debug("inside standbyStatusChanged in normal mode, tuned service is same which was tuned last ");
            								result = true;
            								
            								/*
            								 *stopping the current decoding stream 
            								 */
            								stream1.stop();
            								stall(SkippedChannelSuite.ZERO_WAIT_TIME);
            							} else {
            								/*FAIL THE TEST CASE */
            								TestLog
            								.info("tunedService1 not matched with normal service, so testcsae failed");
            							}
            							} catch (StreamException e) {
            								TestLog
            								.debug("inside standbyStatusChanged StreamException");
            							}
            					} else {
            						/*FAIL THE TEST CASE */
            						TestLog
            						.info("stb not in OPERATING_MODE_NORMAL");
            					}
            				} else {
            					/*FAIL THE TEST CASE */
            					TestLog
            					.info("tunedService is not matched with normal service");
            				}
            			} catch (StreamException e) {
            				TestLog
            					.debug("StreamException in execute");
            			}	
                	} else {
                		/*FAIL THE TEST CASE */
                		TestLog
                		.info("serviceForMatch not matching with normal service");
                	}
                } else {
                	/*FAIL THE TEST CASE */
                	TestLog
                	.info("epgSkippedServiceList is null or zero");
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
	 .debug(testCaseName + "  execute() : end");	
	}

	public void unInit() {
		TestLog
		.debug(testCaseName + "  unInit() : start");
		if(result) {
			setResult(PASS);
		}	else {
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
		streamManager = null;
		service = null;
		serviceForMatch = null;
		serviceListHelper = null;
		TestLog
		.debug(testCaseName + "  unInit() : end");	
	}

	public void streamStateChanged(int streamType, int newState) {
		TestLog
		.debug("Inside streamStateChanged");		
		if( streamType == StreamType.LIVE && newState == StreamStateListener.STREAM_STARTED )
		{
			streamStarted = true;
			TestLog
				.debug("Inside streamStateChanged : stream started");	
			stall(SkippedChannelSuite.ZERO_WAIT_TIME);
		}
		TestLog
		.debug("Leaving streamStateChanged");	
	} 
}

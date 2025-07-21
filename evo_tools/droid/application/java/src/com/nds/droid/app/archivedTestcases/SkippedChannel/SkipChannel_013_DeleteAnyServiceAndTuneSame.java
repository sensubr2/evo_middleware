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
 *  File Name               :  SkipChannel_013_DeleteAnyServiceAndTuneSame.java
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
import com.nds.epg.si.service.InvalidServiceException;
import com.nds.epg.stream.Stream;
import com.nds.epg.stream.StreamException;
import com.nds.epg.stream.StreamListener;
import com.nds.epg.stream.StreamManager;
import com.nds.epg.stream.StreamStateListener;
import com.nds.epg.stream.StreamType;
import com.nds.epg.system.persistentstore.PersistentStoreException;
import com.nds.epg.system.persistentstore.PersistentStoreManager;

/*
 * delete any service from the skip service list and tune the same service, see for tuned notification 
 * 
 * Steps
 * :::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::
 * remove all skip services
 * add service to skip list
 * create skip list
 * delete same service from skip list
 * tune same services
 * receive tuned notification
 * pass the testcase if getting tuned notification for deleted service from skip list, after tuning
 * ::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::
 * 
 */

public class SkipChannel_013_DeleteAnyServiceAndTuneSame extends TestCase implements StreamStateListener {

	private String testCaseName = "SkipChannel_013_DeleteAnyServiceAndTuneSame";
	ServiceListHelper serviceListHelper = null;
	EPGServiceList serviceList = null;
	DVBService service = null;
    EPGServiceList epgSkippedServiceList = null;
    DVBService serviceForSkipMatch = null;
    PersistentStoreManager persistentStoreManager = null;
    private boolean result = false;

	public boolean init(String sequenceId, TestCaseParam param) {
		TestLog
		.debug(testCaseName + "  init() : Start ");
		boolean status = false;
		try {
			serviceListHelper = new ServiceListHelper();
			serviceListHelper
				.removeAllSkippedServices();
	       
			/*
			 *adding service to the skipped list 
			 */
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

				if (service != null) {
					serviceListHelper
						.addServiceToSkippedList(service);
					TestLog
					.debug("Channel number and name added to skip list : "
							+ service.getServiceChannelNumber()+" "+service.getServiceName());
					
					/*
					 * creating the epgServiceList after adding the skipped
					 * channel
					 */	
					if(serviceList != null) {
						serviceList.destroy();
						serviceList = null;
						TestLog
			    		.info("serviceList destroyed");
					}
					epgSkippedServiceList = serviceListHelper
										.getSkippedServiceList();
					if ((epgSkippedServiceList != null)
							&& (epgSkippedServiceList.size() > SkippedChannelSuite.ZERO_VALUE_MASK)) {
						TestLog
						.debug("after adding skipped  list is : "+ epgSkippedServiceList.size());
						
						/*
						 * getting the skipped service which is currently added to
						 * the skipped list
						 */			
						serviceForSkipMatch = (DVBService) epgSkippedServiceList
												.get(SkippedChannelSuite.ZERO_INDEX_MASK);
						
						/*
						 * checking the skipped service with the same dvb service
						 * which is currently added to the skip list
						 */
						if ((serviceForSkipMatch != null)
								&& (service.getServiceChannelNumber() == serviceForSkipMatch
										.getServiceChannelNumber())) {
							TestLog
							.debug("after adding, skipped service matched with normal service ");
							status = true;
						} else {
							/*FAIL THE TEST CASE */
							TestLog
							.debug("skipped service not matching with normal service");
						}  
					} else {
						/*FAIL THE TEST CASE */
						TestLog
							.info("epgSkippedServiceList is null or zero");
					}
				} else {
					/*FAIL THE TEST CASE */
					TestLog
					.info("service is null");
				}
		}catch (InvalidParameterException e) {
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
		} catch (InvalidServiceException e) {
			TestLog
       	.debug("InvalidServiceException in execute");
		}
		TestLog
		.debug(testCaseName + "  init() : end ");
		return status;
	}
	
	public void execute() {
		TestLog
		.debug(testCaseName + "  execute() : Start ");
		boolean removeService = false;
		try {
			if(epgSkippedServiceList != null) {
				epgSkippedServiceList.destroy();
				epgSkippedServiceList = null;
			}
			epgSkippedServiceList = serviceListHelper
									.getSkippedServiceList();
			if((epgSkippedServiceList != null) 
					&& (epgSkippedServiceList.size() > SkippedChannelSuite.ZERO_VALUE_MASK)) {
				TestLog
		 		.debug("epgSkippedServiceList: inside excute size is : "+epgSkippedServiceList.size());
				
				 /* 
				  * remove service from skip list
				  */
				TestLog
		 		.debug("service channel no going to remove is : "+service.getServiceChannelNumber());
				removeService = epgSkippedServiceList
								.remove(service);
				TestLog
		 		.debug("removeService value is : "+removeService);
				if(removeService) {
					persistentStoreManager = PersistentStoreManager
				 							.getInstance();
					persistentStoreManager
			     		.commit(EPGServiceList.LIST_CATEGORY_SKIPPED_SERVICES);
					TestLog
					 .debug("Channel number removed from the skipped list : "
							 + service.getServiceChannelNumber());
					
					 /*
					  *creating again skip list after deleting skipped service 
					  */
					 if(epgSkippedServiceList != null) {
						 epgSkippedServiceList.destroy();
						 epgSkippedServiceList = null;
						 TestLog
						 .info("epgSkippedServiceList destroyed");
					 }
					 epgSkippedServiceList = serviceListHelper
					 						.getSkippedServiceList();
					 TestLog
					 .info("epgSkippedServiceList after removing : "+epgSkippedServiceList.size());
				 
					 if((epgSkippedServiceList != null) 
							 && (epgSkippedServiceList.size() == SkippedChannelSuite.ZERO_VALUE_MASK)) {
						 StreamManager.getInstance()
         					.registerListener(StreamListener.STREAM_STATE_LISTENER, this);
						 TestLog
						 .debug("registering the streamStateListener");
						 StreamManager.getInstance()
         					.tune(service.getServiceLocator(), true);
						 stall(SkippedChannelSuite.STALL_WAIT_TIME);
						 TestLog
						 .debug("tuned for the skipped service");
					 } else {
						 /*FAIL THE TEST CASE */
						 TestLog
						 .info("epgSkippedServiceList is null or greater than zero");
					 }
			 } else {
				 /*FAIL THE TEST CASE */
				 TestLog
			 		.debug("could not remove the service from skip list");	
			 }
		 } else {
			 /*FAIL THE TEST CASE */
			 TestLog
			 .info("epgSkippedServiceList is null or zero");
		 }
		} catch (InvalidParameterException e) {
			TestLog
			.debug("IllegalArgumentException in execute");
		}  catch (InvalidLocatorException e) {
			TestLog
			.debug("InvalidLocatorException in execute");
		} catch (StreamException e) {
			TestLog
			.debug("StreamException in execute");
		} catch (ObjectNotCreatedException e) {
			TestLog
			.debug("ObjectNotCreatedException in execute");
		} catch (PersistentStoreException e) {
			TestLog
			.debug("PersistentStoreException in execute");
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
			StreamManager.getInstance()
				.deRegisterListener(StreamStateListener.STREAM_STATE_LISTENER, this);
			serviceListHelper
        		.removeAllSkippedServices();
		} catch (PersistentStoreException e) {
			TestLog
			.debug("PersistentStoreException in uninit()");
		} catch (InvalidParameterException e) {
			TestLog
			.debug("InvalidParameterException in un init()");
		} catch (ObjectNotCreatedException e) {
			TestLog
			.debug("ObjectNotCreatedException in un init()");
		}
		persistentStoreManager = null;
		service = null;
		serviceForSkipMatch  =null;
		TestLog
		.debug(testCaseName + "  unInit() : end ");
	}

	public void streamStateChanged(int streamType, int newState) {
		TestLog
		.debug("Inside streamStateChanged");		
		if((streamType == StreamType.LIVE) 
					&& (newState == StreamStateListener.STREAM_STARTED )) {
			try {
				Stream stream = StreamManager.getInstance().getStream();
				DVBService tunedService = (DVBService) stream.getService();
				if(tunedService.getServiceChannelNumber() == service.getServiceChannelNumber()) {
					TestLog
					.debug("Inside streamStateChanged : testcase passed");	
					result = true;
					stall(SkippedChannelSuite.ZERO_WAIT_TIME);
				}
			}catch (StreamException e) {
			TestLog
			.debug("inside streamStateChanged StreamException");
			}
		}
		TestLog
		.debug("Leaving streamStateChanged");	
	}
}

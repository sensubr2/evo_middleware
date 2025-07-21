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
 *  File Name               :  SkipChannel_012_DeletingSameServiceTwoTimesFromSkipList.java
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
import com.nds.epg.appbase.InvalidParameterException;
import com.nds.epg.servicequery.EPGServiceList;
import com.nds.epg.si.service.DVBService;
import com.nds.epg.si.service.InvalidServiceException;
import com.nds.epg.system.persistentstore.PersistentStoreException;

/*
 *delete the same service two times from the skip service list 
 *
 * Steps
 * :::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::
 * remove all skip services
 * add service to skip list
 * create skip list
 * delete same service two times from skip list
 * pass the tsetcase if remove() API is returning false, for the second time while deleting same service
 * ::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::
 */

public class SkipChannel_012_DeletingSameServiceTwoTimesFromSkipList extends TestCase {
	
	private String testCaseName = "SkipChannel_012_DeletingSameServiceTwoTimesFromSkipList";
	ServiceListHelper serviceListHelper = null;
	ServiceSelector serviceSelector = null;
	EPGServiceList serviceList = null;
	DVBService service = null;
    EPGServiceList epgSkippedServiceList = null;
    DVBService serviceForSkipMatch = null;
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
					epgSkippedServiceList = serviceListHelper
										.getSkippedServiceList();
					if ((epgSkippedServiceList != null)
							&& (epgSkippedServiceList.size() > SkippedChannelSuite.ZERO_VALUE_MASK)) {
						TestLog.debug("after adding skipped  list is : "
								+ epgSkippedServiceList.size());
						
						/*
						 * getting the skipped service which is currently added to
						 * the skipped list
						 */
						serviceForSkipMatch = (DVBService) epgSkippedServiceList
												.get(SkippedChannelSuite.ZERO_VALUE_MASK);
						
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
							.debug("skipped service not matching with normal  ");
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
				 TestLog
				 .info("epgSkippedServiceList destroyed");
			 }
			 epgSkippedServiceList = serviceListHelper
										.getSkippedServiceList();
			 TestLog
			 .debug("epgSkippedServiceList: inside excute size is : "+epgSkippedServiceList.size());
			
			 if((epgSkippedServiceList != null) 
					 && (epgSkippedServiceList.size() > SkippedChannelSuite.ZERO_VALUE_MASK)) {
				 
				 /* 
				  * remove service for first time
				  */
				 removeService = epgSkippedServiceList
				 					.remove(service);
				 if(removeService) {
					 TestLog
					 .debug("Current Channel number removed from the skipped list : "
							 + service.getServiceChannelNumber());
					 
					 /* 
					  * remove service for second time
					  */
					 removeService = epgSkippedServiceList
					 					.remove(service);
					 if(!removeService) {
						 result = true;
						 TestLog
						 .debug("could not remove the service from list for second time, so testcase passed");
					 } else {
						 /*FAIL THE TEST CASE */
						 TestLog
						 .info("service is removed for second time, means testcase failed  ");
					 }
				 } else {
					 /*FAIL THE TEST CASE */
					 TestLog
			 		.debug("could not remove the service from list for first time");	
				 }
			 } else {
				 /*FAIL THE TEST CASE */
				 TestLog
				 .info("epgSkippedServiceList is null or zero");
			 }
		 } catch (ObjectNotCreatedException e) {
			TestLog
			.info("ObjectNotCreatedException in execute");
		} catch (InvalidParameterException e) {
			TestLog
			.info("InvalidParameterException in execute");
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
		service = null;
		serviceForSkipMatch  =null;
		serviceListHelper =  null;
		TestLog
		.debug(testCaseName + "  unInit() : end ");
	}
}

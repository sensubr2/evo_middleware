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
 *  File Name               :  SkipChannel_011_AddingSameServiceTwoTimesToSkipList.java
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
import com.nds.epg.appbase.InvalidParameterException;
import com.nds.epg.servicequery.EPGServiceList;
import com.nds.epg.si.service.DVBService;
import com.nds.epg.system.persistentstore.PersistentStoreException;

/*
 *add the same service to the skipped service list two times and check the skipped service list.
 *
 * Steps
 * :::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::
 * remove all skip services
 * add the same service two times to the skip list
 * create the skip list 
 * pass the testcase if service is present only one time in the skip list
 * ::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::
 */

public class SkipChannel_011_AddingSameServiceTwoTimesToSkipList extends TestCase {

	private String testCaseName = "SkipChannel_011_AddingSameServiceTwoTimesToSkipList";
	TestCaseParam tcp = null;
	ServiceListHelper serviceListHelper = null;
	EPGServiceList serviceList = null;
	DVBService service = null;
	DVBService serviceForMatch = null;
    EPGServiceList epgSkippedServiceList = null;
    private boolean result = false;
    
    public boolean init(String sequenceId, TestCaseParam param) {
    	TestLog
		.debug(testCaseName + "  init() : Start ");
    	boolean status = true;
		try {
			tcp = param;
			serviceListHelper = new ServiceListHelper();
			serviceListHelper
				.removeAllSkippedServices();	
		} catch (InvalidParameterException e) {
			TestLog.debug("InvalidParameterException in init ");
			status = false;
		} catch (ObjectNotCreatedException e) {
			TestLog.debug("ObjectNotCreatedException in init");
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
		 boolean serviceAddedForFirstTime = false;
		 boolean serviceAddedForSecondTime = false;
		 int index = 0;
		 try {
			 serviceList =  serviceListHelper
			 				.getServiceListWithAllServices();
			 TestLog
			 .debug("Service list size : " + serviceList.size());
			 if ((serviceList != null)
					 && (serviceList.size() > SkippedChannelSuite.ZERO_VALUE_MASK)) {
				 index = serviceList
 		 				.findService(ParameterExtractor.getIntParamValue(tcp, "PPVChannel"));
				 TestLog
				 .info("index no is : "+index);
				 service = (DVBService) serviceList
							.get(index);
				} else {
					/*FAIL THE TEST CASE */
					TestLog
					.debug("Service lit is empty. Testcase failed");
				}
	 
	            if (service != null) {
	            	serviceListHelper
	            		.addServiceToSkippedList(service);
	            	serviceAddedForFirstTime = true;
	            	TestLog
                	.debug("Service added to skipped list for first time : "); 
	            	serviceListHelper
            			.addServiceToSkippedList(service);
	            	serviceAddedForSecondTime = true;
	            	TestLog
                	.debug("Service added to skipped list for second time : ");
	            } else {
	            	/*FAIL THE TEST CASE */
	                TestLog
	                .debug("NULL service. Testcase failed");  
	            } 
	            if (serviceAddedForFirstTime && serviceAddedForSecondTime) {
	                TestLog
	                .debug("Channel number added to skipped list : "
	                		+ service.getServiceChannelNumber());
	                
	                /*
		        	 *again create the skipped service list after adding same service two times
		        	 */
	                epgSkippedServiceList= serviceListHelper
											.getSkippedServiceList();
	                if((epgSkippedServiceList!= null)
	                		&& (epgSkippedServiceList.size() == SkippedChannelSuite.ONE_VALUE_MASK)) {
	                	TestLog
	                	.debug("after adding skipped  list is : "+epgSkippedServiceList.size());
	                	
	                	/*
	                	 *getting skipped service from skip list 
	                	 */
	                	serviceForMatch = (DVBService) epgSkippedServiceList
	                						.get(SkippedChannelSuite.ZERO_INDEX_MASK);
	               		if(service.getServiceChannelNumber() == serviceForMatch.getServiceChannelNumber()) {
	               			result = true;
	               			TestLog
	            			.debug("service matched with normal service, so testcase failed");
		               	} else {
		               		/*FAIL THE TEST CASE */
		               		TestLog
		               		.info("serviceForMatch is not matching with normal service");
		               	}
	                } else {
	                	/*FAIL THE TEST CASE */
	                	TestLog
	            		.debug("epgSkippedServiceList is null or size is greater than one");
	                }
	            } else {
	            	/*FAIL THE TEST CASE */
	            	TestLog
	            	.debug("service not added to the skip list");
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
			serviceListHelper.removeAllSkippedServices();
		} catch (PersistentStoreException e) {
			TestLog
			.debug("PersistentStoreException in uninit");
		} catch (InvalidParameterException e) {
			TestLog
			.debug("InvalidParameterException in uninit");
		} catch (ObjectNotCreatedException e) {
			TestLog
			.debug("ObjectNotCreatedException  in uninit");
		}
		tcp = null;
		service = null;
		serviceForMatch = null;
		TestLog
		.debug(testCaseName + "  unInit() : end ");	
	}    
}

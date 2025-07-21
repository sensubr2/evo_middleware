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
 *  File Name               :  SkipChannel_016_AddServicesInSkipListAndResetNvramWthSkipFilter.java
 *  Author                  :  Asif Kamal
 *
 *****************************************************************************
 */

package com.nds.droid.app.testcases.SkippedChannel;

import com.nds.core.ObjectNotCreatedException;
import com.nds.droid.app.helper.ServiceListHelper;
import com.nds.droid.framework.testapp.TestCaseEx;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;
import com.nds.epg.appbase.InvalidParameterException;
import com.nds.epg.servicequery.EPGServiceList;
import com.nds.epg.si.service.DVBService;
import com.nds.epg.si.service.InvalidServiceException;
import com.nds.epg.system.SystemManager;
import com.nds.epg.system.persistentstore.NvramItemType;
import com.nds.epg.system.persistentstore.PersistentStoreException;
import com.nds.epg.system.persistentstore.PersistentStoreManager;

/*
 *add some services to the skip list and reset the nvram with  NV_SKIPPED_CHANNEL filter set and check the skip list
 *
 * Steps
 * ::::::::::::::::::::::::::::::::::::::::::::::::::
 * remove all skip services
 * add service to skip list
 * create skip list
 * clear NVARAM with  NV_SKIPPED_CHANNEL filter set
 * after clearing NVARAM reboot stb
 * after reboot Skip list should be zero
 * pass the testcase if skip list is zero after reboot
 * :::::::::::::::::::::::::::::::::::::::::::::::::::
 */

public class SkipChannel_016_AddServicesInSkipListAndResetNvramWthSkipFilter extends TestCaseEx {
	
	private String testCaseName = "SkipChannel_016_AddServicesInSkipListAndResetNvramWthSkipFilter";
	EPGServiceList serviceList = null;
	DVBService service = null;
	DVBService serviceForSkipMatch = null;
    EPGServiceList epgSkippedServiceList = null;
    ServiceListHelper serviceListHelper = null;
    private boolean result = false;
    
	public boolean init(String sequenceId, TestCaseParam param) {
		TestLog
		.debug(testCaseName + "  init() : Start ");
	     boolean status = true;
	     try {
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
	    	 .debug("PersistentStoreException in init");
	    	 status = false;   
	     } 
	     TestLog
	     .debug(testCaseName + "  init() : end ");
	     return status;
	}
	
	public void execute() {
		TestLog
		.debug(testCaseName + "  execute() : Start ");
		try {
			serviceList =  serviceListHelper
							.getDigitalTvServiceList();
			TestLog
			.debug("Service list size : " + serviceList.size());
			if ((serviceList != null)
					&& (serviceList.size() > SkippedChannelSuite.ZERO_VALUE_MASK)) {
				service = (DVBService) serviceList
							.get(SkippedChannelSuite.ZERO_INDEX_MASK);
			} else {
				/*FAIL THE TEST CASE */
				TestLog
				.debug("Service lit is empty. Testcase failed");
			}
			if (service != null) {
				serviceListHelper
					.addServiceToSkippedList(service);
				TestLog
				.debug("Channel number and name added to skip list : "	
						+ service.getServiceChannelNumber()+" "+service.getServiceName());
				/*
				 * creating the epgServiceList again after adding the skipped
				 * channel
				 */	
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
						
						/*
						 * setting nvramItemArray value to clear NVRAM
						 */
						int nvramItemArray[] = new int[1];
						nvramItemArray[0] = NvramItemType.NV_SKIPPED_CHANNEL;
						TestLog
	                	.info("nvramItemArray[] value : "+nvramItemArray[0]);
						PersistentStoreManager.getInstance()
							.resetSettings(nvramItemArray); 
						SystemManager
							.getInstance().setupDone(true);
						if(epgSkippedServiceList != null) {
							epgSkippedServiceList.destroy();
							epgSkippedServiceList = null;
		 	               	TestLog
		 	               	.info("destroy in execute after doing all things ");
						}
						
						/*
						 * rebooting stb 
						 */
						setReboot();
						TestLog
						.info("reboot is done");
					} else {
						/* TEST CASE FIALED*/
						TestLog
						.info("serviceForSkipMatch is null or not matching with normal service ");
					}
				} else {
					/* TEST CASE FIALED*/
					TestLog
					.debug("service not added to the skip list or epgServiceList null");
				}
			} else {
				/* TEST CASE FIALED*/
				TestLog
				.debug("Service is null, so test case failed");   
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
		.debug(testCaseName + "  execute() : Start ");
	}
	
	public void unInit() {
		TestLog
		.debug(testCaseName + "  unInit() : Start ");
		if(result) {
			setResult(PASS);
		} else {
			setResult(FAIL);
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
			.debug("PersistentStoreException in uninit");
		} catch (InvalidParameterException e) {
			TestLog
			.debug("InvalidParameterException");
		} catch (ObjectNotCreatedException e) {
			TestLog
			.debug("ObjectNotCreatedException");
		} 
		service = null;
		serviceForSkipMatch = null;
		serviceList = null;
		serviceListHelper = null; 
		TestLog
		.debug(testCaseName + "  unInit() : end ");
	}

	public void resume(String sequenceId, TestCaseParam param) {
		TestLog
		.debug(testCaseName + "  resume() : start ::::::::::: sequenceId::: "+sequenceId);
        try {
        	serviceListHelper = new ServiceListHelper();
        	if(epgSkippedServiceList != null) {
        		
        		epgSkippedServiceList.destroy();
        		epgSkippedServiceList = null;
        		TestLog
        		.info("destroy in execute after doing all things ");
        	}
        	epgSkippedServiceList = serviceListHelper
        							.getSkippedServiceList();
        	
        	/* 
        	 * after clearing NVRAM checking skip list
        	 * */
			if((epgSkippedServiceList != null) 
					&& (epgSkippedServiceList.size() == SkippedChannelSuite.ZERO_VALUE_MASK)) {
				TestLog
				.debug("after resetting skip list from nvram in resume(), list size is : "+epgSkippedServiceList.size());
				result = true;
			} else {
				/* TEST CASE FIALED*/
				TestLog
				.info("epgSkippedServiceList is null greater than zero, so testcase failed");
			}
			} catch (InvalidParameterException e) {
				TestLog
				.info("InvalidParameterException in resume");
			} catch (ObjectNotCreatedException e) {
				TestLog
				.info("ObjectNotCreatedException in resume");
			}
			TestLog
			.debug(testCaseName + "  resume() : end ");
	}	
}

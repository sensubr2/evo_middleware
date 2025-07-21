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
 *  File Name               :  SkipChannel_018_AddMaxServicesInSkipListReboot.java
 *  Author                  :  Asif Kamal
 *
 *****************************************************************************
 */

package com.nds.droid.app.testcases.SkippedChannel;

import java.util.Enumeration;
import java.util.Vector;
import com.nds.core.ObjectNotCreatedException;
import com.nds.droid.app.helper.ServiceListHelper;
import com.nds.droid.framework.testapp.TestCaseEx;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;
import com.nds.epg.appbase.InvalidParameterException;
import com.nds.epg.servicequery.EPGServiceList;
import com.nds.epg.si.service.DVBService;
import com.nds.epg.system.ClientProfile;
import com.nds.epg.system.persistentstore.PersistentStoreException;
import com.nds.epg.system.persistentstore.PersistentStoreManager;

/*
 *add Max services of the dvb service list to the "skip services list" and check skip service list
 *
 * Steps
 * :::::::::::::::::::::::::::::::::::::::::::::::::::::::::::
 * remove all skip services 
 * get getClientMaxNumSkippedService value
 * add services to skip list 
 * create skip list
 * reboot stb if all the services are added to skip list
 * after reboot if all the services added to skip list are still part of skip list, then pass the testcase.
 * ::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::
 */

public class SkipChannel_018_AddMaxServicesInSkipListReboot extends TestCaseEx {

	private String testCaseName = "SkipChannel_018_AddMaxServicesInSkipListReboot";
	ServiceListHelper serviceListHelper = null;
	EPGServiceList serviceList = null;
	DVBService service = null;
	DVBService serviceForMatch = null;
    EPGServiceList epgSkippedServiceList = null;
    PersistentStoreManager persistentStoreManager = null;
    ClientProfile clientProfile = null;
    Vector vectorList = null;
    DVBService serviceOfVectorList = null;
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
				TestLog.debug("InvalidParameterException in init");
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
		 boolean serviceAdded = false;
		 int serviceAdditionCount = 0;
		 int maxClient = 0;
		 int finalResultCount = 0;
		 vectorList = new Vector();
		 try {
			 /*
	       	 *create the skipped service list 
	       	 */
			 epgSkippedServiceList= serviceListHelper
	       							.getSkippedServiceList();
	        	/*
	        	 *creating the instance of clientProfile 
	        	 */
	        	clientProfile = ClientProfile.getInstance();
	        	maxClient = clientProfile.getClientMaxNumSkippedService(DVBService.USER_ID_1);
	        	TestLog
            	.debug("max number of clientProfile : " + maxClient);
	        	
	        	/*
	        	 *creating the service list 
	        	 */
	            serviceList = serviceListHelper
	            				.getDigitalTvServiceList();
	            if((serviceList != null)
	            		&& (epgSkippedServiceList != null)) {
		            TestLog
		            .debug("Service list size : " + serviceList.size());
		            if (serviceList.size() >= maxClient) {
		            	/*
		            	 * adding services to skip list
		            	 * adding services to vector for validating services later
		            	 */
		            	for( int i = 0; i < maxClient; i++) {
		            		service = (DVBService) serviceList.get(i);
		            		if (service != null) {
		            			serviceAdded = epgSkippedServiceList.add(service);
		            			vectorList.addElement(service);
		            		} else  {
		            			/*FAIL THE TEST CASE */
		            			TestLog
			                	.debug("NULL service. Testcase failed");
		            			break;
		            		} 
		            		if(serviceAdded) {
		            			serviceAdditionCount++;
		            		} else {
		            			/*FAIL THE TEST CASE */
		            			break;
		            		}
		            	}
		    
		            	TestLog
		            	.info("serviceAdditionCount and serviceAdded : "+serviceAdditionCount+" "+serviceAdded);
		            /*
		             *after adding the services to the skip list, committing those services
		             */
		            if(serviceAdded 
		            		&& (serviceAdditionCount == maxClient)
		            		&& (vectorList.size() == maxClient)) {
		            	TestLog
            			.debug("Service added to skipped list");
		            	persistentStoreManager = PersistentStoreManager
		            							.getInstance();
		            	persistentStoreManager
	                        .commit(EPGServiceList.LIST_CATEGORY_SKIPPED_SERVICES);
		            	TestLog
                		.debug("Services committed to skipped list");
		            	
		            	 /*
		                 *creating the epgServiceList again after  adding the max skipped channel
		                 */
		            	if(epgSkippedServiceList != null) {
		            		epgSkippedServiceList.destroy();
		            		epgSkippedServiceList = null;
		            	}
		            	epgSkippedServiceList = serviceListHelper
		            								.getSkippedServiceList();
		            	TestLog
                		.debug("after adding skipped  list is : "+epgSkippedServiceList.size());
		                if((epgSkippedServiceList!= null)
		                		&& (epgSkippedServiceList.size() == maxClient)) {
		                	TestLog
		                	.debug("after adding skipped  list is : "+epgSkippedServiceList.size());
		                	
		                	/*
		                	 *getting the skipped service and normal dvb services from vector list
		                	 * which are currently added to the skipped list
		                	 */
		                	Enumeration enumaration;
		                	enumaration = vectorList.elements();
		                	for( int i = 0; i < maxClient; i++) {
		                		serviceForMatch = (DVBService) epgSkippedServiceList.get(i);
		                		if(enumaration.hasMoreElements()) {
		                		serviceOfVectorList = (DVBService) enumaration
		                								.nextElement();
		                		}
		                		
						    	/*
						    	 *checking the skipped service with the same dvb service which is currently added to the skip list 
						    	 */
		                		if((serviceForMatch != null) 
		                				&& (serviceOfVectorList != null)
		                				&& (serviceForMatch.getServiceChannelNumber() == serviceOfVectorList.getServiceChannelNumber())) {
		                			finalResultCount++;
		                		} else {
		                			/*FAIL THE TEST CASE */
		                			TestLog
		                			.info("either serviceForMatch or serviceOfVectorList is null, or not matched, testcase failed ");
		                			break;
		                		}
				            }
		                	/*
		                	 *if condition is satisfied then reboot stb
		                	 */
		                	if((finalResultCount == maxClient)
		                			&& (finalResultCount == epgSkippedServiceList.size())
		                			&& (finalResultCount == vectorList.size())) {
		                		
		                		/*
								 * rebooting stb 
								 */
								setReboot();
								TestLog
								.info("reboot is done");
		                	} else {
		                		/*FAIL THE TEST CASE */
		                		TestLog
		                		.info("finalResultCount is not equal to maxClient");
		                	}
		                } else {
		                	/*FAIL THE TEST CASE */
		                	TestLog
		                	.debug("epgSkippedServiceList is null or greater than max client");
		                }
		            } else {
		            	/*FAIL THE TEST CASE */
		            	TestLog
		            	.debug("service not added to skip list");
		            }
		            } else {
		            	/*FAIL THE TEST CASE */
		                TestLog
		                .debug("Service list is less than maxClient value :  Testcase failed");
		            }
		            } else {
		            	/*FAIL THE TEST CASE */
		            	 TestLog
		            	 .debug("Service list is null. Testcase failed");
		            }
	        } catch (InvalidParameterException e) {
	            TestLog
            	.debug("InvalidParameterException in execute");    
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
		.debug(testCaseName + "  unInit() : start ");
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
			/*
			 *clearing the skipped list 
			 */
			serviceListHelper
				.removeAllSkippedServices();  
		} catch (PersistentStoreException e) {
			TestLog
			.info("PersistentStoreException in uninit");
		} catch (InvalidParameterException e) {
			TestLog
			.info("InvalidParameterException in uninit");
		} catch (ObjectNotCreatedException e) {
			TestLog
			.info("ObjectNotCreatedException in uninit");
		}
		persistentStoreManager = null;
		service = null;
		serviceForMatch = null;
		clientProfile = null;
    	serviceOfVectorList = null;
    	vectorList = null;
    	TestLog
    	.debug(testCaseName + "  unInit() : end ");	
	}

	public void resume(String sequenceId, TestCaseParam param) {
		TestLog
    	.debug(testCaseName + "  resume() : start ");
		try {
			serviceListHelper = new ServiceListHelper();
			epgSkippedServiceList = serviceListHelper
									.getSkippedServiceList();
			int maxClient = ClientProfile.getInstance()
							.getClientMaxNumSkippedService(DVBService.USER_ID_1);
			if((epgSkippedServiceList != null)
					&& (maxClient == epgSkippedServiceList.size())) {
				TestLog
				.info("epgSkippedServiceList size after reboot : "+epgSkippedServiceList.size());
				result = true;
				TestLog
            	.debug("after reboot all the services added to skip list are still part of skipped list, so testcase is passed");
			} else {
				/*FAIL THE TEST CASE */
				TestLog
            	.debug("after reboot all the services added to skip list are not part of skipped list, so testcase is failed");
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

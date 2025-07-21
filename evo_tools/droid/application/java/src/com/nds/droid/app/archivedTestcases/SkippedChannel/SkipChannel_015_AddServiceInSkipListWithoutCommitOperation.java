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
 *  File Name               :  SkipChannel_015_AddServiceInSkipListWithoutCommitOperation.java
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
import com.nds.epg.appbase.InvalidParameterException;
import com.nds.epg.servicequery.CompositeServiceFilter;
import com.nds.epg.servicequery.EPGServiceList;
import com.nds.epg.servicequery.EPGServiceListFilter;
import com.nds.epg.servicequery.EnhancedServiceFilter;
import com.nds.epg.servicequery.ServiceExclusionFilterCriteria;
import com.nds.epg.servicequery.ServiceListFactory;
import com.nds.epg.si.service.DVBService;
import com.nds.epg.si.service.InvalidServiceException;
import com.nds.epg.system.persistentstore.PersistentStoreException;
import com.nds.epg.system.persistentstore.PersistentStoreManager;

/*
 *add a service to the skip list but don't commit, then check the skip list and dvb service list
 *
 *Steps
 *:::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::
 *remove all skip services
 *add service to skip list but don't commit
 *rollback the skip list
 *create the skip list
 *create the dvb list after setting serviceExclusionFilterCriteria filter
 *pass the testcase if service is not added to skip list without commit operation and service is present in the dvb list.
 *::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::
 */

public class SkipChannel_015_AddServiceInSkipListWithoutCommitOperation extends TestCase {

	private String testCaseName = "SkipChannel_015_AddServiceInSkipListWithoutCommitOperation";
	EPGServiceList serviceList = null;
	DVBService service = null;
    EPGServiceList epgSkippedServiceList = null;
    ServiceListHelper serviceListHelper = null;
	CompositeServiceFilter compositeServiceFilter = null;
	ServiceListFactory serListFactory = null;
    EPGServiceListFilter dvbServiceFilter = null;
    EPGServiceList dvbList = null;
    DVBService serviceForDvbSourceListMatch = null;
    ServiceExclusionFilterCriteria serviceExclusionFilterCrieteria = null;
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
		boolean isAdded = false;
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
				TestLog
				.debug("Service lit is empty. Testcase failed");
			}

			if (service != null) {
				epgSkippedServiceList = serviceListHelper
										.getSkippedServiceList();
				TestLog
				.debug("epgSkippedServiceList before adding size : "+epgSkippedServiceList.size());
				epgSkippedServiceList.add(service);
				TestLog
				.debug("Channel number and name trying  to add to skip list : "
						+ service.getServiceChannelNumber()+" "+service.getServiceName());
				
				/*
				 * if you don't do commit after adding service to list, then you need to call rollback() API, before proceeding further 
				 */
				PersistentStoreManager.getInstance()
					.rollback(EPGServiceList.LIST_CATEGORY_SKIPPED_SERVICES);
				
				/*
				 * creating the epgServiceList again after adding the skipped
				 * channel
				 */	
				if(epgSkippedServiceList != null) {
					epgSkippedServiceList.destroy();
					epgSkippedServiceList = null;
					TestLog
					.debug("epgSkippedServiceList destroyed :");
				}
				epgSkippedServiceList = serviceListHelper
									.getSkippedServiceList();
                if((epgSkippedServiceList != null)
                		&& (epgSkippedServiceList.size() == SkippedChannelSuite.ZERO_VALUE_MASK)) {
                	TestLog
                	.debug("after adding without commit operation skipped  list is : "+epgSkippedServiceList.size());
                	dvbServiceFilter = serviceListHelper
										.getEpgServiceListFilterForAllServices();
					serviceExclusionFilterCrieteria = new ServiceExclusionFilterCriteria();
					serviceExclusionFilterCrieteria
						.setUserListSourceMask(EnhancedServiceFilter.USER_ID_SOURCE_SKIPPED_SERVICE_MASK);
					serviceExclusionFilterCrieteria
						.setUserIDMask(DVBService.USER_ID_1);
					dvbServiceFilter
						.setServiceExclusionFilter(serviceExclusionFilterCrieteria);
					compositeServiceFilter = CompositeServiceFilter
											.getCompositeServiceFilter();
					isAdded = compositeServiceFilter.add(dvbServiceFilter);
					
					if (isAdded) {
						serListFactory = ServiceListFactory.getInstance();
						dvbList = serListFactory
								.getEPGServiceList(compositeServiceFilter);
						TestLog
						.debug("after adding serviceExclusionFilterCrieteria, again creating the dvb service list size : "+dvbList.size());
						/*
						 * matching skipped service in the dvb source list
						 */
	               		if(dvbList != null) {
	               			int count = 0;
		               		for( int i=0 ; i < dvbList.size() ; i++) {
		               			serviceForDvbSourceListMatch = (DVBService) dvbList.get(i);
		               			TestLog
		               			.info("serviceForDvbSourceListMatch channel no : "+serviceForDvbSourceListMatch.getServiceChannelNumber());
		               			if(serviceForDvbSourceListMatch.getServiceChannelNumber() == service.getServiceChannelNumber()) {
		               				TestLog
		               				.debug("service present in the source list, without commit operation ");
		               				result = true;
		               				break;
		               			} else {
		               				count++;
		               			}
		               		}
		               		TestLog
		               		.info("count value is : "+count);
	               		} else {
	               			/*FAIL THE TEST CASE */
	               			TestLog
	    					.debug("dvbList after trying service, to add to skip list, is null, so test case failed ");
	               		}
                } else {
                	/*FAIL THE TEST CASE */
                	TestLog
					.debug("dvbServiceFilter not added to compositeServiceFilter ");
                }
            } else {
            	/*FAIL THE TEST CASE */
            	TestLog
            	.debug("epgSkippedServiceList is null or greater than zero ");
            }
			} else {
				/*FAIL THE TEST CASE */
				TestLog
            	.debug("Service is null or not zero");
			}
        } catch (InvalidParameterException e) {
            TestLog
            .debug("InvalidParameterException in execute");
        } catch (IllegalArgumentException e) {
            TestLog
            .debug("IllegalArgumentException in execute"); 
        } catch (ObjectNotCreatedException e) {
        	TestLog
            .debug("ObjectNotCreatedException in execute");
		} catch (InvalidServiceException e) {
			TestLog
            .debug("InvalidServiceException in execute");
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
		if(dvbList != null) {
			dvbList.destroy();
			dvbList = null;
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
        	.debug("ObjectNotCreatedException in uninit");
		}
		compositeServiceFilter = null;
		serListFactory = null;
		service = null;
		dvbServiceFilter = null;
		serviceForDvbSourceListMatch = null;
		serviceExclusionFilterCrieteria = null;
		TestLog
		.debug(testCaseName + "  unInit() : end ");
	}
}

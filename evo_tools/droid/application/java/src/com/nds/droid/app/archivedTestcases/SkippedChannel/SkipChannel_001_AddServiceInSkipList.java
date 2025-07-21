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
 *  File Name               :  SkipChannel_001_AddServiceInSkipList.java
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

/*
 *add a service in the "skip services list" and check skipped service list and
 * source dvb service list.
 * 
 *Steps
 *::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::
 *remove all skipped services
 *add service to skip list
 *create skip list
 *create dvb service list after setting serviceExclusionFilterCrieteria
 *pass the testcase if skipped service is not present in the dvb service list, after setting serviceExclusionFilterCrieteria
 *::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::: 
 */

public class SkipChannel_001_AddServiceInSkipList extends TestCase {

	private String testCaseName = "SkipChannel_001_AddServiceInSkipList";
	EPGServiceList serviceList = null;
	DVBService service = null;
	DVBService serviceForSkipMatch = null;
	EPGServiceList epgSkippedServiceList = null;
	EPGServiceListFilter dvbServiceFilter = null;
	private EPGServiceList dvbList = null;
	DVBService serviceForDvbSourceListMatch = null;
	ServiceExclusionFilterCriteria serviceExclusionFilterCrieteria = null;
	private boolean matchResult = true;
	private boolean result = false;
	ServiceListHelper serviceListHelper = null;
	CompositeServiceFilter compositeServiceFilter = null;
	ServiceListFactory serListFactory = null;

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
		int countMatch = 0;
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
					TestLog.debug("after adding skipped  list is : "
							+ epgSkippedServiceList.size());
					/*
					 * getting the skipped service which is currently added to
					 * the skipped list
					 */
					serviceForSkipMatch = (DVBService) epgSkippedServiceList
											.get(SkippedChannelSuite.ZERO_VALUE_MASK);
					TestLog
					.debug("Channel number and name added to skip list from NVRAM : "
						+ serviceForSkipMatch.getServiceChannelNumber()+" "+serviceForSkipMatch.getServiceName());
					
					/*
					 * checking the skipped service with the same dvb service
					 * which is currently added to the skip list
					 */
					if ((serviceForSkipMatch != null)
							&& (service.getServiceChannelNumber() == serviceForSkipMatch
									.getServiceChannelNumber())) {
						TestLog
						.debug("after adding, skipped service matched with normal service ");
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
						/*
						 * matching skipped service in the dvb source list
						 */
						if (dvbList != null) {
							TestLog
							.debug("source dvb service list after serviceExclusionFilterCrieteria set : "+dvbList.size());
							for (int i = 0; i < dvbList.size(); i++) {
								serviceForDvbSourceListMatch = (DVBService) dvbList.get(i);
								if ((serviceForDvbSourceListMatch.getServiceChannelNumber()) 
										== (serviceForSkipMatch.getServiceChannelNumber())) {
									countMatch++;
									TestLog
									.debug("serviceForDvbSourceListMatch channel no and name : "
											+serviceForDvbSourceListMatch.getServiceChannelNumber()
											+ " " + serviceForDvbSourceListMatch.getServiceName());
									matchResult = false;
									break;
								} else {
									countMatch++;
								}
							}
							TestLog
							.info("count is : "+countMatch);
						}
						if (matchResult && (dvbList != null) && (countMatch == dvbList.size())) {
							TestLog
							.debug("updating result value from false as true ");
							result = true;
						} else {
							/*FAIL THE TEST CASE */
							TestLog
							.debug("skipped service not filtred from source list test case failed");
						}
						} else {
							/*FAIL THE TEST CASE */
							TestLog
							.debug("dvbServiceFilter not added to compositeServiceFilter ");
						}
					} else {
						/*FAIL THE TEST CASE */
						TestLog
						.debug("serviceForSkipMatch null or not matching with normal service ");
					}
				}
			} else {
				TestLog
				.debug("service is null ");
			}
		} catch (InvalidParameterException e) {
			TestLog.debug("Invalid parameter exception in execute");
		} catch (PersistentStoreException e) {
			TestLog.debug("PersistentStoreException in execute");
		} catch (IllegalArgumentException e) {
			TestLog.debug("IllegalArgumentException in execute");
		} catch (InvalidServiceException e) {
			TestLog.debug("InvalidServiceException in execute");
		} catch (ObjectNotCreatedException e) {
			TestLog.debug("InvalidServiceException in execute");
		} catch (IndexOutOfBoundsException e) {
			TestLog.debug("IndexOutOfBoundsException in execute");
		} 
		TestLog
		.debug(testCaseName + "  execute() : end ");
	}

	public void unInit() {
		TestLog
		.debug(testCaseName + "  unInit() : start ");
		if (result == true) {
			setResult(PASS);
		} else {
			setResult(FAIL);
		}
		/*
		 * clearing the skipped list
		 */ 
		if(epgSkippedServiceList != null) {
			epgSkippedServiceList.destroy();
			epgSkippedServiceList = null;
		}
		/*
		 * clearing the dvbList list
		 */
		if(dvbList != null) {
			dvbList.destroy();
			dvbList = null;
		}
		/*
		 * clearing the serviceList list
		 */
		if(serviceList != null) {
			serviceList.destroy();
			serviceList = null;
		}
		try {
			serviceListHelper
				.removeAllSkippedServices();
		} catch (InvalidParameterException e) {
			TestLog
			.debug("InvalidParameterException in unInit");
		} catch (ObjectNotCreatedException e) {
			TestLog
			.debug("ObjectNotCreatedException in unInit");
		} catch (PersistentStoreException e) {
			TestLog
			.debug("PersistentStoreException in unInit");
		}
		service = null;
		dvbServiceFilter = null;
		serviceForDvbSourceListMatch = null;
		serviceExclusionFilterCrieteria = null;
		serviceForSkipMatch = null;
		serviceListHelper = null;
		TestLog
		.debug(testCaseName + "  unInit() : end ");
	}
}


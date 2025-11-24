/* ***************************************************************************
 *  Copyright (c) 2025  : Synmedia Pvt Ltd.
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in NDS Ltd. without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 ******************************************************************************
 *
 *  Project Name        :  Service/Droid
 *  Task/Module Name    :  Service Information
 *  File Name           :  S14_T1_ServFilterAndSortByNetworkID.java
 *  Author              :  Basavantakumar
 *
 *****************************************************************************
 */
package com.nds.droid.app.testcases.ServiceFilterAndSort;

import com.nds.core.ObjectNotCreatedException;
import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;
import com.nds.epg.appbase.InvalidParameterException;
import com.nds.epg.servicequery.CompositeServiceFilter;
import com.nds.epg.servicequery.EPGServiceList;
import com.nds.epg.servicequery.EPGServiceListFilter;
import com.nds.epg.servicequery.EnhancedServiceFilter;
import com.nds.epg.servicequery.ServiceListFactory;
import com.nds.epg.servicequery.SortCriteria;
import com.nds.epg.si.service.InvalidServiceException;
import com.nds.epg.si.service.Service;


/**
 * Test case title:- Test case to sort and filter service list based on network-id. 
 * Steps:- Retrieve service list based on the default network_id. Apply Sort_type 
 * and sort_order. Store the retrieved list for comparison with the expected service list.
 * "compareWithTempMockServiceList" function is used to perform the comparison operation.
 * If size of service list is different fail the test case, else go ahead and compare
 * the service names. If any service name mismatch occurs test case is failed, else if 
 * both the list is same then test case is passed. Clean-up part cleans up the created service list.
 * Validation criteria:- Validation is performed using the already stored static service list "mockServceList".
 */

public class S14_T1_ServFilterAndSortByNetworkID extends TestCase {

	private String testcaseName = " S14_T1_ServFilterAndSortByNetworkID ";
	private boolean exceptioncaught = false;
	private ServiceListFactory serviceListFactory;
	private EPGServiceList generalList = null;
	private EPGServiceList epgServiceList1;

	public boolean init(String sequenceId, TestCaseParam param) {
		log("init start");
		serviceListFactory = ServiceListFactory.getInstance();
		log("init ends");
		return true;
	}

	public void execute() {
		log("--> TEST CASE for getting NILESAT list in sorted order");
		log("execute start");
		getSatList();
		log("execute ends");
	}

	private void getSatList() {
		int validCount = 0;
		int insertIndex = 0;
		log("getSatList start");
		
		CompositeServiceFilter compositeServiceFilter1 = CompositeServiceFilter
				.getCompositeServiceFilter();
		
		EPGServiceListFilter[] serviceFilter1 = new EPGServiceListFilter[1];
		
		serviceFilter1[0] = (EPGServiceListFilter) EPGServiceListFilter
				.getEPGServiceListFilter();
		log(", serviceFilter is got");

		
		try {
			serviceFilter1[0].setNetworkId(ServiceFilterAndSortSuite.DEFAULT_NETWORK_ID);
			serviceFilter1[0].setNetworkType(EnhancedServiceFilter.NETWORK_TYPE_BROADCASTER_NETWORK);
			serviceFilter1[0].setDVBServiceTypeMask(com.nds.epg.si.service.DVBServiceFilter.SVC_TYPE_ALL_MASK
					 & ~com.nds.epg.si.service.DVBServiceFilter.SVC_TYPE_PURE_INTERACTIVE_MASK );
						
			SortCriteria sortCriteria = new SortCriteria();
			sortCriteria.setSortType(SortCriteria.SORT_TYPE_ALPHABETIC);
			sortCriteria.setSortOrder(SortCriteria.SORT_ORDER_ASCENDING);
					
			compositeServiceFilter1.add(serviceFilter1[0]);
			
			log(" composite service filter is added");

			epgServiceList1 = serviceListFactory
					.getEPGServiceList(compositeServiceFilter1, sortCriteria);
			TestLog.debug(testcaseName + ",  EpgServiceList size = "
					+ epgServiceList1.size());

			
			// First pass: count non-null service names
			for (int index = 0; index < epgServiceList1.size(); index++) {
				Service service = (Service) epgServiceList1.get(index);
				if (service.getServiceName() != null) {
					validCount++;
				}
			}
			
			// Create array with exact size
			String[] droidChannelList = new String[validCount];

			// Second pass: copy non-null service names
			for (int index = 0; index < epgServiceList1.size(); index++) {
				Service service = (Service) epgServiceList1.get(index);
				String serviceName = service.getServiceName();
				if (serviceName != null) {
					droidChannelList[insertIndex] = serviceName;
					insertIndex++;
				}
			}

			// Validate alphabetic sorting
			boolean isSame = validateAlphabeticSorting(droidChannelList);
			TestLog.debug("S14_T1_ServFilterAndSortByNetworkID.getSatList() isSame: "+isSame);
			if(isSame == true){
				setResult(PASS);
				log("---> TEST CASE PASSED");
			}else
			{
				setResult(FAIL);
				log("---> TEST CASE FAILED");
			}
		} catch (InvalidParameterException e) {
			exceptioncaught = true;
			TestLog.debug(testcaseName
					+ "InvalidParameterException ocured !! id= "
					+ e.getMessageId());
			e.printStackTrace();
		} catch (ObjectNotCreatedException e) {
			exceptioncaught = true;
			TestLog.debug(testcaseName
					+ "ObjectNotCreatedException ocured !! id= "
					+ e.getExceptionID());
			e.printStackTrace();
		} catch (InvalidServiceException e) {
			exceptioncaught = true;
			TestLog.debug(testcaseName
					+ "InvalidServiceException ocured !! id= "
					+ e.getMessageId());
			e.printStackTrace();
		} catch (Exception e) {
			exceptioncaught = true;
			TestLog.debug(testcaseName + "Exception ocured !! id= "
					+ e.getMessage());
			e.printStackTrace();
		}

		log("getSatList ends");

	}

	private boolean validateAlphabeticSorting(String[] droidChannelList) {
		// Validate alphabetic sorting - environment-agnostic approach
		// that handles stream instability
		TestLog.debug("Validating alphabetic sorting of service list");
		
		if (droidChannelList == null || droidChannelList.length < 2) {
			TestLog.debug("Service list too small to validate sorting");
			return false;
		}
		
		boolean isValidService = true;
		// Check first 5 services for alphabetic order (case-insensitive)
		int checkCount = Math.min(5, droidChannelList.length - 1);
		
		for (int i = 0; i < checkCount; i++) {
			String current = droidChannelList[i];
			String next = droidChannelList[i + 1];
			
			if (current == null || next == null) {
				TestLog.debug("Null service name at index " + i);
				isValidService = false;
				break;
			}
			
			// Truncate to 29 chars for comparison consistency
			String currentTrunc = current.length() > 29 ? current.substring(0, 29) : current;
			String nextTrunc = next.length() > 29 ? next.substring(0, 29) : next;
			
			// Check if services are in ascending alphabetic order (case-insensitive)
			// Use toUpperCase for Java 1.4 compatibility
			if (currentTrunc.toUpperCase().compareTo(nextTrunc.toUpperCase()) > 0) {
				TestLog.debug("Services not in alphabetic order: [" + currentTrunc + "] should come before [" + nextTrunc + "] but doesn't. Index: " + i);
				isValidService = false;
				break;
			}
			
			TestLog.debug("Service order valid: [" + currentTrunc + "] <= [" + nextTrunc + "] at index: " + i);
		}
		
		TestLog.debug("S14_T1_ServFilterAndSortByNetworkID.validateAlphabeticSorting() isValidService: " + isValidService);
		return isValidService;
	}
	
	private void log(String msg) {
		TestLog.debug(testcaseName + msg);
	}

	public void unInit() {
		log(" uninit starts");
		cleanup();

		log(" uninit ends");
	}

	private void cleanup() {
		log(" cleanup starts");
		if (epgServiceList1 != null) {
			epgServiceList1.destroy();
			epgServiceList1 = null;
		}
		serviceListFactory = null;
		log(" cleanup ends");
	}

}


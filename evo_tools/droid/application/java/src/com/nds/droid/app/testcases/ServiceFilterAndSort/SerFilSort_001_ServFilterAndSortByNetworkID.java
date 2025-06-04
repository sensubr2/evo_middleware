/* ***************************************************************************
 *  Copyright (c) 2009  : NDS Ltd.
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
 *  File Name           :  SerFilSort_001_ServFilterAndSortByNetworkID.java
 *  Author              :  Chandrasekar Rangasamy
 *
 *****************************************************************************
 */
package com.nds.droid.app.testcases.ServiceFilterAndSort;

import java.io.IOException;
import java.util.Vector;

import com.nds.epg.droid.DroidConfig;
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
 * Steps:- Retrieve service list based on the default network_id[44]. Apply Sort_type 
 * and sort_order. Store the retrieved list for comparison with the expected service list.
 * "compareWithTempMockServiceList" function is used to perform the comparison operation.
 * If size of service list is different fail the test case, else go ahead and compare
 * the service names. If any service name mismatch occurs test case is failed, else if 
 * both the list is same then test case is passed. Clean-up part cleans up the created service list.
 * Validation criteria:- Validation is performed using the already stored static service list "mockServceList".
 */

public class SerFilSort_001_ServFilterAndSortByNetworkID extends TestCase {

	private String testcaseName = " SerFilSort_001_ServFilterAndSortByNetworkID ";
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
			System.out.println(testcaseName + ",  EpgServiceList size = "
					+ epgServiceList1.size());

			String droidChannelList[] = new String[epgServiceList1.size()];
			for (int index = 0; index < epgServiceList1.size(); index++) {
				Service service = (Service) epgServiceList1.get(index);
				System.out.println(testcaseName + " service at index [" + index
						+ "] = " + service.getServiceName());
				droidChannelList[index] = service.getServiceName();
			}
			
			boolean isSame = compareWithTempMockServiceList(droidChannelList);
			System.out.println("SerFilSort_001_ServiceSortAndFilter.getSatList() isSame: "+isSame);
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
			System.out.println(testcaseName
					+ "InvalidParameterException ocured !! id= "
					+ e.getMessageId());
			e.printStackTrace();
		} catch (ObjectNotCreatedException e) {
			exceptioncaught = true;
			System.out.println(testcaseName
					+ "ObjectNotCreatedException ocured !! id= "
					+ e.getExceptionID());
			e.printStackTrace();
		} catch (InvalidServiceException e) {
			exceptioncaught = true;
			System.out.println(testcaseName
					+ "InvalidServiceException ocured !! id= "
					+ e.getMessageId());
			e.printStackTrace();
		} catch (Exception e) {
			exceptioncaught = true;
			System.out.println(testcaseName + "Exception ocured !! id= "
					+ e.getMessage());
			e.printStackTrace();
		}

		log("getSatList ends");

	}

	private boolean compareWithTempMockServiceList(String[] droidChannelList) {
		
		Vector serviceList = mockServiceList();
		
		log(" Compare with Mock service list starts:");
		if(droidChannelList.length != serviceList.size()){
			return false;
		}
		boolean isValidService = false;
		for(int i=0; i < droidChannelList.length; i++){
			System.out.println(" mockServiceList["+ serviceList.elementAt(i)+"] droidChannelList["+ droidChannelList[i]+"] i:"+i);
			if(serviceList.elementAt(i).equals(droidChannelList[i])){
				isValidService = true;
			}else{
				isValidService = false;
				break;
			}
		}
		System.out.println("SerFilSort_001_ServiceSortAndFilter.compareWithTempMockServiceList() isValidService: "+isValidService);
		return isValidService;
	}
	
	private Vector mockServiceList(){
		log("readDroidCfgParam start");
		Vector serviceList = new Vector();
		try {
			DroidConfig droidCfg = new DroidConfig();
			try {
				droidCfg.openDroidCfgFile();
				int serviceListLength = droidCfg.getInteger("SERVICE_LIST", "SERVICE_LIST_SIZE");

				for(int i = 0 ; i < serviceListLength ; i++){
					String serviceName = droidCfg.getString("SERVICE_LIST", "SERVICE_NAME_" + (i + 1));
					serviceList.addElement(serviceName);
				}
				
				droidCfg.closeFile();
			} catch (IOException e) {
				exceptioncaught = true;
				System.out.println(testcaseName
					+ "readDroidCfgParam IOException while openDroidCfgFile or closeFile call "
					+ e.getMessage());
			e.printStackTrace();
			}
		} catch (Exception e) {
			exceptioncaught = true;
			System.out.println(testcaseName + "init Exception: " + e.getMessage());
			e.printStackTrace();
		}

		return serviceList;
	}
	
	private void log(String msg) {
		 System.out.println(testcaseName + msg);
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

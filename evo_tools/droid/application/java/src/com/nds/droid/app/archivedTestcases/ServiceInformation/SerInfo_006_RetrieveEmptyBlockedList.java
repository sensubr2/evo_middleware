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
 *  File Name           :  SerInfo_006_RetrieveEmptyBlockedList.java
 *  Author              :  Ajayk
 *
 *****************************************************************************
 */

package com.nds.droid.app.testcases.ServiceInformation;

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
import com.nds.epg.si.service.InvalidServiceException;
import com.nds.epg.si.service.Service;
import com.nds.epg.system.persistentstore.PersistentStoreException;
import com.nds.epg.system.persistentstore.PersistentStoreManager;

/**
 * Test to retrieve blocked service list prerequisite:- All the services should
 * be deleted. steps:- set all the filters required for blocked services.
 * Retrieve service list using service list factory and composite filter If any
 * service found or exception occur fail the test case else pass the test case
 * 
 */
public class SerInfo_006_RetrieveEmptyBlockedList extends TestCase {
	private String testcaseName = " SerInfo_006_RetrieveEmptyBlockedList ";
	private boolean exceptioncaught = false;

	private ServiceListFactory serviceListFactory;
	private EPGServiceList epgServiceList;
	private EPGServiceList epgServiceList1;

	public boolean init(String sequenceId, TestCaseParam param) {
		TestLog.debug(testcaseName + "init start");

		serviceListFactory = ServiceListFactory.getInstance();
		getBlockedModifiableList();
		removeAllBlockedService();
		TestLog.debug(testcaseName + "init ends");
		stall(5000);
		return true;
	}

	public void execute() {
		TestLog.debug(testcaseName + " execute start");
		getBlockedList();
		validateResult();
		TestLog.debug(testcaseName + " execute ends");
	}

	public void unInit() {
		TestLog.debug(testcaseName + "uninit starts");
		cleanup();
		TestLog.debug(testcaseName + "uninit ends");
	}

	private void validateResult() {
		TestLog.debug(testcaseName + " validateResult starts");
		TestLog.debug(testcaseName + " epgServiceList1.size() = "
				+ epgServiceList1.size());
		TestLog.debug(testcaseName + " exceptioncaught = " + exceptioncaught);
		TestLog.debug(testcaseName + " validation ends");
		if ((epgServiceList1.size() == 0) && (exceptioncaught == false)) {
			TestLog.debug(testcaseName + " Test Passed");
			setResult(PASS);
		} else {
			TestLog.debug(testcaseName + " Test Failed");
			setResult(FAIL);
		}
	}

	private void getBlockedList() {
		TestLog.debug(testcaseName + "getBlockedList start");
		EPGServiceListFilter[] serviceFilter = new EPGServiceListFilter[2];
		serviceFilter[0] = (EPGServiceListFilter) EPGServiceListFilter
				.getEPGServiceListFilter();
		TestLog.debug(testcaseName + ", serviceFilter is got");

		CompositeServiceFilter compositeServiceFilter1 = CompositeServiceFilter
				.getCompositeServiceFilter();
		try {
			serviceFilter[0]
					.setNetworkType(EnhancedServiceFilter.NETWORK_TYPE_BROADCASTER_NETWORK);
			serviceFilter[0].setBlock(EnhancedServiceFilter.BLOCK);
			serviceFilter[0].setListType(EPGServiceListFilter.LIST_TYPE_AUTO);
			serviceFilter[0]
					.setListSubType(EPGServiceListFilter.LIST_SUB_TYPE_ALL);
			compositeServiceFilter1.add(serviceFilter[0]);

			serviceFilter[1] = (EPGServiceListFilter) EPGServiceListFilter
					.getEPGServiceListFilter();
			serviceFilter[1]
					.setNetworkType(EnhancedServiceFilter.NETWORK_TYPE_OTHER_NETWORK);

			serviceFilter[1].setBlock(EnhancedServiceFilter.BLOCK);
			serviceFilter[1].setListType(EPGServiceListFilter.LIST_TYPE_AUTO);
			serviceFilter[1]
					.setListSubType(EPGServiceListFilter.LIST_SUB_TYPE_ALL);
			compositeServiceFilter1.add(serviceFilter[1]);
			TestLog.debug(testcaseName + " composite service filter is added");
			serviceListFactory = ServiceListFactory.getInstance();
			epgServiceList1 = serviceListFactory
					.getEPGServiceList(compositeServiceFilter1);
			TestLog.debug(testcaseName + ",  EpgServiceList size = "
					+ epgServiceList1.size());
			Service service = null;
			for (int index = 0; index < epgServiceList1.size(); index++) {
				service = (Service) epgServiceList1.get(index);
				TestLog.debug(testcaseName + " service at index [" + index
						+ "] = " + service.getServiceName());
			}
			compositeServiceFilter1 = null;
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
		}
		TestLog.debug(testcaseName + "getBlockedList ends");
	}

	private void getBlockedModifiableList() {
		TestLog.debug(testcaseName + "getBlockedModifiableList starts");
		CompositeServiceFilter compositeFilter = CompositeServiceFilter
				.getCompositeServiceFilter();
		EPGServiceListFilter[] serviceFilter = new EPGServiceListFilter[2];

		try {
			serviceFilter[0] = (EPGServiceListFilter) EPGServiceListFilter
					.getEPGServiceListFilter();
			serviceFilter[0]
					.setNetworkType(EnhancedServiceFilter.NETWORK_TYPE_BROADCASTER_NETWORK);
			serviceFilter[0].setBlock(EnhancedServiceFilter.BLOCK);
			serviceFilter[0].setListType(EPGServiceListFilter.LIST_TYPE_AUTO);
			serviceFilter[0]
					.setListSubType(EPGServiceListFilter.LIST_SUB_TYPE_ALL);

			compositeFilter.add(serviceFilter[0]);

			serviceFilter[1] = (EPGServiceListFilter) EPGServiceListFilter
					.getEPGServiceListFilter();
			serviceFilter[1]
					.setNetworkType(EnhancedServiceFilter.NETWORK_TYPE_OTHER_NETWORK);
			serviceFilter[1].setBlock(EnhancedServiceFilter.BLOCK);
			serviceFilter[1].setListType(EPGServiceListFilter.LIST_TYPE_AUTO);
			serviceFilter[1]
					.setListSubType(EPGServiceListFilter.LIST_SUB_TYPE_ALL);

			compositeFilter.add(serviceFilter[1]);

			epgServiceList = serviceListFactory
					.getEPGServiceList(compositeFilter);

			TestLog.debug(testcaseName + ",  EpgServiceList size = "
					+ epgServiceList.size() + " valid size = "
					+ epgServiceList.numberOfValidServices());
			Service service = null;
			for (int index = 0; index < epgServiceList.size(); index++) {
				service = (Service) epgServiceList.get(index);
				TestLog.debug(testcaseName + " service at index [" + index
						+ "] = " + service.getServiceName());			
			}
		} catch (InvalidParameterException e) {
			exceptioncaught = true;
			TestLog.debug(testcaseName
					+ "InvalidParameter Exception ocured !! id= "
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
		TestLog.debug(testcaseName + "getBlockedModifiableList ends");

	}

	private void cleanup() {
		TestLog.debug(testcaseName + "cleanup start");
		if (epgServiceList1 != null) {
			epgServiceList1.destroy();
			epgServiceList1 = null;
		}
		serviceListFactory = null;
		TestLog.debug(testcaseName + "cleanup ends");
	}

	private void removeAllBlockedService() {
		TestLog.debug(testcaseName + "removeAllBlockedService starts");
		try {
			if (epgServiceList.size() > 0) {
				epgServiceList.removeAll();
				TestLog.debug(testcaseName + " service is removed ");
				PersistentStoreManager persist = PersistentStoreManager
						.getInstance();
				TestLog.debug(testcaseName + " PersistentStoreManager is got");
				persist.commit(EPGServiceList.LIST_CATEGORY_BLOCK);
				TestLog.debug(testcaseName
						+ " removeAllBlockedService is commited");
			}
		} catch (PersistentStoreException e) {
			TestLog.debug(testcaseName
					+ "PersistentStoreException ocured !! id= "
					+ e.getMessage());
			e.printStackTrace();
		} catch (InvalidParameterException e) {
			TestLog.debug(testcaseName
					+ "InvalidParameterException ocured !! id= "
					+ e.getMessageId());
			e.printStackTrace();
		}

		if (epgServiceList != null) {
			epgServiceList.destroy();
			epgServiceList = null;
		}
		TestLog.debug(testcaseName + "removeAllBlockedService ends");
	}

}

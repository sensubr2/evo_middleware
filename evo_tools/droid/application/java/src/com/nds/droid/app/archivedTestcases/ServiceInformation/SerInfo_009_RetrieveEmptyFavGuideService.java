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
 *  File Name           :  SerInfo_009_RetrieveEmptyFavGuideService.java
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
import com.nds.epg.si.service.DVBService;
import com.nds.epg.si.service.InvalidServiceException;
import com.nds.epg.si.service.Service;
import com.nds.epg.system.persistentstore.PersistentStoreException;
import com.nds.epg.system.persistentstore.PersistentStoreManager;

/**
 * Test to retrieve favourite service list prerequisite:- There should not be
 * any favourite services, if any delete first steps:- set all the filters
 * required for favourite guide. Retrieve service list using service list
 * factory and composite filter If any service found or exception occur fail the
 * test case else pass the test case
 * 
 */
public class SerInfo_009_RetrieveEmptyFavGuideService extends TestCase {

	private String testcaseName = "SerInfo_009_RetrieveEmptyFavGuideService ";
	private boolean exceptionCaught = false;

	private ServiceListFactory serviceListFactory;
	private EPGServiceList epgServiceList;
	private EPGServiceList epgServiceList1;

	public boolean init(String sequenceId, TestCaseParam param) {
		TestLog.debug(testcaseName + "init start");
		serviceListFactory = ServiceListFactory.getInstance();
		getFavModifiableList();
		removeAllServices();
		TestLog.debug(testcaseName + "init ends");
		return true;
	}

	public void execute() {
		TestLog.debug(testcaseName + "execute start");
		getFavList();
		validateResult();
		TestLog.debug(testcaseName + "execute ends");
	}

	public void unInit() {
		TestLog.debug(testcaseName + "uninit start");
		cleanup();
		TestLog.debug(testcaseName + "uninit ends");
	}

	private void removeAllServices() {
		PersistentStoreManager psmanager = PersistentStoreManager.getInstance();
		TestLog.debug(testcaseName + " valid epgservice list size = "
				+ epgServiceList.numberOfValidServices());
		try {
			if (epgServiceList.numberOfValidServices() > 0) {
				epgServiceList.removeAll();
				psmanager.commit(EPGServiceList.LIST_CATEGORY_FAVORITE);
				TestLog.debug(testcaseName
						+ "removeAllServices commit successful");
			}
		} catch (PersistentStoreException e) {
			exceptionCaught = true;
			TestLog.debug(testcaseName
					+ "InvalidServiceException ocured !! id= " + e.getMessage());
			e.printStackTrace();
		} catch (InvalidParameterException e) {
			exceptionCaught = true;
			TestLog.debug(testcaseName
					+ "InvalidServiceException ocured !! id= "
					+ e.getMessageId());
			e.printStackTrace();
		}
		if (epgServiceList != null) {
			epgServiceList.destroy();
			epgServiceList = null;
		}
	}

	private void getFavModifiableList() {
		TestLog.debug(testcaseName + "getFavModifiableList starts");
		CompositeServiceFilter compositeFilter = CompositeServiceFilter
				.getCompositeServiceFilter();
		EPGServiceListFilter[] serviceFilter = new EPGServiceListFilter[2];

		try {
			serviceFilter[0] = (EPGServiceListFilter) EPGServiceListFilter
					.getEPGServiceListFilter();
			serviceFilter[0]
					.setNetworkType(EnhancedServiceFilter.NETWORK_TYPE_BROADCASTER_NETWORK);
			serviceFilter[0]
					.setOtherNetworkServiceListSource(EnhancedServiceFilter.OTHER_NETWORK_SERVICE_LIST_SOURCE_STORED);
			serviceFilter[0].setListType(EPGServiceListFilter.LIST_TYPE_MANUAL);
			serviceFilter[0].setUserID(DVBService.USER_ID_1);
			serviceFilter[0]
					.setListSubType(EPGServiceListFilter.LIST_SUB_TYPE_ALL);

			compositeFilter.add(serviceFilter[0]);
			TestLog.debug(testcaseName + "compositeFilter is added");
			serviceFilter[1] = (EPGServiceListFilter) EPGServiceListFilter
					.getEPGServiceListFilter();
			serviceFilter[1]
					.setNetworkType(EnhancedServiceFilter.NETWORK_TYPE_OTHER_NETWORK);
			serviceFilter[1]
					.setOtherNetworkServiceListSource(EnhancedServiceFilter.OTHER_NETWORK_SERVICE_LIST_SOURCE_STORED);
			serviceFilter[1].setUserID(DVBService.USER_ID_1);
			serviceFilter[1].setListType(EPGServiceListFilter.LIST_TYPE_MANUAL);
			serviceFilter[1]
					.setListSubType(EPGServiceListFilter.LIST_SUB_TYPE_ALL);

			compositeFilter.add(serviceFilter[1]);
			TestLog.debug(testcaseName + "compositeFilter is added");
			epgServiceList = serviceListFactory
					.getEPGServiceList(compositeFilter);

			TestLog.debug(testcaseName + ",  EpgServiceList size = "
					+ epgServiceList.size() + " Valid size = "
					+ epgServiceList.numberOfValidServices());
			Service service = null;
			for (int index = 0; index < epgServiceList.numberOfValidServices(); index++) {
				service = (Service) epgServiceList.get(index);
				TestLog.debug(testcaseName + " service at index [" + index
						+ "] = " + service.getServiceName());
			}

		} catch (InvalidParameterException e) {
			exceptionCaught = true;
			TestLog.debug(testcaseName
					+ "InvalidParameter Exception ocured !! id= "
					+ e.getMessageId());
			e.printStackTrace();
		} catch (ObjectNotCreatedException e) {
			exceptionCaught = true;
			TestLog.debug(testcaseName
					+ "ObjectNotCreatedException ocured !! id= "
					+ e.getExceptionID());
			e.printStackTrace();
		} catch (InvalidServiceException e) {
			exceptionCaught = true;
			TestLog.debug(testcaseName
					+ "InvalidServiceException ocured !! id= "
					+ e.getMessageId());
			e.printStackTrace();
		} catch (Exception e) {
			exceptionCaught = true;
			TestLog.debug(testcaseName + "Exception ocured !! id= "
					+ e.getMessage());
			e.printStackTrace();
		}

		TestLog.debug(testcaseName + "getFavModifiableList ends");
	}

	private void validateResult() {
		TestLog.debug(testcaseName + "validateResult start");
		TestLog.debug(testcaseName
				+ " epgServiceList1.numberOfValidServices() = "
				+ epgServiceList1.numberOfValidServices());
		TestLog.debug(testcaseName + " exceptionCaught = " + exceptionCaught);

		if ((epgServiceList1.numberOfValidServices() == 0)
				&& (exceptionCaught == false)) {
			TestLog.debug(testcaseName + " Test PASSED");
			setResult(PASS);
		} else {
			TestLog.debug(testcaseName + " Test FAILED");
			setResult(FAIL);
		}
		TestLog.debug(testcaseName + "validateResult ends");

	}

	private void getFavList() {
		TestLog.debug(testcaseName + "getFavList starts");
		CompositeServiceFilter compositeFilter = CompositeServiceFilter
				.getCompositeServiceFilter();
		EPGServiceListFilter[] serviceFilter = new EPGServiceListFilter[2];
		try {
			serviceFilter[0] = (EPGServiceListFilter) EPGServiceListFilter
					.getEPGServiceListFilter();
			serviceFilter[0]
					.setNetworkType(EnhancedServiceFilter.NETWORK_TYPE_BROADCASTER_NETWORK);
			serviceFilter[0].setServiceFilterEndChannelNumber(ServiceInformationSuite.END_CHANNEL_NUMBER);
			serviceFilter[0].setListType(EPGServiceListFilter.LIST_TYPE_AUTO);
			serviceFilter[0].setUserID(DVBService.USER_ID_1);
			serviceFilter[0]
					.setListSubType(EPGServiceListFilter.LIST_SUB_TYPE_ALL);

			compositeFilter.add(serviceFilter[0]);

			serviceFilter[1] = (EPGServiceListFilter) EPGServiceListFilter
					.getEPGServiceListFilter();
			serviceFilter[1]
					.setNetworkType(EnhancedServiceFilter.NETWORK_TYPE_OTHER_NETWORK);
			serviceFilter[1]
					.setOtherNetworkServiceListSource(EnhancedServiceFilter.OTHER_NETWORK_SERVICE_LIST_SOURCE_STORED);
			serviceFilter[1].setServiceFilterEndChannelNumber(ServiceInformationSuite.END_CHANNEL_NUMBER);
			serviceFilter[1].setUserID(DVBService.USER_ID_1);
			serviceFilter[1].setListType(EPGServiceListFilter.LIST_TYPE_AUTO);

			compositeFilter.add(serviceFilter[1]);

			epgServiceList1 = serviceListFactory
					.getEPGServiceList(compositeFilter);

			TestLog.debug(testcaseName + ",  EpgServiceList size = "
					+ epgServiceList1.size() + " Valid size = "
					+ epgServiceList1.numberOfValidServices());
			Service service = null;
			for (int index = 0; index < epgServiceList1.numberOfValidServices(); index++) {
				service = (Service) epgServiceList1.get(index);
				TestLog.debug(testcaseName + " service at index [" + index
						+ "] = " + service.getServiceName());
			}
		} catch (InvalidParameterException e) {
			exceptionCaught = true;
			TestLog.debug(testcaseName
					+ "InvalidParameter Exception ocured !! id= "
					+ e.getMessageId());
			e.printStackTrace();
		} catch (ObjectNotCreatedException e) {
			exceptionCaught = true;
			TestLog.debug(testcaseName
					+ "ObjectNotCreatedException ocured !! id= "
					+ e.getExceptionID());
			e.printStackTrace();
		} catch (InvalidServiceException e) {
			exceptionCaught = true;
			TestLog.debug(testcaseName
					+ "InvalidServiceException ocured !! id= "
					+ e.getMessageId());
			e.printStackTrace();
		} catch (Exception e) {
			TestLog.debug(testcaseName + "Exception ocured !! id= "
					+ e.getMessage());
			e.printStackTrace();
		}
		TestLog.debug(testcaseName + "getFavList ends");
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

}

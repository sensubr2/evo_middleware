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
 *  File Name           :  SerInfo_021_AddMaxBlocked.java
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
 * Test to Block maximum service and commit. Steps:- Retrieve general service
 * list select services from it. Retrieve blocked modifiable service list and
 * add 20 services to it. commit the changes. Now again retrieve the blocked
 * read/write list. Add one more service to it and try to commit. If persistance
 * store Exception occured on adding 21st service pass the test case else fail
 * the test case
 */

public class SerInfo_021_AddMaxBlocked extends TestCase {

	private static final String TEST_CASE__NAME = "SerInfo_022_AddMaxBlocked ";

	private int initialBlockedSerSize = 0;
	private int newBlockedSerSize = 0;
	private ServiceListFactory serviceListFactory;
	private EPGServiceList generalList = null;
	private EPGServiceList epgServiceList;
	private EPGServiceList epgServiceList1;
	private EPGServiceList epgServiceList2;
	private boolean maxLimitReached = false;

	public boolean init(String sequenceId, TestCaseParam param) {
		TestLog.debug(TEST_CASE__NAME + "init start");
		serviceListFactory = ServiceListFactory.getInstance();
		getBlockedModifiedList();
		removeAllBlockedService();
		getGeneralServiceList();
		getBlockedModifiableList();
		// here we are waiting to refresh the list
		stall(5000);
		TestLog.debug(TEST_CASE__NAME + "init ends");
		return true;
	}

	public void execute() {
		TestLog.debug(TEST_CASE__NAME + "execute start");
		addMaxBlokcedServices();

		getBlockedList();
		validateResult();
		// here we are waiting to refresh the list
		stall(5000);
		TestLog.debug(TEST_CASE__NAME + "execute ends");
	}

	public void unInit() {
		TestLog.debug(TEST_CASE__NAME + " uninit starts");
		cleanup();
		TestLog.debug(TEST_CASE__NAME + " uninit ends");
	}

	private void getBlockedList() {
		TestLog.debug(TEST_CASE__NAME + "getBlockedList start");

		EPGServiceListFilter[] serviceFilter1 = new EPGServiceListFilter[2];
		serviceFilter1[0] = (EPGServiceListFilter) EPGServiceListFilter
				.getEPGServiceListFilter();
		TestLog.debug(TEST_CASE__NAME + ", serviceFilter is got");

		CompositeServiceFilter compositeServiceFilter1 = CompositeServiceFilter
				.getCompositeServiceFilter();
		try {
			serviceFilter1[0]
					.setNetworkType(EnhancedServiceFilter.NETWORK_TYPE_BROADCASTER_NETWORK);
			serviceFilter1[0].setBlock(EnhancedServiceFilter.BLOCK);
			serviceFilter1[0].setListType(EPGServiceListFilter.LIST_TYPE_AUTO);
			serviceFilter1[0]
					.setListSubType(EPGServiceListFilter.LIST_SUB_TYPE_ALL);
			compositeServiceFilter1.add(serviceFilter1[0]);

			serviceFilter1[1] = (EPGServiceListFilter) EPGServiceListFilter
					.getEPGServiceListFilter();
			serviceFilter1[1]
					.setNetworkType(EnhancedServiceFilter.NETWORK_TYPE_OTHER_NETWORK);

			serviceFilter1[1].setBlock(EnhancedServiceFilter.BLOCK);
			serviceFilter1[1].setListType(EPGServiceListFilter.LIST_TYPE_AUTO);
			serviceFilter1[1]
					.setListSubType(EPGServiceListFilter.LIST_SUB_TYPE_ALL);
			compositeServiceFilter1.add(serviceFilter1[1]);
			TestLog.debug(TEST_CASE__NAME
					+ " composite service filter is added");

			epgServiceList1 = serviceListFactory
					.getEPGServiceList(compositeServiceFilter1);
			TestLog.debug(TEST_CASE__NAME + ",  EpgServiceList size = "
					+ epgServiceList1.size());

			for (int index = 0; index < epgServiceList1.size(); index++) {
				Service service = (Service) epgServiceList1.get(index);
				TestLog.debug(TEST_CASE__NAME + " service at index [" + index
						+ "] = " + service.getServiceName());
			}
			newBlockedSerSize = epgServiceList1.size();
			TestLog.debug(TEST_CASE__NAME + " newBlockedSerSize = "
					+ newBlockedSerSize);
		} catch (InvalidParameterException e) {

			TestLog.debug(TEST_CASE__NAME
					+ "InvalidParameterException ocured !! id= "
					+ e.getMessageId());
			e.printStackTrace();
		} catch (ObjectNotCreatedException e) {

			TestLog.debug(TEST_CASE__NAME
					+ "ObjectNotCreatedException ocured !! id= "
					+ e.getExceptionID());
			e.printStackTrace();
		} catch (InvalidServiceException e) {

			TestLog.debug(TEST_CASE__NAME
					+ "InvalidServiceException ocured !! id= "
					+ e.getMessageId());
			e.printStackTrace();
		}

		TestLog.debug(TEST_CASE__NAME + "getBlockedList ends");

	}

	private void getBlockedModifiableList() {
		TestLog.debug(TEST_CASE__NAME + "getBlockedModifiableList starts");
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

			TestLog.debug(TEST_CASE__NAME + ",  EpgServiceList size = "
					+ epgServiceList.size());
			Service service = null;
			for (int index = 0; index < epgServiceList.numberOfValidServices(); index++) {
				service = (Service) epgServiceList.get(index);
				TestLog.debug(TEST_CASE__NAME + " service at index [" + index
						+ "] = " + service.getServiceName());
			}

		} catch (InvalidParameterException e) {

			TestLog.debug(TEST_CASE__NAME
					+ "InvalidParameter Exception ocured !! id= "
					+ e.getMessageId());
			e.printStackTrace();
		} catch (ObjectNotCreatedException e) {

			TestLog.debug(TEST_CASE__NAME
					+ "ObjectNotCreatedException ocured !! id= "
					+ e.getExceptionID());
			e.printStackTrace();
		} catch (InvalidServiceException e) {

			TestLog.debug(TEST_CASE__NAME
					+ "InvalidServiceException ocured !! id= "
					+ e.getMessageId());
			e.printStackTrace();
		} catch (Exception e) {

			TestLog.debug(TEST_CASE__NAME + "Exception ocured !! id= "
					+ e.getMessage());
			e.printStackTrace();
		}
		TestLog.debug(TEST_CASE__NAME + "getBlockedModifiableList ends");

	}

	private void validateResult() {
		TestLog.debug(TEST_CASE__NAME + "validateResult start");
		TestLog.debug(TEST_CASE__NAME + " initialBlockedSerSize = "
				+ initialBlockedSerSize);
		TestLog.debug(TEST_CASE__NAME + " newBlockedSerSize = "
				+ newBlockedSerSize);

		if (maxLimitReached) {
			TestLog.debug(TEST_CASE__NAME + " Test PASSED");
			setResult(PASS);
		} else {
			TestLog.debug(TEST_CASE__NAME + " Test FAILED");
			setResult(FAIL);
		}
		TestLog.debug(TEST_CASE__NAME + "validateResult ends");

	}

	private void cleanup() {
		TestLog.debug(TEST_CASE__NAME + " cleanup starts");
		if (epgServiceList != null) {
			epgServiceList.destroy();
			epgServiceList = null;
		}
		getBlockedModifiedList();
		removeAllBlockedService();
		serviceListFactory = null;
		TestLog.debug(TEST_CASE__NAME + " cleanup ends");
	}

	private void removeAllBlockedService() {
		TestLog.debug(TEST_CASE__NAME + "removeAllBlockedService starts");
		try {
			if (epgServiceList2.size() > 0) {
				epgServiceList2.removeAll();
				TestLog.debug(TEST_CASE__NAME + " service is removed ");
				PersistentStoreManager persist = PersistentStoreManager
						.getInstance();
				TestLog.debug(TEST_CASE__NAME
						+ " PersistentStoreManager is got");
				persist.commit(EPGServiceList.LIST_CATEGORY_BLOCK);
				TestLog.debug(TEST_CASE__NAME
						+ " removeAllBlockedService is commited");
			}
		} catch (PersistentStoreException e) {
			TestLog.debug(TEST_CASE__NAME
					+ "PersistentStoreException ocured !! id= "
					+ e.getMessage());
			e.printStackTrace();
		} catch (InvalidParameterException e) {
			TestLog.debug(TEST_CASE__NAME
					+ "InvalidParameterException ocured !! id= "
					+ e.getMessageId());
			e.printStackTrace();
		}

		if (epgServiceList2 != null) {
			epgServiceList2.destroy();
			epgServiceList2 = null;
		}
		TestLog.debug(TEST_CASE__NAME + "removeAllBlockedService ends");
	}

	private void getBlockedModifiedList() {
		TestLog.debug(TEST_CASE__NAME + "getBlockedModifiedList starts");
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

			epgServiceList2 = serviceListFactory
					.getEPGServiceList(compositeFilter);

			TestLog.debug(TEST_CASE__NAME + ",  EpgServiceList size = "
					+ epgServiceList2.size() + " valid size = "
					+ epgServiceList2.numberOfValidServices());
			Service service = null;
			for (int index = 0; index < epgServiceList2.size(); index++) {
				service = (Service) epgServiceList2.get(index);
				TestLog.debug(TEST_CASE__NAME + " service at index [" + index
						+ "] = " + service.getServiceName());
			}
		} catch (InvalidParameterException e) {

			TestLog.debug(TEST_CASE__NAME
					+ "InvalidParameter Exception ocured !! id= "
					+ e.getMessageId());
			e.printStackTrace();
		} catch (ObjectNotCreatedException e) {

			TestLog.debug(TEST_CASE__NAME
					+ "ObjectNotCreatedException ocured !! id= "
					+ e.getExceptionID());
			e.printStackTrace();
		} catch (InvalidServiceException e) {

			TestLog.debug(TEST_CASE__NAME
					+ "InvalidServiceException ocured !! id= "
					+ e.getMessageId());
			e.printStackTrace();
		} catch (Exception e) {

			TestLog.debug(TEST_CASE__NAME + "Exception ocured !! id= "
					+ e.getMessage());
			e.printStackTrace();
		}
		TestLog.debug(TEST_CASE__NAME + "getBlockedModifiedList ends");

	}

	private void getGeneralServiceList() {
		TestLog.debug(TEST_CASE__NAME + "getGeneralServiceList starts");
		CompositeServiceFilter compositeFilter = CompositeServiceFilter
				.getCompositeServiceFilter();
		EPGServiceListFilter[] serviceFilter = new EPGServiceListFilter[2];

		serviceFilter[0] = (EPGServiceListFilter) EPGServiceListFilter
				.getEPGServiceListFilter();

		try {
			serviceFilter[0]
					.setNetworkType(EnhancedServiceFilter.NETWORK_TYPE_BROADCASTER_NETWORK);
			serviceFilter[0]
					.setDVBServiceTypeMask(ServiceInformationSuite.DVB_SERVICE_MASK);
			serviceFilter[0]
					.setServiceFilterEndChannelNumber(ServiceInformationSuite.END_CHANNEL_NUMBER);
			serviceFilter[0].setEPGInfoBits((byte) 0);

			compositeFilter.add(serviceFilter[0]);

			serviceFilter[1] = (EPGServiceListFilter) EPGServiceListFilter
					.getEPGServiceListFilter();
			serviceFilter[1]
					.setNetworkType(EnhancedServiceFilter.NETWORK_TYPE_OTHER_NETWORK);
			serviceFilter[1]
					.setDVBServiceTypeMask(ServiceInformationSuite.DVB_SERVICE_MASK);
			serviceFilter[1]
					.setOtherNetworkServiceListSource(EnhancedServiceFilter.OTHER_NETWORK_SERVICE_LIST_SOURCE_STORED);
			serviceFilter[1].setEPGInfoBits((byte) 0);

			compositeFilter.add(serviceFilter[1]);

			generalList = serviceListFactory.getEPGServiceList(compositeFilter);

			TestLog.debug(TEST_CASE__NAME + " generalList size = "
					+ generalList.size());

			Service service = null;
			for (int index = 0; index < generalList.size(); index++) {
				service = (Service) generalList.get(index);
				TestLog.debug(TEST_CASE__NAME + " service at index [" + index
						+ "] = " + service.getServiceName());
			}
		} catch (InvalidParameterException e) {

			TestLog.debug(TEST_CASE__NAME
					+ "InvalidParameterException ocured !! id= "
					+ e.getMessageId());
			e.printStackTrace();
		} catch (ObjectNotCreatedException e) {

			TestLog.debug(TEST_CASE__NAME
					+ "ObjectNotCreatedException ocured !! id= "
					+ e.getExceptionID());
			e.printStackTrace();
		} catch (InvalidServiceException e) {

			TestLog.debug(TEST_CASE__NAME
					+ "InvalidServiceException ocured !! id= "
					+ e.getMessageId());
			e.printStackTrace();
		}
		TestLog.debug(TEST_CASE__NAME + "getGeneralServiceList ends");
	}

	private void addMaxBlokcedServices() {
		TestLog.debug(TEST_CASE__NAME + "addMaxBlokcedServices start");
		int index = 0;
		try {
			Service service = null;
			for (; index < generalList.size()
					&& index < ServiceInformationSuite.MAX_BLOCKED_SERVICES; index++) {
				service = (Service) generalList.get(index);
				if (!service.isBlockedService()) {
					TestLog.debug(TEST_CASE__NAME + " service added = "
							+ service.getServiceName());
					epgServiceList.add(service);
				} else {
					TestLog.debug(TEST_CASE__NAME
							+ " service alraddy blocked = "
							+ service.getServiceName());
				}
			}

			if (!service.isBlockedService()) {
				service = (Service) generalList.get(index);
			} else {
				service = (Service) generalList.get(index + 1);
			}
			if (generalList != null) {
				generalList.destroy();
				generalList = null;
			}
			initialBlockedSerSize = epgServiceList.size();
			TestLog.debug(TEST_CASE__NAME + "Initila blocked service"
					+ initialBlockedSerSize);
			PersistentStoreManager persist = PersistentStoreManager
					.getInstance();
			TestLog.debug(TEST_CASE__NAME + "PersistentStoreManager is got");
			persist.commit(EPGServiceList.LIST_CATEGORY_BLOCK);

			TestLog.debug(TEST_CASE__NAME + "After commit size:"
					+ epgServiceList.size());
			TestLog.debug(TEST_CASE__NAME + "Adding a new service");
			epgServiceList.add(service);
			TestLog.debug(TEST_CASE__NAME + "Adding a new service end");
			persist.commit(EPGServiceList.LIST_CATEGORY_BLOCK);
			TestLog.debug(TEST_CASE__NAME + "commit is successful");
			if (epgServiceList != null) {
				epgServiceList.destroy();
				epgServiceList = null;
			}

		} catch (PersistentStoreException e) {
			TestLog.debug(TEST_CASE__NAME
					+ "PersistentStoreException: index : " + index + " MAX : "
					+ ServiceInformationSuite.MAX_BLOCKED_SERVICES);
			if (index == ServiceInformationSuite.MAX_BLOCKED_SERVICES) {
				maxLimitReached = true;
			}
			if (epgServiceList != null) {
				epgServiceList.destroy();
				epgServiceList = null;
			}
			TestLog.debug(TEST_CASE__NAME
					+ "PersistentStoreException ocured !! id= "
					+ e.getMessage());
			e.printStackTrace();
		} catch (InvalidParameterException e) {
			TestLog.debug(TEST_CASE__NAME
					+ "InvalidParameterException ocured !! id= "
					+ e.getMessage());
			e.printStackTrace();
		} catch (InvalidServiceException e) {
			TestLog.debug(TEST_CASE__NAME
					+ "InvalidServiceException ocured !! id= "
					+ e.getMessageId());
			e.printStackTrace();
		} catch (Exception e) {
			TestLog.debug(TEST_CASE__NAME + "Exception ocured !! id= "
					+ e.getMessage());
			e.printStackTrace();
		}
		TestLog.debug(TEST_CASE__NAME + "addServiceToBlock ends");
	}

}

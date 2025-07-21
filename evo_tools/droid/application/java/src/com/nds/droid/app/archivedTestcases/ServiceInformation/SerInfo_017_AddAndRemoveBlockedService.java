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
 *  File Name           :  SerInfo_017_AddAndRemoveBlockedService.java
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
 * Test to add Favourite a service and commit. Steps:- Retrieve general service
 * and select one service from it. Retrieve favourite modifiable service list
 * and add one service to it. commit the changes.Now again retrieve the
 * favourite read only list. If size of favourite servicelist is changed(
 * increased by 1)and no any exception occured pass the test case else fail the
 * test case In Cleanup part delete the added service
 */

public class SerInfo_017_AddAndRemoveBlockedService extends TestCase {
	private String testcaseName = " SerInfo_017_AddAndRemoveBlockedService ";
	private String[] serviceArray1 = new String[10];
	private String[] serviceArray2 = new String[5];

	private boolean eventDidnotMatched = false;
	private boolean exceptionCaught = false;
	private int initialBlockedListSerSize = 0;
	private int newBlockedListSize = 0;

	private ServiceListFactory serviceListFactory;
	private EPGServiceList generalList;
	private EPGServiceList epgServiceList;
	private EPGServiceList epgServiceList1;
	private EPGServiceList epgServiceList2;
	private EPGServiceList epgServiceList3;
	private int blockedListAccessTime;

	public boolean init(String sequenceId, TestCaseParam param) {
		TestLog.debug(testcaseName + "init start");
		serviceListFactory = ServiceListFactory.getInstance();
		getGeneralServiceList();
		addServicesToBlockModifiableList();
		// we are waiting here to refresh the list
		stall(5000);
		TestLog.debug(testcaseName + "init ends");
		return true;
	}

	public void execute() {
		TestLog.debug(testcaseName + "execute start");
		getBlockedList();
		getBlockedModifiedList();
		deleteFewServices();
		TestLog.debug(testcaseName + "execute ends");
		// we are waiting here to refresh the list
		stall(5000);
	}

	public void unInit() {
		getBlockedList();
		validateResult();
		getBlockedModifiedList();
		removeAllServices();
		cleanUp();
	}

	private void getBlockedModifiedList() {
		TestLog.debug(testcaseName + "getBlockedModifiedList starts");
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

			TestLog.debug(testcaseName + ",  EpgServiceList size = "
					+ epgServiceList2.size() + " valid size = "
					+ epgServiceList2.numberOfValidServices());
			Service service = null;
			for (int index = 0; index < epgServiceList2.size(); index++) {
				service = (Service) epgServiceList2.get(index);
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
		TestLog.debug(testcaseName + "getBlockedModifiedList ends");

	}

	private void addServicesToBlockModifiableList() {
		TestLog.debug(testcaseName + "addServicesToBlockModifiableList starts");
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
					+ epgServiceList.size() + " Valid size = "
					+ epgServiceList.numberOfValidServices());
			Service service = null;
			for (int index = 0; index < epgServiceList.numberOfValidServices(); index++) {
				service = (Service) epgServiceList.get(index);
				TestLog.debug(testcaseName + " service at index [" + index
						+ "] = " + service.getServiceName());
			}
			initialBlockedListSerSize = epgServiceList.numberOfValidServices();
			TestLog.debug(testcaseName + "initialBlockedListSerSize = "
					+ initialBlockedListSerSize);

			Service service2 = null;
			for (int index = 0; (index < generalList.size() && index < 10); index++) {
				service2 = (Service) generalList.get(index);
				if (!service2.isBlockedService()) {
					TestLog.debug(testcaseName + " service to add  = "
							+ service2.getServiceName());
					epgServiceList.add(service2);
					TestLog.debug(testcaseName + " service added successfully ");

				} else {
					TestLog.debug(testcaseName + " service already fav  = "
							+ service2.getServiceName());
				}
			}
			if (generalList != null) {
				generalList.destroy();
				generalList = null;
			}
			PersistentStoreManager persist = PersistentStoreManager
					.getInstance();
			epgServiceList.deFragment();
			TestLog.debug(testcaseName + " PersistentStoreManager is got ");
			persist.commit(EPGServiceList.LIST_CATEGORY_BLOCK);
			TestLog.debug(testcaseName
					+ " addServiceToFav ,commit is successful ");
			for (int index = 0; index < epgServiceList.numberOfValidServices(); index++) {
				service = (Service) epgServiceList.get(index);
				TestLog.debug(testcaseName + " service at index [" + index
						+ "] = " + service.getServiceName());
			}
			if (epgServiceList != null) {
				epgServiceList.destroy();
				epgServiceList = null;
			}
			service = null;
			service2 = null;
			TestLog.debug(testcaseName
					+ "addServicesToBlockModifiableList ends");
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

	}

	private void deleteFewServices() {
		TestLog.debug(testcaseName + "deleteFewServices start");
		if (epgServiceList3.numberOfValidServices() > 0) {
			PersistentStoreManager prstManager = PersistentStoreManager
					.getInstance();
			int validServiceSize = epgServiceList3.numberOfValidServices();
			for (int index = 1; index < validServiceSize; index += 2) {
				epgServiceList3.remove(index);
			}
			try {
				epgServiceList3.deFragment();
				TestLog.debug(testcaseName
						+ "remove Services deFragment successful");
				prstManager.commit(EPGServiceList.LIST_CATEGORY_BLOCK);
				TestLog.debug(testcaseName
						+ "remove Services commit successful");
			} catch (PersistentStoreException e) {
				exceptionCaught = true;
				TestLog.debug(testcaseName
						+ "PersistentStoreException ocured !! id= "
						+ e.getMessage());
				e.printStackTrace();
			} catch (InvalidParameterException e) {
				exceptionCaught = true;
				TestLog.debug(testcaseName
						+ "InvalidParameterException ocured !! id= "
						+ e.getMessageId());
				e.printStackTrace();
			}
			if (epgServiceList3 != null) {
				epgServiceList3.destroy();
				epgServiceList3 = null;
			}
		} else {
			TestLog.debug(testcaseName
					+ "deleteFewServices, services not found so can't delete");
		}
		TestLog.debug(testcaseName + "deleteFewServices ends");
	}

	private void getBlockedList() {
		TestLog.debug(testcaseName + "getBlockedList start");

		EPGServiceListFilter[] serviceFilter1 = new EPGServiceListFilter[2];
		serviceFilter1[0] = (EPGServiceListFilter) EPGServiceListFilter
				.getEPGServiceListFilter();
		TestLog.debug(testcaseName + ", serviceFilter is got");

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
			TestLog.debug(testcaseName + " composite service filter is added");

			epgServiceList1 = serviceListFactory
					.getEPGServiceList(compositeServiceFilter1);
			TestLog.debug(testcaseName + ",  EpgServiceList size = "
					+ epgServiceList1.size());

			for (int index = 0; index < epgServiceList1.size(); index++) {
				Service service = (Service) epgServiceList1.get(index);
				TestLog.debug(testcaseName + " service at index [" + index
						+ "] = " + service.getServiceName());
				if (blockedListAccessTime == 0) {
					serviceArray1[index] = service.getServiceName();
					TestLog.debug(testcaseName + " serviceArray1[index]  = "
							+ serviceArray1[index]);
				} else if (blockedListAccessTime == 1) {
					serviceArray2[index] = service.getServiceName();
					TestLog.debug(testcaseName + " serviceArray2[index]  = "
							+ serviceArray2[index]);
				}
			}
			blockedListAccessTime++;
		} catch (InvalidParameterException e) {
			exceptionCaught = true;
			TestLog.debug(testcaseName
					+ "InvalidParameterException ocured !! id= "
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
		}

		TestLog.debug(testcaseName + "getBlockedList ends");

	}

	private void cleanUp() {
		TestLog.debug(testcaseName + "cleanup start");
		if (epgServiceList1 != null) {
			epgServiceList1.destroy();
			epgServiceList1 = null;
		}
		serviceListFactory = null;
		TestLog.debug(testcaseName + "cleanup ends");
	}

	private void removeAllServices() {
		TestLog.debug(testcaseName + "removeAllServices starts");
		PersistentStoreManager psmanager = PersistentStoreManager.getInstance();
		TestLog.debug(testcaseName + " valid epgservice list size = "
				+ epgServiceList3.numberOfValidServices());
		try {
			if (epgServiceList3.numberOfValidServices() > 0) {
				epgServiceList3.removeAll();
				psmanager.commit(EPGServiceList.LIST_CATEGORY_BLOCK);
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
		if (epgServiceList3 != null) {
			epgServiceList3.destroy();
			epgServiceList3 = null;
		}
		TestLog.debug(testcaseName + "removeAllServices ends");
	}

	private void validateResult() {
		TestLog.debug(testcaseName + "validateResult start");
		TestLog.debug(testcaseName + "validateResult, initialBlockedListSerSize = "
				+ initialBlockedListSerSize);
		TestLog.debug(testcaseName + "validateResult, newFavListSize = "
				+ newBlockedListSize);
		for (int index = 0; index < serviceArray2.length; index++) {
			TestLog.debug(testcaseName + " serviceArray1[index * 2] = "
					+ serviceArray1[index * 2]);
			TestLog.debug(testcaseName + " serviceArray2[index] = "
					+ serviceArray2[index]);
		}
		for (int index = 0; index < serviceArray2.length; index++) {
			if (serviceArray1[index * 2] == serviceArray2[index]) {
				eventDidnotMatched = true;
			} else {
				eventDidnotMatched = false;
				break;
			}
		}
		TestLog.debug(testcaseName + "validateResult, eventDidnotMatched = "
				+ eventDidnotMatched);
		if ((exceptionCaught == false) && (eventDidnotMatched == true)) {
			TestLog.debug(testcaseName + " Test PASSED");
			setResult(PASS);
		} else {
			TestLog.debug(testcaseName + " Test FAILED");
			setResult(FAIL);
		}

		TestLog.debug(testcaseName + "validateResult ends");
	}

	private void getGeneralServiceList() {
		TestLog.debug(testcaseName + "getGeneralServiceList starts");
		CompositeServiceFilter compositeFilter = CompositeServiceFilter
				.getCompositeServiceFilter();
		EPGServiceListFilter[] serviceFilter = new EPGServiceListFilter[2];

		serviceFilter[0] = (EPGServiceListFilter) EPGServiceListFilter
				.getEPGServiceListFilter();

		try {
			serviceFilter[0] = (EPGServiceListFilter) EPGServiceListFilter
					.getEPGServiceListFilter();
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

			TestLog.debug(testcaseName + " EpgServiceList size = "
					+ generalList.size());

			Service service = null;
			for (int index = 0; index < generalList.size(); index++) {
				service = (Service) generalList.get(index);
				TestLog.debug(testcaseName + " service at index [" + index
						+ "] = " + service.getServiceName());
			}
		} catch (InvalidParameterException e) {
			exceptionCaught = true;
			TestLog.debug(testcaseName
					+ "InvalidParameterException ocured !! id= "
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
					+ "InvalidParameterException ocured !! id= "
					+ e.getMessageId());
			e.printStackTrace();
		}
		TestLog.debug(testcaseName + "getGeneralServiceList end");
	}

}

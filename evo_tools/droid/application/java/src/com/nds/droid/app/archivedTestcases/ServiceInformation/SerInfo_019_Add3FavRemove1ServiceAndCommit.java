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
 *  File Name           :  SerInfo_019_Add3FavRemove1ServiceAndCommit.java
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
 * Test to add Favourite a service and commit. Steps:- Retrieve general service
 * and select one service from it. Retrieve favourite modifiable service list
 * and add one service to it. commit the changes.Now again retrieve the
 * favourite read only list. If size of favourite servicelist is changed(
 * increased by 1)and no any exception occured pass the test case else fail the
 * test case In Cleanup part delete the added service
 */

public class SerInfo_019_Add3FavRemove1ServiceAndCommit extends TestCase {
	private String testcaseName = " SerInfo_019_Add3FavRemove1ServiceAndCommit ";
	private String[] serviceArray1 = new String[3];
	private String[] serviceArray2 = new String[2];
	private boolean exceptionCaught = false;
	private int initialFavListSerSize;
	private boolean serviceDidnotMatched;
	private int favAccessTime;

	private EPGServiceList epgServiceList;
	private EPGServiceList epgServiceList1;
	private EPGServiceList epgServiceList2;
	private EPGServiceList epgServiceList3;
	private ServiceListFactory serviceListFactory;
	private EPGServiceList generalList;

	public boolean init(String sequenceId, TestCaseParam param) {
		TestLog.debug(testcaseName + "init start");
		serviceListFactory = ServiceListFactory.getInstance();
		getGeneralServiceList();
		addServicesToFavModifiableList();
		stall(5000);
		TestLog.debug(testcaseName + "init ends");
		return true;
	}

	public void execute() {
		TestLog.debug(testcaseName + "execute start");
		getFavList();
		getFavModifiedList();
		deleteOneService();
		TestLog.debug(testcaseName + "execute ends");
		stall(5000);
	}

	public void unInit() {
		getFavList();
		getFavModifiedList();
		removeAllServices();
		validateResult();
		cleanUp();
	}

	private void deleteOneService() {
		TestLog.debug(testcaseName + "deleteOneService start");
		if (epgServiceList3.numberOfValidServices() > 2) {
			PersistentStoreManager prstManager = PersistentStoreManager
					.getInstance();
			epgServiceList3.remove(1);
			try {
				epgServiceList3.deFragment();
				TestLog.debug(testcaseName
						+ "remove Services deFragment successful");
				prstManager.commit(EPGServiceList.LIST_CATEGORY_FAVORITE);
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
					+ "deleteOneService, services not found so can't delete");
		}
		TestLog.debug(testcaseName + "deleteOneService ends");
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
			serviceFilter[0]
					.setServiceFilterEndChannelNumber(ServiceInformationSuite.END_CHANNEL_NUMBER);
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
			serviceFilter[1]
					.setServiceFilterEndChannelNumber(ServiceInformationSuite.END_CHANNEL_NUMBER);
			serviceFilter[1].setUserID(DVBService.USER_ID_1);
			serviceFilter[1].setListType(EPGServiceListFilter.LIST_TYPE_AUTO);

			compositeFilter.add(serviceFilter[1]);

			epgServiceList2 = serviceListFactory
					.getEPGServiceList(compositeFilter);

			TestLog.debug(testcaseName + ",  EpgServiceList size = "
					+ epgServiceList2.size() + " Valid size = "
					+ epgServiceList2.numberOfValidServices());

			Service service = null;
			for (int index = 0; index < epgServiceList2.numberOfValidServices(); index++) {
				service = (Service) epgServiceList2.get(index);
				TestLog.debug(testcaseName + " service at index [" + index
						+ "] = " + service.getServiceName());
				if (favAccessTime == 0) {
					serviceArray1[index] = service.getServiceName();
					TestLog.debug(testcaseName + " serviceArray1[index]  = "
							+ serviceArray1[index]);
				} else if (favAccessTime == 1) {
					serviceArray2[index] = service.getServiceName();
					TestLog.debug(testcaseName + " serviceArray2[index]  = "
							+ serviceArray2[index]);
				}
			}
			favAccessTime++;
			if (epgServiceList2 != null) {
				epgServiceList2.destroy();
				epgServiceList2 = null;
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

	private void cleanUp() {
		TestLog.debug(testcaseName + "cleanup start");
		if (epgServiceList1 != null) {
			epgServiceList1.destroy();
			epgServiceList1 = null;
		}
		serviceListFactory = null;
		TestLog.debug(testcaseName + "cleanup ends");
	}

	private void getFavModifiedList() {
		TestLog.debug(testcaseName + "getFavModifiedList starts");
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
			epgServiceList3 = serviceListFactory
					.getEPGServiceList(compositeFilter);

			TestLog.debug(testcaseName + ",  EpgServiceList size = "
					+ epgServiceList3.size() + " Valid size = "
					+ epgServiceList3.numberOfValidServices());
			Service service = null;
			for (int index = 0; index < epgServiceList3.numberOfValidServices(); index++) {
				service = (Service) epgServiceList3.get(index);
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

		TestLog.debug(testcaseName + "getFavModifiedList ends");
	}

	private void removeAllServices() {
		TestLog.debug(testcaseName + "removeAllServices starts");
		PersistentStoreManager psmanager = PersistentStoreManager.getInstance();
		TestLog.debug(testcaseName + " valid epgservice list size = "
				+ epgServiceList3.numberOfValidServices());
		try {
			if (epgServiceList3.numberOfValidServices() > 0) {
				epgServiceList3.removeAll();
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
		if (epgServiceList3 != null) {
			epgServiceList3.destroy();
			epgServiceList3 = null;
		}
		TestLog.debug(testcaseName + "removeAllServices ends");
	}

	private void validateResult() {
		TestLog.debug(testcaseName + "validateResult start");
		TestLog.debug(testcaseName + "validateResult, initialFavListSerSize = "
				+ initialFavListSerSize);
		TestLog.debug(testcaseName + " serviceArray1[0] = " + serviceArray1[0]);
		TestLog.debug(testcaseName + " serviceArray1[0] = " + serviceArray1[2]);
		String serName1 = serviceArray1[0];
		String serName2 = serviceArray1[2];
		TestLog.debug(testcaseName + " serviceArray2[0] = " + serviceArray2[0]);
		TestLog.debug(testcaseName + " serviceArray2[0] = " + serviceArray2[1]);
		String serName3 = serviceArray2[0];
		String serName4 = serviceArray2[1];

		if (!serName1.equals(serName3)) {
			serviceDidnotMatched = true;
		}
		if (!serName2.equals(serName4)) {
			serviceDidnotMatched = true;
		}
		TestLog.debug(testcaseName + "validateResult, serviceDidnotMatched = "
				+ serviceDidnotMatched);
		TestLog.debug(testcaseName + "validateResult, exceptionCaught = "
				+ exceptionCaught);
		if ((exceptionCaught == false) && (serviceDidnotMatched == false)) {
			TestLog.debug(testcaseName + " Test PASSED");
			setResult(PASS);
		} else {
			TestLog.debug(testcaseName + " Test FAILED");
			setResult(FAIL);
		}
		TestLog.debug(testcaseName + "validateResult ends");
	}

	private void addServicesToFavModifiableList() {
		TestLog.debug(testcaseName + "addServicesToFavModifiableList starts");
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
			initialFavListSerSize = epgServiceList.numberOfValidServices();
			TestLog.debug(testcaseName + "initialfavserSize = "
					+ initialFavListSerSize);

			Service service2 = null;
			for (int index = 0; (index < generalList.size() && index < 3); index++) {
				service2 = (Service) generalList.get(index);
				if (!service2.isFavouriteService()) {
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
			persist.commit(EPGServiceList.LIST_CATEGORY_FAVORITE);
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
			TestLog.debug(testcaseName + "addServicesToFavModifiableList ends");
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
					+ "InvalidServiceException ocured !! id= "
					+ e.getMessageId());
			e.printStackTrace();
		}
		TestLog.debug(testcaseName + "getGeneralServiceList end");
	}

}

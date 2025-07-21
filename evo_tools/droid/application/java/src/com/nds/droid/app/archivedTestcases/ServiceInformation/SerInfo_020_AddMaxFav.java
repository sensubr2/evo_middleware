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
 *  File Name           :  SerInfo_020_AddMaxFav.java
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
 * Test to add maximum favourite service and commit. Steps:- Retrieve general service
 * list select services from it. Retrieve favourite modifiable service list and
 * add 100 services to it. commit the changes. Now again retrieve the favourite
 * read/write list. Add one more service to it and try to commit. If persistance
 * store Exception occured on adding 101th service pass the test case else fail
 * the test case
 */


public class SerInfo_020_AddMaxFav extends TestCase {

	private static final String TEST_CASE_NAME = " SerInfo_020_AddMaxFav ";
	private ServiceListFactory serviceListFactory;
	private EPGServiceList generalList;

	private EPGServiceList epgServiceList;
	private int initialfavserSize;
	private int afteraddfavserSize;
	private EPGServiceList epgServiceList1;
	private EPGServiceList favouriteServiceList;
	private EPGServiceList epgServiceList3;
	private boolean testCaseStatus = false;

	public boolean init(String sequenceId, TestCaseParam param) {
		TestLog.debug(TEST_CASE_NAME + "init start");
		serviceListFactory = ServiceListFactory.getInstance();		
		getFavModifiedList();
		removeAllFavServices();
		//we are waiting here to refresh the list
		stall(5000);
		TestLog.debug(TEST_CASE_NAME + "init ends");
		return true;
	}

	public void execute() {
		TestLog.debug(TEST_CASE_NAME + "execute start");
		getGeneralServiceList();
		getFavModifiableList();
		addMaxFavouriteList();
		getFavList();
		validateResult();
		//we are waiting here to refresh the list
		stall(5000);
		TestLog.debug(TEST_CASE_NAME + "execute ends");
	}

	public void unInit() {
		getFavModifiedList();
		removeAllFavServices();
		cleanUp();
	}
	private void addMaxFavouriteList() {
		TestLog.debug(TEST_CASE_NAME + "addMaxFavouriteList start");
		Service service = null;
		int index = 0;
		try {
			initialfavserSize = epgServiceList.numberOfValidServices();
			TestLog.debug(TEST_CASE_NAME + "initialfavserSize = "
					+ initialfavserSize + " ServiceList Size : " + generalList.size());

			for (; (index < generalList.size()
					&& index < ServiceInformationSuite.MAX_FAVOURITE_SERVICES); index++) {
				service = (Service) generalList.get(index);
				if (!service.isFavouriteService()) {
					TestLog.debug(TEST_CASE_NAME + " service to add  = "
							+ service.getServiceName());
					epgServiceList.add(service);
				} else {
					TestLog.debug(TEST_CASE_NAME + " service already fav  = "
							+ service.getServiceName());
				}
			}
			
			PersistentStoreManager persist = PersistentStoreManager
					.getInstance();
			
			service = (Service) generalList.get(index);
			if(!service.isFavouriteService()){
				service = (Service) generalList.get(index);
			}else{
				service = (Service) generalList.get(index+1);
			}
			
			if (generalList != null) {
				generalList.destroy();
				generalList = null;
			}
			epgServiceList.deFragment();
			TestLog.debug(TEST_CASE_NAME + " PersistentStoreManager is got ");
			persist.commit(EPGServiceList.LIST_CATEGORY_FAVORITE);			
			
			TestLog.debug(TEST_CASE_NAME + " 100 servcices has been added, next service to add  = "
					+ service.getServiceName());
			
			epgServiceList.add(service);

			persist.commit(EPGServiceList.LIST_CATEGORY_FAVORITE);
			TestLog.debug(TEST_CASE_NAME
					+ " addServiceToFav ,commit is successful ");
			if (epgServiceList != null) {
				epgServiceList.destroy();
				epgServiceList = null;
			}

			TestLog.debug(TEST_CASE_NAME + "execute ends");
		} catch (InvalidServiceException e) {

			TestLog.debug(TEST_CASE_NAME
					+ "InvalidServiceException ocured !! id= "
					+ e.getMessageId());
			e.printStackTrace();
		} catch (PersistentStoreException e) {

			if (index == ServiceInformationSuite.MAX_FAVOURITE_SERVICES) {
				testCaseStatus = true;
			}
			afteraddfavserSize = epgServiceList.numberOfValidServices();
			if (epgServiceList != null) {
				epgServiceList.destroy();
				epgServiceList = null;
			}

			TestLog.debug(TEST_CASE_NAME
					+ "PersistentStoreException ocured !! id= "
					+ e.getMessage());
			e.printStackTrace();
		} catch (InvalidParameterException e) {

			TestLog.debug(TEST_CASE_NAME
					+ "InvalidParameterException ocured !! id= "
					+ e.getMessageId());
			e.printStackTrace();
		}catch (Exception e) {
			TestLog.debug(TEST_CASE_NAME
					+ "InvalidParameterException ocured !! id= "
					+ e.getMessage());
			e.printStackTrace();
		}
		TestLog.debug(TEST_CASE_NAME + "addMaxFavouriteList end");
	}

	private void getFavList() {
		TestLog.debug(TEST_CASE_NAME + "getFavList starts");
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

			favouriteServiceList = serviceListFactory
					.getEPGServiceList(compositeFilter);

			TestLog.debug(TEST_CASE_NAME + ",  EpgServiceList size = "
					+ favouriteServiceList.size() + " Valid size = "
					+ favouriteServiceList.numberOfValidServices());
			afteraddfavserSize = favouriteServiceList.numberOfValidServices();
			TestLog.debug(TEST_CASE_NAME + "afteraddfavserSize = "
					+ afteraddfavserSize);

			Service service = null;
			for (int index = 0; index < favouriteServiceList
					.numberOfValidServices(); index++) {
				service = (Service) favouriteServiceList.get(index);
				TestLog.debug(TEST_CASE_NAME + " service at index [" + index
						+ "] = " + service.getServiceName());
			}
			if (favouriteServiceList != null) {
				favouriteServiceList.destroy();
				favouriteServiceList = null;
			}
		} catch (InvalidParameterException e) {
			TestLog.debug(TEST_CASE_NAME
					+ "InvalidParameter Exception ocured !! id= "
					+ e.getMessageId());
			e.printStackTrace();
		} catch (ObjectNotCreatedException e) {

			TestLog.debug(TEST_CASE_NAME
					+ "ObjectNotCreatedException ocured !! id= "
					+ e.getExceptionID());
			e.printStackTrace();
		} catch (InvalidServiceException e) {

			TestLog.debug(TEST_CASE_NAME
					+ "InvalidServiceException ocured !! id= "
					+ e.getMessageId());
			e.printStackTrace();
		} catch (Exception e) {
			TestLog.debug(TEST_CASE_NAME + "Exception ocured !! id= "
					+ e.getMessage());
			e.printStackTrace();
		}

		TestLog.debug(TEST_CASE_NAME + "getFavList ends");
	}


	private void cleanUp() {
		TestLog.debug(TEST_CASE_NAME + "cleanup start");
		if (epgServiceList1 != null) {
			epgServiceList1.destroy();
			epgServiceList1 = null;
		}
		serviceListFactory = null;
		TestLog.debug(TEST_CASE_NAME + "cleanup ends");
	}

	private void getFavModifiedList() {
		TestLog.debug(TEST_CASE_NAME + "getFavModifiedList starts");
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
			TestLog.debug(TEST_CASE_NAME + "compositeFilter is added");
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
			TestLog.debug(TEST_CASE_NAME + "compositeFilter is added");
			epgServiceList3 = serviceListFactory
					.getEPGServiceList(compositeFilter);

			TestLog.debug(TEST_CASE_NAME + ",  EpgServiceList size = "
					+ epgServiceList3.size() + " Valid size = "
					+ epgServiceList3.numberOfValidServices());
			Service service = null;
			for (int index = 0; index < epgServiceList3.numberOfValidServices(); index++) {
				service = (Service) epgServiceList3.get(index);
				TestLog.debug(TEST_CASE_NAME + " service at index [" + index
						+ "] = " + service.getServiceName());
			}

		} catch (InvalidParameterException e) {

			TestLog.debug(TEST_CASE_NAME
					+ "InvalidParameter Exception ocured !! id= "
					+ e.getMessageId());
			e.printStackTrace();
		} catch (ObjectNotCreatedException e) {

			TestLog.debug(TEST_CASE_NAME
					+ "ObjectNotCreatedException ocured !! id= "
					+ e.getExceptionID());
			e.printStackTrace();
		} catch (InvalidServiceException e) {

			TestLog.debug(TEST_CASE_NAME
					+ "InvalidServiceException ocured !! id= "
					+ e.getMessageId());
			e.printStackTrace();
		} catch (Exception e) {

			TestLog.debug(TEST_CASE_NAME + "Exception ocured !! id= "
					+ e.getMessage());
			e.printStackTrace();
		}

		TestLog.debug(TEST_CASE_NAME + "getFavModifiedList ends");
	}

	private void removeAllFavServices() {
		TestLog.debug(TEST_CASE_NAME + "removeAllFavServices starts");
		PersistentStoreManager psmanager = PersistentStoreManager.getInstance();
		TestLog.debug(TEST_CASE_NAME + " valid epgservice list size = "
				+ epgServiceList3.numberOfValidServices());
		try {
			if ((epgServiceList3.numberOfValidServices() > 0)) {
				epgServiceList3.removeAll();
				psmanager.commit(EPGServiceList.LIST_CATEGORY_FAVORITE);
				TestLog.debug(TEST_CASE_NAME
						+ "removeAllFavServices commit successful");
			}
		} catch (PersistentStoreException e) {

			TestLog.debug(TEST_CASE_NAME
					+ "InvalidServiceException ocured !! id= " + e.getMessage());
			e.printStackTrace();
		} catch (InvalidParameterException e) {

			TestLog.debug(TEST_CASE_NAME
					+ "InvalidServiceException ocured !! id= "
					+ e.getMessageId());
			e.printStackTrace();
		}
		if (epgServiceList3 != null) {
			epgServiceList3.destroy();
			epgServiceList3 = null;
		}
		TestLog.debug(TEST_CASE_NAME + "removeAllFavServices ends");
	}

	private void validateResult() {
		TestLog.debug(TEST_CASE_NAME + "validateResult start");
		TestLog.debug(TEST_CASE_NAME + "initialfavserSize = "
				+ initialfavserSize);
		TestLog.debug(TEST_CASE_NAME + "afteraddfavserSize = "
				+ afteraddfavserSize);
		if (testCaseStatus
				&& (afteraddfavserSize == ServiceInformationSuite.MAX_FAVOURITE_SERVICES)) {
			TestLog.debug(TEST_CASE_NAME + " Test PASSED");
			setResult(PASS);
		} else {
			TestLog.debug(TEST_CASE_NAME + " Test FAILED");
			setResult(FAIL);
		}
		
		TestLog.debug(TEST_CASE_NAME + "validateResult ends");
	}

	private void getFavModifiableList() {
		TestLog.debug(TEST_CASE_NAME + "getFavModifiableList starts");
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

			TestLog.debug(TEST_CASE_NAME + ",  EpgServiceList size = "
					+ epgServiceList.size() + " Valid size = "
					+ epgServiceList.numberOfValidServices());
			Service service = null;
			for (int index = 0; index < epgServiceList.numberOfValidServices(); index++) {
				service = (Service) epgServiceList.get(index);
				TestLog.debug(TEST_CASE_NAME + " service at index [" + index
						+ "] = " + service.getServiceName());
			}

		} catch (InvalidParameterException e) {

			TestLog.debug(TEST_CASE_NAME
					+ "InvalidParameter Exception ocured !! id= "
					+ e.getMessageId());
			e.printStackTrace();
		} catch (ObjectNotCreatedException e) {

			TestLog.debug(TEST_CASE_NAME
					+ "ObjectNotCreatedException ocured !! id= "
					+ e.getExceptionID());
			e.printStackTrace();
		} catch (InvalidServiceException e) {

			TestLog.debug(TEST_CASE_NAME
					+ "InvalidServiceException ocured !! id= "
					+ e.getMessageId());
			e.printStackTrace();
		} catch (Exception e) {

			TestLog.debug(TEST_CASE_NAME + "Exception ocured !! id= "
					+ e.getMessage());
			e.printStackTrace();
		}

		TestLog.debug(TEST_CASE_NAME + "getFavModifiableList ends");
	}

	private void getGeneralServiceList() {
		TestLog.debug(TEST_CASE_NAME + "getGeneralServiceList starts");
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
			serviceFilter[0].setDVBServiceTypeMask(ServiceInformationSuite.DVB_SERVICE_MASK);
			serviceFilter[0].setServiceFilterEndChannelNumber(ServiceInformationSuite.END_CHANNEL_NUMBER);
			serviceFilter[0].setEPGInfoBits((byte) 0);

			compositeFilter.add(serviceFilter[0]);

			serviceFilter[1] = (EPGServiceListFilter) EPGServiceListFilter
					.getEPGServiceListFilter();
			serviceFilter[1]
					.setNetworkType(EnhancedServiceFilter.NETWORK_TYPE_OTHER_NETWORK);
			serviceFilter[1].setDVBServiceTypeMask(ServiceInformationSuite.DVB_SERVICE_MASK);
			serviceFilter[1]
					.setOtherNetworkServiceListSource(EnhancedServiceFilter.OTHER_NETWORK_SERVICE_LIST_SOURCE_STORED);
			serviceFilter[1].setEPGInfoBits((byte) 0);

			compositeFilter.add(serviceFilter[1]);

			generalList = serviceListFactory.getEPGServiceList(compositeFilter);

			TestLog.debug(TEST_CASE_NAME + " EpgServiceList size = "
					+ generalList.size());

			Service service = null;
			for (int index = 0; index < generalList.size(); index++) {
				service = (Service) generalList.get(index);
				TestLog.debug(TEST_CASE_NAME + " service at index [" + index
						+ "] = " + service.getServiceName());
			}
		} catch (InvalidParameterException e) {
			TestLog.debug(TEST_CASE_NAME
					+ "InvalidParameterException ocured !! id= "
					+ e.getMessageId());
			e.printStackTrace();
		} catch (ObjectNotCreatedException e) {
			TestLog.debug(TEST_CASE_NAME
					+ "ObjectNotCreatedException ocured !! id= "
					+ e.getExceptionID());
			e.printStackTrace();
		} catch (InvalidServiceException e) {
			TestLog.debug(TEST_CASE_NAME
					+ "InvalidServiceException ocured !! id= "
					+ e.getMessageId());
			e.printStackTrace();
		}
		TestLog.debug(TEST_CASE_NAME + "getGeneralServiceList end");
	}

}

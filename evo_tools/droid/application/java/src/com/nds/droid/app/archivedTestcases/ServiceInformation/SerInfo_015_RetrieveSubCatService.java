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
 *  File Name           :  SerInfo_015_RetrieveSubCatService.java
 *  Author              :  Ajayk
 *
 *****************************************************************************
 */
package com.nds.droid.app.testcases.ServiceInformation;

import com.nds.core.ObjectNotCreatedException;
import com.nds.core.epg.si.service.DVBServiceCategoryImpl;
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
import com.nds.epg.si.service.ServiceCategory;

/**
 * Test to retrive the service in sub
 * category(News,entertainment,sports,movies,music,children and youth, Arts and
 * cultures) steps:- set all the filters with correct parameter. Add it to
 * composite service filter. using service list factory get epg service list if
 * epgserviceList is greater than 0(it may be 0 also) and no any exception
 * occured pass the test case else fail.
 * 
 */

public class SerInfo_015_RetrieveSubCatService extends TestCase {
	private EPGServiceList generalList;
	private ServiceListFactory serviceListFactory;
	private String testcaseName = "SerInfo_015_RetrieveSubCatService ";
	private EPGServiceList epgServiceList;
	private boolean exceptionOccured;
	private boolean validSubCatServiceGot = false;
	private int genreCategory;
	private boolean emptySubCatServiceGot = false;

	public boolean init(String sequenceId, TestCaseParam param) {
		TestLog.debug(testcaseName + "init start");
		serviceListFactory = ServiceListFactory.getInstance();
		getGeneralServiceList();
		TestLog.debug(testcaseName + "init ends");
		return true;
	}

	public void execute() {
		TestLog.debug(testcaseName + "execute starts");
		if (generalList != null) {
			generalList.destroy();
			generalList = null;
		}
		for (int index = 0; index < 2; index++) {
			if (index == 0) {
				genreCategory = ServiceInformationSuite.SUB_CATEGORY_HAVING_EMPTY_SERVICE;
			} else {
				genreCategory = ServiceInformationSuite.SUB_CATEGORY_HAVING_VALID_SERVICE;
			}
			getCatagerisedServiceList(genreCategory);
		}
		TestLog.debug(testcaseName + "execute ends");
	}

	public void unInit() {
		TestLog.debug(testcaseName + "unInit starts");
		TestLog.debug(testcaseName + "exceptionOccured = " + exceptionOccured);
		TestLog.debug(testcaseName + "serviceForMovSubCategGot = "
				+ validSubCatServiceGot);
		TestLog.debug(testcaseName + "emptySubCatServiceGot = "
				+ emptySubCatServiceGot);
		if ((exceptionOccured == false) && (validSubCatServiceGot == true)
				&& (emptySubCatServiceGot == true)) {
			setResult(PASS);
		} else {
			setResult(FAIL);
		}

	}

	private void getGeneralServiceList() {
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

			TestLog.debug(testcaseName + " EpgServiceList size = "
					+ generalList.size());

			Service service = null;
			for (int index = 0; index < generalList.size(); index++) {
				service = (Service) generalList.get(index);
				TestLog.debug(testcaseName + " service at index [" + index
						+ "] = " + service.getServiceName());
				TestLog.debug(testcaseName + " service at index [" + index
						+ "] = " + service.getServiceType());
			}
		} catch (InvalidParameterException e) {
			exceptionOccured = true;
			TestLog.debug(testcaseName
					+ "InvalidParameterException ocured !! id= "
					+ e.getMessageId());
			e.printStackTrace();
		} catch (ObjectNotCreatedException e) {
			exceptionOccured = true;
			TestLog.debug(testcaseName
					+ "ObjectNotCreatedException ocured !! id= "
					+ e.getExceptionID());
			e.printStackTrace();
		} catch (InvalidServiceException e) {
			exceptionOccured = true;
			TestLog.debug(testcaseName
					+ "InvalidServiceException ocured !! id= "
					+ e.getMessageId());
			e.printStackTrace();
		}
	}

	private void getCatagerisedServiceList(int categoryIndex) {

		TestLog.debug(testcaseName
				+ ", getCatagerisedServiceList starts , and index = "
				+ categoryIndex);
		CompositeServiceFilter compositeFilter = CompositeServiceFilter
				.getCompositeServiceFilter();
		EPGServiceListFilter[] serviceFilter = new EPGServiceListFilter[1];
		try {
			serviceFilter[0] = (EPGServiceListFilter) EPGServiceListFilter
					.getEPGServiceListFilter();
			serviceFilter[0]
					.setNetworkType(EnhancedServiceFilter.NETWORK_TYPE_BROADCASTER_NETWORK);
			serviceFilter[0]
					.setDVBServiceTypeMask(ServiceInformationSuite.DVB_SERVICE_GUIDE_MASK);
			serviceFilter[0]
					.setServiceFilterEndChannelNumber(ServiceInformationSuite.END_CHANNEL_NUMBER);
			ServiceCategory serviceCategory = new DVBServiceCategoryImpl();
			serviceCategory.setGenre(categoryIndex);
			serviceFilter[0].setServiceFilterServiceCategory(serviceCategory);

			SortCriteria sc = new SortCriteria();
			sc.setSortType(SortCriteria.SORT_TYPE_CHANNEL_NUMBER);
			sc.setSortOrder(SortCriteria.SORT_ORDER_ASCENDING);
			compositeFilter.add(serviceFilter[0]);

			epgServiceList = serviceListFactory.getEPGServiceList(
					compositeFilter, sc);

			TestLog.debug(testcaseName + ",  EpgServiceList size = "
					+ epgServiceList.size());
			Service service = null;
			for (int index = 0; index < epgServiceList.size(); index++) {
				service = (Service) epgServiceList.get(index);
				TestLog.debug(testcaseName + " service at index [" + index
						+ "] = " + service.getServiceName());
			}
			if (categoryIndex == ServiceInformationSuite.SUB_CATEGORY_HAVING_EMPTY_SERVICE) {
				if (epgServiceList.size() == 0)
					emptySubCatServiceGot = true;
			}
			if (categoryIndex == ServiceInformationSuite.SUB_CATEGORY_HAVING_VALID_SERVICE) {
				if (epgServiceList.size() > 0)
					validSubCatServiceGot = true;
			}
			if (epgServiceList != null) {
				epgServiceList.destroy();
				epgServiceList = null;
			}
			compositeFilter = null;
			serviceFilter[0] = null;
		} catch (InvalidParameterException e) {
			exceptionOccured = true;
			TestLog.debug(testcaseName
					+ "InvalidParameter Exception ocured !! id= "
					+ e.getMessageId());
			e.printStackTrace();
		} catch (ObjectNotCreatedException e) {
			exceptionOccured = true;
			TestLog.debug(testcaseName
					+ "ObjectNotCreatedException ocured !! id= "
					+ e.getExceptionID());
			e.printStackTrace();
		} catch (InvalidServiceException e) {
			exceptionOccured = true;
			TestLog.debug(testcaseName
					+ "InvalidServiceException ocured !! id= "
					+ e.getMessageId());
			e.printStackTrace();
		} catch (Exception e) {
			exceptionOccured = true;
			TestLog.debug(testcaseName + "Exception ocured !! id= "
					+ e.getMessage());
			e.printStackTrace();
		}
	}

}

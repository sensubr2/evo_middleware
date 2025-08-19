/* ***************************************************************************
 *  Copyright (c) 2025  : Synamedia Pvt Ltd.
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in Synamedia Pvt Ltd. without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 ******************************************************************************
 *
 *  Project Name        :  Evo Platform L3
 *  Task/Module Name    :  ServiceGenre
 *  File Name           :  S18_T1_ServiceGenre.java
 *  Author              :  Basavant
 *
 *****************************************************************************
 */
package com.nds.droid.app.testcases.ServiceGenre;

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
 * Test to retrieve the service category(News,entertainment,sports,movies,music,children and youth, Arts and
 * cultures) steps:- set all the filters with correct parameter. Add it to
 * composite service filter. using service list factory get epg service list if
 * epgserviceList is greater than 0(it may be 0 also) and no any exception
 * occurred pass the test case else fail.
 * 
 */

public class S18_T1_ServiceGenre extends TestCase {
	private EPGServiceList generalList;
	private ServiceListFactory serviceListFactory;
	private String testcaseName = "S18_T1_ServiceGenre ";
	private EPGServiceList epgServiceList;
	private boolean exceptionOccured;
	private boolean validSubCatServiceGot = false;
	private int genreCategory;
	private boolean emptySubCatServiceGot = false;

	public boolean init(String sequenceId, TestCaseParam param) {
		TestLog.debug(testcaseName + "init start");
		serviceListFactory = ServiceListFactory.getInstance();
		//getGeneralServiceList();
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
				genreCategory = ServiceGenreSuite.SUB_CATEGORY_HAVING_EMPTY_SERVICE_LIST;
			} else {
				genreCategory = ServiceGenreSuite.SUB_CATEGORY_HAVING_VALID_SERVICE_LIST;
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
					.setDVBServiceTypeMask(ServiceGenreSuite.DVB_SERVICE_GUIDE_MASK);
			serviceFilter[0]
					.setServiceFilterEndChannelNumber(ServiceGenreSuite.END_CHANNEL_NUMBER);
			ServiceCategory serviceCategory = new DVBServiceCategoryImpl();
			serviceCategory.setGenre(categoryIndex);
			serviceFilter[0].setServiceFilterServiceCategory(serviceCategory);

			SortCriteria sc = new SortCriteria();
			sc.setSortType(SortCriteria.SORT_TYPE_NONE);
			sc.setSortOrder(SortCriteria.SORT_ORDER_NONE);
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
			if (categoryIndex == ServiceGenreSuite.SUB_CATEGORY_HAVING_EMPTY_SERVICE_LIST) {
				if (epgServiceList.size() == 0)
					emptySubCatServiceGot = true;
			}
			if (categoryIndex == ServiceGenreSuite.SUB_CATEGORY_HAVING_VALID_SERVICE_LIST) {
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

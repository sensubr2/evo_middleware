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
 *  Project Name        :  EVENT/Droid
 *  Task/Module Name    :  EVENT(VCL/MB)
 *  File Name           :  SIData_025_sevenDaysEventsOfOneServiceUsingGSA.java
 *  Author              :  Surya Surampudi
 *
 *****************************************************************************
 */

package com.nds.droid.app.testcases.SIData;

import com.nds.core.ObjectNotCreatedException;
import com.nds.core.content.ContentOriginType;
import com.nds.core.util.InvalidLocatorException;
import com.nds.droid.app.helper.ParameterExtractor;
import com.nds.droid.app.helper.gsa.GlobalSearchQueryUtil;
import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;
import com.nds.epg.appbase.EPGTime;
import com.nds.epg.appbase.InvalidParameterException;
import com.nds.epg.globalsearch.ContentOriginFilter;
import com.nds.epg.globalsearch.GlobalSearchException;
import com.nds.epg.globalsearch.GlobalSearchFilter;
import com.nds.epg.globalsearch.GlobalSearchListener;
import com.nds.epg.globalsearch.GlobalSearchManager;
import com.nds.epg.globalsearch.GlobalSearchProvider;
import com.nds.epg.globalsearch.SearchFilter;
import com.nds.epg.globalsearch.SearchStatus;
import com.nds.epg.globalsearch.SortCriteria;
import com.nds.epg.globalsearch.SourceType;
import com.nds.epg.servicequery.CompositeServiceFilter;
import com.nds.epg.servicequery.EPGServiceList;
import com.nds.epg.servicequery.EPGServiceListFilter;
import com.nds.epg.servicequery.ServiceListFactory;
import com.nds.epg.si.service.InvalidServiceException;
import com.nds.epg.si.service.Service;
import com.nds.epg.si.service.ServiceFilter;
import com.nds.epg.si.service.ServiceLocator;
import com.nds.epg.system.ClientProfile;
import com.nds.epg.videoguard.VideoGuardException;
import com.nds.epg.videoguard.VideoGuardManager;

/**
 * Test to launch 7 days of events from single dash service using GSA Query
 * 
 * steps:- 1) Configure the locator for 7 services 2) create GSA request for
 * guide and fetch first 24 hrs of events of single service from guide start
 * time 3) set result element type grid 4) If results have received in callback
 * with 1 services and all events end time match with next event start time then
 * pass the test case else fail the test case
 * 
 * 
 * 
 */
public class SIData_026_SevenDaysEventsOfOneDashService extends TestCase
		implements GlobalSearchListener {
	private String testcaseName = " SIData_026_SevenDaysEventsOfOneDashService ";
	private GlobalSearchFilter gsFilter;
	private SortCriteria sortCriteria;
	private GlobalSearchManager gsManager;
	private GlobalSearchProvider gsProvider;
	private ServiceFilter serviceFilter;
	private CompositeServiceFilter compositeServiceFilter;
	private EPGServiceList epgServiceList;
	private ServiceLocator[] locator = new ServiceLocator[1];
	private Service service = null;
	
	private boolean exceptionCaught = false;
	private boolean everyThingUninitialized = false;

	private boolean allEventsPresent = true;
	private  int queryStartTime;
	private int queryEndTime;
	private String subType = "Dash_Service_Test";

	public boolean init(String sequenceId, TestCaseParam param) {

		TestLog.debug(testcaseName + "init start");
		configureServiceLocator();

		gsFilter = GlobalSearchFilter.getGlobalSearchFilter();
		ContentOriginFilter[] originFilters = new ContentOriginFilter[1];
		int[] origins = new int[2];
		originFilters[0] = ContentOriginFilter.getContentOriginFilter(SourceType.BROADCAST);
		origins[0] = ContentOriginType.LOCAL;
		origins[1] = ContentOriginType.REMOTE_NETWORK;
		originFilters[0].setOrigin(origins);

		gsFilter.setContentOriginFilters(originFilters);
		gsFilter.setResultElementType(SearchFilter.RESULT_ELEMENT_TYPE_GRID_ITEM);
		gsFilter.setResultElementGridItemType(SearchFilter.RESULT_ELEMENT_GRID_ITEM_TYPE_SERVICE);


		try {
			gsFilter.setLocators(locator);
		} catch (IllegalArgumentException e1) {
			exceptionCaught = true;
			TestLog.debug(testcaseName + ", init" + ", IllegalArgumentException is occured !!!!!" + e1.getMessage());
			e1.printStackTrace();
		} catch (InvalidLocatorException e1) {
			exceptionCaught = true;
			TestLog.debug(testcaseName + ", init" + ", InvalidLocatorException is occured !!!!!" + e1.getMessageId());
			e1.printStackTrace();
		}

		gsFilter.setSource(SourceType.BROADCAST);
		sortCriteria = new SortCriteria();
		sortCriteria.setOrder(SortCriteria.SORT_ORDER_ASCENDING);
		sortCriteria.setType(SortCriteria.SORT_TYPE_START_TIME);
		gsManager = GlobalSearchManager.getInstance();

		int queryStartTime = EPGTime.getUTCCurrentTime() + ParameterExtractor.getIntParamValue(param, "STARTDAY");
		int queryEndTime = EPGTime.getUTCCurrentTime() + ParameterExtractor.getIntParamValue(param, "ENDDAY");

		gsFilter.setStartTime(queryStartTime);
		gsFilter.setEndTime(queryEndTime);
		gsFilter.setRegionId(getRegionID());
		
		gsProvider = gsManager.getGlobalSearchProvider(gsFilter, sortCriteria, this);
		TestLog.debug(testcaseName + "init ends");
		return true;
	}

	// configuring locator to set in GSA query (gsfilter)

	private void configureServiceLocator() {

		TestLog.debug(testcaseName + "configureServiceLocator start");
		serviceFilter = EPGServiceListFilter.getEPGServiceListFilter();
		ServiceListFactory serviceListFactory = ServiceListFactory.getInstance();
		compositeServiceFilter = CompositeServiceFilter.getCompositeServiceFilter();

		try {
			serviceFilter.setServiceFilterStartChannelNumber(1);
			serviceFilter.setServiceFilterEndChannelNumber(1000);
			compositeServiceFilter.add(serviceFilter);
			epgServiceList = serviceListFactory.getEPGServiceList(compositeServiceFilter);

			TestLog.debug(
					testcaseName + ", configureServiceLocator" + ", EpgServiceList size = " + epgServiceList.size());
			for (int i = 0; i < epgServiceList.size(); ++i) {
				service = (Service) epgServiceList.get(i);
				if (subType.equals(service.getServiceName())) {
					break;
				}
			}
			locator[0] = service.getServiceLocator();
			TestLog.debug("service = " + service.getServiceName());

		} catch (InvalidParameterException e) {
			exceptionCaught = true;
			TestLog.debug(testcaseName + ", init" + ", IllegalArgumentException is occured !!!!!" + e.getMessageId());
			e.printStackTrace();
		} catch (ObjectNotCreatedException e) {
			exceptionCaught = true;
			TestLog.debug(testcaseName + ", init" + ", ObjectNotCreatedException is occured !!!!!" + e.getMessage());
			e.printStackTrace();
		} catch (InvalidServiceException e) {
			exceptionCaught = true;
			TestLog.debug(testcaseName + ", init" + ", InvalidServiceException is occured !!!!!" + e.getMessageId());
			e.printStackTrace();
		}
		TestLog.debug(testcaseName + "configureServiceLocator ends");
	}

	public void execute() {
		TestLog.debug(testcaseName + "execute start");
		try {
			gsProvider.startSearch();
		} catch (GlobalSearchException e) {
			exceptionCaught = true;
			TestLog.debug(testcaseName + ", init" + ", GlobalSearchException is occured !!!!!" + e.getMessageId());
			e.printStackTrace();
		}
		stall(10000);
		TestLog.debug(testcaseName + "execute ends");
	}

	private void cleanUpCode() {
		if (gsManager != null) {
			try {
				if (gsFilter != null) {
					gsFilter = null;
				}
				if (gsProvider != null) {
					TestLog.debug(testcaseName + " gsprovider destroy start ");
					gsProvider.dispose();
					TestLog.debug(testcaseName + " gsprovider destroy successful ");
				}
				if (compositeServiceFilter != null) {
					compositeServiceFilter = null;
				}
				if (locator != null) {
					locator = null;
				}
				if (serviceFilter != null) {
					serviceFilter = null;
				}
				if (epgServiceList != null) {
					epgServiceList.destroy();
					epgServiceList = null;
				}
				everyThingUninitialized = true;
			} catch (GlobalSearchException e) {
				exceptionCaught = true;
				TestLog.info(testcaseName + " GlobalSearchException : while dispose " + e.getMessageId() + " message "
						+ e.getMessage());
				e.printStackTrace();
			}
		}
	}

	public void unInit() {
		TestLog.debug(testcaseName + "uninit start");
		cleanUpCode();
		TestLog.debug(testcaseName + " validation start " + " exceptionCaught = " + exceptionCaught + 
				" everyThingUninitialized = " + everyThingUninitialized + " eventGot = "
				+ allEventsPresent);
		if (!exceptionCaught  && everyThingUninitialized && allEventsPresent) {
			setResult(PASS);
		} else {
			setResult(FAIL);
		}
		TestLog.debug(testcaseName + "uninit ends");
	}

	public void onGlobalSearchStart(GlobalSearchProvider globalSearchProvider, int status) {

		TestLog.info(testcaseName + "onGlobalSearchStart start status: " + status);

		if (status == SearchStatus.COMPLETED) {
			if (status == SearchStatus.COMPLETED) {
				allEventsPresent = GlobalSearchQueryUtil.validateAllEvents(testcaseName, globalSearchProvider, queryStartTime, queryEndTime);
			}			
		}
		TestLog.info(testcaseName + "onGlobalSearchStart end");
	}

	public void onGlobalSearchClose(GlobalSearchProvider globalSearchProvider, int status) {
		TestLog.debug(testcaseName + " onGlobalSearchClose : callback");
	}

	public void onGlobalSearchRetrieval(GlobalSearchProvider globalSearchProvider, int status) {
		TestLog.debug(testcaseName + " onGlobalSearchRetrieval : callback");
	}

	public void onGlobalSearchStop(GlobalSearchProvider globalSearchProvider, int status) {
		TestLog.debug(testcaseName + " onGlobalSearchStop : callback");
	}

	public void onGlobalSearchError(GlobalSearchProvider globalSearchProvider, int status) {
		TestLog.debug(testcaseName + " onGlobalSearchError : callback");
	}

	public void onGlobalSearchExpand(GlobalSearchProvider globalSearchProvider, int status) {
		TestLog.debug(testcaseName + " onGlobalSearchExpand : callback");

	}
	
	private String getRegionID() {
		String regionId = null;
		try {
			regionId = String.valueOf(VideoGuardManager.getInstance()
					.getBouquetID()
					+ ClientProfile.getInstance()
							.getClientBouquetOffsetForHybrid());
			TestLog.debug("getRegionID : regionId = " + regionId);
		} catch (VideoGuardException e) {
			TestLog.debug("getRegionID : Region id is not set");
			e.printStackTrace();
		}
		return regionId;
	}
	
}

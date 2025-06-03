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
 *  Task/Module Name    :  EVENT(PF and GUIDE)
 *  File Name           :  SIData_010_GuideWindowHrsForNthDay.java
 *  Author              :  Ajayk
 *
 *****************************************************************************
 */

package com.nds.droid.app.testcases.SIData;

import com.nds.core.ObjectNotCreatedException;
import com.nds.core.content.ContentOriginType;
import com.nds.core.util.InvalidLocatorException;
import com.nds.core.util.Locator;
import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;
import com.nds.epg.appbase.EPGTime;
import com.nds.epg.appbase.InvalidParameterException;
import com.nds.epg.content.management.ContentIterator;
import com.nds.epg.globalsearch.ContentOriginFilter;
import com.nds.epg.globalsearch.GlobalSearchException;
import com.nds.epg.globalsearch.GlobalSearchFilter;
import com.nds.epg.globalsearch.GlobalSearchListener;
import com.nds.epg.globalsearch.GlobalSearchManager;
import com.nds.epg.globalsearch.GlobalSearchProvider;
import com.nds.epg.globalsearch.GlobalSearchResultList;
import com.nds.epg.globalsearch.SearchFilter;
import com.nds.epg.globalsearch.SearchResultGridItem;
import com.nds.epg.globalsearch.SearchStatus;
import com.nds.epg.globalsearch.SortCriteria;
import com.nds.epg.globalsearch.SourceType;
import com.nds.epg.servicequery.CompositeServiceFilter;
import com.nds.epg.servicequery.EPGServiceList;
import com.nds.epg.servicequery.EPGServiceListFilter;
import com.nds.epg.servicequery.ServiceListFactory;
import com.nds.epg.si.event.Event;
import com.nds.epg.si.service.InvalidServiceException;
import com.nds.epg.si.service.Service;
import com.nds.epg.si.service.ServiceFilter;
import com.nds.epg.si.service.ServiceLocator;

/**
 * Test to launch guide for nth day for window hours
 * 
 * steps:- 1) Configure the locator for 7 services 2) create GSA request for
 * guide and fetch 2 hrs of events of 7 service for nth day for 2 hrs 3) set
 * result element type grid 4) If results have received in callback with 7
 * services and only 2hrs events,check the event start day and the day configure
 * by GSA search, If both are true then pass the test case else fail the test
 * case
 * 
 */

public class SIData_010_GuideWindowHrsForNthDay extends TestCase implements
		GlobalSearchListener {

	private String testcaseName = " SIData_010_GuideWindowHrsForNthDay ";
	private GlobalSearchFilter gsFilter;
	private SortCriteria sortCriteria;
	private GlobalSearchManager gsManager;
	private GlobalSearchProvider gsProvider;
	private int gsResultCount;
	private ServiceFilter serviceFilter;
	private ServiceListFactory serviceListFactory;
	private CompositeServiceFilter compositeServiceFilter;
	private EPGServiceList epgServiceList;
	private ServiceLocator[] locator = new ServiceLocator[7];
	private Service service = null;
	private ServiceLocator locator1;
	private GlobalSearchResultList gsResultList;
	private SearchResultGridItem gsGridItem;
	private int resultCount;

	private boolean exceptionCaught = false;
	private boolean everyThingUninitialized = false;
	private boolean gsStart;
	private int startEventQueryTime;
	private int endEventQueryTime;
	private int locatorSize;
	private int specificDays = 0;
	private int eventDuration;
	private String eventName;
	private boolean eventGot;
	private int dayNumber;
	private boolean firstTimeFlag;
	private int event1startTime;
	private boolean eventDayMatched;

	public boolean init(String sequenceId, TestCaseParam param) {

		TestLog.debug(testcaseName + "init start");
		boolean status = false;
		specificDays = SIDataSuite.eventStartDay;

		configureServiceLocator();
		TestLog.debug(testcaseName + " configureServiceLocator is completed");

		gsFilter = GlobalSearchFilter.getGlobalSearchFilter();
		ContentOriginFilter[] originFilters = new ContentOriginFilter[1];
		int[] origins = new int[1];
		originFilters[0] = ContentOriginFilter
				.getContentOriginFilter(SourceType.BROADCAST);
		origins[0] = ContentOriginType.LOCAL;
		originFilters[0].setOrigin(origins);

		gsFilter.setContentOriginFilters(originFilters);
		gsFilter.setResultElementType(SearchFilter.RESULT_ELEMENT_TYPE_GRID_ITEM);
		gsFilter.setResultElementGridItemType(SearchFilter.RESULT_ELEMENT_GRID_ITEM_TYPE_SERVICE);

		// reduce one for day's number
		startEventQueryTime = EPGTime.getUTCCurrentTime()
				+ ((specificDays - 1) * 24 * 60 * 60);
		dayNumber = EPGTime.getDayOfWeek(startEventQueryTime);
		// window hrs. event
		endEventQueryTime = startEventQueryTime + (2 * 60 * 60);
		TestLog.debug(testcaseName + " start time = " + startEventQueryTime);
		TestLog.debug(testcaseName + " end time = " + endEventQueryTime);

		gsFilter.setStartTime(startEventQueryTime);
		gsFilter.setEndTime(endEventQueryTime);

		try {
			gsFilter.setLocators(locator);
		} catch (IllegalArgumentException e1) {
			exceptionCaught = true;
			TestLog.debug(testcaseName + ", init"
					+ ", IllegalArgumentException is occured !!!!!"
					+ e1.getMessage());
			e1.printStackTrace();
		} catch (InvalidLocatorException e1) {
			exceptionCaught = true;
			TestLog.debug(testcaseName + ", init"
					+ ", InvalidLocatorException is occured !!!!!"
					+ e1.getMessageId());
			e1.printStackTrace();
		}

		gsFilter.setSource(SourceType.BROADCAST);
		sortCriteria = new SortCriteria();
		sortCriteria.setOrder(SortCriteria.SORT_ORDER_ASCENDING);
		sortCriteria.setType(SortCriteria.SORT_TYPE_START_TIME);
		gsManager = GlobalSearchManager.getInstance();
		gsProvider = gsManager.getGlobalSearchProvider(gsFilter, sortCriteria,
				this);
		TestLog.debug(testcaseName + "performSearch, startSearch called");
		try {
			gsProvider.startSearch();
			status = true;
		} catch (GlobalSearchException e) {
			exceptionCaught = true;
			TestLog.debug(testcaseName + ", init"
					+ ", GlobalSearchException is occured !!!!!"
					+ e.getMessageId());
			e.printStackTrace();
		}
		stall(10000);
		TestLog.debug(testcaseName + "init ends and status = " + status);
		return status;
	}

	private void configureServiceLocator() {

		TestLog.debug(testcaseName + "configureServiceLocator start");
		serviceFilter = EPGServiceListFilter.getEPGServiceListFilter();
		serviceListFactory = ServiceListFactory.getInstance();
		compositeServiceFilter = CompositeServiceFilter
				.getCompositeServiceFilter();

		try {
			serviceFilter.setServiceFilterStartChannelNumber(1);
			serviceFilter.setServiceFilterEndChannelNumber(1000);
			compositeServiceFilter.add(serviceFilter);
			epgServiceList = serviceListFactory
					.getEPGServiceList(compositeServiceFilter);

			TestLog.debug(testcaseName + ", configureServiceLocator"
					+ ", EpgServiceList size = " + epgServiceList.size());

			for (int i = 0; i < epgServiceList.size(); i++) {

				if (locatorSize < 7) {
					service = (Service) epgServiceList.get(i);

					locator1 = service.getServiceLocator();

					if ((locator1.getType() == Locator.LOCATOR_TYPE_DVB_REF_SERVICE)
							|| (locator1.getType() == Locator.LOCATOR_TYPE_DVB_SERVICE)) {
						locator[i] = locator1;
					}
					locatorSize++;
				} else {
					break;
				}
			}

		} catch (InvalidParameterException e) {
			exceptionCaught = true;
			TestLog.debug(testcaseName + ", init"
					+ ", InvalidParameterException is occured !!!!!"
					+ e.getMessageId());
			e.printStackTrace();
		} catch (ObjectNotCreatedException e) {
			exceptionCaught = true;
			TestLog.debug(testcaseName + ", init"
					+ ", ObjectNotCreatedException is occured !!!!!"
					+ e.getMessage());
			e.printStackTrace();
		}
		TestLog.debug(testcaseName + "configureServiceLocator ends");
	}

	public void execute() {
		TestLog.debug(testcaseName + "execute start");
		cleanUpCode();
		stall(1000);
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
					TestLog.debug(testcaseName
							+ " gsprovider destroy successful ");
				}
				if (gsGridItem != null) {
					gsGridItem = null;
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
				service = null;
				gsManager = null;
				
				everyThingUninitialized = true;
			} catch (GlobalSearchException e) {
				exceptionCaught = true;
				TestLog.info(testcaseName
						+ " GlobalSearchException : while dispose "
						+ e.getMessageId() + " message " + e.getMessage());
				e.printStackTrace();
			}
		}

	}

	public void unInit() {
		TestLog.debug(testcaseName + "uninit start");

		TestLog.debug(testcaseName + " validation start ");
		TestLog.debug(testcaseName + " exceptionCaught = " + exceptionCaught);
		TestLog.debug(testcaseName + " resultCount = " + resultCount);
		TestLog.debug(testcaseName + " everyThingUninitialized = "
				+ everyThingUninitialized);

		TestLog.debug(testcaseName + " eventGot = " + eventGot);
		TestLog.debug(testcaseName + " eventDayMatched = " + eventDayMatched);
		TestLog.debug(testcaseName + " validation end ");

		/*
		 * Result(service count) count should be equal to 7 all the event should
		 * retrieved,every thing uninitialized successfully and No any exception
		 * should occur, Then pass the test case
		 */

		if ((exceptionCaught == false) && (resultCount == 7)
				&& (everyThingUninitialized == true) && (eventGot == true)
				&& (eventDayMatched == true)) {
			setResult(PASS);
		} else {
			setResult(FAIL);
		}
		TestLog.debug(testcaseName + "uninit ends");
	}

	public void onGlobalSearchStart(GlobalSearchProvider globalSearchProvider,
			int status) {

		TestLog.info(testcaseName + "onGlobalSearchStart start status: "
				+ status + " gsStart = " + gsStart);

		if (status == SearchStatus.COMPLETED) {
			TestLog.info(testcaseName + "onGlobalSearchStart: Search COMPLETED");
			try {
				gsResultCount = globalSearchProvider.getResultCount();
				TestLog.info(testcaseName
						+ "onGlobalSearchStart: globalSearchProvider, gsResuntCount: "
						+ gsResultCount);
				if (gsResultCount == 7) {
					gsResultList = globalSearchProvider.getSearchResultList();
					TestLog.debug(testcaseName + " gs result size = "
							+ gsResultList.size());
					Event event = null;
					Service s1 = null;
					if ((gsResultList != null) && (gsResultList.size() > 0)) {

						for (int i = 0; i < gsResultList.size(); i++) {

							gsGridItem = (SearchResultGridItem) gsResultList
									.elementAt(i);
							TestLog.debug(testcaseName + "gsGridItem is got");
							if (gsGridItem != null) {
								int itemType = gsGridItem.getType();
								TestLog.debug(testcaseName + " item type = "
										+ itemType);
								// getting the service
								s1 = gsGridItem.getGridItem();
								TestLog.debug(testcaseName + "service Name  = "
										+ s1.getServiceName());
								// retrieving the event list from service
								ContentIterator contentIterator = gsGridItem
										.getGridItemContents();
								TestLog.debug(testcaseName
										+ " contentIterator is got and size = ");
								// iterating the events
								while (contentIterator.hasNext()) {
									event = (Event) contentIterator.next();
									TestLog.debug(testcaseName
											+ " event name = "
											+ event.getEventName());
									TestLog.debug(testcaseName
											+ " \t event duration  = "
											+ event.getEventDuration());
									eventDuration = event.getEventDuration();
									eventName = event.getEventName();
									if (firstTimeFlag == false) {
										event1startTime = event
												.getEventStartTime();
										int event1Duration = eventDuration;
										int requiredDay = EPGTime
												.getDayOfWeek(event1startTime
														+ event1Duration);
										if (dayNumber == requiredDay) {
											eventDayMatched = true;
										}
									}
									if ((eventDuration > 0)
											|| (eventName != null)) {
										eventGot = true;
									} else {
										eventGot = false;
										break;
									}
								}
								resultCount++;

							}
						}
						TestLog.debug("result count = " + resultCount);
					} else {
						TestLog.info(testcaseName
								+ "onGlobalSearchStart: globalSearchProvider, ZERO result count = "
								+ gsResultCount);
					}
				}
			} catch (GlobalSearchException e) {
				exceptionCaught = true;
				TestLog.info(testcaseName
						+ "onGlobalSearchStart: GlobalSearchException : while getResultCount "
						+ e.getMessageId() + " message " + e.getMessage());
				e.printStackTrace();
			} catch (IllegalArgumentException e) {
				exceptionCaught = true;
				TestLog.info(testcaseName
						+ "onGlobalSearchStart: IllegalArgumentException : while retrievePage "
						+ e.getMessage());
			} catch (InvalidServiceException e) {
				exceptionCaught = true;
				TestLog.info(testcaseName
						+ "onGlobalSearchStart: InvalidServiceException : while retrievePage "
						+ e.getMessage());
				e.printStackTrace();
			}
			if (gsProvider != null) {
				try {
					gsProvider.stopSearch();
					TestLog.debug(testcaseName
							+ " gsprovider stop search completed");
				} catch (GlobalSearchException e) {
					exceptionCaught = true;
					TestLog.info(testcaseName
							+ "onGlobalSearchStart: GlobalSearchException : while dispose "
							+ e.getMessageId());
					e.printStackTrace();
				}
			}
		}

		TestLog.info(testcaseName + "onGlobalSearchStart end");
	}

	public void onGlobalSearchClose(GlobalSearchProvider globalSearchProvider,
			int status) {
		TestLog.debug(testcaseName + " onGlobalSearchClose : callback");
	}

	public void onGlobalSearchRetrieval(
			GlobalSearchProvider globalSearchProvider, int status) {

		TestLog.debug(testcaseName + " onGlobalSearchRetrieval : callback");
	}

	public void onGlobalSearchStop(GlobalSearchProvider globalSearchProvider,
			int status) {
		TestLog.debug(testcaseName + " onGlobalSearchStop : callback");
		if (gsProvider != null) {
			try {
				gsProvider.stopSearch();
				TestLog.debug(testcaseName
						+ " gsprovider stop search completed");
				gsProvider.dispose();
				TestLog.debug(testcaseName
						+ " gsprovider dispose search completed");
				gsProvider = null;
			} catch (GlobalSearchException e) {
				exceptionCaught = true;
				TestLog.info(testcaseName
						+ "onGlobalSearchStop: GlobalSearchException : while dispose "
						+ e.getMessageId());
				e.printStackTrace();
			}
		}
	}

	public void onGlobalSearchError(GlobalSearchProvider globalSearchProvider,
			int status) {
		TestLog.debug(testcaseName + " onGlobalSearchError : callback");
	}

	public void onGlobalSearchExpand(GlobalSearchProvider globalSearchProvider,
			int status) {
		TestLog.debug(testcaseName + " onGlobalSearchExpand : callback");

	}

}

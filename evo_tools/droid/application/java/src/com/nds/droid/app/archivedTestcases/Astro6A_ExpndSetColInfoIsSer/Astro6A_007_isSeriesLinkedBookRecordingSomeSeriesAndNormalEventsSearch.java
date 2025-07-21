/********************************************************************************************************
 *  Copyright (c) 2009  :  Cisco Video Technologies Pvt. Ltd.
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in NDS Ltd. without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 *********************************************************************************************************
 *
 *  Project Name            :  EPG Engine DROID
 *  Task/Module Name   		:  Astro6A_ExpndSetColInfoIsSer
 *  File Name               :  Astro6A_007_isSeriesLinkedBookRecordingSomeSeriesAndNormalEventsSearch.java
 *  Author                  :  Asif Kamal
 *
 *********************************************************************************************************/

package com.nds.droid.app.testcases.Astro6A_ExpndSetColInfoIsSer;

import com.nds.core.ObjectNotCreatedException;
import com.nds.droid.app.helper.ParameterExtractor;
import com.nds.droid.app.helper.RecordHelper;
import com.nds.droid.app.helper.ServiceListHelper;
import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;
import com.nds.epg.appbase.ISO639Lang;
import com.nds.epg.appbase.InvalidParameterException;
import com.nds.epg.globalsearch.ContentFilterConstants;
import com.nds.epg.globalsearch.DVRFilter;
import com.nds.epg.globalsearch.GlobalSearchException;
import com.nds.epg.globalsearch.GlobalSearchFilter;
import com.nds.epg.globalsearch.GlobalSearchListener;
import com.nds.epg.globalsearch.GlobalSearchManager;
import com.nds.epg.globalsearch.GlobalSearchProvider;
import com.nds.epg.globalsearch.GlobalSearchResultList;
import com.nds.epg.globalsearch.RetrievalConfig;
import com.nds.epg.globalsearch.RetrievalDirection;
import com.nds.epg.globalsearch.SearchResultItem;
import com.nds.epg.globalsearch.SearchStatus;
import com.nds.epg.globalsearch.SortCriteria;
import com.nds.epg.globalsearch.SourceType;
import com.nds.epg.servicequery.EPGServiceList;
import com.nds.epg.si.event.DVBEvent;
import com.nds.epg.si.event.DVBEventList;
import com.nds.epg.si.event.InvalidEventFilterException;
import com.nds.epg.si.service.DVBService;
import com.nds.epg.si.service.InvalidServiceException;
import com.nds.epg.xtvsi.BookingException;
import com.nds.epg.xtvsi.BookingType;
import com.nds.epg.xtvsi.XTVEvent;
import com.nds.epg.xtvsi.XTVManager;
import com.nds.epg.xtvsi.rcm.ConflictException;

/*
 * First scenario:
 *book recording for only some events of the same series , then retrieve the result and check results are series linked or not.
 *
 * Second scenario:
 * book recording of normal event, then retrieve the result and check  result is series linked or not.
 */

public class Astro6A_007_isSeriesLinkedBookRecordingSomeSeriesAndNormalEventsSearch extends TestCase 
	implements GlobalSearchListener {

	private String testCaseName = "Astro6A_007_isSeriesLinkedBookRecordingSomeSeriesAndNormalEventsSearch";
	private TestCaseParam tcp = null;
	private Astro6A_ExpndSetColInfoIsSerSuite astro6aSuite = null;
	private RecordHelper recordHelper = null;
	private ServiceListHelper serviceListHelper = null;
	private EPGServiceList dvbEpgServiceList = null;
	private DVBService dvbServiceForRecordBooking = null;
	private DVBEventList dvbEventList = null;
	private XTVEvent xtvEvent = null;

	private GlobalSearchFilter gsFilter = null;
	private DVRFilter dvrFilter[] = null;
	private SortCriteria sortCriteria = null;
	private GlobalSearchProvider gsProvider = null;
	private GlobalSearchManager gsManager = null;
	private RetrievalConfig retrievalConfig = null;
	private GlobalSearchResultList gsResult = null;
	private SearchResultItem gsResultOne = null;
	
	private boolean result = false;
	private int seriesNormalServiceMask = 0;
	private int totalResultCount = 0;
	private static int resultCount;
	boolean event1OfSeriesStatus = false;
	boolean event2OfSeriesStatus = false;
	boolean event3OfSeriesStatus = false;
	boolean eventOfNormalServiceStatus = false;
	
	public boolean init(String sequenceId, TestCaseParam param) {
		TestLog.debug(testCaseName + "  init() : Start ");
		tcp = param;
		boolean status = true;
		int index = 0;
		try {
			astro6aSuite = new Astro6A_ExpndSetColInfoIsSerSuite();
			recordHelper = new RecordHelper();
			serviceListHelper = new ServiceListHelper();
			seriesNormalServiceMask = ParameterExtractor
								.getIntParamValue(tcp, "seriesNormalServiceMask");
			TestLog
			.info("value of recordCanclMask : "+ seriesNormalServiceMask);
			dvbEpgServiceList = serviceListHelper
								.getServiceListWithAllServices();
			if ((dvbEpgServiceList != null)
					&& (dvbEpgServiceList.size() > Astro6A_ExpndSetColInfoIsSerSuite.ZERO_VALUE)) {
				TestLog
				.debug("dvbEpgServiceList size is : "+dvbEpgServiceList.size());
				index = dvbEpgServiceList
						.findService(ParameterExtractor.getIntParamValue(tcp, "serviceForSeriesAndNormal"));
				TestLog
				.info("index value is : "+index);
				dvbServiceForRecordBooking = (DVBService) dvbEpgServiceList
											.get(index);
				TestLog
				.info("dvbServiceForRemindBooking channel no  : "+dvbServiceForRecordBooking.getServiceChannelNumber());
				dvbEventList = astro6aSuite
							.getEventList(dvbServiceForRecordBooking);
				if ((dvbEventList != null) 
						&& (dvbEventList.size() > Astro6A_ExpndSetColInfoIsSerSuite.ZERO_VALUE)) {
					TestLog
					.debug("Event list size is  : "+ dvbEventList.size());
					recordHelper
						.deleteAllRecords();
					/*booking for record*/
					switch (seriesNormalServiceMask) {
					case Astro6A_ExpndSetColInfoIsSerSuite.SERIES_MASK:
						DVBEvent event1OfSeries = (DVBEvent) dvbEventList.elementAt(Astro6A_ExpndSetColInfoIsSerSuite.ONE_INDEX_MASK);
						TestLog.info("event1OfSeries name is : "+event1OfSeries.getEventName());
						if(event1OfSeries.isSeriesEvent()) {
							recordHelper
								.addXTVBooking(event1OfSeries, BookingType.SCHEDULER_RECORD);
							TestLog
							.info("dvbEvent is booked for SCHEDULER_RECORD111111111111");
							if(XTVManager.getInstance().isEventBooked(event1OfSeries.getEventLocator())
									== BookingType.SCHEDULER_RECORD) {
								event1OfSeriesStatus = true;
							}
						} else {
							status = false;
							TestLog.info("eventForRecordBooking is not a series event");
						}
						if(event1OfSeriesStatus) {
							DVBEvent event2OfSeries = (DVBEvent) dvbEventList.elementAt(Astro6A_ExpndSetColInfoIsSerSuite.THREE_INDEX_MASK);
							TestLog.info("event2OfSeries name is : "+event2OfSeries.getEventName());
							if(event2OfSeries.isSeriesEvent()) {
								recordHelper
									.addXTVBooking(event2OfSeries, BookingType.SCHEDULER_RECORD);
								TestLog
								.info("dvbEvent is booked for SCHEDULER_RECORD2222222222222");
								if(XTVManager.getInstance().isEventBooked(event2OfSeries.getEventLocator())
										== BookingType.SCHEDULER_RECORD) {
									event2OfSeriesStatus = true;
								}
							} else {
								status = false;
								TestLog.info("eventForRecordBooking is not a series event");
							}
						}
						if(event2OfSeriesStatus) {
							DVBEvent event3OfSeries = (DVBEvent) dvbEventList.elementAt(Astro6A_ExpndSetColInfoIsSerSuite.FIVE_INDEX_MASK);
							TestLog.info("event3OfSeries name is : "+event3OfSeries.getEventName());
							if(event3OfSeries.isSeriesEvent()) {
								recordHelper
								.addXTVBooking(event3OfSeries, BookingType.SCHEDULER_RECORD);
								TestLog
								.info("dvbEvent is booked for SCHEDULER_RECORD33333333333333333333");
								if(XTVManager.getInstance().isEventBooked(event3OfSeries.getEventLocator())
										== BookingType.SCHEDULER_RECORD) {
									event3OfSeriesStatus = true;
								}
							} else {
								status = false;
								TestLog.info("eventForRecordBooking is not a series event");
							}
						}
						break;
					case Astro6A_ExpndSetColInfoIsSerSuite.EXPLICIT_MASK:
						/*booking of normal event*/
						DVBEvent eventOfNormalService = (DVBEvent) dvbEventList
														.elementAt(Astro6A_ExpndSetColInfoIsSerSuite.ONE_INDEX_MASK);
						TestLog.info("eventOfNormalService name is : "+eventOfNormalService.getEventName());
						if(!eventOfNormalService.isSeriesEvent()) {
							recordHelper
								.addXTVBooking(eventOfNormalService, BookingType.SCHEDULER_RECORD);
							TestLog
							.info("dvbEvent is booked for SCHEDULER_RECORD Normmmmmmallllllllllllllllllllllllll");
							if(XTVManager.getInstance().isEventBooked(eventOfNormalService.getEventLocator())
									== BookingType.SCHEDULER_RECORD) {
								eventOfNormalServiceStatus = true;
							}
						} else {
							status = false;
							TestLog.info("eventOfNormalService is a series event");
						}
						break;
					}
				} else {
					status = false;
					TestLog
					.info("dvbEventList is null or size less than one");
				}
			}
		} catch (InvalidParameterException e) {
			status = false;
			TestLog
           	.debug("InvalidParameterException in init");
		} catch (ObjectNotCreatedException e) {
			status = false;
			TestLog
           	.debug("ObjectNotCreatedException in init");
		} catch (InvalidEventFilterException e) {
			status = false;
			TestLog
           	.debug("InvalidEventFilterException in init");
		} catch (InvalidServiceException e) {
			status = false;
			TestLog
           	.debug("InvalidServiceException in init");
		} catch (BookingException e) {
			status = false;
		} catch (ConflictException e) {
			status = false;
			TestLog
           	.debug("ConflictException in init");
		} catch (NullPointerException e) {
			status = false;
			TestLog.info("NullPointerException ::::  " + e.getMessage());
		}
		TestLog.debug(testCaseName + "  init() : ends ");
		return status;
	}
	
	public void execute() {
		TestLog.debug(testCaseName + "  execute() : Start ");
		if ((event1OfSeriesStatus && event2OfSeriesStatus && event3OfSeriesStatus)
				|| eventOfNormalServiceStatus) {
			try {
				dvrFilter = new DVRFilter[1];
				dvrFilter[0] = DVRFilter.getDVRFilter();
				
				dvrFilter[0]
				          .setBookingType(ContentFilterConstants.CONTENT_BOOKING_TYPE_FILTER_EXPLICIT);
				dvrFilter[0]
				          .setEventStatus(ContentFilterConstants.EVENT_STATUS_BOOKED_FOR_RECORDING_MASK);
				
				gsFilter = GlobalSearchFilter.getGlobalSearchFilter();
				gsFilter
					.setMaxResults(GlobalSearchFilter.DEFAULT_MAX_GLOBAL_SEARCH_RESULTS);
				TestLog.info("max set result is ::::  " + gsFilter.getMaxResults());
				gsFilter.setDVRFilters(dvrFilter);
				gsFilter.setSource(SourceType.RECORDED);
				gsFilter.setSearchLanguage(ISO639Lang.English);
			
				sortCriteria = new SortCriteria();
				sortCriteria.setOrder(SortCriteria.SORT_ORDER_ASCENDING);
				sortCriteria.setType(SortCriteria.SORT_TYPE_START_TIME);
			
				gsManager = GlobalSearchManager.getInstance();
				gsProvider = gsManager.getGlobalSearchProvider(gsFilter,
						sortCriteria, this);
			
				if (gsProvider != null) {
					gsProvider.startSearch();
					TestLog
					.info("going to start the serach");
					stall(Astro6A_ExpndSetColInfoIsSerSuite.SEARCH_STALL_TIME);
				} else {
					TestLog
					.info("gsProvider is null so starting fails.");
				}
			} catch (GlobalSearchException e) {
				TestLog.info("Exception raised in startSearch");
			} catch (NullPointerException e) {
				TestLog.info("NullPointerException ::::  " + e.getMessage());
			}
		
		} else {
			TestLog
			.info("in excute(): eventBookStatus is false ");
		}
		TestLog.debug(testCaseName + "  execute() : Start ");
	}

	public void unInit() {
		TestLog.debug(testCaseName + "  unInit() : Start ");
		if (result) {
			setResult(PASS);
		} else {
			setResult(FAIL);
		}
		try {
			recordHelper.deleteAllRecords();
		} catch (BookingException e) {
			TestLog
			.debug("BookingException in uninit() ");
		} catch (InvalidParameterException e) {
			TestLog
			.debug("InvalidParameterException in uninit() ");
		} 
		if(dvbEpgServiceList != null) {
			dvbEpgServiceList.destroy();
			dvbEpgServiceList = null;
		}
		tcp = null;
		astro6aSuite = null;
		serviceListHelper = null;
		dvbServiceForRecordBooking = null;
		xtvEvent = null;
		dvbEventList = null;
		recordHelper = null;
		gsFilter = null;
		dvrFilter = null;
		sortCriteria = null;
		gsProvider = null;
		gsManager = null;
		retrievalConfig = null;
		gsResult = null;
		gsResultOne = null;
		resultCount = 0;
		System.gc();
		TestLog.info(testCaseName + "  unInit() : ends");
	}

	public void onGlobalSearchClose(GlobalSearchProvider globalSearchProvider,
			int status) {
		TestLog.info("onGlobalSearchClose : callback entering"+status);
		stall(Astro6A_ExpndSetColInfoIsSerSuite.ZERO_WAIT_TIME);
		TestLog.info("onGlobalSearchClose : callback entering"+status);
	}

	public void onGlobalSearchError(GlobalSearchProvider globalSearchProvider,
			int status) {
		TestLog.info("onGlobalSearchError : callback entering"+ status);
		if( status == SearchStatus.FAILED){
			TestLog.info("onGlobalSearchError : callback searching failed");
		} else if( status == SearchStatus.RETRIEVAL_FAILED){
			TestLog.info("onGlobalSearchError : callback retrieval failed");
		} else if( status == SearchStatus.EXPAND_RESULT_FAILED){
			TestLog.info("onGlobalSearchError : callback expand result failed");
		} else if( status == SearchStatus.DISPOSE_FAILED){
			TestLog.info("onGlobalSearchError : callback dispose failed");
		} 
		stall( Astro6A_ExpndSetColInfoIsSerSuite.ZERO_WAIT_TIME );
		TestLog.info("onGlobalSearchError : callback Leaving"+ status);
	}

	public void onGlobalSearchExpand(GlobalSearchProvider globalSearchProvider,
			int status) {
		TestLog.info("onGlobalSearchExpand : callback entering"+status);
		stall(Astro6A_ExpndSetColInfoIsSerSuite.ZERO_WAIT_TIME);
		TestLog.info("onGlobalSearchExpand : callback entering"+status);
	}

	public void onGlobalSearchRetrieval(
			GlobalSearchProvider globalSearchProvider, int status) {
		TestLog.info("onGlobalSearchRetrieval : callback Entering " + status);
		try {
			gsResult = globalSearchProvider.getSearchResultList();
			if (gsResult != null) {
				TestLog.info("onGlobalSearchRetrieval : series list is : "
						+ gsResult.size());
				
				 /* printing information of the series events */
				for (int i = 0; i < gsResult.size(); i++) {
					gsResultOne = (SearchResultItem) gsResult.elementAt(i);
					
					TestLog.info("onGlobalSearchRetrieval : gsResultOne collapsed type is : "
							+ gsResultOne.isCollapsed());
					xtvEvent = (XTVEvent) gsResultOne.getContent();
					TestLog.info("onGlobalSearchRetrieval : "
							+ xtvEvent.getName());
					TestLog.info("onGlobalSearchRetrieval : "
							+ xtvEvent.getSource());
					TestLog.info("onGlobalSearchRetrieval : "
							+ xtvEvent.getOrigin());
					TestLog.info("onGlobalSearchRetrieval : event isSeriesLinked type "
							+ xtvEvent.isSeriesLinked());
					
					/*checking xtvEvent series linked or not*/
					if(!xtvEvent.isSeriesLinked()) {
						resultCount++;
					} else {
						TestLog.info("xtvEvent is series linked");
						globalSearchProvider.dispose();
						stall(Astro6A_ExpndSetColInfoIsSerSuite.SEARCH_STALL_TIME);
						break;
					}
				}
			} else {
				TestLog
				.info("onGlobalSearchRetrieval : gsResult is null ");
				globalSearchProvider.dispose();
				stall(Astro6A_ExpndSetColInfoIsSerSuite.SEARCH_STALL_TIME);
			}
			
			/*Updating result value based on resultCount*/
			if(resultCount == totalResultCount) {
				result = true;
				globalSearchProvider.dispose();
				stall(Astro6A_ExpndSetColInfoIsSerSuite.SEARCH_STALL_TIME);
			} else {
				TestLog
				.info("onGlobalSearchRetrieval : resultCount is not equal to totalResultCount");
				globalSearchProvider.dispose();
				stall(Astro6A_ExpndSetColInfoIsSerSuite.SEARCH_STALL_TIME);
			}
		} catch (GlobalSearchException e) {
			TestLog.info("onGlobalSearchRetrieval : GlobalSearchException");
			stall(Astro6A_ExpndSetColInfoIsSerSuite.ZERO_WAIT_TIME);
		} catch (NullPointerException e) {
			TestLog.info("NullPointerException ::::  " + e.getMessage());
			stall(Astro6A_ExpndSetColInfoIsSerSuite.ZERO_WAIT_TIME);
		}
		TestLog.info("onGlobalSearchRetrieval : callback leaving " + status);
	}

	public void onGlobalSearchStart(GlobalSearchProvider globalSearchProvider,
			int status) {
		TestLog.info("onGlobalSearchStart : callback Entering " + status);
		switch (status) {
		case SearchStatus.IN_PROGRESS:
			TestLog.info("SEARCH IN_PROGRESS");
			break;
		case SearchStatus.INITIATED:
			TestLog.info("SEARCH INITIATED");
			break;
		case SearchStatus.COMPLETED:
			TestLog.info("SEARCH COMPLETED");
			try {
				if (globalSearchProvider != null) {
					totalResultCount = globalSearchProvider
							.getResultCount();
					TestLog.info("onGlobalSearchStart : Total result count:  "
							+ totalResultCount);

					if (totalResultCount > Astro6A_ExpndSetColInfoIsSerSuite.ZERO_VALUE) {
						/* Retrieve first page. */
						retrievalConfig = new RetrievalConfig();
						retrievalConfig
							.setDirection(RetrievalDirection.FIRST_PAGE);
						retrievalConfig
							.setSize(Astro6A_ExpndSetColInfoIsSerSuite.PAGE_SIZE);

						globalSearchProvider.retrievePage(retrievalConfig);
						TestLog
						.info("onGlobalSearchStart : going to retrieve page ");
						stall(Astro6A_ExpndSetColInfoIsSerSuite.SEARCH_STALL_TIME);
					} else {
						TestLog.info("onGlobalSearchStart : No result found ");
						stall(Astro6A_ExpndSetColInfoIsSerSuite.ZERO_WAIT_TIME);
					}
				}
			} catch (IllegalArgumentException e) {
				TestLog.info("onGlobalSearchStart : IllegalArgumentException ");
				stall(Astro6A_ExpndSetColInfoIsSerSuite.ZERO_WAIT_TIME);
			} catch (GlobalSearchException e) {
				TestLog.info("onGlobalSearchStart : GlobalSearchException ");
				stall(Astro6A_ExpndSetColInfoIsSerSuite.ZERO_WAIT_TIME);
			} catch (NullPointerException e) {
				TestLog.info("NullPointerException ::::  " + e.getMessage());
				stall(Astro6A_ExpndSetColInfoIsSerSuite.ZERO_WAIT_TIME);
			}
			break;
		}
		TestLog.info("onGlobalSearchStart : callback Leaving " + status);
	}

	public void onGlobalSearchStop(GlobalSearchProvider globalSearchProvider,
			int status) {
		TestLog.info("onGlobalSearchStop : callback entering"+status);
		stall(Astro6A_ExpndSetColInfoIsSerSuite.ZERO_WAIT_TIME);
		TestLog.info("onGlobalSearchStop : callback entering"+status);
	}
}
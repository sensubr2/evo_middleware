/**************************************************************************************************
 *  Copyright (c) 2009  :  Cisco Video Technologies Pvt. Ltd.
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in NDS Ltd. without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 **************************************************************************************************
 *
 *  Project Name            :  EPG Engine DROID
 *  Task/Module Name   		:  Astro6A_ExpndSetColInfoIsSer
 *  File Name               :  Astro6A_006_isSeriesLinkedBookSeriesRecordingAndCancelLastSearch.java
 *  Author                  :  Asif Kamal
 *
 ***************************************************************************************************/

package com.nds.droid.app.testcases.Astro6A_ExpndSetColInfoIsSer;

import com.nds.core.ObjectNotCreatedException;
import com.nds.droid.app.helper.ParameterExtractor;
import com.nds.droid.app.helper.RecordHelper;
import com.nds.droid.app.helper.ServiceListHelper;
import com.nds.droid.app.helper.TimerListener;
import com.nds.droid.app.helper.TimerManager;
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
import com.nds.epg.si.event.EventLocator;
import com.nds.epg.si.event.InvalidEventFilterException;
import com.nds.epg.si.service.DVBService;
import com.nds.epg.si.service.InvalidServiceException;
import com.nds.epg.xtvsi.BookingException;
import com.nds.epg.xtvsi.BookingType;
import com.nds.epg.xtvsi.CancelOption;
import com.nds.epg.xtvsi.XTVEvent;
import com.nds.epg.xtvsi.XTVEventList;
import com.nds.epg.xtvsi.XTVEventListener;
import com.nds.epg.xtvsi.XTVEventNotificationType;
import com.nds.epg.xtvsi.XTVFilterType;
import com.nds.epg.xtvsi.XTVManager;
import com.nds.epg.xtvsi.rcm.ConflictException;

/*
 *First scenario:
 *book for series recording, then retrieve the result and check results are series linked or not.
 *
 *Second scenario:
 *book for series recording,  cancel the last event of the same series, then retrieve the result and check rest results are series linked or not.
 */

public class Astro6A_006_isSeriesLinkedBookSeriesRecordingAndCancelLastSearch extends TestCase
	implements XTVEventListener, GlobalSearchListener, TimerListener {
	
	private String testCaseName = "Astro6A_006_isSeriesLinkedBookSeriesRecordingAndCancelLastSearch";
	private TestCaseParam tcp = null;
	private Astro6A_ExpndSetColInfoIsSerSuite astro6aSuite = null;
	private RecordHelper recordHelper = null;
	private ServiceListHelper serviceListHelper = null;
	private EPGServiceList dvbEpgServiceList = null;
	private DVBService dvbServiceForSeries = null;
	private DVBEventList dvbEventList = null;
	private DVBEvent eventForSeriesBooking = null;
	private XTVEvent xtvEvent = null;

	private GlobalSearchFilter gsFilter = null;
	private DVRFilter dvrFilter[] = null;
	private SortCriteria sortCriteria = null;
	private GlobalSearchProvider gsProvider = null;
	private GlobalSearchManager gsManager = null;
	private RetrievalConfig retrievalConfig = null;
	private GlobalSearchResultList gsResult = null;
	private SearchResultItem gsResultOne = null;

	private boolean eventBookStatus = false;
	private boolean isCanceled = false;
	private boolean canceledFlag = false;
	private boolean result = false;
	private int recordCancelMask = 0;
	private int totalResultCount = 0;
	private static int resultCount;
	private boolean nextPage = true;
	private boolean isSeriesLinked = true;
	private int ONLY_RECORD_MASK = 1;
	private int RECORD_CANCELED_MASK = 2;
	private TimerManager timerManager = null;
	private static final int FIVE_SEC_WAIT = 5 * 1000; 
	
	public boolean init(String sequenceId, TestCaseParam param) {
		TestLog.info(testCaseName + "  init() : Start ");
		tcp = param;
		boolean status = true;
		int index = 0;
		try {
			astro6aSuite = new Astro6A_ExpndSetColInfoIsSerSuite();
			recordHelper = new RecordHelper();
			serviceListHelper = new ServiceListHelper();
			recordCancelMask = ParameterExtractor.getIntParamValue(tcp, "recordCancelMask");
			TestLog
			.info("value of recordCanclMask : "+ recordCancelMask);
			dvbEpgServiceList = serviceListHelper
								.getServiceListWithAllServices();
			if ((dvbEpgServiceList != null)
					&& (dvbEpgServiceList.size() > Astro6A_ExpndSetColInfoIsSerSuite.ZERO_VALUE)) {
				TestLog
				.debug("dvbEpgServiceList size is : "+dvbEpgServiceList.size());
				index = dvbEpgServiceList
						.findService(ParameterExtractor.getIntParamValue(tcp, "serviceForSeries"));
				TestLog
				.info("index value is : "+index);
				dvbServiceForSeries = (DVBService) dvbEpgServiceList
											.get(index);
				TestLog
				.info("dvbServiceForRecordBooking channel no  : "+dvbServiceForSeries.getServiceChannelNumber());
				dvbEventList = astro6aSuite
							.getEventList(dvbServiceForSeries);
				if ((dvbEventList != null) 
						&& (dvbEventList.size() > Astro6A_ExpndSetColInfoIsSerSuite.ZERO_VALUE)) {
					TestLog
					.debug("Event list size is  : "+ dvbEventList.size());
					eventForSeriesBooking = (DVBEvent) recordHelper
											.getCurrentEvent(dvbEventList);
					if(eventForSeriesBooking != null) {
						TestLog
						.info("eventForRemindBooking name is : "+eventForSeriesBooking.getEventName());
						if(eventForSeriesBooking.isSeriesEvent()) {
							XTVManager.getInstance()
								.registerXTVListener(XTVManager.XTV_NOTIFY_ALL_MASK, this);
							recordHelper
								.deleteAllRecords();
							recordHelper
								.addXTVBooking(eventForSeriesBooking, BookingType.SERIES_RECORD);
							TestLog
							.info("dvbEvent is booked for SERIES_RECORD");
							stall(Astro6A_ExpndSetColInfoIsSerSuite.SEARCH_STALL_TIME);
						} else {
							/*Fail the testcase*/
							status = false;
							TestLog
							.info("eventForRecordBooking is not a series event");
						}
					} else {
						/*Fail the testcase*/
						status = false;
						TestLog
						.info("eventForRecordBooking is null");
					}
				} else {
					/*Fail the testcase*/
					status = false;
					TestLog
					.info("dvbEventList is null or size less than one");
				}
			}
		} catch (InvalidParameterException e) {
			status = false;
			TestLog.debug("InvalidParameterException in init");
		} catch (ObjectNotCreatedException e) {
			status = false;
			TestLog.debug("ObjectNotCreatedException in init");
		} catch (InvalidEventFilterException e) {
			status = false;
			TestLog.debug("InvalidEventFilterException in init");
		} catch (InvalidServiceException e) {
			status = false;
			TestLog.debug("InvalidServiceException in init");
		} catch (BookingException e) {
			status = false;
		} catch (ConflictException e) {
			status = false;
			TestLog.debug("ConflictException in init");
		} catch (NullPointerException e) {
			status = false;
			TestLog.info("NullPointerException ::::  " + e.getMessage());
		}
		TestLog.info(testCaseName + "  init() : ends ");
		return status;
	}
	
	public void execute() {
		TestLog.info(testCaseName + "  execute() : starts");
		if (eventBookStatus
				|| isCanceled) {
			try {
				dvrFilter = new DVRFilter[1];
				dvrFilter[0] = DVRFilter.getDVRFilter();
				dvrFilter[0]
				          .setBookingType(ContentFilterConstants.CONTENT_BOOKING_TYPE_FILTER_SERIES);
				dvrFilter[0]
				          .setEventStatus(ContentFilterConstants.EVENT_STATUS_BOOKED_FOR_RECORDING_MASK);
				gsFilter = GlobalSearchFilter.getGlobalSearchFilter();
				gsFilter
					.setMaxResults(GlobalSearchFilter.DEFAULT_MAX_GLOBAL_SEARCH_RESULTS);
				TestLog
				.info("max set result is ::::  " + gsFilter.getMaxResults());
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
		TestLog.info(testCaseName + "  execute() : ends");
	}

	public void unInit() {
		TestLog.info(testCaseName + "  unInit() : starts");
		if (result) {
			setResult(PASS);
		} else {
			setResult(FAIL);
		}
		try {
			XTVManager.getInstance()
				.deRegisterXTVListener(XTVManager.XTV_NOTIFY_ALL_MASK, this);
			if(timerManager != null) {
				timerManager
					.deRegisterTimerListener(this);
				timerManager = null;
			}
			recordHelper.deleteAllRecords();
		} catch (InvalidParameterException e) {
			TestLog
			.debug("InvalidParameterException in uninit() ");
		} catch (BookingException e) {
			TestLog
			.debug("BookingException in uninit() ");
		} 
		if(dvbEpgServiceList != null) {
			dvbEpgServiceList.destroy();
			dvbEpgServiceList = null;
		}
		tcp = null;
		astro6aSuite = null;
		serviceListHelper = null;
		dvbServiceForSeries = null;
		eventForSeriesBooking = null;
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
			 /* printing information of the series events */
			if (gsResult != null) {
				TestLog.info("onGlobalSearchRetrieval : series list is : "
						+ gsResult.size());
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
					if(xtvEvent.isSeriesLinked()) {
						resultCount++;
					} else {
						TestLog.info("xtvEvent is not series linked");
						globalSearchProvider.dispose();
						stall(Astro6A_ExpndSetColInfoIsSerSuite.SEARCH_STALL_TIME);
						isSeriesLinked = false;
						break;
					}
				}
			} else {
				TestLog
				.info("onGlobalSearchRetrieval : gsResult is null ");
				globalSearchProvider.dispose();
				stall(Astro6A_ExpndSetColInfoIsSerSuite.SEARCH_STALL_TIME);
			}
			
			/* Updating result value based on resultCount*/
			if(gsResult != null
					&& resultCount == totalResultCount) {
				nextPage = false;
				result = true;
				globalSearchProvider.dispose();
				stall(Astro6A_ExpndSetColInfoIsSerSuite.SEARCH_STALL_TIME);
			}
			
			/* Retrieving next page */
			if(gsResult != null
					&& nextPage && isSeriesLinked) {
				retrievalConfig = new RetrievalConfig();
				retrievalConfig
					.setDirection(RetrievalDirection.NEXT_PAGE);
				retrievalConfig
					.setSize(Astro6A_ExpndSetColInfoIsSerSuite.PAGE_SIZE);
				
				globalSearchProvider.retrievePage(retrievalConfig);
				TestLog.info("onGlobalSearchStart : going to retrieve next page ");
				stall( Astro6A_ExpndSetColInfoIsSerSuite.SEARCH_STALL_TIME );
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

	public void xtvEventNotification(EventLocator eventLocator, int type,
			int eventPropertyType) {
		TestLog.info("inside xtvEventNotification()");
		if (type == XTVEventNotificationType.BOOKED) {
			if(recordCancelMask == ONLY_RECORD_MASK) {
				if(!eventBookStatus) {
					eventBookStatus = true;
					TestLog
					.info("event series has been booked successfully for recording ");
				}
			} else if(recordCancelMask == RECORD_CANCELED_MASK) {
				if(!eventBookStatus) {
					eventBookStatus = true;
					timerManager = new TimerManager();
					try {
						timerManager
							.registerTimerListener(this);
						/*giving five sec extra to get the wait time complete notification*/
						stall(Astro6A_ExpndSetColInfoIsSerSuite.SEARCH_STALL_TIME + (FIVE_SEC_WAIT));
						timerManager
							.setWaitTime(Astro6A_ExpndSetColInfoIsSerSuite.SEARCH_STALL_TIME);
					} catch (InvalidParameterException e1) {
						TestLog.info("InvalidParameterException in xtvEventNotification()");
						stall(Astro6A_ExpndSetColInfoIsSerSuite.ZERO_WAIT_TIME);
					} catch (NullPointerException e) {
						TestLog.info("NullPointerException ::::  " + e.getMessage());
						stall(Astro6A_ExpndSetColInfoIsSerSuite.ZERO_WAIT_TIME);
					}
				}
			}
		} else if(type == XTVEventNotificationType.CANCELED) {
			if(canceledFlag) {
				TestLog.info("xtvEvent canceled");
				isCanceled = true;
				stall(Astro6A_ExpndSetColInfoIsSerSuite.ZERO_WAIT_TIME);
			}
		}
		TestLog.info("leaving xtvEventNotification()");
	}

	public void waitTimeComplete() {
		TestLog.info("inside waitTimeComplete()");
		XTVEventList xtvEventList;
		XTVEvent xtvEvent;
		try {
			xtvEventList = astro6aSuite
						.getXTVEventListForType(XTVFilterType.RECORD);
			if((xtvEventList != null)
					&& (xtvEventList.size() > Astro6A_ExpndSetColInfoIsSerSuite.ZERO_VALUE)) {
				TestLog
				.info("xtvEventList size is : "+xtvEventList.size());
				xtvEvent = (XTVEvent) xtvEventList.elementAt(Astro6A_ExpndSetColInfoIsSerSuite.ZERO_INDEX_MASK);
				if(xtvEvent != null) {
					/* canceling the last event of the series*/
					XTVManager.getInstance()
					.cancelXTVEvent(xtvEvent.getEventLocator(), CancelOption.DELETE);
					canceledFlag = true;
					stall(Astro6A_ExpndSetColInfoIsSerSuite.SEARCH_STALL_TIME);
				} else {
					TestLog.info("xtvEvent is null in waitTimeComplete()");
					stall(Astro6A_ExpndSetColInfoIsSerSuite.ZERO_WAIT_TIME);
				}
			} else {
				TestLog.info("xtvEventList is null or less than one");
				stall(Astro6A_ExpndSetColInfoIsSerSuite.ZERO_WAIT_TIME);
			}
		} catch (InvalidParameterException e) {
			TestLog.info("InvalidParameterException in waitTimeComplete()");
			stall(Astro6A_ExpndSetColInfoIsSerSuite.ZERO_WAIT_TIME);
		} catch (BookingException e) {
			TestLog.info("BookingException in waitTimeComplete()");
			stall(Astro6A_ExpndSetColInfoIsSerSuite.ZERO_WAIT_TIME);
		} 
		TestLog.info("leaving waitTimeComplete()");
	}
}
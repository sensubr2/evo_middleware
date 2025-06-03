/*****************************************************************************
 *  Copyright (c) 2009  : NDS Ltd.
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in NDS Ltd. without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 *****************************************************************************
 *
 * 	 Project Name   	:	NDS EPG Engine DROID          
 * 	 Task/Module Name 	:	RECOMMENDATION
 * 	 File Name			:	RecommendationTestCase.java              
 * 	 Author				:	SunilH                   
 * 	 Date				:	Aug 6, 2012                   
 *****************************************************************************
 */
package com.nds.droid.app.testcases.Recommendation;

import com.nds.core.content.Content;
import com.nds.core.content.ContentSourceType;
import com.nds.epg.si.event.GroupContent;
import com.nds.droid.framework.util.TestLog;
import com.nds.epg.appbase.EPGTime;
import com.nds.epg.appbase.InvalidLocatorException;
import com.nds.epg.globalsearch.GlobalSearchException;
import com.nds.epg.globalsearch.GlobalSearchFilter;
import com.nds.epg.globalsearch.GlobalSearchListener;
import com.nds.epg.globalsearch.GlobalSearchManager;
import com.nds.epg.globalsearch.GlobalSearchProvider;
import com.nds.epg.globalsearch.GlobalSearchResultList;
import com.nds.epg.globalsearch.RecommendationFilterParam;
import com.nds.epg.globalsearch.RetrievalConfig;
import com.nds.epg.globalsearch.SearchResultItem;
import com.nds.epg.globalsearch.SearchStatus;
import com.nds.epg.globalsearch.SortCriteria;
import com.nds.epg.si.event.DVBEvent;
import com.nds.epg.si.event.DVBEventLocator;
import com.nds.epg.si.event.EventCategory;
import com.nds.epg.si.service.DVBServiceLocator;
import com.nds.epg.xtvsi.BookingException;
import com.nds.epg.xtvsi.IPEvent;
import com.nds.epg.xtvsi.PDLEvent;
import com.nds.epg.xtvsi.XTVEvent;
import com.nds.epg.xtvsi.XTVEventLocator;

/**
 * @author SunilH
 * 
 */
public class RecommendationHelperClass {

	/**
	 * Global search waitign time
	 **/
	public static final int GS_WAITING_TIME = 1 * 60 * 1000;

	/**
	 * Global search session dispose waiting time
	 * */
	public static final int GS_DISPOSE_WAITING_TIME = 30 * 1000;

	/**
	 * clear timer
	 * */
	public static final int CLEAR_TIMER = 0;

	/**
	 *windows start time
	 */
	private static int windowStartTime;

	/**
	 *windows end time
	 */
	private static int windowEndTime;

	/**
	 * event category
	 * */
	private static EventCategory evtCategory;

	/**
	 * Global search Max result
	 * */
	private static int GS_MAX_RESULT = 50;

	/**
	 * Global search Threshold limit
	 * */
	private static int GS_THRESHOLD_LIMIT = 5;

	/**
	 * 
	 * Catlouge Id
	 * */
	private static int GS_CATLOUGE_ID = 7;

	/**
	 * classification
	 * */
	private static int GS_CLASSIFICATION_ID = 1139;

	/**
	 * Global search time limit
	 * */
	private static int GS_TIME_LIMIT = 1 * 60 * 1000;

	/**
	 * 
	 * */
	public static final int END_TIME_DURATION = 86400;

	/**
	 * retrieval page size
	 * */
	public static final int PAGE_SIZE = 1;

	/**
	 * Panel id
	 * */
	public static final int PANEL_ID = 103;

	public static GlobalSearchFilter getGSFilter(int sourceType, int searchType) {

		TestLog.info("RecommendationHelperClass: getGSFilter() start");

		windowStartTime = EPGTime.getUTCCurrentTime();
		windowEndTime = windowStartTime + END_TIME_DURATION;

		GlobalSearchFilter globalSearchFilter = GlobalSearchFilter
				.getGlobalSearchFilter();

		globalSearchFilter.setSource(sourceType);

		globalSearchFilter.setSearchType(searchType);

		globalSearchFilter.setMaxResults(GS_MAX_RESULT);

		globalSearchFilter.setThreshold(GS_THRESHOLD_LIMIT);

		globalSearchFilter.setCatalogueId(GS_CATLOUGE_ID);

		globalSearchFilter.setClassificationId(GS_CLASSIFICATION_ID);

		globalSearchFilter.setTimeLimit(GS_TIME_LIMIT);

		TestLog.info("RecommendationHelperClass: getGSFilter() end");

		return globalSearchFilter;
	}

	public static GlobalSearchProvider getGSProvider(
			GlobalSearchFilter globalSearchFilter,
			GlobalSearchListener globalSearchListener) {

		TestLog.info("RecommendationHelperClass: getGSProvider() start");

		SortCriteria sortCriteria = new SortCriteria();
		sortCriteria.setOrder(SortCriteria.SORT_ORDER_ASCENDING);
		sortCriteria.setType(SortCriteria.SORT_TYPE_TITLE);

		GlobalSearchProvider gsProvider = GlobalSearchManager.getInstance()
				.getGlobalSearchProvider(globalSearchFilter, sortCriteria,
						globalSearchListener);

		TestLog.info("RecommendationHelperClass: getGSProvider() end");

		return gsProvider;

	}

	public static RecommendationFilterParam getRFParam(int panelId, int type) {

		TestLog.info("RecommendationHelperClass: getRFParam() start");

		RecommendationFilterParam recommendationFilterParam = RecommendationFilterParam
				.getRecommendationFilterParam();

		recommendationFilterParam.setPanelId(panelId);
		recommendationFilterParam.setType(type);
		TestLog.info("RecommendationHelperClass: getRFParam() end");

		return recommendationFilterParam;

	}

	/**
	 * Method to display the test results for the global search result items.
	 * 
	 * @param gsResult
	 *            Global Search result Item
	 */
	public static void printGlobalSearchResult(SearchResultItem gsResult) {
		DVBEventLocator evtLoc = null;
		DVBServiceLocator svcLoc = null;
		XTVEventLocator xtvLoc = null;

		TestLog
				.info("RecommendationHelperClass: printGlobalSearchResult() start");
		if (gsResult != null) {
			TestLog.info("Is Collapsed: " + gsResult.isCollapsed());
			TestLog.info("Result Attributes: " + gsResult.getAttributes());
			TestLog.info("Relevency Score: " + gsResult.getRelevancyScore());
			TestLog.info("Content: " + gsResult.getContent());

			Content content = gsResult.getContent();
			if ((content != null) && (gsResult.isCollapsed() != true)) {
				TestLog.info("Content Source: " + content.getSource());

				switch (content.getSource()) {
				case ContentSourceType.TYPE_BROADCAST:
					DVBEvent dvbEvent = (DVBEvent) content;
					TestLog.info("Name: " + dvbEvent.getEventName());
					TestLog.info("Rating: " + dvbEvent.getEventRating());
					TestLog.info("Content: " + dvbEvent.getEventContent());
					TestLog.info("Duration: " + dvbEvent.getEventDuration());
					TestLog.info("Start Time: " + dvbEvent.getEventStartTime());
					TestLog
							.info("Thumbnail URL: "
									+ dvbEvent.getThumbnailURL());
					TestLog.info("Star Rating: " + dvbEvent.getStarRating());
					TestLog.info("Year Of Release: "
							+ dvbEvent.getYearOfRelease());
					evtLoc = (DVBEventLocator) dvbEvent.getEventLocator();
					try {
						if (evtLoc != null) {
							svcLoc = (DVBServiceLocator) evtLoc
									.getServiceLocator();
							TestLog
									.info("Svc Id: " + svcLoc.getServiceId()
											+ " TSID: "
											+ svcLoc.getTransportStreamId()
											+ " ONID: "
											+ svcLoc.getOriginalNetworkId());
						} else {
							TestLog.info("NULL dvbLocator");
						}
					} catch (InvalidLocatorException e) {
						TestLog
								.info("InvalidLocatorException is thrown while retrieving the svcLoc");

					}
					break;

				case ContentSourceType.TYPE_RECORDED:
					XTVEvent xtvEvent = (XTVEvent) content;
					TestLog.info("Name: " + xtvEvent.getName());
					TestLog.info("Rating: " + xtvEvent.getEventRating());
					TestLog.info("Content: " + xtvEvent.getEventContent());
					TestLog.info("Duration: " + xtvEvent.getEventDuration());
					TestLog.info("Start Time: " + xtvEvent.getEventStartTime());
					TestLog
							.info("Thumbnail URL: "
									+ xtvEvent.getThumbnailURL());
					TestLog.info("Star Rating: " + xtvEvent.getStarRating());
					TestLog.info("Year Of Release: "
							+ xtvEvent.getYearOfRelease());
					xtvLoc = (XTVEventLocator) xtvEvent.getEventLocator();
					if (xtvLoc != null) {
						TestLog.info("XTV Prog Id: " + xtvLoc.getXTVEventId());
					} else {
						TestLog.info("NULL xtvLocator");
					}
					try {
						TestLog.info("Event Viewed Status: "
								+ xtvEvent.getEventViewedStatus());
					} catch (BookingException e) {
						TestLog.info("BookingException: " + e.getMessage());
					}
					TestLog.info("Event Booking Time: "
							+ xtvEvent.getEventBookingTime());
					break;

				case ContentSourceType.TYPE_PDL:
					PDLEvent pdlEvent = (PDLEvent) content;

					TestLog.info("AssetTitle: " + pdlEvent.getEventName());

					TestLog.info("AssetDuration: "
							+ pdlEvent.getEventDuration());
					TestLog.info("AssetRating: " + pdlEvent.getEventRating());
					TestLog.info("AssetStartTime: "
							+ pdlEvent.getEventStartTime());
					TestLog.info("control url: "
							+ pdlEvent.getEventContentURL());
					TestLog
							.info("Thumbnail URL: "
									+ pdlEvent.getThumbnailURL());
					TestLog.info("Star Rating: " + pdlEvent.getStarRating());
					TestLog.info("Year Of Release: "
							+ pdlEvent.getYearOfRelease());
					break;
				case ContentSourceType.TYPE_VOD:
				case ContentSourceType.TYPE_RESTART_TV:
				case ContentSourceType.TYPE_CATCHUP_TV:
					IPEvent ipEvent = (IPEvent) content;
					String progIdStr = new String(Integer.toHexString(ipEvent
							.getEventProgramID()));
					TestLog.info("ProgId{in String}: " + progIdStr);
					TestLog.info("AssetTitle: " + ipEvent.getEventName());
					TestLog
							.info("AssetGroupId: "
									+ ipEvent.getGroupProgramID());
					TestLog
							.info("AssetDuration: "
									+ ipEvent.getEventDuration());
					TestLog.info("AssetRating: " + ipEvent.getEventRating());
					TestLog.info("AssetStartTime: "
							+ ipEvent.getEventStartTime());
					TestLog.info("AssetCatalogueId: "
							+ ipEvent.getEventCatalogID());
					TestLog.info("Thumbnail URL: " + ipEvent.getThumbnailURL());
					TestLog.info("Star Rating: " + ipEvent.getStarRating());
					TestLog.info("Year Of Release: "
							+ ipEvent.getYearOfRelease());
					TestLog.info("Year Of Price : " + ipEvent.getPrice());
					TestLog.info("getEventCatalogID : "
							+ ipEvent.getEventCatalogID());
					TestLog.info("getEventContent : "
							+ ipEvent.getEventContent());
					TestLog.info("getEventContent : "
							+ ipEvent.getEventContent());
					TestLog.info("EventContentType : "
							+ ipEvent.getEventContentType());
					TestLog.info("EventContentType : "
							+ ipEvent.getEventDescription());
					TestLog.info("EventDiskEstimatedSize : "
							+ ipEvent.getEventDiskEstimatedSize());

					TestLog.info("EventDiskExpectedSize : "
							+ ipEvent.getEventDiskExpectedSize());
					TestLog.info("getEventLongDescription : "
							+ ipEvent.getEventLongDescription());
					TestLog.info("getEventResolutionType : "
							+ ipEvent.getEventResolutionType());
					TestLog.info("getEventType : " + ipEvent.getEventType());

					TestLog.info("getEventURL : " + ipEvent.getEventURL());

					TestLog.info("getSource : " + ipEvent.getSource());

					break;

				case ContentSourceType.TYPE_GROUP:
					GroupContent grpContent = (GroupContent) content;
					TestLog.info("Title: " + grpContent.getTitle());
					TestLog.info("GroupType: " + grpContent.getType());
					TestLog.info("ContentBits: " + grpContent.getContentBits());
					TestLog.info("StarRating: " + grpContent.getStarRating());
					TestLog.info("ParentalRating: "
							+ grpContent.getParentalRating());
					TestLog.info("SeasonNumber: "
							+ grpContent.getSeasonNumber());
					TestLog.info("NumberOfMembers: "
							+ grpContent.getNumberOfMembers());
					TestLog.info("Thumbnail URL: "
							+ grpContent.getThumbnailURL());
					TestLog.info("Year Of Release: "
							+ grpContent.getYearOfRelease());
					break;

				default:
					TestLog.info("Invalid content source type");
					break;
				}

			}
		} else {
			TestLog.info("NULL SearchResultItem");
		}

		TestLog
				.info("RecommendationHelperClass: printGlobalSearchResult() end");
	}

	/**
	 * Method to display the test results for the global search result items.
	 * 
	 * @param gsResultList
	 *            Global Search result List
	 */
	public static void printGlobalSearchResultList(
			GlobalSearchResultList gsResultList) {
		SearchResultItem gsResult = null;
		int size = 0;

		TestLog
				.info("RecommendationHelperClass: printGlobalSearchResultList() start");
		if (gsResultList != null) {
			TestLog
					.info("RecommendationHelperClass: printGlobalSearchResultList(): Result List size: "
							+ gsResultList.size());
			while (size < gsResultList.size()) {
				TestLog.info("Result No " + gsResultList.getCurrentIndex());
				gsResult = (SearchResultItem) gsResultList.elementAt(size);
				TestLog.info("");

				printGlobalSearchResult(gsResult);
				size++;
			}
		}

		TestLog
				.info("RecommendationHelperClass: printGlobalSearchResultList() end");

	}

	/**
	 * Method to print Search status
	 * 
	 * @param status
	 *            :SearchStatus
	 */
	public static void printGlobalSearchStatus(int status) {

		TestLog
				.info("RecommendationHelperClass :printGlobalSearchStatus():  search status  "
						+ status);
		switch (status) {
		case SearchStatus.FAILED:
			TestLog.info("searchStatus: Search FAILED");
			break;
		case SearchStatus.INTERRUPTED:
			TestLog.info("searchStatus: Search INTERRUPTED");
			break;
		case SearchStatus.TIMEDOUT:
			TestLog.info("searchStatus: Search TIMEDOUT");
			break;
		case SearchStatus.TIMEDOUT_STOP_FAILED:
			TestLog.info("searchStatus: Search TIMEDOUT_STOP_FAILED");
			break;
		case SearchStatus.DISPOSE_FAILED:
			TestLog.info("searchStatus: Search DISPOSE_FAILED");
			break;
		case SearchStatus.RETRIEVAL_FAILED:
			TestLog.info("searchStatus: Search RETRIEVAL_FAILED");
			break;
		case SearchStatus.RETRIEVAL_INSUFFICIENT:
			TestLog.info("searchStatus: Search RETRIEVAL_INSUFFICIENT");
			break;
		case SearchStatus.STOP_FAILED:
			TestLog.info("searchStatus: Search STOP_FAILED");
			break;
		case SearchStatus.EXPAND_RESULT_FAILED:
			TestLog.info("searchStatus: Search EXPAND_RESULT_FAILED");
			break;
		}

	}

	public static boolean getPage(int retrievalSize, int retrievalDirection,
			GlobalSearchProvider globalSearchProvider) {
		boolean retrieveInitiated = false;

		TestLog
				.info("RecommendationHelperClass: getPage()  retrievalDirection is "
						+ retrievalDirection);

		if (globalSearchProvider != null) {
			try {
				int totalResultCount = globalSearchProvider.getResultCount();
				TestLog
						.info("RecommendationHelperClass: getPage() totalResultCount is :  "
								+ totalResultCount);

				RetrievalConfig retrievalConfig = new RetrievalConfig();

				retrievalConfig.setDirection(retrievalDirection);

				retrievalConfig.setSize(retrievalSize);

				globalSearchProvider.retrievePage(retrievalConfig);

				retrieveInitiated = true;
				TestLog.info("RecommendationHelperClass : retrive sucess "
						+ retrieveInitiated);
			} catch (GlobalSearchException e) {
				TestLog
						.info("RecommendationHelperClass: GlobalSearchException : while retrive page   "
								+ e.getMessageId());
			}
		} else {
			TestLog
					.info("RecommendationHelperClass :Globlas search provider is null");
		}

		return retrieveInitiated;
	}

}

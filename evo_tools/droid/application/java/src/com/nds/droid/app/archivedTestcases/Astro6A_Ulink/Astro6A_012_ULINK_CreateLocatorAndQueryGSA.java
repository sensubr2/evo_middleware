/* ***************************************************************************
 *  Copyright (c) 2009  : NDS Ltd.
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in NDS Ltd. without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 *****************************************************************************
 *
 *  Project Name        	:  NDS Core EPG Engine
 *  Task/Module Name  		:  ASTRO 6A ULINK
 *  File Name           	:  Astro6A_012_ULINK_CreateLocatorAndQueryGSA.java
 *  Author              	:  Sunilh
 *
 *****************************************************************************
 */
package com.nds.droid.app.testcases.Astro6A_Ulink;

import com.nds.core.content.Content;
import com.nds.core.content.ContentSourceType;
import com.nds.droid.app.helper.ParameterExtractor;
import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;
import com.nds.epg.appbase.ContentUtil;
import com.nds.epg.appbase.ContentUtilException;
import com.nds.epg.appbase.InvalidLocatorException;
import com.nds.epg.appbase.Locator;
import com.nds.epg.appbase.LocatorCreationParam;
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
import com.nds.epg.si.event.DVBEvent;
import com.nds.epg.si.event.DVBEventLocator;
import com.nds.epg.si.event.Event;
import com.nds.epg.si.event.EventLocator;
import com.nds.epg.si.event.GroupContent;
import com.nds.epg.si.service.DVBServiceLocator;
import com.nds.epg.xtvsi.BookingException;
import com.nds.epg.xtvsi.IPEvent;
import com.nds.epg.xtvsi.XTVEvent;
import com.nds.epg.xtvsi.XTVEventLocator;

/**
 * <h2><strong>Create A IP Locator with valid Arguments and query for GSA on that locator </strong></h2>
 * 
** <p>
 * <h5>steps:</h5>
 * <ol>
 * <li>Get the contentId, contentInstanceId, locType, and orginType from the XML
 * </li>
 * <li>Get locatorCreationParam using API
 * locatorCreationParam.getLocatorCreationParam()</li>
 * <li>set content id , instance id , loc type and orgin type to the
 * locatorCreationParam instance</li>
 * <li>Get an content util instance using API ContentUtil.getContentUtil()</li>
 * <li>get an Locator object by setting locatorCreationParam object to the
 * contentUtil instance using API contentUtil.getLocator(locatorCreationParam)</li>
 * <li>if locator is not query for GSA on that locator </li>
 * </ol>
 * </p>
 * 
 * */

public class Astro6A_012_ULINK_CreateLocatorAndQueryGSA extends TestCase
		implements GlobalSearchListener {

	private String testcasename = "Astro6A_012_ULINK_CreateLocatorAndQueryGSA ";
	private Locator locator;
	private boolean isTestCase;

	private boolean retrieveInitiated;
	private GlobalSearchResultList gsResult;
	private boolean recordedResult;
	private boolean locatorGot;
	private EventLocator eventLocator;
	public static final int REQUEST_STALL_TIME = 60 * 1000;
	public static String REGION_ID_DROID = "24802";
	public static String CATALOGUE_ID_DROID = "24802";

	public boolean init(String sequenceId, TestCaseParam param) {
		TestLog.info(testcasename + ":init start");
		boolean status = false;
		String contentId = null;
		String contentInstanceId = null;
		int locType = -1;
		int orginType = -1;

		/*
		 * read the contain id , contain instance id and locator type from the
		 * XML
		 */
		contentId = ParameterExtractor.getStringParamValue(param, "contentId");
		contentInstanceId = ParameterExtractor.getStringParamValue(param,
				"contentInstanceId");
		locType = ParameterExtractor.getIntParamValue(param, "locType");
		orginType = ParameterExtractor.getIntParamValue(param, "orginType");

		/* get an LocatorCreationparam */
		LocatorCreationParam locatorCreationParam = LocatorCreationParam
				.getLocatorCreationParam();
		/* set required parameter */
		locatorCreationParam.setContentId(contentId);
		locatorCreationParam.setContentInstanceId(contentInstanceId);
		locatorCreationParam.setLocType(locType);
		locatorCreationParam.setOriginType(orginType);

		try {
			/* Get contentUtil */
			ContentUtil contentUtil = ContentUtil.getContentUtil();
			locator = contentUtil.getLocator(locatorCreationParam);
			TestLog.info(testcasename + " init()  " + locator);
			status = true;
		} catch (ContentUtilException e) {
			TestLog.info(testcasename
					+ ":inti: ContentUtilException : while getLocator "
					+ e.getMessageId());
			status = false;
		}

		TestLog.info(testcasename + ":inti end. status is ? " + status);
		return status;
	}

	public void execute() {
		TestLog.info(testcasename + ":excute start");

		if (locator != null) {

			GlobalSearchManager globalSearchManager = GlobalSearchManager
					.getInstance();
			GlobalSearchProvider gsProvider = null;
			GlobalSearchFilter globalSearchFilter = GlobalSearchFilter
					.getGlobalSearchFilter();
			Locator loc[] = new Locator[1];
			loc[0] = locator;

			try {
				globalSearchFilter.setLocators(loc);
				globalSearchFilter.setRegionId("24802");
				globalSearchFilter.setCatalogueId(24802);
				globalSearchFilter.setSource(SourceType.VOD);
				SortCriteria sortCriteria = new SortCriteria();
				sortCriteria.setOrder(SortCriteria.SORT_ORDER_ASCENDING);
				sortCriteria.setType(SortCriteria.SORT_TYPE_TITLE);

				gsProvider = globalSearchManager.getGlobalSearchProvider(
						globalSearchFilter, sortCriteria, this);

			} catch (IllegalArgumentException e) {
				TestLog.info(testcasename +"IllegalArgumentException");
			} catch (com.nds.core.util.InvalidLocatorException e) {
				TestLog.info(testcasename +"InvalidLocatorException");
			}

			try {
				gsProvider.startSearch();
				stall(REQUEST_STALL_TIME);
				TestLog.info(testcasename +"start search ");
			} catch (GlobalSearchException e) {
				TestLog
						.info(testcasename +"GlobalSearchException  raised: While search start "
								+ e.getMessageId());

			}

		}
		TestLog.info(testcasename + ":excute end isTestcase pass ? "
				+ isTestCase);
	}

	public void unInit() {
		TestLog.info(testcasename + ":unUnit start");

		if (isTestCase) {
			TestLog.info(testcasename + ":unUnit : Test case pass");
			setResult(PASS);
		} else {
			TestLog.info(testcasename + ":unUnit : Test case fail");
			setResult(FAIL);
		}

		locator = null;

		TestLog.info(testcasename + ":unInit end");

	}



	public void onGlobalSearchClose(GlobalSearchProvider globalSearchProvider,
			int status) {
		TestLog.info(testcasename +"onGlobalSearchClose : callback " + status);
		stall(0);
	}

	public void onGlobalSearchError(GlobalSearchProvider globalSearchProvider,
			int status) {
		TestLog.info(testcasename +"onGlobalSearchError : callback " + status);
		stall(0);
	}

	public void onGlobalSearchExpand(GlobalSearchProvider globalSearchProvider,
			int status) {
		TestLog.info("onGlobalSearchExpand : callback " + status);
	}

	public void onGlobalSearchRetrieval(
			GlobalSearchProvider globalSearchProvider, int status) {
		TestLog.info(testcasename +"onGlobalSearchRetrieval : callback");

		try {
			gsResult = globalSearchProvider.getSearchResultList();
			recordedResult = true;
		} catch (GlobalSearchException e) {
			TestLog.info(testcasename +"GlobalSearchException : while getting results"
					+ e.getMessageId());
			recordedResult = false;
		}

		if (recordedResult == true) {
			TestLog.info(testcasename +"gsResult : size" + gsResult.size());

			for (int i = 0; i < gsResult.size(); i++) {
				SearchResultItem gsResultsOne = (SearchResultItem) gsResult
						.elementAt(i);
				TestLog.info("testcasename +CurrentIndex: " + gsResult.getCurrentIndex());

				printGlobalSearchResult(gsResultsOne);
				int sourceOfResults = gsResultsOne.getContent().getSource();
				Content content = gsResultsOne.getContent();
				Event event = null;

				if (content.getSource() == ContentSourceType.TYPE_VOD) {
					event = (IPEvent) content;
					TestLog.info(testcasename + "VOD COntent " + event);
					isTestCase = true;

				} 

				String eventName = event.getEventName();
				TestLog.info("eventName: " + eventName);

				if (locatorGot == false) {
					eventLocator = event.getEventLocator();
					locatorGot = true;

					try {
						if (locator.compareLocator(eventLocator)) {
							TestLog.info("eventName: test cases pass");

						}
					} catch (InvalidLocatorException e) {
						TestLog.info("InvalidLocatorException q");
					}
				}

			}

		}
		/* Got the retrlieve success notification. Stop the timer. */

		try {
			globalSearchProvider.dispose();
			stall(REQUEST_STALL_TIME);
		} catch (GlobalSearchException e) {
			TestLog.info(testcasename +"GlobalSearchException : while dispose "
					+ e.getMessageId());
		}

	}

	public void onGlobalSearchStart(GlobalSearchProvider globalSearchProvider,
			int status) {
		boolean retrieveStatus = false;

		TestLog.info(testcasename + "onGlobalSearchStart : callback");
		if (status == SearchStatus.IN_PROGRESS) {
			TestLog.info(testcasename + "SEARCH IN_PROGRESS");
		}
		if (status == SearchStatus.INITIATED) {
			TestLog.info(testcasename + "SEARCH INITIATED");
		}
		if (status == SearchStatus.COMPLETED) {
			TestLog.info(testcasename + "SEARCH COMPLETED");
		}

		if (((status == SearchStatus.IN_PROGRESS) || (status == SearchStatus.COMPLETED))
				&& (retrieveInitiated == false)) {

			if (globalSearchProvider != null) {
				try {
					int totalResultCount = globalSearchProvider
							.getResultCount();
					TestLog
							.info(testcasename
									+ "onGlobalSearchStart: getPage() totalResultCount is :  "
									+ totalResultCount);

					RetrievalConfig retrievalConfig = new RetrievalConfig();

					retrievalConfig.setDirection(RetrievalDirection.FIRST_PAGE);

					retrievalConfig.setSize(5);

					globalSearchProvider.retrievePage(retrievalConfig);

					retrieveInitiated = true;
					TestLog.info("onGlobalSearchStart : retrive sucess "
							+ retrieveInitiated);
					stall(60 * 1000);

				} catch (GlobalSearchException e) {
					TestLog
							.info(testcasename
									+ "onGlobalSearchStart: GlobalSearchException : while retrive page   "
									+ e.getMessageId());
				}
			} else {
				TestLog
						.info(testcasename
								+ "onGlobalSearchStart :Globlas search provider is null");
			}
		}
	}

	public void onGlobalSearchStop(GlobalSearchProvider globalSearchProvider,
			int status) {
		TestLog.info(testcasename + "onGlobalSearchStop : callback " + status);
	}

	public static void printGlobalSearchResult(SearchResultItem gsResult) {
		DVBEventLocator evtLoc = null;
		DVBServiceLocator svcLoc = null;
		XTVEventLocator xtvLoc = null;

		TestLog.info("");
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
					break;

				case ContentSourceType.TYPE_GROUP:
					GroupContent grpContent = (GroupContent) content;
					TestLog.info("Group Locator: " + grpContent.getLocator());
					TestLog.info("ParentGroup Locator: "
							+ grpContent.getParentLocator());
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
	}
}

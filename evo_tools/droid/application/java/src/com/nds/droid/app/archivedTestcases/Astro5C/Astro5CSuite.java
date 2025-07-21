/**************************************************************************************************
 *  Copyright (c) 2012  : NDS Ltd.
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in NDS Ltd. without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 **************************************************************************************************
 *
 *  Project Name            : NDS  EPG Engine DROID
 *  Task/Module Name   		:  
 *  File Name               : Astro5CSuite.java 
 *  Author                  : Chandrababu K
 *
 **************************************************************************************************


/**
 * 
 */
package com.nds.droid.app.testcases.Astro5C;

import com.nds.core.content.Content;
import com.nds.core.content.ContentSourceType;
import com.nds.core.ip.IPDiagnostics;
import com.nds.core.ip.IPException;
import com.nds.core.ip.IPManager;
import com.nds.droid.app.helper.TimerListener;
import com.nds.droid.app.helper.TimerManager;
import com.nds.droid.framework.testapp.Suite;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;
import com.nds.epg.appbase.ISO639Lang;
import com.nds.epg.appbase.InvalidLocatorException;
import com.nds.epg.appbase.InvalidParameterException;
import com.nds.epg.globalsearch.GlobalSearchException;
import com.nds.epg.globalsearch.GlobalSearchFilter;
import com.nds.epg.globalsearch.GlobalSearchListener;
import com.nds.epg.globalsearch.GlobalSearchManager;
import com.nds.epg.globalsearch.GlobalSearchProvider;
import com.nds.epg.globalsearch.GlobalSearchResultList;
import com.nds.epg.globalsearch.RetrievalConfig;
import com.nds.epg.globalsearch.RetrievalDirection;
import com.nds.epg.globalsearch.SearchFields;
import com.nds.epg.globalsearch.SearchResultItem;
import com.nds.epg.globalsearch.SearchStatus;
import com.nds.epg.globalsearch.SortCriteria;
import com.nds.epg.globalsearch.SourceType;
import com.nds.epg.metadata.AudioLang;
import com.nds.epg.metadata.MetadataException;
import com.nds.epg.metadata.MetadataList;
import com.nds.epg.metadata.MetadataRequest;
import com.nds.epg.metadata.MetadataResponseEvent;
import com.nds.epg.metadata.SubtitleLang;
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
 * @author ChandrababuK
 * 
 */
public class Astro5CSuite extends Suite implements GlobalSearchListener,
		TimerListener {

	public final static String DBS_REGIONID = "24833";
	public final static int DBS_CATALOGUEID = 24833;
	public final static String DBS_CATALOGUEID_STRING = "24833";

	public final static String ASTRO_REGIONID = "24802";
	public final static int ASTRO_CATALOGUEID = 24802;
	public final static String ASTRO_CATALOGUEID_STRING = "24802";

	public static final String REGIONID = DBS_REGIONID;
	public static final int CATALOGUEID = DBS_CATALOGUEID;
	public static final String CATALOGUEID_STRING = DBS_CATALOGUEID_STRING;

	// public static final long CASYSTEMID = 2476;
	public static final long CASYSTEMID = 2317;
	public static final long OFFERID = 1923;
	// public static final long OFFERID = 2476;
	public static final int CLASSIFICATIONID = 516;
	public static final int SOURCE_VOD = SourceType.VOD;
	public static final String LANGUAGE = "eng";

	public static final int RMD_REQUEST_STALL_TIME = 5 * 1000;
	public static final int CLEAR_STALL_TIME = 0;

	public static final int STALL_TIME = 2 * 60 * 1000;
	public static final int GSA_SEARCH_STALL_TIME = 50 * 1000;
	public static final int GSA_PAGE_RETRIEVAL_STALL_TIME = 50 * 1000;
	public static final int GSA_STALL_CLEAR = 0;
	public static final int STALL_GSA_DISPOSE = 0;
	public static final int GSA_TIME_LIMIT = 50 * 1000;
	public static final int GSA_MAX_RESULTS = 1000;

	public static int TIMER_WAIT_TIME = 10 * 1000;

	public static final int CONTENTINCREMENTAL_SEARCH_STALL_TIME = 10 * 1000;

	// private static final String RMD_REGION_ID = "2";
	// private static final String RMD_CATALOGUE_ID = "2";

	private GlobalSearchFilter gsFilter;
	private SortCriteria sortCriteria;
	private GlobalSearchManager gsManager;
	private GlobalSearchProvider gsProvider;
	private boolean recordedResult;
	private SearchResultItem gsResultsOne;
	private Content content;
	GlobalSearchResultList gsResult;
	public static EventLocator EVENT_LOCATOR;
	private boolean locatorGot;
	private boolean retrieveInitiated;

	private TimerManager timerManager;
	private IPDiagnostics ipDiagnostics;
	private int connectionStatus;
	private boolean ipAcquired;
	private int acqCount;

	public void init(TestCaseParam param) {

		TestLog.info(" Astro5CSuite :init() started ");
		timerManager = new TimerManager();
		try {
			timerManager.registerTimerListener(this);
			timerManager.setWaitTime(TIMER_WAIT_TIME);
			stall(STALL_TIME);
		} catch (InvalidParameterException e1) {
			TestLog.info("Astro5CSuite init(): InvalidParameterException: "
					+ e1.getMessageId());
		}
		TestLog.info(" Astro5CSuite :init() end");
	}

	public void unInit() {

	}

	public void intiateGSA() {

		TestLog.info("Init suite started");

		gsFilter = GlobalSearchFilter.getGlobalSearchFilter();

		gsFilter.setMaxResults(1000);
		gsFilter.setRegionId(REGIONID);
		gsFilter.setCatalogueId(CATALOGUEID);
		gsFilter.setSearchField(SearchFields.TITLE);
		gsFilter.setLanguage(4, ISO639Lang.English);
		gsFilter.setSource(SourceType.VOD);
		gsFilter.setSearchString("CIFTA1");
		gsFilter.setTimeLimit(60000);
		sortCriteria = new SortCriteria();
		sortCriteria.setOrder(SortCriteria.SORT_ORDER_ASCENDING);
		sortCriteria.setType(SortCriteria.SORT_TYPE_TITLE);

		gsManager = GlobalSearchManager.getInstance();
		gsProvider = gsManager.getGlobalSearchProvider(gsFilter, sortCriteria,
				this);

		try {
			gsProvider.startSearch();
			stall(3 * 60 * 1000);
			TestLog.info("start search ");
		} catch (GlobalSearchException e) {
			TestLog.info("GlobalSearchException  raised: While search start "
					+ e.getMessageId());
		}
	}

	/**
	 * wait for IP to acquire,<br>
	 * if IP acquired then proceed with initaite GSA search<br>
	 * */

	public void waitTimeComplete() {
		try {
			ipDiagnostics = IPManager.getInstance().getIPDiagnostics();
			connectionStatus = ipDiagnostics.getIPConnectionStatus();
			TestLog.info("waitTimeComplete(): connectionStatus: "
					+ connectionStatus);

			if (connectionStatus == IPDiagnostics.IP_STATUS_SUCCESS) {
				ipAcquired = true;
				TestLog
						.info("Astro5CSuite: waitTimeComplete(): connectionStatus IPAcquired");
			}
		} catch (IPException e) {
			TestLog
					.info(" ==== Astro5CSuite :waitTimeComplete():IPException thrown === ");
			e.printStackTrace();
		}

		/**
		 * if ipAcquired == true<br>
		 * start GSA search<br>
		 * */
		if (ipAcquired == true) {
			TestLog.info(" start GSA search ");
			intiateGSA();
		} else if (acqCount <= 10) {
			stall(STALL_TIME);
			timerManager.setWaitTime(TIMER_WAIT_TIME);
			acqCount++;
		}
	}

	/*
	 * public static MetadataRequest startRDM(EventLocator eventLocator,
	 * MetadataRequestListener listener){
	 * 
	 * MetadataManager metadataManager = null; RequestInfo requestInfo = null;
	 * Hashtable hashtable = null; ParamBag paramBag = null; int[] paramArr =
	 * null; MetadataRequest metadataRequest = null;
	 * 
	 * try {
	 * 
	 * if((eventLocator != null) && (listener != null)){
	 * 
	 * metadataManager = MetadataManager.getInstance(); requestInfo =
	 * metadataManager.createRequestInfo(); paramArr = new int[2]; paramArr[0] =
	 * MetadataPropertyType.PROPERTY_AUDIO_LANG_LIST; paramArr[1] =
	 * MetadataPropertyType.PROPERTY_SUBTITLE_LANGUAGE_LIST; paramBag =
	 * metadataManager.createParamBag(paramArr);
	 * 
	 * hashtable = new Hashtable();TestLog.info(
	 * "[GlobalSearchListenerImpl][onGlobalSearchRetrieval()] : Filling HAsh Table"
	 * ); hashtable.put(new Integer(MetadataFilterTypes.REGION_ID),
	 * RMD_REGION_ID);//regionid hashtable.put(new
	 * Integer(MetadataFilterTypes.TYPE_CATALOGUE_ID),
	 * RMD_CATALOGUE_ID);//catalogid hashtable.put(new
	 * Integer(MetadataFilterTypes.CA_SYSTEM_ID), new
	 * Long(CASYSTEMID));//casystemid hashtable.put(new
	 * Integer(MetadataFilterTypes.LOCATOR), eventLocator);TestLog.info(
	 * "[GlobalSearchListenerImpl][onGlobalSearchRetrieval()] : Set Request Data"
	 * ); requestInfo.setRequestData(RequestInfo.CONTENT_DETAIL, hashtable);
	 * 
	 * TestLog.info(
	 * "[GlobalSearchListenerImpl][onGlobalSearchRetrieval()] : Create Metadata Request"
	 * ); metadataRequest =
	 * metadataManager.createMetadataRequest(requestInfo,paramBag);
	 * TestLog.info(
	 * "[GlobalSearchListenerImpl][onGlobalSearchRetrieval()] : Register Listener"
	 * ); metadataRequest.registerMetadataRequestListener(listener);
	 * 
	 * TestLog.info(
	 * "[GlobalSearchListenerImpl][onGlobalSearchRetrieval()] Send MDM search request"
	 * ); metadataRequest.send(); }
	 * 
	 * 
	 * } catch (IllegalArgumentException e) {TestLog.info(
	 * "[GlobalSearchListenerImpl][onGlobalSearchRetrieval()] IllegalArgumentException : "
	 * +e.getMessage()); } catch (MetadataException e) {TestLog.info(
	 * "[GlobalSearchListenerImpl][onGlobalSearchRetrieval()] MetadataException : "
	 * +e.getMessageId()); }
	 * 
	 * return metadataRequest;
	 * 
	 * }
	 */

	public static void destroyRMDSession(MetadataRequest metadataRequest,
			MetadataResponseEvent metadataResponseEvent) {

		try {
			TestLog
					.info("[RMDAudioSubtitleLanguage][destroyRMDSession()] destroy metadataRequest");
			if (metadataRequest != null)
				metadataRequest.destroy();
			TestLog
					.info("[RMDAudioSubtitleLanguage][destroyRMDSession()] destroy metadataResponse");
			if (metadataResponseEvent != null)
				metadataResponseEvent.destroy();

			System.gc();
		} catch (MetadataException e) {
			System.out
					.println("[RMDAudioSubtitleLanguage][destroyRMDSession()]MetadataException "
							+ e.getMessageId());
		}

	}

	public boolean compareAudioLanguage(MetadataList metadataList,
			String language) {
		boolean success = false;
		AudioLang audioLang = null;

		if ((metadataList != null) && (metadataList.size() > 0)
				&& (language != null) && (language.length() == 3)) {
			for (int index = 0; index < metadataList.size(); index++) {
				audioLang = (AudioLang) metadataList.get(index);
				if (audioLang != null) {
					TestLog
							.info("[MetadataRequestListenerImpl][notifyMetadataResponse()] AudioLangauge : "
									+ audioLang.getAudioLang());
					success = compare(audioLang.getAudioLang(), language);
					if (success == true) {
						break;
					}
				}
			}
		}

		return success;
	}

	public boolean compareSubTitleLanguage(MetadataList metadataList,
			String language) {
		boolean success = false;
		SubtitleLang subTitleLanguage = null;

		for (int index = 0; index < metadataList.size(); index++) {
			subTitleLanguage = (SubtitleLang) metadataList.get(index);
			if (subTitleLanguage != null) {
				TestLog
						.info("[MetadataRequestListenerImpl][notifyMetadataResponse()] AudioLangauge : "
								+ subTitleLanguage.getSubtitleLang());
				success = compare(subTitleLanguage.getSubtitleLang(), language);
				if (success == true) {
					break;
				}
			}
		}

		return success;
	}

	public boolean compare(String string1, String string2) {

		boolean success = false;

		if ((string1 != null) && (string2 != null)) {

			string1 = string1.trim().toLowerCase();
			string2 = string2.trim().toLowerCase();

			if (string1.indexOf(string2) == 0) {
				success = true;
			} else {
				success = false;
			}

		}

		return success;

	}

	public void onGlobalSearchClose(GlobalSearchProvider globalSearchProvider,
			int status) {
		TestLog.info("onGlobalSearchClose : callback");
		stall(0);
	}

	public void onGlobalSearchError(GlobalSearchProvider globalSearchProvider,
			int status) {
		TestLog.info("onGlobalSearchError : callback");
		printGlobalSearchErroStatus(status);
		stall(0);
	}

	public void onGlobalSearchExpand(GlobalSearchProvider globalSearchProvider,
			int status) {
		TestLog.info("onGlobalSearchExpand : callback");
	}

	public void onGlobalSearchRetrieval(
			GlobalSearchProvider globalSearchProvider, int status) {
		TestLog.info("onGlobalSearchRetrieval : callback");

		try {
			gsResult = globalSearchProvider.getSearchResultList();
			recordedResult = true;
		} catch (GlobalSearchException e) {
			TestLog.info("GlobalSearchException : while getting results"
					+ e.getMessageId());
			recordedResult = false;
		}

		if (recordedResult == true) {
			TestLog.info("gsResult : size" + gsResult.size());

			for (int i = 0; i < gsResult.size(); i++) {
				gsResultsOne = (SearchResultItem) gsResult.elementAt(i);
				TestLog.info("CurrentIndex: " + gsResult.getCurrentIndex());

				printGlobalSearchResult(gsResultsOne);
				content = gsResultsOne.getContent();
				Event event = null;

				if (content.getSource() == ContentSourceType.TYPE_RECORDED) {

					event = (XTVEvent) content;
				} else if (content.getSource() == ContentSourceType.TYPE_VOD) {
					event = (IPEvent) content;

				} else if (content.getSource() == ContentSourceType.TYPE_BROADCAST) {
					event = (IPEvent) content;

				}

				String eventName = event.getEventName();
				TestLog.info("eventName: " + eventName);

				if (locatorGot == false) {
					TestLog.info("eventName for event locator: " + eventName);
					TestLog.info("EVENT_LOCATOR: " + event.getEventLocator());
					EVENT_LOCATOR = event.getEventLocator();
					locatorGot = true;
				}
			}

		}
		/* Got the retrlieve success notification. Stop the timer. */
		stall(0);
	}

	public void onGlobalSearchStart(GlobalSearchProvider globalSearchProvider,
			int status) {

		TestLog.info("onGlobalSearchStart : callback");
		if (status == SearchStatus.IN_PROGRESS) {
			TestLog.info("SEARCH IN_PROGRESS");
		}
		if (status == SearchStatus.INITIATED) {
			TestLog.info("SEARCH INITIATED");
		}
		if (status == SearchStatus.COMPLETED) {
			TestLog.info("SEARCH COMPLETED");
		}

		if (((status == SearchStatus.IN_PROGRESS) || (status == SearchStatus.COMPLETED))
				&& (retrieveInitiated == false)) {

			if (globalSearchProvider != null) {
				try {
					int totalResultCount = globalSearchProvider
							.getResultCount();
					TestLog
							.info("onGlobalSearchStart: getPage() totalResultCount is :  "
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
							.info("onGlobalSearchStart: GlobalSearchException : while retrive page   "
									+ e.getMessageId());
				}
			} else {
				TestLog
						.info("onGlobalSearchStart :Globlas search provider is null");
			}
		}
	}

	public void onGlobalSearchStop(GlobalSearchProvider globalSearchProvider,
			int status) {
		TestLog.info("onGlobalSearchStop : callback");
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

	/**
	 * Method to print Search Error compare SourceAndResultSame
	 * 
	 * @param status
	 *            :SearchStatus
	 */

	public static void printGlobalSearchErroStatus(int status) {

		TestLog.info("Error status  " + status);
		switch (status) {
		case SearchStatus.FAILED:
			TestLog.info("onSearchError: Search FAILED");
			break;
		case SearchStatus.INTERRUPTED:
			TestLog.info("onSearchError: Search INTERRUPTED");
			break;
		case SearchStatus.TIMEDOUT:
			TestLog.info("onSearchError: Search TIMEDOUT");
			break;
		case SearchStatus.TIMEDOUT_STOP_FAILED:
			TestLog.info("onSearchError: Search TIMEDOUT_STOP_FAILED");
			break;
		case SearchStatus.DISPOSE_FAILED:
			TestLog.info("onSearchError: Search DISPOSE_FAILED");
			break;
		case SearchStatus.RETRIEVAL_FAILED:
			TestLog.info("onSearchError: Search RETRIEVAL_FAILED");
			break;
		case SearchStatus.RETRIEVAL_INSUFFICIENT:
			TestLog.info("onSearchError: Search RETRIEVAL_INSUFFICIENT");
			break;
		case SearchStatus.STOP_FAILED:
			TestLog.info("onSearchError: Search STOP_FAILED");
			break;
		case SearchStatus.EXPAND_RESULT_FAILED:
			TestLog.info("onSearchError: Search EXPAND_RESULT_FAILED");
			break;
		}

	}

}

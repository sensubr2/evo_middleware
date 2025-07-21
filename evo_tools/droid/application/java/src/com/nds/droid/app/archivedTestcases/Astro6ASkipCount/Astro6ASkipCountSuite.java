package com.nds.droid.app.testcases.Astro6ASkipCount;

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
import com.nds.epg.si.event.DVBEvent;
import com.nds.epg.si.event.DVBEventLocator;
import com.nds.epg.si.event.GroupContent;
import com.nds.epg.si.service.DVBServiceLocator;
import com.nds.epg.xtvsi.IPEvent;
import com.nds.epg.xtvsi.XTVEvent;
import com.nds.epg.xtvsi.XTVEventLocator;

public class Astro6ASkipCountSuite extends Suite implements
		GlobalSearchListener,TimerListener {

	/*
	 * Wait period for search test cases to perform certain operations.
	 */
	public static final int SEARCH_STALL_TIME = 2 * 60 * 1000;

	/*
	 * DURATION offset for the end time operation.
	 */
	public static final int END_TIME_DURATION = 86400;

	/*
	 * Search String for source type Broad cast
	 */

	public static String SEARCH_STRING_FOR_BROADCAST;

	/*
	 * Global Search Max Results
	 */

	public static final int GS_MAX_RESULTS = 1000;

	/*
	 * Global Search Time Limit
	 */
	public static final int GS_TIME_LIMIT = 1 * 60 * 1000;

	/*
	 * Duration for Global Search Page retrieve
	 */

	public static final int GS_PAGE_RETRIEVE_STALL = 50000;

	/*
	 * DURATION to wait for record
	 */
	public static final int RECORD_WAITING_DURATION = 200000;

	/*
	 * DURATION to wait to Complete record
	 */
	public static final int WAIT_COMPLETE_DURATION = 120000;

	/*
	 * DURATION of record time
	 */
	private static final int RECORD_TIME = 60000;
	/*
	 * Filter duration
	 */
	private static final int FILTER_DURATION = 6 * 60 * 60;

	/*
	 * The guard time in milliSeconds
	 */
	public static final int GUARD_DURATION = 300 * 1000;
	
	public static final int STALL_TIME = 2 * 60 * 1000;
	
	public static int TIMER_WAIT_TIME = 10 * 1000;
	public static final int GSA_MAX_RESULTS = 1000;

	/*
	 * to clear timer
	 */

	public static final int CLEAR_TIMER = 0;

	public static final String SEARCH_STRING = "4";

	public static final int SOURCE_VOD_AND_RECORDED = SourceType.VOD
			| SourceType.RECORDED;

	public static final int SOURCE_RECORDED = SourceType.RECORDED;

	public static final int SOURCE_VOD = SourceType.VOD;

	public static final int sourceType = SOURCE_VOD_AND_RECORDED;

	/*
	 * The retrieval page size
	 */
	public static final int PAGE_SIZE = 20;

	GlobalSearchFilter gsFilter = null;

	SortCriteria sortCriteria = null;

	GlobalSearchProvider gsProvider = null;

	GlobalSearchManager gsManager = null;

	public static GlobalSearchResultList gsResult = null;

	SearchResultItem gsResultsOne = null;

	private int sourceOfResults;

	private boolean status;

	private boolean retrieveInitiated;

	private static String suiteName = "Astro6ASkipCountSuite ";
	
	private TimerManager timerManager;
	private IPDiagnostics ipDiagnostics;
	private int connectionStatus;
	private boolean ipAcquired;
	private int acqCount;

	public void init(TestCaseParam param) {

		TestLog.info(suiteName + "init() started ");
		timerManager = new TimerManager();
		try {
			timerManager.registerTimerListener(this);
			timerManager.setWaitTime(TIMER_WAIT_TIME);
			stall(STALL_TIME);
		} catch (InvalidParameterException e1) {
			TestLog.info(suiteName + " InvalidParameterException: "
					+ e1.getMessageId());
		}
		TestLog.info(suiteName + "init() end");
	
	}

	public void unInit() {
		TestLog.info(suiteName + "unInit : start");
		TestLog.info(suiteName + "unInit : end");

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
						.info(suiteName + " waitTimeComplete(): connectionStatus IPAcquired");
			}
		} catch (IPException e) {
			TestLog
					.info(suiteName + " :waitTimeComplete():IPException thrown === ");
			e.printStackTrace();
		}

		/**
		 * if ipAcquired == true<br>
		 * start GSA search<br>
		 * */
		if (ipAcquired == true) {
			TestLog.info(suiteName + " start GSA search ");
			intiateGSA();
		} else if (acqCount <= 10) {
			stall(STALL_TIME);
			timerManager.setWaitTime(TIMER_WAIT_TIME);
			acqCount++;
		}
	}
	
	public void intiateGSA(){
		

		try {
			TestLog.info(suiteName + "Init started "+SOURCE_VOD_AND_RECORDED);
			TestLog.info(suiteName + "Init started "+SOURCE_RECORDED);
			TestLog.info(suiteName + "Init started "+SOURCE_VOD);
			gsFilter = GlobalSearchFilter.getGlobalSearchFilter();
			gsFilter.setMaxResults(100);
			gsFilter.setSearchString(SEARCH_STRING);
			gsFilter.setSource(sourceType);
			gsFilter.setSearchField(SearchFields.TITLE);
			sortCriteria = new SortCriteria();
			sortCriteria.setOrder(SortCriteria.SORT_ORDER_ASCENDING);
			sortCriteria.setType(SortCriteria.SORT_TYPE_TITLE);
			gsManager = GlobalSearchManager.getInstance();
			gsProvider = gsManager.getGlobalSearchProvider(gsFilter,
					sortCriteria, this);
			status = true;
			TestLog.info(suiteName + "GSA START search string is "
					+ SEARCH_STRING);

		} catch (Exception e) {
			TestLog.info(suiteName + "Exception raised in init()");
			status = false;
		}

		/*
		 * Proceed only if the global search provider object is obtained and
		 * there is no exception.
		 */
		if (status) {
			try {
				gsProvider.startSearch();
			} catch (GlobalSearchException e) {
				TestLog
						.info("GlobalSearchException  raised: While search start "
								+ e.getMessageId());
				status = false;
			}
		}

		/* Start the timer only if the status == true. */
		if (status == true)
			stall(Astro6ASkipCountSuite.SEARCH_STALL_TIME);

		TestLog.info(suiteName + "intiateGSA() ended");

	
	}

	public void onGlobalSearchClose(GlobalSearchProvider globalSearchProvider,
			int status) {
		TestLog.info(suiteName + "onGlobalSearchClose : callback  status "
				+ status);
		if (status == SearchStatus.DISPOSE_SUCCESS)
			stall(0);
	}

	public void onGlobalSearchError(GlobalSearchProvider globalSearchProvider,
			int status) {
		TestLog.info(suiteName + "onGlobalSearchError : callback: status: "
				+ status);
		TestLog.info(suiteName
				+ "onGlobalSearchError : FAILED ALL TEST CASE WILL FAIL ");
		stall(0);
	}

	public void onGlobalSearchExpand(GlobalSearchProvider globalSearchProvider,
			int status) {
		TestLog.info(suiteName + "onGlobalSearchExpand : callback");
		stall(0);
	}

	public void onGlobalSearchRetrieval(
			GlobalSearchProvider globalSearchProvider, int status) {

		TestLog.info(suiteName
				+ "Astro6ASkipCountSuite onGlobalSearchRetrieval : sucess "
				+ status);
		try {
			gsResult = globalSearchProvider.getSearchResultList();

		} catch (GlobalSearchException e) {
			TestLog.info(suiteName
					+ "GlobalSearchException : while getting results"
					+ e.getMessageId());

		}

		if (gsResult != null && gsResult.size() > 0) {
			TestLog.info(suiteName + " Result list  " + gsResult.size());
			for (int i = 0; i < gsResult.size(); i++) {

				gsResultsOne = (SearchResultItem) gsResult.elementAt(i);
				// TestLog.info(suiteName+"CurrentIndex: " +
				// gsResult.getCurrentIndex());
				printGlobalSearchResult(gsResultsOne);
				sourceOfResults = gsResultsOne.getContent().getSource();
				// TestLog.info(suiteName+"sourceOfResults: " +
				// sourceOfResults);
			}
		}
		try {
			gsProvider.dispose();
			stall(Astro6ASkipCountSuite.SEARCH_STALL_TIME);
		} catch (GlobalSearchException e) {
			TestLog.info(suiteName
					+ "GlobalSearchException raised: while search dispose"
					+ e.getMessageId());
		}
		TestLog.info(suiteName
				+ "Astro6ASkipCountSuite onGlobalSearchRetrieval ended");

	}

	public void onGlobalSearchStart(GlobalSearchProvider globalSearchProvider,
			int status) {

		TestLog.info(suiteName + "onGlobalSearchStart : callback");
		if (status == SearchStatus.IN_PROGRESS) {
			TestLog.info(suiteName + "SEARCH IN_PROGRESS");

		}
		if (status == SearchStatus.INITIATED) {
			TestLog.info(suiteName + "SEARCH  INITIATED");

		}
		if (status == SearchStatus.COMPLETED) {
			TestLog.info(suiteName + "SEARCH COMPLETED");

		}
		if (((status == SearchStatus.IN_PROGRESS) || (status == SearchStatus.COMPLETED))
				&& (retrieveInitiated == false)) {
			/* Retrieve first page. */
			if (globalSearchProvider != null) {
				try {
					int totalResultCount = globalSearchProvider
							.getResultCount();
					TestLog.info(suiteName
							+ " getPage() totalResultCount is :  "
							+ totalResultCount);

					RetrievalConfig retrievalConfig = new RetrievalConfig();

					retrievalConfig.setDirection(RetrievalDirection.FIRST_PAGE);

					retrievalConfig.setSize(totalResultCount);

					globalSearchProvider.retrievePage(retrievalConfig);

					retrieveInitiated = true;
					TestLog.info(suiteName
							+ "Astro6ASkipCountSuite : retrive sucess "
							+ retrieveInitiated);
				} catch (GlobalSearchException e) {
					TestLog
							.info("Astro6ASkipCountSuite: GlobalSearchException : while retrive page   "
									+ e.getMessageId());
				}

				if (retrieveInitiated) {
					stall(Astro6ASkipCountSuite.SEARCH_STALL_TIME);
				} else {
					stall(Astro6ASkipCountSuite.CLEAR_TIMER);
				}

			}
		}
	}

	public void onGlobalSearchStop(GlobalSearchProvider globalSearchProvider,
			int status) {
		TestLog.info(suiteName + "onGlobalSearchStop : callback");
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

		if (gsResult != null) {
			/*
			 * TestLog.info(suiteName+"Is Collapsed: " +
			 * gsResult.isCollapsed());
			 * TestLog.info(suiteName+"Result Attributes: " +
			 * gsResult.getAttributes());
			 * TestLog.info(suiteName+"Relevency Score: " +
			 * gsResult.getRelevancyScore()); TestLog.info(suiteName+"Content: "
			 * + gsResult.getContent());
			 */
			Content content = gsResult.getContent();
			if ((content != null) && (gsResult.isCollapsed() != true)) {
				// TestLog.info(suiteName+"Content Source: " +
				// content.getSource());

				switch (content.getSource()) {
				case ContentSourceType.TYPE_BROADCAST:
					DVBEvent dvbEvent = (DVBEvent) content;

					TestLog
							.info(suiteName + "Name: "
									+ dvbEvent.getEventName());
					TestLog.info(suiteName + "Rating: "
							+ dvbEvent.getEventRating());
					TestLog.info(suiteName + "Content: "
							+ dvbEvent.getEventContent());
					TestLog.info(suiteName + "Duration: "
							+ dvbEvent.getEventDuration());
					TestLog.info(suiteName + "Start Time: "
							+ dvbEvent.getEventStartTime());
					TestLog
							.info("Thumbnail URL: "
									+ dvbEvent.getThumbnailURL());
					TestLog.info(suiteName + "Star Rating: "
							+ dvbEvent.getStarRating());
					TestLog.info(suiteName + "Year Of Release: "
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
							TestLog.info(suiteName + "NULL dvbLocator");
						}
					} catch (InvalidLocatorException e) {
						TestLog
								.info("InvalidLocatorException is thrown while retrieving the svcLoc");

					}
					break;

				case ContentSourceType.TYPE_RECORDED:
					XTVEvent xtvEvent = (XTVEvent) content;
					TestLog.info(suiteName + " SUITE XTV EVENT NAME: "
							+ xtvEvent.getName());
					/*
					 * TestLog.info(suiteName+"Rating: " +
					 * xtvEvent.getEventRating());
					 * TestLog.info(suiteName+"EventContent Type : " +
					 * xtvEvent.getEventContent());
					 * TestLog.info(suiteName+"Duration: " +
					 * xtvEvent.getEventDuration());
					 * TestLog.info(suiteName+"Start Time: " +
					 * xtvEvent.getEventStartTime()); TestLog
					 * .info("Thumbnail URL: " + xtvEvent.getThumbnailURL());
					 * TestLog.info(suiteName+"Star Rating: " +
					 * xtvEvent.getStarRating());
					 * TestLog.info(suiteName+"Year Of Release: " +
					 * xtvEvent.getYearOfRelease()); xtvLoc = (XTVEventLocator)
					 * xtvEvent.getEventLocator(); if (xtvLoc != null) {
					 * TestLog.info(suiteName+"XTV Prog Id: " +
					 * xtvLoc.getXTVEventId()); } else {
					 * TestLog.info(suiteName+"NULL xtvLocator"); } try {
					 * TestLog.info(suiteName+"Event Viewed Status: " +
					 * xtvEvent.getEventViewedStatus()); } catch
					 * (BookingException e) {
					 * TestLog.info(suiteName+"BookingException: " +
					 * e.getMessage()); }
					 * TestLog.info(suiteName+"Event Booking Time: " +
					 * xtvEvent.getEventBookingTime());
					 */
					break;

				case ContentSourceType.TYPE_PDL:
				case ContentSourceType.TYPE_VOD:
				case ContentSourceType.TYPE_RESTART_TV:
				case ContentSourceType.TYPE_CATCHUP_TV:
					IPEvent ipEvent = (IPEvent) content;
					String progIdStr = new String(Integer.toHexString(ipEvent
							.getEventProgramID()));
					/*
					 * TestLog.info(suiteName+"ProgId{in String}: " +
					 * progIdStr);
					 */
					TestLog.info(suiteName + " SUITE VOD EVENT NAME: "
							+ ipEvent.getEventName());
					/*
					 * TestLog .info("AssetGroupId: " +
					 * ipEvent.getGroupProgramID());
					 *//*
						 * TestLog .info("AssetDuration: " +
						 * ipEvent.getEventDuration());
						 * TestLog.info(suiteName+"AssetRating: " +
						 * ipEvent.getEventRating());
						 * TestLog.info(suiteName+"AssetStartTime: " +
						 * ipEvent.getEventStartTime());
						 * TestLog.info(suiteName+"AssetCatalogueId: " +
						 * ipEvent.getEventCatalogID());
						 */
					/*
					 * TestLog.info(suiteName+"Astro6ASkipCountSuite Thumbnail URL: "
					 * + ipEvent.getThumbnailURL());
					 */
					/*
					 * TestLog.info(suiteName+"Star Rating: " +
					 * ipEvent.getStarRating());
					 * TestLog.info(suiteName+"Year Of Release: " +
					 * ipEvent.getYearOfRelease());
					 */

					break;

				case ContentSourceType.TYPE_GROUP:
					GroupContent grpContent = (GroupContent) content;
					TestLog.info(suiteName + "Group locator: "
							+ grpContent.getLocator());
					TestLog.info(suiteName + "Parent Locator: "
							+ grpContent.getParentLocator());
					TestLog.info(suiteName + "Title: " + grpContent.getTitle());
					TestLog.info(suiteName + "GroupType: "
							+ grpContent.getType());
					TestLog.info(suiteName + "ContentBits: "
							+ grpContent.getContentBits());
					TestLog.info(suiteName + "StarRating: "
							+ grpContent.getStarRating());
					TestLog.info(suiteName + "ParentalRating: "
							+ grpContent.getParentalRating());
					TestLog.info(suiteName + "SeasonNumber: "
							+ grpContent.getSeasonNumber());
					TestLog.info(suiteName + "NumberOfMembers: "
							+ grpContent.getNumberOfMembers());
					TestLog.info(suiteName + "Thumbnail URL: "
							+ grpContent.getThumbnailURL());
					TestLog.info(suiteName + "Year Of Release: "
							+ grpContent.getYearOfRelease());
					break;

				default:
					TestLog.info(suiteName + "Invalid content source type");
					break;
				}

			}
		} else {
			TestLog.info(suiteName + "NULL SearchResultItem");
		}
	}

}

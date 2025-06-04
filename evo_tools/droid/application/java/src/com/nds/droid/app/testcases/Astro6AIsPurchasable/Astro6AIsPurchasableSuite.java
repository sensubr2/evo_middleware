package com.nds.droid.app.testcases.Astro6AIsPurchasable;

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
import com.nds.epg.si.event.EventLocator;
import com.nds.epg.si.event.GroupContent;
import com.nds.epg.si.service.DVBServiceLocator;
import com.nds.epg.xtvsi.BookingException;
import com.nds.epg.xtvsi.IPEvent;
import com.nds.epg.xtvsi.XTVEvent;
import com.nds.epg.xtvsi.XTVEventLocator;

/* PRE_REQUEST : AT LEAST ONE ASSET SHOULD AVAILBE IN HEAD END WHICH OFFER GOT EXPIRES AND SAME ASSET NAME  SHOULD BE USED AS SEARCH STRING TO RUN ISPURCHASABLE TEST CASES*/
public class Astro6AIsPurchasableSuite extends Suite implements
		GlobalSearchListener,TimerListener {

	/*
	 * Wait period for search test cases to perform certain operations.
	 */
	public static final int SEARCH_STALL_TIME = 1 * 60 * 1000;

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

	public static final int STALL_TIME = 2 * 60 * 1000;
	
	public static int TIMER_WAIT_TIME = 10 * 1000;
	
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
	 * The guard time in milliSeconds
	 */
	public static final int GUARD_DURATION = 300 * 1000;

	/*
	 * to clear timer
	 */

	public static final int CLEAR_TIMER = 0;

	/*
	 * The retrieval page size
	 */
	public static final int PAGE_SIZE = 5;

	public static GlobalSearchResultList purchasableAssets;

	public static GlobalSearchResultList allAssets;

	private static String testSuite = "Astro6AIsPurchasableSuite ";

	private GlobalSearchFilter gsFilter = null;

	private SortCriteria sortCriteria = null;

	private GlobalSearchProvider gsProvider = null;

	private GlobalSearchManager gsManager = null;

	private GlobalSearchResultList gsResult = null;

	private SearchResultItem gsResultsOne = null;

	private String testCaseName = "Astro6AIsPurchasableSuite ";

	private int sourceOfResults;

	private boolean status;

	private boolean retrieveInitiated;

	private boolean locatorGot;

	public static EventLocator locator;
	
	private TimerManager timerManager;
	private IPDiagnostics ipDiagnostics;
	private int connectionStatus;
	private boolean ipAcquired;
	private int acqCount;


	/**
	 * 
	 * Search String should be name of the asset which offer got expire but it
	 * is still in CMDC server
	 * 
	 * */
	public static String searchString = "-> DROID_CI_1";
	public static String searchStringExpired = "-> DROID_CI_3";
	public static String searchStringNonExpired = "-> DROID_CI_1";
	public void init(TestCaseParam param) {

		TestLog.info(testSuite + "init() started ");
		timerManager = new TimerManager();
		try {
			timerManager.registerTimerListener(this);
			timerManager.setWaitTime(TIMER_WAIT_TIME);
			stall(STALL_TIME);
		} catch (InvalidParameterException e1) {
			TestLog.info(testSuite + " InvalidParameterException: "
					+ e1.getMessageId());
		}
		TestLog.info(testSuite + "init() end");
	
	}

	public void unInit() {

	}
	
	public void initiateGSA(){
		try {
			TestLog.info(testCaseName + "initiateGSA started");
			gsFilter = GlobalSearchFilter.getGlobalSearchFilter();
			gsFilter.setSearchField(SearchFields.TITLE);
			gsFilter.setSearchString(searchString);
			gsFilter.setSource(SourceType.VOD);
			sortCriteria = new SortCriteria();
			sortCriteria.setOrder(SortCriteria.SORT_ORDER_ASCENDING);
			sortCriteria.setType(SortCriteria.SORT_TYPE_TITLE);

			gsManager = GlobalSearchManager.getInstance();
			gsProvider = gsManager.getGlobalSearchProvider(gsFilter,
					sortCriteria, this);
			status = true;
			TestLog.info(testCaseName + "GSA START");

		} catch (Exception e) {
			TestLog.info(testCaseName + "Exception raised in init()");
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
						.debug("GlobalSearchException  raised: While search start "
								+ e.getMessageId());
				status = false;
			}
		}

		/* Start the timer only if the status == true. */
		if (status == true)
			stall(Astro6AIsPurchasableSuite.SEARCH_STALL_TIME);

		TestLog.info(testCaseName + "initiateGSA ended");	
	}

	
	public void waitTimeComplete() {
		try {
			ipDiagnostics = IPManager.getInstance().getIPDiagnostics();
			connectionStatus = ipDiagnostics.getIPConnectionStatus();
			TestLog.info("waitTimeComplete(): connectionStatus: "
					+ connectionStatus);

			if (connectionStatus == IPDiagnostics.IP_STATUS_SUCCESS) {
				ipAcquired = true;
				TestLog
						.info(testSuite + " waitTimeComplete(): connectionStatus IPAcquired");
			}
		} catch (IPException e) {
			TestLog
					.info(testSuite + " :waitTimeComplete():IPException thrown === ");
			e.printStackTrace();
		}

		/**
		 * if ipAcquired == true<br>
		 * start GSA search<br>
		 * */
		if (ipAcquired == true) {
			TestLog.info(testSuite + " start GSA search ");
			initiateGSA();
		} else if (acqCount <= 10) {
			stall(STALL_TIME);
			timerManager.setWaitTime(TIMER_WAIT_TIME);
			acqCount++;
		}	
		
	}

	public void onGlobalSearchClose(GlobalSearchProvider globalSearchProvider,
			int status) {
		TestLog.info(testCaseName + "onGlobalSearchClose : callback");
		stall(0);
	}

	public void onGlobalSearchError(GlobalSearchProvider globalSearchProvider,
			int status) {
		TestLog.info(testCaseName + "onGlobalSearchError : callback: status: "
				+ status);

		stall(0);
	}

	public void onGlobalSearchExpand(GlobalSearchProvider globalSearchProvider,
			int status) {
		TestLog.info(testCaseName + "onGlobalSearchExpand : callback");
		stall(0);
	}

	public void onGlobalSearchRetrieval(
			GlobalSearchProvider globalSearchProvider, int status) {

		TestLog.info(testCaseName + "onGlobalSearchRetrieval : sucess "
				+ status);
		try {
			gsResult = globalSearchProvider.getSearchResultList();

		} catch (GlobalSearchException e) {
			TestLog.info(testCaseName
					+ "GlobalSearchException : while getting results"
					+ e.getMessageId());

		}

		if (gsResult != null && gsResult.size() > 0) {
			TestLog.info(testCaseName + " Result list  " + gsResult.size());
			for (int i = 0; i < gsResult.size(); i++) {

				gsResultsOne = (SearchResultItem) gsResult.elementAt(i);
				TestLog.info(testCaseName + "CurrentIndex: "
						+ gsResult.getCurrentIndex());
				Astro6AIsPurchasableSuite.printGlobalSearchResult(gsResultsOne);

				if (locatorGot == false) {

					Content content = gsResultsOne.getContent();
					IPEvent ipEvent = (IPEvent) content;
					String title = ipEvent.getEventName();
					if (title.equals("DROID_CI_1")) {
						locator = ipEvent.getEventLocator();
						locatorGot = true;
					}

					TestLog.info(testSuite + " GOT Locator " + locator);

				}

				sourceOfResults = gsResultsOne.getContent().getSource();
				TestLog.info(testCaseName + "sourceOfResults: "
						+ sourceOfResults);

			

			}
		}
		/* Got the retrieve success notification. Stop the timer. */

		try {

			globalSearchProvider.dispose();
			stall(SEARCH_STALL_TIME);
		} catch (GlobalSearchException e) {
			e.printStackTrace();
		}

	}

	public void onGlobalSearchStart(GlobalSearchProvider globalSearchProvider,
			int status) {

		TestLog.info(testCaseName + "onGlobalSearchStart : callback");
		if (status == SearchStatus.IN_PROGRESS) {
			TestLog.info(testCaseName + "SEARCH IN_PROGRESS");

		}
		if (status == SearchStatus.INITIATED) {
			TestLog.info(testCaseName + "SEARCH  INITIATED");

		}
		if (status == SearchStatus.COMPLETED) {
			TestLog.info(testCaseName + "SEARCH COMPLETED");

		}
		if (((status == SearchStatus.IN_PROGRESS) || (status == SearchStatus.COMPLETED))
				&& (retrieveInitiated == false)) {
			/* Retrieve first page. */
			if (globalSearchProvider != null) {
				try {
					int totalResultCount = globalSearchProvider
							.getResultCount();
					TestLog
							.info("Astro6AIsPurchasableSuite: getPage() totalResultCount is :  "
									+ totalResultCount);

					RetrievalConfig retrievalConfig = new RetrievalConfig();

					retrievalConfig.setDirection(RetrievalDirection.FIRST_PAGE);

					retrievalConfig.setSize(5);

					globalSearchProvider.retrievePage(retrievalConfig);
					retrieveInitiated = true;
					TestLog.info(testCaseName
							+ "Astro6AIsPurchasableSuite : retrive sucess "
							+ retrieveInitiated);
				} catch (GlobalSearchException e) {
					TestLog
							.info("Astro6AIsPurchasableSuite: GlobalSearchException : while retrive page   "
									+ e.getMessageId());
				}

				if (retrieveInitiated) {
					stall(Astro6AIsPurchasableSuite.SEARCH_STALL_TIME);
				} else {
					stall(Astro6AIsPurchasableSuite.CLEAR_TIMER);
				}

			}
		}
	}

	public void onGlobalSearchStop(GlobalSearchProvider globalSearchProvider,
			int status) {
		TestLog.info(testCaseName + "onGlobalSearchStop : callback");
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

		TestLog.info(testSuite + "  printGlobalSearchResult ");
		if (gsResult != null) {
			/*
			 * TestLog.info(testSuite+"Is Collapsed: " +
			 * gsResult.isCollapsed());
			 * TestLog.info(testSuite+"Result Attributes: " +
			 * gsResult.getAttributes());
			 * TestLog.info(testSuite+"Relevency Score: " +
			 * gsResult.getRelevancyScore()); TestLog.info(testSuite+"Content: "
			 * + gsResult.getContent());
			 */
			Content content = gsResult.getContent();
			if ((content != null) && (gsResult.isCollapsed() != true)) {
				TestLog.info(testSuite + "Content Source: "
						+ content.getSource());

				switch (content.getSource()) {
				case ContentSourceType.TYPE_BROADCAST:
					DVBEvent dvbEvent = (DVBEvent) content;

					TestLog
							.info(testSuite + "Name: "
									+ dvbEvent.getEventName());
					TestLog.info(testSuite + "Rating: "
							+ dvbEvent.getEventRating());
					TestLog.info(testSuite + "Content: "
							+ dvbEvent.getEventContent());
					TestLog.info(testSuite + "Duration: "
							+ dvbEvent.getEventDuration());
					TestLog.info(testSuite + "Start Time: "
							+ dvbEvent.getEventStartTime());
					TestLog
							.info("Thumbnail URL: "
									+ dvbEvent.getThumbnailURL());
					TestLog.info(testSuite + "Star Rating: "
							+ dvbEvent.getStarRating());
					TestLog.info(testSuite + "Year Of Release: "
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
							TestLog.info(testSuite + "NULL dvbLocator");
						}
					} catch (InvalidLocatorException e) {
						TestLog
								.info("InvalidLocatorException is thrown while retrieving the svcLoc");

					}
					break;

				case ContentSourceType.TYPE_RECORDED:
					XTVEvent xtvEvent = (XTVEvent) content;
					TestLog.info(testSuite + "Name: " + xtvEvent.getName());
					TestLog.info(testSuite + "Rating: "
							+ xtvEvent.getEventRating());
					System.out
							.println("Content: " + xtvEvent.getEventContent());
					TestLog.info(testSuite + "Duration: "
							+ xtvEvent.getEventDuration());
					TestLog.info(testSuite + "Start Time: "
							+ xtvEvent.getEventStartTime());
					TestLog
							.info("Thumbnail URL: "
									+ xtvEvent.getThumbnailURL());
					TestLog.info(testSuite + "Star Rating: "
							+ xtvEvent.getStarRating());
					TestLog.info(testSuite + "Year Of Release: "
							+ xtvEvent.getYearOfRelease());
					xtvLoc = (XTVEventLocator) xtvEvent.getEventLocator();
					if (xtvLoc != null) {
						TestLog.info(testSuite + "XTV Prog Id: "
								+ xtvLoc.getXTVEventId());
					} else {
						TestLog.info(testSuite + "NULL xtvLocator");
					}
					try {
						TestLog.info(testSuite + "Event Viewed Status: "
								+ xtvEvent.getEventViewedStatus());
					} catch (BookingException e) {
						TestLog.info(testSuite + "BookingException: "
								+ e.getMessage());
					}
					TestLog.info(testSuite + "Event Booking Time: "
							+ xtvEvent.getEventBookingTime());
					break;

				case ContentSourceType.TYPE_PDL:
				case ContentSourceType.TYPE_VOD:
				case ContentSourceType.TYPE_RESTART_TV:
				case ContentSourceType.TYPE_CATCHUP_TV:
					IPEvent ipEvent = (IPEvent) content;
					String progIdStr = new String(Integer.toHexString(ipEvent
							.getEventProgramID()));
					/*
					 * TestLog.info(testSuite+"ProgId{in String}: " +
					 * progIdStr);
					 */
					TestLog.info(testSuite + "  AssetTitle: "
							+ ipEvent.getEventName());

					/*
					 * TestLog .info("AssetGroupId: " +
					 * ipEvent.getGroupProgramID());
					 *//*
						 * TestLog .info("AssetDuration: " +
						 * ipEvent.getEventDuration());
						 * TestLog.info(testSuite+"AssetRating: " +
						 * ipEvent.getEventRating());
						 * TestLog.info(testSuite+"AssetStartTime: " +
						 * ipEvent.getEventStartTime());
						 * TestLog.info(testSuite+"AssetCatalogueId: " +
						 * ipEvent.getEventCatalogID());
						 */
					/*
					 * TestLog.info(testSuite+" Thumbnail URL: " +
					 * ipEvent.getThumbnailURL());
					 */
					/*
					 * TestLog.info(testSuite+"Star Rating: " +
					 * ipEvent.getStarRating());
					 * TestLog.info(testSuite+"Year Of Release: " +
					 * ipEvent.getYearOfRelease());
					 */

					break;

				case ContentSourceType.TYPE_GROUP:
					GroupContent grpContent = (GroupContent) content;
					TestLog.info(testSuite + "Group locator: "
							+ grpContent.getLocator());
					TestLog.info(testSuite + "Parent Locator: "
							+ grpContent.getParentLocator());
					TestLog.info(testSuite + "Title: " + grpContent.getTitle());
					TestLog.info(testSuite + "GroupType: "
							+ grpContent.getType());
					TestLog.info(testSuite + "ContentBits: "
							+ grpContent.getContentBits());
					TestLog.info(testSuite + "StarRating: "
							+ grpContent.getStarRating());
					TestLog.info(testSuite + "ParentalRating: "
							+ grpContent.getParentalRating());
					TestLog.info(testSuite + "SeasonNumber: "
							+ grpContent.getSeasonNumber());
					TestLog.info(testSuite + "NumberOfMembers: "
							+ grpContent.getNumberOfMembers());
					TestLog.info(testSuite + "Thumbnail URL: "
							+ grpContent.getThumbnailURL());
					TestLog.info(testSuite + "Year Of Release: "
							+ grpContent.getYearOfRelease());
					break;

				default:
					TestLog.info(testSuite + "Invalid content source type");
					break;
				}

			}
		} else {
			TestLog.info(testSuite + "NULL SearchResultItem");
		}
	}


}

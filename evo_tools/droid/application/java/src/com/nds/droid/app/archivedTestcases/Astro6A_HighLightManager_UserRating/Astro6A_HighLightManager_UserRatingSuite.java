package com.nds.droid.app.testcases.Astro6A_HighLightManager_UserRating;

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
import com.nds.epg.appbase.InvalidParameterException;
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
import com.nds.epg.si.event.Event;
import com.nds.epg.si.event.EventLocator;
import com.nds.epg.xtvsi.IPEvent;

/* Test Suite generates event locator for source type VOD*/
public class Astro6A_HighLightManager_UserRatingSuite extends Suite implements
		GlobalSearchListener,TimerListener {

	private GlobalSearchFilter gsFilter;
	private GlobalSearchManager gsManager;
	private GlobalSearchProvider gsProvider;
	private SortCriteria sortCriteria;
	private SearchResultItem gsResultsOne;
	private Content content;
	GlobalSearchResultList gsResult;
	public static EventLocator eventLocator;
	private boolean locatorGot;
	private boolean retrieveInitiated;
	private int waitTime = 60 * 1000;
	
	
	public static final int STALL_TIME = 2 * 60 * 1000;
	
	public static int TIMER_WAIT_TIME = 10 * 1000;
	
	private static String suiteName = "Astro6A_HighLightManager_UserRatingSuite ";
	
	private TimerManager timerManager;
	private IPDiagnostics ipDiagnostics;
	private int connectionStatus;
	private boolean ipAcquired;
	private int acqCount;

	public void init(TestCaseParam param) {

		TestLog.info( "init() started ");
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
		TestLog.debug("suite unInit start ");
		gsProvider = null;
		gsFilter = null;
		TestLog.debug("suite unInit end ");
	}
	
	public void initiateGSA(){
		TestLog.info("initiateGSA() start");
		gsFilter = GlobalSearchFilter.getGlobalSearchFilter();
		gsFilter.setSource(SourceType.VOD);
		gsFilter.setSearchString("GoodForNothingnew_movie");
		sortCriteria = new SortCriteria();
		sortCriteria.setOrder(SortCriteria.SORT_ORDER_ASCENDING);
		sortCriteria.setType(SortCriteria.SORT_TYPE_TITLE);
		gsManager = GlobalSearchManager.getInstance();
		gsProvider = gsManager.getGlobalSearchProvider(gsFilter, sortCriteria,
				this);
		try {
			gsProvider.startSearch();
			/* wait for Search start callback notifications */
			stall(waitTime); /* 60 seconds */
			TestLog.info("start search ");
		} catch (GlobalSearchException e) {
			TestLog.info("GlobalSearchException  raised: While search start "
					+ e.getMessageId());
		}
		TestLog.info("initiateGSA() end");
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
			initiateGSA();
		} else if (acqCount <= 10) {
			stall(STALL_TIME);
			timerManager.setWaitTime(TIMER_WAIT_TIME);
			acqCount++;
		}
	}

	public void onGlobalSearchClose(GlobalSearchProvider globalSearchProvider,
			int status) {
		TestLog.debug("GSA closed " + status);

	}

	public void onGlobalSearchError(GlobalSearchProvider globalSearchProvider,
			int status) {
		TestLog.debug("GSA error " + status);
		stall(0);
	}

	public void onGlobalSearchExpand(GlobalSearchProvider globalSearchProvider,
			int status) {
		TestLog.debug("GSA expand");
	}

	public void onGlobalSearchRetrieval(
			GlobalSearchProvider globalSearchProvider, int status) {
		boolean vodResult;
		try {
			gsResult = globalSearchProvider.getSearchResultList();
			vodResult = true;
		} catch (GlobalSearchException e) {
			TestLog.info("GlobalSearchException : while getting results"
					+ e.getMessageId());
			vodResult = false;
		}
		if (vodResult) {
			for (int i = 0; i < gsResult.size(); i++) {
				gsResultsOne = (SearchResultItem) gsResult.elementAt(i);
				Event event = null;
				content = gsResultsOne.getContent();
				TestLog.info("CurrentIndex: " + gsResult.getCurrentIndex());
				if (content.getSource() == ContentSourceType.TYPE_VOD) {
					TestLog.debug("Current content is VOD");
					event = (IPEvent) content;
					TestLog.debug("Current VOD event obtained Name "
							+ event.getEventName());
					TestLog.debug("Current VOD event obtained Desc "
							+ event.getSource());
					if (locatorGot == false) {
						TestLog.debug("Current VOD eventlocator ");
						eventLocator = event.getEventLocator();
						TestLog.debug("Current VOD eventlocator GOT :"
								+ eventLocator + " Type  "
								+ eventLocator.getType());
						locatorGot = true;
						stall(0);
					}

				}
			}
		}

		/* Dispose the search session */
		try {
			gsProvider.dispose();
			stall(waitTime);
		} catch (GlobalSearchException e) {
			TestLog.info("GlobalSearchException raised: while search dispose"
					+ e.getMessageId());
		}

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
					/* wait to obtain results from result set */
					stall(waitTime);/* 60 seconds */

				} catch (GlobalSearchException e) {
					TestLog
							.info("onGlobalSearchStart: GlobalSearchException : while retrive page   "
									+ e.getMessageId());
				}
			} else {
				TestLog
						.info("onGlobalSearchStart :Globlas search provider is null");
			}
		} else {
			TestLog.debug("Status = " + status);
		}
	}

	public void onGlobalSearchStop(GlobalSearchProvider globalSearchProvider,
			int status) {
		TestLog.debug("GSA stopped");

	}

}
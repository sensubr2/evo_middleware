package com.nds.droid.app.testcases.MrdvrAggregateListing;

import com.nds.core.content.Content;
import com.nds.core.content.ContentOriginType;
import com.nds.core.content.ContentSourceType;
import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;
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

public class Mrdvr_AGG_LIST_001_GSA extends TestCase {

	private static int STALL_GLOBAL_SEARCH = 10 * 60 * 1000;
	private static int STALL_CLEAR = 0;
	private static int STALL_SEARCH_RESULT_RETRIEVAL = 5 * 60 * 1000;
	private static int STALL_SEARCH_DISPOSE = 40 * 1000;
	private GlobalSearchListenerImpl globalSearchListener = new GlobalSearchListenerImpl();

	private GlobalSearchProvider globalSearchProvider = null;
	private boolean localEvent;
	private int totalCount = 0;
	private boolean homeNetworkEvent;
	private boolean isTestCasePassed = false;

	private int count;
	
	public boolean init	(String sequenceId, TestCaseParam param) {

		boolean isSearchStarted = false;
		GlobalSearchManager globalSearchManager = null;
		GlobalSearchFilter globalSearchFilter = null;
		SortCriteria sortCriteria = null;

		globalSearchManager = GlobalSearchManager.getInstance();
		globalSearchFilter = GlobalSearchFilter.getGlobalSearchFilter();

		globalSearchFilter.setSource(SourceType.RECORDED);

		sortCriteria = new SortCriteria();
		sortCriteria.setOrder(SortCriteria.SORT_ORDER_ASCENDING);
		sortCriteria.setType(SortCriteria.SORT_TYPE_TITLE);

		
		DVRFilter[] dvrFilters = new DVRFilter[1];

		DVRFilter dvrFilter1 = DVRFilter.getDVRFilter();

		TestLog.info("Mrdvr_GSAHelperClass : getGSDVRFilter() 0 ");

		dvrFilters[0] = dvrFilter1;
		dvrFilter1
				.setBookingType(ContentFilterConstants.CONTENT_BOOKING_TYPE_FILTER_EXPLICIT);
		dvrFilter1
				.setEventStatus(ContentFilterConstants.EVENT_STATUS_RECORDED_MASK);

		globalSearchFilter.setDVRFilters(dvrFilters);

		globalSearchProvider = globalSearchManager.getGlobalSearchProvider(
				globalSearchFilter, sortCriteria, globalSearchListener);
		try {
			globalSearchProvider.startSearch();
			isSearchStarted = true;
			stall(STALL_GLOBAL_SEARCH);
			TestLog.info("search start ");
		} catch (GlobalSearchException e) {
			TestLog
					.info("[Mrdvr_AGG_LIST_001_GSA][init()] GlobalSearchException : "
							+ e.getMessageId() + " : " + e.getMessage());
		}

		return isSearchStarted;
	}

	public void execute() {
		
		try {
			System.out.println("[Mrdvr_AGG_LIST_001_GSA][execute()] Dispose global search provider");
			globalSearchProvider.dispose();
			stall(STALL_SEARCH_DISPOSE);
		} catch (GlobalSearchException e) {
			TestLog
					.info("[Mrdvr_AGG_LIST_001_GSA][execute()] GlobalSearchException while dispose(): "
							+ e.getMessageId());
		}
	}

	public void unInit() {

		
		TestLog.info("[Mrdvr_AGG_LIST_001_GSA][unInit()] isTestCasePassed "+isTestCasePassed);
		TestLog.info("[Mrdvr_AGG_LIST_001_GSA][unInit()] homeNetworkEvent "+homeNetworkEvent);
		TestLog.info("[Mrdvr_AGG_LIST_001_GSA][unInit()] homeNetworkEvent "+localEvent);
		if (isTestCasePassed && homeNetworkEvent && localEvent) {
			setResult(PASS);
		} else {
			setResult(FAIL);
		}

		globalSearchProvider = null;

	}

	class GlobalSearchListenerImpl implements GlobalSearchListener {

		private boolean retrieveNextInitiated=false;
	

		

		public void onGlobalSearchClose(
				GlobalSearchProvider globalSearchProvider, int status) {
			TestLog
					.info("[GlobalSearchListenerImpl][onGlobalSearchClose()] Status : "
							+ status);
			stall(STALL_CLEAR);
		}

		public void onGlobalSearchError(
				GlobalSearchProvider globalSearchProvider, int status) {
			TestLog
					.info("[GlobalSearchListenerImpl][onGlobalSearchError()] Status : "
							+ status);
			stall(STALL_CLEAR);
		}

		public void onGlobalSearchExpand(
				GlobalSearchProvider globalSearchProvider, int status) {
			TestLog
					.info("[GlobalSearchListenerImpl][onGlobalSearchExpand()] Status : "
							+ status);
			stall(STALL_CLEAR);
		}

		public void onGlobalSearchRetrieval(
				GlobalSearchProvider globalSearchProvider, int status) {
			TestLog
					.info("[GlobalSearchListenerImpl][onGlobalSearchRetrieval()] Inside onGlobalSearchRetrieval()");

			GlobalSearchResultList globalSearchResultList = null;
			SearchResultItem searchResultItem = null;

			int index = 0;

			TestLog
					.info(" [GlobalSearchListenerImpl][onGlobalSearchRetrieval()] Status is "
							+ status);
			try {

				globalSearchResultList = globalSearchProvider
						.getSearchResultList();
			} catch (GlobalSearchException e) {
				TestLog
						.info("[GlobalSearchListenerImpl][onGlobalSearchRetrieval()]  GlobalSearchException : "
								+ e.getMessageId() + " : " + e.getMessage());
			}

			if (globalSearchResultList != null) {
				TestLog
						.info("[GlobalSearchListenerImpl][onGlobalSearchRetrieval()] Global search Result Size : "
								+ globalSearchResultList.size());

				for (index = 0; index < globalSearchResultList.size(); index++) {
					searchResultItem = (SearchResultItem) globalSearchResultList
							.elementAt(index);
					MrdvrAggregateListingSuite
							.printGlobalSearchResult(searchResultItem);

					if (searchResultItem != null) {
						Content content = searchResultItem.getContent();

						int orginType = content.getOrigin();
						if (orginType == ContentOriginType.LOCAL) {
							if (localEvent ==false) {
								localEvent = true;

							}
						}
						if (orginType == ContentOriginType.HOME_NETWORK) {
							if (homeNetworkEvent ==false) {
								homeNetworkEvent = true;

							}
						}
						
						boolean validateResult = MrdvrAggregateListingSuite
								.validateResult(searchResultItem,
										MrdvrAggregateListingSuite.INVALID);
						TestLog.info("validateResult " + validateResult);
						if (validateResult) {

							isTestCasePassed = true;
						} else {
							isTestCasePassed = false;
							TestLog.info("validateResult " + validateResult
									+ " -->validation fails");

							break;
						}
					}	
				}
				System.out
						.println("globalSearchProvider.getLastRetrievedStartIndex() "
								+ globalSearchProvider
										.getLastRetrievedStartIndex());
				TestLog.info("count" + count);
				TestLog.info("totalCount "+totalCount);
				TestLog.info("retrieveNextInitiated "+retrieveNextInitiated);
				if (index == globalSearchResultList.size() && count < totalCount) {
					count+= globalSearchResultList.size();
					RetrievalConfig retrievalConfig = new RetrievalConfig();
					retrievalConfig.setDirection(RetrievalDirection.NEXT_PAGE);
					retrievalConfig.setSize(Mrdvr_GSAHelperClass.PAGE_SIZE);
					try {
						globalSearchProvider.retrievePage(retrievalConfig);
						retrieveNextInitiated = true;
						TestLog.info("retrived next page");
					} catch (IllegalArgumentException e) {
						TestLog.info("IllegalArgumentException : while retriving next page");
					} catch (GlobalSearchException e) {
						TestLog.info("GlobalSearchException : while retriving next page"+e.getMessageId());
					}

				}
				if (retrieveNextInitiated == true) {
					stall(STALL_SEARCH_RESULT_RETRIEVAL);
					retrieveNextInitiated=false;
				} else
					stall(STALL_CLEAR);

			} else {
				isTestCasePassed = false;
			}

			TestLog
					.info("[GlobalSearchListenerImpl][onGlobalSearchRetrieval()] Exit from onGlobalSearchRetrieval()");
		}

		public void onGlobalSearchStart(
				GlobalSearchProvider globalSearchProvider, int status) {
			TestLog
					.info("[GlobalSearchListenerImpl][onGlobalSearchStart()] Inside onGlobalSearchStart()");

			boolean retrieveInitiated = false;
			RetrievalConfig retrievalConfig = null;

			TestLog
					.info(" [GlobalSearchListenerImpl][onGlobalSearchStart()] Status is "
							+ status);

			if (((status == SearchStatus.IN_PROGRESS) || (status == SearchStatus.COMPLETED))
					&& (retrieveInitiated == false)) {
				try {
					totalCount = globalSearchProvider.getResultCount();
					TestLog
							.info("[GlobalSearchListenerImpl][onGlobalSearchRetrieval()] Total Result Count : "
									+ totalCount);
					retrievalConfig = new RetrievalConfig();
					retrievalConfig.setDirection(RetrievalDirection.FIRST_PAGE);
					retrievalConfig.setSize(Mrdvr_GSAHelperClass.PAGE_SIZE);
					globalSearchProvider.retrievePage(retrievalConfig);
					
					retrieveInitiated = true;
					
				} catch (GlobalSearchException e) {
					TestLog
							.info("[GlobalSearchListenerImpl][onGlobalSearchStart()] GlobalSearchException : "
									+ e.getMessageId() + " : " + e.getMessage());
				}

				if (retrieveInitiated == true) {
					stall(STALL_SEARCH_RESULT_RETRIEVAL);
				} else {
					stall(STALL_CLEAR);
				}
			}
		}

		public void onGlobalSearchStop(
				GlobalSearchProvider globalSearchProvider, int status) {
			TestLog
					.info(" [GlobalSearchListenerImpl][onGlobalSearchStop()] Status is "
							+ status);
			stall(STALL_CLEAR);
		}
	}
}
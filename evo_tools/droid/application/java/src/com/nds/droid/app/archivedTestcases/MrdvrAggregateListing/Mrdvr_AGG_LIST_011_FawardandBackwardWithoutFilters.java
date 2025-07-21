package com.nds.droid.app.testcases.MrdvrAggregateListing;

import com.nds.core.content.Content;
import com.nds.core.content.ContentOriginType;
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

public class Mrdvr_AGG_LIST_011_FawardandBackwardWithoutFilters extends
		TestCase implements GlobalSearchListener {

	private static int STALL_GLOBAL_SEARCH = 15 * 60 * 1000;
	private static int STALL_CLEAR = 0;
	private static int STALL_SEARCH_RESULT_RETRIEVAL = 10 * 60 * 1000;
	private static int STALL_SEARCH_DISPOSE = 10 * 60 * 1000;
	private GlobalSearchProvider globalSearchProvider = null;

	private RetrievalConfig retrievalConfig = null;

	private int totalCount = 0;
	private int count = 0;
	private int PAGE_SIZE = 10;

	private int iterationCount = -1;

	private boolean retrieveInitiated = false;
	private boolean isForwardDirection = true;

	private boolean isTestCasePassed = false;
	private boolean isSearchStarted = false;
	private boolean localEvent;
	private boolean homeNetworkEvent;
	public boolean init(String sequenceId, TestCaseParam param) {

		GlobalSearchManager globalSearchManager = null;
		GlobalSearchFilter globalSearchFilter = null;
		SortCriteria sortCriteria = null;
		

		globalSearchManager = GlobalSearchManager.getInstance();
		globalSearchFilter = GlobalSearchFilter.getGlobalSearchFilter();

		globalSearchFilter.setSource(SourceType.RECORDED);

		sortCriteria = new SortCriteria();
		sortCriteria.setOrder(SortCriteria.SORT_ORDER_ASCENDING);
		sortCriteria.setType(SortCriteria.SORT_TYPE_TITLE);

		DVRFilter[] dvrFilters = new DVRFilter[2];

		TestLog
				.info("[Mrdvr_AGG_LIST_011_FawardandBackwardWithoutFilters][init()] Setting DVR filters ");
		dvrFilters[0]=DVRFilter.getDVRFilter();
		dvrFilters[1]=DVRFilter.getDVRFilter();
		dvrFilters[0]
				.setBookingType(ContentFilterConstants.CONTENT_BOOKING_TYPE_FILTER_EXPLICIT);
		dvrFilters[0]
				.setEventStatus(ContentFilterConstants.EVENT_STATUS_RECORDED_MASK);

		dvrFilters[1]
				.setBookingType(ContentFilterConstants.CONTENT_BOOKING_TYPE_FILTER_EXPLICIT);
		dvrFilters[1]
				.setEventStatus(ContentFilterConstants.EVENT_STATUS_PARTIAL_RECORDED_MASK);

		globalSearchFilter.setDVRFilters(dvrFilters);

		globalSearchProvider = globalSearchManager.getGlobalSearchProvider(
				globalSearchFilter, sortCriteria, this);
		try {
			globalSearchProvider.startSearch();
			isSearchStarted = true;
			stall(STALL_GLOBAL_SEARCH);
			TestLog.info("search start ");
		} catch (GlobalSearchException e) {
			TestLog
					.info("[Mrdvr_AGG_LIST_011_FawardandBackwardWithoutFilters][init()] GlobalSearchException : "
							+ e.getMessageId() + " : " + e.getMessage());
		}

		return isSearchStarted;
	}

	public void execute() {
		
		if(isSearchStarted){
		try {
			TestLog
					.info("[Mrdvr_AGG_LIST_011_FawardandBackwardWithoutFilters][execute()] Dispose global search provider");
			globalSearchProvider.dispose();
			stall(STALL_SEARCH_DISPOSE);
		} catch (GlobalSearchException e) {
			TestLog
					.info("[Mrdvr_AGG_LIST_011_FawardandBackwardWithoutFilters][execute()] GlobalSearchException while dispose(): "
							+ e.getMessageId());
		}
		}
		
	}

	public void unInit() {

		TestLog.info("[Mrdvr_AGG_LIST_011_FawardandBackwardWithoutFilters][unInit()] test case pass ? "
						+ isTestCasePassed);
		TestLog
		.info("[Mrdvr_AGG_LIST_011_FawardandBackwardWithoutFilters][unInit()] localEvents ? "
				+ localEvent);
		TestLog
		.info("[Mrdvr_AGG_LIST_011_FawardandBackwardWithoutFilters][unInit()] homeNetworkEvent? "
				+ homeNetworkEvent);
		if (isTestCasePassed && homeNetworkEvent && localEvent) {
			setResult(PASS);
		} else {
			setResult(FAIL);
		}
		globalSearchProvider = null;
		retrievalConfig = null;
		
		TestLog.info("Unint end");
	}

	public void onGlobalSearchClose(GlobalSearchProvider globalSearchProvider,
			int status) {
		TestLog
				.info("[Mrdvr_AGG_LIST_011_FawardandBackwardWithoutFilters][onGlobalSearchClose()] Status : "
						+ status);
		stall(STALL_CLEAR);
	}

	public void onGlobalSearchError(GlobalSearchProvider globalSearchProvider,
			int status) {
		TestLog
				.info("[Mrdvr_AGG_LIST_011_FawardandBackwardWithoutFilters][onGlobalSearchError()] Status : "
						+ status);
		stall(STALL_CLEAR);
	}

	public void onGlobalSearchExpand(GlobalSearchProvider globalSearchProvider,
			int status) {
		TestLog
				.info("[Mrdvr_AGG_LIST_011_FawardandBackwardWithoutFilters][onGlobalSearchExpand()] Status : "
						+ status);
		stall(STALL_CLEAR);
	}

	public void onGlobalSearchRetrieval(
			GlobalSearchProvider globalSearchProvider, int status) {
		TestLog
				.info("[Mrdvr_AGG_LIST_011_FawardandBackwardWithoutFilters][onGlobalSearchRetrieval()] Inside onGlobalSearchRetrieval()");
		
		GlobalSearchResultList globalSearchResultList = null;
		SearchResultItem searchResultItem = null;

		int index = 0;
		boolean retrieveInitiated = false;

		TestLog
				.info(" [Mrdvr_AGG_LIST_011_FawardandBackwardWithoutFilters][onGlobalSearchRetrieval()] Status is "
						+ status);
		try {

			globalSearchResultList = globalSearchProvider.getSearchResultList();
		} catch (GlobalSearchException e) {
			TestLog
					.info("[Mrdvr_AGG_LIST_011_FawardandBackwardWithoutFilters][onGlobalSearchRetrieval()]  GlobalSearchException : "
							+ e.getMessageId() + " : " + e.getMessage());
		}

		if (globalSearchResultList != null) {
			TestLog
					.info("[Mrdvr_AGG_LIST_011_FawardandBackwardWithoutFilters][onGlobalSearchRetrieval()] Global search Result Size : "
							+ globalSearchResultList.size());
		
			for (index = 0; index < globalSearchResultList.size(); index++) {
				searchResultItem = (SearchResultItem) globalSearchResultList
						.elementAt(index);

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
					MrdvrAggregateListingSuite
							.printGlobalSearchResult(searchResultItem);

					MrdvrAggregateListingSuite
							.printGlobalSearchResult(searchResultItem);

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
				} else {
					isTestCasePassed = false;
					break;
				}
			}

			TestLog
					.info("[Mrdvr_AGG_LIST_000_Forward_BackWard][onGlobalSearchRetrieval()] index "
							+ index);

			if (index == globalSearchResultList.size() && iterationCount < 3) {

				count += globalSearchResultList.size();

				TestLog
						.info("[Mrdvr_AGG_LIST_011_FawardandBackwardWithoutFilters][onGlobalSearchRetrieval()] Count : "
								+ count + " Forwarding : " + isForwardDirection);
		
				if (totalCount > count) {

					try {
						TestLog
								.info("[Mrdvr_AGG_LIST_011_FawardandBackwardWithoutFilters][onGlobalSearchRetrieval()] Getting next Page Results");
						System.out
								.println("[Mrdvr_AGG_LIST_011_FawardandBackwardWithoutFilters][onGlobalSearchRetrieval()] Getting next Page Results isForwardDirection: "
										+ isForwardDirection);

						if (isForwardDirection) {
							retrievalConfig
									.setDirection(RetrievalDirection.NEXT_PAGE);
						} else {
							retrievalConfig
									.setDirection(RetrievalDirection.PREVIOUS_PAGE);
						}

						retrievalConfig.setSize(PAGE_SIZE);
						globalSearchProvider.retrievePage(retrievalConfig);
						retrieveInitiated = true;
					} catch (GlobalSearchException e) {
						TestLog
								.info("[Mrdvr_AGG_LIST_011_FawardandBackwardWithoutFilters][onGlobalSearchRetrieval()] GlobalSearchException : "
										+ e.getMessageId()
										+ " : "
										+ e.getMessage());
					}

				} else {

					// count += globalSearchResultList.size();
					TestLog
							.info("[Mrdvr_AGG_LIST_000_Forward_BackWard][onGlobalSearchRetrieval()] Count after loop : "
									+ count);
					try {
						System.out
								.println("[Mrdvr_AGG_LIST_000_Forward_BackWard][onGlobalSearchRetrieval()] Count after loop TotalCount: "
										+ totalCount
										+ " Count : "
										+ count
										+ " isForwardDirection : "
										+ isForwardDirection);
						if (totalCount == count) {

							// if((totalCount == count) &&
							// (!isLastPageRetrieved)){

							if (isForwardDirection) {
								System.out
										.println("[Mrdvr_AGG_LIST_000_Forward_BackWard][onGlobalSearchRetrieval()] Count after loop TotalCount: "
												+ totalCount
												+ " Count : "
												+ count
												+ " isForwardDirection : "
												+ isForwardDirection
												+ " List Size : "
												+ globalSearchResultList.size());

								retrievalConfig
										.setDirection(RetrievalDirection.PREVIOUS_PAGE);
								count = globalSearchResultList.size();
								isForwardDirection = false;

								/*
								 * if(globalSearchResultList.size()==0){
								 * 
								 * 
								 * 
								 * retrievalConfig.setDirection(RetrievalDirection
								 * .PREVIOUS_PAGE); count =
								 * globalSearchResultList.size();
								 * isForwardDirection = false;
								 * 
								 * } else { TestLog.info(
								 * "[Mrdvr_AGG_LIST_000_Forward_BackWard][onGlobalSearchRetrieval()] Retriving extra next page"
								 * );
								 * retrievalConfig.setDirection(RetrievalDirection
								 * .NEXT_PAGE);
								 * 
								 * 
								 * }
								 */

							} else {

								count = 0;
								iterationCount += 1;
								isForwardDirection = true;

								System.out.println("Iteration Count : "
										+ iterationCount);
								retrievalConfig
										.setDirection(RetrievalDirection.FIRST_PAGE);
							}

							/*
							 * if(isForwardDirection){ TestLog.info(
							 * "[Mrdvr_AGG_LIST_000_Forward_BackWard][onGlobalSearchRetrieval()] Retrieving last Page with zero results"
							 * ); //isForwardDirection = false;
							 * retrievalConfig.setDirection
							 * (RetrievalDirection.NEXT_PAGE); } else { TestLog
							 * .info(
							 * "[Mrdvr_AGG_LIST_000_Forward_BackWard][onGlobalSearchRetrieval()] Retrieving First Page with zero results"
							 * ); //isForwardDirection = true;
							 * retrievalConfig.setDirection
							 * (RetrievalDirection.PREVIOUS_PAGE); }
							 */

						}/*
						 * else {
						 * 
						 * //count = 0; isLastPageRetrieved = false;
						 * 
						 * if(isForwardDirection){ isForwardDirection = false;
						 * retrievalConfig
						 * .setDirection(RetrievalDirection.PREVIOUS_PAGE); }
						 * else { isForwardDirection = true; iterationCount +=
						 * 1;
						 * System.out.println("Iteration Count : "+iterationCount
						 * );retrievalConfig.setDirection(RetrievalDirection.
						 * FIRST_PAGE); }
						 * 
						 * }
						 */

						retrievalConfig.setSize(PAGE_SIZE);
						globalSearchProvider.retrievePage(retrievalConfig);
						retrieveInitiated = true;

					} catch (GlobalSearchException e) {
						TestLog
								.info("[Mrdvr_AGG_LIST_011_FawardandBackwardWithoutFilters][onGlobalSearchRetrieval()] GlobalSearchException : "
										+ e.getMessageId()
										+ " : "
										+ e.getMessage());
					}

				}

				if (retrieveInitiated == true) {
					TestLog
							.info("[Mrdvr_AGG_LIST_011_FawardandBackwardWithoutFilters][onGlobalSearchRetrieval()] : Wait for result retrieval");
					stall(STALL_SEARCH_RESULT_RETRIEVAL);
				} else {
					stall(STALL_CLEAR);
				}

			}

		} else {
			isTestCasePassed = false;
		}

		TestLog
				.info("[Mrdvr_AGG_LIST_011_FawardandBackwardWithoutFilters][onGlobalSearchRetrieval()] Exit from onGlobalSearchRetrieval()");
	}

	public void onGlobalSearchStart(GlobalSearchProvider globalSearchProvider,
			int status) {
		TestLog
				.info("[Mrdvr_AGG_LIST_011_FawardandBackwardWithoutFilters][onGlobalSearchStart()] Inside onGlobalSearchStart()");

		TestLog
				.info(" [Mrdvr_AGG_LIST_011_FawardandBackwardWithoutFilters][onGlobalSearchStart()] Status is "
						+ status);
		iterationCount = 1;
		if (((status == SearchStatus.IN_PROGRESS) || (status == SearchStatus.COMPLETED))
				&& (retrieveInitiated == false)) {
			try {
				totalCount = globalSearchProvider.getResultCount();
				TestLog
						.info("[Mrdvr_AGG_LIST_011_FawardandBackwardWithoutFilters][onGlobalSearchRetrieval()] Total Result Count : "
								+ totalCount);
				System.out.println("Iteration Count : " + iterationCount);
				retrievalConfig = new RetrievalConfig();
				retrievalConfig.setDirection(RetrievalDirection.FIRST_PAGE);
				retrievalConfig.setSize(PAGE_SIZE);
				globalSearchProvider.retrievePage(retrievalConfig);
				retrieveInitiated = true;
			} catch (GlobalSearchException e) {
				TestLog
						.info("[Mrdvr_AGG_LIST_011_FawardandBackwardWithoutFilters][onGlobalSearchStart()] GlobalSearchException : "
								+ e.getMessageId() + " : " + e.getMessage());
			}

			if (retrieveInitiated == true) {
				stall(STALL_SEARCH_RESULT_RETRIEVAL);
			} else {
				stall(STALL_CLEAR);
			}
		}
	}

	public void onGlobalSearchStop(GlobalSearchProvider globalSearchProvider,
			int status) {
		TestLog
				.info(" [Mrdvr_AGG_LIST_011_FawardandBackwardWithoutFilters][onGlobalSearchStop()] Status is "
						+ status);
		stall(STALL_CLEAR);
	}
}
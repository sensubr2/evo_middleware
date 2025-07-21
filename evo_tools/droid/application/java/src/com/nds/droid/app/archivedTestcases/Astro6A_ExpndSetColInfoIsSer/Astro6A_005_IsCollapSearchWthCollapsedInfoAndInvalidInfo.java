/******************************************************************************************
 *  Copyright (c) 2009  :  Cisco Video Technologies Pvt. Ltd.
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in NDS Ltd. without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 ******************************************************************************************
 *
 *  Project Name            :  EPG Engine DROID
 *  Task/Module Name   		:  Astro6A_ExpndSetColInfoIsSer
 *  File Name               :  Astro6A_005_IsCollapSearchWthCollapsedInfoAndInvalidInfo.java
 *  Author                  :  Asif Kamal
 *
 *******************************************************************************************/

package com.nds.droid.app.testcases.Astro6A_ExpndSetColInfoIsSer;

import com.nds.core.content.ContentSourceType;
import com.nds.droid.app.helper.ParameterExtractor;
import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;
import com.nds.epg.appbase.ISO639Lang;
import com.nds.epg.globalsearch.CollapsedInfo;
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

/* searching for collapsed instance, then passing the collapsed info value retrieving from the 
 * collapsed instance, then again searching for the collapsed results and also verifying the API setCollapsedInfo passing null  */

public class Astro6A_005_IsCollapSearchWthCollapsedInfoAndInvalidInfo extends TestCase implements
		GlobalSearchListener {
	private String testCaseName = "Astro6A_005_IsCollapSearchWthCollapsedInfoAndInvalidInfo";
	private TestCaseParam tcp;
	private GlobalSearchFilter gsFilter = null;
	private SortCriteria sortCriteria = null;
	private GlobalSearchProvider gsProvider = null;
	private GlobalSearchManager gsManager = null;
	private RetrievalConfig retrievalConfig = null;
	private GlobalSearchResultList gsResult = null;
	private CollapsedInfo collapsedInfo = null;
	private SearchResultItem gsResultOne = null;
	private Event event;
	private String colID = null;
	private String colTitle = null;
	private boolean status = true;
	private boolean nextPage = true;
	private boolean result = false;
	private boolean toExpandResult = false;
	private boolean startSearchMask = true;
	private int colInfo = 0;
	private final int VALID_COLINFO = 1;
	private final int NULL_VALUE = 2;
	private static int matchResult;
	private static int totalResultCount;

	public boolean init(String sequenceId, TestCaseParam param) {
		TestLog.info(testCaseName +" Init started");
		tcp = param;
		colInfo = ParameterExtractor.getIntParamValue(tcp, "colInfo");
		TestLog
		.info("Set collapsed info is ::::  " + colInfo);
		
		gsFilter = GlobalSearchFilter.getGlobalSearchFilter();
		gsFilter
			.setMaxResults(GlobalSearchFilter.DEFAULT_MAX_GLOBAL_SEARCH_RESULTS);
		TestLog
		.info("max set result is ::::  " + gsFilter.getMaxResults());
		gsFilter.setSource(SourceType.VOD);
		gsFilter.setSearchLanguage(ISO639Lang.English);
		gsFilter.collapseResults(true);

		sortCriteria = new SortCriteria();
		sortCriteria.setOrder(SortCriteria.SORT_ORDER_ASCENDING);
		sortCriteria.setType(SortCriteria.SORT_TYPE_TITLE);

		gsManager = GlobalSearchManager.getInstance();
		gsProvider = gsManager.getGlobalSearchProvider(gsFilter, sortCriteria, this);
		try {
			/* calling this method to start the search */
			gsProvider.startSearch();
			stall(Astro6A_ExpndSetColInfoIsSerSuite.SEARCH_STALL_TIME);
		} catch (GlobalSearchException e) {
			status = false;
			TestLog.info("Exception raised in startSearch.");
		} catch (NullPointerException e) {
			TestLog.info("NullPointerException ::::  " + e.getMessage());
			status = false;
		}	
		TestLog.info(testCaseName +" Init ends");
		return status;
	}

	public void execute() {
		TestLog.info(testCaseName +" execute started");
		try {
			/*
			 * calling this method to destroy all the sessions and to release
			 * all the resources
			 */
			gsProvider.dispose();
			TestLog
			.info("execute : calling dispose() for freeing the resources");
			stall(Astro6A_ExpndSetColInfoIsSerSuite.SEARCH_STALL_TIME);
		} catch (GlobalSearchException e) {
			TestLog.info("GlobalSearchException raised: while search dispose"
					+ e.getMessageId());
		} catch (NullPointerException e) {
			TestLog.info("NullPointerException ::::  " + e.getMessage());
		}	
		TestLog.info(testCaseName +" execute ends");
	}

	public void unInit() {
		TestLog.info(testCaseName +" unInit started");
		if (result) {
			setResult(PASS);
		} else {
			setResult(FAIL);
		}
		tcp = null;
		gsFilter = null;
		sortCriteria = null;
		gsProvider = null;
		gsManager = null;
		retrievalConfig = null;
		gsResult = null;
		gsResultOne = null;
		collapsedInfo = null;
		event = null;
		colID = null;
		colTitle = null;
		matchResult = 0;
		System.gc();
		TestLog.info(testCaseName +" unInit ends");
	}

	public void onGlobalSearchClose(GlobalSearchProvider globalSearchProvider, 
			int status) {
		TestLog.info("onGlobalSearchClose : callback entering" + status);
		stall(Astro6A_ExpndSetColInfoIsSerSuite.ZERO_WAIT_TIME);
		TestLog.info("onGlobalSearchClose : callback leaving" + status);
	}

	public void onGlobalSearchError(GlobalSearchProvider globalSearchProvider,
			int status) {
		TestLog.info("onGlobalSearchError : callback entering" + status);
		if (status == SearchStatus.FAILED) {
			TestLog.info("onGlobalSearchError : callback searching failed");
		} else if (status == SearchStatus.RETRIEVAL_FAILED) {
			TestLog.info("onGlobalSearchError : callback retrieval failed");
		} else if (status == SearchStatus.DISPOSE_FAILED) {
			TestLog.info("onGlobalSearchError : callback dispose failed");
		}
		TestLog.info("onGlobalSearchError : callback Leaving");
		stall(Astro6A_ExpndSetColInfoIsSerSuite.ZERO_WAIT_TIME);
	}

	public void onGlobalSearchExpand(GlobalSearchProvider globalSearchProvider,
			int status) {
	}

	public void onGlobalSearchRetrieval(
			GlobalSearchProvider globalSearchProvider, int status) {
		TestLog.info("onGlobalSearchRetrieval : callback entering : " + status);
		if (status == SearchStatus.RETRIEVAL_SUCCESS) {
			try {
				gsResult = globalSearchProvider.getSearchResultList();
				if(gsResult != null
						&& gsResult.size() > Astro6A_ExpndSetColInfoIsSerSuite.ZERO_VALUE) {
				TestLog.info("onGlobalSearchRetrieval : serchResultList : "
						+ gsResult.size());
				for (int i = 0; i < gsResult.size(); i++) {
					gsResultOne = (SearchResultItem) gsResult.elementAt(i);
					TestLog.info("onGlobalSearchRetrieval : SearchResultItem : ");
					
					if (gsResultOne.isCollapsed()) {
						nextPage = false;
						TestLog
							.info("onGlobalSearchRetrieval : SearchResultItem is collapsed type. ");
						collapsedInfo = gsResultOne.getCollapsedInfo();
						colID = collapsedInfo.getCollapseId();
						colTitle = collapsedInfo.getCollapsedTitle();
						
						TestLog.info("onGlobalSearchRetrieval : callback"
								+ colID);
						TestLog.info("onGlobalSearchRetrieval : callback"
								+ colTitle);
						/*
						 *calling  searchForCollapsedResult() method to start the next search passing collapsed info
						  */
						searchForCollapsedResult(collapsedInfo);
						TestLog
						.info("onGlobalSearchRetrieval : going to call searchForCollapsedResult() for collpsed List.");
						break;
					}
					/*
					 * printing information of the events under collapsed
					 * instance
					 */
					if (toExpandResult) {
						event = (Event) gsResultOne.getContent();
						if(event != null) {
							TestLog.info("onGlobalSearchRetrieval : event name : "
									+ event.getEventName());
							TestLog
							.info("onGlobalSearchRetrieval : event Duration : "
									+ event.getEventDuration());
							TestLog
							.info("onGlobalSearchRetrieval : event source : "
									+ event.getSource());
							TestLog
							.info("::::::::::::::::::::::::::::::::::::::::");
							/*checking each event source type*/
							if(event.getSource() == ContentSourceType.TYPE_VOD) {
								matchResult++;
							} 
						} else {
							TestLog.info("event is null in onGlobalSearchRetrieval");
						}
					}
				}
				} else {
					TestLog.info("gsResult is null or less than one");
					stall(Astro6A_ExpndSetColInfoIsSerSuite.ZERO_WAIT_TIME);
				}
				
				/*
				 *updating the result value. 
				 */
				if(toExpandResult) {
					TestLog.info("matchResult value is ********** "+matchResult);
				}
				if(toExpandResult 
						&& (matchResult == totalResultCount)) {
					TestLog.info("matchResult is equal to totalResultCount");
					result = true;
				}

				/*
				 * checking nextPage value for page navigation for collapsed
				 * result list
				 */
				if (toExpandResult
						&& gsResult.size() == Astro6A_ExpndSetColInfoIsSerSuite.PAGE_SIZE) {
					nextPage = true;
				} else if (toExpandResult) {
					nextPage = false;
					stall(Astro6A_ExpndSetColInfoIsSerSuite.ZERO_WAIT_TIME);
				}
				/*
				 * Retrieving next page for collapsed instance or collapsed
				 * result list
				 */
				if (nextPage) {
					retrievalConfig = new RetrievalConfig();
					retrievalConfig
						.setDirection(RetrievalDirection.NEXT_PAGE);
					retrievalConfig
						.setSize(Astro6A_ExpndSetColInfoIsSerSuite.PAGE_SIZE);
					globalSearchProvider
							.retrievePage(retrievalConfig);
					TestLog.info("onGlobalSearchStart : going to retrieve next page ");
					stall(Astro6A_ExpndSetColInfoIsSerSuite.SEARCH_STALL_TIME);
				}
			} catch (GlobalSearchException e) {
				TestLog.info("GlobalSearchException : while getting results"
						+ e.getMessageId());
				stall(Astro6A_ExpndSetColInfoIsSerSuite.ZERO_WAIT_TIME);
			} catch (NullPointerException e) {
				TestLog.info("NullPointerException ::::  " + e.getMessage());
				stall(Astro6A_ExpndSetColInfoIsSerSuite.ZERO_WAIT_TIME);
			}	
		}
		TestLog.info("onGlobalSearchRetrieval : callback Leaving : " + status);
	}

	private void searchForCollapsedResult(CollapsedInfo collapsedInfo) {
		TestLog
			.info("inside searchForCollapsedResult() method "+colInfo);
		gsFilter = null;
		gsFilter = GlobalSearchFilter
				.getGlobalSearchFilter();
		gsFilter
			.setMaxResults(GlobalSearchFilter.DEFAULT_MAX_GLOBAL_SEARCH_RESULTS);
		TestLog.info("max set result is : " + gsFilter.getMaxResults()+" colinfo : "+colInfo);
		try {
			switch (colInfo) 
			{
			case VALID_COLINFO:
				gsFilter.setCollapsedInfo(collapsedInfo);
				TestLog.info("inside searchForCollapsedResult() method setting valid col info");
				break;
			case NULL_VALUE:
				TestLog
						.info("inside searchForCollapsedResult() method in NULL_VALUE mask ");
				gsFilter.setCollapsedInfo(null);
				TestLog.info("inside searchForCollapsedResult() method setting null col info");
				break;
			}
		} catch (IllegalArgumentException e) {
			TestLog.info("inside searchForCollapsedResult() method :  getting NullPointerExceptionn due to setting null col info");
			result = true;
			startSearchMask = false;
			stall(Astro6A_ExpndSetColInfoIsSerSuite.ZERO_WAIT_TIME);
		} catch (NullPointerException e) {
			TestLog.info("NullPointerException ::::  " + e.getMessage());
			stall(Astro6A_ExpndSetColInfoIsSerSuite.ZERO_WAIT_TIME);
		}	
		gsFilter.setSource(SourceType.VOD);
		gsFilter.setSearchLanguage(ISO639Lang.English);
		gsFilter.collapseResults(true);

		sortCriteria = null;
		sortCriteria = new SortCriteria();
		sortCriteria.setOrder(SortCriteria.SORT_ORDER_ASCENDING);
		sortCriteria.setType(SortCriteria.SORT_TYPE_TITLE);
		gsProvider = null;
		gsProvider = gsManager.getGlobalSearchProvider(gsFilter, sortCriteria,
				this);
		try {
			/* 
			 * calling this method to start the search for collapsed results list 
			 */
			if(startSearchMask){
			gsProvider.startSearch();
			stall(Astro6A_ExpndSetColInfoIsSerSuite.SEARCH_STALL_TIME);
			}
		} catch (GlobalSearchException e) {
			TestLog.info("Exception raised in startSearch.");
			stall(Astro6A_ExpndSetColInfoIsSerSuite.ZERO_WAIT_TIME);
		} catch (NullPointerException e) {
			TestLog.info("NullPointerException ::::  " + e.getMessage());
			stall(Astro6A_ExpndSetColInfoIsSerSuite.ZERO_WAIT_TIME);
		}	
		TestLog.info("leaving searchForCollapsedResult() method");
	}

	public void onGlobalSearchStart(GlobalSearchProvider globalSearchProvider,
			int status) {
		TestLog
			.info("onGlobalSearchStart : callback Entering " + status);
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
					/* 
					 * counting the retrieved result from the server
					 */
					totalResultCount = globalSearchProvider
									.getResultCount();
					TestLog.info("onGlobalSearchStart : Total result count:  "
							+ totalResultCount);
					if (totalResultCount > Astro6A_ExpndSetColInfoIsSerSuite.ZERO_VALUE) {
						/*
						*updating toExpandResult value from false to true for printing collapsed results
						*/
						if (nextPage == false) {
							toExpandResult = true;
						}
						/*
						 *  Retrieve first page.
						 */
						retrievalConfig = new RetrievalConfig();
						retrievalConfig
								.setDirection(RetrievalDirection.FIRST_PAGE);
						retrievalConfig
								.setSize(Astro6A_ExpndSetColInfoIsSerSuite.PAGE_SIZE);
						globalSearchProvider
								.retrievePage(retrievalConfig);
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
		TestLog.info("onGlobalSearchStop : callback entering" + status);
		stall(Astro6A_ExpndSetColInfoIsSerSuite.ZERO_WAIT_TIME);
	}
}
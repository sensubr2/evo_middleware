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
 *  Project Name            :  NDS  EPG Engine DROID
 *  Task/Module Name   		:  GlobalSearch
 *  File Name               :  GlobalSearch9.java
 *  Author                  :  Sunil H
 *
 *****************************************************************************
 */
package com.nds.droid.app.testcases.GlobalSearch;

import com.nds.droid.app.helper.ParameterExtractor;
import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;
import com.nds.core.content.Content;
import com.nds.epg.globalsearch.GlobalSearchException;
import com.nds.epg.globalsearch.GlobalSearchFilter;
import com.nds.epg.globalsearch.GlobalSearchListener;
import com.nds.epg.globalsearch.GlobalSearchManager;
import com.nds.epg.globalsearch.GlobalSearchProvider;
import com.nds.epg.globalsearch.GlobalSearchResultList;
import com.nds.epg.globalsearch.RetrievalDirection;
import com.nds.epg.globalsearch.SearchResultItem;
import com.nds.epg.globalsearch.SearchStatus;
import com.nds.epg.globalsearch.SortCriteria;
import com.nds.epg.globalsearch.SourceType;
import com.nds.epg.xtvsi.XTVEvent;


/**********************************************************************************************************
 * 1) set following filters:                                                                              *
 *    SearchField, source , search language ,max results , time limit , search string  , SortCriteria.    *
 * 2) start global search to search from source SourceType.ALL.                                           *             
 * 3) check for search complete notification received.                                                    *
 * 4) if SearchStatus.COMPLETED notification received retrieve the first page,                            *
 *               wait for onGlobalSearchRetrieval.                                                        *
 * 5) on search retrieve success get search Result list.                                                  *                       
 * 6) if results is more than 0 , from result list  get a source of the result, 			        	  *	
 *     compare with  search string what we have passed to filter                                          *
 *     else pass test case.                                                                               *   
 * 7) if it is matching then test case is pass.	                                                          *                                                                                  *
 *                                                                                                        *
 *                                                                                                        *
 * ********************************************************************************************************/

public class GlobalSearch9 extends TestCase implements GlobalSearchListener {

	GlobalSearchFilter gsFilter = null;

	SortCriteria sortCriteria = null;

	GlobalSearchProvider gsProvider = null;

	GlobalSearchManager gsManager = null;

	GlobalSearchResultList gsResult = null;

	private String searchString;

	private int source;

	private String languageCode;

	private int searchField;

	private TestCaseParam tcp;

	private boolean allResult;

	private SearchResultItem gsResultsOne;

	private boolean status;

	private boolean retrieveInitiated;

	private int sourceOfResults;

	private Content content;

	public boolean init(String sequenceId, TestCaseParam param) {
		try {
			TestLog.debug("Init started");
			tcp = param;
			gsFilter = GlobalSearchFilter.getGlobalSearchFilter();
			searchString = GlobalSearchSuite.GS_FIRST_SEARCH_STRING;

			source = ParameterExtractor.getIntParamValue(tcp, "source");
			languageCode = ParameterExtractor.getStringParamValue(tcp,
					"languageCode");
			searchField = ParameterExtractor.getIntParamValue(tcp,
					"searchField");
			gsFilter.setSearchField(searchField);
			gsFilter.setSearchLanguage(languageCode);
			gsFilter.setSource(source);
			gsFilter.setMaxResults(GlobalSearchSuite.GS_MAX_RESULTS);
			gsFilter.setSearchString(searchString);
			gsFilter.setTimeLimit(GlobalSearchSuite.GS_TIME_LIMIT);

			/* Sort Filter. */
			sortCriteria = new SortCriteria();

			gsManager = GlobalSearchManager.getInstance();
			gsProvider = gsManager.getGlobalSearchProvider(gsFilter,
					sortCriteria, this);
			status = true;
			TestLog.info("[globalserch9] Init Ended: timeLimit: "
					+ GlobalSearchSuite.GS_TIME_LIMIT + " maxResults: "
					+ GlobalSearchSuite.GS_MAX_RESULTS + " searchField: "
					+ searchField + " searchLanguage: " + " source: " + source
					+ " searchString: " + searchString);

		} catch (Exception e) {
			TestLog.debug("Exception raised in init()");
			status = false;
		}

		/*
		 * Proceed only if the global search provider object is obtained and
		 * there is no exception.
		 */
		if (status) {
			try {

				gsProvider.startSearch();
				status = true;
			} catch (GlobalSearchException e) {
				TestLog
						.debug("GlobalSearchException  raised: While search start "
								+ e.getMessageId());
				status = false;
			}
		}
		/* Start the timer only if the status == true. */
		if (status == true)
			stall(GlobalSearchSuite.SEARCH_STALL_TIME);

		TestLog.debug("init ended");
		return status;
	}

	public void execute() {

		TestLog.debug("Execute started");
		if (allResult) {
			TestLog.debug("TestCase Pass:");
			setResult(PASS);
		} else {
			TestLog.debug("TestCase fail:");
			setResult(FAIL);
		}
		try {
			gsProvider.dispose();
			stall(GlobalSearchSuite.SEARCH_STALL_TIME);
		} catch (GlobalSearchException e) {
			TestLog.debug("GlobalSearchException raised: while search dispose"
					+ e.getMessageId());
		}
		TestLog.debug("Execute ended");
	}

	public void unInit() {

		gsFilter = null;
		sortCriteria = null;
		gsProvider = null;
		gsManager = null;
	}

	public void onGlobalSearchClose(GlobalSearchProvider globalSearchProvider,
			int status) {
		TestLog.debug("onGlobalSearchClose : callback");
		stall(0);
	}

	public void onGlobalSearchError(GlobalSearchProvider globalSearchProvider,
			int status) {
		TestLog.debug("onGlobalSearchError : callback: status: " + status);
		GlobalSearchSuite.printGlobalSearchErroStatus(status);
		stall(0);

	}

	public void onGlobalSearchExpand(GlobalSearchProvider globalSearchProvider,
			int status) {
		TestLog.debug("onGlobalSearchExpand : callback");
	}

	public void onGlobalSearchRetrieval(
			GlobalSearchProvider globalSearchProvider, int status) {
		TestLog.debug("onGlobalSearchRetrieval : callback");
		try {
			gsResult = globalSearchProvider.getSearchResultList();
			allResult = true;
		} catch (GlobalSearchException e) {
			TestLog.debug("GlobalSearchException : while getting results"
					+ e.getMessageId());
			allResult = false;
		}
		if (allResult) {
			for (int i = 0; i < gsResult.size(); i++) {
				gsResultsOne = (SearchResultItem) gsResult.elementAt(i);
				TestLog.debug("CurrentIndex: " + gsResult.getCurrentIndex());
				TestLog.info("result got  ");
				GlobalSearchSuite.printGlobalSearchResult(gsResultsOne);

				content = gsResultsOne.getContent();

				sourceOfResults = gsResultsOne.getContent().getSource();
				if (sourceOfResults == SourceType.RECORDED) {
					XTVEvent xtvEvent = (XTVEvent) content;
					String eventName = xtvEvent.getName();
					searchString = searchString.toLowerCase();
					TestLog.info("Name: " + xtvEvent.getName());
					if (eventName.equals(searchString)) {
						TestLog.info("result name  are same  ");
						allResult = true;
					} else {
						allResult = false;
						break;
					}
				}

			}
		}
		/* Got the retrieve success notification. Stop the timer. */
		stall(0);
	}

	public void onGlobalSearchStart(GlobalSearchProvider globalSearchProvider,
			int status) {
		boolean retrieveStatus = false;

		/* Update searchStarted variable to true. */

		TestLog.debug("onGlobalSearchStart : callback");
		if (status == SearchStatus.IN_PROGRESS) {
			TestLog.debug("SEARCH IN_PROGRESS");
		}
		if (status == SearchStatus.INITIATED) {
			TestLog.debug("SEARCH  INITIATED");
		}
		if (status == SearchStatus.COMPLETED) {
			TestLog.debug("SEARCH COMPLETED");
		}
		if (((status == SearchStatus.IN_PROGRESS) || (status == SearchStatus.COMPLETED))
				&& (retrieveInitiated == false)) {
			/* Retrieve first page. */

			retrieveStatus = GlobalSearchSuite.getPage(
					GlobalSearchSuite.PAGE_SIZE, RetrievalDirection.FIRST_PAGE,
					globalSearchProvider);
			retrieveInitiated=true;
			TestLog.info(" :onGlobalSearchStart() retrievalSucess "
					+ retrieveStatus);

			if (retrieveStatus) {
				stall(GlobalSearchSuite.SEARCH_STALL_TIME);
			} else {
				stall(GlobalSearchSuite.CLEAR_TIMER);
			}

		}
	}

	public void onGlobalSearchStop(GlobalSearchProvider globalSearchProvider,
			int status) {
		TestLog.debug("onGlobalSearchStop : callback");
		stall(0);
	}

}

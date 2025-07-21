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
 *  File Name               :  GlobalSearch13.java
 *  Author                  :  Sunil H
 *
 *****************************************************************************
 */
package com.nds.droid.app.testcases.GlobalSearch;

import com.nds.droid.app.helper.ParameterExtractor;
import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;
import com.nds.epg.globalsearch.GlobalSearchException;
import com.nds.epg.globalsearch.GlobalSearchFilter;
import com.nds.epg.globalsearch.GlobalSearchListener;
import com.nds.epg.globalsearch.GlobalSearchManager;
import com.nds.epg.globalsearch.GlobalSearchProvider;
import com.nds.epg.globalsearch.GlobalSearchResultList;
import com.nds.epg.globalsearch.RetrievalDirection;
import com.nds.epg.globalsearch.SearchStatus;
import com.nds.epg.globalsearch.SortCriteria;

/**********************************************************************************************************
 * 1) set following filters:                                                                              *
 *    SearchField,source,search language,max results,time limit,search string,SortCriteria,criteriaFlags. *
 * 2) start global search  get a result and acquire a next page                                           *             
 * 3) check for search complete notification received.                                                    *
 * 4) if SearchStatus.COMPLETED notification received retrieve the first page,                            *
 *               wait for onGlobalSearchRetrieval.                                                        *
 * 5) on search retrieve success retrieve next page.                                                      *      
 * 6) on second search retrieve success, get search Result list.                                          *                       
 * 7) pass the test case , if second page retrieve success.                                               *                                                         
 *                                                                                                        *
 * ********************************************************************************************************/

public class GlobalSearch13 extends TestCase implements GlobalSearchListener {

	GlobalSearchFilter gsFilter = null;

	SortCriteria sortCriteria = null;

	GlobalSearchProvider gsProvider = null;

	GlobalSearchManager gsManager = null;

	GlobalSearchResultList gsResult = null;

	private String searchString;

	private int source;

	private int searchField;

	private TestCaseParam tcp;

	private int pageSize;

	private boolean nextPageGot;

	private boolean status;

	private boolean retrieveInitiated;

	private boolean nextPageRetCalled;

	public boolean init(String sequenceId, TestCaseParam param) {
		try {
			TestLog.info("Init started");
			tcp = param;

			gsFilter = GlobalSearchFilter.getGlobalSearchFilter();

			searchString = GlobalSearchSuite.GS_LONG_DESCRIPTION_OF_EVENT;

			TestLog.info("event description from hard disk" + searchString);

			pageSize = ParameterExtractor.getIntParamValue(tcp, "pageSize");
			source = ParameterExtractor.getIntParamValue(tcp, "source");
			searchField = ParameterExtractor.getIntParamValue(tcp,
					"searchField");
			gsFilter.setMaxResults(GlobalSearchSuite.GS_MAX_RESULTS);
			gsFilter.setSearchField(searchField);
			gsFilter.setSource(GSAContantsforTestcases.SOURCE_VOD);
			gsFilter.setSearchString(GSAContantsforTestcases.SEARCH_STRING_FOR_VOD_CONTENT);
			gsFilter.setTimeLimit(GlobalSearchSuite.GS_TIME_LIMIT);
			gsFilter.setSearchLanguage(GSAContantsforTestcases.LANGUAGE_ENGLISH);
			sortCriteria = new SortCriteria();
			gsManager = GlobalSearchManager.getInstance();
			gsProvider = gsManager.getGlobalSearchProvider(gsFilter,
					sortCriteria, this);

			status = true;
		} catch (Exception e) {
			TestLog.info("Exception in init()");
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
						.info("GlobalSearchException  raised: While search start "
								+ e.getMessageId());
				status = false;
			}
		}
		/* Start the timer only if the status == true. */
		if (status == true)
			stall(GlobalSearchSuite.SEARCH_STALL_TIME);
		return status;
	}

	public void execute() {
		TestLog.info("Execute started");

		if (nextPageGot) {
			TestLog.info("TestCase Pass:");
			setResult(PASS);
		} else {
			TestLog.info("TestCase Fail:");
			setResult(FAIL);
		}

		try {
			gsProvider.dispose();
			stall(GlobalSearchSuite.SEARCH_STALL_TIME);
		} catch (GlobalSearchException e) {
			TestLog.info("GlobalSearchException raised: while search dispose"
					+ e.getMessageId());
		}
		TestLog.info("Execute ended");
	}

	public void unInit() {

		gsFilter = null;
		sortCriteria = null;
		gsProvider = null;
		gsManager = null;
	}

	public void onGlobalSearchClose(GlobalSearchProvider globalSearchProvider,
			int status) {
		TestLog.info("onGlobalSearchClose : callback");
		stall(0);
	}

	public void onGlobalSearchError(GlobalSearchProvider globalSearchProvider,
			int status) {
		TestLog.info("onGlobalSearchError : callback status: " + status);
		GlobalSearchSuite.printGlobalSearchErroStatus(status);
		stall(0);

	}

	public void onGlobalSearchExpand(GlobalSearchProvider globalSearchProvider,
			int status) {
		TestLog.info("onGlobalSearchExpand : callback");
	}

	public void onGlobalSearchRetrieval(
			GlobalSearchProvider globalSearchProvider, int status) {
		TestLog.info("onGlobalSearchRetrieval : callback");

		/* Got the 1st page notification. Proceed to fetch next page. */
		if (nextPageRetCalled == false) {
			/* Retrieve first page. */

			boolean retrieveStatus = GlobalSearchSuite.getPage(
					GlobalSearchSuite.PAGE_SIZE, RetrievalDirection.NEXT_PAGE,
					globalSearchProvider);
			retrieveInitiated = true;
			TestLog.info(" :onGlobalSearchStart() retrievalSucess "
					+ retrieveStatus);

			if (retrieveStatus) {
				stall(GlobalSearchSuite.SEARCH_STALL_TIME);
			} else {
				stall(GlobalSearchSuite.CLEAR_TIMER);
			}

		} else {
			/*
			 * Got the retrieve notification for next page also. Clear the
			 * timer.
			 */
			try {
				gsResult = globalSearchProvider.getSearchResultList();
				nextPageGot = true;
			} catch (GlobalSearchException e) {
				TestLog.info("GlobalSearchException : while getting results"
						+ e.getMessageId());
				nextPageGot = false;
			}

			if (nextPageGot) {
				TestLog.info("List Size: " + gsResult.size());
			}

			stall(0);
		}

	}

	public void onGlobalSearchStart(GlobalSearchProvider globalSearchProvider,
			int status) {
		TestLog.info("onGlobalSearchStart : callback");
		boolean retrieveStatus = false;

		if (status == SearchStatus.IN_PROGRESS) {
			TestLog.info("SEARCH IN_PROGRESS");
		}
		if (status == SearchStatus.INITIATED) {
			TestLog.info("SEARCH  INITIATED");
		}
		if (status == SearchStatus.COMPLETED) {
			TestLog.info("SEARCH COMPLETED");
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
		TestLog.info("onGlobalSearchStop : callback");
		stall(0);
	}

}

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
 *  File Name               :  GlobalSearch15.java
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
import com.nds.epg.globalsearch.SearchResultItem;
import com.nds.epg.globalsearch.SearchStatus;
import com.nds.epg.globalsearch.SortCriteria;


/**********************************************************************************************************
 * 1) set following filters:                                                                              *
 *    SearchField, source , search language ,max results , time limit , search string  , SortCriteria.    *
 * 2) start global search  and display the results found so far.                                          *             
 * 3) check for search INITIATED   notification received.                                                 *
 * 4) if SearchStatus.INITIATED notification , stop the search ,                                          *
 *               wait for onGlobalSearchStop.                                                             *
 * 5) on  on GlobalSearchStop success get search Result list.                                             *                       
 * 6) if retrieve result is success , pass the test case.                                                 *                                                                                  
 *                                                                                                        *
 * ********************************************************************************************************/
public class GlobalSearch15 extends TestCase implements GlobalSearchListener {
	GlobalSearchManager gsManeger = null;

	GlobalSearchProvider gsProvider = null;

	GlobalSearchFilter gsFilter = null;

	GlobalSearchResultList gsReslts = null;

	SortCriteria sortCriteria = null;

	private int searchField;

	private String languageCode;

	private int source;

	private String searchString;

	private TestCaseParam tcp;

	private int order;

	private int sortType;

	private GlobalSearchResultList gsResult;

	private boolean gotResults;

	private boolean status;


	private SearchResultItem gsResultone;

	private boolean retrieveStatus;

	public boolean init(String sequenceId, TestCaseParam param) {
		try {
			tcp = param;
			gsFilter = GlobalSearchFilter.getGlobalSearchFilter();

			searchString=GlobalSearchSuite.GS_FIRST_SEARCH_STRING;
			
			searchField = ParameterExtractor.getIntParamValue(tcp,
					"searchField");
			languageCode = ParameterExtractor.getStringParamValue(tcp,
					"languageCode");
			source = ParameterExtractor.getIntParamValue(tcp, "source");
			sortType = ParameterExtractor.getIntParamValue(tcp, "sortType");
			order = ParameterExtractor.getIntParamValue(tcp, "order");
			gsFilter.setSearchField(searchField);
			gsFilter.setSearchLanguage(GSAContantsforTestcases.LANGUAGE_ENGLISH);
			gsFilter.setSource(GSAContantsforTestcases.SOURCE_VOD);
			gsFilter.setSearchString(GSAContantsforTestcases.SEARCH_STRING_FOR_VOD_CONTENT);
			gsFilter.setMaxResults(GlobalSearchSuite.GS_MAX_RESULTS);
			gsFilter.setTimeLimit(GlobalSearchSuite.GS_TIME_LIMIT);
			sortCriteria = new SortCriteria();
			sortCriteria.setOrder(order);
			sortCriteria.setType(sortType);
			gsManeger = GlobalSearchManager.getInstance();
			gsProvider = gsManeger.getGlobalSearchProvider(gsFilter,
					sortCriteria, this);
			status = true;
		} catch (Exception e) {
			TestLog.debug("Exception in init()");
			status = false;
		}
		if (status) {
			try {

				gsProvider.startSearch();

				status = true;
			} catch (GlobalSearchException e) {
				TestLog.debug("GlobalSearchException : while staring search "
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
		TestLog.info("execute started ");
		if (gotResults) {
			setResult(PASS);
			TestLog.info("Test Case : PASS");
		} else {
			setResult(FAIL);
			TestLog.info("Test Case: FAIL");
		}

		try {
			gsProvider.dispose();
			stall(GlobalSearchSuite.SEARCH_STALL_TIME);
		} catch (GlobalSearchException e) {
			TestLog
					.info("GlobalSearchException : while  closing search session"
							+ e.getMessageId());
		}
		TestLog.info("execute Ended");
	}

	public void unInit() {
		gsManeger = null;
		gsFilter = null;
		gsProvider = null;
		gsReslts = null;

	}

	public void onGlobalSearchClose(GlobalSearchProvider globalSearchProvider,
			int status) {
		TestLog.info("onGlobalSearchClose : callback" + status);
		stall(0);
	}

	public void onGlobalSearchError(GlobalSearchProvider globalSearchProvider,
			int status) {
		TestLog.info("onGlobalSearchError : callback" + status);
		GlobalSearchSuite.printGlobalSearchErroStatus(status);
		stall(0);
	}

	public void onGlobalSearchExpand(GlobalSearchProvider globalSearchProvider,
			int status) {
		TestLog.info("onGlobalSearchExpand : callback" + status);
		stall(0);
	}

	public void onGlobalSearchRetrieval(
			GlobalSearchProvider globalSearchProvider, int status) {

		TestLog.info("onGlobalSearchRetrieval : callback " + status);

		try {

			gsResult = globalSearchProvider.getSearchResultList();

			gotResults = true;
		} catch (GlobalSearchException e) {
			TestLog.info("GlobalSearchException : while getting results"
					+ e.getMessageId());
			gotResults = false;
		}

		if (gotResults) {
			if (gsResult.size() > 0) {
				TestLog.info("Result got");
				while (gsResult.hasMoreElements()) {
					gsResultone = (SearchResultItem) gsResult.next();
					GlobalSearchSuite.printGlobalSearchResult(gsResultone);
				}
				gotResults = true;
				stall(0);
			} else {
				// gotResults = false;
				TestLog.info("Result Not got but search sucess ");
				stall(0);
			}
		}
	}

	public void onGlobalSearchStart(GlobalSearchProvider globalSearchProvider,
			int status) {
		TestLog.info("onGlobalSearchStart : callback " + status);
		if (status == SearchStatus.IN_PROGRESS) {
			TestLog.info("SEARCH IN_PROGRESS");

		}
		try {
			if (status == SearchStatus.INITIATED) {

				gsProvider.stopSearch();

				stall(GlobalSearchSuite.SEARCH_STALL_TIME);
			}
		} catch (GlobalSearchException e1) {
			TestLog.info("GlobalSearchException : while stoping search "
					+ e1.getMessageId());
		}
	}

	public void onGlobalSearchStop(GlobalSearchProvider globalSearchProvider,
			int status) {
		TestLog.info("onGlobalSearchStop: callback " + status);


		/* Retrieve first page. */

		retrieveStatus = GlobalSearchSuite.getPage(
				GlobalSearchSuite.PAGE_SIZE, RetrievalDirection.FIRST_PAGE,
				globalSearchProvider);
		
		TestLog.info(" :onGlobalSearchStart() retrievalSucess "
				+ retrieveStatus);

		if (retrieveStatus) {
			stall(GlobalSearchSuite.SEARCH_STALL_TIME);
		} else {
			stall(GlobalSearchSuite.CLEAR_TIMER);
		}

	
	}

}
